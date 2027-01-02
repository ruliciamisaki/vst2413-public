#include "Ui.h"
#include "Engine.h"
#include "Font.h"
#include <algorithm>
#include <cstdlib>
#include <cwchar>

using namespace Opll;

namespace {
const uint32_t BG = 0x000040, FG = 0xffffff, CY = 0x00ffff, GR = 0x00ff00, YE = 0xffff00, DK = 0, LN = 0x00aaaa,
	BT = 0x3c3c82, DIM = 0x8080a0, OFF = 0x505078, SEL = 0x2050c0;	// OFF: 内蔵音色の間、触れない部分
// パラメータ表。1行に「名前、Mの欄とスライダー、Cの欄とスライダー」を並べる
const int CW = 48, kOpX[2] = {212, 424}, kSlide = 120, kHeadY = 168, kRowY = 188, kRowH = 22;
struct Row { int m, c, indent; const wchar_t *en, *ja; };	// c が負の行は M だけ
const Row kRows[] = {
	{kTL, -1, 0, L"TOTAL LEVEL(TL)", L"トータルレベル"},
	{kFB, -1, 0, L"FEEDBACK(FB)", L"フィードバック"},
	{kEG0, kEG1, 0, L"EG-TYPE", L"エンベロープタイプ"},
	{kMUL0, kMUL1, 0, L"MULTIPLE LEVEL(MUL)", L"マルチプルレベル"},
	{kAR0, kAR1, 24, L"ATTACK RATE(AR)", L"アタック"},
	{kDR0, kDR1, 24, L"DECAY RATE(DR)", L"ディケイ"},
	{kSL0, kSL1, 24, L"SUSTAIN LEVEL(SL)", L"サスティン"},
	{kRR0, kRR1, 24, L"RELEASE RATE(RR)", L"リリース"},
	{kKSR0, kKSR1, 24, L"KEY RATE SCALING(KSR)", L"キーレイトスケーリング"},
	{kKSL0, kKSL1, 24, L"KEY LEVEL SCALING(KSL)", L"キーレベルスケール"},
	{kAM0, kAM1, 0, L"AMP-MOD(TREMOLO)", L"トレモロ"},
	{kVIB0, kVIB1, 0, L"VIBRATO", L"ビブラート"},
	{kDIST0, kDIST1, 0, L"DISTORTION", L"ディストーション"}};
const int kNumRows = sizeof kRows / sizeof kRows[0], kChecks = 10;	// kChecks 行目からはチェック欄
// 下段。TUNING の3項目は横に並べ、その下に発音モードを置く
const int kTuneX[3] = {72, 260, 448}, kTuneY = 502, kModeY = 532, kModeX[2] = {112, 176};
const int kRename = -1;
bool in(int x, int y, int rx, int ry, int rw, int rh = 20) { return x >= rx && x < rx + rw && y >= ry && y < ry + rh; }

const Glyph *glyph(wchar_t c)
{
	const Glyph *e = kGlyphs + kNumGlyphs;
	const Glyph *g = std::lower_bound(kGlyphs, e, c, [](const Glyph &a, wchar_t b) { return a.cp < b; });
	if (g != e && g->cp == c) return g;
	return c == L'?' ? nullptr : glyph(L'?');
}
const int kFileH = 20, kFileW = 290;
std::wstring at(int p) { return L"@" + std::to_wstring(p); }
}

Ui::Ui(UiModel &model) : m(model), px(W * H)
{
	for (int op = 0; op < 2; op++)
		for (int i = 0; i < kNumRows; i++) {
			const int id = op ? kRows[i].c : kRows[i].m, x = kOpX[op], y = kRowY + i * kRowH;
			if (id < 0) continue;
			if (i >= kChecks) checks.push_back({id, x, y});
			else cells.push_back({id, x, y, CW, x + CW + 12, kSlide, Engine::min(id), Engine::max(id), 1});
		}
	cells.push_back({kPitch, kTuneX[0], kTuneY, CW, kTuneX[0] + 60, 112, Engine::min(kPitch), Engine::max(kPitch), 1});
	// TRANSPOSE は範囲がとても広いので、スライダーは±2オクターブを半音刻みで動かす。細かい値は数値欄とホイールで
	cells.push_back({kTranspose, kTuneX[1], kTuneY, 60, kTuneX[1] + 72, 104, -2400, 2400, 100});
	cells.push_back({kBendRange, kTuneX[2], kTuneY, CW, kTuneX[2] + 60, 112, Engine::min(kBendRange), Engine::max(kBendRange), 1});
}

