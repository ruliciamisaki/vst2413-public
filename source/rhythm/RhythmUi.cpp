#include "RhythmUi.h"
#include "RhythmFont.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {
    const uint32_t kBack = 0x000040, kWhite = 0xffffff, kCyan = 0x00ffff, kGreen = 0x00ff00,
        kYellow = 0xffff00, kBlack = 0, kLine = 0x00aaaa, kButton = 0x3c3c82, kDim = 0x8080a0,
        kSelected = 0x2050c0;

    struct Pad {
        int x, w;
        const char* name;
        const char* notes; // null when each note has its own key
        int note;          // played by a click
    };

    const int kPadY = 111, kPadH = 74, kKeyH = 27;

    const Pad kPads[] = {
        { 36, 92, "KICK", "36", 36 },
        { 134, 92, "SNARE", "38", 38 },
        { 232, 92, "HAT", "42 / 44", 42 },
        { 330, 92, "TOM", 0, 47 },
        { 428, 96, "CYMBAL", "49 / 51", 49 },
    };

    // The toms differ in pitch, so each has a key on the TOM pad, the higher ones above.
    struct TomKey { int x, y, w, note; };
    const TomKey kTomKeys[] = {
        { 330, 132, 46, 48 }, { 375, 132, 47, 50 },
        { 330, 158, 31, 43 }, { 360, 158, 32, 45 }, { 391, 158, 31, 47 }
    };

    const int kModeX = 432, kTomModeX = 112, kModeY = 204, kScaleX = 486, kScaleY = 36;

    bool in(int x, int y, int rx, int ry, int rw, int rh) {
        return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
    }

    int padNoteAt(int x, int y) {
        for (const TomKey& k : kTomKeys)
            if (in(x, y, k.x, k.y, k.w, kKeyH)) return k.note;
        for (const Pad& p : kPads)
            if (in(x, y, p.x, kPadY, p.w, kPadH)) return p.note;
        return -1;
    }
}

RhythmUi::RhythmUi(RhythmUiModel& model)
:   model_(model),
    px_(W * H),
    pressed_(-1),
    dirty_(true),
    drawnMono_(false),
    drawnThreeToms_(false),
    drawnScale_(1)
{
}

void RhythmUi::mouseDown(int x, int y) {
    mouseUp();
    const int note = padNoteAt(x, y);
    if (note >= 0) {
        pressed_ = note;
        dirty_ = true;
        model_.noteOn(note);
        return;
    }
    for (int i = 0; i < 2; i++) {
        if (in(x, y, kModeX, kModeY + i * 20, 64, 18)) model_.setMono(i == 1);
        if (in(x, y, kTomModeX, kModeY + i * 20, 64, 18)) model_.setThreeToms(i == 1);
        if (in(x, y, kScaleX + i * 24, kScaleY, 20, 18)) model_.setScale(i + 1);
    }
}

void RhythmUi::mouseUp() {
    if (pressed_ < 0) return;
    const int note = pressed_;
    pressed_ = -1;
    dirty_ = true;
    model_.noteOff(note);
}

bool RhythmUi::update() {
    const bool mono = model_.mono();
    const bool threeToms = model_.threeToms();
    const int scale = model_.scale();
    if (!dirty_ && mono == drawnMono_ && threeToms == drawnThreeToms_ && scale == drawnScale_) return false;
    dirty_ = false;
    drawnMono_ = mono;
    drawnThreeToms_ = threeToms;
    drawnScale_ = scale;
    draw();
    return true;
}

void RhythmUi::rect(int x, int y, int w, int h, uint32_t color) {
    const int x1 = std::min<int>(x + w, W), y1 = std::min<int>(y + h, H);
    for (int j = std::max(y, 0); j < y1; j++)
        for (int i = std::max(x, 0); i < x1; i++) px_[j * W + i] = color;
}

void RhythmUi::frame(int x, int y, int w, int h, uint32_t fill, uint32_t line) {
    rect(x, y, w, h, line);
    rect(x + 1, y + 1, w - 2, h - 2, fill);
}

void RhythmUi::text(int x, int y, const char* s, uint32_t color, int size) {
    for (; *s; s++) {
        const Glyph& g = kGlyphs[*s >= 0x20 && *s < 0x7f ? *s - 0x20 : '?' - 0x20];
        for (int j = 0; j < 16; j++)
            for (int i = 0; i < g.w; i++)
                if (g.row[j] >> (15 - i) & 1) rect(x + i * size, y + j * size, size, size, color);
        x += g.w * size;
    }
}

void RhythmUi::center(int x, int y, int w, const char* s, uint32_t color) {
    text(x + (w - static_cast<int>(std::strlen(s)) * 8) / 2, y, s, color);
}

void RhythmUi::choice(int x, int y, bool on, const char* label) {
    frame(x, y + 3, 11, 11, on ? kGreen : kBlack, kWhite);
    text(x + 16, y, label, kWhite);
}

void RhythmUi::draw() {
    rect(0, 0, W, H, kBack);

    frame(18, 14, 524, 42, kBlack, kCyan);
    text(32, 19, "VST2413", kCyan, 2);
    text(398, 18, "OPLL / YM2413  R", kWhite);
    text(kScaleX, kScaleY, "1x", drawnScale_ == 1 ? kYellow : kDim);
    text(kScaleX + 24, kScaleY, "2x", drawnScale_ == 2 ? kYellow : kDim);

    frame(18, 68, 524, 192, kBack, kLine);
    text(36, 82, "GM DRUM NOTE MAP", kYellow);
    text(228, 82, "Click a pad, or play these MIDI notes", kDim);

    for (const Pad& p : kPads) {
        const bool down = p.notes && pressed_ == p.note;
        frame(p.x, kPadY, p.w, kPadH, down ? kSelected : kButton, down ? kCyan : kWhite);
        center(p.x, p.notes ? kPadY + 20 : kPadY + 3, p.w, p.name, kCyan);
        if (p.notes) center(p.x, kPadY + 38, p.w, p.notes, kWhite);
    }
    for (const TomKey& k : kTomKeys) {
        const bool down = pressed_ == k.note;
        char note[8];
        std::snprintf(note, sizeof note, "%d", k.note);
        frame(k.x, k.y, k.w, kKeyH, down ? kSelected : kButton, kWhite);
        center(k.x, k.y + 6, k.w, note, kWhite);
    }

    text(36, 214, "TOM MODE", kCyan);
    text(340, 214, "VOICE MODE", kCyan);
    for (int i = 0; i < 2; i++) {
        choice(kTomModeX, kModeY + i * 20, drawnThreeToms_ == (i == 1), i ? "3 TOMS" : "5 TOMS");
        choice(kModeX, kModeY + i * 20, drawnMono_ == (i == 1), i ? "MONO" : "POLY");
    }
}
