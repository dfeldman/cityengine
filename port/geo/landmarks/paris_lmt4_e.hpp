// landmarks/paris/monuments/minor/: fontaine-polypores, fontaine-puits-butte-aux-cailles, fontaine-saussure, fontaine-square-lamartine,
// fontaine-square-tolstoi, fontaine-lions-nubie. Uses paris_lmt4_kit.hpp (geo::mk_ts).
#pragma once
#include "paris_lmt4_kit.hpp"

namespace geo {

// ---- fontaine-polypores.ts
namespace fontaine_polypores_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double R = 5.6;
constexpr double BASIN_R = 5.0, COPING = 0.55, BASIN_H = 0.5, FLOOR_Y = 0.12, PLINTH_R = 1.55, PLINTH_H = 0.5, SEED = 7;
struct Stack { double x, z; int n; double r0, r1, h, lean; };
inline void dish(MeshBuilder& q, double x, double y, double z, double r, double tx, double tz, const Rgb& c) {
  MeshBuilder t;
  const double d = jsMax(0.11, r * 0.13);
  column_ts::lathe(t, 0, 0, {{0.3 * r, 0}, {0.65 * r, d * 0.35}, {r, d * 1.15}, {r, d * 1.5}, {0.93 * r, d * 1.5}, {0.6 * r, d * 0.8}, {0.01, d * 0.55}}, 14, c);
  const double sx = jsSin(tx), cx = jsCos(tx), sz = jsSin(tz), cz = jsCos(tz);
  auto rot = [&](double a, double b, double e) -> V3 {
    const double y1 = b * cx - e * sx, z1 = b * sx + e * cx;
    return {a * cz - y1 * sz, a * sz + y1 * cz, z1};
  };
  const size_t base = q.positions.size() / 3;
  for (size_t i = 0; i < t.positions.size(); i += 3) {
    const V3 p = rot(t.positions[i], t.positions[i + 1], t.positions[i + 2]);
    q.positions.push_back(p[0] + x); q.positions.push_back(p[1] + y); q.positions.push_back(p[2] + z);
    const V3 n = rot(t.normals[i], t.normals[i + 1], t.normals[i + 2]);
    q.normals.push_back(n[0]); q.normals.push_back(n[1]); q.normals.push_back(n[2]);
  }
  for (double u : t.uvs) q.uvs.push_back(u);
  for (double k : t.colors) q.colors.push_back(k);
  for (uint32_t i : t.indices) q.indices.push_back(uint32_t(base) + i);
}
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#cdb995"), COPE = hex("#c4bba9"), WATER = hex("#6d93a0"), FALL = hex("#d3e3e6");
  static const Stack STACKS[2] = {{-0.2, 0.1, 24, 1.75, 0.5, 3.1, 0.14}, {0.9, -0.55, 16, 1.25, 0.45, 2.25, 0.17}};
  basin(q, circle(BASIN_R + COPING), circle(BASIN_R), 0, G + BASIN_H, COPE, WATER);
  falls(q, circle(BASIN_R), G + FLOOR_Y, G + BASIN_H - 0.05, FALL);
  const double y0 = G + FLOOR_Y;
  column_ts::lathe(q, 0, 0, {{PLINTH_R, y0}, {PLINTH_R, y0 + PLINTH_H * 0.8}, {PLINTH_R * 0.9, y0 + PLINTH_H}}, 20, shade(STONE, 0.9));
  double s0 = SEED;
  auto rnd = [&]() { s0 = std::fmod(s0 * 16807, 2147483647); return s0 / 2147483647; };
  for (const Stack& s : STACKS) {
    for (int i = 0; i < s.n; i++) {
      const double t = double(i) / (s.n - 1);
      const double r = s.r0 + (s.r1 - s.r0) * std::pow(t, 0.85) * (0.9 + rnd() * 0.2);
      const double jx = (rnd() - 0.5) * 0.35 * r;
      const double jz = (rnd() - 0.5) * 0.35 * r;
      const double y = y0 + PLINTH_H * 0.8 + t * (s.h - 0.25);
      const double a1 = (rnd() - 0.5) * 2 * s.lean;
      const double a2 = (rnd() - 0.5) * 2 * s.lean;
      const double k = 0.9 + rnd() * 0.18;
      dish(q, s.x + jx, y, s.z + jz, r, a1, a2, shade(STONE, k));
    }
    JetRingO j; j.rise = 0.15; j.c = FALL; j.phase = s.x;
    jetRing(q, s.x, s.z, 5, s.r0 * 0.9, y0 + PLINTH_H + 0.35, s.r0 * 0.9 + 1.2, y0 + 0.05, j);
  }
}
}  // namespace
inline void fontainePolypores(MeshBuilder& out, const Fit& fit) { using namespace fontaine_polypores_ts; fitted(out, fit, R, R, draw); }

