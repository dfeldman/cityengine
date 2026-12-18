// lmT28 (b): paris/museums/cite-de-la-mode.ts, paris/venues/plenitude-arena.ts (over lmT25's shapes/shell kits).
// Line-by-line; `// file.ts:N` tags. Kit calls are namespace-qualified. plenitude-arena.ts signText is a documented no-op (out.signs side channel).
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "paris_lmt28_museums.hpp"
#include "paris_lmt25_shapes.hpp"
#include "paris_venues_bowl.hpp"
#include "signage.hpp"
#include "models.hpp"
#include "kit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt28 {
namespace b_ts {
namespace S = ::geo::lmt25::shapes_ts;
namespace B = ::geo::bowl_ts;
using museums_ts::XZ;
constexpr double PI = 3.141592653589793;
inline double l28_or(double a, double b) { return (a == 0 || std::isnan(a)) ? b : a; }  // `a || b`

// ================================================================ cite-de-la-mode.ts
namespace cdm {
constexpr double HX = 87.6;
constexpr double HZ = 20.15;
// :24
inline void draw(MeshBuilder& out, double hx, double hz) {
  const Rgb concrete = hex("#c4c5be");
  const Rgb grey = hex("#8c938c");
  const Rgb glass = {0.2, 0.27, 0.3};
  const Rgb lime = hex("#93bb1f");
  const Rgb limeDeep = hex("#6f9a1c");
  const Rgb inside = hex("#b7cf4a");
  const double floor = 5;
  const double H = floor * 4;
  block(out, -hx + 0.4, hx - 0.4, -hz + 2, hz - 0.5, 0, H, glass);
  // :36
  const double nb = jsRound((2 * hx) / 10);
  const double bay = (2 * hx) / nb;
  for (int i = 0; i <= (int)nb; i++) {
    const double x = -hx + i * bay;
    block(out, x - 0.45, x + 0.45, -hz, -hz + 0.9, 0, H, concrete);
    block(out, x - 0.45, x + 0.45, hz - 0.5, hz + 0.1, 0, H, grey);
    block(out, x - 0.3, x + 0.3, -hz + 8, -hz + 8.6, 0, H, concrete);
  }
  for (int f = 1; f <= 4; f++) {
    const double y = f * floor;
    block(out, -hx, hx, -hz, -hz + 2, y - 0.45, y, concrete);
    block(out, -hx, hx, hz - 0.5, hz + 0.05, y - 0.35, y, grey);
    block(out, -hx, -hx + 0.5, -hz, hz, y - 0.35, y, grey);
    block(out, hx - 0.5, hx, -hz, hz, y - 0.35, y, grey);
  }
  for (double x = -hx + bay / 4; x < hx; x += bay / 4) block(out, x - 0.03, x + 0.03, hz - 0.46, hz - 0.4, 0, H, shade(grey, 0.7));
  block(out, -hx + 8, hx - 8, hz - 0.49, hz - 0.46, floor * 3 + 0.3, floor * 3 + 2.1, inside);
  for (double s : {-1.0, 1.0}) {
    for (double z = -hz + 5; z < hz; z += 5) block(out, s * hx - 0.25, s * hx + 0.25, z - 0.25, z + 0.25, 0, H, grey);
  }
  block(out, -hx + 0.4, hx - 0.4, -hz + 1.98, -hz + 2.02, 0, floor - 0.45, {0.15, 0.17, 0.18});
  // :62 the Plug-Over tube
  auto rise = [](double u) { return 1.6 * jsSin(u * PI * 2.7 + 0.4); };
  auto reach = [](double u) { return 3.1 + 1.8 * jsSin(u * PI * 3.3 + 1.2) + 0.9 * jsSin(u * PI * 9.1); };
  auto tube = [&](double u, double v) -> V3 {
    const double a = -1.45 + v * 2.9;
    const double x = (-hx + 2 + u * (2 * hx - 4));
    const double yc = floor * 2.45 + rise(u);
    const double ry = floor * 1.4 + 0.5 * jsSin(u * 19);
    return {x, yc + jsSin(a) * ry, -hz + 0.5 - jsCos(a) * reach(u)};
  };
  S::sheet(out, tube, 42, 5, [&](double u, double v) {
    const double i = std::floor(u * 42);
    const double j = std::floor(v * 5);
    const double r = S::l25_jitter(i, j);
    return r < 0.22 ? limeDeep : shade(lime, 0.94 + S::l25_jitter(i + 3, j + 5) * 0.14);
  }, 0.05);
  for (double u : {0.0, 1.0}) {
    const V3 c = tube(u, 0.5);
    const double s = u == 0 ? -1 : 1;
    S::sheetC(out, [&](double a, double b) -> V3 {
      const V3 p = tube(u, a);
      return {p[0] + s * b * 1.4, p[1] + (c[1] - p[1]) * b, p[2] + (c[2] - p[2]) * b};
    }, 5, 1, limeDeep, 0.05);
  }
  // :88 the roof
  block(out, -hx, hx, -hz, hz, H, H + 0.3, hex("#8f948a"));
  block(out, -hx, hx, -hz, -hz + 0.25, H + 0.3, H + 1.2, {0.42, 0.5, 0.48});
  block(out, -hx, hx, hz - 0.25, hz, H + 0.3, H + 1.2, {0.42, 0.5, 0.48});
  auto hump = [&](double u, double v) -> V3 {
    const double x = -hx * 0.42 + u * hx * 1.05;
    const double z = -hz + 2 + v * (hz * 1.5);
    const double s = jsSin(u * PI);
    return {x, H + 0.3 + (2.6 + 1.2 * jsSin(u * 7)) * s * jsSin(v * PI), z};
  };
  S::sheet(out, hump, 14, 4, [&](double u, double v) { return shade(lime, 0.86 + S::l25_jitter(std::floor(u * 14), std::floor(v * 4)) * 0.22); }, 0.05);
  block(out, hx * 0.72, hx * 0.92, -hz * 0.3, hz * 0.5, H + 0.3, H + 2.6, grey);
}
}  // namespace cdm
inline void citeDeLaMode(MeshBuilder& out, const Fit& fit) { cdm::draw(out, l28_or(fit.hx, cdm::HX), l28_or(fit.hz, cdm::HZ)); }  // cite-de-la-mode.ts:20

// ================================================================ plenitude-arena.ts
namespace pa {
constexpr double HX = 100.7;
constexpr double HZ = 82.5;
inline const Rgb WHITE = {0.9, 0.9, 0.88};
inline const Rgb WHITE_DK = {0.72, 0.73, 0.72};
inline const Rgb SCALE = {0.78, 0.83, 0.87};
inline const Rgb SCALE2 = {0.68, 0.75, 0.82};
inline const Rgb BACK = {0.2, 0.26, 0.32};
inline const Rgb GLASS = {0.15, 0.2, 0.25};
inline const Rgb ROOF = {0.2, 0.22, 0.25};
inline const Rgb ROOF2 = {0.25, 0.27, 0.3};
inline const std::vector<XZ>& WING() { static const std::vector<XZ> v = {{41, 79}, {57, -82}, {95, -78}, {99, -77}, {101, -72}, {81, 7}, {66, 54}, {58, 68}, {48, 77}}; return v; }
// :33
inline void scale(MeshBuilder& out, const P2& c, double tx, double tz, double nx, double nz, double y0, double y1, double w, const Rgb& col, double tag) {
  auto P = [&](double s, double h, double o) -> V3 { return {c.x + tx * s * w / 2 + nx * o, y0 + (y1 - y0) * h, c.z + tz * s * w / 2 + nz * o}; };
  const V3 n = {nx, 0.1, nz};
  const Rgb dk = {col[0] * 0.93, col[1] * 0.93, col[2] * 0.93};
  B::quadN(out, {P(0, 0, 2.1), P(1, 0.3, 2), P(0, 0.3, 2.6), P(0, 0.3, 2.6)}, n, col, tag);
  B::quadN(out, {P(0, 0, 2.1), P(0, 0.3, 2.6), P(-1, 0.3, 2), P(-1, 0.3, 2)}, n, col, tag);
  B::quadN(out, {P(-1, 0.3, 2), P(0, 0.3, 2.6), P(0, 0.75, 1.9), P(-1, 0.75, 1.2)}, n, col, tag);
  B::quadN(out, {P(0, 0.3, 2.6), P(1, 0.3, 2), P(1, 0.75, 1.2), P(0, 0.75, 1.9)}, n, dk, tag);
  B::quadN(out, {P(-1, 0.75, 1.2), P(0, 0.75, 1.9), P(0, 1, 0.5), P(0, 1, 0.5)}, n, col, tag);
  B::quadN(out, {P(0, 0.75, 1.9), P(1, 0.75, 1.2), P(0, 1, 0.5), P(0, 1, 0.5)}, n, dk, tag);
}
inline void pierFoot(MeshBuilder& out, double x, double z, double g, double tag) { box(out, x, g + 3.4, z, 0.35, 3.6, 0.35, WHITE, tag); }  // :134
}  // namespace pa

// plenitude-arena.ts:45
inline void plenitudeArena(MeshBuilder& out, const Fit& fit) {
  using namespace pa;
  const double metal = surfaceTag("metal");
  const double glass = surfaceTag("glass");
  const double conc = surfaceTag("concrete");
  const double sx = fit.hx / HX;
  const double sz = fit.hz / HZ;
  double g = B::groundMid(fit);
  if (fit.groundAt) for (int i = 0; i <= 8; i++) for (int j = 0; j <= 8; j++) {
    g = jsMin(g, fit.groundAt(-HX * sx + ((50 * sx + HX * sx) * i) / 8, -HZ * sz + (2 * HZ * sz * j) / 8));
  }
  const double H = g + jsMin(l28_or(fit.height, 49), 49);
  const double cornice = H - 14;
  const Ring body = S::l25_ccw(S::l25_rounded(-HX * sx, 50 * sx, -HZ * sz, HZ * sz, 26 * jsMin(sx, sz), 5));
  // :59
  S::l25_walls(out, body, g - 0.5, g + 7, GLASS, glass);
  const std::vector<S::Edge> es = S::l25_edgesOf(body);
  for (const S::Edge& e : es) if (e.L > 6) S::row(out, e, g - 0.5, 7.5, 7.5, 1.1, 0.5, WHITE, conc, 0);
  // :64
  S::l25_walls(out, body, g + 7, cornice, BACK, glass);
  const double w = 4.6;
  const double rowsY[4] = {g + 6.2, g + 14.2, g + 22.2, g + 30};
  int col = 0;
  for (const S::Edge& e : es) {
    if (e.nx > 0.7) continue;
    const double n = jsMax(1, jsRound(e.L / w));
    for (int r = 0; r < 3; r++) {
      const double shift = r % 2 ? 0.5 : 0;
      for (int i = 0; i < (int)n; i++) {
        const double t = ((i + shift + 0.0) * e.L) / n + (0.5 * e.L) / n;
        if (t > e.L) continue;
        const P2 c = S::l25_onEdge(e, t, 0);
        scale(out, c, e.tx, e.tz, e.nx, e.nz, rowsY[r], rowsY[r + 1] + 2.6, (e.L / n) * 1.04, (col++ % 3 == 1) ? SCALE2 : SCALE, metal);
      }
    }
  }
  // :84 the cornice and the roof
  auto ringAt = [&](double d) -> Ring { return S::l25_ccw(S::l25_rounded((-HX - d) * sx, (50 + d) * sx, (-HZ - d) * sz, (HZ + d) * sz, jsMax(4, (26 + d)) * jsMin(sx, sz), 5)); };
  auto cst = [](const Rgb& c) -> S::Paint { return [c](int) { return c; }; };
  const Ring lip = ringAt(3);
  S::l25_skirt(out, ringAt(-0.2), cornice - 3, lip, cornice - 0.6, 2, cst(WHITE_DK), conc);
  S::l25_walls(out, lip, cornice - 0.6, cornice + 1.8, WHITE, conc);
  S::l25_skirt(out, lip, cornice + 1.8, ringAt(-3), cornice + 2.2, 1, cst(WHITE), conc);
  S::l25_skirt(out, ringAt(-3), cornice + 2.2, ringAt(-18), H - 4.2, 1, [](int i) { return (i % 2) ? ROOF : ROOF2; }, metal);
  S::l25_skirt(out, ringAt(-18), H - 4.2, ringAt(-21), H - 3.6, 1, cst(WHITE), conc);
  S::l25_skirt(out, ringAt(-21), H - 3.6, ringAt(-45), H, 1, [](int i) { return (i % 2) ? ROOF2 : ROOF; }, metal);
  capPolygon(out, ringAt(-45), H, ROOF, metal);
  // :95 the wing
  const Ring wing = S::l25_ccw(museums_ts::l28_plan(WING(), sx, sz));
  const double wingTop = g + 44;
  S::l25_walls(out, wing, g - 0.5, wingTop, WHITE, conc);
  capPolygon(out, wing, wingTop, WHITE_DK, conc);
  for (const S::Edge& e : S::l25_edgesOf(wing)) {
    if (e.L < 6) continue;
    for (int f = 1; f < 11; f++) S::sheetE(out, e, 0.8, e.L - 0.8, g + f * 4 - 0.4, g + f * 4 + 2, 0.05, GLASS, glass);
  }
  box(out, 48 * sx, (g + cornice) / 2, -10 * sz, 8 * sx, (cornice - g) / 2 + 0.2, 62 * sz, WHITE_DK, conc);
  // :106 the screen over the entrance
  const double zf = -HZ * sz;
  const double x0 = 2 * sx;
  auto P = [&](double x, double y, double o) -> V3 { return {x0 + x, y, zf - o}; };
  const double hw = 15;
  const double y0 = g + 10;
  const double y1 = g + 28;
  B::quadN(out, {P(-hw - 1.2, y0 - 1.2, 5.6), P(hw + 1.2, y0 - 1.2, 5.6), P(hw + 1.2, y1 + 1.2, 3.6), P(-hw - 1.2, y1 + 1.2, 3.6)}, {0, 0.1, -1}, WHITE, conc);
  B::quadN(out, {P(-hw, y0, 5.75), P(hw, y0, 5.75), P(hw, y1, 3.75), P(-hw, y1, 3.75)}, {0, 0.1, -1}, {0.05, 0.06, 0.08}, glass);
  for (double s : {-1.0, 1.0}) B::quadN(out, {P(s * (hw + 1.2), y0 - 1.2, 5.6), P(s * (hw + 1.2), y0 - 1.2, 0), P(s * (hw + 1.2), y1 + 1.2, 0), P(s * (hw + 1.2), y1 + 1.2, 3.6)}, {s, 0, 0}, WHITE_DK, conc);
  B::quadN(out, {P(-hw - 1.2, y0 - 1.2, 5.6), P(hw + 1.2, y0 - 1.2, 5.6), P(hw + 1.2, y0 - 1.2, 0), P(-hw - 1.2, y0 - 1.2, 0)}, {0, -1, 0}, WHITE_DK, conc);
  B::quadN(out, {P(-hw - 1.2, y1 + 1.2, 3.6), P(hw + 1.2, y1 + 1.2, 3.6), P(hw + 1.2, y1 + 1.2, 0), P(-hw - 1.2, y1 + 1.2, 0)}, {0, 1, 0}, WHITE, conc);
  const double xs = x0 - 42 * sx;
  box(out, xs, g + 7.6, zf - 3, 13, 0.9, 3.4, WHITE, conc);
  { SignTextOpts o; o.heading = M_PI; o.lit = true; signText(out, "plenitude arena", xs, g + 10, zf - 5.4, 2.6, Rgb{0.1, 0.62, 0.34}, o); }  // plenitude-arena.ts:130
  for (double s : {-1.0, 1.0}) pierFoot(out, xs + s * 10, zf - 5.6, g, conc);
}

// ================================================================ dome-paris.ts
namespace dp {
inline const Rgb PANEL = {0.74, 0.76, 0.76};
inline const Rgb SEAM = {0.34, 0.36, 0.38};
inline const Rgb WALL = {0.66, 0.68, 0.68};
inline const Rgb RIB = {0.56, 0.58, 0.58};
inline const Rgb DARK = {0.13, 0.15, 0.17};
inline const Rgb ROOF = {0.5, 0.51, 0.5};
inline const Rgb BOARD = {0.08, 0.26, 0.5};
inline const std::vector<XZ>& OUTLINE() {
  static const std::vector<XZ> v = {{20, 35}, {-13, 30}, {-27, 21}, {-31, 23}, {-37, 11}, {-40, -3}, {-35, -19}, {-29, -27}, {-20, -35}, {-18, -31},
    {-11, -34}, {3, -35}, {12, -33}, {19, -29}, {28, -19}, {34, -23}, {39, -12}, {36, -11}, {37, 4}, {40, 5}, {36, 16}, {34, 17}, {29, 14}, {25, 21}, {30, 25}};
  return v;
}
inline const std::vector<V3>& ICO_V() {  // :31
  static const std::vector<V3> v = [] {
    const double a = jsAtan(1.0 / 2);
    std::vector<V3> r = {{0, 1, 0}};
    for (int i = 0; i < 5; i++) r.push_back({jsCos(a) * jsCos((i * 2 * PI) / 5), jsSin(a), jsCos(a) * jsSin((i * 2 * PI) / 5)});
    for (int i = 0; i < 5; i++) r.push_back({jsCos(a) * jsCos(((i + 0.5) * 2 * PI) / 5), -jsSin(a), jsCos(a) * jsSin(((i + 0.5) * 2 * PI) / 5)});
    r.push_back({0, -1, 0});
    return r;
  }();
  return v;
}
inline const std::vector<std::array<int, 3>>& ICO_F() {  // :39
  static const std::vector<std::array<int, 3>> f = [] {
    std::vector<std::array<int, 3>> r;
    for (int i = 0; i < 5; i++) {
      const int j = (i + 1) % 5;
      r.push_back({0, 1 + i, 1 + j});
      r.push_back({1 + i, 6 + i, 1 + j});
      r.push_back({1 + j, 6 + i, 6 + j});
      r.push_back({11, 6 + j, 6 + i});
    }
    return r;
  }();
  return f;
}
inline V3 unit(const V3& p) { const double l = jsHypot({p[0], p[1], p[2]}); return {p[0] / l, p[1] / l, p[2] / l}; }  // :48
using Tri = std::array<V3, 3>;
// :50
inline std::vector<Tri> geodesic(int freq, double cut) {
  std::vector<Tri> tris;
  for (const auto& f : ICO_F()) {
    const V3 A = ICO_V()[f[0]], Bv = ICO_V()[f[1]], C = ICO_V()[f[2]];
    auto at = [&](int i, int j) -> V3 {
      const int k = freq - i - j;
      return (unit)({(A[0] * k + Bv[0] * i + C[0] * j) / freq, (A[1] * k + Bv[1] * i + C[1] * j) / freq, (A[2] * k + Bv[2] * i + C[2] * j) / freq});
    };
    for (int i = 0; i < freq; i++) {
      for (int j = 0; j < freq - i; j++) {
        std::vector<Tri> cand = {Tri{at(i, j), at(i + 1, j), at(i, j + 1)}};
        if (i + j < freq - 1) cand.push_back(Tri{at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)});
        for (const Tri& t : cand) if (jsMax(jsMax(t[0][1], t[1][1]), t[2][1]) > cut) tris.push_back(t);
      }
    }
  }
  return tris;
}
}  // namespace dp

