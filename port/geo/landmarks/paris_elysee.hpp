// landmarks/paris/palaces/elysee.ts — elysee (Palais de l'Elysee: wings round the courts, the corps de logis, the marquise and the street gate).
// Line-by-line; `// elysee.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace elysee_ts {

// elysee.ts:10-12
constexpr double FIXED = 0;
constexpr double HX = 53.3;
constexpr double HZ = 60.7;

// elysee.ts:14-20
inline std::vector<Ring> PLAN() {
  return {
      palaces::pts({49.4, 59.0, 48.4, 60.2, 29.0, 60.7, 27.3, 59.1, 26.6, 26.8, 22.6, 26.9, 22.5, 27.7, 7.3, 28.2, 7.3, 28.8, -17.1, 28.7, -17.6, 12.5, -42.6, 13.2, -41.9, 31.7, -47.0, 31.8, -47.9, 32.5, -47.9, 31.8, -52.8, 31.9, -52.9, 23.4, -51.2, 23.4, -51.7, 6.7, -53.1, 6.7, -53.3, -1.9, -48.5, -2.0, -49.1, -34.7, -15.7, -43.5, -13.9, -41.8, 50.9, -60.7, 53.1, -58.1, 52.7, 17.3, 48.9, 17.5, 48.3, 26.4}),
      palaces::pts({38.4, 10.0, 38.2, -1.6, 31.2, -1.5, 31.3, 10.2}),
      palaces::pts({42.5, -11.5, 41.7, -43.3, 26.6, -43.0, 27.2, -11.2}),
      palaces::pts({18.9, 9.8, 17.9, -31.6, 15.4, -31.5, 11.7, -38.8, 8.1, -39.8, -11.7, -35.9, -12.7, -30.9, -15.5, -30.9, -14.7, 10.6}),
      palaces::pts({-24.2, -2.7, -24.8, -30.4, -40.1, -30.1, -39.6, -2.3}),
  };
}

inline ColumnOpts col(ColumnOrder o, ColumnTier t, const Rgb& trim) {
  ColumnOpts co;
  co.order = o;
  co.tier = t;
  co.tag = FIXED;
  co.trim = trim;
  return co;
}

// elysee.ts:99 marquise
inline void marquise(MeshBuilder& out, double x, double z, const palaces::Pal& p) {
  // elysee.ts:100-101
  const Rgb glass{0.55, 0.66, 0.7};
  const Rgb iron = shade(p.dark, 1.4);
  // elysee.ts:102-110
  for (int i = 0; i < 6; i++) {
    const double a0 = (i / 6.0) * M_PI * 0.5;
    const double a1 = ((i + 1) / 6.0) * M_PI * 0.5;
    const double zz0 = z - jsSin(a0) * 4.2;
    const double zz1 = z - jsSin(a1) * 4.2;
    const double y0 = 5.6 - (1 - jsCos(a0)) * 1.2;
    const double y1 = 5.6 - (1 - jsCos(a1)) * 1.2;
    out.quad({V3{x - 4.5, y0, zz0}, V3{x + 4.5, y0, zz0}, V3{x + 4.5, y1, zz1}, V3{x - 4.5, y1, zz1}}, V3{0, 0.85, -0.5}, UVQ, glass, FIXED);
  }
  // elysee.ts:111
  for (const double s : {-1.0, 1.0}) beam(out, V3{x + s * 4.5, 5.6, z}, V3{x + s * 4.5, 4.4, z - 4.2}, 0.06, iron);
  // elysee.ts:112
  block(out, x - 4.6, x + 4.6, z - 4.35, z - 4.1, 4.2, 4.5, iron);
  // elysee.ts:113-114 the steps under it
  for (int i = 0; i < 3; i++) block(out, x - 4.8, x + 4.8, z - 3.6 + i * 0.5, z, 0, (i + 1) * 0.18, p.trim);
}

// elysee.ts:117 gate
inline void gate(MeshBuilder& out, const palaces::Pal& p) {
  using palaces::F;
  // elysee.ts:118-119
  block(out, -7.5, 7.5, -1.6, 2.2, 0, 11.0, p.stone);
  palaces::archOn(out, F::mz, -1.6, 0, 0, 5.2, 8.2, p.dark, 0.05);
  // elysee.ts:120-124
  for (const double s : {-1.0, 1.0}) {
    for (const double d : {-0.7, 0.7}) classicalColumn(out, s * 5.0 + d, -2.3, 0, 8.6, 0.42, p.trim, col(ColumnOrder::ionic, ColumnTier::near, p.trim));
    palaces::statue(out, s * 5.0, -2.3, 11.6, 2.4, p.trim);
  }
  // elysee.ts:125-129
  block(out, -7.8, 7.8, -2.9, 2.4, 8.6, 9.6, p.trim);
  block(out, -4.2, 4.2, -1.9, 2.0, 11.0, 13.2, p.stone);
  box(out, 0, 12.1, -1.95, 1.2, 0.9, 0.05, shade(p.stone, 0.8), FIXED);
  palaces::pedimentOn(out, F::mz, -1.9, -4.6, 4.6, 13.2, 1.4, 0.4, p.trim);
  // elysee.ts:130-137 the screen walls either side with their blind arches, to where the street wings take over
  for (const double s : {-1.0, 1.0}) {
    const double a = s * 7.5;
    const double b = s * 18;
    block(out, std::min(a, b), std::max(a, b), -1.0, 1.0, 0, 7.0, p.stone);
    block(out, std::min(a, b) - 0.1, std::max(a, b) + 0.1, -1.2, 1.2, 7.0, 7.6, p.trim);
    for (int k = 0; k < 3; k++) palaces::archOn(out, F::mz, -1.0, s * (9.6 + k * 3.3), 1.0, 1.8, 4.6, shade(p.stone, 0.78), 0.04);
  }
}

