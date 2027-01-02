// Draws the VST2413R editor into a pixel buffer and handles its mouse input.
// The look follows VST2413. Nothing here depends on the OS or on VST3.
#pragma once
#include <cstdint>
#include <vector>

struct RhythmUiModel {
    virtual ~RhythmUiModel() {}
    virtual bool mono() = 0;
    virtual void setMono(bool mono) = 0;
    virtual bool threeToms() = 0;
    virtual void setThreeToms(bool threeToms) = 0;
    virtual int scale() = 0;
    virtual void setScale(int scale) = 0;
    virtual void noteOn(int note) = 0;
    virtual void noteOff(int note) = 0;
};

class RhythmUi {
public:
    enum { W = 560, H = 280 };

    explicit RhythmUi(RhythmUiModel& model);

    void mouseDown(int x, int y);
    void mouseUp();
    bool update(); // returns true when the pixels have changed
    const uint32_t* pixels() const { return px_.data(); }

private:
    void draw();
    void rect(int x, int y, int w, int h, uint32_t color);
    void frame(int x, int y, int w, int h, uint32_t fill, uint32_t line);
    void text(int x, int y, const char* s, uint32_t color, int size = 1);
    void choice(int x, int y, bool on, const char* label);
    void center(int x, int y, int w, const char* s, uint32_t color);

    RhythmUiModel& model_;
    std::vector<uint32_t> px_;
    int pressed_; // note of the pad being held, or -1
    bool dirty_;
    bool drawnMono_;
    bool drawnThreeToms_;
    int drawnScale_;
};
