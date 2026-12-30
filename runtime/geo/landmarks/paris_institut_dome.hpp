// landmarks/paris/institut-dome.ts — the Institut de France's portico and dome. Line-by-line; `// institut-dome.ts:N`.
#pragma once
#include "kit.hpp"
#include "../js_trig.hpp"

namespace geo {

inline void institutDome(MeshBuilder& out) {
  const Rgb stone = hex("#e2d8c3");
  const Rgb deep = shade(stone, 0.84);
  const Rgb lead = hex("#5f6a70");
  const Rgb gold{0.84, 0.66, 0.26};
  const double pz = -20;
  block(out, -11, 11, pz, pz + 12, 0, 17, stone);                          // :22
  for (double x : {-7.5, -2.5, 2.5, 7.5}) {
    prism(out, x, pz - 1.6, 1.2, 14.6, 0.8, 12, stone, FIXED, 0.7);
    box(out, x, 14.9, pz - 1.6, 1.1, 0.3, 1.1, shade(stone, 1.04), FIXED);
  }
  block(out, -10, 10, pz - 2.6, pz, 0, 1.2, shade(stone, 0.92));
  block(out, -9.2, 9.2, pz - 0.05, pz, 1.2, 15, {0.34, 0.33, 0.31});
  block(out, -10.4, 10.4, pz - 2.8, pz, 15.2, 17, shade(stone, 1.03));
  for (double z : {pz - 2.8, pz - 0.2})                                    // :32
    out.quad({{{-10.4, 17, z}, {10.4, 17, z}, {0, 21, z}, {0, 21, z}}}, {0, 0, z < pz - 1 ? -1.0 : 1.0}, UVQ, stone, FIXED);
  for (double sx : {-1.0, 1.0})
    out.quad({{{sx * 10.8, 16.9, pz - 3.1}, {0, 21.3, pz - 3.1}, {0, 21.3, pz + 0.1}, {sx * 10.8, 16.9, pz + 0.1}}}, {sx * 0.35, 0.94, 0}, UVQ, shade(stone, 1.06), FIXED);
  block(out, -10, 10, -10, 10, 17, 21, deep);                              // :38
  prism(out, 0, 0, 21, 29, 8.4, 24, stone, FIXED);
  for (int i = 0; i < 12; i++) {
    const double a = ((double)i / 12) * M_PI * 2;
    for (double d : {-0.07, 0.07}) prism(out, jsSin(a + d) * 8.6, jsCos(a + d) * 8.6, 21, 28.4, 0.32, 6, shade(stone, 1.04), FIXED);
    const double w = a + M_PI / 12;
    box(out, jsSin(w) * 8.45, 25, jsCos(w) * 8.45, 0.55, 1.6, 0.55, {0.25, 0.28, 0.31}, FIXED);
  }
  prism(out, 0, 0, 29, 29.8, 8.9, 24, shade(stone, 1.05), FIXED);
  const double H = 11;                                                     // :50
  const int bands = 7;
  for (int b = 0; b < bands; b++) {
    const double t0 = (double)b / bands;
    const double t1 = (double)(b + 1) / bands;
    const double r0 = 8.4 * jsCos((t0 * M_PI) / 2);
    const double r1 = 8.4 * jsCos((t1 * M_PI) / 2);
    prism(out, 0, 0, 29.8 + jsSin((t0 * M_PI) / 2) * H, 29.8 + jsSin((t1 * M_PI) / 2) * H, std::max(r0, 1.2), 24, lead, FIXED, std::max(r1, 1.2));
  }
  for (int i = 0; i < 12; i++) {
    const double a = ((double)i / 12) * M_PI * 2;
    bool hasPrev = false;
    V3 prev{};
    for (int b = 0; b <= bands; b++) {
      const double t = (double)b / bands;
      const double r = std::max(1.2, 8.4 * jsCos((t * M_PI) / 2)) + 0.08;
      const V3 p{jsSin(a) * r, 29.8 + jsSin((t * M_PI) / 2) * H, jsCos(a) * r};
      if (hasPrev) beam(out, prev, p, 0.14, gold);
      prev = p;
      hasPrev = true;
    }
  }
  prism(out, 0, 0, 40.6, 43.5, 1.3, 8, stone, FIXED, 1.1);                 // :72
  prism(out, 0, 0, 43.5, 45, 1.3, 8, lead, FIXED, 0.2);
  prism(out, 0, 0, 45, 46.4, 0.12, 6, gold, FIXED, 0.02);
}

}  // namespace geo
