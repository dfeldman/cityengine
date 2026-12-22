#include "text.hpp"
#include <mutex>
#include "datafs.hpp"
#include "engine/gd.hpp"
#include "render.hpp"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
extern const unsigned char kFontSemi[]; extern const unsigned kFontSemiLen; extern const unsigned char kFontBold[]; extern const unsigned kFontBoldLen;   // tools/embed.py
namespace eng {
static const stbtt_fontinfo& font(bool bold) { static stbtt_fontinfo f[2]; static std::once_flag o; std::call_once(o, [] { stbtt_InitFont(&f[0], kFontSemi, 0); stbtt_InitFont(&f[1], kFontBold, 0); }); return f[bold ? 1 : 0]; }
static uint32_t next(const std::string& s, size_t& i) { const unsigned char c = (unsigned char)s[i++]; if (c < 0x80) return c; int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1; uint32_t v = c & (0x3F >> n); while (n-- && i < s.size()) v = v << 6 | ((unsigned char)s[i++] & 0x3F); return v; }
template <class F> static float walk(const std::string& s, float px, bool bold, F f) {
  const stbtt_fontinfo& fo = font(bold); const float k = stbtt_ScaleForMappingEmToPixels(&fo, px); float x = 0; int prev = 0;
  for (size_t i = 0; i < s.size();) { const int g = stbtt_FindGlyphIndex(&fo, (int)next(s, i)); if (prev) x += k * stbtt_GetGlyphKernAdvance(&fo, prev, g); f(fo, k, g, x); int adv, lsb; stbtt_GetGlyphHMetrics(&fo, g, &adv, &lsb); x += k * adv; prev = g; } return x;
}
float textWidth(const std::string& s, float px, bool bold) { return walk(s, px, bold, [](const stbtt_fontinfo&, float, int, float) {}); }
TextBitmap textBitmap(const std::string& s, float px, bool bold) {
  TextBitmap t; const stbtt_fontinfo& fo = font(bold); int as, de, gap; stbtt_GetFontVMetrics(&fo, &as, &de, &gap); const float k = stbtt_ScaleForMappingEmToPixels(&fo, px);
  t.ascent = (int)std::ceil(as * k); t.h = t.ascent + (int)std::ceil(-de * k); t.w = std::max(1, (int)std::ceil(textWidth(s, px, bold)) + 2); t.a.assign((size_t)t.w * t.h, 0);
  walk(s, px, bold, [&](const stbtt_fontinfo& f, float kk, int g, float x) { int x0, y0, x1, y1; const float fx = x - std::floor(x); stbtt_GetGlyphBitmapBoxSubpixel(&f, g, kk, kk, fx, 0, &x0, &y0, &x1, &y1); if (x1 <= x0) return; std::vector<uint8_t> b((size_t)(x1 - x0) * (y1 - y0)); stbtt_MakeGlyphBitmapSubpixel(&f, b.data(), x1 - x0, y1 - y0, x1 - x0, kk, kk, fx, 0, g);
    for (int y = 0; y < y1 - y0; y++) for (int i = 0; i < x1 - x0; i++) { const int X = (int)std::floor(x) + x0 + i, Y = t.ascent + y0 + y; if (X >= 0 && X < t.w && Y >= 0 && Y < t.h) { uint8_t& d = t.a[(size_t)Y * t.w + X]; d = std::max(d, b[(size_t)y * (x1 - x0) + i]); } } });
  return t;
}
}  // namespace eng
namespace godot {
Vector2 Font::get_string_size(const String& t, HorizontalAlignment, float, int px) const { return {eng::textWidth(t.s, (float)px, embolden > 0), (float)px * 1.36f}; }
/** the SubViewport's page: its Labels drawn on the CPU, each once, when the page is next needed */
struct PageTexture : Texture2D {
  SubViewport* vp; Ref<Image> im; size_t drawn = 0; bool stale = true;
  void prepare() override {
    if (!stale || !vp) return; stale = false;
    if (im.is_null()) { im = Image::create(vp->size.x, vp->size.y, false, Image::FORMAT_RGBA8); w = im->w; h = im->h; }
    uint8_t* d = im->data.ptrw(); std::memset(d, 0, (size_t)im->data.size());
    for (Node* k : vp->kids) if (Label* l = dynamic_cast<Label*>(k)) {
      const eng::TextBitmap t = eng::textBitmap(l->text.s, (float)l->fontPx, l->font.is_valid() && l->font->embolden > 0);
      const int x0 = (int)(l->pos.x + (l->ha == HORIZONTAL_ALIGNMENT_CENTER ? (l->size.x - t.w) / 2 : 0)), y0 = (int)(l->pos.y + (l->va == VERTICAL_ALIGNMENT_CENTER ? (l->size.y - t.h) / 2 : 0));
      for (int y = 0; y < t.h; y++) for (int x = 0; x < t.w; x++) { const int X = x0 + x, Y = y0 + y; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; const uint8_t a = t.a[(size_t)y * t.w + x]; if (a) { uint8_t* q = d + ((size_t)Y * w + X) * 4; q[0] = q[1] = q[2] = 255; q[3] = a; } }
    }
    std::lock_guard<std::mutex> g(mu); pending = {im}; dirty = true;
  }
};
SubViewport::SubViewport() { PageTexture* t = new PageTexture(); t->vp = this; page = Ref<Texture2D>(t); }
void SubViewport::set_update_mode(UpdateMode m) { if (m == UPDATE_ONCE) static_cast<PageTexture*>(page.ptr())->stale = true; }
}  // namespace godot
