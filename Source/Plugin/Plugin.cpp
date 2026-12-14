#include "Plugin/Plugin.h"
#include "pluginterfaces/base/ibstream.h"
#include "public.sdk/source/main/pluginfactory.h"
#ifdef _WIN32
#include "GUI/WinView.h"
#endif
#include <cstring>
#include <string>

namespace nv {
namespace {
std::u16string utf16(std::string_view s) { return {s.begin(),s.end()}; }
std::string title(int p) {
    std::string prefix;
    if(p>=ModuleBase) prefix=std::string(moduleNames[(p-ModuleBase)/int(stride)])+" ";
    else if (p>=BandDepth) prefix="Band "+std::to_string((p-BandDepth)%6+1)+" ";
    else if (p>=Crossovers) prefix="X"+std::to_string(p-Crossovers+1)+" ";
    return prefix+std::string(specs()[p].name);
}
bool validLayout(V::SpeakerArrangement a) {
    return a==V::SpeakerArr::kMono || a==V::SpeakerArr::kStereo;
}
bool readExact(S::IBStream* stream, unsigned char* dst, int size) {
    while (size>0) {
        S::int32 got=0;
        if(stream->read(dst,size,&got)!=S::kResultOk || got<=0 || got>size) return false;
        size-=got;
        dst+=got;
    }
    return true;
}
}
Plugin::Plugin() {
    for(int i=0;i<numParams;++i) published_[i]=audio_[i];
}
S::tresult PLUGIN_API Plugin::initialize(S::FUnknown* context) {
    if(Base::initialize(context)!=S::kResultOk) return S::kResultFalse;
    addAudioInput(STR16("Input"),V::SpeakerArr::kStereo);
    addAudioInput(STR16("Bleed reference"),V::SpeakerArr::kStereo,V::kAux,0);
    addAudioOutput(STR16("Output"),V::SpeakerArr::kStereo);
    for(int p=0;p<numParams;++p) {
        if(!validId(p)) continue;
        const auto& d=specs()[p];
        auto text=utf16(title(p)), unit=utf16(unitText(d.unit));
        int flags=(p==Profile) ? V::ParameterInfo::kNoFlags : V::ParameterInfo::kCanAutomate;
        if(p==MasterBypass) flags|=V::ParameterInfo::kIsBypass;
        if(d.unit==Unit::Toggle || d.unit==Unit::HumMode || d.unit==Unit::ClipMode || d.unit==Unit::Quality) {
            if(d.unit!=Unit::Toggle) flags|=V::ParameterInfo::kIsList;
            auto* choices=new V::StringListParameter(text.c_str(),p,nullptr,flags);
            auto add=[&](std::string_view str) { choices->appendString(utf16(str).c_str()); };
            if(d.unit==Unit::Toggle) { add("Off"); add("On"); }
            if(d.unit==Unit::Quality) for(auto label:qualities) add(label);
            if(d.unit==Unit::HumMode) { add("Auto"); add("50 Hz"); add("60 Hz"); add("Manual"); }
            if(d.unit==Unit::ClipMode) { add("Auto"); add("Manual"); }
            choices->getInfo().defaultNormalizedValue=d.normalize(d.initial);
            choices->setNormalized(d.normalize(d.initial));
            parameters.addParameter(choices);
            continue;
        }
        auto* param=new V::RangeParameter(text.c_str(),p,unit.c_str(),d.low,d.high,d.initial,d.steps(),flags);
        param->setPrecision(d.unit==Unit::Hz || d.unit==Unit::Ms ? 2:1);
        parameters.addParameter(param);
    }
    return S::kResultOk;
}
S::tresult PLUGIN_API Plugin::setBusArrangements(V::SpeakerArrangement* in, S::int32 ni,
                                                 V::SpeakerArrangement* out, S::int32 no) {
    if(!in || !out || ni<1 || ni>2 || no!=1 || !validLayout(in[0]) || in[0]!=out[0]
       || (ni==2 && !validLayout(in[1]))) return S::kResultFalse;
    auto r=Base::setBusArrangements(in,ni,out,no);
    if(r==S::kResultOk) channels_=in[0]==V::SpeakerArr::kMono?1:2;
    return r;
}
S::tresult PLUGIN_API Plugin::canProcessSampleSize(S::int32 type) {
    return type==V::kSample32 || type==V::kSample64 ? S::kResultTrue:S::kResultFalse;
}
S::tresult Plugin::prepare() {
    try {
        engine_.prepare(processSetup.sampleRate,channels_,Quality(int(published_[Profile].load())));
        return S::kResultOk;
    } catch(...) { return S::kOutOfMemory; }
}
S::tresult PLUGIN_API Plugin::setupProcessing(V::ProcessSetup& s) {
    if(!Engine::validRate(s.sampleRate) || s.maxSamplesPerBlock<0 ||
       Base::setupProcessing(s)!=S::kResultOk) return S::kResultFalse;
    return prepare();
}
S::tresult PLUGIN_API Plugin::setActive(S::TBool active) {
    active_=active!=0;
    return active ? prepare():S::kResultOk;
}
S::tresult PLUGIN_API Plugin::setProcessing(S::TBool processing) {
    if(processing) engine_.reset();
    return S::kResultOk;
}
S::uint32 PLUGIN_API Plugin::getLatencySamples() {
    if(active_) return engine_.latency();
    return Geometry::make(processSetup.sampleRate,channels_,Quality(int(published_[Profile].load()))).latency();
}
S::uint32 PLUGIN_API Plugin::getTailSamples() {
    const bool rings=published_[id(DeHum,Enabled)]>.5f && published_[id(DeHum,Bypass)]<.5f;
    return getLatencySamples()+engine_.geometry().length+(rings?S::uint32(processSetup.sampleRate*6):0u);
}
S::tresult PLUGIN_API Plugin::getState(S::IBStream* stream) {
    if(!stream) return S::kInvalidArgument;
    auto data=codec::encode(snapshot());
    S::int32 written=0;
    const auto r=stream->write(data.bytes.data(),int(data.size),&written);
    return r==S::kResultOk && written==int(data.size)?S::kResultOk:S::kResultFalse;
}
S::tresult PLUGIN_API Plugin::setState(S::IBStream* stream) {
    if(!stream) return S::kInvalidArgument;
    codec::Packet p;
    if(!readExact(stream,p.bytes.data(),codec::headerSize)) return S::kResultFalse;
    p.size=codec::declaredSize(p.bytes);
    if(!p.size || !readExact(stream,p.bytes.data()+codec::headerSize,int(p.size-codec::headerSize)))
        return S::kResultFalse;
    Session s;
    if(!codec::decode(p.data(),s)) return S::kResultFalse;
    displayInitialized_=true;
    restore(s,false);
    return S::kResultOk;
}
S::tresult PLUGIN_API Plugin::setParamNormalized(V::ParamID p,V::ParamValue v) {
    if(p>=numParams || !validId(int(p)) || !std::isfinite(v)) return S::kInvalidArgument;
    float plain=specs()[p].plain(v);
    float previous=published_[p].exchange(plain);
    auto result=Base::setParamNormalized(p,specs()[p].normalize(plain));
    if(p==Profile && plain!=previous) latencyChanged();
    return result;
}
V::ParamValue PLUGIN_API Plugin::getParamNormalized(V::ParamID p) {
    return p<numParams ? specs()[p].normalize(published_[p].load()) : 0.;
}
Session Plugin::snapshot() const noexcept {
    auto s=session_;
    for(int i=0;i<numParams;++i) s.current().values[i]=published_[i].load(std::memory_order_relaxed);
    return s;
}
void Plugin::latencyChanged() {
    if(componentHandler) componentHandler->restartComponent(V::kLatencyChanged);
}
void Plugin::restore(const Session& next,bool notify) {
    const auto old=snapshot();
    const auto& cfg=next.current();
    session_=next;
    generation_.fetch_add(1,std::memory_order_acq_rel);
    for(int i=0;i<numParams;++i) if(validId(i) && cfg[i]!=old.current()[i])
        published_[i].store(cfg[i],std::memory_order_relaxed);
    generation_.fetch_add(1,std::memory_order_release);
    if(notify) startGroupEdit();
    for(int p=0;p<numParams;++p) if(validId(p) && cfg[p]!=old.current()[p]) {
        const auto n=specs()[p].normalize(cfg[p]);
        if(notify) beginEdit(p);
        Base::setParamNormalized(p,n);
        if(notify) { performEdit(p,n); endEdit(p); }
    }
    if(notify) { finishGroupEdit(); setDirty(true); }
    if(old.current().quality()!=cfg.quality()) latencyChanged();
}
void Plugin::change(int p,float value) {
    if(!validId(p)) return;
    auto n=specs()[p].normalize(value);
    setParamNormalized(p,n);
    performEdit(p,n);
}
S::IPlugView* PLUGIN_API Plugin::createView(S::FIDString type) {
#ifdef _WIN32
    if(!type || std::strcmp(type,V::ViewType::kEditor)) return nullptr;
    try {
        if(!displayInitialized_) {
            session_.ui=ui::savedDisplay();
            displayInitialized_=true;
        }
        return ui::makeView(*this);
    } catch(...) { return nullptr; }
#else
    (void)type;
    return nullptr;
#endif
}
S::FUnknown* makePlugin(void*) {
    try { return static_cast<V::IAudioProcessor*>(new Plugin); }
    catch(...) { return nullptr; }
}
} // namespace nv

BEGIN_FACTORY("NeoVox", "", "", Steinberg::PFactoryInfo::kUnicode)
    DEF_CLASS2(INLINE_UID(0x5FA9E812,0xCC714507,0xBA9BCE61,0x73B8C30D),
        Steinberg::PClassInfo::kManyInstances,kVstAudioEffectClass,"NeoVox Pro",
        0,"Fx|Restoration",NEOVOX_VERSION,kVstVersionString,nv::makePlugin)
END_FACTORY
