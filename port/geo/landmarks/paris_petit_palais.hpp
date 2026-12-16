// landmarks/paris/petit-palais.ts — the Petit Palais (colonnade front, entrance arch and gate, dome, wings round the garden court).
// Line-by-line; `// petit-palais.ts:N`.
#pragma once
#include "paris_palaces_common.hpp"
#include "paris_minor_sculpt.hpp"

namespace geo {
namespace petit_palais_ts {
using namespace palaces;
using minor_sculpt::Relief;
using minor_sculpt::Pose;
using minor_sculpt::V;

constexpr double HX = 70, HZ = 46;                   // petit-palais.ts:12
constexpr double BAR_Z = -14.5;
constexpr double WING_EAVE = 13, WING_RISE = 3.2;
inline const std::vector<double> WING = {-66, -20, -40, 45, 36, 45, 45, 34, 60, -20};
constexpr double COURT_R = 30, COURT_Z = -14;
constexpr double ROT_NE[2] = {-29, 39};
constexpr double ROT_SE[2] = {38, 34};
constexpr double ROT_R = 6.2;
constexpr double DOME_R = 4.6, DOME_H = 4.4;
constexpr int COL_N = 22;

// :163 the two wings round the garden, the peristyle on the court, and the round pavilions at the wings' ends
inline void wings(MeshBuilder& out) {
  const Pal p = palette("#d4c8ac", "#4a5156");
  Ring court;
  for (int i = 0; i <= 16; i++) { const double a = -M_PI / 2 + ((double)i / 16) * M_PI; court.push_back({jsSin(a) * COURT_R, COURT_Z + jsCos(a) * COURT_R}); }
  {
    ExtrudeOpts o; o.eaves = WING_EAVE; o.storeys = {{1.0, 7.2, false, 0.4}}; o.bay = 4.6; o.win = 2; o.rise = WING_RISE; o.inset = 2.2; o.dormers = false;
    extrude(out, {pts(WING), court}, p, o);
  }
  // the Ionic peristyle round the court, under a plain entablature
  for (int i = 1; i < COL_N; i++) {
    const double a = -M_PI / 2 + ((double)i / COL_N) * M_PI;
    ColumnOpts co; co.order = ColumnOrder::ionic; co.tier = ColumnTier::mid; co.heading = a;
    classicalColumn(out, jsSin(a) * (COURT_R - 1.3), COURT_Z + jsCos(a) * (COURT_R - 1.3), 0.4, 7.4, 0.36, shade(p.stone, 1.08), co);
  }
  for (int i = 0; i < 16; i++) {
    const double a0 = -M_PI / 2 + ((double)i / 16) * M_PI, a1 = -M_PI / 2 + (((double)i + 1) / 16) * M_PI;
    beam(out, {jsSin(a0) * (COURT_R - 1.3), 7.9, COURT_Z + jsCos(a0) * (COURT_R - 1.3)}, {jsSin(a1) * (COURT_R - 1.3), 7.9, COURT_Z + jsCos(a1) * (COURT_R - 1.3)}, 0.5, shade(p.stone, 0.95));
  }
  // the round pavilions at the wings' far ends: a drum, its cornice, a low slate dome
  for (const double* xz : {ROT_NE, ROT_SE}) {
    const double x = xz[0], z = xz[1];
    prism(out, x, z, 0, WING_EAVE + 3, ROT_R, 14, p.stone, FIXED);
    prism(out, x, z, WING_EAVE + 2.4, WING_EAVE + 3.4, ROT_R + 0.5, 14, p.trim, FIXED);
    const Rgb rib = shade(p.stone, 1.05);
    dome(out, x, z, WING_EAVE + 3.4, ROT_R * 0.92, 3.4, p.slate, 14, &rib);
  }
}

inline Pose P_(V hip, V chest, V head) { Pose p; p.hip = hip; p.chest = chest; p.head = head; return p; }

}  // namespace petit_palais_ts

// petit-palais.ts:30
inline void petitPalais(MeshBuilder& out, const Fit& /*fit*/) {
  using namespace petit_palais_ts;
  const Rgb stone = hex("#c6bca6");
  const Rgb deep = shade(stone, 0.82);
  const Rgb shadow{0.32, 0.31, 0.3};
  const Rgb slate = hex("#4f565b");
  const Rgb gold{0.86, 0.68, 0.28};
  // the plan is drawn in metres off the IGN aerial, so the footprint's own size is not asked
  const double hx = HX;
  const double hz = HZ;
  const double front = -hz;
  const double wall = 17;
  // the front bar along the avenue, its back wall at BAR_Z; behind it the D: two wings round the semicircular garden court
  const double barZ = BAR_Z;
  block(out, -hx, hx, front + 3, barZ, 0, wall, stone);
  block(out, -hx - 0.3, hx + 0.3, front + 2.6, barZ + 0.3, wall, wall + 1, deep);
  wings(out);
  // the slate roofs, hipped, behind the balustrade
  out.quad({{{-hx, wall + 1, front + 3}, {hx, wall + 1, front + 3}, {hx - 5, wall + 6, front + 8}, {-hx + 5, wall + 6, front + 8}}}, {0, 0.7, -0.7}, UVQ, slate, FIXED);
  block(out, -hx + 5, hx - 5, front + 8, barZ - 5, wall + 1, wall + 6, slate);
  // the balustrade along the front
  block(out, -hx, hx, front + 2.4, front + 3.2, wall + 1, wall + 1.25, shade(stone, 1.03));
  for (double x = -hx + 0.3; x < hx; x += 0.45) box(out, x, wall + 1.7, front + 2.8, 0.07, 0.45, 0.07, stone, FIXED);
  block(out, -hx, hx, front + 2.4, front + 3.2, wall + 2.15, wall + 2.4, shade(stone, 1.05));

  // the colonnade: paired Ionic columns along the front, the tall arched windows in shadow behind them
  auto colonnade = [&](double x0, double x1) {
    for (double x = x0 + 2; x <= x1 - 2 + 0.01; x += 5.2) {
      for (double dx : {-0.6, 0.6}) {
        ColumnOpts co; co.order = ColumnOrder::ionic; co.tier = ColumnTier::mid; co.heading = M_PI;
        classicalColumn(out, x + dx, front + 1.5, 1.5, wall - 1, 0.42, shade(stone, 1.08), co);
      }
      block(out, x + 1.4, x + 3.8, front + 2.95, front + 3, 2.5, wall - 3, shadow);
      prism(out, x + 2.6, front + 2.97, wall - 3, wall - 1.6, 1.2, 10, shadow, FIXED, 0.3);
    }
    block(out, x0, x1, front, front + 3, 0, 1.5, shade(stone, 0.92));
    block(out, x0, x1, front + 0.8, front + 3, wall - 0.8, wall + 1, shade(stone, 1.02));
  };
  colonnade(-hx + 12, -12);
  colonnade(12, hx - 12);

  // the end pavilions, a little proud
  for (double sx : {-1.0, 1.0}) {
    const double xa = sx > 0 ? hx - 12 : -hx;
    const double xb = sx > 0 ? hx : -hx + 12;
    block(out, xa, xb, front - 1, front + 4, 0, wall + 3, stone);
    block(out, xa - 0.3, xb + 0.3, front - 1.3, front + 4, wall + 3, wall + 4, deep);
    const double cx = (xa + xb) / 2;
    // the small ribbed dome behind each end pavilion's pediment
    prism(out, cx, front + 11, wall + 4, wall + 6.5, DOME_R, 12, stone, FIXED);
    const Rgb rib = shade(stone, 1.05);
    dome(out, cx, front + 11, wall + 6.5, DOME_R * 0.96, DOME_H, hex("#4a5156"), 12, &rib);
    block(out, cx - 2, cx + 2, front - 1.05, front - 1, 3, wall - 2, shadow);
    prism(out, cx, front - 1.02, wall - 2, wall - 0.4, 2, 10, shadow, FIXED, 0.4);
  }

  // the entrance. The arch, a stone ring standing clear over the attic, its recess, the walls round it
  const double zE = front - 4;
  const double yS = 15.5;   // the great arch's springing
  const double R0 = 8.3, R1 = 10.9;
  block(out, -16.5, 16.5, zE + 7, front + 6, 0, wall + 2, stone);
  for (double s : {-1.0, 1.0}) block(out, std::min(s * R0, s * 16.5), std::max(s * R0, s * 16.5), zE, zE + 6.6, 2.6, yS, stone);
  // the ring: its face, its crown, its soffit, all the way back
  for (int i = 0; i < 18; i++) {
    const double a0 = ((double)i / 18) * M_PI, a1 = (((double)i + 1) / 18) * M_PI, am = (a0 + a1) / 2;
    auto P = [&](double a, double r, double z) -> V3 { return {jsCos(a) * r, yS + jsSin(a) * r, z}; };
    out.quad({{P(a0, R0, zE), P(a1, R0, zE), P(a1, R1, zE), P(a0, R1, zE)}}, {0, 0, -1}, UVQ, shade(stone, 1.05), FIXED);
    out.quad({{P(a0, R1, zE), P(a1, R1, zE), P(a1, R1, zE + 6.6), P(a0, R1, zE + 6.6)}}, {jsCos(am), jsSin(am), 0}, UVQ, shade(stone, 0.9), FIXED);
    out.quad({{P(a1, R0, zE), P(a0, R0, zE), P(a0, R0, zE + 6.6), P(a1, R0, zE + 6.6)}}, {-jsCos(am), -jsSin(am), 0}, UVQ, shade(stone, 0.66), FIXED);
    // the dentils round its outer edge
    box(out, jsCos(am) * (R1 + 0.1), yS + jsSin(am) * (R1 + 0.1), zE - 0.1, 0.17, 0.17, 0.25, shade(stone, 1.08), FIXED);
    out.quad({{P(a0, R0 + 0.5, zE - 0.05), P(a1, R0 + 0.5, zE - 0.05), P(a1, R0 + 0.8, zE - 0.05), P(a0, R0 + 0.8, zE - 0.05)}}, {0, 0, -1}, UVQ, shade(stone, 0.8), FIXED);
    // and the wall at the back of the recess, round the inner arch: the tympanum
    out.quad({{P(a0, 5.1, zE + 6.6), P(a1, 5.1, zE + 6.6), P(a1, R0, zE + 6.6), P(a0, R0, zE + 6.6)}}, {0, 0, -1}, UVQ, shade(stone, 0.82), FIXED);
  }
  // the back wall under the springing, the inner arch with the gate and the glass over it
  const double yI = 8.9;
  arcade(out, zE + 6.6, -R0, R0, 2.6, yS, {0}, 9.2, yI - 2.6 + 4.6, 0.3, shade(stone, 0.82), shade(stone, 0.6), Rgb{0.16, 0.24, 0.3}, 12);
  archRing(out, zE + 6.6, 0, yI, 4.6, 5.3, 0.25, shade(stone, 0.96), shade(stone, 1.05), 10);
  // the gilded gate across the opening: its bars, its rails, the scrolls in its head and its crest
  const double zg = zE + 6.4;
  for (double x = -4.5; x <= 4.51; x += 0.6) box(out, x, 5.8, zg, 0.045, 3.2, 0.045, gold, FIXED);
  box(out, 0, 5.8, zg, 0.1, 3.2, 0.08, gold, FIXED);
  for (double y : {2.8, 5.2, 7.2, 9.0}) box(out, 0, y, zg, 4.6, 0.07, 0.05, gold, FIXED);
  for (int i = 0; i < 12; i++) {
    const double a0 = ((double)i / 12) * M_PI, a1 = (((double)i + 1) / 12) * M_PI;
    beam(out, {jsCos(a0) * 2.7, 6.4 + jsSin(a0) * 2.7, zg}, {jsCos(a1) * 2.7, 6.4 + jsSin(a1) * 2.7, zg}, 0.06, gold);
    beam(out, {jsCos(a0) * 4.6, yI + jsSin(a0) * 4.6, zg - 0.1}, {jsCos(a1) * 4.6, yI + jsSin(a1) * 4.6, zg - 0.1}, 0.06, gold);
  }
  // the tympanum's relief: the group in the middle, those leaning away either side
  Relief ty(out, 0, yS, zE + 6.55, shade(stone, 0.98), 0.5);
  {
    Pose p = P_({0, 0.8, 0.25}, {0.1, 2, 0.3}, {0.15, 3, 0.3});
    p.k = 0.75; p.coarse = true;
    p.armL = std::array<V, 2>{V{-0.8, 2.1, 0.32}, V{-1.2, 3, 0.32}};
    p.armR = std::array<V, 2>{V{0.9, 2, 0.32}, V{1.3, 1.1, 0.32}};
    p.skirt = minor_sculpt::Skirt{{0, -0.6, 0.25}, 1};
    minor_sculpt::figure(ty, p);
  }
  for (double s : {-1.0, 1.0}) {
    {
      Pose p = P_({s * 3.8, -1.2, 0.2}, {s * 3.1, -0.1, 0.25}, {s * 2.6, 0.75, 0.28});
      p.k = 0.72; p.coarse = true;
      p.armL = std::array<V, 2>{V{s * 4, 0.2, 0.28}, V{s * 4.6, 0.9, 0.28}};
      p.legL = std::array<V, 2>{V{s * 5, -1.7, 0.22}, V{s * 6.2, -2, 0.22}};
      p.legR = std::array<V, 2>{V{s * 4.6, -2, 0.22}, V{s * 5.8, -2.6, 0.22}};
      minor_sculpt::figure(ty, p);
    }
    // and the scrolled carving of the jambs, as long panels
    block(out, s * 7.1 - 0.55, s * 7.1 + 0.55, zE + 6.4, zE + 6.6, 2.6, yS, shade(stone, 0.92));
  }
  // the three columns a side on their pedestals, the entablature breaking over them, the attic returning to the colonnade's
  for (double s : {-1.0, 1.0}) {
    for (double x : {9.7, 12.2, 15.0}) {
      block(out, s * x - 0.95, s * x + 0.95, zE - 1.7, zE, 2.6, 4.2, shade(stone, 1.03));
      ColumnOpts co; co.order = ColumnOrder::ionic; co.tier = ColumnTier::near; co.heading = M_PI;
      classicalColumn(out, s * x, zE - 0.85, 4.2, yS - 0.9, 0.82, shade(stone, 1.08), co);
    }
    block(out, std::min(s * 8.3, s * 16.7), std::max(s * 8.3, s * 16.7), zE - 1.7, zE + 6.6, yS - 0.9, yS + 1.5, shade(stone, 1.05));
    // the winged figure at the arch's shoulder
    block(out, s * 13.4 - 1.5, s * 13.4 + 1.5, zE - 1.2, zE + 2, yS + 1.5, yS + 2.2, stone);
    Relief sh(out, s * 13.4, yS + 2.2, zE - 0.2, shade(stone, 1.06), 0.8);
    {
      Pose p = P_({0, 1.2, 0.3}, {-s * 0.15, 2.4, 0.35}, {-s * 0.25, 3.25, 0.35});
      p.k = 0.45;
      p.armL = std::array<V, 2>{V{-0.75, 2.5, 0.4}, V{s * 0.2 - 1.2, 3.3, 0.4}};
      p.armR = std::array<V, 2>{V{0.75, 2.5, 0.4}, V{s * 0.2 + 1.1, 3.3, 0.4}};
      p.legL = std::array<V, 2>{V{-0.3, 0.6, 0.35}, V{-0.5, 0.02, 0.45}};
      p.legR = std::array<V, 2>{V{0.3, 0.6, 0.35}, V{0.5, 0.02, 0.45}};
      minor_sculpt::figure(sh, p);
    }
    sh.wing({s * 0.5, 2.5, 0.05}, s > 0 ? 1 : 2.15, s > 0 ? 1.3 : 1.85, 2.4, 5);
    // the group at the stairs' foot
    block(out, s * 16.4 - 2.1, s * 16.4 + 2.1, zE - 6.4, zE - 2.6, 0, 2.2, shade(stone, 0.92));
    Relief g(out, s * 16.4, 2.2, zE - 5, shade(stone, 1.05), 0.8);
    {
      Pose p = P_({0, 1.75, 0.35}, {s * -0.1, 3, 0.35}, {s * -0.15, 4, 0.35});
      p.k = 0.62;
      p.armL = std::array<V, 2>{V{-0.75, 3.1, 0.4}, V{-0.5, 2, 0.45}};
      p.armR = std::array<V, 2>{V{0.8, 3.1, 0.4}, V{0.45, 2, 0.45}};
      p.skirt = minor_sculpt::Skirt{{0, 0.05, 0.3}, 0.9};
      minor_sculpt::figure(g, p);
    }
    for (double d : {-1.0, 1.0}) {
      Pose p = P_({d * 1.2, 0.8, 0.45}, {d * 1.15, 1.75, 0.45}, {d * 1.1, 2.5, 0.45});
      p.k = 0.48;
      p.armL = std::array<V, 2>{V{d * 0.75, 1.7, 0.5}, V{d * 0.5, 1.2, 0.55}};
      p.legL = std::array<V, 2>{V{d * 1.55, 0.45, 0.6}, V{d * 1.8, 0.03, 0.7}};
      minor_sculpt::figure(g, p);
    }
  }
  // the attic across the back of the arch, over the colonnade's balustrade
  block(out, -16.7, 16.7, zE + 7, front + 6, yS + 1.5, yS + 2.4, shade(stone, 1.03));
  // the flight of steps, its middle carpet of stone
  for (int i = 0; i < 12; i++) {
    const double zs = zE - 7.2 + i * 0.6;
    block(out, -13 - (11 - i) * 0.2, 13 + (11 - i) * 0.2, zs, i == 11 ? zE + 6.4 : zs + 0.6, 0, 0.2 + i * 0.21, shade(stone, 0.88));
  }

  // the dome over the entrance: a square base, the drum, the ribbed dome, the lantern
  const double dz = front + 12;
  block(out, -9, 9, dz - 9, dz + 9, wall + 1, wall + 5, stone);
  prism(out, 0, dz, wall + 5, wall + 10, 7.5, 16, stone, FIXED);
  for (int i = 0; i < 16; i++) {
    const double a = ((double)i / 16) * M_PI * 2;
    box(out, jsSin(a) * 7.55, wall + 7.5, dz + jsCos(a) * 7.55, 0.5, 1.4, 0.5, shadow, FIXED);
  }
  const int bands = 6;
  for (int b = 0; b < bands; b++) {
    const double t0 = (double)b / bands;
    const double t1 = ((double)b + 1) / bands;
    prism(out, 0, dz, wall + 10 + jsSin((t0 * M_PI) / 2) * 10, wall + 10 + jsSin((t1 * M_PI) / 2) * 10,
          std::max(1.0, 7.8 * jsCos((t0 * M_PI) / 2)), 16, slate, FIXED, std::max(1.0, 7.8 * jsCos((t1 * M_PI) / 2)));
  }
  for (int i = 0; i < 16; i++) {
    const double a = ((double)i / 16) * M_PI * 2;
    bool have = false;
    V3 prev{};
    for (int b = 0; b <= bands; b++) {
      const double t = (double)b / bands;
      const double r = std::max(1.0, 7.8 * jsCos((t * M_PI) / 2)) + 0.08;
      const V3 p{jsSin(a) * r, wall + 10 + jsSin((t * M_PI) / 2) * 10, dz + jsCos(a) * r};
      if (have) beam(out, prev, p, 0.12, shade(stone, 1.05));
      prev = p;
      have = true;
    }
  }
  prism(out, 0, dz, wall + 20, wall + 23, 1.1, 8, stone, FIXED, 0.9);
  prism(out, 0, dz, wall + 23, wall + 24.5, 0.9, 8, slate, FIXED, 0.1);
  prism(out, 0, dz, wall + 24.5, wall + 25.5, 0.1, 6, gold, FIXED, 0.02);
}

}  // namespace geo
