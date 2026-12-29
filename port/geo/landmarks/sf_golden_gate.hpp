// sf/golden-gate.ts — goldenGateBridgeNear and goldenGateBridge (line-by-line). `// golden-gate.ts:N` tags.
// The shared beam (golden-gate.ts:60) is gg::beam in golden_gate.hpp. The GG_* constants and goldenGateDeckY are
// src/city/sf/bridges.ts's: downtown_bridges.hpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include <array>
#include "../js_trig.hpp"
#include "../models.hpp"
#include "tune.hpp"
#include "floodlights.hpp"
#include "golden_gate.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "sf_bridges.hpp"

namespace geo {
namespace goldengate {  // golden-gate.ts module scope

using gg::beam;  // golden-gate.ts:60 the shared strut-beam

// golden-gate.ts:25 the imports from src/city/sf/bridges.ts (GG_MAIN as MAIN, GG_SIDE as SIDE, GG_DECK_HALF as DECK_HALF, goldenGateDeckY)
constexpr double MAIN = downtown_bridges::GG_MAIN;
constexpr double SIDE = downtown_bridges::GG_SIDE;
constexpr double DECK_HALF = downtown_bridges::GG_DECK_HALF;
constexpr double GG_SOUTH_ANCHORAGE = downtown_bridges::GG_SOUTH_ANCHORAGE;
constexpr double GG_FORT_POINT_ARCH = downtown_bridges::GG_FORT_POINT_ARCH;
constexpr double GG_SOUTH_END = downtown_bridges::GG_SOUTH_END;
constexpr double GG_NORTH_END = downtown_bridges::GG_NORTH_END;
using downtown_bridges::goldenGateDeckY;

// golden-gate.ts:29 (F = 0, the tag every member here is drawn with)
constexpr double F = 0;

// golden-gate.ts:31-38
constexpr Rgb ORANGE{0.755, 0.305, 0.225};   // (was .78 .25 .14: fire red in the traced light, whose shade deepens a colour; finish.hpp knows it by these numbers)
constexpr Rgb ORANGE_DARK{0.6, 0.235, 0.17};
constexpr Rgb BEACON{1.0, 0.10, 0.05};
constexpr Rgb CONCRETE{0.8, 0.78, 0.72};
constexpr Rgb PYLON_SHADE{0.58, 0.56, 0.52};
constexpr Rgb ROAD{0.2, 0.2, 0.21};
constexpr Rgb LAMP{0.72, 0.7, 0.62};
constexpr Rgb PIER{0.6, 0.6, 0.58};
constexpr Rgb ANCHOR{0.66, 0.64, 0.6};

// golden-gate.ts:51 NEAR_EDGE; the NEAR flag is a module-level variable in the TS, kept as a file-local here
constexpr double NEAR_EDGE = 4;
inline bool NEAR = false;  // golden-gate.ts:50

// golden-gate.ts:54 `box`, subdivided when this is the near level
inline void bx(MeshBuilder& out, double cx, double cy, double cz, double hx, double hy, double hz, const Rgb& c, double f) {
  if (NEAR) boxSubdivided(out, cx, cy, cz, hx, hy, hz, c, f, NEAR_EDGE);
  else box(out, cx, cy, cz, hx, hy, hz, c, f);
}

// golden-gate.ts:64-67
constexpr double TOWER_TOP = 227;
constexpr double SADDLE = 222;
constexpr double LEG_X = 16.2;
constexpr double CABLE_X = 13.9;

// golden-gate.ts:70 the main cable's height at z
inline double cableY(double z) {
  const double a = std::fabs(z);
  if (a <= MAIN / 2) {
    const double t = a / (MAIN / 2);
    return 72.5 + (SADDLE - 72.5) * t * t;
  }
  const double t = std::min(1.0, (a - MAIN / 2) / SIDE);
  // straight chord from saddle to anchorage, less a small sag
  const double anchorY = goldenGateDeckY((z > 0 ? 1.0 : (z < 0 ? -1.0 : z)) * (MAIN / 2 + SIDE)) + 3;
  return SADDLE + (anchorY - SADDLE) * t - 18 * jsSin(M_PI * t);
}

TUNE(int, CABLE_LIGHTS, 3); TUNE(double, CABLE_LIGHT, 0.55); TUNE(double, CABLE_LIGHT_FAR, 1.5); inline thread_local bool nearLevel = false; TUNE(double, TOP_LIGHT, 0.9);   // PORT-ONLY: a red light every so many cable pieces of 16 m; half sizes, m
TUNE(double, TOWER_LIT, 3.0); TUNE(double, TOWER_LIT_TOP, 0.9);   // after dark: how bright at the roadway, what is left at the top
// golden-gate.ts:84 one tower, centred at z = zc, standing on its pier top at y = y0
inline void tower(MeshBuilder& out, double zc, double y0) {
  const double deck = goldenGateDeckY(MAIN / 2); const size_t first = out.positions.size() / 3;
  // the legs: stepping in at each strut level, the across-face narrowing on the OUTSIDE
  const std::vector<double> steps = {y0, 60, 105, 142, 174, 202, TOWER_TOP - 6};
  for (int side : {-1, 1}) {
    for (size_t i = 0; i + 1 < steps.size(); i++) {
      const double ya = steps[i];
      const double yb = steps[i + 1];
      const double across = 11 - i * 0.9;  // the leg's width across the bridge
      const double along = 17 - i * 1.25;  // and along it
      const double inner = LEG_X - 5.2;
      const double cx = side * (inner + across / 2);
      bx(out, cx, (ya + yb) / 2, zc, across / 2, (yb - ya) / 2, along / 2, ORANGE, F);
      // the flutes: two proud ribs up each broad face
      for (int f : {-1, 1}) {
        bx(out, cx + f * across * 0.24, (ya + yb) / 2, zc + (along / 2 + 0.25), across * 0.12, (yb - ya) / 2 - 0.4, 0.3, ORANGE_DARK, F);
        bx(out, cx + f * across * 0.24, (ya + yb) / 2, zc - (along / 2 + 0.25), across * 0.12, (yb - ya) / 2 - 0.4, 0.3, ORANGE_DARK, F);
      }
      // the setback's ledge
      bx(out, cx, yb - 0.4, zc, across / 2 + 0.35, 0.4, along / 2 + 0.35, ORANGE, F);
    }
    // the cap over the saddle
    const double cx = side * (LEG_X - 5.2 + (11 - 6 * 0.9) / 2);
    bx(out, cx, TOWER_TOP - 3, zc, 3.4, 3, 5, ORANGE, F);
    bx(out, cx, TOWER_TOP + 0.6, zc, 2, 0.6, 3, ORANGE_DARK, F);
    box(out, cx, TOWER_TOP + 1.2 + TOP_LIGHT, zc, TOP_LIGHT * 0.7, TOP_LIGHT, TOP_LIGHT * 0.7, BEACON, EMIT);   // PORT-ONLY: the red beacon
  }
  // the portal struts above the deck, the openings between them growing shorter to the top
  const double inner = LEG_X - 5.2;
  const std::array<std::array<double, 2>, 5> portals = {{{105, 113}, {142, 149}, {174, 180}, {202, 208}, {212, TOWER_TOP - 2}}};
  for (const auto& pr : portals) {
    const double ya = pr[0];
    const double yb = pr[1];
    bx(out, 0, (ya + yb) / 2, zc, inner + 0.5, (yb - ya) / 2, 5.5, ORANGE, F);
    // the strut's own recessed panel, front and back
    bx(out, 0, (ya + yb) / 2, zc + 5.6, inner - 1.5, (yb - ya) / 2 - 1.2, 0.2, ORANGE_DARK, F);
    bx(out, 0, (ya + yb) / 2, zc - 5.6, inner - 1.5, (yb - ya) / 2 - 1.2, 0.2, ORANGE_DARK, F);
  }
  // under the deck: the portal the road sits on, and two X's down to the pier
  bx(out, 0, deck - 9.5, zc, inner + 0.5, 1.8, 5, ORANGE, F);
  const double yTop = deck - 11.5;
  const double yMid = (y0 + yTop) / 2;
  const std::array<std::array<double, 2>, 2> xs = {{{y0 + 2, yMid}, {yMid, yTop}}};
  for (const auto& pr : xs) {
    const double ya = pr[0];
    const double yb = pr[1];
    for (double zf : {-4.5, 4.5}) {
      beam(out, V3{-inner, ya, zc + zf}, V3{inner, yb, zc + zf}, 2.2, 2.2, ORANGE);
      beam(out, V3{inner, ya, zc + zf}, V3{-inner, yb, zc + zf}, 2.2, 2.2, ORANGE);
    }
    bx(out, 0, yb, zc, inner, 1.2, 5, ORANGE, F);
  }
  floodlights(out, [&](const V3& p, const V3&, const Rgb&) { return Beam{p[1] < deck ? TOWER_LIT * 0.35 : TOWER_LIT * (1 - (1 - TOWER_LIT_TOP) * (p[1] - deck) / (TOWER_TOP - deck)), 0.3}; }, first);   // the lamps at the towers' feet, fading upwards
}

// golden-gate.ts:133 the main cables over the whole length, as straight segments following the curve
inline void cables(MeshBuilder& out) {
  const double ends = MAIN / 2 + SIDE;
  const double step = 16;
  for (double x : {-CABLE_X, CABLE_X}) {
    for (double z = -ends; z < ends; z += step) {
      const double z1 = std::min(ends, z + step);
      beam(out, V3{x, cableY(z), z}, V3{x, cableY(z1), z1}, 0.95, 0.95, ORANGE, false);
      if (const int k = (int)std::lround((z + ends) / step); k % CABLE_LIGHTS == 2) { const double s = nearLevel ? CABLE_LIGHT : CABLE_LIGHT_FAR; box(out, x, cableY(z) + 0.6 + s, z, s, s, s, BEACON, EMIT); }   // PORT-ONLY: the red lights along the cables
    }
  }
}

// golden-gate.ts:145 the suspenders: a pair of ropes every 15.24 m, from the cable down to the truss's top chord
inline void suspenders(MeshBuilder& out) {
  const double P = 15.24;
  const double ends = MAIN / 2 + SIDE - 10;
  for (double z = -ends; z <= ends; z += P) {
    if (std::fabs(std::fabs(z) - MAIN / 2) < 12) continue;  // not through the towers
    const double top = cableY(z);
    const double bottom = goldenGateDeckY(z) + 0.4;
    if (top - bottom < 1.5) continue;
    // (the pair as one member: 36 cm apart)
    for (int side : {-1, 1}) bx(out, side * (CABLE_X - 0.2), (top + bottom) / 2, z, 0.07, (top - bottom) / 2, 0.25, ORANGE, F);
  }
}

// ---- port only: the deck as a rider sees it (NEAR). The walks lie at the profile's height, where the OSM sidewalks and with them the riders are; the road lies a kerb lower.
constexpr double ROAD_HALF = 9.5, KERB = 0.16, LANE_W = 3.05, WALK_OUT = 13.62, PAINT_UP = 0.012;   // six lanes of 10 ft between the kerbs
constexpr double GUARD_X = 9.85, GUARD_H = 1.37, GUARD_POST = 2.54, RAIL_X = 13.5, RAIL_H = 1.22, PICKET = 0.4, PICKET_W = 0.07;
constexpr double DASH = 3, DASH_STEP = 12, JOINT_STEP = 15.24, WALK_JOINT = 3.81;
constexpr Rgb WALK{0.62, 0.61, 0.58}, WALK_GAP{0.34, 0.33, 0.31}, LINE_WHITE{0.86, 0.86, 0.83}, LINE_YELLOW{0.82, 0.62, 0.16}, JOINT_STEEL{0.36, 0.36, 0.37}, BARRIER{0.7, 0.69, 0.66};
inline double roadY(double z) { return goldenGateDeckY(z) - KERB; }
/** a flat strip on the deck, from x0 to x1 and za to zb, lying on y */
inline void strip(MeshBuilder& out, double x0, double x1, double za, double zb, const std::function<double(double)>& y, const Rgb& c) {
  const double ya = y(za) + PAINT_UP, yb = y(zb) + PAINT_UP;
  out.quad({{V3{x0, yb, zb}, V3{x1, yb, zb}, V3{x1, ya, za}, V3{x0, ya, za}}}, V3{0, 1, 0}, {{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}}, c, F);
}
inline bool byTower(double z) { return std::fabs(std::fabs(z) - MAIN / 2) < 9.5; }   // the legs stand there: no rails
inline void every(double step, double z0, double z1, const std::function<void(double)>& f) { for (double k = std::ceil(z0 / step - 1e-6); k * step < z1 - 1e-6; k++) f(k * step); }
/** road, walks, paint, joints and rails from z0 to z1 */
inline void rideDeck(MeshBuilder& out, double z0, double z1) {
  slopedSlab(out, 0, ROAD_HALF, z0, z1, roadY, 0.7 - KERB, ROAD, F, NEAR_EDGE);
  for (int s : {-1, 1}) slopedSlab(out, s * (ROAD_HALF + WALK_OUT) / 2, (WALK_OUT - ROAD_HALF) / 2, z0, z1, goldenGateDeckY, 0.7, WALK, F, NEAR_EDGE);
  for (double z = z0; z < z1 - 1e-6; z += JOINT_STEP) {   // lines that run on, the barrier in the middle, the long rails
    const double b = std::min(z1, z + JOINT_STEP);
    const auto run = [&](double x, double h, double w, double t, const Rgb& c) { beam(out, V3{x, goldenGateDeckY(z) + h, z}, V3{x, goldenGateDeckY(b) + h, b}, w, t, c, false); };
    run(0, 0.32 - KERB, 0.34, 0.64, BARRIER);
    for (int s : {-1, 1}) {
      strip(out, s * 0.42 - 0.06, s * 0.42 + 0.06, z, b, roadY, LINE_YELLOW); strip(out, s * 9.15 - 0.06, s * 9.15 + 0.06, z, b, roadY, LINE_WHITE);
      if (byTower((z + b) / 2)) continue;
      run(s * GUARD_X, GUARD_H, 0.1, 0.1, ORANGE); for (double h : {0.45, 0.9}) run(s * GUARD_X, h, 0.04, 0.04, ORANGE_DARK);
      run(s * RAIL_X, RAIL_H, 0.14, 0.09, ORANGE); run(s * RAIL_X, 0.14, 0.08, 0.08, ORANGE);
    }
  }
  every(DASH_STEP, z0, z1, [&](double z) { if (z + DASH > z1) return; for (int s : {-1, 1}) for (int k : {1, 2}) strip(out, s * k * LANE_W - 0.06, s * k * LANE_W + 0.06, z, z + DASH, roadY, LINE_WHITE); });
  every(JOINT_STEP, z0, z1, [&](double z) { const bool big = std::fmod(std::fabs(jsRound(z / JOINT_STEP)), 4) == 0; const double w = big ? 0.22 : 0.05;
    for (int s : {-1, 1}) { strip(out, s > 0 ? 0.55 : -ROAD_HALF, s > 0 ? ROAD_HALF : -0.55, z - w, z + w, [](double q) { return roadY(q) + 0.004; }, big ? JOINT_STEEL : WALK_GAP); if (big) strip(out, s > 0 ? ROAD_HALF : -WALK_OUT, s > 0 ? WALK_OUT : -ROAD_HALF, z - 0.15, z + 0.15, goldenGateDeckY, JOINT_STEEL); } });
  every(WALK_JOINT, z0, z1, [&](double z) { if (std::fmod(std::fabs(jsRound(z / WALK_JOINT)), 16) == 0) return; for (int s : {-1, 1}) strip(out, s > 0 ? ROAD_HALF + 0.2 : -WALK_OUT, s > 0 ? WALK_OUT : -ROAD_HALF - 0.2, z - 0.012, z + 0.012, goldenGateDeckY, WALK_GAP); });
  every(GUARD_POST, z0, z1, [&](double z) { if (byTower(z)) return; const double y = goldenGateDeckY(z); for (int s : {-1, 1}) { box(out, s * GUARD_X, y + GUARD_H / 2, z, 0.05, GUARD_H / 2, 0.06, ORANGE, F); box(out, s * RAIL_X, y + RAIL_H / 2, z, 0.06, RAIL_H / 2, 0.06, ORANGE, F); } });
  every(PICKET, z0, z1, [&](double z) { if (byTower(z)) return; const double y0 = goldenGateDeckY(z) + 0.14, y1 = y0 + RAIL_H - 0.18, w = PICKET_W / 2;   // flat bars, seen from both sides
    for (int s : {-1, 1}) for (int n : {-1, 1}) { const double x = s * RAIL_X + n * 0.012, a = z - n * w, b = z + n * w; out.quad({{V3{x, y0, b}, V3{x, y0, a}, V3{x, y1, a}, V3{x, y1, b}}}, V3{(double)n, 0, 0}, {{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}}, ORANGE, F); } });
}
/** a lamp standard of 1937 on the line of the guard rail: a stepped post, an arm over the road, the lantern under it */
inline void lampPost(MeshBuilder& out, int side, double z) {
  const double x = side * GUARD_X, y = goldenGateDeckY(z);
  box(out, x, y + 0.45, z, 0.24, 0.45, 0.24, ORANGE, F); box(out, x, y + 3.2, z, 0.14, 2.4, 0.14, ORANGE, F); box(out, x, y + 7.1, z, 0.1, 1.6, 0.1, ORANGE, F);
  beam(out, V3{x, y + 8.5, z}, V3{x - side * 1.7, y + 8.9, z}, 0.14, 0.16, ORANGE, false); box(out, x - side * 1.75, y + 8.72, z, 0.42, 0.12, 0.2, ORANGE_DARK, F); box(out, x - side * 1.75, y + 8.56, z, 0.34, 0.05, 0.16, LAMP, EMIT);   // (lit after dark; its light: sim/bridge_cars.hpp lampsOn)
}

// golden-gate.ts:159 the roadway and its stiffening trusses from z0 to z1, lamp standards along both edges
inline void deck(MeshBuilder& out, double z0, double z1, bool lamps) {
  const double panel = 15.24;  // two of the real 7.6 m panels
  const double depth = 7.6;
  // (golden-gate.ts:165-169: the roadway's `decks` side channel is a documented no-op; the ways are conformed elsewhere)
  for (double z = z0; z < z1; z += panel) {
    const double za = z;
    const double zb = std::min(z1, z + panel);
    const double ya = goldenGateDeckY(za);
    const double yb = goldenGateDeckY(zb);
    const double ym = (ya + yb) / 2;
    const double zm = (za + zb) / 2;
    // skip the stretch that passes through a tower's legs
    const bool atTower = std::fabs(std::fabs(zm) - MAIN / 2) < 9;
    // the roadway slab and its curbs, four panels at a time
    // (golden-gate.ts:172 Math.round(za / panel) % 4 === 0; here also at z0: a deck that begins between two groups had no road for its first panels, 46 m past the north pylon)
    const int m4 = ((int)jsRound(za / panel) % 4 + 4) % 4; const bool group = m4 == 0 || z == z0;
    if (group) {
      const double zg = std::min(z1, za + (4 - m4) * panel);
      const double zgm = (za + zg) / 2;
      // the graded slab target: 16 m over the main span, 6 m near shore, 4 m at NEAR
      const bool nearShore = std::fabs(zgm) > MAIN / 2 - 20;
      const double maxEdge = NEAR ? NEAR_EDGE : (nearShore ? 6 : 16);
      // (on the profile, not level at the group's middle)
      if (NEAR) rideDeck(out, za, zg);
      else slopedSlab(out, 0, DECK_HALF - 0.4, za, zg + 0.02, goldenGateDeckY, 0.7, ROAD, F, maxEdge);
      slopedSlab(out, 0, DECK_HALF, za, zg + 0.02, [](double q) { return goldenGateDeckY(q) - 0.7; }, 0.8, ORANGE_DARK, F, maxEdge);
      if (!NEAR) for (int side : {-1, 1}) beam(out, V3{side * (DECK_HALF + 0.1), goldenGateDeckY(za) + 0.6, za}, V3{side * (DECK_HALF + 0.1), goldenGateDeckY(zg) + 0.6, zg}, 0.12, 1.2, ORANGE, false);
    }
    if (atTower) continue;
    for (int side : {-1, 1}) {
      const double x = side * (DECK_HALF - 0.2);
      // top and bottom chords
      beam(out, V3{x, ya - 0.3, za}, V3{x, yb - 0.3, zb}, 0.7, 0.9, ORANGE, false);
      beam(out, V3{x, ya - depth, za}, V3{x, yb - depth, zb}, 0.7, 0.9, ORANGE, false);
      // the Warren diagonals and a vertical at each panel point
      const bool up = std::fmod(jsRound(za / panel), 2) == 0;
      beam(out, V3{x, (up ? ya - depth : ya - 0.3), za}, V3{x, (up ? yb - 0.3 : yb - depth), zb}, 0.45, 0.45, ORANGE, false);
      beam(out, V3{x, ya - depth, za}, V3{x, ya - 0.3, za}, 0.35, 0.35, ORANGE, false);
    }
    // the lamp standards, both sides every 61 m
    if (lamps && std::fmod(jsRound(za / panel), 4) == 0) {
      for (int side : {-1, 1}) {
        // on the roadway's kerb, the sidewalk between them and the rail
        if (NEAR) { lampPost(out, side, zm); continue; }
        const double x = side * (DECK_HALF - 3.2);
        bx(out, x, ym + 4.5, zm, 0.15, 4.5, 0.15, LAMP, F);
        bx(out, x - side * 0.8, ym + 9, zm, 0.8, 0.12, 0.2, LAMP, F);
      }
    }
  }
}

// golden-gate.ts:219 a stepped Art Deco concrete pylon at the end of a side span, straddling the deck
inline void pylon(MeshBuilder& out, double zc, double y0) {
  const double top = goldenGateDeckY(zc) + 14;
  for (int side : {-1, 1}) {
    for (int i = 0; i < 4; i++) {
      const double ya = y0 + ((top - y0) * i) / 4;
      const double yb = y0 + ((top - y0) * (i + 1)) / 4;
      bx(out, side * (DECK_HALF + 5), (ya + yb) / 2, zc, 5 - i * 0.7, (yb - ya) / 2, 7 - i * 0.9, CONCRETE, F);
    }
    // the Art Deco dress: deep vertical flutes down each face, in shadow, and a stepped crown under the deck
    const double x0 = side * (DECK_HALF + 5);
    for (double k : {-0.5, 0.0, 0.5}) {
      bx(out, x0 + side * 5.02, (y0 + top * 0.75) / 2, zc + k * 7, 0.05, (top * 0.75 - y0) / 2, 0.35, PYLON_SHADE, F);
      bx(out, x0 + k * 5, (y0 + top * 0.75) / 2, zc - 7.02, 0.35, (top * 0.75 - y0) / 2, 0.05, PYLON_SHADE, F);
      bx(out, x0 + k * 5, (y0 + top * 0.75) / 2, zc + 7.02, 0.35, (top * 0.75 - y0) / 2, 0.05, PYLON_SHADE, F);
    }
    bx(out, x0, top + 0.6, zc, 2.9, 0.6, 3.9, CONCRETE, F);
    bx(out, x0, top + 1.6, zc, 2.2, 0.4, 3.0, CONCRETE, F);
  }
}

// golden-gate.ts:250 the bridge itself: piers, towers, cables, deck, pylons, the Fort Point arch, the anchorages
inline void goldenGateBridge(MeshBuilder& out, const std::optional<Fit>& /*fit*/) {
  const double zS = -MAIN / 2;  // golden-gate.ts:252
  const double zN = MAIN / 2;   // golden-gate.ts:253
  // the south tower's pier and its oval fender in the strait; the north tower on its rock footing
  bx(out, 0, 6, zS, 24, 6, 14, PIER, F);
  for (int i = 0; i < 28; i++) {
    const double a0 = ((double)i / 28) * M_PI * 2;
    const double a1 = ((double)(i + 1) / 28) * M_PI * 2;
    beam(out, V3{jsCos(a0) * 62, 2.2, zS + jsSin(a0) * 34}, V3{jsCos(a1) * 62, 2.2, zS + jsSin(a1) * 34}, 3, 4.4, PIER);
  }
  bx(out, 0, 7, zN, 23, 7, 13, PIER, F);
  tower(out, zS, 12);
  tower(out, zN, 14);
  cables(out);
  suspenders(out);
  // the deck: the main span and both side spans, then the approaches
  deck(out, -(MAIN / 2 + SIDE), MAIN / 2 + SIDE, true);
  // the pylons at the ends of the side spans
  const double zSa = -(MAIN / 2 + SIDE);
  const double zNa = MAIN / 2 + SIDE;
  pylon(out, zSa, 0);
  pylon(out, zNa, 0);
  // the Fort Point arch: a steel arch from S1 over the old fort's courtyard to Pylon S2
  const double a0 = zSa;
  const double a1 = a0 - GG_FORT_POINT_ARCH;
  pylon(out, a1, 0);
  for (double x : {-DECK_HALF + 1, DECK_HALF - 1}) {
    std::optional<V3> prev;
    for (int i = 0; i <= 16; i++) {
      const double t = (double)i / 16;
      const double z = a0 + (a1 - a0) * t;
      // the arch's crown 3 m under the deck over it
      const double y = 18 + (goldenGateDeckY((a0 + a1) / 2) - 3 - 18) * jsSin(M_PI * t);
      const V3 p{x, y, z};
      if (prev) beam(out, *prev, p, 1.6, 2.4, ORANGE);
      if (i % 2 == 0 && i > 0 && i < 16) beam(out, p, V3{x, goldenGateDeckY(z) - 1.2, z}, 0.6, 0.6, ORANGE);
      prev = p;
    }
  }
  // the anchorage blocks, their tops just under the deck they carry
  const double hS = GG_SOUTH_ANCHORAGE / 2;
  const double topS = goldenGateDeckY(a1 - hS) - 1.5;
  const double topN = goldenGateDeckY(zNa + 30) - 1.5;
  bx(out, 0, topS / 2, a1 - hS, 24, topS / 2, hS - 1, ANCHOR, F);
  // its Art Deco banding: shadowed vertical recesses down both long faces, a stepped coping
  for (int k = -3; k <= 3; k++) {
    for (int sd : {-1, 1}) bx(out, sd * 24.03, topS * 0.45, a1 - hS + k * (hS - 2) / 3.5, 0.05, topS * 0.42, 0.6, PYLON_SHADE, F);
  }
  bx(out, 0, topS + 0.4, a1 - hS, 24.4, 0.4, hS - 0.6, ANCHOR, F);
  bx(out, 0, topN / 2, zNa + 30, 24, topN / 2, 26, ANCHOR, F);
  // THE STEEL ENDS WHERE THE STRAIGHT DOES (bridges.ts GG_SOUTH_END, GG_NORTH_END)
  deck(out, GG_SOUTH_END, zSa, false);
  pylon(out, GG_SOUTH_END, 10);
  deck(out, zNa, GG_NORTH_END, true);
  for (double z = zNa + 30; z <= GG_NORTH_END; z += 40) {
    const double top = goldenGateDeckY(z) - 8;
    for (int side : {-1, 1}) bx(out, side * (DECK_HALF - 2), top / 2 + 10, z, 1, top / 2 - 10, 1, ORANGE, F);
    bx(out, 0, top - 0.5, z, DECK_HALF - 1, 0.6, 1, ORANGE, F);
  }
}

}  // namespace goldengate

// golden-gate.ts:250 the FAR level, exported too
inline void goldenGateBridge(MeshBuilder& out, const std::optional<Fit>& fit = std::nullopt) { goldengate::goldenGateBridge(out, fit); }

// golden-gate.ts:245 the NEAR level: the same bridge, tessellated
inline void goldenGateBridgeNear(MeshBuilder& out, const Fit& fit) {
  using namespace goldengate;
  NEAR = true;
  goldengate::nearLevel = true; goldengate::goldenGateBridge(out, std::optional<Fit>(fit)); goldengate::nearLevel = false;
  NEAR = false;
}

}  // namespace geo
