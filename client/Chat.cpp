#include "Chat.h"
#include "Game.h"

#include "PlayerText.h"
#include "TextEntry.h"

namespace tee {
namespace {

// Line breaks must not split a UTF-8 character. Always consume one glyph
// even in a very narrow window, so resizing cannot stall the client.
std::vector<std::string_view> Wrap(Renderer &r,std::string_view text,float width,float font)
{
    std::vector<std::string_view> lines;
    size_t start=0;
    float used=0;
    for(size_t i=0;i<text.size();) {
        size_t next=i+1;
        while(next<text.size() && (text[next]&0xc0)==0x80) ++next;
        const float advance=r.MeasureText(text.substr(i,next-i),font);
        if(i!=start && used+advance>width) {
            lines.push_back(text.substr(start,i-start));
            start=i;
            used=0;
        }
        used+=advance;
        i=next;
    }
    lines.push_back(text.substr(start));
    return lines;
}
} // namespace

void Chat::Receive(int id,std::string_view hex,std::string name)
{
    if(id<0 || id>8) return;
    auto clean=playertext::Decode(hex,playertext::MaxChat);
    if(clean.find_first_not_of(' ')==std::string::npos) return;
    if(history.size()>=16) history.pop_front();
    history.push_back({id,std::move(clean),std::move(name)});
    if(scroll) scroll=std::min(scroll+1,int(history.size())-1);
}

void Chat::Update(App &app,float dt)
{
    self=app.network.Id();
    for(auto &entry:history) entry.age+=dt;
    if(!open) { draft.clear(); scroll=0; return; }
    const auto &frame=app.inputFrame;
    const auto &keys=frame.keysPressed;
    scroll=std::clamp(scroll+frame.wheel/WHEEL_DELTA+keys[VK_PRIOR]-keys[VK_NEXT],
                      0,std::max(0,int(history.size())-1));
    if(keys[VK_ESCAPE]) {
        draft.clear();
        open=false;
        return;
    }
    EditLine(app.hwnd,frame,draft);
    if(keys[VK_RETURN]) {
        if(draft.find_first_not_of(' ')!=std::string::npos) {
            auto hex=playertext::Encode(draft);
            if(app.network.Connected()) app.network.Command("chat "+hex);
            else Receive(0,hex,app.profile.name);
        }
        draft.clear();
        open=false;
    }
}

void Chat::Draw(Renderer &r)
{
    if(!open && history.empty()) return;
    const float s=std::min({std::clamp(r.height/900.f,.78f,1.8f),r.width/760.f,r.height/480.f});
    if(s<=0) return;
    const float font=23*s,row=28*s,x=17*s,w=std::min(514*s,r.width*.45f);
    float bottom=r.height-18*s;
    if(open) {
        constexpr float panel[]={.055f,.095f,.14f,.87f},white[]={1,1,1,1},gold[]={1,.83f,.42f,1};
        constexpr float muted[]={.75f,.81f,.88f,.9f};
        auto lines=Wrap(r,draft,w-106*s,font);
        const int count=std::min(3,int(lines.size()));
        const float h=row*count+14*s;
        r.RoundRect(x,bottom-h,w,h,10*s,panel);
        r.Label(x+12*s,bottom-h+9*s,20*s,self ? "聊天" : "本地",gold);
        const float field=x+68*s;
        if(draft.empty()) r.Label(field+5*s,bottom-row-5*s,19*s,"回车发送   Esc 取消   滚轮查看",muted);
        for(int i=0;i<count;++i) {
            const auto line=lines[lines.size()-count+i];
            const float y=bottom-h+7*s+row*i;
            r.Label(field,y,font,line,white);
            if(i==count-1) r.RoundRect(field+r.MeasureText(line,font)+2*s,y+3*s,2*s,18*s,s,gold);
        }
        bottom-=h+6*s;
    }
    const float limit=r.height*(open ? .56f : .72f);
    const auto first=history.rbegin()+(open ? scroll : 0);
    for(auto it=first;it!=history.rend();++it) {
        const float a=open ? 1.f : std::clamp(9.f-it->age,0.f,1.f);
        if(a<=0) break;
        const bool mine=it->sender==self;
        const std::string name=!it->name.empty() ? it->name : mine ? "你" : "#"+std::to_string(it->sender);
        const float nameSize=font*std::min(1.f,(w*.32f)/std::max(1.f,r.MeasureText(name,font)));
        const float inset=std::max(54*s,r.MeasureText(name,nameSize)+23*s);
        float size=font,step=row;
        auto lines=Wrap(r,it->text,w-inset-13*s,size);
        // A long message must still show on short windows. Shrink only the
        // newest visible entry, and never let older entries reach the reticle.
        while(it==first && bottom-step*float(lines.size())-8*s<limit && size>13*s) {
            size-=2*s;
            step=size+3*s;
            lines=Wrap(r,it->text,w-inset-13*s,size);
        }
        const float h=step*float(lines.size())+8*s;
        if(bottom-h<limit) break;
        bottom-=h;
        const float bg[]={.045f,.08f,.13f,.47f*a},white[]={1,1,1,a};
        const float sender[]={mine ? 1.f : .49f,.84f,mine ? .47f : 1.f,a};
        r.RoundRect(x,bottom,w,h,9*s,bg);
        r.Label(x+11*s,bottom+5*s+(size-nameSize)*.5f,nameSize,name,sender,1.3f*s);
        float y=bottom+5*s;
        for(auto line:lines) {
            r.Label(x+inset,y,size,line,white,1.3f*s);
            y+=step;
        }
        bottom-=4*s;
    }
}
} // namespace tee
