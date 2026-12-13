#include "DSP/Chain.h"
namespace nv {
void ChainProcessor::reset() noexcept {
    hum_.reset();
    activity_.fill(0);
}
void ChainProcessor::render(Stereo& x,const Geometry& g,const Settings& s,Telemetry& t) noexcept {
    if(s.mix(DeHum)>0) {
        hum_.process(x,g,s);
        t.humHz.store(hum_.frequency(),std::memory_order_relaxed);
    } else {
        hum_.reset();
        t.humHz.store(0,std::memory_order_relaxed);
    }
}
} // namespace nv
