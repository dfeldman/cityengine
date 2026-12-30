// landmarks/paris/versailles/chateau.ts + plan.ts — the Chateau de Versailles: OSM's plan round seven courts extruded to one cornice, balustrade
// trophies, the Chapelle royale, the Opera royal, the Cour de Marbre and the garden fronts' avant-corps. Complete line-by-line port;
// `// chateau.ts:N` / `// plan.ts:N` tags. Names live in geo::chateau_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace chateau_ts {

using namespace palaces;

// plan.ts:9-10
constexpr double HX = 211.5, HZ = 74.7;

// plan.ts:13 the outline, round every wing
inline const Ring& OUTLINE() {
  static const Ring R = pts({-51.1, 72.2, -51.9, 34.7, -50.5, 33.9, -51.7, 17.9, -49.4, 5.9, -49.9, -12.6, -84.2, -11.7, -85.1, -13.2, -128.7, -13.7, -129.6, -12.3, -144.4, -12.5, -145.8, -14.0, -187.4, -14.5, -187.3, -12.4, -211.5, -12.4, -209.8, -73.1, -193.3, -73.0, -193.0, -71.4, -61.5, -71.9, -63.2, -26.7, -44.9, -26.7, -44.4, -55.0, -48.2, -55.0, -48.2, -58.1, -50.3, -58.1, -50.4, -70.3, -44.6, -71.8, -44.6, -74.7, -33.2, -74.6, -33.2, -71.7, -29.0, -70.4, -29.5, -54.9, -32.9, -54.9, -33.8, -17.6, -30.5, -17.6, -30.8, -7.3, -19.9, -7.2, -20.5, 17.8, -12.9, 18.0, -13.4, 47.6, 9.9, 47.7, 10.6, 18.6, 18.5, 18.8, 19.1, -6.9, 28.7, -6.8, 28.9, -15.3, 31.8, -15.2, 31.9, -18.8, 29.0, -18.9, 31.2, -54.6, 29.7, -54.6, 30.0, -68.1, 31.8, -68.0, 31.9, -71.1, 34.3, -71.1, 34.4, -73.2, 49.0, -72.9, 50.5, -67.5, 52.9, -67.5, 52.5, -54.5, 50.1, -54.5, 49.5, -31.7, 84.4, -30.0, 121.3, -29.3, 121.9, -53.4, 84.9, -54.0, 85.3, -63.5, 87.6, -63.4, 87.9, -68.9, 179.5, -67.6, 179.6, -74.5, 206.9, -73.9, 206.8, -66.6, 211.5, -66.5, 211.0, -29.4, 206.9, -29.4, 206.6, -7.5, 183.9, -7.5, 183.8, -9.5, 143.2, -10.3, 143.0, -8.5, 124.7, -8.8, 124.5, -10.5, 63.6, -10.6, 63.3, -12.4, 51.1, -12.1, 51.2, -0.7, 49.1, -0.6, 49.2, 10.5, 51.3, 10.4, 50.8, 20.7, 52.2, 21.9, 52.0, 28.8, 50.2, 31.4, 50.3, 37.1, 51.8, 37.4, 49.5, 73.9, -30.6, 72.6, -30.6, 74.0, -39.9, 73.9, -39.9, 72.4});
  return R;
}
// plan.ts:36 the seven courts OSM draws as inner rings
inline const std::vector<Ring>& COURTS() {
  static const std::vector<Ring> R = {
    pts({-34.1, 54.4, -27.2, 54.5, -27.1, 49.5, -23.9, 49.5, -23.8, 42.4, -33.9, 42.2}),
    pts({-34.4, 32.0, -24.7, 32.1, -24.6, 24.2, -34.3, 24.0}),
    pts({25.9, 53.9, 33.8, 54.0, 34.0, 44.2, 26.1, 44.1}),
    pts({-192.0, -38.8, -161.6, -38.5, -161.2, -59.0, -172.9, -59.1, -173.3, -49.9, -187.8, -49.8, -187.3, -58.8, -191.8, -59.0}),
    pts({26.6, 33.3, 32.0, 33.4, 32.1, 24.9, 26.7, 24.8}),
    pts({-109.1, -37.5, -86.8, -37.1, -86.5, -56.3, -108.7, -56.7}),
    pts({146.0, -28.1, 174.8, -27.8, 175.1, -52.5, 146.4, -52.9})};
  return R;
}

