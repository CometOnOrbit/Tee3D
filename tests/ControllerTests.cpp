#include "../server/Controller.h"
#include "Protocol.h"
#include "PlayerText.h"
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace {
using namespace tee;

#define CHECK(condition) do { if(!(condition)) { \
    std::fprintf(stderr,"ControllerTests line %d: %s\n",__LINE__,#condition); std::exit(1); \
} } while(false)

constexpr std::string_view Idle="i 0 0 0 -1 0 0 6.75";
bool Verify(std::string_view p) { return p=="unit-test"; }

struct State {
    int map{},type{},target{},yes{},no{},total{},choice{};
    uint32_t ack{};
    float remaining{};
    std::string notice;
    Simulation game;
};

State Read(Controller &c,int id)
{
    State state;
    const auto data=c.Frame(id);
    const auto end=data.find('\n');
    CHECK(end!=data.npos && data.size()<=65536);
    std::istringstream header(data.substr(0,end));
    CHECK(header>>state.map>>state.type>>state.target>>state.remaining>>
          state.yes>>state.no>>state.total>>state.choice);
    CHECK(header.get()==' ');
    std::getline(header,state.notice);
    wire::Reader reader{std::string_view(data).substr(end+1)};
    wire::Transfer(reader,state.game);
    if(!reader.data.empty()) wire::PredictionState(reader,state.game,state.ack);
    CHECK(reader.data.empty());
    return state;
}

void Advance(Controller &c,int ticks)
{
    for(int i=0;i<ticks;++i) {
        if(i%40==0)
            for(int id=1;id<=Room::MaxUsers;++id)
                if(!c.Kicked(id)) c.Command(id,Idle);
        c.Tick();
    }
}

void Names()
{
    Controller c(Verify);
    CHECK(c.Join()==1 && c.Join()==2);
    c.Command(1,"name 0a");
    CHECK(Read(c,1).notice.empty());
    const auto nick=playertext::Encode("小明 1");
    c.Command(1,"name "+nick);
    CHECK(Read(c,1).notice=="names 1:"+nick);
    CHECK(Read(c,2).notice.empty()); // Legacy viewer.
    c.Command(2,"name 42");
    CHECK(Read(c,1).notice=="names 1:"+nick+" 2:42");
    CHECK(Read(c,2).notice=="names 1:"+nick+" 2:42");
    c.Leave(1);
    CHECK(Read(c,2).notice=="names 2:42");
}

void Privileges()
{
    int calls=0;
    Controller c([&](std::string_view p){ ++calls; return Verify(p); });
    CHECK(c.Join()==1 && c.Join()==2);
    for(auto line:{"give all","kick 2","force_vote yes","map baseplate","reset","respawn"}) {
        c.Command(1,line);
        CHECK(Read(c,1).notice.starts_with("Admin only."));
    }
    CHECK(!c.Kicked(2) && Read(c,1).map==1 && Read(c,1).game.armor==0);
    c.Command(1,"rcon_auth wrong");
    CHECK(Read(c,1).notice=="RCON rejected.");
    c.Command(1,"rcon_auth unit-test");
    CHECK(Read(c,1).notice.starts_with("Please wait") && calls==1);
    Advance(c,100);
    c.Command(1,"rcon_auth unit-test");
    CHECK(Read(c,1).notice=="RCON authenticated." && calls==2);
    c.Command(1,"give all");
    CHECK(Read(c,1).game.armor==10 && Read(c,2).game.armor==0);
    c.Command(2,"kick 1");
    CHECK(!c.Kicked(1));
    c.Command(1,"kick 101");
    CHECK(Read(c,1).game.bots[0].kicked);
    c.Command(1,"map baseplate");
    CHECK(Read(c,1).map==0 && Read(c,2).game.bots[0].kicked);
    c.Command(1,"reset");
    CHECK(!Read(c,1).game.bots[0].kicked);
    c.Command(1,"kick 2");
    CHECK(c.Kicked(2) && c.Frame(2).empty());
    CHECK(c.Join()==3); // Do not recycle a slot until Leave.
    c.Leave(2);
    CHECK(c.Join()==2);
    c.Command(1,"rcon_logout");
    c.Command(1,"kick 2");
    CHECK(!c.Kicked(2));
    c.Leave(1);
    CHECK(c.Join()==1);
    c.Command(1,"kick 2");
    CHECK(!c.Kicked(2) && Read(c,1).notice.starts_with("Admin only."));
}

