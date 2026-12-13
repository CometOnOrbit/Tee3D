#include "Game.h"
#include <cstdio>
#include <cstdlib>

void tee::App::DrawScene(bool) {}

#define CHECK(c) do { if(!(c)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#c); std::exit(1); } } while(false)

static void MovementPrediction()
{
    using namespace tee;
    Simulation game;
    game.InitWorld();
    game.bots.clear();
    game.pickups={{Grenade,game.player}};
    game.inputFrame.keysDown['D']=true;
    game.inputFrame.mouseDown[0]=true;
    game.PredictMovement(.01f);
    CHECK(game.player.x>0 && game.time==0 && game.attackAge==100);
    CHECK(!game.Owns(Grenade) && game.pickups[0].visible && game.sounds.empty());

    // A delayed snapshot for the first tick must include the same unacked
    // jump as a direct simulation, without duplicating it once acknowledged.
    Simulation sim[4];
    sim[0].InitWorld();
    sim[0].bots.clear();
    sim[0].pickups.clear();
    Prediction prediction;
    for(uint32_t i=1;i<=3;++i) {
        auto &step=sim[i];
        step=sim[i-1];
        step.inputFrame.keysDown['D']=true;
        step.inputFrame.keysPressed[VK_SPACE]=i==2;
        prediction.Sent({i,i==2 ? 8|64 : 8,step.yaw,step.pitch,step.cameraDistance,false});
        step.Step(.02f);
    }
    for(uint32_t ack=1;ack<=3;++ack) {
        auto s=sim[ack];
        s.yaw=.45f;
        s.pitch=.5f;
        s.firstPerson=true;
        s.cameraDistance=5;
        s.health=4;
        s.inputFrame.text="input";
        s.inputFrame.mouseDx=42;
        s.sounds.clear();
        prediction.Reconcile(s,ack,sim[3].player,sim[3].stride,false);
        CHECK(prediction.pending.size()==3-ack);
        CHECK(Len(s.player-sim[3].player)<.0001f && Len(s.velocity-sim[3].velocity)<.0001f);
        CHECK(!s.grounded && s.doubleJump && s.health==4 && s.time==sim[ack].time);
        CHECK(s.yaw==.45f && s.pitch==.5f && s.firstPerson && s.cameraDistance==5);
        CHECK(s.inputFrame.text=="input" && s.inputFrame.mouseDx==42 && s.sounds.empty());
    }
    for(uint32_t i=4;i<40;++i) prediction.Sent({i,8,0,0,6.75f,false});
    CHECK(prediction.pending.size()==Prediction::MaxSamples);
    const auto old=game.player;
    prediction.Reconcile(game,0,{},0,false);
    CHECK(Len(game.player-old)==0);
    prediction.Reconcile(game,20,{},0,true);
    CHECK(prediction.pending.empty() && Len(game.player-old)==0);
    for(bool observing:{true,false}) {
        game.spectator=observing;
        game.respawn=observing ? 0.f : 1.f;
        prediction.Sent({41,8,0,0,6.75f,false});
        prediction.Reconcile(game,40,{},0,false);
        game.PredictMovement(.02f);
        CHECK(prediction.pending.empty() && Len(game.player-old)==0);
    }
}

int main()
{
    using namespace tee;
    MovementPrediction();
    {
        App view;
        view.InitWorld();
        view.SetSpectator(true);
        view.spectatorEye={0,1.04f,0};
        view.pitch=view.yaw=0;
        view.bots[2].pos={0,0,-4};
        view.inputFrame.mousePressed[0]=true;
        view.UpdateInput(.01f);
        CHECK(view.following==2);
        view.inputFrame={};
        view.inputFrame.wheel=WHEEL_DELTA;
        view.UpdateInput(.01f);
        CHECK(view.cameraDistance<6.75f);
        view.bots[2].alive=false;
        view.bots[2].respawn=1;
        CHECK(view.FollowCamera() && view.following==2);
        view.bots[2].kicked=true;
        CHECK(!view.FollowCamera() && view.following==-1);
    }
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
