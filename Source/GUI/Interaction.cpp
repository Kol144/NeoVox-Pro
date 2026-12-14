#include "GUI/Panel.h"

namespace nv::ui {
void Panel::hit(Box b,Action a,int id,std::wstring_view hint) {
    hits_.push_back({b,a,id,std::wstring(hint)});
}
Panel::Hit Panel::find(float x,float y) const {
    for(auto i=hits_.rbegin();i!=hits_.rend();++i) if(i->area.has(x,y)) return *i;
    return {};
}
int Panel::parameterAt(int x,int y) const noexcept {
    for(auto h=hits_.rbegin();h!=hits_.rend();++h) {
        if(!h->area.has(x/scale_,y/scale_)) continue;
        switch(h->action) {
            case Action::Fader:case Action::Dial:case Action::Toggle:case Action::Choice:
            case Action::Quality:case Action::Edge:return h->id;
            case Action::Stage:return Order;
            default:return -1;
        }
    }
    return -1;
}
void Panel::setPoint(int x,int y) {
    const float px=x/scale_,py=y/scale_;
    if(mx_!=px || my_!=py) { hoverTime_=GetTickCount64();showTip_=false; }
    mx_=px;my_=py;
}
void Panel::press(bool second) {
    if(drag_.hit.action!=Action::None) return;
    showTip_=false;
    hoverTime_=GetTickCount64();
    const auto h=find(mx_,my_);
    if(h.action==Action::None) return;
    sync();
    const bool adjustable=h.action==Action::Fader || h.action==Action::Dial || h.action==Action::Edge;
    if(second && adjustable) {
        edits_.set(h.id,specs()[h.id].initial);
    } else if(adjustable || h.action==Action::Resize || h.action==Action::Stage) {
        drag_={};
        drag_.x=mx_; drag_.y=my_;
        drag_.hit=h;
        drag_.dest=h.id;
        RECT rc{};
        GetClientRect(hwnd_,&rc);
        drag_.width=rc.right; drag_.height=rc.bottom;
        GetCursorPos(&drag_.screen);
        SetCapture(hwnd_);
        if(adjustable) {
            drag_.original=sound()[h.id];
            edits_.start(h.id);
            if(h.action==Action::Fader && !(GetKeyState(VK_SHIFT)&0x8000)) move(0);
        }
    } else invoke(h);
    invalidate();
}
void Panel::move(int keys) {
    const auto& h=drag_.hit;
    if(h.action==Action::Resize) {
        POINT p;
        if(GetCursorPos(&p)) frame_.requestSize(drag_.width+p.x-drag_.screen.x,drag_.height+p.y-drag_.screen.y);
    } else if(h.action==Action::Stage) {
        drag_.dest=std::clamp(int((my_-chainRows_.y)*float(moduleCount)/chainRows_.h),0,int(moduleCount)-1);
    } else if(h.action==Action::Fader || h.action==Action::Dial || h.action==Action::Edge) {
        const auto& spec=specs()[h.id];
        const float sensitivity=(keys&MK_SHIFT)?.12f:1.f;
        if(h.action==Action::Dial) {
            edits_.move(spec.plain(spec.normalize(drag_.original)+sensitivity*(drag_.y-my_+(mx_-drag_.x)*.35f)/135.f));
        } else if(h.action==Action::Fader) {
            double amount=(mx_-h.area.x)/h.area.w;
            if(keys&MK_SHIFT) amount=spec.normalize(drag_.original)+(mx_-drag_.x)*sensitivity/h.area.w;
            edits_.move(spec.plain(amount));
        } else {
            auto edges=controller_.snapshot().current().edges(meters_.sampleRate.load());
            const int i=h.id-Crossovers;
            const auto v=scope_.frequency(std::clamp((mx_-plot_.x)/plot_.w,0.f,1.f));
            const float lo=i?edges[i-1]+5.f:20.f;
            const float hi=i<4?edges[i+1]-5.f:std::min(22000.f,meters_.sampleRate.load()*.499f);
            edits_.move(std::clamp(std::round(v),lo,std::max(lo,hi)));
        }
    }
    invalidate();
}
void Panel::finish(bool apply) {
    if(drag_.hit.action==Action::None) return;
    auto d=drag_;
    drag_={};
    if(GetCapture()==hwnd_) ReleaseCapture();
    edits_.finish();
    if(apply && d.hit.action==Action::Stage) {
        auto order=controller_.snapshot().current().order();
        const int from=d.hit.id,to=d.dest;
        options_.selected=order[from];
        if(to!=from && chainRows_.expand(20,18).has(mx_,my_)) {
            if(from<to) std::rotate(order.begin()+from,order.begin()+from+1,order.begin()+to+1);
            else std::rotate(order.begin()+to,order.begin()+from,order.begin()+from+1);
            edits_.set(Order,float(encodeOrder(order)));
        }
        commitUI();
    }
    invalidate();
}
bool Panel::wheel(float distance) {
    if(!hwnd_ || !std::isfinite(distance) || drag_.hit.action!=Action::None) return false;
    auto h=find(mx_,my_);
    if(h.action!=Action::Fader && h.action!=Action::Dial && h.action!=Action::Edge) return false;
    const auto& spec=specs()[h.id];
    const auto current=controller_.snapshot().current()[h.id];
    const float factor=(GetKeyState(VK_SHIFT)&0x8000)?.002f:.02f;
    float delta=spec.steps()?1.f:factor*(spec.high-spec.low);
    if(h.action==Action::Edge) delta=std::max(1.f,current*factor);
    edits_.set(h.id,current+distance*delta);
    invalidate();
    return true;
}
void Panel::invoke(const Hit& h) {
    switch(h.action) {
        case Action::Toggle:edits_.set(h.id,sound()[h.id]>.5f?0.f:1.f);break;
        case Action::ResetOrder:edits_.set(Order,0);break;
        case Action::ResetBands: {
            auto next=sound();
            for(int p=Crossovers;p<ModuleBase;++p) if(validId(p)) next.set(p,specs()[p].initial);
            edits_.apply(next);
            break;
        }
        case Action::Bank:edits_.select(h.id);break;
        case Action::Copy:edits_.copy(state_.bank);break;
        case Action::Undo:edits_.undo();break;
        case Action::Redo:edits_.redo();break;
        case Action::Tab:options_.advanced=h.id;commitUI();break;
        case Action::View:options_.view=h.id;commitUI();break;
        case Action::Curve:
            if(options_.curves!=h.id) { options_.curves^=h.id;commitUI(); }
            break;
        case Action::Freeze:paused_=!paused_;break;
        case Action::Analyze:
            if(scope_.status()==Scope::Capture::Idle) {
                meters_.monitor.discard();
                meters_.monitor.drops.exchange(0);
                scope_.beginCapture(sound().edges(meters_.sampleRate.load()));
            } else scope_.cancelCapture();
            break;
        case Action::Apply:
            if(scope_.status()==Scope::Capture::Ready && scope_.report().hasAdvice())
                edits_.apply(scope_.report().apply(sound()));
            scope_.cancelCapture();
            break;
        case Action::Cancel:
            if(naming_!=NameOp::None) endNaming();
            else scope_.cancelCapture();
            break;
        case Action::Step: {
            int index=findPreset(sound());
            if(index<0) index=h.id<0?0:-1;
            const auto& all=factory();
            edits_.apply(all[(index+h.id+int(all.size()))%all.size()].sound);
            userName_.clear();
            break;
        }
        case Action::Confirm:confirmName();break;
        case Action::Preferences:settingsMenu(h);break;
        case Action::Choice:case Action::Quality:choiceMenu(h);break;
        case Action::ScopeMenu:displayMenu(h);break;
        case Action::Presets:presetsMenu(h);break;
        default:break;
    }
}
void Panel::notice(words::Phrase phrase) {
    notice_=t(phrase);
    noticeEnd_=GetTickCount64()+3500;
    invalidate();
}
} // namespace nv::ui
