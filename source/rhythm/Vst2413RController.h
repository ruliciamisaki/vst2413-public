#pragma once

#include "public.sdk/source/vst/vsteditcontroller.h"

namespace Steinberg::Vst {
class Vst2413RController final : public EditController {
public:
    static FUnknown* createInstance (void*) { return static_cast<IEditController*> (new Vst2413RController); }
    tresult PLUGIN_API initialize (FUnknown* context) SMTG_OVERRIDE;
    tresult PLUGIN_API setComponentState (IBStream* state) SMTG_OVERRIDE;
    tresult PLUGIN_API setState (IBStream* state) SMTG_OVERRIDE;
    tresult PLUGIN_API getState (IBStream* state) SMTG_OVERRIDE;
    IPlugView* PLUGIN_API createView (const char* name) SMTG_OVERRIDE;

    void sendPad (int note, bool down);
    int editorScale () const { return editorScale_; }
    void setEditorScale (int scale) { editorScale_ = scale; }

private:
    int editorScale_ {1}; // 1 or 2
};

IPlugView* createVst2413RView (Vst2413RController* controller);
}
