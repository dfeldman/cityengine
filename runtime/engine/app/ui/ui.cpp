// app/ui/ui.cpp — see ui.hpp
#include "ui.hpp"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_map>
#include "app.hpp"
#include "engine/gd.hpp"
#include "food_index.hpp"
#include "legible.hpp"
#include "render.hpp"
#include "text.hpp"
extern const unsigned char kFoodPng[]; extern const unsigned kFoodPngLen;   // tools/embed.py
namespace app::ui {
constexpr float TAU = 6.2831853f, CAP = CAPITAL / 2, SLOP = 8;   // CAP: half the height of the capitals; how large u() is: legible.hpp
static float scale = 1, own = 1; static std::vector<eng::Vert2D> v; static eng::Clip2D clipNow; static bool byFinger = false;
void size(double k) { own = (float)k; }
static Corner kept = NO_VIDEO; void keepFree(int corner) { kept = (Corner)corner; }
static float solid = PLATE_USUAL; void opacity(double k) { solid = (float)k; } Col panel() { return {PLATE[0], PLATE[1], PLATE[2], (uint8_t)(255 * solid)}; }
void frame() {
  const Args& a = args(); const float s = std::min(a.w, a.h) / std::max(0.5f, a.dpi);
  const char* e = std::getenv("GP_HUD_SIZE"); const float k = e ? (float)std::atof(e) : own;   // (GP_HUD_SIZE, GP_HANDHELD: test aids)
  scale = unit(s, k) * std::max(0.5f, a.dpi);
  extern void atlasFrame(); atlasFrame(); extern void pressFrame(); pressFrame(); v.clear(); clipNow = {};
}
float u() { return scale; }
bool portrait() { return args().h > args().w || screen().w < NARROW * scale; }
Rect whole() { const Args& a = args(); return {(float)a.safe[1], (float)a.safe[0], (float)(a.w - a.safe[1] - a.safe[3]), (float)(a.h - a.safe[0] - a.safe[2])}; }
Rect screen() { const Rect r = whole(); const Span q = beside({r.x, r.y, r.w, r.h}, kept, std::max(0.5f, args().dpi)); return {q.x, q.y, q.w, q.h}; }
float tapSize(float mouse) { return finger() ? std::max(TAP_POINTS * scale, TAP_POINTS * std::max(0.5f, args().dpi)) : mouse * scale; }

// ---- the letters ----
constexpr int N = 1024; struct Glyph { float u0 = 0, v0 = 0, u1 = 0, v1 = 0, x = 0, y = 0, w = 0, h = 0, adv = 0; };
static std::vector<uint8_t> pix; static std::unordered_map<uint64_t, Glyph> glyphs; static godot::Ref<godot::ImageTexture>* sheet = nullptr; static int sx = 0, sy = 0, sh = 0; static bool dirty = false, full = false;
static void atlasInit() { pix.assign((size_t)N * N, 0); for (int y = 0; y < 5; y++) for (int x = 0; x < 5; x++) pix[(size_t)y * N + x] = 255; glyphs.clear(); sx = 8; sy = 0; sh = 6; dirty = true; full = false; }
void atlasFrame() { if (pix.empty() || full) atlasInit(); }   // (a full sheet starts again between two frames)
static uint32_t next(const std::string& s, size_t& i) { const unsigned char c = (unsigned char)s[i++]; if (c < 0x80) return c; int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1; uint32_t r = c & (0x3F >> n); while (n-- && i < s.size()) r = r << 6 | ((unsigned char)s[i++] & 0x3F); return r; }
static const Glyph& glyph(const std::string& one, uint32_t cp, int px, bool bold) {
  const uint64_t k = (uint64_t)cp | (uint64_t)px << 24 | (uint64_t)bold << 40; auto it = glyphs.find(k); if (it != glyphs.end()) return it->second;
  const float lead = eng::textWidth(" ", (float)px, bold), both = eng::textWidth(" " + one, (float)px, bold); const eng::TextBitmap t = eng::textBitmap(" " + one, (float)px, bold);   // (the space keeps a letter that starts left of its pen)
  int x0 = t.w, x1 = 0, y0 = t.h, y1 = 0; for (int y = 0; y < t.h; y++) for (int x = 0; x < t.w; x++) if (t.a[(size_t)y * t.w + x]) { x0 = std::min(x0, x); x1 = std::max(x1, x + 1); y0 = std::min(y0, y); y1 = std::max(y1, y + 1); }
  Glyph g; g.adv = both - lead; const int w = x1 - x0, h = y1 - y0; if (w <= 0) return glyphs[k] = g;
  if (sx + w + 1 >= N) { sx = 0; sy += sh + 1; sh = 0; } if (sy + h + 1 >= N) { full = true; static Glyph none; none = Glyph(); none.adv = g.adv; return none; }
  for (int y = 0; y < h; y++) std::memcpy(&pix[(size_t)(sy + y) * N + sx], &t.a[(size_t)(y0 + y) * t.w + x0], (size_t)w);
  g.x = x0 - lead; g.y = (float)(y0 - t.ascent); g.w = (float)w; g.h = (float)h; g.u0 = (float)sx / N; g.v0 = (float)sy / N; g.u1 = (float)(sx + w) / N; g.v1 = (float)(sy + h) / N; sx += w + 1; sh = std::max(sh, h); dirty = true;
  return glyphs[k] = g;
}
static const Glyph& at(const std::string& s, size_t& i, int px, bool bold) {
  const size_t b = i; const uint32_t c = next(s, i); if (c >= '0' && c <= '9' && !glyphs.count((uint64_t)c | (uint64_t)px << 24 | (uint64_t)bold << 40)) for (char d = '0'; d <= '9'; d++) glyph(std::string(1, d), (uint32_t)d, px, bold);   // all ten at once: a clock must not bring up the sheet ten times
  return glyph(s.substr(b, i - b), c, px, bold);
}
static int whole(float px) { return std::max(6, (int)std::lround(px)); }
float width(const std::string& s, float px, bool bold) { float w = 0; for (size_t i = 0; i < s.size();) w += at(s, i, whole(px), bold).adv; return w; }
static godot::Texture2D* sheetTex() {
  if (!sheet) sheet = new godot::Ref<godot::ImageTexture>();   // (never destroyed: a static Ref let go after the renderer crashes)
  if (dirty) { godot::PackedByteArray d; d.resize((int64_t)N * N * 4); uint8_t* p = d.ptrw(); for (size_t i = 0; i < pix.size(); i++) { p[i * 4] = p[i * 4 + 1] = p[i * 4 + 2] = 255; p[i * 4 + 3] = pix[i]; } auto im = godot::Image::create_from_data(N, N, false, godot::Image::FORMAT_RGBA8, d); if (sheet->is_null()) *sheet = godot::ImageTexture::create_from_image(im); else (*sheet)->update(im); dirty = false; }
  return sheet->ptr();
}
static godot::Texture2D* foodTex() {
  static auto* t = new godot::Ref<godot::ImageTexture>(); if (t->is_null()) { godot::PackedByteArray b; b.resize(kFoodPngLen); std::memcpy(b.ptrw(), kFoodPng, kFoodPngLen); godot::Ref<godot::Image> i; i.instantiate(); i->load_png_from_buffer(b); i->convert(godot::Image::FORMAT_RGBA8); *t = godot::ImageTexture::create_from_image(i); }
  return t->ptr();
}
void flush() { if (!v.empty()) eng::draw2D(v, sheetTex(), clipNow); v.clear(); }
void clip(const Rect* r) { flush(); if (!r) { clipNow = {}; return; } clipNow.x = std::max(0, (int)r->x); clipNow.y = std::max(0, (int)r->y); clipNow.w = std::max(1, (int)r->w); clipNow.h = std::max(1, (int)r->h); }

// ---- shapes: every edge fades over one pixel ----
struct P { float x, y; };
static void put(float x, float y, Col c, float a = 1) { v.push_back({x, y, 0, {c.r, c.g, c.b, (uint8_t)(c.a * a)}, 2.5f / N, 2.5f / N}); }
/** a filled shape round `mid`, its edge given clockwise on the screen */
static void shape(P mid, const P* p, int n, Col c) {
  static std::vector<P> out, in; out.resize((size_t)n); in.resize((size_t)n);
  for (int i = 0; i < n; i++) { const P &a = p[(i + n - 1) % n], &q = p[i], &b = p[(i + 1) % n]; float x = b.y - a.y, y = a.x - b.x; const float l = std::max(1e-4f, std::hypot(x, y)); x *= 0.5f / l; y *= 0.5f / l; out[i] = {q.x + x, q.y + y}; in[i] = {q.x - x, q.y - y}; }
  for (int i = 0; i < n; i++) { const int j = (i + 1) % n; put(mid.x, mid.y, c); put(in[i].x, in[i].y, c); put(in[j].x, in[j].y, c); put(in[i].x, in[i].y, c); put(out[i].x, out[i].y, c, 0); put(out[j].x, out[j].y, c, 0); put(in[i].x, in[i].y, c); put(out[j].x, out[j].y, c, 0); put(in[j].x, in[j].y, c); }
}
constexpr int BEND = 6;   // the pieces of a corner
static int edge(const Rect& r, float R, P* p) { R = std::max(0.f, std::min({R, r.w / 2, r.h / 2})); const float cx[4] = {r.right() - R, r.right() - R, r.x + R, r.x + R}, cy[4] = {r.y + R, r.foot() - R, r.foot() - R, r.y + R}; int n = 0; for (int k = 0; k < 4; k++) for (int i = 0; i <= BEND; i++) { const float a = ((float)k - 1 + (float)i / BEND) * TAU / 4; p[n++] = {cx[k] + std::cos(a) * R, cy[k] + std::sin(a) * R}; } return n; }
void box(const Rect& r, float R, Col c) { P p[4 * (BEND + 1)]; const int n = edge(r, R, p); shape({r.cx(), r.cy()}, p, n, c); }
void ring(const Rect& r, float R, float w, Col c) {
  P a[4 * (BEND + 1)], b[4 * (BEND + 1)]; const int n = edge({r.x - w / 2, r.y - w / 2, r.w + w, r.h + w}, R + w / 2, a); edge({r.x + w / 2, r.y + w / 2, r.w - w, r.h - w}, R - w / 2, b);
  for (int i = 0; i < n; i++) { const int j = (i + 1) % n; put(a[i].x, a[i].y, c); put(a[j].x, a[j].y, c); put(b[j].x, b[j].y, c); put(a[i].x, a[i].y, c); put(b[j].x, b[j].y, c); put(b[i].x, b[i].y, c); }
}
void disc(float x, float y, float r, Col c) { P p[24]; for (int i = 0; i < 24; i++) p[i] = {x + std::cos(i * TAU / 24) * r, y + std::sin(i * TAU / 24) * r}; shape({x, y}, p, 24, c); }
void line(float x0, float y0, float x1, float y1, float w, Col c) {   // round ends
  const float a = std::atan2(y1 - y0, x1 - x0); P p[14]; for (int i = 0; i < 7; i++) { const float t = a - TAU / 4 + TAU / 2 * i / 6; p[i] = {x1 + std::cos(t) * w / 2, y1 + std::sin(t) * w / 2}; p[7 + i] = {x0 - std::cos(t) * w / 2, y0 - std::sin(t) * w / 2}; } shape({(x0 + x1) / 2, (y0 + y1) / 2}, p, 14, c);
}
void rect(float x, float y, float w, float h, float t, Col c) { const float s = std::sin(t), k = std::cos(t); P p[4]; const float X[4] = {-w, w, w, -w}, Y[4] = {-h, -h, h, h}; for (int i = 0; i < 4; i++) p[i] = {x + (X[i] * k - Y[i] * s) / 2, y + (X[i] * s + Y[i] * k) / 2}; shape({x, y}, p, 4, c); }
void icon(Icon i, float cx, float cy, float z, Col c, float turn) {
  const float s = std::sin(turn), k = std::cos(turn), w = z * 0.12f; auto q = [&](float x, float y) { return P{cx + (x * k - y * s) * z, cy + (x * s + y * k) * z}; }; auto ln = [&](float a, float b, float d, float e) { const P p = q(a, b), r = q(d, e); line(p.x, p.y, r.x, r.y, w, c); };
  switch (i) {
    case MENU: for (float y : {-0.28f, 0.f, 0.28f}) ln(-0.36f, y, 0.36f, y); break;
    case MAP: ln(-0.4f, -0.28f, -0.13f, -0.38f); ln(-0.13f, -0.38f, 0.13f, -0.26f); ln(0.13f, -0.26f, 0.4f, -0.36f); ln(0.4f, -0.36f, 0.4f, 0.28f); ln(0.4f, 0.28f, 0.13f, 0.38f); ln(0.13f, 0.38f, -0.13f, 0.26f); ln(-0.13f, 0.26f, -0.4f, 0.36f); ln(-0.4f, 0.36f, -0.4f, -0.28f); ln(-0.13f, -0.38f, -0.13f, 0.26f); ln(0.13f, -0.26f, 0.13f, 0.38f); break;
    case CLOSE: ln(-0.27f, -0.27f, 0.27f, 0.27f); ln(-0.27f, 0.27f, 0.27f, -0.27f); break;
    case UP: { ln(0, 0.42f, 0, -0.1f); const P p[3] = {q(0, -0.48f), q(0.32f, -0.04f), q(-0.32f, -0.04f)}; shape(q(0, -0.18f), p, 3, c); break; }
    case UTURN: { P last = q(-0.24f, 0.38f); auto to = [&](float x, float y) { const P p = q(x, y); line(last.x, last.y, p.x, p.y, w, c); last = p; }; to(-0.24f, -0.12f); for (int n = 0; n <= 8; n++) { const float a = TAU / 2 + TAU / 2 * n / 8; to(std::cos(a) * 0.24f, -0.12f + std::sin(a) * 0.24f); } to(0.24f, 0.12f); const P p[3] = {q(0.24f, 0.42f), q(0, 0.06f), q(0.48f, 0.06f)}; shape(q(0.24f, 0.18f), p, 3, c); break; }
    case STAR: { P p[10]; for (int n = 0; n < 10; n++) { const float a = -TAU / 4 + n * TAU / 10, r = n & 1 ? 0.21f : 0.5f; p[n] = q(std::cos(a) * r, std::sin(a) * r); } shape({cx, cy}, p, 10, c); break; }
    case BOLT: { const P a[3] = {q(0.14f, -0.5f), q(0.06f, 0.08f), q(-0.3f, 0.08f)}, b[3] = {q(-0.14f, 0.5f), q(-0.06f, -0.08f), q(0.3f, -0.08f)}; shape(q(-0.03f, -0.1f), a, 3, c); shape(q(0.03f, 0.1f), b, 3, c); break; }
    case CLOCK: { P last = q(0.4f, 0); for (int n = 1; n <= 20; n++) { const P p = q(0.4f * std::cos(n * TAU / 20), 0.4f * std::sin(n * TAU / 20)); line(last.x, last.y, p.x, p.y, w * 0.9f, c); last = p; } ln(0, 0, 0, -0.22f); ln(0, 0, 0.16f, 0.08f); break; }
    case CHECK: ln(-0.32f, 0.02f, -0.08f, 0.26f); ln(-0.08f, 0.26f, 0.34f, -0.24f); break;
    case NEXT: ln(-0.12f, -0.28f, 0.14f, 0); ln(0.14f, 0, -0.12f, 0.28f); break;
    case BACK: ln(0.12f, -0.28f, -0.14f, 0); ln(-0.14f, 0, 0.12f, 0.28f); break;
    case PLUS: ln(0, -0.3f, 0, 0.3f); [[fallthrough]];
    case MINUS: ln(-0.3f, 0, 0.3f, 0); break;
    case ROAD: ln(-0.3f, 0.4f, -0.12f, -0.4f); ln(0.3f, 0.4f, 0.12f, -0.4f); ln(0, 0.34f, 0, 0.16f); ln(0, -0.04f, 0, -0.18f); break;
  }
}
float text(float x, float yMid, const std::string& given, float size, bool bold, Col c, int align, float most) {
  const int px = whole(size); float w = width(given, size, bold); std::string s = given; if (most > 0 && w > most) { const float dots = width("\u2026", size, bold); float at_ = 0; size_t i = 0, cut = 0; while (i < given.size()) { const float a = at(given, i, px, bold).adv; if (at_ + a + dots > most) break; at_ += a; cut = i; } while (cut && given[cut - 1] == ' ') cut--; s = given.substr(0, cut) + "\u2026"; w = width(s, size, bold); }
  float pen = std::round(align < 0 ? x : align ? x - w : x - w / 2); const float base = std::round(yMid + CAP * px);
  for (size_t i = 0; i < s.size();) { const Glyph g = at(s, i, px, bold); if (g.w > 0) { const float X = std::round(pen + g.x), Y = base + g.y; auto q = [&](float a, float b, float U, float V) { v.push_back({a, b, 0, {c.r, c.g, c.b, c.a}, U, V}); }; q(X, Y, g.u0, g.v0); q(X + g.w, Y, g.u1, g.v0); q(X + g.w, Y + g.h, g.u1, g.v1); q(X, Y, g.u0, g.v0); q(X + g.w, Y + g.h, g.u1, g.v1); q(X, Y + g.h, g.u0, g.v1); } pen += g.adv; }
  return w;
}
std::vector<std::string> wrap(const std::string& s, float px, bool bold, float w, size_t lines) {
  std::vector<std::string> o; std::string now; for (size_t i = 0; i <= s.size();) { size_t e = s.find(' ', i); if (e == std::string::npos) e = s.size(); const std::string word = s.substr(i, e - i), all = now.empty() ? word : now + " " + word; if (!now.empty() && width(all, px, bold) > w && o.size() + 1 < lines) { o.push_back(now); now = word; } else now = all; i = e + 1; } if (!now.empty()) o.push_back(now); return o;
}
void food(const std::string& emoji, const Rect& r) {
  std::string e = emoji; for (size_t i; (i = e.find("\xEF\xB8\x8F")) != std::string::npos;) e.erase(i, 3); int n = 0; for (int i = 0; i < FOOD_N; i++) if (e == FOOD[i]) { n = i; break; }
  flush(); const float a = (float)(n % FOOD_COLS) / FOOD_COLS, b = (float)(n / FOOD_COLS) / FOOD_ROWS, c = a + 1.f / FOOD_COLS, d = b + 1.f / FOOD_ROWS; const uint8_t W = 255; const eng::Vert2D p{r.x, r.y, 0, {W, W, W, W}, a, b}, q{r.right(), r.y, 0, {W, W, W, W}, c, b}, s{r.right(), r.foot(), 0, {W, W, W, W}, c, d}, t{r.x, r.foot(), 0, {W, W, W, W}, a, d}; eng::draw2D({p, q, s, p, s, t}, foodTex(), clipNow);
}

// ---- pressing ----
struct Hit { Rect r; std::function<void()> f, over; float* slide = nullptr; Rect view; };
static std::vector<Hit> hits; static struct { Rect view; float* at = nullptr; float most = 0; } area; static struct { bool on = false, moved = false; float x = 0, y = 0, x0 = 0, y0 = 0; Rect r; } down;
void pressFrame() { hits.clear(); area.at = nullptr; }
void modal() { hits.clear(); area.at = nullptr; const Args& a = args(); hits.push_back({{0, 0, (float)a.w, (float)a.h}, nullptr, nullptr, nullptr, {}}); }
void hit(const Rect& r, std::function<void()> f, std::function<void()> over) { Hit h{r, std::move(f), std::move(over), nullptr, {}}; if (area.at) { h.slide = area.at; h.view = area.view; } hits.push_back(std::move(h)); }
void scroll(const Rect& view, float* at_, float most) { if (at_) { area = {view, at_, std::max(0.f, most)}; *at_ = std::clamp(*at_, 0.f, area.most); } else area.at = nullptr; }
static Hit* under(float x, float y) { for (size_t i = hits.size(); i-- > 0;) if (hits[i].r.in(x, y) && (!hits[i].slide || hits[i].view.in(x, y))) return &hits[i]; return nullptr; }
static struct { Rect view; float* at = nullptr; float most = 0; } dragging;
bool pointer(int kind, float x, float y, float a) {
  Hit* h = under(x, y);
  switch (kind) {
    case 0: if (!h) return false; down.on = true; down.moved = false; down.x = down.x0 = x; down.y = down.y0 = y; down.r = h->r; dragging.at = nullptr; if (h->slide) { dragging = {h->view, h->slide, 1e9f}; } return true;
    case 2: if (!down.on) { if (h && h->over && !byFinger) h->over(); return h != nullptr; } if (std::hypot(x - down.x0, y - down.y0) > SLOP * scale) down.moved = true; if (dragging.at && down.moved) *dragging.at = std::max(0.f, *dragging.at - (y - down.y)); down.x = x; down.y = y; return true;
    case 1: { if (!down.on) return false; down.on = false; if (down.moved && (dragging.at || !down.r.in(x, y))) return true; if (h && h->f && h->r.in(down.x0, down.y0)) { const auto f = h->f; f(); } return true; }
    case 3: if (!h) return false; if (h->slide) *h->slide = std::max(0.f, *h->slide - a * 24 * scale); return true;
    default: { const bool was = down.on; down.on = false; return was; }
  }
}
bool pressedOn(const Rect& r) { return down.on && r.in(down.x0, down.y0) && r.in(down.x, down.y); }
/** a phone or tablet: no keyboard, so no key letters from the first moment on, and it stays so */
bool handheld() {
#ifdef ENGINE_IOS
  return true;
#elif defined(__EMSCRIPTEN__)
  static const bool on = MAIN_THREAD_EM_ASM_INT({ return typeof matchMedia == 'function' && matchMedia('(pointer: coarse)').matches && !matchMedia('(any-pointer: fine)').matches ? 1 : 0; }) != 0; return on;
#else
  static const bool on = std::getenv("GP_HANDHELD") != nullptr; return on;
#endif
}
bool finger() { return byFinger || handheld(); } void finger(bool on) { byFinger = on; }
void button(const Rect& r, const std::string& label, const std::string& key, Style s, std::function<void()> press) {
  const float U = u(), px = std::min(14.5f * U, r.h * 0.42f); const bool held = pressedOn(r); if (s == QUIET) { box(r, r.h / 2, {255, 255, 255, (uint8_t)(held ? 50 : 14)}); ring(r, r.h / 2, 1.5f * U, {255, 255, 255, 120}); } else box(r, r.h / 2, s == GO ? (held ? Col{225, 160, 20, 255} : AMBER) : Col{(uint8_t)(held ? 84 : 44), (uint8_t)(held ? 94 : 52), (uint8_t)(held ? 112 : 64), 235});
  const Col c = s == GO ? DARK : INK; const float kw = key.empty() || finger() ? 0 : width(key, px * 0.78f, true) + 7 * U, lw = std::min(width(label, px, true), r.w - kw - 12 * U), x = r.cx() - (lw + kw) / 2; text(x, r.cy(), label, px, true, c, -1, lw + 1); if (kw > 0) text(x + lw + 7 * U, r.cy(), key, px * 0.78f, true, c.with(0.6f)); hit(r, std::move(press));
}
void round(float cx, float cy, float r, Icon i, std::function<void()> press) { const float t = std::max(r, tapSize(0) / 2); const Rect q{cx - r, cy - r, r * 2, r * 2}, on{cx - t, cy - t, t * 2, t * 2}; box(q, r, pressedOn(on) ? Col{70, 80, 98, 235} : panel()); icon(i, cx, cy, r * 0.95f, INK); hit(on, std::move(press)); }
}  // namespace app::ui
