// landmarks/paris/palaces/hotel-beauvau.ts — hotelBeauvau (the Hôtel de Beauvau: stone court front of two storeys and an attic under a
// slate mansard, a pedimented avant-corps, and the gate with its grille and piers across the court). Line-by-line; `// hotel-beauvau.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_wall.hpp"

namespace geo {
namespace beauvau_ts {

// hotel-beauvau.ts:9-16 — constants (FIXED is the TS default tag of prism)
constexpr double FIXED = 0;
constexpr double HX = 21.8;
constexpr double HZ = 6.9;
constexpr double EAVES = 15.2;
constexpr double GATE_LEN = 15;
constexpr double PIER = 1.1;
constexpr double BAR_GAP = 0.16;

// hotel-beauvau.ts:19-20 the hôtel's outline in the frame (long axis x, court front −z), with its rounded garden end at +x
inline const Ring RING = palaces::pts({-18.2, 4.8, -18.6, 2.9, -19.5, 0.3, -20.5, -2.2, -21.8, -4.7, -17.5, -6.9, 5.9, -6.9, 21.8, -6.8, 21.8, -0.3, 21.5, 0, 19.4, 0.4,
  18.2, 0.8, 16.9, 1.4, 15.9, 1.9, 14.8, 2.8, 13.3, 4.2, 12.4, 5.4, 11.5, 6.9, -10.7, 6.8, -10.6, 3.9, -14.9, 3.9});

// hotel-beauvau.ts:32 draw
inline void draw(MeshBuilder& out) {
  // hotel-beauvau.ts:33
  const palaces::Pal p = palaces::palette("#e0d4ba", "#33393f");
  // hotel-beauvau.ts:34-35
  palaces::ExtrudeOpts eo;
  eo.eaves = EAVES;
  eo.bay = 3.9;
  eo.win = 1.5;
  eo.rise = 5.2;
  eo.inset = 2.0;
  eo.dormers = true;
  eo.storeys = {palaces::Storey{0.6, 3.6}, palaces::Storey{5.6, 4.2}, palaces::Storey{10.4, 2.8}};
  palaces::extrude(out, std::vector<Ring>{RING}, p, eo);
  // hotel-beauvau.ts:36
  const Rgb iron{0.1, 0.1, 0.1};
  // hotel-beauvau.ts:37-38 the court front: the wall along the court
  const palaces::Wall w = palaces::wallOn(out, P2{-17.5, -HZ}, P2{HX, -HZ});
  // hotel-beauvau.ts:39
  const double d = 0.22;
  // hotel-beauvau.ts:40-41 the plinth line and the balconies
  w.slab(0, w.L, 0, EAVES, d, p.stone, 0.05);
  for (double y = 0.6; y < 4.8; y += 0.6) w.rect(0, w.L, y - 0.04, y + 0.04, p.deep, d + 0.03);
  // hotel-beauvau.ts:42
  w.slab(-0.05, w.L + 0.05, 4.8, 5.1, d + 0.12, p.trim, 0);
  // hotel-beauvau.ts:43-45 the bays
  const double n = jsRound(w.L / 3.9);
  const double step = w.L / n;
  const double mid = jsRound(n / 2);
  // hotel-beauvau.ts:46-56
  for (int i = 0; i < static_cast<int>(n); i++) {
    const double m = step * (i + 0.5);
    const bool centre = i == mid || i == mid - 1;
    // hotel-beauvau.ts:49-54
    w.rect(m - 0.85, m + 0.85, 0.9, 4.2, p.trim, d + 0.03);
    w.arch(m, 0.9, 1.4, 3.3, p.glass, d + 0.06);
    w.rect(m - 0.8, m + 0.8, 5.9, 9.9, p.trim, d + 0.03);
    w.rect(m - 0.6, m + 0.6, 6.0, 9.8, p.glass, d + 0.06);
    w.rect(m - 0.7, m + 0.7, 6.0, 6.9, iron, d + 0.22);
    w.slab(m - 0.95, m + 0.95, 9.9, 10.1, d + 0.15, p.trim, 0);
    // hotel-beauvau.ts:55 the upper windows of the bays off the centre
    if (!centre) {
      w.rect(m - 0.65, m + 0.65, 10.7, 12.8, p.trim, d + 0.03);
      w.rect(m - 0.45, m + 0.45, 10.8, 12.7, p.glass, d + 0.06);
    }
  }
  // hotel-beauvau.ts:57
  w.slab(-0.1, w.L + 0.1, EAVES - 0.9, EAVES, d + 0.55, p.trim, 0);
  // hotel-beauvau.ts:59-67 the avant-corps over the middle two bays, a pediment on it, pilasters
  const double c = step * mid;
  w.slab(c - step, c + step, 0, EAVES, 0.85, shade(p.stone, 1.03), 0);
  // hotel-beauvau.ts:61 the pilasters
  for (const double s : {-1.0, 1.0}) {
    for (const double u : {0.35, step - 0.35}) w.slab(c + s * u - 0.3, c + s * u + 0.3, 5.1, EAVES - 0.9, 1.1, p.trim, 0);
  }
  // hotel-beauvau.ts:62-63 the entablature and the pediment
  w.slab(c - step - 0.2, c + step + 0.2, EAVES - 0.9, EAVES + 0.3, 1.15, p.trim, 0);
  w.ped(c - step - 0.2, c + step + 0.2, EAVES + 0.3, 3.2, 1.15, p.trim);
  // hotel-beauvau.ts:64-67 the centre glazing
  w.rect(c - 1, c + 1, 5.9, 9.9, p.trim, 0.9);
  w.rect(c - 0.8, c + 0.8, 6, 9.8, p.glass, 0.93);
  w.rect(c - 1.7, c + 1.7, 0.9, 4.3, p.trim, 0.9);
  w.rect(c - 1.4, c + 1.4, 1, 4.2, p.glass, 0.93);
  // hotel-beauvau.ts:69-72 the gate across the court at the street end
  const double gx = -HX - 2.2;
  const double z0 = -HZ - GATE_LEN;
  const double z1 = -HZ + 0.5;
  auto wall = [&out, &p](double x0, double x1, double za, double zb) { block(out, x0, x1, za, zb, 0, 1.0, p.stone); };
  // hotel-beauvau.ts:73
  wall(gx - 0.35, gx + 0.35, z0, z1);
  // hotel-beauvau.ts:74-78 the grille bars
  const double bars = std::floor((z1 - z0) / BAR_GAP / 4);
  for (int i = 0; i <= static_cast<int>(bars); i++) {
    const double z = z0 + ((z1 - z0) * i) / bars;
    block(out, gx - 0.04, gx + 0.04, z - 0.025, z + 0.025, 1.0, 3.3, iron);
  }
  // hotel-beauvau.ts:79-80 the grille rails
  block(out, gx - 0.05, gx + 0.05, z0, z1, 3.1, 3.2, iron);
  block(out, gx - 0.05, gx + 0.05, z0, z1, 1.3, 1.4, iron);
  // hotel-beauvau.ts:81-86 the piers, each with a cap and an urn
  const std::array<double, 4> piers = {z0, z0 + GATE_LEN * 0.36, z0 + GATE_LEN * 0.64, z1};
  for (const double z : piers) {
    block(out, gx - PIER / 2, gx + PIER / 2, z - PIER / 2, z + PIER / 2, 0, 3.6, p.stone);
    block(out, gx - PIER / 2 - 0.1, gx + PIER / 2 + 0.1, z - PIER / 2 - 0.1, z + PIER / 2 + 0.1, 3.6, 3.9, p.trim);
    prism(out, gx, z, 3.9, 4.8, 0.32, 8, shade(p.stone, 0.95), FIXED, 0.2);
  }
  // hotel-beauvau.ts:88-89 the gate leaves between the middle piers, taller, with a crest
  block(out, gx - 0.06, gx + 0.06, piers[1] + PIER / 2, piers[2] - PIER / 2, 0.4, 3.9, iron);
  block(out, gx - 0.1, gx + 0.1, piers[1] + PIER / 2, piers[2] - PIER / 2, 3.9, 4.3, Rgb{0.78, 0.62, 0.25});
}

}  // namespace beauvau_ts

// hotel-beauvau.ts:28 hotelBeauvau
inline void hotelBeauvau(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, beauvau_ts::HX, beauvau_ts::HZ, [](MeshBuilder& q) { beauvau_ts::draw(q); });
}

}  // namespace geo
