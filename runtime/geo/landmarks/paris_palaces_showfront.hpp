// landmarks/paris/palaces/showfront.ts — the show kit, COMPLETE: stroke-alphabet letters (flat, round an ellipse, along a wall), bands and caps round an
// ellipse, lit rectangles, a disc. Line-by-line; `// showfront.ts:N`. Names live in geo::palaces (F = Face, as common.ts). The strokes of a letter
// are quads, tagged EMIT where it is neon. Math.sin/cos/atan2/tan/hypot are the V8 ports (js_trig, js_atrig, js_tan, jsnum).
#pragma once
#include <functional>
#include <map>
#include <optional>
#include <string>
#include "paris_palaces_common.hpp"
#include "../letters3d_hook.hpp"
#include "../js_atrig.hpp"
#include "../js_tan.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace palaces {

// showfront.ts:16 `export { EMIT }` is geo::EMIT (models.hpp)

// showfront.ts:20 Strokes of each capital on a grid 4 wide, 6 tall (a run of x, y pairs; a stroke is a polyline).
inline const std::map<char32_t, std::vector<std::vector<double>>> GLYPH = {
    {'A', {{0, 0, 0, 4.6, 1, 6, 3, 6, 4, 4.6, 4, 0}, {0, 2.4, 4, 2.4}}},
    {'B', {{0, 0, 0, 6, 3, 6, 4, 5.2, 4, 4, 3, 3.2, 0, 3.2}, {3, 3.2, 4, 2.4, 4, 0.8, 3, 0, 0, 0}}},
    {'C', {{4, 4.9, 3, 6, 1, 6, 0, 4.9, 0, 1.1, 1, 0, 3, 0, 4, 1.1}}},
    {'D', {{0, 0, 0, 6, 2.6, 6, 4, 4.6, 4, 1.4, 2.6, 0, 0, 0}}},
    {'E', {{4, 6, 0, 6, 0, 0, 4, 0}, {0, 3.2, 3, 3.2}}},
    {'F', {{4, 6, 0, 6, 0, 0}, {0, 3.2, 3, 3.2}}},
    {'G', {{4, 4.9, 3, 6, 1, 6, 0, 4.9, 0, 1.1, 1, 0, 3, 0, 4, 1.1, 4, 2.8, 2.2, 2.8}}},
    {'H', {{0, 0, 0, 6}, {4, 0, 4, 6}, {0, 3.2, 4, 3.2}}},
    {'I', {{2, 0, 2, 6}}},
    {'J', {{4, 6, 4, 1, 3, 0, 1, 0, 0, 1}}},
    {'K', {{0, 0, 0, 6}, {4, 6, 0, 2.4}, {1.3, 3.6, 4, 0}}},
    {'L', {{0, 6, 0, 0, 4, 0}}},
    {'M', {{0, 0, 0, 6, 2, 2.2, 4, 6, 4, 0}}},
    {'N', {{0, 0, 0, 6, 4, 0, 4, 6}}},
    {'O', {{1, 0, 0, 1.1, 0, 4.9, 1, 6, 3, 6, 4, 4.9, 4, 1.1, 3, 0, 1, 0}}},
    {'P', {{0, 0, 0, 6, 3, 6, 4, 5.1, 4, 3.5, 3, 2.6, 0, 2.6}}},
    {'Q', {{1, 0, 0, 1.1, 0, 4.9, 1, 6, 3, 6, 4, 4.9, 4, 1.1, 3, 0, 1, 0}, {2.4, 1.6, 4, 0}}},
    {'R', {{0, 0, 0, 6, 3, 6, 4, 5.1, 4, 3.5, 3, 2.6, 0, 2.6}, {1.9, 2.6, 4, 0}}},
    {'S', {{4, 4.9, 3, 6, 1, 6, 0, 4.9, 0, 4, 1, 3.1, 3, 2.9, 4, 2, 4, 1.1, 3, 0, 1, 0, 0, 1.1}}},
    {'T', {{0, 6, 4, 6}, {2, 6, 2, 0}}},
    {'U', {{0, 6, 0, 1.1, 1, 0, 3, 0, 4, 1.1, 4, 6}}},
    {'V', {{0, 6, 2, 0, 4, 6}}},
    {'W', {{0, 6, 1, 0, 2, 3.6, 3, 0, 4, 6}}},
    {'X', {{0, 0, 4, 6}, {0, 6, 4, 0}}},
    {'Y', {{0, 6, 2, 3, 4, 6}, {2, 3, 2, 0}}},
    {'Z', {{0, 6, 4, 6, 0, 0, 4, 0}}},
    {'0', {{1, 0, 0, 1.1, 0, 4.9, 1, 6, 3, 6, 4, 4.9, 4, 1.1, 3, 0, 1, 0}}},
    {'1', {{0.8, 4.8, 2.2, 6, 2.2, 0}}},
    {'2', {{0, 4.9, 1, 6, 3, 6, 4, 4.9, 4, 3.8, 0, 0, 4, 0}}},
    {'3', {{0, 4.9, 1, 6, 3, 6, 4, 4.9, 4, 4, 3, 3.2, 1.6, 3.2}, {3, 3.2, 4, 2.4, 4, 1.1, 3, 0, 1, 0, 0, 1.1}}},
    {'4', {{3.2, 0, 3.2, 6, 0, 1.8, 4, 1.8}}},
    {'5', {{4, 6, 0.4, 6, 0, 3.2, 3, 3.4, 4, 2.4, 4, 1.1, 3, 0, 1, 0, 0, 1.1}}},
    {'6', {{4, 4.9, 3, 6, 1, 6, 0, 4.9, 0, 1.1, 1, 0, 3, 0, 4, 1.1, 4, 2.2, 3, 3.2, 1, 3.2, 0, 2.2}}},
    {'7', {{0, 6, 4, 6, 1.4, 0}}},
    {'8', {{1, 3.2, 0, 4, 0, 4.9, 1, 6, 3, 6, 4, 4.9, 4, 4, 3, 3.2, 1, 3.2, 0, 2.3, 0, 1.1, 1, 0, 3, 0, 4, 1.1, 4, 2.3, 3, 3.2}}},
    {'9', {{0, 1.1, 1, 0, 3, 0, 4, 1.1, 4, 4.9, 3, 6, 1, 6, 0, 4.9, 0, 3.8, 1, 2.8, 3, 2.8, 4, 3.8}}},
    {'\'', {{2, 6, 2, 4.4}}},
    {'-', {{0.6, 3, 3.4, 3}}},
    {'.', {{2, 0, 2, 0.5}}},
};

