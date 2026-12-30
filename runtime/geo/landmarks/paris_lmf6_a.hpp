// lmF6 batch a: Paris churches (paris/catholic/*.ts). // file.ts:N tags.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_lmf6_common.hpp"

namespace geo {
namespace lmf6 {

namespace conflans_ts {
constexpr double AXIS_DEG = -43;   // chapelle-de-conflans.ts:21
constexpr double U_W = -24.6, U_AP = 19.3;
constexpr double NAVE_V = 8.5;
constexpr double EAVE = 15.2, RIDGE = 18.4;
constexpr double BAY = 4.9;
constexpr double LANCET_Y0 = 3.9, LANCET_H = 8.2, LANCET_W = 2.3, ROUND_Y = 12.9;
constexpr double TR_C = 4.5, TR_HALF = 6.0, TR_V0 = -19.2, TR_V1 = 14.4, TR_EAVE = 11.8, TR_RIDGE = 17.4;
constexpr double PORTAL_Y = 1.8, PORTAL_W = 4.4, PORTAL_H = 7.2, DOOR_W = 2.8, DOOR_H = 3.9, OCULUS_Y = 10.2, OCULUS_R = 1.7;
constexpr double APSE_R = 8.0, APSE_N = 5, APSE_PEAK = 18.6, APSE_EAVE = 14.8;
constexpr double LOW_H = 10.8;
const char* const STONE = "#cfc3a4"; const char* const TRIM = "#ddd2b6"; const char* const ROOF = "#3d4650"; const char* const GLASS = "#232b3b"; const char* const DOOR = "#46301f";
const std::vector<EN> CONFLANS_RING = {{-7.3, -18.3}, {-2.8, -22.4}, {-3.4, -23.1}, {-2.8, -23.6}, {-2.3, -23.0}, {-1.6, -23.6}, {-1.0, -23.0}, {-1.7, -22.4}, {1.8, -18.5}, {2.1, -19.3}, {3.0, -19.9}, {3.7, -20.0}, {4.5, -19.8}, {5.1, -19.2}, {5.6, -19.6}, {5.9, -19.3}, {6.5, -19.8}, {7.1, -19.3}, {6.4, -18.6}, {8.1, -16.7}, {10.0, -18.4}, {9.4, -19.1}, {9.9, -19.5}, {10.4, -19.0}, {11.1, -19.5}, {11.7, -18.8}, {11.0, -18.2}, {12.9, -16.2}, {15.2, -18.2}, {14.9, -19.0}, {15.6, -19.3}, {16.0, -18.3}, {19.0, -18.2}, {19.4, -19.0}, {20.1, -18.5}, {19.7, -17.7}, {21.7, -15.6}, {22.6, -15.9}, {22.9, -15.1}, {22.1, -14.7}, {21.7, -11.7}, {22.6, -11.3}, {22.3, -10.6}, {21.3, -11.0}, {19.3, -9.2}, {21.2, -6.9}, {21.9, -7.6}, {22.4, -6.9}, {21.8, -6.5}, {22.3, -5.7}, {21.7, -5.1}, {21.2, -5.8}, {19.3, -4.1}, {21.1, -2.3}, {21.8, -2.6}, {22.3, -2.1}, {21.7, -1.6}, {22.3, -0.9}, {21.6, -0.4}, {21.0, -1.0}, {19.0, 0.8}, {19.6, 1.5}, {18.8, 2.2}, {18.5, 1.6}, {13.3, 6.1}, {13.7, 6.8}, {13.0, 7.4}, {12.4, 6.7}, {10.3, 8.5}, {10.8, 9.3}, {10.3, 9.8}, {9.7, 9.1}, {9.2, 9.5}, {8.8, 9.0}, {9.3, 8.5}, {7.5, 6.5}, {-11.7, 23.6}, {-22.9, 11.2}, {-8.0, -2.3}, {0.2, -9.6}};
}  // namespace conflans_ts

// chapelle-de-conflans.ts:34
inline void chapelleDeConflans(MeshBuilder& out, const Fit& fit) {
  using namespace conflans_ts;
  const enframe::Frame F = enframe::registerRing(CONFLANS_RING, fit);
  enframe::Tools T = enframe::tools(out, F);   // chapelle-de-conflans.ts:35
  const Rgb stone = hex(STONE), trim = hex(TRIM), roofC = hex(ROOF), glass = hex(GLASS), door = hex(DOOR);   // chapelle-de-conflans.ts:36
  const ChurchKit K(AXIS_DEG, T, roofC, stone, trim, 14, 0.6, 0.25);   // chapelle-de-conflans.ts:37
  auto lancet = [&](double u, double v, double nu, double nv, double t, double y0, double w, double h) {   // chapelle-de-conflans.ts:38
    K.decal(u, v, nu, nv, 0.04, K.pointed(t, y0 - 0.2, w + 0.7, h + 0.45), trim);
    K.decal(u, v, nu, nv, 0.09, K.pointed(t, y0, w, h), glass);
    K.decal(u, v, nu, nv, 0.13, {{t - 0.05, y0}, {t + 0.05, y0}, {t + 0.05, y0 + h * 0.75}, {t - 0.05, y0 + h * 0.75}}, trim);
  };
  auto buttress = [&](double u, double v, double s, double h, double depth = 0.9) {   // chapelle-de-conflans.ts:43
    K.solid(u - 0.4, u + 0.4, s > 0 ? v : v - depth, s > 0 ? v + depth : v, 0, h, shade(stone, 0.97), trim, 2);
    K.solid(u - 0.5, u + 0.5, s > 0 ? v + depth - 0.4 : v - depth, s > 0 ? v + depth : v - depth + 0.4, h - 0.1, h + 1.3, trim, trim, 0);
  };

  // nave   // chapelle-de-conflans.ts:49
  K.solid(U_W, U_AP, -NAVE_V, NAVE_V, 0, EAVE, stone, std::nullopt, 3);
  K.cornice(U_W, U_AP, -NAVE_V, NAVE_V, EAVE, 0.6, 0.3);
  K.ridge('u', U_W, U_AP, 0, NAVE_V + 0.3, EAVE, RIDGE, 0.2);
  K.gable('u', U_W, 0, NAVE_V + 0.3, EAVE, RIDGE, -1);
  const double nb = jsRound((U_AP - U_W) / BAY), bl = (U_AP - U_W) / nb;   // chapelle-de-conflans.ts:54
  for (int i = 0; i <= nb; i++) for (int s : {-1, 1}) {   // chapelle-de-conflans.ts:55
    const double u = U_W + i * bl;
    if (u > TR_C - TR_HALF - 1.2 && u < TR_C + TR_HALF + 1.2) continue;
    if (i > 0 && i < nb) buttress(u, s * NAVE_V, s, EAVE - 1.5);
  }
  for (int i = 0; i < nb; i++) {   // chapelle-de-conflans.ts:60
    const double u = U_W + (i + 0.5) * bl;
    if (u > TR_C - TR_HALF - 1.2 && u < TR_C + TR_HALF + 1.2) continue;
    for (int s : {-1, 1}) {
      lancet(u, s * NAVE_V, 0, s, 0, LANCET_Y0, LANCET_W, LANCET_H);
      K.decal(u, s * NAVE_V, 0, s, 0.05, {{-0.8, ROUND_Y}, {0.8, ROUND_Y}, {0.8, ROUND_Y + 1.5}, {-0.8, ROUND_Y + 1.5}}, trim);
      K.decal(u, s * NAVE_V, 0, s, 0.1, {{-0.6, ROUND_Y + 0.2}, {0.6, ROUND_Y + 0.2}, {0.6, ROUND_Y + 1.3}, {-0.6, ROUND_Y + 1.3}}, glass);
    }
  }

  // transept   // chapelle-de-conflans.ts:70
  const double t0 = TR_C - TR_HALF, t1 = TR_C + TR_HALF;
  K.solid(t0, t1, TR_V0, TR_V1, 0, TR_EAVE, stone, std::nullopt, 3);
  K.cornice(t0, t1, TR_V0, TR_V1, TR_EAVE, 0.55, 0.25);
  K.ridge('v', TR_V0, TR_V1, TR_C, TR_HALF + 0.3, TR_EAVE, TR_RIDGE, 0.2);
  for (int s : {-1, 1}) {   // chapelle-de-conflans.ts:75
    const double v = s < 0 ? TR_V0 : TR_V1;
    K.gable('v', v, TR_C, TR_HALF + 0.3, TR_EAVE, TR_RIDGE, s);
    for (double e : {t0, t1}) { buttress(e, v, s, TR_EAVE - 0.8, 0.9); K.solid(e - 0.5, e + 0.5, s < 0 ? v - 0.9 : v, s < 0 ? v : v + 0.9, TR_EAVE + 0.5, TR_EAVE + 2.0, trim, trim, 0); }
  }
  const double pv = TR_V0;   // chapelle-de-conflans.ts:80
  K.decal(TR_C, pv, 0, -1, 0.05, K.pointed(0, PORTAL_Y, PORTAL_W + 1.0, PORTAL_H + 0.8), trim);
  K.decal(TR_C, pv, 0, -1, 0.1, K.pointed(0, PORTAL_Y, PORTAL_W, PORTAL_H), shade(stone, 0.9));
  K.decal(TR_C, pv, 0, -1, 0.15, K.pointed(0, PORTAL_Y + DOOR_H, DOOR_W + 0.3, PORTAL_H - DOOR_H - 0.5), trim);
  K.decal(TR_C, pv, 0, -1, 0.18, {{-DOOR_W / 2, PORTAL_Y}, {DOOR_W / 2, PORTAL_Y}, {DOOR_W / 2, PORTAL_Y + DOOR_H}, {-DOOR_W / 2, PORTAL_Y + DOOR_H}}, door);
  for (double t : {-1.9, -1.55, 1.55, 1.9}) K.decal(TR_C, pv, 0, -1, 0.2, {{t - 0.08, PORTAL_Y}, {t + 0.08, PORTAL_Y}, {t + 0.08, PORTAL_Y + DOOR_H + 0.4}, {t - 0.08, PORTAL_Y + DOOR_H + 0.4}}, trim);
  K.decal(TR_C, pv, 0, -1, 0.06, K.disc(0, OCULUS_Y, OCULUS_R + 0.35), trim); K.decal(TR_C, pv, 0, -1, 0.1, K.disc(0, OCULUS_Y, OCULUS_R), glass);
  for (int k = 0; k < 8; k++) K.solid(TR_C - 3.4 + k * 0.1, TR_C + 3.4 - k * 0.1, pv - 0.4 - k * 0.3, pv - 0.1 - (k - 1) * 0.3 + (k == 0 ? 0.3 : 0), 0, PORTAL_Y - k * 0.2, shade(stone, 0.93), shade(stone, 0.88), 0);   // chapelle-de-conflans.ts:88
  lancet(TR_C - 3.7, pv, 0, -1, 0, 5.2, 0.7, 2.4);
  lancet(TR_C - 1.6, TR_V1, 0, 1, 0, 5.2, 1.5, 6.4); lancet(TR_C + 1.6, TR_V1, 0, 1, 0, 5.2, 1.5, 6.4);   // chapelle-de-conflans.ts:91
  K.decal(TR_C, TR_V1, 0, 1, 0.06, K.disc(0, 12.2, 1.4), trim); K.decal(TR_C, TR_V1, 0, 1, 0.1, K.disc(0, 12.2, 1.1), glass);

  // low chapels   // chapelle-de-conflans.ts:96
  auto low = [&](double u0, double u1, double v0, double v1, double s) {
    K.solid(u0, u1, v0, v1, 0, LOW_H, stone, std::nullopt, 3);
    K.cornice(u0, u1, v0, v1, LOW_H, 0.45, 0.2);
    T.poly({K.P(u0, s > 0 ? v0 : v1, LOW_H + 0.1), K.P(u1, s > 0 ? v0 : v1, LOW_H + 0.1), K.P(u1, s > 0 ? v1 : v0, LOW_H + 0.9), K.P(u0, s > 0 ? v1 : v0, LOW_H + 0.9)}, roofC, {0, 0, 1});
    for (double u = u0 + 2.2; u < u1 - 1; u += 3.4) lancet(u, s > 0 ? v1 : v0, 0, s, 0, 3.6, 1.4, 4.8);
  };
  low(t1, U_AP, NAVE_V, NAVE_V + 5.0, 1);   // chapelle-de-conflans.ts:102
  low(t1, U_AP - 3.5, -NAVE_V - 4.4, -NAVE_V, -1);
  low(t1, t1 + 4.6, TR_V0, -NAVE_V - 4.4, -1);

  // apse   // chapelle-de-conflans.ts:107
  const double Rc = APSE_R / jsCos(catholic_ts::PI / (2 * APSE_N));
  auto aq = [&](double k, double r) -> EN { const double a = -catholic_ts::PI / 2 + (k / APSE_N) * catholic_ts::PI; return {U_AP + r * jsCos(a), r * jsSin(a)}; };
  std::vector<EN> apse = {{U_AP, NAVE_V}, {U_AP, -NAVE_V}};
  for (int k = 0; k <= APSE_N; k++) apse.insert(apse.begin(), aq(k, Rc));
  { std::vector<EN> m; for (const EN& p : apse) m.push_back(K.en(p[0], p[1])); T.prism(m, 0, APSE_EAVE, stone, std::nullopt, 3); }   // chapelle-de-conflans.ts:111
  for (int k = 0; k < APSE_N; k++) {   // chapelle-de-conflans.ts:112
    const EN a = aq(k, Rc + 0.3), b = aq(k + 1, Rc + 0.3);
    const double mid = -catholic_ts::PI / 2 + ((k + 0.5) / APSE_N) * catholic_ts::PI;
    T.poly({K.P(a[0], a[1], APSE_EAVE - 0.1), K.P(b[0], b[1], APSE_EAVE - 0.1), K.P(U_AP, 0, APSE_PEAK)}, roofC, hn(K.en(jsCos(mid), jsSin(mid)), 0.8));
    const double cu = U_AP + Rc * jsCos(mid) * jsCos(catholic_ts::PI / (2 * APSE_N)), cv = Rc * jsSin(mid) * jsCos(catholic_ts::PI / (2 * APSE_N));
    lancet(cu, cv, jsCos(mid), jsSin(mid), 0, 3.9, 2.4, 8.4);
    const EN pa = aq(k, Rc + 0.1);
    buttress(pa[0], pa[1], 1, APSE_EAVE - 1.2, 0.0);
  }
  { const EN pa = aq(APSE_N, Rc + 0.1); buttress(pa[0], pa[1], 1, APSE_EAVE - 1.2, 0.0); }   // chapelle-de-conflans.ts:121
  K.solid(U_AP - 0.07, U_AP + 0.07, -0.07, 0.07, APSE_PEAK, APSE_PEAK + 2.4, trim, trim, 0);   // chapelle-de-conflans.ts:123
  K.solid(U_AP - 0.07, U_AP + 0.07, -0.55, 0.55, APSE_PEAK + 1.5, APSE_PEAK + 1.65, trim, trim, 0);
}

namespace saintsauveur_ts {
// chapelle-saint-sauveur.ts:18
// ── tunables (metres, church frame) ────────────────────────────────────────────────────────────────────────────
constexpr double AXIS_DEG = -47;          // the nave's direction (tower toward the apse), degrees anticlockwise from east
constexpr double NAVE_U0 = -25; constexpr double NAVE_U1 = 11;              // nave and aisle block
constexpr double AIS_V0 = -6.4; constexpr double AIS_V1 = 7.4;              // outer aisle walls
constexpr double NV0 = -3.2; constexpr double NV1 = 4.2;                    // nave (clerestory) walls
constexpr double AIS_EAVE = 8.5; constexpr double AIS_TOP = 13.2; constexpr double NAVE_EAVE = 14.5; constexpr double NAVE_RIDGE = 18.5;
constexpr double TR_U0 = 11.2; constexpr double TR_U1 = 21; constexpr double TR_V0 = -9.6; constexpr double TR_V1 = 9.8; constexpr double TR_EAVE = 13.5; constexpr double TR_RIDGE = 18;
constexpr double CH_U1 = 25.2; constexpr double CH_V0 = -4.7; constexpr double CH_V1 = 4.8; constexpr double CH_EAVE = 12.5; constexpr double CH_RIDGE = 17; constexpr double APSE_TIP = 29.5; constexpr double APSE_HALF = 1.8;
constexpr double TW_U0 = -26.4; constexpr double TW_U1 = -20.2; constexpr double TW_V0 = -2.8; constexpr double TW_V1 = 3.8; constexpr double TW_H = 25; constexpr double SPIRE_TIP = 34;
constexpr double BAY = 3.7; constexpr double PIL_W = 0.55;
const char* const WALL = "#e6dabb"; const char* const TRIM = "#efe6cf"; const char* const ROOF = "#4a5058"; const char* const GLASS = "#323a4e"; const char* const DOOR = "#5a3a2a"; const char* const DARK = "#26272c";
const std::vector<EN> RING = {{8.4, -21.4}, {11.1, -18.7}, {13.9, -21.5}, {14.5, -22.1}, {18.2, -22.2}, {18.8, -22.8}, {19.3, -22.4}, {18.7, -21.7}, {20.5, -20.1}, {21.5, -20.3}, {21, -19.7}, {21.3, -15.9}, {22, -15.3}, {20.7, -15.3}, {17.8, -12.1}, {20.4, -9.7}, {21.5, -8.7}, {14.7, -1.1}, {12.7, -2.9}, {10.2, -0.2}, {7.5, 2.7}, {5, 5.5}, {2.5, 8.2}, {-0.2, 11.1}, {-2.8, 13.9}, {-5.4, 16.7}, {-11.6, 23.3}, {-13.3, 21.8}, {-17.6, 19.7}, {-20.4, 15.8}, {-21.9, 14.1}, {-16.1, 7.7}, {-13.5, 5}, {-10.9, 2.1}, {-8.2, -0.7}, {-5.6, -3.4}, {-3.1, -6}, {-0.5, -8.7}, {3.2, -12.4}, {-0.6, -16.1}, {6.4, -23.3}};
}  // namespace saintsauveur_ts

// chapelle-saint-sauveur.ts:33
inline void chapelleSaintSauveur(MeshBuilder& out, const Fit& fit) {
  using namespace saintsauveur_ts;
  const enframe::Frame F = enframe::registerRing(RING, fit);
  enframe::Tools T = enframe::tools(out, F);   // chapelle-saint-sauveur.ts:34
  const Rgb wall = hex(WALL), trim = hex(TRIM), roofC = hex(ROOF), glass = hex(GLASS), door = hex(DOOR), dark = hex(DARK);   // chapelle-saint-sauveur.ts:35
  const ChurchKit K(AXIS_DEG, T, roofC, wall, trim, 14, 0.5, 0.25);   // chapelle-saint-sauveur.ts:36
  auto win = [&](double u, double v, double nu, double nv, double t, double y0, double w, double h) {   // chapelle-saint-sauveur.ts:37
    K.decal(u, v, nu, nv, 0.04, K.round(t, y0 - 0.15, w + 0.5, h + 0.3), trim);
    K.decal(u, v, nu, nv, 0.09, K.round(t, y0, w, h), glass);
  };
  const double ncv = (NV0 + NV1) / 2, nhalf = (NV1 - NV0) / 2;   // chapelle-saint-sauveur.ts:41

  // aisle block   // chapelle-saint-sauveur.ts:43
  K.solid(NAVE_U0, NAVE_U1, AIS_V0, NV0, 0, AIS_EAVE, wall, std::nullopt, 3);
  K.solid(NAVE_U0, NAVE_U1, NV1, AIS_V1, 0, AIS_EAVE, wall, std::nullopt, 3);
  for (const std::array<double, 3>& a : {std::array<double, 3>{AIS_V0, NV0, -1}, std::array<double, 3>{AIS_V1, NV1, 1}}) {   // chapelle-saint-sauveur.ts:46
    const double vo = a[0], vi = a[1], s = a[2];
    T.poly({K.P(NAVE_U0 - 0.2, vo + s * 0.3, AIS_EAVE - 0.2), K.P(NAVE_U1 + 0.2, vo + s * 0.3, AIS_EAVE - 0.2), K.P(NAVE_U1 + 0.2, vi, AIS_TOP), K.P(NAVE_U0 - 0.2, vi, AIS_TOP)}, roofC, hn(K.en(0, s), 0.8));
  }
  K.cornice(NAVE_U0, NAVE_U1, AIS_V0, AIS_V0 + 0.1, AIS_EAVE, 0.4, 0.2); K.cornice(NAVE_U0, NAVE_U1, AIS_V1 - 0.1, AIS_V1, AIS_EAVE, 0.4, 0.2);   // chapelle-saint-sauveur.ts:48
  // nave clerestory and gable   // chapelle-saint-sauveur.ts:49
  K.solid(NAVE_U0, NAVE_U1, NV0, NV1, AIS_TOP - 0.5, NAVE_EAVE, wall, std::nullopt, 3);
  K.cornice(NAVE_U0, NAVE_U1, NV0, NV1, NAVE_EAVE, 0.5, 0.25);
  K.ridge('u', NAVE_U0, NAVE_U1, ncv, nhalf + 0.05, NAVE_EAVE, NAVE_RIDGE);
  K.gable('v', NAVE_U0 - 0.02, ncv, nhalf, NAVE_EAVE, NAVE_RIDGE, -1, wall);
  const double nb = jsRound((NAVE_U1 - NAVE_U0 - 4) / BAY), bl = (NAVE_U1 - NAVE_U0 - 4) / nb;   // chapelle-saint-sauveur.ts:55
  for (int i = 0; i <= nb; i++) {
    const double u = NAVE_U0 + 2 + i * bl;
    K.solid(u - PIL_W / 2, u + PIL_W / 2, AIS_V0 - 0.3, AIS_V0, 0, AIS_EAVE, shade(wall, 0.96), trim, 1);
    K.solid(u - PIL_W / 2, u + PIL_W / 2, AIS_V1, AIS_V1 + 0.3, 0, AIS_EAVE, shade(wall, 0.96), trim, 1);
  }
  for (int i = 0; i < nb; i++) {   // chapelle-saint-sauveur.ts:61
    const double u = NAVE_U0 + 2 + (i + 0.5) * bl;
    for (int s : {-1, 1}) {
      win(u, s > 0 ? AIS_V1 : AIS_V0, 0, s, 0, 2.2, 1.3, 4.6);
      if (u < NAVE_U1 - 2) win(u, s > 0 ? NV1 : NV0, 0, s, 0, AIS_TOP + 0.3, 1.2, 3.4);
    }
  }
  // transept   // chapelle-saint-sauveur.ts:68
  K.solid(TR_U0, TR_U1, TR_V0, TR_V1, 0, TR_EAVE, wall, std::nullopt, 3);
  K.cornice(TR_U0, TR_U1, TR_V0, TR_V1, TR_EAVE, 0.5, 0.25);
  K.ridge('v', TR_V0, TR_V1, (TR_U0 + TR_U1) / 2, (TR_U1 - TR_U0) / 2 + 0.05, TR_EAVE, TR_RIDGE);
  for (int s : {-1, 1}) {   // chapelle-saint-sauveur.ts:73
    const double v = s > 0 ? TR_V1 : TR_V0, uc = (TR_U0 + TR_U1) / 2;
    K.gable('u', v, uc, (TR_U1 - TR_U0) / 2, TR_EAVE, TR_RIDGE, s, wall);
    win(uc, v, 0, s, 0, 4.2, 1.8, 6.6);
    K.decal(uc, v, 0, s, 0.06, K.disc(0, 15.6, 1.2), trim); K.decal(uc, v, 0, s, 0.1, K.disc(0, 15.6, 0.95), glass);
  }
  // chancel and apse   // chapelle-saint-sauveur.ts:80
  K.solid(TR_U1 - 0.2, CH_U1, CH_V0, CH_V1, 0, CH_EAVE, wall, std::nullopt, 3);
  K.cornice(TR_U1 - 0.2, CH_U1, CH_V0, CH_V1, CH_EAVE, 0.45, 0.2);
  K.ridge('u', TR_U1 - 0.2, CH_U1, (CH_V0 + CH_V1) / 2, (CH_V1 - CH_V0) / 2 + 0.05, CH_EAVE, CH_RIDGE, 0.1);
  const double cc = (CH_V0 + CH_V1) / 2;   // chapelle-saint-sauveur.ts:84
  const std::vector<EN> ap = {{CH_U1, CH_V1}, {(CH_U1 + APSE_TIP) / 2 + 0.8, cc + APSE_HALF}, {APSE_TIP, cc + APSE_HALF}, {APSE_TIP, cc - APSE_HALF}, {(CH_U1 + APSE_TIP) / 2 + 0.8, cc - APSE_HALF}, {CH_U1, CH_V0}};
  { std::vector<EN> m; for (const EN& p : ap) m.push_back(K.en(p[0], p[1])); T.prism(m, 0, CH_EAVE, wall, std::nullopt, 3); }   // chapelle-saint-sauveur.ts:86
  const V3 apTop = K.P((CH_U1 + APSE_TIP) / 2 - 0.3, cc, CH_RIDGE);
  for (size_t k = 0; k + 1 < ap.size(); k++) {   // chapelle-saint-sauveur.ts:88
    const EN &a = ap[k], &b = ap[k + 1];
    const double mx = (a[0] + b[0]) / 2 - (CH_U1 + APSE_TIP) / 2, mv = (a[1] + b[1]) / 2 - cc;
    T.poly({K.P(a[0], a[1], CH_EAVE - 0.1), K.P(b[0], b[1], CH_EAVE - 0.1), apTop}, roofC, hn(K.en(mx, mv), 0.8));
    if (k == 1 || k == 3) win((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, mx, mv, 0, 3.2, 1.2, 4.2);
  }
  win(APSE_TIP, cc, 1, 0, 0, 3.2, 1.2, 4.2);   // chapelle-saint-sauveur.ts:93
  // west tower   // chapelle-saint-sauveur.ts:94
  const double tcu = (TW_U0 + TW_U1) / 2, tcv = (TW_V0 + TW_V1) / 2;
  K.solid(TW_U0, TW_U1, TW_V0, TW_V1, 0, TW_H, wall, std::nullopt, 2.4);
  K.cornice(TW_U0, TW_U1, TW_V0, TW_V1, TW_H, 0.7, 0.3);
  K.cornice(TW_U0, TW_U1, TW_V0, TW_V1, 15.5, 0.35, 0.15);
  K.decal(TW_U0, tcv, -1, 0, 0.05, K.round(0, 0, 2.6, 4.6), trim); K.decal(TW_U0, tcv, -1, 0, 0.1, K.round(0, 0, 2.1, 4.1), door);   // chapelle-saint-sauveur.ts:99
  win(TW_U0, tcv, -1, 0, 0, 7.2, 1.2, 3.2);
  for (const std::array<double, 4>& q : {std::array<double, 4>{TW_U0, tcv, -1, 0}, std::array<double, 4>{TW_U1, tcv, 1, 0}, std::array<double, 4>{tcu, TW_V1, 0, 1}, std::array<double, 4>{tcu, TW_V0, 0, -1}}) {   // chapelle-saint-sauveur.ts:101
    const double u = q[0], v = q[1], nu = q[2], nv = q[3];
    K.decal(u, v, nu, nv, 0.05, K.round(0, 17.3, 2.3, 5.2), trim); K.decal(u, v, nu, nv, 0.1, K.round(0, 17.5, 1.8, 4.8), dark);
    for (int k = 0; k < 5; k++) K.decal(u, v, nu, nv, 0.13, {{-0.8, 17.9 + k * 0.6}, {0.8, 17.9 + k * 0.6}, {0.8, 18.0 + k * 0.6}, {-0.8, 18.0 + k * 0.6}}, shade(wall, 0.85));
  }
  auto spot = [&](double u, double v) -> P2 { const EN e = K.en(u, v); return F.xz(e[0], e[1]); };   // chapelle-saint-sauveur.ts:105
  const V3 dirv = F.n({jsCos((AXIS_DEG * catholic_ts::PI) / 180), jsSin((AXIS_DEG * catholic_ts::PI) / 180), 0});
  const double aU = jsAtan2(dirv[0], dirv[2]);   // chapelle-saint-sauveur.ts:106
  const double y0 = F.y0;
  const P2 pc = spot(tcu, tcv);   // chapelle-saint-sauveur.ts:107
  const double R = jsMin(TW_U1 - TW_U0, TW_V1 - TW_V0) * 0.7;
  prism(out, pc.x, pc.z, y0 + TW_H, y0 + SPIRE_TIP - 1.5, R, 8, roofC, 0, 0.35, true, aU - catholic_ts::PI / 8);   // chapelle-saint-sauveur.ts:109
  prism(out, pc.x, pc.z, y0 + SPIRE_TIP - 1.6, y0 + SPIRE_TIP + 1.3, 0.1, 4, dark, 0, 0.02, true, 0);
}

namespace jeannedarc_ts {
// chapelle-sainte-jeanne-d-arc.ts:18
// ── tunables (metres, chapel frame; origin = centre of the OSM box) ────────────────────────────────────────────
constexpr double AXIS_DEG = 90;                    // toward the apse = north
constexpr double U_FRONT = -20.9; constexpr double U_NAVE = 12.3; constexpr double HALF = 7.85;           // nave front, nave/apse joint, half width
constexpr double WALL_H = 13; constexpr double PARAPET = 0.9; constexpr double EAVE_H = 12.4; constexpr double RIDGE_H = 18.8; constexpr double ROOF_HALF = 4.0;
constexpr double BAY = 5.5; constexpr double BUTT = 0.5;
constexpr double TW_U0 = -24.8; constexpr double TW_HALF = 2.15; constexpr double TW_STAGE1 = 15.6; constexpr double TW_TOP = 24; constexpr double SPIRE_TIP = 35.2; constexpr double SPIRE_R = 2.3; constexpr double PIN_H = 3.2;
constexpr double APSE_N = 6; constexpr double APSE_R = 7.85; constexpr double CONE_H = 5.4;
constexpr double LOW_U1 = 24.4; constexpr double LOW_HALF = 9.1; constexpr double LOW_H = 4.6;
const char* const STONE = "#94856a"; const char* const TRIM = "#ab9c7e"; const char* const ROOF = "#4c5260"; const char* const GLASS = "#2e3648"; const char* const DOOR = "#7a4a2a"; const char* const DARK = "#27282c";
const std::vector<EN> RING0 = {{-7.7, 7.7}, {-7.5, -12.1}, {-7.4, -20.8}, {-1.8, -20.8}, {-1.8, -24.8}, {2.5, -24.8}, {2.5, -23.2}, {3.8, -23.2}, {4.7, -22.4}, {4.7, -20.9}, {8.2, -20.9}, {7.9, 12.3}, {8.7, 12.4}, {8.7, 18.8}, {9.2, 18.8}, {9.2, 24.0}, {3.8, 23.9}, {3.8, 24.8}, {-3.8, 24.7}, {-3.8, 23.8}, {-9.2, 23.8}, {-9.1, 18.7}, {-8.9, 11.7}, {-7.7, 11.7}};
inline std::vector<EN> makeRing() { std::vector<EN> r; for (const EN& q : RING0) r.push_back({q[0] + 0.2, q[1] - 0.1}); return r; }
const std::vector<EN> RING = makeRing();
}  // namespace jeannedarc_ts

// chapelle-sainte-jeanne-d-arc.ts:32
inline void chapelleSainteJeanneDArc(MeshBuilder& out, const Fit& fit) {
  using namespace jeannedarc_ts;
  const double PI = catholic_ts::PI;
  const enframe::Frame F = enframe::registerRing(RING, fit);
  enframe::Tools T = enframe::tools(out, F);   // chapelle-sainte-jeanne-d-arc.ts:33
  const Rgb stone = hex(STONE), trim = hex(TRIM), roofC = hex(ROOF), glass = hex(GLASS), door = hex(DOOR), dark = hex(DARK);   // chapelle-sainte-jeanne-d-arc.ts:34
  const ChurchKit K(AXIS_DEG, T, roofC, stone, trim, 12, 0.5, 0.2);   // chapelle-sainte-jeanne-d-arc.ts:35
  auto spot = [&](double u, double v) -> P2 { const EN e = K.en(u, v); return F.xz(e[0], e[1]); };   // chapelle-sainte-jeanne-d-arc.ts:36
  auto lancet = [&](double u, double v, double nu, double nv, double t, double y0, double w, double h) {   // chapelle-sainte-jeanne-d-arc.ts:37
    K.decal(u, v, nu, nv, 0.04, K.pointed(t, y0 - 0.25, w + 0.7, h + 0.5), trim);
    K.decal(u, v, nu, nv, 0.09, K.pointed(t, y0, w, h), glass);
    K.decal(u, v, nu, nv, 0.13, {{t - 0.05, y0}, {t + 0.05, y0}, {t + 0.05, y0 + h * 0.8}, {t - 0.05, y0 + h * 0.8}}, trim);
  };
  auto rose = [&](double u, double v, double nu, double nv, double t, double y, double r) {   // chapelle-sainte-jeanne-d-arc.ts:42
    K.decal(u, v, nu, nv, 0.05, K.disc(t, y, r + 0.2), trim); K.decal(u, v, nu, nv, 0.1, K.disc(t, y, r), glass);
    for (int k = 0; k < 4; k++) { const double a = (double(k) / 4) * PI * 2; K.decal(u, v, nu, nv, 0.14, K.disc(t + jsCos(a) * r * 0.5, y + jsSin(a) * r * 0.5, r * 0.3), trim); }
  };
  auto parapet = [&](double u0, double u1, double v0, double v1) {   // chapelle-sainte-jeanne-d-arc.ts:46
    K.solid(u0, u1, v0, v1, WALL_H, WALL_H + PARAPET, shade(stone, 0.9), trim, 2);
  };
  auto buttress = [&](double u, double v, double s, char along, double h = WALL_H + 1.3) {   // chapelle-sainte-jeanne-d-arc.ts:49
    if (along == 'v') K.solid(u - BUTT / 2, u + BUTT / 2, s > 0 ? v : v - 0.55, s > 0 ? v + 0.55 : v, 0, h, shade(stone, 0.97), trim, 2);
    else K.solid(s > 0 ? u : u - 0.55, s > 0 ? u + 0.55 : u, v - BUTT / 2, v + BUTT / 2, 0, h, shade(stone, 0.97), trim, 2);
  };

  // nave   // chapelle-sainte-jeanne-d-arc.ts:55
  K.solid(U_FRONT, U_NAVE, -HALF, HALF, 0, WALL_H, stone, std::nullopt, 3);
  K.cornice(U_FRONT, U_NAVE, -HALF, HALF, WALL_H, 0.5, 0.2);
  for (int s : {-1, 1}) parapet(U_FRONT - 0.2, U_NAVE + 0.2, s > 0 ? HALF - 0.1 : -HALF - 0.2, s > 0 ? HALF + 0.2 : -HALF + 0.1);
  parapet(U_FRONT - 0.2, U_FRONT + 0.1, -HALF, HALF);
  K.ridge('u', U_FRONT + 0.2, U_NAVE, 0, ROOF_HALF, EAVE_H, RIDGE_H, 0.1);
  const double nb = jsRound((U_NAVE - U_FRONT) / BAY), bl = (U_NAVE - U_FRONT) / nb;   // chapelle-sainte-jeanne-d-arc.ts:61
  for (int i = 0; i <= nb; i++) for (int s : {-1, 1}) buttress(U_FRONT + i * bl, s * HALF, s, 'v');
  for (int i = 0; i < nb; i++) {   // chapelle-sainte-jeanne-d-arc.ts:63
    const double u = U_FRONT + (i + 0.5) * bl;
    for (int s : {-1, 1}) {
      lancet(u, s * HALF, 0, s, 0, 3.6, 1.9, 7.8);
      rose(u, s * HALF, 0, s, 0, 12.0, 0.45);
    }
  }
  // west front   // chapelle-sainte-jeanne-d-arc.ts:70
  for (int s : {-1, 1}) {
    const double t = s * 5.0;
    K.decal(U_FRONT, 0, -1, 0, 0.03, K.pointed(t, 1.2, 3.0, 11.2), shade(stone, 0.93));
    lancet(U_FRONT, 0, -1, 0, t, 3.0, 2.0, 8.3);
    rose(U_FRONT, 0, -1, 0, t, 12.0, 0.45);
    const P2 pp = spot(U_FRONT - 0.2, s * (HALF - 0.1)); prism(out, pp.x, pp.z, F.y0 + WALL_H, F.y0 + WALL_H + 2.2, 0.38, 6, trim, 0, 0.04, true, 0);
  }

  // tower   // chapelle-sainte-jeanne-d-arc.ts:79
  const double tu1 = U_FRONT + 3.0, tcu = (TW_U0 + tu1) / 2, thu = (tu1 - TW_U0) / 2;
  K.solid(TW_U0, tu1, -TW_HALF, TW_HALF, 0, TW_STAGE1, stone, std::nullopt, 2.4);
  K.cornice(TW_U0, tu1, -TW_HALF, TW_HALF, TW_STAGE1, 0.7, 0.3);
  K.solid(TW_U0 + 0.25, tu1 - 0.1, -TW_HALF + 0.2, TW_HALF - 0.2, TW_STAGE1, TW_TOP, shade(stone, 1.02), std::nullopt, 2.4);
  K.cornice(TW_U0 + 0.25, tu1 - 0.1, -TW_HALF + 0.2, TW_HALF - 0.2, TW_TOP, 0.6, 0.3);
  for (int su : {-1, 1}) for (int sv : {-1, 1}) {   // chapelle-sainte-jeanne-d-arc.ts:84
    const double cu = su < 0 ? TW_U0 - 0.2 : tu1 - 0.35, cv = sv * (TW_HALF - 0.1);
    K.solid(cu, cu + 0.55, sv > 0 ? cv - 0.55 : cv, sv > 0 ? cv : cv + 0.55, 0, TW_STAGE1 - 0.4, shade(stone, 0.96), trim, 2);
  }
  K.decal(TW_U0, 0, -1, 0, 0.05, K.pointed(0, 0, 2.5, 5.6), trim); K.decal(TW_U0, 0, -1, 0, 0.11, K.pointed(0, 0, 1.9, 5.0), door);   // chapelle-sainte-jeanne-d-arc.ts:88
  lancet(TW_U0, 0, -1, 0, -0.5, 8.0, 0.7, 4.0); lancet(TW_U0, 0, -1, 0, 0.5, 8.0, 0.7, 4.0);
  for (const std::array<double, 5>& q : {std::array<double, 5>{TW_U0 + 0.25, 0, -1, 0, TW_HALF - 0.2}, std::array<double, 5>{tu1 - 0.1, 0, 1, 0, TW_HALF - 0.2}, std::array<double, 5>{tcu, TW_HALF - 0.2, 0, 1, thu}, std::array<double, 5>{tcu, -TW_HALF + 0.2, 0, -1, thu}}) {   // chapelle-sainte-jeanne-d-arc.ts:90
    const double u = q[0], v = q[1], nu = q[2], nv = q[3], hw = q[4];
    for (double t : {-hw * 0.4, hw * 0.4}) {
      K.decal(u, v, nu, nv, 0.05, K.pointed(t, 16.8, 1.0, 5.2), trim);
      K.decal(u, v, nu, nv, 0.1, K.pointed(t, 17.0, 0.7, 4.8), dark);
      for (int k = 0; k < 5; k++) K.decal(u, v, nu, nv, 0.13, {{t - 0.4, 17.4 + k * 0.7}, {t + 0.4, 17.4 + k * 0.7}, {t + 0.4, 17.5 + k * 0.7}, {t - 0.4, 17.5 + k * 0.7}}, shade(stone, 0.85));
    }
  }
  const V3 dirv = F.n({jsCos(PI / 2), jsSin(PI / 2), 0});   // chapelle-sainte-jeanne-d-arc.ts:98
  const double aU = jsAtan2(dirv[0], dirv[2]);
  const double y0 = F.y0;
  for (int su : {-1, 1}) for (int sv : {-1, 1}) {   // chapelle-sainte-jeanne-d-arc.ts:100
    const P2 p = spot(su < 0 ? TW_U0 + 0.45 : tu1 - 0.45, sv * (TW_HALF - 0.4));
    prism(out, p.x, p.z, y0 + TW_TOP, y0 + TW_TOP + PIN_H - 1.6, 0.3, 4, stone, 0, 0.2, true, aU + PI / 4);
    prism(out, p.x, p.z, y0 + TW_TOP + PIN_H - 1.6, y0 + TW_TOP + PIN_H, 0.3, 4, roofC, 0, 0.02, true, aU + PI / 4);
  }
  const P2 pc = spot(tcu, 0); const double ph = aU - PI / 8;   // chapelle-sainte-jeanne-d-arc.ts:105
  prism(out, pc.x, pc.z, y0 + TW_TOP, y0 + SPIRE_TIP - 5, SPIRE_R, 8, shade(stone, 0.95), 0, SPIRE_R * 0.55, true, ph);
  prism(out, pc.x, pc.z, y0 + SPIRE_TIP - 5, y0 + SPIRE_TIP, SPIRE_R * 0.55, 8, shade(stone, 0.9), 0, 0.05, true, ph);
  prism(out, pc.x, pc.z, y0 + SPIRE_TIP - 0.2, y0 + SPIRE_TIP + 1.6, 0.07, 4, dark, 0, 0.02, true, 0);
  prism(out, pc.x, pc.z, y0 + SPIRE_TIP + 0.8, y0 + SPIRE_TIP + 0.95, 0.4, 4, dark, 0, 0.4, true, aU);

  // low ring of chapels   // chapelle-sainte-jeanne-d-arc.ts:112
  K.solid(U_NAVE - 0.3, LOW_U1, -LOW_HALF, LOW_HALF, 0, LOW_H, stone, shade(stone, 0.85), 3);
  K.cornice(U_NAVE - 0.3, LOW_U1, -LOW_HALF, LOW_HALF, LOW_H, 0.4, 0.2);
  for (int i = 0; i <= 6; i++) { const double v = -LOW_HALF + (double(i) / 6) * 2 * LOW_HALF; K.solid(LOW_U1 - 0.1, LOW_U1 + 0.5, v - 0.28, v + 0.28, 0, LOW_H + 1.0, shade(stone, 0.96), trim, 2); }
  for (int s : {-1, 1}) for (int k = 0; k < 3; k++) { const double u = U_NAVE + 1.2 + k * 3.9; K.solid(u, u + 0.55, s > 0 ? LOW_HALF - 0.1 : -LOW_HALF - 0.45, s > 0 ? LOW_HALF + 0.45 : -LOW_HALF + 0.1, 0, LOW_H + 1.0, shade(stone, 0.96), trim, 2); }
  for (int i = 0; i < 6; i++) {   // chapelle-sainte-jeanne-d-arc.ts:117
    const double v = -LOW_HALF + ((i + 0.5) / 6) * 2 * LOW_HALF;
    K.decal(LOW_U1, v, 1, 0, 0.04, K.pointed(0, 1.6, 1.3, 2.4), trim);
    K.decal(LOW_U1, v, 1, 0, 0.09, K.pointed(0, 1.7, 1.0, 2.1), i == 1 || i == 4 ? door : glass);
  }
  for (int s : {-1, 1}) for (int k = 0; k < 3; k++) { const double u = U_NAVE + 3.2 + k * 3.9; if (u > LOW_U1 - 1.5) continue; lancet(u, s * LOW_HALF, 0, s, 0, 1.4, 1.1, 2.6); }   // chapelle-sainte-jeanne-d-arc.ts:121

  // apse   // chapelle-sainte-jeanne-d-arc.ts:124
  auto aq = [&](double k, double r) -> EN { const double a = -PI / 2 + (k / APSE_N) * PI; return {U_NAVE + r * jsCos(a), r * jsSin(a)}; };
  std::vector<EN> apse = {{U_NAVE, HALF}, {U_NAVE, -HALF}};
  for (int k = 0; k <= APSE_N; k++) apse.insert(apse.begin(), aq(k, APSE_R / jsCos(PI / (2 * APSE_N))));
  { std::vector<EN> m; for (const EN& p : apse) m.push_back(K.en(p[0], p[1])); T.prism(m, 0, WALL_H, stone, std::nullopt, 3); }   // chapelle-sainte-jeanne-d-arc.ts:128
  const double Rc = APSE_R / jsCos(PI / (2 * APSE_N));
  for (int k = 0; k < APSE_N; k++) {   // chapelle-sainte-jeanne-d-arc.ts:130
    const EN a = aq(k, Rc + 0.15), b = aq(k + 1, Rc + 0.15);
    const double mid = -PI / 2 + ((k + 0.5) / APSE_N) * PI;
    T.poly({K.P(a[0], a[1], WALL_H - 0.2), K.P(b[0], b[1], WALL_H - 0.2), K.P(U_NAVE, 0, WALL_H + CONE_H)}, roofC, hn(K.en(jsCos(mid), jsSin(mid)), 0.8));
    const EN w = aq(k, Rc + 0.4), w2 = aq(k + 1, Rc + 0.4);
    T.poly({K.P(w[0], w[1], WALL_H), K.P(w2[0], w2[1], WALL_H), K.P(w2[0], w2[1], WALL_H + PARAPET), K.P(w[0], w[1], WALL_H + PARAPET)}, shade(stone, 0.9), hn(K.en(jsCos(mid), jsSin(mid)), 0));
    const double cu = U_NAVE + (Rc * jsCos(mid)) * jsCos(PI / (2 * APSE_N)), cv = (Rc * jsSin(mid)) * jsCos(PI / (2 * APSE_N));
    const double nu = jsCos(mid), nv = jsSin(mid);
    K.decal(cu, cv, nu, nv, 0.04, K.pointed(0, 5.7, 3.6, 7.0), trim);
    lancet(cu, cv, nu, nv, 0, 5.9, 3.0, 6.0);
    rose(cu, cv, nu, nv, 0, 9.6, 0.9);
    const EN pa = aq(k, Rc + 0.1);
    K.solid(pa[0] - 0.3, pa[0] + 0.3, pa[1] - 0.3, pa[1] + 0.3, 0, WALL_H + 1.5, shade(stone, 0.96), trim, 2);
  }
  { const EN pa = aq(APSE_N, Rc + 0.1); K.solid(pa[0] - 0.3, pa[0] + 0.3, pa[1] - 0.3, pa[1] + 0.3, 0, WALL_H + 1.5, shade(stone, 0.96), trim, 2); }   // chapelle-sainte-jeanne-d-arc.ts:144
  // front steps   // chapelle-sainte-jeanne-d-arc.ts:146
  for (int k = 0; k < 3; k++) K.solid(TW_U0 - 0.5 - k * 0.45, TW_U0 + 0.1, -1.8 + k * 0.2, 1.8 - k * 0.2, 0, 0.4 - k * 0.12, shade(stone, 0.94), shade(stone, 0.9), 0);
}

namespace immaculee_ts {
// immaculee-conception-boulogne.ts:17
// ── tunables (metres) ──────────────────────────────────────────────────────────────────────────────────────
constexpr double AXIS_DEG = 20;             // the front's direction, anticlockwise from east; v = +110° is toward rue du Dôme
constexpr double V_FRONT = 23; constexpr double V_REAR = -12;            // the hall's front and rear walls
constexpr double W_FRONT = 14; constexpr double W_REAR = 8.5;            // half-widths there (the plan is a trapezoid, narrower at the back)
constexpr double ROOF_T = 0.7; constexpr double OVER_FRONT = 5.5; constexpr double RIM_RISE = 0.3; constexpr double RIM_N = 28; constexpr double OVER_SIDE = 0.9; constexpr double OVER_REAR = 0.6;
constexpr double GLASS_Y0 = 5.6; constexpr double PIER_STEP = 3.6; constexpr double PIER_W = 0.9; constexpr double DOOR_W = 2.2; constexpr double DOOR_H = 3.2;
const char* const CONCRETE = "#b9b19d"; const char* const ROOFTOP = "#8c8c88"; const char* const UNDER = "#a14d80"; const char* const GLASS = "#3b4658"; const char* const RIB = "#f1efe9"; const char* const DOORS = "#a3281f"; const char* const CROSSC = "#f3f1ea"; const char* const ANNEXC = "#cbc4b1";

const std::vector<std::array<double, 2>> PROFILE = {{23, 15.0}, {18, 14.3}, {12, 13.0}, {6, 11.6}, {1, 10.4}, {-4, 12.1}, {-9, 10.8}, {-12, 10.2}};
struct Box { double u0, u1, v0, v1, h; };
constexpr Box ANNEX = {-16, 15, -24, -14, 7};
constexpr Box WING = {14, 19.5, -12, 8, 4.8};
struct Cross { double u, v, h, arm, armY, post; };
constexpr Cross CROSS = {4, V_FRONT + 4.2, 19, 7.2, 14.8, 0.8};
constexpr EN ORIGIN = {7, -18};
inline double under(double v) {
  if (v >= PROFILE[0][0]) return PROFILE[0][1];
  for (size_t i = 0; i + 1 < PROFILE.size(); i++) {
    const double v0 = PROFILE[i][0], h0 = PROFILE[i][1], v1 = PROFILE[i + 1][0], h1 = PROFILE[i + 1][1];
    if (v <= v0 && v >= v1) return h1 + ((h0 - h1) * (v - v1)) / (v0 - v1);
  }
  return PROFILE[PROFILE.size() - 1][1];
}
inline double halfW(double v) { return W_REAR + ((W_FRONT - W_REAR) * (v - V_REAR)) / (V_FRONT - V_REAR); }
const std::vector<EN> OSM = {{-17.1, -1.3}, {-15.3, -4.3}, {-12.7, -8.8}, {-13.4, -9.3}, {-11.9, -11.8}, {-11.1, -11.4}, {-7.2, -17.9}, {-7.9, -18.4}, {-6.4, -20.8}, {-5.7, -20.4}, {-3.1, -24.5}, {-4.8, -25.6}, {-2.1, -29.9}, {-0.5, -29}, {0.2, -30.2}, {2, -29.5}, {3.8, -34.6}, {-2.7, -36.8}, {0.3, -45.5}, {31.1, -34.8}, {28.9, -28.6}, {28.5, -28.6}, {23.8, -14.9}, {20.4, -4.8}, {18, 2.2}, {15.5, 1.4}, {14.8, 6.7}, {14.4, 9.9}, {13.8, 9.9}, {14.2, 6.5}, {10, 4.9}, {3.5, 6.1}, {-11.1, 1.1}, {-9.9, -2.3}, {-14.6, -4.1}, {-16.6, -1}};
inline std::vector<EN> makeRing() { std::vector<EN> r; for (const EN& p : OSM) r.push_back({p[0] - ORIGIN[0], p[1] - ORIGIN[1]}); return r; }
const std::vector<EN> RING = makeRing();
}  // namespace immaculee_ts

// immaculee-conception-boulogne.ts:44
inline void immaculeeConceptionBoulogne(MeshBuilder& out, const Fit& fit) {
  using namespace immaculee_ts;
  const enframe::Frame F = enframe::registerRing(RING, fit);
  enframe::Tools T = enframe::tools(out, F);   // immaculee-conception-boulogne.ts:45
  const Rgb concrete = hex(CONCRETE), rooftop = hex(ROOFTOP), soffit = hex(UNDER), glass = hex(GLASS), rib = hex(RIB), doors = hex(DOORS), crossC = hex(CROSSC), annexC = hex(ANNEXC);   // immaculee-conception-boulogne.ts:46
  const ChurchKit K(AXIS_DEG, T, rooftop, concrete, concrete);   // immaculee-conception-boulogne.ts:47
  const V3 UP = {0, 0, 1}, DOWN = {0, 0, -1};   // immaculee-conception-boulogne.ts:48

  // low blocks   // immaculee-conception-boulogne.ts:51
  for (const Box& b : {ANNEX, WING}) {
    K.solid(b.u0, b.u1, b.v0, b.v1, 0, b.h, annexC, shade(annexC, 0.8), 2);
    K.solid(b.u0 - 0.1, b.u1 + 0.1, b.v0 - 0.1, b.v1 + 0.1, b.h - 0.1, b.h + 0.4, shade(annexC, 0.92), shade(annexC, 0.7), 0);
  }
  for (double u = ANNEX.u0 + 2.5; u < ANNEX.u1 - 1; u += 3.2) K.decal(u, ANNEX.v1, 0, 1, 0.04, {{-0.6, 2.2}, {0.6, 2.2}, {0.6, 5.2}, {-0.6, 5.2}}, glass);   // immaculee-conception-boulogne.ts:55

  // the hall   // immaculee-conception-boulogne.ts:58
  std::vector<double> vs;
  for (double v = V_FRONT; v > V_REAR + 0.01; v -= 2) vs.push_back(v);
  vs.push_back(V_REAR);
  for (size_t i = 0; i + 1 < vs.size(); i++) {   // immaculee-conception-boulogne.ts:61
    const double va = vs[i], vb = vs[i + 1], ha = under(va), hb = under(vb), wa = halfW(va), wb = halfW(vb);
    for (int s : {-1, 1}) {
      T.poly({K.P(s * wa, va, 0), K.P(s * wb, vb, 0), K.P(s * wb, vb, hb), K.P(s * wa, va, ha)}, concrete, hn(K.en(s, 0), 0));
      T.poly({K.P(s * (wa + OVER_SIDE), va, ha - 0.1), K.P(s * (wb + OVER_SIDE), vb, hb - 0.1), K.P(s * (wb + OVER_SIDE), vb, hb + ROOF_T), K.P(s * (wa + OVER_SIDE), va, ha + ROOF_T)}, shade(rooftop, 1.05), hn(K.en(s, 0), 0));
      if (i % 2 == 0) {   // immaculee-conception-boulogne.ts:68
        const double t = 0.5, um = s * (wa + (wb - wa) * t), vm = va + (vb - va) * t, hm = under(vm);
        const EN nu = K.en(s, 0);
        std::vector<V3> q = {K.P(um, vm - 0.5, hm - 3.6), K.P(um, vm + 0.5, hm - 3.6), K.P(um, vm + 0.5, hm - 0.7), K.P(um, vm - 0.5, hm - 0.7)};
        for (V3& p : q) p = {p[0] + nu[0] * 0.04, p[1] + nu[1] * 0.04, p[2]};
        T.poly(q, glass, {nu[0], nu[1], 0});
      }
    }
    const double wa2 = wa + OVER_SIDE, wb2 = wb + OVER_SIDE, vTop = va, vBot = i + 2 == vs.size() ? vb - OVER_REAR : vb;   // immaculee-conception-boulogne.ts:75
    const double ha2 = ha, hb2 = hb;
    T.poly({K.P(-wa2, vTop, ha2 + ROOF_T), K.P(wa2, vTop, ha2 + ROOF_T), K.P(wb2, vBot, hb2 + ROOF_T), K.P(-wb2, vBot, hb2 + ROOF_T)}, rooftop, UP);
    T.poly({K.P(-wa2, vTop, ha2), K.P(wa2, vTop, ha2), K.P(wb2, vBot, hb2), K.P(-wb2, vBot, hb2)}, soffit, DOWN);
  }
  T.poly({K.P(-W_REAR, V_REAR, 0), K.P(W_REAR, V_REAR, 0), K.P(W_REAR, V_REAR, under(V_REAR)), K.P(-W_REAR, V_REAR, under(V_REAR))}, concrete, hn(K.en(0, -1), 0));   // immaculee-conception-boulogne.ts:81

  // the front   // immaculee-conception-boulogne.ts:84
  const double hF = under(V_FRONT);
  auto wallFace = [&](double u0, double u1, double y0, double y1, const Rgb& col, double off = 0.03) { K.decal(0, V_FRONT, 0, 1, off, {{-u0, y0}, {-u1, y0}, {-u1, y1}, {-u0, y1}}, col); };   // immaculee-conception-boulogne.ts:86
  T.poly({K.P(-W_FRONT, V_FRONT, 0), K.P(W_FRONT, V_FRONT, 0), K.P(W_FRONT, V_FRONT, hF), K.P(-W_FRONT, V_FRONT, hF)}, concrete, hn(K.en(0, 1), 0));
  wallFace(-W_FRONT + 0.6, W_FRONT - 0.6, GLASS_Y0, hF - 0.9, glass, 0.06);
  for (double u = -W_FRONT; u <= W_FRONT + 0.01; u += PIER_STEP) wallFace(u - PIER_W / 2, u + PIER_W / 2, GLASS_Y0, hF - 0.9, concrete, 0.1);
  wallFace(-W_FRONT + 0.6, W_FRONT - 0.6, hF - 1.2, hF - 0.9, shade(concrete, 0.85), 0.1);
  for (double du : {-5.5, -2.8, 2.2, 5.0}) wallFace(du - DOOR_W / 2, du + DOOR_W / 2, 0.1, DOOR_H, doors, 0.07);
  for (double du : {-9.5, 9.5}) wallFace(du - 1.2, du + 1.2, 1.4, 3.4, glass, 0.07);

  // the front overhang   // immaculee-conception-boulogne.ts:96
  auto rimV = [&](double u) -> double { return V_FRONT + OVER_FRONT * std::sqrt(jsMax(0, 1 - (u / (W_FRONT + OVER_SIDE)) * (u / (W_FRONT + OVER_SIDE)))); };
  auto rimH = [&](double v) -> double { return hF + RIM_RISE * (v - V_FRONT); };
  const double WR = W_FRONT + OVER_SIDE;
  for (int k = 0; k < RIM_N; k++) {   // immaculee-conception-boulogne.ts:99
    const double u0 = -WR + (2 * WR * k) / RIM_N, u1 = -WR + (2 * WR * (k + 1)) / RIM_N;
    const EN a0 = {u0, rimV(u0)}, a1 = {u1, rimV(u1)};
    auto hi = [&](double u) -> double { return std::fabs(u) <= W_FRONT ? V_FRONT : V_FRONT + (rimV(u) - V_FRONT) * 0; };
    const EN i0 = {u0, hi(u0)}, i1 = {u1, hi(u1)};
    T.poly({K.P(i0[0], i0[1], hF), K.P(i1[0], i1[1], hF), K.P(a1[0], a1[1], rimH(a1[1])), K.P(a0[0], a0[1], rimH(a0[1]))}, soffit, DOWN);
    T.poly({K.P(i0[0], i0[1], hF + ROOF_T), K.P(i1[0], i1[1], hF + ROOF_T), K.P(a1[0], a1[1], rimH(a1[1]) + ROOF_T), K.P(a0[0], a0[1], rimH(a0[1]) + ROOF_T)}, rooftop, UP);
    T.poly({K.P(a0[0], a0[1], rimH(a0[1])), K.P(a1[0], a1[1], rimH(a1[1])), K.P(a1[0], a1[1], rimH(a1[1]) + ROOF_T), K.P(a0[0], a0[1], rimH(a0[1]) + ROOF_T)}, shade(rooftop, 1.12), hn(K.en(0, 1), 0));   // immaculee-conception-boulogne.ts:107
    if (k % 2 == 0) {   // immaculee-conception-boulogne.ts:109
      const double um = (u0 + u1) / 2, vm = rimV(um), w = 0.22;
      T.poly({K.P(um - w, V_FRONT, hF - 0.04), K.P(um + w, V_FRONT, hF - 0.04), K.P(um + w, vm, rimH(vm) - 0.04), K.P(um - w, vm, rimH(vm) - 0.04)}, rib, DOWN);
    }
  }

  // the white cross   // immaculee-conception-boulogne.ts:116
  const double cu = CROSS.u, cv = CROSS.v, ch = CROSS.h, arm = CROSS.arm, armY = CROSS.armY, post = CROSS.post;
  K.solid(cu - 1.0, cu + 1.0, cv - 1.0, cv + 1.0, 0, 0.8, shade(crossC, 0.9), shade(crossC, 0.85), 0);
  K.solid(cu - post / 2, cu + post / 2, cv - post / 2, cv + post / 2, 0.8, ch, crossC, crossC, 0);
  K.solid(cu - arm / 2, cu + arm / 2, cv - post / 2, cv + post / 2, armY, armY + post, crossC, crossC, 0);
}

namespace ephrem_ts {
// maison-ephrem.ts:15
// ── tunables (metres, east/north frame) ────────────────────────────────────────────────────────────────────────
constexpr double AXIS_DEG = 0;
constexpr double WIN_W = 1.3; constexpr double WIN_STEP = 2.6;
constexpr double DORMER_STEP = 5.2; constexpr double DORMER_W = 1.7; constexpr double DORMER_D = 1.7; constexpr double DORMER_H = 2.0;
constexpr double CORNICE_H = 0.8; constexpr double STRING_Y = 4.2;
const char* const STONE = "#d9d0b9"; const char* const TRIM = "#c8bc9f"; const char* const ROOF = "#4b525e"; const char* const GLASS = "#3d4d63"; const char* const DARK = "#26262b";

struct Block { double u0, u1, v0, v1, eave, ridge; };
constexpr Block M = {-9, 9.5, -13, 16.5, 15, 24};
constexpr Block NB = {-9.5, 3.5, 16.5, 25, 15.5, 25};
constexpr Block E1 = {9.5, 26.8, 0.6, 17, 14, 21.5};
constexpr Block E2 = {14.4, 26.8, 17, 45, 13, 19};
const std::array<std::array<double, 2>, 4> LEVELS = {{{1.3, 2.4}, {4.9, 2.6}, {8.5, 2.6}, {12.1, 2.2}}};
const std::vector<EN> RING = {{-11.1, 10.1}, {-11.1, 11.0}, {-8.9, 11.2}, {-9.7, 24.5}, {3.0, 25.1}, {3.7, 16.1}, {8.0, 16.4}, {16.4, 17.4}, {14.4, 43.3}, {26.7, 50.1}, {27.3, 41.0}, {23.8, 40.8}, {26.6, 2.0}, {9.5, 0.6}, {10.2, -10.1}, {10.2, -11.9}, {9.6, -11.5}, {2.4, -12.6}, {-3.9, -13.0}, {-6.9, -13.1}, {-7.5, -12.2}, {-7.5, -11.3}, {-7.8, -7.8}, {-7.7, -4.1}, {-8.1, 0.3}, {-8.4, 4.6}, {-8.5, 5.8}, {-10.7, 5.7}};
}  // namespace ephrem_ts

// maison-ephrem.ts:34
inline void maisonEphrem(MeshBuilder& out, const Fit& fit) {
  using namespace ephrem_ts;
  const enframe::Frame F = enframe::registerRing(RING, fit);
  enframe::Tools T = enframe::tools(out, F);   // maison-ephrem.ts:35
  const Rgb stone = hex(STONE), trim = hex(TRIM), roofC = hex(ROOF), glass = hex(GLASS), dark = hex(DARK);   // maison-ephrem.ts:36
  const ChurchKit K(AXIS_DEG, T, roofC, stone, trim, 14, CORNICE_H, 0.35);   // maison-ephrem.ts:37
  auto windows = [&](double u, double v, double nu, double nv, const std::vector<double>& ts, double eave, double w = WIN_W) {   // maison-ephrem.ts:40
    for (double t : ts) for (const std::array<double, 2>& lv : LEVELS) {
      const double y0 = lv[0], h = lv[1];
      if (y0 + h > eave - 0.9) continue;
      K.decal(u, v, nu, nv, 0.04, K.round(t, y0 - 0.15, w + 0.5, h + 0.35), trim);
      K.decal(u, v, nu, nv, 0.09, K.round(t, y0, w, h), glass);
      K.decal(u, v, nu, nv, 0.13, {{t - 0.04, y0}, {t + 0.04, y0}, {t + 0.04, y0 + h - w / 2}, {t - 0.04, y0 + h - w / 2}}, trim);
    }
  };
  auto span = [&](double half, double step = WIN_STEP) -> std::vector<double> {   // maison-ephrem.ts:49
    const double n = std::floor(half / step); std::vector<double> a;
    for (double i = -n; i <= n; i++) a.push_back(i * step);
    return a;
  };
  struct CH { double c, half; };
  auto block = [&](const Block& b) -> CH {   // maison-ephrem.ts:51
    const double c = (b.u0 + b.u1) / 2, half = (b.u1 - b.u0) / 2;
    K.solid(b.u0, b.u1, b.v0, b.v1, 0, b.eave, stone, std::nullopt, 3);
    K.cornice(b.u0, b.u1, b.v0, b.v1, b.eave, CORNICE_H, 0.35);
    K.solid(b.u0 - 0.1, b.u1 + 0.1, b.v0 - 0.1, b.v1 + 0.1, STRING_Y - 0.15, STRING_Y + 0.15, trim, trim, 0);
    K.ridge('v', b.v0, b.v1, c, half, b.eave, b.ridge, 0.35);
    return {c, half};
  };
  auto dormers = [&](const Block& b, double c, double half, double v0, double v1) {   // maison-ephrem.ts:60
    const double slope = (b.ridge - b.eave) / half, d = half * 0.45;
    for (double v = v0; v <= v1; v += DORMER_STEP) for (int s : {-1, 1}) {
      const double dFront = d + DORMER_D, base = b.eave + (b.ridge - b.eave) * (1 - dFront / half) - 0.2;
      const double top = base + slope * DORMER_D * 2 + DORMER_H;
      const double uF = c + s * dFront, uB = c + s * (d - DORMER_D);
      K.solid(jsMin(uF, uB), jsMax(uF, uB), v - DORMER_W / 2, v + DORMER_W / 2, base, top, stone, std::nullopt, 1);
      K.ridge('u', jsMin(uF, uB), jsMax(uF, uB), v, DORMER_W / 2, top, top + 1.1, 0.12);
      K.gable('v', uF + s * 0.01, v, DORMER_W / 2, top, top + 1.1, s, stone);
      K.decal(uF, v, s, 0, 0.05, K.round(0, top - DORMER_H + 0.35, 0.9, DORMER_H - 0.4), glass);
    }
  };

  const CH m = block(M), nb = block(NB), e1 = block(E1), e2 = block(E2);   // maison-ephrem.ts:75

  K.gable('u', M.v0, m.c, m.half, M.eave, M.ridge, -1, stone);   // maison-ephrem.ts:78
  K.gable('u', M.v1, m.c, m.half, M.eave, M.ridge, 1, stone);
  K.gable('u', NB.v1, nb.c, nb.half, NB.eave, NB.ridge, 1, stone);
  K.gable('u', E1.v0, e1.c, e1.half, E1.eave, E1.ridge, -1, stone);
  K.gable('u', E2.v1, e2.c, e2.half, E2.eave, E2.ridge, 1, stone);

  windows(m.c, M.v0, 0, -1, span(m.half - 1.5), M.eave);   // maison-ephrem.ts:85
  windows(M.u0, (M.v0 + M.v1) / 2, -1, 0, span(14), M.eave);
  windows(M.u1, (M.v0 + E1.v0) / 2, 1, 0, span(5.5), M.eave);
  windows(NB.u0, (NB.v0 + NB.v1) / 2, -1, 0, span(3.5), NB.eave);
  windows(NB.u1, (NB.v0 + NB.v1) / 2, 1, 0, span(3.5), NB.eave);
  windows(e1.c, E1.v0, 0, -1, span(e1.half - 1.5), E1.eave);
  windows(E1.u1, (E1.v0 + E1.v1) / 2, 1, 0, span(6), E1.eave);
  windows(E2.u1, (E2.v0 + E2.v1) / 2, 1, 0, span(12.5), E2.eave);
  windows(E2.u0, (E2.v0 + E2.v1) / 2, -1, 0, span(12.5), E2.eave);
  windows(e2.c, E2.v1, 0, 1, span(e2.half - 1.5), E2.eave);

  auto tripleArch = [&](double c, double v, int nv, double y0, double w, double h) {   // maison-ephrem.ts:98
    K.decal(c, v + nv * 0.02, 0, nv, 0.05, K.round(0, y0, w, h), trim);
    K.decal(c, v + nv * 0.02, 0, nv, 0.09, K.round(0, y0 + 0.3, w - 0.6, h - 0.6), stone);
    for (double t : {-w * 0.29, 0.0, w * 0.29}) K.decal(c, v + nv * 0.02, 0, nv, 0.13, K.round(t, y0 + 0.7, w * 0.21, h * 0.62), glass);
  };
  tripleArch(nb.c, NB.v1, 1, 6.2, 5.2, 8.2);
  K.decal(nb.c, NB.v1 + 0.02, 0, 1, 0.07, K.round(0, 17.2, 1.3, 2.2), glass);
  tripleArch(m.c, M.v0, -1, 15.5, 4.2, 6.2);
  tripleArch(e1.c, E1.v0, -1, 14.6, 3.6, 5.2);
  K.decal(m.c, M.v0 - 0.02, 0, -1, 0.1, K.round(0, 0, 2.4, 3.3), dark);   // maison-ephrem.ts:109
  K.decal(m.c, M.v0 - 0.02, 0, -1, 0.06, K.round(0, 0, 3.0, 3.7), trim);

  dormers(M, m.c, m.half, M.v0 + 3, M.v1 - 3);   // maison-ephrem.ts:112
  dormers(E1, e1.c, e1.half, E1.v0 + 3, E1.v1 - 2);
  dormers(E2, e2.c, e2.half, E2.v0 + 4, E2.v1 - 4);
  for (const std::array<double, 3>& q : {std::array<double, 3>{m.c, -6, M.ridge}, std::array<double, 3>{m.c, 8, M.ridge}, std::array<double, 3>{e1.c, 8, E1.ridge}, std::array<double, 3>{e2.c, 30, E2.ridge}})   // maison-ephrem.ts:116
    K.solid(q[0] - 0.5, q[0] + 0.5, q[1] - 0.5, q[1] + 0.5, q[2] - 0.5, q[2] + 2.2, shade(stone, 0.9), trim, 1);
}

namespace arche_ts {
// notre-dame-arche-alliance.ts:15
constexpr double AXIS_DEG = -31.6;
constexpr double FRAME_HALF = 9.25;
constexpr double CUBE_HALF = 8.1, CUBE_H = 19.5;
constexpr double FRAME_H = 24; constexpr int POST_N = 4;
constexpr double BEAM_R = 0.13;
constexpr double RING_Y[3] = {6.2, 12.4, 18.6};
constexpr double WIN = 0.85; constexpr int WIN_COLS = 5; constexpr double WIN_PITCH = 3.1, WIN_ROW0 = 3.3; constexpr int WIN_ROWS = 6; constexpr double WIN_PITCH_Y = 2.9, WIN_SKIP = 0.1;
constexpr double BLOCK_U0 = 9.9, BLOCK_U1 = 13.6, BLOCK_V0 = -4.6, BLOCK_V1 = 4.6, BLOCK_H = 15;
constexpr double FIN_H = 27, FIN_BULGE = 3.4;
constexpr double TOWER_U = 11.8, TOWER_V = -2.2, TOWER_R = 1.5, TOWER_H = 31;
constexpr double TOWER_RINGS[5] = {17.4, 20.4, 23.4, 26.4, 29.4};
constexpr double CROSS_H = 4;
const char* const COPPER = "#a06a48"; const char* const STEEL = "#b4b8bd"; const char* const GREY = "#767a80"; const char* const DARK = "#26262b"; const char* const GLASS = "#3a4a5e"; const char* const BELL = "#3b3b40";
inline double CA() { return jsCos((AXIS_DEG * catholic_ts::PI) / 180); }   // notre-dame-arche-alliance.ts:28
inline double SA() { return jsSin((AXIS_DEG * catholic_ts::PI) / 180); }
inline EN enU(double u, double v) { return {u * CA() - v * SA(), u * SA() + v * CA()}; }
inline std::vector<EN> makeRing() { std::vector<EN> r; for (const EN& p : std::vector<EN>{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) r.push_back(enU(p[0] * FRAME_HALF, p[1] * FRAME_HALF)); return r; }
const std::vector<EN> RING = makeRing();
}  // namespace arche_ts

// notre-dame-arche-alliance.ts:31
inline void notreDameArcheAlliance(MeshBuilder& out, const Fit& fit) {
  using namespace arche_ts;
  const double PI = catholic_ts::PI;
  const enframe::Frame F = enframe::registerRing(RING, fit);
  enframe::Tools T = enframe::tools(out, F);   // notre-dame-arche-alliance.ts:32
  const Rgb copper = hex(COPPER), steel = hex(STEEL), grey = hex(GREY), dark = hex(DARK), glass = hex(GLASS), bell = hex(BELL);   // notre-dame-arche-alliance.ts:33
  const ChurchKit K(AXIS_DEG, T, copper, copper, steel);   // notre-dame-arche-alliance.ts:34
  auto bm = [&](const V3& a, const V3& b, double r = BEAM_R) { T.beam(a, b, r, steel); };   // notre-dame-arche-alliance.ts:35

  // the copper cube   // notre-dame-arche-alliance.ts:38
  K.solid(-CUBE_HALF, CUBE_HALF, -CUBE_HALF, CUBE_HALF, 0, CUBE_H, copper, hex("#6d4c3a"), 2.4);
  const double faces[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
  for (const auto& fc : faces) {   // notre-dame-arche-alliance.ts:40
    const double nu = fc[0], nv = fc[1];
    const double cu = nu * CUBE_HALF, cv = nv * CUBE_HALF;
    for (int c = 0; c < WIN_COLS; c++) for (int r = 0; r < WIN_ROWS; r++) {
      const double t = (c - (WIN_COLS - 1) / 2.0) * WIN_PITCH, y = WIN_ROW0 + r * WIN_PITCH_Y;
      if (nv == -1 && std::fabs(t + 3.1) < 2.4 && y > 3 && y < 12) continue;
      if (enframe::hash(c * 7.1 + nu * 3 + nv * 5, r * 3.3 + nu - nv) < WIN_SKIP) continue;
      K.decal(cu, cv, nu, nv, 0.05, {{t - WIN / 2, y}, {t + WIN / 2, y}, {t + WIN / 2, y + WIN}, {t - WIN / 2, y + WIN}}, dark);
    }
  }
  for (double dx : {-1.15, 1.15}) for (double dy : {0.0, 2.3})   // notre-dame-arche-alliance.ts:49
    K.decal(0, -CUBE_HALF, 0, -1, 0.06, {{-3.1 + dx - 1.0, 6 + dy}, {-3.1 + dx + 1.0, 6 + dy}, {-3.1 + dx + 1.0, 8.1 + dy}, {-3.1 + dx - 1.0, 8.1 + dy}}, glass);

  // the lattice frame   // notre-dame-arche-alliance.ts:53
  const double pitch = (2 * FRAME_HALF) / POST_N;
  std::vector<EN> perim;
  for (int i = 0; i < POST_N; i++) {
    const double k = -FRAME_HALF + i * pitch;
    perim.push_back({k, -FRAME_HALF}); perim.push_back({FRAME_HALF, k}); perim.push_back({-k, FRAME_HALF}); perim.push_back({-FRAME_HALF, -k});
  }
  auto pt = [&](double u, double v, double h) -> V3 { return K.P(u, v, h); };   // notre-dame-arche-alliance.ts:60
  for (const EN& p : perim) bm(pt(p[0], p[1], 0), pt(p[0], p[1], FRAME_H), BEAM_R * 1.2);
  auto ringAt = [&](double y) {   // notre-dame-arche-alliance.ts:62
    std::vector<EN> c;
    for (const EN& ab : std::vector<EN>{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) c.push_back({ab[0] * FRAME_HALF, ab[1] * FRAME_HALF});
    for (int i = 0; i < 4; i++) bm(pt(c[i][0], c[i][1], y), pt(c[(i + 1) % 4][0], c[(i + 1) % 4][1], y));
  };
  for (double y : {RING_Y[0], RING_Y[1], RING_Y[2], FRAME_H}) ringAt(y);   // notre-dame-arche-alliance.ts:66
  for (int i = 1; i < POST_N; i++) {
    const double k = -FRAME_HALF + i * pitch;
    bm(pt(k, -FRAME_HALF, FRAME_H), pt(k, FRAME_HALF, FRAME_H), BEAM_R * 0.9);
    bm(pt(-FRAME_HALF, k, FRAME_H), pt(FRAME_HALF, k, FRAME_H), BEAM_R * 0.9);
  }
  for (const EN& p : perim) for (double y : RING_Y) bm(pt(p[0], p[1], y), pt(p[0] * (CUBE_HALF / FRAME_HALF), p[1] * (CUBE_HALF / FRAME_HALF), y), BEAM_R * 0.6);   // notre-dame-arche-alliance.ts:72
  K.solid(-FRAME_HALF, FRAME_HALF, -FRAME_HALF - 0.1, -FRAME_HALF, 0, 0.9, grey, std::nullopt, 0);   // notre-dame-arche-alliance.ts:74

  // the grey stair block   // notre-dame-arche-alliance.ts:77
  K.solid(BLOCK_U0, BLOCK_U1, BLOCK_V0, BLOCK_V1, 0, BLOCK_H, grey, grey, 2.6);
  for (double vv : {BLOCK_V0 - 0.05, BLOCK_V1 + 0.05}) {
    const int ribs = 5;
    for (int r = 0; r < ribs; r++) {
      const double t0 = double(r) / ribs; std::vector<V3> pts;
      for (int s = 0; s <= 8; s++) {
        const double q = double(s) / 8, y = BLOCK_H + (FIN_H - BLOCK_H) * q;
        pts.push_back(pt(BLOCK_U0 + (BLOCK_U1 - BLOCK_U0) * (t0 * (1 - 0.55 * q)) + FIN_BULGE * jsSin(q * PI * 0.5) * t0 * 0.9, vv, y));
      }
      for (int s = 0; s < 8; s++) bm(pts[s], pts[s + 1], BEAM_R * 0.9);
    }
    for (int s = 1; s <= 4; s++) {   // notre-dame-arche-alliance.ts:90
      const double y = BLOCK_H + ((FIN_H - BLOCK_H) * s) / 5, q = double(s) / 5;
      bm(pt(BLOCK_U0, vv, y), pt(BLOCK_U0 + (BLOCK_U1 - BLOCK_U0) * (1 - 0.55 * q) + FIN_BULGE * jsSin(q * PI * 0.5) * 0.9, vv, y), BEAM_R * 0.7);
    }
  }
  bm(pt(BLOCK_U0, BLOCK_V0 - 0.05, BLOCK_H), pt(BLOCK_U0, BLOCK_V1 + 0.05, BLOCK_H), BEAM_R);   // notre-dame-arche-alliance.ts:95

  // the bell tower   // notre-dame-arche-alliance.ts:98
  const int NP = 8;
  auto tp = [&](int k, double y, double r = TOWER_R) -> V3 { const double a = (double(k) / NP) * PI * 2; return pt(TOWER_U + r * jsCos(a), TOWER_V + r * jsSin(a), y); };
  for (int k = 0; k < NP; k++) bm(tp(k, BLOCK_H), tp(k, TOWER_H), BEAM_R * 0.9);
  { std::vector<double> ys = {BLOCK_H + 0.4}; for (double y : TOWER_RINGS) ys.push_back(y); ys.push_back(TOWER_H);   // notre-dame-arche-alliance.ts:101
    for (double y : ys) for (int k = 0; k < NP; k++) bm(tp(k, y), tp(k + 1, y), BEAM_R * 0.8); }
  for (double y : TOWER_RINGS) {   // notre-dame-arche-alliance.ts:102
    std::vector<EN> ring;
    for (int i = 0; i < 10; i++) { const double a = (double(i) / 10) * PI * 2; ring.push_back(enU(TOWER_U + (TOWER_R - 0.3) * jsCos(a), TOWER_V + (TOWER_R - 0.3) * jsSin(a))); }
    T.cap(ring, y - 0.5, bell);
  }
  bm(pt(TOWER_U, TOWER_V, TOWER_H), pt(TOWER_U, TOWER_V, TOWER_H + CROSS_H), BEAM_R * 1.1);   // notre-dame-arche-alliance.ts:106
  bm(pt(TOWER_U - 0.9, TOWER_V, TOWER_H + CROSS_H * 0.68), pt(TOWER_U + 0.9, TOWER_V, TOWER_H + CROSS_H * 0.68), BEAM_R * 1.1);
}

}  // namespace lmf6
}  // namespace geo
