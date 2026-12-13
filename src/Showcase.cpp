#include "Game.h"
#include "Showcase.h"

#include <cstdio>
#include <ostream>

namespace tee {
namespace {

// Simulate at 120 Hz. The resulting images can be inspected individually
// or played at 30 fps for 1/4 speed. Nothing is captured from the desktop.
constexpr float Tick=1.f/120;

struct Recorder {
    App &app;
    const std::filesystem::path &folder;
    std::ostream &log;

    void Reset(Weapon item, size_t targets=0)
    {
        app.InitWorld();
        app.pickups.clear();
        app.bots.resize(targets);
        app.Select(item);
        app.UpdateCamera();
    }

    template<typename Action>
    HRESULT Take(const char *clip, int frames, Action action)
    {
        char path[64];
        for(int i=0;i<frames;++i) {
            const bool hud=action(i);
            app.DrawScene(hud);
            std::snprintf(path,sizeof(path),"%s-%04d.png",clip,i);
            const HRESULT hr=app.r.SaveFrame(folder/path);
            if(FAILED(hr)) {
                log<<path<<": "<<std::hex<<hr<<std::endl;
                return hr;
            }
        }
        log<<clip<<": "<<std::dec<<frames<<" frames"<<std::endl;
        return S_OK;
    }

    HRESULT Swing()
    {
        constexpr int duration=111;
        return Take("hammer",duration*2,[&](int frame) {
            const int i=frame%duration;
            if(i==0) Reset(Hammer);
            app.inputFrame.mouseDown[0]=i>=12 && i<72;
            app.UpdateInput(Tick);
            if(frame<duration) app.r.View({1.5f,3.96f,5.1f},{0,1.13f,0});
            else app.r.View({-2.65f,2.40f,-5.04f},{0,1.16f,0});
            return false;
        });
    }

    HRESULT Chain()
    {
        constexpr int duration=82;
        return Take("hook",duration*2,[&](int frame) {
            const int i=frame%duration;
            if(i==0) Reset(Hammer,1);
            app.inputFrame.mouseDown[1]=i>=9 && i<=47;
            app.UpdateInput(Tick);
            if(frame<duration) {
                const V3 at=(app.bots[0].pos+app.player)*.5f;
                app.r.View(at+V3{-8.25f,2.78f,1.35f},at+Simulation::BodyOffset);
            }
            return frame>=duration;
        });
    }

    HRESULT Blast()
    {
        constexpr int duration=141;
        return Take("blast",duration*2,[&](int frame) {
            const int i=frame%duration;
            if(i==0) {
                if(frame==0) {
                    app.InitWorld();
                    app.Select(Grenade);
                } else {
                    Reset(Grenade,2);
                    app.pitch=-.37f;
                    app.UpdateCamera();
                    // Put the empty patch between the targets, not under
                    // either one. Both then move via the real radial force.
                    const V3 at=app.aimPoint;
                    const V3 offset{-1.36f,0,1.78f};
                    app.bots[0].pos=app.bots[0].spawn=at-offset;
                    app.bots[1].pos=app.bots[1].spawn=at+offset;
                    app.bots[0].yaw=PI-.17f;
                    app.bots[1].yaw=1.99f;
                }
            }
            app.inputFrame.mousePressed[0]=i==12;
            app.UpdateInput(Tick);
            if(frame>=duration) app.r.View({9.5f,5.7f,-.2f},{0,1.28f,-6.6f});
            return frame<duration;
        });
    }

    HRESULT Laser()
    {
        constexpr int duration=69;
        return Take("laser",duration*2,[&](int frame) {
            const int i=frame%duration;
            if(i==0) {
                Reset(Rifle,1);
                app.pitch=-.44f;
                app.bots[0].pos=app.bots[0].spawn={-1.14f,0,-12.05f};
            }
            app.inputFrame.mousePressed[0]=i==12;
            app.UpdateInput(Tick);
            if(frame>=duration) app.r.View({10.55f,2.86f,-6.1f},{0,1.17f,-6.1f});
            return frame<duration;
        });
    }
};

} // namespace

HRESULT RecordMotion(App &app, const std::filesystem::path &folder, std::ostream &log)
{
    Recorder record{app,folder,log};
    HRESULT hr=app.r.Resize(1280,720);
    if(SUCCEEDED(hr)) hr=record.Blast();
    if(SUCCEEDED(hr)) hr=record.Laser();
    if(SUCCEEDED(hr)) hr=record.Swing();
    if(SUCCEEDED(hr)) hr=record.Chain();
    return hr;
}

} // namespace tee
