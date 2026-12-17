// landmarks/paris/palaces/luxembourg-museum.ts — luxembourgMuseum and luxembourgOrangerie (le Musee du Luxembourg's pavilion and gallery; l'Orangerie du Senat).
// Line-by-line; `// luxembourg-museum.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace luxembourg_museum_ts {

// luxembourg-museum.ts:20-23
inline const Rgb BRICK{0.6, 0.3, 0.24};
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline V3 N(Face f) {
  switch (f) {
    case Face::mz: return {0, 0, -1};
    case Face::pz: return {0, 0, 1};
    case Face::mx: return {-1, 0, 0};
    default: return {1, 0, 0};
  }
}

// luxembourg-museum.ts:26 A diagonal trellis over t0..t1 x y0..y1 on a face: two families of 45 deg laths, `pitch` apart, `w` wide.
inline void trellis(MeshBuilder& out, Face f, double plane, double t0, double t1, double y0, double y1, double pitch, double w, const Rgb& c, double tag) {
  using palaces::at;
  for (const double s : {1.0, -1.0}) {
    const double ks[4] = {y0 - s * t0, y0 - s * t1, y1 - s * t0, y1 - s * t1};
    const double kmin = jsMin(jsMin(ks[0], ks[1]), jsMin(ks[2], ks[3]));
    const double kmax = jsMax(jsMax(ks[0], ks[1]), jsMax(ks[2], ks[3]));
    for (double k = kmin; k <= kmax; k += pitch) {
      double ta = (y0 - k) / s, tb = (y1 - k) / s;
      if (ta > tb) std::swap(ta, tb);
      ta = jsMax(ta, t0);
      tb = jsMin(tb, t1);
      if (tb - ta < 0.05) continue;
      const double ya = s * ta + k, yb = s * tb + k;
      const double h = w / 2;
      out.quad({{at(f, plane, jsMax(t0, ta - h), ya, 0.05), at(f, plane, jsMax(t0, tb - h), yb, 0.05),
                 at(f, plane, jsMin(t1, tb + h), yb, 0.05), at(f, plane, jsMin(t1, ta + h), ya, 0.05)}}, N(f), UV, c, tag);
    }
  }
}

// luxembourg-museum.ts:47-48
constexpr double MX = 9.7;
constexpr double MZ = 21.5;

// luxembourg-museum.ts:54
inline void museum(MeshBuilder& out) {
  using palaces::rectOn;
  using palaces::slabOn;
  using palaces::pedimentOn;
  using palaces::segmentOn;
  const Face MZf = Face::mz;
  const palaces::Pal p = palaces::palette("#cfc4a8", "#55606a");
  const double brick = surfaceTag("brick");
  const double plain = surfaceTag("stucco");
  const double zf = -MZ;
  const double zb = -15.5;
  const double cornice = 13.4;
  // luxembourg-museum.ts:62-75 the gallery behind: trellised walls under a slate roof
  const double eaves = 9.6;
  box(out, 0, eaves / 2, (zb + MZ) / 2, MX - 0.3, eaves / 2, (MZ - zb) / 2, Rgb{0.5, 0.55, 0.52}, plain);
  palaces::hipRoof(out, -MX + 0.3, MX - 0.3, zb, MZ, eaves, 3.4, p.slate, 0.6);
  const Rgb frame{0.4, 0.45, 0.42};
  const Rgb lath{0.86, 0.88, 0.86};
  const double lt = surfaceTag("panel");
  struct FP { Face f; double plane; };
  for (const FP& fp : {FP{Face::mx, -MX + 0.3}, FP{Face::px, MX - 0.3}}) {
    const double bay = 3.3;
    for (double t = zb + 0.3; t + bay <= MZ; t += bay) {
      trellis(out, fp.f, fp.plane, t + 0.2, t + bay - 0.2, 0.6, 7.3, 0.6, 0.13, lath, lt);
      trellis(out, fp.f, fp.plane, t + 0.2, t + bay - 0.2, 7.7, eaves - 0.3, 0.5, 0.12, lath, lt);
    }
    rectOn(out, fp.f, fp.plane, zb, MZ, 7.35, 7.65, shade(frame, 0.9), 0.03);
  }
  trellis(out, Face::pz, MZ, -MX + 0.5, MX - 0.5, 0.6, eaves - 0.3, 0.6, 0.13, lath, lt);
  // luxembourg-museum.ts:77-79 the front pavilion
  box(out, 0, cornice / 2, (zf + zb) / 2, MX, cornice / 2, (zb - zf) / 2, p.stone);
  palaces::hipRoof(out, -MX, MX, zf + 2.5, zb + 0.5, cornice + 0.6, 3.2, p.slate, 0.3);
  box(out, 0, 5.75, zf - 0.04, 6.0, 5.75, 0.05, BRICK, brick);
  // luxembourg-museum.ts:82-88 paired pilasters on the piers, a plinth under them
  for (const double s : {-1.0, 1.0}) {
    for (const double t : {6.9, 8.9}) slabOn(out, MZf, zf, s * t - 0.55, s * t + 0.55, 0.8, 11.5, 0.25, p.trim);
    slabOn(out, MZf, zf, s * 6.1 - (s > 0 ? 0 : 3.6), s * 6.1 + (s > 0 ? 3.6 : 0), 0, 0.8, 0.35, p.deep);
    rectOn(out, MZf, zf, s * 7.9 - 0.35, s * 7.9 + 0.35, 1.5, 10.5, p.glass, 0.3);
  }
  // luxembourg-museum.ts:90-93 the entablature
  slabOn(out, MZf, zf, -MX - 0.2, MX + 0.2, 11.5, 12.0, 0.4, p.trim);
  rectOn(out, MZf, zf, -5.2, 5.2, 12.0, 12.9, shade(p.stone, 0.9), 0.42);
  slabOn(out, MZf, zf, -MX - 0.4, MX + 0.4, cornice - 0.45, cornice, 0.7, p.trim);
  // luxembourg-museum.ts:95-99 the pediment over the middle
  pedimentOn(out, MZf, zf, -MX + 0.4, MX - 0.4, cornice, 4.6, 0.6, p.trim);
  pedimentOn(out, MZf, zf, -6.5, 6.5, cornice + 0.3, 3.3, 0.75, shade(p.stone, 0.78));
  prism(out, 0, zf + 2.5, cornice + 4.4, cornice + 5.4, 0.7, 8, p.lead);
  prism(out, 0, zf + 2.5, cornice + 5.4, cornice + 7.0, 0.1, 6, p.dark);
  // luxembourg-museum.ts:101-106 the door
  slabOn(out, MZf, zf, -2.8, 2.8, 1.8, 9.2, 0.2, p.stone);
  for (const double s : {-1.0, 1.0}) slabOn(out, MZf, zf, s * 2.4 - 0.4, s * 2.4 + 0.4, 1.8, 8.5, 0.35, p.trim);
  segmentOn(out, MZf, zf, 0, 9.2, 6.6, 1.4, p.trim, 0.4);
  slabOn(out, MZf, zf, -1.0, 1.0, 9.0, 11.2, 0.55, shade(p.stone, 0.82));
  rectOn(out, MZf, zf, -1.6, 1.6, 1.8, 8.2, Rgb{0.3, 0.26, 0.2}, 0.25);
  // luxembourg-museum.ts:108 the steps up from the pavement
  for (int i = 0; i < 9; i++) box(out, 0, 0.1 * (i + 1), zf - (3.4 - i * 0.36) / 2, 3.2, 0.1 * (i + 1), (3.4 - i * 0.36) / 2, p.deep);
}