// chateau.ts:15-48 tunables
constexpr double EAVES = 20, RISE = 2.4;
struct Wing { double x0, x1, z0, z1, eaves, ridge; };
constexpr Wing CHAPEL = {28, 57, -74, 2, 24, 32};
constexpr Wing OPERA = {186, 199, -69, -21, 24, 33};
constexpr double BALUSTER_H = 1.1;
struct MarbreT { double x0, x1, z0, z1, wing, back, step, rise; };
constexpr MarbreT MARBRE = {-12.9, 9.9, 18, 47.6, 17.7, 5, 1.5, 0.9};
constexpr double MANSARD_H1 = 3.2, MANSARD_H2 = 1.2;
constexpr const char* BRICK = "#9c4a36";
struct Avant { double plane, t, w; };
constexpr Avant AVANTS[7] = {{72.6, -1.5, 14}, {72.6, -38, 10}, {72.6, 35, 10}, {-12.4, -130, 12}, {-12.4, -185, 10}, {-12.4, 130, 12}, {-12.4, 185, 10}};
constexpr double COLUMN_R = 0.55;
constexpr int APSE_SIDES = 14;
constexpr double TROPHY_STEP = 7.2;
constexpr double WIN_MARGIN = 3, APSE_WIN_FILL = 0.55;
constexpr double GILT_TRIM = 0.3, GILT_HALF = 0.2, GILT_H = 0.7;

// chateau.ts:79 The Cour de Marbre
inline void marbre(MeshBuilder& out, const Pal& p) {
  const MarbreT& m = MARBRE;
  const Rgb gold = p.gold, brick = hex(BRICK);
  const std::array<std::array<double, 4>, 3> ranges = {{{m.x0 - m.wing, m.x0, m.z0 - 25, m.z1 + m.back}, {m.x1, m.x1 + m.wing, m.z0 - 25, m.z1 + m.back}, {m.x0, m.x1, m.z1, m.z1 + m.back + 2}}};
  for (const auto& rg : ranges) {
    const double x0 = rg[0], x1 = rg[1], z0 = rg[2], z1 = rg[3];
    mansard(out, x0, x1, z0, z1, EAVES, MANSARD_H1, MANSARD_H2, p.slate);
    const double top = EAVES + MANSARD_H1 + MANSARD_H2;
    const HipRidge r = hipRidge(x0 + 1.6, x1 - 1.6, z0 + 1.6, z1 - 1.6, 0, GILT_TRIM);
    if (r.t1 > r.t0) block(out, r.alongX ? r.t0 : r.c - GILT_HALF, r.alongX ? r.t1 : r.c + GILT_HALF, r.alongX ? r.c - GILT_HALF : r.t0, r.alongX ? r.c + GILT_HALF : r.t1,
                           top - 0.2, top + GILT_H - 0.2, gold);
  }
  struct FaceT { F f; double plane, t0, t1; };
  const FaceT faces[3] = {{Face::px, m.x0, m.z0, m.z1}, {Face::mx, m.x1, m.z0, m.z1}, {Face::mz, m.z1, m.x0, m.x1}};
  for (const FaceT& ft : faces) {
    const int n = (int)jsRound((ft.t1 - ft.t0) / 3.6);
    for (int k = 0; k < n; k++) {
      const double a = ft.t0 + ((ft.t1 - ft.t0) * k) / n;
      rectOn(out, ft.f, ft.plane, a + 0.25, a + 0.75, 0.4, EAVES - 0.6, brick, 0.1);
      rectOn(out, ft.f, ft.plane, a + 2.85, a + 3.35, 0.4, EAVES - 0.6, brick, 0.1);
    }
    rectOn(out, ft.f, ft.plane, ft.t0, ft.t1, 7.0, 7.5, p.trim, 0.14);
  }
  const double cx = (m.x0 + m.x1) / 2;
  block(out, cx - 4, cx + 4, m.z1 - 1.4, m.z1, 7.6, 7.9, p.stone);
  rectOn(out, Face::mz, m.z1 - 1.4, cx - 4, cx + 4, 7.9, 8.9, gold, 0.05);
  for (const double s : {-1.0, 1.0}) pairOn(out, Face::mz, m.z1, cx + s * 2.6, 0.9, 7.6, 0.35, p.trim, 0.9);
  pedimentOn(out, Face::mz, m.z1, cx - 4.5, cx + 4.5, EAVES, 3.2, 0.5, p.trim);
  rectOn(out, Face::mz, m.z1 - 0.5, cx - 1.1, cx + 1.1, EAVES + 0.5, EAVES + 2.3, gold, 0.06);
  const int nx = (int)jsRound((m.x1 - m.x0) / m.step), nz = (int)jsRound((m.z1 - m.z0) / m.step);
  const Rgb w = shade(p.stone, 1.12), b = shade(p.dark, 0.8);
  block(out, m.x0, m.x1, m.z0, m.z1, 0, m.rise - 0.05, p.stone);
  for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) {
    if ((i + j) % 2) continue;
    const double x = m.x0 + ((m.x1 - m.x0) * i) / nx, z = m.z0 + ((m.z1 - m.z0) * j) / nz;
    block(out, x, x + (m.x1 - m.x0) / nx, z, z + (m.z1 - m.z0) / nz, m.rise - 0.05, m.rise, b);
  }
  block(out, m.x0, m.x1, m.z0, m.z1, m.rise - 0.06, m.rise - 0.04, w);
}

