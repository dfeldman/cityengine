// lmF7 (a): paris/monuments/arenes-lutece.ts (arenesLutece). Line-by-line; `// arenes-lutece.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_monuments_common.hpp"
#include "paris_citeu_entrance.hpp"

namespace geo {
namespace lmf4 {
namespace arenes_ts {
using monuments::ring;
using monuments::ccw;
using monuments::walls;
using monuments::archAlong;
constexpr double FIXED_ = 0;
inline const Rgb STONE = hex("#9c927a");  // :10
inline const Rgb TREAD = hex("#ab9f86");
inline const Rgb RISER = hex("#7a7260");
inline const Rgb SAND = hex("#bda67c");
inline const Rgb GRAVEL = hex("#a3967a");
inline const Rgb BANK = hex("#5f7f45");
inline const Rgb DARK = hex("#1f1f20");
inline const Rgb RAIL = hex("#2c3a33");
constexpr double CX = 0.4;  // :19
constexpr double CZ = 5.9;
constexpr double A = 27.7;
constexpr double B = 24.2;
constexpr double WALL = 1.6;
constexpr double FLOOR = 0.12;
constexpr double DEG = M_PI / 180;
inline Ring STAGE_WALL() {  // :28
  return ring({-23.0, -8.7, -25.4, -10.6, -24.4, -11.8, -23.2, -10.8, -20.9, -12.8, -17.6, -15.2, -14.2, -16.9, -10.1, -18.6, -6.8, -19.5, -3.5, -20.0, 0.6, -20.0, 4.6, -19.6,
  5.4, -22.4, 11.7, -20.6, 11.0, -17.7, 14.2, -16.2, 18.3, -13.5, 22.0, -10.1, 25.0, -6.4, 27.6, -1.9, 29.1, 2.2, 32.6, 1.9, 33.2, 4.9, 33.4, 7.7, 44.4, 10.8, 43.8, 12.4, 28.2, 8.5, 28.0, 7.6, 31.3, 7.1, 30.8, 3.6,
  27.7, 4.2, 26.6, 0.9, 25.2, -2.3, 23.5, -5.1, 21.3, -8.0, 18.6, -10.7, 15.6, -13.1, 12.5, -15.1, 9.1, -16.7, 10.1, -20.1, 6.5, -21.1, 5.7, -17.7, 2.5, -18.2, -1.5, -18.3, -4.8, -18.0, -7.8, -17.4, -11.2, -16.5,
  -14.9, -14.8, -17.8, -13.1, -20.7, -10.9});
}
inline Ring PASSAGE() {  // :35
  return ring({-40.8, -0.5, -42.7, -1.0, -42.3, -3.0, -49.1, -4.7, -49.3, -3.8, -50.3, -3.1, -51.6, -3.4, -52.4, -4.4, -52.2, -5.4, -55.6, -6.4, -56.4, -5.2, -57.6, -5.0, -58.8, -5.9, -59.0, -7.3, -62.1, -7.9,
  -61.9, -9.1, -63.5, -9.4, -64.3, -4.3, -62.7, -4.1, -62.5, -5.6, -60.8, -5.3, -59.9, -3.9, -59.0, -3.2, -59.3, -1.4, -58.3, -1.3, -57.4, -4.1, -40.7, 0.1});
}
inline Ring SCENE_A() {  // :38
  return ring({-7.5, -28.4, -7.0, -29.5, -5.2, -29.9, -4.3, -29.3, -4.1, -27.7, -4.6, -26.7, -3.1, -26.3, -2.9, -27.4, -2.7, -29.2, 0.6, -28.4, -0.2, -25.6, 1.3, -25.3, 1.9, -27.3, 3.8, -27.5, 4.8, -26.3,
  4.3, -25.6, 4.2, -24.5, 5.8, -24.1, 6.0, -27.1, 7.3, -27.8, -12.8, -32.6, -13.0, -31.7, -12.4, -31.6, -13.4, -28.8, -13.2, -27.9, -11.6, -28.4, -11.3, -31.3, -8.0, -30.6, -8.8, -27.7, -7.4, -27.4});
}
inline Ring SCENE_B() {  // :41
  return ring({27.5, -20.1, 28.4, -22.7, 8.9, -27.4, 8.8, -26.4, 9.5, -26.3, 8.6, -23.4, 10.2, -23.1, 10.5, -25.2, 11.8, -25.6, 13.2, -24.9, 13.4, -23.3, 12.9, -22.5, 14.8, -22.0, 15.0, -24.9, 18.2, -24.2,
  17.3, -21.4, 19.1, -21.1, 19.6, -23.1, 21.0, -23.4, 22.2, -22.6, 22.4, -21.3, 21.7, -20.3, 23.6, -19.9, 23.8, -22.8, 27.1, -22.1, 26.0, -19.3, 26.1, -18.4, 27.1, -18.3, 27.9, -20.0});
}
inline Ring STAGE() {  // :44
  return ring({-24.4, -11.0, -20.8, -13.4, -17.4, -14.7, -14.0, -16.6, -10.0, -18.2, -6.6, -19.1, -3.4, -19.6, 0.6, -19.6, 5.0, -19.3, 10.8, -17.4, 14.2, -15.8, 18.3, -13.1, 22.0, -9.8, 25.0, -6.1, 27.6, -1.6, 29.1, 2.6,
  32.3, 2.3, 32.9, 7.3, 40.1, 9.6, 40.5, -2.7, 38.7, -10.5, 28.4, -22.7, 8.9, -27.4, 7.3, -27.8, -12.8, -32.6, -29.8, -20.8});
}

// :49
inline P2 E(double t, double d) { return {CX + (A + d) * jsCos(t), CZ + (B + d) * jsSin(t)}; }

// :54
inline void span(MeshBuilder& out, double t0, double t1, double d0, double d1, double y0, double y1, const V3& n, const Rgb& c) {
  const P2 a = E(t0, d0);
  const P2 b = E(t1, d0);
  const P2 p = E(t1, d1);
  const P2 q = E(t0, d1);
  out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {p.x, y1, p.z}, {q.x, y1, q.z}}}, n, UVQ, c, FIXED_);
}

