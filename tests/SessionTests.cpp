#include "Game.h"
#include <cstdio>
#include <cstdlib>

void tee::App::DrawScene(bool) {}

#define CHECK(c) do { if(!(c)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#c); std::exit(1); } } while(false)
int main()
{
    using namespace tee;
    App a;
    a.InitWorld(ArenaId::DM1);
    CHECK(!a.network.Connected() && !a.network.Connecting() && !a.localAdmin);
    const float yaw=a.yaw,pitch=a.pitch;
    auto &f=a.inputFrame;
    for(int i=0;i<16;++i) {
        const float angle=2*PI*i/16;
        f={};
        f.keysDown[VK_SHIFT]=true;
        f.mouseDx=int(135*std::sin(angle));
        f.mouseDy=-int(135*std::cos(angle));
        f.mouseDown[0]=f.mouseDown[1]=true;
        a.UpdateInput(.01f);
        CHECK(a.emotes.open && a.emotes.selection==i);
        CHECK(a.yaw==yaw && a.pitch==pitch && !a.hook.Visible() && a.attackAge>1);
        f={};
        a.UpdateInput(.01f);
        CHECK(!a.emotes.open && a.emotes.active==i);
    }
    f.keysDown[VK_SHIFT]=true;
    a.UpdateInput(.01f);
    CHECK(a.emotes.selection==-1);
    a.SetPaused(true);
    CHECK(!a.emotes.open);
    a.SetPaused(false);
    a.SetSpectator(true);
    const auto eye=a.camEye;
    f.keysDown['W']=true;
    f.mouseDown[0]=f.mouseDown[1]=true;
    a.UpdateInput(.06f);
    CHECK(a.spectator && Len(a.camEye-eye)>.8f && !a.hook.Visible() && a.attackAge>1);
    f={};
    f.keysPressed[VK_RIGHT]=true;
    a.UpdateInput(.01f);
    CHECK(a.following==0);
    f={};
    f.keysPressed[VK_F5]=true;
    a.UpdateInput(.01f);
    CHECK(a.followFirst && Len(a.camEye-a.bots[0].pos)<1.3f);
    f={};
    f.mousePressed[1]=true;
    a.UpdateInput(.01f);
    CHECK(a.following==-1);
    f={};
    a.SetSpectator(false);
    CHECK(!a.spectator && Len(a.player-a.arena.spawn)<.01f);
    f.keysPressed['T']=true;
    a.UpdateInput(.01f);
    CHECK(a.chat.open);
    f.text="中文测试";
    f.keysDown['W']=true;
    f.mouseDown[0]=true;
    a.UpdateInput(.05f);
    CHECK(Len(a.player-a.arena.spawn)<.001f && a.attackAge>1);
    f.keysPressed[VK_RETURN]=true;
    a.UpdateInput(.01f);
    CHECK(!a.chat.open && !a.paused);
    a.StartVote(Proposal::Map,1);
    CHECK(!a.vote.active);
    a.StartVote(Proposal::Kick,0);
    f.keysPressed[VK_F4]=true;
    a.UpdateInput(.01f);
    CHECK(!a.vote.active && !a.bots[0].kicked);
    a.StartVote(Proposal::Spectate,1);
    f={};
    f.keysPressed[VK_F3]=true;
    a.UpdateInput(.01f);
    CHECK(!a.bots[1].alive && a.bots[1].spectator);
    a.StartVote(Proposal::Kick,2);
    f={};
    a.SetPaused(true);
    a.UpdateInput(.1f);
    CHECK(a.vote.remaining==15.f);
    a.SetPaused(false);
    for(int i=0;i<160;++i) a.UpdateInput(.1f);
    CHECK(!a.vote.active && !a.bots[2].kicked && !a.bots[1].alive);
    a.StartVote(Proposal::Kick,0);
    a.CastVote(true);
    a.StartVote(Proposal::Map,0);
    a.CastVote(true);
    CHECK(a.arena.id==ArenaId::Baseplate && a.bots[0].kicked && a.bots[1].spectator);
    CHECK(!a.bots[0].alive && !a.bots[1].alive && a.bots[2].alive && a.kills==0);
}
