#pragma once
#include "Simulation.h"
#include <bit>
#include <type_traits>

// Room v1 uses little-endian scalars only; never send a native struct,
// compiler padding, host pointers, input text or simulation internals.
namespace tee::wire {
static_assert(std::endian::native==std::endian::little && sizeof(int)==4 && sizeof(float)==4);
struct Writer {
    std::string data;
    template<class T> void Value(T &v) {
        static_assert(std::is_arithmetic_v<T> || std::is_enum_v<T>);
        data.append(reinterpret_cast<const char*>(&v),sizeof(T));
    }
};
struct Reader {
    std::string_view data;
    struct Invalid {};
    template<class T> void Value(T &v) {
        if(data.size()<sizeof(T)) throw Invalid{};
        if constexpr(std::is_same_v<T,bool>) {
            if(unsigned(data[0])>1) throw Invalid{};
        }
        std::memcpy(&v,data.data(),sizeof(T));
        data.remove_prefix(sizeof(T));
        if constexpr(std::is_same_v<T,float>) if(!std::isfinite(v)) throw Invalid{};
    }
};

template<class IO> void Transfer(IO &io,Simulation &s)
{
    auto fields=[&](auto &...v) { (io.Value(v),...); };
    auto vec=[&](V3 &p){ fields(p.x,p.y,p.z); };
    auto list=[&](auto &values,int limit,auto encode) {
        int count=int(values.size());
        fields(count);
        if(count<0 || count>limit) throw Reader::Invalid{};
        values.resize(count);
        for(auto &v:values) encode(v);
    };
    fields(s.time,s.spectator,s.yaw,s.pitch,s.grounded,s.doubleJump,s.health,s.armor,
           s.fireCooldown,s.hurtFlash,s.respawn,s.attackAge,s.hitConfirm,s.stride,
           s.hammerFromLeft,s.kills,s.weapon);
    if(s.weapon<0 || s.weapon>=WeaponCount) throw Reader::Invalid{};
    vec(s.player); vec(s.velocity); vec(s.arena.spawn); vec(s.spectatorEye);
    for(auto &n:s.ammo) fields(n);
    fields(s.hook.stage,s.hook.anchor); vec(s.hook.point);
    list(s.bots,12,[&](Bot &b){
        vec(b.pos); vec(b.velocity);
        fields(b.yaw,b.color,b.weapon,b.health,b.respawn,b.hitFlash,b.spawnFlash,
               b.alive,b.kicked,b.spectator,b.peerId,b.pitch,b.attackAge,b.stride,
               b.hammerFromLeft,b.hooking,b.emote);
        if(b.weapon<0 || b.weapon>=WeaponCount || b.color<0 || b.color>1) throw Reader::Invalid{};
        vec(b.hookPoint);
    });
    list(s.pickups,64,[&](Pickup &p){
        fields(p.weapon,p.visible,p.type); vec(p.pos);
        if(p.weapon<0 || p.weapon>=WeaponCount) throw Reader::Invalid{};
    });
    list(s.shots,256,[&](Projectile &p){
        fields(p.weapon,p.explosive,p.life); vec(p.pos); vec(p.vel);
        if(p.weapon<0 || p.weapon>=WeaponCount) throw Reader::Invalid{};
    });
    list(s.beams,64,[&](Beam &b){ vec(b.a); vec(b.b); fields(b.age,b.reflects); });
    list(s.effects,512,[&](Effect &e){fields(e.kind,e.age,e.team); vec(e.pos);});
    list(s.sounds,256,[&](SoundEvent &e){
        fields(e.cue,e.gain); vec(e.point);
        if(int(e.cue)<0 || e.cue>=Cue::Count) throw Reader::Invalid{};
    });
}

// Only peers that send input sequence numbers opt into this trailer.
template<class IO> void PredictionState(IO &io,Simulation &s,uint32_t &sequence)
{
    io.Value(sequence);
    auto &hook=s.hook;
    io.Value(hook.direction.x); io.Value(hook.direction.y); io.Value(hook.direction.z);
    io.Value(hook.travel); io.Value(hook.cable); io.Value(hook.attachedTime);
}
} // namespace tee::wire
