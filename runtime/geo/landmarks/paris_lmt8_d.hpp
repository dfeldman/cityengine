// landmarks/paris/monuments/minor/: fontaine-reservoir-montmartre, fontaine-roseaux-argent, fontaine-sainte-genevieve, fontaine-theatre-francais (x2),
// fontaine-trevise, fontaine-vert-bois, fusilles-cascade, kiosque-noctambules.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "paris_monuments_plaza_common.hpp"
#include "column.hpp"
#include "avatarkit/jsmath.hpp"

namespace geo {

// ---- fontaine-reservoir-montmartre.ts
namespace fontaine_reservoir_montmartre_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 4.25, HZ = 5.25;
constexpr double FL = 1.35;
constexpr int STEPS = 8;
constexpr double RUN = 0.3, HALF_W = 2.5, SLAB_T = 0.9, NICHE_R = 1.3, SPRING = 3.7, PIL_W = 0.5, ENT_Y = 5.35, ENT_H = 0.75, PED_H = 0.95, BODY_H = 6.2, LEDGE_D = 0.75, VASE_BASE = 0.35;
constexpr double NICHE_BACK = -HZ;
inline void draw(MeshBuilder& q, const std::optional<Ring>& ring) {  // fontaine-reservoir-montmartre.ts:36
  const Rgb PLASTER = hex("#d6cdb6"), STONE = hex("#cdbf9f"), PALE = hex("#ddd2b8"), DARK = hex("#a89a80"), PINK = hex("#b0827a"), GRANITE = hex("#9c7a73"), WATER = hex("#6d93a0"), FALL = hex("#c4d8dc"), ROOF = hex("#7a7468");
  auto y = [](double v) { return G + v; };
  const double zf = -HZ - 0.06;
  const double zb = zf + SLAB_T;
  const double zr = NICHE_BACK;
  const Ring plan = (ring && ring->size() > 2) ? *ring : Ring{{-HX, -HZ}, {HX, -HZ}, {HX, HZ}, {-HX, HZ}};
  walls(q, plan, 0, y(BODY_H), PLASTER, &ROOF);
  for (int i = 0; i < STEPS; i++) {
    const double rise = (FL * (i + 1)) / STEPS;
    const double z1 = zf - RUN * (STEPS - 1 - i);
    block(q, -1.45, 1.45, z1 - RUN, z1, 0, y(rise), shade(STONE, 1 - 0.02 * (i % 2)));
    for (int s : {-1, 1}) block(q, s > 0 ? 1.45 : -1.75, s > 0 ? 1.75 : -1.45, z1 - RUN, z1, 0, y(rise + 0.45), shade(STONE, 0.9));
  }
  block(q, -1.5, 1.5, zf - LEDGE_D + 0.2, zr, y(FL), y(FL + 0.7), STONE);
  block(q, -1.62, 1.62, zf - LEDGE_D + 0.1, zr, y(FL + 0.7), y(FL + 0.82), PALE);
  block(q, -1.32, 1.32, zf - LEDGE_D + 0.3, zr - 0.05, y(FL + 0.8), y(FL + 0.84), WATER);
  const double crown = SPRING + NICHE_R;
  const int N = 26;
  for (int i = 0; i < N; i++) {
    const double xa = -NICHE_R + (2 * NICHE_R * i) / N, xb = -NICHE_R + (2 * NICHE_R * (i + 1)) / N;
    const double xm = (xa + xb) / 2;
    const double ya = SPRING + std::sqrt(jsMax(0.0, NICHE_R * NICHE_R - xm * xm));
    block(q, xa, xb, zf, zb, y(ya), y(crown + 0.05), PALE);
  }
  block(q, -HALF_W, -NICHE_R, zf, zb, 0, y(crown + 0.05), PALE);
  block(q, NICHE_R, HALF_W, zf, zb, 0, y(crown + 0.05), PALE);
  block(q, -HALF_W, HALF_W, zf, zb, y(crown + 0.05), y(ENT_Y), PALE);
  block(q, -NICHE_R, NICHE_R, zr - 0.03, zr, y(FL), y(SPRING + 0.02), GRANITE);
  for (int s : {-1, 1}) block(q, s > 0 ? 0.55 : -1.05, s > 0 ? 1.05 : -0.55, zr - 0.06, zr - 0.03, y(FL + 0.9), y(FL + 2.5), PINK);
  for (int i = 0; i < 14; i++) {
    const double a = (double(i) / 13) * PI;
    const double x = jsCos(a) * (NICHE_R - 0.05), yy = SPRING + jsSin(a) * (NICHE_R - 0.05);
    block(q, x - 0.06, x + 0.06, zr - 0.06, zr - 0.02, y(jsMin(yy, SPRING + 0.7 * (NICHE_R - 0.05) + 0.2)) - 0.04, y(SPRING + 0.7 * (NICHE_R - 0.05) + 0.2), shade(GRANITE, 0.92));
  }
  block(q, -NICHE_R, NICHE_R, zr - 0.05, zr - 0.02, y(SPRING + 0.1), y(crown - 0.1), shade(GRANITE, 0.85));
  for (int i = 0; i <= 22; i++) {
    const double a = (double(i) / 22) * PI;
    const double x = jsCos(a) * (NICHE_R + 0.14), yy = SPRING + jsSin(a) * (NICHE_R + 0.14);
    block(q, x - 0.11, x + 0.11, zf - 0.07, zf + 0.02, y(yy) - 0.11, y(yy) + 0.11, DARK);
  }
  for (int s : {-1, 1}) {
    const double x0 = s > 0 ? HALF_W - PIL_W : -HALF_W, x1 = s > 0 ? HALF_W : -HALF_W + PIL_W;
    block(q, x0 - 0.05, x1 + 0.05, zf - 0.1, zf, y(FL - 0.3), y(FL + 0.5), DARK);
    block(q, x0, x1, zf - 0.08, zf, y(FL + 0.5), y(ENT_Y - 0.35), shade(PALE, 1.04));
    block(q, x0 - 0.06, x1 + 0.06, zf - 0.14, zf, y(ENT_Y - 0.35), y(ENT_Y), DARK);
  }
  block(q, -HALF_W - 0.15, HALF_W + 0.15, zf - 0.2, zb, y(ENT_Y), y(ENT_Y + 0.25), PALE);
  block(q, -HALF_W - 0.1, HALF_W + 0.1, zf - 0.12, zb, y(ENT_Y + 0.25), y(ENT_Y + ENT_H - 0.12), shade(STONE, 0.93));
  block(q, -HALF_W - 0.28, HALF_W + 0.28, zf - 0.3, zb, y(ENT_Y + ENT_H - 0.12), y(ENT_Y + ENT_H), PALE);
  { PlaqueO p; p.x = 0; p.z = zf - 0.12; p.y0 = y(ENT_Y + 0.2); p.w = 1.3; p.h = 0.3; p.panel = shade(PALE, 1.04); p.frame = DARK; p.fw = 0.03; p.letters = shade(STONE, 0.5); p.lines = {0.8}; plaque(q, p); }
  roof(q, -HALF_W - 0.28, HALF_W + 0.28, zf - 0.3, zb, y(ENT_Y + ENT_H), PED_H, 0, (zb - zf + 0.3) / 2, PALE);
  block(q, -0.9, 0.9, zf - 0.34, zf - 0.3, y(ENT_Y + ENT_H + 0.12), y(ENT_Y + ENT_H + 0.55), shade(STONE, 0.9));
  spout(q, {0, y(FL + 0.82 + VASE_BASE + 0.95), zr - 0.65}, {0, y(FL + 0.82), zr - 0.52}, 0.04, 0.012, FALL);
  block(q, -0.4, 0.4, zr - 0.62, zr - 0.1, y(FL + 0.82), y(FL + 0.82 + VASE_BASE), shade(PINK, 1.05));
}
}  // namespace
inline void fontaineReservoirMontmartre(MeshBuilder& out, const Fit& fit) { using namespace fontaine_reservoir_montmartre_ts; fitted(out, fit, HX, HZ, [&](MeshBuilder& q) { draw(q, fit.ring); }); }

