#include "Game.h"

namespace tee {

void App::UpdateCamera()
{
    SyncCamera();
    r.View(camEye,camTarget,Cross(Right(),aimDir));
}

void App::UpdateInput(float dt)
{
    // Skip the transition frame too: a click on Resume must never reach play.
    if(paused || inputFrame.keysPressed[VK_ESCAPE]) {
        UpdatePause();
        return;
    }
    if(inputFrame.keysPressed['M']) {
        muted=!muted;
        audio.SetMuted(muted);
        SetMessage(muted ? "SOUND OFF" : "SOUND ON");
    }
    Step(dt);
    for(const auto &event:sounds) {
        const auto mix=Spatialize(event,player+BodyOffset,Right());
        audio.Play(event.cue,mix.volume,mix.pan);
    }
    r.View(camEye,camTarget,Cross(Right(),aimDir));
}

void App::Frame(float dt)
{
    inputFrame = input.ConsumeFrame();
    UpdateInput(std::clamp(dt, 0.0f, .1f));
    DrawScene();
    r.Present();
}

} // namespace tee
