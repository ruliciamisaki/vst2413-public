// Windows editor: shows the pixels RhythmUi draws at 1x or 2x, and passes the mouse to it.
#include "Vst2413RController.h"
#include "Vst2413RIds.h"
#include "RhythmUi.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <cwchar>

extern void* moduleHandle;

namespace Steinberg::Vst {
namespace {
class View final : public EditorView, public RhythmUiModel {
public:
    explicit View (Vst2413RController* owner) : EditorView (owner), owner_ (owner), ui_ (*this) {
        rect = sizeFor (owner_->editorScale ());
    }
    ~View () override { destroy (); }

    tresult PLUGIN_API isPlatformTypeSupported (FIDString type) SMTG_OVERRIDE {
        return FIDStringsEqual (type, kPlatformTypeHWND) ? kResultTrue : kInvalidArgument;
    }

    tresult PLUGIN_API attached (void* parent, FIDString type) SMTG_OVERRIDE {
        if (isPlatformTypeSupported (type) != kResultTrue) return kResultFalse;
        const auto instance = static_cast<HINSTANCE> (moduleHandle);
        wchar_t className[64];
        std::swprintf (className, 64, L"VST2413RView%p", moduleHandle);
        WNDCLASSW windowClass {};
        windowClass.lpfnWndProc = windowProc;
        windowClass.hInstance = instance;
        windowClass.hCursor = LoadCursorW (nullptr, reinterpret_cast<LPCWSTR> (IDC_ARROW));
        windowClass.lpszClassName = className;
        RegisterClassW (&windowClass); // fails harmlessly once the class exists
        hwnd_ = CreateWindowExW (0, className, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0,
                                 rect.getWidth (), rect.getHeight (), static_cast<HWND> (parent),
                                 nullptr, instance, this);
        if (!hwnd_) return kResultFalse;
        SetTimer (hwnd_, 1, 33, nullptr);
        return EditorView::attached (parent, type);
    }

    tresult PLUGIN_API removed () SMTG_OVERRIDE {
        destroy ();
        return EditorView::removed ();
    }

    tresult PLUGIN_API onSize (ViewRect* size) SMTG_OVERRIDE {
        if (hwnd_ && size) MoveWindow (hwnd_, 0, 0, size->getWidth (), size->getHeight (), TRUE);
        return EditorView::onSize (size);
    }

    tresult PLUGIN_API checkSizeConstraint (ViewRect* size) SMTG_OVERRIDE {
        size->right = size->left + rect.getWidth ();
        size->bottom = size->top + rect.getHeight ();
        return kResultTrue;
    }

    bool mono () override { return isOn (Vst2413R::kVoiceMode); }
    void setMono (bool mono) override { setOn (Vst2413R::kVoiceMode, mono); }
    bool threeToms () override { return isOn (Vst2413R::kTomMode); }
    void setThreeToms (bool threeToms) override { setOn (Vst2413R::kTomMode, threeToms); }
    int scale () override { return owner_->editorScale (); }
    void setScale (int scale) override { PostMessageW (hwnd_, WM_APP, scale, 0); }
    void noteOn (int note) override { owner_->sendPad (note, true); }
    void noteOff (int note) override { owner_->sendPad (note, false); }

private:
    bool isOn (ParamID id) { return owner_->getParamNormalized (id) >= 0.5; }
    void setOn (ParamID id, bool on) {
        if (on == isOn (id)) return;
        const ParamValue value = on ? 1. : 0.;
        owner_->beginEdit (id);
        owner_->setParamNormalized (id, value);
        owner_->performEdit (id, value);
        owner_->endEdit (id);
    }

    static ViewRect sizeFor (int scale) {
        return ViewRect (0, 0, RhythmUi::W * scale, RhythmUi::H * scale);
    }
    int zoom () const { return rect.right - rect.left >= 2 * RhythmUi::W ? 2 : 1; }

    void destroy () {
        if (!hwnd_) return;
        ui_.mouseUp ();
        KillTimer (hwnd_, 1);
        const HWND window = hwnd_;
        hwnd_ = nullptr;
        SetWindowLongPtrW (window, GWLP_USERDATA, 0);
        DestroyWindow (window);
    }

    void refresh () {
        if (hwnd_ && ui_.update ()) InvalidateRect (hwnd_, nullptr, FALSE);
    }

    void resize (int scale) {
        const int previous = owner_->editorScale ();
        if (scale == previous || !plugFrame) return;
        owner_->setEditorScale (scale);
        ViewRect size = sizeFor (scale);
        if (plugFrame->resizeView (this, &size) != kResultTrue) {
            owner_->setEditorScale (previous);
            return;
        }
        if (rect.getWidth () != size.getWidth ()) onSize (&size);
        owner_->setDirty (true);
    }

    void paint () {
        PAINTSTRUCT ps;
        const HDC dc = BeginPaint (hwnd_, &ps);
        ui_.update ();
        BITMAPINFO info {};
        info.bmiHeader.biSize = sizeof info.bmiHeader;
        info.bmiHeader.biWidth = RhythmUi::W;
        info.bmiHeader.biHeight = -RhythmUi::H;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        SetStretchBltMode (dc, COLORONCOLOR);
        StretchDIBits (dc, 0, 0, RhythmUi::W * zoom (), RhythmUi::H * zoom (), 0, 0, RhythmUi::W,
                       RhythmUi::H, ui_.pixels (), &info, DIB_RGB_COLORS, SRCCOPY);
        EndPaint (hwnd_, &ps);
    }

    LRESULT handle (UINT message, WPARAM wParam, LPARAM lParam) {
        switch (message) {
            case WM_PAINT: paint (); return 0;
            case WM_ERASEBKGND: return 1;
            case WM_TIMER: refresh (); return 0;
            case WM_LBUTTONDOWN:
                SetCapture (hwnd_);
                ui_.mouseDown (GET_X_LPARAM (lParam) / zoom (), GET_Y_LPARAM (lParam) / zoom ());
                refresh ();
                return 0;
            case WM_LBUTTONUP: ReleaseCapture (); return 0;
            case WM_CAPTURECHANGED: ui_.mouseUp (); refresh (); return 0;
            case WM_APP: resize (static_cast<int> (wParam)); refresh (); return 0;
        }
        return DefWindowProcW (hwnd_, message, wParam, lParam);
    }

    static LRESULT CALLBACK windowProc (HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        if (message == WM_NCCREATE) {
            auto* view = static_cast<View*> (reinterpret_cast<CREATESTRUCTW*> (lParam)->lpCreateParams);
            view->hwnd_ = window;
            SetWindowLongPtrW (window, GWLP_USERDATA, reinterpret_cast<LONG_PTR> (view));
        }
        auto* view = reinterpret_cast<View*> (GetWindowLongPtrW (window, GWLP_USERDATA));
        if (!view || !view->hwnd_) return DefWindowProcW (window, message, wParam, lParam);
        IPtr<View> keepAlive (view); // the host may close the view while it handles a message
        return view->handle (message, wParam, lParam);
    }

    Vst2413RController* owner_;
    RhythmUi ui_;
    HWND hwnd_ {nullptr};
};
}

IPlugView* createVst2413RView (Vst2413RController* controller) { return new View (controller); }
}
