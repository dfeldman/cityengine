// sign_letters.hpp — the native port's lettering of src/render/signs.ts's cells. The TS draws each text into its atlas cell with the 2D canvas
// (drawShop / drawPlaque / drawWayfinding / drawWord / drawPlate / drawBlade); here the same draws, with the same sizes, fits and line splits,
// emit glyph quads in CELL PIXELS (canvas coordinates, y down) over a glyph page baked once by port/tools/sign-glyphs.mjs (the browser's own
// canvas and font stacks). The caller maps cell pixels onto each text quad of signs.hpp's mesh (signs_port.cpp). Kerning is not kept (advances only).
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>
#include "json.hpp"
#include "signs.hpp"

namespace geo {
namespace letters {

struct Glyph { double a = 0; bool box = false; double x = 0, y = 0, w = 0, h = 0, ox = 0, oy = 0; };
struct Glyphs {
  double base = 48, W = 2048, H = 2048;
  std::array<double, 2> blank{16, 16}, solid{56, 16};
  std::vector<std::unordered_map<uint32_t, Glyph>> styles;
  // the landmark page (glyphs-lm.json, port/tools/sign-glyphs-lm.mjs) only: per style the capital H's height and the alphabetic baseline's drop below the boxes' middle line (px at base), and "face|weight|italic" -> style
  std::vector<double> cap, drop; std::unordered_map<std::string, int> lm;
  bool ok() const { return styles.size() >= 10; }
  static Glyphs fromJson(const Json& j) {
    Glyphs g;
    g.base = j["base"].n; g.W = j["w"].n; g.H = j["h"].n;
    g.blank = {j["blank"].a[0].n, j["blank"].a[1].n}; g.solid = {j["solid"].a[0].n, j["solid"].a[1].n};
    for (const Json& s : j["styles"].a) {
      std::unordered_map<uint32_t, Glyph> m;
      for (const auto& kv : s["glyphs"].o) {
        Glyph q; q.a = kv.second["a"].n;
        if (kv.second.has("w")) { q.box = true; q.x = kv.second["x"].n; q.y = kv.second["y"].n; q.w = kv.second["w"].n; q.h = kv.second["h"].n; q.ox = kv.second["ox"].n; q.oy = kv.second["oy"].n; }
        m[(uint32_t)std::stoul(kv.first)] = q;
      }
      g.styles.push_back(std::move(m));
      g.cap.push_back(s.has("cap") ? s["cap"].n : 0); g.drop.push_back(s.has("drop") ? s["drop"].n : 0);
    }
    if (j.has("lm")) for (const auto& kv : j["lm"].o) g.lm[kv.first] = (int)kv.second.n;
    return g;
  }
  /** a glyph of `style`, else of the plain sans (7), else null */
  const Glyph* get(int style, uint32_t cp) const {
    if (style < 0 || style >= (int)styles.size()) { if (styles.size() < 8) return nullptr; style = 7; }   // (a page with fewer letterings, or none loaded)
    auto it = styles[(size_t)style].find(cp);
    if (it != styles[(size_t)style].end()) return &it->second;
    if (styles.size() < 8) return nullptr;
    it = styles[7].find(cp);
    return it != styles[7].end() ? &it->second : nullptr;
  }
};

/** one quad of lettering: corners bl, br, tr, tl in cell pixels (y down) and their UVs on the glyph page */
struct GQuad { std::array<std::array<double, 2>, 4> p; std::array<std::array<double, 2>, 4> uv; };

// tunables: the style the TS draws each atlas in (signs.ts LETTERING index; 8 = 600 sans, 9 = Georgia 600)
constexpr int SANS700 = 7, SANS600 = 8, SERIF600 = 9;
constexpr int TRACK[8] = {0, 2, 0, 2, 3, 0, 1, 0};   // signs.ts:313 LETTERING[i].track (px)
constexpr bool UPPER[8] = {false, true, false, true, true, false, true, true};  // LETTERING[i].upper

struct Pen {
  const Glyphs& G;
  std::vector<GQuad>& out;
  bool rot = false; double rx = 0, ry = 0;  // ctx.translate(rx, ry); ctx.rotate(PI / 2)
  std::array<double, 2> at(double x, double y) const { return rot ? std::array<double, 2>{rx - y, ry + x} : std::array<double, 2>{x, y}; }
  /** ctx.measureText(t).width with letterSpacing `track` */
  double width(int style, const std::string& t, double px, double track = 0) const {
    const double s = px / G.base;
    double w = 0;
    for (uint32_t cp : signs::codepoints(t)) { const Glyph* g = G.get(style, cp); w += (g ? g->a : G.base * 0.5) * s + track; }
    return w;
  }
  /** ctx.fillText(t, cx, cy) with textAlign center, textBaseline middle */
  void fill(int style, const std::string& t, double cx, double cy, double px, double track = 0) {
    const double s = px / G.base;
    double pen = cx - width(style, t, px, track) / 2;
    for (uint32_t cp : signs::codepoints(t)) {
      const Glyph* g = G.get(style, cp);
      if (g && g->box) {
        const double x0 = pen + g->ox * s, y0 = cy + g->oy * s, x1 = x0 + g->w * s, y1 = y0 + g->h * s;
        const double u0 = g->x / G.W, v0 = g->y / G.H, u1 = (g->x + g->w) / G.W, v1 = (g->y + g->h) / G.H;
        out.push_back({{at(x0, y1), at(x1, y1), at(x1, y0), at(x0, y0)}, {{{u0, v1}, {u1, v1}, {u1, v0}, {u0, v0}}}});
      }
      pen += (g ? g->a : G.base * 0.5) * s + track;
    }
  }
  /** a solid quad (any four corners, bl br tr tl), in the ink */
  void solidQuad(std::array<double, 2> a, std::array<double, 2> b, std::array<double, 2> c, std::array<double, 2> d) {
    const std::array<double, 2> uv{G.solid[0] / G.W, G.solid[1] / G.H};
    out.push_back({{at(a[0], a[1]), at(b[0], b[1]), at(c[0], c[1]), at(d[0], d[1])}, {uv, uv, uv, uv}});
  }
  void rect(double x, double y, double w, double h) { solidQuad({x, y + h}, {x + w, y + h}, {x + w, y}, {x, y}); }
  /** ctx.strokeRect */
  void strokeRect(double x, double y, double w, double h, double lw) {
    const double e = lw / 2;
    rect(x - e, y - e, w + lw, lw); rect(x - e, y + h - e, w + lw, lw);
    rect(x - e, y + e, lw, h - lw); rect(x + w - e, y + e, lw, h - lw);
  }
  /** a closed path's stroke: each side a band `lw` wide */
  void strokePath(const std::vector<std::array<double, 2>>& p, double lw) {
    for (size_t i = 0; i < p.size(); i++) {
      const auto& a = p[i]; const auto& b = p[(i + 1) % p.size()];
      const double dx = b[0] - a[0], dy = b[1] - a[1], l = std::hypot(dx, dy);
      if (l == 0) continue;
      const double nx = -dy / l * lw / 2, ny = dx / l * lw / 2, ex = dx / l * lw / 2, ey = dy / l * lw / 2;
      solidQuad({a[0] - nx - ex, a[1] - ny - ey}, {b[0] - nx + ex, b[1] - ny + ey}, {b[0] + nx + ex, b[1] + ny + ey}, {a[0] + nx - ex, a[1] + ny - ey});
    }
  }
};

inline std::vector<std::string> splitSpace(const std::string& s) {
  std::vector<std::string> w; std::string cur;
  for (char c : s) { if (c == ' ') { w.push_back(cur); cur.clear(); } else cur += c; }
  w.push_back(cur);
  return w;
}
inline std::string joinRange(const std::vector<std::string>& w, size_t a, size_t b) {
  std::string o;
  for (size_t i = a; i < b; i++) { if (i > a) o += ' '; o += w[i]; }
  return o;
}
/** split where the two lines come out most even (by .length) */
inline size_t evenSplit(const std::vector<std::string>& words) {
  size_t best = 1; double bd = INFINITY;
  for (size_t k = 1; k < words.size(); k++) {
    const double d = std::fabs((double)signs::jsLength(joinRange(words, 0, k)) - (double)signs::jsLength(joinRange(words, k, words.size())));
    if (d < bd) { bd = d; best = k; }
  }
  return best;
}

// signs.ts:350 drawShop
inline void drawShop(Pen& P, const std::string& name) {
  const double cx = signs::CELL_W / 2, cy = signs::CELL_H / 2;
  int style = 7; std::string said = name;
  if (name.size() >= 2 && name[0] >= '0' && name[0] <= '9' && name[1] == '|') { style = name[0] - '0'; said = name.substr(2); }
  const std::string text = UPPER[style] ? signs::toUpper(said) : said;
  const double track = TRACK[style];
  auto fit = [&](const std::string& t, double mx) { double px = mx; while (P.width(style, t, px, track) > signs::CELL_W - 16 && px > 10) px--; return px; };
  const double one = fit(text, 40);
  const std::vector<std::string> words = splitSpace(text);
  if (one >= 24 || words.size() < 2) { P.fill(style, text, cx, cy + 1, one, track); return; }
  const size_t best = evenSplit(words);
  const std::string a = joinRange(words, 0, best), b = joinRange(words, best, words.size());
  const double px = std::min(fit(a, 26), fit(b, 26));
  P.fill(style, a, cx, cy - px * 0.55, px, track);
  P.fill(style, b, cx, cy + px * 0.6, px, track);
}

// signs.ts:678 drawPlaque
inline void drawPlaque(Pen& P, const std::string& name) {
  const double W = signs::PLAQUE_W, H = signs::PLAQUE_H;
  P.strokeRect(9, 9, W - 18, H - 18, 5);
  const std::string upper = signs::toUpper(name);
  std::string small, big = upper;
  static const char* KINDS[] = {"RUE", "AVENUE", "BOULEVARD", "PLACE", "QUAI", "IMPASSE", "PASSAGE", "ALLÉE", "COUR", "SQUARE", "VILLA", "CITÉ", "PONT", "PARC", "JARDIN", "PORT"};
  static const char* OF[] = {" DE LA", " DES", " DU", " DE L'", " DE", " D'", ""};
  auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; };
  bool matched = false;
  for (const char* kd : KINDS) {
    const std::string k = kd;
    if (upper.compare(0, k.size(), k) != 0) continue;
    for (const char* of : OF) {
      const std::string o = of;
      size_t p = k.size();
      if (upper.compare(p, o.size(), o) != 0) continue;
      p += o.size();
      if (p >= upper.size() || !ws(upper[p])) continue;
      while (p < upper.size() && ws(upper[p])) p++;
      small = k + o; big = upper.substr(p); matched = true;
      break;
    }
    if (matched) break;
  }
  auto fit = [&](const std::string& t, double mx) { double px = mx; while (P.width(SANS700, t, px) > W - 34 && px > 12) px--; return px; };
  const double cx = W / 2;
  std::vector<std::string> lines{big};
  double size = fit(big, 34);
  const std::vector<std::string> words = splitSpace(big);
  if (size < 24 && words.size() > 1) {
    const size_t best = evenSplit(words);
    lines = {joinRange(words, 0, best), joinRange(words, best, words.size())};
    size = std::min(fit(lines[0], 28), fit(lines[1], 28));
  }
  const double top = !small.empty() ? 50 : H / 2 - (double)(lines.size() - 1) * size * 0.55;
  if (!small.empty()) P.fill(SANS600, small, cx, lines.size() > 1 ? 28 : 38, 18);
  for (size_t k = 0; k < lines.size(); k++)
    P.fill(SANS700, lines[k], cx, (!small.empty() ? (lines.size() > 1 ? 58 : 76) : top) + (double)k * size * 1.1, size);
}

// signs.ts:724 drawWayfinding
inline void drawWayfinding(Pen& P, const std::string& text) {
  const size_t bar = text.find('|');
  const std::string name = text.substr(0, bar), dir = bar == std::string::npos ? "" : text.substr(bar + 1);
  if (dir == "post") return;
  const bool right = dir == "R";
  const double W = signs::WAY_W, H = signs::WAY_H, tip = 70;
  const double l = 8, r = W - 8, t = 10, b = H - 10, m = (t + b) / 2;
  if (right) P.strokePath({{l, t}, {r - tip, t}, {r, m}, {r - tip, b}, {l, b}}, 7);
  else P.strokePath({{r, t}, {l + tip, t}, {l, m}, {l + tip, b}, {r, b}}, 7);
  const std::string upper = signs::toUpper(name);
  double px = 64;
  while (P.width(SANS700, upper, px) > W - tip - 50 && px > 20) px--;
  P.fill(SANS700, upper, right ? (W - tip) / 2 + 4 : tip + (W - tip) / 2 - 4, m + 2, px);
}

// signs.ts:917 drawWord: turned a quarter clockwise, in a frame
inline void drawWord(Pen& P, const std::string& w) {
  const double W = signs::WORD_W, H = signs::WORD_H;
  P.strokeRect(9, 9, W - 18, H - 18, 4);
  P.rot = true; P.rx = W / 2; P.ry = H / 2;
  double size = 64;
  while ((P.width(SANS700, w, size) > H - 40 || size > W - 44) && size > 12) size -= 1;
  P.fill(SANS700, w, 0, 2, size);
  P.rot = false;
}

// signs.ts:1063 drawPlate
inline void drawPlate(Pen& P, const std::string& name) {
  const double W = signs::PLATE_W, H = signs::PLATE_H, cx = W / 2, cy = H / 2;
  double size = 44;
  const std::string text = signs::toUpper(name);
  while (P.width(SERIF600, text, size) > W - 20 && size > 14) size -= 1;
  const std::vector<uint16_t> u = signs::utf16(text);
  if (size < 26 && text.find(' ') != std::string::npos) {
    // text.lastIndexOf(' ', floor(length / 2) + 4)
    long mid = -1;
    for (long i = std::min((long)u.size() - 1, (long)std::floor(u.size() / 2.0) + 4); i >= 0; i--) if (u[(size_t)i] == ' ') { mid = i; break; }
    {
      // (slice by UTF-16 index; lastIndexOf's -1 slices the last unit off the first line and keeps the whole for the second)
      size_t bo = 0; long k = 0; std::string l1, l2;
      if (mid >= 0) {
        for (uint32_t cp : signs::codepoints(text)) { if (k == mid) break; k += cp >= 0x10000 ? 2 : 1; std::string tmp; signs::putUtf8(tmp, cp); bo += tmp.size(); }
        l1 = text.substr(0, bo); l2 = text.substr(bo + 1);
      } else {
        const std::vector<uint32_t> cps = signs::codepoints(text);
        for (size_t i = 0; i + 1 < cps.size(); i++) signs::putUtf8(l1, cps[i]);
        l2 = text;
      }
      size = 40;
      while (std::max(P.width(SERIF600, l1, size), P.width(SERIF600, l2, size)) > W - 16 && size > 12) size -= 1;
      P.fill(SERIF600, l1, cx, cy - size * 0.52, size);
      P.fill(SERIF600, l2, cx, cy + size * 0.52, size);
      return;
    }
  }
  P.fill(SERIF600, text, cx, cy, size);
}

/** `s.replace(/\bword\b/, by)` (the first only) and, `atEnd`, `/\bword$/` */
inline std::string replaceWord(const std::string& s, const std::string& word, const std::string& by, bool atEnd) {
  auto isW = [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; };
  for (size_t i = 0; i + word.size() <= s.size(); i++) {
    if (s.compare(i, word.size(), word) != 0) continue;
    if (i > 0 && isW(s[i - 1])) continue;
    const size_t e = i + word.size();
    if (atEnd ? e != s.size() : (e < s.size() && isW(s[e]))) continue;
    return s.substr(0, i) + by + s.substr(e);
  }
  return s;
}
// signs.ts:1182 drawBlade
inline void drawBlade(Pen& P, const std::string& name) {
  const double W = signs::BLADE_W, H = signs::BLADE_H;
  P.strokeRect(8, 8, W - 16, H - 16, 4);
  std::string t = replaceWord(name, "West", "W", false);
  t = replaceWord(t, "East", "E", false); t = replaceWord(t, "North", "N", false); t = replaceWord(t, "South", "S", false);
  t = replaceWord(t, "Street", "St", true); t = replaceWord(t, "Avenue", "Ave", true); t = replaceWord(t, "Boulevard", "Blvd", true);
  t = replaceWord(t, "Place", "Pl", true); t = replaceWord(t, "Drive", "Dr", true);
  double size = 72;
  while (P.width(SANS600, t, size) > W - 40 && size > 20) size -= 2;
  P.fill(SANS600, t, W / 2, H / 2 + 4, size);
}

/** the lettering of `text` in a cell of atlas kind `d`, in cell pixels */
inline void letter(const Glyphs& G, signs::Draw d, const std::string& text, std::vector<GQuad>& out) {
  Pen P{G, out};
  switch (d) {
    case signs::Draw::Shop: drawShop(P, text); break;
    case signs::Draw::Plaque: drawPlaque(P, text); break;
    case signs::Draw::Blade: drawBlade(P, text); break;
    case signs::Draw::Word: drawWord(P, text); break;
    case signs::Draw::Plate: drawPlate(P, text); break;
    case signs::Draw::Wayfinding: drawWayfinding(P, text); break;
  }
}

}  // namespace letters
}  // namespace geo
