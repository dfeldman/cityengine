// landmarks/paris/monuments/minor/: fontaine-ambassadeurs, fontaine-avril, fontaine-baque-issy, fontaine-bassin-soufflot, fontaine-bassins-palais,
// fontaine-childebert, fontaine-cirque. Uses paris_lmt4_kit.hpp (geo::mk_ts). `// <file>.ts:N` tags.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "paris_monuments_plaza_common.hpp"

namespace geo {

// ---- fontaine-ambassadeurs.ts
namespace fontaine_ambassadeurs_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.2, HZ = 3.2;
constexpr double BASIN_R = 2.8, RIM_W = 0.42, WALL_H = 0.75;
constexpr double PED_W = 1.1, PED_FOOT_H = 0.25, PED_H = 0.95, PED_TOP = 0.12, PED_Y0 = 0.15;
constexpr double REED_H = 0.55, REED_R0 = 0.52, REED_R1 = 0.2;
constexpr double BOWL_R = 1.55, BOWL_D = 0.5, BOWL_STEM = 0.3;
constexpr int MASKS = 8;
constexpr double MASK_R = 0.11, CROWN_H = 0.35, CROWN_R = 0.34, JET_RISE = 0.18;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#cfc7b2"), IRON = hex("#5f6b5f"), WATER = hex("#7fa3ad"), JET = hex("#dfeaec"), REED = hex("#4f5b4a");
  auto y = [](double v) { return G + v; };
  { RoundBasinO o; o.rim = RIM_W; o.depth = WALL_H; o.lip = 0.05; o.stone = STONE; o.water = WATER; o.sides = 40; roundBasin(q, 0, 0, y(0), BASIN_R, o); }
  double h = PED_Y0;
  const double w = PED_W;
  block(q, -w * 0.62, w * 0.62, -w * 0.62, w * 0.62, y(h), y(h + PED_FOOT_H), shade(STONE, 0.92));
  h += PED_FOOT_H;
  block(q, -w / 2, w / 2, -w / 2, w / 2, y(h), y(h + PED_H), STONE);
  const double pw = w * 0.34, ph = PED_H * 0.3, py = h + PED_H * 0.35, pf = w / 2 + 0.02;
  const Rgb panel = shade(STONE, 0.84);
  block(q, -pw, pw, -pf, -w / 2, y(py), y(py + ph), panel);
  block(q, -pw, pw, w / 2, pf, y(py), y(py + ph), panel);
  block(q, -pf, -w / 2, -pw, pw, y(py), y(py + ph), panel);
  block(q, w / 2, pf, -pw, pw, y(py), y(py + ph), panel);
  h += PED_H;
  block(q, -w * 0.58, w * 0.58, -w * 0.58, w * 0.58, y(h), y(h + PED_TOP), shade(STONE, 1.04));
  h += PED_TOP;
  column_ts::lathe(q, 0, 0, {{REED_R0, y(h)}, {REED_R0 * 0.9, y(h + REED_H * 0.3)}, {REED_R1 * 1.3, y(h + REED_H * 0.7)}, {REED_R1, y(h + REED_H)}}, 20, REED);
  h += REED_H;
  FountainBowlO fb; fb.depth = BOWL_D; fb.stem = BOWL_STEM; fb.drop = 0.08; fb.body = IRON; fb.water = WATER;
  const double top = fountainBowl(q, 0, 0, y(h), BOWL_R, fb);
  for (int i = 0; i < MASKS; i++) {
    const double a = ((i + 0.5) / MASKS) * PI * 2, r = BOWL_R * 1.04;
    prism(q, jsSin(a) * r, jsCos(a) * r, top - 0.28, top - 0.28 + MASK_R * 1.6, MASK_R, 8, shade(IRON, 1.12), FIXED, MASK_R, true);
  }
  { JetRingO j; j.rise = JET_RISE; j.r = 0.018; j.c = JET; j.phase = 0.2; jetRing(q, 0, 0, MASKS * 2, BOWL_R * 1.04, top - 0.2, BOWL_R + 0.75, y(WALL_H - 0.12), j); }
  column_ts::lathe(q, 0, 0, {{BOWL_R * 0.3, top}, {CROWN_R, top + CROWN_H * 0.4}, {CROWN_R * 0.7, top + CROWN_H}}, 14, REED);
}
}  // namespace
inline void fontaineAmbassadeurs(MeshBuilder& out, const Fit& fit) { using namespace fontaine_ambassadeurs_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-avril.ts
namespace fontaine_avril_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 4.7, HZ = 4.7;
constexpr double BASIN_R = 4.5, RIM_W = 0.4, RIM_H = 0.42, FOOT_R = 1.0, FOOT_H = 0.5, FOOT2_R = 0.62, FOOT2_H = 0.35;
constexpr double PYL_W0 = 0.5, PYL_W1 = 0.3, PYL_H = 2.3, BOSS_W = 0.62, BOSS_H = 0.3, CAP_W = 0.34, CAP_H = 0.16;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#d9d5c8"), WATER = hex("#86a8ae"), VERDI = hex("#5f9a86"), JET = hex("#dfeaec");
  const double y0 = G;
  { RoundBasinO o; o.rim = RIM_W; o.depth = RIM_H; o.lip = 0.04; o.stone = STONE; o.water = WATER; o.sides = 40; roundBasin(q, 0, 0, y0, BASIN_R, o); }
  double y = y0 + RIM_H - 0.12;
  prism(q, 0, 0, y, y + FOOT_H, FOOT_R, 20, shade(STONE, 0.97), FIXED, FOOT_R * 0.8, true); y += FOOT_H;
  prism(q, 0, 0, y, y + FOOT2_H, FOOT2_R, 16, STONE, FIXED, FOOT2_R * 0.85, true); y += FOOT2_H;
  prism(q, 0, 0, y, y + PYL_H, PYL_W0 * 0.7, 4, VERDI, FIXED, PYL_W1 * 0.7, true, PI / 4);
  prism(q, 0, 0, y, y + 0.35, PYL_W0 * 0.78, 4, shade(VERDI, 0.8), FIXED, PYL_W0 * 0.74, true, PI / 4);
  y += PYL_H;
  prism(q, 0, 0, y, y + BOSS_H, PYL_W1 * 0.7, 4, shade(VERDI, 0.85), FIXED, BOSS_W * 0.7, true, PI / 4); y += BOSS_H;
  block(q, -CAP_W / 2, CAP_W / 2, -CAP_W / 2, CAP_W / 2, y, y + CAP_H, shade(STONE, 0.6));
  prism(q, 0, 0, y0 + RIM_H - 0.1, y0 + RIM_H + 0.0, 0.01, 6, JET, FIXED, 0.01, true);
}
}  // namespace
inline void fontaineAvril(MeshBuilder& out, const Fit& fit) { using namespace fontaine_avril_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-baque-issy.ts
namespace fontaine_baque_issy_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double R = 4.2;
constexpr double BASIN_R = 1.55, BASIN_H = 0.4, COL_R = 0.23, COL_H = 2.7;
constexpr int SPIKES = 9;
constexpr double SPIKE_H = 1.5;
inline void column(MeshBuilder& q, double x, double z, double y0, double h, double r) {
  const Rgb STONE = hex("#c9c3b2");
  const int n = int(jsMax(2.0, jsRound(h / 0.3)));
  for (int i = 0; i < n; i++) {
    const double a = y0 + (h * i) / n;
    prism(q, x, z, a, a + h / n - 0.012, r, 10, shade(STONE, (i % 2) ? 0.97 : 1.03), FIXED, r, true);
  }
}
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#c9c3b2"), BRICK = hex("#9a5f47"), STEEL = hex("#9aa0a4"), WATER = hex("#6f8f94");
  const double TALL[3][2] = {{-1.9, 1.5}, {0.2, 2.0}, {2.3, 1.1}};
  const double STUMPS[4][3] = {{-1.9, -0.3, 0.95}, {-1.3, -1.5, 0.8}, {1.9, 0.0, 1.1}, {1.6, -1.2, 0.75}};
  const double y0 = G;
  block(q, -3.6, 3.6, -3.0, 3.6, y0 - 0.12, y0, shade(STONE, 0.86));
  { RoundBasinO o; o.rim = 0.3; o.depth = BASIN_H; o.lip = 0.06; o.stone = BRICK; o.water = WATER; roundBasin(q, 0, 0, y0, BASIN_R, o); }
  for (int i = 0; i < SPIKES; i++) {
    const double a = i * 2.4;
    const double lean = 0.15 + 0.12 * (i % 3);
    const double h = SPIKE_H * (0.55 + 0.45 * double((i * 5) % 7) / 6);
    sweptTube(q, {V3{jsSin(a) * 0.1, y0 + 0.05, jsCos(a) * 0.1}, V3{jsSin(a) * (0.1 + lean * h), y0 + 0.05 + h, jsCos(a) * (0.1 + lean * h)}}, 0.03, 4, STEEL);
  }
  for (int i = 0; i < 3; i++) {
    const double x = TALL[i][0], z = TALL[i][1];
    block(q, x - 0.34, x + 0.34, z - 0.34, z + 0.34, y0, y0 + 0.14, shade(STONE, 0.92));
    column(q, x, z, y0 + 0.14, COL_H, COL_R);
    const double yc = y0 + 0.14 + COL_H;
    block(q, x - 0.4, x + 0.4, z - 0.4, z + 0.4, yc, yc + 0.22, shade(STONE, 1.06));
    if (i == 2) block(q, x - 0.3, x + 0.3, z - 0.3, z + 0.3, yc + 0.22, yc + 0.5, shade(STONE, 0.98));
  }
  const double* a = TALL[0]; const double* b = TALL[1];
  const double yl = y0 + 0.14 + COL_H + 0.22;
  const double lx0 = jsMin(a[0], b[0]) - 0.45, lx1 = jsMax(a[0], b[0]) + 0.45;
  block(q, lx0, lx1, jsMin(a[1], b[1]) - 0.45, jsMax(a[1], b[1]) + 0.45, yl, yl + 0.28, shade(STONE, 0.98));
  block(q, lx0 + 0.12, lx1 - 0.12, jsMin(a[1], b[1]) - 0.33, jsMax(a[1], b[1]) + 0.33, yl + 0.28, yl + 0.42, shade(STONE, 1.04));
  for (const auto& s : STUMPS) {
    const double x = s[0], z = s[1], h = s[2];
    column(q, x, z, y0, h, COL_R * 0.95);
    block(q, x - 0.3, x + 0.3, z - 0.3, z + 0.3, y0 + h, y0 + h + 0.14, shade(STONE, 1.05));
  }
}
}  // namespace
inline void fontaineBaqueIssy(MeshBuilder& out, const Fit& fit) { using namespace fontaine_baque_issy_ts; fitted(out, fit, R, R, draw); }

