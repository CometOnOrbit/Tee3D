#include "Game.h"
#include "PlayerText.h"
#include <fstream>
#include <cstdio>
#include <cstdlib>

void tee::App::DrawScene(bool) {}
#define CHECK(condition) do { if(!(condition)) { \
    std::fprintf(stderr,"ProfileTests line %d: %s\n",__LINE__,#condition); std::exit(1); \
} } while(false)

using namespace tee;
int main()
{
    namespace fs=std::filesystem;
    using namespace playertext;
    const auto root=fs::temp_directory_path()/("Tee3D-Profile-"+std::to_string(GetCurrentProcessId()));
    CHECK(fs::create_directory(root));
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",root.c_str()));
    CHECK(SetEnvironmentVariableW(L"APPDATA",root.c_str()));
    CHECK(Name("  小明  A  ")=="小明  A");
    CHECK(Name("　 \u200b").empty() && Name("bad\nname").empty());
    CHECK(Decode("ff",48).empty() && Decode("e1",48).empty() && Decode("c080",48).empty());
    CHECK(Decode(Encode("Test 中文"),48)=="Test 中文");
    CHECK(Name("0123456789abcdefg")=="0123456789abcdef");
    CHECK(Letters(Name("零一二三四五六七八九零一二三四五六七八九"))==16);
    fs::create_directories(root/"DDNet");
    auto cfg=root/"DDNet/settings_ddnet.cfg";
    std::ofstream(cfg)<<"\xef\xbb\xbfplayer_name \"旧昵称\"\n"
                      <<"dummy_name \"not mine\"\nbind t something\n"
                      <<"player_name \"小明 \\\"A\\\"\"\nplayer_name_other \"ignore\"\n";
    CHECK(Profile::ReadConfig(cfg)=="小明 \"A\"");
    std::ofstream(root/"settings.cfg")<<"player_name Tee\n";
    CHECK(Profile::ReadConfig(root/"settings.cfg")=="Tee");
    App a;
    a.InitWorld();
    a.LoadSettings();
    CHECK(a.paused && a.profile.open);
    a.inputFrame.keysPressed[VK_RETURN]=true;
    a.UpdateInput(.01f);
    CHECK(a.profile.open && a.paused);
    a.inputFrame={};
    a.inputFrame.text="  我的 昵称 ";
    a.inputFrame.keysPressed[VK_RETURN]=true;
    a.UpdateInput(.01f);
    CHECK(!a.profile.open && !a.paused && a.profile.name=="我的 昵称");
    App b;
    b.InitWorld();
    b.LoadSettings();
    CHECK(!b.profile.open && !b.paused && b.profile.name=="我的 昵称");
    b.SetPaused(true);
    b.profile.Edit();
    b.inputFrame.text="另一个名字";
    b.inputFrame.keysPressed[VK_RETURN]=true;
    b.UpdateInput(.01f);
    CHECK(!b.profile.open && b.paused && b.profile.name=="另一个名字");
    b.ReceiveNames("1:"+Encode("远方") + " 2:"+Encode("Player B"));
    CHECK(b.PeerName(1)=="远方" && b.PeerName(2)=="Player B");
    b.ReceiveNames("2:"+Encode("新玩家"));
    CHECK(b.PeerName(1)=="玩家 #1" && b.PeerName(2)=="新玩家");
    fs::remove(root/"Tee3D/settings.txt");
    fs::remove(root/"Tee3D");
    fs::remove(root/"settings.cfg");
    fs::remove(cfg);
    fs::remove(root/"DDNet");
    fs::remove(root);
    std::puts("Profile checks passed");
}
