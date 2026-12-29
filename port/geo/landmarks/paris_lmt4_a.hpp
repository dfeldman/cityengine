// landmarks/paris/monuments/minor/: fontaine-baleine-bleue, fontaine-diane, colonne-daubenton, fontaine-embacle, danse-fontaine-emergente,
// droits-de-l-homme, fontaine-arts-metiers, fontaine-louvois. Uses paris_lmt4_kit.hpp (geo::mk_ts). `// <file>.ts:N` tags.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "column.hpp"

namespace geo {

// ---- fontaine-baleine-bleue.ts
namespace fontaine_baleine_bleue_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 5.95, HZ = 5.45;
constexpr double POOL_R = 5.45, POOL_RIM = 0.4, POOL_H = 0.14;   // :20
constexpr double INNER_R = 1.95, INNER_RIM = 0.3, INNER_H = 0.62;
inline void draw(MeshBuilder& q) {
  const Rgb KERB = hex("#d9d8d2"), TILE = hex("#8fb3d4"), WATER = hex("#6fa3cc");
  const double y0 = G;
  { RoundBasinO o; o.rim = POOL_RIM; o.depth = POOL_H; o.stone = KERB; o.water = shade(WATER, 1.1); o.sides = 40; roundBasin(q, 0, 0, y0, POOL_R, o); }
  { RoundBasinO o; o.rim = INNER_RIM; o.depth = INNER_H; o.lip = 0.06; o.stone = TILE; o.water = WATER; o.sides = 28; roundBasin(q, 0, 0, y0 + POOL_H - 0.06, INNER_R, o); }
}
}  // namespace
inline void fontaineBaleineBleue(MeshBuilder& out, const Fit& fit) { using namespace fontaine_baleine_bleue_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-diane.ts
namespace fontaine_diane_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.2, HZ = 3.2;
inline void draw(MeshBuilder& q) {
  HittorffO o; o.basinR = 3.0; o.wall = 0.75; o.pedW = 1.35; o.pedH = 0.85; o.neckH = 0.95; o.vasqueR = 1.85; o.vasqueDepth = 0.6;
  o.stone = hex("#b9b3a2"); o.metal = hex("#8f938a"); o.water = hex("#6f9096"); o.jet = hex("#dfeaec");
  hittorffFountain(q, 0, 0, G, o);
}
}  // namespace
inline void fontaineDiane(MeshBuilder& out, const Fit& fit) { using namespace fontaine_diane_ts; fitted(out, fit, HX, HZ, draw); }

