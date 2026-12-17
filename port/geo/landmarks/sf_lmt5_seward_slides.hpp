// landmarks/sf/seward-slides.ts — sewardSlides. `// seward-slides.ts:N`. out.grounds.push goes to MeshBuilder::grounds.
#pragma once
#include <cmath>
#include <string>
#include "kit.hpp"
#include "fit.hpp"

namespace geo {
namespace sf_lmt5_seward_slides_ts {

constexpr Rgb CONCRETE{0.5, 0.5, 0.46};  // seward-slides.ts:17
constexpr Rgb POLISHED{0.58, 0.58, 0.55};
constexpr Rgb PATH{0.66, 0.65, 0.62};
constexpr Rgb RED{0.82, 0.12, 0.1};
constexpr Rgb YELLOW{0.95, 0.8, 0.12};
constexpr Rgb STUMP{0.18, 0.3, 0.22};
constexpr Rgb SAND{0.78, 0.7, 0.52};
constexpr Rgb CARDBOARD{0.62, 0.47, 0.3};

constexpr double L = 26;  // :28
constexpr double CHUTE = 0.7;
constexpr double WALL = 0.16;
// seward-slides.ts:32
inline double swing(double z) {
  const double t = (z + L / 2) / L;
  return 1.6 * jsSin(t * M_PI * 2) * jsSin(t * M_PI);
}

// seward-slides.ts:38
inline void hoop(MeshBuilder& out, double x, double z, double half, double h, const Rgb& a, const Rgb& b) {
  const int N = 10;
  for (int i = 0; i < N; i++) {
    const double t0 = ((double)i / N) * M_PI, t1 = ((double)(i + 1) / N) * M_PI;
    auto p = [&](double t) -> V3 { return {x - jsCos(t) * half, h - half + jsSin(t) * half, z}; };
    strut(out, p(t0), p(t1), 0.07, 0.07, i < N / 2.0 ? a : b);
  }
  strut(out, {x - half, 0, z}, {x - half, h - half, z}, 0.07, 0.07, a);
  strut(out, {x + half, 0, z}, {x + half, h - half, z}, 0.07, 0.07, b);
}

// seward-slides.ts:48
inline void sewardSlides(MeshBuilder& out, const Fit&) {
  const double stone = surfaceTag("concrete");
  const double metal = surfaceTag("metal");
  const double half = CHUTE + WALL * 1.5;
  const double STEP = 0.5;
  for (double z = -L / 2; z < L / 2; z += STEP) {
    const double zc = z + STEP / 2;
    const double x = swing(zc);
    box(out, x, 0.15, zc, half, 0.15, STEP / 2 + 0.02, CONCRETE, stone);
    for (const int s : {-1, 1}) {
      box(out, x + s * (CHUTE / 2 + WALL / 4), 0.3, zc, CHUTE / 2 - WALL / 4, 0.01, STEP / 2 + 0.02, POLISHED, stone);
      box(out, x + s * (half - WALL / 2), 0.55, zc, WALL / 2, 0.25, STEP / 2 + 0.02, CONCRETE, stone);
      box(out, x + s * (half - WALL / 2), 0.83, zc, WALL / 2 + 0.04, 0.05, STEP / 2 + 0.02, CONCRETE, stone);
    }
    box(out, x, 0.5, zc, WALL / 3, 0.2, STEP / 2 + 0.02, CONCRETE, stone);
    box(out, x + half + 1.3, 0.06, zc, 0.8, 0.06, STEP / 2 + 0.02, PATH, stone);
  }
  { int i = 0; for (double z = -L / 2 + 1; z < L / 2 - 1; z += 2.6, i++) {
    prism(out, swing(z) + half + 2.35, z, 0, 1.0, 0.09, 8, (i % 2) ? YELLOW : RED, metal);
  } }
  for (int k = 0; k < 3; k++) {
    const double z = -L / 2 + 0.6 + k * 0.7;
    hoop(out, swing(z), z, half + 0.15, 2.4, k == 1 ? YELLOW : RED, k == 1 ? YELLOW : RED);
  }
  hoop(out, swing(L / 2 - 0.5), L / 2 - 0.5, half + 0.2, 2.2, YELLOW, RED);
  box(out, swing(-L / 2), 0.2, -L / 2 - 1.2, half + 0.4, 0.2, 1.2, PATH, stone);
  strut(out, {swing(-L / 2) - half, 1.1, -L / 2 - 0.2}, {swing(-L / 2) + half, 1.1, -L / 2 - 0.2}, 0.06, 0.06, RED);
  const double fx = swing(L / 2);
  box(out, fx, 0.03, L / 2 + 3, half + 3, 0.03, 3, SAND, 0);
  const double st[5][3] = {{half + 1.2, 1.2, 0.5}, {half + 1.9, 1.4, 0.7}, {half + 1.5, 2.1, 0.35}, {half + 2.4, 2.4, 0.9}, {half + 2.6, 0.6, 0.5}};
  for (const auto& q : st) prism(out, fx + q[0], L / 2 + q[1], 0, q[2], 0.32, 10, STUMP, stone);
  box(out, fx - 1.4, 0.07, L / 2 + 3.4, 0.4, 0.01, 0.5, CARDBOARD, 0);
  box(out, fx + 0.6, 0.07, L / 2 + 4.6, 0.45, 0.01, 0.32, CARDBOARD, 0);
  box(out, swing(-2) - 0.4, 0.32, -2, 0.28, 0.01, 0.35, CARDBOARD, 0);
  out.grounds.push_back({{-half - 2.2, -L / 2 - 2.6}, {half + 3, -L / 2 - 2.6}, {half + 3, L / 2 + 6}, {-half - 3.5, L / 2 + 6}});  // seward-slides.ts:92 the clearing in the woods (MeshBuilder::grounds)
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "sewardSlides") sewardSlides(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "sewardSlides"; }

}  // namespace sf_lmt5_seward_slides_ts
}  // namespace geo
