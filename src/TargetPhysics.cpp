#include "Simulation.h"
#include "Tuning.h"

namespace tee {
namespace {

struct Ball {
    V3 &p, &v;
};

void ConstrainPlate(Ball b)
{
    if(b.p.y<=0) {
        b.p.y=0;
        b.v.y=std::max(0.f,b.v.y);
    }
    auto clamp=[](float &pos,float &vel) {
        constexpr float edge=Simulation::PlateHalfSize-2;
        if(std::abs(pos)<=edge) return;
        pos=std::clamp(pos,-edge,edge);
        if(pos*vel>0) vel=0;
    };
    clamp(b.p.x,b.v.x);
    clamp(b.p.z,b.v.z);
}

void Separate(Ball a,Ball b)
{
    constexpr float diameter=2*Simulation::BodyRadius;
    const V3 delta=a.p-b.p;
    if(LenSq(delta)>=diameter*diameter) return;
    const float distance=Len(delta);
    V3 n=distance>.0001f ? delta/distance : V3{1,0,0};
    // A perfectly vertical stack has no preferred downhill direction. Give
    // the upper sphere a slight sideways escape rather than a flat platform.
    const float offset=std::hypot(n.x,n.z);
    if(offset<.16f) {
        V3 roll=offset>.0001f ? V3{n.x,0,n.z}/offset : V3{1,0,0};
        n=Normalize(roll*.16f+V3{0,n.y,0});
    }

    // Equal mass, except that a grounded ball can't absorb any further
    // downward displacement. Never turn the contact into a jump surface.
    V3 pushA=n, pushB=n;
    if(a.p.y<=0 && n.y<0) pushA.y=0;
    if(b.p.y<=0 && n.y>0) pushB.y=0;
    const float invMass=1.f/Dot(n,pushA+pushB);
    const float gap=(diameter-distance)*invMass;
    a.p+=pushA*gap;
    b.p+=-pushB*gap;
    const float approach=Dot(b.v-a.v,n);
    if(approach>0) {
        const float rebound=approach>3.f ? .10f*(1-std::abs(n.y)) : 0.f;
        const float impulse=approach*(1+rebound)*invMass;
        a.v+=pushA*impulse;
        b.v+=-pushB*impulse;
    }
}

} // namespace

void Simulation::MoveTargets(float dt)
{
    for(size_t i=0;i<bots.size();++i) {
        Bot &b=bots[i];
        if(!b.alive || (b.pos.y<=0 && LenSq(b.velocity)==0)) continue;
        const bool tethered=hook.Attached() && hook.anchor==int(i);
        const bool onPlate=b.pos.y<=0 && b.velocity.y<=0;
        const float damping=tethered ? 1.f : tuning::Retention(onPlate,dt);
        b.velocity.x*=damping;
        b.velocity.z*=damping;
        if(!onPlate) b.velocity.y-=tuning::Gravity*dt;
        b.pos+=tuning::Displacement(b.velocity,dt);
        if(LenSq(b.velocity)<.00015f) b.velocity={};
    }
}

void Simulation::ResolveBodies()
{
    const bool local=respawn<=0;
    // A chained group needs multiple passes to propagate contact instead
    // of projecting the first character through its next neighbour.
    for(int pass=0;pass<8;++pass) {
        if(local) ConstrainPlate({player,velocity});
        for(int i=0;i<int(bots.size());++i) {
            Bot &b=bots[i];
            if(!b.alive) continue;
            const Ball ball{b.pos,b.velocity};
            ConstrainPlate(ball);
            if(local) Separate({player,velocity},ball);
            for(int j=0;j<i;++j) {
                Bot &other=bots[j];
                if(other.alive) Separate({other.pos,other.velocity},ball);
            }
        }
    }
    for(auto &b:bots)
        if(b.alive) ConstrainPlate({b.pos,b.velocity});
    if(!local) return;
    ConstrainPlate({player,velocity});
    grounded=player.y<=0 && velocity.y<=0;
    if(grounded) doubleJump=true;
}

} // namespace tee
