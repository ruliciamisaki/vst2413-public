#pragma once

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/vsttypes.h"

namespace Steinberg::Vst::Vst2413R {
static const FUID ProcessorUID (0x10F7AB91, 0x82544AD7, 0xA221D4E2, 0xF7223B61);
static const FUID ControllerUID (0x7D628D0A, 0xAFCE44C9, 0x94F8E43F, 0x79DA935B);

enum ParamIds : ParamID {
    kVoiceMode = 0, // 0 = Poly, 1 = Mono
    kTomMode = 1,   // 0 = five pitches, 1 = three pitches
};

// Sent by the editor to the processor when a pad is pressed or released.
static constexpr FIDString kPadMessage = "Pad";
static constexpr const char* kPadNote = "note";
static constexpr const char* kPadDown = "down";
}
