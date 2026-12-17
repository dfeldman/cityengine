// landmarks/paris/palaces/tribunal-commerce.ts — tribunalCommerce (Tribunal de commerce de Paris, Ile de la Cite: two great fronts and the dome).
// Line-by-line; `// tribunal-commerce.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace tribunal_ts {

// tribunal-commerce.ts:7-9
constexpr double FIXED = 0;
constexpr double HX = 29.4;
constexpr double HZ = 36.1;

// tribunal-commerce.ts:11-14
inline std::vector<Ring> PLAN() {
  return {palaces::pts({-29.1, -31.6, 4.4, -34.6, 26.8, -35.8, 29.2, -34.3, 29.1, 35.1, 1.1, 35.0, -29.4, 35.1}), palaces::pts({2.2, -10.3, 19.1, -9.8, 18.3, 13.9, 1.3, 13.4})};
}

// tribunal-commerce.ts:78 front
inline void front(MeshBuilder& out, const palaces::Pal& p, palaces::F f, double plane, double t0, double t1, double n) {
  using palaces::F;
  // tribunal-commerce.ts:79-80
  const double out_ = (f == F::mx || f == F::mz) ? -1 : 1;
  const bool along = f == F::mz || f == F::pz;
  // tribunal-commerce.ts:81-84
  auto proud = [&](double a, double b, double d, double y0, double y1) {
    const Rgb& c = p.stone;
    if (along) block(out, std::min(a, b), std::max(a, b), std::min(plane, plane + out_ * d), std::max(plane, plane + out_ * d), y0, y1, c);
    else block(out, std::min(plane, plane + out_ * d), std::max(plane, plane + out_ * d), std::min(a, b), std::max(a, b), y0, y1, c);
  };
  // tribunal-commerce.ts:85-86
  const double len = t1 - t0;
  const double pw = 8.5;
  // tribunal-commerce.ts:87-95 the pavilions at the ends: proud, rusticated, crowned by a balustrade
  for (const std::array<double, 2> ab : {std::array<double, 2>{t0, t0 + pw}, std::array<double, 2>{t1 - pw, t1}}) {
    const double a = ab[0];
    const double b = ab[1];
    proud(a, b, 0.7, 0, 17.8);
    const double pl = plane + out_ * 0.7;
    for (double y = 0.7; y < 7.4; y += 0.7) palaces::rectOn(out, f, pl, a, b, y - 0.05, y + 0.05, p.deep, 0.035);
    palaces::archOn(out, f, pl, (a + b) / 2, 1.0, 2.6, 5.4, p.glass, 0.06);
    palaces::rectOn(out, f, pl, (a + b) / 2 - 1.1, (a + b) / 2 + 1.1, 8.6, 13.0, p.glass, 0.06);
    palaces::pedimentOn(out, f, pl, (a + b) / 2 - 1.8, (a + b) / 2 + 1.8, 13.2, 1.0, 0.3, p.trim);
  }
  // tribunal-commerce.ts:97-101 the middle: n great arches on columns, standing proud, an attic over them
  const double mw = std::min(len - 2 * pw - 6, n * 5.6);
  const double m0 = t0 + (len - mw) / 2;
  proud(m0 - 0.6, m0 + mw + 0.6, 1.4, 0, 18.4);
  const double pl = plane + out_ * 1.4;
  const double bay = mw / n;
  // tribunal-commerce.ts:102-105
  for (int k = 0; k < n; k++) {
    const double t = m0 + bay * (k + 0.5);
    palaces::archOn(out, f, pl, t, 0.6, bay * 0.62, 10.6, shade(p.dark, 1.6), 0.06);
  }
  // tribunal-commerce.ts:106-110
  for (int k = 0; k <= n; k++) {
    const double t = m0 + bay * k;
    const double cx = along ? t : pl + out_ * 0.55;
    const double cz = along ? pl + out_ * 0.55 : t;
    ColumnOpts co;
    co.order = ColumnOrder::corinthian;
    co.tier = ColumnTier::mid;
    co.tag = FIXED;
    co.trim = p.trim;
    classicalColumn(out, cx, cz, 0.6, 12.2, 0.42, p.trim, co);
  }
  // tribunal-commerce.ts:111
  palaces::slabOn(out, f, pl, m0 - 0.8, m0 + mw + 0.8, 12.2, 13.4, 1.0, p.trim);
  // tribunal-commerce.ts:112-120 the attic panel, and the crowning pediment and its four figures
  palaces::rectOn(out, f, pl, m0 + 1, m0 + mw - 1, 14.2, 17.2, p.deep, 0.05);
  palaces::pedimentOn(out, f, pl, m0 - 0.4, m0 + mw + 0.4, 18.4, 2.6, 0.8, p.trim);
  for (int k = 0; k < 4; k++) {
    const double t = m0 + mw * (0.15 + k * 0.233);
    const double sx = along ? t : pl + out_ * 0.6;
    const double sz = along ? pl + out_ * 0.6 : t;
    palaces::statue(out, sx, sz, 13.4, 3.6, p.trim);
  }
}

