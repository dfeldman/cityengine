// landmarks/paris/batch6/cite.ts — La Cité de la Musique (Portzamparc), line-by-line. `// batch6/cite.ts:N` tags on every block.
// The one ready row: citeMusique. No side channels (no sign(), clocks, water). File-local names live in geo::batch6_cite_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {

namespace batch6_cite_ts {  // cite.ts file-local names
// Math.PI, the same double as V8's
inline constexpr double kPi = 3.141592653589793;
// cite.ts:10
inline const Rgb CREAM = hex("#c6bda6"), BAND = hex("#8c8879"), RIBBON = hex("#262b2e"), ROOF = hex("#6e6c64"), ZINC = hex("#8d8272"),
                 DARK = hex("#3c4145"), GLASS = hex("#7f98a2"), BAR = hex("#c7cbc8");
// cite.ts (drum) — the drum's quad UVs
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
}  // namespace batch6_cite_ts

namespace batch6_cite {
using namespace batch6_cite_ts;

// cite.ts:12 — citeMusique: the long pale hall on OSM's outline, the zinc dome, the glass collar, the studios and petals
inline void citeMusique(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  Ring ring;
  if (fit.ring) {
    ring = *fit.ring;
  } else {
    ring = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  }
  // the aerial's pixel to the model's frame: the bbox's centre is 13.0 m west, 43.7 m north of the aerial's
  // (and the outline's own centre in the frame the city hands it, which is not always the origin: a first shot had the hall 15 m off its drum)
  double xmin = ring[0].x, xmax = ring[0].x, zmin = ring[0].z, zmax = ring[0].z;
  for (const P2& p : ring) {
    xmin = std::min(xmin, p.x);
    xmax = std::max(xmax, p.x);
    zmin = std::min(zmin, p.z);
    zmax = std::max(zmax, p.z);
  }
  const double rx = (xmin + xmax) / 2, rz = (zmin + zmax) / 2;
  auto px = [&](double a, double b) -> std::array<double, 2> { return {(a - 500) * 0.22 + 13 + rx, (500 - b) * 0.22 - 43.7 + rz}; };
  // the walls, stacked in their bands on OSM's outline: a dark ground floor, pale stone, the two ribbon windows, the grey string, the parapet
  struct Band { double a, b; Rgb c; };
  const std::array<Band, 7> bands = {{{0, 3.4, RIBBON}, {3.4, 5, CREAM}, {5, 6.4, RIBBON}, {6.4, 8, CREAM}, {8, 8.7, BAND}, {8.7, 9.9, RIBBON}, {9.9, 11.5, CREAM}}};
  for (const Band& bd : bands) palaces::slab(out, ring, y + bd.a, y + bd.b, bd.c, bd.c);
  palaces::slab(out, ring, y + 11.5, y + 11.65, ROOF, ROOF);
  // the hall
  const auto hp = px(487, 420);
  const double hx = hp[0], hz = hp[1];
  dome(out, hx, hz, y + 12, 25, 13, ZINC, 32);
  // its drum, under the dome's skirt
  auto drum = [&](double r0, double y0, double y1, const Rgb& c) {
    for (int i = 0; i < 32; i++) {
      const double a = ((double)i / 32) * kPi * 2, b = ((double)(i + 1) / 32) * kPi * 2;
      out.quad({{{hx + jsCos(a) * r0, y0, hz + jsSin(a) * r0}, {hx + jsCos(b) * r0, y0, hz + jsSin(b) * r0}, {hx + jsCos(b) * r0, y1, hz + jsSin(b) * r0}, {hx + jsCos(a) * r0, y1, hz + jsSin(a) * r0}}},
               {jsCos((a + b) / 2), 0, jsSin((a + b) / 2)}, UV, c, 0);
    }
  };
  drum(25, y + 11.6, y + 12.1, DARK);
  // the zinc's seams
  for (int k = 0; k < 16; k++) {
    const double a = ((double)k / 16) * kPi * 2;
    for (int i = 0; i < 5; i++) {
      const double t0 = ((double)i / 5) * (kPi / 2), t1 = ((double)(i + 1) / 5) * (kPi / 2);
      strut(out, {hx + jsCos(a) * jsCos(t0) * 25.03, y + 12 + jsSin(t0) * 13.03, hz + jsSin(a) * jsCos(t0) * 25.03},
            {hx + jsCos(a) * jsCos(t1) * 25.03, y + 12 + jsSin(t1) * 13.03, hz + jsSin(a) * jsCos(t1) * 25.03}, 0.09, 0.05, shade(ZINC, 0.8), 0, false);
    }
  }
  // the glass collar of the Rue Musicale round it, a band 9 m wide, its bars across
  const std::array<std::array<double, 2>, 11> collar = {{{590, 215}, {625, 250}, {648, 300}, {652, 350}, {640, 400}, {610, 440}, {570, 490}, {520, 528}, {460, 540}, {405, 515}, {370, 480}}};
  for (size_t i = 0; i + 1 < collar.size(); i++) {
    const auto pa = px(collar[i][0], collar[i][1]), pb = px(collar[i + 1][0], collar[i + 1][1]);
    const double ax = pa[0], az = pa[1], bx = pb[0], bz = pb[1];
    strut(out, {ax, y + 12.6, az}, {bx, y + 12.6, bz}, 8.4, 0.5, GLASS, 0);
    const int n = 4;
    for (int k = 0; k <= n; k++) {
      const double t = (double)k / n, x = ax + (bx - ax) * t, z = az + (bz - az) * t, l = jsHypot({x - hx, z - hz}), ux = (x - hx) / l, uz = (z - hz) / l;
      strut(out, {x - ux * 4.2, y + 12.92, z - uz * 4.2}, {x + ux * 4.2, y + 12.92, z + uz * 4.2}, 0.14, 0.08, BAR, 0, false);
    }
    strut(out, {ax, y + 9.5, az}, {bx, y + 9.5, bz}, 8.2, 6, RIBBON, 0, false);
  }
  // the Rue Musicale: its long wall and dark roof beam, from the Fontaine aux Lions' side to the Avenue
  const auto sp = px(240, 470), ep = px(700, 105);
  const double sa = sp[0], sb = sp[1], ea = ep[0], eb = ep[1];
  strut(out, {sa, y + 14, sb}, {ea, y + 14, eb}, 7, 6.2, CREAM, 0);
  strut(out, {sa, y + 17.4, sb}, {ea, y + 17.4, eb}, 9.2, 0.8, DARK, 0);
  const double dx = (ea - sa) / jsHypot({ea - sa, eb - sb}), dz = (eb - sb) / jsHypot({ea - sa, eb - sb});
  strut(out, {sa, y + 14.4, sb}, {ea, y + 14.4, eb}, 7.08, 1.2, RIBBON, 0, false);
  // the studios, stepping up its west side
  const std::array<std::array<double, 3>, 4> studios = {{{318, 362, 15.5}, {345, 288, 16.5}, {375, 225, 17.5}, {405, 150, 18.5}}};
  for (const auto& st : studios) {
    const double h = st[2];
    const auto cp = px(st[0], st[1]);
    const double cx = cp[0], cz = cp[1];
    strut(out, {cx - dz * -5 - dx * 7, y + 11.5 + (h - 11.5) / 2, cz + dx * -5 - dz * 7}, {cx - dz * -5 + dx * 7, y + 11.5 + (h - 11.5) / 2, cz + dx * -5 + dz * 7}, 13, h - 11.5,
          shade(CREAM, 0.96), 0);
    strut(out, {cx - dz * -5 - dx * 7, y + h - 2, cz + dx * -5 - dz * 7}, {cx - dz * -5 + dx * 7, y + h - 2, cz + dx * -5 + dz * 7}, 13.06, 1.1, RIBBON, 0, false);
    strut(out, {cx - dz * -5 - dx * 7.1, y + h + 0.06, cz + dx * -5 - dz * 7.1}, {cx - dz * -5 + dx * 7.1, y + h + 0.06, cz + dx * -5 + dz * 7.1}, 13.2, 0.14, BAND, 0, false);
  }
  // the zinc petals over the museum
  const std::array<std::array<double, 6>, 2> petals = {{{445, 135, 555, 215, 17, 10}, {535, 245, 610, 352, 16, 10}}};
  for (const auto& pt : petals) {
    const auto ap = px(pt[0], pt[1]), bp = px(pt[2], pt[3]);
    const double h = pt[4], w = pt[5];
    strut(out, {ap[0], y + 11.5, ap[1]}, {bp[0], y + h, bp[1]}, w, 2.2, ZINC, 0);
    strut(out, {ap[0], y + 12.6, ap[1]}, {bp[0], y + h + 0.8, bp[1]}, w * 0.55, 1.6, shade(ZINC, 1.08), 0);
  }
  // the white half-domes and the small round rooflights on the terraces
  const Rgb WHITE = hex("#cbc9c2");
  const std::array<std::array<double, 3>, 5> domes = {{{335, 165, 6.6}, {275, 590, 3.9}, {665, 355, 3}, {660, 175, 3.3}, {442, 560, 1.7}}};
  for (const auto& d : domes) {
    const auto xz = px(d[0], d[1]);
    const double r = d[2];
    dome(out, xz[0], xz[1], y + 11.5, r, r * 0.95, WHITE, 14);
  }
}

}  // namespace batch6_cite
}  // namespace geo
