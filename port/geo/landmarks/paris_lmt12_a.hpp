// lmT12 a: paris/monuments/minor/ sculpture-arbre-des-voyelles, -figure-couchee-moore, -l-arc, -oiseau-lunaire, -venus-des-arts, -horizontal-calder.
// Uses paris_lmt4_kit.hpp (geo::mk_ts). `// <file>.ts:N` tags.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "paris_monuments_plaza_common.hpp"

namespace geo {

// ---- sculpture-arbre-des-voyelles.ts
namespace sculpture_arbre_des_voyelles_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 11, HZ = 3.4;
constexpr double ROOT_X = -9.3, ROOT_Y = 2.7, ROOT_R = 3.0;
constexpr int ROOTS = 16;
constexpr double TRUNK_END_X = 1.5, TRUNK_R0 = 0.55, TRUNK_R1 = 0.34;
constexpr int LIMBS = 5;
constexpr int DEPTH = 3;
constexpr double SPREAD = 3.1;
inline double sinHuge12(double x) {  // V8 Math.sin past the jsSin port's range (see paris_batch3_olympiades.hpp jsSinHuge)
  static const double P[8] = {1.570770263671875, 2.6063062250614166e-05, 6.076561476220377e-11, 5.390219520728934e-15, 8.333679235349243e-20, 6.368190097923349e-25, 1.2706515401089227e-29, 4.3358109130080075e-35};
  const double fn = std::floor(x * 6.36619772367581382433e-01 + 0.5);
  double t = x;
  for (int k = 0; k < 3; k++) t = t - fn * P[k];
  double lo = 0;
  for (int k = 7; k >= 3; k--) lo = lo - fn * P[k];
  const double y0 = t + lo;
  const double y1 = (t - y0) + lo;
  const int n = (int)std::fmod(fn, 4.0);
  switch (n & 3) {
    case 0: return fdlibm::kSin(y0, y1, 1);
    case 1: return fdlibm::kCos(y0, y1);
    case 2: return -fdlibm::kSin(y0, y1, 1);
    default: return -fdlibm::kCos(y0, y1);
  }
}
inline double sinJs12(double x) { return x >= 8.0e5 ? sinHuge12(x) : jsSin(x); }
inline double rnd(double i) {  // sculpture-arbre-des-voyelles.ts:36
  const double s = sinJs12(i * 127.1 + 311.7) * 43758.5453;
  return s - std::floor(s);
}
inline void branch(MeshBuilder& q, const V3& p, const V3& dir, double len, double r, int depth, double seed) {  // :41
  const Rgb BRONZE = hex("#4b4337");
  V3 e{p[0] + dir[0] * len, jsMax(G + r * 0.6, p[1] + dir[1] * len), jsMax(-SPREAD, jsMin(SPREAD, p[2] + dir[2] * len))};
  if (e[0] > HX - 0.3) e[0] = HX - 0.3;
  limb(q, p, e, r, r * 0.62, shade(BRONZE, 0.92 + rnd(seed) * 0.16), len * 0.08, {0, 1, 0}, 4);
  if (depth <= 0) return;
  const int kids = 2 + (rnd(seed + 1) > 0.5 ? 1 : 0);
  for (int k = 0; k < kids; k++) {
    const double a = jsAtan2(dir[2], dir[0]) + (rnd(seed * 3 + k) - 0.5) * 1.6;
    const double up = (rnd(seed * 7 + k) - 0.35) * 0.5;
    branch(q, e, {jsCos(a), up, jsSin(a)}, len * (0.55 + rnd(seed + k * 5) * 0.2), r * 0.6, depth - 1, seed * 4 + k + 1);
  }
}
inline void draw(MeshBuilder& q) {  // :54
  const Rgb BRONZE = hex("#4b4337");
  for (int i = 0; i < ROOTS; i++) {
    const double a = (double(i) / ROOTS) * PI * 2 + rnd(i) * 0.3;
    const double reach = ROOT_R * (0.7 + rnd(i + 40) * 0.5);
    const V3 end{ROOT_X - 0.5 - rnd(i + 80) * 0.9, jsMax(G + 0.05, ROOT_Y + jsSin(a) * reach), jsCos(a) * reach};
    limb(q, {ROOT_X + 0.3, ROOT_Y, 0}, end, 0.2, 0.05, shade(BRONZE, 0.85 + rnd(i) * 0.2), 0.25, {0, 0, 1}, 4);
  }
  limb(q, {ROOT_X + 0.6, ROOT_Y, 0}, {ROOT_X - 0.4, ROOT_Y, 0}, 0.75, 0.6, BRONZE, 0, {0, 1, 0}, 2);
  limb(q, {ROOT_X + 0.4, ROOT_Y - 0.2, 0}, {TRUNK_END_X, G + TRUNK_R1 + 0.15, 0.3}, TRUNK_R0, TRUNK_R1, BRONZE, -0.3, {0, 1, 0}, 8);
  for (int i = 0; i < LIMBS; i++) {
    const double t = double(i) / (LIMBS - 1);
    const double x0 = ROOT_X + 5 + (TRUNK_END_X - ROOT_X - 5) * (0.4 + t * 0.6);
    const double z0 = 0.3 * ((x0 - ROOT_X) / (TRUNK_END_X - ROOT_X));
    const double a = (t - 0.5) * 1.7 + (rnd(i + 200) - 0.5) * 0.3;
    branch(q, {x0, G + TRUNK_R1 + 0.15, z0}, {jsCos(a), 0.12, jsSin(a)}, 3.6 - std::fabs(t - 0.5) * 1.6, 0.26, DEPTH, 13 + i * 17);
  }
}
}  // namespace
inline void sculptureArbreDesVoyelles(MeshBuilder& out, const Fit& fit) { using namespace sculpture_arbre_des_voyelles_ts; fitted(out, fit, HX, HZ, draw); }

