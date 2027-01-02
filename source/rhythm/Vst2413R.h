#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "RhythmDriver.h"
#include <array>
#include <atomic>

namespace Steinberg::Vst {
class Vst2413RProcessor final : public AudioEffect {
public:
    Vst2413RProcessor ();
    static FUnknown* createInstance (void*) { return static_cast<IAudioProcessor*> (new Vst2413RProcessor); }
    tresult PLUGIN_API initialize (FUnknown* context) SMTG_OVERRIDE;
    tresult PLUGIN_API setupProcessing (ProcessSetup& setup) SMTG_OVERRIDE;
    tresult PLUGIN_API setActive (TBool state) SMTG_OVERRIDE;
    tresult PLUGIN_API process (ProcessData& data) SMTG_OVERRIDE;
    tresult PLUGIN_API canProcessSampleSize (int32 sampleSize) SMTG_OVERRIDE;
    tresult PLUGIN_API setState (IBStream* state) SMTG_OVERRIDE;
    tresult PLUGIN_API getState (IBStream* state) SMTG_OVERRIDE;
    tresult PLUGIN_API notify (IMessage* message) SMTG_OVERRIDE;
private:
    void applyParameter (ParamID id, ParamValue value);
    void applyEvent (const Event& event);
    void applyPads ();

    RhythmDriver driver_ {44100};
    ParamValue voiceMode_ {0.};
    ParamValue tomMode_ {0.};

    // Pad clicks, written by the UI thread in notify () and read by the audio thread.
    // An entry is the note, negated for a release.
    std::array<int, 64> pads_ {};
    std::atomic<uint32> padsWritten_ {0};
    std::atomic<uint32> padsRead_ {0};
};
}
