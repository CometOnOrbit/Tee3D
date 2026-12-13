#include "Game.h"
#include "Transport.h"
#include <cstdio>
#include <fstream>
#include <thread>

void tee::App::DrawScene(bool) {}
using namespace tee;
int main(int argc,char**argv)
{
    const bool full=argc==2 && std::string_view(argv[1])=="--private-check";
    App a,b;
    a.InitWorld();
    b.InitWorld();
    a.profile.name="测试 A";
    b.profile.name="测试 B";
    a.ConnectRoom();
    auto spin=[&](auto condition,int n=550){
        for(int i=0;i<n;++i) {
            a.UpdateInput(.01f);
            b.UpdateInput(.01f);
            if(condition()) return true;
            Sleep(10);
        }
        std::fprintf(stderr,"Client A: %s id %d; B: %s id %d\n",std::string(a.network.Status()).c_str(),a.network.Id(),
                     std::string(b.network.Status()).c_str(),b.network.Id());
        return false;
    };
    if(!spin([&]{return a.network.Connected();},1200)) return 1;
    b.ConnectRoom();
    if(!spin([&]{return b.network.Connected() && a.bots.at(3+b.network.Id()).alive;},1200)) return 2;
    const int id=a.network.Id(),peer=b.network.Id();
    if(!spin([&]{return a.network.Ack() && b.network.Ack() &&
        a.PeerName(peer)==b.profile.name && b.PeerName(id)==a.profile.name;})) return 18;
    if(a.Owns(Grenade) || b.Owns(Rifle)) return 19;
    std::puts("Names, prediction acknowledgements and spawn inventory passed.");
    int occupied=1;
    for(const auto &bot:a.bots) if(bot.peerId && !bot.kicked) ++occupied;
    std::printf("TLS: room #%d + #%d, total %d; map %s; TCP RTT %d ms\n",id,peer,occupied,ArenaName(a.arena.id),a.network.Ping());
    const auto start=a.player;
    a.inputFrame.keysDown['D']=true;
    a.UpdateInput(.01f);
    if(Len(a.player-start)<.00001f) return 20;
    if(!spin([&]{return Len(b.bots.at(3+id).pos-start)>.7f && Len(a.player-start)>.7f;})) return 3;
    a.inputFrame={};
    if(full && occupied==2) {
        {
            Transport observer;
            std::string line;
            if(!observer.Connect("127.0.0.1",21451) || !observer.Receive(line)) return 14;
            a.inputFrame.keysPressed['T']=true;
            a.UpdateInput(.01f);
            a.inputFrame.text="你好";
            a.inputFrame.keysPressed[VK_RETURN]=true;
            a.UpdateInput(.01f);
            bool received=false;
            for(int n=0;n<100 && observer.Receive(line);++n) {
                a.UpdateInput(.01f);
                b.UpdateInput(.01f);
                if(line.substr(0,line.find('\n')).find("chat "+std::to_string(id)+" e4bda0e5a5bd")!=line.npos) {
                    received=true;
                    break;
                }
            }
            if(!received) return 15;
            std::puts("T key and Chinese chat broadcast passed.");
        }
        // Explicit, opt-in test only on the owner's empty room.
        a.AdminCommand("give","all");
        const float t=a.time;
        if(!spin([&]{return a.time>t+.27f;}) || a.armor==10) return 4;
        wchar_t base[MAX_PATH]{};
        GetEnvironmentVariableW(L"LOCALAPPDATA",base,MAX_PATH);
        std::ifstream input(std::filesystem::path(base)/L"Tee3D/Admin/RCON.txt");
        std::string auth,password;
        if(!(input>>auth>>password)) return 5;
        a.SetConsole(true);
        a.inputFrame.text=auth+" "+password;
        a.inputFrame.keysPressed[VK_RETURN]=true;
        a.UpdateInput(.01f);
        a.inputFrame.text="give all";
        a.inputFrame.keysPressed[VK_RETURN]=true;
        a.UpdateInput(.01f);
        a.SetConsole(false);
        if(!spin([&]{return a.armor==10 && a.Owns(Grenade);} )) return 6;
        a.StartVote(Proposal::Map,0);
        if(!spin([&]{return a.vote.active && b.vote.active && a.vote.total==2;})) return 7;
        b.CastVote(true);
        if(!spin([&]{return a.vote.yes==1 && b.vote.choice==1;})) return 8;
        a.AdminCommand("force_vote","yes");
        if(!spin([&]{return a.arena.id==ArenaId::Baseplate && b.arena.id==ArenaId::Baseplate;})) return 9;
        b.SetSpectator(true);
        if(!spin([&]{return b.spectator && a.bots.at(3+peer).spectator;})) return 10;
        for(int n=0;n<5;++n) {
            b.inputFrame.keysPressed[VK_RIGHT]=true;
            b.UpdateInput(.01f);
            b.inputFrame={};
            if(b.following==3+id) break;
        }
        if(b.following!=3+id) return 16;
        b.inputFrame.keysPressed[VK_F5]=true;
        b.UpdateInput(.01f);
        b.inputFrame={};
        if(Len(b.camEye-b.bots[b.following].pos)>1.3f) return 17;
        std::puts("Spectator first-person follow passed.");
        a.AdminCommand("kick",std::to_string(peer));
        if(!spin([&]{return !b.network.Connected() && a.bots.at(3+peer).kicked;})) return 11;
        a.AdminCommand("map","dm1");
        if(!spin([&]{return a.arena.id==ArenaId::DM1;})) return 12;
        std::puts("Live admin boundary, vote, change map, spectate, kick passed.");
    }
    a.DisconnectRoom();
    b.DisconnectRoom();
    if(a.arena.id!=ArenaId::Baseplate || a.localAdmin || a.bots.size()!=4) return 13;
    Sleep(160);
    std::puts("Real network movement and offline restore passed.");
}
