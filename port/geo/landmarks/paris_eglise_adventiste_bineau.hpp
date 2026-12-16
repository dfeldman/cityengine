// landmarks/paris/protestant.ts — Eglise adventiste Bineau (Paris). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace eglise_adventiste_bineau_ts {
using enframe::EN;
using enframe::tone;
using protestant_ts::gothicWindow;
using protestant_ts::ogive;
using protestant_ts::rectPoly;

constexpr std::array<EN, 74> AD_RING = {EN{-3962.07, 2950.15}, EN{-3946.92, 2958.66}, EN{-3936.54, 2964.46}, EN{-3936.95, 2965.2}, EN{-3936.53, 2965.43}, EN{-3936.74, 2965.81},
  EN{-3937.2, 2965.53}, EN{-3938.21, 2967.36}, EN{-3936.96, 2968.05}, EN{-3936.65, 2967.49}, EN{-3936.23, 2967.74}, EN{-3936.52, 2968.25}, EN{-3934.28, 2969.51},
  EN{-3934.13, 2969.23}, EN{-3933.71, 2969.46}, EN{-3933.87, 2969.76}, EN{-3933.57, 2969.93}, EN{-3933.82, 2970.41}, EN{-3934.1, 2970.23}, EN{-3936.01, 2973.65},
  EN{-3937.76, 2976.77}, EN{-3937.44, 2976.94}, EN{-3937.65, 2977.3}, EN{-3937.84, 2977.21}, EN{-3938.02, 2977.51}, EN{-3938.53, 2977.22}, EN{-3938.37, 2976.95},
  EN{-3939.66, 2976.24}, EN{-3939.95, 2976.77}, EN{-3940.38, 2976.52}, EN{-3940.11, 2976.04}, EN{-3942.41, 2974.76}, EN{-3942.62, 2975.17}, EN{-3943.15, 2974.88},
  EN{-3944.4, 2977.14}, EN{-3943.91, 2977.44}, EN{-3944.21, 2977.95}, EN{-3944.7, 2977.69}, EN{-3944.93, 2978.09}, EN{-3945.55, 2977.74}, EN{-3945.32, 2977.33},
  EN{-3947.29, 2976.24}, EN{-3947.5, 2976.62}, EN{-3948.09, 2976.28}, EN{-3947.86, 2975.9}, EN{-3948.29, 2975.66}, EN{-3947.74, 2974.64}, EN{-3950.7, 2972.98},
  EN{-3950.91, 2973.33}, EN{-3951.52, 2973.0}, EN{-3951.35, 2972.69}, EN{-3954.36, 2970.99}, EN{-3954.55, 2971.31}, EN{-3955.02, 2971.05}, EN{-3954.83, 2970.7},
  EN{-3957.8, 2969.05}, EN{-3957.98, 2969.34}, EN{-3958.49, 2969.05}, EN{-3958.35, 2968.79}, EN{-3961.46, 2967.05}, EN{-3961.63, 2967.32}, EN{-3961.94, 2967.17},
  EN{-3962.57, 2968.27}, EN{-3966.2, 2966.22}, EN{-3963.74, 2961.62}, EN{-3965.19, 2960.83}, EN{-3965.36, 2961.13}, EN{-3965.76, 2960.9}, EN{-3965.04, 2959.62},
  EN{-3965.34, 2959.45}, EN{-3965.09, 2959.01}, EN{-3964.79, 2959.15}, EN{-3962.79, 2955.57}, EN{-3964.44, 2954.61}};   // protestant.ts:3467
