// landmarks/paris/tour-saint-jacques.ts — Tour Saint-Jacques (kit block/fourSides/pane/pinnacle/pointedPane/hex/shade). `// tour-saint-jacques.ts:N`.
#pragma once
#include "kit.hpp"

namespace geo {

inline void tourSaintJacques(MeshBuilder& out) {
  const Rgb stone = hex("#aaa18e"), shadow = hex("#14161b"), plinth = hex("#8f8775");
  const double h = 46, w = 5;
  block(out, -w - 3.4, w + 3.4, -w - 3.4, w + 3.4, 0, 0.35, plinth);
  block(out, -w - 2.6, w + 2.6, -w - 2.6, w + 2.6, 0.35, 0.7, shade(plinth, 1.06));
  block(out, -w - 2, w + 2, -w - 2, w + 2, 0.7, 1.1, shade(stone, 0.9));
  for (int i = 0; i < 4; i++) {
    const double a = (i * M_PI) / 2;
    const double R = w + 2;
    for (double t = -R; t < R; t += 1.6) {
      const double c = std::cos(a), si = std::sin(a);
      prism(out, c * t - si * R, si * t + c * R, 1.1, 2.3, 0.03, 4, shadow, FIXED, 0.03, false);
    }
    const double c = std::cos(a), si = std::sin(a);
    block(out, std::min(c * -R - si * R, c * R - si * R) - 0.03, std::max(c * -R - si * R, c * R - si * R) + 0.03,
          std::min(si * -R + c * R, si * R + c * R) - 0.03, std::max(si * -R + c * R, si * R + c * R) + 0.03, 2.2, 2.28, shadow);
  }
  const double y0 = 1.1;
  block(out, -w, w, -w, w, y0, h, stone);
  MeshBuilder face;
  for (double y : {16.0, 29.0, 38.0}) block(face, -w - 0.25, w + 0.25, -w - 0.25, -w, y, y + 0.45, shade(stone, 1.04));
  for (double t : {-2.3, 2.3}) {
    pointedPane(face, -w, t, 4, 1.4, 9, shadow);
    pointedPane(face, -w, t, 18, 1.3, 8.5, shadow);
  }
  pointedPane(face, -w, 0, 30.5, 5.6, 7, shade(stone, 0.9));
  for (double t : {-1.4, 1.4}) pointedPane(face, -w - 0.03, t, 30.8, 2.3, 6.4, shadow);
  block(face, -w - 0.4, w + 0.4, -w - 0.4, -w + 0.3, h, h + 1.3, stone);
  for (double t = -w + 0.8; t < w - 0.5; t += 1.1) pane(face, Face::mz, -w - 0.4, t, h + 0.25, 0.55, 0.8, shadow, 0.03);
  fourSides(out, face);
  for (double sx : {-1.0, 1.0}) {
    for (double sz : {-1.0, 1.0}) {
      const double stages[3][3] = {{y0, 16, 1.5}, {16, 29, 1.25}, {29, h, 1.0}};
      for (const auto& st : stages) {
        const double a = st[0], b = st[1], r = st[2];
        const double cx = sx * (w + r * 0.35);
        const double cz = sz * (w + r * 0.35);
        block(out, cx - r, cx + r, cz - r, cz + r, a, b, stone);
        block(out, cx - r - 0.15, cx + r + 0.15, cz - r - 0.15, cz + r + 0.15, b - 0.4, b, shade(stone, 1.04));
      }
      const double cx = sx * (w + 0.35);
      const double cz = sz * (w + 0.35);
      pinnacle(out, cx, cz, h, 7.5, 1.3, stone);
      const double ds[4][2] = {{-0.9, 0}, {0.9, 0}, {0, -0.9}, {0, 0.9}};
      for (const auto& d : ds) pinnacle(out, cx + d[0], cz + d[1], h + 0.8, 4.2, 0.6, stone);
    }
  }
  const double tx = w - 1.2;
  const double tz = -w + 1.2;
  prism(out, tx, tz, h - 6, h + 3.4, 1.9, 8, stone);
  prism(out, tx, tz, h + 3.4, h + 3.9, 2.2, 8, shade(stone, 1.04));
  prism(out, tx, tz, h + 3.9, h + 4.6, 0.9, 8, stone, FIXED, 0.7);
  prism(out, tx, tz, h + 4.6, h + 7.3, 0.45, 8, stone, FIXED, 0.3);
  prism(out, tx, tz, h + 7.3, h + 7.9, 0.28, 8, stone);
  prism(out, tx + 0.5, tz, h + 4.6, h + 7.8, 0.06, 4, shade(stone, 0.8));
  pointedPane(out, -w - 0.02, 0, 1.1, 3.4, 5.4, shadow);
  block(out, -0.8, 0.8, -w - 1, -w - 0.1, 1.1, 2, shade(stone, 1.05));
  prism(out, 0, -w - 0.55, 2, 3.5, 0.5, 8, shade(stone, 1.1), FIXED, 0.28, false);
  prism(out, 0, -w - 0.55, 3.5, 3.95, 0.17, 8, shade(stone, 1.1), FIXED, 0.13, false);
}

}  // namespace geo
