// landmarks/paris/audit/bernardins.ts — collegeDesBernardins. `// bernardins.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_catholic_common.hpp"

namespace geo {
namespace bernardins_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
constexpr double B_AXIS = 57.3;   // bernardins.ts:14
constexpr double B_U0 = -43.8, B_U1 = 28.3;
constexpr double B_V0 = -7.4, B_V1 = 9.8;
constexpr double B_EAVE = 12, B_RIDGE = 21.5;
constexpr int B_BAYS = 17;
constexpr double B_BUT_W = 1.0, B_BUT_D = 1.3, B_BUT_H = 7.5, B_BUT_D2 = 0.8, B_BUT_H2 = 10;
constexpr double B_WIN_Y = 1.4, B_WIN_W = 1.9, B_WIN_H = 5.0;
constexpr double B_UP_Y = 8.0, B_UP_W = 0.9, B_UP_H = 1.9;
constexpr int B_DORMER_EVERY = 2;
constexpr double B_DORMER_W = 1.5, B_DORMER_H = 1.7;
constexpr double B_ROSE_Y = 16.6, B_ROSE_R = 1.7;
constexpr double B_N_U1 = 45, B_N_V0 = -9.7, B_N_V1 = 11, B_N_EAVE = 12.5, B_N_RIDGE = 19;
constexpr double B_T_U0 = -13.7, B_T_U1 = -0.5, B_T_V1 = 14.4, B_T_EAVE = 15, B_T_TOP = 17.5;
const std::vector<EN> B_OSM = {{-31.6,-31.8},{-18.3,-40.3},{-19.2,-41.9},{-18,-42.6},{-17,-41.2},{-15.5,-42},{-14.8,-41},{-16.6,-39.6},{1.7,-11},{2.5,-9.8},{3.1,-8.8},{21.5,19.8},{23.5,18.5},{23.7,19},{24.8,18.3},{25.9,20.2},{24.8,20.8},{25.8,22.6},{31.6,34},{24.7,37.6},{18.4,40.6},{14.3,42.6},{7.2,29.4},{-8.6,5},{-12.4,7.4},{-19.5,-3.7},{-15.7,-6.3},{-21.6,-15.3},{-27.6,-24.7},{-30.5,-29.2},{-30.2,-29.5}};
}  // namespace bernardins_ts

