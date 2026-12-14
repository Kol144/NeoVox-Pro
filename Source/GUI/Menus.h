#pragma once
#include "GUI/Design.h"
namespace nv::ui {
// Parent menus own their attached children. Return a command ID instead of
// dispatching WM_COMMAND to a potentially unrelated DAW window.
class Menu {
    HMENU handle_=CreatePopupMenu();
public:
    Menu()=default;
    Menu(const Menu&)=delete;
    ~Menu() { if(handle_) DestroyMenu(handle_); }
    void item(int id,const std::wstring& label,bool checked=false,bool enabled=true) {
        AppendMenuW(handle_,MF_STRING|(checked?MF_CHECKED:0)|(enabled?0:MF_GRAYED),UINT_PTR(id),label.c_str());
    }
    void sub(const wchar_t* label,Menu& m,bool enabled=true) {
        if(AppendMenuW(handle_,MF_POPUP|(enabled?0:MF_GRAYED),reinterpret_cast<UINT_PTR>(m.handle_),label))
            m.handle_=nullptr;
    }
    void divider() { AppendMenuW(handle_,MF_SEPARATOR,0,nullptr); }
    int open(HWND hwnd,Box b,float scale) {
        POINT p{LONG(std::lround(b.x*scale)),LONG(std::lround((b.bottom()+4)*scale))};
        ClientToScreen(hwnd,&p);
        return TrackPopupMenuEx(handle_,TPM_NONOTIFY|TPM_RETURNCMD|TPM_LEFTALIGN|TPM_RIGHTBUTTON,
                                p.x,p.y,hwnd,nullptr);
    }
};
}
