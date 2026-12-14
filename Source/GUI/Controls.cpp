#include "GUI/Panel.h"
#include <numbers>

namespace nv::ui {
std::wstring Panel::valueText(int p) const {
    float x=sound()[p];
    switch(specs()[p].unit) {
        case Unit::Percent:return number(x)+L"%";
        case Unit::dB:return number(x,1)+L" dB";
        case Unit::Hz:return number(x,x<10?2:1)+L" Hz";
        case Unit::Ms:return number(x,x<10?2:0)+L" ms";
        case Unit::Quality:return words::wide(qualities[std::clamp(int(x),0,3)]);
        case Unit::HumMode:
            if(x==1) return L"50 Hz";
            if(x==2) return L"60 Hz";
            [[fallthrough]];
        case Unit::ClipMode:return t(x>0?words::manual:words::automatic);
        default:return number(x);
    }
}
void Panel::icon(Canvas& c,Box b,Symbol which,Action a,int index,std::wstring_view hint,Ink ink,bool enabled) {
    if(enabled && b.has(mx_,my_)) c.fill(b,color_.raised,7);
    c.symbol(around(b.cx(),b.cy(),20),which,enabled?ink:blend(color_.dim,color_.panel,.58f));
    if(enabled) hit(b,a,index,hint);
}
void Panel::button(Canvas& c,Box b,std::wstring_view caption,Action a,int index,std::wstring_view hint,
                   bool on,Ink ink,bool strong) {
    const auto& p=color_;
    if(!ink) ink=p.accent;
    const bool hot=b.has(mx_,my_);
    if(on && strong) c.fill(b,hot?blend(ink,p.text,.12f):ink,7);
    else if(on) {
        c.fill(b,blend(p.panel,ink,hot?.24f:.14f),7);
        c.edge(b,alpha(ink,75),1,7);
    } else if(hot) c.fill(b,p.raised,7);
    const auto text=on?(strong?p.onAccent:ink):(hot?p.text:p.dim);
    c.label(b,caption,b.h<=26?12.5f:14.f,text,true,Align::Center);
    hit(b,a,index,hint);
}
void Panel::power(Canvas& c,Box b,Module m,Ink ink) {
    const bool enabled=sound().get(m,Enabled)>.5f;
    const auto accent=sound().get(m,Bypass)>.5f?color_.hot:ink;
    const float r=b.h*.5f;
    if(enabled || b.has(mx_,my_)) c.dot(b.cx(),b.cy(),r,alpha(enabled?accent:color_.dim,32));
    c.arc(b.inset(.7f),0,360,enabled?alpha(accent,115):color_.line,1.3f);
    c.symbol(b.inset(b.h*.19f),Symbol::Power,enabled?accent:color_.dim,b.h*.055f);
    hit(b.expand(2,2),Action::Toggle,id(m,Enabled),std::wstring(t(words::toggle))+L" · "+t(words::modules[m]));
}
void Panel::activity(Canvas& c,Box b,Module m,Ink ink) {
    constexpr int n=12;
    const float step=b.w/n;
    const float progress=std::sqrt(std::clamp(change_[m],0.f,1.f));
    for(int i=0;i<n;++i)
        c.fill({b.x+i*step,b.y,step-1.6f,b.h},i<progress*n?ink:color_.line,1);
    hit(b.expand(0,4),Action::None,0,
        std::wstring(t(words::monitorTip))+L" · "+number(change_[m]*100)+L"%");
}
void Panel::dial(Canvas& c,Box b,Module m,Ink ink,bool compact) {
    const auto& p=color_;
    const int param=id(m,Amount);
    const float val=float(specs()[param].normalize(sound()[param]));
    const bool live=sound().active(m);
    const bool focus=b.has(mx_,my_) || (drag_.hit.action==Action::Dial && drag_.hit.id==param);
    const float x=b.cx(),y=b.cy(),r=b.w*.5f-11;
    const float thickness=compact?5.f:6.f;
    const auto tint=live||focus?ink:blend(p.dim,ink,.29f);
    const auto circle=around(x,y,2*r);
    if(live) c.dot(x,y,r+6,alpha(ink,12));
    c.arc(circle,133,274,p.line,thickness);
    c.arc(circle,133,274*val,tint,thickness);
    for(int i=0;i<=30;++i) {
        const float angle=(133.f+274.f*i/30)*std::numbers::pi_v<float>/180.f;
        const float co=std::cos(angle),si=std::sin(angle),start=r+6,end=start+(i%5==0?4:1.6f);
        c.line(x+start*co,y+start*si,x+end*co,y+end*si,i<=val*30?tint:p.line,i%5==0?1.6f:1.f);
    }
    const float a=(133.f+274*val)*std::numbers::pi_v<float>/180.f;
    const float dx=x+std::cos(a)*r,dy=y+std::sin(a)*r;
    c.dot(dx,dy,focus?6.f:4.7f,tint);
    c.dot(dx,dy,2,p.panel);
    c.dot(x,y,r-7,p.well);
    c.arc(around(x,y,2*(r-7)),0,360,focus?alpha(ink,150):p.line);
    c.label({b.x,y-23,b.w,36},valueText(param),compact?23.f:30.f,live||focus?p.text:p.dim,true,Align::Center);
    c.label({b.x,y+10,b.w,20},t(words::parameters[Amount]),compact?11.5f:13,p.dim,false,Align::Center);
    hit(b,Action::Dial,param,t(words::dialTip));
}
void Panel::fader(Canvas& c,Box b,int param,std::wstring_view caption,Ink ink,bool compact) {
    const auto& p=color_;
    const auto& desc=specs()[param];
    const bool focus=b.has(mx_,my_) || (drag_.hit.action==Action::Fader && drag_.hit.id==param);
    const float level=float(desc.normalize(sound()[param]));
    const bool manual=(param==id(DeClip,Threshold) && !sound().get(DeClip,Mode)) ||
                      (param==id(DeHum,Frequency) && sound().get(DeHum,Mode)!=3);
    const float size=compact?13.f:14.f;
    const float numberWidth=desc.unit==Unit::Percent?44.f:param==Trim?66.f:78.f;
    c.label({b.x,b.y,b.w-numberWidth,21},caption,size,p.dim,false);
    c.label({b.right()-numberWidth,b.y,numberWidth,21},valueText(param),size,manual?p.dim:focus?ink:p.text,true,Align::Right);
    const float x=b.x+b.w*level,y=b.bottom()-10;
    const float start=param==Trim?b.x+b.w*float(desc.normalize(0)):b.x;
    c.fill({b.x,y-2,b.w,4},p.line,2);
    c.fill({std::min(start,x),y-2,std::abs(start-x),4},manual?p.dim:ink,2);
    if(param==Trim) c.line(start,y-4,start,y+4,p.dim);
    if(focus) c.dot(x,y,10,alpha(ink,46));
    c.dot(x,y,focus?6.f:5.f,manual?p.dim:ink);
    c.dot(x,y,2.1f,p.panel);
    hit(b,Action::Fader,param,t(manual?words::manualOnly:words::controlTip));
}
} // namespace nv::ui