// chateau.ts:123 an avant-corps on a garden front
inline void avantCorps(MeshBuilder& out, const Pal& p, F f, double plane, double t, double w) {
  const double sgn = f == Face::pz || f == Face::px ? 1 : -1;
  const double fwd = plane + sgn * 0.8;
  block(out, t - w / 2, t + w / 2, std::min(plane, fwd), std::max(plane, fwd), 0, EAVES, p.stone);
  rectOn(out, f, fwd, t - w / 2, t + w / 2, 7.2, 7.6, p.trim, 0.12);
  for (int k = 0; k < 4; k++) {
    const double u = t - w / 2 + (w * (k + 0.5)) / 4;
    pairOn(out, f, fwd, u, 7.6, 15.2, COLUMN_R, p.trim, 0.01);
    statue(out, u, fwd - sgn * 0.3, EAVES + BALUSTER_H * 0.5, 2.0, p.trim);
  }
  rectOn(out, f, fwd, t - w / 2, t + w / 2, 0, 7.2, shade(p.stone, 0.93), 0.08);
}

// chateau.ts:137 vases and trophies along the parapet
inline void trophies(MeshBuilder& out, const Pal& p) {
  const Ring& r = OUTLINE();
  for (size_t i = 0; i < r.size(); i++) {
    const P2& a = r[i]; const P2& b = r[(i + 1) % r.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 20) continue;
    const int n = (int)std::floor(L / TROPHY_STEP);
    for (int k = 1; k < n; k++) {
      const double t = (double)k / n;
      statue(out, a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t, EAVES + BALUSTER_H * 0.5, 1.6, p.trim);
    }
  }
}

// chateau.ts:150
inline void roofed(MeshBuilder& out, const Pal& p, const Wing& b, double eave = 0.5) {
  block(out, b.x0, b.x1, b.z0, b.z1, 0, b.eaves, p.stone);
  block(out, b.x0 - 0.3, b.x1 + 0.3, b.z0 - 0.3, b.z1 + 0.3, b.eaves - 0.8, b.eaves, p.trim);
  hipRoof(out, b.x0, b.x1, b.z0, b.z1, b.eaves, b.ridge - b.eaves, p.slate, eave);
}

