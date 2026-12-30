// landmarks/paris/audit/churches-e.ts — saintPierreDeMontrouge, saintGermainDeCharonne, saintAnneButteAuxCailles, saintMarguerite. `// churches-e.ts:N`.
// lathe, capUV, winK and rectDec (churches-e.ts:21,50,53,59,66) are identical to churches-d.ts:23,38,51,59 and are used from churches_d_ts; hip is e's own.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_catholic_common.hpp"
#include "paris_audit_churches_d.hpp"

namespace geo {
namespace churches_e_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
using churches_d_ts::lathe;
using churches_d_ts::capUV;
using churches_d_ts::winK;
using churches_d_ts::WinFn;
using churches_d_ts::rectDec;
constexpr double PI = 3.141592653589793;

// churches-e.ts:36 a hipped/pyramid roof over u0..u1 x v0..v1; a ridge along the long side when it is longer than wide
inline void hip(enframe::Tools& T, const ChurchKit& k, double u0, double u1, double v0, double v1, double h0, double h1, const Rgb& col, double over = 0.3) {
  const double a = u0 - over, b = u1 + over, c = v0 - over, d = v1 + over;
  const double uc = (u0 + u1) / 2, vc = (v0 + v1) / 2;
  const bool longU = u1 - u0 > v1 - v0;   // churches-e.ts:40 long === 'u'
  const double hw = std::min(u1 - u0, v1 - v0) / 2;
  const std::array<double, 2> R0 = longU ? std::array<double, 2>{u0 + hw, vc} : std::array<double, 2>{uc, v0 + hw};
  const std::array<double, 2> R1 = longU ? std::array<double, 2>{u1 - hw, vc} : std::array<double, 2>{uc, v1 - hw};
  auto rp = [&](const std::array<double, 2>& r) -> V3 { return k.P(r[0], r[1], h1); };
  auto e = [&](double u, double v) -> V3 { return k.P(u, v, h0); };
  auto hint = [&](double nu, double nv) -> V3 { const EN n = k.en(nu, nv); return {n[0], n[1], 0.7}; };
  if (longU) {
    T.poly({e(a, c), e(b, c), rp(R1), rp(R0)}, col, hint(0, -1));
    T.poly({e(b, d), e(a, d), rp(R0), rp(R1)}, col, hint(0, 1));
    T.poly({e(b, c), e(b, d), rp(R1)}, col, hint(1, 0));
    T.poly({e(a, d), e(a, c), rp(R0)}, col, hint(-1, 0));
  } else {
    T.poly({e(b, c), e(b, d), rp(R1), rp(R0)}, col, hint(1, 0));
    T.poly({e(a, d), e(a, c), rp(R0), rp(R1)}, col, hint(-1, 0));
    T.poly({e(a, c), e(b, c), rp(R0)}, col, hint(0, -1));
    T.poly({e(b, d), e(a, d), rp(R1)}, col, hint(0, 1));
  }
}

// churches-e.ts:69 SAINT-PIERRE DE MONTROUGE
constexpr double M_AXIS = -95.7;
constexpr double M_NV0 = -10, M_NV1 = 2;
constexpr double M_AV0 = -15, M_AV1 = 8.5;
constexpr double M_UF = 30.5, M_UC = -4;
constexpr double M_EAVE = 20, M_RIDGE = 23.6, M_AEAVE = 10.8, M_ACL = 14.2;
constexpr double M_CR_U0 = -26, M_CR_U1 = -4, M_CR_V0 = -12, M_CR_V1 = 4, M_CR_EAVE = 26.5, M_CR_RIDGE = 32;
constexpr double M_AR_EAVE = 19.4, M_AR_RIDGE = 23.4, M_AR_VL = -22.5, M_AR_VR = 21;
constexpr double M_CH_U0 = -34, M_APSE_R = 7.5, M_APSE_H = 15.5;
constexpr double M_TW_U0 = 31, M_TW_U1 = 40.5, M_TW_V0 = -9, M_TW_V1 = 1.5;
constexpr double M_SH_H = 32.5, M_BEL_H = 40.2, M_SPIRE_H = 58.4;
const char* const M_STONE = "#cdb78a"; const char* const M_TRIM = "#dccfae"; const char* const M_BAND = "#a24b33"; const char* const M_SLATE = "#585d66"; const char* const M_GLASS = "#3a3d48"; const char* const M_DARK = "#2a2622"; const char* const M_DOOR = "#4b3426";
const std::vector<EN> M_OSM = {{-18.3,32.9},{-17.3,32.7},{-17.4,32.3},{-10.5,31.4},{-10.4,31.9},{-9.7,31.7},{-9,37.5},{-7.2,38.8},{-4.9,38.8},{-3.3,36.8},{-3.3,36.5},{-2.8,36.5},{-2.8,38},{1.6,41},{4.2,40.7},{7.7,36.8},{7.4,35.1},{8,35},{8,35.4},{9.9,36.8},{12.5,36.5},{13.8,34.9},{13.1,28.9},{13.6,28.8},{13.6,28.3},{20.6,27.4},{20.7,27.9},{21.7,27.7},{20.9,21.6},{21.2,21.6},{20.8,18.4},{21.3,18.4},{22.8,17.2},{23.6,15},{23.3,12.9},{22.1,11.3},{20.2,10.3},{19.7,10.3},{19.3,7.1},{19.1,7},{18.4,1.2},{17.3,1.3},{17.3,1.9},{9.9,2.8},{7.9,-12.4},{5.7,-30},{6,-30.1},{5.9,-31.3},{1,-30.7},{0.9,-31.1},{0.4,-31.1},{0,-33.3},{-1.4,-33.1},{-2.3,-40.3},{-3.7,-40.1},{-3.8,-41},{-10.8,-40.3},{-10.7,-39.3},{-12.2,-39.2},{-11.3,-31.8},{-12.9,-31.6},{-12.6,-29.5},{-13,-29.4},{-12.9,-29},{-17.8,-28.4},{-17.6,-27.2},{-17.3,-27.3},{-13.2,5.7},{-20.7,6.6},{-20.7,6.2},{-21.8,6.4},{-21,12.4},{-21.3,12.4},{-20.8,15.6},{-21.3,15.7},{-22.8,16.8},{-23.6,18.9},{-23.4,20.8},{-21.8,22.9},{-20.3,23.6},{-19.7,23.6},{-19.3,26.8},{-19.1,26.8},{-18.3,32.9}};

// churches-e.ts:165 SAINT-GERMAIN-DE-CHARONNE
constexpr double C_AXIS = -90;
constexpr double C_NU0 = -9.5, C_NU1 = 0.3, C_NV0 = -15.5, C_NV1 = 10.5;
constexpr double C_EAVE = 7.2, C_RIDGE = 13.4;
constexpr double C_AU1 = 8.8, C_AV0 = -3, C_AV1 = 11, C_AEAVE = 4.6, C_ACL = 7.4;
constexpr double C_TU0 = 2.8, C_TU1 = 9.6, C_TV0 = -12, C_TV1 = -4.8, C_TH = 15.6, C_TROOF = 23.6;
const char* const C_STONE = "#b3a98f"; const char* const C_TRIM = "#cfc6ad"; const char* const C_TILE = "#8e4d3b"; const char* const C_TILE2 = "#7a4638"; const char* const C_DOOR = "#a3202d"; const char* const C_GLASS = "#30343e";
const std::vector<EN> C_OSM = {{13.5,-7.9},{17.4,-6.7},{16.8,-5.1},{18.2,-2.9},{17.3,0.1},{18.5,1.6},{17.9,2.2},{15.5,-0.8},{15.6,-1.7},{11.5,-3},{10.2,1.6},{11,1.9},{10.9,2.4},{10,2.2},{8.7,6.6},{9.5,6.9},{9.3,7.5},{8.5,7.3},{7.5,10.4},{8.3,10.7},{8.2,11.3},{7.3,11},{7.1,11.9},{2.1,10.6},{2.5,9.5},{-3.2,7.9},{-3.5,9},{-4.1,8.8},{-3.8,7.8},{-7.7,6.7},{-8,7.7},{-8.6,7.6},{-8.3,6.5},{-13.8,4.9},{-14.1,6},{-14.6,5.8},{-14.3,4.7},{-15.3,4.4},{-15.2,3.8},{-18.5,2.8},{-17.5,-0.2},{-15.4,0.4},{-15.3,0.1},{-13.4,0.5},{-10.9,-10.3},{-11.1,-11},{-10.9,-11.6},{-10.4,-11.6},{-10.5,-11.7},{-9.6,-11.4},{-9.9,-11},{-9.8,-10.7},{-6.9,-9.8},{-6.7,-10},{-6.2,-10.1},{-5.9,-10},{-5.7,-9.8},{-4.3,-9.3},{-3.7,-10.8},{-1.9,-10.6},{-1.5,-10.2},{-1.4,-9.5},{0.6,-8.8},{0.8,-9.1},{1.3,-8.9},{2.3,-11.9},{2.8,-11.8},{2.8,-11.6},{8.1,-9.8},{8.2,-9.9},{8.7,-9.7},{8.6,-9.5},{12.8,-8.2},{13,-8.3},{13.5,-8.1},{13.5,-7.9}};

// churches-e.ts:216 SAINTE-ANNE DE LA BUTTE-AUX-CAILLES
constexpr double A_AXIS = -62;
constexpr double A_VC = 5.5;
constexpr double A_NH = 7.5;
constexpr double A_U0 = -23, A_UF = 30.5;
constexpr double A_EAVE = 24.6, A_RIDGE = 29;
constexpr double A_AISLE_H = 16.5, A_AW = 6;
constexpr double A_CHAP_H = 11, A_CW = 4.6;
constexpr double A_TR_U0 = -12, A_TR_U1 = 0, A_TR_V0 = -13, A_TR_V1 = 24, A_TR_EAVE = 24.6, A_TR_RIDGE = 28;
constexpr double A_DU = -6, A_DR = 7.6, A_DOME_Z = 25;
constexpr double A_TW_U0 = 23.5, A_TW_U1 = 30.5, A_TW_HV = 3.6, A_TW_OFF = 9;
constexpr double A_SH_H = 31.5, A_BEL_H = 38.5, A_CAP_H = 48.5;
const char* const A_STONE = "#d9cba0"; const char* const A_TRIM = "#e6dbb8"; const char* const A_LEAD = "#6a6e76"; const char* const A_GLASS = "#383c48"; const char* const A_DARK = "#2a2823"; const char* const A_DOOR = "#4a3a2c";
const std::vector<EN> A_OSM = {{-27.5,-2.1},{-17.9,3.6},{-11.5,-7.1},{-9.3,-5.8},{3,-26.8},{2.5,-27.1},{3.4,-28.8},{4.7,-31},{6.7,-29.6},{6.9,-30.2},{7.5,-30.7},{8.4,-30.7},{9,-30},{9.7,-30.5},{16.8,-26.4},{16.2,-25.5},{22.2,-22.1},{22.7,-22.9},{28.3,-19.6},{30.1,-18.5},{29.4,-17.4},{30.1,-17.6},{30.6,-17.4},{30.9,-17},{31,-16.5},{30.9,-16.1},{30.3,-15.6},{32.9,-14.4},{30.2,-10.4},{29.8,-10.7},{17.6,10},{19.7,11.3},{13.4,22.2},{12.8,21.9},{7.7,31},{2,27.7},{1.9,27.9},{-13,19.1},{-17,16.8},{-16.8,16.6},{-32.9,7.2},{-27.5,-2.1}};

// churches-e.ts:317 SAINTE-MARGUERITE
constexpr double G_AXIS = 202.4;
constexpr double G_UF = 29.7, G_UB = -1;
constexpr double G_V0 = -11, G_V1 = 13.6, G_NV0 = -3.5, G_NV1 = 8.5;
constexpr double G_AEAVE = 8.8, G_EAVE = 9.8, G_RIDGE = 13;
constexpr double G_P_U0 = -25, G_P_V0 = -5, G_P_V1 = 9.6, G_P_EAVE = 19, G_P_RIDGE = 22;
constexpr double G_W1_U0 = -18, G_W1_V0 = -20, G_W1_V1 = -5, G_W_H = 10;
constexpr double G_W2_U0 = -24, G_W2_V0 = 9.6, G_W2_V1 = 28, G_W2_U1 = 0, G_W2_H = 10.4;
constexpr double G_TW_U = -12, G_TW_V = 12.5, G_TW_W = 4.4, G_TW_SH = 27, G_TW_TOP = 31.2;
const char* const G_WALL = "#e6dfcb"; const char* const G_TRIM = "#efe9d6"; const char* const G_SLATE = "#5a5e66"; const char* const G_ROOF = "#68696f"; const char* const G_GLASS = "#343842"; const char* const G_DARK = "#27252a"; const char* const G_STONE = "#cbbf9f";
const std::vector<EN> G_OSM = {{11.2,25.9},{16,11.6},{22,13.6},{22.6,11.7},{23.2,9.7},{23.4,9.8},{26.8,0.7},{26.5,0.6},{31.7,-14.7},{26.3,-16.5},{23.7,-9.4},{21.7,-10.2},{24.8,-18.4},{27.6,-17.4},{28.2,-19.1},{10.7,-26.2},{7,-16.2},{3.9,-17.4},{3.2,-15.6},{2.5,-14},{-22.3,-23.9},{-23.6,-20.6},{-23.9,-20.8},{-24.4,-19.7},{-24,-19.5},{-24.7,-17.9},{-25,-18},{-25.4,-17},{-25.1,-16.9},{-26.1,-14.4},{-26.8,-12.5},{-27.1,-12.6},{-27.5,-11.7},{-27.2,-11.5},{-27.8,-9.9},{-28.1,-10},{-28.5,-9},{-28.2,-8.9},{-29.6,-5.5},{-31.7,-1.1},{-25.2,1.2},{-24.1,1.7},{-23.4,-0.2},{-22.3,-3.3},{-17.2,-1.2},{-14.9,-0.3},{-13.1,0.4},{-10.9,1.3},{-1.2,5},{-6.4,18.7},{1.9,21.9},{1.8,22.2},{4.1,23.1},{3.6,24.4},{8.3,26.2},{8.8,24.9},{11.2,25.9}};
}  // namespace churches_e_ts

