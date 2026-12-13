#pragma once

#include "Simulation.h"
#include "Renderer.h"

namespace tee {

struct App : Simulation {
    HWND hwnd{};
    Renderer r;
    Input input;

    void UpdateCamera();
    void UpdateInput(float dt);
    void DrawTee(V3,float,const float*,bool,bool showWeapon=true);
    void DrawWeapon(V3,float,int,const float*);
    void DrawScene();
    void DrawHUD();
    void Frame(float dt);
};

extern App* gApp;

} // namespace tee
