// 画面の描画と操作。画素に自前で描くため、OS にも VST にも依存しない
// 作りは VOPMex 2.0 (VST3) の画面に倣う
#pragma once
#include <cstdint>
#include <string>
#include <vector>

enum class Menu { LoadPreset, SavePreset, Scale1, Scale2, English, Japanese, About };

// 画面から見た音源
struct UiModel {
	virtual ~UiModel() {}
	virtual int get(int id) = 0;
	virtual void beginEdit(int id) = 0;
	virtual void edit(int id, int value) = 0;
	virtual void endEdit(int id) = 0;
	virtual int program() = 0;
	virtual void selectProgram(int p) = 0;
	virtual std::wstring name(int p) = 0;
	virtual void rename(const std::wstring &s) = 0;
	virtual void copy() = 0;
	virtual void paste() = 0;
	virtual bool canPaste() = 0;
	virtual int scale() = 0;
	virtual bool japanese() = 0;		// 表示の言語。偽なら英語
	virtual void menu(Menu m) = 0;
};

class Ui {
public:
	static constexpr int W = 640, H = 560;
	enum Mod { Shift = 1 };
	enum Key { Enter = 13, Esc = 27, Back = 8, Tab = 9, Del = 127, Up = 0x100, Down };

	explicit Ui(UiModel &m);
	void mouseDown(int x, int y, int mods, bool right = false);
	void mouseMove(int x, int y, int mods);
	void mouseUp();
	bool wheel(int x, int y, int dir);
	bool key(int k);				// Key または文字。使ったら true
	bool wantsKeys() const { return editId >= 0 || renaming || popup.kind != Pop::None; }
	void focusLost();
	bool update();					// 描き直したら true
	const uint32_t *pixels() const { return px.data(); }
	static int textWidth(const std::wstring &s);

private:
	struct Cell { int id, x, y, w, sx, sw, lo, hi, step; };	// 数値欄。スライダーは右隣(sx から長さ sw)で、lo～hi を step 刻みで動く
	struct Check { int id, x, y; };		// 欄と同じ幅で押せる
	enum class Pop { None, Number, Tone, File };
	struct Popup {
		Pop kind = Pop::None;
		int x = 0, y = 0, cols = 1, rows = 0, iw = 0, ih = 0, hover = -1;
		std::vector<std::wstring> items;
		std::vector<int> values;	// 選んだ時の音色番号。kRename は改名
	} popup;

	bool user() const;
	bool enabled(int id) const;
	void openPopup(Pop k);
	int popupHit(int x, int y) const;
	void choose(int i, int x);
	const Cell *cellAt(int x, int y, bool *slider) const;
	void slide(const Cell &c, int x);
	void nudge(int id, int d);
	void setOnce(int id, int v);
	void startEdit(int id);
	void startRename();
	void commit();
	void dropStale();

	void draw();
	void rect(int x, int y, int w, int h, uint32_t c);
	void frame(int x, int y, int w, int h, uint32_t fill, uint32_t line);
	void line(int x0, int y0, int x1, int y1, uint32_t c);
	void text(int x, int y, const std::wstring &s, uint32_t c, int maxW = 9999);
	void center(int x, int y, int w, const wchar_t *s, uint32_t c);
	void button(int x, int y, int w, const wchar_t *s, uint32_t c);
	void drop(int x, int y, int w, const std::wstring &s);
	void tri(int x, int y, int dir, uint32_t c);
	void diagram();
	void drawCell(const Cell &c);
	const wchar_t *tr(const wchar_t *en, const wchar_t *ja) { return m.japanese() ? ja : en; }
	void drawPopup();
	std::vector<int> snapshot();

	UiModel &m;
	std::vector<uint32_t> px;
	std::vector<Cell> cells;
	std::vector<Check> checks;
	std::vector<int> last;
	bool dirty = true;
	const Cell *drag = nullptr;
	int hoverX = -1, hoverY = -1;
	int editId = -1;
	int editProg = -1;		// 入力を始めた時の音色番号
	bool renaming = false;
	std::wstring buf;
	bool fresh = false;		// 欄を開いた直後。最初の1字で元の値を置き換える
};
