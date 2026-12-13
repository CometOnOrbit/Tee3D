#include "../src/Simulation.h"

#include <cstdio>
#include <cstdlib>

namespace {
using namespace tee;

// Unlike assert(), these checks also run in a Release build.
#define CHECK(condition) do { if(!(condition)) { \
    std::fprintf(stderr, "line %d: %s\n", __LINE__, #condition); std::exit(1); \
} } while(false)

constexpr float Tick = 1.f / 120;

void Tap(Simulation& s, int key)
{
    s.inputFrame.keysPressed[key] = true;
    s.Step(Tick);
    s.inputFrame.keysPressed[key] = false;
}

void CameraAndControls()
{
    Simulation s;
    s.InitWorld();
    CHECK(!s.firstPerson && s.weapon == Hammer);
    CHECK(s.bots.size() == 4 && s.pickups.size() >= 5);
    const V3 target = s.bots.front().pos + s.BodyOffset;
    const V3 local = s.player + s.BodyOffset - s.camEye;
    const V3 up = Cross(s.Right(), s.aimDir);
    const float y = .5f - Dot(local, up) / (Dot(local, s.aimDir) * 2 * std::tan(28 * PI / 180));
    CHECK(.68f < y && y < .72f);
    CHECK(Len(s.aimPoint - target) < .001f);
    for(int i = 0; i < 16; ++i)
    {
        Tap(s, VK_F5);
        CHECK(s.firstPerson == (i % 2 == 0));
        CHECK(Len(s.aimPoint - target) < .001f);
    }
    Tap(s, VK_ADD);
    CHECK(Len(s.aimPoint - target) < .001f);
    for(int key : {'A', 'D'})
    {
        s.InitWorld();
        s.inputFrame.keysDown[key] = true;
        for(int i = 0; i < 30; ++i)
            s.Step(Tick);
        CHECK(s.yaw == 0 && s.player.z == 0 && s.stride > 0);
        CHECK(key == 'D' ? s.player.x > 0 : s.player.x < 0);
        const M4 view = LookAt(s.camEye, s.camTarget, {0, 1, 0});
        CHECK(view.m[0][0] > .999f);
    }
    s.inputFrame.mouseDx = 37;
    s.Step(Tick);
    CHECK(s.yaw > 0 && s.aimDir.x > 0 && s.WorldAim().x > 0);
    s.inputFrame = {};
    Tap(s, VK_SPACE);
    Tap(s, VK_SPACE);
    CHECK(!s.grounded && !s.doubleJump);
    for(int i = 0; i < 160; ++i)
        s.Step(Tick);
    CHECK(s.grounded && s.doubleJump && s.player.y == 0);
}

void StaticTargetsAndFeedback()
{
    Simulation s;
    s.InitWorld();
    const auto spawn = s.bots;
    for(int i = 0; i < 300; ++i)
        s.Step(Tick);
    CHECK(s.shots.empty() && s.health == 10);
    s.Select(Gun);
    s.Fire();
    CHECK(s.attackAge == 0 && s.ammo[Gun] == 9);
    for(int i = 0; i < 36; ++i)
        s.Step(Tick);
    CHECK(s.bots[0].health == 9 && s.hitConfirm > 0 && s.bots[0].hitFlash > 0);
    for(int i = 0; i < 30; ++i)
        s.Step(Tick);
    CHECK(s.ammo[Gun] == 10 && s.hitConfirm == 0);
    s.Select(Rifle);
    s.inputFrame.mouseDown[0] = true;
    for(int i = 0; i < 300 && s.bots[0].alive; ++i)
        s.Step(Tick);
    CHECK(!s.bots[0].alive && s.kills == 1 && s.bots[0].respawn == 3);
    s.inputFrame = {};
    for(int i = 0; i < 359; ++i)
        s.Step(Tick);
    CHECK(!s.bots[0].alive);
    s.Step(Tick);
    CHECK(s.bots[0].alive && s.bots[0].health == 10 && s.bots[0].spawnFlash > 0);
    CHECK(!s.effects.empty() && s.effects.back().kind == EffectKind::Spawn);
    for(size_t i = 0; i < s.bots.size(); ++i)
    {
        CHECK(LenSq(s.bots[i].pos - spawn[i].pos) == 0);
        CHECK(s.bots[i].yaw == spawn[i].yaw && s.bots[i].weapon == spawn[i].weapon);
    }
}

void CloseRangeAndPickups()
{
    Simulation s;
    for(int w = Hammer; w < WeaponCount; ++w)
    {
        s.InitWorld();
        s.Select(w);
        if(w == Hammer)
        {
            s.inputFrame.mouseDown[1] = true;
            for(int i = 0; i < 480; ++i)
                s.Step(Tick);
            const float distance = Len(s.player - s.bots[0].pos);
            CHECK(s.hook && distance >= 2 * s.BodyRadius - .001f && distance < 3);
            s.inputFrame = {};
            s.Step(Tick);
            CHECK(!s.hook);
        }
        else if(w == Shotgun)
            Tap(s, VK_F5);
        s.Fire();
        for(int i = 0; i < 100; ++i)
            s.Step(Tick);
        CHECK(s.bots[0].health < 10);
    }
    s.InitWorld();
    for(Pickup& p : s.pickups)
    {
        s.player = p.pos;
        s.health = 7;
        s.Step(Tick);
        CHECK(!p.visible && p.timer > 0);
        if(p.type == PickupType::WeaponItem)
            CHECK(s.weapon == p.weapon && s.ammo[s.weapon] == 10);
        if(p.type == PickupType::ArmorItem)
            CHECK(s.armor > 0);
        if(p.type == PickupType::HealthItem)
            CHECK(s.health == 10);
    }
    s.player = {};
    for(int i = 0; i < 125; ++i)
        s.Step(.1f);
    for(const Pickup& p : s.pickups)
        CHECK(p.visible);
}

} // namespace

int main()
{
    CameraAndControls();
    StaticTargetsAndFeedback();
    CloseRangeAndPickups();
    std::puts("Simulation checks passed");
}
