#include "Presets/Edits.h"
namespace nv {
void Edits::record(const Session& before,const Session& after) {
    if(before==after) return;
    if(position_==limit) { start_=(start_+1)%limit; --position_; }
    actions_[(start_+position_)%limit]={before,after};
    size_=++position_;
}
void Edits::start(int p) {
    finish();
    if(!validId(p)) return;
    gesture_=p;
    original_=controller_.snapshot().current()[p];
    controller_.begin(p);
}
void Edits::move(float v) {
    if(gesture_>=0) controller_.change(gesture_,specs()[gesture_].clamp(v));
}
void Edits::finish() {
    if(gesture_<0) return;
    int p=gesture_;
    gesture_=-1;
    controller_.end(p);
    auto after=controller_.snapshot(),before=after;
    before.current().set(p,original_);
    record(before,after);
}
void Edits::set(int p,float v) { start(p);move(v);finish(); }
void Edits::apply(const Settings& s) {
    finish();
    auto old=controller_.snapshot(),next=old;
    next.current()=s;
    record(old,next);
    controller_.restore(next,true);
}
void Edits::select(int bank) {
    if(bank<0 || bank>1) return;
    finish();
    auto old=controller_.snapshot(),next=old;
    next.bank=bank;
    if(old.bank==bank) return;
    record(old,next);
    controller_.restore(next,true);
}
void Edits::copy(int from) {
    if(from<0 || from>1) return;
    finish();
    auto old=controller_.snapshot(),next=old;
    next.banks[1-from]=next.banks[from];
    record(old,next);
    controller_.restore(next,true);
}
void Edits::replay(const Change& action,bool forward) {
    auto now=controller_.snapshot();
    const auto& dest=forward?action.after:action.before;
    now.bank=dest.bank;
    for(int b=0;b<2;++b) for(int p=0;p<numParams;++p) {
        if(action.before.banks[b][p]!=action.after.banks[b][p])
            now.banks[b].values[p]=dest.banks[b][p];
    }
    controller_.restore(now,true);
}
void Edits::undo() {
    finish();
    if(canUndo()) replay(actions_[(start_+ --position_)%limit],false);
}
void Edits::redo() {
    finish();
    if(canRedo()) replay(actions_[(start_+position_++)%limit],true);
}
} // namespace nv