// luxembourg-museum.ts:166 A green Versailles planter with its ball finials, and a palm (or a clipped orange tree) in it.
inline void planter(MeshBuilder& out, double x, double z, bool orange, int seed) {
  const Rgb green{0.45, 0.52, 0.38};
  const double wood = surfaceTag("planks");
  const double leaf = surfaceTag("foliage");
  const double h = 1.1;
  box(out, x, h / 2, z, 0.6, h / 2, 0.6, green, wood);
  for (const auto& dd : {std::array<double, 2>{-1, -1}, std::array<double, 2>{1, -1}, std::array<double, 2>{1, 1}, std::array<double, 2>{-1, 1}}) prism(out, x + dd[0] * 0.6, z + dd[1] * 0.6, h, h + 0.15, 0.08, 6, green, wood);
  if (orange) {
    prism(out, x, z, h, h + 0.9, 0.07, 6, Rgb{0.36, 0.28, 0.2});
    for (int k = 0; k < 5; k++) {
      const double y0 = h + 0.9 + k * 0.28;
      const double r = 0.75 * jsSin(((k + 0.5) / 5) * M_PI) + 0.1;
      prism(out, x, z, y0, y0 + 0.28, r, 10, Rgb{0.24, 0.38, 0.18}, leaf, jsMax(0.1, 0.75 * jsSin(((k + 1.5) / 5) * M_PI)));
    }
    return;
  }
  // luxembourg-museum.ts:178-196 the palm
  const double tall = 1.8 + (seed % 3) * 0.5;
  prism(out, x, z, h, h + tall, 0.22, 8, Rgb{0.48, 0.4, 0.3}, surfaceTag("rock"), 0.17);
  const double cy = h + tall;
  const Rgb frond{0.34, 0.5, 0.22};
  const int n = 11;
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2 + seed;
    const double ca = jsCos(a), sa = jsSin(a);
    const double L = 1.9;
    const double pts[4][2] = {{0, 0}, {0.7, 0.45}, {1.4, 0.35}, {L, -0.25}};
    for (int j = 0; j < 3; j++) {
      const double r0 = pts[j][0], y0 = pts[j][1], r1 = pts[j + 1][0], y1 = pts[j + 1][1];
      const double w0 = 0.32 * (1 - j / 3.0), w1 = 0.32 * (1 - (j + 1) / 3.0) + 0.02;
      auto P = [&](double r, double y, double w) -> V3 { return {x + ca * r - sa * w, cy + y, z + sa * r + ca * w}; };
      const std::array<V3, 4> q = {{P(r0, y0, -w0), P(r1, y1, -w1), P(r1, y1, w1), P(r0, y0, w0)}};
      out.quad(q, {0, 1, 0}, UV, frond, leaf);
      out.quad({{q[3], q[2], q[1], q[0]}}, {0, -1, 0}, UV, shade(frond, 0.8), leaf);
    }
  }
}

