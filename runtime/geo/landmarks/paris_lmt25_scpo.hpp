// lmT25: paris/schools/sciences-po-kit.ts + sciences-po.ts (sciencesPoGuillaume, sciencesPoSaintThomas). Line-by-line; `// file.ts:N` tags.
// Names in geo::lmt25::scpo_ts. `out.signs` (signText, the lifted sign list) is a MeshBuilder side channel the C++ MeshBuilder does not
// model: a documented no-op. The groves (out.decks) are kept.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_louvre_palace.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt25 {
namespace scpo_ts {

constexpr double PI = 3.141592653589793;
using P = std::array<double, 2>;
using V3 = std::array<double, 3>;
struct Face { P o, t, n; };  // sciences-po-kit.ts:16

// sciences-po-kit.ts:18
inline const double STONE_T = surfaceTag("ashlar");
inline const double METAL_T = surfaceTag("metal");
inline const double GLASS_T = surfaceTag("glass");
inline const double LEAF_T = surfaceTag("foliage");
inline const double CONC_T = surfaceTag("concrete");
constexpr double PLAIN = 0;

struct Palette { Rgb stone, stoneL, stoneD, slate, slateHi, zinc, glass, iron, door, chimney; };  // :25
inline Palette palette(const std::string& stone, const std::string& door) {  // :30
  const Rgb s = hex(stone);
  return {s, shade(s, 1.06), shade(s, 0.86), hex("#4a4e57"), hex("#565b65"), hex("#666c73"), {0.27, 0.31, 0.37}, {0.08, 0.08, 0.09}, hex(door), hex("#c9bc9c")};
}

inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};  // :39
inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }  // :40

inline Face SOUTH(double x0, double z0) { return {{x0, z0}, {1, 0}, {0, -1}}; }  // :43
inline Face NORTH(double x1, double z1) { return {{x1, z1}, {-1, 0}, {0, 1}}; }  // :44
inline Face EAST(double x1, double z0) { return {{x1, z0}, {0, 1}, {1, 0}}; }  // :45
inline Face WEST(double x0, double z1) { return {{x0, z1}, {0, -1}, {-1, 0}}; }  // :46

inline V3 at(const Face& f, double s, double y, double d) { return {f.o[0] + f.t[0] * s + f.n[0] * d, y, f.o[1] + f.t[1] * s + f.n[1] * d}; }  // :48
inline V3 nrm(const Face& f) { return {f.n[0], 0, f.n[1]}; }  // :49

// :52
inline void sheet(MeshBuilder& q, const std::array<V3, 4>& p, const Rgb& col, double k = METAL_T) {
  const V3 u = sub(p[1], p[0]), v = sub(p[3], p[0]);
  V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  n = {n[0] / l, n[1] / l, n[2] / l};
  if (n[1] < 0) n = {-n[0], -n[1], -n[2]};
  q.quad(p, n, UV, col, k);
}
// :60
inline void rect(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double d, const Rgb& col, double k = STONE_T) {
  q.quad({at(f, s0, y0, d), at(f, s1, y0, d), at(f, s1, y1, d), at(f, s0, y1, d)}, nrm(f), UV, col, k);
}
// :63
inline void tri(MeshBuilder& q, const Face& f, const P& a, const P& b, const P& c, double d, const Rgb& col, double k = STONE_T) {
  q.quad({at(f, a[0], a[1], d), at(f, b[0], b[1], d), at(f, c[0], c[1], d), at(f, c[0], c[1], d)}, nrm(f), UV, col, k);
}
// :67
inline void obox(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double d0, double d1, const Rgb& col, double k = STONE_T) {
  rect(q, f, s0, s1, y0, y1, d1, col, k);
  const V3 tN = {f.t[0], 0, f.t[1]};
  q.quad({at(f, s1, y0, d1), at(f, s1, y0, d0), at(f, s1, y1, d0), at(f, s1, y1, d1)}, tN, UV, shade(col, 0.9), k);
  q.quad({at(f, s0, y0, d0), at(f, s0, y0, d1), at(f, s0, y1, d1), at(f, s0, y1, d0)}, {-tN[0], 0, -tN[2]}, UV, shade(col, 0.9), k);
  q.quad({at(f, s0, y1, d1), at(f, s1, y1, d1), at(f, s1, y1, d0), at(f, s0, y1, d0)}, {0, 1, 0}, UV, shade(col, 0.95), k);
}
// :75
inline void arch(MeshBuilder& q, const Face& f, double sc, double w, double y0, double spring, double top, double d, const Rgb& col, double k = STONE_T, int N = 8) {
  if (spring > y0) rect(q, f, sc - w / 2, sc + w / 2, y0, spring, d, col, k);
  const double r = w / 2, h = top - spring;
  for (int i = 0; i < N; i++) {
    const double a0 = PI * i / N, a1 = PI * (i + 1) / N;
    tri(q, f, {sc, spring}, {sc - jsCos(a0) * r, spring + jsSin(a0) * h}, {sc - jsCos(a1) * r, spring + jsSin(a1) * h}, d, col, k);
  }
}
// :84
inline void archBand(MeshBuilder& q, const Face& f, double sc, double w, double spring, double top, double band, double d, const Rgb& col, int N = 8) {
  const double r = w / 2, h = top - spring;
  auto pt = [&](double a, double e) -> P { return {sc - jsCos(a) * (r + e), spring + jsSin(a) * (h + e)}; };
  for (int i = 0; i < N; i++) {
    const double a0 = PI * i / N, a1 = PI * (i + 1) / N;
    const P p[4] = {pt(a0, 0), pt(a1, 0), pt(a1, band), pt(a0, band)};
    q.quad({at(f, p[0][0], p[0][1], d), at(f, p[1][0], p[1][1], d), at(f, p[2][0], p[2][1], d), at(f, p[3][0], p[3][1], d)}, nrm(f), UV, col, STONE_T);
  }
}
// :94
inline void ledge(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double out, const Rgb& col) {
  rect(q, f, s0, s1, y0, y1, out, col);
  sheet(q, {at(f, s0, y1, 0), at(f, s1, y1, 0), at(f, s1, y1, out), at(f, s0, y1, out)}, shade(col, 0.94), STONE_T);
  q.quad({at(f, s0, y0, out), at(f, s1, y0, out), at(f, s1, y0, 0), at(f, s0, y0, 0)}, {0, -1, 0}, UV, shade(col, 0.7), STONE_T);
}
// :101
inline void cornice(MeshBuilder& q, const Face& f, double s0, double s1, double y, const Palette& pal, double mod = 0) {
  ledge(q, f, s0, s1, y, y + 0.22, 0.14, pal.stoneL);
  ledge(q, f, s0, s1, y + 0.22, y + 0.42, 0.3, pal.stone);
  ledge(q, f, s0, s1, y + 0.42, y + 0.62, 0.55, pal.stoneL);
  if (mod > 0) for (double s = s0 + mod / 2; s < s1 - 0.2; s += mod) obox(q, f, s - 0.09, s + 0.09, y + 0.22, y + 0.42, 0.3, 0.5, pal.stoneD);
}
// :107
inline void bands(MeshBuilder& q, const Face& f, double s0, double s1, const std::vector<double>& ys, const Palette& pal, double out = 0.16, double h = 0.22) {
  for (double y : ys) ledge(q, f, s0, s1, y - h, y, out, pal.stoneL);
}
// :111
inline void rustic(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, const Palette& pal, double step = 0.55) {
  for (double y = y0 + step; y < y1 - 0.1; y += step) rect(q, f, s0, s1, y, y + 0.06, 0.015, shade(pal.stone, 0.72));
}
// :115
inline void quoins(MeshBuilder& q, const Face& f, double s, int dir, double y0, double y1, const Palette& pal, double course = 0.55) {
  int i = 0;
  for (double y = y0; y < y1 - 0.1; y += course, i++) {
    const double w = i % 2 ? 0.55 : 0.95;
    const double a = s, b = s + dir * w;
    rect(q, f, std::min(a, b), std::max(a, b), y + 0.03, std::min(y1, y + course) - 0.03, 0.06, pal.stoneL);
  }
}

enum class Head { rect, round, seg };
enum class Bal { none, slab, rail, grille };
struct Win {  // :124
  double w = 0;
  Head head = Head::rect;
  bool surround = true;
  Bal balcony = Bal::none;
  int panes = 3;
  bool hasShutters = false; Rgb shutters{0, 0, 0};
};
inline Win mkw(double w, Head h = Head::rect, Bal b = Bal::none, int panes = 3, bool surround = true) { Win o; o.w = w; o.head = h; o.balcony = b; o.panes = panes; o.surround = surround; return o; }