// showfront.ts:64 how a name is set
struct LetterOpts {
  double h;                      // cap height, metres
  Rgb c;
  std::optional<double> wide;    // how wide a cap is against its height (default 0.62: 1 is square, 0.35 is the Moulin Rouge's tall tube letters)
  std::optional<double> th;      // stroke thickness, metres (default h / 8)
  std::optional<double> gap;     // the gap between letters, metres (default a quarter of the letter's width)
  std::optional<double> tag;     // FIXED by default; EMIT for neon
  std::optional<double> d;       // how far proud of the surface (default 0.08)
  bool both = false;             // also from behind, for letters that stand free against the sky
};

// `for (const ch of text)` walks code points: the UTF-8 of a name decoded
inline std::u32string codepoints(const std::string& s) {
  std::u32string out;
  for (size_t i = 0; i < s.size();) {
    const unsigned char c = (unsigned char)s[i];
    const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    char32_t cp = n == 1 ? c : n == 2 ? (c & 0x1f) : n == 3 ? (c & 0x0f) : (c & 0x07);
    for (int k = 1; k < n && i + k < s.size(); k++) cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3f);
    out.push_back(cp);
    i += n;
  }
  return out;
}

// showfront.ts:82
inline double advance(char32_t ch, const LetterOpts& o) {
  const double w = o.h * o.wide.value_or(0.62);
  const double gap = o.gap.value_or(w * 0.25);
  if (ch == U' ') return w * 0.75 + gap;
  if (ch == U'I' || ch == U'\'' || ch == U'.') return w * 0.4 + gap;
  return w + gap;
}

