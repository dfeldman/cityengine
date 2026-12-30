// lmF4 (f): paris/museums/ensam.ts. Line-by-line; `// ensam.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "js_trig.hpp"
#include "paris_palaces_common.hpp"
#include "paris_lmf4_modern.hpp"
#include "paris_lmf4_civic.hpp"

namespace geo {
namespace lmf4 {
namespace ensam_ts {
using palaces::Pal;
using lmf4::modern_ts::railX;
using lmf4::mcivic_ts::bands;
using lmf4::mcivic_ts::stack;
constexpr double HX = 79.7;  // :9
constexpr double HZ = 67.7;
inline Ring OUTER() { return palaces::pts({79.3, -67.6, 79.7, 67.7, 33.7, 67.7, 33.6, 58.6, 25.6, 60.5, 25.6, 67.7, -42.1, 67.7, -42.3, 54.6, -48.4, 54.7, -48.6, 63.1, -56.3, 63, -56.2, 67.7, -79.4, 67.7, -79.7, -67.6}); }  // :13
inline std::vector<Ring> COURTS() {  // :14
  return {palaces::pts({68.8, -56.3, 27.4, -56.1, 27.9, -11.9, 69.2, -12.3}),
          palaces::pts({17.8, -56.3, 9, -56.2, 9.1, -39, 17.8, -39}),
          palaces::pts({-8.5, -56, -17.3, -56, -17.4, -38.9, -8.8, -39}),
          palaces::pts({-27.8, -56.2, -69, -56.3, -69.2, -11.9, -27.4, -12.4}),
          palaces::pts({17.7, -30.1, -17.5, -29.8, -17.5, -11.9, 17.3, -12}),
          palaces::pts({75.3, 1.6, -72.8, 0.8, -72.7, 18.3, -61.7, 18.3, -61.7, 9.7, -50.3, 9.7, -50.2, 18.3, -39.2, 18.3, -39.3, 9.7, 40.4, 11.8, 40.6, 20.5, 74.3, 20.6})};
}

// ensam.ts:128 The half-circle pediment: a disc of stone in the wall's plane on a moulded rim, the carved group on it, and its thickness.
inline void halfCircle(MeshBuilder& out, double x, double z, double y, double r, const Rgb& stone, const Rgb& trim, const Rgb& shadow) {
  const int n = 14;
  auto P = [&](double a, double rr, double d) -> V3 { return {x + jsCos(a) * rr, y + jsSin(a) * rr, z - d}; };
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI;
    const double a1 = ((double)(i + 1) / n) * M_PI;
    out.quad({{P(0, 0, 0.05), P(a1, r - 1.2, 0.05), P(a0, r - 1.2, 0.05), P(0, 0, 0.05)}}, {0, 0, -1}, UVQ, shadow, 0);
    out.quad({{P(a0, r - 1.2, 0.4), P(a0, r, 0.4), P(a1, r, 0.4), P(a1, r - 1.2, 0.4)}}, {0, 0, -1}, UVQ, trim, 0);
    out.quad({{P(a1, r, 0.4), P(a0, r, 0.4), P(a0, r, -3), P(a1, r, -3)}}, {jsCos((a0 + a1) / 2), jsSin((a0 + a1) / 2), 0}, UVQ, stone, 0);
    out.quad({{P(a1, r - 1.2, 0.4), P(a0, r - 1.2, 0.4), P(a0, r - 1.2, 0.05), P(a1, r - 1.2, 0.05)}}, {0, 0, -1}, UVQ, shade(shadow, 0.8), 0);
  }
  block(out, x - 1.1, x + 1.1, z - 0.35, z - 0.05, y + 1.5, y + 4.2, trim);
  block(out, x - 0.5, x + 0.5, z - 0.32, z - 0.05, y + 0.4, y + 1.5, trim);
  for (const double s : {-1.0, 1.0}) {
    palaces::statue(out, x + s * 2.7, z - 0.32, y + 0.05, 2.3, trim);
    block(out, x + s * 3.5 - 0.9, x + s * 3.5 + 0.9, z - 0.35, z - 0.05, y, y + 0.9, trim);
  }
}

// ensam.ts:47
inline void draw(MeshBuilder& out) {
  const Pal p = palaces::palette("#cfc2a0", "#7f4a38");
  const Rgb band = shade(p.stone, 0.8);
  const double E = 15.5;
  const Ring outer = OUTER();
  std::vector<Ring> rings = {outer};
  for (const Ring& c : COURTS()) rings.push_back(c);
  palaces::ExtrudeOpts eo;
  eo.eaves = E; eo.bay = 4; eo.win = 1.8; eo.rise = 5.5; eo.inset = 4; eo.dormers = false;
  eo.storeys = {{0, 2.8, false, 1.5}, {5.2, 3.4, false, 0.8}, {10.3, 3, false, 0.8}};
  palaces::extrude(out, rings, p, eo);
  std::vector<double> ys;
  for (double y = 0.9; y < 5; y += 0.9) ys.push_back(y);
  bands(out, outer, ys, 0.42, 0.05, band, 12);
  bands(out, outer, {4.95}, 0.3, 0.2, p.trim, 8);
  bands(out, outer, {10.05}, 0.22, 0.12, p.trim, 8);

  const double f = -68.4;
  const double x0 = -28;
  const double x1 = 27.6;
  block(out, x0, x1, f, -56, 0, E + 0.3, p.stone);
  for (const double y : ys) palaces::rectOn(out, Face::mz, f, x0, x1, y, y + 0.42, band, 0.04);
  palaces::slabOn(out, Face::mz, f, x0 - 0.1, x1 + 0.1, 4.95, 5.3, 0.22, p.trim);
  palaces::slabOn(out, Face::mz, f, x0 - 0.3, x1 + 0.3, E - 0.4, E + 0.3, 0.7, p.trim);
  roof(out, x0 - 0.3, x1 + 0.3, f - 0.3, -52, E + 0.3, 8, 8, 8, p.slate);
  for (const double a : {-1.0, 1.0}) {
    for (int i = 0; i < 4; i++) {
      const double x = a * (11 + i * 4.2);
      palaces::rectOn(out, Face::mz, f, x - 1.05, x + 1.05, 1.5, 4.2, p.trim, 0.05);
      palaces::rectOn(out, Face::mz, f, x - 0.85, x + 0.85, 1.7, 4, p.glass, 0.09);
      palaces::rectOn(out, Face::mz, f, x - 1.15, x + 1.15, 6, 9.6, p.trim, 0.05);
      palaces::rectOn(out, Face::mz, f, x - 0.95, x + 0.95, 6.2, 9.4, p.glass, 0.09);
      palaces::slabOn(out, Face::mz, f, x - 1.3, x + 1.3, 9.6, 9.85, 0.16, p.trim);
      palaces::rectOn(out, Face::mz, f, x - 1.15, x + 1.15, 10.7, 13.7, p.trim, 0.05);
      palaces::rectOn(out, Face::mz, f, x - 0.95, x + 0.95, 10.9, 13.5, p.glass, 0.09);
    }
  }
  const double w = 7.5;
  const double ff = f - 0.7;
  block(out, -w, w, ff, f, 0, E + 0.9, p.stone);
  for (const double y : ys) palaces::rectOn(out, Face::mz, ff, -w, w, y, y + 0.42, band, 0.03);
  palaces::rectOn(out, Face::mz, ff, -2.3, 2.3, 0.6, 4.8, p.trim, 0.04);
  palaces::archOn(out, Face::mz, ff, 0, 0.3, 3.1, 4.3, p.dark, 0.08);
  for (const double s : {-5.2, 5.2}) {
    palaces::rectOn(out, Face::mz, ff, s - 1, s + 1, 1.5, 4.2, p.trim, 0.04);
    palaces::rectOn(out, Face::mz, ff, s - 0.8, s + 0.8, 1.7, 4, p.glass, 0.08);
  }
  palaces::slabOn(out, Face::mz, ff, -w - 0.2, w + 0.2, 4.95, 5.35, 0.2, p.trim);
  for (const double s : {-w + 0.4, -2.7, 2.7, w - 0.4}) palaces::slabOn(out, Face::mz, ff, s - 0.4, s + 0.4, 5.35, E - 0.1, 0.2, p.trim);
  palaces::rectOn(out, Face::mz, ff, -2, 2, 5.9, 10, p.glass, 0.08);
  palaces::rectOn(out, Face::mz, ff, -2, 2, 10.9, 14, p.glass, 0.08);
  for (const double s : {-5.15, 5.15}) {
    palaces::rectOn(out, Face::mz, ff, s - 1.4, s + 1.4, 5.9, 10, p.glass, 0.08);
    palaces::rectOn(out, Face::mz, ff, s - 1.4, s + 1.4, 10.9, 14, p.glass, 0.08);
  }
  block(out, -3.6, 3.6, ff - 1.2, ff, 5.4, 5.65, p.trim);
  railX(out, -3.5, 3.5, ff - 1.15, 5.65, 1, 0.3, p.dark);
  palaces::slabOn(out, Face::mz, ff, -w - 0.3, w + 0.3, E - 0.3, E + 0.9, 0.5, p.trim);
  halfCircle(out, 0, ff + 0.1, E + 0.9, 7.2, p.stone, p.trim, shade(p.stone, 0.84));

  const double ends[2][2] = {{-79.7, -69.1}, {68.8, 79.5}};
  for (const auto& ab : ends) {
    const double a = ab[0], b = ab[1];
    block(out, a, b, f + 0.1, f + 9, 0, E + 0.8, p.stone);
    for (const double y : ys) palaces::rectOn(out, Face::mz, f + 0.1, a, b, y, y + 0.42, band, 0.03);
    palaces::slabOn(out, Face::mz, f + 0.1, a - 0.2, b + 0.2, E, E + 0.8, 0.5, p.trim);
    const double m = (a + b) / 2;
    for (const double s : {-2.6, 2.6}) {
      const double yy[3][2] = {{1.5, 4.2}, {6, 9.6}, {10.7, 13.7}};
      for (const auto& y01 : yy) {
        const double y0 = y01[0], y1 = y01[1];
        palaces::rectOn(out, Face::mz, f + 0.1, m + s - 1.15, m + s + 1.15, y0 - 0.2, y1 + 0.2, p.trim, 0.04);
        palaces::rectOn(out, Face::mz, f + 0.1, m + s - 0.95, m + s + 0.95, y0, y1, p.glass, 0.08);
      }
    }
    roof(out, a - 0.3, b + 0.3, f - 0.2, f + 9.3, E + 0.8, 6, 4.5, 4.5, p.slate);
  }

  const Rgb brick = {0.62, 0.36, 0.27};
  for (const double x : {-16.0, 16.0, -22.0, 22.0}) stack(out, x, -58, E + 3.5, E + 10.5, 0.85, 0.6, p.trim, brick);
  for (const double x : {-25.0, 25.0}) {
    block(out, x - 1.3, x + 1.3, -60.5, -57.9, E + 5.5, E + 7.6, p.trim);
    roof(out, x - 1.7, x + 1.7, -60.9, -57.5, E + 7.6, 1.1, 1.7, 1.7, shade(p.lead, 0.9));
  }
}
// ensam.ts:43
inline void ensam(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) { draw(q); }); }
}  // namespace ensam_ts
}  // namespace lmf4
}  // namespace geo