// ---- fontaine-roseaux-argent.ts
namespace fontaine_roseaux_argent_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double R = 7.5;
constexpr double LEN = 12, PLANK_W = 0.28, PLANK_H = 0.1, SLOT = 0.2;
constexpr int BLADES = 17;
constexpr double BLADE_H[2] = {1.0, 2.0};
constexpr double BLADE_W = 0.11;
constexpr int BEADS = 9;
constexpr double BEAD_R = 0.035, SPREAD = 0.55;
inline double rnd(double i, double k) { const double s = jsSin(i * 127.1 + k * 311.7) * 43758.5453; return s - std::floor(s); }
inline void blade(MeshBuilder& q, double x0, double y0, double z0, double h, double lean, double bend, double twist, double phi, double w) {  // :27
  const Rgb STEEL = hex("#c9ced4");
  const int N = 8;
  auto pt = [&](double t) -> V3 {
    const double o = bend * t * t;
    return {x0 + jsCos(lean) * o, y0 + h * (t - 0.12 * t * t), z0 + jsSin(lean) * o};
  };
  auto edge = [&](double t, double s) -> V3 {
    const V3 p = pt(t);
    const double a = phi + twist * t;
    const double hw = (w / 2) * (1 - 0.55 * t * t) * s;
    return {p[0] + jsCos(a) * hw, p[1], p[2] + jsSin(a) * hw};
  };
  for (int i = 0; i < N; i++) {
    const double t0 = double(i) / N, t1 = double(i + 1) / N;
    const double a = phi + twist * (t0 + t1) / 2;
    const V3 nrm = {-jsSin(a), 0, jsCos(a)};
    const std::array<V3, 4> quad = {{edge(t0, -1), edge(t0, 1), edge(t1, 1), edge(t1, -1)}};
    q.quad(quad, nrm, UVQ, STEEL, FIXED);
    q.quad({{quad[3], quad[2], quad[1], quad[0]}}, {-nrm[0], 0, -nrm[2]}, UVQ, shade(STEEL, 0.85), FIXED);
  }
}
inline void draw(MeshBuilder& q) {  // :46
  const Rgb TIMBER = hex("#9a8465"), WATER = hex("#27302d"), STEEL = hex("#c9ced4"), GLASS = hex("#34444a"), BED = hex("#53703f");
  const double y0 = G;
  const double hw = SLOT / 2 + PLANK_W;
  const double z0 = -LEN / 2, z1 = LEN / 2;
  block(q, -2.6, 2.6, z0 - 1.2, z1 + 1.0, y0, y0 + 0.04, BED);
  block(q, -SLOT / 2, SLOT / 2, z0, z1, y0 + 0.02, y0 + 0.05, WATER);
  for (int s : {-1, 1}) {
    block(q, s * (SLOT / 2), s * hw, z0, z1, y0, y0 + PLANK_H, TIMBER);
    for (double z = z0 + 2.4; z < z1; z += 2.4) block(q, s * SLOT / 2, s * hw, z - 0.01, z + 0.01, y0 + PLANK_H, y0 + PLANK_H + 0.003, shade(TIMBER, 0.7));
  }
  block(q, -hw, hw, z1, z1 + PLANK_W, y0, y0 + PLANK_H, TIMBER);
  block(q, -hw, hw, z0 - PLANK_W, z0, y0, y0 + PLANK_H, TIMBER);
  for (int i = 0; i < 2; i++) block(q, -hw - 1.0 - i * 0.78, -hw - 0.35 - i * 0.78, z1 - 0.7, z1 - 0.3, y0, y0 + 0.05, shade(GLASS, 1.1));
  beam(q, {-hw - 0.2, y0, z1 - 0.55}, {-hw - 0.2, y0 + 0.28, z1 - 0.55}, 0.02, shade(TIMBER, 0.6));
  block(q, -hw - 0.32, -hw - 0.08, z1 - 0.62, z1 - 0.5, y0 + 0.26, y0 + 0.4, shade(TIMBER, 0.45));
  for (int i = 0; i < BLADES; i++) {
    const double fx = (rnd(i, 1) - 0.5) * 2 * SPREAD;
    const double fz = z0 - 0.15 + (rnd(i, 2) - 0.5) * 2 * SPREAD * 0.8;
    const double h = BLADE_H[0] + (BLADE_H[1] - BLADE_H[0]) * rnd(i, 3);
    const double lean = rnd(i, 4) * PI * 2;
    blade(q, fx, y0 + 0.03, fz, h, lean, 0.25 + 0.55 * rnd(i, 5), (rnd(i, 6) - 0.5) * 2.4, rnd(i, 7) * PI, BLADE_W * (0.8 + 0.5 * rnd(i, 8)));
  }
  for (int i = 0; i < BEADS; i++) {
    const double fx = (rnd(i, 11) - 0.5) * 2 * SPREAD * 0.9;
    const double fz = z0 - 0.1 + (rnd(i, 12) - 0.5) * 2 * SPREAD * 0.7;
    const double h = 0.7 + 1.1 * rnd(i, 13);
    beam(q, {fx, y0 + 0.03, fz}, {fx, y0 + h, fz}, 0.008, shade(STEEL, 0.9));
    block(q, fx - BEAD_R, fx + BEAD_R, fz - BEAD_R, fz + BEAD_R, y0 + h, y0 + h + 2 * BEAD_R, hex("#e8f0f2"));
  }
}
}  // namespace
inline void fontaineRoseauxArgent(MeshBuilder& out, const Fit& fit) { using namespace fontaine_roseaux_argent_ts; fitted(out, fit, R, R, draw); }

