#include "Game.h"

namespace tee {

void App::UpdateCamera()
{
    SyncCamera();
    r.View(camEye, camTarget);
}

void App::UpdateInput(float dt)
{
    if(inputFrame.keysPressed[VK_ESCAPE] && hwnd)
        PostMessageW(hwnd, WM_CLOSE, 0, 0);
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
