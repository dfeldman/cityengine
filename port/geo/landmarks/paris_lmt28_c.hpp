// lmT28 (c): paris/venues/vallerey.ts, molitor.ts, coubertin.ts — footprint builders (towerRing(fit)) over lmT25's shell kit.
// Line-by-line; `// file.ts:N` tags. Kit calls are namespace-qualified. signText is a documented no-op (out.signs side channel).
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "paris_lmt28_museums.hpp"
#include "paris_lmt25_shapes.hpp"
#include "paris_venues_bowl.hpp"
#include "signage.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "models.hpp"
#include "kit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt28 {
namespace c_ts {
namespace S = ::geo::lmt25::shapes_ts;
namespace B = ::geo::bowl_ts;
using museums_ts::XZ;
constexpr double PI = 3.141592653589793;
inline S::Paint l28_cst(const Rgb& c) { return [c](int) { return c; }; }

// ================================================================ vallerey.ts
namespace pv {
inline const Rgb BEIGE = {0.74, 0.7, 0.62};
inline const Rgb BEIGE_DK = {0.62, 0.58, 0.51};
inline const Rgb WHITE = {0.9, 0.9, 0.88};
inline const Rgb GLASS = {0.13, 0.22, 0.34};
inline const Rgb VAULT = {0.2, 0.3, 0.4};
inline const Rgb VAULT2 = {0.26, 0.37, 0.47};
inline const Rgb RIM = {0.56, 0.64, 0.6};
inline const Rgb TOWER = {0.63, 0.7, 0.62};
inline const Rgb BLUE = {0.08, 0.17, 0.42};
inline const Rgb ROOF = {0.5, 0.49, 0.46};
}  // namespace pv

// vallerey.ts:32
inline void piscineVallerey(MeshBuilder& out, const Fit& fit) {
  using namespace pv;
  const double conc = surfaceTag("concrete");
  const double glass = surfaceTag("glass");
  const double metal = surfaceTag("metal");
  const double g = B::groundMid(fit);
  const double hx = S::l25_clamp(fit.hx, 12, 32);
  const double hz = S::l25_clamp(fit.hz, 20, 48);
  const Ring ring = towerRing(fit);
  const double H = g + 13;
  // :42
  S::l25_walls(out, ring, g - 0.5, H, BEIGE, conc);
  capPolygon(out, ring, H, ROOF, conc);
  for (const S::Edge& e : S::l25_edgesOf(ring)) {
    if (e.L < 3) continue;
    S::sheetE(out, e, 0, e.L, H - 0.7, H, 0.14, BEIGE_DK, conc);
    if (e.L > 9) {
      S::sheetE(out, e, 1, e.L - 1, g + 5, g + 10, 0.05, GLASS, glass);
      S::row(out, e, g + 5, 5, 3, 0.2, 0.1, BEIGE_DK, metal, 1);
    }
  }
  // :55 the glass vault
  const double R = hx * 0.62;
  const double rise = 8;
  const double spring = H + 0.6;
  const double z0 = -hz * 0.74;
  const double z1 = hz * 0.7;
  auto at = [&](double a, double z, double dr) -> V3 { return {jsCos(a) * (R + dr), spring + (jsSin(a) * rise * (R + dr)) / R, z}; };
  const int seg = 14;
  const int bays = 13;
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * PI;
    const double a1 = ((double)(i + 1) / seg) * PI;
    const V3 n = {jsCos((a0 + a1) / 2), jsSin((a0 + a1) / 2), 0};
    B::quadN(out, {at(a0, z0, 0), at(a1, z0, 0), at(a1, z1, 0), at(a0, z1, 0)}, n, (i % 2) ? VAULT : VAULT2, glass);
    const double zs[2][2] = {{z0, -1}, {z1, 1}};
    for (const auto& zz : zs) {
      const double z = zz[0], s = zz[1];
      B::quadN(out, {V3{0, spring, z}, at(a0, z, 0), at(a1, z, 0), at(a1, z, 0)}, {0, 0, s}, GLASS, glass);
      strut(out, {0, spring, z + s * 0.1}, at(a0, z + s * 0.1, 0), 0.18, 0.18, RIM, metal, false);
    }
  }
  for (int b = 0; b <= bays; b++) {
    const double z = z0 + ((z1 - z0) * b) / bays;
    for (int i = 0; i < seg; i++) {
      const double a0 = ((double)i / seg) * PI;
      const double a1 = ((double)(i + 1) / seg) * PI;
      strut(out, at(a0, z, 0.1), at(a1, z, 0.1), 0.22, 0.22, RIM, metal, false);
    }
  }
  for (int i = 1; i < seg; i += 2) strut(out, at(((double)i / seg) * PI, z0, 0.12), at(((double)i / seg) * PI, z1, 0.12), 0.14, 0.14, RIM, metal, false);
  for (double z : {z0, z1}) {
    for (int i = 0; i < seg; i++) {
      const double a0 = ((double)i / seg) * PI;
      const double a1 = ((double)(i + 1) / seg) * PI;
      strut(out, at(a0, z, 0.5), at(a1, z, 0.5), 1.1, 0.9, RIM, metal, false);
    }
  }
  for (double s : {-1.0, 1.0}) box(out, s * R, H + 0.3, (z0 + z1) / 2, 0.9, 0.8, (z1 - z0) / 2 + 0.5, RIM, metal);
  // :95 the entrance
  const double zf = -hz;
  const double bw = hx * 0.42;
  box(out, 0, g + 5.2, zf - 0.05, bw, 5.8, 0.05, GLASS, glass);
  for (int i = 0; i <= 8; i++) box(out, -bw + (2 * bw * i) / 8, g + 5.2, zf - 0.14, 0.1, 5.8, 0.06, WHITE, metal);
  for (double y : {g + 3.4, g + 7}) box(out, 0, y, zf - 0.14, bw, 0.08, 0.06, WHITE, metal);
  for (double s : {-1.0, 1.0}) {
    prism(out, s * (bw + 1.1), zf - 1.8, g - 0.5, H - 2.2, 1.45, 16, WHITE, conc);
    box(out, s * (bw + 4.2), g + 5.6, zf - 0.8, 2.4, 6.1, 0.8, BEIGE, conc);
  }
  box(out, 0, H - 1.1, zf - 2, bw + 6.6, 1.2, 2, BEIGE, conc);
  box(out, 0, g + 3.7, zf - 0.28, bw - 0.4, 0.55, 0.1, WHITE, conc);
  signText(out, "PISCINE GEORGES VALLEREY", 0, g + 3.7, zf - 0.4, 0.62, Rgb{0.08, 0.14, 0.32}, M_PI);  // vallerey.ts:106
  box(out, 0, g + 1.5, zf - 0.2, bw - 0.6, 1.9, 0.08, BLUE, metal);
  // :111 the tower
  const double tx = hx * 0.76;
  const double tz = -hz + 7;
  prism(out, tx, tz, g - 0.5, g + 2.6, 7.4, 8, BLUE, metal);
  prism(out, tx, tz, g + 2.6, g + 21, 7.2, 8, TOWER, metal);
  prism(out, tx, tz, g + 21, g + 21.5, 6.8, 8, RIM, metal);
  prism(out, tx, tz, g + 21.5, g + 22.2, 3.5, 8, ROOF, conc);
  struct RC { double r; Rgb c; double z; };
  for (const RC& rc : {RC{2.5, WHITE, 0.08}, RC{2, GLASS, 0.14}}) {
    const int m = 16;
    for (int i = 0; i < m; i++) {
      const double a0 = ((double)i / m) * PI * 2;
      const double a1 = ((double)(i + 1) / m) * PI * 2;
      const double y = g + 5.4;
      const double zw = tz - 7.2 * jsCos(PI / 8) - rc.z;
      B::quadN(out, {V3{tx, y, zw}, V3{tx + jsCos(a0) * rc.r, y + jsSin(a0) * rc.r, zw}, V3{tx + jsCos(a1) * rc.r, y + jsSin(a1) * rc.r, zw}, V3{tx + jsCos(a1) * rc.r, y + jsSin(a1) * rc.r, zw}}, {0, 0, -1}, rc.c, glass);
    }
  }
  box(out, hx * 0.86, g + 10, -hz + 26, hx * 0.16, 10, 9, GLASS, glass);
}

