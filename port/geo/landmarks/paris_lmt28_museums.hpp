// lmT28: paris/museums/fondation-louis-vuitton.ts, institut-monde-arabe.ts (over lmT25's shapes kit, paris_lmt25_shapes.hpp).
// Line-by-line; `// file.ts:N` tags. Kit calls are namespace-qualified (S::) so no ADL collisions.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "paris_lmt25_shapes.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt28 {
namespace museums_ts {
namespace S = ::geo::lmt25::shapes_ts;
constexpr double PI = 3.141592653589793;
using XZ = std::array<double, 2>;

// shapes.ts:19
inline Ring l28_plan(const std::vector<XZ>& pts, double sx, double sz) {
  Ring r;
  for (const XZ& p : pts) r.push_back({p[0] * sx, p[1] * sz});
  return r;
}

// ================================================================ fondation-louis-vuitton.ts
namespace flv {
constexpr double REF_hx = 61.1, REF_hz = 28.7;  // :20
inline const std::vector<XZ>& FOOT() {  // :21
  static const std::vector<XZ> v = {{-61.1, 13.5}, {-60.1, 8.1}, {-54.6, 4.5}, {-54.9, -1.2}, {-49.9, -4.7}, {-45.4, -6.9}, {-38.7, -8.5},
    {-33.3, -12.3}, {-25.4, -16.1}, {-19.0, -16.1}, {-10.0, -26.8}, {-5.0, -19.7}, {-3.6, -15.7}, {3.7, -16.3}, {15.0, -19.9}, {19.0, -28.7},
    {35.4, -21.9}, {34.7, -16.9}, {45.6, -10.3}, {57.4, 0.2}, {61.1, 3.4}, {57.5, 9.0}, {48.1, 17.9}, {31.8, 16.4}, {31.1, 10.8}, {22.4, 23.5},
    {12.8, 23.0}, {10.3, 22.4}, {7.0, 17.1}, {3.5, 14.1}, {-6.0, 17.4}, {-40.2, 28.7}, {-48.7, 24.7}, {-53.0, 17.8}, {-58.0, 16.9}};
  return v;
}
struct Sail { double x, z, out, w, y0, y1, tilt0, tilt1, lean, belly, sweep; };  // :27
inline const std::vector<Sail>& SAILS() {  // :39
  static const std::vector<Sail> v = {
    {-54, 6, -85, 30, 8, 24, 2, -3, 10, 3, 6},
    {-34, -11, -155, 36, 9, 25, -2, 4, 10, 3, 7},
    {0, -18, 178, 36, 10, 27, 2, -4, 9, 3, 7},
    {33, -18, 140, 34, 9, 25, -2, 4, 10, 3, 6},
    {53, 4, 85, 28, 8, 23, 2, -3, 10, 3, 5},
    {12, 20, 5, 40, 10, 27, -2, 4, 9, 3, 7},
    {-32, 22, -20, 36, 9, 25, 2, -4, 9, 3, 7},
    {-36, 4, -125, 30, 21, 37, -2, 4, 11, 3, 5},
    {-8, -6, -172, 32, 24, 43, 2, -4, 11, 3, 6},
    {25, -6, 135, 30, 22, 39, -2, 4, 11, 3, 5},
    {30, 11, 40, 28, 21, 36, 2, -3, 10, 3, 5},
    {-4, 12, -10, 34, 25, 46, -2, 4, 11, 3, 6},
  };
  return v;
}
}  // namespace flv

// fondation-louis-vuitton.ts:55
inline void fondationLouisVuitton(MeshBuilder& out, const Fit& fit) {
  const double sx = jsMin(jsMax(fit.hx, 45), 70) / flv::REF_hx;
  const double sz = jsMin(jsMax(fit.hz, 22), 34) / flv::REF_hz;
  const Rgb ductal = hex("#eeeeea");
  const Rgb shadeW = shade(ductal, 0.86);
  const Rgb darkGlass = {0.5, 0.56, 0.6};
  const Rgb sailGlass = {0.86, 0.9, 0.92};
  const Rgb timber = {0.6, 0.5, 0.38};
  const Rgb steel = {0.62, 0.64, 0.64};
  const Rgb green = {0.34, 0.5, 0.3};
  // :66 the iceberg
  const Ring foot = l28_plan(flv::FOOT(), sx, sz);
  S::l25_slab(out, offsetRing(foot, -2.5), 0, 7.5, darkGlass);
  S::l25_slab(out, foot, 7.5, 9.5, ductal);
  const double vols[4][6] = {{-52, -24, -6, 22, 22, 6}, {-28, 12, -14, 16, 26, 7}, {8, 44, -18, 14, 23, 6}, {38, 55, -8, 8, 19, 4}};  // :70
  for (const auto& v : vols) {
    const double x0 = v[0], x1 = v[1], z0 = v[2], z1 = v[3], top = v[4], r = v[5];
    const Ring ring = S::l25_rounded(x0 * sx, x1 * sx, z0 * sz, z1 * sz, r);
    S::l25_slab(out, ring, 9.5, top, ductal);
    S::l25_slab(out, offsetRing(ring, -2.2), top, top + 0.5, green);
    S::l25_slab(out, offsetRing(ring, -0.1), top - 1.2, top - 0.9, shadeW, shadeW, false);
  }
  const double wells[4][5] = {{-38, 7, 8, 7, 30}, {-6, 2, 9, 8, 35}, {24, -2, 8, 7, 31}, {-18, 10, 5, 4, 32}};  // :83
  for (const auto& w : wells) S::l25_slab(out, S::l25_ellipse(w[0] * sx, w[1] * sz, w[2] * sx, w[3] * sz, 14), 9.5, w[4], ductal);
  // :88 the twelve sails
  for (const flv::Sail& s : flv::SAILS()) {
    const double a = (s.out * PI) / 180;
    const double o[2] = {jsSin(a), jsCos(a)};
    const double t[2] = {jsCos(a), -jsSin(a)};
    const double fx = s.x * sx;
    const double fz = s.z * sz;
    auto at = [&](double u, double v) -> V3 {
      const double c = u * 2 - 1;
      const double half = (s.w / 2) * (1 - 0.18 * v);
      const double away = s.lean * v + s.belly * jsSin(PI * v) * (1 - 0.55 * c * c) - s.sweep * c * c;
      const double y = s.y0 + (s.y1 - s.y0) * v + s.tilt0 * c * (1 - v) + s.tilt1 * c * v;
      return {fx + t[0] * half * c + o[0] * away, y, fz + t[1] * half * c + o[1] * away};
    };
    S::sheet(out, at, 7, 4, [&](double, double v) { return shade(sailGlass, 0.94 + 0.08 * v); }, 0.04);
    for (double u : {0.0, 0.25, 0.5, 0.75, 1.0}) {
      for (int k = 0; k < 4; k++) beam(out, at(u, k / 4.0), at(u, (k + 1) / 4.0), 0.12, steel);
    }
    for (double v : {0.0, 0.5, 1.0}) {
      for (int k = 0; k < 4; k++) beam(out, at(k / 4.0, v), at((k + 1) / 4.0, v), 0.12, steel);
    }
    for (double u : {0.3, 0.7}) {
      const V3 p = at(u, 0.55);
      beam(out, p, {fx + t[0] * (u * 2 - 1) * s.w * 0.25, jsMax(9.5, p[1] - 6), fz + t[1] * (u * 2 - 1) * s.w * 0.25}, 0.22, timber);
    }
  }
}

// ================================================================ institut-monde-arabe.ts
namespace ima {
constexpr double FIXED_ = 0;
constexpr double REF_hx = 38.7, REF_hz = 17.6;
inline const std::vector<XZ>& SOUTH() { static const std::vector<XZ> v = {{-26, -17.45}, {38.7, -17.3}, {38.65, -9.6}, {26, -9.4}, {10.7, -9.8}, {10.4, -3.4}, {-26, -5}}; return v; }
inline const std::vector<XZ>& NORTH() {
  static const std::vector<XZ> v = {{-28.6, -1.4}, {10.3, 0}, {10.3, 5.2}, {25.4, 5.7}, {26, -9.4}, {38.65, -9.6}, {36.7, 17.6}, {33, 17.5},
    {23.1, 17.3}, {15.7, 17.1}, {9.4, 16.4}, {2.9, 15.2}, {-1.4, 14.4}, {-8.6, 12.3}, {-10.9, 11.2}, {-14.6, 9.1}, {-16.8, 7.3}};
  return v;
}
constexpr double STOREY = 3.4;
inline const std::array<V2, 4> UV01 = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};
// :40
inline void panelWall(MeshBuilder& out, const P2& a, const P2& b, double y0, double y1, int cols, int rows, const Rgb& panel, const Rgb& steel) {
  const double MOUCHARABIEH = surfaceTag("moucharabieh");
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  const double ux = (b.x - a.x) / L;
  const double uz = (b.z - a.z) / L;
  const V3 n = {uz, 0, -ux};
  auto at = [&](double t, double y, double off) -> V3 { return {a.x + ux * t + n[0] * off, y, a.z + uz * t + n[2] * off}; };
  const double pw = L / cols;
  const double ph = (y1 - y0) / rows;
  for (int i = 0; i < cols; i++) {
    for (int j = 0; j < rows; j++) {
      const double t0 = i * pw;
      const double t1 = t0 + pw;
      const double ya = y0 + j * ph;
      const double yb = ya + ph;
      out.quad({at(t0, ya, 0.06), at(t1, ya, 0.06), at(t1, yb, 0.06), at(t0, yb, 0.06)}, n,
               {V2{(double)i, (double)j}, V2{(double)(i + 1), (double)j}, V2{(double)(i + 1), (double)(j + 1)}, V2{(double)i, (double)(j + 1)}}, panel, MOUCHARABIEH);
    }
  }
  for (int i = 0; i <= cols; i++) beam(out, at(i * pw, y0, 0.03), at(i * pw, y1, 0.03), 0.09, steel);
  for (int j = 0; j <= rows; j++) beam(out, at(0, y0 + j * ph, 0.03), at(L, y0 + j * ph, 0.03), 0.09, steel);
}
}  // namespace ima

