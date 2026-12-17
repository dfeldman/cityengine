// lmT12b h: paris/hotel-de-sens.ts (hotelDeSens). `// hotel-de-sens.ts:N`.
#pragma once
#include <algorithm>
#include <cmath>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"

namespace geo {
inline void hotelDeSens(MeshBuilder& out, const Fit& fit) {  // hotel-de-sens.ts:15
  const Rgb stone = hex("#dcd2bb"), frame = shade(stone, 1.08), slate = hex("#3f454c"), dark = hex("#2a2825"), inside = hex("#131211"), iron = hex("#4a504a");
  const double hx = jsMin(fit.hx, 22), hz = jsMin(fit.hz, 14);
  const double depth = 10;
  const double zf = -hz, zb = -hz + depth;
  const double split = hx * 0.35, eaves = 12.5, low = 10.2;
  block(out, -hx, split, zf, zb, 0, eaves, stone);
  roof(out, -hx, split + 0.3, zf - 0.3, zb + 0.3, eaves, 9.5, 0, 5, slate);
  block(out, split, hx, zf, zb, 0, low, stone);
  roof(out, split, hx + 0.3, zf - 0.3, zb + 0.3, low, 7.5, 0.5, 5, slate);
  MeshBuilder gable;
  pediment(gable, -depth / 2 - 0.3, depth / 2 + 0.3, 0, eaves, 10.2, 0.5, stone);
  placed(out, gable, -M_PI / 2, -hx - 0.2, (zf + zb) / 2);
  block(out, -hx - 0.2, -hx + 1.3, (zf + zb) / 2 - 0.8, (zf + zb) / 2 + 0.8, eaves + 8.5, eaves + 12, stone);
  block(out, hx - 8, hx, zb, hz, 0, low, stone);
  roof(out, hx - 8.3, hx + 0.3, zb, hz + 0.3, low, 7, 4, 0.5, slate);
  block(out, -hx - 0.15, hx + 0.15, zf - 0.15, zf, 0, 0.8, shade(stone, 0.92));
  block(out, -hx, split, zf - 0.18, zf, 4.3, 4.55, frame);
  block(out, -hx, split, zf - 0.18, zf, 8.5, 8.75, frame);
  const double g = -hx * 0.08;
  pointedPane(out, zf - 0.06, g, 0, 6.4, 9.2, frame);
  pointedPane(out, zf - 0.08, g, 0, 5.6, 8.6, shade(stone, 0.95));
  pointedPane(out, zf - 0.1, g, 0, 4.8, 8.0, inside);
  for (int i = -4; i <= 4; i++) block(out, g + i * 0.55 - 0.035, g + i * 0.55 + 0.035, zf - 0.16, zf - 0.12, 0, 6.2, iron);
  for (double y : {0.4, 3.2, 6.1}) block(out, g - 2.35, g + 2.35, zf - 0.17, zf - 0.13, y, y + 0.12, iron);
  const double door = g + 4.4;
  pointedPane(out, zf - 0.06, door, 0, 2.2, 4.1, frame);
  pointedPane(out, zf - 0.1, door, 0, 1.6, 3.6, dark);
  for (double t : {-hx * 0.78, -hx * 0.5, g + 7.5, hx * 0.62, hx * 0.84}) {
    const std::vector<double> top = t > split ? std::vector<double>{5.6} : std::vector<double>{2.2, 5.6, 9.4};
    for (double y : top) {
      pane(out, Face::mz, zf - 0.02, t, y - 0.15, 1.5, 2.3, frame, 0.03);
      pane(out, Face::mz, zf - 0.04, t, y, 1.15, 2.0, dark);
      pane(out, Face::mz, zf - 0.05, t, y + 1.05, 1.15, 0.12, frame, 0.05);
      pane(out, Face::mz, zf - 0.05, t, y, 0.12, 2.0, frame, 0.05);
    }
  }
  const double r = 1.75;
  for (double x : {-hx + 0.3, door + 3.4}) turret(out, x, zf - r * 0.55, 4.6, eaves + 1.2, r, 10.5, stone, slate);
  const double dx = (door + 3.4 + (-hx + 0.3)) / 2 + 1.5;
  block(out, dx - 1.6, dx + 1.6, zf - 0.2, zf + 2.5, eaves - 0.5, eaves + 4.2, stone);
  pediment(out, dx - 1.7, dx + 1.7, zf - 0.2, eaves + 4.2, 3.2, 2.7, stone);
  pane(out, Face::mz, zf - 0.22, dx, eaves + 0.5, 1.4, 2.8, dark);
  pane(out, Face::mz, zf - 0.24, dx, eaves + 0.5, 0.12, 2.8, frame, 0.05);
  for (int s : {-1, 1}) pinnacle(out, dx + s * 1.8, zf - 0.1, eaves + 2.8, 5.2, 0.45, frame);
  pinnacle(out, dx, zf - 0.1, eaves + 7.2, 1.8, 0.35, frame);
  for (double t : {hx * 0.6, hx * 0.84}) {
    block(out, t - 1.1, t + 1.1, zf + 0.6, zf + 3, low - 0.2, low + 2.4, stone);
    pediment(out, t - 1.2, t + 1.2, zf + 0.6, low + 2.4, 2, 2.4, stone);
    pane(out, Face::mz, zf + 0.58, t, low + 0.2, 1.0, 1.9, dark);
  }
  const double kx = -hx + 3.4, kz = hz - 3.2;
  block(out, kx - 3, kx + 3, kz - 3, kz + 3, 0, 19, stone);
  roof(out, kx - 3.3, kx + 3.3, kz - 3.3, kz + 3.3, 19, 9, 3.3, 3.3, slate);
  for (double y : {8.0, 12.5, 16.0}) pane(out, Face::mz, kz - 3, kx, y, 0.9, 1.6, dark);
}
}  // namespace geo
