#include "TestHost.h"
#include "MenuDriver.h"
#include "LibraryUI.h"
#include "Presets/Factory.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include "pluginterfaces/vst/ivstplugview.h"
#include <objidl.h>
#include <gdiplus.h>
#include <fstream>
#include <chrono>
#include <random>
#include <numbers>

namespace {
using namespace test;
using namespace nv;
struct Frame final: S::IPlugFrame {
    HWND window{};
    int refs=1,requests=0;
    S::tresult PLUGIN_API queryInterface(const S::TUID iid,void** out) override {
        QUERY_INTERFACE(iid,out,S::getTUID<S::FUnknown>(),S::FUnknown)
        QUERY_INTERFACE(iid,out,S::getTUID<S::IPlugFrame>(),S::IPlugFrame)
        *out=nullptr;return S::kNoInterface;
    }
    S::uint32 PLUGIN_API addRef() override { return ++refs; }
    S::uint32 PLUGIN_API release() override { return --refs; }
    S::tresult PLUGIN_API resizeView(S::IPlugView* view,S::ViewRect* b) override {
        ++requests;
        if(window) SetWindowPos(window,nullptr,0,0,b->getWidth(),b->getHeight(),SWP_NOZORDER|SWP_NOMOVE);
        return view->onSize(b);
    }
};
void capture(HWND child,const fs::path& path) {
    RECT rc{};
    check(GetClientRect(child,&rc),"editor client area");
    const int w=rc.right,h=rc.bottom;
    auto dc=CreateCompatibleDC(nullptr);
    BITMAPINFO info{};
    auto& header=info.bmiHeader;
    header.biSize=sizeof(header); header.biPlanes=1;
    header.biWidth=w;header.biHeight=-h;
    header.biBitCount=32;header.biCompression=BI_RGB;
    void* bits=nullptr;
    auto bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    check(bmp && bits,"capture bitmap");
    auto previous=SelectObject(dc,bmp);
    auto start=std::chrono::steady_clock::now();
    SendMessageW(child,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT);
    GdiFlush();
    auto duration=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    const auto* pixels=static_cast<const unsigned*>(bits);
    check(std::count_if(pixels,pixels+w*h,[&](unsigned v){return (v&0xffffff)!=(pixels[0]&0xffffff);})>w*h/6,
          "blank editor");
    namespace G=Gdiplus;
    G::GdiplusStartupInput config;
    ULONG_PTR token{};
    check(G::GdiplusStartup(&token,&config,nullptr)==G::Ok,"start PNG encoder");
    {
        G::Bitmap image(w,h,4*w,PixelFormat32bppRGB,static_cast<BYTE*>(bits));
        CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
        check(image.Save(path.c_str(),&png,nullptr)==G::Ok,"encode PNG");
    }
    G::GdiplusShutdown(token);
    SelectObject(dc,previous);
    DeleteObject(bmp);DeleteDC(dc);
    std::printf("Captured %s, %d x %d. WM_PRINTCLIENT %.2f ms.\n",path.filename().string().c_str(),w,h,duration);
}
struct Editor {
    Frame frame;
    Host& host;
    S::IPlugView* view;
    HWND child{};
    fs::path folder;
    explicit Editor(Host& h,const fs::path& output):host(h),view(h.control->createView(V::ViewType::kEditor)),folder(output) {
        check(view && view->canResize()==S::kResultTrue,"resizable editor");
        S::ViewRect r;
        ok(view->getSize(&r),"editor size");
        frame.window=CreateWindowExW(0,L"STATIC",L"NeoVox test host",WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN,
            1,1,r.getWidth(),r.getHeight(),nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        check(frame.window,"parent");
        ok(view->setFrame(&frame),"setFrame");
        std::puts("Attaching native editor");
        ok(view->attached(frame.window,S::kPlatformTypeHWND),"attach");
        child=GetWindow(frame.window,GW_CHILD);
        check(child,"child window");
        std::puts("Painting native editor");
        paint();
    }
    ~Editor() {
        std::puts("Removing native editor");
        ok(view->removed(),"remove");
        check(!IsWindow(child),"orphan child");
        ok(view->setFrame(nullptr),"remove frame");
        view->release();
        check(frame.refs==1,"frame lifetime");
        DestroyWindow(frame.window);
    }
    void paint() {
        RedrawWindow(child,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW);
    }
    void shot(const char* name) { capture(child,folder/(std::string(name)+".png")); }
    void click(int x,int y) {
        SendMessageW(child,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
        SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(x,y));
        paint();
    }
    void menu(int x,int y,std::initializer_list<int> keys) {
        MenuDriver drive(child,keys);
        click(x,y);
    }
    void drag(int x,int y,int u,int v) {
        SendMessageW(child,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
        for(int i=1;i<=5;++i)
            SendMessageW(child,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(x+(u-x)*i/5,y+(v-y)*i/5));
        SendMessageW(child,WM_LBUTTONUP,0,MAKELPARAM(u,v));
        paint();
    }
    void scale(float factor) {
        auto* dpi=query<S::IPlugViewContentScaleSupport>(view);
        ok(dpi->setContentScaleFactor(factor),"HiDPI");
        dpi->release();
    }
    void resize(int w,int h) {
        S::ViewRect r(0,0,w,h);
        ok(view->checkSizeConstraint(&r),"constraints");
        ok(frame.resizeView(view,&r),"resize");
        RECT b{};
        GetClientRect(child,&b);
        check(b.right==r.getWidth() && b.bottom==r.getHeight(),"child resize");
        paint();
    }
    void feed(const std::vector<float>& audio,int n) {
        std::array<float,1024> l,r;
        V::AudioBusBuffers source,dest;
        source.numChannels=dest.numChannels=2;
        float* ptr[]={l.data(),r.data()};
        source.channelBuffers32=dest.channelBuffers32=ptr;
        V::ProcessData data;
        data.symbolicSampleSize=V::kSample32;
        data.numInputs=data.numOutputs=1;
        data.inputs=&source;data.outputs=&dest;
        for(int i=0;i<n;++i) {
            for(int j=0;j<1024;++j) l[j]=r[j]=audio[(1024*i+j)%audio.size()];
            data.numSamples=1024;
            ok(host.processor->process(data),"editor audio");
            for(int j=0;j<1024;++j) check(std::isfinite(l[j]) && l[j]==r[j],"stereo audio");
            if(i%48==47 || i+1==n) {
                Sleep(46);
                SendMessageW(child,WM_TIMER,1,0);
            }
        }
        SendMessageW(child,WM_MOUSELEAVE,0,0);
        paint();
    }
};
std::vector<float> material(const char* file) {
    if(file) {
        std::ifstream input(file,std::ios::binary);
        std::vector<float> samples(48000*8);
        check(bool(input.read(reinterpret_cast<char*>(samples.data()),samples.size()*sizeof(float))),"voice input");
        return samples;
    }
    std::mt19937 rng(4811);
    std::normal_distribution<float> noise(0,.026f);
    std::vector<float> samples(48000*6);
    for(size_t i=0;i<samples.size();++i) {
        float t=2*std::numbers::pi_v<float>*float(i)/48000.f;
        samples[i]=.08f*std::sin(60*t)+.18f*std::sin(210*t)*(.6f+.35f*std::cos(2*t))+noise(rng);
    }
    return samples;
}
void exercise(Host& host,const fs::path& folder,const std::vector<float>& audio);
}
int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    test::check(argc>=3,"editor_tests module directory [eight-second-48k-mono.f32]");
    auto output=test::fs::absolute(argv[2]);
    test::fs::create_directories(output);
    auto signal=material(argc>3?argv[3]:nullptr);
    {
        test::Library lib(argv[1]);
        test::Host host(lib);
        host.restore(nv::Session{});
        host.start();
        exercise(host,output,signal);
        if(argc==5 && std::string_view(argv[4])=="--disposable-profile") {
            Editor ui(host,output);
            exerciseLibrary(ui,host,output);
        }
    }
    std::puts("Editor integration passed.");
}
namespace {
void exercise(Host& host,const fs::path& folder,const std::vector<float>& audio) {
    {
        Editor ui(host,folder);
        const auto initial=host.state();
        ui.shot("start");
        auto* finder=query<V::IParameterFinder>(ui.view);
        V::ParamID tag=0;
        ok(finder->findParameter(108,561,tag),"host parameter finder");
        check(tag==id(Denoise,Amount),"dial VST3 parameter");
        ok(finder->findParameter(1037,35,tag),"host bypass finder");
        check(tag==MasterBypass,"host bypass ID");
        check(finder->findParameter(46,27,tag)==S::kResultFalse,"unassigned logo");
        finder->release();
        ui.feed(audio,225);
        auto bilingual=[&](const char* name) {
            const auto before=host.state();
            ui.shot(name);
            auto display=before;
            display.ui.language=1;
            host.restore(display);
            ui.paint();
            auto translated=std::string(name)+"-es";
            ui.shot(translated.c_str());
            check(host.state().current()==before.current(),"translation must preserve settings");
            host.restore(before);
            ui.paint();
        };
        bilingual("simple");
        check(initial==host.state(),"drawing must not modify state");
        const int events=host.handler.started;
        ui.drag(108,561,108,523);
        auto edited=host.state();
        check(host.get(id(Denoise,Amount))>.85 && host.handler.started==events+1 && host.handler.ended==host.handler.started,
              "dial gesture");
        ui.click(749,36);
        check(initial==host.state(),"undo grouped drag");
        ui.click(787,36);
        check(edited==host.state(),"redo drag");
        ui.click(645,36);
        check(host.state().bank==1 && host.state().current()==initial.current(),"bank B");
        ui.click(604,36);
        ui.click(688,36);
        ui.click(645,36);
        check(host.state().current()==edited.current(),"copy A to B");
        ui.click(749,36);
        ui.click(749,36);
        check(host.state().bank==0 && host.state().banks[1]==initial.current(),"undo bank copy");
        ui.click(1042,36);
        check(host.get(MasterBypass)==1,"master bypass");
        ui.click(1042,36);
        ui.click(631,710);
        check(host.get(LevelMatch)==1,"match");
        ui.click(350,722);
        check(host.get(MasterMix)>.3 && host.get(MasterMix)<.5,"global wet");
        ui.click(544,36);
        check(host.state().current()==initial.current(),"next from custom selects factory default");
        ui.click(544,36);
        check(host.get(Profile)>.65 && host.handler.restarts>0,"preset and latency restart request");
        host.restore(initial);
        ui.click(146,103);
        check(host.state().ui.advanced==1 && host.state().current()==initial.current(),"advanced without sound changes");
        bilingual("advanced");
        ui.click(756,103);
        check(host.state().ui.view==1,"output history");
        ui.click(364,154);
        check(host.state().ui.view==4,"input history");
        ui.shot("input");
        ui.click(859,103);
        check(host.state().ui.view==2,"split");
        bilingual("split");
        ui.click(975,103);
        check(host.state().ui.view==3,"difference");
        bilingual("difference");
        ui.click(640,103);
        ui.click(110,206);
        check(host.state().ui.selected==DeClip,"select stage");
        ui.click(251,211);
        check(host.get(id(DeClip,Enabled))==1,"stage power");
        ui.click(489,557);
        check(host.get(id(DeClip,Bypass))==1,"stage bypass");
        ui.drag(42,210,41,519);
        check(host.state().current().order()[6]==DeClip,"reorder");
        ui.click(249,157);
        check(host.state().current().order()==recommended,"restore order");
        ui.drag(522,193,545,195);
        check(host.state().current()[Crossovers]>112,"crossover drag");
        ui.click(340,452);
        check(host.get(BandDepth)<.5,"band depth");
        ui.click(414,409);
        check(host.get(BandSolo)==1,"solo");
        ui.click(319,408);
        check(host.get(BandEnabled)==0,"band switch");
        ui.click(1110,154);
        check(host.get(BandDepth)==1 && host.get(BandEnabled)==1 && host.get(BandSolo)==0 &&
              host.state().current().edges(48000)==defaultEdges,"reset bands");
        auto base=host.state();
        ui.click(307,104);
        ui.feed(audio,204);
        check(base==host.state(),"automatic analysis must wait for Apply");
        bilingual("suggestions");
        ui.click(1060,343);
        check(host.state().current().active(DeHum),"apply recommendation");
        ui.click(749,36);
        check(host.state().current()==base.current(),"undo recommendations");
        std::puts("Grouped edits, A/B, preset, bypass, chain, crossovers, band controls and advisor passed.");
        auto look=initial;
        look.ui.advanced=1;
        look.ui.language=1;
        for(int i=0;i<5;++i) {
            look.ui.theme=i;
            look.ui.selected=int(std::array{Denoise,DeClick,DeHum,DeBreath,DeReverb}[i]);
            host.restore(look);
            ui.paint();
            auto name="es-"+std::to_string(i);
            ui.shot(name.c_str());
            check(host.state().current()==initial.current(),"theme and language must preserve audio");
        }
        look.ui.theme=0;
        look.ui.selected=Denoise;
        host.restore(look);
        ui.resize(512,420);
        check(host.state().ui.width==840 && host.state().ui.height==560,"minimum size");
        ui.shot("small");
        ui.resize(1160,754);
        ui.scale(1.5f);
        check(host.state().ui.width==1160 && host.state().ui.height==754,"DPI retains nominal size");
        ui.shot("hidpi");
        ui.scale(1);
        ui.resize(1380,740);
        ui.shot("wide");
        ui.resize(1160,754);
        check(ui.frame.requests>=6,"resize notifications");
        host.restore(initial);
    }
    {
        Editor second(host,folder);
        const auto initial=host.state();
        second.menu(901,35,{VK_END,VK_RETURN});
        check(host.state().current().quality()==Quality::Live,"quality menu");
        second.menu(385,36,{VK_HOME,VK_RIGHT,VK_HOME,VK_DOWN,VK_RETURN});
        check(host.state().current()==factory()[1].sound,"factory submenu");
        second.menu(385,36,{VK_END,VK_RETURN});
        check(host.state().current()==initial.current(),"restore factory defaults");
        second.menu(1118,36,{VK_HOME,VK_RIGHT,VK_END,VK_RETURN});
        check(host.state().ui.theme==4,"theme popup");
        second.menu(1118,36,{VK_HOME,VK_DOWN,VK_RIGHT,VK_END,VK_RETURN});
        check(host.state().ui.language==1,"language popup");
        second.menu(1118,102,{VK_HOME,VK_RIGHT,VK_END,VK_RETURN});
        check(host.state().ui.resolution==3,"FFT resolution menu");
        second.menu(1118,102,{VK_HOME,VK_DOWN,VK_RIGHT,VK_END,VK_RETURN});
        check(host.state().ui.smoothing==3,"FFT smoothing menu");
        second.menu(1118,102,{VK_HOME,VK_DOWN,VK_DOWN,VK_RIGHT,VK_END,VK_RETURN});
        check(host.state().ui.speed==2,"display speed menu");
        second.menu(1118,102,{VK_HOME,VK_DOWN,VK_DOWN,VK_DOWN,VK_RIGHT,VK_END,VK_RETURN});
        check(host.state().ui.zoom==2,"FFT zoom menu");
        second.menu(1118,102,{VK_END,VK_UP,VK_UP,VK_RIGHT,VK_END,VK_RETURN});
        check(host.state().ui.history==3,"history length menu");
        second.menu(1118,102,{VK_END,VK_UP,VK_RIGHT,VK_END,VK_RETURN});
        check(host.state().ui.curves==7,"spectrum curves menu");
        check(host.state().current()==initial.current(),"display menus changed audio");
        std::puts("Quality, factory, restore, theme, language, FFT and history popup gestures passed.");
        second.click(146,103);
        check(host.state().ui.advanced==1,"reopen and interact");
        host.restore(Session{});
    }
    std::puts("Five themes, English/Spanish, minimum size, 150% scaling, widescreen and reopening passed.");
}
}
