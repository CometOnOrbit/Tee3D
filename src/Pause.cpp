#include "Game.h"

namespace tee {
namespace {

// Shared metrics keep pointer hit-testing and the drawn panel aligned
// after resizing the client or moving it between displays.
struct Menu {
    float x, y, scale;

    explicit Menu(const Renderer &r)
        : x(r.width*.5f), y(r.height*.5f),
          scale(std::min({std::max(r.height/900.f,.85f),r.width/390.f,r.height/285.f})) {}

    static constexpr float halfWidth=142, halfHeight=26;
    static constexpr float resume=2, quit=67;

    bool Over(const InputFrame &in, float row) const
    {
        return std::abs(in.cursorX-x)<halfWidth*scale &&
               std::abs(in.cursorY-y-row*scale)<halfHeight*scale;
    }
};

} // namespace

void App::SetPaused(bool value)
{
    if(paused==value) return;
    paused=value;
    audio.SetPaused(paused);
    scoreboard=false;
    inputFrame={};
    input.SetGameplayCapture(!paused);
}

void App::UpdatePause()
{
    if(inputFrame.keysPressed[VK_ESCAPE]) {
        SetPaused(!paused);
        return;
    }
    const Menu menu(r);
    const bool click=inputFrame.mousePressed[0];
    if(inputFrame.keysPressed[VK_RETURN] || (click && menu.Over(inputFrame,Menu::resume)))
        SetPaused(false);
    else if(click && menu.Over(inputFrame,Menu::quit) && hwnd)
        PostMessageW(hwnd,WM_CLOSE,0,0);
}

void App::DrawPause()
{
    const Menu menu(r);
    const float x=menu.x, y=menu.y, s=menu.scale;
    constexpr float white[]={1,1,1,1};
    constexpr float ink[]={.08f,.14f,.24f,1};
    constexpr float shadow[]={.035f,.075f,.15f,.32f};
    constexpr float paper[]={.96f,.98f,1,.99f};
    constexpr float blue[]={.16f,.43f,.86f,1}, blueHover[]={.10f,.35f,.76f,1};
    constexpr float gray[]={.84f,.89f,.95f,1}, grayHover[]={1,.78f,.76f,1};
    constexpr float keycap[]={1,1,1,.18f};

    r.Rect(0,0,float(r.width),float(r.height),.038f,.092f,.17f,.52f);
    r.RoundRect(x-164*s,y-110*s,328*s,232*s,23*s,shadow);
    r.RoundRect(x-164*s,y-116*s,328*s,232*s,23*s,paper);
    const float titleWidth=r.MeasureText("PAUSED",39*s);
    const float left=x-(titleWidth+34*s)*.5f;
    for(int i=0;i<2;++i)
        r.RoundRect(left+i*12*s,y-80*s,8*s,25*s,3*s,blue);
    r.Label(left+34*s,y-88*s,39*s,"PAUSED",ink);

    auto button=[&](float row, std::string_view title, const float *base,
                    const float *hover, const float *text) {
        const float cy=y+row*s;
        r.RoundRect(x-Menu::halfWidth*s,cy-Menu::halfHeight*s,
                    Menu::halfWidth*2*s,Menu::halfHeight*2*s,13*s,
                    menu.Over(inputFrame,row) ? hover : base);
        const float size=27*s;
        r.Label(x-r.MeasureText(title,size)*.5f,cy-size*.5f,size,title,text);
    };
    button(Menu::resume,"Resume",blue,blueHover,white);
    button(Menu::quit,"Quit",gray,grayHover,ink);
    const float cy=y+Menu::resume*s;
    r.RoundRect(x+86*s,cy-13*s,43*s,26*s,6*s,keycap);
    r.Label(x+107.5f*s-r.MeasureText("Esc",18*s)*.5f,cy-9*s,18*s,"Esc",white);
}

} // namespace tee
