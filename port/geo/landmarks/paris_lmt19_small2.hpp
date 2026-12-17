// lmT19: temple-marais.ts templeMarais, synagogue-tournelles.ts synagogueTournelles, curial/towers.ts curialTower. Line-by-line.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "column.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt19 {
// temple-marais.ts:13
inline void templeMarais(MeshBuilder& out, const Fit& fit) {
  const Rgb stone = hex("#dcd2bd");
  const Rgb trim = shade(stone, 1.06), slate = hex("#4c535b"), dark = hex("#2c2b29");
  const double r = jsMin(fit.hx, fit.hz) * 0.78;
  const double cz = jsMin(fit.hz * 0.25, fit.hz - r);
  prism(out, 0, cz, 0, 15, r, 24, stone);
  prism(out, 0, cz, 14.4, 15.4, r + 0.5, 24, trim);
  for (int i = 0; i < 12; i++) {
    const double a = ((double)i / 12) * M_PI * 2;
    box(out, jsSin(a) * r, 7, cz + jsCos(a) * r, 0.45, 7, 0.45, trim, FIXED);
  }
  prism(out, 0, cz, 15.4, 17.5, r * 0.94, 24, stone);
  const Rgb domeRibs = shade(slate, 1.2);
  dome(out, 0, cz, 17.5, r * 0.9, r * 0.95, slate, 24, &domeRibs);
  const double top = 17.5 + r * 0.95;
  prism(out, 0, cz, top - 0.3, top + 3.2, 1.6, 12, stone);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2 + M_PI / 8;
    column(out, jsSin(a) * 1.8, cz + jsCos(a) * 1.8, top, top + 3, 0.18, trim);
  }
  prism(out, 0, cz, top + 3.2, top + 5, 1.9, 12, slate, FIXED, 0.3);
  prism(out, 0, cz, top + 5, top + 6.5, 0.12, 6, hex("#c9a646"), FIXED, 0.05);
  const double zf = -fit.hz;
  block(out, -5.5, 5.5, zf, cz - r * 0.6, 0, 13, stone);
  roof(out, -5.8, 5.8, zf, cz - r * 0.6, 13, 2.5, 5.8, 0, slate);
  pediment(out, -6, 6, zf - 0.3, 12.2, 3, 1.5, trim);
  block(out, -6, 6, zf - 0.5, zf, 11.4, 12.2, trim);
  for (double x : {-4.4, -3.4, 3.4, 4.4}) column(out, x, zf - 0.6, 0.4, 11.4, 0.36, trim);
  archedPane(out, zf - 0.02, 0, 0.4, 3, 6.2, dark);
  block(out, -6.5, 6.5, zf - 2.5, zf, 0, 0.4, shade(stone, 0.95));
}
// synagogue-tournelles.ts:15
inline void synagogueTournelles(MeshBuilder& out, const Fit& fit) {
  const Rgb stone = hex("#ddd3bf");
  const Rgb trim = shade(stone, 1.06), dark = hex("#2c2b2a"), slate = hex("#56606a");
  const double hx = jsMin(fit.hx, 12);
  const double hz = jsMax(8, fit.hz);
  const double cw = hx * 0.42;
  block(out, -hx * 0.9, hx * 0.9, -hz + 2, hz, 0, 17, stone);
  roof(out, -hx * 0.9, hx * 0.9, -hz + 2, hz, 17, 6, hx * 0.9, 0, slate);
  for (double s : {-1.0, 1.0}) {
    const double x0 = s < 0 ? -hx : cw;
    const double x1 = s < 0 ? -cw : hx;
    block(out, x0, x1, -hz, -hz + 2.5, 0, 14, stone);
    block(out, x0 - 0.2, x1 + 0.2, -hz - 0.25, -hz + 2.6, 13.4, 14.2, trim);
    const double xm = (x0 + x1) / 2;
    archedPane(out, -hz, xm, 1.5, 1.8, 4.2, dark);
    archedPane(out, -hz, xm, 8, 1.6, 3.8, dark);
  }
  block(out, -cw, cw, -hz - 0.6, -hz + 2.5, 0, 21, stone);
  pediment(out, -cw - 0.4, cw + 0.4, -hz - 0.6, 21, 4.2, 3, trim);
  block(out, -cw - 0.4, cw + 0.4, -hz - 0.9, -hz + 2.5, 20.4, 21.2, trim);
  for (double s : {-1.0, 1.0}) block(out, s * cw - 0.5, s * cw + 0.5, -hz - 1, -hz - 0.5, 0, 21, trim);
  archedPane(out, -hz - 0.6, 0, 9.5, cw * 1.5, 10, shade(stone, 0.92));
  disc(out, 0, 14.6, -hz - 0.68, cw * 0.62, dark, FIXED, 24);
  for (int k = 0; k < 8; k++) {
    const double a = ((double)k / 8) * M_PI * 2;
    beam(out, {0, 14.6, -hz - 0.72}, {jsCos(a) * cw * 0.6, 14.6 + jsSin(a) * cw * 0.6, -hz - 0.72}, 0.08, trim);
  }
  for (double x : {-cw * 0.55, 0.0, cw * 0.55}) archedPane(out, -hz - 0.62, x, 0, x == 0 ? 2.2 : 1.6, x == 0 ? 5.2 : 4.4, dark);
  for (double s : {-1.0, 1.0}) {
    block(out, s * 0.55 - 0.45, s * 0.55 + 0.45, -hz - 0.3, -hz + 0.1, 25.2, 26.6, trim);
    prism(out, s * 0.55, -hz - 0.1, 26.6, 27, 0.45, 10, trim, FIXED, 0.3);
  }
}
// curial/towers.ts:24
inline void curialTower(MeshBuilder& out, const Fit& fit) {
  const Rgb CREAM = hex("#e4e0d4"), SLATE = hex("#62676c"), GLASS = hex("#5a6168"), ROOF = hex("#8d8a84");
  const double FLOOR = 3.25;
  const int BASE_FLOORS = 1, CYCLE = 5, DARK_EVERY = 1;
  const double STRIP = 0.72, LEDGE = 0.35;
  TowerFace cream; cream.kind = FaceKind::bands; cream.wall = CREAM; cream.glass = GLASS; cream.floor = FLOOR; cream.solid = STRIP; cream.material = "concrete";
  TowerFace dark; dark.kind = FaceKind::bands; dark.wall = SLATE; dark.glass = GLASS; dark.floor = FLOOR; dark.solid = 0.65; dark.material = "metal";
  const double h = (fit.height != 0 && !std::isnan(fit.height)) ? fit.height : 62;
  const double n = jsMax(3, jsRound(h / FLOOR));
  TowerSpec spec;
  { Tier t; t.to = BASE_FLOORS * FLOOR; t.face.kind = FaceKind::punched; t.face.wall = CREAM; t.face.glass = GLASS; t.face.pitch = 3; t.face.solid = 0.4; t.face.floor = FLOOR; t.face.material = "concrete"; spec.tiers.push_back(t); }
  int f = BASE_FLOORS, i = 0;
  while (f < n) {
    const bool isDark = i % CYCLE >= CYCLE - DARK_EVERY;
    f++;
    Tier t; t.to = jsMin(f * FLOOR, h); t.face = isDark ? dark : cream;
    if (isDark) { TierCornice c; c.depth = LEDGE; c.height = 0.3; c.colour = CREAM; t.cornice = c; }
    spec.tiers.push_back(t);
    i++;
  }
  spec.height = h; spec.roof = ROOF;
  Crown cr; cr.kind = "parapet"; cr.height = 1.0; cr.colour = CREAM; cr.material = "concrete"; spec.crown = cr;
  tower(out, fit, spec);
}
}  // namespace lmt19
}  // namespace geo
