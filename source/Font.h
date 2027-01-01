#pragma once
#include <cstdint>
struct Glyph { uint16_t cp; uint8_t w; uint16_t row[16]; };
extern const Glyph kGlyphs[];
extern const int kNumGlyphs;