// ---- colonne-daubenton.ts
namespace colonne_daubenton_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.2, HZ = 1.6;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#c8c3b5");
  const double SOCLE_HW = 0.5, SOCLE_H = 0.14, DIE_HW = 0.42, DIE_H = 0.85, SHAFT_R = 0.19, SHAFT_H = 3.6;
  const std::array<std::array<double, 2>, 7> URN = {{{0.14, 0}, {0.1, 0.06}, {0.2, 0.22}, {0.17, 0.4}, {0.08, 0.46}, {0.1, 0.52}, {0, 0.56}}};
  const double SLAB_W = 1.4, SLAB_D = 0.62, SLAB_H = 0.22, SLAB_Z = -1.0;
  double y = G;
  block(q, -SOCLE_HW, SOCLE_HW, -SOCLE_HW, SOCLE_HW, y, y + SOCLE_H, shade(STONE, 0.9)); y += SOCLE_H;
  block(q, -DIE_HW, DIE_HW, -DIE_HW, DIE_HW, y, y + DIE_H, STONE);
  block(q, -DIE_HW - 0.04, DIE_HW + 0.04, -DIE_HW - 0.04, DIE_HW + 0.04, y + DIE_H - 0.08, y + DIE_H, shade(STONE, 1.04));
  y += DIE_H;
  ColumnOpts co; co.order = ColumnOrder::tuscan;
  classicalColumn(q, 0, 0, y, y + SHAFT_H, SHAFT_R, STONE, co);
  y += SHAFT_H;
  LatheProfile prof;
  for (const auto& p : URN) prof.push_back({p[0], y + p[1]});
  column_ts::lathe(q, 0, 0, prof, 14, shade(STONE, 0.95));
  block(q, -SLAB_W / 2, SLAB_W / 2, SLAB_Z - SLAB_D / 2, SLAB_Z + SLAB_D / 2, G, G + SLAB_H, shade(STONE, 0.97));
  PlaqueO p; p.x = 0; p.z = SLAB_Z - SLAB_D / 2 - 0.001; p.y0 = G + 0.03; p.w = SLAB_W - 0.2; p.h = SLAB_H - 0.06; p.panel = shade(STONE, 1.02); p.letters = shade(STONE, 0.45); p.lines = {0.6, 0.8};
  plaque(q, p);
}
}  // namespace
inline void colonneDaubenton(MeshBuilder& out, const Fit& fit) { using namespace colonne_daubenton_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-embacle.ts
namespace fontaine_embacle_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.6, HZ = 2.4;
struct Plate { double a[3]; double yaw, pitch, len, wid, t; };
inline void draw(MeshBuilder& q) {
  const Rgb BRONZE = hex("#4a3b2f"), WATER = hex("#2d4448");
  const Ring POOL = {{-2.6, -0.6}, {-1.6, -1.6}, {0.2, -1.8}, {2.0, -1.5}, {3.0, -0.4}, {2.8, 0.8}, {1.2, 1.5}, {-0.6, 1.4}, {-2.2, 0.9}};
  const double POOL_Y = 0.03;
  static const Plate PLATES[] = {
    {{-3.5, -0.2, 0.0}, 8, 4, 3.4, 2.4, 0.12}, {{-1.0, 0.1, -0.05}, 16, 24, 3.6, 1.5, 0.12}, {{-2.0, 1.2, 0.0}, -30, 28, 1.4, 1.1, 0.12},
    {{1.0, -1.6, 0.0}, 95, 18, 3.0, 1.4, 0.12}, {{0.6, 0.1, 0.0}, 150, 20, 2.6, 1.2, 0.12}, {{3.0, -1.2, 0.0}, 125, 14, 2.4, 1.3, 0.12},
    {{2.4, 0.5, 0.0}, 40, 34, 2.2, 1.0, 0.12}};
  const Ring pool = ccw(POOL);
  capPolygonWithHoles(q, {pool}, G + POOL_Y, WATER, FIXED);
  for (const Plate& p : PLATES) {
    TiltedSlabO o; o.yawDeg = p.yaw; o.pitchDeg = p.pitch; o.len = p.len; o.wid = p.wid; o.thick = p.t; o.c = shade(BRONZE, 1 + ((std::fmod(p.yaw, 7)) - 3) * 0.03);
    tiltedSlab(q, p.a[0], G + p.a[2], p.a[1], o);
  }
}
}  // namespace
inline void fontaineEmbacle(MeshBuilder& out, const Fit& fit) { using namespace fontaine_embacle_ts; fitted(out, fit, HX, HZ, draw); }

