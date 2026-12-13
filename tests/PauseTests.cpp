#include "Game.h"

#include <cstdio>
#include <cstdlib>

// The pause test links the real input/update path but never creates a D3D
// device, renders a frame, shows a window, or takes desktop mouse capture.
void tee::App::DrawScene(bool) {}

namespace {

#define CHECK(condition) do { if(!(condition)) { \
    std::fprintf(stderr,"line %d: %s\n",__LINE__,#condition); std::exit(1); \
} } while(false)

void FrozenScene()
{
    tee::App app;
    app.InitWorld();
    app.Select(tee::Grenade);
    app.Fire();
    app.inputFrame.mouseDown[1]=true;
    app.UpdateInput(.008f);
    CHECK(app.shots.size()==1 && app.hook.Visible());
    const auto shot=app.shots.front();
    const auto hook=app.hook;
    const float time=app.time, cooldown=app.fireCooldown, yaw=app.yaw;
    const auto eye=app.camEye;
    app.inputFrame.keysPressed[VK_ESCAPE]=true;
    app.UpdateInput(.04f);
    CHECK(app.paused && app.time==time);
    app.inputFrame.mouseDx=550;
    app.inputFrame.mouseDown[0]=true;
    app.inputFrame.keysDown['W']=true;
    app.inputFrame.keysPressed[VK_F5]=true;
    app.inputFrame.keysPressed['1']=true;
    for(int i=0;i<240;++i) app.UpdateInput(1.f/60);
    CHECK(app.paused && app.time==time && app.fireCooldown==cooldown);
    CHECK(app.yaw==yaw && tee::LenSq(app.camEye-eye)==0 && !app.firstPerson);
    CHECK(app.weapon==tee::Grenade && app.shots.size()==1 && app.shots.front().life==shot.life);
    CHECK(app.hook.stage==hook.stage && tee::LenSq(app.hook.point-hook.point)==0);
    app.inputFrame.keysPressed[VK_ESCAPE]=true;
    app.UpdateInput(.1f);
    CHECK(!app.paused && app.time==time && app.inputFrame.mouseDx==0);
    app.UpdateInput(.01f);
    CHECK(app.time>time && app.yaw==yaw && !app.inputFrame.mouseDown[0]);
}

void PointerMenu()
{
    tee::App app;
    app.InitWorld();
    app.hwnd=CreateWindowExW(0,L"STATIC",L"Pause check",WS_POPUP|WS_DISABLED,0,0,640,480,
                             nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    CHECK(app.hwnd && app.input.Initialize(app.hwnd) && !app.input.IsActive());
    app.SetPaused(true);
    LRESULT result{};
    auto message=[&](UINT id, WPARAM wp, LPARAM lp=0) {
        app.input.HandleMessage(app.hwnd,id,wp,lp,result);
    };
    // Bringing the window back while paused must not restore mouse capture.
    message(WM_ACTIVATE,WA_ACTIVE);
    CHECK(!app.input.IsActive());
    message(WM_KEYDOWN,'A');
    message(WM_LBUTTONDOWN,0);
    message(WM_KILLFOCUS,0);
    const auto lost=app.input.ConsumeFrame();
    CHECK(!lost.mousePressed[0] && !lost.keysDown['A'] && !lost.keysPressed['A']);
    app.inputFrame.mousePressed[0]=true;
    app.inputFrame.cursorX=app.inputFrame.cursorY=5;
    app.UpdateInput(.1f);
    CHECK(app.paused);
    app.r.width=1440;
    app.r.height=900;
    app.inputFrame.cursorX=720;
    app.inputFrame.cursorY=517;
    app.UpdateInput(.1f);
    MSG close{};
    CHECK(PeekMessageW(&close,app.hwnd,WM_CLOSE,WM_CLOSE,PM_REMOVE));
    app.inputFrame.cursorY=450;
    app.UpdateInput(.1f);
    CHECK(!app.paused && !app.input.IsActive() && !app.inputFrame.mousePressed[0]);
    message(WM_KEYDOWN,'A',LPARAM(1)<<30);
    CHECK(!app.input.ConsumeFrame().keysDown['A']);
    app.input.Shutdown();
    DestroyWindow(app.hwnd);
}

} // namespace

int main()
{
    FrozenScene();
    PointerMenu();
    std::puts("Pause checks passed");
}
