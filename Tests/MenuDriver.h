#pragma once
#include "TestHost.h"
#include <initializer_list>

// A popup uses a nested Windows message loop. Deliver keys only to the
// editor window in this process. No desktop key injection or global hooks.
namespace test {
class MenuDriver {
    HWND owner_;
    static constexpr UINT_PTR timer=0x5E17;
    static void CALLBACK timeout(HWND w,UINT,UINT_PTR id,DWORD) {
        KillTimer(w,id);
        EndMenu();
        check(false,"popup action timed out");
    }
public:
    MenuDriver(HWND child,std::initializer_list<int> keys) : owner_(child) {
        check(SetTimer(child,timer,3000,timeout)!=0,"popup timeout");
        for(int vk:keys) {
            check(PostMessageW(child,WM_KEYDOWN,vk,1)!=0,"menu key down");
            check(PostMessageW(child,WM_KEYUP,vk,0xc0000001)!=0,"menu key up");
        }
    }
    MenuDriver(const MenuDriver&)=delete;
    MenuDriver& operator=(const MenuDriver&)=delete;
    ~MenuDriver() {
        KillTimer(owner_,timer);
        MSG msg;
        while(PeekMessageW(&msg,owner_,WM_KEYFIRST,WM_KEYLAST,PM_REMOVE)) {}
    }
};
}
