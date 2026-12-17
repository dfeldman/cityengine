// landmarks/paris/monuments/minor/: fontaine-eugene-delacroix, fontaine-marche-carmes, fontaine-miroir-eau, fontaine-pastorale,
// fontaine-place-francois-ier. Uses paris_lmt4_kit.hpp (geo::mk_ts).
#pragma once
#include "paris_lmt4_kit.hpp"

namespace geo {

// ---- fontaine-eugene-delacroix.ts
namespace fontaine_eugene_delacroix_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double R = 4.9;
constexpr double HX = 4.9, HZ = 2.6, CHAMFER = 1.0, RIM = 0.42, WALL_H = 0.55, BACK_H = 1.15, BACK_T = 0.5, STAGE_Z = 0.55, PLINTH_H = 0.5;
constexpr double SHAFT_H = 2.5, CORN_H = 0.3, SOCLE_H = 0.25;
inline void draw(MeshBuilder& q) {
  const double STEPS[3][3] = {{2.15, 1.45, 0.2}, {1.8, 1.2, 0.2}, {1.5, 1.0, 0.2}};
  const double PED_BASE[3] = {0.85, 0.6, 0.55};
  const double SHAFT[4] = {0.62, 0.42, 0.52, 0.36};
  const Rgb STONE = hex("#c4bda9"), KERB = hex("#b3ad9d"), WATER = hex("#58727a"), BRONZE = hex("#4f7a68");
  const Ring plan = {{-HX, HZ}, {HX, HZ}, {HX, -HZ + CHAMFER}, {HX - CHAMFER, -HZ}, {-HX + CHAMFER, -HZ}, {-HX, -HZ + CHAMFER}};
  const Ring inner = {{-HX + RIM, HZ - BACK_T}, {HX - RIM, HZ - BACK_T}, {HX - RIM, -HZ + CHAMFER}, {HX - CHAMFER, -HZ + RIM}, {-HX + CHAMFER, -HZ + RIM}, {-HX + RIM, -HZ + CHAMFER}};
  basin(q, plan, inner, 0, G + WALL_H, KERB, WATER);
  block(q, -HX, HX, HZ - BACK_T, HZ, G, G + BACK_H, STONE);
  block(q, -HX - 0.06, HX + 0.06, HZ - BACK_T - 0.06, HZ + 0.06, G + BACK_H, G + BACK_H + 0.12, shade(STONE, 1.06));
  for (int sx : {-1, 1}) for (int i = 0; i < 4; i++) {
    const double x = sx * (2.7 + i * 0.52);
    block(q, x - 0.2, x + 0.2, HZ - BACK_T - 0.02, HZ - BACK_T, G + 0.3, G + BACK_H - 0.3, shade(STONE, 0.93));
  }
  double y = G + WALL_H * 0.4;
  for (const auto& s : STEPS) {
    const double hw = s[0], hd = s[1], h = s[2];
    block(q, -hw, hw, STAGE_Z - hd, STAGE_Z + hd, y, y + h, shade(STONE, 1 - 0.03 * (y - G)));
    y += h;
  }
  block(q, -1.25, 1.25, STAGE_Z - 0.85, STAGE_Z + 0.7, y, y + PLINTH_H, shade(STONE, 1.03));
  y += PLINTH_H;
  const double bw = PED_BASE[0], bd = PED_BASE[1], bh = PED_BASE[2];
  const double cz = STAGE_Z + 0.1;
  block(q, -bw, bw, cz - bd, cz + bd, y, y + bh, shade(STONE, 1.04));
  block(q, -bw - 0.1, bw + 0.1, cz - bd - 0.1, cz + bd + 0.1, y, y + 0.12, shade(STONE, 0.96));
  y += bh;
  const int n = 6;
  for (int i = 0; i < n; i++) {
    const double t0 = double(i) / n, t1 = double(i + 1) / n;
    auto w = [&](double t) { return SHAFT[0] + (SHAFT[2] - SHAFT[0]) * t; };
    auto d = [&](double t) { return SHAFT[1] + (SHAFT[3] - SHAFT[1]) * t; };
    block(q, -w((t0 + t1) / 2), w((t0 + t1) / 2), cz - d((t0 + t1) / 2), cz + d((t0 + t1) / 2), y + SHAFT_H * t0, y + SHAFT_H * t1, STONE);
  }
  y += SHAFT_H;
  block(q, -0.3, 0.3, cz - SHAFT[3] - 0.03, cz - SHAFT[3] + 0.02, y - SHAFT_H * 0.85, y - SHAFT_H * 0.45, shade(STONE, 0.9));
  block(q, -SHAFT[2] - 0.14, SHAFT[2] + 0.14, cz - SHAFT[3] - 0.14, cz + SHAFT[3] + 0.14, y, y + CORN_H, shade(STONE, 1.07));
  y += CORN_H;
  block(q, -0.3, 0.3, cz - 0.25, cz + 0.25, y, y + SOCLE_H, shade(STONE, 1.02));
  block(q, -0.1, 0.9, cz - 0.55, cz - 0.4, y - CORN_H + 0.02, y - CORN_H + 0.1, BRONZE);
}
}  // namespace
inline void fontaineEugeneDelacroix(MeshBuilder& out, const Fit& fit) { using namespace fontaine_eugene_delacroix_ts; fitted(out, fit, R, HZ, draw); }

