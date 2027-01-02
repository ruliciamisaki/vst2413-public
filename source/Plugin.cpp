#include "Plugin.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "public.sdk/source/common/memorystream.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstpresetfile.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace Opll {
namespace {
const ProgramListID kPrograms = kProgramParam;

class EngineParam : public Parameter {
public:
	explicit EngineParam(int i) : id(i)
	{
		UString(info.title, 128).fromAscii(Engine::paramName(id));
		UString(info.shortTitle, 128).fromAscii(Engine::paramName(id));
		UString(info.units, 128).fromAscii(Engine::unit(id));
		info.id = ParamID(id);
		info.stepCount = Engine::max(id) - Engine::min(id);
		info.defaultNormalizedValue = Engine::toNorm(id, Engine::initial(id));
		info.flags = ParameterInfo::kCanAutomate;
		info.unitId = kRootUnitId;
		setNormalized(info.defaultNormalizedValue);
	}
	void toString(ParamValue v, String128 s) const override { UString(s, 128).fromAscii(Engine::display(id, Engine::toValue(id, v)).c_str()); }
	bool fromString(const TChar *s, ParamValue &v) const override
	{
		char a[128];
		UString(const_cast<TChar *>(s), 128).toAscii(a, 128);
		if (Engine::isSwitch(id) && (a[0] == 'o' || a[0] == 'O')) { v = a[1] == 'n' || a[1] == 'N'; return true; }
		if (id == kMono && strchr("mMpP", a[0]) && a[0]) { v = a[0] == 'm' || a[0] == 'M'; return true; }
		char *end = nullptr;
		double d = strtod(a, &end);
		if (end == a) return false;
		v = toNormalized(d);
		return true;
	}
	ParamValue toPlain(ParamValue v) const override { return Engine::toValue(id, v); }
	ParamValue toNormalized(ParamValue p) const override
	{
		p = std::max<double>(Engine::min(id), std::min<double>(Engine::max(id), p));
		return Engine::toNorm(id, int(std::lround(p)));
	}
private:
	int id;
};

int toProgram(ParamValue v) { return std::max(0, std::min(127, int(v * 128))); }	// 表示(StringListParameter)と同じ換算
ParamValue fromProgram(int p) { return p / 127.0; }

void toStr(const std::wstring &w, String128 s)
{
	size_t n = std::min<size_t>(w.size(), 127);
	for (size_t i = 0; i < n; i++) s[i] = TChar(w[i]);
	s[n] = 0;
}
void programLabel(Engine &e, int p, String128 s) { toStr(L"@" + std::to_wstring(p) + L" " + e.name(p), s); }

bool readAll(IBStream *s, std::vector<uint8_t> &v)
{
	uint8_t buf[4096];
	for (;;) {
		int32 n = 0;
		if (s->read(buf, sizeof buf, &n) != kResultOk || n <= 0) break;
		v.insert(v.end(), buf, buf + n);
		if (v.size() > (1 << 20)) return false;
	}
	return !v.empty();
}
}

Plugin::Plugin()
{
	for (int i = 0; i < kNumParams; i++) { uiProg[i] = -1; uiVal[i] = 0; reported[i] = eng.get(i); }
	events.reserve(4096);
}

tresult PLUGIN_API Plugin::initialize(FUnknown *context)
{
	tresult r = SingleComponentEffect::initialize(context);
	if (r != kResultOk) return r;
	addEventInput(STR16("MIDI In"), 16);
	addAudioOutput(STR16("Mono Out"), SpeakerArr::kMono);

	for (int i = 0; i < kNumParams; i++) parameters.addParameter(new EngineParam(i));

	// 音色番号はそのままプログラムチェンジの番号になる
	auto *list = new ProgramList(STR16("Program"), kPrograms, kRootUnitId);
	String128 s;
	for (int i = 0; i < Engine::kNumPrograms; i++) { programLabel(eng, i, s); list->addProgram(s); }
	addUnit(new Unit(STR16("Root"), kRootUnitId, kNoParentUnitId, kPrograms));
	addProgramList(list);
	parameters.addParameter(list->getParameter());
	parameters.addParameter(new Parameter(STR16("Pitch Bend"), kBendParam, nullptr, 0.5, 0, ParameterInfo::kIsHidden, kRootUnitId));
	syncValues();
	return kResultOk;
}
tresult PLUGIN_API Plugin::setActive(TBool on)
{
	if (!on) eng.allOff();
	return SingleComponentEffect::setActive(on);
}
tresult PLUGIN_API Plugin::setupProcessing(ProcessSetup &setup)
{
	if (setup.symbolicSampleSize != kSample32) return kResultFalse;
	tresult r = SingleComponentEffect::setupProcessing(setup);
	if (r == kResultOk) eng.setSampleRate(setup.sampleRate);
	return r;
}
tresult PLUGIN_API Plugin::setBusArrangements(SpeakerArrangement *, int32 nIn, SpeakerArrangement *out, int32 nOut)
{
	return nIn == 0 && nOut == 1 && out[0] == SpeakerArr::kMono ? kResultTrue : kResultFalse;
}

