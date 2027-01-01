// 音源部。emu2413 を包み、音色番号・ユーザー音色・音程を受け持つ。VST にも OS にも依存しない
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

struct __OPLL;

namespace Opll {

// パラメータ番号。プロジェクトに保存されるオートメーションが参照するため、並びを変えないこと
enum ParamId : int {
	kTL, kFB,
	kEG0, kMUL0, kAR0, kDR0, kSL0, kRR0, kKSR0, kKSL0, kAM0, kVIB0, kDIST0,
	kEG1, kMUL1, kAR1, kDR1, kSL1, kRR1, kKSR1, kKSL1, kAM1, kVIB1, kDIST1,
	kNumRegs,						// ここまでがユーザー音色(8バイト相当)の中身
	kPitch = kNumRegs,				// CALL PITCH 相当。A4 の周波数(Hz)
	kTranspose,						// CALL TRANSPOSE 相当。cent
	kBendRange,						// ピッチベンドの幅。半音
	kMono,							// 0=POLY(9音) 1=MONO(1音。後から来た音が前の音を止める)
	kNumParams
};

struct MidiEvent {
	enum Kind : uint8_t { Program, Param, Bend, Note };	// 同じ位置ではこの順に処理する
	int offset = 0;
	Kind kind = Note;
	int id = 0;			// Param: 番号  Note: ノート番号
	float value = 0;	// Program: 音色番号  Param: 値  Bend: -1～1  Note: ベロシティ(0 なら離鍵)
	int onlyFor = -1;	// Param: 画面で編集した時の音色番号。今と違えば捨てる
};

class Engine {
public:
	static constexpr int kChannels = 9;
	static constexpr int kNumPrograms = 128;		// 音色番号 @0～@127
	static constexpr int kFirstUser = 63;			// @63 以降がユーザー音色
	static constexpr int kNumUser = kNumPrograms - kFirstUser;
	static constexpr size_t kNameLength = 14;

	Engine();
	~Engine();
	Engine(const Engine &) = delete;
	Engine &operator=(const Engine &) = delete;

	// ---- 音声スレッド。events は offset 順に並んでいること
	void process(const std::vector<MidiEvent> &events, float *out, int frames);
	void setSampleRate(double rate);
	void allOff();

	// ---- パラメータ
	static int min(int id);
	static int max(int id);
	static int initial(int id);
	static double toNorm(int id, int value);
	static int toValue(int id, double norm);
	static const char *paramName(int id);
	static const char *unit(int id);
	static std::string display(int id, int value);
	static bool isSwitch(int id);
	int get(int id);							// 内蔵音色の間は、その音色の値を返す
	bool set(int id, int value);				// 内蔵音色の中身は変えられない(false)

	// ---- 音色
	static bool isUser(int p) { return p >= kFirstUser && p < kNumPrograms; }
	static bool isAvailable(int p);				// 資料の表にない番号は選べない
	static int next(int p, int dir);
	int program();
	bool setProgram(int p);						// 選べない番号なら何もせず false
	std::wstring name(int p);
	bool rename(int p, const std::wstring &s);
	void copy();
	bool paste();								// ユーザー音色へだけ貼れる
	static bool canPaste();

	// ---- 保存と読み込み
	std::vector<uint8_t> state();
	bool setState(const uint8_t *d, size_t n);

	std::atomic<int> scale{1};					// 画面の大きさ(1 か 2)

private:
	struct Patch { uint8_t v[kNumRegs]; };
	struct User { Patch patch; std::wstring name; };
	struct Channel { bool on = false; int note = 0; int chipVoice = 0; };

	static int chipVoice(int p);				// 内蔵音色の、チップ上の番号(1～15)。ユーザー音色は 0
	static Patch preset(int p);
	static User initialUser(int p);
	const Patch current() const;
	void write(int reg, int data);
	void writePatch();
	void writePitch(int ch, bool key);
	void repitch();
	void toMono();
	void noteOn(int note, float velocity);
	void noteOff(int note);
	bool setLocked(int id, int value);
	bool setProgramLocked(int p);
	static Patch &clipPatch();

	std::recursive_mutex mtx;
	__OPLL *opll = nullptr;
	int prog = 0;
	int tune[kNumParams - kNumRegs];
	float bend = 0;
	User user[kNumUser];
	Channel ch[kChannels];
	int last = kChannels - 1;
	// MONO で前の音を止めた瞬間の段差を、短く減衰させてプチノイズを防ぐ
	int cut = 0;		// 段差を測り終えるまでの残りサンプル数
	float level = 0, residue = 0, fade = 0;
};
}