// :64
inline void tiers(MeshBuilder& out, double t0, double t1, int steps) {
  const double seg = std::max(6.0, jsRound((t1 - t0) / (6 * DEG)));
  const double dp = 0.82;
  const double rise = 0.36;
  const double top = WALL + steps * rise;
  const double front = 0.9;
  for (int i = 0; i < (int)seg; i++) {
    const double a0 = t0 + ((t1 - t0) * i) / seg;
    const double a1 = t0 + ((t1 - t0) * (i + 1)) / seg;
    const double am = (a0 + a1) / 2;
    const double inx = -jsCos(am);
    const double inz = -jsSin(am);
    span(out, a0, a1, 0, 0, 0, WALL, {inx, 0, inz}, STONE);
    span(out, a0, a1, 0, front, WALL, WALL, {0, 1, 0}, shade(TREAD, 1.06));
    for (int k = 0; k < steps; k++) {
      const double d = front + k * dp;
      const double y = WALL + k * rise;
      span(out, a0, a1, d, d, y, y + rise, {inx, 0, inz}, RISER);
      span(out, a0, a1, d, d + dp, y + rise, y + rise, {0, 1, 0}, (k % 2) ? TREAD : shade(TREAD, 0.94));
    }
    const double d1 = front + steps * dp;
    span(out, a0, a1, d1, d1 + 2.2, top, top, {0, 1, 0}, GRAVEL);
    span(out, a0, a1, d1 + 2.2, d1 + 2.2 + top * 2, top, 0, {-inx * 0.5, 0.85, -inz * 0.5}, BANK);
  }
  for (const auto& ts : {std::array<double, 2>{t0, -1}, std::array<double, 2>{t1, 1}}) {
    const double t = ts[0], s = ts[1];
    const double nx = -jsSin(t) * s;
    const double nz = jsCos(t) * s;
    for (int k = 0; k <= steps; k++) {
      const double d = k == 0 ? 0 : front + (k - 1) * dp;
      const double d2 = k == 0 ? front : front + k * dp;
      const double y = k == 0 ? WALL : WALL + k * rise;
      span(out, t, t, d, d2, 0, 0, {nx, 0, nz}, STONE);
      const P2 a = E(t, d);
      const P2 b = E(t, d2);
      out.quad({{{a.x, 0, a.z}, {b.x, 0, b.z}, {b.x, y, b.z}, {a.x, y, a.z}}}, {nx, 0, nz}, UVQ, STONE, FIXED_);
    }
    const double d = front + steps * dp;
    const P2 a = E(t, d);
    const P2 b = E(t, d + 2.2);
    const P2 c = E(t, d + 2.2 + top * 2);
    out.quad({{{a.x, 0, a.z}, {b.x, 0, b.z}, {b.x, top, b.z}, {a.x, top, a.z}}}, {nx, 0, nz}, UVQ, STONE, FIXED_);
    out.quad({{{b.x, 0, b.z}, {c.x, 0, c.z}, {b.x, top, b.z}, {b.x, top, b.z}}}, {nx, 0, nz}, UVQ, BANK, FIXED_);
  }
  const double m = (t0 + t1) / 2;
  const double w = 0.75 / ((A + B) / 2);
  for (int k = 0; k < steps; k++) {
    const double d = front + k * dp;
    const double y = WALL + k * rise;
    span(out, m - w, m + w, d, d + dp, y + rise + 0.03, y + rise + 0.03, {0, 1, 0}, shade(GRAVEL, 1.04));
  }
  for (const double s : {-1.0, 1.0}) {
    const P2 a = E(m + s * w, front);
    const P2 b = E(m + s * w, front + steps * dp);
    beam(out, {a.x, WALL + 0.95, a.z}, {b.x, top + 0.95, b.z}, 0.035, RAIL);
    for (int k = 0; k <= 4; k++) {
      const P2 p = E(m + s * w, front + (steps * dp * k) / 4);
      const double y = WALL + (steps * rise * k) / 4;
      beam(out, {p.x, y, p.z}, {p.x, y + 0.95, p.z}, 0.03, RAIL);
    }
  }
}

