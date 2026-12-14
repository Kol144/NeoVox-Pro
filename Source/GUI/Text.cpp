#include "GUI/Design.h"
#include <tuple>

namespace nv::ui {
// One cache per open editor. Store antialiased coverage masks separately from
// their ink so palettes, dimming and hover states can share the same glyphs.
struct Buffer::Text {
    struct Mask {
        int width=0,height=0;
        std::vector<unsigned char> data;
    };
    using Key=std::tuple<int,int,std::wstring>;
    std::map<Key,Mask> masks;
    std::map<int,HFONT> fonts;
    size_t bytes=0;
    HDC dc=CreateCompatibleDC(nullptr);
    Text() {
        if(!dc) throw std::bad_alloc();
        SetBkColor(dc,RGB(0,0,0));
        SetTextColor(dc,RGB(255,255,255));
        SetBkMode(dc,TRANSPARENT);
    }
    ~Text() {
        DeleteDC(dc);
        for(auto& [key,font]:fonts) if(font) DeleteObject(font);
    }
    HFONT getFont(int size,bool bold) {
        auto& handle=fonts[2*size+int(bold)];
        if(!handle) {
            handle=CreateFontW(-size,0,0,0,bold?FW_SEMIBOLD:FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");
            if(!handle) throw std::bad_alloc();
        }
        return handle;
    }
    const Mask& get(std::wstring_view caption,int size,int limit,bool bold) {
        // At most a few hundred small labels are live. Dynamic numeric values
        // cannot grow the caches indefinitely, even during long automation runs.
        if(bytes>4u*1024*1024 || masks.size()>=512) { masks.clear();bytes=0; }
        if(fonts.size()>104) {
            for(auto& [key,font]:fonts) DeleteObject(font);
            fonts.clear();
        }
        auto [it,inserted]=masks.try_emplace({2*size+int(bold),limit,std::wstring(caption)});
        auto& mask=it->second;
        if(!inserted) return mask;
        auto font=getFont(size,bold);
        auto oldFont=SelectObject(dc,font);
        SIZE extent{};
        int count=int(caption.size());
        GetTextExtentPoint32W(dc,caption.data(),count,&extent);
        int w=std::min(limit*2,2*((int(extent.cx)+2)/2));
        int h=2*((int(extent.cy)+1)/2);
        if(w<=0 || h<=0) { SelectObject(dc,oldFont);return mask; }
        BITMAPINFO info{};
        auto& header=info.bmiHeader;
        header.biSize=sizeof(header); header.biPlanes=1;
        header.biWidth=w;header.biHeight=-h;
        header.biBitCount=32;header.biCompression=BI_RGB;
        void* bits=nullptr;
        auto bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if(!bmp) { SelectObject(dc,oldFont);throw std::bad_alloc(); }
        auto previous=SelectObject(dc,bmp);
        RECT r{0,0,w,h};
        auto* pixels=static_cast<uint32_t*>(bits);
        std::fill_n(pixels,w*h,0);
        DrawTextW(dc,caption.data(),count,&r,DT_NOPREFIX|DT_SINGLELINE|DT_END_ELLIPSIS|DT_LEFT|DT_VCENTER);
        GdiFlush();
        SelectObject(dc,previous);
        SelectObject(dc,oldFont);
        try {
            mask.width=w/2;mask.height=h/2;
            mask.data.resize(size_t(mask.width)*mask.height);
            for(int y=0;y<mask.height;++y) for(int x=0;x<mask.width;++x) {
                const auto* p=pixels+2*x+2*y*w;
                unsigned sum=(p[0]&255u)+(p[1]&255u)+(p[w]&255u)+(p[w+1]&255u);
                mask.data[y*mask.width+x]=static_cast<unsigned char>((sum+2)/4);
            }
            bytes+=mask.data.size();
        } catch(...) {
            DeleteObject(bmp);
            masks.erase(it);
            throw;
        }
        DeleteObject(bmp);
        return mask;
    }
};
Buffer::Buffer()=default;
Buffer::~Buffer()=default;
void Buffer::clear() {
    text.reset();
    std::vector<Ink>{}.swap(pixels);
    width=height=0;
}
void Canvas::label(Box b,std::wstring_view str,float size,Ink color,bool bold,Align align) {
    if(str.empty() || b.w<1 || b.h<1) return;
    if(!buffer_.text) buffer_.text=std::make_unique<Buffer::Text>();
    const int limit=std::clamp(int(std::lround(b.w*scale_)),1,buffer_.width);
    int em=std::clamp(int(std::lround(2*size*scale_)),14,240);
    const auto& mask=buffer_.text->get(str,em,limit,bold);
    int x0=int(std::lround(b.x*scale_));
    int y0=int(std::round(b.cy()*scale_-mask.height*.5f));
    if(align==Align::Center) x0+=(limit-mask.width)/2;
    if(align==Align::Right) x0+=limit-mask.width;
    for(int y=0;y<mask.height;++y) {
        const auto* weights=mask.data.data()+y*mask.width;
        for(int x=0;x<mask.width;++x) if(weights[x])
            pixel(x+x0,y+y0,color,weights[x]/255.f);
    }
}
} // namespace nv::ui
