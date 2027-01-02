// Windowsの窓。Uiが描いた画素を1倍か2倍で写し、入力をUiへ渡す
#include "Plugin.h"
#include "Ui.h"
#include "public.sdk/source/vst/vsteditcontroller.h"
#include "pluginterfaces/base/keycodes.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shlobj.h>
#include <algorithm>
#include <atomic>

#define WIDEN2(s) L##s
#define WIDEN(s) WIDEN2(s)
static const wchar_t kVersion[] = WIDEN(VST2413_VERSION);

extern void *moduleHandle;

namespace Opll {
// ---------------------------------------------------------------- ファイル
static std::vector<uint8_t> readFile(const std::wstring &path)
{
	std::vector<uint8_t> v;
	if (path.empty()) return v;
	if (FILE *f = _wfopen(path.c_str(), L"rb")) {
		uint8_t b[4096];
		size_t n;
		while ((n = fread(b, 1, sizeof b, f)) > 0 && v.size() < (16u << 20)) v.insert(v.end(), b, b + n);
		fclose(f);
	}
	return v;
}
static bool writeFile(const std::wstring &path, const std::vector<uint8_t> &d)
{
	if (d.empty()) return false;
	FILE *f = _wfopen(path.c_str(), L"wb");
	if (!f) return false;
	bool ok = fwrite(d.data(), 1, d.size(), f) == d.size();
	return fclose(f) == 0 && ok;
}
static std::wstring presetDir()
{
	PWSTR p = nullptr;
	std::wstring s;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &p))) s = std::wstring(p) + L"\\VST3 Presets\\VST2413 VST3 Port\\VST2413";
	CoTaskMemFree(p);
	if (!s.empty()) SHCreateDirectoryExW(nullptr, s.c_str(), nullptr);
	return s;
}

// ---------------------------------------------------------------- 言語
// 曲ではなく使う人の好みなので、曲やプリセットには入れず、Windows のユーザー設定に覚えておく
static const wchar_t kRegKey[] = L"Software\\VST2413", kRegLang[] = L"Language";
static bool savedJapanese()
{
	wchar_t v[8] = L"";
	DWORD n = sizeof v;
	if (RegGetValueW(HKEY_CURRENT_USER, kRegKey, kRegLang, RRF_RT_REG_SZ, nullptr, v, &n) == ERROR_SUCCESS) return !wcscmp(v, L"ja");
	return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_JAPANESE;	// 選ばれるまでは Windows の表示言語に従う
}
static std::atomic<bool> &japaneseFlag() { static std::atomic<bool> f{savedJapanese()}; return f; }	// 開いている全画面で共有する
static void setJapanese(bool on)
{
	japaneseFlag() = on;
	const wchar_t *v = on ? L"ja" : L"en";
	RegSetKeyValueW(HKEY_CURRENT_USER, kRegKey, kRegLang, REG_SZ, v, 3 * sizeof(wchar_t));
}
static const wchar_t *tr(const wchar_t *en, const wchar_t *ja) { return japaneseFlag() ? ja : en; }

// ---------------------------------------------------------------- 窓
class View : public EditorView, public UiModel {
public:
	explicit View(Plugin *p) : EditorView(p), plug(p), ui(*this) { setRect(); }
	~View() override { destroy(); }

