#include "Simulation.h"

namespace tee {
namespace {

constexpr float TargetDepth = 10;

Bot Target(float x, float z, int team, Weapon weapon, float facingZ)
{
    return {{x, 0, z}, std::atan2(-x, z - facingZ), team, weapon};
}

void Countdown(float& value, float dt)
{
    value = value <= dt + .00001f ? 0.f : value - dt;
}

} // namespace

void Simulation::InitWorld()
{
    *this = Simulation{};
    // Stagger the targets and pickups in depth; none sit in the default
    // camera's path. The middle target is under the reticle at spawn.
    bots = {
        Target(0, -TargetDepth, 0, Rifle, 0),
        Target(-5.15f, -4, 1, Hammer, 4.5f),
        Target(4.6f, -12, 1, Shotgun, -3),
        Target(5.25f, -4.2f, 0, Gun, -.5f)
    };
    pickups = {
        {Shotgun, {-3.35f, 0, .15f}},
        {Grenade, {-2.65f, 0, -4.45f}},
        {Rifle, {3.35f, 0, .15f}},
        {Gun, {-5.1f, 0, -10.1f}, 0, true, PickupType::HealthItem},
        {Gun, {-3.35f, 0, -10.1f}, 0, true, PickupType::ArmorItem}
    };
    pitch = -std::asin(CameraRise() / TargetDepth);
    SyncCamera();
}

void Simulation::SetMessage(std::string text)
{
    message = std::move(text);
    messageTime = 1.8f;
}

void Simulation::SpawnPlayer()
{
    player = velocity = {};
    health = 10;
    armor = respawn = stride = fireCooldown = recharge = 0;
    attackAge = 100;
    weapon = Hammer;
    ammo = {-1, 10, 5, 5, 5};
    grounded = doubleJump = true;
    effects.push_back({EffectKind::Spawn, player + BodyOffset});
}

void Simulation::UpdateTimers(float dt)
{
    time += dt;
    attackAge = std::min(100.f, attackAge + dt);
    Countdown(messageTime, dt);
    Countdown(fireCooldown, dt);
    Countdown(hurtFlash, dt);
    Countdown(hitConfirm, dt);
    for(Effect& effect : effects)
        effect.age += dt;
    std::erase_if(effects, [](const Effect& effect) { return effect.age >= .8f; });
    if(ammo[Gun] < 10)
    {
        recharge += dt;
        while(recharge >= .5f && ammo[Gun] < 10)
        {
            recharge -= .5f;
            ++ammo[Gun];
        }
    }
    if(respawn > 0)
    {
        Countdown(respawn, dt);
        if(!respawn)
            SpawnPlayer();
    }
}

void Simulation::UpdateBots(float dt)
{
    for(Bot& bot : bots)
    {
        Countdown(bot.hitFlash, dt);
        Countdown(bot.spawnFlash, dt);
        if(bot.alive)
            continue;
        Countdown(bot.respawn, dt);
        if(!bot.respawn)
        {
            bot.alive = true;
            bot.health = 10;
            bot.spawnFlash = .4f;
            effects.push_back({EffectKind::Spawn, bot.pos + BodyOffset, 0, bot.color});
        }
    }
}

void Simulation::UpdateHook(float dt)
{
    if(!inputFrame.mouseDown[1])
    {
        hook = false;
        return;
    }

    const V3 center = player + BodyOffset;
    if(!hook)
    {
        if((aimedBot < 0 && !aimedFloor) || Len(aimPoint - center) > 24)
            return;
        hook = true;
        hookBot = aimedBot;
        hookPoint = aimPoint;
        if(hookBot >= 0)
            hookPoint = bots[hookBot].pos + BodyOffset - WorldAim() * BodyRadius;
        hookLength = Len(hookPoint - center);
    }
    const V3 offset = hookPoint - center;
    const float distance = Len(offset);
    if(distance > 30 || (hookBot >= 0 && !bots[hookBot].alive))
    {
        hook = false;
        return;
    }
    // Reel even when the player starts at rest. Only the player is pulled;
    // the targets are fixed anchors, not active opponents.
    hookLength = std::max(1.35f, hookLength - 16 * dt);
    if(distance > hookLength)
        velocity += Normalize(offset) * (48 * dt);
}

void Simulation::ResolveBodies(float previousY)
{
    constexpr float diameter = BodyRadius * 2;
    grounded = player.y <= 0;
    if(grounded)
        player.y = 0;
    for(const Bot& bot : bots)
    {
        if(!bot.alive)
            continue;
        const V3 offset{player.x - bot.pos.x, 0, player.z - bot.pos.z};
        const float distance = Len(offset);
        const float top = bot.pos.y + diameter;
        if(distance >= diameter || player.y >= top)
            continue;
        if(previousY >= top && distance < BodyRadius)
        {
            player.y = top;
            grounded = true;
            continue;
        }
        const float height = player.y - bot.pos.y;
        const float clearance = std::sqrt(std::max(0.f, diameter * diameter - height * height));
        if(distance >= clearance)
            continue;
        const V3 normal = distance > .001f ? offset / distance : Right();
        player += normal * (clearance - distance);
        velocity += normal * std::max(0.f, -Dot(velocity, normal));
    }
    if(grounded)
    {
        velocity.y = 0;
        doubleJump = true;
    }
    constexpr float limit = PlateHalfSize - 2;
    player.x = std::clamp(player.x, -limit, limit);
    player.z = std::clamp(player.z, -limit, limit);
}

void Simulation::MovePlayer(float dt)
{
    if(inputFrame.keysPressed[VK_SPACE] && (grounded || doubleJump))
    {
        velocity.y = grounded ? 9.f : 8.5f;
        doubleJump = grounded;
        grounded = false;
    }

    const auto& key = inputFrame.keysDown;
    const V3 ahead{std::sin(yaw), 0, -std::cos(yaw)};
    const V3 wish = Normalize(ahead * float(key['W'] - key['S']) + Right() * float(key['D'] - key['A']));
    const V3 before = player;
    const int steps = std::max(1, int(std::ceil(dt * 100)));
    const float step = dt / steps;
    for(int i = 0; i < steps; ++i)
    {
        const float response = grounded ? 12.f : (LenSq(wish) > 0 ? 4.5f : 1.4f);
        const float blend = 1 - std::exp(-response * step);
        velocity.x += (wish.x * PLAYER_SPEED - velocity.x) * blend;
        velocity.z += (wish.z * PLAYER_SPEED - velocity.z) * blend;
        UpdateHook(step);
        const float previousY = player.y;
        velocity.y -= 23.5f * step;
        player += velocity * step;
        ResolveBodies(previousY);
    }
    if(grounded)
        stride = std::fmod(stride + std::hypot(player.x - before.x, player.z - before.z) * 2.4f, 2 * PI);
}

void Simulation::UpdatePickups(float dt)
{
    for(Pickup& item : pickups)
    {
        if(!item.visible)
        {
            Countdown(item.timer, dt);
            if(!item.timer)
                item.visible = true;
            continue;
        }
        if(respawn > 0 || LenSq(player - item.pos) > 1.25f * 1.25f)
            continue;
        if(item.type == PickupType::WeaponItem)
        {
            if(ammo[item.weapon] == 10)
                continue;
            ammo[item.weapon] = 10;
            Select(item.weapon);
            SetMessage(std::string(WeaponName(item.weapon)) + " + AMMO");
        }
        else
        {
            const bool isHealth = item.type == PickupType::HealthItem;
            float& stat = isHealth ? health : armor;
            if(stat >= 10)
                continue;
            const int amount = std::min(5, 10 - int(stat));
            stat = std::min(10.f, stat + 5);
            SetMessage(std::string(isHealth ? "HEALTH +" : "ARMOR +") + std::to_string(amount));
        }
        effects.push_back({EffectKind::Pickup, item.pos + V3{0, .78f, 0}});
        item.visible = false;
        item.timer = item.type == PickupType::WeaponItem ? 10.f : 12.f;
    }
}

void Simulation::Step(float dt)
{
    ReadControls();
    UpdateTimers(dt);
    UpdateBots(dt);
    UpdateProjectiles(dt);
    if(!respawn)
    {
        if(inputFrame.mouseDown[1] && !hook)
            SyncCamera();
        MovePlayer(dt);
    }
    UpdatePickups(dt);
    // A moving player's rendered pose and input ray must use the same frame.
    SyncCamera();
    if(!respawn && !fireCooldown && (inputFrame.mouseDown[0] || inputFrame.mousePressed[0]))
        Fire();
}

} // namespace tee
