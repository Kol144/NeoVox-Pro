#pragma once
// The single-component SDK header must precede any controller declaration.
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "Plugin/Controller.h"
#include "DSP/Engine.h"

namespace nv {
namespace S=Steinberg;
namespace V=Steinberg::Vst;
class Plugin final : public V::SingleComponentEffect, public Controller {
    using Base=V::SingleComponentEffect;
public:
    Plugin();
    S::tresult PLUGIN_API initialize(S::FUnknown*) override;
    S::tresult PLUGIN_API setBusArrangements(V::SpeakerArrangement*,S::int32,V::SpeakerArrangement*,S::int32) override;
    S::tresult PLUGIN_API canProcessSampleSize(S::int32) override;
    S::tresult PLUGIN_API setupProcessing(V::ProcessSetup&) override;
    S::tresult PLUGIN_API setActive(S::TBool) override;
    S::tresult PLUGIN_API setProcessing(S::TBool) override;
    S::tresult PLUGIN_API process(V::ProcessData&) override;
    S::uint32 PLUGIN_API getLatencySamples() override;
    S::uint32 PLUGIN_API getTailSamples() override;
    S::tresult PLUGIN_API setState(S::IBStream*) override;
    S::tresult PLUGIN_API getState(S::IBStream*) override;
    S::tresult PLUGIN_API setComponentState(S::IBStream*) override { return S::kResultTrue; }
    S::tresult PLUGIN_API setParamNormalized(V::ParamID,V::ParamValue) override;
    V::ParamValue PLUGIN_API getParamNormalized(V::ParamID) override;
    S::IPlugView* PLUGIN_API createView(S::FIDString) override;

    Session snapshot() const noexcept override;
    void restore(const Session&,bool notify) override;
    void begin(int p) override { beginEdit(p); }
    void change(int p,float value) override;
    void end(int p) override { endEdit(p); }
    void preferences(const DisplayOptions& ui) override { session_.ui=ui; setDirty(true); }
    Telemetry& telemetry() noexcept override { return engine_.meters; }
private:
    template<class T> void processAudio(V::ProcessData&) noexcept;
    S::tresult prepare();
    void latencyChanged();
    Session session_; // Controller thread only.
    std::array<std::atomic<float>,numParams> published_{};
    std::atomic<uint32_t> generation_{};
    Settings audio_;
    Engine engine_;
    int channels_=2;
    bool active_=false, displayInitialized_=false;
};
} // namespace nv