// ---- fontaine-bassin-soufflot.ts
namespace fontaine_bassin_soufflot_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 7.3, HZ = 7.3;
constexpr double BASIN_R = 7.0, RIM_W = 0.85, RIM_H = 0.5;
constexpr int BLOCKS = 8;
constexpr double BLOCK_R = 0.82, BLOCK_W = 0.34, BLOCK_H = 0.5;
constexpr int JETS = 40;
constexpr double JET_R0 = BASIN_R - RIM_W - 0.05, JET_R1 = 4.6;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#c9c3b3"), WATER = hex("#7fa3ad"), JET = hex("#dfeaec");
  auto y = [](double v) { return G + v; };
  { RoundBasinO o; o.rim = RIM_W; o.depth = RIM_H; o.lip = 0.04; o.stone = STONE; o.water = WATER; o.sides = 48; roundBasin(q, 0, 0, y(0), BASIN_R, o); }
  for (int i = 0; i < BLOCKS; i++) {
    const double a = ((i + 0.5) / BLOCKS) * PI * 2, x = jsSin(a) * BLOCK_R, z = jsCos(a) * BLOCK_R;
    block(q, x - BLOCK_W / 2, x + BLOCK_W / 2, z - BLOCK_W / 2, z + BLOCK_W / 2, y(0.36), y(BLOCK_H), shade(STONE, 0.95));
  }
  prism(q, 0, 0, y(0.36), y(0.4), 1.0, 16, shade(STONE, 0.9), FIXED, 1.0, true);
  { JetRingO j; j.rise = 0.35; j.r = 0.012; j.c = JET; jetRing(q, 0, 0, JETS, JET_R0, y(0.42), JET_R1, y(0.4), j); }
}
}  // namespace
inline void fontaineBassinSoufflot(MeshBuilder& out, const Fit& fit) { using namespace fontaine_bassin_soufflot_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-bassins-palais.ts
namespace fontaine_bassins_palais_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 4.0, HZ = 4.0;
constexpr double RIM_W = 0.42, RIM_H = 0.34, LIP = 0.05;
constexpr int REEDS = 22;
constexpr double REED_R = 0.32, REED_H = 0.62, JET_H = 3.2;
inline double sign(double v) { return v > 0 ? 1 : v < 0 ? -1 : v; }
inline Ring ringF(double hx, double hz, int n, double pw) {
  Ring out;
  for (int i = 0; i < n; i++) {
    const double a = (double(i) / n) * PI * 2, c = jsCos(a), s = jsSin(a);
    out.push_back({hx * sign(c) * std::pow(std::fabs(c), 2 / pw), hz * sign(s) * std::pow(std::fabs(s), 2 / pw)});
  }
  return out;
}
inline Ring inset(const Ring& p, double d) {
  Ring o;
  for (const P2& q : p) { const double l = jsOr1(jsHypot({q.x, q.z})); o.push_back({q.x * (1 - d / l), q.z * (1 - d / l)}); }
  return o;
}
inline void stoneBasin(MeshBuilder& q, const Ring& plan, double rim) {
  const Rgb STONE = hex("#cfc9b9"), WATER = hex("#7e9fa6");
  const double y0 = G;
  const Ring inner = inset(plan, rim);
  basin(q, plan, inner, y0, y0 + RIM_H, STONE, WATER);
  const Rgb lc = shade(STONE, 1.06);
  const Ring outer = inset(plan, -0.06);
  walls(q, outer, y0 + RIM_H, y0 + RIM_H + LIP, lc);
  Ring ic = ccw(inner);
  Ring ir(ic.rbegin(), ic.rend());
  capPolygonWithHoles(q, {ccw(outer), ir}, y0 + RIM_H + LIP, lc, FIXED);
}
inline void drawRound(MeshBuilder& q) {
  const Rgb STONE = hex("#cfc9b9"), IRON = hex("#3d4540"), JET = hex("#e3eeef");
  (void)STONE;
  const double r = HX;
  stoneBasin(q, ringF(r, r, 40, 2), RIM_W);
  const double y = G + RIM_H - 0.05;
  for (int i = 0; i < REEDS; i++) {
    const double a = (double(i) / REEDS) * PI * 2 * 2.7, rr = REED_R * (0.25 + 0.75 * std::fmod(i * 0.618, 1.0));
    prism(q, jsSin(a) * rr, jsCos(a) * rr, y, y + REED_H * (0.7 + 0.3 * std::fmod(i * 0.37, 1.0)), 0.07, 5, IRON, FIXED, 0.012);
  }
  prism(q, 0, 0, y, y + REED_H * 0.55, 0.2, 10, shade(IRON, 1.1), FIXED, 0.14);
  prism(q, 0, 0, y + REED_H * 0.5, y + JET_H, 0.09, 8, JET, FIXED, 0.015);
  { JetRingO j; j.rise = 0.5; j.r = 0.014; j.c = JET; jetRing(q, 0, 0, 14, 0.06, y + JET_H * 0.8, 0.9, y + 0.1, j); }
}
inline void drawOval(MeshBuilder& q, double hx, double hz) {
  const Rgb STONE = hex("#cfc9b9"), WATER = hex("#7e9fa6"), BRONZE = hex("#4d5a44"), JET = hex("#e3eeef");
  stoneBasin(q, ringF(hx, hz, 48, 2.6), RIM_W);
  const double y = G + RIM_H - 0.05;
  prism(q, 0, 0, y, y + 0.35, 0.8, 12, shade(STONE, 0.95), FIXED, 0.7);
  FountainBowlO fb; fb.depth = 0.8; fb.stem = 0.35; fb.drop = 0.1; fb.sides = 24; fb.body = shade(STONE, 0.7); fb.water = WATER;
  const double top = fountainBowl(q, 0, 0, y + 0.35, 0.78, fb);
  prism(q, 0, 0, top, top + 1.4, 0.07, 8, JET, FIXED, 0.015);
  { JetRingO j; j.rise = 0.35; j.r = 0.012; j.c = JET; jetRing(q, 0, 0, 12, 0.05, top + 1.1, 0.7, top, j); }
  for (int i = 0; i < 4; i++) {
    const double a = (double(i) / 4) * PI * 2 + 0.4, x = jsSin(a) * 0.62, z = jsCos(a) * 0.62;
    plaza_common_ts::blob(q, x, y + 0.5, z, 0.14, 0.22, 0.14, BRONZE, 8, 5);
    spout(q, V3{x, y + 0.7, z}, V3{x * 1.9, y + 0.1, z * 1.9}, 0.25, 0.012, JET);
  }
}
}  // namespace
inline void bassinRondPalais(MeshBuilder& out, const Fit& fit) { using namespace fontaine_bassins_palais_ts; fitted(out, fit, HX, HZ, drawRound); }
inline void bassinOvalePalais(MeshBuilder& out, const Fit& fit) {
  using namespace fontaine_bassins_palais_ts;
  const double hx = fit.hx > 0 ? fit.hx : 5.5, hz = fit.hz > 0 ? fit.hz : 4;
  fitted(out, fit, hx, hz, [=](MeshBuilder& q) { drawOval(q, hx, hz); });
}