inline void railing(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double d, const Palette& pal);
// :137
inline void window(MeshBuilder& q, const Face& f, double s, double y0, double y1, const Win& o, const Palette& pal, double d = 0) {
  const double w = o.w;
  const Head head = o.head;
  const double spring = head == Head::round ? y1 - w / 2 : head == Head::seg ? y1 - w * 0.18 : y1;
  if (o.surround) {
    if (head == Head::rect) rect(q, f, s - w / 2 - 0.18, s + w / 2 + 0.18, y0 - 0.1, y1 + 0.2, d + 0.03, pal.stoneL);
    else archBand(q, f, s, w, spring, y1, 0.2, d + 0.03, pal.stoneL, 6);
    if (head != Head::rect) { rect(q, f, s - w / 2 - 0.2, s - w / 2, y0 - 0.1, spring, d + 0.03, pal.stoneL); rect(q, f, s + w / 2, s + w / 2 + 0.2, y0 - 0.1, spring, d + 0.03, pal.stoneL); }
    if (head != Head::rect) obox(q, f, s - 0.14, s + 0.14, y1 - 0.08, y1 + 0.3, d, d + 0.1, pal.stoneL);
  }
  if (head == Head::rect) rect(q, f, s - w / 2, s + w / 2, y0, y1, d + 0.06, pal.glass, GLASS_T);
  else arch(q, f, s, w, y0, spring, y1, d + 0.06, pal.glass, GLASS_T, 6);
  const Rgb frame = {0.88, 0.87, 0.83};
  rect(q, f, s - 0.03, s + 0.03, y0, spring, d + 0.08, frame, PLAIN);
  const int rows = o.panes;
  for (int r = 1; r < rows; r++) { const double y = y0 + (spring - y0) * r / rows; rect(q, f, s - w / 2, s + w / 2, y - 0.025, y + 0.025, d + 0.08, frame, PLAIN); }
  ledge(q, f, s - w / 2 - 0.25, s + w / 2 + 0.25, y0 - 0.16, y0 - 0.04, d + 0.12, pal.stoneL);
  if (o.hasShutters) for (int sg : {-1, 1}) rect(q, f, s + sg * (w / 2 + 0.02), s + sg * (w + 0.02), y0, spring, d + 0.1, o.shutters, PLAIN);
  if (o.balcony == Bal::slab) {
    obox(q, f, s - w / 2 - 0.35, s + w / 2 + 0.35, y0 - 0.18, y0 - 0.02, 0, 0.55, pal.stoneL);
    railing(q, f, s - w / 2 - 0.3, s + w / 2 + 0.3, y0, y0 + 0.95, 0.52, pal);
  } else if (o.balcony == Bal::rail) railing(q, f, s - w / 2, s + w / 2, y0, y0 + 0.9, d + 0.14, pal);
  else if (o.balcony == Bal::grille) {
    for (double x = s - w / 2 + 0.12; x < s + w / 2 - 0.05; x += 0.16) rect(q, f, x - 0.018, x + 0.018, y0, spring, d + 0.14, pal.iron, PLAIN);
    for (double y : {y0 + 0.15, (y0 + spring) / 2, spring - 0.1}) rect(q, f, s - w / 2, s + w / 2, y - 0.03, y + 0.03, d + 0.15, pal.iron, PLAIN);
  }
}
// :165
inline void railing(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double d, const Palette& pal) {
  rect(q, f, s0, s1, y1 - 0.06, y1, d, pal.iron, PLAIN);
  rect(q, f, s0, s1, y0, y0 + 0.05, d, pal.iron, PLAIN);
  rect(q, f, s0, s1, y0 + 0.25, y0 + 0.28, d, pal.iron, PLAIN);
  for (double s = s0; s <= s1 + 0.01; s += 0.13) rect(q, f, s - 0.014, s + 0.014, y0, y1, d, pal.iron, PLAIN);
  const double ym = (y0 + 0.28 + y1) / 2, r = (y1 - y0) * 0.22;
  for (double s = s0 + 0.32; s < s1 - 0.2; s += 0.42) {
    q.quad({at(f, s, ym - r, d + 0.01), at(f, s + r * 0.8, ym, d + 0.01), at(f, s, ym + r, d + 0.01), at(f, s - r * 0.8, ym, d + 0.01)}, nrm(f), UV, pal.iron, PLAIN);
  }
}
// :176
inline std::vector<double> bays(double s0, double s1, double pitch) {
  const double n = jsMax(1, jsRound((s1 - s0) / pitch));
  const double p = (s1 - s0) / n;
  std::vector<double> r;
  for (int i = 0; i < (int)n; i++) r.push_back(s0 + p * (i + 0.5));
  return r;
}

struct Row { double y0, y1; Win win; };  // :184

// :195
inline void mansard(MeshBuilder& q, double x0, double x1, double z0, double z1, double eave, double brisTop, double top, double ib, double it, const Palette& pal) {
  const double half = std::min(x1 - x0, z1 - z0) / 2 - 0.05;
  const double i1 = std::min(ib, half), i2 = std::min(it, half);
  auto ring = [&](double i, double y) -> std::array<V3, 4> { return {{{x0 + i, y, z0 + i}, {x1 - i, y, z0 + i}, {x1 - i, y, z1 - i}, {x0 + i, y, z1 - i}}}; };
  const auto r0 = ring(-0.05, eave), r1 = ring(i1, brisTop), r2 = ring(i2, top);
  for (int i = 0; i < 4; i++) {
    const int j = (i + 1) % 4;
    sheet(q, {r0[i], r0[j], r1[j], r1[i]}, pal.slate);
    if (i2 > i1 + 0.01) sheet(q, {r1[i], r1[j], r2[j], r2[i]}, pal.slateHi);
    sheet(q, {r1[i], r1[j], V3{r1[j][0], brisTop + 0.08, r1[j][2]}, V3{r1[i][0], brisTop + 0.08, r1[i][2]}}, pal.zinc);
  }
  if (i2 < half) sheet(q, {r2[0], r2[1], r2[2], r2[3]}, pal.slateHi);
}
// :210
inline void hipped(MeshBuilder& q, double x0, double x1, double z0, double z1, double eave, double rise, const Palette& pal) {
  const Rgb c = pal.slate;
  const bool along = x1 - x0 >= z1 - z0;
  const double h = std::min(x1 - x0, z1 - z0) / 2;
  const double e = -0.25;
  const V3 r0[4] = {{x0 + e, eave, z0 + e}, {x1 - e, eave, z0 + e}, {x1 - e, eave, z1 - e}, {x0 + e, eave, z1 - e}};
  const double ry = eave + rise;
  const V3 a = along ? V3{x0 + h, ry, (z0 + z1) / 2} : V3{(x0 + x1) / 2, ry, z0 + h};
  const V3 b = along ? V3{x1 - h, ry, (z0 + z1) / 2} : V3{(x0 + x1) / 2, ry, z1 - h};
  if (along) {
    sheet(q, {r0[0], r0[1], b, a}, c); sheet(q, {r0[2], r0[3], a, b}, c);
    sheet(q, {r0[1], r0[2], b, b}, shade(c, 0.95)); sheet(q, {r0[3], r0[0], a, a}, shade(c, 0.95));
  } else {
    sheet(q, {r0[1], r0[2], b, a}, c); sheet(q, {r0[3], r0[0], a, b}, c);
    sheet(q, {r0[0], r0[1], a, a}, shade(c, 0.95)); sheet(q, {r0[2], r0[3], b, b}, shade(c, 0.95));
  }
}
enum class DKind { tri, seg, oval };
// :230
inline void dormer(MeshBuilder& q, const Face& f, double s, double eave, double brisTop, double ib, const Palette& pal, DKind kind = DKind::tri, double w = 1.25) {
  const double slope = ib / (brisTop - eave);
  const double y0 = eave + 0.35, dF = -0.25 - 0.35 * slope;
  if (kind == DKind::oval) {
    const double yc = eave + (brisTop - eave) * 0.5, dc = -(yc - eave) * slope + 0.05;
    obox(q, f, s - 0.55, s + 0.55, yc - 0.65, yc + 0.65, dc - 0.6, dc, pal.stoneL);
    arch(q, f, s, 0.7, yc - 0.1, yc, yc + 0.42, dc + 0.02, pal.glass, GLASS_T, 6);
    arch(q, f, s, 0.7, yc + 0.1, yc, yc - 0.32, dc + 0.02, pal.glass, GLASS_T, 6);
    return;
  }
  const double h = std::min(2.3, (brisTop - eave) * 0.62);
  const double y1 = y0 + h, dB = -(y1 + 0.6 - eave) * slope - 0.2;
  obox(q, f, s - w / 2 - 0.18, s + w / 2 + 0.18, y0, y1, dB, dF, pal.stoneL);
  window(q, f, s, y0 + 0.2, y1 - 0.12, mkw(w, kind == DKind::seg ? Head::seg : Head::rect, Bal::none, 3, false), pal, dF);
  const double ph = 0.62, sL = s - w / 2 - 0.3, sR = s + w / 2 + 0.3;
  if (kind == DKind::tri) {
    tri(q, f, {sL, y1}, {sR, y1}, {s, y1 + ph}, dF + 0.04, pal.stoneL);
    sheet(q, {at(f, sL, y1, dF + 0.1), at(f, s, y1 + ph, dF + 0.1), at(f, s, y1 + ph, dB), at(f, sL, y1, dB)}, pal.slate);
    sheet(q, {at(f, s, y1 + ph, dF + 0.1), at(f, sR, y1, dF + 0.1), at(f, sR, y1, dB), at(f, s, y1 + ph, dB)}, pal.slate);
  } else {
    arch(q, f, s, sR - sL, y1, y1, y1 + ph * 0.8, dF + 0.04, pal.stoneL, STONE_T, 6);
    for (int i = 0; i < 6; i++) {
      const double a0 = PI * i / 6, a1 = PI * (i + 1) / 6, r = (sR - sL) / 2;
      auto p = [&](double a, double d) -> V3 { return at(f, s - jsCos(a) * r, y1 + jsSin(a) * ph * 0.8, d); };
      sheet(q, {p(a0, dF + 0.1), p(a1, dF + 0.1), p(a1, dB), p(a0, dB)}, pal.slate);
    }
  }
}
// :258
inline void chimney(MeshBuilder& q, double x, double z, double y, const Palette& pal, double w = 1.4, double dd = 0.7, double h = 1.9) {
  box(q, x, y + h / 2 - 0.3, z, w / 2, h / 2 + 0.3, dd / 2, pal.chimney, STONE_T);
  box(q, x, y + h + 0.08, z, w / 2 + 0.08, 0.1, dd / 2 + 0.08, pal.stoneD, STONE_T);
  for (int i = 0; i < jsMax(1, jsRound(w / 0.45)); i++) box(q, x - w / 2 + 0.25 + i * 0.45, y + h + 0.38, z, 0.1, 0.2, 0.1, hex("#9b6a52"), PLAIN);
}
// :264
inline void prism(MeshBuilder& q, const std::vector<P>& ring, double y0, double y1, const Rgb& col, const Rgb& capCol, double k = STONE_T) {
  for (size_t i = 0; i < ring.size(); i++) {
    const P a = ring[i], b = ring[(i + 1) % ring.size()];
    const double dx = b[0] - a[0], dz = b[1] - a[1], l = jsOr1(jsHypot({dx, dz}));
    q.quad({V3{a[0], y0, a[1]}, V3{b[0], y0, b[1]}, V3{b[0], y1, b[1]}, V3{a[0], y1, a[1]}}, {dz / l, 0, -dx / l}, UV, col, k);
  }
  for (size_t i = 1; i + 1 < ring.size(); i++) {
    auto p = [&](const P& r) -> V3 { return {r[0], y1, r[1]}; };
    sheet(q, {p(ring[0]), p(ring[i]), p(ring[i + 1]), p(ring[i + 1])}, capCol, METAL_T);
  }
}
// :276
inline Face edgeFace(const std::vector<P>& ring, size_t i, double& len) {
  const P a = ring[i], b = ring[(i + 1) % ring.size()];
  const double dx = b[0] - a[0], dz = b[1] - a[1], l = jsOr1(jsHypot({dx, dz}));
  len = l;
  return {a, {dx / l, dz / l}, {dz / l, -dx / l}};
}
// :282
inline void flag(MeshBuilder& q, const Face& f, double s, double y, const std::vector<Rgb>& colours, const Palette& pal) {
  const double tipD = 1.5, tipY = y + 1.5;
  const int steps = 3;
  for (int i = 0; i < steps; i++) {
    const double t0 = (double)i / steps, t1 = (double)(i + 1) / steps;
    obox(q, f, s - 0.03, s + 0.03, y + (tipY - y) * t0, y + (tipY - y) * t1 + 0.05, tipD * t0 - 0.03, tipD * t0 + 0.05, pal.iron, PLAIN);
  }
  obox(q, f, s - 0.05, s + 0.05, tipY, tipY + 0.12, tipD - 0.05, tipD + 0.05, {0.75, 0.62, 0.25}, PLAIN);
  const double n = (double)colours.size();
  for (size_t i = 0; i < colours.size(); i++) {
    const Rgb& c = colours[i];
    const double d0 = tipD * 0.35 + (tipD * 0.62) * (i / n), d1 = tipD * 0.35 + (tipD * 0.62) * ((i + 1) / n);
    auto yTop = [&](double dd) { return y + (tipY - y) * (dd / tipD) - 0.05; };
    const V3 o3 = at(f, s, 0, 0);
    const Face side = {{o3[0], o3[2]}, {f.n[0], f.n[1]}, {-f.t[0], -f.t[1]}};
    const V3 pq[4] = {at(side, d0, yTop(d0) - 1.0, 0), at(side, d1, yTop(d1) - 1.0, 0), at(side, d1, yTop(d1), 0), at(side, d0, yTop(d0), 0)};
    q.quad({pq[0], pq[1], pq[2], pq[3]}, {-f.t[0], 0, -f.t[1]}, UV, c, PLAIN);
    q.quad({pq[1], pq[0], pq[3], pq[2]}, {f.t[0], 0, f.t[1]}, UV, c, PLAIN);
  }
}
inline const std::vector<Rgb> TRICOLORE = {{0.05, 0.18, 0.5}, {0.95, 0.95, 0.93}, {0.82, 0.12, 0.14}};  // :304
inline const std::vector<Rgb> EUROPE = {{0.1, 0.2, 0.55}, {0.1, 0.2, 0.55}, {0.1, 0.2, 0.55}};
inline const std::vector<Rgb> SCPO_RED = {{0.78, 0.1, 0.14}, {0.78, 0.1, 0.14}, {0.78, 0.1, 0.14}};