// institut-monde-arabe.ts:64
inline void institutMondeArabe(MeshBuilder& out, const Fit& fit) {
  using namespace ima;
  const double GLASS_ = surfaceTag("glass");
  const double sx = jsMin(jsMax(fit.hx, 32), 46) / REF_hx;
  const double sz = jsMin(jsMax(fit.hz, 14), 21) / REF_hz;
  auto P = [&](const std::vector<XZ>& pts) { return l28_plan(pts, sx, sz); };
  const Rgb metal = {0.66, 0.68, 0.7};
  const Rgb steel = {0.5, 0.52, 0.55};
  const Rgb alu = {0.8, 0.82, 0.84};
  const Rgb glass = {0.3, 0.34, 0.38};
  const Rgb printed = {0.66, 0.72, 0.75};
  const Rgb roofC = {0.6, 0.62, 0.62};
  const double H = 31;
  const double HN = 29;
  const double y0 = 3;
  const double yTop = H - 1.5;
  // :81
  const Ring south = S::l25_ccw(P(SOUTH()));
  S::l25_slab(out, south, y0, H, metal, roofC);
  const double setback = 1.5;
  std::vector<XZ> gpts;
  for (size_t i = 0; i < SOUTH().size(); i++) { const XZ& q = SOUTH()[i]; gpts.push_back(i < 2 ? XZ{q[0], q[1] + setback / sz} : q); }
  const Ring ground = S::l25_ccw(P(gpts));
  for (size_t i = 0; i < ground.size(); i++) {
    const P2 a = ground[i];
    const P2 b = ground[(i + 1) % ground.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    out.quad({V3{a.x, 0, a.z}, V3{b.x, 0, b.z}, V3{b.x, y0, b.z}, V3{a.x, y0, a.z}}, {(b.z - a.z) / L, 0, -(b.x - a.x) / L},
             {V2{0, 0}, V2{L / 1.8, 0}, V2{L / 1.8, 1}, V2{0, 1}}, glass, GLASS_);
  }
  const int es[7][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {5, 6}, {6, 0}};
  for (const auto& e : es) {
    const P2 a = south[e[0]];
    const P2 b = south[e[1]];
    if (a.z > -16 * sz || b.z > -16 * sz) continue;
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y0, b.z + setback}, V3{a.x, y0, a.z + setback}}, {0, -1, 0}, UV01, shade(metal, 0.8), FIXED_);
  }
  const Ring north = S::l25_ccw(P(NORTH()));
  S::l25_slab(out, north, 0, HN, printed, roofC);
  {
    TowerFace f;
    f.kind = FaceKind::curtain;
    f.wall = printed;
    f.glass = Rgb{0.64, 0.71, 0.75};
    f.pitch = 1.8;
    f.floor = 3.3;
    f.material = "glass";
    faceBand(out, north, 0, HN, f);
  }
  S::l25_slab(out, north, HN, HN + 1.1, shade(metal, 0.92), roofC, false);
  // :105 the moucharabiehs
  const P2 fa = south[0], fb = south[1];
  panelWall(out, fa, fb, y0, yTop, 24, 10, alu, steel);
  const int faces[3][2] = {{1, 2}, {3, 4}, {5, 6}};
  for (const auto& f : faces) {
    const P2 a = south[f[0]];
    const P2 b = south[f[1]];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    panelWall(out, a, b, y0, yTop, (int)jsMax(1, jsRound(L / 2.7)), 10, alu, steel);
  }
  const double fx0 = fa.x;
  const double fx1 = fb.x;
  const double zf = fa.z;
  for (int i = 1; i < 24; i += 2) prism(out, fx0 + ((fx1 - fx0) * i) / 24, zf + 0.7, 0, y0, 0.32, 10, shade(metal, 0.9), FIXED_);
  for (size_t i = 0; i < north.size(); i++) {  // :123
    const P2 a = north[i];
    const P2 b = north[(i + 1) % north.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 1) continue;
    const double nx = (b.z - a.z) / L;
    const double nz = -(b.x - a.x) / L;
    if (!(nz > 0.3 || (nx > 0.9 && a.x > 30 * sx))) continue;
    panelWall(out, a, b, y0, HN - 1.5, (int)jsMax(1, jsRound(L / 2.7)), 10, alu, steel);
  }
  const double METAL = surfaceTag("metal");  // :134
  out.quad({V3{-38.7 * sx, yTop, zf - 0.1}, V3{fx1, yTop, zf - 0.1}, V3{fx1, H, zf - 0.1}, V3{-38.7 * sx, H, zf - 0.1}}, {0, 0, -1}, UV01, metal, METAL);
  // :137 the library's glazed west end
  const double wx0 = -38.7 * sx;
  const double wx1 = -26 * sx;
  const double wz0 = -17.45 * sz;
  const double wz1 = -5.2 * sz;
  const double tx = (wx0 + wx1) / 2;
  const double tz = (wz0 + wz1) / 2;
  const double core = 2.2;
  const double ramp = 1.6;
  const double well = core + ramp + 0.6;
  const Rgb floorC = shade(metal, 0.85);
  auto rect = [&](double a) -> double {
    const double c = jsCos(a);
    const double s = jsSin(a);
    const double tX = c > 1e-6 ? (wx1 - tx) / c : c < -1e-6 ? (wx0 - tx) / c : INFINITY;
    const double tZ = s > 1e-6 ? (wz1 - tz) / s : s < -1e-6 ? (wz0 - tz) / s : INFINITY;
    return jsMin(tX, tZ);
  };
  for (double y = STOREY; y < H - 1; y += STOREY) {
    S::sheetC(out, [&](double u, double v) -> V3 {
      const double a = u * PI * 2;
      const double r = well + v * (rect(a) - well);
      return {tx + jsCos(a) * r, y, tz + jsSin(a) * r};
    }, 16, 1, floorC, 0.35);
  }
  const P2 outer[3][2] = {{{wx0, wz1}, {wx0, wz0}}, {{wx0, wz0}, {wx1, wz0}}, {{wx1, wz1}, {wx0, wz1}}};  // :163
  for (const auto& ab : outer) {
    const P2 a = ab[0], b = ab[1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double ux = (b.x - a.x) / L;
    const double uz = (b.z - a.z) / L;
    const V3 n = {uz, 0, -ux};
    auto at = [&](double t, double y, double off) -> V3 { return {a.x + ux * t + n[0] * off, y, a.z + uz * t + n[2] * off}; };
    for (double y = STOREY; y < H - 1; y += STOREY) {
      out.quad({at(0, y - 0.5, 0.02), at(L, y - 0.5, 0.02), at(L, y + 0.4, 0.02), at(0, y + 0.4, 0.02)}, n, UV01, shade(metal, 0.7), FIXED_);
      beam(out, at(0, y + 1.9, 0), at(L, y + 1.9, 0), 0.05, steel);
    }
    const double bays = jsMax(1, jsRound(L / 1.75));
    for (int i = 0; i <= (int)bays; i++) beam(out, at((i / bays) * L, 0, 0), at((i / bays) * L, H, 0), i == 0 || i == (int)bays ? 0.18 : 0.07, steel);
    beam(out, at(0, 1.9, 0), at(L, 1.9, 0), 0.05, steel);
    out.quad({at(0, yTop, 0.1), at(L, yTop, 0.1), at(L, H, 0.1), at(0, H, 0.1)}, n, UV01, metal, METAL);
  }
  out.quad({V3{wx0, H, wz0}, V3{wx1, H, wz0}, V3{wx1, H, wz1}, V3{wx0, H, wz1}}, {0, 1, 0}, UV01, roofC, FIXED_);
  out.quad({V3{wx1 - 0.05, 0, wz1}, V3{wx1 - 0.05, 0, wz0}, V3{wx1 - 0.05, H, wz0}, V3{wx1 - 0.05, H, wz1}}, {-1, 0, 0}, UV01, {0.5, 0.5, 0.52}, METAL);
  // :188 the Tour des Livres
  const double STUCCO = surfaceTag("stucco");
  prism(out, tx, tz, 0, H - 0.3, core, 16, {0.92, 0.9, 0.86}, STUCCO);
  const double turns = std::floor((H - 2.4) / STOREY);
  const int seg = 24;
  auto helix = [&](double u, double r, double dy) -> V3 {
    const double a = u * turns * PI * 2;
    return {tx + jsCos(a) * r, 0.6 + u * turns * STOREY + dy, tz + jsSin(a) * r};
  };
  const int nu = (int)turns * seg;
  S::sheetC(out, [&](double u, double v) { return helix(u, core + v * ramp, 0); }, nu, 1, {0.8, 0.7, 0.54}, 0.25);
  S::sheetC(out, [&](double u, double v) { return helix(u, core + ramp, v * 1.0); }, nu, 1, {0.9, 0.9, 0.88}, 0.08, STUCCO);
  const Rgb books[5] = {{0.55, 0.2, 0.16}, {0.2, 0.28, 0.45}, {0.3, 0.4, 0.3}, {0.7, 0.6, 0.42}, {0.42, 0.22, 0.3}};
  S::sheet(out, [&](double u, double v) { return helix(u, core + 0.1, 0.3 + v * 1.9); }, nu, 1,
           [&](double u, double) { return books[(int)std::floor(S::l25_jitter(std::floor(u * turns * seg), 5) * 5)]; }, 0.1);
  // :204 the prow
  P2 tip = north[0];
  for (const P2& p : north) tip = p.x < tip.x ? p : tip;
  prism(out, tip.x + 1.2, tip.z + 0.6, 0, HN, 0.25, 6, metal, FIXED_);
  out.quad({V3{-28 * sx, 0.05, -5 * sz}, V3{10.3 * sx, 0.05, -3.4 * sz}, V3{10.3 * sx, 0.05, 0}, V3{-28 * sx, 0.05, -1.4 * sz}}, {0, 1, 0}, UV01, {0.7, 0.7, 0.68}, surfaceTag("granite"));
}

