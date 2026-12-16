// landmarks/paris/protestant.ts — templeLuxembourg (rue Madame, Paris 6e). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace templeLuxembourg_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:3041 the paris-centre grid; front A (south) → B (north), outward = east onto rue Madame.
constexpr std::array<EN, 15> LX_RING = {EN{-51.3, -1441.3}, EN{-48.6, -1441.4}, EN{-48.7, -1444.8}, EN{-51.5, -1444.7}, EN{-51.7, -1450.3}, EN{-48.9, -1450.3}, EN{-49.1, -1453.3}, EN{-51.8, -1453.2}, EN{-51.9, -1454.6}, EN{-43.2, -1454.9}, EN{-35.1, -1455.0}, EN{-35.1, -1455.2}, EN{-34.8, -1448.5}, EN{-34.5, -1440.4}, EN{-51.3, -1440.0}};
constexpr EN LX_A = {-35.1, -1455.2}, LX_B = {-34.5, -1440.4};
constexpr EN LX_BACK = {-51.5, -1447.5}, LX_CEN = {-43.0, -1447.7};    // protestant.ts:3042 a point on the notched west side; the ring's middle
const Rgb LX_STONE = {0.80, 0.68, 0.50};                               // protestant.ts:3043
const Rgb LX_GLASS = {0.20, 0.23, 0.27};                               // protestant.ts:3044
const Rgb LX_DOOR = {0.20, 0.30, 0.18};                                // protestant.ts:3045
const Rgb LX_SLATE = {0.36, 0.37, 0.40};                               // protestant.ts:3046
const Rgb LX_FRAME = {0.88, 0.85, 0.76};                               // protestant.ts:3047
constexpr double LX_VF = -0.35;            // protestant.ts:3048 main front plane
constexpr double LX_VC = -0.30;            // protestant.ts:3049 base plane for the window helpers
constexpr double LX_FACADE_H = 15.4;       // protestant.ts:3050 top of the attic cresting wall
constexpr double LX_BODY_IN = 0.9;         // protestant.ts:3051 how far the body's front edge sits behind the ring's
constexpr double LX_BODY_H = 12.5;         // protestant.ts:3052 the nave block behind
constexpr double LX_GF_H = 5.3;            // protestant.ts:3053 top of the ground floor
constexpr double LX_CORN_Y = 11.3;         // protestant.ts:3054 cornice
constexpr std::array<double, 3> LX_WIN = {2.2, 5.1, 9.5};   // protestant.ts:3055 the tall windows' centres along the front
constexpr double LX_WIN_W = 2.4, LX_WIN_Y0 = 5.9, LX_WIN_H = 5.0;   // protestant.ts:3056
constexpr std::array<double, 3> LX_ATTIC = {2.2, 5.1, 9.5};         // protestant.ts:3057
constexpr double LX_ATTIC_W = 0.95, LX_ATTIC_Y0 = 12.8, LX_ATTIC_H = 2.0;   // protestant.ts:3057
constexpr double LX_DOOR_U = 5.0, LX_DOOR_W = 2.0, LX_DOOR_H = 3.8, LX_HOOD_PEAK = 6.2;   // protestant.ts:3058
constexpr std::array<double, 2> LX_GF_NARROW = {1.3, 2.6}, LX_GF_BIG = {8.7, 11.7};        // protestant.ts:3059
constexpr double LX_QUOIN_W = 0.9, LX_QUOIN_STEP = 0.62;   // protestant.ts:3060

}  // namespace templeLuxembourg_ts

