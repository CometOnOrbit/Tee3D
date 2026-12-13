#include "Simulation.h"

namespace tee {

void Simulation::UpdateHook(float dt)
{
    constexpr float reach = 24.f, outwardSpeed = 63.f, returnSpeed = 89.f;
    using Stage = HookLine::Stage;
    const bool held = inputFrame.mouseDown[1];
    const V3 center = player+BodyOffset;
    if(!held) {
        if(hook.stage==Stage::Spent) hook = {};
        hook.Release();
    } else if(hook.stage==Stage::Idle) {
        hook.stage = Stage::Flying;
        hook.point = center;
        hook.direction = WorldAim();
    }
    if(!hook.Visible()) return;

    if(hook.stage==Stage::Returning) {
        const V3 back = center-hook.point;
        if(Len(back)<=returnSpeed*dt+BodyRadius) {
            hook = {};
            if(held) hook.stage=Stage::Spent;
        } else {
            hook.point += Normalize(back)*(returnSpeed*dt);
        }
        return;
    }

    // Only the launch samples aim. Mouse motion afterwards does not drag
    // the travelling tip, or the already anchored end, around the scene.
    if(hook.stage==Stage::Flying) {
        const float step = std::min(reach-hook.travel,outwardSpeed*dt);
        const Contact hit = Trace(hook.point,hook.direction,step);
        hook.point += hook.direction*hit.distance;
        hook.travel += hit.distance;
        if(hit.bot>=0 || hit.floor) {
            hook.stage = Stage::Attached;
            hook.anchor = hit.bot;
            hook.cable = Len(hook.point-center);
        } else if(hook.travel>=reach-.0001f) {
            hook.Release();
        }
        return;
    }

    const V3 offset = hook.point-center;
    const float distance = Len(offset);
    if(distance>reach+6 || (hook.anchor>=0 && !bots[hook.anchor].alive)) {
        hook.Release();
        return;
    }
    // Only the local character is pulled. A dummy never moves.
    hook.cable = std::max(1.35f,hook.cable-16*dt);
    if(distance > hook.cable)
        velocity += Normalize(offset)*(48*dt);
}

} // namespace tee
