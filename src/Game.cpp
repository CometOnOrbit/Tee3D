#include "Game.h"

namespace tee {

void App::UpdateCamera()
{
    SyncCamera();
    r.View(camEye, camTarget);
}

void App::UpdateInput(float dt)
{
    // Skip the transition frame too: a click on Resume must never reach play.
    if(paused || inputFrame.keysPressed[VK_ESCAPE]) {
        UpdatePause();
        return;
    }
    Step(dt);
    r.View(camEye, camTarget);
}

void App::Frame(float dt)
{
    inputFrame = input.ConsumeFrame();
    UpdateInput(std::clamp(dt, 0.0f, .1f));
    DrawScene();
    r.Present();
}

} // namespace tee
