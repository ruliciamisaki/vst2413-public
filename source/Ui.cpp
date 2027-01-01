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
const int CW = 44, SY = 26, SH = 44;	// 欄の幅、欄の上端からスライダーまで、スライダーの長さ
const int kCommonY = 188, kOpY[2] = {290, 370}, kTuneY = 472, kModeX = 544;
const int kRename = -1;
const wchar_t *const kHead[7] = {L"EG", L"MUL", L"AR", L"DR", L"SL", L"RR", L"KSL"};
int colX(int i) { return 112 + i * 52; }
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
	auto cell = [&](int id, int x, int y, int w) { cells.push_back({id, x, y, w, Engine::min(id), Engine::max(id), 1}); };
	cell(kTL, colX(0), kCommonY, CW);
	cell(kFB, colX(3), kCommonY, CW);
	for (int r = 0; r < 2; r++) {
		int o = r * (kEG1 - kEG0), y = kOpY[r];
		const int ids[7] = {kEG0, kMUL0, kAR0, kDR0, kSL0, kRR0, kKSL0};
		for (int i = 0; i < 7; i++) cell(ids[i] + o, colX(i), y, CW);
		checks.push_back({kKSR0 + o, 496, y, L"KSR"});
		checks.push_back({kAM0 + o, 496, y + 18, L"AM"});
		checks.push_back({kVIB0 + o, 496, y + 36, L"VIB"});
		checks.push_back({kDIST0 + o, 496, y + 54, L"DISTORTION"});
	}
	cell(kPitch, colX(0), kTuneY, CW);
	// TRANSPOSE は範囲がとても広いので、スライダーは±2オクターブを半音刻みで動かす。細かい値は数値欄とホイールで
	cells.push_back({kTranspose, colX(3), kTuneY, 64, -2400, 2400, 100});
	cell(kBendRange, colX(6), kTuneY, CW);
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
		if (in(x, y, c.x, c.y + 20, c.w, SY - 20 + SH + 4)) { if (slider) *slider = true; return &c; }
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
void Ui::slide(const Cell &c, int y)
{
	if (!enabled(c.id)) return;
	int s = (c.hi - c.lo) / c.step, up = std::max(0, std::min(SH, c.y + SY + SH - y));
	int v = c.lo + (up * s * 2 + SH) / (SH * 2) * c.step;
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
		p.items = {L"プリセットの読み込み", L"プリセットを保存", L"インターフェイスサイズ変更"};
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
			if (user()) { p.items.push_back(L"音色名を変更..."); p.values.push_back(kRename); }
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
	} else if (i == 2) {
		// 右端の「1x 2x」はそれぞれ押せる。それ以外の所では切り替える
		int rx = x - p.x - (kFileW - 44);
		m.menu(rx >= 20 ? Menu::Scale2 : rx >= 0 ? Menu::Scale1 : m.scale() == 2 ? Menu::Scale1 : Menu::Scale2);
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
		if (mods & Shift) { nudge(c->id, y < c->y + SY + SH / 2 ? 1 : -1); return; }
		drag = c;
		m.beginEdit(c->id);
		slide(*c, y);
		return;
	}
	for (const Check &c : checks) if (in(x, y, c.x, c.y, 100, 18)) { setOnce(c.id, !m.get(c.id)); return; }
	for (int i = 0; i < 2; i++) if (in(x, y, kModeX, kTuneY + i * 20, 64, 18)) { setOnce(kMono, i); return; }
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
	} else if (drag) slide(*drag, y);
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
		if (p.kind == Pop::File && i == 2) {
			int sx = p.x + kFileW - 44;
			text(sx, y + 2, L"1x 2x", c);
			rect(sx + (m.scale() == 2 ? 24 : 0), y + 18, 16, 1, c);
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
	int x = c.x + c.w / 2, y = c.y + SY, v = std::max(c.lo, std::min(c.hi, m.get(c.id))), s = c.hi - c.lo;
	for (int i = 0; i < 5; i++) rect(x - 9, y + i * SH / 4, 5, 1, on ? LN : OFF);
	rect(x, y, 1, SH + 1, on ? FG : OFF);
	frame(x - 7, y + SH - ((v - c.lo) * SH * 2 + s) / (s * 2) - 3, 15, 7, on ? CY : OFF, on ? DK : BG);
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
	text(256, 74, on ? L"ユーザー音色" : L"内蔵音色", YE);
	if (!on) text(256, 94, L"TUNING / VOICE MODE のみ有効", DIM);
	text(568, 134, L"VST2413", CY);

	rect(8, 162, 624, 1, LN);
	text(8, kCommonY + 2, L"COMMON", title);
	center(colX(0) - 42, 168, CW + 84, L"TOTAL LEVEL (TL)", head);
	center(colX(3) - 30, 168, CW + 60, L"FEEDBACK (FB)", head);

	rect(8, 265, 624, 1, on ? LN : OFF);
	for (int i = 0; i < 7; i++) center(colX(i), 271, CW, kHead[i], head);
	text(8, kOpY[0] + 2, L"MODULATOR", title); text(8, kOpY[0] + 20, L"(M)", title);
	text(8, kOpY[1] + 2, L"CARRIER", title); text(8, kOpY[1] + 20, L"(C)", title);
	for (const Check &c : checks) {
		frame(c.x, c.y + 3, 11, 11, m.get(c.id) ? (on ? GR : OFF) : on ? DK : BG, on ? FG : OFF);
		text(c.x + 16, c.y, c.label, on ? FG : OFF);
	}

	rect(8, 447, 624, 1, LN);
	text(8, kTuneY + 2, L"TUNING", YE);
	center(colX(0) - 18, 453, CW + 36, L"PITCH (Hz)", CY);
	center(colX(3) - 32, 453, 128, L"TRANSPOSE (cent)", CY);
	center(colX(6) - 46, 453, CW + 92, L"PITCH WHEEL RANGE", CY);
	text(kModeX, 453, L"VOICE MODE", CY);
	for (int i = 0; i < 2; i++) {
		frame(kModeX, kTuneY + i * 20 + 3, 11, 11, m.get(kMono) == i ? GR : DK, FG);
		text(kModeX + 16, kTuneY + i * 20, i ? L"MONO" : L"POLY", FG);
	}

	for (const Cell &c : cells) drawCell(c);
	if (popup.kind != Pop::None) drawPopup();
}

std::vector<int> Ui::snapshot()
{
	std::vector<int> s;
	for (int i = 0; i < kNumParams; i++) s.push_back(m.get(i));
	s.push_back(m.program()); s.push_back(m.canPaste()); s.push_back(m.scale());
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