	tresult PLUGIN_API isPlatformTypeSupported(FIDString t) override { return FIDStringsEqual(t, kPlatformTypeHWND) ? kResultTrue : kInvalidArgument; }
	tresult PLUGIN_API attached(void *parent, FIDString type) override
	{
		if (isPlatformTypeSupported(type) != kResultTrue) return kResultFalse;
		HINSTANCE inst = (HINSTANCE)moduleHandle;
		wchar_t cls[64];
		swprintf(cls, 64, L"VST2413View%p", (void *)inst);
		WNDCLASSW wc = {};
		wc.style = CS_DBLCLKS;
		wc.lpfnWndProc = proc;
		wc.hInstance = inst;
		wc.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW);
		wc.lpszClassName = cls;
		RegisterClassW(&wc);	// 二つ目以降の窓では失敗してよい
		hwnd = CreateWindowExW(0, cls, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, rect.getWidth(), rect.getHeight(), (HWND)parent, nullptr, inst, this);
		if (!hwnd) return kResultFalse;
		SetTimer(hwnd, 1, 33, nullptr);
		return EditorView::attached(parent, type);
	}
	tresult PLUGIN_API removed() override { destroy(); return EditorView::removed(); }
	tresult PLUGIN_API onSize(ViewRect *r) override
	{
		if (hwnd && r) MoveWindow(hwnd, 0, 0, r->getWidth(), r->getHeight(), TRUE);
		return EditorView::onSize(r);
	}
	tresult PLUGIN_API checkSizeConstraint(ViewRect *r) override { r->right = r->left + rect.getWidth(); r->bottom = r->top + rect.getHeight(); return kResultTrue; }
	tresult PLUGIN_API onKeyDown(char16 c, int16 k, int16 mod) override
	{
		int key = c;
		switch (k) {
		case KEY_BACK: key = Ui::Back; break;
		case KEY_TAB: key = Ui::Tab; break;
		case KEY_RETURN: case KEY_ENTER: key = Ui::Enter; break;
		case KEY_ESCAPE: key = Ui::Esc; break;
		case KEY_DELETE: key = Ui::Del; break;
		case KEY_UP: key = Ui::Up; break;
		case KEY_DOWN: key = Ui::Down; break;
		case KEY_ADD: key = '+'; break;
		case KEY_SUBTRACT: key = '-'; break;
		default: if (k >= KEY_NUMPAD0 && k <= KEY_NUMPAD9) key = '0' + k - KEY_NUMPAD0;
		}
		if (!key || (mod & (kCommandKey | kControlKey))) return kResultFalse;
		return sendKey(key, true) ? kResultTrue : kResultFalse;
	}
	tresult PLUGIN_API onWheel(float d) override
	{
		POINT p;
		if (!hwnd || !GetCursorPos(&p)) return kResultFalse;
		ScreenToClient(hwnd, &p);
		return ui.wheel(p.x / zoom(), p.y / zoom(), d > 0 ? 1 : -1) ? kResultTrue : kResultFalse;
	}

	// ---- UiModel
	int get(int id) override { return eng().get(id); }
	void beginEdit(int id) override { plug->beginEdit(id); }
	void edit(int id, int v) override { plug->uiEdit(id, v); }
	void endEdit(int id) override { plug->endEdit(id); }
	int program() override { return eng().program(); }
	void selectProgram(int p) override { plug->uiProgram(p); }
	std::wstring name(int p) override { return eng().name(p); }
	void rename(const std::wstring &s) override { if (eng().rename(eng().program(), s)) changed(); }
	void copy() override { eng().copy(); }
	void paste() override { if (eng().paste()) changed(); }
	bool canPaste() override { return Engine::canPaste(); }
	int scale() override { return eng().scale; }
	bool japanese() override { return japaneseFlag(); }
	void menu(Menu m) override { PostMessageW(hwnd, WM_APP, WPARAM(m), 0); }	// マウス処理の外で窓を開く