// luxembourg-museum.ts:117-118
constexpr double OX = 36.7;
constexpr double OZ = 7.75;

// luxembourg-museum.ts:123
inline void orangerie(MeshBuilder& out) {
  using palaces::rectOn;
  using palaces::slabOn;
  using palaces::archOn;
  const Face MZf = Face::mz;
  const palaces::Pal p = palaces::palette("#d6c9a6", "#55606a");
  const double brick = surfaceTag("brick");
  const double top = 8.6;
  // luxembourg-museum.ts:127-133 the stone base, the brick body, the cornice, the low roof behind the balustrade
  box(out, 0, 0.6, 0, OX + 0.15, 0.6, OZ + 0.15, p.stone);
  box(out, 0, (top + 1.2) / 2, 0, OX, (top - 1.2) / 2, OZ, BRICK, brick);
  for (const double s : {-1.0, 1.0}) box(out, s * (OX - 0.9), top / 2, 0, 0.95, top / 2, OZ + 0.1, p.stone);
  box(out, 0, top - 0.35, 0, OX + 0.35, 0.35, OZ + 0.35, p.trim);
  box(out, 0, top - 1.1, 0, OX + 0.12, 0.2, OZ + 0.12, p.stone);
  palaces::hipRoof(out, -OX + 0.5, OX - 0.5, -OZ + 0.5, OZ - 0.5, top, 2.2, p.slate, 0);
  // luxembourg-museum.ts:135-141 the balustrade in sections along the garden front
  box(out, 0, top + 0.35, -OZ - 0.1, OX, 0.35, 0.25, p.trim);
  const int bays = 12;
  const double pitch = (2 * OX - 4) / bays;
  for (int i = 0; i < bays; i += 2) {
    const double x0 = -OX + 2 + i * pitch + pitch * 0.3;
    palaces::SideOpts so;
    so.sides = std::vector<palaces::F>{Face::mz};
    so.h = 0.9;
    palaces::balustrade(out, x0, x0 + pitch * 1.4, -OZ - 0.2, -OZ, top + 0.7, p, so);
  }
  // luxembourg-museum.ts:143-157 the windows toward the garden
  for (int i = 0; i < bays; i++) {
    const double t = -OX + 2 + (i + 0.5) * pitch;
    archOn(out, MZf, -OZ, t, 1.3, 4.3, 6.4, p.trim, 0.06);
    archOn(out, MZf, -OZ, t, 1.5, 3.5, 5.9, Rgb{0.55, 0.62, 0.66}, 0.1);
    for (const double dt : {-0.9, 0.0, 0.9}) rectOn(out, MZf, -OZ, t + dt - 0.05, t + dt + 0.05, 1.5, 5.6, Rgb{0.9, 0.9, 0.88}, 0.12);
    for (const double y : {2.6, 3.7, 4.8}) rectOn(out, MZf, -OZ, t - 1.75, t + 1.75, y - 0.05, y + 0.05, Rgb{0.9, 0.9, 0.88}, 0.12);
    slabOn(out, MZf, -OZ, t - 0.3, t + 0.3, 7.2, 7.8, 0.15, p.trim);
    if (i < bays - 1) {
      const double tm = t + pitch / 2;
      prism(out, tm, -OZ, 5.6, 5.62, 0.75, 14, p.trim);
      box(out, tm, 6.1, -OZ - 0.25, 0.32, 0.45, 0.25, shade(p.stone, 0.9));
      box(out, tm, 5.5, -OZ - 0.2, 0.25, 0.2, 0.2, p.trim);
    }
  }
  // luxembourg-museum.ts:159-160 the back and the ends
  for (int i = 0; i < bays; i += 2) rectOn(out, Face::pz, OZ, -OX + 3 + i * pitch, -OX + 4.4 + i * pitch, 2.5, 5.5, p.glass);
  // luxembourg-museum.ts:162-165 the planters along the garden front
  for (int i = 0; i <= bays; i++) {
    const double x = -OX + 2 + i * pitch;
    planter(out, x, -OZ - 3.2, i % 3 == 1, i);
  }
}

}  // namespace luxembourg_museum_ts

// luxembourg-museum.ts:49 luxembourgMuseum
inline void luxembourgMuseum(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, luxembourg_museum_ts::MX, luxembourg_museum_ts::MZ, [](MeshBuilder& q) { luxembourg_museum_ts::museum(q); });
}

// luxembourg-museum.ts:119 luxembourgOrangerie
inline void luxembourgOrangerie(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, luxembourg_museum_ts::OX, luxembourg_museum_ts::OZ, [](MeshBuilder& q) { luxembourg_museum_ts::orangerie(q); });
}

}  // namespace geo
