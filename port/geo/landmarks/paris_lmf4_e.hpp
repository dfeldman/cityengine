// lmF4 (e): paris/museums/faculte-pharmacie.ts. Line-by-line; `// faculte-pharmacie.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "signage.hpp"
#include "column.hpp"
#include "js_trig.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "paris_lmf4_modern.hpp"
#include "paris_lmf4_civic.hpp"

namespace geo {
namespace lmf4 {
namespace fpha_ts {
using palaces::Pal;
using lmf4::modern_ts::railX;
using lmf4::mcivic_ts::bands;
using lmf4::mcivic_ts::rustic;
constexpr double FIXED_ = 0;
constexpr double HX = 52.6;  // :11
constexpr double HZ = 98.2;
inline Ring OUTER() {  // :18
  return palaces::pts({52.5, 98.2, 36.9, 87.4, 37.3, -37.8, 33.3, -37.9, 33, -32, 32.7, 53.6, 18.2, 53.5, 18.1, -5.6, -38, -5.7, -38.3, -19.1, -37.7, -37.8, -52.6, -38.1, -52.2, -98.1, -38.6, -98.2,
                       -38.5, -73.3, 16.8, -73, 16.9, -98.1, 52.5, -97.8, 52.6, -81.2, 47.2, -82.9, 47.2, -88.7, 30.6, -89.8, 30.6, -71.9, 52.6, -71.9});
}
inline std::vector<Ring> COURTS() { return {palaces::pts({-38.7, -46.2, -15.1, -46.1, -15, -59.3, -38.6, -59}), palaces::pts({-6.8, -46.1, 16.8, -46, 16.7, -59.2, -6.7, -59.3})}; }

// faculte-pharmacie.ts:107 A carved medallion on a -z wall: a raised disc and a darker one in it.
inline void medallion(MeshBuilder& out, double x, double f, double y, double r, const Rgb& c, const Rgb& d) {
  const double rrs[2] = {r, r * 0.72};
  const Rgb ccs[2] = {c, d};
  const double dds[2] = {0.06, 0.08};
  for (int k = 0; k < 2; k++) {
    const double rr = rrs[k], dd = dds[k];
    const Rgb& cc = ccs[k];
    for (int i = 0; i < 8; i++) {
      const double a0 = ((double)i / 8) * M_PI * 2;
      const double a1 = ((double)(i + 1) / 8) * M_PI * 2;
      out.quad({{{x, y, f - dd}, {x + jsCos(a1) * rr, y + jsSin(a1) * rr, f - dd}, {x + jsCos(a0) * rr, y + jsSin(a0) * rr, f - dd}, {x, y, f - dd}}}, {0, 0, -1}, UVQ, cc, FIXED_);
    }
  }
}

// faculte-pharmacie.ts:47
inline void draw(MeshBuilder& out) {
  const Pal p = palaces::palette("#d8ccb2", "#535a60");
  const double E = 18;
  const Ring outer = OUTER();
  std::vector<Ring> rings = {outer};
  for (const Ring& c : COURTS()) rings.push_back(c);
  palaces::ExtrudeOpts eo;
  eo.eaves = E; eo.bay = 4.2; eo.win = 1.7; eo.rise = 4.2; eo.inset = 2.2; eo.dormers = true;
  eo.storeys = {{0, 3.2, false, 1.4}, {7.2, 3.6, false, 0.8}, {13.4, 2.4, false, 0.6}};
  palaces::extrude(out, rings, p, eo);
  rustic(out, outer, 0.2, 6.8, 0.8, p.deep, 6);
  bands(out, outer, {6.8}, 0.34, 0.2, p.trim, 6);
  bands(out, outer, {12.9}, 0.26, 0.12, p.trim, 6);

  const double x0 = -38.5;
  const double x1 = 16.8;
  const double cx = (x0 + x1) / 2;
  const double f = -73.4;
  block(out, x0, x1, f, f + 4, 0, E, p.stone);
  const int n = 13;
  const double bay = (x1 - x0) / n;
  auto X = [&](int i) { return x0 + bay * (i + 0.5); };
  palaces::rectOn(out, Face::mz, f, x0, x1, 0.6, 6.5, shade(p.stone, 0.96), 0.01);
  palaces::slabOn(out, Face::mz, f, x0 - 0.1, x1 + 0.1, 0, 0.55, 0.3, shade(p.stone, 0.84));
  for (int i = 0; i < n; i++) palaces::archOn(out, Face::mz, f, X(i), 0.55, bay - 1.5, 5.7, i == 6 ? p.dark : shade(p.glass, 1.2), 0.04);
  for (int i = 0; i <= n; i++) {
    const double x = x0 + bay * i;
    for (const double s : {-0.34, 0.34}) classicalColumn(out, x + s, f - 0.5, 0.6, 6.15, 0.26, p.trim, monuments::colOpts(ColumnOrder::doric, ColumnTier::mid, std::nullopt, FIXED_));
  }
  palaces::slabOn(out, Face::mz, f, x0 - 0.2, x1 + 0.2, 6.15, 6.95, 0.8, p.trim);
  palaces::slabOn(out, Face::mz, f, x0 - 0.3, x1 + 0.3, 6.95, 7.2, 0.95, shade(p.trim, 1.03));
  for (int i = 0; i < n; i++) {
    const double x = X(i);
    if (i == 6) continue;
    palaces::rectOn(out, Face::mz, f, x - 1.25, x + 1.25, 8.2, 11.5, p.trim, 0.04);
    palaces::archOn(out, Face::mz, f, x, 8.3, 2, 3.8, p.glass, 0.08);
    palaces::rectOn(out, Face::mz, f, x - 1.15, x + 1.15, 8.05, 8.25, shade(p.trim, 0.92), 0.1);
    if (i < n - 1 && i != 5) medallion(out, x + bay / 2, f, 10.4, 0.62, p.trim, p.deep);
  }
  const double m = X(6);
  palaces::rectOn(out, Face::mz, f, m - 2, m + 2, 7.2, 12.7, p.trim, 0.05);
  palaces::archOn(out, Face::mz, f, m, 7.6, 2.7, 5, p.glass, 0.09);
  palaces::clockOn(out, Face::mz, f, m, 11, 0.72, p);
  for (const double s : {-2.4, -1.9, 1.9, 2.4}) palaces::slabOn(out, Face::mz, f, m + s - 0.17, m + s + 0.17, 7.2, 12.9, 0.16, p.trim);
  railX(out, m - 1.4, m + 1.4, f - 0.25, 7.3, 1, 0.3, p.dark);
  palaces::slabOn(out, Face::mz, f, x0 - 0.1, x1 + 0.1, 12.8, 13.15, 0.2, p.trim);
  for (int i = 0; i < n; i++) {
    palaces::rectOn(out, Face::mz, f, X(i) - 1.3, X(i) + 1.3, 13.65, 16.4, p.trim, 0.04);
    palaces::rectOn(out, Face::mz, f, X(i) - 1.1, X(i) + 1.1, 13.85, 16.2, p.glass, 0.08);
  }
  palaces::slabOn(out, Face::mz, f, x0 - 0.3, x1 + 0.3, E - 0.9, E, 0.7, p.trim);
  block(out, m - 9, m + 9, f + 0.3, f + 3, E, E + 3, p.stone);
  palaces::slabOn(out, Face::mz, f + 0.3, m - 9.2, m + 9.2, E + 2.7, E + 3.1, 0.4, p.trim);
  for (const double s : {-1.0, 1.0}) {
    block(out, m + s * 6.3 - 2, m + s * 6.3 + 2, f - 0.1, f + 0.3, E, E + 0.55, p.trim);
    for (const double d : {-0.8, 0.8}) palaces::statue(out, m + s * 6.3 + d, f + 0.05, E + 0.3, 2.2, shade(p.trim, 0.98));
  }

  const double fig[4] = {X(1), X(4), X(8), X(11)};
  for (const double x : fig) palaces::statue(out, x + bay / 2, f - 2.4, 0.9, 2.6, {0.17, 0.2, 0.18});
  for (const double x : fig) block(out, x + bay / 2 - 0.65, x + bay / 2 + 0.65, f - 3.05, f - 1.75, 0, 1, shade(p.stone, 0.9));

  const double z = -97.8;
  block(out, x0, x1, z - 0.2, z + 0.2, 0, 0.8, shade(p.stone, 0.9));
  railX(out, x0, x1, z, 0.8, 2.4, 0.4, p.dark);
  for (const double x : {x0, x0 + 18, cx + 4.5, cx - 4.5, x1 - 18, x1}) block(out, x - 0.6, x + 0.6, z - 0.6, z + 0.6, 0, 3.8, p.trim);
}
// faculte-pharmacie.ts:41
inline void facultePharmacie(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) { draw(q); });
  SignSpec ss; ss.type = "flat"; ss.text = "FACULT\u00C9 DE PHARMACIE"; ss.h = 0.52; ss.face = "roman"; ss.colour = Rgb{0.3, 0.26, 0.2}; ss.tracking = 0.08; ss.lit = "none"; ss.w = 8.5;  // faculte-pharmacie.ts:40
  sign(out, ss, signPoint(-10.85 * fit.hx / HX, 19.4, -73.45 * fit.hz / HZ, SIGN_PI));
}
}  // namespace fpha_ts
}  // namespace lmf4
}  // namespace geo
