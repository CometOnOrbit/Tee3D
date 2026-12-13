#include "Art.h"
#include "Motion.h"

namespace tee::art {

void DrawMallet(Renderer &r, const Actor &actor, V3 center, Color hand)
{
    const bool fp=actor.firstPerson;
    const V3 forward=fp ? r.cameraForward : V3{std::sin(actor.heading),0,-std::cos(actor.heading)};
    const V3 right=(fp ? r.cameraRight : Cross(forward,Up))*(actor.hammerFromLeft ? 1.f : -1.f);
    const V3 up=fp ? r.cameraUp : Up;
    auto orient = [&](V3 p) { return right*p.x+up*p.y+forward*p.z; };
    auto sample = [&](float age) { return motion::SampleHammer(age,actor.look.y,fp); };
    const auto pose=sample(actor.attackAge);
    const V3 head=center+orient(pose.Head());
    const V3 tail=center+orient(pose.Tail());
    const V3 palm=center+orient(pose.palm);
    const float s=pose.size;

    // The short, tapered highlight is traced from previous points on the
    // actual curve. It stays behind the head instead of covering the body.
    if(actor.attackAge>.064f && actor.attackAge<.218f) {
        const float strength=std::clamp((actor.attackAge-.064f)*28,0.f,1.f)*
                             std::clamp((.218f-actor.attackAge)*22,0.f,1.f);
        for(float edge : {-.255f,.255f}) {
            auto path = [&](float t) {
                const auto previous = sample(t);
                return center+orient(previous.Head()+previous.across*(s*edge));
            };
            V3 from = path(actor.attackAge);
            for(int i=1;i<=12;++i) {
                const float fraction=float(i)/12.f;
                const V3 to=path(actor.attackAge-fraction*.046f);
                const V3 tangent=to-from;
                const V3 normal=Normalize(Cross(r.cameraForward,tangent));
                const float w=(1-fraction)*.108f*s*strength;
                if(w>.0001f && LenSq(normal)>.1f)
                    r.Mark(Decal::Shadow,(from+to)*.5f,tangent*1.4f,normal*w,
                           Color::Hex(0xfff4bd,(1-fraction)*.86f*strength),.52f);
                from=to;
            }
        }
    }

    Rod(r,tail,head,s*.156f,Color::Hex(0x99612c),s*.029f,Paint::Handle);
    const M4 wood=Mul(Mul(Scale(.685f*s,.685f*s,1.105f*s),
                           AlignZ(orient(pose.across))),Translate(head));
    r.Draw(r.drum,wood,Color::Hex(0xb87b38),s*.04f,Paint::Bark);
    Oval(r,palm,V3{.387f,.356f,.386f}*s,hand,s*.038f);
}

} // namespace tee::art
