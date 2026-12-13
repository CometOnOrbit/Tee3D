#pragma once

#include "Simulation.h"
#include "Renderer.h"

namespace tee {

struct App : Simulation {
    HWND hwnd{};
    Renderer r;
    Input input;
    bool paused{};

    void SetPaused(bool value);
    void UpdatePause();
    void DrawPause();
    void UpdateCamera();
    void UpdateInput(float dt);
    void DrawScene(bool hud = true);
    void DrawHUD();
    void Frame(float dt);
};

extern App* gApp;

} // namespace tee