// showfront.ts:91 How long a word comes to on the wall, metres.
inline double lettersWidth(const std::u32string& text, const LetterOpts& o) {
  double n = 0;
  for (char32_t ch : text) n += advance(ch, o);
  return n - o.gap.value_or(o.h * o.wide.value_or(0.62) * 0.25);
}
inline double lettersWidth(const std::string& text, const LetterOpts& o) { return lettersWidth(codepoints(text), o); }

// showfront.ts:101 Letters laid out by `map`: (u along the line, v up from the base, d proud) to a point, and the outward normal at u. The line is centred on u = 0.
inline void lay(MeshBuilder& out, const std::u32string& text, const LetterOpts& o, const std::function<V3(double, double, double)>& map,
                const std::function<V3(double)>& normal) {
  using P = std::array<double, 2>;
  const double w = o.h * o.wide.value_or(0.62);
  const double th = o.th.value_or(o.h / 8);
  const double d = o.d.value_or(0.08);
  const double tag = o.tag.value_or(FIXED);
  if (letters3d::layHook && letters3d::layHook(out, text, {o.h, lettersWidth(text, o), o.wide.value_or(0.62), th, d, tag, o.both, o.c}, map, normal)) return;  // (the game: real typefaces)
  double u = -lettersWidth(text, o) / 2;
  for (char32_t ch : text) {
    const auto g = GLYPH.find(ch);
    if (g != GLYPH.end()) {
      const bool narrow = ch == U'I' || ch == U'\'' || ch == U'.';
      const double off = narrow ? -w * 0.5 + w * 0.2 : 0;
      for (const std::vector<double>& s : g->second) {
        const int m = (int)(s.size() / 2);
        const bool closed = m > 2 && s[0] == s[2 * m - 2] && s[1] == s[2 * m - 1];
        auto pt = [&](int i) -> P { return {u + off + (s[2 * i] / 4) * w, (s[2 * i + 1] / 6) * o.h}; };
        // showfront.ts:117 how far a stroke runs past its end to meet the next one: the mitre, nothing at a free end
        auto mitre = [&](double ax, double ay, double bx, double by, double cx, double cy) -> double {
          const double a0 = jsAtan2(by - ay, bx - ax);
          const double a1 = jsAtan2(cy - by, cx - bx);
          double t = std::fabs(a1 - a0);
          if (t > M_PI) t = 2 * M_PI - t;
          return (th / 2) * jsMin(1.5, jsTan(t / 2));
        };
        for (int i = 0; i + 1 < m; i++) {
          const P A = pt(i), B = pt(i + 1);
          const double ax = A[0], ay = A[1], bx = B[0], by = B[1];
          const double L = jsOr1(jsHypot({bx - ax, by - ay}));
          const double tx = (bx - ax) / L;
          const double ty = (by - ay) / L;
          std::optional<P> before, after;
          if (i > 0) before = pt(i - 1); else if (closed) before = pt(m - 2);
          if (i + 2 < m) after = pt(i + 2); else if (closed) after = pt(1);
          const double e0 = before ? mitre((*before)[0], (*before)[1], ax, ay, bx, by) : 0;
          const double e1 = after ? mitre(ax, ay, bx, by, (*after)[0], (*after)[1]) : 0;
          const double a0 = ax - tx * e0;
          const double a1 = ay - ty * e0;
          const double b0 = bx + tx * e1;
          const double b1 = by + ty * e1;
          const double nx = -ty * th / 2;
          const double ny = tx * th / 2;
          const std::array<P, 4> q = {{{a0 - nx, a1 - ny}, {b0 - nx, b1 - ny}, {b0 + nx, b1 + ny}, {a0 + nx, a1 + ny}}};
          const V3 n = normal((a0 + b0) / 2);
          const std::array<V3, 4> pts = {{map(q[0][0], q[0][1], d), map(q[1][0], q[1][1], d), map(q[2][0], q[2][1], d), map(q[3][0], q[3][1], d)}};
          out.quad(pts, n, UVQ, o.c, tag);
          if (o.both) out.quad(pts, V3{-n[0], -n[1], -n[2]}, UVQ, o.c, tag);
        }
      }
    }
    u += advance(ch, o);
  }
}

