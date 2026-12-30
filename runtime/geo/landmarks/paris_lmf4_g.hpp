// lmF4 (g): paris/museums/mobilier-national.ts. Line-by-line; `// mobilier-national.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "signage.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "paris_lmf4_modern.hpp"
#include "paris_lmf4_civic.hpp"

namespace geo {
namespace lmf4 {
namespace mobnat_ts {
using palaces::Pal;
using lmf4::modern_ts::railX;
using lmf4::modern_ts::piers;
using lmf4::modern_ts::ribbons;
using lmf4::modern_ts::archBand;
using lmf4::mcivic_ts::bands;
constexpr double FIXED_ = 0;
constexpr double HX = 38.2;  // :10
constexpr double HZ = 36.9;
inline Ring OUTER() {  // :14
  return palaces::pts({-38.2, 22.5, -37.9, -19.3, -29.1, -19.2, -29.1, -25.2, -23.1, -25.1, -23.3, -36.8, -11.4, -36.9, -11.1, -18.8, -17.4, -18.6, -17.8, 16.3, 11.4, 16.3, 11.3, -18.6,
                       5.5, -18.6, 5.7, -36.8, 17.7, -36.6, 17.5, -25.1, 23.3, -25.1, 23.3, -19.2, 32.4, -19.1, 32.3, 21.8, 38.2, 21.8, 38.2, 36.9, -23.8, 36.9, -23.7, 31, -29.2, 31, -29.5, 27.6, -32.5, 27.7, -32.5, 22.4});
}

// mobilier-national.ts:105 An iron gate along x at z: its bars and two rails.
inline void gate(MeshBuilder& out, double x0, double x1, double z, double h, const Rgb& c) {
  railX(out, x0, x1, z, 0.1, h, 0.22, c);
  block(out, x0, x1, z - 0.04, z + 0.04, h * 0.45, h * 0.45 + 0.08, c);
}

// mobilier-national.ts:41
inline void draw(MeshBuilder& out) {
  const Pal p = palaces::palette("#c2a266", "#b39453");
  const Rgb frame = shade(p.stone, 1.08);
  const double E = 19;
  const Ring outer = OUTER();
  Pal pf = p;
  pf.trim = frame;
  palaces::ExtrudeOpts eo;
  eo.eaves = E; eo.bay = 4.2; eo.win = 2.3; eo.rise = 6; eo.inset = 2.4; eo.dormers = false; eo.frames = false;
  eo.storeys = {{0, 3.2, false, 1}, {5.2, 3.3, false, 0.7}, {9.6, 3.3, false, 0.7}, {14, 2.8, false, 0.8}};
  palaces::extrude(out, {outer}, pf, eo);
  piers(out, {outer}, 0, E - 0.3, 4.2, 0.46, frame, 0.14, 4);
  ribbons(out, {outer}, {{5, 5.28}, {9.4, 9.68}, {13.8, 14.08}}, frame, 0.14, 0, 4);
  bands(out, outer, {0}, 0.7, 0.18, shade(p.stone, 0.78), 4);
  const double ab[2][2] = {{-23, -11.6}, {5.9, 17.5}};
  for (const auto& q : ab) {
    const double a = q[0], b = q[1];
    const int n = 3;
    for (int i = 0; i < n; i++) {
      const double x = a + (b - a) * ((i + 0.5) / n);
      for (const double y : {1.8, 6.4, 10.8}) {
        palaces::rectOn(out, Face::mz, -36.9, x - 1.25, x + 1.25, y - 0.2, y + 3.3, frame, 0.05);
        palaces::rectOn(out, Face::mz, -36.9, x - 1.05, x + 1.05, y, y + 3.1, p.glass, 0.09);
        palaces::rectOn(out, Face::mz, -36.9, x - 1.05, x + 1.05, y + 1.8, y + 3.1, {0.9, 0.88, 0.82}, 0.11);
        railX(out, x - 1.05, x + 1.05, -37.08, y, 0.9, 0.25, p.dark);
      }
    }
  }
  auto panels = [&](double x0, double x1, double z, double s, int n) {
    const double w = (x1 - x0) / n;
    for (int i = 0; i < n; i++) {
      const double a = x0 + w * i + 0.25;
      const double b = x0 + w * (i + 1) - 0.25;
      out.quad({{{a, E + 0.5, z + s * 0.25}, {b, E + 0.5, z + s * 0.25}, {b, E + 5.4, z + s * 2.2}, {a, E + 5.4, z + s * 2.2}}}, {0, 0.4, -s}, UVQ, shade(p.stone, 0.88), FIXED_);
    }
  };
  panels(-17.5, 11.2, 16.3, -1, 7);
  panels(-23, -11.5, -36.85, 1, 3);
  panels(5.8, 17.5, -36.85, 1, 3);
  railX(out, -17.5, 11.2, 18.2, E + 6, 1, 0.9, p.dark);
  railX(out, -22, 36, 34.5, E + 6, 1, 0.9, p.dark);

  const double z0 = -37.5;
  const double z1 = -36.3;
  const double y = 10.4;
  const Rgb tone = shade(p.stone, 1.04);
  archBand(out, -11.4, 5.7, z0, z1, y, 1.4, 1.5, tone);
  palaces::slabOn(out, Face::mz, z0, -11.4, -9.8, 0, y + 0.6, 0, tone, -1.2);
  palaces::slabOn(out, Face::mz, z0, 4.1, 5.7, 0, y + 0.6, 0, tone, -1.2);
  for (const double x : {-7.7, -6.3, 0.6, 2.0}) classicalColumn(out, x, -36.9, 0.7, y + 0.9, 0.46, tone, monuments::colOpts(ColumnOrder::doric, ColumnTier::mid, std::nullopt, FIXED_));
  for (const double x : {-7.0, 1.3}) block(out, x - 1.4, x + 1.4, -37.6, -36.2, 0, 0.75, shade(p.stone, 0.72));
  gate(out, -5.4, -0.3, -36.9, 3.2, p.dark);
  gate(out, -9.8, -8.2, -36.9, 3, p.dark);
  gate(out, 2.8, 4.1, -36.9, 3, p.dark);
  block(out, -17.4, 11.2, -36.8, 16.2, 0, 0.12, {0.33, 0.31, 0.29});
  block(out, -2.91, -2.79, -37, -36.88, y + 2.8, y + 11, p.lead);
  palaces::rectOn(out, Face::mx, -2.85, -36.94, -35.7, y + 9.1, y + 10.8, {0.13, 0.24, 0.55}, 0.01);
}
// mobilier-national.ts:35
inline void mobilierNational(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) { draw(q); });
  SignSpec ss; ss.type = "flat"; ss.text = "LE MOBILIER NATIONAL"; ss.h = 0.44; ss.face = "roman"; ss.colour = Rgb{0.3, 0.22, 0.1}; ss.tracking = 0.14; ss.lit = "none"; ss.w = 10;  // mobilier-national.ts:34
  sign(out, ss, signPoint(-2.85 * fit.hx / HX, 12.1, -37.15 * fit.hz / HZ, SIGN_PI));
}
}  // namespace mobnat_ts
}  // namespace lmf4
}  // namespace geo