// ================================================================================================================
// sciences-po.ts
// ================================================================================================================
constexpr double deg = PI / 180;  // sciences-po.ts:32
constexpr double BELOW = -3;
inline const Rgb DARK = {0.11, 0.12, 0.13};
inline const Rgb WHITE = {0.96, 0.96, 0.94};
inline const Rgb LAWN = hex("#5f8a45");
inline const Rgb BOX_HEDGE = hex("#3d6431");
inline const Rgb GRAVEL = hex("#cbbf9f");
inline const Rgb PAVING = hex("#d6cdb8");
constexpr double COURT_LIFT = 0.08;  // :41
inline std::function<double(double, double)> ground = [](double, double) { return 0.0; };  // :46
// :48
inline double floorOver(double x0, double x1, double z0, double z1) {
  const double pts[5][2] = {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}, {(x0 + x1) / 2, (z0 + z1) / 2}};
  double m = ground(pts[0][0], pts[0][1]);
  for (int i = 1; i < 5; i++) m = jsMax(m, ground(pts[i][0], pts[i][1]));
  return m + COURT_LIFT;
}
struct Grove { std::vector<P> ring; std::string form; double h0, h1, spacing; };  // :56
// :57
inline void seat(MeshBuilder& out, const Fit& fit, double turn, const P& origin, const P& door, const std::function<void(MeshBuilder&)>& build, const std::vector<Grove>& groves) {
  const double c = jsCos(turn), s = jsSin(turn);
  auto raw = [&](double u, double v) -> double { return fit.groundAt ? fit.groundAt(origin[0] + u * c - v * s, origin[1] + u * s + v * c) : 0.0; };
  const double lift = raw(door[0], door[1]);
  ground = [=](double u, double v) { return raw(u, v) - lift; };
  MeshBuilder q;
  try { build(q); } catch (...) { ground = [](double, double) { return 0.0; }; throw; }
  ground = [](double, double) { return 0.0; };
  const size_t first = out.positions.size() / 3, firstSign = out.signs.size();
  louvre::into(out, q, origin, c, s);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += lift;
  for (size_t i = firstSign; i < out.signs.size(); i++) out.signs[i].y += lift;  // :66
  for (const Grove& g : groves) {
    double su = 0, sv = 0;
    for (const P& p : g.ring) su += p[0];
    for (const P& p : g.ring) sv += p[1];
    const double cu = su / g.ring.size(), cv = sv / g.ring.size();
    DeckReq d;
    for (const P& p : g.ring) d.ring.push_back({origin[0] + p[0] * c - p[1] * s, origin[1] + p[0] * s + p[1] * c});
    d.y = raw(cu, cv);
    d.hasKeepOff = true; d.keepOff = 2.5; d.hasShrubs = true; d.shrubs = false; d.hasSpacing = true; d.spacing = g.spacing;
    d.hasForm = true; d.form = g.form; d.formH[0] = g.h0; d.formH[1] = g.h1;
    out.decks.push_back(d);
  }
}
// :78
inline void bar(MeshBuilder& q, const V3& a, const V3& b, double r, const Rgb& col) {
  const V3 d = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
  const double l = jsOr1(jsHypot({d[0], d[1], d[2]}));
  const V3 up = std::abs(d[1] / l) > 0.9 ? V3{1, 0, 0} : V3{0, 1, 0};
  auto cx = [](const V3& u, const V3& v) -> V3 { return {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]}; };
  V3 e1 = cx(d, up); const double l1 = jsHypot({e1[0], e1[1], e1[2]}); e1 = {e1[0] / l1 * r, e1[1] / l1 * r, e1[2] / l1 * r};
  V3 e2 = cx(d, e1); const double l2 = jsHypot({e2[0], e2[1], e2[2]}); e2 = {e2[0] / l2 * r, e2[1] / l2 * r, e2[2] / l2 * r};
  auto Pt = [&](const V3& p, double s1, double s2) -> V3 { return {p[0] + e1[0] * s1 + e2[0] * s2, p[1] + e1[1] * s1 + e2[1] * s2, p[2] + e1[2] * s1 + e2[2] * s2}; };
  const double cs[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
  for (int i = 0; i < 4; i++) {
    const double s1 = cs[i][0], s2 = cs[i][1], t1 = cs[(i + 1) % 4][0], t2 = cs[(i + 1) % 4][1];
    const V3 n = {e1[0] * (s1 + t1) + e2[0] * (s2 + t2), e1[1] * (s1 + t1) + e2[1] * (s2 + t2), e1[2] * (s1 + t1) + e2[2] * (s2 + t2)};
    const double nl = jsOr1(jsHypot({n[0], n[1], n[2]}));
    q.quad({Pt(a, s1, s2), Pt(a, t1, t2), Pt(b, t1, t2), Pt(b, s1, s2)}, {n[0] / nl, n[1] / nl, n[2] / nl}, UV, col, PLAIN);
  }
}
// :94 heading(), :95 text()
inline double heading(const Face& f) { return jsAtan2(f.n[0], f.n[1]); }
inline void text(MeshBuilder& q, const Face& f, double s, double y, double d, const char* t, double h, const Rgb& col) {
  const V3 p = at(f, s, y, d);
  signText(q, t, p[0], p[1], p[2], h, col, heading(f));
}

struct Prof { std::vector<Row> rows; std::vector<double> bands; double eave = 0, pitch = 0, mod = 0; };  // :101
struct Arcade { double w, spring, top; };
struct Dorm { double brisTop, ib; int every; DKind kind = DKind::tri; };
struct ElevOpts {  // :102
  bool plain = false;
  bool hasArcade = false; Arcade arcade{0, 0, 0};
  bool hasDormers = false; Dorm dormers{0, 0, 1};
  bool noCornice = false;
};
// :129
inline void arcade(MeshBuilder& q, const Face& f, const std::vector<double>& cs, double w, double spring, double top, const Palette& pal) {
  for (double s : cs) {
    arch(q, f, s, w, 0, spring, top, 0.03, {0.16, 0.15, 0.14}, PLAIN, 8);
    archBand(q, f, s, w, spring, top, 0.24, 0.05, pal.stoneL, 8);
    for (int sg : {-1, 1}) obox(q, f, s + sg * (w / 2) - 0.2, s + sg * (w / 2) + 0.2, spring - 0.22, spring, 0, 0.1, pal.stoneL);
    obox(q, f, s - 0.15, s + 0.15, top - 0.05, top + 0.32, 0, 0.12, pal.stoneL);
  }
}
// :111
inline void elevation(MeshBuilder& q, const Face& f, double len, const Prof& p, const Palette& pal, const ElevOpts& o = ElevOpts()) {
  rect(q, f, 0, len, BELOW, p.eave, 0, pal.stone);
  rect(q, f, 0, len, BELOW, 0.45, 0.03, pal.stoneD);
  const std::vector<double> cs = bays(0.4, len - 0.4, p.pitch);
  for (size_t i = 0; i < p.rows.size(); i++) {
    const Row& r = p.rows[i];
    if (i == 0 && o.hasArcade) continue;
    Win win = r.win;
    if (o.plain) win = mkw(r.win.w, r.win.head, Bal::none, 2, false);
    for (double s : cs) window(q, f, s, r.y0, r.y1, win, pal);
  }
  if (o.hasArcade) arcade(q, f, cs, o.arcade.w, o.arcade.spring, o.arcade.top, pal);
  if (!o.plain) bands(q, f, 0, len, p.bands, pal);
  if (!o.noCornice) cornice(q, f, 0, len, p.eave, pal, o.plain ? 0 : p.mod);
  if (o.hasDormers) {
    const Dorm& dm = o.dormers;
    for (size_t i = 0; i < cs.size(); i++) {
      const double s = cs[i];
      if ((int)i % dm.every == (int)std::floor((double)dm.every / 2) && s > 1.6 && s < len - 1.6) dormer(q, f, s, p.eave + 0.62, dm.brisTop, dm.ib, pal, dm.kind);
    }
  }
}