// protestant.ts:3063 templeLuxembourg
inline void templeLuxembourg(MeshBuilder& out, const Fit& fit) {
  using namespace templeLuxembourg_ts;
  const EN A = LX_A, B = LX_B;
  const double L = jsHypot({B[0] - A[0], B[1] - A[1]});
  const EN fu = {(B[0] - A[0]) / L, (B[1] - A[1]) / L}, fn = {fu[1], -fu[0]};   // protestant.ts:3065-3066
  const enframe::Frame F0 = enframe::registerRing(std::vector<EN>(LX_RING.begin(), LX_RING.end()), fit);   // protestant.ts:3067
  // protestant.ts:3068 the moment fit can turn this near-square ring 180°: the front (A-B) must land on the model's -z side as the city places it, the notched back on +z
  const bool flipped = F0.xz((A[0] + B[0]) / 2, (A[1] + B[1]) / 2).z > F0.xz(LX_BACK[0], LX_BACK[1]).z;   // protestant.ts:3069
  enframe::Frame F = F0;   // protestant.ts:3070
  if (flipped) {
    const enframe::Frame base = F0;
    F.p = [base](double e, double n, double h) { return base.p(LX_CEN[0] * 2 - e, LX_CEN[1] * 2 - n, h); };
    F.xz = [base](double e, double n) { return base.xz(LX_CEN[0] * 2 - e, LX_CEN[1] * 2 - n); };
    F.n = [base](const V3& v) { const V3 q = base.n(v); return V3{-q[0], q[1], -q[2]}; };
  }
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:3071
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:3072 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  auto EN_ = [&](double s, double v) -> EN { return {A[0] + fu[0] * s + fn[0] * v, A[1] + fu[1] * s + fn[1] * v}; };   // protestant.ts:3073 (TS EN)
  auto P = [&](double s, double v, double y) -> V3 { const EN p = EN_(s, v); return {p[0], p[1], y}; };   // protestant.ts:3074
  auto rect = [&](double s0, double s1, double v0, double v1) -> std::vector<EN> { return {EN_(s0, v0), EN_(s1, v0), EN_(s1, v1), EN_(s0, v1)}; };   // protestant.ts:3075
  const V3 nf = {fn[0], fn[1], 0};   // protestant.ts:3076
  const double W = L;   // protestant.ts:3077
  const Rgb stone = LX_STONE;
  auto band = [&](double s0, double s1, double y0, double y1, double v, const Rgb& col) { poly({P(s0, v, y0), P(s1, v, y0), P(s1, v, y1), P(s0, v, y1)}, col, nf); };   // protestant.ts:3078

  // body block and the front slab   (protestant.ts:3080)
  std::vector<EN> body;   // protestant.ts:3081 the front edge pulled in behind the slab, or the body walls bury the front's detail
  for (size_t i = 0; i < LX_RING.size(); i++) {
    const EN p = LX_RING[i];
    body.push_back(i >= 10 && i <= 13 ? EN{p[0] - fn[0] * LX_BODY_IN, p[1] - fn[1] * LX_BODY_IN} : p);
  }
  pr(body, 0, LX_BODY_H, tone(stone, 0.92), LX_SLATE, 0.9, 0.12);   // protestant.ts:3081
  pr(rect(0, W, -1.2, LX_VF), 0, LX_FACADE_H, stone, tone(stone, 0.85));   // protestant.ts:3082
  pr(rect(0, W, -1.2, -0.05), LX_CORN_Y, LX_CORN_Y + 0.4, tone(stone, 1.1), tone(stone, 0.9));   // protestant.ts:3083 cornice
  for (double u = 0.35; u < W - 0.2; u += 0.55) pr(rect(u, u + 0.22, -0.55, -0.05), LX_CORN_Y - 0.5, LX_CORN_Y, tone(stone, 1.0), tone(stone, 0.85));   // protestant.ts:3084 corbels
  pr(rect(0, W, -1.2, -0.12), LX_GF_H, LX_GF_H + 0.3, tone(stone, 1.08), tone(stone, 0.9));   // protestant.ts:3085 string course
  pr(rect(0, W, -1.2, -0.12), 0, 0.7, tone(stone, 0.8), tone(stone, 0.8));   // protestant.ts:3086 plinth
  pr(rect(0, W, -1.2, -0.12), LX_FACADE_H - 0.25, LX_FACADE_H + 0.05, tone(stone, 1.1), tone(stone, 0.9));   // protestant.ts:3087 top coping

  // rusticated quoins at both ends of the ground floor   (protestant.ts:3089)
  for (const EN q : {EN{0, LX_QUOIN_W * 0.8}, EN{W - LX_QUOIN_W, W}}) {   // protestant.ts:3090
    const double u0 = q[0], u1 = q[1];
    int i = 0;
    for (double y = 0.7; y < LX_GF_H; y += LX_QUOIN_STEP, i++) {   // protestant.ts:3091
      const double k = i % 2 ? 0.0 : 0.18;   // protestant.ts:3092
      pr(rect(u0 + (u0 > 1 ? -k : 0), u1 + (u0 > 1 ? 0 : k), -0.55, -0.1), y, y + LX_QUOIN_STEP - 0.05, tone(stone, i % 2 ? 1.05 : 0.95), tone(stone, 0.9));   // protestant.ts:3093
    }
  }
  // doorway: pointed arch with a crocketed gabled hood   (protestant.ts:3096)
  const EN dc = EN_(LX_DOOR_U, LX_VC);   // protestant.ts:3097
  protestant_ts::ogive(T, dc, fu, fn, 0.7, LX_DOOR_W + 1.0, LX_DOOR_H + 0.9, tone(stone, 1.12), 0.0);   // protestant.ts:3098
  protestant_ts::ogive(T, dc, fu, fn, 0.7, LX_DOOR_W, LX_DOOR_H, LX_DOOR, 0.04);   // protestant.ts:3099
  band(LX_DOOR_U - 0.04, LX_DOOR_U + 0.04, 0.7, LX_DOOR_H - 0.6, -0.22, tone(LX_DOOR, 1.5));   // protestant.ts:3100
  {   // protestant.ts:3101
    const double hw = (LX_DOOR_W + 1.0) / 2 + 0.2;
    for (const double s : {-1.0, 1.0}) poly({P(LX_DOOR_U + s * hw, -0.2, 3.6), P(LX_DOOR_U, -0.2, LX_HOOD_PEAK), P(LX_DOOR_U, -0.2, LX_HOOD_PEAK - 0.35), P(LX_DOOR_U + s * (hw - 0.3), -0.2, 3.6)}, tone(stone, 1.2), nf);   // protestant.ts:3102
    pr(protestant_ts::rectPoly(EN_(LX_DOOR_U, -0.3), 0.14, 4), LX_HOOD_PEAK - 0.1, LX_HOOD_PEAK + 0.55, tone(stone, 1.15), tone(stone, 1.0));   // protestant.ts:3103 finial
  }

  // ground-floor rectangular windows   (protestant.ts:3106)
  auto rwin = [&](double u, double w, double y0, double y1) {   // protestant.ts:3107
    band(u - w / 2 - 0.15, u + w / 2 + 0.15, y0 - 0.15, y1 + 0.15, -0.3, LX_FRAME);
    band(u - w / 2, u + w / 2, y0, y1, -0.26, LX_GLASS);
    band(u - 0.03, u + 0.03, y0, y1, -0.22, LX_FRAME);
    const double my = (y0 + y1) / 2;
    band(u - w / 2, u + w / 2, my - 0.03, my + 0.03, -0.22, LX_FRAME);
  };
  for (const double u : LX_GF_NARROW) rwin(u, 0.8, 1.9, 4.5);   // protestant.ts:3112
  for (const double u : LX_GF_BIG) rwin(u, 2.0, 1.9, 4.5);   // protestant.ts:3113

  // three tall pointed windows with a transom and leaded lozenges   (protestant.ts:3115)
  for (const double u : LX_WIN) {   // protestant.ts:3116
    const EN c = EN_(u, LX_VC);
    protestant_ts::gothicWindow(T, c, fu, fn, LX_WIN_Y0, LX_WIN_W, LX_WIN_H, 1, stone, LX_GLASS);   // protestant.ts:3117
    band(u - LX_WIN_W / 2, u + LX_WIN_W / 2, LX_WIN_Y0 + 1.4, LX_WIN_Y0 + 1.55, -0.16, tone(stone, 1.05));   // protestant.ts:3118 transom
    for (int k = 1; k < 7; k++) band(u - LX_WIN_W / 2, u + LX_WIN_W / 2, LX_WIN_Y0 + 1.55 + k * 0.4, LX_WIN_Y0 + 1.58 + k * 0.4, -0.17, tone(LX_GLASS, 1.5));   // protestant.ts:3119
    pr(rect(u - LX_WIN_W / 2 - 0.5, u + LX_WIN_W / 2 + 0.5, -0.6, -0.1), LX_WIN_Y0 - 0.4, LX_WIN_Y0 - 0.2, tone(stone, 1.1), tone(stone, 0.9));   // protestant.ts:3120 sill
  }
  // attic windows and pinnacled cresting   (protestant.ts:3122)
  for (const double u : LX_ATTIC) {   // protestant.ts:3123
    band(u - LX_ATTIC_W / 2 - 0.15, u + LX_ATTIC_W / 2 + 0.15, LX_ATTIC_Y0 - 0.15, LX_ATTIC_Y0 + LX_ATTIC_H + 0.15, -0.3, LX_FRAME);
    band(u - LX_ATTIC_W / 2, u + LX_ATTIC_W / 2, LX_ATTIC_Y0, LX_ATTIC_Y0 + LX_ATTIC_H, -0.26, LX_GLASS);
    band(u - 0.03, u + 0.03, LX_ATTIC_Y0, LX_ATTIC_Y0 + LX_ATTIC_H, -0.22, LX_FRAME);
  }
  for (const double u : std::array<double, 4>{{0.45, 3.65, 7.3, W - 0.45}}) {   // protestant.ts:3127
    const EN c = EN_(u, -0.6);
    const std::vector<EN> r = protestant_ts::rectPoly(c, 0.22, 4);   // protestant.ts:3128
    pr(r, LX_FACADE_H, LX_FACADE_H + 0.6, tone(stone, 1.1), tone(stone, 0.95));   // protestant.ts:3129
    poly({V3{r[0][0], r[0][1], LX_FACADE_H + 0.6}, V3{r[1][0], r[1][1], LX_FACADE_H + 0.6}, V3{c[0], c[1], LX_FACADE_H + 1.4}}, tone(stone, 1.05), nf);   // protestant.ts:3130
    poly({V3{r[1][0], r[1][1], LX_FACADE_H + 0.6}, V3{r[2][0], r[2][1], LX_FACADE_H + 0.6}, V3{c[0], c[1], LX_FACADE_H + 1.4}}, tone(stone, 0.95), V3{fu[0], fu[1], 0.5});   // protestant.ts:3131
  }
  // pilaster strips between the tall windows   (protestant.ts:3134)
  for (const double u : {3.65, 7.3}) band(u - 0.2, u + 0.2, LX_GF_H + 0.3, LX_CORN_Y - 0.5, -0.31, tone(stone, 0.9));   // protestant.ts:3135
}

}  // namespace geo
