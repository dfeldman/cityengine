// lmT19: paris/monuments/memorial-shoah.ts memorialShoah. Line-by-line; names in geo::lmt19::shoah_ts.
#pragma once
#include <cmath>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"

namespace geo {
namespace lmt19 {
namespace shoah_ts {
using palaces::rectOn;
// memorial-shoah.ts:25
constexpr double HX = 11.5, HZ = 22.05;
inline const Rgb PALE = hex("#ddd6c3"), GRANITE = hex("#7a7a76"), STEEL = hex("#2c3034"), ROOF = hex("#34383b"), COURT = hex("#a9a497"), NAMES = hex("#c9c2ae"), BRONZE = hex("#3f4a42"), GLASS = hex("#242a2f");
// memorial-shoah.ts:36
inline const Ring& MAIN() { static const Ring v = monuments::ring({-3.0, 12.2, 8.7, 12.2, 8.7, 10.5, 11.4, 10.5, 11.4, 1.5, -2.9, 1.6, -2.9, 1.8, -5.3, 1.8, -5.3, 1.5, -10.7, 1.4, -10.9, 8.8, -5.2, 9.0, -5.2, 12.1}); return v; }
// memorial-shoah.ts:43
inline void shoah(MeshBuilder& out) {
  block(out, -10.4, 11.3, -22.0, 1.5, 0, 0.56, COURT);
  monuments::walls(out, monuments::ccw(MAIN()), 0, 19.2, PALE, &ROOF);
  block(out, -11.0, 11.5, 1.3, 1.5, 18.9, 19.3, shade(PALE, 1.04));
  rectOn(out, Face::mz, 1.4, -10.4, 11.1, 0.6, 4.2, GLASS, 0.05);
  rectOn(out, Face::mz, 1.4, -8.0, 8.5, 16.3, 17.4, GLASS, 0.05);
  for (int i = 1; i < 12; i++) rectOn(out, Face::mz, 1.4, -10.4 + i * 1.8 - 0.05, -10.4 + i * 1.8 + 0.05, 0.6, 4.2, PALE, 0.08);
  block(out, -2.1, 11.3, -22.0, -18.1, 0, 3.8, GRANITE);
  block(out, -2.3, 11.5, -22.2, -18.0, 3.8, 4.15, ROOF);
  rectOn(out, Face::mz, -22.0, 1.0, 3.6, 1.5, 2.3, GLASS, 0.05);
  for (double x = -10.4; x < -2.1; x += 0.28) block(out, x, x + 0.07, -22.0, -21.9, 0, 3.8, STEEL);
  for (double y : {0.6, 3.75}) block(out, -10.4, -2.1, -22.02, -21.88, y, y + 0.1, STEEL);
  for (double x : {-10.4, -7.6, -4.8, -2.1}) block(out, x - 0.08, x + 0.08, -22.04, -21.86, 0, 3.85, STEEL);
  for (double x = 4.6; x < 8.4; x += 0.3) block(out, x, x + 0.07, -22.08, -22.0, 0.3, 3.5, STEEL);
  block(out, 11.0, 11.4, -18.1, 1.5, 0, 4.0, NAMES);
  block(out, -10.4, -10.0, -22.0, 1.5, 0, 4.0, NAMES);
  block(out, -9.8, -9.3, -18.0, -2.0, 0.56, 2.7, NAMES);
  block(out, 8.2, 8.7, -16.0, -2.0, 0.56, 2.7, NAMES);
  for (int k = 0; k < 4; k++) {
    rectOn(out, Face::px, -9.3, -17.6, -2.4, 1.0 + k * 0.42, 1.08 + k * 0.42, shade(NAMES, 0.72), 0.02);
    rectOn(out, Face::mx, 8.2, -15.6, -2.4, 1.0 + k * 0.42, 1.08 + k * 0.42, shade(NAMES, 0.72), 0.02);
  }
  prism(out, 0.6, -8.5, 0.56, 0.78, 3.0, 24, shade(COURT, 0.9), FIXED, 3.0, true);
  prism(out, 0.6, -8.5, 0.78, 4.4, 2.1, 24, BRONZE, FIXED, 2.1, true);
  for (int k = 0; k < 4; k++) prism(out, 0.6, -8.5, 1.4 + k * 0.75, 1.47 + k * 0.75, 2.13, 24, shade(BRONZE, 1.35), FIXED, 2.13, false);
}
}  // namespace shoah_ts

// memorial-shoah.ts:38
inline void memorialShoah(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, shoah_ts::HX, shoah_ts::HZ, [](MeshBuilder& q) { shoah_ts::shoah(q); }); }
}  // namespace lmt19
}  // namespace geo
