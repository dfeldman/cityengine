// lmf4 (j): paris/museums/bnf-richelieu.ts. Line-by-line; `// bnf-richelieu.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "signage.hpp"
#include "paris_palaces_common.hpp"
#include "paris_lmf4_modern.hpp"
#include "paris_lmf4_civic.hpp"

namespace geo {
namespace lmf4 {
namespace bnf_ts {
using palaces::Pal;
using lmf4::modern_ts::railX;
using lmf4::mcivic_ts::bands;
using lmf4::mcivic_ts::rustic;
using lmf4::mcivic_ts::stack;
constexpr double HX = 88;  // :9
constexpr double HZ = 47;
inline Ring OUTER() { return palaces::pts({83.1, -46.6, 86.9, -41, 87.5, 13.1, 55.4, 13.6, 55.7, 37.6, 87.9, 37.3, 88, 45, 40.3, 46.3, 40.3, 6.8, -16.1, 7.4, -13.6, 15.8, -14.5, 45.6, -85.3, 46.8, -88, 44.7, -87.4, -46.7}); }  // :12
inline std::vector<Ring> COURTS() { return {palaces::pts({81.2, -2.4, 55.1, -2.1, 55.3, 5.7, 81.4, 5.5}), palaces::pts({-27, -35.7, -75.6, -35.5, -75.9, -6.7, -27, -7})}; }
constexpr double Fz = -47.2;  // :15 (TS `F`)
constexpr double DOOR = -51;  // :26

// bnf-richelieu.ts:129
inline void window(MeshBuilder& out, const Pal& p, double x, double f) {
  palaces::rectOn(out, Face::mz, f, x - 1.2, x + 1.2, 2, 5.6, shade(p.stone, 1.02), 0.04);
  palaces::rectOn(out, Face::mz, f, x - 0.95, x + 0.95, 2.2, 5.4, p.glass, 0.08);
  railX(out, x - 0.95, x + 0.95, f - 0.1, 2.2, 3.2, 0.3, p.dark);
  palaces::slabOn(out, Face::mz, f, x - 0.5, x + 0.5, 5.6, 7.7, 0.08, shade(p.stone, 0.98));
  palaces::rectOn(out, Face::mz, f, x - 1.55, x + 1.55, 9, 13.2, p.trim, 0.05);
  palaces::rectOn(out, Face::mz, f, x - 1.25, x + 1.25, 9.25, 12.9, p.glass, 0.09);
  palaces::rectOn(out, Face::mz, f, x - 0.05, x + 0.05, 9.25, 12.9, p.trim, 0.11);
  palaces::rectOn(out, Face::mz, f, x - 1.25, x + 1.25, 11.4, 11.48, p.trim, 0.11);
  palaces::slabOn(out, Face::mz, f, x - 1.65, x + 1.65, 8.5, 8.95, 0.3, p.trim);
  railX(out, x - 1.4, x + 1.4, f - 0.26, 8.95, 0.75, 0.22, shade(p.stone, 0.72));
  palaces::pedimentOn(out, Face::mz, f, x - 1.95, x + 1.95, 13.2, 1, 0.34, p.trim);
}

// bnf-richelieu.ts:28
inline void draw(MeshBuilder& out) {
  const Pal p = palaces::palette("#beb29a", "#555b60");
  const double E = 19.6;
  const Ring outer = OUTER();
  std::vector<Ring> rings = {outer};
  for (const Ring& c : COURTS()) rings.push_back(c);
  palaces::ExtrudeOpts eo;
  eo.eaves = E; eo.bay = 4.6; eo.win = 1.8; eo.rise = 4.6; eo.inset = 2.4; eo.dormers = false;
  eo.storeys = {{0, 2.8, false, 1.8}, {8.4, 4.2, false, 0.8}, {15.2, 1.8, false, 0.8}};
  palaces::extrude(out, rings, p, eo);
  rustic(out, outer, 0.3, 8, 0.72, p.deep, 8);
  bands(out, outer, {0}, 0.6, 0.12, shade(p.stone, 0.8), 8);
  bands(out, outer, {8}, 0.42, 0.26, p.trim, 8);
  bands(out, outer, {14.4}, 0.26, 0.14, p.trim, 8);

  const double F = Fz;
  const double x0 = -87.5;
  const double x1 = 84;
  block(out, x0, x1, F, F + 2.4, 0, E, p.stone);
  for (double y = 1; y < 8; y += 0.72) palaces::rectOn(out, Face::mz, F, x0, x1, y - 0.07, y + 0.07, shade(p.deep, 0.86), 0.03);
  palaces::slabOn(out, Face::mz, F, x0 - 0.2, x1 + 0.2, 0, 0.7, 0.16, shade(p.stone, 0.8));
  palaces::slabOn(out, Face::mz, F, x0 - 0.2, x1 + 0.2, 7.7, 8.5, 0.34, p.trim);
  const double bay = 7.2;
  const double pav[3][2] = {{-87.5, -71.5}, {DOOR - 8.5, DOOR + 8.5}, {68, 84}};
  auto inPav = [&](double x) { for (const auto& ab : pav) if (x > ab[0] - 1 && x < ab[1] + 1) return true; return false; };
  for (double x = x0 + bay / 2; x < x1; x += bay) {
    if (inPav(x)) continue;
    window(out, p, x, F);
    palaces::slabOn(out, Face::mz, F, x + bay / 2 - 0.55, x + bay / 2 + 0.55, 8.5, 14.3, 0.22, shade(p.stone, 0.97));
  }
  palaces::slabOn(out, Face::mz, F, x0 - 0.1, x1 + 0.1, 14.3, 14.7, 0.26, p.trim);
  int k = 0;
  for (double x = x0 + bay / 2; x < x1; x += bay) {
    if (inPav(x)) continue;
    if (k++ % 3 == 2) {
      palaces::archOn(out, Face::mz, F, x, 16.4, 1.5, 0.75, p.trim, 0.05);
      palaces::archOn(out, Face::mz, F, x, 16.5, 1.1, 0.55, p.glass, 0.09);
    } else {
      palaces::rectOn(out, Face::mz, F, x - 1.3, x + 1.3, 15.5, 17.8, p.trim, 0.05);
      palaces::rectOn(out, Face::mz, F, x - 1.1, x + 1.1, 15.7, 17.6, p.glass, 0.09);
    }
  }
  palaces::slabOn(out, Face::mz, F, x0 - 0.2, x1 + 0.2, E - 1.4, E - 0.9, 0.26, shade(p.stone, 0.95));
  palaces::slabOn(out, Face::mz, F, x0 - 0.5, x1 + 0.5, E - 0.9, E, 0.7, p.trim);

  for (const auto& ab : pav) {
    const double a = ab[0], b = ab[1];
    const double f = F - 0.7;
    const double m = (a + b) / 2;
    block(out, a, b, f, F + 6, 0, E + 1.6, p.stone);
    for (double y = 1; y < 8; y += 0.72) palaces::rectOn(out, Face::mz, f, a, b, y - 0.07, y + 0.07, shade(p.deep, 0.86), 0.03);
    palaces::slabOn(out, Face::mz, f, a - 0.2, b + 0.2, 7.7, 8.5, 0.34, p.trim);
    for (const double s : {-1.0, 1.0}) palaces::slabOn(out, Face::mz, f, m + s * (b - a) / 2 - s * 0.9 - 0.75, m + s * (b - a) / 2 - s * 0.9 + 0.75, 8.5, E - 1, 0.3, shade(p.stone, 1.02));
    for (const double dx : {-4.0, 4.0}) window(out, p, m + dx, f);
    palaces::rectOn(out, Face::mz, f, m - 1.5, m + 1.5, 11.2, 13.6, shade(p.stone, 0.9), 0.05);
    palaces::archOn(out, Face::mz, f, m, 11.6, 1.4, 1.4, p.trim, 0.08);
    palaces::slabOn(out, Face::mz, f, a - 0.3, b + 0.3, E - 0.9, E + 0.2, 0.7, p.trim);
    palaces::rectOn(out, Face::mz, f, m - 3.4, m + 3.4, 15.7, 17.7, p.trim, 0.05);
    palaces::rectOn(out, Face::mz, f, m - 3.1, m + 3.1, 15.9, 17.5, p.glass, 0.09);
    block(out, m - 5.5, m + 5.5, f + 0.1, f + 2, E + 0.2, E + 1.6, p.stone);
    palaces::segmentOn(out, Face::mz, f + 0.1, m, E + 1.6, 11.2, 2.6, p.trim, 0.12);
    palaces::segmentOn(out, Face::mz, f + 0.1, m, E + 1.7, 8.6, 1.8, shade(p.stone, 0.88), 0.16);
    palaces::PavOpts po;
    po.top = 4;
    palaces::pavilionRoof(out, a + 0.2, b - 0.2, f + 0.4, F + 11, E + 0.2, 7.5, p, po);
  }

  const double f = F - 0.7;
  palaces::rectOn(out, Face::mz, f, DOOR - 3.7, DOOR + 3.7, 0.4, 7.7, shade(p.stone, 1.03), 0.04);
  palaces::archOn(out, Face::mz, f, DOOR, 0.05, 5.4, 7, shade(p.lead, 0.82), 0.08);
  palaces::rectOn(out, Face::mz, f, DOOR - 2.7, DOOR + 2.7, 4.9, 5.75, shade(p.lead, 0.62), 0.11);

  const Rgb brick = {0.57, 0.3, 0.23};
  palaces::rectOn(out, Face::pz, 13.4, 55.8, 87.3, 0.8, E - 1, brick, 0.1);
  palaces::rectOn(out, Face::mz, 37.8, 55.8, 87.3, 0.8, E - 1, brick, 0.1);
  palaces::rectOn(out, Face::px, 55.5, 13.8, 37.5, 0.8, E - 1, brick, 0.1);
  for (double x = 58; x < 87; x += 4.6) {
    const double yy[3][2] = {{1.8, 5}, {8, 12.5}, {15, 17.6}};
    for (const auto& y01 : yy) {
      const double y0 = y01[0], y1 = y01[1];
      palaces::rectOn(out, Face::pz, 13.4, x - 1.2, x + 1.2, y0 - 0.25, y1 + 0.25, p.trim, 0.13);
      palaces::rectOn(out, Face::pz, 13.4, x - 0.95, x + 0.95, y0, y1, p.glass, 0.17);
    }
  }
  for (const double x : {-4.0, 13.0, 30.0}) for (const double z : {-30.0, -16.0, -2.0}) dome(out, x, z, E + 3.2, 6, 2.5, shade(p.lead, 1.15), 10);
  for (const double x : {-88.0 + 10, 60.0, 40.0, 10.0, -20.0}) stack(out, x, 30, E + 2, E + 7, 0.8, 1.5, shade(p.stone, 0.9), p.lead);
}
// bnf-richelieu.ts:17
inline void bnfRichelieu(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, HX, HZ, [](MeshBuilder& q) { draw(q); });
  SignSpec ss; ss.type = "flat"; ss.text = "BIBLIOTH\u00C8QUE NATIONALE"; ss.h = 0.34; ss.face = "roman"; ss.colour = Rgb{0.82, 0.68, 0.34}; ss.tracking = 0.05; ss.lit = "none"; ss.w = 4.4;  // bnf-richelieu.ts:40
  sign(out, ss, signPoint(DOOR * fit.hx / HX, 5.5, (Fz - 0.65) * fit.hz / HZ, SIGN_PI));
}
}  // namespace bnf_ts
}  // namespace lmf4
}  // namespace geo