// ---- sculpture-figure-couchee-moore.ts
namespace sculpture_figure_couchee_moore_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.45, HZ = 0.65;
constexpr double PED_HX = 1.35, PED_HZ = 0.58, PED_H = 0.7, KNEE_H = 0.58, HEAD_H = 1.02;
inline void draw(MeshBuilder& q) {  // sculpture-figure-couchee-moore.ts:30
  const Rgb BRONZE = hex("#3a352c");
  const double metal = surfaceTag("metal");
  box(q, 0, G + PED_H / 2, 0, PED_HX, PED_H / 2, PED_HZ, hex("#b3ab9a"), surfaceTag("concrete"));
  const double t = G + PED_H;
  auto tube = [&](const std::vector<V3>& p, double r0, double r1) { sweptTube(q, p, [r0, r1](double s) { return r0 + (r1 - r0) * s; }, 10, BRONZE); };
  for (double s : {-1.0, 1.0}) {
    const double z = s * 0.2;
    tube({{1.08, t, z * 1.2}, {0.95, t + KNEE_H * 0.7, z}, {0.75, t + KNEE_H, z}, {0.5, t + KNEE_H * 0.75, z * 0.9}, {0.25, t + 0.2, z * 0.8}}, 0.07, 0.13);
  }
  { BlobO o; o.tag = metal; blob(q, {0.12, t + 0.16, 0}, {0.32, 0.16, 0.27}, BRONZE, o); }
  tube({{0.0, t + 0.2, 0}, {-0.35, t + 0.33, 0}}, 0.07, 0.07);
  tube({{-0.42, t + 0.12, 0}, {-0.55, t + 0.5, 0}, {-0.68, t + 0.82, 0}}, 0.2, 0.13);
  { BlobO o; o.tag = metal; o.pitchDeg = -15; blob(q, {-0.52, t + 0.42, 0}, {0.14, 0.28, 0.22}, BRONZE, o); }
  tube({{-0.66, t + 0.74, 0.16}, {-0.95, t + 0.35, 0.24}, {-1.12, t + 0.03, 0.28}}, 0.08, 0.06);
  { BlobO o; o.tag = metal; o.rings = 5; o.segs = 10; blob(q, {-1.15, t + 0.03, 0.28}, {0.1, 0.04, 0.07}, BRONZE, o); }
  tube({{-0.7, t + 0.82, 0}, {-0.74, t + HEAD_H - 0.08, 0}}, 0.08, 0.07);
  for (double s : {-1.0, 1.0}) tube({{-0.74, t + HEAD_H - 0.1, 0}, {-0.74 + s * 0.06, t + HEAD_H, 0}}, 0.06, 0.02);
}
}  // namespace
inline void sculptureFigureCoucheeMoore(MeshBuilder& out, const Fit& fit) { using namespace sculpture_figure_couchee_moore_ts; fitted(out, fit, HX, HZ, draw); }