constexpr EN AD_O = {-3950, 2963};                       // protestant.ts:3468
constexpr double AD_ANG = 25 * protestant_ts::PI / 180;   // protestant.ts:3468
const Rgb AD_STONE = {0.80, 0.74, 0.60};                 // protestant.ts:3469
const Rgb AD_SLATE = {0.30, 0.31, 0.35};                 // protestant.ts:3470
const Rgb AD_GLASS = {0.12, 0.14, 0.19};                 // protestant.ts:3471
const Rgb AD_DOOR = {0.20, 0.12, 0.08};                  // protestant.ts:3472
const Rgb AD_IRON = {0.08, 0.08, 0.09};                  // protestant.ts:3473
constexpr double AD_NAVE_U0 = -13.0, AD_NAVE_U1 = 11.0, AD_NAVE_V0 = -4.1, AD_NAVE_V1 = 7.6;   // protestant.ts:3474 nave plan
constexpr double AD_EAVE = 7.4;                          // protestant.ts:3475 nave eaves
constexpr double AD_RIDGE = 12.4;                        // protestant.ts:3476 nave ridge
constexpr double AD_FAC_U = -14.6, AD_FAC_V0 = -0.9, AD_FAC_V1 = 4.4;   // protestant.ts:3477 front bay
constexpr double AD_FAC_APEX = 14.0;                     // protestant.ts:3478 front gable apex
constexpr double AD_FAC_WIN_W = 2.3, AD_FAC_WIN_Y = 3.4, AD_FAC_WIN_H = 7.0;   // protestant.ts:3479
constexpr double AD_PORCH_U = -16.2, AD_PORCH_V0 = -6.0, AD_PORCH_V1 = -1.8, AD_PORCH_EAVE = 4.4, AD_PORCH_APEX = 7.0;   // protestant.ts:3480
constexpr double AD_DOOR_W = 2.0, AD_DOOR_H = 3.3;       // protestant.ts:3481
constexpr double AD_BAY_U1 = -9.4, AD_BAY_V1 = 9.3, AD_BAY_H = 5.8;   // protestant.ts:3482 wider west bay on the north side
constexpr std::array<double, 5> AD_BUTT_U = {-8.9, -4.85, -0.85, 3.2, 7.2};   // protestant.ts:3483
constexpr double AD_BUTT_W = 0.6, AD_BUTT_OUT = 0.4;     // protestant.ts:3483
constexpr std::array<double, 4> AD_WIN_U = {-6.9, -2.85, 1.15, 5.2};   // protestant.ts:3484
constexpr double AD_WIN_Y = 2.4, AD_WIN_W = 1.1, AD_WIN_H = 4.4;   // protestant.ts:3484
constexpr double AD_TW_U0 = 11.0, AD_TW_U1 = 16.7, AD_TW_V0 = -0.4, AD_TW_V1 = 7.1;   // protestant.ts:3485 tower plan
constexpr double AD_TW_BODY = 19.5;                      // protestant.ts:3486 tower top (belfry parapet)
constexpr double AD_TW_BELFRY = 14.0;                    // protestant.ts:3487 belfry openings spring
constexpr double AD_SPIRE = 18.0;                        // protestant.ts:3488 spire rise over the parapet
constexpr double AD_SPIRE_IN = 0.9;                      // protestant.ts:3489 spire base inset from the tower walls

}  // namespace eglise_adventiste_bineau_ts

