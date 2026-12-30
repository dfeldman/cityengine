// lmF4 (h): paris/museums/prefecture-police.ts. Line-by-line; `// prefecture-police.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "paris_palaces_common.hpp"
#include "paris_lmf4_civic.hpp"

namespace geo {
namespace lmf4 {
namespace prefpol_ts {
using palaces::Pal;
using palaces::F;
using lmf4::mcivic_ts::archesRound;
using lmf4::mcivic_ts::bands;
using lmf4::mcivic_ts::rustic;
constexpr double HX = 63.8;  // :7
constexpr double HZ = 48.3;
inline Ring OUTER() { return palaces::pts({-50.5, 47.6, -63.8, -47.2, -63.1, -48.3, 53.5, -47.7, 63.8, 44.8, 34.8, 48.3, 34, 42.2, 44.4, 40.8, 44.4, 43.3, 53.2, 42.2, 52.5, 35.6}); }  // :12
inline Ring COURT() { return palaces::pts({-34.8, 27.7, 42.3, 18.7, 36.7, -30.5, -42.9, -30.8}); }
constexpr double E = 22;

// prefecture-police.ts:79
inline void dress(MeshBuilder& out, const Pal& p, F f, double plane, double t0, double t1, double y) {
  for (double v = 0.9; v < 10.3; v += 0.62) palaces::rectOn(out, f, plane, t0, t1, v - 0.04, v + 0.05, p.deep, 0.03);
  palaces::slabOn(out, f, plane, t0 - 0.1, t1 + 0.1, 5.2, 5.5, 0.16, p.trim);
  palaces::slabOn(out, f, plane, t0 - 0.1, t1 + 0.1, 10.3, 10.65, 0.22, p.trim);
  const double n = std::max(2.0, jsRound((t1 - t0) / 5));
  for (int i = 0; i < (int)n; i++) {
    const double t = t0 + ((t1 - t0) * (i + 0.5)) / n;
    palaces::archOn(out, f, plane, t, 1, 2.2, 3.6, p.glass, 0.08);
    const double yy[4][2] = {{6.2, 9.4}, {11.2, 14.4}, {15.8, 18.6}, {19.8, 22.6}};
    for (const auto& y01 : yy) {
      const double y0 = y01[0], y1 = y01[1];
      if (y1 > y - 0.4) continue;
      palaces::rectOn(out, f, plane, t - 1.05, t + 1.05, y0 - 0.2, y1 + 0.2, p.trim, 0.05);
      palaces::rectOn(out, f, plane, t - 0.85, t + 0.85, y0, y1, p.glass, 0.09);
    }
  }
  palaces::slabOn(out, f, plane, t0 - 0.3, t1 + 0.3, y - 0.7, y, 0.55, p.trim);
}
// prefecture-police.ts:70
inline void pavilion(MeshBuilder& out, const Pal& p, double x0, double x1, double z0, double z1, double y, double h) {
  block(out, x0, x1, z0, z1, 0, y, p.stone);
  dress(out, p, Face::mz, z0, x0, x1, y);
  dress(out, p, Face::pz, z1, x0, x1, y);
  dress(out, p, Face::mx, x0, z0, z1, y);
  dress(out, p, Face::px, x1, z0, z1, y);
  palaces::PavOpts po;
  po.top = std::min(x1 - x0, z1 - z0) * 0.32;
  palaces::pavilionRoof(out, x0, x1, z0, z1, y, h, p, po);
}
// prefecture-police.ts:16
inline void draw(MeshBuilder& out) {
  const Pal p = palaces::palette("#c6b99c", "#4a5157");
  const Ring outer = OUTER();
  palaces::ExtrudeOpts eo;
  eo.eaves = E; eo.bay = 4.2; eo.win = 1.7; eo.rise = 4.2; eo.inset = 2.4; eo.dormers = true;
  eo.storeys = {{5.6, 3, false, 0.6}, {10.6, 3, false, 0.6}, {15.2, 2.8, false, 0.6}, {19.2, 1.7, false, 0.3}};
  palaces::extrude(out, {outer, COURT()}, p, eo);
  rustic(out, outer, 0.3, 10.3, 0.62, p.deep, 6);
  bands(out, outer, {0}, 0.7, 0.12, shade(p.stone, 0.8), 6);
  bands(out, outer, {5.2}, 0.28, 0.15, p.trim, 6);
  bands(out, outer, {10.3}, 0.3, 0.2, p.trim, 6);
  bands(out, outer, {18.9}, 0.22, 0.12, p.trim, 6);
  archesRound(out, outer, 0.8, 3.9, 2.2, 4.2, p.glass, 0.1, 8);

  const double pv[4][4] = {{-65, -46, -49.5, -34.5}, {-53, -35, 32, 48.8}, {35, 54.5, -49, -34.5}, {45, 65, 29, 46}};
  for (const auto& q : pv) pavilion(out, p, q[0], q[1], q[2], q[3], E + 3, 7);

  const double a = -15.3;
  const double b = 7.2;
  const double f = -48.9;
  block(out, a, b, f, -33, 0, E + 3, p.stone);
  dress(out, p, Face::mz, f, a, b, E + 3);
  for (const double x : {-9.6, -4.05, 1.5}) {
    palaces::rectOn(out, Face::mz, f, x - 2.4, x + 2.4, 0.6, 6.6, shade(p.stone, 0.92), 0.1);
    palaces::archOn(out, Face::mz, f, x, 0.4, 3.8, 6.1, p.dark, 0.13);
  }
  palaces::pedimentOn(out, Face::mz, f, a - 0.3, b + 0.3, E + 3, 3, 0.6, p.trim);
  palaces::PavOpts po2;
  po2.top = 6;
  palaces::pavilionRoof(out, a, b, f + 0.2, -33, E + 3, 7, p, po2);

  const double qx0 = -60;
  const double qx1 = -40;
  const double z0 = -13;
  const double z1 = 13;
  block(out, qx0, qx1, z0, z1, 0, E + 5, p.stone);
  dress(out, p, Face::mx, qx0, z0, z1, E + 5);
  palaces::squareDome(out, (qx0 + qx1) / 2, 0, E + 5, 10, 8.5, p.slate, 6, 13);
  block(out, -53.2, -46.8, -3.2, 3.2, E + 13.4, E + 15, p.trim);
  palaces::squareDome(out, -50, 0, E + 15, 3.4, 2.4, p.lead, 3);
  for (const double z : {-7.5, 0.0, 7.5}) {
    palaces::archOn(out, Face::mx, qx0 + 2.8, z, E + 6.2, 2.1, 2.4, p.trim, 0.1);
    palaces::archOn(out, Face::mx, qx0 + 2.8, z, E + 6.4, 1.5, 1.9, p.glass, 0.14);
  }
}
// prefecture-police.ts:13
inline void prefecturePolice(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) { draw(q); }); }
}  // namespace prefpol_ts
}  // namespace lmf4
}  // namespace geo
