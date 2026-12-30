// landmarks/paris/defense-famous/quatreTemps.ts — Westfield Les 4 Temps (the builder the game's registry uses). `// quatreTemps.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "../mesh_builder.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "paris_d3.hpp"

namespace geo {
namespace defense_famous {
namespace quatre_temps_ts {
inline const Ring QT = monuments::ring({-262.8, 27.5, -192.0, -73.5, -156.7, -57.5, -133.7, -57.3, -133.8, -76.1, -114.7, -76.2, -114.6, -92.5, -102.3, -92.5, -103.3, -77.6, -43.9, -75.6, -35.2, -85.7, 3.5, -102.3, 19.4, -93.6, 69.9, -11.7, 189.7, -11.0, 189.2, 16.3, 252.3, 16.2, 252.3, -8.9, 263.3, -6.7, 260.1, 84.5, 152.9, 82.1, 150.6, 102.3, 131.2, 102.0, 133.7, 81.3, 83.6, 81.0, 83.5, 96.5, -38.9, 95.9, -38.8, 80.4, -70.6, 80.2, -68.8, 45.9, -100.7, 45.8, -106.1, 36.5, -253.8, 37.2});  // quatreTemps.ts:17
inline const Rgb QT_WALL = hex("#c9c6bd");  // :18
inline const Rgb QT_ROOF = hex("#8f918d");
inline const Rgb QT_GLASS = hex("#7f9aa6");
inline const Rgb QT_CANOPY = hex("#a9c3cc");
inline const Rgb QT_FRAME = hex("#e4e4e0");
inline const Rgb QT_RED = hex("#d0202e");
inline const Rgb QT_STEP = hex("#a39e92");
inline const Rgb QT_DECK = hex("#6e706d");
inline const Rgb QT_STRIPE = hex("#e8e6dc");
constexpr double QT_STEPS_X = -110;   // :27
constexpr double QT_GLAZE_H = 5.5;
constexpr double QT_BAND_H = 3.2;
constexpr double QT_DECKS[2][4] = {{80, 185, -5, 75}, {192, 255, 20, 78}};   // :31
}  // namespace quatre_temps_ts

// :33
inline void quatreTemps(MeshBuilder& out, const Fit& fit) {
  using namespace quatre_temps_ts;
  const double sx = fit.hx > 0 ? fit.hx / 263.3 : 1;
  const double sz = fit.hz > 0 ? fit.hz / 102.3 : 1;
  auto at = [&](double x, double z) { return fit.groundAt ? fit.groundAt(x * sx, z * sz) : 0.0; };
  const double foot = at(QT_STEPS_X, 80);
  double top = foot + 13;
  for (const P2& p : QT) top = std::max(top, at(p.x, p.z) + 1);
  for (const auto& p : std::vector<std::array<double, 2>>{{-200, 10}, {-100, 0}, {0, 0}, {100, 30}, {200, 40}}) top = std::max(top, at(p[0], p[1]) + 1);
  const double X = QT_STEPS_X;
  const double w = 13;
  const double z1 = 78;
  const double z0 = 42;
  const double rise = 11.5;
  const double py = foot + rise;
  palaces::fitted(out, fit, 263.3, 102.3, [&](MeshBuilder& q) {   // :48
    const Ring r = monuments::ccw(QT);
    monuments::walls(q, r, 0, top, QT_WALL);
    capPolygonWithHoles(q, {r}, top, QT_ROOF, FIXED);
    for (size_t i = 0; i < r.size(); i++) {
      const EdgeAt e = edgeAt(r, (int)i);
      if (e.L < 8) continue;
      auto P = [&](double u, double y, double o = 0.08) -> V3 { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
      q.quad({{P(0, top - 1.1), P(e.L, top - 1.1), P(e.L, top - 0.5), P(0, top - 0.5)}}, {e.nx, 0, e.nz}, UVQ, shade(QT_WALL, 0.8), FIXED);   // :55
      if (e.nz > 0.6) {   // :57
        const double g0 = std::max(0.0, at(e.a.x + e.tx * e.L / 2, e.a.z + e.tz * e.L / 2) + 0.3);
        q.quad({{P(0, g0), P(e.L, g0), P(e.L, g0 + QT_GLAZE_H), P(0, g0 + QT_GLAZE_H)}}, {e.nx, 0, e.nz}, UVQ, QT_GLASS, FIXED);
        for (double u = 0; u <= e.L; u += 6) beam(q, P(u, g0, 0.2), P(u, g0 + QT_GLAZE_H, 0.2), 0.12, QT_FRAME);
        q.quad({{P(0, g0 + QT_GLAZE_H), P(e.L, g0 + QT_GLAZE_H), P(e.L, g0 + QT_GLAZE_H + 0.8), P(0, g0 + QT_GLAZE_H + 0.8)}}, {e.nx, 0, e.nz}, UVQ, QT_FRAME, FIXED);
      }
    }
    for (const auto& s : {std::array<double, 3>{-230, -110, 2}, std::array<double, 3>{-100, 60, 28}}) {   // :66
      for (double x = s[0]; x < s[1]; x += 22) block(q, x, x + 16, s[2] - 3, s[2] + 3, top, top + 1.4, QT_CANOPY);
    }
    for (const auto& deck : QT_DECKS) {   // :70
      const double x0 = deck[0], x1 = deck[1], d0 = deck[2], d1 = deck[3];
      block(q, x0, x1, d0, d1, top, top + 0.3, QT_DECK);
      for (const auto& p : {std::array<double, 4>{x0, x1, d0, d0 + 0.3}, std::array<double, 4>{x0, x1, d1 - 0.3, d1}, std::array<double, 4>{x0, x0 + 0.3, d0, d1}, std::array<double, 4>{x1 - 0.3, x1, d0, d1}}) block(q, p[0], p[1], p[2], p[3], top, top + 1.2, QT_WALL);
      for (double x = x0 + 3; x < x1 - 2; x += 2.6) {
        block(q, x, x + 0.12, d0 + 2, d0 + 7, top + 0.3, top + 0.33, QT_STRIPE);
        block(q, x, x + 0.12, d1 - 7, d1 - 2, top + 0.3, top + 0.33, QT_STRIPE);
      }
    }
    const int steps = 24;   // :79
    for (int k = 0; k < steps; k++) {
      const double z = z1 - (k * (z1 - z0)) / steps;
      block(q, X - w, X + w, z0 - 6, z, 0, foot + ((k + 1) * rise) / steps, k % 2 ? QT_STEP : shade(QT_STEP, 1.06));
    }
    for (const double s : {-1.0, 1.0}) {
      const double x0 = X + s * (w + 4);
      block(q, x0 - 4, x0 + 4, z0 - 6, z1 - 3, 0, foot + 4.2, hex("#4a5d3b"));
      block(q, x0 - 4, x0 + 4, z0 - 6, z0 + 14, foot + 4.2, foot + 9, hex("#4a5d3b"));
    }
    block(q, X - 18, X + 18, z0 - 16, z0 - 3, py, py + 8, QT_GLASS);   // :90
    for (double x = X - 18; x <= X + 18; x += 3) block(q, x - 0.1, x + 0.1, z0 - 2.95, z0 - 2.8, py, py + 8, QT_FRAME);
    block(q, X - 18, X + 18, z0 - 3, z0 - 2.4, py + 8, py + 8 + QT_BAND_H, QT_RED);
    const double cy0 = py + 8 + QT_BAND_H + 0.6;
    const double cy1 = cy0 - 2.5;
    const double cz = z0 + 10;
    q.quad({{V3{X - 20, cy0, z0 - 3}, V3{X + 20, cy0, z0 - 3}, V3{X + 20, cy1, cz}, V3{X - 20, cy1, cz}}}, {0, 0.97, 0.24}, UVQ, QT_CANOPY, FIXED);
    q.quad({{V3{X - 20, cy1, cz}, V3{X + 20, cy1, cz}, V3{X + 20, cy0, z0 - 3}, V3{X - 20, cy0, z0 - 3}}}, {0, -0.97, -0.24}, UVQ, QT_CANOPY, FIXED);
    for (double x = X - 20; x <= X + 20; x += 5) beam(q, {x, cy0 + 0.1, z0 - 3}, {x, cy1 + 0.1, cz}, 0.12, QT_FRAME);
    for (const double x : {X - 19, X - 6, X + 6, X + 19}) beam(q, {x, py, cz - 0.5}, {x, cy1, cz - 0.5}, 0.18, QT_FRAME);
    for (const double s : {-1.0, 1.0}) block(q, X + s * 37 - 14, X + s * 37 + 14, 45.6, 46.3, foot, foot + 4.2, QT_GLASS);
  });
  signText(out, "WESTFIELD LES 4 TEMPS", X * sx, py + 8 + QT_BAND_H / 2, (z0 - 2.35) * sz, 1.9, {0.98, 0.98, 0.98}, 0.0);   // :103
  paris_d3::cutDomeImax(out, fit);
}
}  // namespace defense_famous
}  // namespace geo