// ================================================================ quai-branly.ts
namespace qb {
constexpr double FIXED_ = 0;
constexpr double REF_hx = 104.6, REF_hz = 42.6;
inline const std::vector<XZ>& BRIDGE_N() { static const std::vector<XZ> v = {{-104.6, -4.4}, {-99.7, -6.4}, {-74.7, -14.7}, {-57, -18.8}, {-40.9, -22}, {-28.9, -23.6}, {-8.9, -26.3},
  {1, -26.7}, {23.2, -26.8}, {37.1, -26.6}, {44, -26.2}}; return v; }
inline const std::vector<XZ>& BRIDGE_S() { static const std::vector<XZ> v = {{44, 6}, {30.7, 7.2}, {12.1, 4.5}, {-3, 2.3}, {-27.7, -1.2}, {-36, 0.5}, {-42.9, 8.6}, {-56.4, 12},
  {-100.1, 23}, {-104.1, -1.2}}; return v; }
inline const std::vector<XZ>& WEST() { static const std::vector<XZ> v = {{38.9, 2.9}, {44.8, -20.3}, {45.5, -22.8}, {66.6, -20.5}, {67.7, -23.7}, {78.4, -23.3}, {77.9, -21.6},
  {91, -18.7}, {98.9, -17}, {97.3, -11.4}, {80.3, -16.2}, {79, -11.4}, {96, -6.6}, {94.3, -1}, {77.5, -5.6}, {75.5, 1.4}, {92.3, 6.1},
  {91.4, 9.4}, {72.9, 4.2}, {71.9, 7.8}, {87.1, 12.1}, {86, 15.6}, {68.2, 10.6}}; return v; }
inline const std::vector<XZ>& BRANLY() { static const std::vector<XZ> v = {{72.9, -42.6}, {85.3, -39.9}, {85.8, -41.8}, {104.6, -37.4}, {103.2, -32.3}, {99.6, -33.3}, {98.4, -29},
  {102, -28}, {100.1, -21.4}, {92.6, -24.1}, {91, -18.7}, {87.4, -19.4}, {89.2, -25.4}, {81.9, -28}, {82.5, -30}, {70.6, -34.1}}; return v; }
inline const std::vector<XZ>& UNIVERSITE() { static const std::vector<XZ> v = {{25.5, 42.6}, {25, 34.7}, {67.1, 26}, {76.1, 24}, {83.8, 26.1}, {81.9, 32.8}, {80.2, 32.3},
  {79.2, 35.9}, {80.7, 36}, {79.8, 39.1}, {77.7, 39.3}, {55.3, 40.7}, {39.4, 41.7}}; return v; }
inline const std::vector<XZ>& HALL() { static const std::vector<XZ> v = {{61.2, 11.2}, {58.6, 16.5}, {54.1, 22}, {50, 24.4}, {45.3, 25.6}, {40, 25.6}, {35.4, 24.6}, {27.9, 20.8},
  {22.1, 16.6}, {17, 11.2}, {12.1, 4.5}, {30.7, 7.2}, {48.9, 9.4}}; return v; }
inline const std::vector<XZ>& QUAI() { static const std::vector<XZ> v = {{-134, -58.9}, {-122.3, -60.8}, {-104.9, -63.3}, {-85.8, -65.6}, {-72.1, -67.3}, {-52.3, -69}, {-25.7, -69.9},
  {3.2, -69.5}, {18.7, -68.7}, {33.2, -67}, {46.1, -65.5}, {57.5, -64.2}, {68, -62.6}}; return v; }
struct Along { P2 p; double nx, nz; };
// :73
inline Along along(const Ring& line, double s) {
  double left = s;
  for (size_t i = 0; i + 1 < line.size(); i++) {
    const P2 a = line[i];
    const P2 b = line[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (left <= L || i == line.size() - 2) {
      const double t = jsMin(1, left / L);
      const double tx = (b.x - a.x) / L;
      const double tz = (b.z - a.z) / L;
      return {{a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t}, tz, -tx};
    }
    left -= L;
  }
  return {line[0], 0, -1};
}
// :89
inline std::array<double, 2> spanAt(const Ring& ring, double x) {
  std::vector<double> zs;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    if ((a.x - x) * (b.x - x) <= 0 && a.x != b.x) zs.push_back(a.z + ((b.z - a.z) * (x - a.x)) / (b.x - a.x));
  }
  if (zs.empty()) return {0, 0};
  double lo = INFINITY, hi = -INFINITY;
  for (double z : zs) { lo = jsMin(lo, z); hi = jsMax(hi, z); }
  return {lo, hi};
}
inline double length(const Ring& line) {  // :98
  double t = 0;
  for (size_t i = 1; i < line.size(); i++) t = t + jsHypot({line[i].x - line[i - 1].x, line[i].z - line[i - 1].z});
  return t;
}
}  // namespace qb

