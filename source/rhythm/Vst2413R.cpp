#include "Vst2413R.h"
#include "Vst2413RIds.h"
#include "base/source/fstreamer.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

#include <algorithm>
#include <cstring>

namespace Steinberg::Vst {
Vst2413RProcessor::Vst2413RProcessor () { setControllerClass (Vst2413R::ControllerUID); }

tresult PLUGIN_API Vst2413RProcessor::initialize (FUnknown* context) {
    const auto result = AudioEffect::initialize (context);
    if (result != kResultOk) return result;
    addAudioOutput (STR16 ("Mono Out"), SpeakerArr::kMono);
    addEventInput (STR16 ("MIDI In"), 1);
    applyParameter (Vst2413R::kVoiceMode, voiceMode_);
    applyParameter (Vst2413R::kTomMode, tomMode_);
    return kResultOk;
}

tresult PLUGIN_API Vst2413RProcessor::setupProcessing (ProcessSetup& setup) {
    driver_.SetSampleRate (static_cast<unsigned int> (setup.sampleRate));
    return AudioEffect::setupProcessing (setup);
}

tresult PLUGIN_API Vst2413RProcessor::setActive (TBool state) {
    if (!state) driver_.KeyOffAll ();
    padsRead_.store (padsWritten_.load ()); // drop clicks made while no audio was running
    return AudioEffect::setActive (state);
}

tresult PLUGIN_API Vst2413RProcessor::canProcessSampleSize (int32 sampleSize) {
    return sampleSize == kSample32 ? kResultOk : kResultFalse;
}

void Vst2413RProcessor::applyParameter (ParamID id, ParamValue value) {
    switch (id) {
        case Vst2413R::kVoiceMode:
            voiceMode_ = value;
            driver_.SetMono (value >= 0.5);
            break;
        case Vst2413R::kTomMode:
            tomMode_ = value;
            driver_.SetThreeToms (value >= 0.5);
            break;
    }
}

void Vst2413RProcessor::applyEvent (const Event& event) {
    if (event.type == Event::kNoteOnEvent && event.noteOn.velocity > 0.f)
        driver_.KeyOn (event.noteOn.pitch, event.noteOn.velocity);
    else if (event.type == Event::kNoteOnEvent)
        driver_.KeyOff (event.noteOn.pitch);
    else if (event.type == Event::kNoteOffEvent)
        driver_.KeyOff (event.noteOff.pitch);
}

tresult PLUGIN_API Vst2413RProcessor::notify (IMessage* message) {
    if (!message || std::strcmp (message->getMessageID (), Vst2413R::kPadMessage) != 0)
        return AudioEffect::notify (message);
    int64 note = 0, down = 0;
    auto* attributes = message->getAttributes ();
    if (!attributes || attributes->getInt (Vst2413R::kPadNote, note) != kResultOk ||
        attributes->getInt (Vst2413R::kPadDown, down) != kResultOk || note < 1 || note > 127)
        return kResultFalse;
    const uint32 written = padsWritten_.load (std::memory_order_relaxed);
    if (written - padsRead_.load (std::memory_order_acquire) >= pads_.size ()) return kResultFalse;
    pads_[written % pads_.size ()] = static_cast<int> (down ? note : -note);
    padsWritten_.store (written + 1, std::memory_order_release);
    return kResultOk;
}

void Vst2413RProcessor::applyPads () {
    uint32 read = padsRead_.load (std::memory_order_relaxed);
    const uint32 written = padsWritten_.load (std::memory_order_acquire);
    for (; read != written; ++read) {
        const int pad = pads_[read % pads_.size ()];
        if (pad > 0) driver_.KeyOn (pad, 100.f / 127.f);
        else driver_.KeyOff (-pad);
    }
    padsRead_.store (read, std::memory_order_release);
}

tresult PLUGIN_API Vst2413RProcessor::process (ProcessData& data) {
    if (auto* changes = data.inputParameterChanges) {
        for (int32 i = 0; i < changes->getParameterCount (); ++i) {
            auto* queue = changes->getParameterData (i);
            if (!queue) continue;
            int32 offset = 0; ParamValue value = 0.;
            if (queue->getPoint (queue->getPointCount () - 1, offset, value) == kResultTrue)
                applyParameter (queue->getParameterId (), value);
        }
    }
    applyPads ();
    auto* output = data.numOutputs > 0 && data.outputs[0].channelBuffers32
                       ? data.outputs[0].channelBuffers32[0] : nullptr;
    int32 position = 0;
    const auto renderUntil = [&] (int32 end) {
        if (!output) return;
        for (; position < end; ++position) output[position] = driver_.Step ();
    };
    // Play each event at its own sample. In mono mode, hits applied together at the start of the
    // block would silence each other before any of them sounded.
    if (data.inputEvents) {
        for (int32 i = 0; i < data.inputEvents->getEventCount (); ++i) {
            Event event {};
            if (data.inputEvents->getEvent (i, event) != kResultOk) continue;
            renderUntil (std::min (event.sampleOffset, data.numSamples));
            applyEvent (event);
        }
    }
    renderUntil (data.numSamples);
    if (output) data.outputs[0].silenceFlags = 0;
    return kResultOk;
}

tresult PLUGIN_API Vst2413RProcessor::setState (IBStream* state) {
    // Older versions saved nothing, or only the voice mode. Missing values keep their defaults.
    IBStreamer stream (state, kLittleEndian);
    float value = 0;
    if (stream.readFloat (value)) applyParameter (Vst2413R::kVoiceMode, value);
    if (stream.readFloat (value)) applyParameter (Vst2413R::kTomMode, value);
    return kResultOk;
}

tresult PLUGIN_API Vst2413RProcessor::getState (IBStream* state) {
    IBStreamer stream (state, kLittleEndian);
    return stream.writeFloat (static_cast<float> (voiceMode_)) &&
                   stream.writeFloat (static_cast<float> (tomMode_))
               ? kResultOk : kResultFalse;
}
}
