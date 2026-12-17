// landmarks/paris/palaces/porte-doree.ts — porteDoree (le Palais de la Porte Doree: peristyle, carved wall, steps).
// Line-by-line; `// porte-doree.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace porte_doree_ts {

// porte-doree.ts:8-17
constexpr double FIXED_ = 0;
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
constexpr double HX = 44.3;
constexpr double HZ = 33.4;
constexpr double POD = 2.6;
constexpr double HEAD = 16.6;
constexpr double TOP = 19;

// porte-doree.ts:146 A carved wall: a crowd of little shapes at all angles on the stone, seeded, standing a few centimetres proud.
inline void reliefOn(MeshBuilder& out, Face f, double plane, double t0, double t1, double y0, double y1, const Rgb& c, double seed) {
  palaces::rectOn(out, f, plane, t0, t1, y0, y1, c, 0.04);
  const bool along = f == Face::mz || f == Face::pz;
  const double sign = f == Face::mz || f == Face::mx ? -1 : 1;
  const V3 n = along ? V3{0, 0, sign} : V3{sign, 0, 0};
  double r = seed * 7919 + 13;
  auto rnd = [&]() -> double { r = std::fmod(r * 16807, 2147483647.0); return r / 2147483647; };
  const double area = (t1 - t0) * (y1 - y0);
  const int count = (int)jsRound(area / 0.42);
  auto P = [&](double t, double y, double d) -> V3 { return along ? V3{t, y, plane + sign * d} : V3{plane + sign * d, y, t}; };
  auto clamp = [](double v, double lo, double hi) { return jsMax(lo, jsMin(hi, v)); };
  // porte-doree.ts:155-170
  for (int i = 0; i < count; i++) {
    const double t = t0 + rnd() * (t1 - t0);
    const double y = y0 + rnd() * (y1 - y0);
    const double a = (rnd() < 0.65 ? M_PI / 2 : 0) + (rnd() - 0.5) * 1.3;
    const double l = 0.28 + rnd() * 0.8;
    const double w = 0.07 + rnd() * 0.17;
    const double ca = jsCos(a);
    const double sa = jsSin(a);
    const Rgb tone = shade(c, 0.82 + rnd() * 0.3);
    const double d = 0.05 + (i % 5) * 0.012;
    const std::array<std::array<double, 2>, 4> q = {{{-l * ca - w * sa, -l * sa + w * ca}, {l * ca - w * sa, l * sa + w * ca}, {l * ca + w * sa, l * sa - w * ca}, {-l * ca + w * sa, -l * sa - w * ca}}};
    std::array<V3, 4> pq;
    for (int k = 0; k < 4; k++) pq[k] = P(clamp(t + q[k][0], t0, t1), clamp(y + q[k][1], y0, y1), d);
    out.quad(pq, n, UV, tone, FIXED_);
  }
}

// porte-doree.ts:174
inline void lozenge(MeshBuilder& out, double x, double y, double z, double w, double h, const Rgb& c) {
  out.quad({{{x, y - h / 2, z}, {x + w / 2, y, z}, {x, y + h / 2, z}, {x - w / 2, y, z}}}, {0, 0, -1}, UV, c, FIXED_);
}