// ---- fontaine-sainte-genevieve.ts
namespace fontaine_sainte_genevieve_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.6, HZ = 3.6;
constexpr double RADIUS = 3.0, WALL_T = 0.4, WALL_H = 0.62, PIER_W = 0.6, PIER_H = 1.55, RAIL_H = 0.9, BAR_PITCH = 0.13, CHAIN_Y = 0.7;
constexpr double LION_ANGLES[3] = {0.5, 0.25, 0.75};
constexpr int SEG = 28;
inline Ring arc(double r, int n, bool rev = false) {  // :32
  Ring o;
  for (int i = 0; i <= n; i++) {
    const double a = (double(i) / n) * PI;
    o.push_back({jsCos(a) * r, jsSin(a) * r});
  }
  if (rev) o = Ring(o.rbegin(), o.rend());
  return o;
}
inline void draw(MeshBuilder& q) {  // :40
  const Rgb STONE = hex("#cfc8b4"), FLOOR = hex("#8e8c82"), BLUE = hex("#3b6fb5"), GRATE = hex("#3a3a38"), CHAINC = hex("#2d2d2d"), WET = hex("#7d9aa4");
  const double y0 = G;
  const double ri = RADIUS - WALL_T;
  const double rm = RADIUS - WALL_T / 2;
  const Ring half = arc(ri, SEG);
  capPolygonWithHoles(q, {ccw(half)}, y0 + 0.03, FLOOR, FIXED);
  walls(q, half, y0, y0 + 0.03, shade(FLOOR, 0.9));
  Ring band = arc(RADIUS, SEG);
  { const Ring r2 = arc(ri, SEG, true); band.insert(band.end(), r2.begin(), r2.end()); }
  walls(q, band, y0, y0 + WALL_H, STONE);
  capPolygonWithHoles(q, {ccw(band)}, y0 + WALL_H, shade(STONE, 1.06), FIXED);
  for (int s : {-1, 1}) {
    const double cx = s * rm;
    block(q, cx - PIER_W / 2, cx + PIER_W / 2, -0.05, PIER_W - 0.05, y0, y0 + PIER_H, STONE);
    block(q, cx - PIER_W / 2 - 0.06, cx + PIER_W / 2 + 0.06, -0.11, PIER_W + 0.01, y0 + PIER_H, y0 + PIER_H + 0.1, shade(STONE, 1.06));
    block(q, cx - 0.14, cx + 0.14, -0.1, -0.05, y0 + PIER_H - 0.55, y0 + PIER_H - 0.2, shade(STONE, 0.82));
    for (int k = 0; k < 4; k++) block(q, cx - PIER_W / 2 - 0.01, cx + PIER_W / 2 + 0.01, 0.1 + k * 0.1, 0.14 + k * 0.1, y0 + 0.2, y0 + PIER_H - 0.7, shade(STONE, 0.94));
  }
  const double a0 = avatarkit::jsAsin(PIER_W / 2 / rm) * 0.9 + 0.12;
  const double a1 = PI - a0;
  const int n = int(jsMax(6.0, jsRound(((a1 - a0) * rm) / BAR_PITCH)));
  const double yt = y0 + WALL_H + RAIL_H;
  bool havePrev = false; double prev0 = 0, prev1 = 0;
  for (int i = 0; i <= n; i++) {
    const double a = a0 + ((a1 - a0) * i) / n;
    const double x = jsCos(a) * rm;
    const double z = jsSin(a) * rm;
    block(q, x - 0.012, x + 0.012, z - 0.012, z + 0.012, y0 + WALL_H, yt, BLUE);
    if (havePrev) {
      for (double y : {yt, y0 + WALL_H + 0.05, y0 + WALL_H + RAIL_H * 0.5}) beam(q, {prev0, y, prev1}, {x, y, z}, y == yt ? 0.02 : 0.012, BLUE);
    }
    havePrev = true; prev0 = x; prev1 = z;
  }
  for (double f : LION_ANGLES) {
    const double a = f * PI;
    const double gx = jsCos(a) * (ri - 0.45);
    const double gz = jsSin(a) * (ri - 0.45);
    block(q, gx - 0.22, gx + 0.22, gz - 0.12, gz + 0.12, y0 + 0.03, y0 + 0.045, GRATE);
    prism(q, jsCos(a) * (ri - 0.2), jsSin(a) * (ri - 0.2), y0 + 0.03, y0 + 0.04, 0.3, 10, WET, FIXED, 0.3, true);
  }
  const double xa = rm - PIER_W / 2;
  bool havePP = false; double pp0 = 0, pp1 = 0;
  for (int i = 0; i <= 10; i++) {
    const double t = double(i) / 10;
    const double x = -xa + 2 * xa * t;
    const double y = y0 + CHAIN_Y - 0.12 * jsSin(PI * t);
    if (havePP) beam(q, {pp0, pp1, 0}, {x, y, 0}, 0.012, CHAINC);
    havePP = true; pp0 = x; pp1 = y;
  }
}
}  // namespace
inline void fontaineSainteGenevieve(MeshBuilder& out, const Fit& fit) { using namespace fontaine_sainte_genevieve_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-theatre-francais.ts (Marine and Fluviale share one drawing)
namespace fontaine_theatre_francais_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 5.7, HZ = 5.7;
constexpr double BASIN_R = 5.55, RIM_W = 0.6, WALL_H = 0.62, DRUM_R = 1.75, DRUM_H = 0.95, PIER_R0 = 1.1, PIER_R1 = 0.8, PIER_TOP = 2.55;
constexpr double BOWL_R = 3.0, BOWL_D = 0.85, BOWL_STEM = 0.8, COLLAR_R = 0.7, SHAFT_R = 0.4, SHAFT_TOP = 6.0, UP_R = 1.15, UP_D = 0.55;
constexpr int MASKS = 8;
inline void draw(MeshBuilder& q) {  // :29
  const Rgb STONE = hex("#b7b0a0"), BOWL = hex("#8d8a7e"), WATER = hex("#7fa3ad"), JET = hex("#dfeaec"), BRONZE = hex("#4d5a4c");
  auto y = [](double v) { return G + v; };
  { RoundBasinO o; o.rim = RIM_W; o.depth = WALL_H; o.lip = 0.05; o.stone = STONE; o.water = WATER; o.sides = 56; roundBasin(q, 0, 0, y(0), BASIN_R, o); }
  steppedBase(q, 0, 0, y(0.3), {{DRUM_R + 0.15, 0.1}, {DRUM_R, DRUM_H - 0.5}, {DRUM_R + 0.1, 0.1}}, STONE, true);
  column_ts::lathe(q, 0, 0, {{PIER_R0, y(DRUM_H)}, {PIER_R0 * 1.05, y(DRUM_H + 0.15)}, {PIER_R1, y(DRUM_H + 0.45)}, {PIER_R1 * 0.95, y(PIER_TOP - 0.25)}, {PIER_R1 * 1.2, y(PIER_TOP)}}, 28, STONE);
  double lowRim;
  { FountainBowlO fb; fb.depth = BOWL_D; fb.stem = BOWL_STEM; fb.drop = 0.12; fb.sides = 48; fb.body = BOWL; fb.water = WATER; lowRim = fountainBowl(q, 0, 0, y(PIER_TOP), BOWL_R, fb); }
  column_ts::lathe(q, 0, 0, {{COLLAR_R * 0.85, lowRim - 0.1}, {COLLAR_R, lowRim + 0.15}, {COLLAR_R * 0.8, lowRim + 0.55}, {SHAFT_R * 1.25, lowRim + 0.75}, {SHAFT_R, lowRim + 0.9}}, 24, STONE);
  const double shaftY0 = lowRim + 0.9;
  prism(q, 0, 0, shaftY0, y(SHAFT_TOP), SHAFT_R, 20, STONE, FIXED, SHAFT_R, true);
  for (double yy : {shaftY0 + 0.1, y(SHAFT_TOP) - 0.1}) prism(q, 0, 0, yy, yy + 0.12, SHAFT_R * 1.18, 20, shade(STONE, 1.06), FIXED, SHAFT_R * 1.18, true);
  for (int i = 0; i < 4; i++) {
    const double a = (double(i) / 4) * PI * 2 + PI / 4, s = jsSin(a), c = jsCos(a);
    for (double dy : {0.45, 0.95}) prism(q, s * (SHAFT_R + 0.01), c * (SHAFT_R + 0.01), shaftY0 + 0.7 + dy * 2.4, shaftY0 + 0.7 + dy * 2.4 + 0.3, 0.15, 10, shade(STONE, 0.82), FIXED, 0.15, true);
  }
  double upRim;
  { FountainBowlO fb; fb.depth = UP_D; fb.stem = SHAFT_R * 0.9; fb.drop = 0.1; fb.sides = 36; fb.body = BOWL; fb.water = WATER; upRim = fountainBowl(q, 0, 0, y(SHAFT_TOP), UP_R, fb); }
  for (int i = 0; i < MASKS; i++) {
    const double a = (double(i) / MASKS) * PI * 2, s = jsSin(a), c = jsCos(a);
    prism(q, s * (SHAFT_R + 0.28), c * (SHAFT_R + 0.28), y(SHAFT_TOP) - 0.22, y(SHAFT_TOP) + 0.08, 0.1, 6, shade(BRONZE, 1.1), FIXED, 0.09, true);
  }
  column_ts::lathe(q, 0, 0, {{0.2, upRim - 0.1}, {0.42, upRim}, {0.3, upRim + 0.15}, {0.36, upRim + 0.3}, {0.3, upRim + 0.35}}, 16, STONE);
  { JetRingO o; o.rise = 0.35; o.r = 0.03; o.c = JET; jetRing(q, 0, 0, MASKS, SHAFT_R + 0.35, y(SHAFT_TOP) - 0.1, 2.1, lowRim - 0.05, o); }
  { JetRingO o; o.rise = 0.04; o.r = 0.02; o.c = JET; o.phase = 0.1; jetRing(q, 0, 0, 20, UP_R, upRim - 0.06, UP_R + 0.2, y(SHAFT_TOP) - 0.05, o); }
  { JetRingO o; o.rise = 0.1; o.r = 0.02; o.c = JET; jetRing(q, 0, 0, 72, BOWL_R, lowRim - 0.04, BOWL_R + 0.55, y(WALL_H) - 0.05, o); }
}
}  // namespace
inline void fontaineTheatreFrancaisMarine(MeshBuilder& out, const Fit& fit) { using namespace fontaine_theatre_francais_ts; fitted(out, fit, HX, HZ, draw); }
inline void fontaineTheatreFrancaisFluviale(MeshBuilder& out, const Fit& fit) { using namespace fontaine_theatre_francais_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-trevise.ts
namespace fontaine_trevise_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double R = 2.0;
constexpr double PLINTH = 0.85, PLINTH_H = 0.55, STEM_R0 = 0.62, STEM_R1 = 0.42, STEM_H = 1.0, BOWL_R = 1.6, BOWL_D = 0.62, DIE = 0.42, DIE_H = 0.62, TOP_R = 0.8, TOP_D = 0.42;
constexpr int JETS = 14;
constexpr double GROUP_Y = G + PLINTH_H + STEM_H - 0.05 + BOWL_D * 0.5 + DIE_H, GROUP_H = 1.45, TOP_Y = GROUP_Y + GROUP_H - 0.1;
inline void draw(MeshBuilder& q) {  // :30
  const Rgb IRON = hex("#2f3b37"), TRIM = hex("#3b4742"), WATER = hex("#6d8f98"), FALL = hex("#c4d8dc");
  const double y0 = G;
  block(q, -PLINTH - 0.1, PLINTH + 0.1, -PLINTH - 0.1, PLINTH + 0.1, y0, y0 + 0.14, shade(IRON, 0.9));
  block(q, -PLINTH, PLINTH, -PLINTH, PLINTH, y0 + 0.14, y0 + PLINTH_H - 0.1, IRON);
  block(q, -PLINTH - 0.06, PLINTH + 0.06, -PLINTH - 0.06, PLINTH + 0.06, y0 + PLINTH_H - 0.1, y0 + PLINTH_H, TRIM);
  const double yp = y0 + PLINTH_H;
  column_ts::lathe(q, 0, 0, {{STEM_R0, yp}, {STEM_R1, yp + STEM_H * 0.45}, {STEM_R1 * 0.95, yp + STEM_H * 0.8}, {STEM_R1 * 1.35, yp + STEM_H}}, 14, IRON);
  for (int i = 0; i < 4; i++) {
    const double a = (double(i) / 4) * PI * 2 + PI / 4;
    const double ca = jsSin(a), sa = jsCos(a);
    for (int k = 0; k < 4; k++) {
      const double t = double(k) / 3;
      const double rr = 0.78 - t * 0.38;
      prism(q, ca * rr, sa * rr, yp + 0.05 + t * STEM_H * 0.62, yp + 0.05 + t * STEM_H * 0.62 + 0.2, 0.16 - t * 0.05, 6, TRIM, FIXED, 0.16 - t * 0.05, true);
    }
  }
  double rim;
  { FountainBowlO fb; fb.depth = BOWL_D; fb.stem = STEM_R1 * 1.35; fb.body = IRON; fb.water = WATER; rim = fountainBowl(q, 0, 0, yp + STEM_H - 0.05, BOWL_R, fb); }
  const double yd = rim - BOWL_D * 0.5 + 0.0;
  const double yv = yd;
  block(q, -DIE - 0.1, DIE + 0.1, -DIE - 0.1, DIE + 0.1, yv, yv + 0.12, TRIM);
  block(q, -DIE, DIE, -DIE, DIE, yv + 0.12, yv + DIE_H - 0.1, IRON);
  block(q, -DIE - 0.08, DIE + 0.08, -DIE - 0.08, DIE + 0.08, yv + DIE_H - 0.1, yv + DIE_H, TRIM);
  const double ty = TOP_Y;
  double trim;
  { FountainBowlO fb; fb.depth = TOP_D; fb.stem = 0.2; fb.body = IRON; fb.water = WATER; trim = fountainBowl(q, 0, 0, ty, TOP_R, fb); }
  column_ts::lathe(q, 0, 0, {{0.06, trim - 0.05}, {0.1, trim + 0.2}, {0.03, trim + 0.5}}, 8, TRIM);
  { JetRingO o; o.rise = 0.25; o.c = FALL; o.phase = 0.1; jetRing(q, 0, 0, JETS, TOP_R * 0.95, trim - 0.12, BOWL_R * 0.8, rim - 0.1, o); }
}
}  // namespace
inline void fontaineTrevise(MeshBuilder& out, const Fit& fit) { using namespace fontaine_trevise_ts; fitted(out, fit, R, R, draw); }

