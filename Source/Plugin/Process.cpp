#include "Plugin/Plugin.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include <type_traits>
#include <chrono>

namespace nv {
namespace {
struct Cursor {
    V::IParamValueQueue* queue=nullptr;
    int p=0, pos=0, end=0, offset=0;
    double v=0;
    bool next() noexcept {
        if(pos>=end || queue->getPoint(pos++,offset,v)!=S::kResultOk) return false;
        return true;
    }
};
template<class T> T** buffers(V::AudioBusBuffers& b) {
    if constexpr(std::is_same_v<T,float>) return b.channelBuffers32;
    else return b.channelBuffers64;
}
}
S::tresult PLUGIN_API Plugin::process(V::ProcessData& data) {
    if(data.numSamples<0 || data.numSamples>16777216) return S::kInvalidArgument;
    using Clock=std::chrono::steady_clock;
    auto begin=Clock::now();
    if(data.symbolicSampleSize==V::kSample32) processAudio<float>(data);
    else if(data.symbolicSampleSize==V::kSample64) processAudio<double>(data);
    else return S::kResultFalse;
    engine_.meters.measure(data.numSamples,std::chrono::duration<float,std::milli>(Clock::now()-begin).count());
    return S::kResultOk;
}
template<class T> void Plugin::processAudio(V::ProcessData& data) noexcept {
    // At most one attempt. A simultaneous bank swap is picked up on the next block.
    const auto generation=generation_.load(std::memory_order_acquire);
    if(!(generation&1)) {
        Settings tmp;
        for(int p=0;p<numParams;++p) tmp.values[p]=published_[p].load(std::memory_order_relaxed);
        if(generation_.load(std::memory_order_acquire)==generation) audio_=tmp;
    }

    std::array<Cursor,numParams> events;
    int queues=0;
    if(auto* changes=data.inputParameterChanges) {
        const int n=std::min(numParams,changes->getParameterCount());
        for(int i=0;i<n;++i) {
            auto* q=changes->getParameterData(i);
            if(!q) continue;
            const auto param=q->getParameterId();
            if(param>=numParams || !validId(int(param)) || param==Profile) continue;
            auto& e=events[queues];
            e={q,int(param),0,std::min(q->getPointCount(),std::max(1,data.numSamples)+1)};
            if(e.next()) ++queues;
        }
    }
    const bool canWrite=data.numOutputs>0 && data.outputs && buffers<T>(data.outputs[0]);
    const bool canRead=data.numInputs>0 && data.inputs && buffers<T>(data.inputs[0]);
    if(canWrite) data.outputs[0].silenceFlags=0;
    int start=0;
    for(;;) {
        int stop=data.numSamples;
        for(int i=0;i<queues;++i) {
            auto& e=events[i];
            while(e.queue && e.offset<=start) {
                if(e.offset>=0 && std::isfinite(e.v)) {
                    const float value=specs()[e.p].plain(e.v);
                    audio_.values[e.p]=value;
                    if(generation_.load(std::memory_order_acquire)==generation && !(generation&1))
                        published_[e.p].store(value,std::memory_order_relaxed);
                }
                if(!e.next()) e.queue=nullptr;
            }
            if(e.queue) stop=std::min(stop,e.offset);
        }
        if(stop<=start || !canWrite) break;
        const T* in[2]{};
        T* out[2]{};
        for(int c=0;c<engine_.geometry().channels;++c) {
            if(canRead && c<data.inputs[0].numChannels && !(data.inputs[0].silenceFlags&(1ull<<c))) {
                if(auto* x=buffers<T>(data.inputs[0])[c]) in[c]=x+start;
            }
            if(c<data.outputs[0].numChannels) {
                if(auto* y=buffers<T>(data.outputs[0])[c]) out[c]=y+start;
            }
        }
        const T* ref=nullptr;
        if(data.inputs && data.numInputs>1 && data.inputs[1].numChannels>0
           && !(data.inputs[1].silenceFlags&1) && buffers<T>(data.inputs[1]) && buffers<T>(data.inputs[1])[0])
            ref=buffers<T>(data.inputs[1])[0]+start;
        engine_.process(in,out,stop-start,audio_,ref,false);
        start=stop;
        if(start>=data.numSamples) break;
    }
}
} // namespace nv