// :122
inline void door(MeshBuilder& out, double t) {
  const P2 p = E(t, -0.04);
  const double nx = -jsCos(t);
  const double nz = -jsSin(t);
  archAlong(out, p.x, p.z, nz, -nx, nx, nz, FLOOR, 1.35, 1.3, DARK);
}

// :130
inline void arenesLutece(MeshBuilder& out, const Fit&) {
  std::vector<P2> floor;
  for (int i = 0; i < 40; i++) floor.push_back(E(((double)i / 40) * M_PI * 2, 0.5));
  capPolygonWithHoles(out, {ccw(floor)}, FLOOR, SAND, FIXED_);

  const Rgb stg = shade(STONE, 0.92), tr = shade(TREAD, 1.06), s96 = shade(STONE, 0.96), t102 = shade(TREAD, 1.02);
  monuments::walls(out, STAGE(), 0, 1.05, stg, &GRAVEL);
  monuments::walls(out, STAGE_WALL(), 0, WALL, STONE, &tr);
  monuments::walls(out, PASSAGE(), 0, 1.5, STONE, &tr);
  monuments::walls(out, SCENE_A(), 1.05, 2.25, s96, &t102);
  monuments::walls(out, SCENE_B(), 1.05, 2.25, s96, &t102);
  citeu_entrance_ts::RailOpts ro;
  ro.kind = "posts"; ro.height = 1.0; ro.spacing = 2.4; ro.colour = RAIL;
  citeu_entrance_ts::railing(out, ring({-21.6, -11.0, -14.5, -15.8, -6.6, -18.6, 0.6, -19.1, 4.8, -18.8, 12.0, -16.4, 18.3, -12.6, 24.0, -6.1, 27.8, 0.4}), WALL, ro);

  tiers(out, 106 * DEG, 186 * DEG, 10);
  tiers(out, 20 * DEG, 62 * DEG, 8);
  for (const double t : {122.0, 150.0, 176.0, 28.0, 54.0}) door(out, t * DEG);

  auto bench = [&](double t) {
    const P2 p = E(t, -1.1);
    const double a = jsAtan2(-jsSin(t) * (A / B), jsCos(t));
    const double c = jsCos(a);
    const double s = jsSin(a);
    beam(out, {p.x - s * 0.95, FLOOR + 0.42, p.z - c * 0.95}, {p.x + s * 0.95, FLOOR + 0.42, p.z + c * 0.95}, 0.06, RAIL, 0.2);
    box(out, p.x - s * 0.8, FLOOR + 0.2, p.z - c * 0.8, 0.05, 0.2, 0.05, DARK, FIXED_);
    box(out, p.x + s * 0.8, FLOOR + 0.2, p.z + c * 0.8, 0.05, 0.2, 0.05, DARK, FIXED_);
  };
  for (const double t : {112.0, 134.0, 164.0, 34.0, 46.0, 250.0, 275.0, 305.0, 330.0}) bench(t * DEG);
}
}  // namespace arenes_ts
}  // namespace lmf4
}  // namespace geo