// quai-branly.ts:100
inline void quaiBranly(MeshBuilder& out, const Fit& fit) {
  using namespace qb;
  const std::array<V2, 4> UV01 = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};
  const double sx = jsMin(jsMax(fit.hx, 85), 125) / REF_hx;
  const double sz = jsMin(jsMax(fit.hz, 34), 52) / REF_hz;
  auto P = [&](const std::vector<XZ>& pts) { return l28_plan(pts, sx, sz); };
  const Rgb body = hex("#5a2a1e");
  const Rgb louvre = hex("#7a3a22");
  const Rgb printed = {0.24, 0.31, 0.27};
  const Rgb glass = {0.5, 0.6, 0.64};
  const Rgb steel = {0.28, 0.28, 0.27};
  const Rgb roofC = {0.42, 0.44, 0.42};
  const Rgb pale = hex("#c9c3b6");
  const double deck0 = 10;
  const double deck1 = 24;
  // :117
  const Ring north = P(BRIDGE_N());
  Ring bridge = north;
  { const Ring bs = P(BRIDGE_S()); bridge.insert(bridge.end(), bs.begin(), bs.end()); }
  S::l25_slab(out, bridge, deck0, deck1, body, roofC);
  capPolygon(out, S::l25_ccw(bridge), deck0, shade(body, 0.7), FIXED_);
  for (size_t i = 0; i + 1 < north.size(); i++) {
    const P2 a = north[i];
    const P2 b = north[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double nx = (b.z - a.z) / L;
    const double nz = -(b.x - a.x) / L;
    const double o = 0.12;
    out.quad({V3{a.x + nx * o, deck0 + 0.6, a.z + nz * o}, V3{b.x + nx * o, deck0 + 0.6, b.z + nz * o}, V3{b.x + nx * o, deck1 - 0.8, b.z + nz * o},
              V3{a.x + nx * o, deck1 - 0.8, a.z + nz * o}}, {nx, 0, nz}, UV01, printed, surfaceTag("glass"));
  }
  Ring south = P(BRIDGE_S());
  south.pop_back();
  const double sLen = qb::length(south);
  for (double s = 0.8; s < sLen; s += 1.5) {
    const Along A = along(south, s);
    boxAlong(out, A.p.x + A.nx * 0.45, (deck0 + deck1) / 2, A.p.z + A.nz * 0.45, 0.08, (deck1 - deck0) / 2 - 0.3, 0.4, jsAtan2(A.nx, A.nz), louvre, FIXED_);
  }
  const Rgb boxes[10] = {hex("#9a3b1c"), hex("#c8691f"), hex("#d1a03a"), hex("#5b3a24"), hex("#7d1f18"), hex("#e0b54a"), hex("#5e6b34"),
                         hex("#3b3330"), hex("#b4502a"), hex("#8c6a3a")};
  const double nLen = qb::length(north);
  double s = 4;
  for (int i = 0; s < nLen - 6; i++) {
    const double w = 3.5 + S::l25_jitter(i, 1) * 5;
    const double h = 4.5 + S::l25_jitter(i, 2) * 5;
    const double d = 2 + S::l25_jitter(i, 3) * 3.2;
    const double y0 = deck0 + 0.6 + S::l25_jitter(i, 4) * (deck1 - deck0 - h - 1.6);
    const Along A = along(north, s + w / 2);
    boxAlong(out, A.p.x + A.nx * (d / 2), y0 + h / 2, A.p.z + A.nz * (d / 2), w / 2, h / 2, d / 2, jsAtan2(A.nx, A.nz), boxes[i % 10], FIXED_);
    boxAlong(out, A.p.x + A.nx * (d + 0.03), y0 + h * 0.55, A.p.z + A.nz * (d + 0.03), w * 0.3, h * 0.25, 0.03, jsAtan2(A.nx, A.nz), {0.15, 0.17, 0.18}, FIXED_);
    s += w + 0.6 + S::l25_jitter(i, 5) * 1.6;
  }
  const Ring oval = S::l25_ellipse(-74.8 * sx, 1.7 * sz, 20 * sx, 12 * sz, 18);
  S::l25_slab(out, oval, deck1, deck1 + 4.5, glass, roofC);
  prism(out, -86 * sx, 4 * sz, 0, deck0, 5.5, 14, shade(body, 0.85), FIXED_);
  for (int i = 0; i < 26; i++) {
    const double t = (i % 13 + 0.5) / 13;
    const double x = (-96 + t * 136) * sx;
    const auto zz = spanAt(bridge, x);
    const double z = zz[0] + (zz[1] - zz[0]) * (i < 13 ? 0.25 : 0.72) + (S::l25_jitter(i, 6) - 0.5) * 3;
    const double lx = (S::l25_jitter(i, 7) - 0.5) * 3;
    const double lz = (S::l25_jitter(i, 8) - 0.5) * 3;
    beam(out, {x + lx, 0, z + lz}, {x - lx * 0.3, deck0, z - lz * 0.3}, 0.22, steel);
  }
  S::l25_slab(out, P({{10, -18}, {40, -20}, {42, 3}, {12, 2}}), 0, 6, glass, shade(glass, 0.8));
  S::l25_slab(out, P(HALL()), 0, 12, shade(body, 0.9), roofC);
  // :172
  const Ring west = P(WEST());
  S::l25_slab(out, west, 0, deck1, body, roofC);
  { TowerFace f; f.kind = FaceKind::curtain; f.wall = shade(body, 0.8); f.glass = Rgb{0.3, 0.36, 0.38}; f.pitch = 2; faceBand(out, west, 0, deck0, f); }
  out.quad({V3{68 * sx, 25.5, -24 * sz}, V3{99 * sx, 22.5, -17 * sz}, V3{92 * sx, 22.5, 10 * sz}, V3{68 * sx, 25.5, 12 * sz}}, {0.1, 1, 0}, UV01, glass, surfaceTag("glass"));
  // :178
  const Ring branly = P(BRANLY());
  S::l25_slab(out, branly, 0, 26, pale, roofC);
  { TowerFace f; f.kind = FaceKind::punched; f.wall = pale; f.glass = Rgb{0.3, 0.34, 0.36}; f.floor = 4.2; f.pitch = 2.6; f.material = "concrete"; faceBand(out, branly, 0, 26, f); }
  const Rgb greens[5] = {{0.22, 0.38, 0.18}, {0.3, 0.46, 0.2}, {0.18, 0.3, 0.16}, {0.36, 0.5, 0.24}, {0.26, 0.42, 0.26}};
  const Ring wall = {branly[branly.size() - 1], branly[0], branly[1], branly[2], branly[3]};
  for (size_t i = 0; i + 1 < wall.size(); i++) {
    const P2 a = wall[i];
    const P2 b = wall[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double nx = tz;
    const double nz = -tx;
    const double cols = jsMax(1, jsRound(L / 3));
    for (int c = 0; c < (int)cols; c++) {
      for (int r = 0; r < 8; r++) {
        const double u0 = (c / cols) * L;
        const double u1 = ((c + 1) / cols) * L;
        const double y0 = 0.6 + r * 3.15;
        const double y1 = y0 + 3.15;
        const double o = 0.35 + S::l25_jitter(c + (double)i * 31, r) * 0.25;
        auto q = [&](double u, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
        out.quad({q(u0, y0), q(u1, y0), q(u1, y1), q(u0, y1)}, {nx, 0, nz}, UV01,
                 greens[(int)std::floor(S::l25_jitter(c + (double)i * 17, r + 3) * 5)], surfaceTag("foliage"));
      }
    }
  }
  // :206
  const Ring univ = P(UNIVERSITE());
  S::l25_slab(out, univ, 0, 22, hex("#8a4a32"), roofC);
  { TowerFace f; f.kind = FaceKind::bands; f.wall = hex("#8a4a32"); f.glass = Rgb{0.3, 0.35, 0.37}; f.floor = 3.7; f.solid = 0.45; f.material = "panel"; faceBand(out, univ, 0, 22, f); }
  // :211-228 the garden's trees inside the model's rectangle (render/landmarks.ts onFootprint)
  {
    static const char* const kinds[4] = {"tree:oak", "tree:beech", "tree:maple", "tree:elm"};
    int k = 0;
    for (double x = -92; x <= 40; x += 11) {
      const double zn = spanAt(bridge, x * sx)[0];
      for (const double d : {7.0, 14.0}) {
        const double z = jsMax(-qb::REF_hz * sz + 1, zn - d - S::l25_jitter(k, 9) * 3);
        PlantReq q; q.x = x * sx + (S::l25_jitter(k, 10) - 0.5) * 4; q.z = z; q.species = kinds[k % 4]; q.h = 9 + S::l25_jitter(k, 11) * 4; q.spin = S::l25_jitter(k, 12) * 6.28;
        out.plants.push_back(q);
        k++;
      }
    }
    for (double x = -88; x <= 4; x += 13) {
      const double zs = spanAt(bridge, x * sx)[1];
      const double z = jsMin(qb::REF_hz * sz - 6, zs + 7 + S::l25_jitter(k, 9) * 8);
      PlantReq q; q.x = x * sx; q.z = z; q.species = kinds[k % 4]; q.h = 10 + S::l25_jitter(k, 11) * 5; q.spin = S::l25_jitter(k, 12) * 6.28;
      out.plants.push_back(q);
      k++;
    }
  }
  // :230 the quai's glass wall
  Ring quai = P(QUAI());
  for (P2& p : quai) p = {p.x, p.z + 1.5};
  const Rgb frit = {0.66, 0.74, 0.76};
  for (size_t i = 0; i + 1 < quai.size(); i++) {
    const P2 a = quai[i];
    const P2 b = quai[i + 1];
    beam(out, {a.x, 11.6, a.z}, {b.x, 11.6, b.z}, 0.4, frit);
    beam(out, {a.x, 12.05, a.z}, {b.x, 12.05, b.z}, 0.08, steel);
    beam(out, {a.x, 0.3, a.z}, {b.x, 0.3, b.z}, 0.12, steel);
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    for (double t = 0; t < L; t += 4) {
      const double x = a.x + ((b.x - a.x) * t) / L;
      const double z = a.z + ((b.z - a.z) * t) / L;
      box(out, x, 6, z, 0.07, 6, 0.07, steel, FIXED_);
    }
  }
}

}  // namespace museums_ts
}  // namespace lmt28
}  // namespace geo