// ---- 27 rue Saint-Guillaume
constexpr double A_TURN = 48.7 * deg;
inline const P A_ORIGIN = {0, 0};
constexpr double FX0 = -20, FX1 = 28, FZ0 = 12, FZ1 = 20.5;
inline const double A_LEVELS[4] = {0, 5.2, 9.2, 12.8};
constexpr double A_EAVE = 16.2;
constexpr double A_BRIS = 20.0, A_TOP = 21.3, A_IB = 1.25, A_IT = 3.3;
constexpr double A_PITCH = 48.0 / 14;
constexpr int PORTAL_BAY = 7;
inline const double PORTAL_W[3] = {2.2, 2.6, 2.2}, PORTAL_SPRING[3] = {3.0, 3.3, 3.0}, PORTAL_TOP[3] = {4.15, 4.6, 4.15};
constexpr double MX0 = -18, MX1 = 32, MZ0 = -9;
constexpr double MID_EAVE = 15.0, MID_TOP = 18.4, MID_SLOPE = 2.6;
inline const double COURT1[4] = {-10, -4, 0, 12}, COURT2[4] = {10.5, 17.5, 1, 12};
inline const double COURT_ROOF[2] = {5.6, 5.2};
constexpr double WX0 = -15, WX1 = -3.5, WZ0 = -40, W_TOP = 22.4;
constexpr double GX1 = 2, GZ0 = -38, GZ1 = -12, G_TOP = 10;
inline const std::vector<std::vector<P>> GARDEN_WING = {
  {{23.7, -12.3}, {25.6, -21}, {33, -23.4}, {31.2, -15.6}, {30.2, -11}},
  {{31.2, -15.6}, {33, -23.4}, {35.5, -25.8}, {51.8, -21.1}, {49.4, -10.3}},
};
constexpr double GW_EAVE = 12.6;
inline const std::vector<Grove> A_GROVES = {
  {{{3, -12}, {22, -12}, {24, -22}, {30, -28}, {33, -39}, {4, -41}}, "plane", 13, 18, 10},
  {{{4, -41}, {33, -39}, {40.5, -64}, {6, -72}}, "oak", 11, 16, 11},
};
inline const Palette& PA() { static const Palette p = palette("#d8cdb0", "#1c1c1c"); return p; }

// :174
inline void portal(MeshBuilder& q, const Face& f, double s, double w, double spring, double top, bool main) {
  const Palette& pal = PA();
  arch(q, f, s, w + 0.1, BELOW + 1.2, spring, top + 0.05, 0.015, shade(pal.stone, 0.8));
  arch(q, f, s, w, 0, spring, top, 0.03, DARK, GLASS_T, 10);
  archBand(q, f, s, w, spring, top, 0.42, 0.07, pal.stoneL, 10);
  for (int sg : {-1, 1}) {
    rect(q, f, s + sg * w / 2 - (sg > 0 ? 0 : 0.42), s + sg * w / 2 + (sg > 0 ? 0.42 : 0), 0.55, spring, 0.07, pal.stoneL);
    obox(q, f, s + sg * (w / 2 + 0.21) - 0.27, s + sg * (w / 2 + 0.21) + 0.27, spring - 0.28, spring, 0, 0.16, pal.stoneL);
    obox(q, f, s + sg * (w / 2 - 0.05) - 0.16, s + sg * (w / 2 - 0.05) + 0.16, 0, 0.62, 0, 0.32, pal.stoneD);
  }
  obox(q, f, s - 0.24, s + 0.24, top - 0.08, top + 0.55, 0, 0.2, pal.stoneL);
  for (double x = s - w / 2 + 0.11; x < s + w / 2 - 0.05; x += 0.15) rect(q, f, x - 0.016, x + 0.016, 0, spring, 0.1, pal.iron, PLAIN);
  for (double y : {0.12, 1.05, 1.65, spring - 0.04}) rect(q, f, s - w / 2, s + w / 2, y - 0.035, y + 0.035, 0.11, pal.iron, PLAIN);
  for (double x = s - w / 2 + 0.22; x < s + w / 2 - 0.15; x += 0.3) {
    const double y = 1.35;
    q.quad({at(f, x, y - 0.22, 0.12), at(f, x + 0.13, y, 0.12), at(f, x, y + 0.22, 0.12), at(f, x - 0.13, y, 0.12)}, {f.n[0], 0, f.n[1]}, UV, pal.iron, PLAIN);
  }
  rect(q, f, s - 0.04, s + 0.04, 0, spring, 0.12, pal.iron, PLAIN);
  const double r = w / 2, h = top - spring;
  for (int i = 1; i < 6; i++) {
    const double a = PI * i / 6;
    bar(q, at(f, s, spring, 0.1), at(f, s - jsCos(a) * r * 0.97, spring + jsSin(a) * h * 0.97, 0.1), 0.018, pal.iron);
  }
  archBand(q, f, s, w * 0.42, spring, spring + h * 0.42, 0.05, 0.11, pal.iron, 6);
  if (main) {
    rect(q, f, s - w / 2, s + w / 2, spring - 0.66, spring - 0.04, 0.13, {0.05, 0.05, 0.06}, PLAIN);
    text(q, f, s + 0.3, spring - 0.35, 0.15, "SciencesPo", 0.3, WHITE);
    arch(q, f, s - w / 2 + 0.32, 0.38, spring - 0.35, spring - 0.35, spring - 0.16, 0.15, {0.78, 0.78, 0.76}, PLAIN, 6);
    arch(q, f, s - w / 2 + 0.32, 0.38, spring - 0.35, spring - 0.35, spring - 0.54, 0.15, {0.78, 0.78, 0.76}, PLAIN, 6);
  }
}

// :209
inline void frontStreet(MeshBuilder& q) {
  const Palette& pal = PA();
  const Face F = NORTH(FX1, FZ1);
  const double len = FX1 - FX0;
  const std::vector<double> cs = bays(0, len, A_PITCH);
  const double L1 = A_LEVELS[1], L2 = A_LEVELS[2], L3 = A_LEVELS[3];
  rect(q, F, 0, len, BELOW, A_EAVE, 0, pal.stone);
  rect(q, F, 0, len, BELOW, 0.6, 0.04, pal.stoneD);
  rustic(q, F, 0, len, 0.6, L1 - 0.3, pal);
  for (size_t ii = 0; ii < cs.size(); ii++) {
    const int i = (int)ii;
    const double s = cs[ii];
    if (i == PORTAL_BAY - 1 || i == PORTAL_BAY || i == PORTAL_BAY + 1) {
      const int k = i - PORTAL_BAY + 1;
      portal(q, F, s, PORTAL_W[k], PORTAL_SPRING[k], PORTAL_TOP[k], k == 1);
    } else window(q, F, s, 1.2, 4.3, mkw(1.4, Head::seg, Bal::grille, 4), pal);
    window(q, F, s, L1 + 0.55, L2 - 0.6, mkw(1.25, Head::rect, Bal::slab, 4), pal);
    ledge(q, F, s - 0.95, s + 0.95, L2 - 0.38, L2 - 0.26, 0.24, pal.stoneL);
    window(q, F, s, L2 + 0.5, L3 - 0.65, mkw(1.2, Head::rect, Bal::none, 3), pal);
    window(q, F, s, L3 + 0.45, A_EAVE - 0.75, mkw(1.15, Head::rect, Bal::none, 3), pal);
    dormer(q, F, s, A_EAVE + 0.62, A_BRIS, A_IB, pal, i % 2 ? DKind::seg : DKind::tri, 1.15);
  }
  ledge(q, F, 0, len, L1 - 0.32, L1, 0.24, pal.stoneL);
  bands(q, F, 0, len, {L2 + 0.05, L3 + 0.05}, pal, 0.12, 0.16);
  obox(q, F, 0.3, len - 0.3, L3 + 0.25, L3 + 0.4, 0, 0.6, pal.stoneL);
  railing(q, F, 0.35, len - 0.35, L3 + 0.4, L3 + 1.35, 0.57, pal);
  cornice(q, F, 0, len, A_EAVE, pal, 0.72);
  const double pc = cs[PORTAL_BAY], pl = cs[PORTAL_BAY - 1], pr = cs[PORTAL_BAY + 1];
  text(q, F, pl - PORTAL_W[0] / 2 - 0.85, 2.7, 0.04, "27", 0.42, {0.06, 0.06, 0.06});
  rect(q, F, pr + PORTAL_W[2] / 2 + 0.55, pr + PORTAL_W[2] / 2 + 0.95, 1.5, 1.8, 0.04, hex("#b58f3e"), PLAIN);
  flag(q, F, pc - 0.95, L1 + 0.5, EUROPE, pal);
  flag(q, F, pc, L1 + 0.5, TRICOLORE, pal);
  flag(q, F, pc + 0.95, L1 + 0.5, SCPO_RED, pal);
  rect(q, WEST(FX0, FZ1), 0, FZ1 - FZ0, BELOW, A_EAVE + 0.6, 0, pal.stone);
  rect(q, EAST(FX1, FZ0), 0, FZ1 - FZ0, BELOW, A_EAVE + 0.6, 0, pal.stone);
  mansard(q, FX0, FX1, FZ0, FZ1, A_EAVE + 0.62, A_BRIS, A_TOP, A_IB, A_IT, pal);
  for (double x : {-16.0, -6.5, 8.0, 21.0}) chimney(q, x, (FZ0 + FZ1) / 2, A_TOP, pal, 1.6, 0.8, 1.7);
}