void Ballots()
{
    Controller c(Verify);
    CHECK(c.Join()==1 && c.Join()==2);
    for(auto bad:{"propose 0 1","propose 1 -1","propose 1 -9","propose 1 -2147483648",
                   "propose 2 4","propose 1 5x","propose 9 1"}) {
        c.Command(1,bad);
        CHECK(Read(c,1).total==0);
    }
    c.Command(1,"propose 0 0");
    CHECK(c.Join()==3);
    const auto late=Read(c,3);
    CHECK(late.total==2 && late.choice==2 && late.remaining==15);
    c.Command(3,"vote 1");
    c.Command(1,"vote 1");
    c.Command(1,"vote -1");
    c.Command(1,"force_vote yes");
    const auto pending=Read(c,1);
    CHECK(pending.yes==1 && !pending.no && pending.choice==1 && pending.map==1);
    c.Command(2,"vote 1");
    CHECK(Read(c,3).map==0 && Read(c,2).notice=="Vote passed.");
    c.Command(1,"propose 1 3");
    CHECK(!Read(c,1).total); // Per-initiator cooldown.
    c.Command(2,"propose 2 -3");
    c.Command(1,"vote 1");
    c.Command(2,"vote 1");
    CHECK(Read(c,3).game.spectator);
    c.Command(3,"observe 0");
    CHECK(Read(c,3).game.spectator);
    Advance(c,500);
    c.Command(3,"observe 0");
    CHECK(!Read(c,3).game.spectator);
    c.Command(2,"propose 1 0");
    c.Command(1,"vote -1");
    c.Command(2,"vote -1");
    CHECK(!Read(c,1).game.bots[0].kicked && !Read(c,1).total);
    c.Command(3,"propose 1 -1");
    c.Leave(1);
    CHECK(Read(c,3).total==0);
    CHECK(c.Join()==1);
    c.Command(1,"propose 2 2");
    Advance(c,750);
    CHECK(!Read(c,2).total && !Read(c,2).game.bots[2].spectator);
    c.Command(2,"rcon_auth unit-test");
    c.Command(1,"propose 1 -3");
    c.Command(2,"force_vote no");
    CHECK(!Read(c,2).total && !c.Kicked(3));
    c.Command(3,"propose 2 2");
    c.Command(2,"force_vote yes");
    CHECK(Read(c,1).game.bots[2].spectator);
}

void ChatBroadcast()
{
    Controller c(Verify);
    CHECK(c.Join()==1 && c.Join()==2);
    for(auto bad:{"chat","chat 4","chat Z0","chat 41 42","chat 00","chat 0a","chat 0D",
                  "chat 7F","chat C280","chat E280A8","chat C080","chat e4bd","chat 80",
                  "chat E08080","chat EDA080","chat F4908080","chat F5808080"}) {
        c.Command(1,bad);
        CHECK(Read(c,2).notice.empty());
    }
    c.Command(1,"chat "+std::string(242,'4'));
    c.Command(1,"chat e4bda0e5a5bd");
    CHECK(Read(c,1).notice=="chat 1 e4bda0e5a5bd");
    CHECK(Read(c,2).notice=="chat 1 e4bda0e5a5bd");
    c.Command(2,"chat F09F9880");
    CHECK(Read(c,1).notice=="chat 2 F09F9880");
    Advance(c,34);
    c.Command(1,"chat 41");
    CHECK(Read(c,1).notice.empty());
    c.Tick();
    c.Command(1,"chat "+std::string(240,'4'));
    const auto frame=c.Frame(1);
    CHECK(frame.find('\n')<300 && frame.find("chat 1 "+std::string(240,'4'))!=frame.npos);
}

