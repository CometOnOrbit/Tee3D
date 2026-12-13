#include "Game.h"
#include "Showcase.h"
#include "Audio.h"
#include "Version.h"

#include <cstdio>
#include <fstream>

namespace tee {
namespace {

// Simulate at 120 Hz. The resulting images can be inspected individually
// or played at 30 fps for 1/4 speed. Nothing is captured from the desktop.
constexpr float Tick=1.f/120;

// Only the event timestamps are stretched. The individual recordings still
// play at their original pitch, even if rendering takes longer than real time.
struct Soundtrack {
    static constexpr size_t Rate=48000, Fps=30;
    std::vector<float> stereo;

    explicit Soundtrack(int frames) : stereo(size_t(frames)*Rate/Fps*2) {}

    void Add(int frame, const audio::Sample &sample, SoundMix mix)
    {
        const auto [left,right]=audio::Gains(mix.volume,mix.pan);
        const size_t first=size_t(frame)*Rate/Fps;
        const auto &src=sample.mono;
        for(size_t i=first;i<stereo.size()/2;++i) {
            const size_t elapsed=(i-first)*sample.rate;
            const size_t j=elapsed/Rate;
            if(j>=src.size()) break;
            const float t=float(elapsed%Rate)/float(Rate);
            const float value=std::lerp(float(src[j]),float(src[std::min(j+1,src.size()-1)]),t);
            stereo[2*i]+=left*value;
            stereo[2*i+1]+=right*value;
        }
    }

    bool Save(const std::filesystem::path &file) const
    {
        // Leave headroom for AAC when a hit, voice and blast overlap. Never
        // normalize a quiet clip up to full volume.
        float peak=0;
        for(float s:stereo) peak=std::max(peak,std::abs(s));
        if(peak<1) return false;
        const float gain=std::min(1.f,30000.f/peak);
        std::vector<int16_t> pcm(stereo.size());
        for(size_t i=0;i<pcm.size();++i)
            pcm[i]=int16_t(std::lround(stereo[i]*gain));
        std::ofstream out(file,std::ios::binary);
        out.write(reinterpret_cast<const char *>(pcm.data()),std::streamsize(pcm.size()*sizeof(int16_t)));
        out.close();
        return bool(out);
    }
};

struct Recorder {
    App &app;
    const std::filesystem::path &folder;
    std::ostream &log;
    audio::Bank bank{};

    void Reset(Weapon item, size_t targets=0)
    {
        app.InitWorld();
        app.GrantAll();
        app.pickups.clear();
        app.bots.resize(targets);
        app.Select(item);
        app.UpdateCamera();
    }

    template<typename Action>
    HRESULT Take(const char *clip, int frames, Action action)
    {
        Soundtrack track(frames);
        char path[64];
        for(int i=0;i<frames;++i) {
            const bool hud=action(i);
            // Follow the actual render view, including the side-on replays.
            const V3 listener=LenSq(app.r.eye-app.camEye)<.0001f ?
                app.player+Simulation::BodyOffset : app.r.eye;
            for(const SoundEvent &sound:app.sounds) {
                const auto *sample=bank.Next(sound.cue);
                log<<clip<<"["<<std::dec<<i<<"]: "<<audio::Name(sound.cue)<<'\n';
                if(!sample) {
                    log<<"Missing recording in resources/audio"<<std::endl;
                    return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
                }
                track.Add(i,*sample,Spatialize(sound,listener,app.r.cameraRight));
            }
            app.DrawScene(hud);
            if(std::string_view(clip)=="dm1" && i<76) {
                const float alpha=std::clamp((76-i)/16.f,0.f,1.f);
                const float white[]={1,1,1,alpha},gold[]={1,.84f,.42f,alpha};
                app.r.Label(44,598,48,"TEE 3D",white,2);
                app.r.Label(46,654,23,std::string(Version)+"     /     DM1",gold,1.5f);
                app.r.FlushUI();
            }
            std::snprintf(path,sizeof(path),"%s-%04d.png",clip,i);
            const HRESULT hr=app.r.SaveFrame(folder/path);
            if(FAILED(hr)) {
                log<<path<<": "<<std::hex<<hr<<std::endl;
                return hr;
            }
        }
        if(!track.Save(folder/(std::string(clip)+".s16le"))) {
            log<<clip<<": silent mix or failed to write audio"<<std::endl;
            return E_FAIL;
        }
        log<<clip<<": "<<std::dec<<frames<<" frames"<<std::endl;
        return S_OK;
    }

    HRESULT Bridge()
    {
        app.InitWorld(ArenaId::DM1);
        return Take("dm1",135,[&](int frame) {
            app.inputFrame={};
            app.inputFrame.keysPressed[VK_SPACE]=frame==82;
            app.inputFrame.mousePressed[0]=frame==97;
            app.UpdateInput(Tick);
            if(frame>=80) return true;
            const float t=frame/80.f;
            const float ease=t*t*(3-2*t);
            const V3 eye=Lerp({28,42,68},app.camEye,ease);
            const V3 focus=Lerp({0,18,0},app.camEye+app.aimDir*10,ease);
            app.r.View(eye,focus);
            return false;
        });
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
                    app.GrantAll();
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
    app.profile.name="星河";
    const auto count=record.bank.Load(app.r.resourceRoot/"audio");
    log<<"Audio bank: "<<std::dec<<count<<" samples"<<std::endl;
    if(!count) return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
    HRESULT hr=app.r.Resize(1280,720);
    if(SUCCEEDED(hr)) hr=record.Bridge();
    if(SUCCEEDED(hr)) hr=record.Blast();
    if(SUCCEEDED(hr)) hr=record.Laser();
    if(SUCCEEDED(hr)) hr=record.Swing();
    if(SUCCEEDED(hr)) hr=record.Chain();
    return hr;
}

} // namespace tee