int Ui::textWidth(const std::wstring &s)
{
	int w = 0;
	for (wchar_t c : s) if (const Glyph *g = glyph(c)) w += g->w;
	return w;
}
bool Ui::user() const { return Engine::isUser(m.program()); }
bool Ui::enabled(int id) const { return id >= kNumRegs || user(); }

// ---------------------------------------------------------------- 操作
const Ui::Cell *Ui::cellAt(int x, int y, bool *slider) const
{
	for (const Cell &c : cells) {
		if (!enabled(c.id)) continue;
		if (in(x, y, c.x, c.y, c.w)) { if (slider) *slider = false; return &c; }
		if (in(x, y, c.sx - 6, c.y, c.sw + 13)) { if (slider) *slider = true; return &c; }
	}
	return nullptr;
}
void Ui::setOnce(int id, int v)
{
	if (!enabled(id)) return;
	v = std::max(Engine::min(id), std::min(Engine::max(id), v));
	if (v == m.get(id)) return;
	m.beginEdit(id);
	m.edit(id, v);
	m.endEdit(id);
}
void Ui::nudge(int id, int d) { setOnce(id, m.get(id) + d); }
void Ui::slide(const Cell &c, int x)
{
	if (!enabled(c.id)) return;
	int s = (c.hi - c.lo) / c.step, d = std::max(0, std::min(c.sw, x - c.sx));
	int v = c.lo + (d * s * 2 + c.sw) / (c.sw * 2) * c.step;
	if (v != m.get(c.id)) m.edit(c.id, v);
}
void Ui::startEdit(int id) { editId = id; buf = std::to_wstring(m.get(id)); fresh = true; dirty = true; editProg = m.program(); }
void Ui::startRename() { if (user()) { renaming = true; fresh = true; editProg = m.program(); buf = m.name(editProg); } }
// 入力の途中で、オートメーションなどにより音色が替わったら、別の音色を書き換えないよう入力を捨てる
void Ui::dropStale()
{
	if (m.program() == editProg || (!renaming && editId < 0) || editId >= kNumRegs) return;
	editId = -1;
	renaming = false;
	dirty = true;
}
void Ui::commit()
{
	dirty = true;
	dropStale();
	if (editId >= 0) {
		int id = editId;
		editId = -1;
		if (!fresh && !buf.empty() && buf != L"-") setOnce(id, int(wcstol(buf.c_str(), nullptr, 10)));
	}
	if (renaming) {
		renaming = false;
		if (!fresh && !buf.empty()) m.rename(buf);
	}
}
void Ui::focusLost() { commit(); popup.kind = Pop::None; if (drag) mouseUp(); }