// ---- danse-fontaine-emergente.ts
namespace danse_fontaine_emergente_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 15.8, HZ = 3.4;
constexpr int HUMPS = 4;
constexpr double LENGTH = 30, WIGGLE = 2.6, PEAK = 1.85, SINK = 0.2, RADIUS = 0.85, HOOP_PITCH = 0.62, FIN_PITCH = 1.15, FIN_H = 0.75;
inline V3 axis(double t) {
  const double x = (t - 0.5) * LENGTH;
  const double z = jsSin(t * PI * 2 * 1.1 + 0.4) * WIGGLE;
  const double h = jsSin(t * HUMPS * PI);
  const double env = 0.55 + 0.45 * jsSin(t * PI);
  const double y = h >= 0 ? h * PEAK * env : h * SINK;
  return {x, G + y - 0.05, z};
}
inline double rad(double t) { return RADIUS * (0.55 + 0.45 * jsMin(jsMin(1.0, jsSin(jsMin(1.0, t * 6) * PI / 2)), jsSin(jsMin(1.0, (1 - t) * 6) * PI / 2))); }
inline void draw(MeshBuilder& q) {
  const Rgb GLASS = hex("#9fc0c8"), STEEL = hex("#c9ced0"), WATER = hex("#5f93a8");
  const int N = 160;
  std::vector<V3> path;
  for (int i = 0; i <= N; i++) path.push_back(axis(double(i) / N));
  sweptTube(q, path, rad, 14, GLASS, true);
  std::vector<V3> p2;
  for (const V3& p : path) p2.push_back({p[0], p[1] - 0.04, p[2]});
  sweptTube(q, p2, [](double t) { return rad(t) * 0.93; }, 10, WATER, false);
  auto tan = [&](int i) -> V3 {
    const V3 a = path[std::max(0, i - 1)], b = path[std::min(N, i + 1)];
    return {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
  };
  const int hoops = int(jsRound(LENGTH / HOOP_PITCH));
  for (int k = 1; k < hoops; k++) {
    const int i = int(jsRound((double(k) / hoops) * N));
    if (path[i][1] < G - 0.1) continue;
    hoop(q, path[i], tan(i), rad(double(i) / N) * 1.04, 0.045, STEEL);
  }
  const int fins = int(jsRound(LENGTH / FIN_PITCH));
  for (int k = 1; k < fins; k++) {
    const int i = int(jsRound((double(k) / fins) * N));
    const V3 p = path[i];
    if (p[1] < G + 0.15) continue;
    const V3 t = tan(i);
    const double tl = jsOr1(jsHypot({t[0], t[2]}));
    const V3 lean{t[0] / tl, 0, t[2] / tl};
    const V3 side{lean[2], 0, -lean[0]};
    const double r = rad(double(i) / N);
    FinPlateO fo; fo.h = FIN_H; fo.len = 0.6; fo.thick = 0.05; fo.c = shade(STEEL, 0.92);
    finPlate(q, V3{p[0], p[1] + r * 0.92, p[2]}, lean, side, fo);
  }
}
}  // namespace
inline void danseFontaineEmergente(MeshBuilder& out, const Fit& fit) { using namespace danse_fontaine_emergente_ts; fitted(out, fit, HX, HZ, draw); }

