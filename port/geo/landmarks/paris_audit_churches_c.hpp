// landmarks/paris/audit/churches-c.ts — saintNicolasDuChardonnet, saintMedard, saintPierreDuGrosCaillou. `// churches-c.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_catholic_common.hpp"

namespace geo {
namespace churches_c_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;

// churches-c.ts:21 a four-sided pyramid roof over u0..u1 x v0..v1, eave at h0, apex (uc, vc) at h1
inline void pyramid(enframe::Tools& T, const ChurchKit& k, double u0, double u1, double v0, double v1, double h0, double h1, const Rgb& col, double over = 0.3) {
  const double uc = (u0 + u1) / 2, vc = (v0 + v1) / 2, a = u0 - over, b = u1 + over, c = v0 - over, d = v1 + over;
  const V3 A = k.P(uc, vc, h1);
  struct S { V3 p, q; double nu, nv; };
  const std::array<S, 4> sides = {{{k.P(a, c, h0), k.P(b, c, h0), 0, -1}, {k.P(b, c, h0), k.P(b, d, h0), 1, 0}, {k.P(b, d, h0), k.P(a, d, h0), 0, 1}, {k.P(a, d, h0), k.P(a, c, h0), -1, 0}}};
  for (const S& s : sides) { const EN e = k.en(s.nu, s.nv); T.poly({s.p, s.q, A}, col, {e[0], e[1], 0.7}); }
}

// churches-c.ts:37 SAINT-NICOLAS-DU-CHARDONNET
constexpr double N_AXIS = -104;
constexpr double N_UF = 26;
constexpr double N_NV0 = -2, N_NV1 = 10;
constexpr double N_AV0 = -8, N_AV1 = 16;
constexpr double N_EAVE = 19.5, N_RIDGE = 25.5, N_AEAVE = 9.5, N_ACLR = 13;
constexpr double N_CHOIR_U = -18, N_CHOIR_EAVE = 17, N_CHOIR_RIDGE = 22;
constexpr double N_TR_U0 = -6, N_TR_U1 = 6, N_TR_V0 = -10, N_TR_V1 = 15;
constexpr double N_APSE_U = -31, N_APSE_H = 10.5;
constexpr double N_TW_U0 = 14, N_TW_U1 = 21.5, N_TW_V0 = -15.5, N_TW_V1 = -8, N_TW_H = 25, N_TW_TOP = 30.5;
const char* const N_STONE = "#c6b79a"; const char* const N_TRIM = "#d9ccb0"; const char* const N_ROOF = "#5b5e66"; const char* const N_GLASS = "#323b48"; const char* const N_DOOR = "#5d3a2a"; const char* const N_DARK = "#25262b";
const std::vector<EN> N_OSM = {{2.1,-31.1},{-3.9,-30.8},{-7.8,-31.7},{-18.7,-26.1},{-20.2,-19},{-23.5,-15.7},{-20.9,-11.3},{-4.5,20.7},{-2.8,23.4},{0.6,26.9},{4.4,28.9},{9.1,29.7},{12.6,30},{14.9,30.8},{17.6,31.8},{19.1,30.3},{19.3,26.7},{18.9,25.2},{19.5,23.9},{21,23.6},{23.4,19.7},{24.2,16.3},{23.6,12.9},{22,8.5}};

// churches-c.ts:109 SAINT-MEDARD
constexpr double M_AXIS = 185;
constexpr double M_UF = 31;
constexpr double M_NV0 = -3.5, M_NV1 = 9.5;
constexpr double M_AV0 = -10, M_AV1 = 16;
constexpr double M_EAVE = 14.5, M_RIDGE = 21, M_AEAVE = 8.6, M_ACLR = 11.4;
constexpr double M_CH_U = -10, M_CH_END = -33;
constexpr double M_CH_V0 = -1.5, M_CH_V1 = 8.5, M_CH_EAVE = 12, M_CH_RIDGE = 16.5;
constexpr double M_TW_U0 = 23, M_TW_U1 = 30, M_TW_V0 = -0.5, M_TW_V1 = 6.5, M_TW_H = 20, M_SPIRE = 29;
const char* const M_STONE = "#b9ab90"; const char* const M_TRIM = "#cbbfa5"; const char* const M_ROOF = "#5c5f66"; const char* const M_GLASS = "#2f3844"; const char* const M_DARK = "#24252a"; const char* const M_SPIRE_C = "#9a9078";
const std::vector<EN> M_OSM = {{-37.6,-6.1},{-32.3,-3.6},{-31.1,-1.8},{-30.2,-0.2},{-31.2,1.4},{-24.8,3.4},{-23.7,0.7},{-14.1,4.7},{-15.1,7.2},{-10.5,9.1},{2.2,14.5},{4.7,15.5},{10.8,13.2},{10.8,14.9},{20.1,19.6},{28.1,23.9},{32.4,15.2},{37.6,4.6},{29.7,0.5},{17.2,-5.4},{15.5,-9.6},{11.8,-11},{13.6,-15.3},{14.6,-17.6},{7.2,-20.7},{4.4,-14.3},{-4.2,-18},{-5,-16.3},{-15.3,-20.5},{-16.9,-16.8},{-20.8,-18.6},{-25.5,-20.7},{-30.1,-22.8},{-31.6,-23.4},{-31,-22.4},{-32.5,-18.6},{-35,-12.5},{-36.4,-9.2}};

// churches-c.ts:166 SAINT-PIERRE-DU-GROS-CAILLOU
constexpr double P_AXIS = -76;
constexpr double P_UF = 54;
constexpr double P_U0 = 9;
constexpr double P_NV0 = -8.5, P_NV1 = 14.5;
constexpr double P_EAVE = 12.8, P_RIDGE = 19.5;
constexpr double P_POR_U1 = 61.5, P_POR_V0 = -6.5, P_POR_V1 = 12.5, P_COL_H = 9.4, P_ENT = 1.3, P_PED = 3.0, P_COL_R = 0.55;
constexpr double P_CHEVET_V0 = -12, P_CHEVET_V1 = 15, P_CHEVET_H = 10.5;
constexpr double P_TW_U0 = 46.5, P_TW_U1 = 52.5, P_TW_V0 = 0, P_TW_V1 = 6, P_TW_H = 23.5, P_TW_TOP = 28;
const char* const P_STONE = "#cdbd98"; const char* const P_TRIM = "#d8caa6"; const char* const P_ROOF = "#575b63"; const char* const P_GLASS = "#323a46"; const char* const P_DARK = "#27282d"; const char* const P_CLOCK = "#e4dcc0";
const std::vector<EN> P_OSM = {{-26.3,55.2},{-34.5,52.4},{-29.2,36.7},{-16.8,0.2},{-14,-7.8},{-7.9,-16.1},{2.5,-36.1},{9.7,-57.3},{13.8,-56},{15.1,-59.5},{26.4,-55.9},{29.7,-51.1},{34.5,-49},{30.5,-36.6},{23.9,-16.4},{18.7,3.4},{7.7,-0.3},{0.5,21.7},{-5,37.7},{-6.8,50.7},{-12.4,59.5}};
const std::vector<EN> P_TAIL = {{-16.8, 0.2}, {7.7, -0.3}, {0.5, 21.7}, {-5, 37.7}, {-2.6, 38.6}, {-6.8, 50.7}, {-9.1, 49.9}, {-12.4, 59.5}, {-26.3, 55.2}, {-34.5, 52.4}, {-29.2, 36.7}};
}  // namespace churches_c_ts