void Ui::openPopup(Pop k)
{
	Popup p;
	p.kind = k;
	if (k == Pop::File) {
		p.items = {tr(L"Load Preset", L"プリセットの読み込み"), tr(L"Save Preset", L"プリセットを保存"),
			tr(L"Interface Size", L"インターフェイスサイズ変更"), tr(L"Language (言語)", L"言語切り替え (Language)")};
		p.cols = 1; p.iw = kFileW; p.ih = kFileH; p.x = W - 8 - kFileW; p.y = 62;
	} else {
		for (int i = 0; i < Engine::kNumPrograms; i++) {
			if (!Engine::isAvailable(i)) continue;
			p.items.push_back(k == Pop::Tone ? at(i) + L" " + m.name(i) : at(i));
			p.values.push_back(i);
		}
		p.ih = 20;
		if (k == Pop::Number) { p.cols = 8; p.iw = 44; p.x = 272; p.y = 30; }
		else {
			p.cols = 4; p.iw = 158; p.x = 0; p.y = 62;
			if (user()) { p.items.push_back(tr(L"Rename...", L"音色名を変更...")); p.values.push_back(kRename); }
		}
	}
	p.rows = (int(p.items.size()) + p.cols - 1) / p.cols;
	popup = p;
	dirty = true;
}
int Ui::popupHit(int x, int y) const
{
	const Popup &p = popup;
	int cx = x - p.x - 4, cy = y - p.y - 4;
	if (cx < 0 || cy < 0) return -1;
	int c = cx / p.iw, r = cy / p.ih, i = c * p.rows + r;
	return c < p.cols && r < p.rows && i < int(p.items.size()) ? i : -1;
}
void Ui::choose(int i, int x)
{
	Popup p = popup;
	popup.kind = Pop::None;
	dirty = true;
	if (i < 0) return;
	if (p.kind != Pop::File) {
		if (p.values[i] == kRename) startRename(); else m.selectProgram(p.values[i]);
	} else if (i >= 2) {
		// 右端の「1x 2x」「EN JA」はそれぞれ押せる。それ以外の所では切り替える
		const int rx = x - p.x - (kFileW - 44);
		const bool second = rx >= 20 || (rx < 0 && !(i == 2 ? m.scale() == 2 : m.japanese()));
		m.menu(i == 2 ? (second ? Menu::Scale2 : Menu::Scale1) : second ? Menu::Japanese : Menu::English);
	} else m.menu(i == 0 ? Menu::LoadPreset : Menu::SavePreset);
}

void Ui::mouseDown(int x, int y, int mods, bool right)
{
	dirty = true;
	hoverX = x; hoverY = y;
	mouseUp();	// ドラッグ中に別のボタンが押された時は、先の操作を終える
	if (popup.kind != Pop::None) { choose(popupHit(x, y), x); return; }
	commit();
	if (right) { if (in(x, y, 380, 40, 176)) startRename(); return; }
	bool slider;
	if (const Cell *c = cellAt(x, y, &slider)) {
		if (!slider) { startEdit(c->id); return; }
		if (mods & Shift) { nudge(c->id, x > c->sx + c->sw / 2 ? 1 : -1); return; }
		drag = c;
		m.beginEdit(c->id);
		slide(*c, x);
		return;
	}
	for (const Check &c : checks) if (in(x, y, c.x, c.y, CW)) { setOnce(c.id, !m.get(c.id)); return; }
	for (int i = 0; i < 2; i++) if (in(x, y, kModeX[i], kModeY, 56)) { setOnce(kMono, i); return; }
	if (in(x, y, 380, 8, 64)) openPopup(Pop::Number);
	else if (in(x, y, 492, 8, 60)) m.copy();
	else if (in(x, y, 560, 8, 64)) { if (user() && m.canPaste()) m.paste(); }
	else if (in(x, y, 352, 40, 24)) m.selectProgram(Engine::next(m.program(), -1));
	else if (in(x, y, 560, 40, 24)) m.selectProgram(Engine::next(m.program(), 1));
	else if (in(x, y, 380, 40, 176)) openPopup(Pop::Tone);
	else if (in(x, y, 596, 40, 28)) openPopup(Pop::File);
	else if (in(x, y, 568, 132, 56)) m.menu(Menu::About);
}
void Ui::mouseMove(int x, int y, int)
{
	hoverX = x; hoverY = y;
	if (popup.kind != Pop::None) {
		int h = popupHit(x, y);
		if (h != popup.hover) { popup.hover = h; dirty = true; }
	} else if (drag) slide(*drag, x);
}
void Ui::mouseUp() { if (drag) { m.endEdit(drag->id); drag = nullptr; } }
bool Ui::wheel(int x, int y, int dir)
{
	if (popup.kind != Pop::None) return true;
	const Cell *c = cellAt(x, y, nullptr);
	if (!c || drag) return false;
	commit();
	nudge(c->id, dir > 0 ? 1 : -1);
	return true;
}
bool Ui::key(int k)
{
	if (popup.kind != Pop::None) {
		if (k == Esc) { popup.kind = Pop::None; dirty = true; return true; }
		return false;
	}
	if (renaming) {
		if (k == Enter || k == Tab) commit();
		else if (k == Esc) renaming = false;
		else if (k == Back || k == Del) { if (fresh) buf.clear(); fresh = false; if (!buf.empty()) buf.pop_back(); }
		else if ((k >= 32 && k < 127) || (k >= 0x3000 && k < 0x10000)) {
			if (fresh) buf.clear();
			fresh = false;
			if (buf.size() < Engine::kNameLength) buf += wchar_t(k);
		}
		dirty = true;
		return true;
	}
	bool digit = k >= '0' && k <= '9';
	int id = editId;
	if (id < 0) {
		// 欄を押さなくても、カーソルが乗っていれば直接入力できる
		const Cell *c = cellAt(hoverX, hoverY, nullptr);
		if (!c || drag) return false;
		id = c->id;
		if (digit) startEdit(id);
	}
	// 負の値がある項目では、入力の先頭の - は符号。それ以外の + - は1ずつ動かす
	bool sign = k == '-' && editId >= 0 && Engine::min(id) < 0 && (fresh || buf.empty());
	if (k == '+' || k == Up) { commit(); nudge(id, 1); return true; }
	if (!sign && (k == '-' || k == Down)) { commit(); nudge(id, -1); return true; }
	if (editId < 0) return false;
	dirty = true;
	if (digit || sign) {
		if (fresh) buf.clear();
		fresh = false;
		size_t limit = std::to_wstring(Engine::max(id)).size() + (!buf.empty() && buf[0] == L'-');
		if (buf.size() < limit) buf += wchar_t(k);
	} else if (k == Back || k == Del) {
		if (fresh) buf.clear();
		fresh = false;
		if (!buf.empty()) buf.pop_back();
	} else if (k == Esc) editId = -1;
	else if (k == Enter) commit();
	else if (k == Tab) {
		commit();
		size_t n = cells.size(), i = 0;
		while (i < n && cells[i].id != id) i++;
		do i = (i + 1) % n; while (!enabled(cells[i].id));
		startEdit(cells[i].id);
	} else return false;
	return true;
}

