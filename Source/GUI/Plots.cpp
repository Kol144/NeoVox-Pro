#include "GUI/Panel.h"

namespace nv::ui {
void Panel::graph(Canvas& c,Box b) {
    const auto& p=color_;
    c.fill(b,p.well,12);
    c.edge(b,p.line,1,12);
    if(scope_.status()!=Scope::Capture::Idle) { review(c,b);return; }
    hit(b,Action::None,0,t(words::analyzerTip));
    const bool fft=options_.view==0;
    const bool split=options_.view==2;
    const bool single=options_.view==1 || options_.view==4;
    const Ink pens[]={p.blue,p.accent,p.violet};
    const words::Phrase names[]={words::before,words::after,words::difference};
    float x=b.x+20;
    for(int i=0;i<3;++i) {
        const int flag=1<<i;
        const bool active=fft?(options_.curves&flag)!=0:split?i<2:options_.view==1?i==1:i==2;
        if(single) {
            if(i<2) button(c,{x-6,b.y+6,85,29},t(names[i]),Action::View,i?1:4,t(i?words::singleOutput:words::singleInput),
                           options_.view==(i?1:4),pens[i]);
            x+=92;
            continue;
        }
        if(!active && !fft) continue;
        const float width=i==2?112.f:93.f;
        const Box h{x-6,b.y+6,width-3,29};
        if(fft && h.has(mx_,my_)) c.fill(h,p.raised,6);
        c.line(x,b.y+21,x+13,b.y+21,active?pens[i]:p.line,2.7f);
        c.label({x+21,b.y+7,width-24,28},t(names[i]),13,active?pens[i]:p.dim,true);
        if(fft) hit(h,Action::Curve,flag,t(names[i]));
        x+=width;
    }
    const float r=b.right()-(options_.advanced?57:19);
    if(!fft) {
        c.label({r-271,b.y+6,53,28},L"−96",12,p.dim,false,Align::Right);
        c.gradient({r-208,b.y+17,95,7},p.well,p.blue,false,1);
        c.gradient({r-113,b.y+17,40,7},p.blue,p.accent,false,1);
        c.gradient({r-73,b.y+17,29,7},p.accent,p.hot,false,1);
        c.label({r-34,b.y+6,35,28},L"0 dB",12,p.dim);
    } else {
        c.label({r-190,b.y+6,190,28},L"FFT  "+std::to_wstring(scope_.size())+L"    /    dBFS",12.5f,p.dim,false,Align::Right);
    }
    if(options_.advanced) icon(c,{b.right()-43,b.y+5,32,31},Symbol::Reset,Action::ResetBands,0,t(words::resetBands),p.dim);
    plot_={b.x+51,b.y+46,b.w-79,b.h-76};
    if(fft) spectrum(c,plot_); else waterfall(c,plot_);
    if(scope_.count()==0) {
        Box info{plot_.cx()-170,plot_.cy()-19,340,38};
        c.fill(info,alpha(p.panel,238),8);
        c.label(info,t(words::play),14,p.dim,true,Align::Center);
    }
}
void Panel::spectrum(Canvas& c,Box b) {
    const auto& p=color_;
    for(int i=0;i<=6;++i) {
        const float y=b.y+i*b.h/6;
        c.line(b.x,y,b.right(),y,alpha(p.line,180),.9f);
        c.label({b.x-44,y-9,34,18},number(float(-16*i)),11.5f,p.dim,false,Align::Right);
    }
    for(float oct=10;oct<=10000;oct*=10) for(int j=1;j<=9;++j) {
        const float f=oct*j,x=b.x+scope_.logPosition(f)*b.w;
        if(x<b.x-.1f || x>b.right()+.1f) continue;
        const bool major=j==1 || j==2 || j==5;
        c.line(x,b.y,x,b.bottom(),alpha(p.line,major?163:69),major?1.f:.7f);
        if(major) c.label({x-24,b.bottom()+6,48,20},hz(f,false),12,p.dim,false,Align::Center);
    }
    const Ink pens[]={p.blue,p.accent,p.violet};
    if(scope_.count()>0) for(int i:{0,2,1}) {
        if(!(options_.curves&(1<<i))) continue;
        auto& curve=scope_.curve(i);
        std::array<Point,Scope::points> path;
        for(int j=0;j<Scope::points;++j) {
            const float x=b.x+j*b.w/(Scope::points-1);
            const float y=b.y+b.h*std::clamp(curve[j]/-96.f,0.f,1.f);
            path[j]={x,y};
        }
        c.area(b,path.data(),Scope::points,alpha(pens[i],i==2?48:105),alpha(pens[i],5));
        c.stroke(path.data(),Scope::points,pens[i],i==1?1.9f:1.45f);
    }
    if(!options_.advanced) return;
    auto edges=sound().edges(meters_.sampleRate.load());
    float previous=-100;
    for(int i=0;i<5;++i) {
        const int param=Crossovers+i;
        const float x=b.x+scope_.logPosition(edges[i])*b.w;
        if(x<b.x || x>b.right()) continue;
        const bool active=drag_.hit.action==Action::Edge && drag_.hit.id==param;
        Box target{x-6,b.y,12,b.h};
        const bool hot=active || target.has(mx_,my_);
        const auto color=hot?p.accent:p.dim;
        c.line(x,b.y,x,b.bottom(),alpha(color,hot?230:95),1.2f);
        c.dot(x,b.bottom(),3.2f,color);
        const auto label=hz(edges[i],false);
        if(x-previous>54 || active) {
            const float w=std::max(42.f,16+label.size()*7.2f);
            Box h{x-w*.5f,b.y+4,w,20};
            c.fill(h,hot?color:p.raised,5);
            c.label(h,label,12,hot?p.onAccent:p.text,true,Align::Center);
            hit(h,Action::Edge,param,t(words::crossover));
            previous=x;
        }
        hit(target,Action::Edge,param,std::wstring(t(words::crossover))+L" · "+number(edges[i])+L" Hz");
    }
}
void Panel::waterfall(Canvas& c,Box b) {
    const auto& p=color_;
    const int count=scope_.seconds()*Scope::columnsPerSecond;
    const bool split=options_.view==2;
    const int height=Scope::rows*(1+int(split));
    std::array<Ink,256> gradient;
    for(int i=0;i<256;++i) {
        const float x=i/255.f;
        gradient[i]=x<.58f?blend(p.well,p.blue,x/.58f):x<.82f?blend(p.blue,p.accent,(x-.58f)/.24f):
                        blend(p.accent,p.hot,(x-.82f)/.18f);
    }
    for(int col=0;col<count;++col) {
        const int age=count-col-1;
        const auto& source=scope_.column(age);
        for(int y=0;y<height;++y) {
            const int channel=split?y/Scope::rows:options_.view==4?0:options_.view==1?1:2;
            auto intensity=age<scope_.count()?source[channel][Scope::rows-1-y%Scope::rows]:0;
            heat_[y*count+col]=gradient[intensity];
        }
    }
    c.image(b,heat_.data(),count,height);
    const float h=b.h/(split?2:1);
    for(int i=0;i<=(split?1:0);++i) {
        const auto y=b.y+i*h;
        c.line(b.x,y,b.right(),y,p.line);
        if(split) {
            c.fill({b.x+6,y+5,75,20},alpha(p.panel,210),4);
            c.label({b.x+6,y+5,75,20},t(i?words::after:words::before),12.5f,i?p.accent:p.blue,true,Align::Center);
        }
        float prev=y+h+30;
        for(float f:{20.f,100.f,500.f,2000.f,10000.f,20000.f}) {
            if(f<scope_.minHz() || f>scope_.maxHz()) continue;
            const float v=y+h*(1-scope_.logPosition(f));
            if(prev-v<17 || (split && i==0 && v>y+h-9)) continue;
            c.label({b.x-45,v-9,35,18},hz(f,false),12,p.dim,false,Align::Right);
            c.line(b.x,v,b.right(),v,alpha(p.dim,41));
            prev=v;
        }
    }
    c.edge(b,p.line);
    for(int i=0;i<=4;++i) {
        const float x=b.x+i*b.w/4;
        std::wstring time=i==4?t(words::now):L"−"+number((4-i)*scope_.seconds()*.25f,2)+L" s";
        c.label({x-36,b.bottom()+6,72,20},time,12,p.dim,false,Align::Center);
    }
}
} // namespace nv::ui
