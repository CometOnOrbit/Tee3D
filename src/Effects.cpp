#include "Art.h"

namespace tee::art {
namespace {

void Hook(Renderer &r, const Simulation &game)
{
    if(!game.hook) return;
    const V3 start = game.firstPerson ?
        r.eye+r.cameraForward*.47f-r.cameraRight*.19f-r.cameraUp*.118f :
        game.player+Simulation::BodyOffset-game.Right()*.60f+game.WorldAim()*.75f;
    const V3 delta = game.hookPoint-start;
    const V3 along = Normalize(delta);
    const float length = Len(delta);
    if(length<.08f) return;

    Rod(r,start,game.hookPoint,.052f,Color::Hex(0x606475),.011f);
    const V3 vertical = Normalize(Cross(r.cameraForward,along));
    if(LenSq(vertical)<.001f) return;
    const int count = std::max(1,int(length/.157f));
    for(int i=0; i<count; ++i) {
        const V3 at = start+delta*((i+.5f)/count)-r.cameraForward*.035f;
        Picture(r,"hook_chain",at,along*.21f,vertical*.16f);
    }
    Picture(r,"hook_head",game.hookPoint-along*.19f,along*.46f,vertical*.23f);
}

void Scatter(Renderer &r, const Effect &effect)
{
    const bool spawn = effect.kind==EffectKind::Spawn;
    const bool pop = effect.kind==EffectKind::Frag;
    const bool burst = effect.kind==EffectKind::Burst;
    const bool impact = effect.kind==EffectKind::Hit;
    const float lifetime = impact ? .27f : .58f;
    const float t = effect.age/lifetime;
    if(t>=1) return;
    const float radius = impact ? .62f : (burst ? 2.27f : 1.32f);
    const int count = impact ? 5 : (pop || burst ? 19 : 11);
    const Color team = Team(effect.team).body;
    const V3 at = effect.pos;
    const V3 x = r.cameraRight, y = r.cameraUp;
    if(!impact) {
        const float ring = radius*(.61f+2*t);
        Color c = burst ? Color::Hex(0xffc244) : Color::Hex(0xfff1b5);
        c.a = (1-t)*(1-t)*.8f;
        r.Mark(Decal::Ring,{at.x,.015f,at.z},{ring,0,0},{0,0,ring},c,.055f-.042f*t);
    }
    if(burst || pop) {
        Color c = burst ? Color::Hex(0xffbf3f) : team;
        c.a = .9f*(1-t);
        r.Mark(Decal::Halo,at,x*(radius*2),y*(radius*2),c);
    }
    for(int k=0;k<count;++k) {
        const float a = k*2.39996f+effect.pos.x;
        const V3 out = x*std::cos(a)+y*std::sin(a);
        const V3 tangent = y*std::cos(a)-x*std::sin(a);
        const float speed = .7f+.3f*std::sin(k*1.43f);
        float reach = radius*(.27f+speed*(2*t-t*t));
        if(spawn) reach = radius*(1.31f-.66f*t);
        V3 p = at+out*reach - r.cameraForward*(impact?.19f:.63f);
        p.y += (spawn ? t*.89f : (.89f*t-1.57f*t*t))*radius;
        if(p.y<.02f) continue;
        const float size = (impact?.26f:.48f)*(.65f+.35f*speed)*(1-.73f*t);
        if((burst || pop) && k%3) {
            const float d = size*(1-t);
            Oval(r,p,{d,d,d},k%2 ? (burst ? Color::Hex(0xff9255) : team) :
                 Mix(team,{},.50f),0,Paint::Flat);
        } else {
            const Decal kind = impact || pop || burst ? Decal::Spark : Decal::Glint;
            const Color c = Color::Hex(k%2 ? 0xffce45 : 0xfff1a6,1-t*t);
            r.Mark(kind,p,out*size,tangent*size,c);
        }
    }
}

} // namespace

void DrawEffects(Renderer &r, const Simulation &game)
{
    Hook(r,game);
    for(const auto &shot : game.shots) {
        V3 p = shot.pos;
        V3 along = Normalize(shot.vel);
        if(shot.explosive) {
            const float a = shot.life*9.f;
            V3 u = r.cameraRight*std::cos(a)+r.cameraUp*std::sin(a);
            V3 v = r.cameraUp*std::cos(a)-r.cameraRight*std::sin(a);
            Picture(r,"weapon_grenade_projectile",p,u*.46f,v*.46f);
        } else {
            Rod(r,p-along*.275f,p,.114f,Color::Hex(0xffdf82),.018f,Paint::Flat);
        }
        for(int j=1;j<=5;++j) {
            if(shot.life<j*.011f) continue;
            const float d = (.115f-.017f*j)*(shot.explosive ? 1.6f : 1.f);
            Oval(r,p-along*(j*.26f+.18f),{d,d,d},Color::Hex(0xf9efce),0,Paint::Flat);
        }
    }
    for(const auto &beam : game.beams) {
        const float d = .106f*(beam.life/.12f);
        Rod(r,beam.a,beam.b,d,Color::Hex(0x9eefff),.015f,Paint::Flat);
        const V3 offset = -r.cameraForward*(d*.36f);
        Rod(r,beam.a+offset,beam.b+offset,d*.51f,{},0,Paint::Flat);
        r.Mark(Decal::Halo,beam.b,r.cameraRight*.85f,r.cameraUp*.85f,Color::Hex(0x4cfbff,.84f));
    }
    for(const Effect &fx : game.effects)
        Scatter(r,fx);
}

} // namespace tee::art
