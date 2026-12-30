// landmarks/paris/palaces/legion-honneur.ts — the Palais de la Légion d'Honneur (Hôtel de Salm): OSM's plan extruded, a Corinthian
// rotunda with statues and a low dome, the Ionic gate on the Rue de Lille and the Ionic court colonnades. Line-by-line; `// legion-honneur.ts:N`.
#pragma once
#include <array>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "column.hpp"
#include "parts.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace legion_honneur_ts {

// legion-honneur.ts:8-9 — the design footprint
constexpr double FIXED = 0;
constexpr double HX = 35.1;
constexpr double HZ = 42;

// legion-honneur.ts:14-19 — OSM's outline and its court in this frame (simplified to 0.6 m)
inline const std::vector<Ring>& PLAN() {
  static const std::vector<Ring> plan = {
      palaces::pts({35.0, 34.6, 21.8, 34.6, 21.2, 41.9, 11.8, 41.7, 11.9, 36.6, -20.2, 36.6, -20.2, 40.6, -29.5, 40.3, -29.9, 36.0, -30.6, 36.1, -34.7, -6.5, -31.3, -7.1, -31.4, -14.9, -18.2, -14.9, -18.3, -26.5, -23.4, -26.5, -23.5, -36.4, -10.4, -36.5, -7.5, -40.9, -1.2, -41.5, 2.2, -38.1, 2.7, -36.5, 15.4, -36.5, 15.4, -26.6, 8.6, -26.6, 8.5, -15.0, 23.2, -15.0, 23.2, -7.0, 35.1, -7.1}),
      palaces::pts({23.0, 22.3, 23.2, 5.2, 11.7, 5.0, 11.7, 22.7}),
      palaces::pts({9.5, 33.2, 9.4, -5.8, 2.3, -5.8, 2.4, -0.8, -10.3, -0.7, -10.1, -5.7, -17.3, -5.6, -17.5, 33.4}),
  };
  return plan;
}

