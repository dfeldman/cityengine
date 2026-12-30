#include <algorithm>
#include <cmath>
#include <cstring>
#include "text.hpp"
#include "map_font.hpp"
namespace app::map {
std::string utf8(uint32_t c) {
  std::string s; if (c < 0x80) s += (char)c; else if (c < 0x800) { s += (char)(0xC0 | c >> 6); s += (char)(0x80 | (c & 63)); } else if (c < 0x10000) { s += (char)(0xE0 | c >> 12); s += (char)(0x80 | (c >> 6 & 63)); s += (char)(0x80 | (c & 63)); } else { s += (char)(0xF0 | c >> 18); s += (char)(0x80 | (c >> 12 & 63)); s += (char)(0x80 | (c >> 6 & 63)); s += (char)(0x80 | (c & 63)); }
  return s;
}
uint32_t utf8Next(const std::string& s, size_t& i) { const unsigned char c = (unsigned char)s[i++]; if (c < 0x80) return c; int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1; uint32_t v = c & (0x3F >> n); while (n-- && i < s.size()) v = v << 6 | ((unsigned char)s[i++] & 0x3F); return v; }

void Atlas::init() {
  pix.assign((size_t)ATLAS * ATLAS, 0);
  auto set = [&](int x, int y, float a) { pix[(size_t)y * ATLAS + x] = (uint8_t)std::lround(std::clamp(a, 0.f, 1.f) * 255); };
  for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) set(x, y, 1);
  // a line's cross-section: opaque with a soft texel at each side
  for (int y = 0; y < 4; y++) for (int x = 0; x < LINE_H; x++) set(LINE_X + y, x, x == 0 || x == LINE_H - 1 ? 0.f : x == 1 || x == LINE_H - 2 ? 0.55f : 1.f);
  for (int y = 0; y < 2 * DISC_R + 2; y++) for (int x = 0; x < 2 * DISC_R + 2; x++) set(DISC_X + x, y, DISC_R - std::hypot(x + 0.5f - (DISC_R + 1), y + 0.5f - (DISC_R + 1)) + 0.5f);
  map.clear(); sx = DISC_X + 2 * DISC_R + 4; sy = 0; sh = 2 * DISC_R + 2; dirty = true;
}
const Sprite& Atlas::glyph(uint32_t cp, int px, bool bold, int halo) {
  if (pix.empty()) init();
  const uint64_t k = (uint64_t)cp | (uint64_t)px << 24 | (uint64_t)halo << 40 | (uint64_t)bold << 48;
  auto it = map.find(k); if (it != map.end()) return it->second;
  // a space before the letter keeps a negative left bearing ('j') inside the bitmap
  const std::string c = utf8(cp); const float lead = eng::textWidth(" ", (float)px, bold), both = eng::textWidth(" " + c, (float)px, bold);
  const eng::TextBitmap t = eng::textBitmap(" " + c, (float)px, bold);
  const int x0 = std::max(0, (int)lead - 3), w = t.w - x0 + 2 * halo, h = t.h + 2 * halo;
  if (sx + w + 1 >= ATLAS) { sx = 0; sy += sh + 1; sh = 0; }
  if (sy + h + 1 >= ATLAS) { full = true; static const Sprite none; return none; }   // full (many sizes over a long session)
  Sprite s; s.adv = both - lead; s.x = x0 - lead - halo; s.y = -(float)t.ascent - halo; s.w = (float)w; s.h = (float)h;
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    auto src = [&](int i, int j) -> int { i += x0 - halo; j -= halo; return i >= x0 && j >= 0 && i < t.w && j < t.h ? t.a[(size_t)j * t.w + i] : 0; };
    int a = 0;
    if (!halo) a = src(x, y);
    else for (int dy = -halo; dy <= halo; dy++) for (int dx = -halo; dx <= halo; dx++) { const float f = std::clamp(halo + 0.5f - std::hypot((float)dx, (float)dy), 0.f, 1.f); if (f > 0) a = std::max(a, (int)(src(x + dx, y + dy) * f)); }
    pix[(size_t)(sy + y) * ATLAS + sx + x] = (uint8_t)a;
  }
  s.u0 = (float)sx / ATLAS; s.v0 = (float)sy / ATLAS; s.u1 = (float)(sx + w) / ATLAS; s.v1 = (float)(sy + h) / ATLAS;
  sx += w + 1; sh = std::max(sh, h); dirty = true;
  return map[k] = s;
}
void Atlas::newFrame() { if (full) { init(); full = false; resets++; } }
godot::Texture2D* Atlas::texture() {
  if (pix.empty()) init();
  if (dirty) {
    godot::PackedByteArray d; d.resize((int64_t)pix.size() * 4); uint8_t* p = d.ptrw(); for (size_t i = 0; i < pix.size(); i++) { p[i * 4] = p[i * 4 + 1] = p[i * 4 + 2] = 255; p[i * 4 + 3] = pix[i]; }
    auto im = godot::Image::create_from_data(ATLAS, ATLAS, false, godot::Image::FORMAT_RGBA8, d);
    if (tex.is_null()) tex = godot::ImageTexture::create_from_image(im); else tex->update(im);
    dirty = false;
  }
  return tex.ptr();
}
void Atlas::release() { std::vector<uint8_t>().swap(pix); map.clear(); tex = godot::Ref<godot::ImageTexture>(); }
}