// churches-e.ts:86
inline void saintPierreDeMontrouge(MeshBuilder& out, const Fit& fit) {
  using namespace churches_e_ts;
  const enframe::Frame F = enframe::registerRing(M_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // churches-e.ts:87
  const Rgb stone = hex(M_STONE), trim = hex(M_TRIM), band = hex(M_BAND), slate = hex(M_SLATE), glass = hex(M_GLASS), dark = hex(M_DARK), door = hex(M_DOOR);   // churches-e.ts:88
  const ChurchKit k(M_AXIS, T, slate, stone, trim, 16, 0.5, 0.3);   // churches-e.ts:89
  const WinFn win = winK(k, 'r', trim, glass);   // churches-e.ts:91
  const double nc = (M_NV0 + M_NV1) / 2, nh = (M_NV1 - M_NV0) / 2;   // churches-e.ts:92
  auto redband = [&](double u0, double u1, double v0, double v1, double y) { k.solid(u0 - 0.3, u1 + 0.3, v0 - 0.3, v1 + 0.3, y - 0.5, y, band, band, 0); };   // churches-e.ts:93
  // aisles: low lean-to roofs against the clerestory   // churches-e.ts:94
  for (const std::array<double, 3>& f : {std::array<double, 3>{M_AV0, M_NV0, -1}, std::array<double, 3>{M_NV1, M_AV1, 1}}) {   // churches-e.ts:95
    const double va = f[0], vb = f[1], s = f[2];
    k.solid(M_UC, M_UF, va, vb, 0, M_AEAVE, stone, std::nullopt, 3);   // churches-e.ts:96
    const double vo = s > 0 ? vb : va, vi = s > 0 ? va : vb;   // churches-e.ts:97
    { const EN e = k.en(0, s); T.poly({k.P(M_UC, vo + s * 0.35, M_AEAVE), k.P(M_UF + 0.3, vo + s * 0.35, M_AEAVE), k.P(M_UF + 0.3, vi, M_ACL), k.P(M_UC, vi, M_ACL)}, slate, {e[0], e[1], 0.8}); }   // churches-e.ts:98
    redband(M_UC, M_UF, va, vb, M_AEAVE + 0.1);   // churches-e.ts:99
    for (double u = M_UC + 3; u < M_UF - 2; u += 3.6) win(u, vo, 0, s, 0, 3.2, 1.3, 4.8);   // churches-e.ts:100
  }
  // nave: clerestory, red band under the eave, one slate gable   // churches-e.ts:102
  k.solid(M_UC, M_UF, M_NV0, M_NV1, M_ACL - 0.5, M_EAVE, stone, std::nullopt, 3);   // churches-e.ts:103
  redband(M_UC, M_UF, M_NV0, M_NV1, M_EAVE);   // churches-e.ts:104
  k.ridge('u', M_UC, M_UF - 0.2, nc, nh + 0.3, M_EAVE, M_RIDGE);   // churches-e.ts:105
  for (double u = M_UC + 3; u < M_UF - 2; u += 3.6) for (const std::array<double, 2>& vs : {std::array<double, 2>{M_NV0, -1}, std::array<double, 2>{M_NV1, 1}}) win(u, vs[0], 0, vs[1], 0, 15, 1.1, 3.2);   // churches-e.ts:106
  // crossing block: tall, hipped   // churches-e.ts:107
  k.solid(M_CR_U0, M_CR_U1, M_CR_V0, M_CR_V1, 0, M_CR_EAVE, stone, std::nullopt, 3);   // churches-e.ts:108
  redband(M_CR_U0, M_CR_U1, M_CR_V0, M_CR_V1, M_CR_EAVE);   // churches-e.ts:109
  hip(T, k, M_CR_U0, M_CR_U1, M_CR_V0, M_CR_V1, M_CR_EAVE, M_CR_RIDGE, slate, 0.35);   // churches-e.ts:110
  for (const std::array<double, 5>& f : {std::array<double, 5>{M_CR_U0, 0, -1, 0, -4}, std::array<double, 5>{M_CR_U1, 0, 1, 0, -4}, std::array<double, 5>{0, M_CR_V0, 0, -1, (M_CR_U0 + M_CR_U1) / 2}, std::array<double, 5>{0, M_CR_V1, 0, 1, (M_CR_U0 + M_CR_U1) / 2}}) {   // churches-e.ts:111
    const double u = f[0], v = f[1], nu = f[2], nv = f[3], c0 = f[4];
    const double x = nu != 0 ? u : c0, y = nu != 0 ? c0 : v;   // churches-e.ts:112
    for (const double d : {-2.4, 0.0, 2.4}) win(x, y, nu, nv, d, 20, 1.3, 4.6);   // churches-e.ts:113
  }
  // transept arms: gabled across   // churches-e.ts:115
  for (const std::array<double, 3>& f : {std::array<double, 3>{M_AR_VL, M_CR_V0, -1}, std::array<double, 3>{M_CR_V1, M_AR_VR, 1}}) {   // churches-e.ts:116
    const double va = f[0], vb = f[1], s = f[2];
    k.solid(M_CR_U0 + 0.5, M_CR_U1 + 4, va, vb, 0, M_AR_EAVE, stone, std::nullopt, 3);   // churches-e.ts:117
    redband(M_CR_U0 + 0.5, M_CR_U1 + 4, va, vb, M_AR_EAVE);   // churches-e.ts:118
    const double uc = (M_CR_U0 + 0.5 + M_CR_U1 + 4) / 2, uh = (M_CR_U1 + 4 - M_CR_U0 - 0.5) / 2;   // churches-e.ts:119
    k.ridge('v', va, vb, uc, uh + 0.3, M_AR_EAVE, M_AR_RIDGE);   // churches-e.ts:120
    const double vo = s > 0 ? vb : va;   // churches-e.ts:121
    k.gable('v', vo + s * 0.05, uc, uh + 0.3, M_AR_EAVE, M_AR_RIDGE, int(s), stone);   // churches-e.ts:122
    win(uc, vo + s * 0.05, 0, s, 0, 6, 2.0, 7.2); win(uc, vo + s * 0.05, 0, s, -4.4, 5, 1.2, 4.8); win(uc, vo + s * 0.05, 0, s, 4.4, 5, 1.2, 4.8);   // churches-e.ts:123
    k.decal(uc, vo + s * 0.05, 0, s, 0.08, k.disc(0, 16.6, 1.4), glass);   // churches-e.ts:124
  }
  // choir bay and apse   // churches-e.ts:126
  k.solid(M_CH_U0, M_CR_U0 + 0.3, M_NV0 + 0.5, M_NV1 - 0.5, 0, 19, stone, std::nullopt, 3);   // churches-e.ts:127
  k.ridge('u', M_CH_U0, M_CR_U0 + 0.3, nc, nh - 0.2, 19, 22.4);   // churches-e.ts:128
  lathe(T, k, M_CH_U0, nc, {{M_APSE_R, 0}, {M_APSE_R, M_APSE_H}, {M_APSE_R + 0.3, M_APSE_H}, {M_APSE_R + 0.3, M_APSE_H + 0.5}, {0, 22}}, 10, stone, PI / 2 + 0.15, 0.0);   // churches-e.ts:129
  // front: the tower over the porch, taking the buff stone, red bands and a pointed slate spire   // churches-e.ts:130
  const double tvc = (M_TW_V0 + M_TW_V1) / 2, thv = (M_TW_V1 - M_TW_V0) / 2, tuc = (M_TW_U0 + M_TW_U1) / 2, thu = (M_TW_U1 - M_TW_U0) / 2;   // churches-e.ts:131
  k.solid(M_TW_U0, M_TW_U1, M_TW_V0, M_TW_V1, 0, M_SH_H, stone, std::nullopt, 2.4);   // churches-e.ts:132
  for (const double y : {6.4, 13.2, 21.5, 28.4}) k.solid(M_TW_U0 - 0.12, M_TW_U1 + 0.12, M_TW_V0 - 0.12, M_TW_V1 + 0.12, y - 0.3, y, band, band, 0);   // churches-e.ts:133
  k.cornice(M_TW_U0, M_TW_U1, M_TW_V0, M_TW_V1, M_SH_H, 0.9, 0.35);   // churches-e.ts:134
  k.solid(M_TW_U0 - 0.3, M_TW_U1 + 0.3, M_TW_V0 - 0.3, M_TW_V1 + 0.3, M_SH_H - 0.9, M_SH_H - 0.4, band, band, 0);   // churches-e.ts:135
  // belfry stage: three round-arched openings a face, a red band, an overhanging eave   // churches-e.ts:136
  k.solid(M_TW_U0 + 0.4, M_TW_U1 - 0.4, M_TW_V0 + 0.4, M_TW_V1 - 0.4, M_SH_H, M_BEL_H, shade(stone, 1.03), std::nullopt, 2);   // churches-e.ts:137
  for (const std::array<double, 5>& f : {std::array<double, 5>{M_TW_U1 - 0.4, tvc, 1, 0, thv - 0.5}, std::array<double, 5>{M_TW_U0 + 0.4, tvc, -1, 0, thv - 0.5}, std::array<double, 5>{tuc, M_TW_V0 + 0.4, 0, -1, thu - 0.5}, std::array<double, 5>{tuc, M_TW_V1 - 0.4, 0, 1, thu - 0.5}}) {   // churches-e.ts:138
    const double u = f[0], v = f[1], nu = f[2], nv = f[3], half = f[4];
    for (const double t : {-half * 0.55, 0.0, half * 0.55}) { k.decal(u, v, nu, nv, 0.04, k.round(t, M_SH_H + 0.9, 1.6, 6.6), trim); k.decal(u, v, nu, nv, 0.09, k.round(t, M_SH_H + 1.1, 1.1, 6.2), dark); }   // churches-e.ts:139
  }
  k.solid(M_TW_U0 - 0.5, M_TW_U1 + 0.5, M_TW_V0 - 0.5, M_TW_V1 + 0.5, M_BEL_H - 0.7, M_BEL_H, band, band, 0);   // churches-e.ts:141
  hip(T, k, M_TW_U0 - 0.3, M_TW_U1 + 0.3, M_TW_V0 - 0.3, M_TW_V1 + 0.3, M_BEL_H, M_SPIRE_H, hex("#4f545d"), 0.1);   // churches-e.ts:142
  // shaft windows and the clock face   // churches-e.ts:143
  const double fu = M_TW_U1;   // churches-e.ts:144
  win(fu, tvc, 1, 0, -2.4, 15, 1.1, 4.4); win(fu, tvc, 1, 0, 2.4, 15, 1.1, 4.4);   // churches-e.ts:145
  win(fu, tvc, 1, 0, 0, 22.5, 1.1, 4.2);   // churches-e.ts:146
  k.decal(fu, tvc, 1, 0, 0.06, k.disc(0, 26.2, 1.1), trim); k.decal(fu, tvc, 1, 0, 0.1, k.disc(0, 26.2, 0.85), hex("#efe9d8"));   // churches-e.ts:147
  // portal: a deep round arch, a gable on pilasters over it, a mosaic lunette   // churches-e.ts:148
  k.decal(fu, tvc, 1, 0, 0.05, k.round(0, 0, 5.8, 8.6), shade(trim, 0.88));   // churches-e.ts:149
  k.decal(fu, tvc, 1, 0, 0.1, k.round(0, 0, 4.6, 7.6), dark);   // churches-e.ts:150
  k.decal(fu, tvc, 1, 0, 0.14, k.round(0, 0, 2.8, 5), door);   // churches-e.ts:151
  k.decal(fu, tvc, 1, 0, 0.12, k.round(0, 5.2, 3.0, 2.2), hex("#b79a4e"));   // churches-e.ts:152
  for (int s : {-1, 1}) k.solid(fu - 0.1, fu + 0.7, tvc + s * 3.4 - 0.5, tvc + s * 3.4 + 0.5, 0, 9.6, trim, trim, 0.5);   // churches-e.ts:153
  { const EN e = k.en(1, 0); T.poly({k.P(fu + 0.9, tvc - 4.2, 9.6), k.P(fu + 0.9, tvc + 4.2, 9.6), k.P(fu + 0.9, tvc, 12.4)}, trim, {e[0], e[1], 0}); }   // churches-e.ts:154
  k.solid(fu - 0.1, fu + 0.9, tvc - 4.2, tvc + 4.2, 9.2, 9.6, trim, trim, 0);   // churches-e.ts:155
  for (int i = 0; i < 3; i++) k.solid(fu + 0.1 + i * 0.45, fu + 0.55 + i * 0.45, tvc - 3 - i * 0.3, tvc + 3 + i * 0.3, 0, 0.5 - i * 0.16, stone, trim, 0);   // churches-e.ts:156
  // nave front wall beside the tower, with a gable and two aisle doors   // churches-e.ts:157
  k.gable('u', M_UF + 0.05, nc, nh + 0.3, M_EAVE, M_RIDGE, 1);   // churches-e.ts:158
  k.decal(M_UF + 0.05, nc, 1, 0, 0.1, k.disc(0, M_EAVE + 1.2, 1.3), glass);   // churches-e.ts:159
}

// churches-e.ts:171
inline void saintGermainDeCharonne(MeshBuilder& out, const Fit& fit) {
  using namespace churches_e_ts;
  const enframe::Frame F = enframe::registerRing(C_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // churches-e.ts:172
  const Rgb stone = hex(C_STONE), trim = hex(C_TRIM), tile = hex(C_TILE), tile2 = hex(C_TILE2), door = hex(C_DOOR), glass = hex(C_GLASS);   // churches-e.ts:173
  const ChurchKit k(C_AXIS, T, tile, stone, trim, 12, 0.4, 0.2);   // churches-e.ts:174
  const WinFn win = winK(k, 'r', trim, glass);   // churches-e.ts:176
  const double nc = (C_NU0 + C_NU1) / 2, nh = (C_NU1 - C_NU0) / 2;   // churches-e.ts:177
  // nave: rubble walls, a steep tiled gable along v, small round windows   // churches-e.ts:178
  k.solid(C_NU0, C_NU1, C_NV0, C_NV1, 0, C_EAVE, stone, std::nullopt, 4);   // churches-e.ts:179
  k.cornice(C_NU0, C_NU1, C_NV0, C_NV1, C_EAVE, 0.4, 0.25);   // churches-e.ts:180
  k.ridge('v', C_NV0, C_NV1, nc, nh + 0.3, C_EAVE, C_RIDGE, 0.5);   // churches-e.ts:181
  k.gable('v', C_NV1 + 0.05, nc, nh + 0.3, C_EAVE, C_RIDGE, 1, stone);   // churches-e.ts:182
  k.gable('v', C_NV0 - 0.05, nc, nh + 0.3, C_EAVE, C_RIDGE, -1, stone);   // churches-e.ts:183
  for (double v = C_NV0 + 4; v < C_NV1 - 2; v += 4.4) { win(C_NU1, v, 1, 0, 0, 2.6, 1.0, 2.8); win(C_NU0 + 0.02, v, -1, 0, 0, 2.6, 1.0, 2.8); }   // churches-e.ts:184
  // south aisle: a low lean-to of tile against the nave   // churches-e.ts:185
  k.solid(C_NU1, C_AU1, C_AV0, C_AV1, 0, C_AEAVE, stone, std::nullopt, 4);   // churches-e.ts:186
  { const EN e = k.en(1, 0); T.poly({k.P(C_NU1, C_AV0 - 0.3, C_ACL), k.P(C_NU1, C_AV1 + 0.3, C_ACL), k.P(C_AU1 + 0.3, C_AV1 + 0.3, C_AEAVE), k.P(C_AU1 + 0.3, C_AV0 - 0.3, C_AEAVE)}, tile2, {e[0], e[1], 0.7}); }   // churches-e.ts:187
  for (double v = C_AV0 + 2.5; v < C_AV1 - 1.5; v += 4) win(C_AU1, v, 1, 0, 0, 1.6, 1.0, 2.6);   // churches-e.ts:188
  // tower: three stages, small slits, a clock, a four-sided tile hip   // churches-e.ts:189
  const double tvc = (C_TV0 + C_TV1) / 2, tuc = (C_TU0 + C_TU1) / 2;   // churches-e.ts:190
  k.solid(C_TU0, C_TU1, C_TV0, C_TV1, 0, C_TH, shade(stone, 0.96), std::nullopt, 3.5);   // churches-e.ts:191
  for (const double y : {5.2, 10.2}) k.solid(C_TU0 - 0.1, C_TU1 + 0.1, C_TV0 - 0.1, C_TV1 + 0.1, y - 0.25, y, trim, trim, 0);   // churches-e.ts:192
  k.cornice(C_TU0, C_TU1, C_TV0, C_TV1, C_TH, 0.5, 0.25);   // churches-e.ts:193
  hip(T, k, C_TU0 - 0.2, C_TU1 + 0.2, C_TV0 - 0.2, C_TV1 + 0.2, C_TH, C_TROOF, tile, 0.25);   // churches-e.ts:194
  for (const std::array<double, 4>& f : {std::array<double, 4>{C_TU1, tvc, 1, 0}, std::array<double, 4>{tuc, C_TV0, 0, -1}, std::array<double, 4>{tuc, C_TV1, 0, 1}, std::array<double, 4>{C_TU0, tvc, -1, 0}}) {   // churches-e.ts:195
    const double u = f[0], v = f[1], nu = f[2], nv = f[3];
    win(u, v, nu, nv, 0, 11.2, 0.9, 3.3);   // churches-e.ts:196
    k.decal(u, v, nu, nv, 0.06, {{-0.7, 6.4}, {0.7, 6.4}, {0.7, 7.8}, {-0.7, 7.8}}, trim);   // churches-e.ts:197
  }
  k.decal(C_TU1, tvc, 1, 0, 0.1, {{-0.5, 6.6}, {0.5, 6.6}, {0.5, 7.6}, {-0.5, 7.6}}, hex("#e8e2cc"));   // churches-e.ts:199
  // the classical portal against the tower's south face, a red double door under a triangular pediment, on a flight of steps   // churches-e.ts:200
  const double pu = C_TU1;   // churches-e.ts:201
  k.decal(pu, tvc, 1, 0, 0.06, k.round(0, 0, 3.2, 4.8), shade(trim, 0.9));   // churches-e.ts:202
  k.decal(pu, tvc, 1, 0, 0.12, k.round(0, 0, 2.5, 4.2), door);   // churches-e.ts:203
  k.solid(pu - 0.1, pu + 0.5, tvc - 2.2, tvc - 1.7, 0, 5, trim, trim, 0.5); k.solid(pu - 0.1, pu + 0.5, tvc + 1.7, tvc + 2.2, 0, 5, trim, trim, 0.5);   // churches-e.ts:204
  { const EN e = k.en(1, 0); T.poly({k.P(pu + 0.55, tvc - 2.5, 5), k.P(pu + 0.55, tvc + 2.5, 5), k.P(pu + 0.55, tvc, 6.4)}, trim, {e[0], e[1], 0}); }   // churches-e.ts:205
  for (int i = 0; i < 7; i++) k.solid(pu + 0.3 + i * 0.5, pu + 0.8 + i * 0.5, tvc - 3.2 - i * 0.25, tvc + 3.2 + i * 0.25, 0, 0.9 - i * 0.12, stone, trim, 0);   // churches-e.ts:206
}

// churches-e.ts:224
inline void saintAnneButteAuxCailles(MeshBuilder& out, const Fit& fit) {
  using namespace churches_e_ts;
  const enframe::Frame F = enframe::registerRing(A_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // churches-e.ts:225
  const Rgb stone = hex(A_STONE), trim = hex(A_TRIM), lead = hex(A_LEAD), glass = hex(A_GLASS), dark = hex(A_DARK), door = hex(A_DOOR);   // churches-e.ts:226
  const ChurchKit k(A_AXIS, T, lead, stone, trim, 16, 0.5, 0.3);   // churches-e.ts:227
  const WinFn win = winK(k, 'r', trim, glass);   // churches-e.ts:229
  const double V0 = A_VC - A_NH, V1 = A_VC + A_NH;   // churches-e.ts:230
  // aisles and chapels: lean-to roofs of lead   // churches-e.ts:231
  for (int s : {-1, 1}) {   // churches-e.ts:232
    const double vi = s > 0 ? V1 : V0, vA = vi + s * A_AW, vC = vA + s * A_CW;   // churches-e.ts:233
    k.solid(A_TR_U1, A_UF - 2, std::min(vi, vA), std::max(vi, vA), 0, A_AISLE_H, stone, std::nullopt, 3);   // churches-e.ts:234
    { const EN e = k.en(0, s); T.poly({k.P(A_TR_U1, vA + s * 0.3, A_AISLE_H), k.P(A_UF - 2, vA + s * 0.3, A_AISLE_H), k.P(A_UF - 2, vi, A_AISLE_H + 2.4), k.P(A_TR_U1, vi, A_AISLE_H + 2.4)}, lead, {e[0], e[1], 0.8}); }   // churches-e.ts:235
    k.solid(A_TR_U1 + 2, A_UF - 8, std::min(vA, vC), std::max(vA, vC), 0, A_CHAP_H, stone, trim, 3);   // churches-e.ts:236
    for (double u = A_TR_U1 + 5; u < A_UF - 10; u += 4.8) win(u, vC, 0, s, 0, 3, 1.5, 5.4);   // churches-e.ts:237
    for (double u = A_TR_U1 + 3; u < A_UF - 4; u += 4.2) win(u, vA, 0, s, 0, 7.4, 1.2, 5.6);   // churches-e.ts:238
  }
  // nave   // churches-e.ts:240
  k.solid(A_U0, A_UF - 0.2, V0, V1, 0, A_EAVE, stone, std::nullopt, 3);   // churches-e.ts:241
  k.cornice(A_U0, A_UF - 0.2, V0, V1, A_EAVE, 0.7, 0.35);   // churches-e.ts:242
  k.ridge('u', A_U0, A_UF - 0.4, A_VC, A_NH + 0.4, A_EAVE, A_RIDGE, 0.5);   // churches-e.ts:243
  for (double u = A_U0 + 3; u < A_UF - 2; u += 4.2) if (u < A_TR_U0 - 1.5 || u > A_TR_U1 + 1.5) for (const std::array<double, 2>& vs : {std::array<double, 2>{V0, -1}, std::array<double, 2>{V1, 1}}) win(u, vs[0], 0, vs[1], 0, 18.6, 1.5, 4.8);   // churches-e.ts:244
  // transept   // churches-e.ts:245
  k.solid(A_TR_U0, A_TR_U1, A_TR_V0, A_TR_V1, 0, A_TR_EAVE, stone, std::nullopt, 3);   // churches-e.ts:246
  k.cornice(A_TR_U0, A_TR_U1, A_TR_V0, A_TR_V1, A_TR_EAVE, 0.7, 0.35);   // churches-e.ts:247
  const double tuc = (A_TR_U0 + A_TR_U1) / 2, thu = (A_TR_U1 - A_TR_U0) / 2;   // churches-e.ts:248 (tvc unused)
  k.ridge('v', A_TR_V0, A_TR_V1, tuc, thu + 0.3, A_TR_EAVE, A_TR_RIDGE, 0.5);   // churches-e.ts:249
  for (const std::array<double, 2>& vs : {std::array<double, 2>{A_TR_V0, -1}, std::array<double, 2>{A_TR_V1, 1}}) {   // churches-e.ts:250
    const double v = vs[0], s = vs[1];
    k.gable('v', v + s * 0.05, tuc, thu + 0.3, A_TR_EAVE, A_TR_RIDGE, int(s), stone);   // churches-e.ts:251
    win(tuc, v + s * 0.05, 0, s, 0, 8, 1.6, 8); win(tuc, v + s * 0.05, 0, s, -3.4, 8, 1.2, 6.5); win(tuc, v + s * 0.05, 0, s, 3.4, 8, 1.2, 6.5);   // churches-e.ts:252
    k.decal(tuc, v + s * 0.05, 0, s, 0.08, k.disc(0, A_TR_EAVE + 0.4, 1.0), glass);   // churches-e.ts:253
  }
  // apse   // churches-e.ts:256
  lathe(T, k, A_U0, A_VC, {{A_NH - 0.5, 0}, {A_NH - 0.5, 17.5}, {A_NH + 0.3, 17.5}, {A_NH + 0.3, 18.2}, {0, 23.5}}, 10, stone, PI / 2 + 0.16, 0);   // churches-e.ts:257
  // the crossing dome: a drum with windows, a ribbed lead dome, a lantern   // churches-e.ts:258
  lathe(T, k, A_DU, A_VC, {{A_DR, A_DOME_Z - 0.5}, {A_DR, A_DOME_Z + 5}, {A_DR + 0.35, A_DOME_Z + 5}, {A_DR + 0.35, A_DOME_Z + 5.7}}, 16, stone, 0, 0.03);   // churches-e.ts:259
  lathe(T, k, A_DU, A_VC, {{A_DR - 0.3, A_DOME_Z + 5.7}, {A_DR - 0.5, A_DOME_Z + 7.5}, {A_DR - 2, A_DOME_Z + 10.2}, {A_DR - 4, A_DOME_Z + 12.2}, {A_DR - 5.9, A_DOME_Z + 13.2}, {1.4, A_DOME_Z + 14.2}}, 16, lead, 0, 0.04);   // churches-e.ts:260
  lathe(T, k, A_DU, A_VC, {{1.5, A_DOME_Z + 14.2}, {1.5, A_DOME_Z + 17}, {1.8, A_DOME_Z + 17.1}, {0, A_DOME_Z + 20.4}}, 8, lead, 0, 0.0);   // churches-e.ts:261
  for (int i = 0; i < 8; i++) {   // churches-e.ts:262
    const double a = ((i + 0.5) / 8) * PI * 2;   // churches-e.ts:263
    k.decal(A_DU + (A_DR + 0.4) * jsCos(a), A_VC + (A_DR + 0.4) * jsSin(a), jsCos(a), jsSin(a), 0.05, k.round(0, A_DOME_Z + 0.8, 1.5, 3.8), glass);   // churches-e.ts:264
  }
  // front: an arcaded porch, a blind-arcade frieze, a rose window and two towers with scaled caps   // churches-e.ts:266
  const double FU = A_UF, fvc = A_VC + 0.5;   // churches-e.ts:267
  const double FV0 = A_VC - A_TW_OFF - A_TW_HV, FV1 = A_VC + A_TW_OFF + A_TW_HV;   // churches-e.ts:268
  k.solid(FU - 5.2, FU + 0.3, FV0, FV1, 0, 13.4, stone, std::nullopt, 3);   // churches-e.ts:269
  k.cornice(FU - 5.2, FU + 0.3, FV0, FV1, 13.4, 0.7, 0.35);   // churches-e.ts:270
  for (int i = -5; i <= 5; i++) {   // churches-e.ts:271 arcade of the porch
    const double t = A_VC - fvc + i * 2.2;   // churches-e.ts:272
    if (std::fabs(t) < 3.2) continue;   // churches-e.ts:273
    k.decal(FU + 0.3, fvc, 1, 0, 0.04, k.round(i * 2.2, 0.4, 1.6, 4.8), shade(trim, 0.92)); k.decal(FU + 0.3, fvc, 1, 0, 0.09, k.round(i * 2.2, 0.4, 1.2, 4.4), dark);   // churches-e.ts:274
  }
  // the projecting gabled central portal   // churches-e.ts:276
  k.solid(FU + 0.2, FU + 2.6, fvc - 3.4, fvc + 3.4, 0, 8.8, shade(stone, 1.02), trim, 1.4);   // churches-e.ts:277
  { const EN e = k.en(1, 0); T.poly({k.P(FU + 2.7, fvc - 3.9, 8.8), k.P(FU + 2.7, fvc + 3.9, 8.8), k.P(FU + 2.7, fvc, 12)}, trim, {e[0], e[1], 0}); }   // churches-e.ts:278
  k.solid(FU + 0.2, FU + 2.8, fvc - 3.9, fvc + 3.9, 8.6, 8.9, trim, trim, 0);   // churches-e.ts:279
  k.decal(FU + 2.62, fvc, 1, 0, 0.04, k.round(0, 0, 4.6, 7.2), shade(trim, 0.88));   // churches-e.ts:280
  k.decal(FU + 2.62, fvc, 1, 0, 0.09, k.round(0, 0, 3.6, 6.4), dark);   // churches-e.ts:281
  k.decal(FU + 2.62, fvc, 1, 0, 0.13, k.round(0, 0, 2.2, 4.2), door);   // churches-e.ts:282
  for (int s : {-1, 1}) k.solid(FU + 0.5, FU + 2.6, fvc + s * 3.4 - 0.35, fvc + s * 3.4 + 0.35, 0, 7.8, trim, trim, 0.4);   // churches-e.ts:283
  // frieze of small round arches above the porch   // churches-e.ts:284
  for (int i = -6; i <= 6; i++) k.decal(FU - 0.02, fvc, 1, 0, 0.05, k.round(i * 1.65, 14.2, 1.0, 2.0), shade(stone, 0.8));   // churches-e.ts:285
  // central gable front above the porch: wall, rose, pediment   // churches-e.ts:286
  k.solid(FU - 4.2, FU + 0.1, A_VC - A_TW_OFF + A_TW_HV, A_VC + A_TW_OFF - A_TW_HV, 13.4, 24.6, stone, std::nullopt, 2.4);   // churches-e.ts:287
  k.gable('u', FU + 0.12, A_VC, A_TW_OFF - A_TW_HV + 0.4, 24.6, 28.8, 1, stone);   // churches-e.ts:288
  k.decal(FU + 0.12, A_VC, 1, 0, 0.05, k.disc(0, 19.6, 3.0), trim); k.decal(FU + 0.12, A_VC, 1, 0, 0.09, k.disc(0, 19.6, 2.5), glass); k.decal(FU + 0.12, A_VC, 1, 0, 0.13, k.disc(0, 19.6, 0.9), trim);   // churches-e.ts:289
  // towers   // churches-e.ts:290
  for (int s : {-1, 1}) {   // churches-e.ts:291
    const double tv = A_VC + s * A_TW_OFF, v0 = tv - A_TW_HV, v1 = tv + A_TW_HV;   // churches-e.ts:292
    k.solid(A_TW_U0, A_TW_U1 + 0.1, v0, v1, 12, A_SH_H, stone, std::nullopt, 2.4);   // churches-e.ts:293
    for (const double y : {20.0, 31.2}) k.solid(A_TW_U0 - 0.15, A_TW_U1 + 0.25, v0 - 0.15, v1 + 0.15, y - 0.35, y, trim, trim, 0);   // churches-e.ts:294
    k.cornice(A_TW_U0, A_TW_U1 + 0.1, v0, v1, A_SH_H, 0.8, 0.35);   // churches-e.ts:295
    for (const double d : {-1.3, 1.3}) { k.decal(A_TW_U1 + 0.1, tv, 1, 0, 0.05, k.round(d, 17.4, 1.5, 9.4), shade(trim, 0.9)); k.decal(A_TW_U1 + 0.1, tv, 1, 0, 0.09, k.round(d, 17.6, 1.1, 9), dark); }   // churches-e.ts:296
    for (const std::array<double, 4>& f : {std::array<double, 4>{A_TW_U0, tv, -1, 0}, std::array<double, 4>{(A_TW_U0 + A_TW_U1) / 2, v0, 0, -1}, std::array<double, 4>{(A_TW_U0 + A_TW_U1) / 2, v1, 0, 1}}) {   // churches-e.ts:297
      const double u = f[0], v = f[1], nu = f[2], nv = f[3];
      for (const double d : {-1.3, 1.3}) { k.decal(u, v, nu, nv, 0.05, k.round(d, 17.4, 1.5, 9.4), shade(trim, 0.9)); k.decal(u, v, nu, nv, 0.09, k.round(d, 17.6, 1.1, 9), dark); }   // churches-e.ts:298
    }
    // corner pinnacles, an octagonal open belfry and a scaled lead cap with a lantern   // churches-e.ts:299
    for (const std::array<double, 2>& dd : {std::array<double, 2>{0.5, 0.5}, std::array<double, 2>{A_TW_U1 - A_TW_U0 - 0.5, 0.5}, std::array<double, 2>{0.5, 2 * A_TW_HV - 0.5}, std::array<double, 2>{A_TW_U1 - A_TW_U0 - 0.5, 2 * A_TW_HV - 0.5}}) {   // churches-e.ts:300
      const double du = dd[0], dv = dd[1];
      const double pu = A_TW_U0 + du, pv = v0 + dv;   // churches-e.ts:301
      k.solid(pu - 0.4, pu + 0.4, pv - 0.4, pv + 0.4, A_SH_H, A_SH_H + 2.2, stone, trim, 0.5);   // churches-e.ts:302
      lathe(T, k, pu, pv, {{0.45, A_SH_H + 2.2}, {0, A_SH_H + 3.8}}, 4, lead, 0.78, 0);   // churches-e.ts:303
    }
    const double bu = (A_TW_U0 + A_TW_U1) / 2;   // churches-e.ts:305
    lathe(T, k, bu, tv, {{3.1, A_SH_H}, {3.1, A_BEL_H - 0.4}, {3.5, A_BEL_H - 0.4}, {3.5, A_BEL_H}}, 8, shade(stone, 1.02), 0.3927, 0.02);   // churches-e.ts:306
    for (int i = 0; i < 8; i++) {   // churches-e.ts:307
      const double a = 0.3927 + ((i + 0.5) / 8) * PI * 2;   // churches-e.ts:308
      k.decal(bu + 3.15 * jsCos(a), tv + 3.15 * jsSin(a), jsCos(a), jsSin(a), 0.05, k.round(0, A_SH_H + 0.8, 1.4, 5.2), dark);   // churches-e.ts:309
    }
    lathe(T, k, bu, tv, {{3.6, A_BEL_H}, {3.5, A_BEL_H + 1.4}, {2.7, A_BEL_H + 3.2}, {1.8, A_BEL_H + 5.2}, {1.1, A_BEL_H + 7.2}, {0.9, A_CAP_H - 0.8}}, 8, lead, 0.3927, 0.06);   // churches-e.ts:311
    lathe(T, k, bu, tv, {{0.9, A_CAP_H - 0.8}, {0.9, A_CAP_H}, {0.3, A_CAP_H + 1.4}}, 6, shade(trim, 0.9), 0, 0);   // churches-e.ts:312
  }
}

// churches-e.ts:329
inline void saintMarguerite(MeshBuilder& out, const Fit& fit) {
  using namespace churches_e_ts;
  const enframe::Frame F = enframe::registerRing(G_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // churches-e.ts:330
  const Rgb wall = hex(G_WALL), trim = hex(G_TRIM), slate = hex(G_SLATE), roof = hex(G_ROOF), glass = hex(G_GLASS), dark = hex(G_DARK), stone = hex(G_STONE);   // churches-e.ts:331
  const ChurchKit k(G_AXIS, T, roof, wall, trim, 12, 0.45, 0.25);   // churches-e.ts:332
  const double nc = (G_NV0 + G_NV1) / 2, nh = (G_NV1 - G_NV0) / 2;   // churches-e.ts:334
  // the church: a low white block, the nave under one gable, the aisles under flat slate roofs   // churches-e.ts:335
  k.solid(G_UB, G_UF, G_V0, G_V1, 0, G_AEAVE, wall, std::nullopt, 2.6);   // churches-e.ts:336
  k.solid(G_UB, G_UF, G_NV0, G_NV1, G_AEAVE - 0.5, G_EAVE, wall, std::nullopt, 2.6);   // churches-e.ts:337
  k.cornice(G_UB, G_UF, G_NV0, G_NV1, G_EAVE, 0.45, 0.3);   // churches-e.ts:338
  for (int s : {-1, 1}) {   // churches-e.ts:339
    const double vo = s > 0 ? G_V1 : G_V0, vi = s > 0 ? G_NV1 : G_NV0;   // churches-e.ts:340
    { const EN e = k.en(0, s); T.poly({k.P(G_UB, vo + s * 0.25, G_AEAVE), k.P(G_UF, vo + s * 0.25, G_AEAVE), k.P(G_UF, vi, G_AEAVE + 1.3), k.P(G_UB, vi, G_AEAVE + 1.3)}, slate, {e[0], e[1], 0.8}); }   // churches-e.ts:341
    k.cornice(G_UB, G_UF, s > 0 ? vo - 0.1 : vo, s > 0 ? vo : vo + 0.1, G_AEAVE, 0.4, 0.2);   // churches-e.ts:342
    for (double u = G_UB + 4; u < G_UF - 3; u += 5) { k.decal(u, vo, 0, s, 0.05, k.round(0, 3.0, 1.5, 3.4), shade(trim, 0.95)); k.decal(u, vo, 0, s, 0.09, k.round(0, 3.2, 1.1, 3), glass); }   // churches-e.ts:343
  }
  k.ridge('u', G_UB, G_UF - 0.1, nc, nh + 0.4, G_EAVE, G_RIDGE, 0.4);   // churches-e.ts:345
  // the front: a Greek pediment on pilasters, a round door, oculi in the flanks   // churches-e.ts:346
  const double fvc = nc;   // churches-e.ts:347
  k.gable('u', G_UF + 0.05, nc, nh + 0.5, G_EAVE, G_RIDGE + 0.5, 1, stone);   // churches-e.ts:348
  k.solid(G_UF - 0.1, G_UF + 0.4, G_V0, G_V1, 0, G_AEAVE + 0.6, shade(wall, 1.02), std::nullopt, 2.6);   // churches-e.ts:349
  k.solid(G_UF - 0.1, G_UF + 0.4, G_NV0, G_NV1, G_AEAVE, G_EAVE + 0.1, shade(wall, 1.02), std::nullopt, 2.6);   // churches-e.ts:350
  for (const double v : {G_V0 + 0.7, G_NV0, G_NV1, G_V1 - 0.7}) k.solid(G_UF - 0.1, G_UF + 0.6, v - 0.45, v + 0.45, 0, G_EAVE, trim, trim, 0.4);   // churches-e.ts:351
  k.solid(G_UF - 0.2, G_UF + 0.7, G_NV0 - 0.6, G_NV1 + 0.6, G_EAVE, G_EAVE + 0.55, trim, trim, 0);   // churches-e.ts:352
  k.decal(G_UF + 0.4, fvc, 1, 0, 0.05, k.round(0, 0, 3.0, 5.2), shade(trim, 0.88)); k.decal(G_UF + 0.4, fvc, 1, 0, 0.1, k.round(0, 0, 2.2, 4.6), hex("#4a3b2e"));   // churches-e.ts:353
  for (int s : {-1, 1}) { const double v = s > 0 ? (G_NV1 + G_V1) / 2 : (G_NV0 + G_V0) / 2; k.decal(G_UF + 0.4, v, 1, 0, 0.06, k.disc(0, 4.6, 0.8), trim); k.decal(G_UF + 0.4, v, 1, 0, 0.1, k.disc(0, 4.6, 0.55), dark); }   // churches-e.ts:354
  k.decal(G_UF + 0.06, fvc, 1, 0, 0.1, k.disc(0, G_EAVE + 1.6, 0.5), dark);   // churches-e.ts:355
  // the presbytery and wings behind: plain white walls, rows of shuttered windows, slate roofs   // churches-e.ts:356
  auto block = [&](double u0, double u1, double v0, double v1, double h, std::optional<double> hr, const std::vector<double>& rows) {   // churches-e.ts:357
    k.solid(u0, u1, v0, v1, 0, h, wall, std::nullopt, 2.6);   // churches-e.ts:358
    k.cornice(u0, u1, v0, v1, h, 0.45, 0.3);   // churches-e.ts:359
    if (hr) hip(T, k, u0, u1, v0, v1, h, *hr, slate, 0.3);   // churches-e.ts:360
    else T.poly({k.P(u0, v0, h + 0.15), k.P(u1, v0, h + 0.15), k.P(u1, v1, h + 0.15), k.P(u0, v1, h + 0.15)}, slate, {0, 0, 1});   // churches-e.ts:361
    for (const std::array<double, 4>& f : {std::array<double, 4>{v0, -1, u0, u1}, std::array<double, 4>{v1, 1, u0, u1}}) {   // churches-e.ts:362
      const double vv = f[0], s = f[1], uu0 = f[2], uu1 = f[3];
      for (double u = uu0 + 2; u < uu1 - 1; u += 3.2) for (const double y : rows) { k.decal(u, vv, 0, s, 0.04, k.round(0, y, 1.1, 2.0), shade(trim, 0.9)); k.decal(u, vv, 0, s, 0.08, k.round(0, y + 0.1, 0.8, 1.8), glass); }   // churches-e.ts:363
    }
  };
  block(G_P_U0, G_UB + 0.2, G_P_V0, G_P_V1, G_P_EAVE, G_P_RIDGE, {3, 6.4, 9.8, 13.2, 16.2});   // churches-e.ts:365
  block(G_W1_U0, G_UB + 0.2, G_W1_V0, G_W1_V1, G_W_H, std::nullopt, {2.6, 6});   // churches-e.ts:366
  block(G_W2_U0, G_W2_U1, G_W2_V0, G_W2_V1, G_W2_H, std::nullopt, {2.6, 6});   // churches-e.ts:367
  // the clock tower: a white base, a slate-clad shaft with a clock and louvres, an open cupola with a cross   // churches-e.ts:368
  const double tu0 = G_TW_U - G_TW_W / 2, tu1 = G_TW_U + G_TW_W / 2, tv0 = G_TW_V - G_TW_W / 2, tv1 = G_TW_V + G_TW_W / 2;   // churches-e.ts:369
  k.solid(tu0, tu1, tv0, tv1, G_P_EAVE - 3, 23.2, wall, std::nullopt, 2);   // churches-e.ts:370
  k.cornice(tu0, tu1, tv0, tv1, 23.2, 0.5, 0.3);   // churches-e.ts:371
  k.solid(tu0 + 0.2, tu1 - 0.2, tv0 + 0.2, tv1 - 0.2, 23.2, G_TW_SH, slate, std::nullopt, 0.5);   // churches-e.ts:372
  k.cornice(tu0 + 0.2, tu1 - 0.2, tv0 + 0.2, tv1 - 0.2, G_TW_SH, 0.7, 0.35);   // churches-e.ts:373
  for (const std::array<double, 4>& f : {std::array<double, 4>{tu1 - 0.2, G_TW_V, 1, 0}, std::array<double, 4>{tu0 + 0.2, G_TW_V, -1, 0}, std::array<double, 4>{G_TW_U, tv0 + 0.2, 0, -1}, std::array<double, 4>{G_TW_U, tv1 - 0.2, 0, 1}}) {   // churches-e.ts:374
    const double u = f[0], v = f[1], nu = f[2], nv = f[3];
    k.decal(u, v, nu, nv, 0.05, k.disc(0, 25.6, 1.0), trim); k.decal(u, v, nu, nv, 0.09, k.disc(0, 25.6, 0.8), hex("#ece6d6"));   // churches-e.ts:375
    for (int i = 0; i < 4; i++) k.decal(u, v, nu, nv, 0.06, rectDec(-0.8, 0.8, 23.9 + i * 0.0 - 0.0 - 0.0, 24.0), dark);   // churches-e.ts:376
  }
  k.solid(G_TW_U - 1.1, G_TW_U + 1.1, G_TW_V - 1.1, G_TW_V + 1.1, G_TW_SH, G_TW_SH + 1.7, wall, trim, 0.4);   // churches-e.ts:378
  for (const std::array<double, 2>& dd : {std::array<double, 2>{-1, -1}, std::array<double, 2>{1, -1}, std::array<double, 2>{-1, 1}, std::array<double, 2>{1, 1}}) { const double du = dd[0], dv = dd[1]; k.solid(G_TW_U + du * 1.0 - 0.15, G_TW_U + du * 1.0 + 0.15, G_TW_V + dv * 1.0 - 0.15, G_TW_V + dv * 1.0 + 0.15, G_TW_SH + 1.7, G_TW_SH + 3.4, trim, trim, 0); }   // churches-e.ts:379
  k.solid(G_TW_U - 1.3, G_TW_U + 1.3, G_TW_V - 1.3, G_TW_V + 1.3, G_TW_SH + 3.4, G_TW_SH + 3.7, slate, slate, 0);   // churches-e.ts:380
  k.solid(G_TW_U - 0.05, G_TW_U + 0.05, G_TW_V - 0.05, G_TW_V + 0.05, G_TW_SH + 3.7, G_TW_TOP + 1.6, dark, dark, 0);   // churches-e.ts:381
  k.solid(G_TW_U - 0.45, G_TW_U + 0.45, G_TW_V - 0.04, G_TW_V + 0.04, G_TW_TOP + 0.6, G_TW_TOP + 0.75, dark, dark, 0);   // churches-e.ts:382
}

}  // namespace geo
