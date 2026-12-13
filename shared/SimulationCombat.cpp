#include "Simulation.h"
#include "Motion.h"
#include "Tuning.h"

namespace tee {
namespace {
void ApplyDamage(float &health,float &armor,float damage)
{
    // Multi-point hits take one health before the armor absorbs the rest.
    const float absorbed=std::min(armor,damage>1 ? damage-1 : damage);
    armor-=absorbed;
    health=std::max(0.f,health-(damage-absorbed));
}
}

const char* Simulation::WeaponName(Weapon w)
{
    constexpr const char* names[WeaponCount] = {"HAMMER", "GUN", "SHOTGUN", "GRENADE", "LASER"};
    return w >= 0 && w < WeaponCount ? names[w] : "";
}

void Simulation::Select(int w)
{
    if(!Owns(w) || w == weapon)
        return;
    weapon = w;
    Sound(Cue::Switch,player+BodyOffset,.55f);
    attackAge = 100;
}

void Simulation::HitBot(int index, float damage, V3 point)
{
    Bot& bot = bots[index];
    if(!bot.alive)
        return;
    const bool newHit=bot.hitFlash<.095f;
    hitConfirm = bot.hitFlash = .15f;
    Sound(damage>=3 ? Cue::HitStrong : Cue::HitWeak,player+BodyOffset,.42f);
    ApplyDamage(bot.health,bot.armor,damage);
    if(bot.health > 0)
    {
        effects.push_back({EffectKind::Hit, point, 0, bot.color});
        if(newHit) Sound(damage>=3 ? Cue::LongHurt : Cue::Hurt,bot.pos+BodyOffset,.7f);
        return;
    }

    bot.alive = false;
    Sound(Cue::Frag,bot.pos+BodyOffset,.85f);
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
    ApplyDamage(health,armor,amount);
    hurtFlash = .18f;
    Sound(health<=0 ? Cue::Frag : amount>=3 ? Cue::LongHurt : Cue::Hurt,player+BodyOffset,.72f);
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
        Sound(Cue::HammerHit,bot.pos+BodyOffset,.85f);
        HitBot(i,3,bot.pos+BodyOffset-push*BodyRadius);
        if(bot.alive) {
            bot.velocity+=push*(5.4f*tuning::SpeedUnit);
            bot.velocity.y=std::max(8.f*tuning::SpeedUnit,bot.velocity.y);
        }
    }
}

void Simulation::Fire()
{
    if(spectator || respawn > 0 || fireCooldown > 0 || !Owns(weapon))
        return;
    if(ammo[weapon] == 0)
    {
        if(weapon != Gun)
        {
            SetMessage("OUT OF AMMO");
            Sound(Cue::NoAmmo,player+BodyOffset,.54f);
            fireCooldown = .2f;
        }
        return;
    }
    if(ammo[weapon] > 0)
        --ammo[weapon];
    attackAge = 0;
    constexpr Cue fireSounds[WeaponCount]={Cue::Swing,Cue::Pop,Cue::Spread,Cue::Lob,Cue::Beam};
    Sound(fireSounds[weapon],player+BodyOffset,.79f);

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
    {
        fireCooldown = .72f;
        // Preserve the short-range reticle despite a low, off-centre hand.
        // Beyond that calibration distance the shot falls in a visible arc.
        const float rise = .5f*tuning::LobGravity*
            std::min(5.f,Len(aimPoint-origin))/tuning::LobSpeed;
        shots.push_back({origin, dir*tuning::LobSpeed + V3{0,rise,0}, 0, 2.f, 0, Grenade, true});
        break;
    }
    case Rifle:
        fireCooldown = .68f;
        CastBeam(origin,dir,tuning::LaserTravel,true);
        break;
    default:
        break;
    }
}

void Simulation::UpdateProjectiles(float dt)
{
    UpdateBeams(dt);
    for(Projectile& p : shots)
    {
        // Break parabolic sweeps into short chords even on long frames.
        float left=dt;
        while(left>0 && p.life<p.fuse)
        {
            const float step = std::min({left,p.fuse-p.life,.01f});
            left -= step;
            const V3 gravity{0, p.explosive ? -tuning::LobGravity : 0.f, 0};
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
        }
        if(p.life >= p.fuse && p.explosive)
            Explode(p.pos);
    }
    std::erase_if(shots, [](const Projectile& p) { return p.life >= p.fuse; });
}

} // namespace tee