// elysee.ts:27 draw
inline void draw(MeshBuilder& out) {
  using palaces::F;
  // elysee.ts:28-30 the wings round the courts and along the street, under their mansards
  const palaces::Pal p = palaces::palette("#e6decb", "#4b5257");
  palaces::ExtrudeOpts eo;
  eo.eaves = 9.6;
  eo.bay = 3.4;
  eo.win = 1.5;
  eo.rise = 3.0;
  eo.storeys = {palaces::Storey{0, 3.4, false, 0.7}, palaces::Storey{5.0, 2.9, false, 0.7}};
  palaces::extrude(out, PLAN(), p, eo);
  // elysee.ts:31-35 the corps de logis between the court and the garden, a little taller, hipped
  const double x0 = -17.3;
  const double x1 = 26.8;
  const double z0 = 10.4;
  const double z1 = 28.9;
  palaces::RangeOpts ro;
  ro.eaves = 12.6;
  ro.bay = 3.9;
  ro.win = 1.8;
  ro.quoins = true;
  ro.faces = std::vector<F>{F::mz, F::pz};
  ro.pediments = true;
  ro.storeys = {palaces::Storey{0, 4.0, true, 0.5}, palaces::Storey{6.6, 3.8, false, 0.7}};
  palaces::range(out, x0, x1, z0, z1, p, ro);
  // elysee.ts:37-39
  palaces::hipRoof(out, x0, x1, z0, z1, 12.6, 4.6, p.slate, 0.3);
  palaces::DormOpts dopt;
  dopt.set = 0.9;
  dopt.every = 2;
  dopt.round = true;
  palaces::dormers(out, F::mz, z0, x0 + 2, x1 - 2, 12.6, 3.9, p, dopt);
  palaces::dormers(out, F::pz, z1, x0 + 2, x1 - 2, 12.6, 3.9, p, dopt);
  // elysee.ts:40
  const double xm = (x0 + x1) / 2;
  // elysee.ts:41-54 the avant-corps on the court: columns on both storeys, the pediment, the balustrade
  struct FZ { F f; double z; };
  for (const FZ& fzp : {FZ{F::mz, z0}, FZ{F::pz, z1}}) {
    const F f = fzp.f;
    const double z = fzp.z;
    const double d = f == F::mz ? -1 : 1;
    block(out, xm - 6.2, xm + 6.2, std::min(z, z + d * 1.2), std::max(z, z + d * 1.2), 0, 13.3, p.stone);
    const double fz = z + d * 1.2;
    for (const double t : {xm - 5.4, xm - 1.8, xm + 1.8, xm + 5.4}) {
      classicalColumn(out, t, fz + d * 0.5, 0.4, 6.2, 0.36, p.trim, col(ColumnOrder::ionic, ColumnTier::mid, p.trim));
      classicalColumn(out, t, fz + d * 0.5, 6.6, 12.4, 0.32, p.trim, col(ColumnOrder::corinthian, ColumnTier::mid, p.trim));
    }
    for (const double t : {xm - 3.6, xm, xm + 3.6}) {
      palaces::archOn(out, f, fz, t, 0.4, 2.0, 4.4, p.glass, 0.06);
      palaces::rectOn(out, f, fz, t - 0.85, t + 0.85, 7.4, 11.0, p.glass, 0.06);
    }
    palaces::pedimentOn(out, f, fz, xm - 6.6, xm + 6.6, 13.3, 2.6, 0.5, p.trim);
  }
  // elysee.ts:55-56
  palaces::SideOpts so;
  so.sides = std::vector<F>{F::mz, F::pz};
  so.h = 0.8;
  palaces::balustrade(out, x0, xm - 6.2, z0, z1, 12.6, p, so);
  palaces::balustrade(out, xm + 6.2, x1, z0, z1, 12.6, p, so);
  // elysee.ts:57
  marquise(out, xm, z0 - 1.2, p);
  // elysee.ts:58-60 the garden front's terrace and steps down to the lawn
  block(out, xm - 12, xm + 12, z1 + 1.2, z1 + 4.5, 0, 0.8, p.trim);
  for (int i = 0; i < 3; i++) block(out, xm - 4 + i * 0.3, xm + 4 - i * 0.3, z1 + 4.5 + i * 0.5, z1 + 5.0 + i * 0.5, 0, 0.8 - (i + 1) * 0.25, p.trim);
  // elysee.ts:61-65 the tricolour on the roof
  box(out, xm, 20.5, (z0 + z1) / 2, 0.06, 3.2, 0.06, p.lead, FIXED);
  const std::array<Rgb, 3> flag = {{Rgb{0.12, 0.22, 0.55}, Rgb{0.95, 0.95, 0.95}, Rgb{0.78, 0.13, 0.16}}};
  for (int k = 0; k < 3; k++) box(out, xm + 0.35 + k * 0.6, 22.8, (z0 + z1) / 2, 0.3, 0.5, 0.02, flag[k], FIXED);
  // elysee.ts:66-70 the gate on the Faubourg-Saint-Honore, set square to the street (16 deg off the palace's axis)
  MeshBuilder g;
  gate(g, p);
  placed(out, g, 0.284, 0.2, -46.2);
}

}  // namespace elysee_ts

// elysee.ts:22 elysee
inline void elysee(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, elysee_ts::HX, elysee_ts::HZ, [](MeshBuilder& q) { elysee_ts::draw(q); });
}

}  // namespace geo