// ---- sculpture-l-arc.ts
namespace sculpture_l_arc_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 4.6, HZ = 2.8;
constexpr double PLATE_HX = 3.9, PLATE_HZ = 1.6, PLATE_H = 0.03, SPAN = 7.0, RISE = 7.6;
constexpr int BLOBS = 15;
constexpr double R_FOOT = 1.35, R_CROWN = 1.25, R_MID = 0.95, DEPTH_JITTER = 0.35;
inline void ball(MeshBuilder& out, double x, double y, double z, double r, const Rgb& c, double tag, int rings = 16, int segs = 26) {  // sf/embarcadero-plaza.ts ball
  auto pt = [&](int i, int j) -> V3 {
    const double t = (double(i) / rings) * PI, a = (double(j) / segs) * PI * 2;
    return {x + r * jsSin(t) * jsCos(a), y + r * jsCos(t), z + r * jsSin(t) * jsSin(a)};
  };
  for (int i = 0; i < rings; i++) for (int j = 0; j < segs; j++) {
    const V3 p[4] = {pt(i, j), pt(i, j + 1), pt(i + 1, j + 1), pt(i + 1, j)};
    V3 m{0, 0, 0};
    for (const V3& q : p) m = {m[0] + q[0] / 4, m[1] + q[1] / 4, m[2] + q[2] / 4};
    out.quad({{p[0], p[3], p[2], p[1]}}, {m[0] - x, m[1] - y, m[2] - z}, UVQ, c, tag);
  }
}
inline void draw(MeshBuilder& q) {  // sculpture-l-arc.ts:28
  const Rgb ALU = hex("#b6b9bc");
  block(q, -PLATE_HX, PLATE_HX, -PLATE_HZ, PLATE_HZ, G, G + PLATE_H, hex("#8e9093"));
  const double tag = surfaceTag("metal");
  const double half = SPAN / 2 - R_FOOT * 0.6;
  for (int i = 0; i < BLOBS; i++) {
    const double t = double(i) / (BLOBS - 1);
    const double s = 2 * t - 1;
    const double x = s * half;
    const double y = G + PLATE_H + RISE * (1 - s * s) * 0.86 + R_FOOT * 0.5;
    const double edge = std::fabs(s);
    const double r = edge > 0.75 ? R_FOOT : edge < 0.25 ? R_CROWN : R_MID;
    const double jitter = jsSin(i * 2.17) * DEPTH_JITTER;
    const double wob = 1 + 0.12 * jsSin(i * 3.3);
    ball(q, x, y, jitter, r * wob, ALU, tag, 10, 16);
  }
}
}  // namespace
inline void sculptureLArc(MeshBuilder& out, const Fit& fit) { using namespace sculpture_l_arc_ts; fitted(out, fit, HX, HZ, draw); }

