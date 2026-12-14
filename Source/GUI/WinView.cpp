#include "GUI/WinView.h"
#include "pluginterfaces/gui/iplugviewcontentscalesupport.h"
#include "pluginterfaces/vst/ivstplugview.h"
#include "pluginterfaces/vst/ivstcontextmenu.h"
#include "GUI/Panel.h"
#include <cstring>

namespace nv::ui {
namespace {
class View final : public V::EditorView, public S::IPlugViewContentScaleSupport,
                   public V::IParameterFinder, public Frame {
    Plugin& plugin_;
    Panel panel_;
    float factor_=1;
    using Base=V::EditorView;
public:
    explicit View(Plugin& p):Base(&p),plugin_(p),panel_(p,*this) {
        const auto d=p.snapshot().ui;
        rect=S::ViewRect(0,0,d.width,d.height);
    }
    ~View() override { if(isAttached()) removed(); }
    DEFINE_INTERFACES
        DEF_INTERFACE(S::IPlugViewContentScaleSupport)
        DEF_INTERFACE(V::IParameterFinder)
    END_DEFINE_INTERFACES(Base)
    REFCOUNT_METHODS(Base)

    S::tresult PLUGIN_API isPlatformTypeSupported(S::FIDString type) override {
        return type && !std::strcmp(type,S::kPlatformTypeHWND)?S::kResultTrue:S::kResultFalse;
    }
    S::tresult PLUGIN_API attached(void* parent,S::FIDString type) override {
        if(!parent || isAttached() || isPlatformTypeSupported(type)!=S::kResultTrue) return S::kResultFalse;
        try {
            if(panel_.attach(static_cast<HWND>(parent),rect.getWidth(),rect.getHeight()))
                return Base::attached(parent,type);
        } catch(...) { panel_.detach(); }
        return S::kResultFalse;
    }
    S::tresult PLUGIN_API removed() override {
        panel_.detach();
        return Base::removed();
    }
    S::tresult PLUGIN_API canResize() override { return S::kResultTrue; }
    S::tresult PLUGIN_API findParameter(S::int32 x,S::int32 y,V::ParamID& id) override {
        const int p=panel_.parameterAt(x,y);
        if(!isAttached() || p<0) return S::kResultFalse;
        id=V::ParamID(p);
        return S::kResultTrue;
    }
    bool hostMenu(int p,int x,int y) override {
        S::FUnknownPtr<V::IComponentHandler3> handler(plugin_.getComponentHandler());
        if(!handler) return false;
        const auto id=V::ParamID(p);
        auto menu=S::owned(handler->createContextMenu(this,&id));
        return menu && menu->popup(x,y)==S::kResultTrue;
    }
    bool mayResize() const override { return plugFrame!=nullptr; }
    bool requestSize(int w,int h) override {
        S::ViewRect target(0,0,w,h);
        checkSizeConstraint(&target);
        if(!plugFrame) {
            if(isAttached()) return false;
            rect=target;
            return true;
        }
        return plugFrame->resizeView(this,&target)==S::kResultTrue;
    }
    S::tresult PLUGIN_API checkSizeConstraint(S::ViewRect* b) override {
        if(!b) return S::kInvalidArgument;
        int w=std::clamp(int(b->getWidth()),int(std::lround(840*factor_)),3840);
        int h=std::clamp(int(b->getHeight()),int(std::lround(560*factor_)),2400);
        if(w>2*h) h=(w+1)/2;
        if(5*w<6*h) w=(6*h+4)/5;
        b->right=b->left+w;
        b->bottom=b->top+h;
        return S::kResultTrue;
    }
    S::tresult PLUGIN_API onSize(S::ViewRect* b) override {
        if(!b || b->getWidth()<1 || b->getHeight()<1 || b->getWidth()>3840 || b->getHeight()>2400)
            return S::kInvalidArgument;
        Base::onSize(b);
        if(isAttached()) {
            panel_.resize(rect.getWidth(),rect.getHeight());
            auto d=plugin_.snapshot().ui;
            d.width=std::clamp(int(std::lround(rect.getWidth()/factor_)),840,3840);
            d.height=std::clamp(int(std::lround(rect.getHeight()/factor_)),560,2400);
            if(d!=plugin_.snapshot().ui) plugin_.preferences(d);
        }
        return S::kResultTrue;
    }
    S::tresult PLUGIN_API setContentScaleFactor(ScaleFactor f) override {
        if(!std::isfinite(f) || f<.75f || f>3.5f) return S::kResultFalse;
        if(f==factor_) return S::kResultTrue;
        const auto d=plugin_.snapshot().ui;
        const float prev=factor_;
        factor_=f;
        if(requestSize(int(std::lround(d.width*f)),int(std::lround(d.height*f)))) return S::kResultTrue;
        factor_=prev;
        return S::kResultFalse;
    }
    S::tresult PLUGIN_API onWheel(float distance) override {
        try { return panel_.wheel(distance)?S::kResultTrue:S::kResultFalse; }
        catch(...) { return S::kResultFalse; }
    }
};
}
S::IPlugView* makeView(Plugin& plugin) { return new View(plugin); }
DisplayOptions savedDisplay() { return localFiles().readPreferences(); }
} // namespace nv::ui