tresult PLUGIN_API Plugin::process(ProcessData &data)
{
	events.clear();
	const int lastFrame = std::max(0, int(data.numSamples) - 1);
	auto at = [&](int32 o) { return std::max(0, std::min(lastFrame, int(o))); };
	const int before = eng.program();

	if (IParameterChanges *pc = data.inputParameterChanges)
		for (int32 i = 0, n = pc->getParameterCount(); i < n; i++) {
			IParamValueQueue *q = pc->getParameterData(i);
			if (!q) continue;
			const ParamID id = q->getParameterId();
			for (int32 k = 0, points = q->getPointCount(); k < points; k++) {
				int32 off = 0;
				ParamValue v = 0;
				if (q->getPoint(k, off, v) != kResultTrue) continue;
				MidiEvent e;
				e.offset = at(off);
				if (id < kNumParams) {
					int value = Engine::toValue(int(id), v), prog = uiProg[id].exchange(-1);
					e.kind = MidiEvent::Param;
					e.id = int(id);
					e.value = float(value);
					if (id < kNumRegs && prog >= 0 && uiVal[id] == value) e.onlyFor = prog;
					reported[id] = value;
				} else if (id == kProgramParam) {
					e.kind = MidiEvent::Program;
					e.value = float(toProgram(v));
				} else if (id == kBendParam) {
					e.kind = MidiEvent::Bend;
					e.value = float(v * 2 - 1);
				} else continue;
				events.push_back(e);
			}
		}
	if (IEventList *ev = data.inputEvents)
		for (int32 i = 0, n = ev->getEventCount(); i < n; i++) {
			Event e = {};
			if (ev->getEvent(i, e) != kResultOk) continue;
			const bool on = e.type == Event::kNoteOnEvent;
			if (!on && e.type != Event::kNoteOffEvent) continue;
			MidiEvent m;
			m.offset = at(e.sampleOffset);
			m.kind = MidiEvent::Note;
			m.id = on ? e.noteOn.pitch : e.noteOff.pitch;
			m.value = on ? std::min(1.0f, e.noteOn.velocity) : 0;
			if (m.id >= 0 && m.id < 128) events.push_back(m);
		}
	// 同じ位置では、音色・値・ベンドを先に済ませてから発音する。ノートの ON と OFF は届いた順を守る
	std::stable_sort(events.begin(), events.end(), [](const MidiEvent &a, const MidiEvent &b) {
		return a.offset != b.offset ? a.offset < b.offset : a.kind < b.kind;
	});

	const bool render = data.numOutputs > 0 && data.outputs[0].numChannels > 0 && data.outputs[0].channelBuffers32 && data.numSamples > 0;
	eng.process(events, render ? data.outputs[0].channelBuffers32[0] : nullptr, std::max(0, int(data.numSamples)));
	if (render) data.outputs[0].silenceFlags = 0;

	// 音色の切り替えで変わった値を、ホストへ知らせる
	if (eng.program() != before && data.outputParameterChanges)
		for (int i = 0; i < kNumRegs; i++) {
			const int v = eng.get(i);
			if (v == reported[i]) continue;
			int32 index = 0;
			const ParamID id = ParamID(i);
			if (IParamValueQueue *q = data.outputParameterChanges->addParameterData(id, index)) {
				q->addPoint(lastFrame, Engine::toNorm(i, v), index);
				reported[i] = v;
			}
		}
	return kResultOk;
}

