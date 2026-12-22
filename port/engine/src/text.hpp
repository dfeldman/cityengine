#pragma once
// engine/text.hpp — Open Sans through stb_truetype: string widths and coverage bitmaps (the HUD's and the cars' lettering)
#include <cstdint>
#include <string>
#include <vector>
namespace eng {
struct TextBitmap { int w = 0, h = 0, ascent = 0; std::vector<uint8_t> a; };
float textWidth(const std::string& utf8, float px, bool bold);
TextBitmap textBitmap(const std::string& utf8, float px, bool bold);   // one line; the box is width x (ascent + descent)
}
