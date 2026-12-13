#include "Simulation.h"

namespace tee {
namespace {

constexpr V3 EyeLift{0, .13f, 0};
constexpr float MinPitch = -PI/2;
constexpr float MaxPitch = PI/2;
constexpr float Clearance = .23f;

// Shorten the arm, not the input pitch. At the poles the world ray
// passes through the player rather than a point in front of their toes.
float Rise(float boom)
{
    return std::min(boom*.217f,1.46f);
}

float Smooth(float t)
{
    t=std::clamp(t,0.f,1.f);
    return t*t*(3-2*t);
}

float FloorBoom(float boom,float angle)
{
    if(angle<=0) return boom;
    return std::min(boom,std::max(6.75f,boom)*(1-.52f*angle-.35f*angle*angle));
}

float Shoulder(float distance,float angle)
{
    return Rise(std::max(4.65f,FloorBoom(distance,angle)))*
           Smooth((MaxPitch-std::abs(angle))/(MaxPitch-1.025f));
}

float Boom(float wanted,float angle)
{
    const float approach=Smooth((-angle-.25f)/1.3f);
    return wanted-std::min(wanted-4.65f,2.1f)*approach;
}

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
    const float horizontal = std::max(0.f,std::cos(pitch));
    return {std::sin(yaw) * horizontal, std::sin(pitch), -std::cos(yaw) * horizontal};
}

V3 Simulation::Right() const
{
    return {std::cos(yaw), 0, std::sin(yaw)};
}

Simulation::Contact Simulation::Trace(V3 origin, V3 dir, float limit) const
{
    Contact result{limit};
    result.floor=arena.Cast(origin,dir,result.distance,result.normal);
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
    return Shoulder(cameraDistance,pitch);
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
    if(!firstPerson) {
        // Invert the pitch-dependent shoulder offset, including when aiming
        // at the ground close enough to be inside the usual camera rise.
        const float flat=std::hypot(delta.x,delta.z);
        float low=MinPitch, high=pitch;
        for(int j=0;j<22;++j) {
            const float mid=(low+high)*.5f;
            const float height=delta.y*std::cos(mid)-flat*std::sin(mid);
            if(height>Shoulder(distance,mid)) low=mid;
            else high=mid;
        }
        pitch=(low+high)*.5f;
    }
    pitch = std::clamp(pitch, MinPitch, MaxPitch);
}

void Simulation::SyncCamera()
{
    const V3 center = player + BodyOffset;
    pitch=std::clamp(pitch,MinPitch,MaxPitch);
    aimDir=Forward();
    if(spectator) {
        camEye=spectatorEye;
        camTarget=aimPoint=camEye+aimDir*10;
        return;
    }
    const V3 up = Cross(Right(), aimDir);
    const float boom=firstPerson ? 0.f : Boom(cameraDistance,pitch);
    float shoulder=CameraRise();
    V3 normal{};
    if(!firstPerson && !arena.solids.empty())
        arena.Cast(center,up,shoulder,normal,.24f);
    const V3 pivot = center + (firstPerson ? EyeLift : up * shoulder);

    // Begin at the player's depth so targets behind the player never steal
    // the reticle. Aim through a visible sphere to its projected mid-plane:
    // switching views then preserves the same spot even at very close range.
    const Contact hit = Trace(pivot, aimDir, 160);
    const float distance = hit.bot >= 0
        ? std::max(0.f, Dot(bots[hit.bot].pos + BodyOffset - pivot, aimDir))
        : hit.distance;
    aimPoint = pivot + aimDir * distance;

    // Anticipate the floor instead of hitting a hard pitch stop. Compress
    // the arm before reaching the horizon of the ground-level orbit.
    float arm=boom;
    float floor=0;
    bool obstructed=false;
    if(!firstPerson) {
        floor=arena.SurfaceBelow(player);
        arm=std::min(boom,std::max(center.y-floor-Clearance,FloorBoom(boom,pitch)));
    }
    camEye=pivot-aimDir*arm;
    if(!firstPerson) {
        // A shallow ramp over nearby balls avoids the jump from a full
        // boom to a point-blank camera when a tangent crosses a sphere.
        float minimum=floor+Clearance;
        camEye.y=std::max(camEye.y,minimum);
        for(const Bot &bot:bots) {
            if(!bot.alive) continue;
            const V3 delta=camEye-bot.pos-BodyOffset;
            const float rise=1.22f-.58f*std::hypot(delta.x,delta.z);
            const float over=Smooth((delta.y+2.6f)/1.7f);
            minimum=std::max(minimum,camEye.y+std::max(0.f,rise-delta.y)*over);
        }
        camEye.y=std::max(camEye.y,minimum);
        if(!arena.solids.empty()) {
            // Trace back from the pivot and then check sight of the actual
            // player. A low ceiling or an inside corner can block either.
            for(const V3 start:{pivot,center}) {
                const V3 dir=Normalize(camEye-start);
                float span=Len(camEye-start);
                if(arena.Cast(start,dir,span,normal,.18f)) {
                    camEye=start+dir*std::max(0.f,span-.025f);
                    obstructed=true;
                }
            }
        }
        aimDir=Normalize(aimPoint-camEye);
    }
    camTarget = camEye + aimDir * 10;
    // The near character is framed independently when the camera would
    // go below the plate. Collision, shots and aim all use the real position.
    renderOffset={};
    if(!firstPerson && !obstructed) {
        const float visualBoom=std::max(4.65f,arm);
        const float rise=pitch>0 ? Rise(visualBoom) : shoulder;
        renderOffset=camEye+aimDir*visualBoom-Cross(Right(),aimDir)*rise-center;
    }
    bodyOpacity=firstPerson ? 1.f : 1.f-.55f*Smooth((-pitch-1.17f)/.32f);
    if(obstructed) bodyOpacity*=Smooth((Len(camEye-center)-1.15f)/2.6f);
}

V3 Simulation::WorldAim() const
{
    const V3 direction = Normalize(aimPoint - player - BodyOffset);
    return LenSq(direction) > 0 ? direction : aimDir;
}

V3 Simulation::Muzzle() const
{
    // The eye-space prop is smaller and closer to the screen center. Match
    // its front so a beam never appears to emerge from the screen edge.
    const V3 right = Right();
    V3 point = firstPerson
        ? camEye + aimDir * 1.10f + right * .25f - Cross(right, aimDir) * .145f
        : player + BodyOffset + right * .82f + WorldAim() * 1.10f - V3{0, .1f, 0};
    const float down=Smooth((-WorldAim().y-.76f)/.24f);
    point=Lerp(point,player+BodyOffset+WorldAim()*.64f,down);
    point.y = std::max(.12f, point.y);
    if(!arena.solids.empty()) {
        const V3 center=player+BodyOffset,dir=Normalize(point-center);
        float distance=Len(point-center);
        V3 normal{};
        if(arena.Cast(center,dir,distance,normal))
            point=center+dir*std::max(0.f,distance-.08f);
    }
    return point;
}

void Simulation::ReadControls()
{
    const auto& pressed = inputFrame.keysPressed;
    scoreboard = inputFrame.keysDown[VK_TAB];
    const bool zoomWheel=inputFrame.keysDown[VK_CONTROL];
    wheelRemainder += inputFrame.wheel;
    const int notches = wheelRemainder / WHEEL_DELTA;
    wheelRemainder %= WHEEL_DELTA;
    const int zoomIn = pressed[VK_OEM_PLUS] || pressed[VK_ADD];
    const int zoomOut = pressed[VK_OEM_MINUS] || pressed[VK_SUBTRACT];
    const int zoom=zoomOut-zoomIn-(zoomWheel ? notches : 0);
    const float distance = std::clamp(cameraDistance + zoom*.65f, 4.65f, 11.f);
    if(!spectator && (pressed[VK_F5] || distance != cameraDistance))
        ChangeView(firstPerson != pressed[VK_F5], distance);

    // There is one authoritative orientation. Strafing only uses the right
    // vector; neither keyboard input nor velocity is allowed to write yaw.
    yaw = std::remainder(yaw + inputFrame.mouseDx * sensitivity, 2 * PI);
    pitch = std::clamp(pitch - inputFrame.mouseDy * sensitivity, MinPitch, MaxPitch);
    if(spectator) return;

    for(int i = 0; i < WeaponCount; ++i)
        if(pressed['1' + i])
            Select(i);
    const int steps = (zoomWheel ? 0 : notches) + int(inputFrame.mousePressed[2]);
    if(steps != 0)
        Select((weapon + steps % WeaponCount + WeaponCount) % WeaponCount);
}

} // namespace tee
