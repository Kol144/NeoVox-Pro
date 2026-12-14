#include "GUI/Panel.h"

namespace nv::ui {
void Panel::review(Canvas& c,Box b) {
    const auto& p=color_;
    if(scope_.status()==Scope::Capture::Recording) {
        const float amount=scope_.progress();
        const float x=b.cx()-232,y=b.cy();
        c.symbol({b.cx()-17,y-85,34,34},Symbol::Magic,p.accent,2);
        c.label({x,y-39,464,30},t(words::recording),20,p.text,true,Align::Center);
        c.fill({x,y+12,464,6},p.line,3);
        c.fill({x,y+12,464*amount,6},p.accent,3);
        c.label({x,y+24,464,25},number(amount*4,1)+L" s / 4 s",15,p.accent,true,Align::Center);
        c.label({x,y+51,464,29},t(words::audition),14,p.dim,false,Align::Center);
        return;
    }
    const auto& r=scope_.report();
    auto percent=[](float v){return number(v*100)+L"%";};
    const float x=b.x+20,y=b.y+14;
    c.label({x,y,b.w-360,28},t(words::review),18,p.text,true);
    const auto rating=r.confidence>.72f?words::strong:r.confidence<.45f?words::weak:words::fair;
    auto info=std::wstring(t(words::confidence))+L" · "+t(rating);
    if(!r.enough) info.clear();
    if(scope_.interrupted()) info=t(words::gap);
    c.label({b.right()-330,y,310,28},info,14,r.confidence<.45f?p.hot:p.accent,true,Align::Right);
    hit({b.right()-330,y,310,28},Action::None,0,t(words::approximate));
    if(!r.enough) c.label({x,b.cy()-21,b.w-40,42},t(words::insufficient),16,p.dim,true,Align::Center);
    else {
        const words::Phrase labels[]={words::voice,words::noise,words::hum,words::room,words::wind,words::clips,words::clicks,words::change};
        const std::wstring values[]={percent(r.voice),number(r.noiseDb)+L" dBFS",r.humStrength>.34f?number(r.humHz,1)+L" Hz":L"—",
            percent(r.reverb),percent(r.wind),std::to_wstring(r.clips),std::to_wstring(r.clicks),number(r.changeDb,1)+L" dB"};
        float width=(b.w-40)/8;
        for(int i=0;i<8;++i) {
            c.label({x+i*width,y+38,width-5,19},t(labels[i]),12.5f,p.dim);
            c.label({x+i*width,y+57,width-5,22},values[i],14,p.text,true);
        }
        c.line(x,y+87,b.right()-20,y+87,p.line);
        if(!r.hasAdvice()) c.label({x,y+97,b.w-40,33},t(words::noAdvice),15,p.dim,true);
        int n=0;
        for(auto m:recommended) if(r.suggested[m]>0) {
            const float width=(b.w-40)/3;
            auto str=std::wstring(t(words::modules[m]))+L"   "+number(r.suggested[m])+L"%";
            c.label({x+(n%3)*width,y+95+n/3*27.f,width-8,25},str,14,p.accent,true);
            ++n;
        }
        std::wstring noise=std::wstring(t(words::profile))+L"    ";
        for(auto db:r.noiseBands) noise+=number(db)+L"   ";
        c.label({x,b.bottom()-49,b.w-305,32},noise+L"dBFS",13,p.dim);
        if(r.hasAdvice())
            button(c,{b.right()-145,b.bottom()-52,125,36},t(words::apply),Action::Apply,0,t(words::audition),true,p.accent,true);
    }
    button(c,{b.right()-(r.hasAdvice()?266:145),b.bottom()-52,117,36},t(words::close),Action::Cancel,0,t(words::close));
}
} // namespace nv::ui
