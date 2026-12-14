#include "GUI/Design.h"
#include <cwchar>

namespace nv::ui {
Ink blend(Ink a,Ink b,float t) {
    t=std::clamp(t,0.f,1.f);
    auto channel=[&](unsigned shift) {
        float l=float((a>>shift)&255),r=float((b>>shift)&255);
        return unsigned(l+(r-l)*t+.5f)<<shift;
    };
    return channel(24)|channel(16)|channel(8)|channel(0);
}
const Palette& palette(int index) {
    static constexpr Palette sets[]={
        {0xff0a1018,0xff121c28,0xff0c151f,0xff1d2b3c,0xff2b3a4b,0xff9aaec3,0xffeff6ff,
         0xff4ce3c6,0xff6faaff,0xffb594ff,0xffffb375,0xff092522},
        {0xff040712,0xff0a1021,0xff060b17,0xff101f38,0xff1d3051,0xff96a9c8,0xffedf5ff,
         0xff70adff,0xff6de2eb,0xffc19bff,0xffffa871,0xff041328},
        {0xff100c19,0xff1a1527,0xff120e1c,0xff2a2240,0xff3d3256,0xffb7aaca,0xfff8efff,
         0xffc3a0ff,0xff7cbcff,0xff7ce5cd,0xffffab92,0xff281443},
        {0xff151719,0xff1f2226,0xff181b1e,0xff2d3338,0xff40474d,0xffb3bec6,0xfff9fafb,
         0xffc6e2ef,0xff69c8aa,0xffccb3ff,0xffffbe80,0xff15242b},
        {0xffedf2f7,0xffffffff,0xfff5f8fc,0xffe6eef7,0xffc7d4e4,0xff50637c,0xff13243a,
         0xff006d65,0xff205bc2,0xff7642ad,0xffa43e0a,0xffffffff}
    };
    return sets[std::clamp(index,0,4)];
}
void Canvas::symbol(Box b,Symbol icon,Ink c,float width) {
    const float s=std::min(b.w,b.h)/24.f;
    const float x=b.cx()-12*s,y=b.cy()-12*s;
    auto l=[&](float a,float d,float e,float f){ line(x+a*s,y+d*s,x+e*s,y+f*s,c,width); };
    auto p=[&](float a,float d,float r){ dot(x+a*s,y+d*s,r*s,c); };
    auto ring=[&](float d,float start,float sweep){ arc(around(b.cx(),b.cy(),d*s),start,sweep,c,width); };
    switch(icon) {
        case Symbol::Power: ring(16,310,280);l(12,2,12,11);break;
        case Symbol::Prev: l(14,5,7,12);l(7,12,14,19);break;
        case Symbol::Next: l(10,5,17,12);l(17,12,10,19);break;
        case Symbol::Down: l(6,9,12,15);l(12,15,18,9);break;
        case Symbol::Undo: ring(15,210,270);l(5,3,5,9);l(5,9,11,9);break;
        case Symbol::Redo: ring(15,60,270);l(19,3,19,9);l(19,9,13,9);break;
        case Symbol::Reset: ring(15,210,285);l(5,3,5,9);l(5,9,11,9);break;
        case Symbol::Pause: l(8,5,8,19);l(16,5,16,19);break;
        case Symbol::Play: l(6,4,19,12);l(19,12,6,20);l(6,20,6,4);break;
        case Symbol::Tuning:
            for(int i=0;i<3;++i) {
                float t=5.f+7*i,u=i==1?16.f:8.f;
                l(3,t,u-2,t);l(u+2,t,21,t);
                arc(around(x+u*s,y+t*s,5*s),0,360,c,width);
            }
            break;
        case Symbol::Settings:
            ring(15,0,360);ring(5,0,360);
            for(int i=0;i<8;++i) {
                const float a=.7853982f*i,h=std::cos(a),v=std::sin(a);
                l(12+h*7.5f,12+v*7.5f,12+h*10,12+v*10);
            }
            break;
        case Symbol::Grip: for(int i=0;i<3;++i) { p(9,5.f+7*i,1.7f);p(15,5.f+7*i,1.7f); } break;
        case Symbol::Resize: l(6,21,21,6);l(14,21,21,14);break;
        case Symbol::Magic:
            for(int i=0;i<4;++i) {
                float a=1.5707963f*i,h=std::cos(a),v=std::sin(a);
                l(10+h*8,13+v*8,10+h*2.7f-v*2.7f,13+v*2.7f+h*2.7f);
                l(10+h*8,13+v*8,10+h*2.7f+v*2.7f,13+v*2.7f-h*2.7f);
            }
            l(19,2,19,8);l(16,5,22,5);break;
        case Symbol::Check: l(4,13,10,18);l(10,18,20,6);break;
        case Symbol::Wave: l(2,12,5,12);l(5,12,9,4);l(9,4,14,20);l(14,20,18,12);l(18,12,22,12);break;
    }
}
std::wstring number(float v,int decimals) {
    if(!std::isfinite(v)) return L"—";
    wchar_t s[48]{};
    if(std::abs(v)<.5f/std::pow(10.f,float(decimals))) v=0;
    std::swprintf(s,48,L"%.*f",decimals,double(v));
    return s;
}
std::wstring hz(float v,bool suffix) {
    if(v<1000) return number(v)+(suffix?L" Hz":L"");
    return number(v*.001f,std::fmod(v,1000.f)>1?1:0)+(suffix?L" kHz":L"k");
}
} // namespace nv::ui
