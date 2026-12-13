#pragma once
#include "Common.h"
namespace tee {
struct Box { V3 center, half; };
struct Bot { V3 pos,vel; float yaw{},health{5},respawn{},shot{1.2f},wander{2}; int color{}; bool alive{true}; };
enum Weapon { Hammer=0, Gun, Shotgun, Grenade, Rifle, WeaponCount };
enum class PickupType { WeaponItem, HealthItem, ArmorItem };
struct Projectile { V3 pos,vel; float life{},fuse{}; int owner{}; Weapon weapon{Gun}; bool explosive{}; };
struct Beam { V3 a,b; float life{.12f}; };
struct Pickup { Weapon weapon; V3 pos; float timer{}; bool visible{true}; PickupType type{PickupType::WeaponItem}; };
}
