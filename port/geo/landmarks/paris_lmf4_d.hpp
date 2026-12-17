// lmF4 (d): paris/museums/faculte-medecine.ts. Line-by-line; `// faculte-medecine.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "paris_lmf4_modern.hpp"
#include "paris_lmf4_civic.hpp"

namespace geo {
namespace lmf4 {
namespace fmed_ts {
using palaces::Pal;
using lmf4::modern_ts::railX;
using lmf4::mcivic_ts::bands;
using lmf4::mcivic_ts::rustic;
constexpr double FIXED_ = 0;
constexpr double HX = 69.9;  // :10
constexpr double HZ = 40.8;
inline Ring OUTER() { return palaces::pts({-67, -35, -30.4, -40.8, -30.4, -37.4, -18.6, -37.4, -18, -9.6, 13.6, -9.7, 13.6, -37.4, 25.3, -37.4, 25.3, -40.8, 67.1, -36.1, 69.9, -31.9, 47.4, 39.9, 45.4, 40.8, -8.9, 15.7, -69.9, -15.7}); }  // :17
inline std::vector<Ring> COURTS() { return {palaces::pts({26.9, -27.3, 26.9, -13.3, 32, -14.1, 47.5, -9, 52.3, -24.7}), palaces::pts({25.6, -2.8, 18.3, 11.5, 38.1, 21, 42.7, 6.7, 27, -2.3})}; }

// faculte-medecine.ts:44
inline void draw(MeshBuilder& out) {
  const Pal p = palaces::palette("#d9ccae", "#545a5f");
  const double E = 19.2;
  const Ring outer = OUTER();
  std::vector<Ring> rings = {outer};
  for (const Ring& c : COURTS()) rings.push_back(c);
  palaces::ExtrudeOpts eo;
  eo.eaves = E; eo.bay = 4.2; eo.win = 1.7; eo.rise = 3.4; eo.inset = 2; eo.dormers = false;
  eo.storeys = {{0, 3.6, false, 1.3}, {7.2, 4, false, 0.8}, {13.4, 2.8, false, 0.8}};
  palaces::extrude(out, rings, p, eo);
  rustic(out, outer, 0.2, 6.6, 0.75, p.deep, 8);
  bands(out, outer, {6.8}, 0.34, 0.2, p.trim, 6);

  const double x0 = -30.4;
  const double x1 = 25.3;
  const double f = -40.8;
  const double Y = 9.6;
  const int n = 14;
  const double step = (x1 - x0 - 1.4) / (n - 1);
  auto col = [&](double x, double z) { classicalColumn(out, x, z, 0.6, Y - 0.1, 0.5, p.stone, monuments::colOpts(ColumnOrder::ionic, ColumnTier::near, M_PI, FIXED_, p.trim)); };
  for (int i = 0; i < n; i++) col(x0 + 0.7 + step * i, f + 0.7);
  for (int i = 4; i < n - 4; i++) {
    col(x0 + 0.7 + step * i, f + 3.8);
    if (i % 2 == 0) col(x0 + 0.7 + step * i, f + 7);
  }
  block(out, x0 - 0.3, x1 + 0.3, f - 0.5, f + 7.6, 0, 0.6, shade(p.stone, 0.88));
  for (const double a : {x0 + 5.7, x1 - 5.7}) {
    palaces::rectOn(out, Face::mz, -37.4, a - 2.4, a + 2.4, 0.9, 7.8, p.trim, 0.03);
    palaces::archOn(out, Face::mz, -37.4, a, 1.2, 3.8, 6, p.glass, 0.07);
    railX(out, a - 1.9, a + 1.9, -37.55, 0.6, 2.2, 0.28, p.dark);
  }
  railX(out, x0 + 0.7 + step, x0 + 0.7 + step * 4, f + 0.7, 0.6, 2.4, 0.3, p.dark);
  railX(out, x0 + 0.7 + step * 9, x0 + 0.7 + step * 12, f + 0.7, 0.6, 2.4, 0.3, p.dark);

  const double bz = -33.6;
  block(out, x0, x1, f, bz, Y, E, p.stone);
  block(out, x0 - 0.1, x1 + 0.1, f - 0.25, bz, Y - 0.1, Y + 1.25, p.trim);
  palaces::rectOn(out, Face::mz, f - 0.25, x0, x1, Y + 0.95, Y + 1.05, p.deep, 0.03);
  palaces::slabOn(out, Face::mz, f - 0.25, x0 - 0.2, x1 + 0.2, Y + 1.25, Y + 1.55, 0.2, shade(p.trim, 1.03));
  block(out, x0, x1, f, bz, Y - 0.1, Y, shade(p.stone, 0.66));
  const double cx = (x0 + x1) / 2;
  for (int i = 0; i < 12; i++) {
    const double x = x0 + 2.3 + ((x1 - x0 - 4.6) * i) / 11;
    if (std::fabs(x - cx) < 8.4) continue;
    palaces::rectOn(out, Face::mz, f, x - 1.25, x + 1.25, Y + 2.3, E - 2.1, p.trim, 0.05);
    palaces::rectOn(out, Face::mz, f, x - 1, x + 1, Y + 2.55, E - 2.35, p.glass, 0.09);
    palaces::slabOn(out, Face::mz, f, x - 1.45, x + 1.45, E - 2.1, E - 1.85, 0.16, p.trim);
  }
  palaces::rectOn(out, Face::mz, f, cx - 8, cx + 8, Y + 2.2, E - 1.9, p.trim, 0.05);
  palaces::rectOn(out, Face::mz, f, cx - 7.7, cx + 7.7, Y + 2.45, E - 2.15, shade(p.stone, 0.84), 0.07);
  const Rgb relief = shade(p.stone, 0.98);
  for (int i = 0; i < 9; i++) {
    const double x = cx - 6.6 + (13.2 * i) / 8;
    const bool seated = i == 1 || i == 4 || i == 7;
    const double top = Y + (seated ? 4.6 : 5.6);
    palaces::rectOn(out, Face::mz, f, x - (seated ? 0.62 : 0.42), x + (seated ? 0.62 : 0.42), Y + 2.6, top, relief, 0.1);
    palaces::rectOn(out, Face::mz, f, x - 0.21, x + 0.21, top + 0.03, top + 0.52, relief, 0.1);
  }
  palaces::slabOn(out, Face::mz, f, x0 - 0.2, x1 + 0.2, E - 1.3, E - 0.9, 0.2, shade(p.stone, 0.95));
  for (double x = x0 + 0.3; x < x1; x += 0.8) block(out, x, x + 0.34, f - 0.3, f, E - 0.9, E - 0.7, p.trim);
  palaces::slabOn(out, Face::mz, f, x0 - 0.4, x1 + 0.4, E - 0.7, E, 0.55, p.trim);
  palaces::SideOpts so;
  so.sides = std::vector<Face>{Face::mz, Face::pz};
  so.h = 1.05;
  palaces::balustrade(out, x0, x1, f + 0.2, bz, E, p, so);
  block(out, x0, x1, f + 0.2, bz, E - 0.1, E, p.lead);

  block(out, -18.3, 13.6, f + 7.6, -9.6, 0, 0.08, shade(p.stone, 0.72));
  const double tf = -9.6;
  const double tx = -2.4;
  block(out, tx - 12, tx + 12, tf - 0.3, tf + 8, 0, E + 0.3, p.stone);
  for (int i = 0; i < 6; i++) classicalColumn(out, tx - 8.75 + i * 3.5, tf - 2.6, 1.1, 13.6, 0.72, p.stone, monuments::colOpts(ColumnOrder::corinthian, ColumnTier::near, std::nullopt, FIXED_, p.trim));
  for (int i = 0; i < 3; i++) block(out, tx - 11 + i * 0.4, tx + 11 - i * 0.4, tf - 4.6 + i * 0.5, tf - 0.3, 0, 0.36 * (i + 1), shade(p.stone, 0.86));
  block(out, tx - 10.5, tx + 10.5, tf - 3.6, tf - 0.3, 13.6, 15.2, p.trim);
  block(out, tx - 10.5, tx + 10.5, tf - 3.6, tf - 0.3, 13.55, 13.6, shade(p.stone, 0.66));
  palaces::pedimentOn(out, Face::mz, tf - 3.6, tx - 10.9, tx + 10.9, 15.2, 3.3, 3.3, p.stone);
  palaces::rectOn(out, Face::mz, tf - 0.3, tx - 8, tx + 8, 1.1, 13.5, shade(p.stone, 0.76), 0.02);
  palaces::archOn(out, Face::mz, tf - 0.3, tx, 1.1, 3.6, 7, p.dark, 0.05);
  const Rgb domeC = shade(p.lead, 1.2);
  dome(out, tx, tf + 13, E, 9.5, 5.2, domeC, 14);
}
// faculte-medecine.ts:40
inline void faculteMedecine(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) { draw(q); }); }
}  // namespace fmed_ts
}  // namespace lmf4
}  // namespace geo
