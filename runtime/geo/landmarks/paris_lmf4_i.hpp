// lmF4 (i): paris/museums/hotel-dieu.ts. Line-by-line; `// hotel-dieu.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "paris_palaces_common.hpp"
#include "paris_lmf4_civic.hpp"

namespace geo {
namespace lmf4 {
namespace hdieu_ts {
using palaces::Pal;
using lmf4::mcivic_ts::archesRound;
using lmf4::mcivic_ts::bands;
using lmf4::mcivic_ts::rustic;
constexpr double HX = 68.2;  // :7
constexpr double HZ = 85.3;
inline Ring OUTER() {  // :12
  return palaces::pts({-54.6, -84.5, 67.2, -84.8, 67.4, -35.7, 31.0, -36.4, 29.5, 1.4, 67.6, 2.0, 67.7, 12.7, 29.1, 12.2, 28.8, 20.2, 62.4, 19.6, 64.3, 42.9, 41.6, 42.4, 41.5, 48.3,
                       67.9, 50.4, 68.2, 84.6, -26.6, 84.4, -68.2, 82.0, -65.4, 47.9, -25.4, 48.7, -25.1, 41.6, -64.9, 42.2, -63.1, 19.0, -24.3, 20.3, -24.0, 11.9, -62.5, 13.3, -61.7, 2.7, -31.2, 1.5,
                       -31.2, -2.1, -49.4, 0.1, -47.9, -30.9, -27.1, -31.3, -27.0, -35.6, -58.7, -34.3});
}
inline std::vector<Ring> COURTS() {  // :17
  return {palaces::pts({-48.9, -74.4, -50.3, -45.7, -21.7, -46.3, -20.7, -74.8}),
          palaces::pts({-6.6, -71.1, -7.4, -47.5, 17.3, -47.6, 18.0, -71.2}),
          palaces::pts({32.5, -74.6, 31.6, -46.4, 61.2, -46.4, 60.7, -74.7}),
          palaces::pts({-61.3, 58.7, -62.4, 72.1, -42.1, 72.5, -41.6, 59.1}),
          palaces::pts({27.4, 60.4, 26.9, 73.7, 63.2, 74.4, 63.1, 61.0}),
          palaces::pts({-5.2, -37.8, -3.6, 41.8, 14.6, 41.4, 13.4, -37.4})};
}

// hotel-dieu.ts:108
inline void screen(MeshBuilder& out, const Pal& p, double x, double z0, double z1) {
  const Face f = x > 0 ? Face::px : Face::mx;
  block(out, x - 0.45, x + 0.45, z0, z1, 0, 5.2, p.stone);
  block(out, x - 0.65, x + 0.65, z0, z1, 5, 5.6, p.trim);
  const double n = std::max(1.0, jsRound((z1 - z0) / 4.2));
  for (int i = 0; i < (int)n; i++) {
    const double z = z0 + ((i + 0.5) * (z1 - z0)) / n;
    palaces::archOn(out, f, x + (x > 0 ? 0.45 : -0.45), z, 0.7, 2.4, 3.8, shade(p.stone, 0.62), 0.05);
  }
}
// hotel-dieu.ts:32
inline void draw(MeshBuilder& out) {
  const Pal p = palaces::palette("#d9d3c2", "#4a5157");
  const double E = 16;
  const Ring outer = OUTER();
  std::vector<Ring> rings = {outer};
  for (const Ring& c : COURTS()) rings.push_back(c);
  palaces::ExtrudeOpts eo;
  eo.eaves = E; eo.bay = 4.6; eo.win = 1.9; eo.rise = 4.4; eo.inset = 1.5; eo.dormers = false;
  eo.storeys = {{6.2, 4.2, false, 1}, {11.6, 2.3, false, 0.9}};
  palaces::extrude(out, rings, p, eo);
  rustic(out, outer, 0.2, 5.9, 0.75, p.deep, 6);
  bands(out, outer, {5.9}, 0.36, 0.2, p.trim, 6);
  bands(out, outer, {11.4}, 0.2, 0.12, p.trim, 6);
  archesRound(out, outer, 1, 4.4, 2.3, 4.6, p.glass, 0.1, 8);
  const double scr[4][3] = {{67.4, -35.7, 2}, {66, 12.7, 19.6}, {-63, -2, 2.7}, {-60.5, -34.3, -2.1}};
  for (const auto& s : scr) screen(out, p, s[0], s[1], s[2]);

  const double f = -84.8;
  const double pfs[2][2] = {{-55.2, -31.5}, {44, 67.8}};
  for (const auto& ab : pfs) {
    const double a = ab[0], b = ab[1];
    const double pf = f - 0.8;
    block(out, a, b, pf, f + 11, 0, E + 1.2, p.stone);
    for (double y = 0.95; y < 5.9; y += 0.75) palaces::rectOn(out, Face::mz, pf, a, b, y - 0.05, y + 0.04, p.deep, 0.03);
    palaces::slabOn(out, Face::mz, pf, a - 0.1, b + 0.1, 5.9, 6.3, 0.2, p.trim);
    palaces::slabOn(out, Face::mz, pf, a - 0.4, b + 0.4, E + 0.3, E + 1.2, 0.45, p.trim);
    const double m = (a + b) / 2;
    for (const double dx : {-7.2, 0.0, 7.2}) {
      palaces::archOn(out, Face::mz, pf, m + dx, 1, 2.6, 4.5, p.glass, 0.08);
      palaces::rectOn(out, Face::mz, pf, m + dx - 1.25, m + dx + 1.25, 7, 11.6, p.trim, 0.05);
      palaces::archOn(out, Face::mz, pf, m + dx, 7.2, 2.1, 4.2, p.glass, 0.08);
      palaces::rectOn(out, Face::mz, pf, m + dx - 1.05, m + dx + 1.05, 12.7, 15.2, p.glass, 0.08);
    }
    for (const double x : {a + 0.55, b - 0.55}) {
      for (double y = 6.6; y < E; y += 1.05) palaces::rectOn(out, Face::mz, pf, x - 0.6, x + 0.6, y, y + 0.68, p.trim, 0.09);
    }
    palaces::hipRoof(out, a, b, pf, f + 11, E + 1.2, 6, p.slate, 0.25);
  }
  const double cx = 6.3;
  const double hw = 15.4;
  const double pf = f - 1.6;
  block(out, cx - hw, cx + hw, pf, f + 13, 0, E + 3, p.stone);
  for (double y = 0.95; y < 9.4; y += 0.75) palaces::rectOn(out, Face::mz, pf, cx - hw, cx + hw, y - 0.05, y + 0.04, p.deep, 0.03);
  for (int i = 0; i < 3; i++) block(out, cx - 10.5 + i * 0.3, cx + 10.5 - i * 0.3, pf - 1.6 + i * 0.5, pf, 0, 0.22 * (i + 1), shade(p.stone, 0.88 + (i % 2) * 0.05));
  for (const double dx : {-6.2, 0.0, 6.2}) {
    palaces::rectOn(out, Face::mz, pf, cx + dx - 2.7, cx + dx + 2.7, 0.7, 9.3, shade(p.stone, 0.88), 0.03);
    palaces::archOn(out, Face::mz, pf, cx + dx, 0.7, 4.4, 8.2, p.dark, 0.06);
    palaces::rectOn(out, Face::mz, pf, cx + dx - 1.5, cx + dx + 1.5, 10.8, 14.7, p.trim, 0.05);
    palaces::archOn(out, Face::mz, pf, cx + dx, 11, 2.4, 3.5, p.glass, 0.08);
  }
  for (const double x : {cx - hw + 2.6, cx + hw - 2.6}) {
    palaces::archOn(out, Face::mz, pf, x, 1.2, 1.9, 4.5, p.glass, 0.08);
    palaces::archOn(out, Face::mz, pf, x, 11, 1.9, 3.5, p.glass, 0.08);
  }
  palaces::slabOn(out, Face::mz, pf, cx - hw - 0.1, cx + hw + 0.1, 9.4, 10.1, 0.3, p.trim);
  palaces::rectOn(out, Face::mz, pf, cx - 10, cx + 10, 9.5, 10, shade(p.trim, 0.72), 0.31);
  for (const double x : {cx - hw + 0.6, cx + hw - 0.6, cx - 9.2, cx + 9.2}) block(out, x - 0.5, x + 0.5, pf - 0.3, pf, 10.1, E + 1.6, p.trim);
  palaces::slabOn(out, Face::mz, pf, cx - hw - 0.5, cx + hw + 0.5, E + 1.8, E + 3, 0.6, p.trim);
  palaces::pedimentOn(out, Face::mz, pf, cx - 10, cx + 10, E + 3, 3.1, 0.6, p.stone);
  palaces::clockOn(out, Face::mz, pf - 0.55, cx, E + 4.1, 0.85, p);
  palaces::hipRoof(out, cx - hw, cx + hw, pf + 0.2, f + 13, E + 3, 7, p.slate, 0.1);
}
// hotel-dieu.ts:28
inline void hotelDieu(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) { draw(q); }); }
}  // namespace hdieu_ts
}  // namespace lmf4
}  // namespace geo