// ---------------------------------------------------------------- 描画
void Ui::rect(int x, int y, int w, int h, uint32_t c)
{
	int x1 = std::min(x + w, W), y1 = std::min(y + h, H);
	x = std::max(x, 0);
	for (int j = std::max(y, 0); j < y1; j++) for (int i = x; i < x1; i++) px[j * W + i] = c;
}
void Ui::frame(int x, int y, int w, int h, uint32_t fill, uint32_t ln) { rect(x, y, w, h, ln); rect(x + 1, y + 1, w - 2, h - 2, fill); }
void Ui::line(int x0, int y0, int x1, int y1, uint32_t c)
{
	int n = std::max(std::max(abs(x1 - x0), abs(y1 - y0)), 1);
	for (int i = 0; i <= n; i++) rect(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, 1, 1, c);
}
void Ui::text(int x, int y, const std::wstring &s, uint32_t c, int maxW)
{
	int end = x + maxW;
	for (wchar_t ch : s) {
		const Glyph *g = glyph(ch);
		if (!g) continue;
		if (x + g->w > end) return;
		for (int j = 0; j < 16; j++) for (int i = 0; i < g->w; i++) if (g->row[j] >> (15 - i) & 1) rect(x + i, y + j, 1, 1, c);
		x += g->w;
	}
}
void Ui::center(int x, int y, int w, const wchar_t *s, uint32_t c) { text(x + (w - textWidth(s)) / 2, y, s, c); }
// dir: 0=下 1=左 2=右。(x,y)は中心
void Ui::tri(int x, int y, int dir, uint32_t c)
{
	for (int i = 0; i < 5; i++) {
		if (dir == 0) rect(x - 4 + i, y - 2 + i, 9 - 2 * i, 1, c);
		else rect(dir == 1 ? x + 2 - i : x - 2 + i, y - 4 + i, 1, 9 - 2 * i, c);
	}
}
void Ui::button(int x, int y, int w, const wchar_t *s, uint32_t c) { frame(x, y, w, 20, BT, c); center(x, y + 2, w, s, c); }
void Ui::drop(int x, int y, int w, const std::wstring &s)
{
	frame(x, y, w, 20, DK, LN);
	text(x + 5, y + 2, s, FG, w - 22);
	tri(x + w - 11, y + 9, 0, CY);
}

