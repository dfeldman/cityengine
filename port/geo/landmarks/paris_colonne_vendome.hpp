// landmarks/paris/colonne-vendome.ts — the Colonne Vendôme (kit beam + block, models box + prism). `// colonne-vendome.ts:N`.
#pragma once
#include "kit.hpp"

namespace geo {

inline void colonneVendome(MeshBuilder& out) {
  const Rgb bronze{0.3, 0.28, 0.22}, light{0.4, 0.37, 0.29}, dark{0.22, 0.2, 0.16}, stone{0.72, 0.69, 0.62};
  block(out, -4.6, 4.6, -4.6, 4.6, 0, 0.5, stone);
  block(out, -4.1, 4.1, -4.1, 4.1, 0.5, 1.2, bronze);
  block(out, -3.6, 3.6, -3.6, 3.6, 1.2, 6.2, bronze);
  const double faces[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto& f : faces) {
    const double nx = f[0], nz = f[1];
    box(out, nx * 3.62, 3.7, nz * 3.62, nz != 0 ? 2.7 : 0.03, 2.0, nx != 0 ? 2.7 : 0.03, light, FIXED);
  }
  block(out, -3.9, 3.9, -3.9, 3.9, 6.2, 6.8, dark);
  const double corners[4][2] = {{-3.4, -3.4}, {3.4, -3.4}, {-3.4, 3.4}, {3.4, 3.4}};
  for (const auto& c : corners) {
    box(out, c[0], 7.2, c[1], 0.35, 0.4, 0.35, bronze, FIXED);
    box(out, c[0], 7.4, c[1], 0.7, 0.12, 0.25, bronze, FIXED);
  }
  prism(out, 0, 0, 6.8, 7.8, 2.2, 16, dark, FIXED, 2.0);
  prism(out, 0, 0, 7.8, 38.5, 1.8, 16, bronze, FIXED, 1.6);
  const int turns = 22;
  const int steps = turns * 16;
  bool havePrev = false;
  V3 prev{};
  for (int i = 0; i <= steps; i++) {
    const double t = (double)i / steps;
    const double a = t * turns * M_PI * 2;
    const double y = 8.2 + t * 29.8;
    const double r = 1.8 - 0.2 * ((y - 7.8) / 30.7) + 0.05;
    const V3 p{std::sin(a) * r, y, std::cos(a) * r};
    if (havePrev) beam(out, prev, p, 0.09, light);
    prev = p; havePrev = true;
  }
  block(out, -2.3, 2.3, -2.3, 2.3, 38.5, 39.4, dark);
  block(out, -2.05, 2.05, -2.05, 2.05, 39.4, 39.6, bronze);
  const double rails[4][4] = {{-2, 2, -2.02, -1.98}, {-2, 2, 1.98, 2.02}, {-2.02, -1.98, -2, 2}, {1.98, 2.02, -2, 2}};
  for (const auto& q : rails) block(out, q[0], q[1], q[2], q[3], 39.6, 40.5, dark);
  prism(out, 0, 0, 39.6, 41.6, 1.1, 12, bronze, FIXED, 0.95);
  prism(out, 0, 0, 41.6, 42.3, 0.95, 12, bronze, FIXED, 0.4);
  prism(out, 0, 0, 42.3, 43.7, 0.34, 8, bronze, FIXED, 0.24);
  prism(out, 0, 0, 43.7, 44.1, 0.14, 8, bronze, FIXED, 0.13);
  box(out, 0.3, 43.9, 0, 0.07, 0.3, 0.07, bronze, FIXED);
  box(out, 0.33, 44.25, 0, 0.1, 0.1, 0.1, bronze, FIXED);
}

}  // namespace geo