// :251
inline void glassRoof(MeshBuilder& q, double x0, double x1, double z0, double z1, double y, double rise, const Palette& pal) {
  const bool along = x1 - x0 >= z1 - z0;
  const Rgb glass = {0.42, 0.5, 0.56};
  const double m = (x0 + x1) / 2, n = (z0 + z1) / 2;
  const std::array<V3, 4> A = along ? std::array<V3, 4>{{{x0, y, z0}, {x1, y, z0}, {x1, y + rise, n}, {x0, y + rise, n}}}
                                    : std::array<V3, 4>{{{x0, y, z0}, {x0, y, z1}, {m, y + rise, z1}, {m, y + rise, z0}}};
  const std::array<V3, 4> B = along ? std::array<V3, 4>{{{x1, y, z1}, {x0, y, z1}, {x0, y + rise, n}, {x1, y + rise, n}}}
                                    : std::array<V3, 4>{{{x1, y, z1}, {x1, y, z0}, {m, y + rise, z0}, {m, y + rise, z1}}};
  sheet(q, A, glass, GLASS_T);
  sheet(q, B, glass, GLASS_T);
  const double L = along ? x1 - x0 : z1 - z0;
  for (double t = 0; t <= L + 0.01; t += 1.2) {
    if (along) { for (double ze : {z0, z1}) bar(q, {x0 + t, y + 0.03, ze}, {x0 + t, y + rise + 0.03, n}, 0.03, pal.iron); }
    else { for (double xe : {x0, x1}) bar(q, {xe, y + 0.03, z0 + t}, {m, y + rise + 0.03, z0 + t}, 0.03, pal.iron); }
  }
  bar(q, A[3], A[2], 0.06, pal.iron);
}

// :272
inline void behind(MeshBuilder& q) {
  const Palette& pal = PA();
  const double pieces[5][4] = {
    {MX0, COURT1[0], MZ0, FZ0}, {COURT1[0], COURT1[1], MZ0, COURT1[2]}, {COURT1[1], COURT2[0], MZ0, FZ0},
    {COURT2[0], COURT2[1], MZ0, COURT2[2]}, {COURT2[1], MX1, MZ0, FZ0},
  };
  const double zTop = MZ0 + MID_SLOPE;
  for (const auto& pc : pieces) {
    const double x0 = pc[0], x1 = pc[1], z0 = pc[2], z1 = pc[3];
    const bool garden = x1 > WX1;
    const double zs = garden ? zTop : z0;
    sheet(q, {V3{x0, MID_TOP, zs}, V3{x1, MID_TOP, zs}, V3{x1, MID_TOP, z1}, V3{x0, MID_TOP, z1}}, pal.zinc);
  }
  sheet(q, {V3{WX1, MID_EAVE + 0.62, MZ0 - 0.05}, V3{MX1, MID_EAVE + 0.62, MZ0 - 0.05}, V3{MX1, MID_TOP, zTop}, V3{WX1, MID_TOP, zTop}}, pal.slate);
  rect(q, WEST(MX0, FZ0), 0, FZ0 - MZ0, BELOW, MID_TOP, 0, pal.stone);
  Prof prof; prof.eave = MID_EAVE; prof.pitch = 3.3; prof.bands = {5.0, 8.6, 11.9}; prof.mod = 0;
  prof.rows = {
    {0.8, 4.3, mkw(1.5, Head::round, Bal::none, 4)},
    {5.4, 8.0, mkw(1.25, Head::rect, Bal::slab, 4)},
    {9.1, 11.3, mkw(1.2, Head::rect, Bal::none, 3)},
    {12.4, 14.3, mkw(1.1, Head::rect, Bal::none, 3)},
  };
  const Face G = SOUTH(GX1, MZ0);
  elevation(q, G, MX1 - GX1, prof, pal);
  rect(q, SOUTH(WX1, MZ0), 0, GX1 - WX1, G_TOP, MID_EAVE + 0.6, 0, pal.stone);
  for (double s : bays(0.4, MX1 - GX1 - 0.4, 3.3)) dormer(q, G, s, MID_EAVE + 0.62, MID_TOP, MID_SLOPE, pal, DKind::tri, 1.1);
  { ElevOpts o; o.plain = true; elevation(q, EAST(MX1, MZ0), FZ0 - MZ0, prof, pal, o); }
  rect(q, NORTH(MX1, FZ0), 0, MX1 - FX1, BELOW, MID_TOP, 0, pal.stone);
  Prof courtProf; courtProf.eave = MID_TOP - 0.7; courtProf.pitch = 2.9;
  courtProf.rows = {{7.0, 9.2, mkw(1.1, Head::rect, Bal::none, 3)}, {10.3, 12.4, mkw(1.1, Head::rect, Bal::none, 3)}, {13.5, 15.4, mkw(1.0, Head::rect, Bal::none, 2)}};
  const double* courts[2] = {COURT1, COURT2};
  for (int k = 0; k < 2; k++) {
    const double x0 = courts[k][0], x1 = courts[k][1], z0 = courts[k][2], z1 = courts[k][3];
    const double y = COURT_ROOF[k];
    struct FL { Face f; double len, top; };
    const FL faces[4] = {
      {EAST(x0, z0), z1 - z0, MID_TOP}, {WEST(x1, z1), z1 - z0, MID_TOP}, {NORTH(x1, z0), x1 - x0, MID_TOP}, {SOUTH(x0, z1), x1 - x0, A_EAVE + 0.6},
    };
    for (const FL& fl : faces) {
      rect(q, fl.f, 0, fl.len, y - 0.3, fl.top, 0, pal.stone);
      for (const Row& r : courtProf.rows) if (r.y1 < fl.top - 0.4) for (double s : bays(0.3, fl.len - 0.3, courtProf.pitch)) window(q, fl.f, s, r.y0, r.y1, r.win, pal);
      ledge(q, fl.f, 0, fl.len, fl.top - 0.5, fl.top - 0.3, 0.2, pal.stoneL);
    }
    glassRoof(q, x0, x1, z0, z1, y, 1.3, pal);
  }
  Prof W; W.eave = W_TOP - 1.1; W.pitch = 3.4;
  W.rows = {{11.4, 14.0, mkw(1.4, Head::rect, Bal::none, 3)}, {15.2, 17.6, mkw(1.4, Head::rect, Bal::none, 3)}, {18.6, 20.5, mkw(1.3, Head::rect, Bal::none, 2)}};
  const Face WE = EAST(WX1, WZ0);
  rect(q, WE, 0, MZ0 - WZ0, G_TOP - 0.2, W.eave, 0, pal.stone);
  for (const Row& r : W.rows) for (double s : bays(0.4, MZ0 - WZ0 - 0.4, W.pitch)) window(q, WE, s, r.y0, r.y1, r.win, pal);
  cornice(q, WE, 0, MZ0 - WZ0, W.eave, pal);
  Prof wsProf = W;
  wsProf.rows = {{1.0, 4.0, mkw(1.4, Head::rect, Bal::none, 3)}, {5.2, 7.6, mkw(1.3, Head::rect, Bal::none, 3)}, W.rows[0], W.rows[1], W.rows[2]};
  elevation(q, SOUTH(WX0, WZ0), WX1 - WX0, wsProf, pal);
  { ElevOpts o; o.plain = true; elevation(q, WEST(WX0, MZ0), MZ0 - WZ0, wsProf, pal, o); }
  rect(q, NORTH(WX1, MZ0), 0, WX1 - WX0, MID_TOP - 0.3, W_TOP, 0, pal.stone);
  sheet(q, {V3{WX0, W_TOP - 0.45, WZ0}, V3{WX1, W_TOP - 0.45, WZ0}, V3{WX1, W_TOP - 0.45, MZ0}, V3{WX0, W_TOP - 0.45, MZ0}}, pal.zinc);
  for (const Face& f : {EAST(WX1, WZ0), WEST(WX0, MZ0), SOUTH(WX0, WZ0), NORTH(WX1, MZ0)}) {
    const double l = f.t[0] != 0 ? WX1 - WX0 : MZ0 - WZ0;
    obox(q, f, 0, l, W.eave + 0.6, W_TOP, -0.35, 0, pal.stone);
  }
  for (double z = WZ0 + 4; z < MZ0 - 3; z += 6) box(q, (WX0 + WX1) / 2, W_TOP - 0.1, z, 2.2, 0.35, 1.4, {0.5, 0.56, 0.6}, GLASS_T);
  const Face GE = EAST(GX1, GZ0);
  const double gl = GZ1 - GZ0;
  rect(q, GE, 0, gl, BELOW, G_TOP - 1.2, 0, pal.stone);
  rect(q, GE, 0, gl, BELOW, 0.5, 0.04, pal.stoneD);
  const std::vector<double> gcs = bays(0, gl, 3.25);
  for (double s : gcs) window(q, GE, s, 1.0, 7.4, mkw(1.9, Head::round, Bal::none, 5), pal);
  for (size_t i = 0; i <= gcs.size(); i++) obox(q, GE, i * gl / gcs.size() - 0.3, i * gl / gcs.size() + 0.3, 0.5, G_TOP - 1.4, 0, 0.18, pal.stoneL);
  cornice(q, GE, 0, gl, G_TOP - 1.4, pal);
  for (double s = 0.3; s < gl - 0.2; s += 0.42) obox(q, GE, s - 0.07, s + 0.07, G_TOP - 0.78, G_TOP - 0.15, -0.1, 0.1, pal.stoneL);
  obox(q, GE, 0, gl, G_TOP - 0.15, G_TOP + 0.05, -0.15, 0.15, pal.stoneL);
  { Prof gp; gp.eave = G_TOP - 1.4; gp.pitch = 3; gp.rows = {{1.0, 7.4, mkw(1.9, Head::round, Bal::none, 5)}}; elevation(q, SOUTH(WX1, GZ0), GX1 - WX1, gp, pal); }
  sheet(q, {V3{WX1, G_TOP - 0.3, GZ0}, V3{GX1, G_TOP - 0.3, GZ0}, V3{GX1, G_TOP - 0.3, GZ1}, V3{WX1, G_TOP - 0.3, GZ1}}, pal.zinc);
  Prof gwProf; gwProf.eave = GW_EAVE; gwProf.pitch = 3.2; gwProf.bands = {4.0, 7.7};
  gwProf.rows = {{0.9, 3.4, mkw(1.3, Head::seg, Bal::none, 3)}, {4.6, 7.0, mkw(1.2, Head::rect, Bal::none, 3)}, {8.3, 10.5, mkw(1.15, Head::rect, Bal::none, 3)}};
  for (const auto& ring : GARDEN_WING) {
    prism(q, ring, BELOW, GW_EAVE + 0.62, pal.stone, pal.zinc);
    for (size_t i = 0; i < ring.size(); i++) {
      double l = 0;
      const Face f = edgeFace(ring, i, l);
      if (l > 5) { ElevOpts o; o.plain = f.n[1] > 0.5; elevation(q, f, l, gwProf, pal, o); }
    }
  }
}

