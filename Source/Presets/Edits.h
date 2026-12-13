#pragma once
#include "Plugin/Controller.h"

namespace nv {
// One transaction per completed gesture. The history is editor-local and bounded.
class Edits {
    struct Change { Session before,after; };
    static constexpr int limit=64;
    std::array<Change,limit> actions_;
    int start_=0,position_=0,size_=0;
    int gesture_=-1;
    float original_=0;
    Controller& controller_;
    void record(const Session& before,const Session& after);
    void replay(const Change&,bool forward);
public:
    explicit Edits(Controller& c):controller_(c) {}
    void start(int p);
    void move(float v);
    void finish();
    void set(int p,float v);
    void apply(const Settings&);
    void select(int bank);
    void copy(int from);
    void undo();
    void redo();
    bool canUndo() const noexcept { return position_>0; }
    bool canRedo() const noexcept { return position_<size_; }
};
} // namespace nv
