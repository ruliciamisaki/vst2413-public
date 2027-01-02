#include "Vst2413RController.h"
#include "Vst2413RIds.h"
#include "base/source/fstreamer.h"
#include <cstring>

namespace Steinberg::Vst {
tresult PLUGIN_API Vst2413RController::initialize (FUnknown* context) {
    const auto result = EditController::initialize (context);
    if (result != kResultOk) return result;
    auto* voiceMode = new StringListParameter (STR16 ("Voice Mode"), Vst2413R::kVoiceMode, nullptr);
    voiceMode->appendString (STR16 ("POLY"));
    voiceMode->appendString (STR16 ("MONO"));
    parameters.addParameter (voiceMode);
    auto* tomMode = new StringListParameter (STR16 ("Tom Mode"), Vst2413R::kTomMode, nullptr);
    tomMode->appendString (STR16 ("5 TOMS"));
    tomMode->appendString (STR16 ("3 TOMS"));
    parameters.addParameter (tomMode);
    return kResultOk;
}

tresult PLUGIN_API Vst2413RController::setComponentState (IBStream* state) {
    IBStreamer stream (state, kLittleEndian);
    float value = 0;
    if (stream.readFloat (value)) setParamNormalized (Vst2413R::kVoiceMode, value);
    if (stream.readFloat (value)) setParamNormalized (Vst2413R::kTomMode, value);
    return kResultOk;
}

tresult PLUGIN_API Vst2413RController::setState (IBStream* state) {
    IBStreamer stream (state, kLittleEndian);
    int32 scale = 1;
    if (stream.readInt32 (scale)) editorScale_ = scale == 2 ? 2 : 1;
    return kResultOk;
}

tresult PLUGIN_API Vst2413RController::getState (IBStream* state) {
    IBStreamer stream (state, kLittleEndian);
    return stream.writeInt32 (editorScale_) ? kResultOk : kResultFalse;
}

void Vst2413RController::sendPad (int note, bool down) {
    if (auto message = owned (allocateMessage ())) {
        message->setMessageID (Vst2413R::kPadMessage);
        message->getAttributes ()->setInt (Vst2413R::kPadNote, note);
        message->getAttributes ()->setInt (Vst2413R::kPadDown, down ? 1 : 0);
        sendMessage (message);
    }
}

IPlugView* PLUGIN_API Vst2413RController::createView (const char* name) {
    if (name && std::strcmp (name, ViewType::kEditor) == 0)
        return createVst2413RView (this);
    return nullptr;
}
}