// chateau.ts:157 the chapel
inline void chapel(MeshBuilder& out, const Pal& p) {
  const Wing& c = CHAPEL;
  const double r = (c.x1 - c.x0) / 2, mx0 = (c.x0 + c.x1) / 2, za = c.z0 + r;
  Wing cw = c; cw.z0 = za;
  roofed(out, p, cw, 0.4);
  prism(out, mx0, za, 0, c.eaves, r, APSE_SIDES * 2, p.stone);
  prism(out, mx0, za, c.eaves - 0.8, c.eaves, r + 0.3, APSE_SIDES * 2, p.trim);
  prism(out, mx0, za, c.eaves, c.ridge, r + 0.4, APSE_SIDES * 2, p.slate, FIXED, 0.3);
  const Rgb glass = shade(p.glass, 0.9);
  for (double z = za + WIN_MARGIN + 1; z < c.z1 - WIN_MARGIN; z += 6) {
    block(out, c.x0 - 0.1, c.x0, z - 1.2, z + 1.2, EAVES + 0.6, c.eaves - 1.4, glass);
    block(out, c.x1, c.x1 + 0.1, z - 1.2, z + 1.2, EAVES + 0.6, c.eaves - 1.4, glass);
  }
  const int n = APSE_SIDES * 2;
  const double rf = r * jsCos(M_PI / n) + 0.05;
  for (int i = 0; i < n; i += 2) {
    const double a0 = ((double)i / n) * M_PI * 2, a1 = ((double)(i + 1) / n) * M_PI * 2, am = (a0 + a1) / 2;
    if (jsCos(am) > -0.05 || std::fabs(jsSin(am)) > 0.98) continue;
    const double k = (1 - APSE_WIN_FILL) / 2;
    auto pt = [&](double a, double y) -> V3 { return {mx0 + jsSin(a) * rf / jsCos(a - am), y, za + jsCos(a) * rf / jsCos(a - am)}; };
    const double aa = a0 + (a1 - a0) * k, ab = a1 - (a1 - a0) * k;
    out.quad({{pt(aa, EAVES + 0.6), pt(ab, EAVES + 0.6), pt(ab, c.eaves - 1.4), pt(aa, c.eaves - 1.4)}}, {jsSin(am), 0, jsCos(am)}, UVQ, glass, FIXED);
  }
  const HipRidge g = hipRidge(c.x0, c.x1, za, c.z1, 0.4, GILT_TRIM);
  if (g.t1 > g.t0) block(out, g.c - GILT_HALF, g.c + GILT_HALF, g.t0, g.t1, c.ridge - 0.2, c.ridge + GILT_H - 0.2, p.gold);
}

// chateau.ts:58
inline void draw(MeshBuilder& out) {
  const Pal p = palette("#e8dcc2", "#3f474d");
  ExtrudeOpts eo;
  eo.eaves = EAVES; eo.bay = 4.2; eo.win = 1.8; eo.rise = RISE; eo.inset = 2.2; eo.dormers = false;
  eo.storeys = {Storey{0, 4.2, false, 0.6}, Storey{7.6, 5.0, false, 0.4}, Storey{15.4, 2.4, false, 0.4}};
  std::vector<Ring> rings{OUTLINE()};
  for (const Ring& c : COURTS()) rings.push_back(c);
  extrude(out, rings, p, eo);
  trophies(out, p);
  chapel(out, p);
  roofed(out, p, OPERA, 1.0);
  marbre(out, p);
  for (const Avant& a : AVANTS) avantCorps(out, p, Face::pz, a.plane, a.t, a.w);
}

}  // namespace chateau_ts

// chateau.ts:55
inline void versaillesChateau(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, chateau_ts::HX, chateau_ts::HZ, [](MeshBuilder& q) { chateau_ts::draw(q); });
}

}  // namespace geo