// ---- fontaine-puits-butte-aux-cailles.ts
namespace fontaine_puits_butte_aux_cailles_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.6, HZ = 1.2;
constexpr double TW = 1.5, TD = 0.62, TH = 0.5, WALL = 0.11, POST_X = -0.52, POST_Z = 0.12, POST_R = 0.045, POST_H = 1.2, ARCH_R = 0.32, PIPE_R = 0.04;
constexpr double RAIL_Y = 0.98, RAIL_R = 0.03, POST2_X = 0.62, POST2_Z = -0.42, POST2_H = 1.0, GRATE_W = 0.5;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#9c9a93"), STEEL = hex("#c3c8cb"), WATER = hex("#7fa8b8"), STREAM = hex("#bcd6df"), GRATE = hex("#3a3b3c");
  auto y = [](double v) { return G + v; };
  const Ring plan = {{-TW / 2, -TD / 2}, {TW / 2, -TD / 2}, {TW / 2, TD / 2}, {-TW / 2, TD / 2}};
  const Ring inner = {{-TW / 2 + WALL, -TD / 2 + WALL}, {TW / 2 - WALL, -TD / 2 + WALL}, {TW / 2 - WALL, TD / 2 - WALL}, {-TW / 2 + WALL, TD / 2 - WALL}};
  basin(q, plan, inner, y(0), y(TH), STONE, WATER);
  block(q, -TW / 2 - 0.03, TW / 2 + 0.03, -TD / 2 - 0.03, TD / 2 + 0.03, y(0), y(0.06), shade(STONE, 0.85));
  std::vector<V3> path;
  path.push_back({POST_X, y(0), POST_Z}); path.push_back({POST_X, y(POST_H), POST_Z});
  for (int i = 1; i <= 10; i++) {
    const double a = (double(i) / 10) * PI;
    path.push_back({POST_X + ARCH_R - jsCos(a) * ARCH_R, y(POST_H) + jsSin(a) * ARCH_R, POST_Z});
  }
  path.push_back({POST_X + 2 * ARCH_R, y(POST_H - 0.22), POST_Z});
  sweptTube(q, path, PIPE_R, 10, STEEL);
  sweptTube(q, {V3{POST_X, y(0), POST_Z}, V3{POST_X, y(0.3), POST_Z}}, POST_R + 0.025, 10, shade(STEEL, 0.9));
  const double sx = POST_X + 2 * ARCH_R;
  spout(q, V3{sx, y(POST_H - 0.22), POST_Z}, V3{sx + 0.03, y(TH - 0.07), POST_Z}, 0, 0.014, STREAM);
  const double rx0 = -TW / 2 - 0.1, rx1 = POST2_X;
  sweptTube(q, {V3{rx0, y(RAIL_Y), POST2_Z}, V3{rx1, y(RAIL_Y), POST2_Z}}, RAIL_R, 8, STEEL);
  sweptTube(q, {V3{rx0, y(0), POST2_Z}, V3{rx0, y(RAIL_Y), POST2_Z}}, RAIL_R, 8, STEEL);
  sweptTube(q, {V3{POST2_X, y(0), POST2_Z}, V3{POST2_X, y(POST2_H), POST2_Z}}, RAIL_R, 8, STEEL);
  block(q, -GRATE_W / 2, GRATE_W / 2, -TD / 2 - 0.5, -TD / 2 - 0.36, y(0), y(0.01), GRATE);
}
}  // namespace
inline void fontainePuitsButteAuxCailles(MeshBuilder& out, const Fit& fit) { using namespace fontaine_puits_butte_aux_cailles_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-saussure.ts
namespace fontaine_saussure_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 8.0, HZ = 8.0;
constexpr double WALL_Z = 5.6, WALL_T = 0.45, WALL_H = 1.15, POOL_H = 0.28, RIM = 0.45, RING_R = 0.62, RING_T = 0.17, RING_H = 0.35;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#cfc8b8"), TILE = hex("#a39c88"), WATER = hex("#9fb4a8"), COPPER = hex("#9a6038");
  const Ring RING = {{0.2, 7.9}, {6.6, 5.4}, {8.0, -0.5}, {5.2, -6.1}, {0.5, -7.9}, {-5.5, -5.1}, {-8.0, 0.1}, {-4.7, 5.9}, {-2.3, 7.1}};
  const double y0 = G;
  const Ring outer = ccw(RING);
  Ring in0;
  for (const P2& p : RING) in0.push_back({p.x * (1 - RIM / 8), p.z * (1 - RIM / 8)});
  const Ring inner = ccw(in0);
  basin(q, outer, inner, y0, y0 + POOL_H, shade(TILE, 1.05), WATER);
  block(q, -6.2, 6.2, WALL_Z - WALL_T, WALL_Z, y0, y0 + WALL_H, STONE);
  block(q, -6.4, 6.4, WALL_Z - WALL_T - 0.05, WALL_Z + 0.03, y0 + WALL_H, y0 + WALL_H + 0.06, shade(STONE, 1.06));
  for (double x : {-3.9, 3.9}) block(q, x - 0.7, x + 0.7, WALL_Z - 1.0, WALL_Z - WALL_T, y0 + POOL_H, y0 + 0.55, shade(STONE, 0.95));
  for (double x : {-4.4, 0.0, 4.4}) block(q, x - 0.5, x + 0.5, WALL_Z - WALL_T - 0.45, WALL_Z - WALL_T, y0 + POOL_H, y0 + 0.62, COPPER);
  block(q, -1.6, 1.6, WALL_Z - 1.1, WALL_Z - WALL_T, y0 + POOL_H, y0 + 0.5, shade(STONE, 0.9));
  const double cx = 0, cz = WALL_Z - WALL_T - 0.55, cy = y0 + 0.5 + RING_H + RING_R;
  std::vector<V3> path;
  for (int i = 0; i <= 28; i++) {
    const double a = (double(i) / 28) * PI * 2;
    path.push_back({cx + jsCos(a) * RING_R, cy + jsSin(a) * RING_R, cz});
  }
  sweptTube(q, path, RING_T, 10, shade(STONE, 1.04));
  block(q, cx - 0.5, cx + 0.5, cz - 0.3, cz + 0.3, y0 + 0.5, y0 + 0.5 + RING_H, shade(STONE, 0.97));
}
}  // namespace
inline void fontaineSaussure(MeshBuilder& out, const Fit& fit) { using namespace fontaine_saussure_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-square-lamartine.ts
namespace fontaine_square_lamartine_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.4, HZ = 1.8;
constexpr double HW = 1.6, HD = 1.0, H = 2.6, PLINTH_H = 0.12, PLINTH_OUT = 0.08, CAP_H = 0.1, CAP_OUT = 0.04, COURSE = 0.28;
constexpr double PLAQUE_W = 0.62, PLAQUE_H = 0.55, PLAQUE_Y = 1.45, PLAQUE_X = 0.8, STEP_W = 0.9, STEP_D = 0.5, STEP_H = 0.1, BASIN_R = 0.17, BASIN_H = 0.42;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#c8c0ab"), JOINT = hex("#a9a18b"), GREY = hex("#8e918f"), STEEL = hex("#9aa0a2"), WHITE = hex("#e6e6e0");
  auto y = [](double v) { return G + v; };
  block(q, -HW - PLINTH_OUT, HW + PLINTH_OUT, -HD - PLINTH_OUT, HD + PLINTH_OUT, y(0), y(PLINTH_H), shade(STONE, 0.9));
  block(q, -HW, HW, -HD, HD, y(PLINTH_H), y(H), STONE);
  for (double h = PLINTH_H + COURSE; h < H - 0.05; h += COURSE) {
    block(q, -HW - 0.004, HW + 0.004, -HD - 0.006, -HD, y(h), y(h + 0.012), JOINT);
    block(q, -HW - 0.006, -HW, -HD, HD, y(h), y(h + 0.012), JOINT);
  }
  block(q, -HW - CAP_OUT, HW + CAP_OUT, -HD - CAP_OUT, HD + CAP_OUT, y(H), y(H + CAP_H), shade(STONE, 1.04));
  PlaqueO p; p.x = PLAQUE_X; p.z = -HD - 0.001; p.y0 = y(PLAQUE_Y); p.w = PLAQUE_W; p.h = PLAQUE_H; p.panel = GREY; p.frame = shade(STONE, 0.8); p.letters = shade(GREY, 1.45); p.lines = {0.8, 0.5, 0.7, 0.6, 0.4};
  plaque(q, p);
  block(q, -HW - STEP_D, -HW, -STEP_W / 2, STEP_W / 2, y(0), y(STEP_H), shade(STONE, 0.95));
  block(q, -HW - STEP_D * 0.6 - BASIN_R, -HW - STEP_D * 0.6 + BASIN_R, -BASIN_R, BASIN_R, y(STEP_H), y(STEP_H + BASIN_H), WHITE);
  block(q, -HW - 0.12, -HW, -0.06, 0.06, y(1.05), y(1.2), STEEL);
  block(q, -HW - 0.2, -HW - 0.1, -0.025, 0.025, y(1.05), y(1.1), STEEL);
}
}  // namespace
inline void fontaineSquareLamartine(MeshBuilder& out, const Fit& fit) { using namespace fontaine_square_lamartine_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-square-tolstoi.ts
namespace fontaine_square_tolstoi_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double R0 = 3.5, H0 = 0.4, W0 = 0.4, R1 = 1.75, H1 = 0.95, W1 = 0.3, R2 = 0.95, H2 = 1.3, W2 = 0.25, PED = 0.6, PED_H = 0.3;
inline double HXv() { return R0; }
inline double HZv() { return R0 * (std::sqrt(3.0) / 2); }
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#d9d3c2"), WATER = hex("#6f8f93"), FALL = hex("#c4d8dc");
  auto hexa = [](double r) { return circle(r, 6); };
  basin(q, hexa(R0), hexa(R0 - W0), G, G + H0, STONE, WATER);
  basin(q, hexa(R1), hexa(R1 - W1), G, G + H1, shade(STONE, 1.02), WATER);
  basin(q, hexa(R2), hexa(R2 - W2), G, G + H2, shade(STONE, 1.04), WATER);
  falls(q, hexa(R2), G + H1, G + H2 - 0.07, FALL);
  falls(q, hexa(R1), G + H0, G + H1 - 0.07, FALL);
  block(q, -PED / 2, PED / 2, -PED / 2, PED / 2, G + H2 - 0.07, G + H2 + PED_H, shade(STONE, 0.97));
}
}  // namespace
inline void fontaineSquareTolstoi(MeshBuilder& out, const Fit& fit) { using namespace fontaine_square_tolstoi_ts; fitted(out, fit, HXv(), HZv(), draw); }