// legion-honneur.ts:72-89 — a short straight piece of a curved entablature: `L` long, facing `h`, from y0 to y1.
inline void chord(MeshBuilder& out, double x, double z, double h, double L, double y0, double y1, const Rgb& c) {
  const double s = jsSin(h);
  const double co = jsCos(h);
  auto P = [&](double dx, double y, double dz) -> V3 { return {x + dx * co + dz * s, y, z - dx * s + dz * co}; };
  const double hx = L / 2;
  const double hz = 0.45;
  // legion-honneur.ts:82-85
  out.quad({P(-hx, y0, hz), P(hx, y0, hz), P(hx, y1, hz), P(-hx, y1, hz)}, V3{s, 0, co}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, FIXED);
  out.quad({P(hx, y0, -hz), P(-hx, y0, -hz), P(-hx, y1, -hz), P(hx, y1, -hz)}, V3{-s, 0, -co}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, FIXED);
  out.quad({P(-hx, y1, hz), P(hx, y1, hz), P(hx, y1, -hz), P(-hx, y1, -hz)}, V3{0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, FIXED);
}

// legion-honneur.ts:23 draw
inline void draw(MeshBuilder& out) {
  // legion-honneur.ts:24
  const palaces::Pal p = palaces::palette("#e8e0cc", "#50575b");
  // legion-honneur.ts:25-26
  palaces::ExtrudeOpts eo;
  eo.eaves = 10.2;
  eo.bay = 3.6;
  eo.win = 1.7;
  eo.rise = 1.6;
  eo.inset = 0.8;
  eo.dormers = false;
  eo.storeys = {palaces::Storey{0, 4.4, false, 0.8}, palaces::Storey{7.0, 1.6, false, 0.4}};
  palaces::extrude(out, PLAN(), p, eo);
  // legion-honneur.ts:28 the garden front's balustrade and its statues
  palaces::SideOpts bo;
  bo.sides = std::vector<palaces::F>{palaces::F::mz};
  bo.h = 1.0;
  palaces::balustrade(out, -23.5, 15.4, -36.5, -26.5, 10.2, p, bo);
  // legion-honneur.ts:29 the rotunda: a half-drum of columns before the wall, the balustrade, statues, the low dome
  const double cx = -3.85;
  const double cz = -36.5;
  const double R = 5.3;
  // legion-honneur.ts:31-37
  ColumnOpts rc;
  rc.order = ColumnOrder::corinthian;
  rc.tier = ColumnTier::mid;
  rc.tag = FIXED;
  rc.trim = p.trim;
  for (int i = 0; i <= 6; i++) {
    const double a = M_PI + ((double)i / 6) * M_PI;
    const double x = cx + jsCos(a) * (R + 1.3);
    const double z = cz + jsSin(a) * (R + 1.3);
    classicalColumn(out, x, z, 0.6, 9.2, 0.38, p.stone, rc);
    palaces::statue(out, x, z, 10.4, 2.2, p.trim);
  }
  // legion-honneur.ts:38-46
  for (int i = 0; i < 8; i++) {
    const double a0 = M_PI + ((double)i / 8) * M_PI;
    const double a1 = M_PI + ((double)(i + 1) / 8) * M_PI;
    const double am = (a0 + a1) / 2;
    const double r = R + 1.3;
    // the entablature and balustrade round the columns, as short chords
    const double mx = cx + jsCos(am) * r;
    const double mz = cz + jsSin(am) * r;
    const double L = 2 * r * jsSin((a1 - a0) / 2) + 0.2;
    const double h = jsAtan2(jsCos(am), jsSin(am));
    chord(out, mx, mz, h, L, 9.2, 10.4, p.trim);
  }
  // legion-honneur.ts:47-49
  block(out, cx - 0.5, cx + 0.5, cz, cz + 0.6, 0, 0.6, p.trim);
  dome(out, cx, cz - 1, 10.2, R + 0.6, 3.4, shade(p.slate, 1.1), 16);
  prism(out, cx, cz - 1, 13.5, 14.3, 0.9, 8, p.trim, FIXED, 0.5);
  // legion-honneur.ts:50-60 the gate on the Rue de Lille: the triumphal arch between paired Ionic columns, the colonnade screens either side
  const double gx = -4.2;
  const double gz = 41.7;
  block(out, gx - 6, gx + 6, 36.6, gz + 0.8, 0, 12.5, p.stone);
  palaces::archOn(out, palaces::F::pz, gz + 0.8, gx, 0, 5.0, 8.6, p.dark, 0.06);
  ColumnOpts gc;
  gc.order = ColumnOrder::ionic;
  gc.tier = ColumnTier::near;
  gc.tag = FIXED;
  gc.trim = p.trim;
  for (const double s : {-1.0, 1.0}) {
    for (const double d : {-0.8, 0.8}) {
      classicalColumn(out, gx + s * 4.2 + d, gz + 1.6, 0, 9.4, 0.42, p.trim, gc);
    }
  }
  block(out, gx - 6.4, gx + 6.4, 36.6, gz + 2.3, 9.4, 10.6, p.trim);
  palaces::pedimentOn(out, palaces::F::pz, gz + 2.3, gx - 3.0, gx + 3.0, 12.5, 1.2, 0.3, p.trim);
  // the inscription band
  box(out, gx, 11.6, gz + 0.9, 1.6, 0.6, 0.05, shade(p.stone, 0.82), FIXED);
  // legion-honneur.ts:61-62 the colonnade screens
  ColonnadeOpts scr;
  scr.radius = 0.32;
  scr.out = -0.6;
  scr.colour = p.stone;
  scr.order = ColumnOrder::ionic;
  scr.tier = ColumnTier::mid;
  scr.trim = p.trim;
  colonnade(out, P2{-20.2, 40.8}, P2{gx - 6, 40.8}, 0, 6.6, 4, scr);
  colonnade(out, P2{gx + 6, 40.8}, P2{11.8, 40.8}, 0, 6.6, 4, scr);
  // legion-honneur.ts:63-65 the court's Ionic colonnades down both sides, to the corps de logis's portico
  ColonnadeOpts ct;
  ct.radius = 0.34;
  ct.out = -1.4;
  ct.colour = p.stone;
  ct.order = ColumnOrder::ionic;
  ct.tier = ColumnTier::mid;
  ct.trim = p.trim;
  colonnade(out, P2{-17.5, 33.4}, P2{-17.3, -0.5}, 0, 6.8, 9, ct);
  colonnade(out, P2{9.4, -0.5}, P2{9.5, 33.2}, 0, 6.8, 9, ct);
  // legion-honneur.ts:66-68 the portico
  ColumnOpts cc;
  cc.order = ColumnOrder::corinthian;
  cc.tier = ColumnTier::mid;
  cc.tag = FIXED;
  cc.trim = p.trim;
  for (int i = 0; i < 6; i++) classicalColumn(out, -9.2 + i * 2.2, 0.7, 0.4, 9.6, 0.4, p.stone, cc);
  block(out, -10.2, 2.2, -0.7, 1.6, 9.6, 10.6, p.trim);
  palaces::pedimentOn(out, palaces::F::pz, 1.6, -10.6, 2.6, 10.6, 2.2, 0.6, p.trim);
}

}  // namespace legion_honneur_ts

// legion-honneur.ts:20 legionHonneur
inline void legionHonneur(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, legion_honneur_ts::HX, legion_honneur_ts::HZ, [](MeshBuilder& q) { legion_honneur_ts::draw(q); });
}

}  // namespace geo