// dome-paris.ts:70
inline void domeParis(MeshBuilder& out, const Fit& fit) {
  using namespace dp;
  const double metal = surfaceTag("metal");
  const double conc = surfaceTag("concrete");
  const double glass = surfaceTag("glass");
  const double g = B::groundMid(fit);
  const double sx = fit.hx / 40;
  const double sz = fit.hz / 35.4;
  const Ring ring = S::l25_ccw(museums_ts::l28_plan(OUTLINE(), sx, sz));
  const double k = jsMin(sx, sz);
  const double baseY = g + 7;
  // :81
  S::l25_walls(out, ring, g - 0.5, baseY + 0.5, WALL, metal);
  capPolygon(out, ring, baseY + 0.5, ROOF, conc);
  for (const S::Edge& e : S::l25_edgesOf(ring)) {
    S::row(out, e, g, baseY - g + 0.4, 1.9, 0.5, 0.05, RIB, metal, 0.4);
    S::row(out, e, g + 4.6, 0.9, 5, 3.6, 0.1, DARK, glass, 1);
  }
  // :88 the geodesic dome
  const double r = 33 * k;
  const double rise = 22 * jsMin(k, 1);
  const double R = (r * r + rise * rise) / (2 * rise);
  const double cx = 0.4 * sx;
  const double cz = -1.8 * sz;
  const double cy = baseY + rise - R;
  const double cut = (baseY - cy) / R;
  prism(out, cx, cz, baseY, baseY + 1.1, r + 0.5, 48, RIB, metal);
  auto P = [&](const V3& u, double f) -> V3 { return {cx + u[0] * R * f, jsMax(cy + u[1] * R * f, baseY), cz + u[2] * R * f}; };
  int n = 0;
  for (const Tri& t : geodesic(14, cut)) {
    const V3 a = t[0], b = t[1], c = t[2];
    const V3 want = (unit)({a[0] + b[0] + c[0], a[1] + b[1] + c[1], a[2] + b[2] + c[2]});
    B::quadN(out, {P(a, 1), P(b, 1), P(c, 1), P(c, 1)}, want, SEAM, metal);
    const V3 m = {(a[0] + b[0] + c[0]) / 3, (a[1] + b[1] + c[1]) / 3, (a[2] + b[2] + c[2]) / 3};
    auto inset = [&](const V3& q) -> V3 { return {m[0] + (q[0] - m[0]) * 0.955, m[1] + (q[1] - m[1]) * 0.955, m[2] + (q[2] - m[2]) * 0.955}; };
    const V3 mid = P((unit)(m), 0.986);
    const double lift = 1.006;
    const V3 A = P(inset(a), lift), Bq = P(inset(b), lift), C = P(inset(c), lift);
    const double tone = 0.95 + S::l25_jitter(n++, 3) * 0.1;
    const Rgb col = {PANEL[0] * tone, PANEL[1] * tone, PANEL[2] * tone};
    B::quadN(out, {A, Bq, mid, mid}, want, col, metal);
    B::quadN(out, {Bq, C, mid, mid}, want, col, metal);
    B::quadN(out, {C, A, mid, mid}, want, col, metal);
  }
  // :116 the entrance boards (signText: documented no-op, out.signs side channel)
  const double zf = -35 * sz;
  for (double x : {-9.0, 9.0}) {
    box(out, x * sx, g + 5.4, zf - 0.3, 8.2, 3.4, 0.2, BOARD, metal);
    signText(out, x < 0 ? "LE DOME DE PARIS" : "PALAIS DES SPORTS", x * sx, g + 5.4, zf - 0.55, 1.1, Rgb{0.95, 0.96, 0.97}, M_PI);  // dome-paris.ts:125
  }
  box(out, 0, g + 1, zf - 0.1, 16, 1.2, 0.1, DARK, glass);
}

}  // namespace b_ts
}  // namespace lmt28
}  // namespace geo
