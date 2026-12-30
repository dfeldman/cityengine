// landmarks/sf/ybi-light.ts — ybiLightTower, ybiFogSignal, limePointLight, pointDiabloLight. `// ybi-light.ts:N`.
#pragma once
#include <cmath>
#include <string>
#include "kit.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_lmt5_ybi_light_ts {

constexpr Rgb WHITE{0.94, 0.94, 0.92};  // :25
constexpr Rgb RED{0.7, 0.22, 0.18};
constexpr Rgb DARK{0.16, 0.18, 0.2};

// ybi-light.ts:29
inline void ybiLightTower(MeshBuilder& out, const Fit&) {
  const double st = surfaceTag("clapboard"), metal = surfaceTag("metal");
  const double W = 1.9, H = 7.5;
  box(out, 0, H / 2, 0, W, H / 2, W, WHITE, st);
  for (int s = 0; s < 4; s++) {  // :34
    const double a = (s * M_PI) / 2, nx = jsSin(a), nz = jsCos(a);
    for (double y : {2.2, 5.2}) box(out, nx * (W + 0.02), y, nz * (W + 0.02), std::fabs(nz) * 0.35 + 0.02, 0.55, std::fabs(nx) * 0.35 + 0.02, DARK, 0);
  }
  box(out, 0, H + 0.1, 0, W + 0.5, 0.1, W + 0.5, WHITE, st);  // :39
  const double sg[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto& d : sg) {
    const double sx = d[0], sz = d[1];
    box(out, sx * (W + 0.45), H + 0.65, sz * (W + 0.45), sx != 0 ? 0.03 : W + 0.48, 0.03, sz != 0 ? 0.03 : W + 0.48, DARK, metal);
    box(out, sx * (W + 0.45), H + 0.4, sz * (W + 0.45), sx != 0 ? 0.02 : W + 0.48, 0.02, sz != 0 ? 0.02 : W + 0.48, DARK, metal);
  }
  prism(out, 0, 0, H + 0.2, H + 0.9, 1.15, 8, WHITE, st);  // :45
  prism(out, 0, 0, H + 0.9, H + 2.3, 1.05, 8, DARK, surfaceTag("glass"));
  prism(out, 0, 0, H + 2.3, H + 3.2, 1.35, 8, RED, metal, 0.15);
  prism(out, 0, 0, H + 3.2, H + 3.7, 0.08, 6, DARK, metal, 0.02);
}

// ybi-light.ts:52
inline void ybiFogSignal(MeshBuilder& out, const Fit& fit) {
  const double st = surfaceTag("clapboard"), conc = surfaceTag("concrete");
  const double hx = jsMax(2.6, fit.hx), hz = jsMax(3.5, fit.hz);
  box(out, 0, -1.5, hz + 1, hx + 9, 2.5, 2.2, WHITE, conc);
  box(out, 0, -0.9, 0, hx + 3, 1.9, hz + 1.5, WHITE, conc);
  box(out, 0, 1.6, 0, hx, 1.6, hz, WHITE, st);
  roof(out, -hx - 0.3, hx + 0.3, -hz - 0.3, hz + 0.3, 3.2, 1.8, hx + 0.3, 0, RED);
  for (double u : {-0.9, 0.9}) box(out, u, 1.8, hz + 0.02, 0.35, 0.55, 0.03, DARK, 0);
}