// ================================================================ molitor.ts
namespace pm {
constexpr double HX = 73.1;
constexpr double HZ = 27.8;
inline const std::vector<XZ>& COURT() { static const std::vector<XZ> v = {{-58, -10}, {-40, 16}, {-33, 18}, {10, 3}, {7, -18}, {-54, -18}}; return v; }
inline const Rgb YELLOW = {0.93, 0.68, 0.17};
inline const Rgb YELLOW_DK = {0.82, 0.58, 0.14};
inline const Rgb BROWN = {0.2, 0.15, 0.12};
inline const Rgb GLASS = {0.16, 0.2, 0.24};
inline const Rgb WHITE = {0.93, 0.93, 0.9};
inline const Rgb CABIN = {0.1, 0.42, 0.66};
inline const Rgb DECK = {0.83, 0.8, 0.72};
inline const Rgb WATER = {0.18, 0.66, 0.74};
inline const Rgb WATER2 = {0.22, 0.72, 0.78};
inline const Rgb ROOF = {0.56, 0.54, 0.5};
inline const Rgb GLAZE = {0.56, 0.72, 0.78};
}  // namespace pm

// molitor.ts:37
inline void piscineMolitor(MeshBuilder& out, const Fit& fit) {
  using namespace pm;
  const double stucco = surfaceTag("stucco");
  const double conc = surfaceTag("concrete");
  const double glass = surfaceTag("glass");
  const double metal = surfaceTag("metal");
  const double sx = fit.hx / HX;
  const double sz = fit.hz / HZ;
  const double g = B::groundMid(fit);
  const double H = g + S::l25_clamp(fit.height, 10, 15);
  const Ring ring = towerRing(fit);
  const Ring court = S::l25_ccw(museums_ts::l28_plan(COURT(), sx, sz));
  const int levels = 3;
  const double fl = (H - g) / levels;
  // :52
  S::l25_walls(out, ring, g - 0.5, H, YELLOW, stucco);
  for (const S::Edge& e : S::l25_edgesOf(ring)) {
    if (e.L < 5) continue;
    S::sheetE(out, e, 0.1, e.L - 0.1, g + fl - 0.5, g + fl + 0.15, 0.35, BROWN, conc);
    S::sheetE(out, e, 0.1, e.L - 0.1, H - 0.5, H + 0.3, 0.45, BROWN, conc);
    S::row(out, e, g + 1, fl - 2, 3.8, 2.2, 0.06, GLASS, glass, 1.5);
    for (int l = 1; l < levels; l++) {
      S::row(out, e, g + l * fl + 0.8, fl - 1.9, 3.8, 2, 0.06, GLASS, glass, 1.5);
      S::row(out, e, g + l * fl + 0.64, 0.16, 3.8, 2.4, 0.12, YELLOW_DK, stucco, 1.5);
    }
  }
  const Ring inside(court.rbegin(), court.rend());
  capPolygonWithHoles(out, {ring, inside}, H, ROOF, conc);
  // :70 the courtyard's cabins and galleries
  S::l25_walls(out, inside, g - 0.5, H, WHITE, stucco);
  for (const S::Edge& e : S::l25_edgesOf(inside)) {
    for (int l = 0; l < levels; l++) {
      const double y = g + l * fl;
      S::row(out, e, y + 0.2, fl - 1.1, 2.1, 1.4, 0.06, CABIN, conc, 0.6);
      if (l > 0) {
        S::sheetE(out, e, 0.4, e.L - 0.4, y - 0.14, y + 0.08, 1.9, WHITE, conc);
        B::quadN(out, {V3{e.a.x + e.nx * 1.9, y + 0.08, e.a.z + e.nz * 1.9}, V3{e.b.x + e.nx * 1.9, y + 0.08, e.b.z + e.nz * 1.9}, V3{e.b.x, y + 0.08, e.b.z}, V3{e.a.x, y + 0.08, e.a.z}}, {0, 1, 0}, DECK, conc);
        S::sheetE(out, e, 0.4, e.L - 0.4, y + 0.12, y + 1.05, 1.95, WHITE, conc);
        S::row(out, e, y - 0.14, 0.22, 4.2, 0.4, 1.0, WHITE, conc, 0.6);
      }
    }
    S::sheetE(out, e, 0, e.L, H - 0.1, H + 0.9, 0.04, WHITE, conc);
  }
  // :88 the pool
  capPolygonWithHoles(out, {court}, g + 0.2, DECK, conc);
  const double x0 = -48 * sx;
  const double x1 = -2 * sx;
  const double z0 = -14 * sz;
  const double z1 = 6 * sz;
  auto flat = [&](double a, double b, double c, double d, double y, const Rgb& col, double tag) { B::quadN(out, {V3{a, y, c}, V3{b, y, c}, V3{b, y, d}, V3{a, y, d}}, {0, 1, 0}, col, tag); };
  flat(x0 - 1, x1 + 1, z0 - 1, z1 + 1, g + 0.26, WHITE, conc);
  flat(x0, x1, z0, z1, g + 0.3, WATER, glass);
  flat(x0, x0 + (x1 - x0) * 0.32, z0, z1, g + 0.32, WATER2, glass);
  for (int i = 0; i < 12; i++) {
    const double x = x0 + ((x1 - x0) * (i + 0.5)) / 12;
    box(out, x, g + 0.5, z0 - 2.4, 0.4, 0.14, 0.95, WHITE, conc);
  }
  // :103 the winter pool's glass roof
  const double rx0 = 16 * sx;
  const double rx1 = 50 * sx;
  const double rz0 = -21 * sz;
  const double rz1 = -1 * sz;
  const double ridge = H + 4;
  const double zm = (rz0 + rz1) / 2;
  box(out, (rx0 + rx1) / 2, H + 0.45, zm, (rx1 - rx0) / 2 + 0.5, 0.45, (rz1 - rz0) / 2 + 0.5, WHITE, conc);
  const double zes[2][2] = {{rz0, -1}, {rz1, 1}};
  for (const auto& zs : zes) {
    const double zEdge = zs[0], s = zs[1];
    B::quadN(out, {V3{rx0, H + 0.9, zEdge}, V3{rx1, H + 0.9, zEdge}, V3{rx1, ridge, zm}, V3{rx0, ridge, zm}}, {0, 0.7, s}, GLAZE, glass);
    for (int i = 0; i <= 12; i++) {
      const double x = rx0 + ((rx1 - rx0) * i) / 12;
      B::quadN(out, {V3{x - 0.1, H + 0.95, zEdge}, V3{x + 0.1, H + 0.95, zEdge}, V3{x + 0.1, ridge + 0.05, zm}, V3{x - 0.1, ridge + 0.05, zm}}, {0, 0.7, s}, WHITE, metal);
    }
  }
  for (double x : {rx0, rx1}) B::quadN(out, {V3{x, H + 0.9, rz0}, V3{x, H + 0.9, rz1}, V3{x, ridge, zm}, V3{x, ridge, zm}}, {x == rx0 ? -1.0 : 1.0, 0, 0}, GLAZE, glass);
  box(out, (rx0 + rx1) / 2, ridge + 0.1, zm, (rx1 - rx0) / 2, 0.15, 0.2, WHITE, metal);
  // :120 the entrance block
  const double bx0 = -HX * sx;
  const double bx1 = -58 * sx;
  const double bz0 = -25 * sz;
  const double bz1 = -10 * sz;
  const double bTop = H + 3;
  const double bm = (bx0 + bx1) / 2;
  const double zb = (bz0 + bz1) / 2;
  box(out, bm, (g + bTop) / 2, zb, (bx1 - bx0) / 2, (bTop - g) / 2 + 0.5, (bz1 - bz0) / 2, YELLOW, stucco);
  box(out, bm, bTop + 0.2, zb, (bx1 - bx0) / 2 + 0.35, 0.3, (bz1 - bz0) / 2 + 0.35, BROWN, conc);
  box(out, bm, bTop + 0.54, zb, (bx1 - bx0) / 2 - 0.3, 0.05, (bz1 - bz0) / 2 - 0.3, ROOF, conc);
  const double fx = bx0 - 0.08;
  box(out, fx, g + 8.8, zb + 3 * sz, 0.05, 4, 1.5, GLASS, glass);
  box(out, bx0 - 1.3, g + fl - 0.2, zb, 1.3, 0.3, (bz1 - bz0) / 2, BROWN, conc);
  box(out, fx, g + 1.7, zb, 0.05, 1.8, 2.2, GLASS, glass);
  signText(out, "MOLITOR", fx - 0.12, bTop - 2.2, zb - 2.2 * sz, 1.9, BROWN, -M_PI / 2);  // molitor.ts:141
}