// ---- fontaine-lions-nubie.ts
namespace fontaine_lions_nubie_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double R = 13, POOL_H = 0.6, PIER_R = 5.9, PIER_W = 2.4, PIER_TOP = 3.9, CORE_R = 3.4, CORE_TOP = 3.1;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#c9a566"), PALE = hex("#d6b878"), WATER = hex("#6f98a2"), SPRAY = hex("#e3eef0");
  const double STEP[2][2] = {{9.2, 0.9}, {7.6, 0.9}};
  { RoundBasinO o; o.rim = 0.7; o.depth = G + POOL_H; o.lip = 0.12; o.stone = STONE; o.water = WATER; o.sides = 44; roundBasin(q, 0, 0, 0, R, o); }
  std::vector<std::array<double, 2>> steps;
  for (int i = 0; i < 2; i++) steps.push_back({STEP[i][0], i == 0 ? G + STEP[i][1] : STEP[i][1]});
  const double top = steppedBase(q, 0, 0, 0, steps, PALE, true);
  { JetRingO j; j.rise = 0.08; j.r = 0.05; j.c = SPRAY; jetRing(q, 0, 0, 16, STEP[1][0] - 0.2, top + 0.05, STEP[0][0] - 0.3, G + STEP[0][1] + 0.02, j); }
  { JetRingO j; j.rise = 0.1; j.r = 0.05; j.c = SPRAY; j.phase = 0.1; jetRing(q, 0, 0, 20, STEP[0][0] - 0.2, G + STEP[0][1] + 0.05, R - 1.5, G + POOL_H - 0.05, j); }
  column_ts::lathe(q, 0, 0, {{CORE_R, top}, {CORE_R, G + CORE_TOP}, {0.01, G + CORE_TOP}}, 24, shade(STONE, 0.94));
  for (int k = 0; k < 4; k++) {
    const double a = PI / 4 + (k * PI) / 2;
    const double cx = jsSin(a) * PIER_R;
    const double cz = jsCos(a) * PIER_R;
    const double h = PIER_W / 2;
    const double ca = jsCos(a);
    const double sa = jsSin(a);
    auto P = [&](double u, double v) -> std::array<double, 2> { return {cx + u * ca + v * sa, cz - u * sa + v * ca}; };
    const double sqs[4][2] = {{-h, -h}, {h, -h}, {h, h}, {-h, h}};
    std::array<std::array<double, 2>, 4> sq;
    for (int i = 0; i < 4; i++) sq[i] = P(sqs[i][0], sqs[i][1]);
    for (int i = 0; i < 4; i++) {
      const double x0 = sq[i][0], z0 = sq[i][1];
      const double x1 = sq[(i + 1) % 4][0], z1 = sq[(i + 1) % 4][1];
      const double nx = (z1 - z0);
      const double nz = -(x1 - x0);
      const double l = jsHypot({nx, nz});
      q.quad({{V3{x0, top, z0}, V3{x1, top, z1}, V3{x1, G + PIER_TOP, z1}, V3{x0, G + PIER_TOP, z0}}}, V3{nx / l, 0, nz / l}, UVQ, STONE, FIXED);
    }
    const double cos4[4][2] = {{-h - 0.15, -h - 0.15}, {h + 0.15, -h - 0.15}, {h + 0.15, h + 0.15}, {-h - 0.15, h + 0.15}};
    double xmin = INFINITY, xmax = -INFINITY, zmin = INFINITY, zmax = -INFINITY;
    for (int i = 0; i < 4; i++) {
      const auto p = P(cos4[i][0], cos4[i][1]);
      xmin = jsMin(xmin, p[0]); xmax = jsMax(xmax, p[0]); zmin = jsMin(zmin, p[1]); zmax = jsMax(zmax, p[1]);
    }
    block(q, xmin, xmax, zmin, zmax, G + PIER_TOP - 0.01, G + PIER_TOP + 0.01, PALE);
  }
  const double y0 = G + CORE_TOP;
  column_ts::lathe(q, 0, 0, {{1.2, y0}, {0.55, y0 + 0.5}, {0.45, y0 + 1.4}, {0.8, y0 + 1.7}}, 16, PALE);
  const double y1 = y0 + 1.7;
  column_ts::lathe(q, 0, 0, {{0.4, y1}, {2.3, y1 + 0.05}, {2.55, y1 + 0.45}, {2.55, y1 + 0.6}}, 28, PALE);
  column_ts::lathe(q, 0, 0, {{2.35, y1 + 0.55}, {0.01, y1 + 0.55}}, 24, WATER);
  column_ts::lathe(q, 0, 0, {{0.5, y1 + 0.55}, {0.3, y1 + 1.0}, {0.4, y1 + 1.4}, {0.22, y1 + 1.7}}, 12, STONE);
  const double y2 = y1 + 1.7;
  column_ts::lathe(q, 0, 0, {{0.3, y2}, {1.2, y2 + 0.05}, {1.4, y2 + 0.4}, {1.4, y2 + 0.5}}, 20, PALE);
  column_ts::lathe(q, 0, 0, {{1.2, y2 + 0.45}, {0.01, y2 + 0.45}}, 16, WATER);
  { JetRingO j; j.rise = 0.15; j.r = 0.04; j.c = SPRAY; jetRing(q, 0, 0, 12, 1.3, y2 + 0.5, 2.4, y1 + 0.62, j); }
  column_ts::lathe(q, 0, 0, {{0.05, y2 + 0.45}, {0.2, y2 + 1.1}, {0.14, y2 + 2.1}, {0.02, y2 + 2.6}}, 8, SPRAY);
}
}  // namespace
inline void fontaineLionsNubie(MeshBuilder& out, const Fit& fit) { using namespace fontaine_lions_nubie_ts; fitted(out, fit, R, R, draw); }
}  // namespace geo
