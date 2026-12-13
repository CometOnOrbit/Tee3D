#include "Game.h"
#include "Art.h"

namespace tee {

void App::DrawScene(bool hud)
{
    using namespace art;
    r.Begin(time);
    r.DrawBackdrop();
    r.Mark(Decal::Spawn,{0,.004f,0},{4.1f,0,0},{0,0,-4.1f},Color::Hex(0xe0e7f3,.88f));
    DrawShadows(r,*this);
    DrawPickups(r,*this);

    for(const Bot &bot : bots) {
        if(!bot.alive) continue;
        Actor target{};
        target.at = bot.pos;
        target.velocity = bot.velocity;
        target.airborne = bot.pos.y>.02f;
        target.heading = bot.yaw;
        target.look = {std::sin(bot.yaw),0,-std::cos(bot.yaw)};
        target.team = bot.color;
        target.held = bot.weapon;
        target.hurt = bot.hitFlash/.15f;
        target.spawn = bot.spawnFlash/.4f;
        target.clock = time;
        DrawActor(r,target);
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
    if(!firstPerson && respawn<=0) DrawActor(r,local);
    if(respawn<=0) DrawHook(r,local);
    DrawEffects(r,*this);
    if(firstPerson && respawn<=0) {
        // Draw the same solid props in eye space without clipping them into
        // the floor or a target when the player walks up close.
        r.ClearDepth();
        DrawActor(r,local);
    }

    if(hud) DrawHUD();
    if(paused) DrawPause();
    r.FlushUI();
}

} // namespace tee
