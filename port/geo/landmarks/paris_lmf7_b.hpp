// lmF7 (b): paris/monuments/val-de-grace.ts (valDeGrace, the church). Line-by-line; `// val-de-grace.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "paris_monuments_churches.hpp"

namespace geo {
namespace lmf4 {
namespace vdgc_ts {
using monuments::domeOf;
using monuments::drumArches;
using monuments::figure;
using monuments::graded;
using monuments::quarter;
using monuments::pal;
constexpr double FIXED_ = 0;
constexpr double HX = 29.7;  // :20
constexpr double HZ = 36.7;

// val-de-grace.ts:26
inline void valdg(MeshBuilder& out) {
  const palaces::Pal p = pal("#d9cfb9", "#4f5960");
  const double cx = -5.85;
  const double dz = 11.2;
  block(out, 8.1, 27.7, 4.0, 17.1, 0, 14.1, p.stone);
  palaces::mansard(out, 8.1, 27.7, 4.0, 17.1, 14.1, 3.6, 2.3, p.slate);
  block(out, -29.7, -19.3, 4.2, 17.0, 0, 13.5, p.stone);
  palaces::mansard(out, -29.7, -19.3, 4.2, 17.0, 13.5, 3.4, 2.2, p.slate);
  block(out, 7.9, 17.7, -16.2, 2.3, 0, 8.0, p.stone);
  roof(out, 7.9, 17.7, -16.2, 2.3, 8.0, 2.0, 4.9, 4.9, p.slate);
  block(out, -19.3, 8.0, -27.2, -2.4, 0, 14.1, p.stone);
  roof(out, -19.4, 8.1, -27.2, -2.4, 14.1, 3.8, 6.9, 0.01, p.slate);
  block(out, cx - 6.75, cx + 6.75, -25, -2.4, 14.1, 23.3, p.stone);
  palaces::mansard(out, cx - 6.75, cx + 6.75, -25, -2.4, 23.3, 3.2, 1.5, p.slate, 1.8);
  for (double z = -22; z < -3; z += 5.0) {
    for (const double s : {-1.0, 1.0}) {
      palaces::archOn(out, s < 0 ? Face::mx : Face::px, cx + s * 6.75, z, 16.0, 2.0, 5.5, p.glass);
      palaces::archOn(out, s < 0 ? Face::mx : Face::px, s < 0 ? -19.3 : 8.0, z, 2.5, 2.2, 7.0, p.glass);
    }
  }
  block(out, cx - 13.2, cx + 13.2, dz - 13.4, dz + 13.4, 0, 27.0, p.stone);
  block(out, cx - 13.5, cx + 13.5, dz - 13.7, dz + 13.7, 26.4, 27.2, p.trim);
  for (const Face f : {Face::mx, Face::px, Face::pz}) {
    const double plane = f == Face::mx ? cx - 13.2 : f == Face::px ? cx + 13.2 : dz + 13.4;
    const double t = f == Face::pz ? cx : dz;
    palaces::archOn(out, f, plane, t, 9.0, 4.2, 10.0, p.glass);
    palaces::pedimentOn(out, f, plane, t - 7, t + 7, 27.2, 3.4, 0.3, p.trim);
  }
  block(out, cx - 6.6, cx + 6.6, 24.6, 36.7, 0, 16.4, p.stone);
  prism(out, cx, 29.6, 16.4, 19.0, 4.6, 16, p.stone, FIXED_);
  {
    monuments::DomeOpts o; o.sides = 16; o.steps = 5; o.ribs = 8;
    domeOf(out, cx, 29.6, 19.0, 4.6, 3.6, p.lead, quarter, o);
  }
  for (const std::array<double, 2>& xz : {std::array<double, 2>{3.9, -0.1}, std::array<double, 2>{3.9, 20.8}, std::array<double, 2>{-15.0, 20.6}, std::array<double, 2>{-15.3, -0.1}}) {
    const double x = xz[0], z = xz[1];
    prism(out, x, z, 27.2, 32.6, 1.9, 8, p.stone, FIXED_);
    drumArches(out, x, z, 1.9, 28.2, 4, 0.8, 2.8, p.dark);
    prism(out, x, z, 32.6, 33.1, 2.1, 8, p.trim, FIXED_);
    monuments::DomeOpts o; o.sides = 8; o.steps = 5;
    domeOf(out, x, z, 33.1, 1.9, 2.6, p.lead, [](double t) { return std::pow(jsCos(std::asin(std::min(1.0, t))), 0.6); }, o);
    prism(out, x, z, 35.6, 36.6, 0.18, 6, p.gold, FIXED_, 0.06);
  }
  prism(out, cx, dz, 27.2, 29.0, 12.6, 32, p.stone, FIXED_);
  prism(out, cx, dz, 29.0, 39.3, 10.8, 32, p.stone, FIXED_);
  drumArches(out, cx, dz, 10.8, 30.6, 16, 1.9, 6.6, p.glass);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2;
    const double sx = jsSin(a);
    const double sz = jsCos(a);
    for (const double d : {-0.07, 0.07}) {
      const double b = a + d;
      box(out, cx + jsSin(b) * 11.2, 34.2, dz + jsCos(b) * 11.2, 0.35, 5.1, 0.35, p.trim, FIXED_);
    }
    beam(out, {cx + sx * 11.3, 33.5, dz + sz * 11.3}, {cx + sx * 12.9, 29.2, dz + sz * 12.9}, 0.5, p.stone);
    figure(out, cx + sx * 12.4, 29.0, dz + sz * 12.4, 2.3, p.trim);
  }
  prism(out, cx, dz, 39.3, 40.6, 11.7, 32, p.trim, FIXED_);
  prism(out, cx, dz, 40.6, 43.0, 10.9, 32, p.stone, FIXED_);
  for (int i = 0; i < 16; i++) {
    const double a = (((double)i + 0.5) / 16) * M_PI * 2;
    figure(out, cx + jsSin(a) * 11.3, 40.6, dz + jsCos(a) * 11.3, 2.0, p.trim);
  }
  {
    monuments::DomeOpts o; o.sides = 32; o.steps = 10; o.ribs = 16; o.rib = Rgb{0.62, 0.56, 0.4};
    domeOf(out, cx, dz, 43.0, 10.6, 9.8, p.lead, quarter, o);
  }
  for (int i = 0; i < 8; i++) {
    const double a = (((double)i + 0.5) / 8) * M_PI * 2;
    const double r = 9.3;
    const double x = cx + jsSin(a) * r;
    const double z = dz + jsCos(a) * r;
    prism(out, x, z, 45.2, 47.4, 0.75, 6, p.lead, FIXED_);
    prism(out, x, z, 47.4, 48.4, 0.85, 6, p.lead, FIXED_, 0.1);
  }
  prism(out, cx, dz, 52.6, 53.2, 3.4, 16, p.trim, FIXED_);
  prism(out, cx, dz, 53.2, 58.2, 2.7, 16, p.stone, FIXED_);
  drumArches(out, cx, dz, 2.7, 53.8, 8, 0.9, 3.4, p.dark, &p.trim);
  prism(out, cx, dz, 58.2, 58.8, 3.0, 16, p.trim, FIXED_);
  {
    monuments::DomeOpts o; o.sides = 12; o.steps = 4;
    domeOf(out, cx, dz, 58.8, 2.6, 1.6, p.lead, quarter, o);
  }
  prism(out, cx, dz, 60.3, 62.4, 0.55, 8, p.lead, FIXED_, 0.08);
  box(out, cx, 63.0, dz, 0.06, 0.7, 0.06, p.gold, FIXED_);
  box(out, cx, 63.3, dz, 0.35, 0.06, 0.06, p.gold, FIXED_);

