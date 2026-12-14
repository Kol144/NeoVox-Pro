#include "GUI/Design.h"
#include <numbers>

namespace nv::ui {
namespace {
constexpr Ink rb=0x00ff00ff,green=0x0000ff00;
// RGB interpolation with a 0..256 coverage. All backing pixels are opaque.
inline Ink lerpRgb(Ink a,Ink b,unsigned t) {
    auto u=256-t;
    return rgb(((((a&rb)*u+(b&rb)*t)>>8)&rb) | ((((a&green)*u+(b&green)*t)>>8)&green));
}
inline void put(Ink& dst,Ink c,float coverage) {
    const unsigned a=c>>24;
    if(coverage<=0 || !a) return;
    if(coverage>=1 && a==255) dst=c;
    else dst=lerpRgb(dst,c,unsigned(float(a+(a>>7))*std::min(1.f,coverage)+.5f));
}
}
void Buffer::size(int w,int h) {
    if(width==w && height==h) return;
    pixels.resize(size_t(w)*h);
    width=w; height=h;
}
void Buffer::show(HDC dc) const {
    BITMAPINFO info{};
    auto& header=info.bmiHeader;
    header.biSize=sizeof(header); header.biPlanes=1;
    header.biWidth=width; header.biHeight=-height;
    header.biBitCount=32;header.biCompression=BI_RGB;
    SetDIBitsToDevice(dc,0,0,width,height,0,0,0,height,pixels.data(),&info,DIB_RGB_COLORS);
}
void Canvas::clear(Ink c) { std::fill(buffer_.pixels.begin(),buffer_.pixels.end(),c); }
void Canvas::pixel(int x,int y,Ink c,float coverage) {
    if(unsigned(x)<unsigned(buffer_.width) && unsigned(y)<unsigned(buffer_.height))
        put(buffer_.pixels[y*buffer_.width+x],c,coverage);
}
void Canvas::span(int x,int end,int y,Ink c) {
    if(y<0 || y>=buffer_.height) return;
    x=std::max(0,x);
    end=std::min(buffer_.width,end);
    if(end<=x) return;
    auto* row=buffer_.pixels.data()+y*buffer_.width;
    if((c>>24)==255) std::fill(row+x,row+end,c);
    else for(;x<end;++x) put(row[x],c,1);
}
void Canvas::rect(Box b,Ink a,Ink z,float corner,float border,bool vertical) {
    if(b.w<=0 || b.h<=0) return;
    const float l=b.x*scale_,r=b.right()*scale_,top=b.y*scale_,bottom=b.bottom()*scale_;
    const float radius=std::min({(r-l)*.5f,(bottom-top)*.5f,corner*scale_});
    const float thickness=border*scale_;
    const float vScale=1/(bottom-top),hScale=1/(r-l);
    const int first=std::max(0,int(std::floor(top))),last=std::min(buffer_.height,int(std::ceil(bottom)));
    for(int y=first;y<last;++y) {
        const float q=y+.5f;
        const float dist=std::min(q-top,bottom-q);
        const float d=std::max(0.f,radius-dist);
        const float inset=d>0?radius-std::sqrt(std::max(0.f,radius*radius-d*d)):0;
        const float left=l+inset,right=r-inset;
        const float fade=std::clamp(dist+.5f,0.f,1.f);
        const Ink base=a==z || !vertical?a:blend(a,z,(q-top)*vScale);
        const int from=std::max(0,int(std::floor(left)));
        const int to=std::min(buffer_.width,int(std::ceil(right)));
        if(from>=to) continue;
        auto at=[&](int x) {
            const float dx=std::min(x+.5f-left,right-(x+.5f));
            float weight=std::min(fade,dx+.5f);
            if(border>0) {
                const float f=std::min(dist,dx);
                weight=std::min(weight,thickness+.5f-f);
            }
            const Ink c=vertical||a==z?base:blend(a,z,(x+.5f-l)*hScale);
            pixel(x,y,c,weight);
        };
        if(to-from<=2 || (!vertical && a!=z) || (fade<1 && !border)) {
            for(int x=from;x<to;++x) at(x);
        } else if(!border) {
            at(from);
            span(from+1,to-1,y,base);
            at(to-1);
        } else if(dist<=thickness+.5f) {
            for(int x=from;x<to;++x) at(x);
        } else {
            const int n=std::min(to-from,int(std::ceil(thickness+1)));
            for(int x=from;x<from+n;++x) at(x);
            for(int x=std::max(from+n,to-n);x<to;++x) at(x);
        }
    }
}
void Canvas::fill(Box b,Ink c,float corner) { rect(b,c,c,corner,0,true); }
void Canvas::gradient(Box b,Ink a,Ink z,bool vertical,float corner) { rect(b,a,z,corner,0,vertical); }
void Canvas::edge(Box b,Ink c,float thickness,float corner) { rect(b,c,c,corner,thickness,true); }
void Canvas::line(float x,float y,float endX,float endY,Ink c,float width) {
    x*=scale_;y*=scale_;
    const float dx=endX*scale_-x,dy=endY*scale_-y;
    const float inv=1.f/std::max(.00001f,dx*dx+dy*dy);
    const float r=width*scale_*.5f+.5f;
    const int startX=std::max(0,int(x+std::min(dx,0.f)-r));
    const int startY=std::max(0,int(y+std::min(dy,0.f)-r));
    const int lastX=std::min(buffer_.width,int(x+std::max(dx,0.f)+r+1));
    const int lastY=std::min(buffer_.height,int(y+std::max(dy,0.f)+r+1));
    for(int j=startY;j<lastY;++j) {
        auto* row=buffer_.pixels.data()+j*buffer_.width;
        const float py=j+.5f-y;
        for(int i=startX;i<lastX;++i) {
            const float px=i+.5f-x,t=std::clamp((px*dx+py*dy)*inv,0.f,1.f);
            const float sx=px-t*dx,sy=py-t*dy;
            put(row[i],c,r-std::sqrt(sx*sx+sy*sy));
        }
    }
}
void Canvas::stroke(const Point* points,int count,Ink c,float width) {
    for(int i=1;i<count;++i) line(points[i-1].x,points[i-1].y,points[i].x,points[i].y,c,width);
}
void Canvas::dot(float x,float y,float radius,Ink c) {
    x*=scale_;y*=scale_;
    float r=radius*scale_+.5f;
    for(int i=int(y-r);i<y+r;++i) for(int j=int(x-r);j<x+r;++j) {
        float a=j+.5f-x,b=i+.5f-y;
        pixel(j,i,c,r-std::sqrt(a*a+b*b));
    }
}
void Canvas::arc(Box b,float from,float sweep,Ink c,float width) {
    if(sweep<=0) return;
    constexpr float angular=std::numbers::pi_v<float>/180.f;
    float x=b.cx()*scale_,y=b.cy()*scale_,r=b.w*scale_*.5f;
    const float thick=width*scale_*.5f+.5f,outer=r+thick;
    for(int i=int(y-outer);i<y+outer;++i) for(int j=int(x-outer);j<x+outer;++j) {
        const float a=j+.5f-x,v=i+.5f-y;
        const float weight=thick-std::abs(std::sqrt(a*a+v*v)-r);
        if(weight<=0) continue;
        if(sweep<360) {
            float angle=std::atan2(v,a)/angular-from;
            while(angle<0) angle+=360;
            if(angle>sweep) continue;
        }
        pixel(j,i,c,weight);
    }
    if(sweep<360) for(float angle:{from,from+sweep})
        dot(b.cx()+b.w*.5f*std::cos(angle*angular),b.cy()+b.w*.5f*std::sin(angle*angular),width*.5f,c);
}
// Frequency samples are equally spaced in log frequency, so the filled
// spectrum is a single interval per column, with no triangulation or path allocation.
void Canvas::area(Box b,const Point* path,int count,Ink top,Ink bottom) {
    if(count<2) return;
    int x0=std::max(0,int(std::round(b.x*scale_))),x1=std::min(buffer_.width,int(std::round(b.right()*scale_)));
    const int y0=std::max(0,int(std::round(b.y*scale_))),y1=std::min(buffer_.height,int(std::round(b.bottom()*scale_)));
    const float factor=(count-1.f)/std::max(1,x1-x0);
    for(int x=x0;x<x1;++x) {
        float pos=(x-x0)*factor;
        int n=std::min(count-2,int(pos));
        float y=(path[n].y+(path[n+1].y-path[n].y)*(pos-n))*scale_;
        for(int k=std::max(y0,int(y));k<y1;++k) {
            Ink ink=blend(top,bottom,float(k-y0)/std::max(1,y1-y0));
            put(buffer_.pixels[k*buffer_.width+x],ink,1.f);
        }
    }
}
void Canvas::image(Box b,const Ink* source,int w,int h) {
    const int x0=std::max(0,int(std::round(b.x*scale_))),x1=std::min(buffer_.width,int(std::round(b.right()*scale_)));
    const int y0=std::max(0,int(std::round(b.y*scale_))),y1=std::min(buffer_.height,int(std::round(b.bottom()*scale_)));
    const float sx=(w-1.f)/std::max(1,x1-x0),sy=(h-1.f)/std::max(1,y1-y0);
    for(int y=y0;y<y1;++y) {
        float fy=(y-y0)*sy;
        int v=std::min(h-2,int(fy));
        const auto* top=source+v*w;
        const auto* bot=top+w;
        auto* dst=buffer_.pixels.data()+y*buffer_.width;
        unsigned dy=unsigned(256*(fy-v));
        for(int x=x0;x<x1;++x) {
            float fx=(x-x0)*sx;
            int u=std::min(w-2,int(fx));
            unsigned dx=unsigned(256*(fx-u));
            dst[x]=lerpRgb(lerpRgb(top[u],top[u+1],dx),lerpRgb(bot[u],bot[u+1],dx),dy);
        }
    }
}
} // namespace nv::ui
