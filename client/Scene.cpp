#include "Game.h"
#include "Art.h"

namespace tee {

void App::DrawScene(bool hud)
{
    using namespace art;
    r.Begin(time);
    const bool plate=arena.id==ArenaId::Baseplate;
    r.DrawBackdrop(plate);
    if(plate) r.Mark(Decal::Spawn,{0,.004f,0},{4.1f,0,0},{0,0,-4.1f},Color::Hex(0xe0e7f3,.88f));
    else DrawLandscape(r,*this);
    DrawShadows(r,*this);
    DrawPickups(r,*this);

    for(const Bot &bot : bots) {
        if(!bot.alive) continue;
        if(spectator && followFirst && following>=0 && &bot==&bots[following]) continue;
        if(spectator && following>=0 && &bot==&bots[following]) {
            if(bodyOpacity<.01f) continue;
            r.ActorOpacity(bodyOpacity);
        }
        // When the camera is outside the player, a target *behind* them
        // may lie directly on the sightline. Fade only that occluder,
        // never a character in front of the player or in a side replay.
        if(!spectator && !firstPerson && respawn<=0 && LenSq(camEye-r.eye)<.0001f) {
            const V3 center=player+BodyOffset;
            const V3 back=Normalize(camEye-center);
            const V3 delta=bot.pos-player;
            const float behind=Dot(delta,back);
            if(behind>0 && behind<Len(camEye-center)+BodyRadius) {
                const float gap=Len(delta-back*behind);
                const float visible=std::clamp((gap-.72f)/1.12f,0.f,1.f);
                if(visible<.08f) continue;
                r.ActorOpacity(visible*visible*(3-2*visible));
            }
        }
        Actor target{};
        target.at = bot.pos;
        target.velocity = bot.velocity;
        target.airborne = !arena.Grounded(bot.pos);
        target.heading = bot.yaw;
        target.look = {std::sin(bot.yaw)*std::cos(bot.pitch),std::sin(bot.pitch),-std::cos(bot.yaw)*std::cos(bot.pitch)};
        target.attackAge=bot.attackAge;
        target.hammerFromLeft=bot.hammerFromLeft;
        target.phase=bot.stride;
        target.hooking=bot.hooking;
        target.hookPoint=bot.hookPoint;
        // This is free-for-all: a seat index isn't a team.
        target.held = bot.weapon;
        target.hurt = bot.hitFlash/.15f;
        target.spawn = bot.spawnFlash/.4f;
        target.clock = time;
        DrawActor(r,target);
        if(target.hooking) DrawHook(r,target);
        r.ActorOpacity(1);
    }

    Actor local{};
    local.at = player;
    local.look = WorldAim();
    local.velocity = velocity;
    local.heading = yaw;
    local.phase = stride;
    local.attackAge = attackAge;
    local.hurt = hurtFlash/.18f;
    local.clock = time;
    local.held = Weapon(weapon);
    local.hammerFromLeft = hammerFromLeft;
    local.airborne = !grounded;
    local.hooking = hook.Visible();
    local.hookPoint = hook.point;
    local.firstPerson = firstPerson;
    if(!spectator && !firstPerson && respawn<=0 && bodyOpacity>.01f) {
        if(LenSq(camEye-r.eye)<.0001f) {
            r.ActorOpacity(bodyOpacity);
        }
        DrawActor(r,local);
        r.ActorOpacity(1);
    }
    const bool observed=spectator && followFirst && following>=0 && following<int(bots.size())
        && bots[following].alive;
    if(observed) {
        const auto &b=bots[following];
        local.at=b.pos;
        local.heading=b.yaw;
        local.look=aimDir;
        local.velocity=b.velocity;
        local.phase=b.stride;
        local.attackAge=b.attackAge;
        local.hammerFromLeft=b.hammerFromLeft;
        local.held=b.weapon;
        local.hooking=b.hooking;
        local.hookPoint=b.hookPoint;
        local.firstPerson=true;
        DrawHook(r,local);
    }
    if(!spectator && respawn<=0) DrawHook(r,local);
    DrawEffects(r,*this);
    if(observed || (!spectator && firstPerson && respawn<=0)) {
        // Draw the same solid props in eye space without clipping them into
        // the floor or a target when the player walks up close.
        r.ClearDepth();
        DrawActor(r,local);
    }

    if(hud && !paused) {
        if(!console.open && !scoreboard && !emotes.open) DrawNameplates();
        DrawHUD();
        DrawVote();
        if(!console.open && !scoreboard) emotes.Draw(r,*this);
        if(!console.open && !scoreboard) chat.Draw(r);
    }
    if(profile.open) profile.Draw(*this);
    else if(console.open) console.Draw(*this);
    else if(paused) DrawPause();
    r.FlushUI();
}

} // namespace tee