// ---- fontaine-marche-carmes.ts
namespace fontaine_marche_carmes_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.5, HZ = 1.5;
constexpr double BASIN_R = 1.32, BASIN_RIM = 0.3, BASIN_H = 0.42, PIER_W = 0.64, PIER_D = 0.46, PIER_TOP = 2.5, PLINTH_H = 0.5, SPOUT_Y = 1.0, BUST_H = 0.55, WATER_DROP = 0.08;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#cbc3b0"), PALE = hex("#d8d1bf"), DARK = hex("#9f9684"), BRONZE = hex("#5b5a4c"), WATER = hex("#6d93a0"), FALL = hex("#c4d8dc");
  auto y = [](double v) { return G + v; };
  { RoundBasinO o; o.rim = BASIN_RIM; o.depth = BASIN_H; o.lip = 0.04; o.stone = STONE; o.water = WATER; roundBasin(q, 0, 0, y(0), BASIN_R, o); }
  block(q, -PIER_W / 2 - 0.12, PIER_W / 2 + 0.12, -PIER_D / 2 - 0.12, PIER_D / 2 + 0.12, y(BASIN_H - 0.08 - WATER_DROP), y(PLINTH_H - 0.12), DARK);
  block(q, -PIER_W / 2 - 0.06, PIER_W / 2 + 0.06, -PIER_D / 2 - 0.06, PIER_D / 2 + 0.06, y(PLINTH_H - 0.12), y(PLINTH_H), STONE);
  block(q, -PIER_W / 2, PIER_W / 2, -PIER_D / 2, PIER_D / 2, y(PLINTH_H), y(PIER_TOP), PALE);
  for (int s : {-1, 1}) {
    const double z = s * PIER_D / 2;
    const double z1 = z + s * 0.05;
    block(q, -PIER_W / 2 + 0.05, PIER_W / 2 - 0.05, jsMin(z, z1), jsMax(z, z1), y(PIER_TOP - BUST_H), y(PIER_TOP - 0.04), shade(PALE, 0.94));
    block(q, -0.09, 0.09, jsMin(z, z + s * 0.12), jsMax(z, z + s * 0.12), y(SPOUT_Y - 0.09), y(SPOUT_Y + 0.09), BRONZE);
    spout(q, V3{0, y(SPOUT_Y - 0.04), z + s * 0.12}, V3{0, y(BASIN_H - 0.1), z + s * 0.55}, 0.12, 0.02, FALL);
  }
  block(q, -PIER_W / 2 - 0.04, PIER_W / 2 + 0.04, -PIER_D / 2 - 0.04, PIER_D / 2 + 0.04, y(PIER_TOP), y(PIER_TOP + 0.05), STONE);
}
}  // namespace
inline void fontaineMarcheCarmes(MeshBuilder& out, const Fit& fit) { using namespace fontaine_marche_carmes_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-miroir-eau.ts
namespace fontaine_miroir_eau_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 5.8, HZ = 5.0, RIM_H = 0.62;
inline void draw(MeshBuilder& q) {
  const Rgb MARBLE = hex("#cfcab9"), WATER = hex("#4a6a60");
  const Ring outer = monuments::ring({4.0, -2.8, 3.9, -3.8, 2.5, -3.6, 1.5, -4.4,
    0.0, -4.7, -1.6, -4.5, -2.6, -4.0, -3.6, -3.2,
    -4.9, -3.1, -4.8, -2.0, -5.4, -1.2, -5.6, -0.3,
    -5.5, 1.1, -4.9, 2.3, -4.4, 2.8, -4.3, 3.7,
    -2.8, 3.6, -1.8, 4.5, -0.4, 4.8, 1.2, 4.7,
    2.2, 4.1, 3.2, 3.1, 4.5, 3.0, 4.4, 2.0,
    5.1, 1.3, 5.5, 0.3, 5.4, -1.1, 4.8, -2.1});
  const Ring inner = monuments::ring({3.0, -2.8, 2.0, -2.7, 1.2, -3.5, 0.2, -3.9,
    -1.3, -3.8, -2.4, -3.2, -2.8, -2.3, -3.8, -2.2,
    -3.8, -1.7, -4.7, -0.8, -4.9, 0.4, -4.4, 1.7,
    -3.5, 2.0, -3.4, 2.7, -2.6, 2.6, -1.5, 3.6,
    -0.6, 3.8, 0.8, 3.7, 1.8, 3.3, 2.6, 2.2,
    3.5, 2.1, 3.4, 1.2, 4.3, 0.7, 4.4, -0.4,
    4.1, -1.5, 3.1, -2.0});
  Ring kerb;
  for (const P2& p : outer) kerb.push_back({p.x * 1.04, p.z * 1.04});
  basin(q, kerb, outer, G, G + 0.06, shade(MARBLE, 0.9), shade(MARBLE, 0.9));
  basin(q, outer, inner, G + 0.05, G + RIM_H, MARBLE, WATER);
}
}  // namespace
inline void fontaineMiroirEau(MeshBuilder& out, const Fit& fit) { using namespace fontaine_miroir_eau_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-pastorale.ts
namespace fontaine_pastorale_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.9, HZ = 1.4;
constexpr double WALL_Z = 0.9, BASE_W = 2.8, BASE_D = 0.75, BASE_H = 0.95, CAP_H = 0.1, SLAB_W = 2.4, SLAB_H = 2.0, SLAB_T = 0.3, SPOUT_Y = 0.55, SPOUT_X = 0.8, TROUGH_D = 0.5, KERB = 0.12, KERB_H = 0.16;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#cfc8b6"), PALE = hex("#ddd7c6"), DARK = hex("#a39b88"), WATER = hex("#6d93a0"), FALL = hex("#c4d8dc");
  auto y = [](double v) { return G + v; };
  const double zf = WALL_Z - BASE_D;
  const double zs = WALL_Z - SLAB_T;
  block(q, -BASE_W / 2 - 0.08, BASE_W / 2 + 0.08, zf - 0.06, WALL_Z, y(0), y(0.12), DARK);
  block(q, -BASE_W / 2, BASE_W / 2, zf, WALL_Z, y(0.12), y(BASE_H), STONE);
  block(q, -BASE_W / 2 - 0.07, BASE_W / 2 + 0.07, zf - 0.07, WALL_Z, y(BASE_H), y(BASE_H + CAP_H), PALE);
  for (int sx : {-1, 0, 1}) {
    const double x = sx * SPOUT_X;
    block(q, x - 0.12, x + 0.12, zf - 0.03, zf, y(SPOUT_Y - 0.12), y(SPOUT_Y + 0.12), shade(PALE, 0.96));
    block(q, x - 0.04, x + 0.04, zf - 0.07, zf - 0.03, y(SPOUT_Y - 0.04), y(SPOUT_Y + 0.04), DARK);
    spout(q, V3{x, y(SPOUT_Y - 0.04), zf - 0.07}, V3{x, y(KERB_H - 0.1), zf - TROUGH_D * 0.55}, 0.03, 0.012, FALL);
  }
  const double tz = zf - 0.07 - TROUGH_D;
  block(q, -BASE_W / 2 - 0.08, BASE_W / 2 + 0.08, tz, tz + KERB, y(0), y(KERB_H), STONE);
  block(q, -BASE_W / 2 - 0.08, -BASE_W / 2 - 0.08 + KERB, tz, zf - 0.06, y(0), y(KERB_H), STONE);
  block(q, BASE_W / 2 + 0.08 - KERB, BASE_W / 2 + 0.08, tz, zf - 0.06, y(0), y(KERB_H), STONE);
  block(q, -BASE_W / 2 - 0.08 + KERB, BASE_W / 2 + 0.08 - KERB, tz + KERB, zf - 0.06, y(0), y(KERB_H - 0.05), WATER);
  const double sy0 = BASE_H + CAP_H;
  block(q, -SLAB_W / 2, SLAB_W / 2, zs, WALL_Z + 0.05, y(sy0), y(sy0 + SLAB_H), shade(STONE, 1.02));
  block(q, -SLAB_W / 2 - 0.05, SLAB_W / 2 + 0.05, zs - 0.03, zs, y(sy0), y(sy0 + 0.08), PALE);
  block(q, -SLAB_W / 2 - 0.05, SLAB_W / 2 + 0.05, zs - 0.03, zs, y(sy0 + SLAB_H - 0.08), y(sy0 + SLAB_H), PALE);
  block(q, -SLAB_W / 2 - 0.05, -SLAB_W / 2 + 0.03, zs - 0.03, zs, y(sy0), y(sy0 + SLAB_H), PALE);
  block(q, SLAB_W / 2 - 0.03, SLAB_W / 2 + 0.05, zs - 0.03, zs, y(sy0), y(sy0 + SLAB_H), PALE);
}
}  // namespace
inline void fontainePastorale(MeshBuilder& out, const Fit& fit) { using namespace fontaine_pastorale_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-place-francois-ier.ts
namespace fontaine_place_francois_ier_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.0, HZ = 3.0;
constexpr double BASIN_R = 2.8, RIM_W = 0.42, RIM_H = 0.5, FOOT_R = 1.0, FOOT_H = 0.28, GRIFFIN_R = 0.62, PAD_W = 0.44, PAD_H = 0.26, DRUM_R = 0.5, DRUM_H = 1.0;
constexpr double VAS_R = 0.98, VAS_H = 0.36, GAL_H = 0.2, SHAFT_R = 0.16, FUT_H = 1.25;
constexpr int NSPOUT = 8, NGAL = 28;
constexpr double W0 = G + RIM_H - 0.1;
constexpr double Y_FOOT = W0 - 0.04;
constexpr double Y_PAD = Y_FOOT + FOOT_H;
constexpr double Y_DRUM = Y_PAD + 0.1;
constexpr double Y_VAS = Y_DRUM + DRUM_H;
constexpr double Y_RIM = Y_VAS + VAS_H;
inline void draw(MeshBuilder& q) {
  const Rgb STONE = hex("#d9d5c8"), MARBLE = hex("#e4e1d8"), WATER = hex("#86a8ae"), JET = hex("#dfeaec");
  const double FUT_AT1 = Y_RIM - 0.12;
  { RoundBasinO o; o.rim = RIM_W; o.depth = RIM_H; o.lip = 0.05; o.stone = STONE; o.water = WATER; o.sides = 48; roundBasin(q, 0, 0, G, BASIN_R, o); }
  prism(q, 0, 0, Y_FOOT, Y_PAD, FOOT_R, 16, shade(STONE, 0.95), FIXED, FOOT_R * 0.95, true);
  for (int i = 0; i < 4; i++) {
    const double a = (i * PI) / 2;
    const double x = jsSin(a) * GRIFFIN_R, z = jsCos(a) * GRIFFIN_R;
    const double k = GRIFFIN_R * 1.05;
    block(q, x / GRIFFIN_R * k - PAD_W / 2, x / GRIFFIN_R * k + PAD_W / 2, z / GRIFFIN_R * k - PAD_W / 2, z / GRIFFIN_R * k + PAD_W / 2, Y_PAD - 0.02, Y_PAD + PAD_H, shade(STONE, 0.9));
  }
  column_ts::lathe(q, 0, 0, {{DRUM_R, Y_PAD}, {DRUM_R * 0.92, Y_PAD + 0.15}, {DRUM_R * 1.0, Y_PAD + DRUM_H * 0.45}, {DRUM_R * 0.8, Y_PAD + DRUM_H * 0.9}, {DRUM_R * 0.9, Y_VAS}}, 20, shade(STONE, 1.02));
  column_ts::lathe(q, 0, 0, {{DRUM_R * 0.9, Y_VAS}, {VAS_R * 0.75, Y_VAS + 0.05}, {VAS_R * 0.98, Y_VAS + VAS_H * 0.35}, {VAS_R, Y_VAS + VAS_H * 0.8}, {VAS_R * 1.03, Y_RIM}}, 32, MARBLE);
  prism(q, 0, 0, Y_RIM - 0.08, Y_RIM - 0.07, VAS_R * 0.97, 32, WATER, FIXED, VAS_R * 0.97, true);
  prism(q, 0, 0, Y_RIM, Y_RIM + 0.03, VAS_R * 1.03, 32, shade(MARBLE, 1.04), FIXED, VAS_R * 1.03, true);
  for (int i = 0; i < NGAL; i++) {
    const double a = ((i + 0.5) / NGAL) * PI * 2;
    prism(q, jsSin(a) * VAS_R * 0.99, jsCos(a) * VAS_R * 0.99, Y_RIM, Y_RIM + GAL_H, 0.04, 4, MARBLE, FIXED, 0.03, true, a);
  }
  prism(q, 0, 0, Y_RIM + GAL_H - 0.03, Y_RIM + GAL_H, VAS_R * 1.0, 32, shade(MARBLE, 1.03), FIXED, VAS_R * 1.0, true);
  for (int i = 0; i < NSPOUT; i++) {
    const double a = (double(i) / NSPOUT) * PI * 2 + PI / NSPOUT;
    prism(q, jsSin(a) * (VAS_R + 0.02), jsCos(a) * (VAS_R + 0.02), Y_VAS + VAS_H * 0.45, Y_VAS + VAS_H * 0.75, 0.05, 4, shade(STONE, 0.85), FIXED, 0.05, true, a);
  }
  { JetRingO j; j.rise = 0.1; j.r = 0.012; j.c = JET; j.phase = PI / NSPOUT; jetRing(q, 0, 0, NSPOUT, VAS_R + 0.05, Y_VAS + VAS_H * 0.5, VAS_R + 0.95, W0, j); }
  prism(q, 0, 0, Y_VAS + VAS_H * 0.5, FUT_AT1 + 0.2, SHAFT_R, 12, shade(MARBLE, 0.98), FIXED, SHAFT_R, true);
}
}  // namespace
inline void fontainePlaceFrancoisIer(MeshBuilder& out, const Fit& fit) { using namespace fontaine_place_francois_ier_ts; fitted(out, fit, HX, HZ, draw); }
}  // namespace geo