  const double zf = -27.2;
  block(out, cx - 8.4, cx + 8.4, zf, -24.0, 0, 26.0, p.stone);
  for (int k = 0; k < 5; k++) block(out, cx - 10.5 + k * 0.4, cx + 10.5 - k * 0.4, -33.6 + k * 0.6, zf, 0, 0.2 * (k + 1), p.trim);
  for (const double x : {-2.3, -0.7, -9.9, -11.5}) {
    classicalColumn(out, x - 0.1 + 0.15, -29.7, 1.0, 13.0, 0.5, p.stone, monuments::colOpts(ColumnOrder::corinthian, ColumnTier::mid, M_PI));
  }
  block(out, cx - 6.6, cx + 6.6, -30.8, zf, 13.0, 14.2, p.trim);
  block(out, cx - 6.6, cx + 6.6, -30.4, zf, 13.0, 14.0, p.stone);
  palaces::pedimentOn(out, Face::mz, -30.8, cx - 6.6, cx + 6.6, 14.2, 3.0, 0.6, p.trim);
  roof(out, cx - 6.6, cx + 6.6, -30.8, zf, 14.0, 3.0, 6.6, 0.01, p.slate);
  palaces::archOn(out, Face::mz, zf, cx, 1.0, 3.6, 8.8, p.dark);
  for (const double x : {1.4, -0.6, -11.6, -13.6}) {
    classicalColumn(out, x + 0.05, -27.9, 17.4, 25.8, 0.42, p.stone, monuments::colOpts(ColumnOrder::corinthian, ColumnTier::mid, M_PI));
  }
  palaces::archOn(out, Face::mz, zf, cx, 18.0, 3.6, 6.6, p.glass);
  block(out, cx - 8.8, cx + 8.8, -28.8, zf, 25.8, 27.0, p.trim);
  palaces::pedimentOn(out, Face::mz, -28.8, cx - 8.8, cx + 8.8, 27.0, 3.4, 0.6, p.trim);
  palaces::rectOn(out, Face::mz, zf, cx - 7.5, cx + 7.5, 16.0, 17.2, p.trim, 0.25);
  for (const double s : {-1.0, 1.0}) {
    beam(out, {cx + s * 8.4, 24.0, -27.4}, {cx + s * 12.6, 15.0, -27.4}, 0.8, p.trim);
    palaces::rectOn(out, Face::mz, zf, cx + s * 9.0 - 3.3, cx + s * 9.0 + 3.3, 0.5, 13.5, p.stone, 0.05);
    palaces::archOn(out, Face::mz, zf, cx + s * 10.3, 2.0, 2.0, 6.0, p.glass);
    prism(out, cx + s * 12.6, -27.4, 14.1, 15.6, 0.4, 8, p.trim, FIXED_, 0.25);
  }
}

// :22
inline void valDeGrace(MeshBuilder& out, const Fit& fit) {
  graded(out, fit, HX, HZ, [](MeshBuilder& q) { valdg(q); });
}
}  // namespace vdgc_ts
}  // namespace lmf4
}  // namespace geo