// :366
inline void sciencesPoGuillaume(MeshBuilder& out, const Fit& fit) {
  seat(out, fit, A_TURN, A_ORIGIN, {FX1 - (PORTAL_BAY + 0.5) * A_PITCH, FZ1 + 1.2}, [](MeshBuilder& q) { frontStreet(q); behind(q); }, A_GROVES);
}

// ---- 1 Saint-Thomas
constexpr double B_TURN = 56.5 * deg;
inline const P B_ORIGIN = {0, 0};
constexpr double B_EAVE = 12.2, B_BRIS = 16.8, B_TOP = 18.4, B_IB = 1.2, B_IT = 3.2;
inline const double SPINE_W[4] = {-44.3, -3.4, 4.4, 17.5}, SPINE_E[4] = {-3.4, 42, 4.4, 12.9};
inline const double PLACE_W[4] = {-44.4, -32.3, 17.5, 51.7};
inline const double EAST_W[4] = {-3.6, 9.2, 12.9, 51.2}, EAST_END[4] = {2.0, 13.4, 51.2, 60.8};
inline const double SW_W[4] = {-44.1, -36, -42.1, -6.1};
constexpr double SW_EAVE = 10.8, SW_RISE = 3.3;
inline const double S_W[4] = {-36, 34.8, -53.4, -41.3};
constexpr double S_EAVE = 10.4, S_RISE = 3.8;
inline const double E_W[4] = {34.5, 42.8, -46.9, -6};
constexpr double E_EAVE = 8.2, E_RISE = 2.6;
inline const double LOW[4][5] = {
  {-32.3, -3.6, 46.7, 51.1, 9.4},
  {35.4, 41.8, -6.1, 4.4, 7.6},
  {-43.7, -35.9, -53.4, -42.1, 9.6},
  {34.7, 43.5, -52.8, -46.3, 8.6},
};
constexpr double PAV_X0 = -44.4, PAV_X1 = -33.1, PAV_Z = 51.7;
constexpr double PED_RISE = 1.9, PED_SPAN = 7.1;
inline const double SEBASTOPOL[4] = {-32.3, -3.6, 17.5, 46.7};
inline const double BIG_COURT[4] = {-36, 34.5, -41.3, 4.4};
inline const double SUNKEN[4] = {-23, 7.4, -31.4, -5.7};
inline const double PAVILLON[4] = {12.5, 27.5, -30, -3};
inline const double PAVILLON_FLOORS[4] = {0, 3.4, 6.8, 10.2};
inline const std::vector<Grove> B_GROVES = {{{{11, 15}, {41, 15}, {42, 49}, {15, 49}}, "deciduous", 8, 13, 9}};
inline const Palette& PB() { static const Palette p = palette("#cfc3a4", "#3c4040"); return p; }

inline Prof mansardProf() {  // :404
  Prof p; p.eave = B_EAVE; p.pitch = 3.3; p.bands = {4.6, 8.6}; p.mod = 0.8;
  p.rows = {{0.9, 4.0, mkw(1.5, Head::round, Bal::none, 4)}, {5.2, 7.9, mkw(1.25, Head::rect, Bal::none, 4)}, {9.1, 11.4, mkw(1.15, Head::rect, Bal::none, 3)}};
  return p;
}
inline Prof passageProf() {  // :413
  Prof p = mansardProf();
  p.rows[0] = {0.9, 4.0, mkw(1.5, Head::round, Bal::grille, 4)};
  return p;
}
inline Prof cloisterProf() {  // :414
  Prof p; p.eave = B_EAVE; p.pitch = 3.0; p.bands = {4.6, 8.6};
  p.rows = {{0, 0, mkw(0)}, {5.4, 7.6, mkw(1.1, Head::rect, Bal::none, 3)}, {9.2, 11.3, mkw(1.05, Head::rect, Bal::none, 3)}};
  return p;
}
inline Prof hippedProf(double eave) {  // :422
  Prof p; p.eave = eave; p.pitch = 3.2; p.bands = {3.9};
  p.rows = {{0.9, 3.3, mkw(1.3, Head::seg, Bal::none, 3)}, {4.5, 6.7, mkw(1.2, Head::rect, Bal::none, 3)}};
  if (eave > 9.5) p.rows.push_back({7.8, eave - 0.8, mkw(1.1, Head::rect, Bal::none, 2)});
  return p;
}
inline ElevOpts mdorm(bool plain = false) { ElevOpts o; o.plain = plain; o.hasDormers = true; o.dormers = {B_BRIS, B_IB, 2, DKind::tri}; return o; }  // :430

// :433
inline void placeFront(MeshBuilder& q) {
  const Palette& pal = PB();
  const Face F = NORTH(PAV_X1, PAV_Z);
  const double len = PAV_X1 - PAV_X0;
  const double sc = len / 2;
  const double cs[3] = {sc - 3.05, sc, sc + 3.05};
  rect(q, F, 0, len, BELOW, B_EAVE, 0, pal.stone);
  rect(q, F, 0, len, BELOW, 0.55, 0.04, pal.stoneD);
  rustic(q, F, 0, len, 0.55, 4.3, pal, 0.5);
  const double dw = 1.7, sp = 2.85, top = 3.7, y0 = 0.62;
  arch(q, F, sc, dw + 0.12, y0, sp, top + 0.06, 0.015, shade(pal.stone, 0.75));
  rect(q, F, sc - dw / 2, sc + dw / 2, y0, sp, 0.04, pal.door, PLAIN);
  for (int sg : {-1, 1}) {
    rect(q, F, sc + sg * 0.42 - 0.3, sc + sg * 0.42 + 0.3, y0 + 0.25, y0 + 0.95, 0.06, shade(pal.door, 1.25), PLAIN);
    rect(q, F, sc + sg * 0.42 - 0.3, sc + sg * 0.42 + 0.3, y0 + 1.15, sp - 0.2, 0.06, shade(pal.door, 1.25), PLAIN);
  }
  rect(q, F, sc - 0.025, sc + 0.025, y0, sp, 0.07, shade(pal.door, 0.6), PLAIN);
  arch(q, F, sc, dw, sp, sp, top, 0.04, pal.glass, GLASS_T, 8);
  for (int i = 1; i < 6; i++) {
    const double a = PI * i / 6;
    bar(q, at(F, sc, sp, 0.07), at(F, sc - jsCos(a) * dw / 2, sp + jsSin(a) * (top - sp), 0.07), 0.016, {0.9, 0.9, 0.88});
  }
  archBand(q, F, sc, dw, sp, top, 0.32, 0.08, pal.stoneL, 10);
  for (int sg : {-1, 1}) rect(q, F, sc + sg * dw / 2 - (sg > 0 ? 0 : 0.32), sc + sg * dw / 2 + (sg > 0 ? 0.32 : 0), y0, sp, 0.08, pal.stoneL);
  obox(q, F, sc - 0.28, sc + 0.28, top - 0.05, top + 0.55, 0, 0.24, pal.stoneL);
  arch(q, F, sc, 0.5, top + 0.2, top + 0.2, top + 0.5, 0.26, shade(pal.stoneL, 0.95), STONE_T, 6);
  for (int i = 0; i < 4; i++) obox(q, F, sc - 1.45 + i * 0.06, sc + 1.45 - i * 0.06, -0.3, 0.15 * (i + 1), 0, 1.6 - i * 0.38, pal.stoneD);
  for (int sg : {-1, 1}) {
    const double s = sc + sg * 1.25;
    bar(q, at(F, s, 1.05, 1.5), at(F, s, 1.6, 0.05), 0.025, pal.iron);
    bar(q, at(F, s, 0.15, 1.5), at(F, s, 1.05, 1.5), 0.02, pal.iron);
    bar(q, at(F, s, 0.62, 0.3), at(F, s, 1.55, 0.3), 0.02, pal.iron);
  }
  ledge(q, F, sc - 1.35, sc + 1.35, 4.05, 4.3, 0.18, pal.stoneL);
  ledge(q, F, sc - 1.5, sc + 1.5, 4.3, 4.5, 0.34, pal.stoneL);
  arch(q, F, cs[0], 1.45, 0.25, 2.6, 3.32, 0.04, hex("#6b6e6d"), PLAIN, 8);
  archBand(q, F, cs[0], 1.45, 2.6, 3.32, 0.25, 0.06, pal.stoneL, 8);
  rect(q, F, cs[0] - 0.02, cs[0] + 0.02, 0.25, 2.6, 0.06, shade(hex("#6b6e6d"), 0.6), PLAIN);
  window(q, F, cs[2], 2.55, 3.75, mkw(1.2, Head::seg, Bal::grille, 2), pal);
  text(q, F, cs[2], 1.85, 0.04, "SciencesPo", 0.4, {0.36, 0.37, 0.39});
  text(q, F, cs[2], 1.35, 0.04, "1 SAINT-THOMAS", 0.2, {0.36, 0.37, 0.39});
  rect(q, F, sc + 1.05, sc + 1.4, 3.0, 3.3, 0.04, hex("#1f3f86"), PLAIN);
  text(q, F, sc + 1.225, 3.06, 0.06, "1", 0.2, WHITE);
  rect(q, F, 0.45, 2.2, 3.9, 4.35, 0.04, hex("#1f3f86"), PLAIN);
  text(q, F, 1.32, 4.04, 0.06, "PLACE SAINT-THOMAS D'AQUIN", 0.1, WHITE);
  window(q, F, sc, 5.25, 8.3, mkw(1.3, Head::round, Bal::slab, 4), pal);
  flag(q, F, sc + 0.85, 5.55, TRICOLORE, pal);
  for (double s : {cs[0], cs[2]}) window(q, F, s, 5.4, 7.9, mkw(1.15, Head::rect, Bal::none, 4), pal);
  for (double s : cs) window(q, F, s, 9.2, 11.3, mkw(1.1, Head::rect, Bal::none, 3), pal);
  bands(q, F, 0, len, {4.6, 8.75}, pal);
  quoins(q, F, 0, 1, 0, B_EAVE, pal);
  quoins(q, F, len, -1, 0, B_EAVE, pal);
  cornice(q, F, 0, len, B_EAVE, pal, 0.7);
  const double y = B_EAVE + 0.62, w = PED_SPAN;
  arch(q, F, sc, w, y, y, y + PED_RISE, 0.22, pal.stoneL, STONE_T, 12);
  archBand(q, F, sc, w, y, y + PED_RISE, 0.3, 0.42, pal.stone, 12);
  arch(q, F, sc, w * 0.7, y + 0.15, y + 0.15, y + PED_RISE * 0.72, 0.28, shade(pal.stoneL, 0.92), STONE_T, 10);
  const double oy = y + PED_RISE * 0.45, orad = 0.42;
  for (int sgn : {1, -1}) {
    arch(q, F, sc, orad * 2, oy, oy, oy + sgn * orad, 0.33, DARK, GLASS_T, 8);
    archBand(q, F, sc, orad * 2, oy, oy + sgn * orad, sgn * 0.14, 0.36, pal.stoneL, 8);
  }
  for (int i = 0; i < 12; i++) {
    const double a0 = PI * i / 12, a1 = PI * (i + 1) / 12, r = w / 2 + 0.3, h = PED_RISE + 0.3;
    auto p = [&](double a, double d) -> V3 { return at(F, sc - jsCos(a) * r, y + jsSin(a) * h, d); };
    sheet(q, {p(a0, 0.5), p(a1, 0.5), p(a1, -1.8), p(a0, -1.8)}, pal.slate);
  }
  dormer(q, F, 1.5, B_EAVE + 0.62, B_BRIS, B_IB, pal, DKind::oval);
  dormer(q, F, len - 1.5, B_EAVE + 0.62, B_BRIS, B_IB, pal, DKind::oval);
  const double gx0 = PAV_X0 - 4.1, gz = PAV_Z - 0.2;
  box(q, gx0, 1.6, gz, 0.4, 1.6 + 0.3, 0.4, pal.stoneL, STONE_T);
  box(q, gx0, 3.55, gz, 0.48, 0.08, 0.48, pal.stone, STONE_T);
  box(q, gx0, 3.9, gz, 0.26, 0.26, 0.26, pal.stoneL, STONE_T);
  const Face GF = {{gx0 + 0.4, gz}, {1, 0}, {0, 1}};
  for (double s = 0.1; s < PAV_X0 - gx0 - 0.4; s += 0.14) rect(q, GF, s - 0.015, s + 0.015, 0, 2.6 + 0.25 * jsSin(PI * s / (PAV_X0 - gx0 - 0.4)), 0, pal.iron, PLAIN);
  for (double yy : {0.15, 1.2, 2.4}) rect(q, GF, 0, PAV_X0 - gx0 - 0.4, yy - 0.04, yy + 0.04, 0.01, pal.iron, PLAIN);
}

