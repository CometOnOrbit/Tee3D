#include "Simulation.h"
#include "Motion.h"
#include "Tuning.h"

namespace tee {

const char* Simulation::WeaponName(Weapon w)
{
    constexpr const char* names[WeaponCount] = {"HAMMER", "GUN", "SHOTGUN", "GRENADE", "LASER"};
    return w >= 0 && w < WeaponCount ? names[w] : "";
}

void Simulation::Select(int w)
{
    if(w < 0 || w >= WeaponCount || w == weapon)
        return;
    weapon = w;
    attackAge = 100;
}

void Simulation::HitBot(int index, float damage, V3 point)
{
    Bot& bot = bots[index];
    if(!bot.alive)
        return;
    hitConfirm = bot.hitFlash = .15f;
    bot.health = std::max(0.f, bot.health - damage);
    if(bot.health > 0)
    {
        effects.push_back({EffectKind::Hit, point, 0, bot.color});
        return;
    }

    bot.alive = false;
    bot.respawn = 3;
    if(hook.anchor == index)
        hook.Release();
    ++kills;
    effects.push_back({EffectKind::Frag, bot.pos + BodyOffset, 0, bot.color});
    SetMessage("FRAG");
}

void Simulation::TakeDamage(float amount)
{
    if(respawn > 0)
        return;
    const float absorbed = std::min(armor, amount);
    armor -= absorbed;
    health = std::max(0.f, health - (amount - absorbed));
    hurtFlash = .18f;
    if(health <= 0)
    {
        respawn = 2.2f;
        hook = {};
        effects.push_back({EffectKind::Frag, player + BodyOffset});
        SetMessage("RESPAWNING");
    }
}

void Simulation::HammerImpact()
{
    const V3 ahead{std::sin(yaw),0,-std::cos(yaw)};
    for(int i=0;i<int(bots.size());++i) {
        Bot &bot=bots[i];
        const V3 delta=bot.pos-player;
        if(!bot.alive || LenSq(delta)>3.1f*3.1f || Dot(delta,ahead)<.35f)
            continue;
        const V3 push=Normalize(delta);
        HitBot(i,3,bot.pos+BodyOffset-push*BodyRadius);
        if(bot.alive) {
            bot.velocity+=push*(5.4f*tuning::SpeedUnit);
            bot.velocity.y=std::max(8.f*tuning::SpeedUnit,bot.velocity.y);
        }
    }
}

void Simulation::Fire()
{
    if(respawn > 0 || fireCooldown > 0)
        return;
    if(ammo[weapon] == 0)
    {
        if(weapon != Gun)
        {
            SetMessage("OUT OF AMMO");
            fireCooldown = .2f;
        }
        return;
    }
    if(ammo[weapon] > 0)
        --ammo[weapon];
    attackAge = 0;

    if(weapon == Hammer)
    {
        hammerFromLeft = !hammerFromLeft;
        fireCooldown = motion::SwingTime+.04f;
        return;
    }

    // The hand and the camera do not share an origin. Converge on the world
    // point under the cursor, not a parallel path offset to the right.
    const V3 origin = Muzzle();
    const V3 dir = Normalize(aimPoint - origin);
    switch(weapon)
    {
    case Gun:
        fireCooldown = .22f;
        recharge = 0;
        shots.push_back({origin, dir * 34, 0, 1.7f, 0, Gun});
        break;
    case Shotgun:
        fireCooldown = .55f;
        for(int i = -2; i <= 2; ++i)
        {
            const V3 path = Normalize(dir + Right() * (i * .075f) + V3{0, i % 2 * .035f, 0});
            shots.push_back({origin, path * 28, 0, 1.f, 0, Shotgun});
        }
        break;
    case Grenade:
        fireCooldown = .72f;
        shots.push_back({origin, dir * 17 + V3{0, 3, 0}, 0, 1.35f, 0, Grenade, true});
        break;
    case Rifle:
    {
        fireCooldown = .68f;
        const Contact hit = Trace(origin, dir, 35);
        const V3 end = origin + dir * hit.distance;
        beams.push_back({origin, end});
        if(hit.bot >= 0)
            HitBot(hit.bot, 4, end);
        break;
    }
    default:
        break;
    }
}

void Simulation::Explode(V3 at)
{
    effects.push_back({EffectKind::Burst, at});
    for(int i = 0; i < int(bots.size()); ++i)
    {
        const V3 center = bots[i].pos + BodyOffset;
        const float distance = Len(center - at);
        if(bots[i].alive && distance < 5.3f)
            HitBot(i, 5 * (1 - distance / 6), center + Normalize(at - center) * BodyRadius);
    }
    const float distance = Len(player + BodyOffset - at);
    if(distance < 3.8f)
        TakeDamage(distance < 2.6f ? 2.f : 1.f);
}

void Simulation::UpdateProjectiles(float dt)
{
    for(Beam& beam : beams)
        beam.life -= dt;
    std::erase_if(beams, [](const Beam& beam) { return beam.life <= 0; });

    for(Projectile& p : shots)
    {
        const float step = std::min(dt, p.fuse - p.life);
        const V3 gravity{0, p.explosive ? -12.f : 0.f, 0};
        const V3 movement = (p.vel + gravity * (.5f * step)) * step;
        p.vel += gravity * step;
        p.life += step;
        const float travel = Len(movement);
        if(travel > .00001f)
        {
            const V3 dir = movement / travel;
            const Contact hit = Trace(p.pos, dir, travel);
            p.pos += dir * hit.distance;
            if(hit.bot >= 0 || hit.floor)
            {
                p.life = p.fuse;
                if(hit.bot >= 0 && !p.explosive)
                    HitBot(hit.bot, p.weapon == Shotgun ? 1.2f : 1.f, p.pos);
            }
        }
        if(p.life >= p.fuse && p.explosive)
            Explode(p.pos);
    }
    std::erase_if(shots, [](const Projectile& p) { return p.life >= p.fuse; });
}

} // namespace tee
