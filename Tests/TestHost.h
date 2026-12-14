#pragma once
#include "Presets/State.h"
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "public.sdk/source/common/memorystream.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <vector>
#include <utility>
#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace test {
namespace S=Steinberg;
namespace V=S::Vst;
namespace fs=std::filesystem;
inline void check(bool condition,const char* text) {
    if(!condition) { std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1); }
}
inline void ok(S::tresult result,const char* text) { check(result==S::kResultTrue,text); }
template<class T,class U> T* query(U* obj) {
    void* ptr=nullptr;
    ok(obj->queryInterface(S::getTUID<T>(),&ptr),"query interface");
    check(ptr!=nullptr,"missing interface");
    return static_cast<T*>(ptr);
}
struct HostHandler final: V::IComponentHandler {
    int refs=1,started=0,ended=0,changed=0,restarts=0;
    S::tresult PLUGIN_API queryInterface(const S::TUID iid,void** out) override {
        QUERY_INTERFACE(iid,out,S::getTUID<S::FUnknown>(),S::FUnknown)
        QUERY_INTERFACE(iid,out,S::getTUID<V::IComponentHandler>(),V::IComponentHandler)
        *out=nullptr;return S::kNoInterface;
    }
    S::uint32 PLUGIN_API addRef() override { return ++refs; }
    S::uint32 PLUGIN_API release() override { return --refs; }
    S::tresult PLUGIN_API beginEdit(V::ParamID) override { ++started;return S::kResultTrue; }
    S::tresult PLUGIN_API endEdit(V::ParamID) override { ++ended;return S::kResultTrue; }
    S::tresult PLUGIN_API performEdit(V::ParamID,double v) override {
        check(v>=0 && v<=1,"normalized gesture limits");++changed;return S::kResultTrue;
    }
    S::tresult PLUGIN_API restartComponent(S::int32 flags) override {
        if(flags&V::kLatencyChanged) ++restarts;
        return S::kResultTrue;
    }
};
class Library {
#ifdef _WIN32
    HMODULE handle_{};
    auto symbol(const char* name) { return GetProcAddress(handle_,name); }
#else
    void* handle_{};
    auto symbol(const char* name) { return dlsym(handle_,name); }
#endif
    bool (*end_)()=nullptr;
    S::PClassInfo info_{};
    S::IPluginFactory* factory_=nullptr;
public:
    explicit Library(const fs::path& file) {
#ifdef _WIN32
        handle_=LoadLibraryW(fs::absolute(file).c_str());
        check(handle_!=nullptr,"LoadLibrary");
        auto init=reinterpret_cast<bool(*)()>(symbol("InitDll"));
        end_=reinterpret_cast<bool(*)()>(symbol("ExitDll"));
        check(init && end_ && init(),"InitDll");
#else
        handle_=dlopen(fs::absolute(file).c_str(),RTLD_NOW|RTLD_LOCAL);
        if(!handle_) std::fprintf(stderr,"%s\n",dlerror());
        check(handle_!=nullptr,"dlopen");
        auto init=reinterpret_cast<bool(*)(void*)>(symbol("ModuleEntry"));
        end_=reinterpret_cast<bool(*)()>(symbol("ModuleExit"));
        check(init && end_ && init(handle_),"ModuleEntry");
#endif
        auto get=reinterpret_cast<S::IPluginFactory*(PLUGIN_API*)()>(symbol("GetPluginFactory"));
        check(get && (factory_=get()) && factory_->countClasses()==1,"GetPluginFactory");
        ok(factory_->getClassInfo(0,&info_),"getClassInfo");
        check(std::strcmp(info_.name,"NeoVox Pro")==0,"product name");
    }
    Library(const Library&)=delete;
    Library& operator=(const Library&)=delete;
    ~Library() {
        factory_->release();
        check(end_(),"module unload");
#ifdef _WIN32
        check(FreeLibrary(std::exchange(handle_,nullptr))!=0,"FreeLibrary");
#else
        check(dlclose(std::exchange(handle_,nullptr))==0,"dlclose");
#endif
    }
    V::IComponent* create() {
        void* ptr=nullptr;
        ok(factory_->createInstance(info_.cid,S::getTUID<V::IComponent>(),&ptr),"create instance");
        return static_cast<V::IComponent*>(ptr);
    }
};
struct Host {
    HostHandler handler;
    V::IComponent* component;
    V::IAudioProcessor* processor;
    V::IEditController* control;
    bool running=false;
    explicit Host(Library& lib):component(lib.create()),processor(query<V::IAudioProcessor>(component)),
        control(query<V::IEditController>(component)) {
        ok(component->initialize(nullptr),"initialize");
        ok(control->setComponentHandler(&handler),"setComponentHandler");
        check(control->getParameterCount()>75,"parameter count");
    }
    Host(const Host&)=delete;
    Host& operator=(const Host&)=delete;
    void stop() {
        if(!running) return;
        ok(processor->setProcessing(false),"stop");
        ok(component->setActive(false),"deactivate");
        running=false;
    }
    void start(int sr=48000,int channels=2,int bs=1024,int sample=V::kSample32,
               int mode=V::kRealtime,int referenceChannels=0) {
        stop();
        V::SpeakerArrangement bus[2]={channels==2?V::SpeakerArr::kStereo:V::SpeakerArr::kMono,
                                     referenceChannels==2?V::SpeakerArr::kStereo:V::SpeakerArr::kMono};
        ok(processor->setBusArrangements(bus,2,bus,1),"arrangement");
        ok(component->activateBus(V::kAudio,V::kInput,0,true),"main input");
        ok(component->activateBus(V::kAudio,V::kInput,1,referenceChannels!=0),"reference input");
        ok(component->activateBus(V::kAudio,V::kOutput,0,true),"output");
        V::ProcessSetup setup{mode,sample,bs,double(sr)};
        ok(processor->setupProcessing(setup),"setupProcessing");
        ok(component->setActive(true),"activate");
        ok(processor->setProcessing(true),"start");
        running=true;
    }
    void restore(const nv::Session& s) {
        auto bytes=nv::codec::encode(s);
        S::MemoryStream stream(bytes.bytes.data(),bytes.size);
        ok(component->setState(&stream),"restore session");
    }
    nv::Session state() const {
        S::MemoryStream stream;
        ok(component->getState(&stream),"save session");
        nv::Session s;
        check(nv::codec::decode({reinterpret_cast<unsigned char*>(stream.getData()),size_t(stream.getSize())},s),
              "decode host state");
        return s;
    }
    double get(int id) { return control->getParamNormalized(id); }
    void set(int id,double v) { ok(control->setParamNormalized(id,v),"setParamNormalized"); }
    ~Host() {
        stop();
        ok(control->setComponentHandler(nullptr),"remove handler");
        ok(component->terminate(),"terminate");
        control->release();processor->release();component->release();
        check(handler.refs==1 && handler.started==handler.ended,"handler lifetime / unbalanced gestures");
    }
};
} // namespace test
