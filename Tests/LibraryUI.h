#pragma once
#include "TestHost.h"
#include "Presets/Files.h"
#include <shlobj.h>
#include <commdlg.h>
#include <dlgs.h>

namespace test {
// Opt in only on a fresh, disposable profile. The modal handler is restricted
// to this test host's thread and root window. It will only acknowledge a
// deletion that spells out the expected, newly created fixture name.
class TestDialog {
    HWND owner_;
    std::wstring name_;
    bool deletion_;
    bool responded_=false;
    static constexpr UINT_PTR timer=0x5E18;
    inline static thread_local TestDialog* active_{};
    static BOOL CALLBACK inspect(HWND dialog,LPARAM data) {
        auto& self=*reinterpret_cast<TestDialog*>(data);
        wchar_t cls[40]{};
        if(!IsWindowVisible(dialog) || GetAncestor(dialog,GA_ROOTOWNER)!=GetAncestor(self.owner_,GA_ROOTOWNER)
           || !GetClassNameW(dialog,cls,40) || std::wcscmp(cls,L"#32770")!=0)
            return TRUE;
        if(self.deletion_) {
            if(!GetDlgItem(dialog,IDYES) || !GetDlgItem(dialog,IDNO)) return TRUE;
            bool found=false;
            for(HWND item=GetWindow(dialog,GW_CHILD);item;item=GetWindow(item,GW_HWNDNEXT)) {
                wchar_t text[1024]{};
                GetWindowTextW(item,text,1024);
                if(std::wcsstr(text,self.name_.c_str())) found=true;
            }
            check(found,"unexpected delete confirmation");
            PostMessageW(dialog,WM_COMMAND,IDYES,0);
        } else {
            auto edit=GetDlgItem(dialog,cmb13);
            if(!edit) edit=GetDlgItem(dialog,edt1);
            if(!edit || !GetDlgItem(dialog,IDOK)) return TRUE;
            check(SetWindowTextW(edit,self.name_.c_str())!=0,"set file dialog path");
            PostMessageW(dialog,WM_COMMAND,IDOK,0);
        }
        self.responded_=true;
        KillTimer(self.owner_,timer);
        return FALSE;
    }
    static void CALLBACK tick(HWND,UINT,UINT_PTR,DWORD) {
        if(active_ && !active_->responded_)
            EnumThreadWindows(GetCurrentThreadId(),inspect,reinterpret_cast<LPARAM>(active_));
    }
public:
    TestDialog(HWND w,const std::wstring& name,bool deletion=false)
        :owner_(w),name_(name),deletion_(deletion) {
        active_=this;
        check(SetTimer(w,timer,120,tick)!=0,"dialog timer");
    }
    ~TestDialog() {
        active_=nullptr;
        KillTimer(owner_,timer);
        check(responded_,"missing file or confirmation dialog");
    }
    TestDialog(const TestDialog&)=delete;
    TestDialog& operator=(const TestDialog&)=delete;
};

template<class Editor>
void exerciseLibrary(Editor& ui, Host& host,const fs::path& output) {
    wchar_t userPath[MAX_PATH]{};
    check(SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,userPath)),
          "disposable test profile");
    nv::Files store(fs::path(userPath)/"NeoVox Pro");
    check(store.list().empty(),"preset UI test requires an empty disposable profile");
    const auto destination=output/L"NV Library Test Export.nvx";
    check(!fs::exists(destination),"test export already exists");
    const auto initial=host.state();
    auto naming=[&](const wchar_t* name,bool cancel=false,bool invalid=false) {
        const auto edit=FindWindowExW(ui.child,nullptr,L"Edit",nullptr);
        check(edit!=nullptr,"preset name field");
        check(SetWindowTextW(edit,name)!=0,"preset name entry");
        SendMessageW(edit,WM_KEYDOWN,cancel?VK_ESCAPE:VK_RETURN,1);
        MSG msg;
        check(PeekMessageW(&msg,ui.child,WM_APP+23,WM_APP+23,PM_REMOVE)!=0,"preset name key delivery");
        DispatchMessageW(&msg);
        ui.paint();
        check(bool(IsWindow(edit))==invalid,"preset name validation");
    };
    ui.drag(108,561,108,523);
    const auto sound=host.state().current();
    check(sound!=initial.current(),"library change");
    ui.menu(385,36,{VK_HOME,VK_DOWN,VK_DOWN,VK_RETURN});
    naming(L"CON",false,true);
    naming(L"Cancel",true);
    check(store.list().empty(),"Escape must not save");
    ui.menu(385,36,{VK_HOME,VK_DOWN,VK_DOWN,VK_RETURN});
    naming(L"NV-UI-A");
    nv::Settings saved;
    check(store.load(L"NV-UI-A",saved) && saved==sound,"saved from editor");
    std::puts("Preset name validation, cancel and save passed.");
    ui.menu(385,36,{VK_HOME,VK_DOWN,VK_DOWN,VK_DOWN,VK_RIGHT,VK_HOME,VK_RETURN});
    naming(L"NV-UI-B");
    check(store.load(L"NV-UI-B",saved) && saved==sound && !store.load(L"NV-UI-A",saved),"rename from editor");
    ui.menu(385,36,{VK_HOME,VK_DOWN,VK_DOWN,VK_DOWN,VK_DOWN,VK_RIGHT,VK_HOME,VK_RETURN});
    naming(L"NV-UI-C");
    check(store.load(L"NV-UI-C",saved) && saved==sound,"duplicate from editor");
    ui.menu(385,36,{VK_END,VK_RETURN});
    check(host.state().current()==initial.current(),"reset after save");
    ui.menu(385,36,{VK_HOME,VK_DOWN,VK_RIGHT,VK_HOME,VK_RETURN});
    check(host.state().current()==sound,"recall from editor");
    std::puts("Preset rename, duplicate and recall passed.");
    {
        TestDialog exportFile(ui.child,destination.wstring());
        ui.menu(385,36,{VK_END,VK_UP,VK_RETURN});
    }
    nv::Session exported;
    check(nv::Files::read(destination,exported) && exported.current()==sound,"exported preset");
    ui.menu(385,36,{VK_END,VK_RETURN});
    {
        TestDialog importFile(ui.child,destination.wstring());
        ui.menu(385,36,{VK_END,VK_UP,VK_UP,VK_RETURN});
    }
    naming(L"NV-UI-D");
    check(store.load(L"NV-UI-D",saved) && saved==sound && host.state().current()==sound,"imported preset");
    std::puts("Native export and import dialogs passed.");
    for(auto name:{L"NV-UI-B",L"NV-UI-C",L"NV-UI-D"}) {
        const auto files=store.list();
        check(!files.empty() && files.front()==name && store.load(name,saved) && saved==sound,"owned fixture");
        TestDialog confirmation(ui.child,name,true);
        ui.menu(385,36,{VK_END,VK_UP,VK_UP,VK_UP,VK_RIGHT,VK_HOME,VK_RETURN});
        check(!store.load(name,saved),"confirmed deletion");
    }
    check(store.list().empty(),"fixture cleanup");
    check(fs::remove(destination),"remove test export");
    host.restore(initial);
    std::puts("Confirmed deletion of three temporary test presets passed.");
}
} // namespace test