// ---- fontaine-vert-bois.ts
namespace fontaine_vert_bois_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.1, HZ = 1.0;
constexpr double WALL_Z = 0.9, SLAB_T = 0.8, W = 1.75, PIL_W = 0.85, PIL_PROUD = 0.1, PLINTH_H = 0.55, SOCLE_H = 1.35, COURSE = 0.4, PIL_TOP = 4.75;
constexpr double ARCH_H = 0.3, FRIEZE_H = 0.25, CORN_H = 0.2, CORN_OUT = 0.4, CROWN_H = 0.25;
inline void draw(MeshBuilder& q) {  // :41
  const Rgb STONE = hex("#cfc4a6"), PALE = hex("#ddd3b8"), DARK = hex("#a89c80"), GREY = hex("#b0a99a"), VERM = hex("#9d9378"), BRONZE = hex("#26292a"), LETTERS = hex("#9a9684");
  auto y = [](double v) { return G + v; };
  const double z0 = WALL_Z - SLAB_T;
  const double zp = z0 - PIL_PROUD;
  block(q, -W, W, z0, WALL_Z, y(0), y(PIL_TOP), STONE);
  block(q, -W - 0.08, W + 0.08, zp - 0.04, WALL_Z, y(0), y(PLINTH_H), DARK);
  block(q, -W + PIL_W, W - PIL_W, z0 - 0.03, z0, y(PLINTH_H), y(SOCLE_H), GREY);
  for (double yy : {0.95}) block(q, -W + PIL_W, W - PIL_W, z0 - 0.035, z0 - 0.025, y(yy), y(yy) + 0.03, shade(GREY, 0.75));
  for (int sx : {-1, 1}) {
    const double xc = sx * (W - PIL_W / 2);
    double yy = PLINTH_H;
    int i = 0;
    while (yy + COURSE <= PIL_TOP + 0.001) {
      const double x0 = xc - PIL_W / 2, x1 = xc + PIL_W / 2;
      block(q, x0, x1, zp, z0, y(yy + 0.015), y(yy + COURSE - 0.015), i % 2 ? shade(STONE, 1.03) : STONE);
      block(q, xc - 0.28, xc + 0.28, zp - 0.025, zp, y(yy + 0.08), y(yy + COURSE - 0.08), VERM);
      yy += COURSE;
      i++;
    }
    block(q, xc - PIL_W / 2 - 0.04, xc + PIL_W / 2 + 0.04, zp - 0.03, z0, y(PIL_TOP - 0.06), y(PIL_TOP), PALE);
  }
  const double iw = W - PIL_W;
  block(q, -iw + 0.1, iw - 0.1, z0 - 0.06, z0, y(3.55), y(4.6), PALE);
  block(q, -iw + 0.2, iw - 0.2, z0 - 0.09, z0 - 0.06, y(3.65), y(4.5), shade(STONE, 0.9));
  block(q, -0.5, 0.5, z0 - 0.13, z0 - 0.09, y(3.7), y(4.05), shade(STONE, 1.02));
  block(q, -0.15, 0.15, z0 - 0.15, z0 - 0.09, y(4.05), y(4.4), shade(STONE, 1.05));
  block(q, -0.7, -0.3, z0 - 0.12, z0 - 0.09, y(4.0), y(4.35), STONE);
  block(q, 0.3, 0.7, z0 - 0.12, z0 - 0.09, y(4.0), y(4.3), STONE);
  block(q, -iw + 0.05, iw - 0.05, z0 - 0.1, z0, y(3.35), y(3.55), PALE);
  { PlaqueO p; p.x = 0; p.z = z0 - 0.03; p.y0 = y(2.15); p.w = 1.5; p.h = 1.1; p.panel = BRONZE; p.frame = DARK; p.fw = 0.06; p.letters = LETTERS; p.lines = {0.35, 0.8, 0.95, 0.75, 0.9, 0.6, 0.85, 0.7}; plaque(q, p); }
  for (int i = 0; i <= 8; i++) {
    const double a = (double(i) / 8) * PI;
    beam(q, {0, y(1.5), z0 - 0.05}, {jsCos(a) * 0.3, y(1.5 + jsSin(a) * 0.27), z0 - 0.06}, 0.018, shade(STONE, 1.04));
  }
  block(q, -0.3, 0.3, z0 - 0.06, z0 - 0.03, y(1.46), y(1.52), PALE);
  for (int sx : {-1, 1}) block(q, sx * 0.62 - 0.07, sx * 0.62 + 0.07, z0 - 0.06, z0 - 0.02, y(1.5), y(1.63), PALE);
  for (int sx : {-1, 1}) block(q, sx * 0.62 - 0.05, sx * 0.62 + 0.05, z0 - 0.08, z0 - 0.03, y(1.27), y(1.37), shade(BRONZE, 1.6));
  block(q, -0.3, 0.3, z0 - 0.16, z0 - 0.02, y(0.45), y(0.8), shade(GREY, 0.9));
  block(q, -0.32, 0.32, zp - 0.28, zp + 0.1, y(0), y(0.04), BRONZE);
  block(q, -W - 0.1, W + 0.1, zp - 0.12, WALL_Z, y(PIL_TOP), y(PIL_TOP + ARCH_H), PALE);
  block(q, -W - 0.08, W + 0.08, zp - 0.1, WALL_Z, y(PIL_TOP + ARCH_H), y(PIL_TOP + ARCH_H + FRIEZE_H), shade(STONE, 0.95));
  const double cy = PIL_TOP + ARCH_H + FRIEZE_H;
  block(q, -W - 0.3, W + 0.3, z0 - CORN_OUT, WALL_Z, y(cy), y(cy + CORN_H), PALE);
  block(q, -1.5, 1.5, z0 - 0.3, WALL_Z - 0.1, y(cy + CORN_H), y(cy + CORN_H + CROWN_H), STONE);
}
}  // namespace
inline void fontaineVertBois(MeshBuilder& out, const Fit& fit) { using namespace fontaine_vert_bois_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fusilles-cascade.ts
namespace fusilles_cascade_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 5, HZ = 5;
constexpr double STELE_R = 0.46, STELE_H = 2.4, STELE_Y = 0.52, SLAB_R = 2.3, FENCE_R = 3.4, FENCE_H = 0.95;
constexpr int POSTS = 48;
constexpr double GAP = 0.34, BOWL_R = 0.62, BOWL_Y = 0.55, GRAVEL_R = 5.0, GRAVEL_Y = 0.4;
inline void draw(MeshBuilder& q) {  // :35
  const Rgb STONE = hex("#c4c0b2"), SLAB = hex("#aaa699"), CUT = hex("#85816f"), GRAVEL = hex("#b4a98e"), GREEN = hex("#2f5a3c"), MESH = hex("#6a7a6c"), BOWLC = hex("#8a6a58"), SOIL = hex("#4a3a2c");
  const Rgb FLOWERS[4] = {hex("#c8403c"), hex("#e6e0e6"), hex("#b45a9c"), hex("#d9a53a")};
  prism(q, 0, 0, 0, GRAVEL_Y, GRAVEL_R, 32, GRAVEL, FIXED, GRAVEL_R * 0.98, true);
  prism(q, 0, 0, GRAVEL_Y, STELE_Y, SLAB_R, 32, SLAB, FIXED, STELE_R * 1.5, true);
  prism(q, 0, 0, STELE_Y, STELE_Y + 0.14, STELE_R * 1.1, 20, shade(STONE, 0.93), FIXED, STELE_R * 1.1, true);
  prism(q, 0, 0, STELE_Y + 0.14, STELE_Y + STELE_H, STELE_R, 20, STONE, FIXED, STELE_R * 0.97, true);
  prism(q, 0, 0, STELE_Y + STELE_H, STELE_Y + STELE_H + 0.07, STELE_R * 1.04, 20, shade(STONE, 1.05), FIXED, STELE_R * 1.04, true);
  const double zf = -STELE_R * 0.97;
  const double y0 = STELE_Y + 0.9;
  for (double cx : {-0.14, 0.14}) {
    block(q, cx - 0.025, cx + 0.025, zf - 0.025, zf, y0, y0 + 0.95, CUT);
    block(q, cx - 0.14, cx + 0.14, zf - 0.025, zf, y0 + 0.55, y0 + 0.6, CUT);
  }
  for (int sx : {-1, 1}) block(q, sx * 0.3 - 0.05, sx * 0.3 + 0.05, zf - 0.02, zf, STELE_Y + 0.5, STELE_Y + 1.9, shade(CUT, 1.1));
  auto ang = [](double i) { return PI + GAP + (i / POSTS) * (PI * 2 - GAP * 2); };
  auto P = [](double a) { return std::array<double, 2>{jsSin(a) * FENCE_R, jsCos(a) * FENCE_R}; };
  for (int i = 0; i <= POSTS; i++) {
    const auto xz = P(ang(i));
    const double x = xz[0], z = xz[1];
    prism(q, x, z, 0, FENCE_H, 0.035, 5, GREEN, FIXED, 0.035, true);
    if (i < POSTS) {
      const auto xz2 = P(ang(i + 1));
      const double x2 = xz2[0], z2 = xz2[1];
      const double mx = (x + x2) / 2, mz = (z + z2) / 2, len = jsHypot({x2 - x, z2 - z}), th = jsAtan2(x2 - x, z2 - z);
      const double ax = std::fabs(jsCos(th)), az = std::fabs(jsSin(th));
      const double hx = (len / 2) * az + 0.02, hz = (len / 2) * ax + 0.02;
      block(q, mx - hx, mx + hx, mz - hz, mz + hz, FENCE_H - 0.04, FENCE_H, GREEN);
      block(q, mx - hx, mx + hx, mz - hz, mz + hz, 0.12, 0.16, GREEN);
      block(q, mx - hx + 0.01, mx + hx - 0.01, mz - hz + 0.01, mz + hz - 0.01, 0.18, FENCE_H - 0.06, MESH);
    }
  }
  for (int sx : {-1, 1}) {
    const double x = sx * 2.3, z = 0.3;
    prism(q, x, z, GRAVEL_Y, BOWL_Y - 0.3, 0.12, 8, shade(SLAB, 0.95), FIXED, 0.12, true);
    prism(q, x, z, BOWL_Y - 0.32, BOWL_Y, BOWL_R * 0.55, 14, BOWLC, FIXED, BOWL_R, true);
    prism(q, x, z, BOWL_Y, BOWL_Y + 0.04, BOWL_R * 1.02, 14, shade(BOWLC, 1.1), FIXED, BOWL_R * 1.02, true);
    prism(q, x, z, BOWL_Y + 0.01, BOWL_Y + 0.07, BOWL_R * 0.88, 14, SOIL, FIXED, BOWL_R * 0.88, true);
    for (int i = 0; i < 9; i++) {
      const double a = i * 2.4, r = (0.15 + (i % 3) * 0.17) * BOWL_R * 1.2;
      prism(q, x + jsCos(a) * r, z + jsSin(a) * r, BOWL_Y + 0.05, BOWL_Y + 0.2 + (i % 2) * 0.06, 0.1, 6, FLOWERS[(i + (sx > 0 ? 1 : 0)) % 4], FIXED, 0.12, true);
    }
  }
}
}  // namespace
inline void fusillesCascade(MeshBuilder& out, const Fit& fit) { using namespace fusilles_cascade_ts; fitted(out, fit, HX, HZ, draw); }