// protestant.ts:3491 egliseAdventisteBineau
inline void egliseAdventisteBineau(MeshBuilder& out, const Fit& fit) {
  using namespace eglise_adventiste_bineau_ts;
  const enframe::Frame F = enframe::registerRing(std::vector<EN>(AD_RING.begin(), AD_RING.end()), fit);
  enframe::Tools T = enframe::tools(out, F);
  // protestant.ts:3492 the plan's own axes, turned by AD_ANG
  const double cA = jsCos(AD_ANG), sA = jsSin(AD_ANG);
  const EN fu = {cA, sA}, fn = {-sA, cA};
  auto ENP = [&](double u, double v) -> EN { return {AD_O[0] + fu[0] * u + fn[0] * v, AD_O[1] + fu[1] * u + fn[1] * v}; };
  auto P = [&](double u, double v, double y) -> V3 { const EN p = ENP(u, v); return {p[0], p[1], y}; };
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {ENP(u0, v0), ENP(u1, v0), ENP(u1, v1), ENP(u0, v1)}; };
  const Rgb stone = AD_STONE;
  const V3 W = {-fu[0], -fu[1], 0}, Eh = {fu[0], fu[1], 0}, Nh = {fn[0], fn[1], 0}, Sh = {-fn[0], -fn[1], 0};
  const double vc = (AD_NAVE_V0 + AD_NAVE_V1) / 2;
  auto hOf = [](const V3& n, double up) -> V3 { return {n[0], n[1], up}; };
  // a flat decoration on the wall at fixed u (facing -u or +u) or fixed v
  auto winU = [&](double u, double v, int dir, double y0, double w, double h) {
    ogive(T, ENP(u, v), EN{fn[0], fn[1]}, EN{fu[0] * dir, fu[1] * dir}, y0 - 0.2, w + 0.5, h + 0.3, tone(stone, 1.12), 0.03);
    ogive(T, ENP(u, v), EN{fn[0], fn[1]}, EN{fu[0] * dir, fu[1] * dir}, y0, w, h, AD_GLASS, 0.07);
  };
  auto winV = [&](double u, double v, int dir, double y0, double w, double h) {
    ogive(T, ENP(u, v), EN{fu[0], fu[1]}, EN{fn[0] * dir, fn[1] * dir}, y0 - 0.2, w + 0.5, h + 0.3, tone(stone, 1.12), 0.03);
    ogive(T, ENP(u, v), EN{fu[0], fu[1]}, EN{fn[0] * dir, fn[1] * dir}, y0, w, h, AD_GLASS, 0.07);
  };
  auto disc = [&](double u, double v, double y, double r, char plane, int dir, const Rgb& col) {
    std::vector<V3> pts;
    for (int i = 0; i < 16; i++) {
      const double a = (double(i) / 16) * protestant_ts::PI * 2;
      pts.push_back(plane == 'u' ? P(u, v + jsCos(a) * r, y + jsSin(a) * r) : P(u + jsCos(a) * r, v, y + jsSin(a) * r));
    }
    T.poly(pts, col, plane == 'u' ? V3{fu[0] * dir, fu[1] * dir, 0} : V3{fn[0] * dir, fn[1] * dir, 0});
  };

  // protestant.ts:3511 nave: stone walls, steep slate roof, gable ends
  T.prism(rect(AD_NAVE_U0, AD_NAVE_U1, AD_NAVE_V0, AD_NAVE_V1), 0, AD_EAVE, tone(stone, 0.96), AD_SLATE, 1.0, 0.05);
  T.poly({P(AD_NAVE_U0, AD_NAVE_V0, AD_EAVE), P(AD_NAVE_U1, AD_NAVE_V0, AD_EAVE), P(AD_NAVE_U1, vc, AD_RIDGE), P(AD_NAVE_U0, vc, AD_RIDGE)}, AD_SLATE, hOf(Sh, 1));
  T.poly({P(AD_NAVE_U1, AD_NAVE_V1, AD_EAVE), P(AD_NAVE_U0, AD_NAVE_V1, AD_EAVE), P(AD_NAVE_U0, vc, AD_RIDGE), P(AD_NAVE_U1, vc, AD_RIDGE)}, tone(AD_SLATE, 0.92), hOf(Nh, 1));
  T.poly({P(AD_NAVE_U0, AD_NAVE_V0, AD_EAVE), P(AD_NAVE_U0, vc, AD_RIDGE), P(AD_NAVE_U0, AD_NAVE_V1, AD_EAVE)}, tone(stone, 0.94), W);   // west gable wall
  T.prism(rect(AD_NAVE_U0, AD_NAVE_U1, vc - 0.12, vc + 0.12), AD_RIDGE, AD_RIDGE + 0.22, tone(stone, 1.05), tone(stone, 1.05));   // ridge cap
  T.prism(rect(AD_NAVE_U0 - 0.1, AD_NAVE_U1, AD_NAVE_V0 - 0.08, AD_NAVE_V1 + 0.08), AD_EAVE - 0.35, AD_EAVE, tone(stone, 1.14), std::nullopt);   // eaves cornice
  for (double u : AD_BUTT_U) {
    T.prism(rect(u - AD_BUTT_W / 2, u + AD_BUTT_W / 2, AD_NAVE_V1, AD_NAVE_V1 + AD_BUTT_OUT), 0, AD_EAVE + 0.5, tone(stone, 1.08), tone(stone, 1.0));
    T.prism(rect(u - AD_BUTT_W / 2, u + AD_BUTT_W / 2, AD_NAVE_V0 - AD_BUTT_OUT, AD_NAVE_V0), 0, AD_EAVE + 0.5, tone(stone, 1.08), tone(stone, 1.0));
  }
  for (double u : AD_WIN_U) {
    winV(u, AD_NAVE_V1 + 0.03, 1, AD_WIN_Y, AD_WIN_W, AD_WIN_H);
    winV(u, AD_NAVE_V0 - 0.03, -1, AD_WIN_Y, AD_WIN_W, AD_WIN_H);
  }
  {   // protestant.ts:3530 plinth band and string course both sides
    for (const auto& vd : std::array<std::array<double, 2>, 2>{{{AD_NAVE_V1 + 0.04, 1}, {AD_NAVE_V0 - 0.04, -1}}}) {
      const double v = vd[0], dir = vd[1];
      T.poly({P(AD_NAVE_U0, v, 0), P(AD_NAVE_U1, v, 0), P(AD_NAVE_U1, v, 0.9), P(AD_NAVE_U0, v, 0.9)}, tone(stone, 0.8), {fn[0] * dir, fn[1] * dir, 0});
      T.poly({P(AD_NAVE_U0, v, AD_WIN_Y + AD_WIN_H * 0.45), P(AD_NAVE_U1, v, AD_WIN_Y + AD_WIN_H * 0.45), P(AD_NAVE_U1, v, AD_WIN_Y + AD_WIN_H * 0.45 + 0.1), P(AD_NAVE_U0, v, AD_WIN_Y + AD_WIN_H * 0.45 + 0.1)}, tone(stone, 1.12), {fn[0] * dir, fn[1] * dir, 0});
    }
  }

  // protestant.ts:3544 wider west bay on the north side (low, slate)
  T.prism(rect(AD_NAVE_U0, AD_BAY_U1, AD_NAVE_V1, AD_BAY_V1), 0, AD_BAY_H, tone(stone, 0.98), AD_SLATE, 1.0, 0.05);
  T.prism(rect(AD_NAVE_U0, AD_BAY_U1, AD_NAVE_V1, AD_BAY_V1), AD_BAY_H - 0.3, AD_BAY_H, tone(stone, 1.14), std::nullopt);
  winV((AD_NAVE_U0 + AD_BAY_U1) / 2, AD_BAY_V1 + 0.03, 1, 1.8, 1.0, 3.0);

  {   // protestant.ts:3550 front bay: steep gable, tall pointed window, rake bands, finial
    const double u = AD_FAC_U, v0 = AD_FAC_V0, v1 = AD_FAC_V1, vm = (v0 + v1) / 2;
    T.prism(rect(u, AD_NAVE_U0 + 0.2, v0, v1), 0, AD_EAVE, tone(stone, 1.02), AD_SLATE, 1.0, 0.05);
    T.poly({P(u, v0, AD_EAVE), P(u, vm, AD_FAC_APEX), P(u, v1, AD_EAVE)}, tone(stone, 1.0), W);
    const double tail = AD_NAVE_U0 + 1.5, yT = AD_RIDGE - 0.3;
    T.poly({P(u - 0.05, v0, AD_EAVE), P(tail, v0, AD_EAVE), P(tail, vm, yT), P(u - 0.05, vm, AD_FAC_APEX)}, AD_SLATE, hOf(Sh, 1));
    T.poly({P(tail, v1, AD_EAVE), P(u - 0.05, v1, AD_EAVE), P(u - 0.05, vm, AD_FAC_APEX), P(tail, vm, yT)}, tone(AD_SLATE, 0.92), hOf(Nh, 1));
    for (double s : {-1.0, 1.0}) {   // moulded rake bands along the gable
      const double ve = s < 0 ? v0 : v1;
      T.poly({P(u - 0.1, ve, AD_EAVE - 0.1), P(u - 0.1, vm, AD_FAC_APEX - 0.15), P(u - 0.1, vm, AD_FAC_APEX + 0.25), P(u - 0.1, ve + s * 0.25, AD_EAVE + 0.15)}, tone(stone, 1.2), W);
    }
    gothicWindow(T, ENP(u - 0.02, vm), fn, EN{-fu[0], -fu[1]}, AD_FAC_WIN_Y, AD_FAC_WIN_W, AD_FAC_WIN_H, 2, stone, AD_GLASS);
    disc(u - 0.04, vm, AD_FAC_WIN_Y + AD_FAC_WIN_H + 1.3, 0.55, 'u', -1, tone(stone, 1.2));
    disc(u - 0.08, vm, AD_FAC_WIN_Y + AD_FAC_WIN_H + 1.3, 0.38, 'u', -1, AD_GLASS);
    T.poly({P(u - 0.06, v0, 0), P(u - 0.06, v1, 0), P(u - 0.06, v1, 0.9), P(u - 0.06, v0, 0.9)}, tone(stone, 0.8), W);
    // buttress on the right corner, stepped
    T.prism(rect(u - 0.35, u, v1 - 0.9, v1 + 0.0), 0, AD_EAVE + 0.6, tone(stone, 1.1), tone(stone, 1.0));
    T.prism(rect(u - 0.45, u, v0, v0 + 0.8), 0, AD_EAVE + 0.4, tone(stone, 1.1), tone(stone, 1.0));
    // finial and cross on the apex
    const EN c = ENP(u + 0.3, vm);
    T.prism(protestant_ts::rectPoly(c, 0.3, 4), AD_FAC_APEX - 0.1, AD_FAC_APEX + 0.9, tone(stone, 1.1), tone(stone, 1.0));
    T.prism(protestant_ts::rectPoly(c, 0.06, 4), AD_FAC_APEX + 0.9, AD_FAC_APEX + 2.1, AD_IRON, AD_IRON);
    T.prism(protestant_ts::rectPoly(c, 0.05, 4), AD_FAC_APEX + 1.5, AD_FAC_APEX + 1.6, AD_IRON, AD_IRON);
  }

  {   // protestant.ts:3579 porch at the left foot: gabled, arched door in its front
    const double u = AD_PORCH_U, v0 = AD_PORCH_V0, v1 = AD_PORCH_V1, vm = (v0 + v1) / 2, u1 = AD_FAC_U + 0.3;
    T.prism(rect(u, u1, v0, v1), 0, AD_PORCH_EAVE, tone(stone, 1.0), AD_SLATE, 1.0, 0.05);
    T.poly({P(u, v0, AD_PORCH_EAVE), P(u, vm, AD_PORCH_APEX), P(u, v1, AD_PORCH_EAVE)}, tone(stone, 1.02), W);
    T.poly({P(u - 0.05, v0, AD_PORCH_EAVE), P(u1, v0, AD_PORCH_EAVE), P(u1, vm, AD_PORCH_APEX - 0.3), P(u - 0.05, vm, AD_PORCH_APEX)}, AD_SLATE, hOf(Sh, 1));
    T.poly({P(u1, v1, AD_PORCH_EAVE), P(u - 0.05, v1, AD_PORCH_EAVE), P(u - 0.05, vm, AD_PORCH_APEX), P(u1, vm, AD_PORCH_APEX - 0.3)}, tone(AD_SLATE, 0.92), hOf(Nh, 1));
    for (double s : {-1.0, 1.0}) {
      const double ve = s < 0 ? v0 : v1;
      T.poly({P(u - 0.08, ve, AD_PORCH_EAVE - 0.05), P(u - 0.08, vm, AD_PORCH_APEX - 0.1), P(u - 0.08, vm, AD_PORCH_APEX + 0.22), P(u - 0.08, ve - s * -0.2, AD_PORCH_EAVE + 0.15)}, tone(stone, 1.2), W);
    }
    auto arch = [&](double w, double h, const Rgb& col, double off, double y0) {
      ogive(T, ENP(u, vm), fn, EN{-fu[0], -fu[1]}, y0, w, h, col, off);
    };
    arch(AD_DOOR_W + 0.9, AD_DOOR_H + 0.6, tone(stone, 1.2), 0.03, 0.0);
    arch(AD_DOOR_W + 0.35, AD_DOOR_H + 0.2, tone(stone, 0.88), 0.06, 0.0);
    arch(AD_DOOR_W, AD_DOOR_H, AD_DOOR, 0.1, 0.0);
    disc(u - 0.04, vm, AD_PORCH_EAVE + 0.6, 0.35, 'u', -1, tone(stone, 1.2));
    disc(u - 0.08, vm, AD_PORCH_EAVE + 0.6, 0.22, 'u', -1, AD_GLASS);
    for (double s : {-1.0, 1.0}) T.prism(rect(u - 0.35, u + 0.1, vm + s * 1.55 - 0.2, vm + s * 1.55 + 0.2), 0, AD_PORCH_EAVE + 0.2, tone(stone, 1.1), tone(stone, 1.0));   // corner buttresses
    winV((u + u1) / 2, v1 + 0.02, 1, 1.2, 0.7, 2.0);
  }

  {   // protestant.ts:3606 tower: square shaft, string courses, louvred belfry, corner buttresses, pinnacles, slim spire
    const double u0 = AD_TW_U0, u1 = AD_TW_U1, v0 = AD_TW_V0, v1 = AD_TW_V1, uc = (u0 + u1) / 2, vm = (v0 + v1) / 2;
    T.prism(rect(u0, u1, v0, v1), 0, AD_TW_BODY, tone(stone, 1.0), tone(stone, 0.86), 1.0, 0.05);
    T.prism(rect(u0 - 0.05, u1 + 0.05, v0 - 0.05, v1 + 0.05), AD_TW_BODY - 0.5, AD_TW_BODY, tone(stone, 1.15), std::nullopt);
    for (double y : {4.2, 9.5, AD_TW_BELFRY - 0.7}) T.prism(rect(u0 - 0.06, u1 + 0.06, v0 - 0.06, v1 + 0.06), y, y + 0.14, tone(stone, 1.15), tone(stone, 1.1));
    for (const EN& corner : std::array<EN, 4>{{{u0, v0}, {u1, v0}, {u0, v1}, {u1, v1}}}) {   // corner buttresses: two steps
      const double cu = corner[0], cv = corner[1];
      const double su = cu == u0 ? -1 : 1, sv = cv == v0 ? -1 : 1;
      T.prism(rect(jsMin(cu, cu + su * 0.5), jsMax(cu, cu + su * 0.5), jsMin(cv, cv + sv * 0.5), jsMax(cv, cv + sv * 0.5)), 0, AD_TW_BELFRY - 0.7, tone(stone, 1.08), tone(stone, 1.0));
      T.prism(rect(jsMin(cu, cu + su * 0.3), jsMax(cu, cu + su * 0.3), jsMin(cv, cv + sv * 0.3), jsMax(cv, cv + sv * 0.3)), AD_TW_BELFRY - 0.7, AD_TW_BODY - 0.5, tone(stone, 1.08), tone(stone, 1.0));
    }
    // faces: east (u1), north (v1), south (v0). A lancet low down, a clock disc, paired belfry openings.
    winU(u1 + 0.02, vm, 1, 5.0, 0.9, 3.4);
    winV(uc, v1 + 0.02, 1, 5.0, 0.9, 3.4);
    winV(uc, v0 - 0.02, -1, 5.0, 0.9, 3.4);
    for (const auto& df : std::array<std::pair<int, char>, 3>{{{1, 'u'}, {1, 'n'}, {-1, 's'}}}) {   // face: u = east, n = north, s = south
      const int dir = df.first;
      const char face = df.second;
      for (double k : {-1.0, 1.0}) {
        const double off = k * 1.15;
        if (face == 'u') winU(u1 + 0.02, vm + off * 1.1, dir, AD_TW_BELFRY, 1.05, 4.2);
        else winV(uc + off, dir == 1 ? v1 + 0.02 : v0 - 0.02, dir, AD_TW_BELFRY, 1.05, 4.2);
      }
    }
    disc(u1 + 0.03, vm, 10.9, 0.62, 'u', 1, tone(stone, 1.2));
    disc(u1 + 0.06, vm, 10.9, 0.46, 'u', 1, Rgb{0.9, 0.88, 0.8});
    disc(uc, v1 + 0.03, 10.9, 0.62, 'v', 1, tone(stone, 1.2));
    disc(uc, v1 + 0.06, 10.9, 0.46, 'v', 1, Rgb{0.9, 0.88, 0.8});
    // pinnacles at the four corners of the parapet
    for (const EN& pc : std::array<EN, 4>{{{u0 + 0.35, v0 + 0.35}, {u1 - 0.35, v0 + 0.35}, {u0 + 0.35, v1 - 0.35}, {u1 - 0.35, v1 - 0.35}}}) {
      const EN c = ENP(pc[0], pc[1]);
      const double top = AD_TW_BODY + 1.4;
      T.prism(protestant_ts::rectPoly(c, 0.32, 4), AD_TW_BODY, top, tone(stone, 1.1), tone(stone, 1.0));
      const std::vector<EN> q = protestant_ts::rectPoly(c, 0.34, 4);
      for (int i = 0; i < 4; i++)
        T.poly({V3{q[i][0], q[i][1], top}, V3{q[(i + 1) % 4][0], q[(i + 1) % 4][1], top}, V3{c[0], c[1], top + 1.1}}, tone(stone, 1.05), V3{q[i][0] - c[0], q[i][1] - c[1], 0.6});
    }
    // spire: four-sided, with a ring of small gablets, cross on top
    const double su0 = u0 + AD_SPIRE_IN, su1 = u1 - AD_SPIRE_IN, sv0 = v0 + AD_SPIRE_IN, sv1 = v1 - AD_SPIRE_IN, y0 = AD_TW_BODY, ya = y0 + AD_SPIRE;
    T.prism(rect(su0, su1, sv0, sv1), y0, y0 + 0.5, tone(stone, 1.05), std::nullopt);
    const V3 ap = P(uc, vm, ya), a = P(su0, sv0, y0 + 0.5), b = P(su1, sv0, y0 + 0.5), c2 = P(su1, sv1, y0 + 0.5), d = P(su0, sv1, y0 + 0.5);
    // protestant.ts:3648 (the TS slate shades are computed but unused)
    const std::array<std::array<V3, 3>, 4> sides = {{{a, b, Sh}, {b, c2, Eh}, {c2, d, Nh}, {d, a, W}}};
    for (int i = 0; i < 4; i++) T.poly({sides[i][0], sides[i][1], ap}, tone(stone, 0.9 + i * 0.03), hOf(sides[i][2], 0.7));
    for (int gi = 0; gi < 3; gi++) {   // gablets low on the spire
      const double gu = gi == 0 ? uc : gi == 1 ? uc : u1 - 0.55;
      const double gv = gi == 0 ? v0 + 0.55 : gi == 1 ? v1 - 0.55 : vm;
      const V3 h = gi == 0 ? Sh : gi == 1 ? Nh : Eh;
      const bool across = gi != 2;   // the TS picks the across-axis when h is not Eh
      const double w = 0.9;
      const V3 pA = across ? P(gu - w / 2, gv, y0 + 0.5) : P(gu, gv - w / 2, y0 + 0.5);
      const V3 pB = across ? P(gu + w / 2, gv, y0 + 0.5) : P(gu, gv + w / 2, y0 + 0.5);
      const V3 pT = P(gu, gv, y0 + 3.4);
      T.poly({pA, pB, pT}, tone(stone, 1.15), h);
    }
    const EN top = ENP(uc, vm);
    T.prism(protestant_ts::rectPoly(top, 0.06, 4), ya, ya + 1.5, AD_IRON, AD_IRON);
    T.prism(protestant_ts::rectPoly(top, 0.05, 4), ya + 0.9, ya + 1.0, AD_IRON, AD_IRON);
  }
}

}  // namespace geo
