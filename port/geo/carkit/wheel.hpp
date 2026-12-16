// carkit/wheel.hpp — assetkit/carkit/src/geometry/wheel.ts: the one wheel every vehicle shares (radius 1, width 1, axle along x, outer face at +x).
#pragma once
#include "../js_trig.hpp"
#include "builder.hpp"

namespace geo {
namespace carkit {

constexpr Rgb WHEEL_TYRE{0.11, 0.11, 0.12};      // wheel.ts:11 TYRE
constexpr Rgb WHEEL_SIDEWALL{0.16, 0.16, 0.17};  // SIDEWALL
constexpr Rgb WHEEL_RIM{0.86, 0.87, 0.88};       // RIM
constexpr Rgb WHEEL_RIM_DARK{0.22, 0.23, 0.25};  // RIM_DARK
constexpr Rgb WHEEL_HUB{0.62, 0.63, 0.65};       // HUB
constexpr int WHEEL_SIDES = 14;
inline int wheelSides = WHEEL_SIDES;  // runtime override (mobile profile builds fewer sides)                  // wheel.ts:17

// wheel.ts:20  PROFILE: the cross-section from the inner hub, round the tyre, to the outer hub: (x along the axle, radius)
constexpr double WHEEL_PROFILE[13][2] = {{-0.5, 0}, {-0.5, 0.6}, {-0.5, 0.86}, {-0.42, 0.97}, {-0.3, 1}, {0.3, 1}, {0.42, 0.97}, {0.5, 0.86}, {0.5, 0.7},
                                         {0.42, 0.66}, {0.45, 0.22}, {0.5, 0.18}, {0.5, 0}};

// wheel.ts:25
inline Builder buildWheel() {
  Builder out;
  out.alpha = 0;
  const int n = wheelSides;
  const double PI = 3.141592653589793;  // Math.PI
  for (int i = 0; i < 12; i++) {
    double x0 = WHEEL_PROFILE[i][0], r0 = WHEEL_PROFILE[i][1];
    double x1 = WHEEL_PROFILE[i + 1][0], r1 = WHEEL_PROFILE[i + 1][1];
    double dx = x1 - x0, dr = r1 - r0;
    for (int j = 0; j < n; j++) {
      double a0 = ((double)j / n) * PI * 2, a1 = ((double)(j + 1) / n) * PI * 2;
      double am = (a0 + a1) / 2;
      auto p = [](double x, double r, double a) -> V3 { return {x, jsCos(a) * r, jsSin(a) * r}; };
      V3 hint{-dr, dx * jsCos(am), dx * jsSin(am)};
      // 0-2 inner face, 3-5 tread, 6-7 outer sidewall, 8 rim lip, 9 the spoked dish, 10+ hub
      Rgb colour = WHEEL_TYRE;
      if (i <= 1 || i == 7) colour = WHEEL_SIDEWALL;
      if (i == 8) colour = WHEEL_RIM;
      if (i == 9) colour = j % 2 == 0 ? WHEEL_RIM : WHEEL_RIM_DARK;
      if (i >= 10) colour = WHEEL_HUB;
      out.quadToward(p(x0, r0, a0), p(x1, r1, a0), p(x1, r1, a1), p(x0, r0, a1), hint, Role::FIXED, colour);
    }
  }
  return out;
}

}  // namespace carkit
}  // namespace geo
