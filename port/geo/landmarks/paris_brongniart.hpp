// landmarks/paris/palaces/brongniart.ts — brongniart (the Palais Brongniart, the old Bourse: a Corinthian peristyle on a high
// podium, the cella walls behind it, the 1900s wings and the glass lantern over the hall). Line-by-line; `// brongniart.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace brongniart_ts {

// brongniart.ts:6-7 — constants
constexpr double HX = 35.7;
constexpr double HZ = 39.6;

// brongniart.ts:24 draw
inline void draw(MeshBuilder& out) {
  const palaces::Pal p = palaces::palette("#e2d8c2");
  const double podium = 2.6;
  const double col = 14.5;
  const double top = podium + col + 0.2 + 1.8;
  const double Tx = 21.1, Tz = 39.6;  // the temple (brongniart.ts:29)
  const double Wx = 35.7, Wz = 25;    // the wings (brongniart.ts:30)
  // ---- the podium, its steps at both ends (brongniart.ts:32-37)
  block(out, -Tx, Tx, -Tz, Tz, 0, podium, shade(p.stone, 0.93));
  block(out, -Wx, Wx, -Wz, Wz, 0, podium, shade(p.stone, 0.93));
  for (const int s : {-1, 1}) {
    for (int i = 0; i < 6; i++) {
      const double z = s * (Tz + 0.2 + (5 - i) * 0.55);
      block(out, -15, 15, std::min(z, z + s * 0.6), std::max(z, z + s * 0.6), 0, (i + 1) * (podium / 6), shade(p.stone, 0.9 + (i % 2) * 0.04));
    }
  }
  // ---- the cella walls, set back behind the columns, with their tall windows in shadow (brongniart.ts:39-47)
  const double inset = 3.6;
  const std::vector<std::array<double, 4>> walls{
      {-Tx + inset, Tx - inset, -Tz + inset, Tz - inset},
      {-Wx + inset, Wx - inset, -Wz + inset, Wz - inset},
  };
  for (const auto& wl : walls) {
    const double x0 = wl[0], x1 = wl[1], z0 = wl[2], z1 = wl[3];
    block(out, x0, x1, z0, z1, podium, top, shade(p.stone, 0.88));
    const struct { Face f; double plane, t0, t1; } sides[4] = {
        {Face::mz, z0, x0, x1}, {Face::pz, z1, x0, x1}, {Face::mx, x0, z0, z1}, {Face::px, x1, z0, z1},
    };
    for (const auto& sd : sides) {
      for (double t = sd.t0 + 3; t < sd.t1 - 2; t += 3.6) palaces::rectOn(out, sd.f, sd.plane, t - 0.8, t + 0.8, podium + 2.5, podium + 11.5, {0.2, 0.21, 0.22}, 0.05);
    }
  }
  // ---- the peristyle: columns round the temple and along the wings' outer faces (brongniart.ts:49-75)
  auto run = [&](double ax, double az, double bx, double bz, double n) {
    ColonnadeOpts co;
    co.radius = 0.62;
    co.out = -1.3;
    co.colour = p.stone;
    co.order = ColumnOrder::corinthian;
    co.tier = ColumnTier::mid;
    co.entablature = 1.8;
    co.trim = p.trim;
    colonnade(out, P2{ax, az}, P2{bx, bz}, podium, col, n, co);
  };
  // (anticlockwise, so each run's outward side is the colonnade's front) (brongniart.ts:52-54)
  run(-Tx, -Tz, Tx, -Tz, 12);
  run(Tx, Tz, -Tx, Tz, 12);
  for (const int s : {-1, 1}) {
    // the temple's long sides between the wings' corners, and the wings' three faces (brongniart.ts:56-58)
    const double x = s * Tx;
    if (s > 0) {
      run(x, Wz, x, Tz, 4);
      run(x, -Tz, x, -Wz, 4);
      run(Tx, -Wz, Wx, -Wz, 4);
      run(Wx, -Wz, Wx, Wz, 14);
      run(Wx, Wz, Tx, Wz, 4);
    } else {
      run(x, Tz, x, Wz, 4);
      run(x, -Wz, x, -Tz, 4);
      run(-Tx, Wz, -Wx, Wz, 4);
      run(-Wx, Wz, -Wx, -Wz, 14);
      run(-Wx, -Wz, -Tx, -Wz, 4);
    }
  }
  // ---- the attic over it all, the roof and its glass lantern over the hall, statues at the four corners of the steps (brongniart.ts:76-85)
  block(out, -Tx, Tx, -Tz, Tz, top, top + 3.0, p.stone);
  block(out, -Wx, Wx, -Wz, Wz, top, top + 3.0, p.stone);
  block(out, -Tx - 0.3, Tx + 0.3, -Tz - 0.3, Tz + 0.3, top + 3.0, top + 3.5, p.trim);
  block(out, -Wx - 0.3, Wx + 0.3, -Wz - 0.3, Wz + 0.3, top + 3.0, top + 3.5, p.trim);
  palaces::SideOpts bo;
  bo.h = 0.9;
  palaces::balustrade(out, -12, 12, -26, 26, top + 3.5, p, bo);
  block(out, -10, 10, -24, 24, top + 3.5, top + 5.5, {0.48, 0.58, 0.62});
  for (const int s : {-1, 1}) {
    for (const double x : {-16.5, 16.5}) palaces::statue(out, x, s * (Tz + 3.6), 0, 3.6, p.trim);
  }
}

}  // namespace brongniart_ts

// brongniart.ts:10 brongniart
inline void brongniart(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, brongniart_ts::HX, brongniart_ts::HZ, [](MeshBuilder& q) { brongniart_ts::draw(q); });
}

}  // namespace geo
