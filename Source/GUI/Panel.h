#pragma once
#include "Analysis/Scope.h"
#include "Localization/Strings.h"
#include "Presets/Edits.h"
#include "Presets/Factory.h"
#include "Presets/Files.h"
#include "GUI/Design.h"
#include <vector>

namespace nv::ui {
struct Frame {
    virtual bool requestSize(int width,int height)=0;
    virtual bool mayResize() const=0;
    virtual bool hostMenu(int p,int x,int y)=0;
protected:
    ~Frame()=default;
};
Files localFiles();
class Panel {
public:
    Panel(Controller&,Frame&);
    ~Panel();
    bool attach(HWND parent,int w,int h);
    void detach();
    void resize(int w,int h);
    bool wheel(float distance);
    int parameterAt(int x,int y) const noexcept;
private:
    enum class Action {
        None,Toggle,Fader,Dial,Choice,Edge,Resize,Stage,ResetOrder,ResetBands,View,Tab,Curve,Freeze,
        Preferences,Quality,Analyze,Apply,Cancel,ScopeMenu,Presets,Step,Undo,Redo,Bank,Copy,Confirm
    };
    enum class NameOp { None,Save,Duplicate,Rename,Import };
    struct Hit {
        Box area{};
        Action action=Action::None;
        int id=0;
        std::wstring hint;
    };
    struct Drag {
        Hit hit;
        POINT screen{};
        float x=0,y=0,original=0;
        int dest=0,width=0,height=0;
    };
    Controller& controller_;
    Frame& frame_;
    Telemetry& meters_;
    Edits edits_;
    Files files_;
    Scope scope_;
    Session state_;
    DisplayOptions options_,initial_;
    words::Locale t;
    Palette color_{};
    Buffer buffer_;
    HWND hwnd_=nullptr,nameEdit_=nullptr;
    HFONT editFont_=nullptr;
    HINSTANCE module_=nullptr;
    std::wstring className_;
    ATOM atom_=0;
    NameOp naming_=NameOp::None;
    Settings namedSound_,pendingSound_;
    Files::Path userName_,pendingName_;
    std::wstring notice_;
    ULONGLONG noticeEnd_=0,hoverTime_=0,nextMemory_=0,nextPaint_=0;
    float memoryMiB_=0;
    float scale_=1,W=1160,H=754,mx_=-1,my_=-1;
    Box plot_,chainRows_;
    std::vector<Hit> hits_;
    std::vector<Ink> heat_;
    Drag drag_;
    bool paused_=false,over_=false,owner_=false,showTip_=false;
    std::array<float,6> reduction_{};
    std::array<float,2> meter_{};
    std::array<float,moduleCount> change_{};
    int fps() const;
    const Settings& sound() const { return state_.current(); }
    void invalidate();
    void sync();
    void commitUI();
    void tick();
    void paint(HDC,int w,int h);
    void render(Canvas&);
    void header(Canvas&);
    void toolbar(Canvas&);
    void simple(Canvas&,Box);
    void chain(Canvas&,Box);
    void stages(Canvas&,Box);
    void bands(Canvas&,Box);
    void footer(Canvas&);
    void graph(Canvas&,Box);
    void spectrum(Canvas&,Box);
    void waterfall(Canvas&,Box);
    void review(Canvas&,Box);
    void overlay(Canvas&);
    void dial(Canvas&,Box,Module,Ink,bool compact=false);
    void fader(Canvas&,Box,int,std::wstring_view,Ink,bool compact=false);
    void power(Canvas&,Box,Module,Ink);
    void activity(Canvas&,Box,Module,Ink);
    void icon(Canvas&,Box,Symbol,Action,int,std::wstring_view,Ink,bool enabled=true);
    void button(Canvas&,Box,std::wstring_view,Action,int,std::wstring_view,bool on=false,Ink ink=0,bool strong=false);
    void hit(Box,Action,int,std::wstring_view);
    Hit find(float x,float y) const;
    std::wstring valueText(int p) const;
    void setPoint(int,int);
    void press(bool second);
    void move(int modifiers);
    void finish(bool apply);
    void invoke(const Hit&);
    void settingsMenu(const Hit&);
    void displayMenu(const Hit&);
    void choiceMenu(const Hit&);
    void presetsMenu(const Hit&);
    void transfer(bool importing);
    void startNaming(NameOp,const std::wstring&,const Settings&);
    void layoutName();
    void confirmName();
    void endNaming();
    void notice(words::Phrase);
    static LRESULT CALLBACK dispatch(HWND,UINT,WPARAM,LPARAM);
    LRESULT event(UINT,WPARAM,LPARAM);
};
} // namespace nv::ui
