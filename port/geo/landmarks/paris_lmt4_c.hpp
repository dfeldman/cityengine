// landmarks/paris/monuments/minor/: fontaine-ephresienne, fontaine-gaillon, fontaine-grille-coq. Uses paris_lmt4_kit.hpp (geo::mk_ts).
#pragma once
#include "paris_lmt4_kit.hpp"

namespace geo {

// ---- fontaine-ephresienne.ts
namespace fontaine_ephresienne_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.8, HZ = 1.8;
constexpr double BASIN_R = 1.5, RIM_W = 0.3, RIM_H = 0.45, COL_H = 3.3, COL_R0 = 0.5, COL_R1 = 0.34;
constexpr int TIERS = 6, BOSSES = 7;
constexpr double BOSS_R = 0.12;
constexpr int JETS = 4;
inline double colR(double t) { return COL_R0 + (COL_R1 - COL_R0) * t; }
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#c9c3b3"), WATER = hex("#7fa3ad"), BRONZE = hex("#4a4034"), JET = hex("#dfeaec");
  { RoundBasinO o; o.rim = RIM_W; o.depth = RIM_H; o.lip = 0.03; o.stone = STONE; o.water = WATER; o.sides = 28; roundBasin(q, 0, 0, G, BASIN_R, o); }
  const double y0 = G + 0.3;
  prism(q, 0, 0, G + 0.2, y0, COL_R0 + 0.12, 16, shade(STONE, 0.92), FIXED, 1.0, true);
  column_ts::lathe(q, 0, 0, {{COL_R0, y0}, {colR(0.5), y0 + COL_H * 0.5}, {COL_R1, y0 + COL_H}}, 16, BRONZE);
  for (int i = 0; i < TIERS; i++) {
    const double t = (i + 0.6) / (TIERS + 0.3), y = y0 + t * COL_H;
    for (int k = 0; k < BOSSES; k++) {
      const double a = ((k + (i % 2) * 0.5) / BOSSES) * PI * 2, r = colR(t) + 0.02;
      prism(q, jsSin(a) * r, jsCos(a) * r, y - BOSS_R, y + BOSS_R, BOSS_R, 6, shade(BRONZE, 1.15), FIXED, 0.6, true);
    }
  }
  prism(q, 0, 0, y0 + COL_H - 0.05, y0 + COL_H + 0.06, COL_R1 + 0.1, 12, shade(BRONZE, 0.9), FIXED, 1.0, true);
  { JetRingO j; j.rise = 0.3; j.r = 0.02; j.c = JET; jetRing(q, 0, 0, JETS, COL_R1 + 0.05, y0 + COL_H - 0.5, BASIN_R - RIM_W - 0.2, G + RIM_H - 0.12, j); }
}
}  // namespace
inline void fontaineEphresienne(MeshBuilder& out, const Fit& fit) { using namespace fontaine_ephresienne_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-gaillon.ts
namespace fontaine_gaillon_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.0, HZ = 2.25;
constexpr double WALL_Z = 1.9, CZ = -0.7, COL_X = 2.0, COL_R = 0.3, PLINTH_H = 1.3, CAP_Y = 5.4, ENT_Y = 6.1, ENT_H = 1.15, CORNICE = 0.3, ATTIC_H = 1.5;
constexpr double NICHE_BACK = 0.55, SLAB_W = 2.6, NICHE_R = 1.35, SPRING = 4.05, SLAB_T = 0.9;
constexpr double COL_Z = WALL_Z - SLAB_T - 0.4;
constexpr double R_LOW = 1.65, RIM_LOW = 1.5, R_UP = 1.0, RIM_UP = 3.05;
inline void baluster(MeshBuilder& q, double y0, double y1, double r, const Rgb& c) {
  const double h = y1 - y0;
  column_ts::lathe(q, 0, CZ, {{r * 1.15, y0}, {r * 1.15, y0 + h * 0.08}, {r * 0.55, y0 + h * 0.18}, {r * 0.5, y0 + h * 0.3}, {r * 1.0, y0 + h * 0.5}, {r * 0.5, y0 + h * 0.7}, {r * 0.55, y0 + h * 0.82}, {r * 1.15, y0 + h * 0.92}, {r * 1.15, y1}}, 20, c);
}
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#cfc4a8"), PALE = hex("#ddd3ba"), DARK = hex("#b3a78d"), WATER = hex("#6d93a0"), FALL = hex("#c4d8dc"), URN = hex("#3a3a38");
  auto y = [](double v) { return G + v; };
  block(q, -HX, HX, -2.6, WALL_Z, 0, y(0.1), shade(STONE, 0.9));
  block(q, -HX + 0.3, HX - 0.3, -2.4, WALL_Z, y(0.1), y(0.2), shade(STONE, 0.95));
  baluster(q, y(0.2), y(0.95), 0.5, STONE);
  { FountainBowlO fb; fb.depth = RIM_LOW - 0.85; fb.stem = 0.5; fb.body = STONE; fb.water = WATER; fountainBowl(q, 0, CZ, y(0.85), R_LOW, fb); }
  baluster(q, y(RIM_LOW - 0.05), y(2.3), 0.3, STONE);
  { FountainBowlO fb; fb.depth = RIM_UP - 2.2; fb.stem = 0.3; fb.body = PALE; fb.water = WATER; fountainBowl(q, 0, CZ, y(2.2), R_UP, fb); }
  { JetRingO j; j.rise = 0.12; j.r = 0.03; j.c = FALL; jetRing(q, 0, CZ, 12, R_UP - 0.05, y(RIM_UP - 0.05), R_UP + 0.35, y(RIM_LOW + 0.02), j); }
  const double z0 = WALL_Z - SLAB_T;
  const int N = 28;
  const double crown = SPRING + NICHE_R;
  for (int i = 0; i < N; i++) {
    const double xa = -NICHE_R + (2 * NICHE_R * i) / N, xb = -NICHE_R + (2 * NICHE_R * (i + 1)) / N;
    const double xm = (xa + xb) / 2;
    const double ya = SPRING + std::sqrt(jsMax(0.0, NICHE_R * NICHE_R - xm * xm));
    block(q, xa, xb, z0, WALL_Z, y(ya), y(crown + 0.05), STONE);
  }
  block(q, -SLAB_W, -NICHE_R, z0, WALL_Z, y(0), y(crown + 0.05), STONE);
  block(q, NICHE_R, SLAB_W, z0, WALL_Z, y(0), y(crown + 0.05), STONE);
  block(q, -SLAB_W, SLAB_W, z0, WALL_Z, y(crown + 0.05), y(CAP_Y), STONE);
  block(q, -NICHE_R, NICHE_R, WALL_Z - NICHE_BACK - 0.08, WALL_Z - NICHE_BACK, y(0.2), y(SPRING + 0.02), shade(STONE, 0.72));
  for (int i = 0; i <= 20; i++) {
    const double a = (double(i) / 20) * PI;
    const double x = jsCos(a) * (NICHE_R + 0.12), yy = SPRING + jsSin(a) * (NICHE_R + 0.12);
    block(q, x - 0.1, x + 0.1, z0 - 0.06, z0 + 0.02, y(yy) - 0.1, y(yy) + 0.1, PALE);
  }
  for (int i = 0; i <= 10; i++) {
    const double a = (double(i) / 10) * PI;
    beam(q, V3{0, y(SPRING + 0.05), WALL_Z - NICHE_BACK - 0.02}, V3{jsCos(a) * (NICHE_R - 0.05), y(SPRING + 0.05 + jsSin(a) * (NICHE_R - 0.05)), WALL_Z - NICHE_BACK - 0.02}, 0.035, shade(STONE, 1.07));
  }
  block(q, -NICHE_R, NICHE_R, WALL_Z - NICHE_BACK - 0.12, WALL_Z - NICHE_BACK - 0.08, y(SPRING - 0.05), y(SPRING + 0.05), shade(PALE, 1.02));
  for (int sx : {-1, 1}) {
    const double x = sx * COL_X;
    block(q, x - 0.5, x + 0.5, COL_Z - 0.5, WALL_Z - 0.05, y(0.2), y(PLINTH_H), shade(STONE, 0.96));
    block(q, x - 0.58, x + 0.58, COL_Z - 0.58, WALL_Z - 0.05, y(0.2), y(0.45), DARK);
    block(q, x - 0.58, x + 0.58, COL_Z - 0.58, WALL_Z - 0.05, y(PLINTH_H - 0.15), y(PLINTH_H + 0.05), DARK);
    column(q, x, COL_Z, y(PLINTH_H + 0.05), y(CAP_Y - 0.2), COL_R, PALE);
    block(q, x - COL_R - 0.1, x + COL_R + 0.1, COL_Z - COL_R - 0.1, COL_Z + COL_R + 0.1, y(CAP_Y - 0.25), y(CAP_Y), DARK);
    block(q, x - COL_R - 0.17, x + COL_R + 0.17, COL_Z - COL_R - 0.17, COL_Z + COL_R + 0.17, y(CAP_Y), y(ENT_Y), shade(PALE, 1.04));
  }
  block(q, -SLAB_W - 0.15, SLAB_W + 0.15, COL_Z - 0.5, WALL_Z, y(ENT_Y), y(ENT_Y + 0.35), PALE);
  block(q, -SLAB_W - 0.1, SLAB_W + 0.1, COL_Z - 0.46, WALL_Z, y(ENT_Y + 0.35), y(ENT_Y + ENT_H), shade(STONE, 0.93));
  block(q, -SLAB_W - 0.3, SLAB_W + 0.3, COL_Z - 0.75, WALL_Z, y(ENT_Y + ENT_H), y(ENT_Y + ENT_H + CORNICE), PALE);
  const double ay = ENT_Y + ENT_H + CORNICE;
  block(q, -SLAB_W, SLAB_W, z0, WALL_Z, y(ay), y(ay + ATTIC_H), STONE);
  for (int sx : {-1, 1}) {
    const double x = sx * COL_X;
    block(q, x - 0.5, x + 0.5, z0 - 0.25, WALL_Z, y(ay), y(ay + ATTIC_H), shade(PALE, 1.02));
    block(q, x - 0.6, x + 0.6, z0 - 0.32, WALL_Z, y(ay + ATTIC_H), y(ay + ATTIC_H + 0.15), PALE);
    column_ts::lathe(q, x, z0 - 0.1, {{0.0, y(ay + ATTIC_H + 0.15)}, {0.22, y(ay + ATTIC_H + 0.15)}, {0.3, y(ay + ATTIC_H + 0.45)}, {0.28, y(ay + ATTIC_H + 0.6)}, {0.38, y(ay + ATTIC_H + 0.7)}, {0.0, y(ay + ATTIC_H + 0.7)}}, 14, URN);
  }
  PlaqueO p; p.x = 0; p.z = z0; p.y0 = y(ay + 0.3); p.w = 2.1; p.h = 0.8; p.panel = shade(PALE, 1.03); p.frame = DARK; p.fw = 0.05; p.letters = shade(STONE, 0.55); p.lines = {0.9, 0.95, 0.85};
  plaque(q, p);
}
}  // namespace
inline void fontaineGaillon(MeshBuilder& out, const Fit& fit) { using namespace fontaine_gaillon_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-grille-coq.ts
namespace fontaine_grille_coq_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.2, HZ = 3.2;
inline void draw(MeshBuilder& q) {
  HittorffO o; o.basinR = 3.0; o.wall = 0.75; o.pedW = 1.35; o.pedH = 0.85; o.neckH = 0.95; o.vasqueR = 1.85; o.vasqueDepth = 0.6; o.jetH = 1.3;
  o.stone = hex("#b9b3a2"); o.metal = hex("#8f938a"); o.water = hex("#6f9096"); o.jet = hex("#dfeaec");
  hittorffFountain(q, 0, 0, G, o);
}
}  // namespace
inline void fontaineGrilleCoq(MeshBuilder& out, const Fit& fit) { using namespace fontaine_grille_coq_ts; fitted(out, fit, HX, HZ, draw); }
}  // namespace geo