tresult PLUGIN_API Plugin::getMidiControllerAssignment(int32 bus, int16 ch, CtrlNumber cc, ParamID &id)
{
	if (bus != 0 || ch < 0 || ch > 15 || cc != kPitchBend) return kResultFalse;
	id = kBendParam;
	return kResultTrue;
}
tresult PLUGIN_API Plugin::getUnitByBus(MediaType type, BusDirection dir, int32 bus, int32 ch, UnitID &unit)
{
	if (type != kEvent || dir != kInput || bus != 0 || ch < 0 || ch > 15) return kResultFalse;
	unit = kRootUnitId;
	return kResultTrue;
}

// ---------------------------------------------------------------- 値の同期
tresult PLUGIN_API Plugin::setParamNormalized(ParamID id, ParamValue v)
{
	// 選べない番号は音源が無視する。表示も今の音色に留める
	if (id == kProgramParam && !Engine::isAvailable(toProgram(v))) v = fromProgram(eng.program());
	return SingleComponentEffect::setParamNormalized(id, v);
}
void Plugin::syncValues()
{
	for (int i = 0; i < kNumParams; i++) setParamNormalized(ParamID(i), Engine::toNorm(i, eng.get(i)));
	setParamNormalized(kProgramParam, fromProgram(eng.program()));
}
void Plugin::refreshAll()
{
	String128 s;
	for (int i = Engine::kFirstUser; i < Engine::kNumPrograms; i++) { programLabel(eng, i, s); setProgramName(kPrograms, i, s); }
	notifyProgramListChange(kPrograms, kAllProgramInvalid);
	syncValues();
	if (componentHandler) componentHandler->restartComponent(kParamValuesChanged);
}
void Plugin::uiEdit(int id, int value)
{
	if (!eng.set(id, value)) return;
	uiVal[id] = value;
	uiProg[id] = eng.program();
	const double v = Engine::toNorm(id, value);
	setParamNormalized(ParamID(id), v);
	performEdit(ParamID(id), v);
}
void Plugin::uiProgram(int p)
{
	if (p == eng.program() || !eng.setProgram(p)) return;
	beginEdit(kProgramParam);
	setParamNormalized(kProgramParam, fromProgram(p));
	performEdit(kProgramParam, fromProgram(p));
	endEdit(kProgramParam);
	syncValues();
	if (componentHandler) componentHandler->restartComponent(kParamValuesChanged);
}

// ---------------------------------------------------------------- 保存と読み込み
tresult PLUGIN_API Plugin::setState(IBStream *s)
{
	std::vector<uint8_t> d;
	if (!s || !readAll(s, d) || !eng.setState(d.data(), d.size())) return kResultFalse;
	refreshAll();
	return kResultOk;
}
tresult PLUGIN_API Plugin::getState(IBStream *s)
{
	if (!s) return kResultFalse;
	std::vector<uint8_t> d = eng.state();
	return s->write(d.data(), int32(d.size()), nullptr);
}
bool Plugin::loadPreset(const std::vector<uint8_t> &file)
{
	if (file.empty()) return false;
	MemoryStream ms(const_cast<uint8_t *>(file.data()), TSize(file.size()));
	const int scale = eng.scale;	// 画面の大きさは、音色を読んでも変えない
	const bool ok = PresetFile::loadPreset(&ms, kClassId, this);
	eng.scale = scale;
	return ok;
}
std::vector<uint8_t> Plugin::makePreset()
{
	std::vector<uint8_t> d = eng.state();
	MemoryStream comp(d.data(), TSize(d.size())), out;
	if (!PresetFile::savePreset(&out, kClassId, &comp)) return {};
	const uint8_t *p = reinterpret_cast<const uint8_t *>(out.getData());
	return std::vector<uint8_t>(p, p + out.getSize());
}
IPlugView *PLUGIN_API Plugin::createView(FIDString name)
{
	return name && FIDStringsEqual(name, ViewType::kEditor) ? makeView(this) : nullptr;
}
}

BEGIN_FACTORY_DEF("VST2413 VST3 Port", "https://github.com/ruliciamisaki/vst2413-public", "")
	DEF_CLASS2(INLINE_UID_FROM_FUID(Opll::kClassId), PClassInfo::kManyInstances, kVstAudioEffectClass,
		"VST2413", 0, Steinberg::Vst::PlugType::kInstrumentSynth, VST2413_VERSION, kVstVersionString, Opll::Plugin::create)
END_FACTORY