// YM2413 の接続は MODULATOR → CARRIER の一通りだけ。帰還は MODULATOR にかかる
void Ui::diagram()
{
	frame(8, 8, 232, 148, DK, CY);
	auto arrow = [&](int x, int y) { for (int i = 0; i < 6; i++) rect(x - 1 - i, y - i * 2 / 3, 1, 2 * (i * 2 / 3) + 1, GR); };
	const int mx = 46, cx = 144, y = 70, bw = 44, bh = 28, cy = y + bh / 2;
	line(mx + bw, cy, cx, cy, GR); arrow(cx, cy);
	line(cx + bw, cy, 226, cy, GR); arrow(230, cy);
	line(mx + bw + 12, cy, mx + bw + 12, y - 18, GR);
	line(mx + bw + 12, y - 18, mx - 18, y - 18, GR);
	line(mx - 18, y - 18, mx - 18, cy, GR);
	line(mx - 18, cy, mx, cy, GR); arrow(mx, cy);
	frame(mx, y, bw, bh, 0x003200, GR); center(mx, y + 6, bw, L"M", GR);
	frame(cx, y, bw, bh, 0x003200, GR); center(cx, y + 6, bw, L"C", GR);
	text(mx - 18, y - 38, L"FB " + std::to_wstring(m.get(kFB)), GR);
	center(mx - 14, y + bh + 6, bw + 28, L"MODULATOR", GR);
	center(cx - 10, y + bh + 6, bw + 20, L"CARRIER", GR);
}

void Ui::drawPopup()
{
	const Popup &p = popup;
	frame(p.x, p.y, std::min(p.cols * p.iw + 8, W - p.x), p.rows * p.ih + 8, 0xe6e6e6, DK);
	for (int i = 0; i < int(p.items.size()); i++) {
		int x = p.x + 4 + i / p.rows * p.iw, y = p.y + 4 + i % p.rows * p.ih;
		bool hot = i == p.hover;
		if (hot) rect(x, y, p.iw, p.ih, SEL);
		else if (p.kind != Pop::File && p.values[i] == m.program()) rect(x, y, p.iw, p.ih, 0xa8c8f0);
		uint32_t c = hot ? FG : DK;
		text(x + 4, y + 2, p.items[i], c, p.iw - 6);
		if (p.kind == Pop::File && i >= 2) {
			int sx = p.x + kFileW - 44;
			text(sx, y + 2, i == 2 ? L"1x 2x" : L"EN JA", c);
			rect(sx + ((i == 2 ? m.scale() == 2 : m.japanese()) ? 24 : 0), y + 18, 16, 1, c);
		}
	}
}

void Ui::drawCell(const Cell &c)
{
	bool on = enabled(c.id), ed = editId == c.id;
	std::wstring t = ed ? buf : std::to_wstring(m.get(c.id));
	int w = textWidth(t), tx = c.x + (c.w - w) / 2;
	frame(c.x, c.y, c.w, 20, ed ? FG : on ? DK : BG, ed ? CY : on ? LN : OFF);
	if (ed && fresh) rect(tx - 1, c.y + 2, w + 2, 16, SEL);
	text(tx, c.y + 2, t, ed && !fresh ? DK : on ? FG : OFF);
	if (ed && !fresh) rect(tx + w, c.y + 2, 1, 16, DK);
	// 左が最小、右が最大
	int y = c.y + 10, v = std::max(c.lo, std::min(c.hi, m.get(c.id))), s = c.hi - c.lo;
	for (int i = 0; i < 5; i++) rect(c.sx + i * c.sw / 4, y - 4, 1, 9, on ? LN : OFF);
	rect(c.sx, y, c.sw + 1, 1, on ? FG : OFF);
	frame(c.sx + ((v - c.lo) * c.sw * 2 + s) / (s * 2) - 3, y - 7, 7, 15, on ? CY : OFF, on ? DK : BG);
}