// churches-c.ts:43
inline void saintNicolasDuChardonnet(MeshBuilder& out, const Fit& fit) {
  using namespace churches_c_ts;
  const enframe::Frame F = enframe::registerRing(N_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // churches-c.ts:44
  const Rgb stone = hex(N_STONE), trim = hex(N_TRIM), roofC = hex(N_ROOF), glass = hex(N_GLASS), door = hex(N_DOOR), dark = hex(N_DARK);   // churches-c.ts:45
  const ChurchKit k(N_AXIS, T, roofC, stone, trim, 14, 0.6, 0.3);   // churches-c.ts:46
  auto win = [&](double u, double v, double nu, double nv, double t, double y0, double w, double h) {   // churches-c.ts:48
    k.decal(u, v, nu, nv, 0.04, k.round(t, y0 - 0.2, w + 0.6, h + 0.4), trim);
    k.decal(u, v, nu, nv, 0.09, k.round(t, y0, w, h), glass);
  };
  const double nc = (N_NV0 + N_NV1) / 2, nh = (N_NV1 - N_NV0) / 2;   // churches-c.ts:52
  // aisles (lean-to slate to the nave wall) with arched windows   // churches-c.ts:53
  for (const std::array<double, 3>& vs : {std::array<double, 3>{N_AV0, N_NV0, -1}, std::array<double, 3>{N_NV1, N_AV1, 1}}) {
    const double va = vs[0], vb = vs[1], s = vs[2];
    k.solid(N_CHOIR_U, N_UF, va, vb, 0, N_AEAVE, stone, std::nullopt, 3);   // churches-c.ts:55
    const double vo = s > 0 ? vb : va, vi = s > 0 ? va : vb;   // churches-c.ts:56
    { const EN e = k.en(0, s); T.poly({k.P(N_CHOIR_U - 0.3, vo + s * 0.4, N_AEAVE - 0.2), k.P(N_UF + 0.3, vo + s * 0.4, N_AEAVE - 0.2), k.P(N_UF + 0.3, vi, N_ACLR), k.P(N_CHOIR_U - 0.3, vi, N_ACLR)}, roofC, {e[0], e[1], 0.8}); }   // churches-c.ts:57
    k.cornice(N_CHOIR_U, N_UF, s > 0 ? vb - 0.1 : va, s > 0 ? vb : va + 0.1, N_AEAVE, 0.5, 0.2);   // churches-c.ts:58
    for (double u = N_CHOIR_U + 4; u < N_UF - 3; u += 5.6) if (std::fabs(u) > 8.5 || true) win(u, vo, 0, s, 0, 2.4, 1.6, 4.4);   // churches-c.ts:59
  }
  // nave + choir (lower ridge) + transept, all slate gables   // churches-c.ts:61
  k.solid(N_TR_U1, N_UF, N_NV0, N_NV1, N_ACLR - 0.5, N_EAVE, stone, std::nullopt, 3);   // churches-c.ts:62
  k.solid(N_CHOIR_U, N_TR_U0, N_NV0, N_NV1, N_ACLR - 0.5, N_CHOIR_EAVE, stone, std::nullopt, 3);   // churches-c.ts:63
  k.cornice(N_TR_U1, N_UF, N_NV0, N_NV1, N_EAVE, 0.55, 0.3); k.cornice(N_CHOIR_U, N_TR_U0, N_NV0, N_NV1, N_CHOIR_EAVE, 0.5, 0.3);   // churches-c.ts:64
  k.ridge('u', N_TR_U1, N_UF, nc, nh + 0.3, N_EAVE, N_RIDGE); k.ridge('u', N_CHOIR_U, N_TR_U0, nc, nh + 0.3, N_CHOIR_EAVE, N_CHOIR_RIDGE);   // churches-c.ts:65
  for (double u = N_TR_U1 + 3; u < N_UF - 3; u += 5.6) for (const std::array<double, 2>& vs : {std::array<double, 2>{N_NV0, -1}, std::array<double, 2>{N_NV1, 1}}) win(u, vs[0], 0, vs[1], 0, 14.4, 1.5, 3.6);   // churches-c.ts:66
  // transept: gabled across, ends with a pedimented window   // churches-c.ts:67
  k.solid(N_TR_U0, N_TR_U1, N_TR_V0, N_TR_V1, 0, N_EAVE, stone, std::nullopt, 3);   // churches-c.ts:68
  k.cornice(N_TR_U0, N_TR_U1, N_TR_V0, N_TR_V1, N_EAVE, 0.55, 0.3);   // churches-c.ts:69
  const double tc = (N_TR_U0 + N_TR_U1) / 2, th = (N_TR_U1 - N_TR_U0) / 2;   // churches-c.ts:70
  k.ridge('v', N_TR_V0, N_TR_V1, tc, th + 0.3, N_EAVE, N_RIDGE);   // churches-c.ts:71
  k.gable('v', N_TR_V0 - 0.3, tc, th + 0.3, N_EAVE, N_RIDGE, -1); k.gable('v', N_TR_V1 + 0.3, tc, th + 0.3, N_EAVE, N_RIDGE, 1);   // churches-c.ts:72
  for (const std::array<double, 2>& vs : {std::array<double, 2>{N_TR_V0, -1}, std::array<double, 2>{N_TR_V1, 1}}) { win(tc, vs[0], 0, vs[1], 0, 8.5, 2.0, 7); win(tc, vs[0], 0, vs[1], 0, 17.3, 1.4, 2.0); }   // churches-c.ts:73
  // crossing lantern   // churches-c.ts:74
  k.solid(-3, 3, nc - 3, nc + 3, N_RIDGE - 1, N_RIDGE + 2, stone, trim, 2);   // churches-c.ts:75
  pyramid(T, k, -3, 3, nc - 3, nc + 3, N_RIDGE + 2, N_RIDGE + 5, roofC, 0.4);   // churches-c.ts:76
  // apse: a low rounded chevet behind the choir   // churches-c.ts:77
  k.solid(N_APSE_U, N_CHOIR_U + 0.5, nc - 6, nc + 6, 0, N_APSE_H, stone, hex("#8d8b86"), 3);   // churches-c.ts:78
  k.cornice(N_APSE_U, N_CHOIR_U + 0.5, nc - 6, nc + 6, N_APSE_H, 0.5, 0.2);   // churches-c.ts:79
  for (double u = N_APSE_U + 3; u < N_CHOIR_U; u += 4.5) for (int s : {-1, 1}) win(u, nc + s * 6, 0, s, 0, 3, 1.4, 4.4);   // churches-c.ts:80
  // front: two-order Baroque facade   // churches-c.ts:81
  k.gable('u', N_UF, nc, nh + 0.3, N_EAVE, N_RIDGE, 1);   // churches-c.ts:82
  const double fv0 = N_AV0, fv1 = N_AV1;   // churches-c.ts:83
  k.solid(N_UF - 0.2, N_UF + 0.5, fv0, fv1, 0, N_AEAVE + 0.4, stone, trim, 2);   // churches-c.ts:84
  k.solid(N_UF - 0.2, N_UF + 0.4, N_NV0 - 0.4, N_NV1 + 0.4, N_AEAVE, N_EAVE - 1.5, shade(stone, 1.02), trim, 2);   // churches-c.ts:85
  k.cornice(N_UF - 0.2, N_UF + 0.5, fv0, fv1, N_AEAVE + 0.4, 0.7, 0.35);   // churches-c.ts:86
  for (int i = 0; i < 6; i++) { const double v = fv0 + 0.9 + i * ((fv1 - fv0 - 1.8) / 5); k.solid(N_UF + 0.5, N_UF + 1.3, v - 0.45, v + 0.45, 0, N_AEAVE - 0.4, shade(stone, 1.03), trim, 1); }   // churches-c.ts:87 pilasters
  const std::array<std::array<double, 2>, 3> nbays = {{{N_AV0 + 2.2, 1}, {nc, 0}, {N_AV1 - 2.2, 1}}};   // churches-c.ts:88
  for (const auto& vw : nbays) {   // churches-c.ts:89
    const double v = vw[0], w = vw[1];
    k.decal(N_UF + 1.3, v, 1, 0, 0.05, k.round(0, 0, w != 0 ? 2.0 : 3.2, w != 0 ? 4.4 : 6.2), shade(trim, 0.92));   // churches-c.ts:90
    k.decal(N_UF + 1.3, v, 1, 0, 0.1, k.round(0, 0, w != 0 ? 1.5 : 2.6, w != 0 ? 3.9 : 5.6), w != 0 ? glass : door);   // churches-c.ts:91
  }
  win(N_UF + 0.4, nc, 1, 0, 0, 12.4, 2.4, 4.8);   // churches-c.ts:94
  win(N_UF + 0.4, nc, 1, 0, -4.6, 11.4, 1.1, 3.4); win(N_UF + 0.4, nc, 1, 0, 4.6, 11.4, 1.1, 3.4);   // churches-c.ts:95
  k.gable('u', N_UF + 0.45, nc, nh + 0.9, N_EAVE - 1.5, N_RIDGE + 0.4, 1, trim);   // churches-c.ts:96
  // the belfry tower   // churches-c.ts:97
  const double tuc = (N_TW_U0 + N_TW_U1) / 2, tvc = (N_TW_V0 + N_TW_V1) / 2, hw = (N_TW_U1 - N_TW_U0) / 2, hv = (N_TW_V1 - N_TW_V0) / 2;   // churches-c.ts:98
  k.solid(N_TW_U0, N_TW_U1, N_TW_V0, N_TW_V1, 0, N_TW_H, stone, std::nullopt, 2.4);   // churches-c.ts:99
  for (const std::array<double, 2>& yh : {std::array<double, 2>{8, 0.5}, std::array<double, 2>{14.5, 0.5}, std::array<double, 2>{19, 0.5}, std::array<double, 2>{N_TW_H, 0.9}}) k.cornice(N_TW_U0, N_TW_U1, N_TW_V0, N_TW_V1, yh[0], yh[1], 0.25);   // churches-c.ts:100
  for (const std::array<double, 5>& f : {std::array<double, 5>{N_TW_U1, tvc, 1, 0, hv}, std::array<double, 5>{tuc, N_TW_V0, 0, -1, hw}}) {   // churches-c.ts:101
    const double u = f[0], v = f[1], nu = f[2], nv = f[3], half = f[4];
    win(u, v, nu, nv, 0, 4, half * 0.45, 3.4);   // churches-c.ts:102
    win(u, v, nu, nv, 0, 10, half * 0.55, 3.6);   // churches-c.ts:103
    k.decal(u, v, nu, nv, 0.05, {{-half * 0.75, 15}, {half * 0.75, 15}, {half * 0.75, 18.5}, {-half * 0.75, 18.5}}, shade(stone, 0.93));   // churches-c.ts:104
    win(u, v, nu, nv, -half * 0.28, 15.6, half * 0.4, 5.4); win(u, v, nu, nv, half * 0.28, 15.6, half * 0.4, 5.4);   // churches-c.ts:105
    for (const double t : {-half * 0.28, half * 0.28}) for (int n = 0; n < 5; n++) k.decal(u, v, nu, nv, 0.13, {{t - half * 0.17, 16 + n * 0.8}, {t + half * 0.17, 16 + n * 0.8}, {t + half * 0.17, 16.12 + n * 0.8}, {t - half * 0.17, 16.12 + n * 0.8}}, dark);   // churches-c.ts:106
  }
  pyramid(T, k, N_TW_U0, N_TW_U1, N_TW_V0, N_TW_V1, N_TW_H + 0.4, N_TW_TOP + 3, roofC, 0.5);   // churches-c.ts:108
}

// churches-c.ts:122
inline void saintMedard(MeshBuilder& out, const Fit& fit) {
  using namespace churches_c_ts;
  const enframe::Frame F = enframe::registerRing(M_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // churches-c.ts:123
  const Rgb stone = hex(M_STONE), trim = hex(M_TRIM), roofC = hex(M_ROOF), glass = hex(M_GLASS), dark = hex(M_DARK), spireC = hex(M_SPIRE_C);   // churches-c.ts:124
  const ChurchKit k(M_AXIS, T, roofC, stone, trim, 14, 0.5, 0.25);   // churches-c.ts:125
  auto lancet = [&](double u, double v, double nu, double nv, double t, double y0, double w, double h) {   // churches-c.ts:127
    k.decal(u, v, nu, nv, 0.04, k.pointed(t, y0 - 0.15, w + 0.5, h + 0.3), trim);
    k.decal(u, v, nu, nv, 0.09, k.pointed(t, y0, w, h), glass);
  };
  const double nc = (M_NV0 + M_NV1) / 2, nh = (M_NV1 - M_NV0) / 2, cc = (M_CH_V0 + M_CH_V1) / 2, ch = (M_CH_V1 - M_CH_V0) / 2;   // churches-c.ts:131
  // aisles with lean-to slate   // churches-c.ts:132
  for (const std::array<double, 3>& vs : {std::array<double, 3>{M_AV0, M_NV0, -1}, std::array<double, 3>{M_NV1, M_AV1, 1}}) {   // churches-c.ts:133
    const double va = vs[0], vb = vs[1], s = vs[2];
    k.solid(M_CH_U, M_UF, va, vb, 0, M_AEAVE, stone, std::nullopt, 3);   // churches-c.ts:134
    const double vo = s > 0 ? vb : va, vi = s > 0 ? va : vb;   // churches-c.ts:135
    { const EN e = k.en(0, s); T.poly({k.P(M_CH_U - 0.3, vo + s * 0.35, M_AEAVE - 0.2), k.P(M_UF + 0.3, vo + s * 0.35, M_AEAVE - 0.2), k.P(M_UF + 0.3, vi, M_ACLR), k.P(M_CH_U - 0.3, vi, M_ACLR)}, roofC, {e[0], e[1], 0.8}); }   // churches-c.ts:136
    for (double u = M_CH_U + 3; u < M_UF - 3; u += 4.4) lancet(u, vo, 0, s, 0, 2.2, 1.3, 4.4);   // churches-c.ts:137
    for (double u = M_CH_U + 5; u < M_UF - 2; u += 4.4) k.solid(u - 0.4, u + 0.4, s > 0 ? vb - 0.1 : va - 0.9, s > 0 ? vb + 0.9 : va + 0.1, 0, M_AEAVE, shade(stone, 0.96), trim, 1);   // churches-c.ts:138 buttresses
  }
  // nave: clerestory, slate gable   // churches-c.ts:140
  k.solid(M_CH_U, M_UF, M_NV0, M_NV1, M_ACLR - 0.5, M_EAVE, stone, std::nullopt, 3);   // churches-c.ts:141
  k.cornice(M_CH_U, M_UF, M_NV0, M_NV1, M_EAVE, 0.45, 0.25);   // churches-c.ts:142
  k.ridge('u', M_CH_U, M_UF, nc, nh + 0.25, M_EAVE, M_RIDGE);   // churches-c.ts:143
  for (double u = M_CH_U + 3; u < M_UF - 3; u += 4.4) for (const std::array<double, 2>& vs : {std::array<double, 2>{M_NV0, -1}, std::array<double, 2>{M_NV1, 1}}) lancet(u, vs[0], 0, vs[1], 0, 11.8, 1.3, 3.4);   // churches-c.ts:144
  // choir: narrower, lower, ending in a polygonal apse   // churches-c.ts:145
  k.solid(M_CH_END + 5, M_CH_U + 0.5, M_CH_V0, M_CH_V1, 0, M_CH_EAVE, stone, std::nullopt, 3);   // churches-c.ts:146
  k.cornice(M_CH_END + 5, M_CH_U + 0.5, M_CH_V0, M_CH_V1, M_CH_EAVE, 0.45, 0.25);   // churches-c.ts:147
  k.ridge('u', M_CH_END + 5, M_CH_U + 0.5, cc, ch + 0.25, M_CH_EAVE, M_CH_RIDGE);   // churches-c.ts:148
  for (double u = M_CH_END + 8; u < M_CH_U; u += 3.8) for (const std::array<double, 2>& vs : {std::array<double, 2>{M_CH_V0, -1}, std::array<double, 2>{M_CH_V1, 1}}) lancet(u, vs[0], 0, vs[1], 0, 4.2, 1.2, 6.2);   // churches-c.ts:149
  const std::array<std::array<double, 2>, 5> ap = {{{M_CH_END + 5, M_CH_V0}, {M_CH_END + 1.5, M_CH_V0 + 2.6}, {M_CH_END, cc}, {M_CH_END + 1.5, M_CH_V1 - 2.6}, {M_CH_END + 5, M_CH_V1}}};   // churches-c.ts:150
  { std::vector<EN> apr; for (const auto& uv : ap) apr.push_back(k.en(uv[0], uv[1])); T.prism(apr, 0, M_CH_EAVE, shade(stone, 0.97), std::nullopt, 3); }   // churches-c.ts:151
  for (size_t i = 0; i + 1 < ap.size(); i++) { const auto& a = ap[i]; const auto& b = ap[i + 1]; const EN e = k.en(-1, 0); T.poly({k.P(a[0], a[1], M_CH_EAVE), k.P(b[0], b[1], M_CH_EAVE), k.P(M_CH_END + 5, cc, M_CH_RIDGE)}, roofC, {e[0], e[1], 0.7}); }   // churches-c.ts:152
  // west front: gable with a great window and portal, aisle lean-tos, buttresses   // churches-c.ts:153
  k.gable('u', M_UF, nc, nh + 0.25, M_EAVE, M_RIDGE, 1);   // churches-c.ts:154
  lancet(M_UF, nc, 1, 0, 0, 9.5, 3.2, 8.5);   // churches-c.ts:155
  k.decal(M_UF, nc, 1, 0, 0.06, k.pointed(0, 0, 3.4, 5.6), shade(trim, 0.9)); k.decal(M_UF, nc, 1, 0, 0.1, k.pointed(0, 0, 2.2, 4.6), hex("#4a3426"));   // churches-c.ts:156
  for (int s : {-1, 1}) { lancet(M_UF, nc + s * 8.8, 1, 0, 0, 2.6, 1.3, 4.0); k.solid(M_UF, M_UF + 0.7, nc + s * 6.6 - 0.4, nc + s * 6.6 + 0.4, 0, M_AEAVE + 1.5, shade(stone, 0.96), trim, 1); }   // churches-c.ts:157
  // the belfry: a square stone tower, corner turrets, stone spire   // churches-c.ts:158
  const double tuc = (M_TW_U0 + M_TW_U1) / 2, tvc = (M_TW_V0 + M_TW_V1) / 2, hw = (M_TW_U1 - M_TW_U0) / 2, hv = (M_TW_V1 - M_TW_V0) / 2;   // churches-c.ts:159
  k.solid(M_TW_U0, M_TW_U1, M_TW_V0, M_TW_V1, M_EAVE - 2, M_TW_H, stone, trim, 2.4);   // churches-c.ts:160
  k.cornice(M_TW_U0, M_TW_U1, M_TW_V0, M_TW_V1, M_TW_H, 0.7, 0.25);   // churches-c.ts:161
  for (const std::array<double, 5>& f : {std::array<double, 5>{M_TW_U1, tvc, 1, 0, hv}, std::array<double, 5>{M_TW_U0, tvc, -1, 0, hv}, std::array<double, 5>{tuc, M_TW_V0, 0, -1, hw}, std::array<double, 5>{tuc, M_TW_V1, 0, 1, hw}}) {   // churches-c.ts:162
    const double u = f[0], v = f[1], nu = f[2], nv = f[3], half = f[4];
    k.decal(u, v, nu, nv, 0.05, k.pointed(0, M_TW_H - 4.8, half * 1.0, 4.2), trim); k.decal(u, v, nu, nv, 0.1, k.pointed(0, M_TW_H - 4.7, half * 0.8, 4.0), dark);   // churches-c.ts:163
  }
  for (const std::array<double, 2>& uv : {std::array<double, 2>{M_TW_U0, M_TW_V0}, std::array<double, 2>{M_TW_U1, M_TW_V0}, std::array<double, 2>{M_TW_U0, M_TW_V1}, std::array<double, 2>{M_TW_U1, M_TW_V1}}) {   // churches-c.ts:165
    const double u = uv[0], v = uv[1];
    k.solid(u - 0.35, u + 0.35, v - 0.35, v + 0.35, M_TW_H, M_TW_H + 2.2, stone, trim, 1);   // churches-c.ts:166
    pyramid(T, k, u - 0.35, u + 0.35, v - 0.35, v + 0.35, M_TW_H + 2.2, M_TW_H + 3.6, spireC, 0.1);   // churches-c.ts:167
  }
  pyramid(T, k, tuc - 2.2, tuc + 2.2, tvc - 2.2, tvc + 2.2, M_TW_H + 0.4, M_SPIRE + 1.5, spireC, 0.1);   // churches-c.ts:169
}

// churches-c.ts:185
inline void saintPierreDuGrosCaillou(MeshBuilder& out, const Fit& fit) {
  using namespace churches_c_ts;
  const enframe::Frame F = enframe::registerRing(P_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // churches-c.ts:186
  const Rgb stone = hex(P_STONE), trim = hex(P_TRIM), roofC = hex(P_ROOF), glass = hex(P_GLASS), dark = hex(P_DARK), clock = hex(P_CLOCK);   // churches-c.ts:187
  const ChurchKit k(P_AXIS, T, roofC, stone, trim, 16, 0.6, 0.3);   // churches-c.ts:188
  const double nc = (P_NV0 + P_NV1) / 2, nh = (P_NV1 - P_NV0) / 2;   // churches-c.ts:190
  // north: the presbytery tail as a plain block, then the low chevet   // churches-c.ts:191
  T.prism(P_TAIL, 0, 12.5, shade(stone, 0.95), hex("#8d8b84"), 3);   // churches-c.ts:192
  k.solid(-1, P_U0 + 1, P_CHEVET_V0, P_CHEVET_V1, 0, P_CHEVET_H, shade(stone, 0.96), hex("#8d8b84"), 3);   // churches-c.ts:193
  k.cornice(-1, P_U0 + 1, P_CHEVET_V0, P_CHEVET_V1, P_CHEVET_H, 0.5, 0.25);   // churches-c.ts:194
  // nave: walls, slate gable, tall round-headed windows between pilasters   // churches-c.ts:195
  k.solid(P_U0, P_UF, P_NV0, P_NV1, 0, P_EAVE, stone, std::nullopt, 3);   // churches-c.ts:196
  k.cornice(P_U0, P_UF + 0.3, P_NV0, P_NV1, P_EAVE, 0.7, 0.4);   // churches-c.ts:197
  k.ridge('u', P_U0, P_UF, nc, nh + 0.4, P_EAVE, P_RIDGE, 0.6);   // churches-c.ts:198
  k.gable('u', P_U0 - 0.1, nc, nh + 0.4, P_EAVE, P_RIDGE, -1);   // churches-c.ts:199
  const double nb = 9, bl = (P_UF - 3 - (P_U0 + 3)) / (nb - 1);   // churches-c.ts:200
  for (int i = 0; i < nb; i++) for (const std::array<double, 2>& vs : {std::array<double, 2>{P_NV0, -1}, std::array<double, 2>{P_NV1, 1}}) {   // churches-c.ts:201
    const double v = vs[0], s = vs[1];
    const double u = P_U0 + 3 + i * bl;   // churches-c.ts:202
    k.decal(u, v, 0, s, 0.04, k.round(0, 3.2, 2.5, 7.2), shade(trim, 0.95)); k.decal(u, v, 0, s, 0.09, k.round(0, 3.4, 1.9, 6.7), glass);   // churches-c.ts:203
    if (i < nb - 1) k.solid(u + bl / 2 - 0.4, u + bl / 2 + 0.4, s > 0 ? v - 0.05 : v - 0.35, s > 0 ? v + 0.35 : v + 0.05, 0, P_EAVE, shade(stone, 1.03), trim, 1);   // churches-c.ts:204
  }
  // front wall + portico: stepped stylobate, 4 Tuscan columns across, two rows deep, entablature, low pediment   // churches-c.ts:206
  k.solid(P_UF - 0.2, P_UF + 0.4, P_NV0, P_NV1, 0, P_EAVE, stone, trim, 2);   // churches-c.ts:207
  k.decal(P_UF + 0.4, nc, 1, 0, 0.05, k.round(0, 0, 3.6, 7), shade(trim, 0.9)); k.decal(P_UF + 0.4, nc, 1, 0, 0.1, k.round(0, 0, 2.6, 6), hex("#4b3526"));   // churches-c.ts:208
  for (int s : {-1, 1}) { k.decal(P_UF + 0.4, nc, 1, 0, 0.06, k.round(s * 6.2, 3.6, 1.6, 4.4), shade(trim, 0.92)); k.decal(P_UF + 0.4, nc, 1, 0, 0.1, k.round(s * 6.2, 3.8, 1.2, 3.9), glass); }   // churches-c.ts:209
  const double pc = (P_POR_V0 + P_POR_V1) / 2, ph = (P_POR_V1 - P_POR_V0) / 2;   // churches-c.ts:210
  for (int i = 0; i < 3; i++) k.solid(P_POR_U1 + 0.2 + i * 0.7, P_POR_U1 + 0.9 + i * 0.7, P_POR_V0 - 0.9, P_POR_V1 + 0.9, 0, 0.5 - i * 0.17, stone, trim, 0);   // churches-c.ts:211 steps
  k.solid(P_UF + 0.4, P_POR_U1 + 0.6, P_POR_V0 - 0.6, P_POR_V1 + 0.6, 0, 0.6, shade(stone, 0.95), trim, 1);   // churches-c.ts:212 stylobate
  std::array<double, 4> colsV;   // churches-c.ts:213
  for (int i = 0; i < 4; i++) colsV[i] = P_POR_V0 + 0.9 + i * ((P_POR_V1 - P_POR_V0 - 1.8) / 3);
  const std::array<double, 2> rows = {P_POR_U1 - 1.0, P_UF + (P_POR_U1 - P_UF) * 0.5};   // churches-c.ts:214
  for (const double r : rows) for (const double v : colsV) {   // churches-c.ts:215
    k.solid(r - P_COL_R, r + P_COL_R, v - P_COL_R, v + P_COL_R, 0.6, 0.6 + P_COL_H, shade(stone, 1.02), trim, 0.5);   // churches-c.ts:216
    k.solid(r - P_COL_R - 0.25, r + P_COL_R + 0.25, v - P_COL_R - 0.25, v + P_COL_R + 0.25, 0.6 + P_COL_H - 0.45, 0.6 + P_COL_H, trim, trim, 0);   // churches-c.ts:217 capital
  }
  for (const double v : {colsV[0], colsV[3]}) for (const double r : {P_UF + 1.4, P_UF + (P_POR_U1 - P_UF) * 0.25 + 1}) {   // churches-c.ts:219
    k.solid(r - P_COL_R, r + P_COL_R, v - P_COL_R, v + P_COL_R, 0.6, 0.6 + P_COL_H, shade(stone, 1.02), trim, 0.5);   // churches-c.ts:220
  }
  const double eT = 0.6 + P_COL_H;   // churches-c.ts:222
  k.solid(P_UF + 0.3, P_POR_U1 + 0.3, P_POR_V0 - 0.3, P_POR_V1 + 0.3, eT, eT + P_ENT, trim, trim, 0);   // churches-c.ts:223 entablature
  k.ridge('u', P_UF + 0.3, P_POR_U1 + 0.3, pc, ph + 0.4, eT + P_ENT, eT + P_ENT + P_PED, 0.2);   // churches-c.ts:224 portico roof
  k.gable('u', P_POR_U1 + 0.5, pc, ph + 0.3, eT + P_ENT, eT + P_ENT + P_PED, 1, shade(trim, 0.88));   // churches-c.ts:225 front pediment
  k.decal(P_POR_U1 + 0.45, pc, 1, 0, 0.04, {{-ph + 1.0, eT + P_ENT + 0.15}, {ph - 1.0, eT + P_ENT + 0.15}, {0, eT + P_ENT + P_PED - 0.7}}, shade(trim, 0.78));   // churches-c.ts:226
  // square clock-belfry behind the pediment   // churches-c.ts:227
  const double tuc = (P_TW_U0 + P_TW_U1) / 2, tvc = (P_TW_V0 + P_TW_V1) / 2, hw = (P_TW_U1 - P_TW_U0) / 2, hv = (P_TW_V1 - P_TW_V0) / 2;   // churches-c.ts:228
  k.solid(P_TW_U0, P_TW_U1, P_TW_V0, P_TW_V1, P_RIDGE - 4, P_TW_H, stone, trim, 2.4);   // churches-c.ts:229
  k.cornice(P_TW_U0, P_TW_U1, P_TW_V0, P_TW_V1, P_TW_H, 0.6, 0.3);   // churches-c.ts:230
  for (const std::array<double, 5>& f : {std::array<double, 5>{P_TW_U1, tvc, 1, 0, hv}, std::array<double, 5>{P_TW_U0, tvc, -1, 0, hv}, std::array<double, 5>{tuc, P_TW_V0, 0, -1, hw}, std::array<double, 5>{tuc, P_TW_V1, 0, 1, hw}}) {   // churches-c.ts:231
    const double u = f[0], v = f[1], nu = f[2], nv = f[3], half = f[4];
    k.decal(u, v, nu, nv, 0.06, k.disc(0, P_RIDGE + 1.0, 1.15), trim); k.decal(u, v, nu, nv, 0.1, k.disc(0, P_RIDGE + 1.0, 0.95), clock);   // churches-c.ts:232
    k.decal(u, v, nu, nv, 0.14, {{-0.05, P_RIDGE + 1.0}, {0.05, P_RIDGE + 1.0}, {0.05, P_RIDGE + 1.8}, {-0.05, P_RIDGE + 1.8}}, dark);   // churches-c.ts:233
    k.decal(u, v, nu, nv, 0.05, k.round(0, P_TW_H - 3.1, half * 1.1, 2.7), trim); k.decal(u, v, nu, nv, 0.1, k.round(0, P_TW_H - 3.0, half * 0.85, 2.5), dark);   // churches-c.ts:234
    for (int n = 0; n < 3; n++) k.decal(u, v, nu, nv, 0.14, {{-half * 0.4, P_TW_H - 2.7 + n * 0.7}, {half * 0.4, P_TW_H - 2.7 + n * 0.7}, {half * 0.4, P_TW_H - 2.6 + n * 0.7}, {-half * 0.4, P_TW_H - 2.6 + n * 0.7}}, shade(stone, 0.85));   // churches-c.ts:235
  }
  pyramid(T, k, P_TW_U0, P_TW_U1, P_TW_V0, P_TW_V1, P_TW_H + 0.6, P_TW_TOP, roofC, 0.5);   // churches-c.ts:237
}

}  // namespace geo
