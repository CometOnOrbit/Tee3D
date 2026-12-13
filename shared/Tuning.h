#pragma once

#include "Common.h"

namespace tee::tuning {

// Convert a flat game's visual reference scale to a 3D world in seconds.
// Use the visible 41px disc, not the entire transparent 64px atlas cell.
constexpr float UnitsPerPixel = 1.72f / 41.f;
constexpr float TickRate = 50;
constexpr float SpeedUnit = UnitsPerPixel * TickRate;
constexpr float AccelUnit = SpeedUnit * TickRate;

constexpr float GroundSpeed = 10 * SpeedUnit;
constexpr float GroundAcceleration = 2 * AccelUnit;
constexpr float GroundRetention = .50f;
constexpr float AirSpeed = 5 * SpeedUnit;
constexpr float AirAcceleration = 1.5f * AccelUnit;
constexpr float AirRetention = .95f;
constexpr float Jump = 13.2f * SpeedUnit;
constexpr float AirJump = 12 * SpeedUnit;
constexpr float Gravity = .5f * AccelUnit;
constexpr float HookReach = 380 * UnitsPerPixel;
constexpr float HookSpeed = 80 * SpeedUnit;
constexpr float HookPlayerTime = 60.f/TickRate;
constexpr float PullAccel = 3 * AccelUnit;
constexpr float PullSpeed = 15 * SpeedUnit;
constexpr float LobSpeed = 1000 * UnitsPerPixel;
constexpr float LobGravity = 1400 * UnitsPerPixel;
constexpr float BlastRadius = 135 * UnitsPerPixel;
constexpr float BlastCore = 48 * UnitsPerPixel;
constexpr float BlastImpulse = 12 * SpeedUnit;
constexpr float LaserTravel = 800 * UnitsPerPixel;
constexpr float LaserDamage = 5;
constexpr float BounceTime = .15f;
constexpr float BeamFade = .23f;
constexpr float BurstTime = .9f;

inline float Retention(bool grounded, float dt) {
    return std::pow(grounded ? GroundRetention : AirRetention,dt*TickRate);
}
inline V3 Displacement(V3 velocity, float dt) {
    // Compress horizontal travel beyond running speed, not stored momentum.
    constexpr float threshold = 550 * UnitsPerPixel, range = 2000 * UnitsPerPixel;
    const float excess = std::max(0.f, Len(velocity)-threshold);
    const float distance = dt*std::pow(1.4f,-excess/range);
    return {velocity.x*distance, velocity.y*dt, velocity.z*distance};
}

} // namespace tee::tuning
