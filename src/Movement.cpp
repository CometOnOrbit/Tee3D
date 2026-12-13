#include "Simulation.h"
#include "Tuning.h"

namespace tee {
namespace {

void Accelerate(V3 &velocity, V3 wish, bool grounded, float dt)
{
    const float decay = tuning::Retention(grounded,dt);
    const V3 horizontal{velocity.x,0,velocity.z};
    V3 result = horizontal*decay;
    if(LenSq(wish)>.001f) {
        // Only cap new acceleration, not velocity carried from a prior
        // jump, hook or blast. Steering damps the perpendicular component.
        const float limit = grounded ? tuning::GroundSpeed : tuning::AirSpeed;
        const float accel = grounded ? tuning::GroundAcceleration : tuning::AirAcceleration;
        const float along = Dot(horizontal,wish);
        const float steer = along+std::clamp(limit-along,0.f,accel*dt);
        result += wish*(steer-along*decay);
    }
    velocity.x = std::abs(result.x)>.001f ? result.x : 0;
    velocity.z = std::abs(result.z)>.001f ? result.z : 0;
}

} // namespace

void Simulation::ResolveBodies(float previousY)
{
    constexpr float diameter = BodyRadius * 2;
    grounded = player.y <= 0;
    if(grounded)
        player.y = 0;
    for(const Bot& bot : bots)
    {
        if(!bot.alive)
            continue;
        const V3 offset{player.x - bot.pos.x, 0, player.z - bot.pos.z};
        const float distance = Len(offset);
        const float top = bot.pos.y + diameter;
        if(distance >= diameter || player.y >= top || bot.pos.y-player.y >= diameter)
            continue;
        if(previousY >= top && distance < BodyRadius)
        {
            player.y = top;
            grounded = true;
            continue;
        }
        const float height = player.y - bot.pos.y;
        const float clearance = std::sqrt(std::max(0.f, diameter * diameter - height * height));
        if(distance >= clearance)
            continue;
        const V3 normal = distance > .001f ? offset / distance : Right();
        player += normal * (clearance - distance);
        velocity += normal * std::max(0.f, -Dot(velocity, normal));
    }
    if(grounded)
    {
        velocity.y = 0;
        doubleJump = true;
    }
    constexpr float limit = PlateHalfSize - 2;
    player.x = std::clamp(player.x, -limit, limit);
    player.z = std::clamp(player.z, -limit, limit);
}

void Simulation::MovePlayer(float dt)
{
    if(inputFrame.keysPressed[VK_SPACE] && (grounded || doubleJump)) {
        velocity.y = grounded ? tuning::Jump : tuning::AirJump;
        doubleJump = grounded;
        grounded = false;
    }
    const auto& k = inputFrame.keysDown;
    const V3 ahead{std::sin(yaw), 0, -std::cos(yaw)};
    const V3 wish = Normalize(ahead*float(k['W']-k['S']) + Right()*float(k['D']-k['A']));
    const V3 before = player;
    // Subdivide long frames. Input edges are consumed above, once, and
    // friction is a fractional power of the reference 20ms time step.
    const int steps = std::max(1,int(std::ceil(dt*200)));
    const float step = dt/steps;
    for(int i=0;i<steps;++i) {
        const float previousY = player.y;
        Accelerate(velocity,wish,grounded,step);
        velocity.y -= tuning::Gravity*step;
        UpdateHook(step);
        MoveTargets(step);
        player += tuning::Displacement(velocity,step);
        ResolveBodies(previousY);
    }
    if(grounded)
        stride=std::fmod(stride+std::hypot(player.x-before.x,player.z-before.z)*1.45f,2*PI);
    if(hook.Attached() && hook.anchor>=0) {
        const Bot &b=bots[hook.anchor];
        hook.point=b.pos+BodyOffset+Normalize(player-b.pos)*BodyRadius;
    }
}

} // namespace tee