// ybi-light.ts:72
inline void limePointLight(MeshBuilder& out, const Fit&) {
  const double conc = surfaceTag("concrete"), rock = surfaceTag("concrete"), metal = surfaceTag("metal");
  const Rgb CHERT{0.48, 0.27, 0.2}, GREY{0.66, 0.65, 0.61}, RUST{0.5, 0.24, 0.18};
  prism(out, 0, 4, -2, 3, 9, 7, CHERT, rock, 7);
  prism(out, 0, -8, -2, 4, 8, 6, CHERT, rock, 6);
  prism(out, 1, 14, -2, 2.5, 6, 6, CHERT, rock, 5);
  box(out, -3, 4, -10, 1.5, 2, 8, GREY, conc);
  box(out, -3, 6.1, -10, 1.6, 0.1, 8, {0.5, 0.49, 0.46}, conc);
  box(out, 0, 5.5, 2, 3.2, 3, 3, GREY, conc);
  box(out, 0, 5.2, 9, 3.4, 2.7, 4, RUST, surfaceTag("brick"));
  box(out, 0, 2.6, 9, 3.6, 1.2, 4.2, GREY, conc);
  roof(out, -3.6, 3.6, 4.8, 13.2, 7.9, 1.4, 3.6, 0, {0.48, 0.22, 0.17});
  for (double u : {-1.6, 0.0, 1.6}) box(out, u, 5.6, 13.02, 0.35, 0.6, 0.03, DARK, 0);
  const double fr[4][2] = {{2.6, 11.6}, {3.2, 11.6}, {2.6, 12.2}, {3.2, 12.2}};
  for (const auto& d : fr) box(out, d[0], 9.6, d[1], 0.04, 1.7, 0.04, {0.75, 0.75, 0.73}, metal);
  box(out, 2.9, 11.4, 11.9, 0.35, 0.2, 0.35, WHITE, metal);
  box(out, 3.6, 6.4, 13.4, 0.04, 0.5, 1.5, {0.7, 0.7, 0.7}, metal);
}

// ybi-light.ts:103
inline void pointDiabloLight(MeshBuilder& out, const Fit&) {
  const double rock = surfaceTag("concrete"), metal = surfaceTag("metal"), st = surfaceTag("clapboard");
  const Rgb ROCK{0.34, 0.29, 0.24};
  const double H = 16;
  prism(out, 0, 0, -2, H * 0.45, 12, 7, ROCK, rock, 10);
  prism(out, -3, 2, H * 0.3, H * 0.8, 6.5, 6, {0.3, 0.26, 0.22}, rock, 5);
  prism(out, 3, -2, H * 0.3, H * 0.85, 6, 5, {0.38, 0.32, 0.26}, rock, 4.5);
  prism(out, 0, -1, H * 0.6, H, 4.5, 6, ROCK, rock, 3.2);
  prism(out, 4, 5, -2, 5, 4, 5, {0.3, 0.26, 0.22}, rock, 2.5);
  box(out, 0, H + 1.3, 0, 2, 1.3, 1.6, WHITE, st);
  box(out, 0, H + 2.7, 0, 2.3, 0.12, 1.9, {0.55, 0.55, 0.55}, metal);
  box(out, 0, H + 0.6, 3.2, 3, 0.04, 0.04, {0.7, 0.7, 0.7}, metal);
  box(out, 3.2, H + 3, -0.5, 0.08, 3, 0.08, {0.8, 0.8, 0.78}, metal);
  box(out, 3.2, H + 6.1, -0.5, 0.35, 0.3, 0.35, WHITE, metal);
  box(out, 3.2, H + 7.3, -0.5, 0.03, 1, 0.03, DARK, metal);
  for (int k = 0; k <= 22; k++) {  // :126
    const double t = k / 22.0, y = H * (1 - t) + 0.5 * t, zz = 4 + t * 9.5;
    box(out, -0.6, y, zz, 0.6, 0.04, 0.12, {0.75, 0.75, 0.73}, metal);
  }
  for (double sx : {-1.25, 0.05}) for (int k = 0; k < 11; k++) {
    const double t0 = k / 11.0, t1 = (k + 1) / 11.0;
    box(out, -0.6 + sx + 0.6, (H * (1 - t0) + H * (1 - t1)) / 2 + 0.5, 4 + (t0 + t1) / 2 * 9.5, 0.04, H / 22 + 0.2, 0.45, {0.7, 0.7, 0.68}, metal);
  }
  box(out, -0.6, 0.6, 14.5, 1.6, 0.6, 1.2, {0.2, 0.2, 0.2}, metal);
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "ybiLightTower") ybiLightTower(out, f);
  else if (k == "ybiFogSignal") ybiFogSignal(out, f);
  else if (k == "limePointLight") limePointLight(out, f);
  else if (k == "pointDiabloLight") pointDiabloLight(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "ybiLightTower" || k == "ybiFogSignal" || k == "limePointLight" || k == "pointDiabloLight"; }

}  // namespace sf_lmt5_ybi_light_ts
}  // namespace geo
