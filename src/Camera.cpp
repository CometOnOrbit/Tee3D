#include "Simulation.h"

namespace tee {
namespace {

constexpr V3 EyeLift{0, .13f, 0};
constexpr float MinPitch = -1.36f;
constexpr float MaxPitch = 1.18f;

// Entry distance on a normalized ray. A ray already inside a body hits it
// immediately, which is important for short moves at point-blank range.
float SphereEntry(V3 from, V3 dir, V3 center, float radius)
{
    const V3 delta = center - from;
    const float along = Dot(delta, dir);
    const float chordSq = radius * radius - LenSq(delta - dir * along);
    if(chordSq < 0)
        return -1;
    const float halfChord = std::sqrt(chordSq);
    return along + halfChord < 0 ? -1.0f : std::max(0.f, along - halfChord);
}

} // namespace

V3 Simulation::Forward() const
{
    const float horizontal = std::cos(pitch);
    return {std::sin(yaw) * horizontal, std::sin(pitch), -std::cos(yaw) * horizontal};
}

V3 Simulation::Right() const
{
    return {std::cos(yaw), 0, std::sin(yaw)};
}

Simulation::Contact Simulation::Trace(V3 origin, V3 dir, float limit) const
{
    Contact result{limit};
    if(dir.y < -.0001f)
    {
        const float distance = -origin.y / dir.y;
        const V3 point = origin + dir * distance;
        if(distance >= 0 && distance <= limit && std::abs(point.x) <= PlateHalfSize
           && std::abs(point.z) <= PlateHalfSize)
            result = {distance, -1, true};
    }
    for(int i = 0; i < int(bots.size()); ++i)
    {
        if(!bots[i].alive)
            continue;
        const float distance = SphereEntry(origin, dir, bots[i].pos + BodyOffset, BodyRadius);
        if(distance >= 0 && distance <= result.distance)
            result = {distance, i, false};
    }
    return result;
}

float Simulation::CameraRise() const
{
    // At a 56 degree vertical FOV this projects the player center to 70% of
    // the frame. Limit the offset at long zooms to preserve close targeting.
    return std::min(cameraDistance * .217f, 1.46f);
}

void Simulation::ChangeView(bool toFirstPerson, float distance)
{
    // Preserve the point under the reticle, not a stale pitch from the last
    // time this view was used. In third person dot(target, up) = camera rise.
    SyncCamera();
    firstPerson = toFirstPerson;
    cameraDistance = distance;
    const V3 delta = aimPoint - player - BodyOffset - (firstPerson ? EyeLift : V3{});
    pitch = std::atan2(delta.y, std::hypot(delta.x, delta.z));
    if(!firstPerson)
        pitch -= std::asin(std::min(1.f, CameraRise() / std::max(.001f, Len(delta))));
    pitch = std::clamp(pitch, MinPitch, MaxPitch);
}

void Simulation::SyncCamera()
{
    aimDir = Forward();
    const V3 up = Cross(Right(), aimDir);
    const V3 center = player + BodyOffset;
    const V3 pivot = center + (firstPerson ? EyeLift : up * CameraRise());
    float boom = firstPerson ? 0.f : cameraDistance;

    if(!firstPerson)
    {
        // Shorten the boom along the view ray. Neither the plate nor a bot
        // behind us can get between the player and the eye, and the center
        // ray is unchanged by the correction.
        if(aimDir.y > 0)
            boom = std::min(boom, (pivot.y - .32f) / aimDir.y);
        for(const Bot& bot : bots)
        {
            if(!bot.alive || Dot(bot.pos - player, aimDir) >= 0)
                continue;
            const float entry = SphereEntry(pivot, -aimDir, bot.pos + BodyOffset, BodyRadius + .24f);
            if(entry >= 0)
                boom = std::min(boom, entry);
        }
    }

    camEye = pivot - aimDir * boom;
    camTarget = camEye + aimDir * 10;

    // Begin at the player's depth so targets behind the player never steal
    // the reticle. Aim through a visible sphere to its projected mid-plane:
    // switching views then preserves the same spot even at very close range.
    const Contact hit = Trace(pivot, aimDir, 160);
    aimedBot = hit.bot;
    aimedFloor = hit.floor;
    const float distance = hit.bot >= 0
        ? std::max(0.f, Dot(bots[hit.bot].pos + BodyOffset - pivot, aimDir))
        : hit.distance;
    aimPoint = pivot + aimDir * distance;
}

V3 Simulation::WorldAim() const
{
    const V3 direction = Normalize(aimPoint - player - BodyOffset);
    return LenSq(direction) > 0 ? direction : aimDir;
}

V3 Simulation::Muzzle() const
{
    V3 point = player + BodyOffset + Right() * .82f + WorldAim() * 1.1f;
    point.y = std::max(.12f, point.y - .1f);
    return point;
}

void Simulation::ReadControls()
{
    const auto& pressed = inputFrame.keysPressed;
    scoreboard = inputFrame.keysDown[VK_TAB];
    const int zoomIn = pressed[VK_OEM_PLUS] || pressed[VK_ADD];
    const int zoomOut = pressed[VK_OEM_MINUS] || pressed[VK_SUBTRACT];
    const float distance = std::clamp(cameraDistance + (zoomOut - zoomIn) * .65f, 4.65f, 11.f);
    if(pressed[VK_F5] || distance != cameraDistance)
        ChangeView(firstPerson != pressed[VK_F5], distance);

    // There is one authoritative orientation. Strafing only uses the right
    // vector; neither keyboard input nor velocity is allowed to write yaw.
    yaw = std::remainder(yaw + inputFrame.mouseDx * .0032f, 2 * PI);
    pitch = std::clamp(pitch - inputFrame.mouseDy * .0032f, MinPitch, MaxPitch);

    for(int i = 0; i < WeaponCount; ++i)
        if(pressed['1' + i])
            Select(i);
    wheelRemainder += inputFrame.wheel;
    const int steps = wheelRemainder / WHEEL_DELTA + int(inputFrame.mousePressed[2]);
    wheelRemainder %= WHEEL_DELTA;
    if(steps != 0)
        Select((weapon + steps % WeaponCount + WeaponCount) % WeaponCount);
}

} // namespace tee
