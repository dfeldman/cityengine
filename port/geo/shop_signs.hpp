// shop_signs.hpp — the signs of the decided fronts (shopfront.hpp worked out shape, place and colours of each, always inside its own fascia): board, bevelled frame,
// screws, lamps, blade signs and the lettering, as one mesh for the "shopSign:" look. The words are fitted: whole on one line, on two, shortened at a word; a name that
// would still be too small to read gives no sign. Vertex colour: the quad's own colour; alpha: -(1 + mode * 2^18 + an 18 bit colour); uv2 fraction: the sign's number.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "shop_wish.hpp"
#include "sign_letters.hpp"

namespace geo {
namespace shop_signs {

TUNE(double, EM_MIN, 0.17);     // m: smaller letters are no use from the street
TUNE(double, EM_MAX, 0.46);
TUNE(double, EM_OF, 0.68);      // of the board's height
TUNE(double, LIFT, 0.007);
enum Mode { PAINT = 0, LETTER = 1, LIT_LETTER = 2, SPOT_FACE = 3, BOX_FACE = 4, TUBE = 5, HALO_FACE = 6, LAMP = 7 };
inline double code(Mode m, const V3& c = V3{0, 0, 0}) {
  const auto q = [](double v) { return std::floor(std::min(1.0, std::max(0.0, v)) * 63 + 0.5); };
  return -(1 + (double)m * 262144 + q(c[0]) * 4096 + q(c[1]) * 64 + q(c[2]));
}

struct Text { std::vector<std::string> lines; double em = 0, track = 0, width = 0; };
/** the name in at most two lines of a w x h m field; empty: it cannot be read there */
inline Text fit(const letters::Glyphs& G, int style, std::string name, double w, double h) {
  std::vector<letters::GQuad> none; letters::Pen P{G, none}; Text t;
  if (style < 8 && letters::UPPER[style]) name = signs::toUpper(name);
  const auto widthOf = [&](const std::string& s, double em) { return P.width(style, s, em, letters::TRACK[style] * em / 40); };
  for (const char* cut : {"", " (", " - ", " – ", " / ", ", "}) {   // whole; then without what is only added
    if (*cut) { const size_t p = name.find(cut); if (p == std::string::npos || p < 4) continue; name.resize(p); }
    const double one = std::min({(double)EM_MAX, h * EM_OF, w / std::max(1e-6, widthOf(name, 1))});
    const std::vector<std::string> words = letters::splitSpace(name);
    if (one >= std::max((double)EM_MIN, h * 0.38) || words.size() < 2) { if (one >= EM_MIN) { t.lines = {name}; t.em = one; break; } continue; }
    const size_t k = letters::evenSplit(words); const std::string a = letters::joinRange(words, 0, k), b = letters::joinRange(words, k, words.size());
    const double two = std::min({h * 0.42, w / std::max(widthOf(a, 1), widthOf(b, 1))});
    if (std::max(one, two) < EM_MIN) continue;
    if (two > one * 1.08) { t.lines = {a, b}; t.em = two; } else { t.lines = {name}; t.em = one; }
    break;
  }
  if (t.lines.empty()) {   // the first words that fit
    const std::vector<std::string> words = letters::splitSpace(name); std::string s;
    for (size_t k = words.size() - 1; k >= 1; k--) {
      std::string last = signs::toUpper(words[k - 1]); if (last == "DE" || last == "DU" || last == "LA" || last == "LE" || last == "LES" || last == "DES" || last == "&" || last == "ET" || last == "AND" || last == "THE" || last == "OF" || last == "AU" || last == "AUX") continue;
      s = letters::joinRange(words, 0, k); if (signs::jsLength(s) < 4) break;
      const double em = std::min({(double)EM_MAX, h * EM_OF, w / widthOf(s, 1)}); if (em >= EM_MIN) { t.lines = {s}; t.em = em; break; }
    }
  }
  t.track = letters::TRACK[style < 8 ? style : 7] * t.em / 40;
  for (const std::string& s : t.lines) t.width = std::max(t.width, widthOf(s, t.em));
  return t;
}

struct Place { double ax = 0, az = 0, ux = 0, uz = 0, nx = 0, nz = 0, base = 0; };   // the wall: its start, along, outward; y 0
struct Rect { double t0, t1, y0, y1; };
/** the sign of span s with this name; returns whether there is one, and in `at` the rectangle it takes of the wall */
inline bool build(MeshBuilder& out, const letters::Glyphs& G, const Place& W, const shop_wish::Span& s, const std::string& name, bool paris, Rect& at) {
  using S = shop_wish::Sign; const S& g = s.sign; if (g.shape == S::None || name.empty()) return false;
  const bool alone = g.shape == S::Painted || g.shape == S::Raised, oval = g.shape == S::Oval, neon = g.shape == S::Neon, lit = g.glow;
  double hw = g.hw, hh = g.hh; const double inX = oval ? 0.72 : alone ? 0.94 : 0.88, inY = oval ? 0.8 : g.shape == S::Arch ? 0.8 : 0.88;
  const Text T = fit(G, g.face, name, 2 * hw * inX, 2 * hh * inY); if (T.lines.empty()) return false;
  if (!alone) hw = std::min(hw, std::max(hh * (oval ? 1.7 : 1.3), T.width / 2 / inX + 0.06)); else hw = std::min(hw, T.width / 2 + 0.05);
  at = {g.t - hw, g.t + hw, g.y - hh, g.y + hh};
  const size_t v0 = out.vertexCount();
  const auto P = [&](double x, double y, double d) -> V3 { const double t = g.t + x, o = s.out + d; return {W.ax + W.ux * t + W.nx * o, W.base + g.y + y, W.az + W.uz * t + W.nz * o}; };
  const V3 nf{W.nx, 0, W.nz}, black{0.02, 0.02, 0.02}; const std::array<V2, 4> UV0{};
  const auto box = [&](double x0, double x1, double y0, double y1, double d0, double d1, const V3& c, double k) {
    out.quad({P(x0, y0, d1), P(x1, y0, d1), P(x1, y1, d1), P(x0, y1, d1)}, nf, {V2{-1, -1}, V2{1, -1}, V2{1, 1}, V2{-1, 1}}, c, k);
    out.quad({P(x0, y1, d1), P(x1, y1, d1), P(x1, y1, d0), P(x0, y1, d0)}, {0, 1, 0}, UV0, c, k); out.quad({P(x0, y0, d0), P(x1, y0, d0), P(x1, y0, d1), P(x0, y0, d1)}, {0, -1, 0}, UV0, c, k);
    out.quad({P(x0, y0, d0), P(x0, y0, d1), P(x0, y1, d1), P(x0, y1, d0)}, {-W.ux, 0, -W.uz}, UV0, c, k); out.quad({P(x1, y0, d1), P(x1, y0, d0), P(x1, y1, d0), P(x1, y1, d1)}, {W.ux, 0, W.uz}, UV0, c, k);
  };
  const Mode face = neon ? HALO_FACE : g.shape == S::Lit ? BOX_FACE : lit ? SPOT_FACE : PAINT; double front = 0.004;
  if (!alone) {
    // the outline, counter-clockwise from the lower left
    std::vector<std::array<double, 2>> o; const double r = std::min(hh, hw) * 0.42; const auto arc = [&](double cx, double cy, double rr, double a0, double a1, int n) { for (int k = 0; k <= n; k++) { const double a = (a0 + (a1 - a0) * k / n) * M_PI / 180; o.push_back({cx + rr * std::cos(a), cy + rr * std::sin(a)}); } };
    switch (g.shape) {
      case S::Oval: for (int k = 0; k < 28; k++) { const double a = 2 * M_PI * k / 28; o.push_back({hw * std::cos(a), hh * std::sin(a)}); } break;
      case S::Round: arc(-hw + r, -hh + r, r, 180, 270, 4); arc(hw - r, -hh + r, r, 270, 360, 4); arc(hw - r, hh - r, r, 0, 90, 4); arc(-hw + r, hh - r, r, 90, 180, 4); break;
      case S::Notch: arc(-hw, -hh, r * 0.7, 90, 0, 3); arc(hw, -hh, r * 0.7, 180, 90, 3); arc(hw, hh, r * 0.7, 270, 180, 3); arc(-hw, hh, r * 0.7, 360, 270, 3); break;
      case S::Arch: o = {{-hw, -hh}, {hw, -hh}}; for (int k = 0; k <= 14; k++) { const double x = hw - 2 * hw * k / 14, q = x / hw; o.push_back({x, hh * 0.45 + hh * 0.55 * (1 - q * q)}); } break;
      default: o = {{-hw, -hh}, {hw, -hh}, {hw, hh}, {-hw, hh}};
    }
    const double rim = g.shape == S::Glass ? 0.016 : g.shape == S::Brass ? 0.012 : g.shape == S::Lit ? 0.02 : 0.035, d = g.d, fx = 1 - rim / hw, fy = 1 - rim / hh, k0 = code(PAINT), kf = code(face, neon ? g.ink : V3{1.0, 0.9, 0.72});
    const V3 dark{g.back[0] * 0.6, g.back[1] * 0.6, g.back[2] * 0.6};
    for (size_t i = 0; i < o.size(); i++) {
      const auto& a = o[i]; const auto& b = o[(i + 1) % o.size()]; const double ex = b[0] - a[0], ey = b[1] - a[1], l = std::hypot(ex, ey); if (l < 1e-6) continue;
      const double mx = ey / l, my = -ex / l; const V3 side{W.ux * mx, my, W.uz * mx}, bev{(W.nx + W.ux * mx * 0.6) * 0.857, my * 0.514, (W.nz + W.uz * mx * 0.6) * 0.857};
      out.quad({P(a[0], a[1], 0), P(b[0], b[1], 0), P(b[0], b[1], d), P(a[0], a[1], d)}, side, UV0, dark, k0);
      out.quad({P(a[0], a[1], d), P(b[0], b[1], d), P(b[0] * fx, b[1] * fy, d + 0.012), P(a[0] * fx, a[1] * fy, d + 0.012)}, bev, UV0, g.rim, neon && lit ? code(TUBE, g.rim) : k0);
      out.quad({P(a[0] * fx, a[1] * fy, d + 0.002), P(b[0] * fx, b[1] * fy, d + 0.002), P(0, 0, d + 0.002), P(0, 0, d + 0.002)}, nf, {V2{a[0] / hw, a[1] / hh}, V2{b[0] / hw, b[1] / hh}, V2{0, 0}, V2{0, 0}}, g.back, kf);
    }
    if (g.shape == S::Brass || g.shape == S::Enamel) for (const int q : {0, 1, 2, 3}) { const double x = (q & 1 ? 1 : -1) * (hw - 0.055), y = (q & 2 ? 1 : -1) * (hh - 0.05); box(x - 0.009, x + 0.009, y - 0.009, y + 0.009, d, d + 0.009, V3{0.35, 0.34, 0.32}, k0); }
    front = d + 0.002;
  } else if (g.shape == S::Painted) {   // a moulded frame on the fascia
    const double fw = g.hw, fh = hh * 0.94, k0 = code(PAINT), kf = code(face, V3{1.0, 0.9, 0.72});
    if (lit) out.quad({P(-fw, -fh, 0.003), P(fw, -fh, 0.003), P(fw, fh, 0.003), P(-fw, fh, 0.003)}, nf, {V2{-1, -1}, V2{1, -1}, V2{1, 1}, V2{-1, 1}}, g.back, kf);
    box(-fw, fw, fh - 0.018, fh, 0, 0.018, g.rim, k0); box(-fw, fw, -fh, -fh + 0.018, 0, 0.018, g.rim, k0); box(-fw, -fw + 0.018, -fh + 0.018, fh - 0.018, 0, 0.018, g.rim, k0); box(fw - 0.018, fw, -fh + 0.018, fh - 0.018, 0, 0.018, g.rim, k0);
    at.t0 = g.t - fw; at.t1 = g.t + fw;
  }
  if (lit && face == SPOT_FACE) {   // the lamps over it
    const double sw = g.shape == S::Painted ? g.hw : hw; const int n = std::max(1, (int)std::lround(sw * 2 / 1.3));
    for (int k = 0; k < n; k++) { const double x = -sw + sw * 2 * (k + 0.5) / n; box(x - 0.008, x + 0.008, hh - 0.014, hh, 0, 0.2, V3{0.08, 0.08, 0.08}, code(PAINT)); box(x - 0.045, x + 0.045, hh - 0.055, hh - 0.005, 0.18, 0.26, V3{0.9, 0.82, 0.65}, code(LAMP)); }
  }
  // the words: raised ones over their own shadow
  std::vector<letters::GQuad> q; letters::Pen pen{G, q};
  const double base = T.lines.size() > 1 ? T.em * 0.52 : 0, down = g.shape == S::Arch ? hh * 0.14 : 0;
  for (size_t i = 0; i < T.lines.size(); i++) pen.fill(g.face, T.lines[i], 0, down + (T.lines.size() > 1 ? (i ? base : -base) : 0) + T.em * 0.03, T.em, T.track);
  const bool raised = g.shape == S::Raised || (alone && !paris); const double lift = raised ? 0.032 : LIFT;
  const auto lay = [&](double d, double sx, double sy, const V3& c, double k) { for (const auto& e : q) out.quad({P(e.p[0][0] + sx, -e.p[0][1] + sy, d), P(e.p[1][0] + sx, -e.p[1][1] + sy, d), P(e.p[2][0] + sx, -e.p[2][1] + sy, d), P(e.p[3][0] + sx, -e.p[3][1] + sy, d)}, nf, {V2{e.uv[0][0], e.uv[0][1]}, V2{e.uv[1][0], e.uv[1][1]}, V2{e.uv[2][0], e.uv[2][1]}, V2{e.uv[3][0], e.uv[3][1]}}, c, k); };
  if (raised) lay(front + 0.004, 0.014, -0.02, lit ? V3{1.0, 0.85, 0.6} : V3{g.back[0] * 0.35, g.back[1] * 0.35, g.back[2] * 0.35}, code(lit ? LIT_LETTER : LETTER));   // (its shadow; lit: the light behind it)
  if (neon) lay(front + 0.004, 0.012, -0.016, black, code(LETTER));
  const V3 on = alone && s.out < 0.05 ? V3{0, 0, 0} : V3{std::max(0.02, g.back[0]), std::max(0.02, g.back[1]), std::max(0.02, g.back[2])};   // (what is behind the letters; none said on bare stone: cut out hard)
  lay(front + lift, 0, 0, g.ink, code(neon ? (lit ? TUBE : LETTER) : lit && !raised ? LIT_LETTER : LETTER, on));
  out.uvs2.resize(out.vertexCount() * 2, 0); const double num = 0.02 + 0.96 * shop_wish::chance(s.seed, 991);
  for (size_t v = v0; v < out.vertexCount(); v++) out.uvs2[v * 2] = num;   // (the tile is added by the caller)
  return true;
}

/** a sign at right angles to the wall on an iron bracket, before the shop's post: round, shield, board or, late places, neon; the chemist's cross and the tobacconist's red diamond */
TUNE(double, BLADE_FOOT, 2.35); TUNE(double, BLADE_H, 0.62);
inline bool blade(MeshBuilder& out, const letters::Glyphs& G, const Place& W, const shop_wish::Span& s, const std::string& name, bool paris, double floor, Rect& at) {
  const bool cross = s.trade == "pharmacie", carotte = paris && s.trade == "tabac"; if (!s.sign.blade) return false;
  const double t = s.t1 - 0.17, lo = std::max(floor + BLADE_FOOT, s.head - 0.1), hi = std::min(s.band - 0.05, lo + (cross || carotte ? 0.85 : (double)BLADE_H)); if (hi - lo < 0.42) return false;
  const size_t v0 = out.vertexCount(); const double hh = (hi - lo) / 2, yc = (lo + hi) / 2, r = hh, o0 = s.out + 0.2, xc = o0 + r;
  const auto P = [&](double o, double y, double a) -> V3 { return {W.ax + W.ux * (t + a) + W.nx * o, W.base + y, W.az + W.uz * (t + a) + W.nz * o}; };
  const V3 u{W.ux, 0, W.uz}, mu{-W.ux, 0, -W.uz}; const std::array<V2, 4> UV0{};
  const V3 iron{0.07, 0.07, 0.075}; const uint32_t h = s.seed; const auto dice = [&](uint32_t k) { return shop_wish::chance(h, k * 7919u + 13u); };
  // a plate: its outline in (out, up) about the middle, two faces and a rim
  const auto plate = [&](const std::vector<std::array<double, 2>>& o, const V3& c, const V3& rim, double k, double th) {
    for (size_t i = 0; i < o.size(); i++) { const auto& a = o[i]; const auto& b = o[(i + 1) % o.size()];
      out.quad({P(xc + a[0], yc + a[1], th), P(xc + b[0], yc + b[1], th), P(xc, yc, th), P(xc, yc, th)}, u, {V2{a[0] / r, a[1] / r}, V2{b[0] / r, b[1] / r}, V2{0, 0}, V2{0, 0}}, c, k); out.quad({P(xc + b[0], yc + b[1], -th), P(xc + a[0], yc + a[1], -th), P(xc, yc, -th), P(xc, yc, -th)}, mu, {V2{b[0] / r, b[1] / r}, V2{a[0] / r, a[1] / r}, V2{0, 0}, V2{0, 0}}, c, k);
      const double ex = b[0] - a[0], ey = b[1] - a[1], l = std::hypot(ex, ey); if (l < 1e-6) continue; out.quad({P(xc + a[0], yc + a[1], -th), P(xc + b[0], yc + b[1], -th), P(xc + b[0], yc + b[1], th), P(xc + a[0], yc + a[1], th)}, {W.nx * ey / l, -ex / l, W.nz * ey / l}, UV0, rim, code(PAINT)); }
  };
  V3 behind{0.75, 0.05, 0.05};   // (the plate's colour, for the letters' edges)
  const auto word = [&](const std::string& w, double wide, double high, const V3& ink, Mode m, double th, int face) {
    std::vector<letters::GQuad> q; letters::Pen pen{G, q}; const double em = std::min(high, wide / std::max(1e-6, pen.width(face, w, 1))); if (em < 0.075) return false; pen.fill(face, w, 0, em * 0.03, em);
    for (const int side : {1, -1}) for (const auto& e : q) { const auto X = [&](int i) { return P(xc - side * e.p[(size_t)i][0], yc - e.p[(size_t)i][1], side * (th + 0.006)); }; out.quad({X(0), X(1), X(2), X(3)}, side > 0 ? u : mu, {V2{e.uv[0][0], e.uv[0][1]}, V2{e.uv[1][0], e.uv[1][1]}, V2{e.uv[2][0], e.uv[2][1]}, V2{e.uv[3][0], e.uv[3][1]}}, ink, code(m, behind)); }
    return true;
  };
  if (cross) { const double a = r * 0.36; const auto one = [&](double f, const V3& c, double k, double th) { const double R = r * f, A = a * f; plate({{-A, -R}, {A, -R}, {A, R}, {-A, R}}, c, iron, k, th); plate({{-R, -A}, {-A, -A}, {-A, A}, {-R, A}}, c, iron, k, th); plate({{A, -A}, {R, -A}, {R, A}, {A, A}}, c, iron, k, th); };
    one(1, V3{0.03, 0.10, 0.06}, code(HALO_FACE, V3{0.1, 1, 0.35}), 0.05); one(0.86, V3{0.10, 0.85, 0.32}, code(TUBE), 0.058); one(0.66, V3{0.03, 0.16, 0.08}, code(PAINT), 0.063); }
  else if (carotte) { const double w = r * 0.5; plate({{0, -r}, {w, 0}, {0, r}, {-w, 0}}, V3{0.75, 0.05, 0.05}, iron, code(BOX_FACE), 0.06); plate({{0, -r * 0.86}, {w * 0.82, 0}, {0, r * 0.86}, {-w * 0.82, 0}}, V3{0.80, 0.07, 0.06}, iron, code(BOX_FACE), 0.064); word("TABAC", w * 1.35, 0.16, V3{0.97, 0.95, 0.9}, LIT_LETTER, 0.066, 7); }
  else {
    std::vector<std::array<double, 2>> o; const double pick = dice(33); const bool neon = s.sign.shape == shop_wish::Sign::Neon;
    if (pick < 0.4) for (int k = 0; k < 20; k++) { const double a = 2 * M_PI * k / 20; o.push_back({r * std::cos(a), r * std::sin(a)}); }
    else if (pick < 0.65) o = {{-r * 0.8, r * 0.85}, {-r * 0.8, -r * 0.1}, {-r * 0.5, -r * 0.65}, {0, -r}, {r * 0.5, -r * 0.65}, {r * 0.8, -r * 0.1}, {r * 0.8, r * 0.85}, {0, r}};
    else o = {{-r, -r * 0.72}, {r, -r * 0.72}, {r, r * 0.72}, {-r, r * 0.72}};
    const V3 back = neon ? V3{0.05, 0.05, 0.06} : s.sign.shape == shop_wish::Sign::Raised ? V3{0.10, 0.10, 0.11} : s.sign.back, ink = s.sign.shape == shop_wish::Sign::Raised ? V3{0.95, 0.93, 0.88} : s.sign.ink;
    behind = {std::max(0.02, back[0]), std::max(0.02, back[1]), std::max(0.02, back[2])}; std::vector<std::array<double, 2>> in; for (const auto& p : o) in.push_back({p[0] * 0.9, p[1] * 0.9});
    const std::string w = signs::firstWord(name); const size_t mark = out.vertexCount(), im = out.indices.size();
    plate(o, s.sign.rim, iron, neon ? code(TUBE) : code(PAINT), 0.018); plate(in, back, iron, code(neon ? HALO_FACE : s.sign.glow ? SPOT_FACE : PAINT, neon ? s.sign.ink : V3{1, 0.9, 0.72}), 0.022);
    if (!word(w, r * 1.62, r * 0.75, ink, neon ? TUBE : s.sign.glow ? LIT_LETTER : LETTER, 0.022, s.sign.face)) { out.positions.resize(mark * 3); out.normals.resize(mark * 3); out.uvs.resize(mark * 2); out.colors.resize(mark * 4); out.indices.resize(im); return false; }
  }
  // the bracket: an arm over it and a brace
  const auto bar = [&](double o1, double y1, double o2, double y2) { for (const double a : {0.012, -0.012}) { const V3& n = a > 0 ? u : mu; out.quad({P(o1, y1 - 0.012, a), P(o2, y2 - 0.012, a), P(o2, y2 + 0.012, a), P(o1, y1 + 0.012, a)}, n, UV0, iron, code(PAINT)); } };
  const double top = yc + r; bar(s.out, top + 0.03, xc + r * 0.8, top + 0.03); bar(s.out, top - 0.2, o0 + 0.02, top + 0.02);
  out.uvs2.resize(out.vertexCount() * 2, 0); const double num = 0.02 + 0.96 * shop_wish::chance(s.seed, 991); for (size_t v = v0; v < out.vertexCount(); v++) out.uvs2[v * 2] = num;
  at = {t - 0.03, t + 0.03, lo, top + 0.042};
  return true;
}
}  // namespace shop_signs
}  // namespace geo
