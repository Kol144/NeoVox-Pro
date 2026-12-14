#include "GUI/Panel.h"
#include "GUI/Menus.h"
#include <commctrl.h>
#include <commdlg.h>

namespace nv::ui {
namespace {
constexpr UINT nameMessage=WM_APP+23;
LRESULT CALLBACK editProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR) {
    if(msg==WM_KEYDOWN && (wp==VK_RETURN || wp==VK_ESCAPE)) {
        PostMessageW(GetParent(h),nameMessage,wp,0);
        return 0;
    }
    if(msg==WM_CHAR && (wp==VK_RETURN || wp==VK_ESCAPE)) return 0;
    return DefSubclassProc(h,msg,wp,lp);
}
std::wstring caption(std::wstring text) {
    for(size_t pos=0;(pos=text.find(L'&',pos))!=std::wstring::npos;pos+=2) text.insert(pos,L"&");
    return text;
}
}
void Panel::presetsMenu(const Hit& h) {
    Menu root,factoryMenu,users,erase,rename,duplicate;
    const auto list=files_.list();
    const auto& all=factory();
    const int current=findPreset(sound());
    for(int i=0;i<int(all.size());++i)
        factoryMenu.item(100+i,words::wide(all[i].name),i==current);
    for(int i=0;i<int(list.size());++i) {
        const auto text=caption(list[i].wstring());
        users.item(1000+i,text,list[i]==userName_ && sound()==namedSound_);
        rename.item(2000+i,text);
        duplicate.item(3000+i,text);
        erase.item(4000+i,text);
    }
    root.sub(t(words::factory),factoryMenu);
    root.sub(t(words::user),users,!list.empty());
    root.divider();
    root.item(1,t(words::saveAs));
    root.sub(t(words::rename),rename,!list.empty());
    root.sub(t(words::duplicate),duplicate,!list.empty());
    root.sub(t(words::erase),erase,!list.empty());
    root.divider();
    root.item(2,t(words::open));
    root.item(3,t(words::exportFile));
    root.item(4,t(words::restore));
    const int cmd=root.open(hwnd_,h.area,scale_);
    sync();
    if(cmd==1) startNaming(NameOp::Save,L"",sound());
    else if(cmd==2 || cmd==3) transfer(cmd==2);
    else if(cmd==4 || (cmd>=100 && cmd<100+int(all.size()))) {
        edits_.apply(all[cmd==4?0:cmd-100].sound);
        userName_.clear();
    } else if(cmd>=1000 && cmd<5000 && cmd%1000<int(list.size())) {
        const auto& stem=list[cmd%1000];
        if(cmd>=4000) {
            std::wstring question=std::wstring(t(words::confirmDelete))+L"\n\n"+stem.wstring();
            if(MessageBoxW(hwnd_,question.c_str(),L"NeoVox Pro",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES) {
                if(!files_.erase(stem)) notice(words::fileError);
                else if(userName_==stem) userName_.clear();
            }
            return;
        }
        Settings loaded;
        if(!files_.load(stem,loaded)) { notice(words::invalidFile);return; }
        if(cmd>=3000) startNaming(NameOp::Duplicate,stem.wstring()+t(words::copySuffix),loaded);
        else if(cmd>=2000) startNaming(NameOp::Rename,stem.wstring(),loaded);
        else {
            edits_.apply(loaded);
            userName_=stem;
            namedSound_=loaded;
        }
    }
}
void Panel::transfer(bool importing) {
    wchar_t path[32768]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof(dialog);
    dialog.hwndOwner=hwnd_;
    dialog.lpstrFilter=L"NeoVox Pro (*.nvx)\0*.nvx\0\0";
    dialog.lpstrFile=path;
    dialog.nMaxFile=DWORD(std::size(path));
    dialog.lpstrDefExt=L"nvx";
    dialog.lpstrTitle=t(importing?words::open:words::exportFile);
    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT|OFN_HIDEREADONLY|OFN_PATHMUSTEXIST|
                 (importing?OFN_FILEMUSTEXIST:OFN_OVERWRITEPROMPT);
    if(!(importing?GetOpenFileNameW(&dialog):GetSaveFileNameW(&dialog))) {
        if(CommDlgExtendedError()) notice(words::fileError);
        return;
    }
    if(importing) {
        Session loaded;
        if(!Files::read(path,loaded)) { notice(words::invalidFile);return; }
        startNaming(NameOp::Import,Files::Path(path).stem().wstring(),loaded.current());
    } else {
        notice(Files::write(path,controller_.snapshot(),true)?words::saved:words::failed);
    }
}
void Panel::startNaming(NameOp op,const std::wstring& name,const Settings& content) {
    if(naming_!=NameOp::None) return;
    naming_=op;
    pendingName_=name;
    pendingSound_=content;
    nameEdit_=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",name.c_str(),
        WS_VISIBLE|WS_CHILD|ES_AUTOHSCROLL,0,0,20,20,hwnd_,nullptr,module_,nullptr);
    if(!nameEdit_) { naming_=NameOp::None;notice(words::failure);return; }
    SetWindowSubclass(nameEdit_,editProc,1,0);
    SendMessageW(nameEdit_,EM_SETLIMITTEXT,120,0);
    layoutName();
    SetFocus(nameEdit_);
    SendMessageW(nameEdit_,EM_SETSEL,0,-1);
    invalidate();
}
void Panel::layoutName() {
    if(!nameEdit_) return;
    HFONT font=CreateFontW(-int(std::lround(18*scale_)),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    if(font) {
        SendMessageW(nameEdit_,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
        if(editFont_) DeleteObject(editFont_);
        editFont_=font;
    }
    auto px=[&](float v){return int(std::lround(v*scale_));};
    SetWindowPos(nameEdit_,HWND_TOP,px(W*.5f-207),px(H*.5f-24),px(414),px(34),SWP_NOACTIVATE);
}
void Panel::confirmName() {
    if(naming_==NameOp::None) return;
    wchar_t text[121]{};
    if(GetWindowTextLengthW(nameEdit_)>120 || GetWindowTextW(nameEdit_,text,121)<=0) {
        notice(words::nameInUse);
        return;
    }
    const Files::Path stem=text;
    if(!Files::validName(stem)) { notice(words::nameInUse);return; }
    if(naming_==NameOp::Rename) {
        if(stem!=pendingName_ && !files_.rename(pendingName_,stem)) { notice(words::nameInUse);return; }
        if(pendingName_==userName_) userName_=stem;
    } else {
        if(!files_.save(stem,pendingSound_)) {
            notice(files_.list().size()>=Files::maxSlots?words::libraryFull:words::failed);
            return;
        }
        if(naming_==NameOp::Import) edits_.apply(pendingSound_);
        if(naming_!=NameOp::Duplicate) { userName_=stem;namedSound_=pendingSound_; }
    }
    endNaming();
    notice(words::saved);
}
void Panel::endNaming() {
    if(nameEdit_) {
        if(IsWindow(nameEdit_)) DestroyWindow(nameEdit_);
        nameEdit_=nullptr;
    }
    if(editFont_) {DeleteObject(editFont_);editFont_=nullptr;}
    naming_=NameOp::None;
    invalidate();
}
} // namespace nv::ui