// showfront.ts:152 A name on a flat face, centred at t, its feet at y. It reads the right way round from in front of that face.
inline void lettersOn(MeshBuilder& out, F f, double plane, double t, double y, const std::string& text, const LetterOpts& o) {
  auto map = [&](double u, double v, double d) -> V3 {
    switch (f) {
      case Face::mz: return {t + u, y + v, plane - d};
      case Face::pz: return {t - u, y + v, plane + d};
      case Face::mx: return {plane - d, y + v, t - u};
      default: return {plane + d, y + v, t + u};
    }
  };
  const V3 n = f == Face::mz ? V3{0, 0, -1} : f == Face::pz ? V3{0, 0, 1} : f == Face::mx ? V3{-1, 0, 0} : V3{1, 0, 0};
  lay(out, codepoints(text), o, map, [&](double) { return n; });
}

// showfront.ts:169 The point on an ellipse round (cx, cz) at angle `a` from its front: a = 0 is its -z vertex, positive toward +x.
inline std::array<double, 2> onRound(double cx, double cz, double rx, double rz, double a) { return {cx + jsSin(a) * rx, cz - jsCos(a) * rz}; }
// showfront.ts:170
inline V3 roundNormal(double rx, double rz, double a) {
  const double nx = jsSin(a) / rx;
  const double nz = -jsCos(a) / rz;
  const double l = jsOr1(jsHypot({nx, nz}));
  return {nx / l, 0, nz / l};
}

// showfront.ts:178 A name round an ellipse, centred on angle `at`, its feet at y, reading from outside.
inline void lettersRound(MeshBuilder& out, double cx, double cz, double rx, double rz, double at, double y, const std::string& text, const LetterOpts& o) {
  // arc length to angle by a table: the ellipse's speed changes round it
  const int N = 200;
  std::vector<double> table = {0};
  auto A = [&](int i) { return -M_PI + ((double)i / N) * 2 * M_PI; };
  for (int i = 1; i <= N; i++) {
    const auto ab = onRound(0, 0, rx, rz, A(i - 1));
    const auto ce = onRound(0, 0, rx, rz, A(i));
    table.push_back(table[i - 1] + jsHypot({ce[0] - ab[0], ce[1] - ab[1]}));
  }
  const double k0 = jsRound(((at + M_PI) / (2 * M_PI)) * N);
  const double s0 = k0 >= 0 && k0 <= N ? table[(size_t)k0] : NAN;  // table[outside] is undefined in JS: NaN downstream
  auto angle = [&](double u) -> double {
    const double s = s0 + u;
    int i = 1;
    while (i < N && table[i] < s) i++;
    const double f = (s - table[i - 1]) / jsMax(1e-6, table[i] - table[i - 1]);
    return A(i - 1) + (f * 2 * M_PI) / N;
  };
  auto map = [&](double u, double v, double d) -> V3 {
    const double a = angle(u);
    const auto xz = onRound(cx, cz, rx, rz, a);
    const V3 n = roundNormal(rx, rz, a);
    return {xz[0] + n[0] * d, y + v, xz[1] + n[2] * d};
  };
  lay(out, codepoints(text), o, map, [&](double u) { return roundNormal(rx, rz, angle(u)); });
}

// showfront.ts:206 the options of bandRound
struct BandOpts { std::optional<double> segs, tag, flare; };