// porte-doree.ts:34 draw
inline void draw(MeshBuilder& out) {
  using palaces::rectOn;
  using palaces::F;
  const Face MZ = Face::mz;
  // porte-doree.ts:35-40
  const Rgb stone = hex("#d0c4a6");
  const Rgb pier = hex("#c4baa2");
  const Rgb relief = hex("#b3a78f");
  const Rgb roofC = hex("#b4aa95");
  const Rgb dark{0.13, 0.13, 0.13};
  // porte-doree.ts:41-46 the body: everything inside the peristyle
  const double WX = 37.5;
  const double WZ = -27.4;
  block(out, -WX, WX, WZ, 28, 0, HEAD + 0.6, stone);
  block(out, -30.8, 40.2, 28, 33, 0, 10, stone);
  block(out, -41, -30.8, -14.7, 32.2, 0, 13, stone);
  block(out, 29.7, 40.2, -13.8, 33.2, 0, 13, stone);
  // porte-doree.ts:48-53 the sides and the back
  struct Side { F f; double x, z0, z1; };
  for (const Side& s : {Side{Face::mx, -41, -12, 32}, Side{Face::px, 40.2, -12, 33}}) {
    for (double z = s.z0 + 2; z < s.z1 - 1; z += 5.3) rectOn(out, s.f, s.x, z - 0.9, z + 0.9, 3.2, 10.6, dark, 0.05);
  }
  for (double x = -28; x < 39; x += 5.3) rectOn(out, Face::pz, 33, x - 0.9, x + 0.9, 2.6, 8.4, dark, 0.05);
  // porte-doree.ts:54-56 the podium
  block(out, -44.2, 44.2, -32, -14.2, 0, POD, shade(stone, 0.93));
  for (double y = 0.65; y < POD; y += 0.65) rectOn(out, MZ, -32, -44.2, 44.2, y - 0.03, y + 0.03, shade(stone, 0.74), 0.03);
  // porte-doree.ts:57-61 the wall behind the piers, carved
  reliefOn(out, MZ, WZ, -WX, -7.2, POD, HEAD, relief, 1);
  reliefOn(out, MZ, WZ, 7.2, WX, POD, HEAD, relief, 2);
  reliefOn(out, Face::mx, -WX, WZ, -14.5, POD, HEAD, relief, 3);
  reliefOn(out, Face::px, WX, WZ, -14.5, POD, HEAD, relief, 4);
  // porte-doree.ts:62-71 the tall dark windows let into it
  const double bay = 5.3;
  for (const double s : {-1.0, 1.0}) {
    for (int k = 0; k < 6; k++) {
      const double x = s * (11 + k * bay);
      if (k % 2 == 1) continue;
      rectOn(out, MZ, WZ, x - 0.8, x + 0.8, POD + 0.3, POD + 6.2, dark, 0.13);
      rectOn(out, MZ, WZ, x - 0.04, x + 0.04, POD + 0.3, POD + 6.2, shade(stone, 0.7), 0.15);
    }
  }
  // porte-doree.ts:72-84 the piers, with the balustrade between them
  auto piersAlong = [&](F f, double plane, double t0, double t1, int n) {
    for (int i = 0; i <= n; i++) {
      const double t = t0 + ((t1 - t0) * i) / n;
      const bool along = f == Face::mz || f == Face::pz;
      const double hw = 0.52;
      const double hd = 0.34;
      const double x0 = along ? t - hw : plane - hd, x1 = along ? t + hw : plane + hd;
      const double z0 = along ? plane - hd : t - hw, z1 = along ? plane + hd : t + hw;
      block(out, x0, x1, z0, z1, POD, HEAD, pier);
      block(out, x0 - 0.1, x1 + 0.1, z0 - 0.1, z1 + 0.1, POD, POD + 0.5, shade(pier, 0.92));
    }
  };
  const double PZ = -31.3;
  piersAlong(MZ, PZ, -43.6, -9, 7);
  piersAlong(MZ, PZ, 9, 43.6, 7);
  piersAlong(Face::mx, -43.6, PZ + 5, -14.8, 3);
  piersAlong(Face::px, 43.6, PZ + 5, -14.8, 3);
  for (const auto& ab : {std::array<double, 2>{-43.6, -9}, std::array<double, 2>{9, 43.6}}) {
    const double a = ab[0], b = ab[1];
    block(out, a, b, PZ - 0.14, PZ + 0.14, POD, POD + 0.14, shade(pier, 0.95));
    block(out, a, b, PZ - 0.16, PZ + 0.16, POD + 0.98, POD + 1.12, pier);
    for (double x = a; x < b; x += 0.5) block(out, x - 0.06, x + 0.06, PZ - 0.06, PZ + 0.06, POD + 0.14, POD + 0.98, shade(pier, 0.9));
  }
  // porte-doree.ts:93-102 the head and the deep flat roof
  block(out, -44.6, 44.6, -32, WZ, HEAD, HEAD + 0.9, shade(pier, 1.03));
  block(out, -44.6, -WX, WZ, -14, HEAD, HEAD + 0.9, shade(pier, 1.03));
  block(out, WX, 44.6, WZ, -14, HEAD, HEAD + 0.9, shade(pier, 1.03));
  block(out, -8, 8, -33.5, WZ, HEAD, TOP - 0.6, shade(pier, 1.03));
  palaces::slab(out, palaces::pts({-45.3, -32.8, 45.3, -32.8, 45.3, -13.4, 41, -13.4, 41, 28.5, -41, 28.5, -41, -13.4, -45.3, -13.4}), HEAD + 0.9, HEAD + 1.4, roofC, shade(roofC, 0.5));
  block(out, -32, 32, -24, 26, HEAD + 1.4, TOP, roofC);
  // porte-doree.ts:103-104 the soffit over the walk, in coffers
  for (double x = -40; x <= 40; x += 5.3) rectOn(out, MZ, -32.85, x - 0.15, x + 0.15, HEAD + 0.92, HEAD + 1.38, shade(roofC, 0.8), 0.01);
  // porte-doree.ts:105-110 the middle: the door, its lattice, the name, the steps
  const double cz = -33.4;
  block(out, -7, 7, cz, WZ, POD, HEAD, stone);
  for (const double s : {-1.0, 1.0}) block(out, s * 7 - 1.5, s * 7 + 1.5, cz - 0.2, cz + 3, POD, HEAD, shade(pier, 1.02));
  rectOn(out, MZ, cz, -5.5, 5.5, POD, 13, dark, 0.05);
  // porte-doree.ts:111-125 the lattice over the door
  const Rgb gold = hex("#b58f4f");
  const double dx = 0.92;
  const double dy = 1.2;
  for (int row = 0; row < 5; row++) {
    for (int col = -5; col <= 5; col++) {
      if ((row + col) % 2 != 0) continue;
      const double x = col * dx * 0.92;
      const double y = 7.2 + row * dy;
      lozenge(out, x, y, cz - 0.08, dx * 0.9, dy * 0.9, gold);
      lozenge(out, x, y, cz - 0.1, dx * 0.56, dy * 0.56, dark);
    }
  }
  rectOn(out, MZ, cz, -5.5, 5.5, POD, 6.9, shade(dark, 1.8), 0.07);
  for (const double x : {-3.67, -1.83, 0.0, 1.83, 3.67}) rectOn(out, MZ, cz, x - 0.09, x + 0.09, POD, 6.9, gold, 0.1);
  rectOn(out, MZ, cz, -6.2, 6.2, 13.1, 14.7, shade(stone, 0.92), 0.05);
  palaces::lettersOn(out, MZ, cz, 0, 13.5, "PALAIS DE LA PORTE DOREE", palaces::LetterOpts{0.62, shade(stone, 0.42), 0.42, 0.09, 0.08, std::nullopt, 0.08});
  // porte-doree.ts:126-130 the broad flight
  const double fx = 12.2;
  StairOpts so;
  so.anchor = "top";
  so.riser = 0.16;
  so.splay = 0.14;
  so.colour = shade(stone, 0.96);
  so.material = "ashlar";
  so.from = 0;
  so.to = 1;
  stair(out, P2{-fx, -32}, P2{fx, -32}, 0, POD, so);
  for (const double s : {-1.0, 1.0}) {
    block(out, s * (fx + 0.3) - 0.8, s * (fx + 0.3) + 0.8, -35.2, -32, 0, POD + 0.2, shade(stone, 0.9));
  }
}

}  // namespace porte_doree_ts

// porte-doree.ts:30 porteDoree
inline void porteDoree(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, porte_doree_ts::HX, porte_doree_ts::HZ, [](MeshBuilder& q) { porte_doree_ts::draw(q); });
}

}  // namespace geo
