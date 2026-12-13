#include "Simulation.h"
#include "Tuning.h"

namespace tee {

void Simulation::MoveTargets(float dt)
{
    const float limit = PlateHalfSize-2;
    for(size_t i=0; i<bots.size(); ++i) {
        Bot &b=bots[i];
        if(!b.alive || (b.pos.y<=0 && LenSq(b.velocity)==0)) continue;
        const bool tethered = hook.Attached() && hook.anchor==int(i);
        const bool onPlate = b.pos.y<=0 && b.velocity.y<=0;
        // A taut cable continues to pull. After release there is only drag.
        const float damping = tethered ? 1.f : tuning::Retention(onPlate,dt);
        b.velocity.x *= damping;
        b.velocity.z *= damping;
        if(!onPlate) b.velocity.y -= tuning::Gravity*dt;
        b.pos += tuning::Displacement(b.velocity,dt);
        if(b.pos.y<=0) {
            b.pos.y = 0;
            b.velocity.y = std::max(b.velocity.y,0.f);
        }
        if(std::abs(b.pos.x)>limit) {
            b.pos.x=std::clamp(b.pos.x,-limit,limit);
            b.velocity.x=0;
        }
        if(std::abs(b.pos.z)>limit) {
            b.pos.z=std::clamp(b.pos.z,-limit,limit);
            b.velocity.z=0;
        }
        if(LenSq(b.velocity)<.00015f) b.velocity={};
    }

    // Project overlapping dummies apart on the plate. Momentum transfers
    // only when they approach each other; resting pairs do not creep.
    constexpr float span = 2*BodyRadius;
    for(size_t i=0;i<bots.size();++i) {
        Bot &a=bots[i];
        if(!a.alive) continue;
        for(size_t j=0;j<i;++j) {
            Bot &b=bots[j];
            V3 delta=a.pos-b.pos;
            if(!b.alive || LenSq(delta)>=span*span) continue;
            const float clearance=std::sqrt(std::max(0.f,span*span-delta.y*delta.y));
            delta.y=0;
            const float d=Len(delta);
            V3 normal = d>.001f ? delta/d : V3{1,0,0};
            V3 separation = normal*((clearance-d)*.5f);
            a.pos+=separation;
            b.pos+=-separation;
            V3 impulse=normal*std::max(0.f,-Dot(a.velocity-b.velocity,normal)*.52f);
            a.velocity+=impulse;
            b.velocity+=-impulse;
        }
    }
}

} // namespace tee