// ================================================================ coubertin.ts
namespace sc {
inline const Rgb BRICK = {0.58, 0.24, 0.16};
inline const Rgb BRICK_DK = {0.48, 0.2, 0.14};
inline const Rgb CREAM = {0.82, 0.78, 0.68};
inline const Rgb EAVE = {0.85, 0.84, 0.8};
inline const Rgb SOFFIT = {0.6, 0.57, 0.5};
inline const Rgb ROOF = {0.44, 0.45, 0.46};
inline const Rgb DARK = {0.13, 0.15, 0.17};
inline const Rgb GLASS = {0.24, 0.32, 0.38};
inline const Rgb SILVER = {0.76, 0.78, 0.8};
inline const Rgb STONE = {0.8, 0.76, 0.66};
inline const Rgb RIM = {0.6, 0.62, 0.64};
}  // namespace sc

// coubertin.ts:33
inline void stadeCoubertin(MeshBuilder& out, const Fit& fit) {
  using namespace sc;
  const double brick = surfaceTag("brick");
  const double conc = surfaceTag("concrete");
  const double glass = surfaceTag("glass");
  const double metal = surfaceTag("metal");
  const Ring ring = towerRing(fit);
  const double g = B::groundMid(fit);
  const double H = g + S::l25_clamp(fit.height, 14, 24);
  const std::vector<S::Edge> es = S::l25_edgesOf(ring);
  // :43
  S::l25_walls(out, ring, g - 0.5, H - 0.8, CREAM, conc);
  const Ring plinth = offsetRing(ring, 0.3);
  S::l25_walls(out, plinth, g - 0.5, g + 3.8, BRICK_DK, brick);
  S::l25_skirt(out, plinth, g + 3.8, ring, g + 3.8, 1, l28_cst(BRICK_DK), brick);
  int front = -1;
  for (int i = 0; i < (int)es.size(); i++) if (es[i].nz < -0.45 && (front < 0 || es[i].L > es[front].L)) front = i;
  // :52
  for (int i = 0; i < (int)es.size(); i++) {
    const S::Edge& e = es[i];
    if (e.L < 7) continue;
    const double n = jsMax(1, jsRound(e.L / 6.6));
    const double bay = e.L / n;
    const bool isBox = i == front;
    for (int k = 0; k <= (int)n; k++) {
      const double t = k * bay;
      if (t < 0.9 || t > e.L - 0.9) continue;
      S::l25_pier(out, e, t, 1.7, 1.4, g - 0.5, H - 0.8, (k % 2) ? BRICK : BRICK_DK, brick);
    }
    for (int k = 0; k < (int)n; k++) {
      const double t = (k + 0.5) * bay;
      const bool inBox = isBox && k >= n * 0.3 && k < n * 0.7;
      if (inBox) {
        S::sheetE(out, e, t - bay / 2 + 0.85, t + bay / 2 - 0.85, g + 0.1, H - 2.4, 0.42, GLASS, glass);
        for (double y : {g + 4.4, g + 8.8, g + 13}) S::sheetE(out, e, t - bay / 2 + 0.85, t + bay / 2 - 0.85, y, y + 0.28, 0.46, SILVER, metal);
      } else {
        S::sheetE(out, e, t - 1.1, t + 1.1, g + 1.2, g + 2.8, 0.34, DARK, glass);
        S::sheetE(out, e, t - 1.6, t + 1.6, g + 0.95, g + 1.15, 0.36, STONE);
      }
    }
    if (isBox) {
      const double mid = e.L / 2;
      S::sheetE(out, e, mid - 7, mid + 7, g + 3.2, g + 3.7, 2.8, SILVER, metal);
      for (double t : {e.L * 0.28, e.L * 0.72}) {
        S::l25_pier(out, e, t, 6, 1.9, g - 0.5, H - 0.8, BRICK, brick);
        for (int p = 0; p < 5; p++) {
          const double y = g + 6.2 + p * 2.3;
          S::sheetE(out, e, t - 1.2, t + 1.2, y, y + 1.9, 1.94, STONE);
          S::sheetE(out, e, t - 0.6, t + 0.6, y + 0.4, y + 1.5, 1.97, {0.66, 0.62, 0.53});
        }
      }
    }
  }
  // :88 the eave and the roof
  const Ring eave = offsetRing(ring, 3.2);
  S::l25_skirt(out, ring, H - 1.6, eave, H - 0.5, 2, l28_cst(SOFFIT), conc);
  S::l25_walls(out, eave, H - 0.5, H + 0.6, EAVE, conc);
  capPolygon(out, eave, H + 0.6, ROOF, conc);
  roof(out, -fit.hx * 0.5, fit.hx * 0.5, -fit.hz * 0.5, fit.hz * 0.5, H + 0.6, 2.2, fit.hx * 0.3, fit.hz * 0.3, ROOF);
  // :95 the corner drums
  const Ring rc = S::l25_reflexCorners(ring, 12);
  for (size_t ci = 0; ci < rc.size() && ci < 3; ci++) {
    const P2 c = rc[ci];
    const double r = 5.2;
    prism(out, c.x, c.z, g - 0.5, H + 6, r, 20, SILVER, metal);
    prism(out, c.x, c.z, H + 6, H + 6.5, r + 0.2, 20, RIM, metal);
    for (int k = 0; k < 20; k++) {
      const double a = ((double)k / 20) * PI * 2;
      const double x = c.x + jsSin(a) * (r + 0.02);
      const double z = c.z + jsCos(a) * (r + 0.02);
      const S::Edge e = {{x - jsCos(a) * 0.1, z + jsSin(a) * 0.1}, {x, z}, 0.2, jsCos(a), -jsSin(a), jsSin(a), jsCos(a)};
      S::sheetE(out, e, -0.08, 0.08, g, H + 6, 0.06, k % 5 == 2 ? DARK : Rgb{0.62, 0.64, 0.67}, metal);
    }
  }
}

}  // namespace c_ts
}  // namespace lmt28
}  // namespace geo
