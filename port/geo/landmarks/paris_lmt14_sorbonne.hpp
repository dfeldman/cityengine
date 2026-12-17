// lmT14: paris/museums/chapelle-sorbonne.ts (chapelleSorbonne). `// chapelle-sorbonne.ts:N` tags. Names in geo::lmt14.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "column.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace lmt14 {
namespace chsorb_ts {
using palaces::Pal; using palaces::archOn; using palaces::clockOn; using palaces::rectOn; using palaces::slabOn; using palaces::statue;
constexpr double HX = 13.9, HZ = 27.35;  // chapelle-sorbonne.ts:9
// chapelle-sorbonne.ts:36
inline void wallRows(MeshBuilder& out, const Pal& p, Face face, double x, double z0, double z1, int n) {
  const double bay = (z1 - z0) / n;
  const double off = face == Face::mx ? -0.35 : 0.35;
  for (int i = 0; i <= n; i++) {
    const double z = z0 + i * bay;
    block(out, jsMin(x, x + off), jsMax(x, x + off), z - 0.45, z + 0.45, 0.6, 17.6, p.trim);
  }
  for (int i = 0; i < n; i++) {
    const double z = z0 + (i + 0.5) * bay;
    rectOn(out, face, x, z - 1.5, z + 1.5, 1.8, 7.2, shade(p.stone, 0.9), 0.04);
    archOn(out, face, x, z, 9.4, 2.4, 6.4, p.glass, 0.09);
  }
}
// chapelle-sorbonne.ts:48
inline void draw(MeshBuilder& out) {
  const Pal p = palaces::palette("#dfd2b6", "#4a5157");
  const Rgb ribs = hex("#6b7277");
  const Rgb dark = shade(p.slate, 0.82);
  const double E = 18;
  block(out, -13, 11.6, -25.2, 21, 0, E, p.stone);  // chapelle-sorbonne.ts:54
  block(out, -14, 14, -8, 5, 0, E, p.stone);
  block(out, -13.6, 12.2, -25.2 - 0.4, 21.3, E - 0.9, E, p.trim);
  block(out, -14.5, 14.5, -8.4, 5.4, E - 0.9, E, p.trim);
  wallRows(out, p, Face::px, 11.6, -25, -8.2, 3);
  wallRows(out, p, Face::mx, -13, -25, -8.2, 3);
  wallRows(out, p, Face::px, 11.6, 5.2, 21, 2);
  wallRows(out, p, Face::mx, -13, 5.2, 21, 2);
  prism(out, -0.6, 21, 0, 14, 6.3, 16, p.stone, 0, 6.3, true);  // chapelle-sorbonne.ts:63
  for (int i = 0; i < 16; i++) {
    const double a = ((double)i / 16) * M_PI * 2;
    if (jsCos(a) < -0.1) continue;
    if (i % 2) box(out, -0.6 + jsSin(a) * 6.4, 7, 21 + jsCos(a) * 6.4, 0.4, 7, 0.4, p.trim, 0);
  }
  dome(out, -0.6, 21, 14, 6.3, 5.5, p.slate, 16);
  const double ridge = 24;  // chapelle-sorbonne.ts:71
  roof(out, -13, 11.6, -25, 21, E, ridge - E, 12.3, 0.01, p.slate);
  roof(out, -14.5, 14.5, -8, 5, E, ridge - E, 0.01, 6.5, p.slate);
  const double z = -27.3;  // chapelle-sorbonne.ts:76
  const double y0 = 1.0;
  const double top1 = 12.2;
  block(out, -13, 11.6, z, -25, 0, top1 + 1.8, p.stone);
  for (int i = 0; i < 3; i++) block(out, -8.5 + i * 0.25, 7.5 - i * 0.25, z - 2.1 + i * 0.6, z, 0, 0.32 * (i + 1), shade(p.stone, 0.9 + (i % 2) * 0.05));
  const double ctr = -0.7;
  for (double dx : {-11.2, -7.2, 7.2, 11.2}) block(out, ctr + dx - 0.5, ctr + dx + 0.5, z - 0.3, z, y0, top1, p.trim);
  for (double dx : {-4.1, -2.1, 2.1, 4.1}) {
    ColumnOpts co; co.order = ColumnOrder::corinthian; co.tier = ColumnTier::mid; co.tag = 0; co.trim = p.trim;
    classicalColumn(out, ctr + dx, z - 0.75, y0, top1, 0.48, p.stone, co);
  }
  for (double dx : {-9.2, 9.2}) {
    archedPane(out, z - 0.05, ctr + dx, 3.2, 2.0, 5.8, shade(p.stone, 0.72));
    statue(out, ctr + dx, z - 0.25, 3.3, 3.8, p.trim);
    rectOn(out, Face::mz, z, ctr + dx - 1, ctr + dx + 1, 10, 11.6, shade(p.stone, 0.92), 0.04);
  }
  for (double dx : {-5.6, 5.6}) rectOn(out, Face::mz, z, ctr + dx - 0.55, ctr + dx + 0.55, 3, 10.6, shade(p.stone, 0.86), 0.04);
  rectOn(out, Face::mz, z, ctr - 1.5, ctr + 1.5, y0, 6.6, p.dark, 0.05);  // chapelle-sorbonne.ts:93
  rectOn(out, Face::mz, z, ctr - 1.9, ctr + 1.9, 6.6, 7.1, p.trim, 0.06);
  archOn(out, Face::mz, z, ctr, 7.2, 3.7, 1.3, p.trim, 0.1);
  archOn(out, Face::mz, z, ctr, 8.8, 1.5, 2.4, shade(p.stone, 0.7), 0.05);
  block(out, ctr - 12.7, ctr + 12.7, z - 0.45, z, top1, top1 + 1.5, p.trim);  // chapelle-sorbonne.ts:99
  block(out, ctr - 5, ctr + 5, z - 1.15, z, top1, top1 + 1.5, p.trim);
  block(out, ctr - 13, ctr + 13, z - 0.75, z, top1 + 1.5, top1 + 1.9, shade(p.trim, 1.03));
  block(out, ctr - 5.3, ctr + 5.3, z - 1.4, z, top1 + 1.5, top1 + 1.9, shade(p.trim, 1.03));
  const double u0 = top1 + 1.9;  // chapelle-sorbonne.ts:104
  const double u1 = u0 + 7.4;
  const double w = 7.8;
  block(out, ctr - w, ctr + w, z + 0.5, -21, u0, u1 + 1.2, p.stone);
  for (double dx : {-7.2, -3.4, 3.4, 7.2}) block(out, ctr + dx - 0.42, ctr + dx + 0.42, z + 0.2, z + 0.5, u0, u1, p.trim);
  archedPane(out, z + 0.45, ctr, u0 + 0.8, 3.0, 5.4, p.glass);
  for (double dx : {-5.3, 5.3}) {
    archedPane(out, z + 0.45, ctr + dx, u0 + 1.2, 1.5, 4.2, shade(p.stone, 0.72));
    statue(out, ctr + dx, z + 0.3, u0 + 1.3, 2.6, p.trim);
  }
  for (double s : {-1.0, 1.0}) {  // chapelle-sorbonne.ts:113
    for (int k = 0; k < 6; k++) {
      const double a0 = ((double)k / 6) * (M_PI / 2);
      const double a1 = ((double)(k + 1) / 6) * (M_PI / 2);
      const double R = 4.4;
      auto X = [&](double a) -> double { return ctr + s * (w + R - jsSin(a) * R); };
      auto Y = [&](double a) -> double { return u0 + (1 - jsCos(a)) * R; };
      const double xa = X(a0);
      const double xb = X(a1);
      const double yb = Y(a1);
      block(out, jsMin(xa, xb), jsMax(xa, xb), z + 0.5, z + 1.5, u0, yb, p.trim);
    }
    prism(out, ctr + s * (w + 4), z + 1, u0 + 0.05, u0 + 1.0, 0.5, 8, shade(p.trim, 0.95), 0, 0.5, true);
    prism(out, ctr + s * (w + 4.4), z + 1, u0, u0 + 1.9, 0.34, 6, p.trim, 0, 0.08);
  }
  block(out, ctr - w - 0.35, ctr + w + 0.35, z + 0.1, z + 1.5, u1, u1 + 1.1, p.trim);  // chapelle-sorbonne.ts:131
  pediment(out, ctr - w - 0.5, ctr + w + 0.5, z + 0.05, u1 + 1.1, 2.9, 1.6, p.stone);
  clockOn(out, Face::mz, z + 0.02, ctr, u1 + 2.0, 0.65, p);
  roof(out, ctr - w, ctr + w, z + 1.5, -21, u1 + 1.1, 2.6, w - 0.01, 0.01, p.slate);
  MeshBuilder q;  // chapelle-sorbonne.ts:136
  {
    const double n = -14;
    for (int i = 0; i < 4; i++) block(q, -10.4 + i * 0.2, 8.8 - i * 0.2, n - 4.6 + i * 0.5, n - 2.4, 0, 0.28 * (i + 1), shade(p.stone, 0.9 + (i % 2) * 0.05));
    const double m = -0.8;
    for (int i = 0; i < 10; i++) {
      const double x = m + (i - 4.5) * 2.05;
      ColumnOpts co; co.order = ColumnOrder::corinthian; co.tier = ColumnTier::mid; co.tag = 0; co.trim = p.trim;
      classicalColumn(q, x, n - 3.0, 1.1, 13.4, 0.52, p.stone, co);
    }
    block(q, m - 10, m + 10, n - 3.7, n + 0.5, 13.4, 15, p.trim);
    block(q, m - 10.3, m + 10.3, n - 4, n + 0.5, 15, 15.4, shade(p.trim, 1.03));
    pediment(q, m - 10.4, m + 10.4, n - 4.02, 15.4, 3.9, 4.4, p.stone);
    roof(q, m - 10.2, m + 10.2, n - 3.8, n + 1.2, 15.4, 3.8, 10.1, 0.01, p.slate);
    block(q, m - 10, m + 10, n - 3.7, n + 0.5, 13.35, 13.4, shade(p.stone, 0.7));
    for (double s : {-1.0, 1.0}) {
      rectOn(q, Face::mz, n, m + s * 5.4 - 1.1, m + s * 5.4 + 1.1, 2, 10, shade(p.stone, 0.75), 0.03);
      rectOn(q, Face::mz, n, m + s * 1.5 - 0.9, m + s * 1.5 + 0.9, 1.1, 6.5, p.dark, 0.03);
    }
  }
  rotated(out, q, M_PI / 2);
  const double cx = -0.3;  // chapelle-sorbonne.ts:160
  const double cz = -1.5;
  const double R = 7.3;
  const double dy = 18;
  block(out, cx - 8.8, cx + 8.8, cz - 8.8, cz + 8.8, dy + 2, dy + 5, p.stone);
  block(out, cx - 9.1, cx + 9.1, cz - 9.1, cz + 9.1, dy + 4.6, dy + 5, p.trim);
  const double dt = 14.4;
  prism(out, cx, cz, dy + 5, dy + dt, R, 20, p.stone, 0, R);
  for (int i = 0; i < 12; i++) {
    const double a = ((double)i / 12) * M_PI * 2;
    const double nx = jsSin(a);
    const double nz = jsCos(a);
    auto ca = [&](double u, double y) -> V3 { return {cx + nx * (R + 0.04) + nz * u, y, cz + nz * (R + 0.04) - nx * u}; };
    const V3 n{nx, 0, nz};
    out.quad({{ca(-0.7, dy + 7), ca(0.7, dy + 7), ca(0.7, dy + 11.1), ca(-0.7, dy + 11.1)}}, n, UVQ, p.glass, 0);
    for (int k = 0; k < 4; k++) {
      const double b0 = ((double)k / 4) * M_PI;
      const double b1 = ((double)(k + 1) / 4) * M_PI;
      out.quad({{ca(0, dy + 11.1), ca(jsCos(b0) * 0.7, dy + 11.1 + jsSin(b0) * 0.7), ca(jsCos(b1) * 0.7, dy + 11.1 + jsSin(b1) * 0.7), ca(0, dy + 11.1)}}, n, UVQ, p.glass, 0);
    }
    const double b = a + M_PI / 12;
    box(out, cx + jsSin(b) * (R + 0.15), dy + 9.6, cz + jsCos(b) * (R + 0.15), 0.42, 4.6, 0.42, p.trim, 0);
  }
  prism(out, cx, cz, dy + 5, dy + 5.8, R + 0.25, 20, p.trim, 0, R + 0.25);  // chapelle-sorbonne.ts:182
  prism(out, cx, cz, dy + dt - 0.9, dy + dt, R + 0.45, 20, p.trim, 0, R + 0.45);
  prism(out, cx, cz, dy + dt, dy + dt + 0.5, R + 0.1, 20, shade(p.stone, 0.95), 0, R - 0.2);
  dome(out, cx, cz, dy + dt + 0.5, R - 0.2, 9.4, p.slate, 20, &ribs);
  const double l = dy + dt + 9.5;
  prism(out, cx, cz, l - 0.3, l + 3.2, 1.45, 8, p.stone, 0, 1.35);
  for (int i = 0; i < 8; i++) {
    const double a = ((i + 0.5) / 8) * M_PI * 2;
    box(out, cx + jsSin(a) * 1.42, l + 1.5, cz + jsCos(a) * 1.42, 0.3, 1.1, 0.3, dark, 0);
  }
  prism(out, cx, cz, l + 3.2, l + 4.3, 1.6, 8, p.slate, 0, 0.42);
  prism(out, cx, cz, l + 4.3, l + 5.6, 0.2, 6, p.gold, 0, 0.03);
  for (double sx : {-1.0, 1.0}) {  // chapelle-sorbonne.ts:195
    for (double sz : {-1.0, 1.0}) {
      const double tx = cx + sx * 7.8;
      const double tz = cz + sz * 7.8;
      block(out, tx - 1.1, tx + 1.1, tz - 1.1, tz + 1.1, dy + 5, dy + 8.5, p.stone);
      pane(out, Face::mz, tz - 1.1, tx, dy + 5.8, 0.9, 2, p.glass);
      pane(out, Face::pz, tz + 1.1, tx, dy + 5.8, 0.9, 2, p.glass);
      block(out, tx - 1.25, tx + 1.25, tz - 1.25, tz + 1.25, dy + 8.5, dy + 8.85, p.trim);
      roof(out, tx - 1.2, tx + 1.2, tz - 1.2, tz + 1.2, dy + 8.85, 2.1, 1.19, 1.19, p.slate);
    }
  }
  slabOn(out, Face::mz, -25.2, -13, 11.6, E - 0.9, E, 0.3, p.trim);
}
}  // namespace chsorb_ts

// chapelle-sorbonne.ts:34
inline void chapelleSorbonne(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, chsorb_ts::HX, chsorb_ts::HZ, [](MeshBuilder& q) { chsorb_ts::draw(q); });
}

inline bool chsorbHas(const std::string& k) { return k == "chapelleSorbonne"; }
inline bool chsorbBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "chapelleSorbonne") chapelleSorbonne(out, fit);
  else return false;
  return true;
}

}  // namespace lmt14
}  // namespace geo
