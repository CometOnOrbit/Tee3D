#include "Prediction.h"
#include "Tuning.h"

namespace tee {
void Prediction::Sent(MoveSample sample)
{
    // Never extrapolate through an entire connection stall.
    if(pending.size()==MaxSamples) pending.pop_front();
    pending.push_back(sample);
}

void Prediction::Reconcile(Simulation &game,uint32_t ack,V3 previous,float previousStride,bool reset)
{
    while(!pending.empty() && pending.front().sequence<=ack) pending.pop_front();
    if(reset || game.spectator || game.respawn>0) {
        pending.clear();
        return;
    }
    if(!ack) return;
    auto input=std::move(game.inputFrame);
    const auto yaw=game.yaw,pitch=game.pitch,zoom=game.cameraDistance;
    const bool first=game.firstPerson;
    for(const auto &m:pending) {
        game.yaw=m.yaw;
        game.pitch=m.pitch;
        game.firstPerson=m.first;
        game.cameraDistance=m.distance;
        auto &f=game.inputFrame;
        f={};
        f.keysDown['W']=(m.buttons&1)!=0;
        f.keysDown['A']=(m.buttons&2)!=0;
        f.keysDown['S']=(m.buttons&4)!=0;
        f.keysDown['D']=(m.buttons&8)!=0;
        f.keysPressed[VK_SPACE]=(m.buttons&64)!=0;
        f.mouseDown[1]=(m.buttons&256)!=0;
        f.mousePressed[1]=(m.buttons&1024)!=0;
        game.PredictMovement(1.f/tuning::TickRate);
    }
    game.inputFrame=std::move(input);
    game.yaw=yaw;
    game.pitch=pitch;
    game.firstPerson=first;
    game.cameraDistance=zoom;
    // Correct small timing errors gently. Never interpolate through a wall
    // or smooth a landing into the air. Large corrections snap immediately.
    const auto delta=previous-game.player;
    if(LenSq(delta)<1.5f*1.5f) {
        const float mix=LenSq(delta)<.0004f ? 0.f : .66f;
        game.player.x+=delta.x*mix;
        game.player.z+=delta.z*mix;
        if(!game.grounded) game.player.y+=delta.y*mix;
        game.arena.Constrain(game.player,game.velocity);
        game.grounded=game.velocity.y<=0 && game.arena.Grounded(game.player);
        game.stride=previousStride;
    }
}
} // namespace tee
