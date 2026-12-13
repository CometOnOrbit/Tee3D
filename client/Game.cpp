#include "Game.h"

namespace tee {

void App::UpdateCamera()
{
    SyncCamera();
    if(FollowCamera()) return;
    r.View(camEye,camTarget,Cross(Right(),aimDir));
}

void App::SetConsole(bool visible)
{
    if(visible && !console.open) console.Toggle();
    if(!visible && console.open) console.Close();
    emotes.Cancel();
    scoreboard=false;
    inputFrame={};
    input.SetGameplayCapture(!visible && !paused);
    audio.SetPaused(visible || paused);
}

void App::UpdateInput(float dt)
{
    network.Poll(*this);
    if(profile.open) {
        if(network.Connected()) network.Controls(*this,true);
        profile.Update(*this);
        return;
    }
    if(!paused && !console.open) {
        const bool typing=chat.open;
        if(!typing && inputFrame.keysPressed['T']) {
            inputFrame={};
            chat.open=true;
            emotes.Cancel();
            input.SetGameplayCapture(false);
        }
        chat.Update(*this,dt);
        if(typing || chat.open) {
            inputFrame={};
            if(!chat.open) input.SetGameplayCapture(true);
        }
    }
    if(network.Connected() && (paused || console.open || inputFrame.keysPressed[VK_ESCAPE]
                              || inputFrame.keysPressed[VK_F1]))
        network.Controls(*this,true);
    if(inputFrame.keysPressed[VK_F1] || (console.open && inputFrame.keysPressed[VK_ESCAPE])) {
        SetConsole(!console.open);
        return;
    }
    if(console.open) {
        console.Update(*this,inputFrame);
        if(!console.open) SetConsole(false);
        UpdateCamera();
        return;
    }
    if(vote.active && (inputFrame.keysPressed[VK_F3] || inputFrame.keysPressed[VK_F4])) {
        CastVote(!inputFrame.keysPressed[VK_F4]);
        return;
    }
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
    if(!network.Connected() && vote.active && (vote.remaining-=dt)<=.0001f) {
        vote={};
        SetMessage("投票超时");
    }
    const bool selecting=emotes.open;
    if(spectator) WatchInput();
    if(spectator || respawn>0) emotes={};
    else emotes.Update(inputFrame,dt);
    if(network.Connected()) {
        messageTime=std::max(0.f,messageTime-dt);
        const int before=weapon;
        ReadControls();
        if(before!=weapon) pendingSlot=weapon+1;
        network.Controls(*this,false,selecting && !emotes.open && emotes.remaining>2.149f ? emotes.active : -1);
        if(spectator) MoveSpectator(dt);
        else network.Predict(*this,dt);
        UpdateCamera();
        return;
    }
    Step(dt);
    PlaySounds();
    if(!FollowCamera()) r.View(camEye,camTarget,Cross(Right(),aimDir));
}

void App::PlaySounds()
{
    for(const auto &event:sounds) {
        const auto mix=Spatialize(event,spectator ? camEye : player+BodyOffset,spectator ? r.cameraRight : Right());
        audio.Play(event.cue,mix.volume*volume,mix.pan);
    }
}

void App::Frame(float dt)
{
    if(dt>0) fps=fps>0 ? std::lerp(fps,1.f/dt,1-std::exp(-dt*4)) : 1.f/dt;
    inputFrame = input.ConsumeFrame();
    UpdateInput(std::clamp(dt, 0.0f, .1f));
    if(network.Connected()) {
        auto &visible=network.motion.SampleFrame(std::clamp(dt,0.f,.1f));
        // Only the render pass sees interpolated positions. Do not feed
        // them back into collision detection, targeting or prediction.
        bots.swap(visible);
        if(spectator && following>=0) FollowCamera();
        DrawScene();
        bots.swap(visible);
    } else DrawScene();
    r.Present();
}

} // namespace tee