// ---- sculpture-oiseau-lunaire.ts
namespace sculpture_oiseau_lunaire_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.55, HZ = 1.3;
constexpr double PED_HX = 1.25, PED_HZ = 0.95, PED_H = 0.85;
constexpr double LEG_H = 0.32, LEG_SPLAY = 0.42, HORN_R = 0.72, HORN_THICK = 0.2;
inline void draw(MeshBuilder& q) {  // sculpture-oiseau-lunaire.ts:34
  const Rgb PLAQUE = hex("#2f5aa0"), WHITE = hex("#d9d6cf"), BRONZE = hex("#2d2a26");
  const V3 BODY{0.62, 0.5, 0.42};
  const double conc = surfaceTag("concrete"), metal = surfaceTag("metal");
  box(q, 0, G + PED_H / 2, 0, PED_HX, PED_H / 2, PED_HZ, WHITE, conc);
  box(q, 0, G + PED_H * 0.55, -PED_HZ - 0.005, 0.18, 0.11, 0.008, PLAQUE, metal);
  const double y0 = G + PED_H;
  for (double s : {-1.0, 1.0}) {
    sweptTube(q, {{s * LEG_SPLAY, y0, 0.05}, {s * LEG_SPLAY * 0.6, y0 + LEG_H, 0}, {s * 0.2, y0 + LEG_H + 0.25, 0}}, [](double t) { return 0.13 - t * 0.03; }, 8, BRONZE);
    BlobO o; o.tag = metal; o.rings = 6; o.segs = 10;
    blob(q, {s * LEG_SPLAY, y0 + 0.05, 0.02}, {0.2, 0.06, 0.14}, BRONZE, o);
  }
  const double by = y0 + LEG_H + BODY[1];
  { BlobO o; o.tag = metal; blob(q, {0, by, 0}, BODY, BRONZE, o); }
  sweptTube(q, {{0, by + 0.1, BODY[2] * 0.8}, {0, by + 0.35, BODY[2] + 0.35}}, [](double t) { return 0.12 * (1 - t) + 0.02; }, 8, BRONZE);
  { BlobO o; o.tag = metal; o.rings = 6; o.segs = 10; blob(q, {0, by + 0.2, -BODY[2] * 0.9}, {0.13, 0.12, 0.12}, BRONZE, o); }
  const double neckTop = by + BODY[1] + 0.12;
  const double cyc = neckTop + HORN_R;
  std::vector<V3> path;
  for (int i = 0; i <= 16; i++) {
    const double a = PI * 0.9 + (double(i) / 16) * PI * 1.2;
    path.push_back({jsCos(a) * HORN_R, cyc + jsSin(a) * HORN_R, 0});
  }
  sweptTube(q, path, [](double t) { return 0.02 + HORN_THICK * jsSin(t * PI); }, 10, shade(BRONZE, 1.05));
  sweptTube(q, {{0, by + BODY[1] * 0.7, 0}, {0, neckTop + 0.05, 0}}, 0.17, 10, BRONZE);
}
}  // namespace
inline void sculptureOiseauLunaire(MeshBuilder& out, const Fit& fit) { using namespace sculpture_oiseau_lunaire_ts; fitted(out, fit, HX, HZ, draw); }

// ---- sculpture-venus-des-arts.ts
namespace sculpture_venus_des_arts_ts {
using namespace mk_ts;
using palaces::fitted;
using plaza_common_ts::blob;
constexpr double HX = 0.8, HZ = 0.7;
constexpr double FIG_H = 2.3, SLICE_W = 0.13, SLICE_SHIFT = 0.07;
constexpr int SLICES = 3;
inline void figure(MeshBuilder& q, double dx, double dz, double sx, const Rgb& c) {  // sculpture-venus-des-arts.ts:36
  const double PED2 = 1.2;
  auto y = [&](double f) { return G + PED2 + f * FIG_H; };
  blob(q, dx, y(0.22), dz, sx, 0.22 * FIG_H, 0.16, shade(c, 0.9), 8, 6);
  blob(q, dx, y(0.48), dz, sx * 1.05, 0.08 * FIG_H, 0.15, c, 8, 5);
  blob(q, dx, y(0.62), dz, sx * 0.85, 0.08 * FIG_H, 0.12, c, 8, 5);
  blob(q, dx, y(0.74), dz - 0.02, sx * 0.95, 0.06 * FIG_H, 0.13, shade(c, 1.08), 8, 5);
  blob(q, dx * 0.6, y(0.86), dz, 0.07, 0.04 * FIG_H, 0.07, c, 6, 4);
  blob(q, dx * 0.6, y(0.93), dz - 0.01, 0.085, 0.05 * FIG_H, 0.1, shade(c, 1.1), 8, 5);
}
inline void draw(MeshBuilder& q) {  // :46
  const Rgb PATINA = hex("#4f7a66"), STONE = hex("#bdb6a6");
  const double P0 = 0.45, P1 = 0.4, P2h = 1.2;
  box(q, 0, G + P2h / 2, 0, P0, P2h / 2, P1, STONE, FIXED);
  box(q, 0, G + P2h - 0.03, 0, P0 + 0.03, 0.03, P1 + 0.03, shade(STONE, 1.06), FIXED);
  box(q, 0, G + P2h + 0.04, 0, 0.3, 0.04, 0.25, shade(PATINA, 0.8), FIXED);
  for (int i = 0; i < SLICES; i++) {
    const double t = i - double(SLICES - 1) / 2;
    figure(q, t * SLICE_W * 1.6, (i % 2 ? 1 : -1) * SLICE_SHIFT, SLICE_W, i == 1 ? PATINA : shade(PATINA, 0.88 + 0.1 * i));
  }
  auto y = [&](double f) { return G + P2h + f * FIG_H; };
  beam(q, {-0.3, y(0.76), 0}, {-0.36, y(0.5), -0.04}, 0.045, PATINA, 0.045);
  beam(q, {0.3, y(0.76), 0}, {0.12, y(0.6), -0.16}, 0.045, PATINA, 0.045);
  blob(q, 0.42, y(0.3), -0.05, 0.17, 0.26, 0.08, shade(hex("#5c4a32"), 1.0), 10, 6);
  beam(q, {0.42, y(0.42), -0.05}, {0.4, y(0.72), -0.06}, 0.025, shade(PATINA, 0.8), 0.02);
  blob(q, 0.4, y(0.74), -0.06, 0.03, 0.04, 0.03, shade(PATINA, 0.8), 6, 4);
}
}  // namespace
inline void sculptureVenusDesArts(MeshBuilder& out, const Fit& fit) { using namespace sculpture_venus_des_arts_ts; fitted(out, fit, HX, HZ, draw); }

