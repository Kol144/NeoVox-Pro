#include "GUI/Panel.h"

namespace nv::ui {
void Panel::simple(Canvas& c,Box area) {
    const auto& p=color_;
    const float w=(area.w-28)/3;
    const Ink accents[]={p.accent,p.blue,p.violet};
    for(int i=0;i<3;++i) {
        const auto m=Module(Denoise+i);
        const auto on=sound().active(m);
        const auto ink=accents[i];
        const Box b{area.x+(w+14)*i,area.y,w,area.h};
        c.gradient(b,on?blend(p.panel,ink,.065f):p.panel,p.panel,true,13);
        c.edge(b,on?blend(p.line,ink,.28f):p.line,1,13);
        power(c,{b.x+19,b.y+17,30,30},m,ink);
        const Box label{b.x+62,b.y+15,w-151,34};
        c.label(label,t(words::modules[m]),18.5f,on?p.text:p.dim,true);
        hit(label,Action::None,0,t(words::purpose[m]));
        activity(c,{b.right()-80,b.y+29,61,7},m,ink);
        c.line(b.x+19,b.y+63,b.right()-19,b.y+63,p.line);
        const float side=std::min(w*.398f,149.f);
        dial(c,{b.x+15,b.y+73,side,side},m,ink);
        const float left=b.x+side+33;
        const float width=b.right()-left-23;
        fader(c,{left,b.y+88,width,44},id(m,Sensitivity),t(words::parameters[Sensitivity]),ink,true);
        fader(c,{left,b.y+153,width,44},id(m,Wet),t(words::parameters[Wet]),ink,true);
        if(sound().get(m,Bypass)>.5f) {
            button(c,{b.right()-86,b.y+17,74,30},t(words::bypass),Action::Toggle,id(m,Bypass),t(words::bypass),true,p.hot);
        }
    }
}
void Panel::chain(Canvas& c,Box b) {
    const auto& p=color_;
    c.fill(b,p.panel,12);
    c.edge(b,p.line,1,12);
    c.label({b.x+18,b.y+11,b.w-73,30},t(words::chain),16,p.text,true);
    icon(c,{b.right()-47,b.y+10,33,32},Symbol::Reset,Action::ResetOrder,0,t(words::resetOrder),p.dim);
    const auto order=sound().order();
    chainRows_={b.x+8,b.y+53,b.w-16,b.h-62};
    const float step=chainRows_.h/float(moduleCount);
    c.line(b.x+14,b.y+48,b.right()-14,b.y+48,p.line);
    for(int i=0;i<moduleCount;++i) {
        auto m=order[i];
        const bool selected=options_.selected==int(m);
        const bool bypass=sound().get(m,Bypass)>.5f;
        const bool on=sound().active(m);
        const auto ink=bypass?p.hot:p.accent;
        const Box row{chainRows_.x,chainRows_.y+step*i+2,chainRows_.w,step-4};
        if(selected || row.has(mx_,my_)) c.fill(row,selected?alpha(p.accent,24):p.raised,7);
        if(selected) c.fill({row.x,row.y+7,3,row.h-14},p.accent,1.5f);
        c.symbol(around(row.x+15,row.cy(),16),Symbol::Grip,p.dim);
        const float baseline=row.cy()-3;
        c.label({row.x+32,baseline-14,row.w-75,23},t(words::modules[m]),14.5f,on?p.text:p.dim,selected);
        if(bypass) c.label({row.x+32,baseline+6,row.w-75,15},t(words::bypass),11.5f,p.hot,true);
        else activity(c,{row.x+32,baseline+11,74,3},m,ink);
        hit(row,Action::Stage,i,t(words::drag));
        power(c,around(row.right()-22,row.cy(),24),m,ink);
    }
    if(drag_.hit.action==Action::Stage) {
        const int to=drag_.dest;
        const float y=chainRows_.y+step*(to+(to>drag_.hit.id?1:0));
        c.line(chainRows_.x,y,chainRows_.right(),y,p.accent,2);
        c.dot(chainRows_.x,y,3,p.accent);
    }
}
void Panel::stages(Canvas& c,Box b) {
    const auto& p=color_;
    const auto m=Module(options_.selected);
    const Ink ink=m==Isolation?p.violet:m==DeReverb?p.blue:p.accent;
    c.fill(b,p.panel,12);
    c.edge(b,p.line,1,12);
    dial(c,{b.x+12,b.cy()-65,130,130},m,ink,true);
    const float left=b.x+152;
    power(c,around(left+13,b.y+31,26),m,ink);
    Box title{left+37,b.y+13,200,35};
    c.label(title,t(words::modules[m]),17,p.text,true);
    hit(title,Action::None,0,t(words::purpose[m]));
    const bool bypass=sound().get(m,Bypass)>.5f;
    Box badge{left,b.y+61,85,27};
    c.fill(badge,p.well,7);
    button(c,badge,t(words::bypass),Action::Toggle,id(m,Bypass),t(words::bypass),bypass,p.hot);
    activity(c,{left+101,b.y+71,95,6},m,ink);
    fader(c,{left,b.y+104,196,45},id(m,Wet),t(words::parameters[Wet]),ink);
    c.line(left+218,b.y+17,left+218,b.bottom()-17,p.line);
    const float start=left+241,col=(b.right()-start-49)*.5f;
    int position=0;
    for(int k=Sensitivity;k<Spare;++k) {
        const auto control=Control(k);
        const int param=id(m,control);
        if(!validId(param)) continue;
        const Box cell{start+(position%2)*(col+26),b.y+22+(position/2)*68.f,col,49};
        ++position;
        const auto label=t(words::parameter(m,control));
        if(control==Mode) {
            c.label({cell.x,cell.y-4,cell.w,21},label,13,p.dim);
            Box pick{cell.x,cell.y+21,cell.w,30};
            c.fill(pick,pick.has(mx_,my_)?p.raised:p.well,6);
            c.edge(pick,p.line,1,6);
            c.label({pick.x+10,pick.y,pick.w-35,30},valueText(param),14,p.text,true);
            c.symbol(around(pick.right()-16,pick.cy(),16),Symbol::Down,p.dim);
            hit(pick,Action::Choice,param,label);
        } else fader(c,cell,param,label,ink,true);
    }
    if(m==DeBleed) {
        const bool connected=meters_.sidechain.load();
        c.dot(start+4,b.bottom()-46,3.8f,connected?p.accent:p.dim);
        c.label({start+18,b.bottom()-61,col*2,30},t(connected?words::ref:words::unref),14,p.dim,true);
    }
    if(m==DeHum && meters_.humHz.load()>0)
        c.label({start,b.bottom()-28,col*2+20,22},number(meters_.humHz.load(),2)+L" Hz",12,p.accent,false,Align::Right);
}
void Panel::bands(Canvas& c,Box b) {
    const auto& p=color_;
    c.fill(b,p.panel,10);
    c.edge(b,p.line,1,10);
    float width=b.w/6;
    auto edges=sound().edges(meters_.sampleRate.load());
    for(int i=0;i<6;++i) {
        float x=b.x+i*width;
        if(i) c.line(x,b.y+10,x,b.bottom()-10,p.line);
        bool enabled=sound()[BandEnabled+i]>.5f,solo=sound()[BandSolo+i]>.5f;
        auto ink=enabled?p.accent:p.dim;
        std::wstring name=std::wstring(t(words::band))+L" "+std::to_wstring(i+1);
        auto limits=hz(i?edges[i-1]:0,false)+L" – "+hz(i<5?edges[i]:meters_.sampleRate.load()*.5f);
        button(c,{x+7,b.y+7,35,23},L"B"+std::to_wstring(i+1),Action::Toggle,BandEnabled+i,
               name+L" · "+limits+L" · "+t(words::toggle),enabled,ink);
        Box mark{x+43,b.y+7,width-78,23};
        c.label(mark,number(reduction_[i],1)+L" dB",11.5f,p.dim,false,Align::Center);
        hit(mark,Action::None,0,t(words::reduction));
        button(c,{x+width-32,b.y+7,25,23},L"S",Action::Toggle,BandSolo+i,t(words::solo),solo,p.hot);
        fader(c,{x+13,b.y+32,width-26,42},BandDepth+i,t(words::parameters[Amount]),ink,true);
    }
}
} // namespace nv::ui