// :518
inline void wings(MeshBuilder& q) {
  const Palette& pal = PB();
  mansard(q, SPINE_W[0], SPINE_W[1] + 0.2, SPINE_W[2], SPINE_W[3], B_EAVE + 0.62, B_BRIS, B_TOP, B_IB, B_IT, pal);
  mansard(q, SPINE_E[0] - 0.2, SPINE_E[1], SPINE_E[2], SPINE_E[3], B_EAVE + 0.62, B_BRIS, B_TOP - 0.02, B_IB, B_IT, pal);
  mansard(q, PLACE_W[0], PLACE_W[1], PLACE_W[2] - 8, PLACE_W[3], B_EAVE + 0.62, B_BRIS, B_TOP + 0.02, B_IB, B_IT, pal);
  mansard(q, EAST_W[0], EAST_W[1], EAST_W[2] - 5, EAST_W[3], B_EAVE + 0.62, B_BRIS, B_TOP + 0.04, B_IB, B_IT, pal);
  mansard(q, EAST_END[0], EAST_END[1], EAST_END[2] - 4, EAST_END[3], B_EAVE + 0.62, B_BRIS, B_TOP + 0.06, B_IB, B_IT, pal);
  const double chim[9][2] = {{-40, 11}, {-24, 11}, {-8, 11}, {10, 8.6}, {26, 8.6}, {-38.4, 30}, {-38.4, 44}, {2.8, 26}, {2.8, 42}};
  for (const auto& c : chim) chimney(q, c[0], c[1], B_TOP, pal, 1.5, 0.75);
  elevation(q, WEST(PLACE_W[0], PAV_Z), PAV_Z - SPINE_W[2], passageProf(), pal, mdorm());
  const double cx0 = SEBASTOPOL[0], cx1 = SEBASTOPOL[1], cz0 = SEBASTOPOL[2], cz1 = SEBASTOPOL[3];
  ElevOpts arcO = mdorm(); arcO.hasArcade = true; arcO.arcade = {2.2, 2.6, 3.7};
  elevation(q, NORTH(cx1, cz0), cx1 - cx0, cloisterProf(), pal, arcO);
  elevation(q, EAST(cx0, cz0), cz1 - cz0, cloisterProf(), pal, arcO);
  elevation(q, WEST(cx1, cz1), cz1 - cz0, cloisterProf(), pal, arcO);
  Prof lowN; lowN.eave = LOW[0][4] - 0.9; lowN.pitch = 3.0; lowN.bands = {4.6};
  lowN.rows = {{0, 0, mkw(0)}, {5.4, 7.6, mkw(1.1, Head::rect, Bal::none, 3)}};
  const Face LN = SOUTH(cx0, cz1);
  { ElevOpts o; o.hasArcade = true; o.arcade = {2.2, 2.6, 3.7}; elevation(q, LN, cx1 - cx0, lowN, pal, o); }
  for (double s = 0.3; s < cx1 - cx0 - 0.2; s += 0.42) obox(q, LN, s - 0.07, s + 0.07, lowN.eave + 0.62, lowN.eave + 1.25, -0.1, 0.1, pal.stoneL);
  obox(q, LN, 0, cx1 - cx0, lowN.eave + 1.25, lowN.eave + 1.42, -0.15, 0.15, pal.stoneL);
  const double cy = floorOver(cx0, cx1, cz0, cz1);
  box(q, (cx0 + cx1) / 2, cy - 1, (cz0 + cz1) / 2, (cx1 - cx0) / 2, 1, (cz1 - cz0) / 2, GRAVEL, STONE_T);
  const double mx = (cx0 + cx1) / 2, mz = (cz0 + cz1) / 2;
  const double AXS[2][2] = {{cx0 + 3.2, mx - 1.6}, {mx + 1.6, cx1 - 3.2}};
  const double AZS[2][2] = {{cz0 + 3.2, mz - 1.3}, {mz + 1.3, cz1 - 3.2}};
  for (const auto& axb : AXS) for (const auto& azb : AZS) {
    const double ax = axb[0], bx = axb[1], az = azb[0], bz = azb[1];
    sheet(q, {V3{ax, cy + 0.08, az}, V3{bx, cy + 0.08, az}, V3{bx, cy + 0.08, bz}, V3{ax, cy + 0.08, bz}}, LAWN, PLAIN);
    const double E[4][4] = {{ax, bx, az, az + 0.4}, {ax, bx, bz - 0.4, bz}, {ax, ax + 0.4, az, bz}, {bx - 0.4, bx, az, bz}};
    for (const auto& e : E) box(q, (e[0] + e[1]) / 2, cy + 0.28, (e[2] + e[3]) / 2, (e[1] - e[0]) / 2, 0.28, (e[3] - e[2]) / 2, BOX_HEDGE, LEAF_T);
  }
  box(q, mx, cy + 1.4, mz, 0.9, 1.4, 0.9, hex("#2f5233"), LEAF_T);
  const double bz0 = BIG_COURT[2];
  const double bz1 = BIG_COURT[3];
  elevation(q, SOUTH(SPINE_W[0], bz1), LOW[1][0] - SPINE_W[0], mansardProf(), pal, mdorm());
  elevation(q, EAST(SW_W[1], SW_W[2]), SW_W[3] - SW_W[2], hippedProf(SW_EAVE), pal);
  elevation(q, NORTH(SW_W[1], SW_W[3]), SW_W[1] - SW_W[0], hippedProf(SW_EAVE), pal);
  elevation(q, NORTH(S_W[1], bz0), S_W[1] - S_W[0], hippedProf(S_EAVE), pal);
  elevation(q, WEST(E_W[0], E_W[3]), E_W[3] - E_W[2], hippedProf(E_EAVE), pal);
  elevation(q, WEST(SW_W[0], SW_W[3]), SW_W[3] - SW_W[2], hippedProf(SW_EAVE), pal);
  elevation(q, NORTH(SPINE_E[1], SPINE_E[3]), SPINE_E[1] - EAST_W[1], mansardProf(), pal, mdorm());
  elevation(q, EAST(EAST_W[1], SPINE_E[3]), EAST_W[3] - SPINE_E[3], mansardProf(), pal, mdorm());
  ElevOpts pl; pl.plain = true;
  elevation(q, EAST(SPINE_E[1], SPINE_E[2]), SPINE_E[3] - SPINE_E[2], mansardProf(), pal, pl);
  elevation(q, SOUTH(S_W[0], S_W[2]), S_W[1] - S_W[0], hippedProf(S_EAVE), pal, pl);
  elevation(q, EAST(E_W[1], E_W[2]), E_W[3] - E_W[2], hippedProf(E_EAVE), pal, pl);
  elevation(q, NORTH(EAST_END[1], EAST_END[3]), EAST_END[1] - EAST_END[0], mansardProf(), pal, pl);
  elevation(q, EAST(EAST_END[1], EAST_END[2]), EAST_END[3] - EAST_END[2], mansardProf(), pal, pl);
  hipped(q, SW_W[0], SW_W[1], SW_W[2], SW_W[3] + 0.0, SW_EAVE + 0.62, SW_RISE, pal);
  hipped(q, S_W[0], S_W[1], S_W[2], S_W[3], S_EAVE + 0.62, S_RISE, pal);
  hipped(q, E_W[0], E_W[1], E_W[2], E_W[3], E_EAVE + 0.62, E_RISE, pal);
  for (const auto& lw : LOW) {
    const double x0 = lw[0], x1 = lw[1], z0 = lw[2], z1 = lw[3], h = lw[4];
    for (const Face& f : {SOUTH(x0, z0), NORTH(x1, z1), EAST(x1, z0), WEST(x0, z1)}) {
      const double l = f.t[0] != 0 ? x1 - x0 : z1 - z0;
      rect(q, f, 0, l, BELOW, h, 0, pal.stone);
      cornice(q, f, 0, l, h - 0.6, pal);
    }
    sheet(q, {V3{x0, h + 0.02, z0}, V3{x1, h + 0.02, z0}, V3{x1, h + 0.02, z1}, V3{x0, h + 0.02, z1}}, pal.zinc);
  }
  const double GZ[2] = {SW_W[3], SPINE_W[2]};
  for (double z : GZ) { box(q, SW_W[0] + 0.1, 1.7, z, 0.45, 1.7 + 0.3, 0.45, pal.stoneL, STONE_T); box(q, SW_W[0] + 0.1, 4.0, z, 0.28, 0.28, 0.28, pal.stoneL, STONE_T); }
  const Face GG = {{SW_W[0] + 0.1, GZ[0] + 0.45}, {0, 1}, {-1, 0}};
  const double gl = GZ[1] - GZ[0] - 0.9;
  for (double s = 0.1; s < gl; s += 0.14) rect(q, GG, s - 0.016, s + 0.016, 0, 2.7, 0, pal.iron, PLAIN);
  for (double yy : {0.15, 1.3, 2.55}) rect(q, GG, 0, gl, yy - 0.04, yy + 0.04, 0.01, pal.iron, PLAIN);
}

