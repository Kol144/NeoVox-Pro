#pragma once
#include "TestHost.h"
#include <type_traits>

namespace test {
template<class T> constexpr int precision=std::is_same_v<T,float>?V::kSample32:V::kSample64;
template<class T>
void process(Host& host,T* const* src,T* const* dst,int channels,int length,T* reference=nullptr,
             int mode=V::kOffline,V::IParameterChanges* changes=nullptr,S::uint64 silence=0,
             T* secondReference=nullptr,S::uint64 refSilence=0) {
    V::AudioBusBuffers sources[2],output;
    T* in[]={src[0],channels==2?src[1]:nullptr};
    T* aux[]={reference,secondReference};
    T* out[]={dst[0],channels==2?dst[1]:nullptr};
    sources[0].numChannels=output.numChannels=channels;
    sources[0].silenceFlags=silence;
    sources[1].numChannels=secondReference?2:1;
    sources[1].silenceFlags=refSilence;
    if constexpr(std::is_same_v<T,float>) {
        sources[0].channelBuffers32=in;
        sources[1].channelBuffers32=aux;
        output.channelBuffers32=out;
    } else {
        sources[0].channelBuffers64=in;
        sources[1].channelBuffers64=aux;
        output.channelBuffers64=out;
    }
    V::ProcessData data;
    data.processMode=mode;
    data.symbolicSampleSize=precision<T>;
    data.numInputs=(reference || secondReference)?2:1;
    data.numOutputs=1;
    data.inputs=sources;data.outputs=&output;
    data.numSamples=length;
    data.inputParameterChanges=changes;
    ok(host.processor->process(data),"audio process");
    check(output.silenceFlags==0,"output silence flags");
}
} // namespace test
