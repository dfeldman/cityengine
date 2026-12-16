// landmarks/paris/colonne-de-juillet.ts — the July Column. Line-by-line; `// colonne-de-juillet.ts:N`.
#pragma once
#include "kit.hpp"
#include "../js_trig.hpp"

namespace geo {

inline void colonneDeJuillet(MeshBuilder& out) {
  const Rgb marble{0.86, 0.84, 0.8}, bronze{0.25, 0.36, 0.3}, gold{0.86, 0.68, 0.24};
  prism(out, 0, 0, 0, 1.1, 8.6, 24, marble, FIXED);                     // :16
  prism(out, 0, 0, 1, 1.6, 8, 24, shade(marble, 0.92), FIXED);
  box(out, 0, 2.9, 0, 4.6, 1.3, 4.6, marble, FIXED);
  box(out, 0, 5.2, 0, 3.7, 1, 3.7, bronze, FIXED);
  box(out, 0, 6.32, 0, 4, 0.08, 4, shade(bronze, 0.85), FIXED);
  for (const auto& xz : {std::array<double, 2>{-3.5, -3.5}, {3.5, -3.5}, {-3.5, 3.5}, {3.5, 3.5}}) {
    box(out, xz[0], 6.8, xz[1], 0.3, 0.42, 0.3, bronze, FIXED);
    prism(out, xz[0], xz[1], 7.2, 7.6, 0.2, 5, bronze, FIXED, 0.08);
  }
  box(out, 0, 5.2, -3.74, 1.9, 0.5, 0.05, shade(bronze, 1.25), FIXED);
  prism(out, 0, 0, 6.4, 7.6, 2.5, 20, bronze, FIXED, 2);
  prism(out, 0, 0, 7.6, 8.1, 2.05, 20, gold, FIXED);
  const double y0 = 8.1, y1 = 40.4;
  for (int i = 0; i < 24; i++) {
    const double a0 = ((double)i / 24) * M_PI * 2;
    const double a1 = ((double)(i + 1) / 24) * M_PI * 2;
    const double am = (a0 + a1) / 2;
    const double r = i % 2 == 0 ? 1.2 : 1.1;
    out.quad({{{jsSin(a0) * r, y0, jsCos(a0) * r}, {jsSin(a1) * r, y0, jsCos(a1) * r}, {jsSin(a1) * r, y1, jsCos(a1) * r}, {jsSin(a0) * r, y1, jsCos(a0) * r}}},
             {jsSin(am), 0, jsCos(am)}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, bronze, FIXED);
  }
  for (double y = 16; y < y1; y += 8) {                                  // :47
    prism(out, 0, 0, y, y + 0.5, 1.28, 16, bronze);
    prism(out, 0, 0, y + 0.5, y + 0.58, 1.3, 16, gold);
  }
  prism(out, 0, 0, y1, y1 + 1.2, 1.2, 16, bronze, FIXED, 1.8);
  box(out, 0, y1 + 1.4, 0, 1.9, 0.2, 1.9, bronze, FIXED);
  for (const auto& q : {std::array<double, 4>{-1.85, 0, 0.04, 1.85}, {1.85, 0, 0.04, 1.85}, {0, -1.85, 1.85, 0.04}, {0, 1.85, 1.85, 0.04}})
    box(out, q[0], y1 + 1.95, q[1], q[2], 0.04, q[3], shade(bronze, 0.8), FIXED);
  prism(out, 0, 0, y1 + 1.6, y1 + 2.4, 0.9, 12, bronze, FIXED, 0.7);
}

}  // namespace geo
