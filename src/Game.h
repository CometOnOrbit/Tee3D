#pragma once
#include "Renderer.h"
#include "Input.h"
namespace tee {
struct App {
    HWND hwnd{}; Renderer r; Input input; InputFrame inputFrame{};
    V3 player{0,0,0},velocity{}; float yaw{},pitch{-.17f},cameraDistance{9},camYaw{},camPitch{-.27f}; bool firstPerson{},grounded{true},doubleJump{true};
    float health{10},armor{},fireCooldown{},hurtFlash{},respawn{}; int kills{},weapon{Gun}; bool owns[WeaponCount]={true,true,false,false,false}; int ammo[WeaponCount]={0,-1,0,0,0};
    bool hook{}; V3 hookPoint{}; float hookLength{}; std::vector<Bot> bots; std::vector<Projectile> shots; std::vector<Pickup> pickups; std::vector<Box> obstacles;
    float time{},fps{},fpsTimer{},fpsFrames{}; bool scoreboard{}; float messageTime{}; std::string message="PICK UP WEAPONS TO ARM YOURSELF";
    V3 aimDir{0,0,-1},camEye{},camTarget{}; std::vector<Beam> beams;
    void InitWorld();
    V3 Forward() const;
    V3 Right() const;
    void UpdateCamera();
    float RayBox(V3 o,V3 d,const Box& b);
    V3 WorldAim() const;
    void SetMessage(std::string s);
    void SpawnPlayer();
    void TakeDamage(float amount);
    void RespawnBot(Bot& b);
    bool Blocked(V3 p);
    void MovePlayer(float dt);
    static const char* WeaponName(Weapon w);
    V3 Muzzle() const;
    void Fire();
    void Explode(V3 at,int owner);
    void UpdateProjectiles(float dt);
    void UpdateBots(float dt);
    void Select(int w);
    void UpdateInput(float dt);
    void DrawTee(V3 pos,float heading,const float* color,bool playerModel,bool showWeapon=true);
    void DrawWeapon(V3 root,float heading,int w,const float* tint);
    void DrawScene();
    void DrawHUD();
    void Frame(float dt);
};
extern App* gApp;
}