void Ui::draw()
{
	rect(0, 0, W, H, BG);
	const int prog = m.program();
	const bool on = user();
	const uint32_t head = on ? CY : OFF, title = on ? YE : OFF;
	diagram();
	text(256, 10, L"Program Number", FG);
	drop(380, 8, 64, at(prog));
	button(492, 8, 60, L"COPY", FG);
	button(560, 8, 64, L"PASTE", on && m.canPaste() ? FG : DIM);
	text(256, 42, L"Tone Name", FG);
	button(352, 40, 24, L"", FG); tri(364, 50, 1, FG);
	if (renaming) {
		frame(380, 40, 176, 20, FG, CY);
		// 長い名前は右端が見えるように詰める
		std::wstring t = buf;
		while (textWidth(t) > 160) t.erase(0, 1);
		int w = textWidth(t);
		if (fresh) rect(384, 42, w + 2, 16, SEL);
		text(385, 42, t, fresh ? FG : DK);
		if (!fresh) rect(385 + w, 42, 1, 16, DK);
	} else drop(380, 40, 176, m.name(prog));
	button(560, 40, 24, L"", FG); tri(572, 50, 2, FG);
	button(596, 40, 28, L"", FG);
	frame(603, 43, 14, 14, CY, FG); rect(606, 43, 8, 5, DK); rect(605, 50, 10, 7, FG);
	text(256, 74, on ? tr(L"USER TONE", L"ユーザー音色") : tr(L"PRESET TONE", L"内蔵音色"), YE);
	if (!on) text(256, 94, tr(L"Only TUNING / VOICE MODE are active", L"TUNING / 発音モードのみ有効"), DIM);
	text(568, 134, L"VST2413", CY);

	rect(8, 162, 624, 1, LN);
	text(kOpX[0], kHeadY, L"MODULATOR(M)", title);
	text(kOpX[1], kHeadY, L"CARRIER(C)", title);
	for (int i = 0; i < kNumRows; i++) text(8 + kRows[i].indent, kRowY + i * kRowH + 2, tr(kRows[i].en, kRows[i].ja), head);
	auto box = [&](int x, int y, bool set, bool live) { frame(x, y + 4, 12, 12, set ? (live ? GR : OFF) : live ? DK : BG, live ? FG : OFF); };
	for (const Check &c : checks) box(c.x + (CW - 12) / 2, c.y, m.get(c.id) != 0, on);

	rect(8, 478, 624, 1, LN);
	text(8, kTuneY + 2, L"TUNING", YE);
	text(kTuneX[0], kTuneY - 18, tr(L"PITCH (Hz)", L"ピッチ(Hz)"), CY);
	text(kTuneX[1], kTuneY - 18, tr(L"TRANSPOSE (cent)", L"トランスポーズ(cent)"), CY);
	text(kTuneX[2], kTuneY - 18, tr(L"PITCH WHEEL RANGE", L"ピッチホイールレンジ"), CY);
	text(8, kModeY + 2, tr(L"VOICE MODE", L"発音モード"), YE);
	for (int i = 0; i < 2; i++) {
		box(kModeX[i], kModeY, m.get(kMono) == i, true);
		text(kModeX[i] + 17, kModeY + 2, i ? L"MONO" : L"POLY", FG);
	}

	for (const Cell &c : cells) drawCell(c);
	if (popup.kind != Pop::None) drawPopup();
}

std::vector<int> Ui::snapshot()
{
	std::vector<int> s;
	for (int i = 0; i < kNumParams; i++) s.push_back(m.get(i));
	s.push_back(m.program()); s.push_back(m.canPaste()); s.push_back(m.scale()); s.push_back(m.japanese());
	for (wchar_t c : m.name(m.program())) s.push_back(c);
	return s;
}
bool Ui::update()
{
	dropStale();
	std::vector<int> s = snapshot();
	if (!dirty && s == last) return false;
	last = s;
	dirty = false;
	draw();
	return true;
}
