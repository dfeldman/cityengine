// lmT17: sf/strawberry-hill.ts musicConcourse (the Spreckels Temple of Music's concourse; the tree decks are MeshBuilder.decks, which the C++
// MeshBuilder now has; the `out.water` pushes are the water side channel: documented no-ops). Line-by-line; `// strawberry-hill.ts:N`.
// File-local names in geo::sf_lmt17_sh_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_lmt17_sh_ts {

constexpr double RIDEOUT_FIGURE_DY = 1.4;  // :202

// :203
inline void musicConcourse(MeshBuilder& out, const Fit& fit) {
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.0; };
  const double HL = 100, HW = 52;
  const Rgb DG{0.6, 0.54, 0.44}, STONE{0.78, 0.76, 0.71};
  auto inOval = [&](double x, double z) { return std::pow(x / HL, 2) + std::pow(z / HW, 2) < 1; };
  const double fountains[3] = {-49, 0, 49};
  auto nearFountain = [&](double x, double z) { for (double f : fountains) if (jsHypot({x - f, z}) < 14) return true; return false; };
  auto strip = [&](double x0, double x1, double z0, double z1) {
    for (double x = x0; x < x1; x += 4) {
      const double xa = x, xb = jsMin(x1, x + 4);
      out.quad({{{xa, g(xa, z1) + 0.06, z1}, {xb, g(xb, z1) + 0.06, z1}, {xb, g(xb, z0) + 0.06, z0}, {xa, g(xa, z0) + 0.06, z0}}}, {0, 1, 0}, UVQ, DG, 0);
    }
  };
  strip(-HL * 0.95, -11.6, -7, 7);
  strip(11.6, HL * 0.95, -7, 7);
  for (double x = -HL + 8; x < HL - 4; x += 8) {
    for (double z = -HW + 6; z < HW - 2; z += 8) {
      if (std::fabs(z) < 10 || !inOval(x, z) || nearFountain(x, z)) continue;
      const double y = g(x, z);
      DeckReq d;
      d.ring = {{x - 0.5, z - 0.5}, {x + 0.5, z - 0.5}, {x + 0.5, z + 0.5}, {x - 0.5, z + 0.5}};
      d.y = y; d.hasKeepOff = true; d.keepOff = 0; d.hasTrees = true; d.trees = true; d.hasShrubs = true; d.shrubs = false; d.hasSpacing = true; d.spacing = 2;
      out.decks.push_back(d);
    }
  }
  const Rgb BRONZE{0.5, 0.38, 0.2}, PALE{0.86, 0.83, 0.76}, FLOOR{0.18, 0.24, 0.25};
  for (int i = 0; i < 3; i++) {
    const double f = fountains[i];
    const bool big = i == 1;
    const double r = big ? 11 : 4.5;
    double y = g(f, 0), lo = y;
    for (int k = 0; k < 16; k++) {
      const double a = ((double)k / 16) * M_PI * 2, q = g(f + jsSin(a) * (r + 0.5), jsCos(a) * (r + 0.5));
      y = jsMax(y, q); lo = jsMin(lo, q);
    }
    const double RIM = 0.6;
    const int N = big ? 40 : 28;
    for (int k = 0; k < N; k++) {
      const double am = ((k + 0.5) / N) * M_PI * 2, L = 2 * (r + 0.25) * jsSin(M_PI / N);
      const double y0 = lo - 0.3, y1 = y + RIM;
      boxAlong(out, f + jsSin(am) * (r + 0.25), (y0 + y1) / 2, jsCos(am) * (r + 0.25), L / 2 + 0.06, (y1 - y0) / 2, 0.25, am, STONE, surfaceTag("granite"));
    }
    prism(out, f, 0, lo - 0.2, y + 0.12, r, N, FLOOR, 0);
    const double pr = big ? 1 : 0.6, bowlY = y + (big ? 1.9 : 1.3), bowlR = big ? 2.8 : 1.6;
    prism(out, f, 0, y + 0.1, bowlY - 0.3, pr, 10, STONE, surfaceTag("granite"), pr * 0.6);
    prism(out, f, 0, bowlY - 0.3, bowlY + 0.3, pr * 0.6, 16, BRONZE, surfaceTag("metal"), bowlR);
    if (!big) continue;
    prism(out, f, 0, bowlY + 0.3, bowlY + RIDEOUT_FIGURE_DY, 0.48, 12, PALE, surfaceTag("granite"), 0.3);
  }
}

}  // namespace sf_lmt17_sh_ts
}  // namespace geo
