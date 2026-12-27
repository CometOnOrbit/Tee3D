#include "Game.h"
#include "Localization.h"
#include "Preview.h"
#include "Version.h"
#include "WindowsSession.h"
#include "UserDirectory.h"
#include <fstream>

namespace tee {
App *gApp{};

int RunClassic(HINSTANCE instance,int show)
{
    return session::Run<App,gApp>(instance,show,WindowTitle,
        [] { return i18n::IsEnglish() ? L"Leave the current game and enable Ninslash?" : L"\u7ed3\u675f\u5f53\u524d\u5bf9\u5c40\uff0c\u5f00\u542f Ninslash\uff1f"; },
        [](App &app) {
            app.InitWorld(ArenaId::DM1);
            if(!app.arena.error.empty()) {
                MessageBoxA(nullptr,app.arena.error.c_str(),"Tee 3D - resources/maps",MB_ICONERROR);
                return false;
            }
            if(!session::smokeTest) app.LoadSettings();
            return true;
        }, [](App &app) {
            if(!i18n::Load(app.r.resourceRoot/"languages"/"en.txt"))
                app.console.Notice("Cannot load resources/languages/en.txt; using Chinese text.",true);
            app.start.Open(app);
        });
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int show)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(const auto preview=tee::RunPreviewIfRequested(instance)) return *preview;
    if(std::wstring_view(args)==L"--smoke-modes") {
        session::smokeTest=true;
        for(auto run:{tee::RunClassic,session::RunNinslash,tee::RunClassic}) {
            if(run(instance,SW_HIDE)!=session::ChangeMode) return 5;
        }
        return 0;
    }
    const auto dir=tee::UserDir();
    const auto file=dir/"game-mode.txt";
    std::string mode;
    if(!dir.empty()) std::ifstream(file)>>mode;
    bool mod=mode=="ninslash";
    for(;;) {
        const int result=mod ? session::RunNinslash(instance,show) : tee::RunClassic(instance,show);
        if(result!=session::ChangeMode && result!=0) return result;
        if(result==session::ChangeMode) mod=!mod;
        if(!dir.empty()) std::ofstream(file)<<(mod ? "ninslash" : "classic");
        if(result==0) return 0;
    }
}