private:
	Engine &eng() { return plug->engine(); }
	int zoom() { return rect.getWidth() >= 2 * Ui::W ? 2 : 1; }
	void setRect() { int s = eng().scale; rect = ViewRect(0, 0, Ui::W * s, Ui::H * s); }
	void changed() { plug->refreshAll(); plug->setDirty(true); }
	void destroy() { if (hwnd) { KillTimer(hwnd, 1); HWND h = hwnd; hwnd = nullptr; SetWindowLongPtrW(h, GWLP_USERDATA, 0); DestroyWindow(h); } }
	void refresh() { if (hwnd && ui.update()) InvalidateRect(hwnd, nullptr, FALSE); }
	static int mods() { return GetKeyState(VK_SHIFT) < 0 ? Ui::Shift : 0; }

	// 同じ打鍵が、ホスト経由と窓の両方から届くことがある。経路が違う同じキーが続いたら捨てる
	bool sendKey(int k, bool fromHost)
	{
		DWORD t = GetTickCount();
		if (k == lastKey && fromHost != lastHost && t - lastTime < 40) { lastKey = 0; return true; }
		lastKey = k; lastHost = fromHost; lastTime = t;
		bool used = ui.key(k);
		refresh();
		return used;
	}
	void info(const std::wstring &s, UINT icon = MB_ICONINFORMATION) { MessageBoxW(hwnd, s.c_str(), L"VST2413", MB_OK | icon); }
	std::wstring dialog(bool save, const wchar_t *title, const wchar_t *filter, const wchar_t *ext, const std::wstring &dir, const std::wstring &name = L"")
	{
		wchar_t b[1024] = L"";
		wcsncpy(b, name.c_str(), 200);
		OPENFILENAMEW o = {};
		o.lStructSize = sizeof o;
		o.hwndOwner = hwnd;
		o.lpstrFilter = filter;
		o.lpstrFile = b;
		o.nMaxFile = 1024;
		o.lpstrTitle = title;
		o.lpstrDefExt = ext;
		o.lpstrInitialDir = dir.empty() ? nullptr : dir.c_str();
		o.Flags = OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_EXPLORER | (save ? OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST : OFN_FILEMUSTEXIST);
		return (save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o)) ? b : L"";
	}
	static std::wstring safe(std::wstring s)
	{
		for (wchar_t &c : s) if (c < 32 || wcschr(L"\\/:*?\"<>|", c)) c = L'_';
		while (!s.empty() && (s.back() == L' ' || s.back() == L'.')) s.pop_back();
		return s.empty() ? L"noname" : s;
	}
	void doMenu(Menu m)
	{
		const wchar_t *filter = tr(L"VST3 Preset (*.vstpreset)\0*.vstpreset\0", L"VST3プリセット (*.vstpreset)\0*.vstpreset\0");
		std::wstring p;
		switch (m) {
		case Menu::LoadPreset:
			if ((p = dialog(false, tr(L"Load Preset", L"プリセットの読み込み"), filter, L"vstpreset", presetDir())).empty()) return;
			if (!plug->loadPreset(readFile(p))) { info(tr(L"This file could not be loaded as a VST2413 preset.", L"VST2413のプリセットとして読み込めませんでした。"), MB_ICONWARNING); return; }
			plug->setDirty(true);
			break;
		case Menu::SavePreset:
			if ((p = dialog(true, tr(L"Save Preset", L"プリセットを保存"), filter, L"vstpreset", presetDir(), safe(name(program())))).empty()) return;
			if (!writeFile(p, plug->makePreset())) info(tr(L"The preset could not be saved.", L"保存できませんでした。"), MB_ICONWARNING);
			break;
		case Menu::Scale1: case Menu::Scale2: resize(m == Menu::Scale2 ? 2 : 1); break;
		case Menu::English: case Menu::Japanese: setJapanese(m == Menu::Japanese); break;
		case Menu::About:
			info(std::wstring(L"VST2413 ") + kVersion + tr(L" (VST3)\n\nYM2413 (OPLL) instrument\nOriginal vst2413: keijiro\nemu2413: Mitsutaka Okazaki\nFont: RetroDotGothicN98 (SIL OFL 1.1)",
				L" (VST3)\n\nYM2413 (OPLL) 音源\n原作 vst2413: keijiro\nemu2413: Mitsutaka Okazaki\nフォント: RetroDotGothicN98 (SIL OFL 1.1)"));
			break;
		}
	}
	void resize(int s)
	{
		int old = eng().scale;
		if (s == old || !plugFrame) return;
		eng().scale = s;
		ViewRect r(0, 0, Ui::W * s, Ui::H * s);
		if (plugFrame->resizeView(this, &r) != kResultTrue) { eng().scale = old; info(tr(L"This host did not allow the interface size to change.", L"このホストでは、画面の大きさを変えられませんでした。"), MB_ICONWARNING); return; }
		if (rect.getWidth() != r.getWidth()) onSize(&r);
		plug->setDirty(true);
	}

	void paint()
	{
		PAINTSTRUCT ps;
		HDC dc = BeginPaint(hwnd, &ps);
		ui.update();
		BITMAPINFO bi = {};
		bi.bmiHeader.biSize = sizeof bi.bmiHeader;
		bi.bmiHeader.biWidth = Ui::W;
		bi.bmiHeader.biHeight = -Ui::H;
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		SetStretchBltMode(dc, COLORONCOLOR);
		StretchDIBits(dc, 0, 0, Ui::W * zoom(), Ui::H * zoom(), 0, 0, Ui::W, Ui::H, ui.pixels(), &bi, DIB_RGB_COLORS, SRCCOPY);
		EndPaint(hwnd, &ps);
	}
	LRESULT handle(UINT msg, WPARAM w, LPARAM l)
	{
		int x = GET_X_LPARAM(l) / zoom(), y = GET_Y_LPARAM(l) / zoom();
		switch (msg) {
		case WM_PAINT: paint(); return 0;
		case WM_ERASEBKGND: return 1;
		case WM_TIMER: refresh(); return 0;
		case WM_GETDLGCODE: return ui.wantsKeys() ? DLGC_WANTALLKEYS : DLGC_WANTCHARS | DLGC_WANTARROWS;
		case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN:
			SetFocus(hwnd);
			if (msg != WM_RBUTTONDOWN) SetCapture(hwnd);
			ui.mouseDown(x, y, mods(), msg == WM_RBUTTONDOWN);
			refresh();
			return 0;
		case WM_MOUSEMOVE: ui.mouseMove(x, y, mods()); refresh(); return 0;
		case WM_LBUTTONUP: ReleaseCapture(); return 0;
		case WM_CAPTURECHANGED: ui.mouseUp(); return 0;
		case WM_MOUSEWHEEL: {
			POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
			ScreenToClient(hwnd, &p);
			if (ui.wheel(p.x / zoom(), p.y / zoom(), GET_WHEEL_DELTA_WPARAM(w))) { refresh(); return 0; }
			break;
		}
		case WM_KILLFOCUS: ui.focusLost(); refresh(); return 0;
		case WM_KEYDOWN: {
			int k = w == VK_UP ? Ui::Up : w == VK_DOWN ? Ui::Down : w == VK_DELETE ? Ui::Del : 0;
			if (k && sendKey(k, false)) return 0;
			break;
		}
		case WM_CHAR: if (sendKey(int(w), false)) return 0; break;	// IME で確定した文字もここへ届く
		case WM_APP: doMenu(Menu(w)); refresh(); return 0;
		}
		return DefWindowProcW(hwnd, msg, w, l);
	}
	static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM w, LPARAM l)
	{
		if (msg == WM_NCCREATE) {
			View *v = (View *)((CREATESTRUCTW *)l)->lpCreateParams;
			v->hwnd = h;
			SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)v);
		}
		View *v = (View *)GetWindowLongPtrW(h, GWLP_USERDATA);
		if (!v || !v->hwnd) return DefWindowProcW(h, msg, w, l);
		IPtr<View> hold(v);	// ダイアログを開いている間に閉じられても、解放を待たせる
		return v->handle(msg, w, l);
	}

	Plugin *plug;
	Ui ui;
	HWND hwnd = nullptr;
	int lastKey = 0;
	bool lastHost = false;
	DWORD lastTime = 0;
};

IPlugView *makeView(Plugin *p) { return new View(p); }
}
