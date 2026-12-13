#include "Game.h"
#include "PlayerText.h"
#include <fstream>

namespace tee {
namespace {
std::filesystem::path Preferences()
{
    wchar_t base[MAX_PATH]{};
    const auto size=GetEnvironmentVariableW(L"LOCALAPPDATA",base,MAX_PATH);
    if(!size || size>=MAX_PATH) return {};
    return std::filesystem::path(base)/L"Tee3D/settings.txt";
}
}

void App::LoadSettings()
{
    std::ifstream file(Preferences());
    float zoom,fov,sens,gain;
    bool silent,stats;
    if((file>>zoom>>fov>>sens>>gain>>silent>>stats) && zoom>=4.65f && zoom<=11 &&
       fov>=45 && fov<=105 && sens>=.000319f && sens<=.01601f && gain>=0 && gain<=1) {
        cameraDistance=zoom;
        r.SetFov(fov);
        sensitivity=sens;
        volume=gain;
        muted=silent;
        showFps=stats;
        std::string line;
        if(std::getline(file>>std::ws,line)) profile.name=playertext::Name(line);
    }
    if(profile.name.empty()) {
        paused=true;
        profile.Edit();
    }
}

void App::SaveSettings() const
{
    const auto path=Preferences();
    if(path.empty()) return;
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(),error);
    if(!error) std::ofstream(path)<<cameraDistance<<' '<<r.fovDegrees<<' '<<sensitivity
                                 <<' '<<volume<<' '<<muted<<' '<<showFps<<'\n'<<profile.name<<'\n';
}
} // namespace tee
