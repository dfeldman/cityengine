// landmarks/paris/flamel-house.ts — Maison de Nicolas Flamel (kit block/roof/pane/pediment, Fit). `// flamel-house.ts:N`.
#pragma once
#include "kit.hpp"

namespace geo {

inline void flamelHouse(MeshBuilder& out, const Fit& fit) {
  const Rgb stone = hex("#a3967d"), pier = hex("#968870"), dark = hex("#2c2a27"), wood = hex("#4a3526"), slate = hex("#4f555c");
  const double hx = fit.hx, hz = fit.hz, eaves = 13;
  block(out, -hx, hx, -hz, hz, 0, eaves, stone);
  roof(out, -hx - 0.3, hx + 0.3, -hz - 0.3, hz + 0.3, eaves, 6, hx * 0.3, hz + 0.3, slate);
  const int n = 4;
  for (int i = 0; i <= n; i++) {
    const double x = -hx + 0.6 + (i * (2 * hx - 1.2)) / n;
    block(out, x - 0.35, x + 0.35, -hz - 0.3, -hz, 0.5, 4, pier);
    pane(out, Face::mz, -hz - 0.3, x, 1.6, 0.4, 1.5, shade(pier, 0.8), 0.02);
    pane(out, Face::mz, -hz - 0.32, x, 1.8, 0.16, 1.0, shade(pier, 1.15), 0.02);
  }
  for (int i = 0; i < n; i++) {
    const double x = -hx + 0.6 + ((i + 0.5) * (2 * hx - 1.2)) / n;
    pane(out, Face::mz, -hz, x, 0.5, (2 * hx - 1.2) / n - 0.9, 3.4, wood, 0.03);
    pane(out, Face::mz, -hz, x, 1.3, (2 * hx - 1.2) / n - 1.4, 2.4, dark, 0.05);
  }
  block(out, -hx, hx, -hz - 0.25, -hz, 4, 4.6, shade(stone, 0.8));
  for (double x = -hx + 0.4; x < hx - 0.3; x += 0.28) pane(out, Face::mz, -hz - 0.26, x, 4.14, 0.12, 0.3, hex("#e9e1cf"), 0.01);
  for (double y : {5.6, 8.4, 11.0}) {
    for (double x : {-hx * 0.55, 0.0, hx * 0.55}) {
      pane(out, Face::mz, -hz, x, y - 0.12, 1.3, 1.9, shade(stone, 1.08), 0.02);
      pane(out, Face::mz, -hz, x, y, 1.0, 1.6, dark);
    }
  }
  for (double x : {-hx * 0.4, hx * 0.4}) {
    block(out, x - 0.8, x + 0.8, -hz + 0.4, -hz + 2.2, eaves - 0.2, eaves + 2.2, stone);
    pediment(out, x - 0.9, x + 0.9, -hz + 0.4, eaves + 2.2, 1.1, 1.8, stone);
    pane(out, Face::mz, -hz + 0.4, x, eaves + 0.3, 0.8, 1.4, dark);
  }
}

}  // namespace geo
