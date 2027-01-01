#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <cstring>
extern "C" {
#include "emu2413/emu2413.h"
}

namespace Opll {
namespace {
const unsigned kClock = 3579545;			// YM2413 のマスタークロック
const double kChipRate = kClock / 72.0;

// 音色番号と内蔵音色の対応。voice は YM2413 の音色番号
struct PresetInfo { int program, voice; const wchar_t *name; };
const PresetInfo kPresets[] = {
	{0, 3, L"Piano"}, {2, 1, L"Violin"}, {3, 4, L"Flute"}, {4, 5, L"Clarinet"}, {5, 6, L"Oboe"}, {6, 7, L"Trumpet"},
	{9, 8, L"Organ"}, {10, 2, L"Guitar"}, {12, 15, L"Electric Bass"}, {14, 11, L"Harpsichord"}, {16, 12, L"Vibraphone"},
	{23, 13, L"Synth Bass"}, {24, 10, L"Synthesizer"}, {33, 14, L"Wood Bass"}, {48, 9, L"Horn"}};
const PresetInfo *find(int p)
{
	for (const PresetInfo &i : kPresets) if (i.program == p) return &i;
	return nullptr;
}

struct ParamInfo { const char *name; int min, max, initial; const char *unit; };
const ParamInfo kInfo[kNumParams] = {
	{"Total Level (TL)", 0, 63, 63, ""}, {"Feedback (FB)", 0, 7, 0, ""},
#define OPERATOR(n) \
	{n " Envelope Type (EG)", 0, 1, 1, ""}, {n " Multiple (MUL)", 0, 15, 1, ""}, {n " Attack (AR)", 0, 15, 15, ""}, \
	{n " Decay (DR)", 0, 15, 15, ""}, {n " Sustain Level (SL)", 0, 15, 0, ""}, {n " Release (RR)", 0, 15, 15, ""}, \
	{n " Key Rate Scaling (KSR)", 0, 1, 0, ""}, {n " Key Level Scaling (KSL)", 0, 3, 0, ""}, \
	{n " Tremolo (AM)", 0, 1, 0, ""}, {n " Vibrato (VIB)", 0, 1, 0, ""}, {n " Distortion", 0, 1, 0, ""}
	OPERATOR("Modulator"), OPERATOR("Carrier"),
#undef OPERATOR
	{"Pitch", 410, 459, 440, "Hz"}, {"Transpose", -12799, 12799, 0, "cent"}, {"Pitch Wheel Range", 0, 12, 3, "st"},
	{"Voice Mode", 0, 1, 0, ""}};

std::mutex gClipMutex;
bool gClipValid = false;
// emu2413 の計算表は全インスタンスで共有される。新しい音源を作る時に、鳴っている他の音源の表を壊さないよう覚えておく
std::atomic<unsigned> gRate{44100};

void put32(std::vector<uint8_t> &v, uint32_t x) { for (int i = 0; i < 4; i++) v.push_back(uint8_t(x >> (8 * i))); }
uint32_t get32(const uint8_t *d) { return uint32_t(d[3]) << 24 | uint32_t(d[2]) << 16 | uint32_t(d[1]) << 8 | d[0]; }
const size_t kHead = 32, kUserSize = kNumRegs + Engine::kNameLength * 2;
}

// ---------------------------------------------------------------- 表
int Engine::min(int id) { return kInfo[id].min; }
int Engine::max(int id) { return kInfo[id].max; }
int Engine::initial(int id) { return kInfo[id].initial; }
const char *Engine::paramName(int id) { return kInfo[id].name; }
const char *Engine::unit(int id) { return kInfo[id].unit; }
bool Engine::isSwitch(int id) { return id < kNumRegs && id >= kEG0 && (id - kEG0) % 11 >= 6 && id != kKSL0 && id != kKSL1; }
double Engine::toNorm(int id, int v) { return double(v - min(id)) / (max(id) - min(id)); }
int Engine::toValue(int id, double n)
{
	int s = max(id) - min(id);
	// 段数が多い項目は、ホストが float に丸めても隣の値にずれないよう、最も近い値を選ぶ
	int v = s > 1000 ? int(std::lround(n * s)) : int(n * (s + 1));
	return min(id) + std::max(0, std::min(s, v));
}
std::string Engine::display(int id, int v)
{
	if (id == kMono) return v ? "MONO" : "POLY";
	return isSwitch(id) ? (v ? "ON" : "OFF") : std::to_string(v);
}

bool Engine::isAvailable(int p) { return isUser(p) || find(p); }
int Engine::next(int p, int dir)
{
	do p = (p + (dir < 0 ? kNumPrograms - 1 : 1)) % kNumPrograms; while (!isAvailable(p));
	return p;
}
int Engine::chipVoice(int p) { const PresetInfo *i = find(p); return i ? i->voice : 0; }

Engine::Patch Engine::preset(int p)
{
	OPLL_PATCH o[2];
	OPLL_getDefaultPatch(OPLL_2413_TONE, chipVoice(p), o);
	Patch r;
	r.v[kTL] = uint8_t(o[0].TL);
	r.v[kFB] = uint8_t(o[0].FB);
	for (int i = 0; i < 2; i++) {
		const unsigned v[11] = {o[i].EG, o[i].ML, o[i].AR, o[i].DR, o[i].SL, o[i].RR, o[i].KR, o[i].KL, o[i].AM, o[i].PM, o[i].WF};
		for (int k = 0; k < 11; k++) r.v[kEG0 + i * 11 + k] = uint8_t(v[k]);
	}
	return r;
}
Engine::User Engine::initialUser(int p)
{
	User u;
	for (int i = 0; i < kNumRegs; i++) u.patch.v[i] = uint8_t(initial(i));
	u.name = L"User " + std::to_wstring(p);
	return u;
}

// ---------------------------------------------------------------- 生成
Engine::Engine()
{
	for (int i = 0; i < kNumUser; i++) user[i] = initialUser(kFirstUser + i);
	for (int i = kNumRegs; i < kNumParams; i++) tune[i - kNumRegs] = initial(i);
	opll = OPLL_new(kClock, gRate);
	fade = float(std::exp(-1000.0 / gRate));
	writePatch();
}
Engine::~Engine() { OPLL_delete(opll); }

void Engine::setSampleRate(double r)
{
	std::lock_guard<std::recursive_mutex> l(mtx);
	gRate = unsigned(std::lround(r));
	OPLL_set_rate(opll, gRate);
	fade = float(std::exp(-1000.0 / r));	// 時定数 1ms
}

// ---------------------------------------------------------------- チップへの書き込み
void Engine::write(int reg, int data) { OPLL_writeReg(opll, unsigned(reg), unsigned(data)); }

const Engine::Patch Engine::current() const { return isUser(prog) ? user[prog - kFirstUser].patch : preset(prog); }

// ユーザー音色の置き場はチップに1組しかない。鳴っているユーザー音色の音もすべて変わる
void Engine::writePatch()
{
	if (!isUser(prog)) return;
	const uint8_t *v = user[prog - kFirstUser].patch.v;
	for (int i = 0; i < 2; i++) {
		const uint8_t *o = v + (i ? kEG1 : kEG0) - kEG0;
		write(i, o[kAM0] << 7 | o[kVIB0] << 6 | o[kEG0] << 5 | o[kKSR0] << 4 | o[kMUL0]);
		write(4 + i, o[kAR0] << 4 | o[kDR0]);
		write(6 + i, o[kSL0] << 4 | o[kRR0]);
	}
	write(2, v[kKSL0] << 6 | v[kTL]);
	write(3, v[kKSL1] << 6 | v[kDIST1] << 4 | v[kDIST0] << 3 | v[kFB]);
}

// YM2413 に音程ベンドの機能はない。F-Number(9bit)とブロック(3bit)を書き直して実現する
void Engine::writePitch(int c, bool key)
{
	// ノート番号に直した高さ。鳴らせる範囲(0～114)の外はオクターブ単位で折り返す
	double n = ch[c].note + tune[kTranspose - kNumRegs] / 100.0;
	while (n < 0) n += 12;
	while (n > 114) n -= 12;
	// ブロックは鍵盤のオクターブで決め、ベンドでは変えない。KSL と KSR の効きが途中で変わらないようにするため
	int block = std::max(0, std::min(7, int(std::floor((n + 0.5) / 12)) - 1));
	n += bend * tune[kBendRange - kNumRegs];
	double hz = tune[0] * std::pow(2.0, (n - 69) / 12);
	double f = hz / kChipRate * (1 << 19) / (1 << block);
	while (f >= 511.5 && block < 7) { f /= 2; block++; }
	int fnum = std::max(0, std::min(511, int(std::lround(f))));
	write(0x10 + c, fnum & 0xff);
	write(0x20 + c, (key ? 0x10 : 0) | block << 1 | fnum >> 8);
}
void Engine::repitch() { for (int i = 0; i < kChannels; i++) writePitch(i, ch[i].on); }

// MONO へ切り替えた時、最も新しい音だけを残す。以後はそのチャンネルだけを使う
void Engine::toMono()
{
	for (int i = 0; i < kChannels; i++) {
		int c = (last + kChannels - i) % kChannels;
		if (ch[c].on) { last = c; break; }
	}
	for (int i = 0; i < kChannels; i++) if (i != last && ch[i].on) { ch[i].on = false; writePitch(i, false); }
}

void Engine::noteOn(int note, float velocity)
{
	const bool mono = tune[kMono - kNumRegs] != 0;
	// 空きチャンネルを順に使う。9音すべて発音中なら、最も長く使われていないものを止めて使う
	// MONO では同じチャンネルを使い続けるので、前の音は余韻ごと止まる
	int c = mono ? last : (last + 1) % kChannels;
	for (int i = 0; i < kChannels && !mono; i++) {
		int k = (last + 1 + i) % kChannels;
		if (!ch[k].on) { c = k; break; }
	}
	if (ch[c].on) writePitch(c, false);
	// emu2413 はチップの出力を補間するので、段差はチップの2サンプル分までまたがる。その間は直前の値を保つ
	if (mono) cut = 2 + int(std::ceil(gRate / kChipRate));
	last = c;
	ch[c].on = true;
	ch[c].note = note;
	int volume = std::max(0, std::min(15, int(15 - velocity * 15)));
	write(0x30 + c, chipVoice(prog) << 4 | volume);
	writePitch(c, true);
}
void Engine::noteOff(int note)
{
	// 同じ音が重なっていれば、古い方から止める
	for (int i = 1; i <= kChannels; i++) {
		int c = (last + i) % kChannels;
		if (ch[c].on && ch[c].note == note) { ch[c].on = false; writePitch(c, false); return; }
	}
}
void Engine::allOff()
{
	std::lock_guard<std::recursive_mutex> l(mtx);
	for (int i = 0; i < kChannels; i++) if (ch[i].on) { ch[i].on = false; writePitch(i, false); }
}

void Engine::process(const std::vector<MidiEvent> &events, float *out, int frames)
{
	std::lock_guard<std::recursive_mutex> l(mtx);
	int pos = 0;
	auto render = [&](int to) { 
		for (; out && pos < to; pos++) {
			const float x = (4.0f / 32767) * OPLL_calc(opll);
			if (cut) { residue = level - x; cut--; }
			out[pos] = level = x + residue;
			residue = std::fabs(residue) < 1e-6f ? 0 : residue * fade;
		}
	};
	for (const MidiEvent &e : events) {
		render(std::max(0, std::min(frames, e.offset)));
		switch (e.kind) {
		case MidiEvent::Program: setProgramLocked(int(e.value)); break;
		case MidiEvent::Param: if (e.onlyFor < 0 || e.onlyFor == prog) setLocked(e.id, int(e.value)); break;
		case MidiEvent::Bend: bend = std::max(-1.0f, std::min(1.0f, e.value)); repitch(); break;
		case MidiEvent::Note: if (e.value > 0) noteOn(e.id, e.value); else noteOff(e.id); break;
		}
	}
	render(frames);
}

// ---------------------------------------------------------------- パラメータと音色
int Engine::get(int id)
{
	std::lock_guard<std::recursive_mutex> l(mtx);
	return id < kNumRegs ? current().v[id] : tune[id - kNumRegs];
}
bool Engine::setLocked(int id, int v)
{
	if (id < 0 || id >= kNumParams) return false;
	v = std::max(min(id), std::min(max(id), v));
	if (id >= kNumRegs) {
		int &t = tune[id - kNumRegs];
		if (id != kMono) { t = v; repitch(); }
		else if (t != v) { t = v; if (v) toMono(); }
		return true;
	}
	if (!isUser(prog)) return false;
	uint8_t &d = user[prog - kFirstUser].patch.v[id];
	if (d != v) { d = uint8_t(v); writePatch(); }
	return true;
}
bool Engine::set(int id, int v) { std::lock_guard<std::recursive_mutex> l(mtx); return setLocked(id, v); }

int Engine::program() { std::lock_guard<std::recursive_mutex> l(mtx); return prog; }
bool Engine::setProgramLocked(int p)
{
	if (!isAvailable(p)) return false;
	if (p != prog) { prog = p; writePatch(); }
	return true;
}
bool Engine::setProgram(int p) { std::lock_guard<std::recursive_mutex> l(mtx); return setProgramLocked(p); }

std::wstring Engine::name(int p)
{
	if (const PresetInfo *i = find(p)) return i->name;
	if (!isUser(p)) return L"---";
	std::lock_guard<std::recursive_mutex> l(mtx);
	return user[p - kFirstUser].name;
}
bool Engine::rename(int p, const std::wstring &s)
{
	if (!isUser(p)) return false;
	std::lock_guard<std::recursive_mutex> l(mtx);
	user[p - kFirstUser].name = s.substr(0, kNameLength);
	return true;
}
Engine::Patch &Engine::clipPatch() { static Patch p; return p; }
void Engine::copy()
{
	std::lock_guard<std::recursive_mutex> l(mtx);
	std::lock_guard<std::mutex> c(gClipMutex);
	clipPatch() = current();
	gClipValid = true;
}
bool Engine::canPaste() { std::lock_guard<std::mutex> c(gClipMutex); return gClipValid; }
bool Engine::paste()
{
	std::lock_guard<std::recursive_mutex> l(mtx);
	std::lock_guard<std::mutex> c(gClipMutex);
	if (!gClipValid || !isUser(prog)) return false;
	user[prog - kFirstUser].patch = clipPatch();
	writePatch();
	return true;
}

// ---------------------------------------------------------------- 保存と読み込み
// 見出し(識別子、版、音色番号、画面、音程3つ、発音モード)に続けて、ユーザー音色を番号順に並べる
std::vector<uint8_t> Engine::state()
{
	std::lock_guard<std::recursive_mutex> l(mtx);
	std::vector<uint8_t> v = {'V', '4', '1', '3'};
	put32(v, 1);
	put32(v, uint32_t(prog));
	put32(v, uint32_t(scale.load()));
	for (int t : tune) put32(v, uint32_t(t));	// 発音モードは 2.0.0 では予備(0)だった。0 は POLY
	for (const User &u : user) {
		v.insert(v.end(), u.patch.v, u.patch.v + kNumRegs);
		for (size_t i = 0; i < kNameLength; i++) {
			unsigned c = i < u.name.size() ? unsigned(u.name[i]) : 0;
			v.push_back(uint8_t(c));
			v.push_back(uint8_t(c >> 8));
		}
	}
	return v;
}
bool Engine::setState(const uint8_t *d, size_t n)
{
	if (n < kHead + kNumUser * kUserSize || memcmp(d, "V413", 4) || get32(d + 4) != 1) return false;
	std::lock_guard<std::recursive_mutex> l(mtx);
	for (int i = 0; i < kNumParams - kNumRegs; i++) {
		int id = kNumRegs + i;
		tune[i] = std::max(min(id), std::min(max(id), int(int32_t(get32(d + 16 + 4 * i)))));
	}
	scale = get32(d + 12) == 2 ? 2 : 1;
	for (int k = 0; k < kNumUser; k++) {
		const uint8_t *p = d + kHead + k * kUserSize;
		for (int i = 0; i < kNumRegs; i++) user[k].patch.v[i] = uint8_t(std::max(min(i), std::min(max(i), int(p[i]))));
		std::wstring s;
		for (size_t i = 0; i < kNameLength; i++) {
			unsigned c = p[kNumRegs + i * 2] | unsigned(p[kNumRegs + i * 2 + 1]) << 8;
			if (!c) break;
			s += wchar_t(c);
		}
		user[k].name = s;
	}
	int p = int(get32(d + 8));
	prog = isAvailable(p) ? p : 0;
	if (tune[kMono - kNumRegs]) toMono();
	writePatch();
	repitch();
	return true;
}
}