// ---- droits-de-l-homme.ts
namespace droits_de_l_homme_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 7.5, HZ = 7.5;
constexpr double PODIUM = 7.25, STEP_H = 0.3, TOWER_H0 = 3.9, TOWER_H1 = 3.4, TOWER_Y = 11.2;
constexpr double OBELISK_Z = -4.6, OBELISK_X = 1.75, OBELISK_H = 14.0, POT_AT = 6.45;
inline void draw(MeshBuilder& out) {
  const double CORNICE[3][2] = {{3.85, 0.55}, {4.15, 0.35}, {3.95, 0.35}};
  const double FIG_GROUP[2] = {-4.2, -5.9}, FIG_TOGA[2] = {4.7, -3.9};
  const Rgb STONE = hex("#cbbb97"), CORNICE_C = hex("#a39573"), PODIUM_C = hex("#b9b5a8"), BRONZE = hex("#2c2a22"), GILT = hex("#c9a640"), VERDIGRIS = hex("#78a28c"), TRIM = hex("#3a3a34");
  const double y0 = G;
  block(out, -PODIUM, PODIUM, -PODIUM, PODIUM, y0 - 0.1, y0 + STEP_H, PODIUM_C);
  block(out, -PODIUM + 0.45, PODIUM - 0.45, -PODIUM + 0.45, PODIUM - 0.45, y0 + STEP_H, y0 + 2 * STEP_H, shade(PODIUM_C, 1.04));
  for (int i = 0; i < 3; i++) block(out, -1.6, 1.6, -PODIUM - 0.5 + i * 0.17, -PODIUM + 0.5, y0, y0 + 0.1 * (i + 1) * 2, shade(PODIUM_C, 0.97 + 0.01 * i));
  const double top = y0 + 2 * STEP_H;
  const double ty1 = top + TOWER_Y;
  batteredTower(out, 0, 0, top, ty1, TOWER_H0, TOWER_H1, STONE, 0.9);
  double y = ty1;
  for (const auto& c : CORNICE) { block(out, -c[0], c[0], -c[0], c[0], y, y + c[1], CORNICE_C); y += c[1]; }
  block(out, -1.1, 1.1, TOWER_H0 - 0.02, TOWER_H0 + 0.1, top, top + 3.4, shade(STONE, 0.88));
  block(out, -0.8, 0.8, TOWER_H0 + 0.1, TOWER_H0 + 0.16, top, top + 3.1, BRONZE);
  block(out, -0.45, 0.45, TOWER_H0 - 0.15, TOWER_H0 + 0.1, top + 5.6, top + 6.5, BRONZE);
  const double fz = -(TOWER_H0 + (TOWER_H1 - TOWER_H0) * 0.5);
  block(out, -0.6, 0.6, fz - 0.12, fz, top + 8.6, top + 9.0, shade(STONE, 0.78));
  block(out, -0.4, 0.4, fz - 0.12, fz, top + 9.0, top + 9.4, shade(STONE, 0.78));
  block(out, -0.2, 0.2, fz - 0.12, fz, top + 9.4, top + 9.8, shade(STONE, 0.78));
  block(out, -1.4, 1.4, fz - 0.06, fz, top + 4.2, top + 6.4, shade(STONE, 0.9));
  block(out, TOWER_H1 - 0.2, TOWER_H1 + 1.0, fz - 0.3, fz + 0.3, top + 8.4, top + 9.5, shade(STONE, 0.9));
  for (int sx : {-1, 1}) for (int i = 0; i < 6; i++) {
    const double zc = -2.7 + i * 1.08;
    const double h = 3.45;
    block(out, sx > 0 ? h : -h - 0.12, sx > 0 ? h + 0.12 : -h, zc - 0.35, zc + 0.35, top + 3.1, top + 3.9, shade(STONE, 0.82));
    block(out, sx > 0 ? h + 0.12 : -h - 0.18, sx > 0 ? h + 0.18 : -h - 0.12, zc - 0.22, zc + 0.22, top + 3.25, top + 3.75, BRONZE);
  }
  auto foot = [&](double x) { block(out, x - 0.7, x + 0.7, OBELISK_Z - 0.7, OBELISK_Z + 0.7, top, top + 0.5, shade(STONE, 0.85)); };
  foot(-OBELISK_X); foot(OBELISK_X);
  { ObeliskO o; o.w0 = 0.85; o.w1 = 0.38; o.sides = 4; o.c = BRONZE; o.tip = 0.9; o.tipC = GILT; obelisk(out, -OBELISK_X, OBELISK_Z, top + 0.5, top + OBELISK_H, o); }
  { ObeliskO o; o.w0 = 1.0; o.w1 = 0.45; o.sides = 3; o.c = BRONZE; o.tip = 0.9; o.tipC = GILT; o.turn = PI; obelisk(out, OBELISK_X, OBELISK_Z, top + 0.5, top + OBELISK_H + 0.5, o); }
  for (int k = 1; k < 9; k++) {
    const double yy = top + 0.5 + k * 1.45;
    const double f = 1 - (yy - top - 0.5) / OBELISK_H;
    const double wa = (0.38 + (0.85 - 0.38) * f) / 2 + 0.015;
    block(out, -OBELISK_X - wa, -OBELISK_X + wa, OBELISK_Z - wa, OBELISK_Z + wa, yy, yy + 0.07, shade(BRONZE, 1.5));
  }
  for (int sx : {-1, 1}) { FirePotO o; o.stone = shade(PODIUM_C, 0.95); o.bronze = BRONZE; firePot(out, sx * POT_AT, -POT_AT, top, o); }
  for (const double* fp : {FIG_GROUP, FIG_TOGA}) { DrumPedestalO o; o.r = 0.8; o.h = 0.75; o.drum = VERDIGRIS; o.trim = TRIM; drumPedestal(out, fp[0], fp[1], top, o); }
}
}  // namespace
inline void droitsDeLHomme(MeshBuilder& out, const Fit& fit) { using namespace droits_de_l_homme_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-arts-metiers.ts
namespace fontaine_arts_metiers_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 11.5, HZ = 18;
constexpr double BASIN_HL = 10.2, BASIN_HW = 3.3, BASIN_DZ = 13.85, RIM = 0.42, WALL_H = 0.4, PLINTH_HX = 2.15, PLINTH_HZ = 0.95, PLINTH_H = 0.75;
constexpr double LEDGE = 0.2, PED_R = 0.75, CUP_UP = 1.0, VASQUE_UP = 1.55, JET_H = 1.7;
inline void one(MeshBuilder& q, double cz) {
  const Rgb STONE = hex("#d4cfc0"), PLINTH = hex("#c4bfae"), BRONZE = hex("#4f6b5c"), WATER = hex("#6f929c"), FALL = hex("#cfe0e3");
  const Ring plan = stadiumPlan(0, cz, BASIN_HL, BASIN_HW);
  const Ring inner = stadiumPlan(0, cz, BASIN_HL - RIM, BASIN_HW - RIM);
  basin(q, plan, inner, 0, G + WALL_H, STONE, WATER);
  falls(q, inner, G + 0.05, G + WALL_H - 0.1, FALL);
  const double y0 = G;
  block(q, -PLINTH_HX, PLINTH_HX, cz - PLINTH_HZ, cz + PLINTH_HZ, y0 - 0.1, y0 + PLINTH_H, PLINTH);
  block(q, -PLINTH_HX - 0.08, PLINTH_HX + 0.08, cz - PLINTH_HZ - 0.08, cz + PLINTH_HZ + 0.08, y0 + PLINTH_H, y0 + PLINTH_H + LEDGE, shade(PLINTH, 1.06));
  const double yl = y0 + PLINTH_H + LEDGE;
  column_ts::lathe(q, 0, cz, {{PED_R + 0.1, yl}, {PED_R, yl + 0.12}, {PED_R * 0.75, yl + 0.4}, {PED_R * 0.68, yl + 0.55}, {PED_R * 0.8, yl + 0.8}, {PED_R, yl + CUP_UP - 0.1}, {PED_R * 1.05, yl + CUP_UP}}, 20, STONE);
  prism(q, 0, cz, yl + CUP_UP - 0.04, yl + CUP_UP, PED_R * 0.95, 20, WATER, FIXED, PED_R * 0.95, true);
  column_ts::lathe(q, 0, cz, {{0.14, yl + CUP_UP}, {0.1, yl + CUP_UP + 0.15}, {0.22, yl + CUP_UP + 0.3}, {0.3, yl + VASQUE_UP - 0.1}, {0.34, yl + VASQUE_UP}}, 12, shade(STONE, 0.95));
  for (int s : {-1, 1}) {
    prism(q, 0, cz + s * (PED_R * 0.78), yl + 0.55, yl + 0.8, 0.13, 6, shade(STONE, 0.85), FIXED, 0.12, true);
    for (int g : {-1, 1}) beam(q, V3{g * 0.12, yl + 0.5, cz + s * PED_R * 0.76}, V3{g * 0.5, yl + 0.35, cz + s * PED_R * 0.65}, 0.05, BRONZE);
  }
  beam(q, V3{0, yl + VASQUE_UP, cz}, V3{0, yl + VASQUE_UP + JET_H, cz}, 0.025, FALL);
  for (int i = 0; i < 8; i++) {
    const double a = (double(i) / 8) * PI * 2 + 0.2;
    beam(q, V3{jsCos(a) * PED_R * 1.0, yl + CUP_UP - 0.1, cz + jsSin(a) * PED_R}, V3{jsCos(a) * (PED_R + 0.55), y0 + 0.28, cz + jsSin(a) * (PED_R + 0.55)}, 0.03, FALL);
  }
}
inline void draw(MeshBuilder& q) { one(q, BASIN_DZ); one(q, -BASIN_DZ); }
}  // namespace
inline void fontaineArtsMetiers(MeshBuilder& out, const Fit& fit) { using namespace fontaine_arts_metiers_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-louvois.ts
namespace fontaine_louvois_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double R = 7.1;
constexpr double BASIN_R = 6.0, BASIN_H = 0.55, STEP = 0.2, PED = 0.95, PED_Y = 2.0, BOWL_R = 2.6, BOWL_D = 1.05, STEM_UP = 1.1, UPED = 0.7, UPED_H = 0.65;
constexpr int MASCARONS = 16, JETS = 10;
inline void draw(MeshBuilder& q) {
  const Rgb IRON = hex("#a98a62"), STONE = hex("#c9c2b0"), KERB = hex("#b8b2a2"), WATER = hex("#6d93a0"), FALL = hex("#c4d8dc"), MASK = hex("#7d6444");
  basin(q, octagon(BASIN_R + 0.55), octagon(BASIN_R + 0.15), 0, G + STEP, KERB, WATER);
  basin(q, octagon(BASIN_R), octagon(BASIN_R - 0.4), 0, G + BASIN_H, STONE, WATER);
  falls(q, octagon(BASIN_R), G + 0.1, G + BASIN_H - 0.05, FALL);
  const double y0 = G + 0.05;
  block(q, -PED - 0.25, PED + 0.25, -PED - 0.25, PED + 0.25, y0, y0 + 0.3, shade(STONE, 0.95));
  block(q, -PED, PED, -PED, PED, y0 + 0.3, y0 + PED_Y - 0.25, STONE);
  for (int sx : {-1, 1}) for (int sz : {-1, 1}) block(q, sx * PED - 0.12, sx * PED + 0.12, sz * PED - 0.12, sz * PED + 0.12, y0 + 0.3, y0 + PED_Y - 0.25, shade(STONE, 0.9));
  block(q, -PED - 0.15, PED + 0.15, -PED - 0.15, PED + 0.15, y0 + PED_Y - 0.25, y0 + PED_Y, shade(STONE, 1.05));
  const double yb = y0 + PED_Y;
  FountainBowlO fb; fb.depth = BOWL_D; fb.stem = PED * 0.8; fb.body = IRON; fb.water = WATER;
  const double rim = fountainBowl(q, 0, 0, yb, BOWL_R, fb);
  for (int i = 0; i < MASCARONS; i++) {
    const double a = (double(i) / MASCARONS) * PI * 2;
    const bool m = i % 2 == 0;
    prism(q, jsSin(a) * (BOWL_R * 1.03), jsCos(a) * (BOWL_R * 1.03), rim - 0.55, rim - 0.33, m ? 0.1 : 0.13, 6, m ? MASK : shade(IRON, 0.9), FIXED, m ? 0.08 : 0.11, true);
  }
  { JetRingO j; j.rise = 0.3; j.c = FALL; j.phase = PI / MASCARONS; jetRing(q, 0, 0, MASCARONS / 2, BOWL_R * 1.05, rim - 0.45, BOWL_R + 1.7, y0 + BASIN_H - 0.15, j); }
  const double yu = rim + STEM_UP - 0.15;
  column_ts::lathe(q, 0, 0, {{0.5, rim - 0.1}, {0.42, rim + 0.3}, {0.4, yu}}, 12, shade(IRON, 0.95));
  block(q, -UPED, UPED, -UPED, UPED, yu, yu + UPED_H, STONE);
  block(q, -UPED - 0.1, UPED + 0.1, -UPED - 0.1, UPED + 0.1, yu, yu + 0.12, shade(STONE, 1.05));
  block(q, -UPED - 0.1, UPED + 0.1, -UPED - 0.1, UPED + 0.1, yu + UPED_H - 0.1, yu + UPED_H, shade(STONE, 1.05));
  { JetRingO j; j.rise = 0.35; j.c = FALL; j.phase = 0.1; jetRing(q, 0, 0, JETS, 1.0, yu + UPED_H + 2.7, BOWL_R * 0.78, rim - 0.1, j); }
}
}  // namespace
inline void fontaineLouvois(MeshBuilder& out, const Fit& fit) { using namespace fontaine_louvois_ts; fitted(out, fit, R, R, draw); }
}  // namespace geo
