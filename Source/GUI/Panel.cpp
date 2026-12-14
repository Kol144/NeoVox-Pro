#include "GUI/Panel.h"
#include <windowsx.h>
#include <shlobj.h>
#include <psapi.h>

namespace nv::ui {
namespace {
const wchar_t addressInModule[]=L"NeoVox Pro";
}
Files localFiles() {
    wchar_t path[MAX_PATH]{};
    if(SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,path)))
        return Files(Files::Path(path)/"NeoVox Pro");
    return Files({});
}
Panel::Panel(Controller& c,Frame& f)
    :controller_(c),frame_(f),meters_(c.telemetry()),edits_(c),files_(localFiles()),
     state_(c.snapshot()),options_(state_.ui),initial_(options_) {
    hits_.reserve(144);
    heat_.resize(Scope::historyMax*Scope::rows*2);
}
Panel::~Panel() { detach(); }

bool Panel::attach(HWND parent,int w,int h) {
    if(hwnd_ || !IsWindow(parent)) return false;
    bool expected=false;
    // The aligned audio ring has exactly one consumer per instance.
    if(!meters_.monitor.enabled.compare_exchange_strong(expected,true)) return false;
    owner_=true;
    meters_.monitor.discard();
    G::GdiplusStartupInput cfg;
    if(G::GdiplusStartup(&token_,&cfg,nullptr)!=G::Ok ||
       !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           addressInModule,&module_)) { detach(); return false; }
    className_=L"NeoVoxPro.View."+std::to_wstring(reinterpret_cast<uintptr_t>(this));
    WNDCLASSEXW cls{};
    cls.cbSize=sizeof(cls);
    cls.style=CS_DBLCLKS;
    cls.lpfnWndProc=dispatch;
    cls.hInstance=module_;
    cls.lpszClassName=className_.c_str();
    atom_=RegisterClassExW(&cls);
    if(!atom_) { detach(); return false; }
    sync();
    auto child=CreateWindowExW(0,className_.c_str(),addressInModule,WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|WS_CLIPCHILDREN,
        0,0,w,h,parent,nullptr,module_,this);
    if(!child || !SetTimer(child,1,16,nullptr)) { detach(); return false; }
    tick();
    return true;
}
void Panel::detach() {
    if(owner_) {
        meters_.monitor.enabled=false;
        owner_=false;
        scope_.cancelCapture();
        finish(false);
        endNaming();
        try {
            auto display=controller_.snapshot().ui;
            if(display!=initial_) files_.savePreferences(display);
        } catch(...) {} // A read-only profile must never block closing the editor.
    }
    if(hwnd_) {
        KillTimer(hwnd_,1);
        DestroyWindow(hwnd_);
        hwnd_=nullptr;
    }
    if(atom_) {
        UnregisterClassW(className_.c_str(),module_);
        atom_=0;
    }
    buffer_.clear();
    if(token_) {
        G::GdiplusShutdown(token_);
        token_=0;
    }
}
void Panel::resize(int w,int h) {
    if(hwnd_) SetWindowPos(hwnd_,nullptr,0,0,w,h,SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOMOVE);
}
int Panel::fps() const {
    constexpr int rates[]={15,24,30};
    return rates[std::clamp(options_.speed,0,2)];
}
void Panel::invalidate() { if(hwnd_) InvalidateRect(hwnd_,nullptr,FALSE); }
void Panel::sync() {
    state_=controller_.snapshot();
    options_=state_.ui;
    t.language=options_.language;
    color_=palette(options_.theme);
    scope_.configure(meters_.sampleRate.load(),options_);
}
void Panel::commitUI() {
    auto updated=controller_.snapshot().ui;
    options_.width=updated.width;
    options_.height=updated.height;
    if(options_!=updated) controller_.preferences(options_);
    sync();
    invalidate();
}
void Panel::tick() {
    const auto now=GetTickCount64();
    if(now<nextPaint_) return;
    nextPaint_=now+1000/fps();
    const auto previous=state_;
    sync();
    bool redraw=state_!=previous;
    const bool audio=meters_.monitor.available()!=0;
    scope_.drain(meters_.monitor,paused_);
    for(size_t i=0;i<reduction_.size();++i)
        reduction_[i]+=.24f*((audio?meters_.reduction[i].load():0.f)-reduction_[i]);
    for(size_t i=0;i<change_.size();++i)
        change_[i]=audio?meters_.activity[i].load():change_[i]*.78f;
    if(meter_[0]>.0001f || meter_[1]>.0001f) redraw=true;
    meter_[0]=audio?meters_.inputPeak.load():meter_[0]*.78f;
    meter_[1]=audio?meters_.outputPeak.load():meter_[1]*.78f;
    if(now>=nextMemory_) {
        PROCESS_MEMORY_COUNTERS counters{};
        if(GetProcessMemoryInfo(GetCurrentProcess(),&counters,sizeof(counters)))
            memoryMiB_=float(counters.WorkingSetSize)/1048576;
        nextMemory_=now+1500;
        redraw=true;
    }
    if(now>=noticeEnd_ && !notice_.empty()) { notice_.clear(); redraw=true; }
    if(!showTip_ && over_ && now-hoverTime_>560 && drag_.hit.action==Action::None) {
        showTip_=true;
        redraw=true;
    }
    if((audio || redraw) && IsWindowVisible(hwnd_)) invalidate();
}
void Panel::paint(HDC dc,int w,int h) {
    if(!dc || w<1 || h<1 || w>3840 || h>2400) return;
    try {
        sync();
        buffer_.size(w,h);
        scale_=std::min(w/1160.f,h/754.f);
        W=w/scale_; H=h/scale_;
        {
            Canvas c(buffer_,scale_);
            hits_.clear();
            render(c);
        }
        G::Graphics screen(dc);
        screen.DrawImage(buffer_.bitmap.get(),0,0,w,h);
    } catch(...) {
        hits_.clear();
        SetBkColor(dc,RGB(28,32,40));
        SetTextColor(dc,RGB(255,255,255));
        const auto message=t(words::failure);
        RECT r{0,0,w,h};
        ExtTextOutW(dc,20,20,ETO_OPAQUE,&r,message,UINT(std::wcslen(message)),nullptr);
    }
}
LRESULT CALLBACK Panel::dispatch(HWND handle,UINT msg,WPARAM wp,LPARAM lp) {
    auto* self=reinterpret_cast<Panel*>(GetWindowLongPtrW(handle,GWLP_USERDATA));
    if(msg==WM_NCCREATE) {
        self=static_cast<Panel*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
        self->hwnd_=handle;
        SetWindowLongPtrW(handle,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
    }
    if(!self) return DefWindowProcW(handle,msg,wp,lp);
    if(msg==WM_NCDESTROY) {
        self->hwnd_=nullptr;
        SetWindowLongPtrW(handle,GWLP_USERDATA,0);
        return DefWindowProcW(handle,msg,wp,lp);
    }
    // Never propagate an editor exception into the host message pump.
    try { return self->event(msg,wp,lp); }
    catch(...) { return 0; }
}
LRESULT Panel::event(UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
        case WM_APP+23:
            if(wp==VK_RETURN) confirmName();
            else if(wp==VK_ESCAPE) endNaming();
            return 0;
        case WM_ERASEBKGND:return 1;
        case WM_PRINTCLIENT:
        case WM_PAINT: {
            RECT r{}; GetClientRect(hwnd_,&r);
            PAINTSTRUCT ps{};
            HDC dc=msg==WM_PAINT?BeginPaint(hwnd_,&ps):reinterpret_cast<HDC>(wp);
            paint(dc,r.right,r.bottom);
            if(msg==WM_PAINT) EndPaint(hwnd_,&ps);
            return 0;
        }
        case WM_SIZE: {
            int w=LOWORD(lp),h=HIWORD(lp);
            if(w>0 && h>0) {
                scale_=std::min(w/1160.f,h/754.f);
                W=w/scale_; H=h/scale_;
                layoutName();
            }
            invalidate();
            return 0;
        }
        case WM_TIMER: if(wp==1) tick();return 0;
        case WM_MOUSEMOVE: {
            setPoint(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));
            if(!over_) {
                TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,hwnd_,0};
                TrackMouseEvent(&track);
                over_=true;
            }
            move(int(wp));
            return 0;
        }
        case WM_MOUSELEAVE:
            over_=showTip_=false;
            mx_=my_=-1;
            invalidate();
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            setPoint(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));
            press(msg==WM_LBUTTONDBLCLK);
            return 0;
        case WM_LBUTTONUP:
            setPoint(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));
            finish(true);
            return 0;
        case WM_CAPTURECHANGED:finish(false);return 0;
        case WM_MOUSEWHEEL: {
            POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            ScreenToClient(hwnd_,&p);
            setPoint(p.x,p.y);
            if(wheel(float(GET_WHEEL_DELTA_WPARAM(wp))/WHEEL_DELTA)) return 0;
            break;
        }
        case WM_SETCURSOR: {
            if(LOWORD(lp)!=HTCLIENT) break;
            auto hit=drag_.hit.action==Action::None?find(mx_,my_):drag_.hit;
            int id=32512; // IDC_ARROW. Use explicit wide resource IDs with non-Unicode hosts.
            switch(hit.action) {
                case Action::None:break;
                case Action::Fader:case Action::Edge:id=32644;break;
                case Action::Dial:id=32645;break;
                case Action::Stage:id=32646;break;
                case Action::Resize:id=32642;break;
                default:id=32649;break;
            }
            SetCursor(LoadCursorW(nullptr,MAKEINTRESOURCEW(id)));
            return TRUE;
        }
    }
    return DefWindowProcW(hwnd_,msg,wp,lp);
}
} // namespace nv::ui