// :586
inline void bigCourt(MeshBuilder& q) {
  const Palette& pal = PB();
  const double bx0 = BIG_COURT[0], bx1 = BIG_COURT[1], bz0 = BIG_COURT[2], bz1 = BIG_COURT[3];
  const double cy = floorOver(bx0, bx1, bz0, bz1);
  box(q, (bx0 + bx1) / 2, cy - 1, (bz0 + bz1) / 2, (bx1 - bx0) / 2, 1, (bz1 - bz0) / 2, PAVING, STONE_T);
  const double sx0 = SUNKEN[0], sx1 = SUNKEN[1], sz0 = SUNKEN[2], sz1 = SUNKEN[3];
  const double SKY[2][2] = {{sz0, sz0 + 4.1}, {sz1 - 4.1, sz1}};
  for (const auto& zz : SKY) {
    const double z0 = zz[0], z1 = zz[1];
    box(q, (sx0 + sx1) / 2, cy + 0.25, (z0 + z1) / 2, (sx1 - sx0) / 2, 0.25, (z1 - z0) / 2, {0.4, 0.5, 0.56}, GLASS_T);
    for (double x = sx0 + 1.5; x < sx1; x += 1.5) box(q, x, cy + 0.52, (z0 + z1) / 2, 0.04, 0.03, (z1 - z0) / 2, pal.iron, PLAIN);
  }
  const int n = 5;
  const double w = (sx1 - sx0 - 2) / n;
  for (int i = 0; i < n; i++) {
    const double x = sx0 + 1 + w * (i + 0.5);
    box(q, x, cy + 0.3, (sz0 + sz1) / 2, w * 0.33, 0.3, (sz1 - sz0) / 2 - 4.3, LAWN, LEAF_T);
    for (int k = 0; k < 3; k++) box(q, x + w * 0.5, cy + 0.12 + k * 0.12, (sz0 + sz1) / 2, w * (0.17 - k * 0.04), 0.12 + k * 0.12, (sz1 - sz0) / 2 - 4.3, pal.stoneL, STONE_T);
  }
  for (double x : {sx0, sx1}) box(q, x, cy + 0.45, (sz0 + sz1) / 2, 0.18, 0.45, (sz1 - sz0) / 2, pal.stoneL, STONE_T);
  const size_t pv0 = q.positions.size() / 3;
  const double px0 = PAVILLON[0], px1 = PAVILLON[1], pz0 = PAVILLON[2], pz1 = PAVILLON[3];
  const double* fl = PAVILLON_FLOORS;
  const double top = fl[3];
  const Rgb conc = hex("#e3e0d8"), skin = {0.36, 0.44, 0.5};
  for (int i = 0; i < 3; i++) {
    const double y0 = fl[i] + 0.35, y1 = fl[i + 1];
    for (const Face& f : {SOUTH(px0 + 0.7, pz0 + 0.7), NORTH(px1 - 0.7, pz1 - 0.7), EAST(px1 - 0.7, pz0 + 0.7), WEST(px0 + 0.7, pz1 - 0.7)}) {
      const double len = f.t[0] != 0 ? px1 - px0 - 1.4 : pz1 - pz0 - 1.4;
      rect(q, f, 0, len, y0, y1, 0, skin, GLASS_T);
      for (double s = 0; s <= len + 0.01; s += len / jsRound(len / 1.5)) rect(q, f, s - 0.03, s + 0.03, y0, y1, 0.02, {0.2, 0.22, 0.24}, PLAIN);
      for (double s = len / jsRound(len / 3) / 2; s < len; s += len / jsRound(len / 3)) rect(q, f, s - 0.18, s + 0.18, y0, y1, 0.01, shade(conc, 0.82), CONC_T);
      for (int k = 0; k < 2; k++) { const double s = len * (0.23 + 0.41 * k + 0.07 * i); rect(q, f, s, s + 1.4, y0 + 0.4, y1 - 0.3, 0.12, {0.5, 0.6, 0.66}, GLASS_T); }
    }
  }
  for (int fi = 0; fi < 4; fi++) {
    const double y = fl[fi];
    if (y == 0) { box(q, (px0 + px1) / 2, 0.18, (pz0 + pz1) / 2, (px1 - px0) / 2 + 0.2, 0.18, (pz1 - pz0) / 2 + 0.2, conc, CONC_T); continue; }
    box(q, (px0 + px1) / 2, y + 0.1, (pz0 + pz1) / 2, (px1 - px0) / 2, 0.15, (pz1 - pz0) / 2, conc, CONC_T);
    auto r = [&](double i, double yy) -> std::array<V3, 4> { return {{{px0 + i, yy, pz0 + i}, {px1 - i, yy, pz0 + i}, {px1 - i, yy, pz1 - i}, {px0 + i, yy, pz1 - i}}}; };
    const auto a = r(0, y - 0.05), b = r(0.6, y - 0.4);
    for (int k = 0; k < 4; k++) {
      const int j = (k + 1) % 4;
      const V3 u = {a[j][0] - a[k][0], 0, a[j][2] - a[k][2]};
      const double l = jsHypot({u[0], u[2]});
      const V3 nn = {u[2] / l * 0.5, -0.86, -u[0] / l * 0.5};
      q.quad({a[k], a[j], b[j], b[k]}, nn, UV, shade(conc, 0.85), CONC_T);
    }
  }
  const double rim = 1.4;
  sheet(q, {V3{px0 + rim, top + 0.27, pz0 + rim}, V3{px1 - rim, top + 0.27, pz0 + rim}, V3{px1 - rim, top + 0.27, pz1 - rim}, V3{px0 + rim, top + 0.27, pz1 - rim}}, hex("#d9d4c6"), CONC_T);
  const double RM[4][4] = {{px0, px1, pz0, pz0 + rim}, {px0, px1, pz1 - rim, pz1}, {px0, px0 + rim, pz0 + rim, pz1 - rim}, {px1 - rim, px1, pz0 + rim, pz1 - rim}};
  for (const auto& e : RM) box(q, (e[0] + e[1]) / 2, top + 0.4, (e[2] + e[3]) / 2, (e[1] - e[0]) / 2 - 0.05, 0.2, (e[3] - e[2]) / 2 - 0.05, hex("#6f8f4a"), LEAF_T);
  box(q, px0 - 2.2, 1.3, (pz0 + pz1) / 2, 1.4, 0.06, 2.4, {0.5, 0.58, 0.62}, GLASS_T);
  for (double dz : {-2.2, 2.2}) for (double dx : {-1.25, 1.25}) bar(q, {px0 - 2.2 + dx, 0, (pz0 + pz1) / 2 + dz}, {px0 - 2.2 + dx, 1.25, (pz0 + pz1) / 2 + dz}, 0.04, pal.iron);
  for (size_t i = pv0; i < q.positions.size() / 3; i++) q.positions[i * 3 + 1] += cy - COURT_LIFT;
}

// :655
inline void sciencesPoSaintThomas(MeshBuilder& out, const Fit& fit) {
  seat(out, fit, B_TURN, B_ORIGIN, {(PAV_X0 + PAV_X1) / 2, PAV_Z + 1.8}, [](MeshBuilder& q) { placeFront(q); wings(q); bigCourt(q); }, B_GROVES);
}

}  // namespace scpo_ts
}  // namespace lmt25
}  // namespace geo
