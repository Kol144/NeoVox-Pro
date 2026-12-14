#include "GUI/Panel.h"
#include "Neural/Model.h"

namespace nv::ui {
void Panel::render(Canvas& c) {
    c.clear(color_.canvas);
    header(c);
    toolbar(c);
    const float top=133,bottom=H-101;
    if(options_.advanced) {
        const float side=std::min(294.f,W*.221f);
        const float left=24+side+14,width=W-left-24;
        chain(c,{24,top,side,bottom-top});
        graph(c,{left,top,width,bottom-top-276});
        bands(c,{left,bottom-265,width,84});
        stages(c,{left,bottom-170,width,170});
    } else {
        graph(c,{24,top,W-48,bottom-top-243});
        simple(c,{24,bottom-229,W-48,229});
    }
    footer(c);
    overlay(c);
}
void Panel::header(Canvas& c) {
    const auto& p=color_;
    c.fill({0,0,W,72},p.panel);
    c.line(0,72,W,72,p.line);
    // Original five-stroke mark. The middle stroke bridges the two peaks.
    constexpr float top[]={32,20,28,17,29},bottom[]={44,53,45,48,39};
    for(int i=0;i<5;++i) {
        const float x=26.f+7*i;
        c.line(x,top[i],x,bottom[i],blend(p.accent,p.blue,i*.25f),4.3f);
    }
    c.label({69,15,108,41},L"NeoVox",26,p.text,true);
    c.fill({174,24,43,23},alpha(p.accent,26),5);
    c.label({174,24,43,23},L"PRO",12.5f,p.accent,true,Align::Center);
    const float bank=W-575;
    const Box library{240,16,bank-264,40};
    c.fill(library,p.well,8);
    c.edge(library,p.line,1,8);
    icon(c,{library.x+2,18,32,36},Symbol::Prev,Action::Step,-1,t(words::previous),p.dim);
    icon(c,{library.right()-34,18,32,36},Symbol::Next,Action::Step,1,t(words::next),p.dim);
    const auto index=findPreset(sound());
    std::wstring name=!userName_.empty() && namedSound_==sound()?userName_.wstring():
                      index>=0?words::wide(factory()[index].name):t(words::custom);
    auto menu=library.expand(-36,0);
    if(menu.has(mx_,my_)) c.fill(menu.inset(2),p.raised,6);
    c.label({menu.x+5,16,menu.w-28,40},name,14.5f,p.text,true,Align::Center);
    c.symbol(around(menu.right()-13,36,16),Symbol::Down,p.dim);
    hit(menu,Action::Presets,0,t(words::loadPreset));
    c.fill({bank,16,135,40},p.well,8);
    button(c,{bank+3,19,35,34},L"A",Action::Bank,0,t(words::compareTip),!state_.bank);
    button(c,{bank+40,19,35,34},L"B",Action::Bank,1,t(words::compareTip),state_.bank);
    button(c,{bank+77,19,55,34},state_.bank?L"B → A":L"A → B",Action::Copy,0,t(words::copy));
    icon(c,{bank+146,17,36,38},Symbol::Undo,Action::Undo,0,t(words::undo),p.text,edits_.canUndo());
    icon(c,{bank+184,17,36,38},Symbol::Redo,Action::Redo,0,t(words::redo),p.text,edits_.canRedo());
    c.line(W-340,21,W-340,51,p.line);
    Box quality{W-322,16,140,40};
    c.fill(quality,quality.has(mx_,my_)?p.raised:p.well,8);
    c.edge(quality,p.line,1,8);
    const bool ready=meters_.quality.load()==int(sound()[Profile]);
    c.dot(quality.x+16,36,3.8f,ready?p.accent:p.hot);
    c.label({quality.x+28,16,87,40},valueText(Profile),14.f,p.text,true);
    c.symbol(around(quality.right()-16,36,16),Symbol::Down,p.dim);
    hit(quality,Action::Quality,Profile,t(ready?words::quality:words::loading));
    const bool bypass=sound()[MasterBypass]>.5f;
    Box power{W-169,16,100,40};
    c.fill(power,bypass?alpha(p.hot,32):power.has(mx_,my_)?p.raised:p.panel,8);
    c.edge(power,bypass?p.hot:p.line,1,8);
    c.symbol(around(power.x+18,36,19),Symbol::Power,bypass?p.hot:p.dim,1.8f);
    c.label({power.x+34,16,65,40},t(words::bypass),14,bypass?p.hot:p.text,true);
    hit(power,Action::Toggle,MasterBypass,t(words::masterTip));
    icon(c,{W-60,17,38,38},Symbol::Settings,Action::Preferences,0,t(words::settings),p.dim);
}
void Panel::toolbar(Canvas& c) {
    const auto& p=color_;
    c.fill({24,86,201,35},p.panel,9);
    button(c,{26,88,89,31},t(words::simple),Action::Tab,0,t(words::simple),!options_.advanced);
    button(c,{116,88,107,31},t(words::advanced),Action::Tab,1,t(words::advanced),options_.advanced);
    const bool scanning=scope_.status()!=Scope::Capture::Idle;
    Box autoBox{244,86,174,35};
    c.fill(autoBox,scanning?alpha(p.accent,22):autoBox.has(mx_,my_)?blend(p.accent,p.text,.1f):p.accent,8);
    Ink autoInk=scanning?p.accent:p.onAccent;
    c.symbol(around(autoBox.x+22,103,21),Symbol::Magic,autoInk,1.8f);
    c.label({autoBox.x+39,86,128,35},t(scanning?words::cancel:words::autoAnalyze),13.f,autoInk,true,Align::Center);
    hit(autoBox,Action::Analyze,0,t(scanning?words::cancel:words::autoTip));
    constexpr words::Phrase names[]={words::spectrum,words::spectrogram,words::split,words::difference};
    constexpr float widths[]={103,142,88,114};
    float x=W-570;
    c.fill({x-2,86,457,35},p.panel,8);
    for(int i=0;i<4;++i) {
        button(c,{x,88,widths[i],31},t(names[i]),Action::View,i,t(names[i]),options_.view==i || (i==1 && options_.view==4),p.blue);
        x+=widths[i]+2;
    }
    icon(c,{W-103,86,36,35},paused_?Symbol::Play:Symbol::Pause,Action::Freeze,0,
         t(paused_?words::resume:words::freeze),paused_?p.hot:p.dim, true);
    icon(c,{W-60,86,36,35},Symbol::Tuning,Action::ScopeMenu,0,t(words::displayMenu),p.dim);
}
void Panel::footer(Canvas& c) {
    const auto& p=color_;
    float y=H-85;
    c.fill({0,y,W,85},p.panel);
    c.line(0,y,W,y,p.line);
    const float meters=std::min(300.f,230.f+(W-1160)*.24f);
    for(int i=0;i<2;++i) {
        const float r=y+29+26*i;
        c.label({24,r-11,61,22},t(i?words::after:words::before),13.f,p.dim,true);
        const float level=20*std::log10(std::max(.000001f,meter_[i]));
        const float amount=std::clamp((level+60)/60,0.f,1.f);
        const float width=meters-121;
        c.fill({87,r-4,width,8},p.line,3);
        if(amount>0) c.gradient({87,r-4,width*amount,8},i?p.accent:p.blue,level>=0?p.hot:i?p.accent:p.blue,false,3);
        for(int tick=1;tick<10;++tick) c.line(87+width*tick/10,r-4,87+width*tick/10,r+4,p.panel);
        c.label({meters-29,r-11,52,22},level< -90?L"−∞":number(level,1),13,level>=0?p.hot:p.text,true,Align::Right);
    }
    hit({24,y+12,meters,60},Action::None,0,L"dBFS");
    c.line(meters+41,y+18,meters+41,y+67,p.line);
    float start=meters+64,end=W-489;
    float flex=end-start-114;
    fader(c,{start,y+19,flex*.53f,46},MasterMix,t(words::global),p.accent);
    fader(c,{start+flex*.53f+23,y+19,flex*.47f,46},Trim,t(words::output),p.blue);
    Box match{end-74,y+26,74,32};
    c.fill(match,p.well,7);
    button(c,match,t(words::match),Action::Toggle,LevelMatch,t(words::levelTip),sound()[LevelMatch]>.5f);
    c.line(W-472,y+18,W-472,y+67,p.line);
    auto cell=[&](float x,float w,std::wstring_view first,const std::wstring& second,
                  const wchar_t* tip,Ink ink=0) {
        c.label({x,y+16,w,22},first,12.5f,p.dim,false,Align::Center);
        c.label({x,y+39,w,26},second,13,ink?ink:p.text,true,Align::Center);
        hit({x,y+12,w,59},Action::None,0,tip);
    };
    float rate=meters_.sampleRate.load(),latency=float(meters_.latency.load());
    const float load=meters_.load.load();
    cell(W-469,111,L"DSP  "+number(load,1)+L"%",number(meters_.blockMs.load(),3)+L" ms",t(words::cpuTip),load>=100?p.hot:p.text);
    auto detail=std::wstring(t(words::hostRamTip))+L" · "+t(words::engineRam)+L" "+
                number(meters_.engineBytes.load()/1048576.f,2)+L" MiB · "+t(words::shared)+
                L" "+number(float(modelBytes())/1048576.f,2)+L" MiB";
    cell(W-356,94,t(words::hostRam),memoryMiB_>0?number(memoryMiB_)+L" MiB":L"—",detail.c_str());
    cell(W-256,92,hz(rate),std::to_wstring(meters_.block.load())+L" smp",t(words::rateTip));
    auto quality=words::wide(qualities[std::clamp(meters_.quality.load(),0,3)]);
    bool pending=meters_.quality.load()!=int(sound()[Profile]);
    auto label=std::wstring(t(words::latency))+L" · "+quality;
    auto delay=number(latency)+L" / "+number(1000*latency/rate,2)+L" ms";
    cell(W-163,138,label,delay,t(pending?words::loading:words::scaleTip),pending?p.hot:p.accent);
    if(frame_.mayResize()) icon(c,{W-24,H-25,24,25},Symbol::Resize,Action::Resize,0,t(words::resize),p.dim);
}
void Panel::overlay(Canvas& c) {
    const auto& p=color_;
    if(naming_!=NameOp::None) {
        hits_.clear();
        c.fill({0,0,W,H},0x9e040910);
        Box b{W*.5f-230,H*.5f-95,460,190};
        c.fill(b,p.panel,14);
        c.edge(b,p.line,1,14);
        c.label({b.x+23,b.y+17,b.w-46,30},t(words::name),19,p.text,true);
        button(c,{b.right()-267,b.bottom()-56,119,35},t(words::cancel),Action::Cancel,0,t(words::cancel));
        button(c,{b.right()-138,b.bottom()-56,115,35},t(words::save),Action::Confirm,0,t(words::save),true,p.accent,true);
    }
    std::wstring hint;
    if(showTip_ && over_ && drag_.hit.action==Action::None) hint=find(mx_,my_).hint;
    if(!hint.empty()) {
        float w=std::min(765.f,hint.size()*7.45f+34);
        Box b{std::clamp(mx_-w*.5f,10.f,W-w-10),my_>H-65?my_-48:my_+21,w,32};
        c.fill(b,p.text,6);
        c.label(b.inset(5),hint,13,p.canvas,false,Align::Center);
    }
    std::wstring message=notice_;
    if(!meters_.modelOk) message=t(words::modelFault);
    else if(meters_.faults) message=std::wstring(t(words::faults))+L" "+std::to_wstring(meters_.faults.load());
    if(!message.empty()) {
        float w=std::min(W-48,52+message.size()*8.f);
        Box b{(W-w)*.5f,H-143,w,38};
        c.fill(b,p.text,8);
        c.label(b.inset(3),message,14,p.canvas,true,Align::Center);
    }
}
} // namespace nv::ui