void DeltaFrames()
{
    wire::SnapshotDelta encoder,decoder;
    std::string full(65536,'0');
    for(int n=0;n<32;++n) {
        for(int i=1+n;i<65536;i+=100+n) full[i]=char(n);
        full[65535]=char(n);
        full.replace(44,630,630,char(255-n));
        auto packet=encoder.Encode(full);
        CHECK(packet.size()<=full.size());
        CHECK(decoder.Decode(packet) && packet==full);
    }
    for(auto invalid:{std::string("\xd1xx"),std::string("\xd1xxx")}) {
        wire::SnapshotDelta empty;
        CHECK(!empty.Decode(invalid));
    }
    Controller c(Verify);
    CHECK(c.Join()==1 && c.Join()==2);
    c.Command(1,"i delta1");
    wire::SnapshotDelta state;
    auto first=c.Frame(1);
    CHECK(first.front()=='1' && state.Decode(first));
    c.Tick();
    auto patch=c.Frame(1);
    CHECK(patch.size()<first.size()/4 && state.Decode(patch) && first!=patch);
    CHECK(c.Frame(2).front()=='1');
    c.Leave(1);
    CHECK(c.Join()==1 && c.Frame(1).front()=='1');
}

void PredictionAck()
{
    Controller c(Verify);
    CHECK(c.Join()==1 && c.Join()==2);
    const auto start=Read(c,1);
    CHECK(!start.ack);
    c.Command(1,"i 8 5 0 -1 0 0 6.75 1");
    CHECK(!Read(c,1).ack); // Received, but not yet simulated.
    c.Tick();
    const auto moved=Read(c,1);
    CHECK(moved.ack==1 && moved.game.player.x>start.game.player.x);
    CHECK(moved.game.weapon==Hammer && !moved.game.Owns(Rifle));
    CHECK(!Read(c,2).ack); // Legacy peers get unchanged snapshots.

    c.Command(1,"i 320 0 0 -1 0 0 6.75 2");
    c.Command(1,"i 0 0 0 -1 1 0 6.75 2"); // Duplicate.
    c.Command(1,"i 0 0 0 -1 1 0 6.75 1"); // Stale.
    c.Command(1,"i 0 0 0 -1 4 0 6.75 3"); // Invalid yaw.
    CHECK(Read(c,1).ack==1);
    c.Tick();
    const auto jumped=Read(c,1);
    CHECK(jumped.ack==2 && jumped.game.yaw==0 && !jumped.game.grounded);
    CHECK(jumped.game.hook.Visible() && jumped.game.hook.travel>0);
    CHECK(jumped.game.hook.direction.z<-.9f);
    c.Command(1,"i 0 0 0 -1 0 0 6.75 3");
    c.Command(1,"i 0 0 0 -1 0 0 6.75 4");
    c.Tick();
    CHECK(Read(c,1).ack==4);
}

void ControlsAndLimits()
{
    Controller c(Verify);
    for(int id=1;id<=Room::MaxUsers;++id) CHECK(c.Join()==id);
    CHECK(c.Join()==0);
    c.Command(1,"i 576 2 1 5 1.25 -0.2 6.75");
    c.Command(1,"i 0 0 1 -1 1.25 -0.2 6.75");
    c.Command(1,"i 0 5 1 -1 nan 0 6.75");
    c.Command(1,"i 0 5 1 -1 4 0 6.75");
    c.Command(1,"i 2048 5 1 -1 0 0 6.75");
    c.Tick();
    const auto s=Read(c,1);
    CHECK(s.game.yaw==1.25f && s.game.weapon==Gun && s.game.ammo[Gun]==9);
    CHECK(!s.game.grounded && s.game.doubleJump);
    CHECK(Read(c,2).game.bots[4].emote==5);
    c.Tick();
    CHECK(Read(c,1).game.doubleJump);
    for(int i=0;i<160;++i) c.Command(8,Idle);
    CHECK(!c.Kicked(8));
    c.Command(8,Idle);
    CHECK(c.Kicked(8));
    c.Command(7,"observe 1\ngive all");
    CHECK(c.Kicked(7));
    c.Command(6,std::string(513,'X'));
    CHECK(c.Kicked(6));
    for(int i=0;i<401;++i) c.Tick();
    CHECK(c.Kicked(1) && c.Kicked(5));
    for(int id=1;id<=Room::MaxUsers;++id) c.Leave(id);
    CHECK(c.Join()==1 && Read(c,1).map==1 && Read(c,1).game.time==0);
}
} // namespace

int main()
{
    Privileges();
    Names();
    Ballots();
    ChatBroadcast();
    PredictionAck();
    DeltaFrames();
    ControlsAndLimits();
    std::puts("Room controller checks passed");
}
