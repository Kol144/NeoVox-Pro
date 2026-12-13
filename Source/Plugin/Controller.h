#pragma once
#include "Presets/State.h"
#include "Performance/Telemetry.h"

namespace nv {
// Editor-only interface. The host can supply automation at any time. The editor
// only writes parameters affected by a gesture, never an old block snapshot.
class Controller {
public:
    virtual Session snapshot() const noexcept =0;
    virtual void restore(const Session& s,bool notify)=0;
    virtual void begin(int p)=0;
    virtual void change(int p,float value)=0;
    virtual void end(int p)=0;
    virtual void preferences(const DisplayOptions&)=0;
    virtual Telemetry& telemetry() noexcept=0;
protected:
    ~Controller()=default;
};
} // namespace nv
