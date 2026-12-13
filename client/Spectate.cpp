#include "Game.h"

namespace tee {
void App::WatchInput()
{
    const auto &f=inputFrame;
    if(f.mousePressed[1]) following=-1;
    const bool back=f.keysPressed[VK_LEFT];
    if((back || f.keysPressed[VK_RIGHT] || f.mousePressed[0]) && !bots.empty()) {
        const int count=int(bots.size());
        int next=following<0 ? (back?0:-1) : following;
        for(int i=0;i<count;++i) {
            next=(next+(back?-1:1)+count)%count;
            if(bots[next].alive) { following=next; break; }
        }
    }
    if(following<0) return;
    if(f.keysPressed[VK_F5]) followFirst=!followFirst;
    const bool board=f.keysDown[VK_TAB];
    inputFrame={};
    inputFrame.keysDown[VK_TAB]=board;
}

bool App::FollowCamera()
{
    if(!spectator || following<0 || following>=int(bots.size()) || !bots[following].alive) {
        following=-1;
        return false;
    }
    // Use the target's look and collision-aware camera without modifying
    // their input, their body, or our free spectator's saved position.
    const auto &b=bots[following];
    Simulation view;
    view.player=b.pos;
    view.yaw=b.yaw;
    view.pitch=b.pitch;
    view.cameraDistance=cameraDistance;
    view.firstPerson=followFirst;
    view.arena=arena;
    view.bots=bots;
    view.bots[following].alive=false;
    view.SyncCamera();
    camEye=view.camEye;
    camTarget=view.camTarget;
    aimDir=view.aimDir;
    r.View(camEye,camTarget,Cross(view.Right(),aimDir));
    return true;
}
} // namespace tee
