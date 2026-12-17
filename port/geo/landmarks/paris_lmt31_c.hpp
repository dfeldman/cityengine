// lmT31 (c): paris/catholic/*.ts churches over churchKit (paris_catholic_common.hpp). Line-by-line; `// file.ts:N` tags.
// Each builder's constants live in its own namespace under geo::lmt31::c_ts. `solid(..., null, ...)` is std::nullopt.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_catholic_common.hpp"

namespace geo {
namespace lmt31 {
namespace c_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
constexpr double PI = 3.141592653589793;
inline const std::optional<Rgb> NOTOP = std::nullopt;

// ================================================================ sainte-rosalie.ts
namespace rosalie {
constexpr double AXIS_DEG = -55;  // :25
constexpr double FRONT_U0 = -15.5, FRONT_U1 = -3, FRONT_V0 = -14, FRONT_V1 = 9.5, FRONT_H = 9.2;
constexpr double NAVE_U0 = -4, NAVE_U1 = 21, NAVE_V0 = -8.8, NAVE_V1 = 7.6, EAVE_H = 11.4, RIDGE_H = 16.6;
constexpr double ANNEX_U0 = 6, ANNEX_U1 = 21.5, ANNEX_V1 = 11.5, ANNEX_H = 9;
constexpr double DOORS_V[3] = {-9.5, -2.5, 4.5};
constexpr double DOOR_W = 2.6, DOOR_H = 3.6;
constexpr double OCULI_U[3] = {3.5, 9.5, 15.5};
constexpr double OCULUS_R = 1.7, OCULUS_Y = 7.6;
constexpr double MERLON_STEP = 1.15, MERLON_H = 0.55;
inline const std::vector<EN>& RING() {
  static const std::vector<EN> r = {{2.9, 14.9}, {-0.9, 19.5}, {-1.1, 19.6}, {-7.7, 14.2}, {-6.1, 12.4}, {-8.0, 10.9}, {-8.5, 11.7}, {-13.4, 7.6}, {-14.0, 7.1}, {-13.0, 5.8}, {-15.3, 4.0}, {-17.1, 2.5}, {-18.9, 0.5}, {-14.0, -5.4}, {-13.4, -5.2}, {-11.0, -3.1}, {-10.6, -2.2}, {-6.8, -7.0}, {-7.5, -7.5}, {-6.4, -7.4}, {-4.9, -9.4}, {-2.9, -11.8}, {-2.6, -12.2}, {-0.9, -14.3}, {-0.6, -14.7}, {1.0, -16.7}, {1.4, -17.2}, {2.6, -18.6}, {4.4, -18.6}, {4.8, -20.1}, {9.3, -17.9}, {12.3, -16.5}, {20.0, -12.8}, {16.5, -5.7}, {15.2, -3.0}, {13.2, 1.2}, {9.8, -1.5}, {5.3, 3.9}, {7.4, 5.5}, {5.3, 8.0}, {3.3, 6.4}, {1.2, 8.9}, {5.2, 12.1}};
  return r;
}
}  // namespace rosalie
inline void sainteRosalie(MeshBuilder& out, const Fit& fit) {  // :43
  using namespace rosalie;
  const enframe::Frame F = enframe::registerRing(RING(), fit);
  enframe::Tools T = enframe::tools(out, F);
  const Rgb plaster = hex("#e9e1cc"), stone = hex("#cdb88c"), trim = hex("#d9ccaa"), roofC = hex("#555c68"), glass = hex("#3a4660"), door = hex("#6b3f26"), shutter = hex("#e8e6dc"), dark = hex("#2c2c30");
  const ChurchKit k(AXIS_DEG, T, roofC, stone, trim, 16, 0.5, 0.35);
  const double ncv = (NAVE_V0 + NAVE_V1) / 2, nhalf = (NAVE_V1 - NAVE_V0) / 2;
  const std::optional<Rgb> none;

  k.solid(FRONT_U0, FRONT_U1, FRONT_V0, FRONT_V1, 0, FRONT_H, plaster, shade(plaster, 0.85), 2);
  k.cornice(FRONT_U0, FRONT_U1, FRONT_V0, FRONT_V1, FRONT_H, 0.55, 0.45);
  for (const double v : DOORS_V) {
    k.decal(FRONT_U0, v, -1, 0, 0.05, k.round(0, 0, DOOR_W + 0.6, DOOR_H + 0.3), trim);
    k.decal(FRONT_U0, v, -1, 0, 0.1, k.round(0, 0, DOOR_W, DOOR_H), dark);
    k.decal(FRONT_U0, v, -1, 0, 0.14, k.round(0, 0, DOOR_W * 0.55, DOOR_H * 0.88), door);
    k.decal(FRONT_U0, v, -1, 0, 0.05, {{-0.7, 5.3}, {0.7, 5.3}, {0.7, 7.6}, {-0.7, 7.6}}, glass);
    for (const int s : {-1, 1}) k.decal(FRONT_U0, v, -1, 0, 0.09, {{s * 0.75, 5.2}, {s * 1.5, 5.2}, {s * 1.5, 7.7}, {s * 0.75, 7.7}}, shutter);
  }

  k.solid(NAVE_U0, NAVE_U1, NAVE_V0, NAVE_V1, 0, EAVE_H, plaster, none, 2);
  k.cornice(NAVE_U0 + 0.3, NAVE_U1, NAVE_V0, NAVE_V1, EAVE_H, 0.5, 0.3);
  k.ridge('u', NAVE_U0 - 0.3, NAVE_U1, ncv, nhalf + 0.1, EAVE_H, RIDGE_H);
  k.solid(NAVE_U0 - 0.35, NAVE_U0 + 0.2, NAVE_V0, NAVE_V1, FRONT_H, EAVE_H, stone, std::optional<Rgb>(stone), 3);
  k.gable('v', NAVE_U0 - 0.35, ncv, nhalf, EAVE_H, RIDGE_H, -1, stone);
  k.gable('v', NAVE_U1, ncv, nhalf, EAVE_H, RIDGE_H, 1, plaster);
  const double gu = NAVE_U0 - 0.36;
  k.decal(gu, ncv, -1, 0, 0.04, k.disc(0, 11.2, 2.15), trim); k.decal(gu, ncv, -1, 0, 0.08, k.disc(0, 11.2, 1.75), glass);
  k.decal(gu, ncv, -1, 0, 0.12, {{-0.1, 9.45}, {0.1, 9.45}, {0.1, 12.95}, {-0.1, 12.95}}, trim); k.decal(gu, ncv, -1, 0, 0.12, {{-1.75, 11.1}, {1.75, 11.1}, {1.75, 11.3}, {-1.75, 11.3}}, trim);
  k.decal(gu, ncv, -1, 0, 0.06, {{0, 14.3}, {0.85, 15.0}, {0, 15.7}, {-0.85, 15.0}}, trim);
  const int nm = (int)std::floor(nhalf / MERLON_STEP);
  for (int i = 0; i <= nm; i++) for (const int s : {-1, 1}) {
    const double f = (double)i / nm, v = ncv + s * (nhalf * (1 - f)), h = EAVE_H + (RIDGE_H - EAVE_H) * f;
    k.solid(NAVE_U0 - 0.5, NAVE_U0 + 0.1, v - 0.3, v + 0.3, h - 0.1, h + MERLON_H + 0.3, stone, std::optional<Rgb>(trim), 1);
  }
  for (const int s : {-1, 1}) k.solid(NAVE_U0 - 0.7, NAVE_U0 + 0.35, ncv + s * (nhalf + 0.4) - 0.5, ncv + s * (nhalf + 0.4) + 0.5, FRONT_H - 0.3, EAVE_H + 2.2, stone, std::optional<Rgb>(trim), 2);
  k.solid(NAVE_U0 - 0.5, NAVE_U0 + 0.1, ncv - 0.35, ncv + 0.35, RIDGE_H, RIDGE_H + 1.4, stone, std::optional<Rgb>(trim), 1);
  for (const int s : {-1, 1}) {
    const double vw = s > 0 ? NAVE_V1 : NAVE_V0;
    for (const double u : OCULI_U) {
      k.decal(u, vw, 0, s, 0.05, k.disc(0, OCULUS_Y, OCULUS_R + 0.3), trim); k.decal(u, vw, 0, s, 0.1, k.disc(0, OCULUS_Y, OCULUS_R), glass);
      k.decal(u, vw, 0, s, 0.14, {{-OCULUS_R, OCULUS_Y - 0.06}, {OCULUS_R, OCULUS_Y - 0.06}, {OCULUS_R, OCULUS_Y + 0.06}, {-OCULUS_R, OCULUS_Y + 0.06}}, trim);
      k.decal(u, vw, 0, s, 0.14, {{-0.06, OCULUS_Y - OCULUS_R}, {0.06, OCULUS_Y - OCULUS_R}, {0.06, OCULUS_Y + OCULUS_R}, {-0.06, OCULUS_Y + OCULUS_R}}, trim);
      k.decal(u, vw, 0, s, 0.06, {{-1.0, 2.6}, {1.0, 2.6}, {1.0, 4.0}, {-1.0, 4.0}}, glass);
    }
    for (const double u : {0.0, 6.5, 12.5, 18.5}) k.solid(u - 0.35, u + 0.35, s > 0 ? NAVE_V1 : NAVE_V0 - 0.3, s > 0 ? NAVE_V1 + 0.3 : NAVE_V0, 0, EAVE_H - 0.5, shade(plaster, 0.96), none, 1);
  }

  k.solid(ANNEX_U0, ANNEX_U1, NAVE_V1, ANNEX_V1, 0, ANNEX_H, shade(plaster, 0.97), shade(plaster, 0.78), 2);
  k.cornice(ANNEX_U0, ANNEX_U1, NAVE_V1, ANNEX_V1, ANNEX_H, 0.4, 0.25);
  for (const double u : {9.0, 14.0, 19.0}) k.decal(u, ANNEX_V1, 0, 1, 0.05, {{-0.6, 3}, {0.6, 3}, {0.6, 5.2}, {-0.6, 5.2}}, glass);
  k.decal(NAVE_U1, ncv, 1, 0, 0.05, k.round(0, 0, 2.0, 3.4), dark);
}

}  // namespace c_ts
}  // namespace lmt31
}  // namespace geo