// bernardins.ts:34
inline void collegeDesBernardins(MeshBuilder& out, const Fit& fit) {
  using namespace bernardins_ts;
  const enframe::Frame F = enframe::registerRing(B_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // bernardins.ts:35
  const Rgb stone = hex("#d6cbb1"), trim = hex("#e2d8c0"), roofC = hex("#8b5d4b"), glass = hex("#343c48"), door = hex("#4f3a2c"), butC = hex("#cfc3a6");   // bernardins.ts:36
  const ChurchKit k(B_AXIS, T, roofC, stone, trim, 14, 0.45, 0.25);   // bernardins.ts:37
  using catholic_ts::Pt2;
  auto P = [&](double u, double v, double h) { return k.P(u, v, h); };
  const double c = (B_V0 + B_V1) / 2, half = (B_V1 - B_V0) / 2;   // bernardins.ts:39
  // nave body, cornice, tiled roof, gables   // bernardins.ts:41
  k.solid(B_U0, B_U1, B_V0, B_V1, 0, B_EAVE, stone, std::nullopt, 3);
  k.cornice(B_U0, B_U1, B_V0, B_V1, B_EAVE, 0.45, 0.25);
  k.ridge('u', B_U0, B_U1, c, half + 0.2, B_EAVE, B_RIDGE, 0.5);
  k.gable('v', B_U0, c, half, B_EAVE, B_RIDGE, -1);
  k.gable('v', B_U1, c, half, B_EAVE, B_RIDGE, 1);
  // bays   // bernardins.ts:49
  const double bay = (B_U1 - B_U0) / B_BAYS;
  for (const std::array<double, 2>& vws : {std::array<double, 2>{B_V0, -1}, std::array<double, 2>{B_V1, 1}}) {
    const double vw = vws[0]; const int s = (int)vws[1];
    for (int i = 0; i <= B_BAYS; i++) {   // bernardins.ts:51
      const double u = B_U0 + i * bay;
      if (s > 0 && u > B_T_U0 - 0.5 && u < B_T_U1 + 0.5) continue;
      const double ua = std::max(B_U0 - 0.3, u - B_BUT_W / 2), ub = std::min(B_U1, u + B_BUT_W / 2);
      const double v0 = s > 0 ? vw : vw - B_BUT_D, v1 = s > 0 ? vw + B_BUT_D : vw;
      k.solid(ua, ub, v0, v1, 0, B_BUT_H, butC, butC, 2);
      const double w0 = s > 0 ? vw : vw - B_BUT_D2, w1 = s > 0 ? vw + B_BUT_D2 : vw;
      k.solid(ua, ub, w0, w1, B_BUT_H, B_BUT_H2, butC, std::nullopt, 2);
      const double vo = vw + s * B_BUT_D, vi = vw + s * B_BUT_D2;   // bernardins.ts:60
      { const EN e = k.en(0, s); T.poly({P(ua, vo, B_BUT_H), P(ub, vo, B_BUT_H), P(ub, vi, B_BUT_H + 0.9), P(ua, vi, B_BUT_H + 0.9)}, butC, {e[0], e[1], 0.6}); }
      { const EN e = k.en(0, s); T.poly({P(ua, vi, B_BUT_H2), P(ub, vi, B_BUT_H2), P(ub, vw, B_BUT_H2 + 0.8), P(ua, vw, B_BUT_H2 + 0.8)}, butC, {e[0], e[1], 0.6}); }
    }
    for (int i = 0; i < B_BAYS; i++) {   // bernardins.ts:65
      const double u = B_U0 + (i + 0.5) * bay;
      if (s > 0 && u > B_T_U0 && u < B_T_U1) continue;
      k.decal(u, vw, 0, s, 0.05, k.pointed(0, B_WIN_Y - 0.2, B_WIN_W + 0.5, B_WIN_H + 0.35), trim);
      k.decal(u, vw, 0, s, 0.1, k.pointed(0, B_WIN_Y, B_WIN_W, B_WIN_H), glass);
      for (const double dt : {-0.85, 0.85}) {
        const double t = dt, y0 = B_UP_Y, w = B_UP_W, h = B_UP_H;
        k.decal(u, vw, 0, s, 0.06, {{t - w / 2 - 0.15, y0 - 0.15}, {t + w / 2 + 0.15, y0 - 0.15}, {t + w / 2 + 0.15, y0 + h + 0.15}, {t - w / 2 - 0.15, y0 + h + 0.15}}, trim);
        k.decal(u, vw, 0, s, 0.1, {{t - w / 2, y0}, {t + w / 2, y0}, {t + w / 2, y0 + h}, {t - w / 2, y0 + h}}, glass);
      }
    }
    // dormers   // bernardins.ts:76
    for (int i = 1; i < B_BAYS; i += B_DORMER_EVERY) {
      const double u = B_U0 + (i + 0.5) * bay, d = half - 1.6, yf = B_RIDGE - ((B_RIDGE - B_EAVE) * d) / half;
      const double vf = c + s * d, vb = c + s * (d - 2.2);
      const double va = std::min(vf, vb), vz = std::max(vf, vb);
      k.solid(u - B_DORMER_W / 2, u + B_DORMER_W / 2, va, vz, yf - 0.4, yf + B_DORMER_H, stone, std::nullopt, 2);
      k.ridge('v', va, vz, u, B_DORMER_W / 2 + 0.1, yf + B_DORMER_H, yf + B_DORMER_H + 0.9, 0.15);
      k.gable('u', vf, u, B_DORMER_W / 2, yf + B_DORMER_H, yf + B_DORMER_H + 0.9, s);
      k.decal(u, vf, 0, s, 0.06, {{-0.4, yf}, {0.4, yf}, {0.4, yf + 1.2}, {-0.4, yf + 1.2}}, glass);
    }
  }
  // south gable   // bernardins.ts:90
  for (const double v : {B_V0, B_V1 - B_BUT_W}) k.solid(B_U0 - B_BUT_D, B_U0, v, v + B_BUT_W, 0, B_BUT_H2, butC, butC, 2);
  k.decal(B_U0, c, -1, 0, 0.06, k.disc(0, B_ROSE_Y, B_ROSE_R + 0.3), trim);
  k.decal(B_U0, c, -1, 0, 0.1, k.disc(0, B_ROSE_Y, B_ROSE_R), glass);
  for (const double t : {-3.2, 3.2}) {
    k.decal(B_U0, c, -1, 0, 0.06, k.pointed(t, 4.5, 2.2, 6.4), trim);
    k.decal(B_U0, c, -1, 0, 0.1, k.pointed(t, 4.7, 1.8, 6.0), glass);
  }
  k.decal(B_U0, c, -1, 0, 0.1, k.pointed(0, 0, 1.8, 3.4), door);
  // north block   // bernardins.ts:101
  const double nc = (B_N_V0 + B_N_V1) / 2, nh = (B_N_V1 - B_N_V0) / 2;
  k.solid(B_U1, B_N_U1, B_N_V0, B_N_V1, 0, B_N_EAVE, stone, std::nullopt, 3);
  k.cornice(B_U1, B_N_U1, B_N_V0, B_N_V1, B_N_EAVE, 0.45, 0.25);
  k.ridge('u', B_U1, B_N_U1, nc, nh + 0.2, B_N_EAVE, B_N_RIDGE, 0.4);
  k.gable('v', B_N_U1, nc, nh, B_N_EAVE, B_N_RIDGE, 1);
  for (const std::array<double, 2>& vws : {std::array<double, 2>{B_N_V0, -1}, std::array<double, 2>{B_N_V1, 1}}) {   // bernardins.ts:107
    const double vw = vws[0]; const int s = (int)vws[1];
    for (double u = B_U1 + 2.2; u < B_N_U1 - 1; u += 3.3) {
      k.decal(u, vw, 0, s, 0.1, k.pointed(0, 1.6, 1.4, 3.6), glass);
      k.decal(u, vw, 0, s, 0.1, {{-0.45, 7.6}, {0.45, 7.6}, {0.45, 9.5}, {-0.45, 9.5}}, glass);
    }
  }
  for (double t = -7.5; t <= 7.5; t += 3.75) {   // bernardins.ts:113
    k.decal(B_N_U1, nc, 1, 0, 0.1, {{t - 0.5, 2}, {t + 0.5, 2}, {t + 0.5, 5}, {t - 0.5, 5}}, glass);
    k.decal(B_N_U1, nc, 1, 0, 0.1, {{t - 0.45, 7.6}, {t + 0.45, 7.6}, {t + 0.45, 9.5}, {t - 0.45, 9.5}}, glass);
  }
  // stair tower   // bernardins.ts:119
  k.solid(B_T_U0, B_T_U1, B_V1 - 0.2, B_T_V1, 0, B_T_EAVE, stone, std::nullopt, 3);
  k.cornice(B_T_U0, B_T_U1, B_V1 - 0.2, B_T_V1, B_T_EAVE, 0.4, 0.2);
  {
    const double a = B_T_U0 - 0.3, b = B_T_U1 + 0.3, v0 = B_V1 - 0.2, v1 = B_T_V1 + 0.3;
    const V3 A2 = P((a + b) / 2 + 2.5, (v0 + v1) / 2 - 0.5, B_T_TOP);
    const V3 A1 = P((a + b) / 2 - 2.5, (v0 + v1) / 2 - 0.5, B_T_TOP);
    const V3 A = P((a + b) / 2, (v0 + v1) / 2 - 0.5, B_T_TOP); (void)A;
    { const EN e = k.en(0, 1); T.poly({P(a, v1, B_T_EAVE), P(b, v1, B_T_EAVE), A2, A1}, roofC, {e[0], e[1], 0.8}); }
    { const EN e = k.en(1, 0); T.poly({P(b, v1, B_T_EAVE), P(b, v0, B_T_EAVE), A2}, roofC, {e[0], e[1], 0.8}); }
    { const EN e = k.en(-1, 0); T.poly({P(a, v0, B_T_EAVE), P(a, v1, B_T_EAVE), A1}, roofC, {e[0], e[1], 0.8}); }
  }
  for (double u = B_T_U0 + 2.2; u < B_T_U1 - 1; u += 3.0) {   // bernardins.ts:131
    k.decal(u, B_T_V1, 0, 1, 0.1, k.pointed(0, 0, 1.6, 3.2), u < B_T_U0 + 3 ? door : glass);
    k.decal(u, B_T_V1, 0, 1, 0.1, {{-0.45, 8}, {0.45, 8}, {0.45, 10}, {-0.45, 10}}, glass);
  }
}
}  // namespace geo
