#include "Simulation.h"
#include "Motion.h"
#include "Tuning.h"

namespace tee {
namespace {

constexpr float TargetDepth = 10;

Bot Target(float x, float z, int team, Weapon weapon, float facingZ)
{
    Bot target{{x, 0, z}, std::atan2(-x, z - facingZ), team, weapon};
    target.spawn = target.pos;
    return target;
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

void Simulation::Sound(Cue cue,V3 point,float gain)
{
    // Coalesce pellets and closely spaced physics substeps. Retain distinct
    // sources, but never play several copies of the same cue at the same spot.
    for(auto &event:sounds) {
        if(event.cue==cue && LenSq(event.point-point)<1.f) {
            event.gain=std::max(event.gain,gain);
            return;
        }
    }
    sounds.push_back({cue,point,gain});
}

void Simulation::SpawnPlayer()
{
    player = velocity = {};
    health = 10;
    armor = respawn = stride = fireCooldown = recharge = 0;
    attackAge = 100;
    hammerFromLeft = false;
    weapon = Hammer;
    ammo = {-1, 10, 5, 5, 5};
    grounded = doubleJump = true;
    effects.push_back({EffectKind::Spawn, player + BodyOffset});
    Sound(Cue::Spawn,player+BodyOffset,.72f);
}

void Simulation::UpdateTimers(float dt)
{
    time += dt;
    if(weapon==Hammer && respawn<=0 && attackAge<motion::StrikeTime &&
       attackAge+dt>=motion::StrikeTime)
        HammerImpact();
    attackAge = std::min(100.f, attackAge + dt);
    Countdown(messageTime, dt);
    Countdown(fireCooldown, dt);
    Countdown(hurtFlash, dt);
    Countdown(hitConfirm, dt);
    for(Effect& effect : effects)
        effect.age += dt;
    std::erase_if(effects, [](const Effect& effect) {
        return effect.age >= (effect.kind==EffectKind::Burst ? tuning::BurstTime : .8f);
    });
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
            bot.pos = bot.spawn;
            bot.velocity = {};
            bot.health = 10;
            bot.spawnFlash = .4f;
            effects.push_back({EffectKind::Spawn, bot.pos + BodyOffset, 0, bot.color});
            Sound(Cue::Spawn,bot.pos+BodyOffset,.75f);
        }
    }
}

void Simulation::UpdatePickups(float dt)
{
    for(Pickup& item : pickups)
    {
        if(!item.visible)
        {
            Countdown(item.timer, dt);
            if(!item.timer) {
                item.visible = true;
                if(item.type==PickupType::WeaponItem)
                    Sound(Cue::WeaponSpawn,item.pos,.55f);
            }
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
            Sound(item.weapon==Grenade ? Cue::PickupLob :
                  item.weapon==Shotgun ? Cue::PickupSpread : Cue::Pickup,item.pos,.8f);
            SetMessage(std::string(WeaponName(item.weapon)) + " + AMMO");
        }
        else
        {
            const bool isHealth = item.type == PickupType::HealthItem;
            float& stat = isHealth ? health : armor;
            if(stat >= 10)
                continue;
            const int amount = std::min(5, 10 - int(stat));
            Sound(isHealth ? Cue::Heal : Cue::Armor,item.pos,.82f);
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
    sounds.clear();
    ReadControls();
    UpdateTimers(dt);
    UpdateBots(dt);
    UpdateProjectiles(dt);
    if(!respawn)
    {
        if(inputFrame.mousePressed[1] && hook.stage==HookLine::Stage::Returning)
            hook = {};
        if(inputFrame.mouseDown[1] && !hook.Visible())
            SyncCamera();
        MovePlayer(dt);
    }
    else {
        const int steps=std::max(1,int(std::ceil(dt*200)));
        for(int i=0;i<steps;++i) {
            MoveTargets(dt/steps);
            ResolveBodies();
        }
    }
    UpdatePickups(dt);
    // A moving player's rendered pose and input ray must use the same frame.
    SyncCamera();
    if(!respawn && !fireCooldown && (inputFrame.mouseDown[0] || inputFrame.mousePressed[0]))
        Fire();
}

} // namespace tee
