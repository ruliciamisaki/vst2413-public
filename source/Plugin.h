#pragma once
#include "Engine.h"
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include <atomic>
#include <memory>

namespace Opll {
using namespace Steinberg;
using namespace Steinberg::Vst;

enum : ParamID {
	// 0～ は Engine.h の ParamId と同じ
	kProgramParam = 1000,		// 音色番号。MIDI のプログラムチェンジもここへ届く
	kBendParam = 2000,			// MIDI のピッチベンドを受ける隠しパラメータ
};
// VST2413P / VST2413S とは別のプラグインとして登録する
static const FUID kClassId (0x7B1E5C42, 0x93D84F6A, 0xA80B2413, 0x5E6FC1D9);

class Plugin : public SingleComponentEffect, public IMidiMapping {
public:
	Plugin();
	static FUnknown *create(void *) { return static_cast<IAudioProcessor *>(new Plugin); }

	tresult PLUGIN_API initialize(FUnknown *context) override;
	tresult PLUGIN_API setActive(TBool on) override;
	tresult PLUGIN_API setupProcessing(ProcessSetup &setup) override;
	tresult PLUGIN_API setBusArrangements(SpeakerArrangement *in, int32 nIn, SpeakerArrangement *out, int32 nOut) override;
	tresult PLUGIN_API canProcessSampleSize(int32 size) override { return size == kSample32 ? kResultTrue : kResultFalse; }
	tresult PLUGIN_API process(ProcessData &data) override;
	tresult PLUGIN_API setState(IBStream *s) override;
	tresult PLUGIN_API getState(IBStream *s) override;
	tresult PLUGIN_API setEditorState(IBStream *) override { return kResultOk; }
	tresult PLUGIN_API getEditorState(IBStream *) override { return kResultOk; }
	tresult PLUGIN_API setParamNormalized(ParamID id, ParamValue v) override;
	IPlugView *PLUGIN_API createView(FIDString name) override;
	tresult PLUGIN_API getMidiControllerAssignment(int32 bus, int16 ch, CtrlNumber cc, ParamID &id) override;
	tresult PLUGIN_API getUnitByBus(MediaType type, BusDirection dir, int32 bus, int32 ch, UnitID &unit) override;

	// ---- 画面から(UIスレッド)
	Engine &engine() { return eng; }
	void uiEdit(int id, int value);
	void uiProgram(int p);
	void refreshAll();			// 音色を読み替えた後、値と名前をホストへ知らせる
	bool loadPreset(const std::vector<uint8_t> &file);
	std::vector<uint8_t> makePreset();

	OBJ_METHODS(Plugin, SingleComponentEffect)
	DEFINE_INTERFACES
		DEF_INTERFACE(IMidiMapping)
	END_DEFINE_INTERFACES(SingleComponentEffect)
	REFCOUNT_METHODS(SingleComponentEffect)

private:
	void syncValues();
	Engine eng;
	std::vector<MidiEvent> events;
	// 画面で直した値は、ホストを経由してもう一度届く。その間に音色が替わっていたら捨てる
	std::atomic<int> uiProg[kNumParams];
	std::atomic<int> uiVal[kNumParams];
	int reported[kNumParams];	// ホストへ最後に知らせた値
};

// ---- View_win32.cpp
IPlugView *makeView(Plugin *p);
}