// tribunal-commerce.ts:21 draw
inline void draw(MeshBuilder& out) {
  using palaces::F;
  // tribunal-commerce.ts:22-23
  const palaces::Pal p = palaces::palette("#e2d8c3", "#4b5358");
  const double eaves = 17.2;
  // tribunal-commerce.ts:24-25
  palaces::ExtrudeOpts eo;
  eo.eaves = eaves;
  eo.bay = 3.9;
  eo.win = 1.7;
  eo.rise = 5.2;
  eo.inset = 2.4;
  eo.storeys = {palaces::Storey{0, 4.6, false, 1.0}, palaces::Storey{7.8, 4.4, false, 0.8}, palaces::Storey{13.8, 1.4, false, 0.4}};
  const std::vector<Ring> plan = PLAN();
  palaces::extrude(out, plan, p, eo);
  // tribunal-commerce.ts:27 the court's glass roof
  palaces::slab(out, plan[1], 18.8, 19.0, Rgb{0.5, 0.6, 0.64}, Rgb{0.3, 0.34, 0.36});
  // tribunal-commerce.ts:29 the Boulevard du Palais front: corner pavilions, and the five arches of its middle
  front(out, p, F::mx, -29.2, -31.6, 35.1, 5);
  // tribunal-commerce.ts:31 the quai front: three arches on composite columns, the pediment over the attic with its figures
  front(out, p, F::pz, 35.1, -29.4, 29.1, 3);
  // tribunal-commerce.ts:33-34 the dome
  const double x = -9.5;
  const double z = 0.2;
  // tribunal-commerce.ts:35 the square base
  block(out, x - 7.6, x + 7.6, z - 7.6, z + 7.6, eaves, 26.0, p.stone);
  // tribunal-commerce.ts:36-40
  struct Side { F f; double plane, t; };
  for (const Side& s4 : {Side{F::mz, z - 7.6, x}, Side{F::pz, z + 7.6, x}, Side{F::mx, x - 7.6, z}, Side{F::px, x + 7.6, z}}) {
    palaces::archOn(out, s4.f, s4.plane, s4.t, 20.4, 2.2, 3.8, p.glass, 0.06);
    palaces::pedimentOn(out, s4.f, s4.plane, s4.t - 3.4, s4.t + 3.4, 26.0, 1.4, 0.4, p.trim);
    for (const double s : {-1.0, 1.0}) palaces::rectOn(out, s4.f, s4.plane, s4.t + s * 5.6 - 0.5, s4.t + s * 5.6 + 0.5, eaves + 0.6, 25.4, p.trim, 0.12);
  }
  // tribunal-commerce.ts:41
  block(out, x - 7.9, x + 7.9, z - 7.9, z + 7.9, 25.6, 26.2, p.trim);
  // tribunal-commerce.ts:42-43 the drum: eight faces, an arched window in each between paired columns
  const double R = 6.2;
  prism(out, x, z, 26.2, 32.4, R, 8, p.stone, FIXED);
  // tribunal-commerce.ts:44-53
  for (int k = 0; k < 8; k++) {
    const double a = (k / 8.0) * M_PI * 2 + M_PI / 8;
    const double cx = x + jsSin(a) * R * 0.93;
    const double cz = z + jsCos(a) * R * 0.93;
    block(out, cx - 0.75, cx + 0.75, cz - 0.75, cz + 0.75, 27.4, 31.0, p.glass);
    const double b = a + M_PI / 8;
    for (const double d : {-0.12, 0.12}) {
      ColumnOpts co;
      co.order = ColumnOrder::corinthian;
      co.tier = ColumnTier::mid;
      co.tag = FIXED;
      co.trim = p.trim;
      classicalColumn(out, x + jsSin(b + d) * (R + 0.35), z + jsCos(b + d) * (R + 0.35), 26.2, 31.8, 0.24, p.trim, co);
    }
  }
  // tribunal-commerce.ts:54
  prism(out, x, z, 31.8, 32.6, R + 0.7, 8, p.trim, FIXED);
  // tribunal-commerce.ts:55-56 the eight-sided dome and its gilded ribs, the lantern, the finial
  dome(out, x, z, 32.6, R + 0.2, 7.4, p.slate, 8, &p.gold);
  prism(out, x, z, 39.6, 42.6, 1.3, 8, p.stone, FIXED);
  // tribunal-commerce.ts:58-61
  for (int k = 0; k < 8; k++) {
    const double a = (k / 8.0) * M_PI * 2;
    block(out, x + jsSin(a) * 1.25 - 0.22, x + jsSin(a) * 1.25 + 0.22, z + jsCos(a) * 1.25 - 0.22, z + jsCos(a) * 1.25 + 0.22, 40.2, 42.0, p.glass);
  }
  // tribunal-commerce.ts:62-63
  dome(out, x, z, 42.6, 1.5, 1.4, p.lead, 8);
  prism(out, x, z, 43.9, 45.4, 0.14, 6, p.gold, FIXED, 0.02);
}

}  // namespace tribunal_ts

// tribunal-commerce.ts:17 tribunalCommerce
inline void tribunalCommerce(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, tribunal_ts::HX, tribunal_ts::HZ, [](MeshBuilder& q) { tribunal_ts::draw(q); });
}

}  // namespace geo
