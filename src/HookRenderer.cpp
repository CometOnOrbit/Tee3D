#include "Art.h"

namespace tee::art {

V3 HookHand(const Actor &actor)
{
    const V3 side{std::cos(actor.heading),0,std::sin(actor.heading)};
    const V3 center = actor.at + Simulation::BodyOffset;
    const V3 toward = Normalize(actor.hookPoint-center);
    // Keep the wrist outside the body when turning away from an anchor.
    const V3 reach = Normalize(toward*.44f-side*.89f+Up*.15f);
    return center+reach*1.045f;
}

namespace {

struct Projected {
    float u,v,z;
};

Projected Project(const Renderer &r, V3 p)
{
    const V3 d = p-r.eye;
    const float depth = Dot(d,r.cameraForward);
    return {Dot(d,r.cameraRight)/depth,Dot(d,r.cameraUp)/depth,depth};
}

void Chain(Renderer &r, V3 from, V3 tip)
{
    // The old "world-space quad per step" collapsed into a grey line when
    // viewed along the chain. Lay links from the tip back to the hand in
    // projected space instead. Unproject every link at its own depth so
    // another target, the hand and the floor still occlude it correctly.
    const float a = Dot(from-r.eye,r.cameraForward);
    const float b = Dot(tip-r.eye,r.cameraForward);
    if(a<.14f) return;
    bool headVisible = b>=.14f;
    if(!headVisible)
        tip = Lerp(from,tip,(a-.14f)/(a-b));

    const Projected hand = Project(r,from);
    const Projected head = Project(r,tip);
    const float dx = head.u-hand.u, dy = head.v-hand.v;
    const float distance = std::hypot(dx,dy);
    if(distance<.002f) return;

    const V3 x = (r.cameraRight*dx+r.cameraUp*dy)/distance;
    const V3 y = (r.cameraUp*dx-r.cameraRight*dy)/distance;
    const V3 ray = r.cameraForward + r.cameraRight*head.u + r.cameraUp*head.v;
    auto depth = [&](float along) {
        const float t = std::clamp(along/distance,0.f,1.f);
        return 1.f/((1-t)/head.z + t/hand.z);
    };
    auto linkSize = [](float z) {
        // Maintain a readable silhouette even at maximum range, without
        // making the first-person wrist a screen-filling close-up.
        return std::clamp(.385f/z,.0165f,.037f);
    };
    auto draw = [&](std::string_view cell, float along, float w, float h) {
        const float z = depth(along);
        Picture(r,cell,r.eye+(ray-x*along)*z,x*(w*z),y*(h*z));
    };

    const float headSize = std::min(linkSize(head.z)*1.23f,distance*.56f);
    float covered = 0;
    if(headVisible) {
        // Short, broad, dark-edged arrow. Its point, not its midpoint,
        // terminates on the contacted surface.
        draw("hook_head",headSize*.735f,headSize*1.5f,headSize);
        covered = headSize*1.27f;
    }
    for(int n=0; n<160 && covered<distance; ++n) {
        const float len = linkSize(depth(covered));
        const float step = std::min(len,distance-covered);
        if(step<len*.08f) break;
        draw("hook_chain",covered+step*.5f,step*1.065f,len);
        covered += step;
    }
}

} // namespace

void DrawHook(Renderer &r, const Actor &actor)
{
    if(!actor.hooking) return;
    const V3 hand = actor.firstPerson ?
        r.eye+r.cameraForward*.66f-r.cameraRight*.294f-r.cameraUp*.203f :
        HookHand(actor);
    V3 tip = actor.hookPoint;
    if(tip.y<.015f) tip.y=.015f;
    if(LenSq(tip-(actor.at+Simulation::BodyOffset))>.68f)
        Chain(r,hand,tip);
    if(actor.firstPerson)
        Oval(r,hand,{.082f,.073f,.084f},Sand.hands,.007f);
}
} // namespace tee::art
