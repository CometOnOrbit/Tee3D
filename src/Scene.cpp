#include "Game.h"

namespace tee {

void App::DrawScene()
{
    r.Begin();

    // Deliberately a single broad, level test surface. No walls, ramps, cover,
    // scenery or elevation: this is the Tee combat equivalent of a Roblox
    // baseplate, with only a very faint scale grid to communicate distance.
    const float baseplate[] = {.25f, .29f, .32f, 1};
    const float grid[] = {.29f, .33f, .36f, 1};
    r.Draw(r.cube, r.Obj({0, -.20f, 0}, {400, .4f, 400}), baseplate);
    for(int i = -190; i <= 190; i += 10)
    {
        const float* color = (i % 50 == 0) ? grid : baseplate;
        float width = (i % 50 == 0) ? .045f : .018f;
        r.Draw(r.cube, r.Obj({float(i), .006f, 0}, {width, .012f, 390}), color);
        r.Draw(r.cube, r.Obj({0, .006f, float(i)}, {390, .012f, width}), color);
    }

    // Vanilla red/blue teams. Bots are intentionally stationary target dummies;
    // their delayed respawn is handled by the game simulation.
    const float teamColors[2][4] = {
        {.91f, .20f, .23f, 1},
        {.17f, .42f, .94f, 1}
    };
    for(const Bot& bot : bots)
    {
        if(!bot.alive)
            continue;
        const float* color = teamColors[bot.color % 2];
        DrawTee(bot.pos, bot.yaw, color, false, true);
    }

    // Keep the local Tee aligned with the crosshair in third person. In first
    // person the body is hidden by DrawTee and only the held weapon is rendered.
    const float playerColor[] = {.89f, .89f, .89f, 1};
    if(respawn <= 0)
    {
        DrawTee(player, yaw, playerColor, true);
        if(firstPerson)
            DrawWeapon(camEye + aimDir * 1.05f + V3{0, -.75f, 0}, camYaw, weapon, playerColor);
    }

    // Teeworlds pickups float just above the surface and remain the only
    // interactable props on the otherwise empty plate.
    for(const Pickup& pickup : pickups)
    {
        if(!pickup.visible)
            continue;
        const float bob = std::sin(time * 2.4f + pickup.pos.x) * .12f;
        const V3 at = pickup.pos + V3{0, .75f + bob, 0};
        if(pickup.type == PickupType::WeaponItem)
        {
            DrawWeapon(at, 0, pickup.weapon, playerColor);
        }
        else if(pickup.type == PickupType::HealthItem)
        {
            r.Draw(r.sphere, r.Obj(at, {.55f, .55f, .55f}), {.9f, .18f, .2f, 1});
            r.Draw(r.cube, r.Obj(at, {.13f, .48f, .14f}), {1, .95f, .88f, 1});
            r.Draw(r.cube, r.Obj(at, {.48f, .13f, .14f}), {1, .95f, .88f, 1});
        }
        else
        {
            r.Draw(r.sphere, r.Obj(at, {.55f, .55f, .55f}), {.18f, .53f, .91f, 1});
            r.Draw(r.cube, r.Obj(at + V3{0, .10f, 0}, {.72f, .10f, .28f}), {.72f, .86f, .98f, 1});
        }
    }

    for(const Projectile& projectile : shots)
    {
        const float* color = projectile.owner > 0 ? teamColors[(projectile.owner - 1) % 2] : playerColor;
        if(projectile.weapon == Grenade)
            r.Draw(r.sphere, r.Obj(projectile.pos, {.36f, .36f, .36f}), {.25f, .82f, .42f, 1});
        else
            r.Draw(r.sphere, r.Obj(projectile.pos, {.16f, .16f, .16f}), color);
    }

    for(const Beam& beam : beams)
    {
        const V3 delta = beam.b - beam.a;
        const M4 world = Mul(
            Mul(Scale(.055f, .055f, Len(delta)), AlignZ(delta)),
            Translate((beam.a + beam.b) * .5f));
        r.Draw(r.cube, world, {.32f, .92f, 1, 1});
    }

    if(hook)
    {
        const V3 start = player + V3{0, 1.0f, 0};
        const V3 delta = hookPoint - start;
        const M4 world = Mul(
            Mul(Scale(.045f, .045f, Len(delta)), AlignZ(delta)),
            Translate(start + delta * .5f));
        r.Draw(r.cube, world, {.86f, .91f, .84f, 1});
        r.Draw(r.sphere, r.Obj(hookPoint, {.22f, .22f, .22f}), {.95f, .72f, .22f, 1});
    }

    DrawHUD();
    r.FlushUI();
    r.Present();
}

} // namespace tee
