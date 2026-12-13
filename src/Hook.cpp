#include "Simulation.h"
#include "Tuning.h"

namespace tee {

void Simulation::UpdateHook(float dt)
{
    constexpr float reach = tuning::HookReach, outwardSpeed = tuning::HookSpeed, returnSpeed = 112.f;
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
            Sound(hit.bot>=0 ? Cue::HookPlayer : Cue::HookPlate,hook.point,.88f);
            hook.attachedTime = 0;
            hook.anchor = hit.bot;
            hook.cable = Len(hook.point-center);
        } else if(hook.travel>=reach-.0001f) {
            // Reaching maximum length in empty space is not a collision
            // with a no-hook tile. Launch, flight and retraction are silent.
            hook.Release();
        }
        return;
    }

    if(hook.anchor>=0) {
        // Only body attachments time out. Holding a spent hook doesn't
        // launch it again: the player must release and press once more.
        hook.attachedTime+=dt;
        if(hook.attachedTime+1.e-5f>=tuning::HookPlayerTime ||
           hook.anchor>=int(bots.size())) {
            hook.Release();
            return;
        }
        Bot &target=bots[hook.anchor];
        const V3 toPlayer=player-target.pos;
        const float distance=Len(toPlayer);
        if(!target.alive || distance>reach+6) {
            hook.Release();
            return;
        }
        const V3 direction=Normalize(toPlayer);
        hook.point=target.pos+BodyOffset+direction*BodyRadius;
        // Take up slack firmly at range and brake before contacting the
        // player. Running sideways with the button down drags the target.
        const float closing=std::max(0.f,distance-1.96f);
        const float pull=tuning::PullAccel*(distance/reach);
        const float desired=std::min(tuning::PullSpeed,closing*8.f);
        const float current=Dot(target.velocity,direction);
        const float impulse=std::clamp(desired-current,-tuning::PullAccel*dt,1.5f*pull*dt);
        const V3 lateral=target.velocity-direction*current;
        target.velocity+=direction*impulse-lateral*(1-std::exp(-9.f*dt));
        if(closing>0)
            velocity+=-direction*(pull*.25f*dt);
        return;
    }

    const V3 offset = hook.point-center;
    const float distance = Len(offset);
    if(distance>reach+6) {
        hook.Release();
        return;
    }
    // A patch of ground, unlike a character, is immovable.
    hook.cable = std::max(1.35f,hook.cable-tuning::PullSpeed*dt);
    if(distance > hook.cable) {
        V3 pull = Normalize(offset)*(tuning::PullAccel*dt);
        if(pull.y<0) pull.y*=.30f;
        V3 result=velocity+pull;
        if(Len(result)<tuning::PullSpeed || LenSq(result)<LenSq(velocity)) velocity=result;
    }
}

} // namespace tee
