// app/hud.cpp — the speed pill, the job line, the level and the bump banner (hud.gd, src/ui/hud.ts). Each pill is a small picture, redrawn when its words change.
#include <algorithm>
#include <cmath>
#include "app.hpp"
#include "render.hpp"
#include "text.hpp"
using namespace godot;
namespace app {
constexpr float HUD_SCALE = 0.06f, PILL_ALPHA = 0.55f; constexpr int MIN_FONT = 16, OUTLINE = 1, MARGIN = 8;
struct Word { std::string s; float px; bool bold; };
struct Pill { std::string key; int w = 0, h = 0; };
static Pill pills[4]; static double bannerUntil = 0; static int64_t bumpSeq = 0;
static int fontPx(int h) { return std::max(MIN_FONT, (int)(h * HUD_SCALE)); }
/** rows of words on a rounded panel, premultiplied nothing: straight alpha */
static void draw(int slot, const std::vector<std::vector<Word>>& rows, int fs) {
  std::string key = std::to_string(fs); for (auto& r : rows) for (auto& w : r) key += "|" + w.s; Pill& p = pills[slot]; if (p.key == key) return; p.key = key;
  const int padX = (int)(fs * 0.6f), padY = (int)(fs * 0.2f), gap = (int)(fs * 0.3f); std::vector<std::vector<eng::TextBitmap>> bm; int W = 0, H = 0; std::vector<int> rh, rw, ra;
  for (auto& r : rows) { bm.emplace_back(); int w = 0, as = 0, de = 0; for (auto& x : r) { if (x.s.empty()) continue; bm.back().push_back(eng::textBitmap(x.s, x.px, x.bold)); auto& b = bm.back().back(); w += b.w + (w ? gap : 0); as = std::max(as, b.ascent); de = std::max(de, b.h - b.ascent); } rw.push_back(w); rh.push_back(as + de); ra.push_back(as); W = std::max(W, w); H += as + de; }
  p.w = W + padX * 2; p.h = H + padY * 2; std::vector<uint8_t> px((size_t)p.w * p.h * 4); const float R = std::min(fs * 0.5f, p.h * 0.5f);
  for (int y = 0; y < p.h; y++) for (int x = 0; x < p.w; x++) { const float dx = std::max({R - x - 0.5f, x + 0.5f - (p.w - R), 0.f}), dy = std::max({R - y - 0.5f, y + 0.5f - (p.h - R), 0.f}); const float in = std::clamp(R - std::sqrt(dx * dx + dy * dy) + 0.5f, 0.f, 1.f); uint8_t* q = &px[((size_t)y * p.w + x) * 4]; q[0] = 20; q[1] = 23; q[2] = 31; q[3] = (uint8_t)(255 * PILL_ALPHA * in); }
  int y = padY;
  for (size_t r = 0; r < bm.size(); r++) {
    int x = (p.w - rw[r]) / 2;
    for (auto& b : bm[r]) {
      const int y0 = y + ra[r] - b.ascent;
      for (int pass = 0; pass < 2; pass++) for (int j = -OUTLINE; j < b.h + OUTLINE; j++) for (int i = -OUTLINE; i < b.w + OUTLINE; i++) {
        int a = 0; if (pass) { if (i >= 0 && j >= 0 && i < b.w && j < b.h) a = b.a[(size_t)j * b.w + i]; } else for (int v = -OUTLINE; v <= OUTLINE; v++) for (int u = -OUTLINE; u <= OUTLINE; u++) { const int I = i + u, J = j + v; if (I >= 0 && J >= 0 && I < b.w && J < b.h) a = std::max(a, (int)b.a[(size_t)J * b.w + I]); }
        const int X = x + i, Y = y0 + j; if (!a || X < 0 || Y < 0 || X >= p.w || Y >= p.h) continue; uint8_t* q = &px[((size_t)Y * p.w + X) * 4]; const float s = a / 255.f * (pass ? 1.f : 0.8f), da = q[3] / 255.f, oa = s + da * (1 - s); const float c = pass ? 245.f : 0.f;
        for (int k = 0; k < 3; k++) q[k] = (uint8_t)((c * s + q[k] * da * (1 - s)) / std::max(oa, 1e-4f)); q[3] = (uint8_t)(oa * 255);
      }
      x += b.w + gap;
    }
    y += rh[r];
  }
  eng::hudImage(slot, p.w, p.h, px);
}
void hudOff() { for (int i = 0; i < 4; i++) eng::hudPlace(i, 0, 0, false); }
void hudUpdate(const Dictionary& s, double watts, int W, int H) {
  static const bool off = std::getenv("GP_NOHUD") && std::string(std::getenv("GP_NOHUD")) == "1"; if (off) return;
  const int fs = fontPx((int)textH()); const float f = (float)fs; const bool imperial = s.get("region", "").str().s == "sf"; char b[256];
  auto n = [&](const char* k) { return s.get(k, 0).num(); }; auto t = [&](const char* k) { return s.get(k, "").str().s; };
  const double sp = n("speed"), v = sp * (imperial ? 2.23694 : 3.6);
  std::snprintf(b, sizeof b, imperial ? "· %.2f mi" : "· %.2f km", n("dist_m") / (imperial ? 1609.344 : 1000)); const std::string dist = b; std::snprintf(b, sizeof b, "· %d W", (int)std::lround(watts));
  draw(0, {{{sp < 0.3 ? "0" : std::to_string((int)std::lround(v)), f * 1.5f, true}, {imperial ? "mph" : "km/h", f * 0.55f, false}, {dist, f * 0.7f, false}, {watts > 0 ? b : "", f * 0.7f, false}}}, fs); const int* in = args().safe;   // clear of a phone's notch and home bar
  eng::hudPlace(0, (W - pills[0].w) / 2, MARGIN + in[0], true);
  const std::string item = t("job_item"), what = item.empty() ? "Delivery" : item; std::string line;
  switch ((int)n("job_phase")) { case 1: line = "New order: " + what + "  -> " + t("job_to"); break; case 2: line = (t("job_source").empty() ? "Pick up near " : "Pick up at ") + t("job_from") + (item.empty() ? "" : "  (" + item + ")"); break; case 3: line = what + " -> deliver near " + t("job_to"); break; default: break; }
  if (!line.empty()) draw(1, {{{line, f * 0.7f, false}}}, fs); eng::hudPlace(1, (W - pills[1].w) / 2, H - MARGIN - in[2] - pills[1].h, !line.empty());
  std::snprintf(b, sizeof b, "Lv %d  ·  %d delivered", (int)s.get("level", 1).num(), (int)n("deliveries")); draw(2, {{{b, f * 0.55f, false}}}, fs); eng::hudPlace(2, MARGIN + in[1], MARGIN + in[0], true);
  const int64_t seq = (int64_t)n("bump_seq"); if (seq != bumpSeq) { bumpSeq = seq; bannerUntil = now() + s.get("banner_ms", 2600.0).num() / 1000; pills[3].key.clear(); draw(3, {{{t("bump_title"), f * 1.1f, true}}, {{t("bump_sub"), f * 0.55f, false}}}, fs); }
  eng::hudPlace(3, (W - pills[3].w) / 2, (int)(H * 0.33f - pills[3].h * 0.5f), pills[3].w > 0 && now() < bannerUntil);
}
}  // namespace app