// ---- sculpture-horizontal-calder.ts
namespace sculpture_horizontal_calder_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.2, HZ = 3.2;
constexpr double FOOT_R = 2.7, APEX = 5.0, FOOT_W = 1.5, TOP_W = 0.25, PLATE_T = 0.05, PIVOT = 5.7, ARM = 3.6, LEAF_R = 0.6, LEAF_T = 0.07, ROD = 0.04;
inline void leaf(MeshBuilder& q, const V3& p, double r, const Rgb& c, double tag) {  // sculpture-horizontal-calder.ts:38
  const Rgb BLACK = hex("#1b1b1d");
  beam(q, {p[0], p[1] + 0.45, p[2]}, p, ROD, BLACK);
  BlobO o; o.tag = tag; o.rings = 4; o.segs = 14;
  blob(q, p, {r, LEAF_T, r * 0.8}, c, o);
}
inline void draw(MeshBuilder& q) {  // :43
  const Rgb BLACK = hex("#1b1b1d"), RED = hex("#b8261d"), YELLOW = hex("#d9a71c");
  const double tag = surfaceTag("metal");
  for (int i = 0; i < 4; i++) {
    const double a = PI / 4 + (i * PI) / 2;
    const V3 foot{jsCos(a) * FOOT_R, G, jsSin(a) * FOOT_R};
    const V3 s{-jsSin(a), 0, jsCos(a)};
    taperedPlate(q, foot, {0, G + APEX, 0}, s, FOOT_W, TOP_W, PLATE_T, BLACK, tag);
  }
  beam(q, {0, G + APEX - 0.2, 0}, {0, G + PIVOT, 0}, 0.05, BLACK);
  const double y = G + PIVOT;
  beam(q, {-ARM, y + 0.15, 0.2}, {ARM * 0.8, y - 0.1, -0.2}, ROD * 1.8, BLACK);
  const V3 left{-ARM, y - 0.25, 0.2}, right{ARM * 0.8, y - 0.45, -0.2};
  beam(q, {left[0], y + 0.15, left[2]}, left, ROD, BLACK);
  beam(q, {left[0] - 1.2, left[1], left[2] - 0.9}, {left[0] + 1.0, left[1] - 0.1, left[2] + 1.1}, ROD * 1.4, BLACK);
  leaf(q, {left[0] - 1.2, left[1] - 0.45, left[2] - 0.9}, LEAF_R, BLACK, tag);
  leaf(q, {left[0] + 1.0, left[1] - 0.55, left[2] + 1.1}, LEAF_R * 0.8, RED, tag);
  beam(q, {right[0], y - 0.1, right[2]}, right, ROD, BLACK);
  beam(q, {right[0] - 0.8, right[1], right[2] + 1.3}, {right[0] + 1.3, right[1] + 0.1, right[2] - 1.0}, ROD * 1.4, BLACK);
  leaf(q, {right[0] + 1.3, right[1] - 0.35, right[2] - 1.0}, LEAF_R * 1.1, BLACK, tag);
  leaf(q, {right[0] - 0.8, right[1] - 0.45, right[2] + 1.3}, LEAF_R * 0.7, YELLOW, tag);
  leaf(q, {0.6, y - 0.55, 0.05}, LEAF_R * 0.6, BLACK, tag);
}
}  // namespace
inline void sculptureHorizontalCalder(MeshBuilder& out, const Fit& fit) { using namespace sculpture_horizontal_calder_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