// ---- kiosque-noctambules.ts
namespace kiosque_noctambules_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.8, HZ = 2.0;
constexpr double STAIR_X0 = -2.7, STAIR_X1 = 2.9, STAIR_HW = 1.0, RAIL_H = 0.95, RAIL_R = 0.025;
struct Dome { double x, r, base, ry; int rows, meridians; double bead; };
constexpr Dome DOMES[2] = {{-1.7, 1.55, 1.0, 1.0, 5, 16, 0.11}, {2.0, 1.15, 1.0, 1.0, 4, 12, 0.1}};
constexpr int ARCH_N = 7;
constexpr double ARCH_RISE = 0.8, ARCH_BEAD = 0.095;
inline double hash(double a, double b) { const double s = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return s - std::floor(s); }
inline void bead(MeshBuilder& q, double x, double y, double z, double r, double k) {  // :17
  static const Rgb BEADS[10] = {hex("#d8352b"), hex("#e8912a"), hex("#e9c93a"), hex("#3f7fc4"), hex("#2a5ea8"), hex("#8fb8d8"), hex("#7d4aa3"), hex("#c9d2d8"), hex("#d2e0e8"), hex("#d85a8f")};
  plaza_common_ts::blob(q, x, y, z, r, r, r, shade(BEADS[int(std::floor(hash(k, x + z) * 10)) % 10], 0.97 + hash(y, k) * 0.1), 6, 3);
}
inline void dome(MeshBuilder& q, const Dome& d, double k0) {  // :20
  const Rgb ALU = hex("#b7bcc0");
  const double y0 = G + d.base;
  auto P = [&](double a, double p) -> V3 { return {d.x + jsSin(a) * jsCos(p) * d.r, y0 + jsSin(p) * d.r * d.ry, jsCos(a) * jsCos(p) * d.r}; };
  for (int i = 0; i < d.meridians; i += 2) {
    const double a = (double(i) / d.meridians) * PI * 2;
    const V3 pp = P(a, 0);
    beam(q, {pp[0], G, pp[2]}, {pp[0], y0, pp[2]}, 0.03, ALU);
  }
  for (int j = 0; j < d.rows; j++) {
    const double p = (double(j) / d.rows) * (PI / 2);
    const double pn = (double(j + 1) / d.rows) * (PI / 2);
    for (int i = 0; i < d.meridians; i++) {
      const double a = (double(i) / d.meridians) * PI * 2;
      const double an = (double(i + 1) / d.meridians) * PI * 2;
      beam(q, P(a, p), P(an, p), 0.012, ALU);
      beam(q, P(a, p), P(a, pn), 0.012, ALU);
      const V3 b = P(a, p);
      bead(q, b[0], b[1], b[2], d.bead * (1 - 0.35 * (double(j) / d.rows)), k0 + i + j * 40);
    }
  }
  const V3 c = P(0, PI / 2);
  bead(q, c[0], c[1] + 0.04, c[2], d.bead * 1.6, k0 + 999);
}
inline void draw(MeshBuilder& q) {  // :40
  const Rgb ALU = hex("#b7bcc0"), KERB = hex("#8d8a82"), DARK = hex("#26282b");
  auto y = [](double v) { return G + v; };
  const double L = STAIR_X1 - STAIR_X0;
  block(q, STAIR_X0 - 0.15, STAIR_X1 + 0.15, -STAIR_HW - 0.15, STAIR_HW + 0.15, G, y(0.1), KERB);
  block(q, STAIR_X0, STAIR_X1, -STAIR_HW, STAIR_HW, y(0.1), y(0.12), DARK);
  for (int i = 1; i < 9; i++) block(q, STAIR_X0 + (L * i) / 9 - 0.02, STAIR_X0 + (L * i) / 9 + 0.02, -STAIR_HW, STAIR_HW, y(0.12), y(0.125), shade(KERB, 0.8));
  auto rail = [&](double ax, double az, double bx, double bz) {
    beam(q, {ax, y(RAIL_H), az}, {bx, y(RAIL_H), bz}, RAIL_R, ALU);
    beam(q, {ax, y(RAIL_H * 0.5), az}, {bx, y(RAIL_H * 0.5), bz}, RAIL_R * 0.7, ALU);
    const double n = jsMax(1.0, jsRound(jsHypot({bx - ax, bz - az}) / 1.1));
    for (int i = 0; i <= n; i++) beam(q, {ax + ((bx - ax) * i) / n, y(0.1), az + ((bz - az) * i) / n}, {ax + ((bx - ax) * i) / n, y(RAIL_H), az + ((bz - az) * i) / n}, RAIL_R, ALU);
  };
  const double e = STAIR_HW + 0.1;
  rail(STAIR_X0, -e, STAIR_X1, -e);
  rail(STAIR_X0, e, STAIR_X1, e);
  rail(STAIR_X0, -e, STAIR_X0, e);
  rail(STAIR_X1, -e, STAIR_X1, e);
  for (int i = 0; i < 2; i++) dome(q, DOMES[i], i * 5000);
  const Dome& a = DOMES[0]; const Dome& b = DOMES[1];
  const double xa = a.x + a.r * 0.95, xb = b.x - b.r * 0.95;
  for (double z : {-0.5, 0.5}) {
    bool havePrev = false; V3 prev = {0, 0, 0};
    for (int i = 0; i <= ARCH_N; i++) {
      const double t = double(i) / ARCH_N;
      const V3 p = {xa + (xb - xa) * t, y(RAIL_H + ARCH_RISE * jsSin(PI * t)), z};
      if (havePrev) beam(q, prev, p, 0.012, ALU);
      if (i > 0 && i < ARCH_N) bead(q, p[0], p[1], p[2], ARCH_BEAD, 7000 + i + (z > 0 ? 20 : 0));
      prev = p; havePrev = true;
    }
  }
}
}  // namespace
inline void kiosqueNoctambules(MeshBuilder& out, const Fit& fit) { using namespace kiosque_noctambules_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
