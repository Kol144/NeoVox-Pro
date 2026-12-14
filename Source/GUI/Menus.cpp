#include "GUI/Panel.h"
#include "GUI/Menus.h"

namespace nv::ui {
void Panel::settingsMenu(const Hit& h) {
    Menu root,theme,language,scale;
    for(int i=0;i<5;++i) theme.item(10+i,words::themes[i],options_.theme==i);
    language.item(20,L"English",!options_.language);
    language.item(21,L"Español",options_.language);
    root.sub(t(words::theme),theme);
    root.sub(t(words::language),language);
    constexpr int sizes[]={85,100,125,150,175,200};
    if(frame_.mayResize()) {
        for(int i=0;i<6;++i) scale.item(30+i,number(float(sizes[i]))+L" %");
        root.sub(t(words::size),scale);
    }
    const int sel=root.open(hwnd_,h.area,scale_);
    if(sel>=10 && sel<15) options_.theme=sel-10;
    else if(sel==20 || sel==21) options_.language=sel-20;
    else if(sel>=30 && sel<36) {
        const int percent=sizes[sel-30];
        frame_.requestSize(1160*percent/100,754*percent/100);
    }
    commitUI();
}
void Panel::choiceMenu(const Hit& h) {
    Menu root;
    const auto& d=specs()[h.id];
    const int current=int(sound()[h.id]);
    const bool mains=d.unit==Unit::HumMode;
    if(d.unit==Unit::Quality) {
        for(int i=0;i<4;++i) root.item(i+1,words::wide(qualities[i]),i==current);
    } else {
        root.item(1,t(words::automatic),current==0);
        if(mains) {
            root.item(2,L"50 Hz",current==1);
            root.item(3,L"60 Hz",current==2);
        }
        root.item(mains?4:2,t(words::manual),current==(mains?3:1));
    }
    int sel=root.open(hwnd_,h.area,scale_);
    if(sel>0 && sel<=d.steps()+1) edits_.set(h.id,float(sel-1));
}
void Panel::displayMenu(const Hit& h) {
    Menu root,resolution,smoothing,refresh,range,history,curves;
    constexpr int rate[]={15,24,30};
    constexpr words::Phrase labels[]={words::off,words::low,words::mid,words::high};
    constexpr const wchar_t* zoom[]={L"20 Hz – 20 kHz",L"60 Hz – 8 kHz",L"20 Hz – 2 kHz"};
    constexpr words::Phrase series[]={words::before,words::after,words::difference};
    for(int i=0;i<4;++i) {
        resolution.item(10+i,std::to_wstring(1024<<i),options_.resolution==i);
        smoothing.item(20+i,t(labels[i]),options_.smoothing==i);
        history.item(50+i,std::to_wstring(3<<i)+L" s",options_.history==i);
    }
    for(int i=0;i<3;++i) {
        refresh.item(30+i,std::to_wstring(rate[i])+L" Hz",options_.speed==i);
        range.item(40+i,zoom[i],options_.zoom==i);
        curves.item(60+i,t(series[i]),options_.curves&(1<<i),options_.curves!=(1<<i));
    }
    root.sub(t(words::resolution),resolution);
    root.sub(t(words::parameters[Smooth]),smoothing);
    root.sub(t(words::speed),refresh);
    root.sub(t(words::zoom),range);
    root.sub(t(words::history),history);
    root.sub(t(words::graph),curves);
    root.divider();
    root.item(70,t(words::resetBands));
    const int sel=root.open(hwnd_,h.area,scale_);
    if(sel<10) return;
    switch(sel/10) {
        case 1:options_.resolution=sel%10;break;
        case 2:options_.smoothing=sel%10;break;
        case 3:options_.speed=sel%10;break;
        case 4:options_.zoom=sel%10;break;
        case 5:options_.history=sel%10;break;
        case 6:if(options_.curves!=(1<<(sel%10))) options_.curves^=1<<(sel%10);break;
        case 7:invoke({{},Action::ResetBands,0,{}});break;
    }
    commitUI();
}
} // namespace nv::ui