// ---- fontaine-childebert.ts
namespace fontaine_childebert_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.4, HZ = 1.5;
constexpr double PIER_W = 0.9, PIER_H = 3.4, PIER_D = 0.6, Z_FRONT = 0.4, BASE_H = 0.4, PIL_W = 0.3, PIL_PROUD = 0.08, SPRING = 2.2, ARCH_R = 0.5;
constexpr double BASIN_RX = 1.2, BASIN_RZ = 1.35, SHELF_H = 0.28, LIFT = 0.6;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#c9bb98"), PALE = hex("#d6c9a8"), DARK = hex("#a2967a"), MOSS = hex("#7d8a5a"), WATER = hex("#6d93a0");
  auto y = [](double v) { return G + LIFT + v; };
  const double zf = Z_FRONT;
  const double zb = Z_FRONT + PIER_D;
  Ring plan, inner;
  const int N = 20;
  for (int i = 0; i <= N; i++) {
    const double a = (double(i) / N) * PI;
    plan.push_back({jsCos(a) * BASIN_RX, zf - jsSin(a) * BASIN_RZ});
    inner.push_back({jsCos(a) * (BASIN_RX - 0.32), zf - 0.1 - jsSin(a) * (BASIN_RZ - 0.32)});
  }
  basin(q, plan, inner, y(-LIFT - 0.1), y(BASE_H), STONE, WATER);
  block(q, -PIER_W - 0.08, PIER_W + 0.08, zf - 0.05, zb, y(BASE_H), y(BASE_H + 0.2), DARK);
  const double b0 = BASE_H + 0.2;
  block(q, -PIER_W, PIER_W, zf, zb, y(b0), y(PIER_H), STONE);
  for (double yy = b0 + 0.45; yy < PIER_H - 0.1; yy += 0.45) block(q, -PIER_W - 0.005, PIER_W + 0.005, zf - 0.012, zf, y(yy), y(yy) + 0.025, shade(STONE, 0.78));
  for (int sx : {-1, 1}) block(q, sx * (PIER_W - PIL_W / 2) - PIL_W / 2, sx * (PIER_W - PIL_W / 2) + PIL_W / 2, zf - PIL_PROUD, zf, y(b0), y(SPRING + 0.1), PALE);
  block(q, -0.5, 0.5, zf - 0.025, zf, y(b0 + 0.3), y(1.8), PALE);
  block(q, -0.44, 0.44, zf - 0.04, zf - 0.02, y(b0 + 0.36), y(1.74), shade(STONE, 0.95));
  block(q, -0.62, 0.62, zf - 0.22, zf, y(b0 + 0.02), y(b0 + SHELF_H), PALE);
  block(q, -ARCH_R, ARCH_R, zf - 0.03, zf, y(1.85), y(SPRING), shade(DARK, 0.85));
  const int M = 12;
  for (int i = 0; i < M; i++) {
    const double a0 = (double(i) / M) * PI, a1 = (double(i + 1) / M) * PI;
    const V3 p0{jsCos(a0) * ARCH_R, y(SPRING + jsSin(a0) * ARCH_R), zf - 0.05};
    const V3 p1{jsCos(a1) * ARCH_R, y(SPRING + jsSin(a1) * ARCH_R), zf - 0.05};
    beam(q, p0, p1, 0.045, PALE);
    const double r2 = ARCH_R * 0.92;
    beam(q, V3{0, y(SPRING - 0.02), zf - 0.04}, V3{jsCos(a0) * r2, y(SPRING + jsSin(a0) * r2), zf - 0.04}, 0.018, shade(DARK, 0.7));
  }
  block(q, -ARCH_R * 0.9, ARCH_R * 0.9, zf - 0.035, zf - 0.02, y(SPRING - 0.02), y(SPRING + 0.02), shade(DARK, 0.8));
  block(q, -0.16, 0.16, zf - 0.09, zf, y(SPRING + ARCH_R), y(SPRING + ARCH_R + 0.22), PALE);
  block(q, -PIER_W - 0.12, PIER_W + 0.12, zf - 0.14, zb + 0.05, y(PIER_H), y(PIER_H + 0.14), PALE);
  block(q, -0.7, -0.25, zf - 0.03, zf, y(PIER_H - 0.5), y(PIER_H), MOSS);
  block(q, 0.5, 0.8, zf - 0.03, zf, y(PIER_H - 0.9), y(PIER_H), MOSS);
  beam(q, V3{0, y(0.95), zf - 0.12}, V3{0, y(0.75), zf - 0.2}, 0.03, shade(DARK, 0.5));
}
}  // namespace
inline void fontaineChildebert(MeshBuilder& out, const Fit& fit) { using namespace fontaine_childebert_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-cirque.ts
namespace fontaine_cirque_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 4.4, HZ = 4.4;
constexpr double BASIN_R = 4.15, RIM_W = 0.75, BASIN_H = 0.65, PED_R = 0.85, PED_TOP = 1.3, BOWL_R = 2.1, BOWL_D = 1.15, BOWL_STEM = 0.75;
constexpr int MASCARONS = 12;
constexpr double DRUM_R = 0.6, GROUP_H = 1.5, UP_R = 1.3, UP_D = 0.6, UP_STEM = 0.5;
constexpr int UP_HEADS = 8;
constexpr double WATER_R = 0.93;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#c9c2ae"), BOWL = hex("#8f8c7e"), IRON = hex("#667060"), WATER = hex("#7a9aa2"), JET = hex("#dfeaec"), MASK = hex("#5a604f");
  const double yb = G + PED_TOP;
  const double lowRim = yb + BOWL_D;
  const double drumTop = lowRim - 0.08;
  const double upBase = drumTop + GROUP_H - 0.12;
  { RoundBasinO o; o.rim = RIM_W; o.depth = BASIN_H; o.lip = 0.05; o.stone = STONE; o.water = WATER; o.sides = 48; roundBasin(q, 0, 0, G, BASIN_R, o); }
  const double ph = G + 0.06;
  prism(q, 0, 0, ph, ph + 0.3, PED_R * 1.12, 8, shade(IRON, 1.05), FIXED, PED_R * 1.12, true, PI / 8);
  prism(q, 0, 0, ph + 0.3, G + PED_TOP - 0.18, PED_R, 8, IRON, FIXED, PED_R * 0.92, true, PI / 8);
  prism(q, 0, 0, G + PED_TOP - 0.18, G + PED_TOP, PED_R * 1.06, 8, shade(IRON, 1.08), FIXED, PED_R * 1.06, true, PI / 8);
  for (int i = 0; i < 4; i++) {
    const double a = (double(i) / 4) * PI * 2 + PI / 8 * 0;
    prism(q, jsSin(a) * PED_R * 0.97, jsCos(a) * PED_R * 0.97, ph + 0.4, G + PED_TOP - 0.3, 0.1, 6, shade(IRON, 0.85), FIXED, 0.08, true);
  }
  FountainBowlO fb; fb.depth = BOWL_D; fb.stem = BOWL_STEM; fb.body = BOWL; fb.water = WATER;
  const double rim = fountainBowl(q, 0, 0, yb, BOWL_R, fb);
  for (int i = 0; i < MASCARONS; i++) {
    const double a = (double(i) / MASCARONS) * PI * 2;
    prism(q, jsSin(a) * BOWL_R * 1.04, jsCos(a) * BOWL_R * 1.04, rim - 0.32, rim - 0.06, 0.1, 6, MASK, FIXED, 0.08, true);
  }
  { JetRingO j; j.rise = 0.18; j.c = JET; j.r = 0.02; jetRing(q, 0, 0, MASCARONS, BOWL_R * 1.08, rim - 0.2, BOWL_R + 1.35, G + BASIN_H - 0.12, j); }
  prism(q, 0, 0, rim - 0.4, drumTop, DRUM_R, 8, shade(IRON, 1.05), FIXED, DRUM_R * 0.92, true, PI / 8);
  FountainBowlO fu; fu.depth = UP_D; fu.stem = UP_STEM; fu.body = BOWL; fu.water = WATER;
  const double upRim = fountainBowl(q, 0, 0, upBase, UP_R, fu);
  for (int i = 0; i < UP_HEADS; i++) {
    const double a = (double(i) / UP_HEADS) * PI * 2;
    prism(q, jsSin(a) * UP_R * 1.04, jsCos(a) * UP_R * 1.04, upRim - 0.24, upRim - 0.04, 0.08, 6, MASK, FIXED, 0.06, true);
  }
  { JetRingO j; j.rise = 0.2; j.c = JET; j.r = 0.015; j.phase = PI / UP_HEADS; jetRing(q, 0, 0, UP_HEADS, UP_R * 1.06, upRim - 0.15, BOWL_R * WATER_R, rim - 0.1, j); }
  column_ts::lathe(q, 0, 0, {{0.14, upRim - 0.05}, {0.08, upRim + 0.12}, {0.1, upRim + 0.22}, {0.04, upRim + 0.42}, {0.0, upRim + 0.5}}, 8, IRON);
}
}  // namespace
inline void fontaineCirque(MeshBuilder& out, const Fit& fit) { using namespace fontaine_cirque_ts; fitted(out, fit, HX, HZ, draw); }
}  // namespace geo