// showfront.ts:206 A wall on an ellipse from angle a0 to a1, y0 to y1, facing out; `y1` may stand further out than `y0` by `flare`.
inline void bandRound(MeshBuilder& out, double cx, double cz, double rx, double rz, double a0, double a1, double y0, double y1, const Rgb& c, const BandOpts& o = {}) {
  const double segs = o.segs.value_or(10);
  const double flare = o.flare.value_or(0);
  for (double i = 0; i < segs; i++) {
    const double p = a0 + ((a1 - a0) * i) / segs;
    const double q = a0 + ((a1 - a0) * (i + 1)) / segs;
    const auto a = onRound(cx, cz, rx, rz, p);
    const auto b = onRound(cx, cz, rx, rz, q);
    const auto a1p = onRound(cx, cz, rx + flare, rz + flare, p);
    const auto b1p = onRound(cx, cz, rx + flare, rz + flare, q);
    const V3 n = roundNormal(rx, rz, (p + q) / 2);
    out.quad({{{a[0], y0, a[1]}, {b[0], y0, b[1]}, {b1p[0], y1, b1p[1]}, {a1p[0], y1, a1p[1]}}}, n, UVQ, c, o.tag.value_or(FIXED));
  }
}

// showfront.ts:223 The flat top or soffit of an ellipse's slice from a0 to a1: a fan from its centre.
inline void capRound(MeshBuilder& out, double cx, double cz, double rx, double rz, double a0, double a1, double y, const Rgb& c, bool up = true, double segs = 10) {
  for (double i = 0; i < segs; i++) {
    const auto a = onRound(cx, cz, rx, rz, a0 + ((a1 - a0) * i) / segs);
    const auto b = onRound(cx, cz, rx, rz, a0 + ((a1 - a0) * (i + 1)) / segs);
    out.quad({{{cx, y, cz}, {a[0], y, a[1]}, {b[0], y, b[1]}, {cx, y, cz}}}, V3{0, up ? 1.0 : -1.0, 0}, UVQ, c, FIXED);
  }
}

// showfront.ts:232 A flat rectangle on a face, that glows after dark: a lit fascia, a neon line.
inline void litOn(MeshBuilder& out, F f, double plane, double t0, double t1, double y0, double y1, const Rgb& c, double d = 0.08) {
  auto P = [&](double t, double y) -> V3 {
    switch (f) {
      case Face::mz: return {t, y, plane - d};
      case Face::pz: return {t, y, plane + d};
      case Face::mx: return {plane - d, y, t};
      default: return {plane + d, y, t};
    }
  };
  const V3 n = f == Face::mz ? V3{0, 0, -1} : f == Face::pz ? V3{0, 0, 1} : f == Face::mx ? V3{-1, 0, 0} : V3{1, 0, 0};
  out.quad({{P(t0, y0), P(t1, y0), P(t1, y1), P(t0, y1)}}, n, UVQ, c, EMIT);
}

// showfront.ts:246 A round disc on a -z face, at (x, y), `z` its plane.
inline void discFront(MeshBuilder& out, double x, double y, double z, double r, const Rgb& c, double tag = FIXED, double n = 14) {
  for (double i = 0; i < n; i++) {
    const double a = (i / n) * M_PI * 2;
    const double b = ((i + 1) / n) * M_PI * 2;
    out.quad({{{x, y, z}, {x + jsCos(a) * r, y + jsSin(a) * r, z}, {x + jsCos(b) * r, y + jsSin(b) * r, z}, {x, y, z}}}, V3{0, 0, -1}, UVQ, c, tag);
  }
}

// showfront.ts:258 A name along a wall in any direction, a to b, centred `at` metres from a, its feet at y. It reads the right way round from outside a
// wall whose outward normal is (tz, -tx).
inline void lettersAlong(MeshBuilder& out, const P2& a, const P2& b, double at, double y, const std::string& text, const LetterOpts& o) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const V3 n = {tz, 0, -tx};
  lay(out, codepoints(text), o, [&](double u, double v, double d) -> V3 { return {a.x + tx * (at + u) + n[0] * d, y + v, a.z + tz * (at + u) + n[2] * d}; },
      [&](double) { return n; });
}

}  // namespace palaces
}  // namespace geo
