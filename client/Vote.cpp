#include "Game.h"

namespace tee {

void App::SetSpectator(bool value)
{
    if(spectator==value) return;
    if(network.Connected()) {
        network.Command(value ? "observe 1" : "observe 0");
        return;
    }
    spectator=value;
    hook={};
    emotes={};
    attackAge=100;
    velocity={};
    respawn=0;
    if(value) spectatorEye=camEye;
    else {
        SpawnPlayer();
        yaw=arena.startYaw;
        pitch=-.12f;
    }
    UpdateCamera();
}

void App::ChangeMap(ArenaId id)
{
    // Map changes reset world state, but do not let a kicked player rejoin
    // or turn observers back into active players.
    const bool watching=spectator;
    const int mode=ViewMode();
    const auto previousRules=rules;
    const float sens=sensitivity,zoom=cameraDistance;
    const auto roster=std::move(bots);
    InitWorld(id);
    rules=previousRules;
    for(size_t i=0;i<std::min(bots.size(),roster.size());++i) {
        bots[i].kicked=roster[i].kicked;
        bots[i].spectator=roster[i].spectator;
        bots[i].alive=!bots[i].kicked && !bots[i].spectator;
    }
    sensitivity=sens;
    if(zoom!=cameraDistance) ChangeView(false,zoom);
    SetViewMode(mode);
    vote={};
    emotes={};
    menu={};
    SetSpectator(watching);
    UpdateCamera();
}

void App::StartVote(Proposal type,int target)
{
    if(vote.active) return;
    if(type==Proposal::Map) {
        if((target!=int(ArenaId::Baseplate) && target!=int(ArenaId::DM1)) ||
           target==int(arena.id)) return;
    } else {
        if(target<0 || target>=int(bots.size()) || bots[target].kicked ||
           (type==Proposal::Spectate && bots[target].spectator)) return;
    }
    if(network.Connected()) {
        if(type!=Proposal::Map && bots[target].peerId) target=-bots[target].peerId;
        network.Command("propose "+std::to_string(int(type))+" "+std::to_string(target));
    } else vote={true,type,target,15.f};
}

void App::CastVote(bool yes)
{
    if(!vote.active || vote.choice) return;
    if(network.Connected()) {
        network.Command(yes ? "vote 1" : "vote -1");
        return;
    }
    // Local demo: the only human is the single eligible voter, so either
    // answer is decisive. Bots never generate votes on the player's behalf.
    const auto type=vote.type;
    const auto target=vote.target;
    vote={};
    menu.ClearSelection();
    if(!yes) {
        SetMessage("投票未通过");
    } else if(type==Proposal::Map) {
        ChangeMap(ArenaId(target));
        SetMessage(std::string("已切换到 ")+ArenaName(arena.id));
    } else if(target>=0 && target<int(bots.size())) {
        Bot &b=bots[target];
        b.kicked=type==Proposal::Kick;
        b.spectator=!b.kicked;
        b.alive=false;
        b.respawn=0;
        b.velocity={};
        if(hook.anchor==target) hook.Release();
        SetMessage("机器人 "+std::to_string(target+1)+(b.kicked ? " 已被踢出" : " 已移至旁观"));
        chat.System(message);
    }
}

} // namespace tee
