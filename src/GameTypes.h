#pragma once

#include "Common.h"

namespace tee {

enum Weapon { Hammer = 0, Gun, Shotgun, Grenade, Rifle, WeaponCount };
enum class PickupType { WeaponItem, HealthItem, ArmorItem };
enum class EffectKind { Hit, Frag, Spawn, Burst, Pickup };

// Targets have no controller or velocity. Their pose is also their spawn
// pose; only the timers and life state change when they are hit.
struct Bot {
    V3 pos{};
    float yaw{};
    int color{};
    Weapon weapon{Gun};
    float health{10}, respawn{}, hitFlash{}, spawnFlash{};
    bool alive{true};
};

struct Projectile {
    V3 pos, vel;
    float life{}, fuse{};
    int owner{};
    Weapon weapon{Gun};
    bool explosive{};
};

struct Beam {
    V3 a, b;
    float life{.12f};
};

struct Pickup {
    Weapon weapon;
    V3 pos;
    float timer{};
    bool visible{true};
    PickupType type{PickupType::WeaponItem};
};

struct Effect {
    EffectKind kind;
    V3 pos;
    float age{};
    int team{-1};
};

} // namespace tee
