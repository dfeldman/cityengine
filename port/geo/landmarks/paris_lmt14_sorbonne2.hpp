// lmT14: paris/museums/sainte-genevieve.ts (sainteGenevieve), paris/museums/sorbonne.ts (sorbonne). `// file.ts:N` tags. Names in geo::lmt14.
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
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_lmt6_museums2.hpp"

namespace geo {
namespace lmt14 {
namespace sgv_ts {
using palaces::archOn; using palaces::rectOn; using palaces::slabOn;
constexpr double HX = 42.65, HZ = 28.75;  // sainte-genevieve.ts:8
// sainte-genevieve.ts:92 The point on a face, `d` proud.
inline V3 at(Face f, double plane, double t, double y, double d) {
  switch (f) {
    case Face::mz: return {t, y, plane - d};
    case Face::pz: return {t, y, plane + d};
    case Face::mx: return {plane - d, y, t};
    default: return {plane + d, y, t};
  }
}
// sainte-genevieve.ts:103 A round medallion on a face.
inline void discOn(MeshBuilder& out, Face f, double plane, double t, double y, double r, const Rgb& c) {
  const V3 n = f == Face::mz ? V3{0, 0, -1} : f == Face::pz ? V3{0, 0, 1} : f == Face::mx ? V3{-1, 0, 0} : V3{1, 0, 0};
  for (int k = 0; k < 8; k++) {
    const double a0 = ((double)k / 8) * M_PI * 2;
    const double a1 = ((double)(k + 1) / 8) * M_PI * 2;
    out.quad({{at(f, plane, t, y, 0.06), at(f, plane, t + jsCos(a0) * r, y + jsSin(a0) * r, 0.06), at(f, plane, t + jsCos(a1) * r, y + jsSin(a1) * r, 0.06), at(f, plane, t, y, 0.06)}}, n, UVQ, c, 0);
  }
}
// sainte-genevieve.ts:34
inline void draw(MeshBuilder& out) {
  using palaces::Pal; using palaces::Storey; using palaces::ExtrudeOpts;
  static const Ring WINGS = palaces::pts({42.5, -7.4, 18.7, -7.5, 18.5, 10.2, 41.9, 10.3, 41.6, 28.8, 23.4, 28.6, -11.5, 28.0, -14.8, 24.2, -14.8, 17.6, 10.4, 17.8, 10.5, 6.4, -14.8, 6.2, -14.7, -7.3});  // sainte-genevieve.ts:12
  const Pal p = palaces::palette("#c2baa6", "#596065");
  const Rgb line = shade(p.stone, 0.78);
  const Rgb iron = hex("#3a3d3e");
  const double x0 = -42.65, x1 = 42.65, z0 = -28.75, z1 = -7.4, base = 7.8, E = 18;
  block(out, x0, x1, z0, z1, 0, E, p.stone);
  { ExtrudeOpts eo; eo.eaves = 14; eo.bay = 3.6; eo.win = 1.4; eo.rise = 2.4; eo.inset = 1.2; eo.storeys = {Storey{1, 2.2}, Storey{5.2, 2.2}, Storey{9.4, 2.2}}; palaces::extrude(out, {WINGS}, p, eo); }
  block(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, 0, 0.75, shade(p.stone, 0.76));  // sainte-genevieve.ts:48
  block(out, x0 - 0.25, x1 + 0.25, z0 - 0.25, z1 + 0.25, 0.75, 1.1, shade(p.stone, 0.9));
  struct FaceRow { Face f; double plane, t0, t1; int bays; };
  const FaceRow faces[4] = {{Face::mz, z0, x0, x1, 19}, {Face::pz, z1, x0, x1, 19}, {Face::mx, x0, z0, z1, 5}, {Face::px, x1, z0, z1, 5}};
  for (const FaceRow& fr : faces) {
    const Face f = fr.f; const double plane = fr.plane, t0 = fr.t0, t1 = fr.t1; const int bays = fr.bays;
    const double bay = (t1 - t0) / bays;
    for (double y = 1.1 + 0.62; y < base - 1.5; y += 0.62) rectOn(out, f, plane, t0, t1, y - 0.03, y + 0.03, line, 0.03);
    rectOn(out, f, plane, t0, t1, base - 1.5, base - 0.2, shade(p.stone, 0.96), 0.03);
    for (int i = 0; i <= bays; i++) {  // sainte-genevieve.ts:56
      const double t = t0 + i * bay;
      discOn(out, f, plane, t, base - 0.85, 0.34, shade(p.stone, 0.8));
      if (i == bays) break;
      for (int k = 0; k < 6; k++) {
        const double u0 = (double)k / 6;
        const double u1 = (double)(k + 1) / 6;
        auto sag = [&](double u) -> double { return base - 0.95 - jsSin(u * M_PI) * 0.42; };
        const V3 a = at(f, plane, t + u0 * bay, sag(u0), 0.05);
        const V3 b = at(f, plane, t + u1 * bay, sag(u1), 0.05);
        beam(out, a, b, 0.05, shade(p.stone, 0.72));
      }
    }
    slabOn(out, f, plane, t0 - 0.2, t1 + 0.2, base - 0.2, base + 0.35, 0.3, p.trim);  // sainte-genevieve.ts:71
    slabOn(out, f, plane, t0 - 0.1, t1 + 0.1, base + 0.35, base + 0.6, 0.12, shade(p.trim, 0.95));
    for (int i = 0; i <= bays; i++) {
      const double t = t0 + i * bay;
      slabOn(out, f, plane, t - 0.42, t + 0.42, base + 0.6, E - 1.55, 0.22, p.trim);
    }
    for (int i = 0; i < bays; i++) {  // sainte-genevieve.ts:79
      const double t = t0 + (i + 0.5) * bay;
      const double w = bay - 1.15;
      const double sill = base + 4.0;
      const double crown = E - 2.0;
      archOn(out, f, plane, t, sill - 0.1, w + 0.45, crown - sill + 0.25, p.trim, 0.06);
      archOn(out, f, plane, t, sill, w, crown - sill, p.glass, 0.1);
      const double spring = crown - w / 2;
      for (double u : {-1.0 / 3, 0.0, 1.0 / 3}) rectOn(out, f, plane, t + u * w - 0.05, t + u * w + 0.05, sill, spring + std::sqrt(jsMax(0, 0.25 - u * u)) * w - 0.05, iron, 0.13);
      for (double y : {sill + (spring - sill) * 0.5, spring}) rectOn(out, f, plane, t - w / 2, t + w / 2, y - 0.04, y + 0.04, iron, 0.13);
      rectOn(out, f, plane, t - w / 2, t + w / 2, base + 0.85, sill - 0.3, shade(p.stone, 0.93), 0.04);
      for (int k = 0; k < 6; k++) {
        const double y = base + 1.15 + k * 0.33;
        rectOn(out, f, plane, t - w / 2 + 0.2, t + w / 2 - 0.2, y, y + 0.09, shade(p.stone, 0.68), 0.05);
      }
    }
    for (int i = 0; i < bays; i++) {  // sainte-genevieve.ts:100
      const double t = t0 + (i + 0.5) * bay;
      if (f == Face::mz && i == 9) continue;
      archOn(out, f, plane, t, 1.9, 1.0, 3.3, shade(p.glass, 1.15), 0.06);
      rectOn(out, f, plane, t - 0.75, t + 0.75, 1.75, 1.88, p.trim, 0.09);
    }
    slabOn(out, f, plane, t0 - 0.2, t1 + 0.2, E - 1.55, E - 0.9, 0.35, p.trim);
    slabOn(out, f, plane, t0 - 0.6, t1 + 0.6, E - 0.9, E - 0.35, 0.8, shade(p.trim, 1.03));
    slabOn(out, f, plane, t0 - 0.3, t1 + 0.3, E - 0.35, E + 0.5, 0.15, p.stone);
  }
  const Face f = Face::mz;  // sainte-genevieve.ts:112
  rectOn(out, f, z0, -2.3, 2.3, 1.1, 5.2, shade(p.stone, 0.86), 0.04);
  archOn(out, f, z0, 0, 1.1, 3.8, 5.6, shade(p.stone, 0.92), 0.05);
  archOn(out, f, z0, 0, 1.1, 3.0, 5.2, p.dark, 0.08);
  for (int i = 0; i < 3; i++) block(out, -2.6 + i * 0.2, 2.6 - i * 0.2, z0 - 1.2 + i * 0.35, z0, 0, 0.3 + i * 0.25, shade(p.stone, 0.84));
  roof(out, x0 + 0.3, x1 - 0.3, z0 + 0.3, z1 - 0.3, E + 0.5, 3.4, 10.2, 10.2, p.slate);
}
}  // namespace sgv_ts

// sainte-genevieve.ts:30
inline void sainteGenevieve(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, sgv_ts::HX, sgv_ts::HZ, [](MeshBuilder& q) { sgv_ts::draw(q); });
}

namespace sorb_ts {
using palaces::archOn; using palaces::rectOn; using palaces::slabOn; using palaces::pedimentOn; using palaces::statue;
constexpr double HX = 43.5, HZ = 125.6;  // sorbonne.ts:7
// sorbonne.ts:148 A range's steeper pavilion roof, standing clear of the mansard behind it.
inline void pavilion(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, const Rgb& slate, const Rgb& lead) {
  const double h = 4.4;
  const double top = 1.6;
  auto q = [&](const V3& a, const V3& b, const V3& c, const V3& d, const V3& n) { out.quad({{a, b, c, d}}, n, UVQ, slate, 0); };
  const double i = jsMin(top + 1.4, (z1 - z0) / 2 - 0.2);
  q({x0, y, z0}, {x1, y, z0}, {x1 - i, y + h, z0 + i}, {x0 + i, y + h, z0 + i}, {0, 0.6, -0.8});
  q({x1, y, z1}, {x0, y, z1}, {x0 + i, y + h, z1 - i}, {x1 - i, y + h, z1 - i}, {0, 0.6, 0.8});
  q({x0, y, z1}, {x0, y, z0}, {x0 + i, y + h, z0 + i}, {x0 + i, y + h, z1 - i}, {-0.8, 0.6, 0});
  q({x1, y, z0}, {x1, y, z1}, {x1 - i, y + h, z1 - i}, {x1 - i, y + h, z0 + i}, {0.8, 0.6, 0});
  q({x0 + i, y + h, z0 + i}, {x1 - i, y + h, z0 + i}, {x1 - i, y + h, z1 - i}, {x0 + i, y + h, z1 - i}, {0, 1, 0});
  block(out, x0 + i - 0.05, x1 - i + 0.05, z0 + i - 0.05, z0 + i + 0.05, y + h, y + h + 0.35, lead);
}
// sorbonne.ts:50
inline void draw(MeshBuilder& out) {
  using palaces::Pal; using palaces::Storey; using palaces::ExtrudeOpts;
  static const Ring OUTER = palaces::pts({43.5, 110.6, -39.9, 125.6, -43.4, 123.6, -43.0, -121.1, -26.0, -122.8, 22.8, -124.6, 40.1, -125.0, 42.2, 19.5, 32.5, 19.5, 31.7, -52.1, 4.0, -51.5, 4.4, 19.9,
    -4.7, 21.2, -10.8, 33.2, -5.2, 40.5, -4.8, 46.4, 41.3, 47.6});  // sorbonne.ts:12
  static const std::vector<Ring> COURTS = {
    palaces::pts({32.8, 101.2, 31.7, 74.9, 20.7, 75.6, 20.5, 103.7}),
    palaces::pts({31.5, 63.9, 31.4, 50.4, 20.7, 50.4, 20.7, 64.0}),
    palaces::pts({10.7, 96.7, 10.2, 76.1, -9.6, 76.2, -9.7, 96.4}),
    palaces::pts({-21.0, 110.7, -21.2, 75.9, -32.9, 75.9, -33.1, 110.9}),
    palaces::pts({29.5, -72.7, 29.1, -101.9, 20.9, -101.5, 22.6, -72.5}),
    palaces::pts({-21.7, 63.5, -21.4, 49.6, -32.7, 49.6, -32.8, 64.4}),
    palaces::pts({-22.0, -65.9, -22.2, -99.3, -31.5, -98.9, -31.3, -65.8}),
  };
  const Pal p = palaces::palette("#d2c3a2", "#51585d");
  const double eaves = 20;
  {
    ExtrudeOpts eo; eo.eaves = eaves; eo.bay = 4.1; eo.win = 1.8; eo.rise = 3.6; eo.inset = 1.8; eo.dormers = true;
    eo.storeys = {Storey{0, 1.2, false, 1.5}, Storey{3.6, 3.6, false, 1.1}, Storey{9.4, 3.9, false, 1}, Storey{15.6, 1.9, false, 0.8}};
    std::vector<Ring> rings{OUTER};
    for (const Ring& c : COURTS) rings.push_back(c);
    palaces::extrude(out, rings, p, eo);
  }
  lmt6::mciv_ts::rustic(out, OUTER, 0.2, 3.5, 0.6, p.deep, 8);  // sorbonne.ts:56
  lmt6::mciv_ts::bands(out, OUTER, {0}, 0.55, 0.14, shade(p.stone, 0.82), 8);
  lmt6::mciv_ts::bands(out, OUTER, {3.45}, 0.34, 0.2, p.trim, 8);
  lmt6::mciv_ts::bands(out, OUTER, {9.2}, 0.3, 0.16, p.trim, 8);
  lmt6::mciv_ts::bands(out, OUTER, {15.4}, 0.24, 0.12, p.trim, 8);
  const double f = -124.6;  // sorbonne.ts:63
  const double pe[2][2] = {{-43, -27}, {25, 40.5}};
  for (const auto& ab : pe) {
    const double a = ab[0], b = ab[1];
    block(out, a, b, f - 1.0, f + 1, 0, eaves + 1.2, p.stone);
    for (double y = 0.6; y < 3.6; y += 0.6) rectOn(out, Face::mz, f - 1, a, b, y - 0.05, y + 0.04, p.deep, 0.03);
    slabOn(out, Face::mz, f - 1, a - 0.15, b + 0.15, 3.45, 3.8, 0.2, p.trim);
    slabOn(out, Face::mz, f - 1, a - 0.15, b + 0.15, 9.2, 9.5, 0.16, p.trim);
    slabOn(out, Face::mz, f - 1, a - 0.4, b + 0.4, eaves + 0.3, eaves + 1.2, 0.45, p.trim);
    for (double x : {a + 0.5, b - 0.5}) {
      for (double y = 4.1; y < eaves; y += 1.1) rectOn(out, Face::mz, f - 1, x - 0.65, x + 0.65, y, y + 0.72, p.trim, 0.09);
    }
    const double m = (a + b) / 2;
    for (double dx : {-5.0, 0.0, 5.0}) {
      archOn(out, Face::mz, f - 1, m + dx, 1.3, 1.5, 1.8, p.glass, 0.08);
      rectOn(out, Face::mz, f - 1, m + dx - 1.1, m + dx + 1.1, 4.5, 8.7, p.trim, 0.05);
      rectOn(out, Face::mz, f - 1, m + dx - 0.9, m + dx + 0.9, 4.7, 8.5, p.glass, 0.08);
      rectOn(out, Face::mz, f - 1, m + dx - 1.1, m + dx + 1.1, 10.4, 14.3, p.trim, 0.05);
      rectOn(out, Face::mz, f - 1, m + dx - 0.9, m + dx + 0.9, 10.6, 14.1, p.glass, 0.08);
      pedimentOn(out, Face::mz, f - 1, m + dx - 1.4, m + dx + 1.4, 14.5, 0.75, 0.32, p.trim);
      rectOn(out, Face::mz, f - 1, m + dx - 0.8, m + dx + 0.8, 16.5, 18.5, p.glass, 0.08);
    }
    pavilion(out, a, b, f - 1, f + 11, eaves + 1.2, p.slate, p.lead);
  }
  const double a = -13;  // sorbonne.ts:90
  const double b = 13;
  const double pf = f - 2.2;
  block(out, a, b, pf, f + 2, 0, eaves + 3.2, p.stone);
  for (double y = 0.6; y < 3.8; y += 0.6) rectOn(out, Face::mz, pf, a, b, y - 0.05, y + 0.04, p.deep, 0.03);
  for (int i = 0; i < 4; i++) block(out, a - 2 + i * 0.3, b + 2 - i * 0.3, pf - 3 + i * 0.7, pf, 0, 0.28 * (i + 1), shade(p.stone, 0.88 + (i % 2) * 0.05));
  for (double x : {-9.0, -3.0, 3.0, 9.0}) {
    rectOn(out, Face::mz, pf, x - 2.2, x + 2.2, 1.2, 7.8, shade(p.stone, 0.88), 0.03);
    archOn(out, Face::mz, pf, x, 1.15, 3.2, 6.1, p.dark, 0.06);
  }
  slabOn(out, Face::mz, pf, a - 0.2, b + 0.2, 8.1, 9.3, 0.3, p.trim);
  const double cols[5] = {-12.2, -6, 0, 6, 12.2};
  for (double x : cols) {
    block(out, x - 0.55, x + 0.55, pf - 0.35, pf, 9.3, eaves - 1, p.trim);
    block(out, x - 0.8, x + 0.8, pf - 0.55, pf, eaves - 1.6, eaves - 1, shade(p.trim, 1.03));
    block(out, x - 0.75, x + 0.75, pf - 0.5, pf, 9.3, 9.8, shade(p.trim, 0.96));
  }
  for (double x : {-9.1, -3.0, 3.0, 9.1}) {
    rectOn(out, Face::mz, pf, x - 1.5, x + 1.5, 10.3, 14.6, p.trim, 0.05);
    archOn(out, Face::mz, pf, x, 10.5, 2.4, 4, p.glass, 0.08);
    rectOn(out, Face::mz, pf, x - 1.15, x + 1.15, 15.7, 17.9, p.glass, 0.08);
  }
  slabOn(out, Face::mz, pf, a - 0.5, b + 0.5, eaves - 1, eaves, 0.7, p.trim);
  block(out, a + 0.3, b - 0.3, pf + 0.1, f + 2, eaves, eaves + 3.2, shade(p.stone, 0.98));
  for (double x : cols) statue(out, x, pf - 0.05, eaves, 2.7, shade(p.trim, 1.02));
  { palaces::SideOpts so; so.sides = std::vector<Face>{Face::mz}; so.h = 0.95; palaces::balustrade(out, -26, -14, f, f + 1, eaves, p, so); palaces::balustrade(out, 14, 25, f, f + 1, eaves, p, so); }
  pavilion(out, a + 0.3, b - 0.3, f - 1, f + 12, eaves + 3.2, p.slate, p.lead);
  { palaces::DormOpts d; d.round = true; d.set = 0.4; palaces::dormers(out, Face::mz, f + 2, -26, -14, eaves + 0.2, 4.1, p, d); palaces::dormers(out, Face::mz, f + 2, 14, 25, eaves + 0.2, 4.1, p, d); }
  const double tx = -36.5;  // sorbonne.ts:125
  const double tz = 104;
  block(out, tx - 6.5, tx + 6.5, tz - 6.5, tz + 6.5, 0, 34, p.stone);
  for (double y : {23.0, 27.0, 30.8}) block(out, tx - 6.8, tx + 6.8, tz - 6.8, tz + 6.8, y, y + 0.35, p.trim);
  for (double s : {-3.0, 0.0, 3.0}) {
    for (double y : {24.0, 28.0}) {
      pane(out, Face::mx, tx - 6.5, tz + s, y, 1.4, 2.2, p.glass);
      pane(out, Face::px, tx + 6.5, tz + s, y, 1.4, 2.2, p.glass);
      pane(out, Face::mz, tz - 6.5, tx + s, y, 1.4, 2.2, p.glass);
      pane(out, Face::pz, tz + 6.5, tx + s, y, 1.4, 2.2, p.glass);
    }
  }
  block(out, tx - 7, tx + 7, tz - 7, tz + 7, 33.4, 34.2, p.trim);
  { palaces::SideOpts so; so.h = 0.9; palaces::balustrade(out, tx - 6.6, tx + 6.6, tz - 6.6, tz + 6.6, 34.2, p, so); }
  for (double dz : {-3.0, 3.0}) {
    block(out, tx - 2.2, tx + 2.2, tz + dz - 2.2, tz + dz + 2.2, 34.2, 36.2, p.stone);
    dome(out, tx, tz + dz, 36.2, 2.3, 2.3, shade(p.lead, 1.15), 12);
  }
}
}  // namespace sorb_ts

// sorbonne.ts:46
inline void sorbonne(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, sorb_ts::HX, sorb_ts::HZ, [](MeshBuilder& q) { sorb_ts::draw(q); });
}

inline bool sorb2Has(const std::string& k) { return k == "sainteGenevieve" || k == "sorbonne"; }
inline bool sorb2Build(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "sainteGenevieve") sainteGenevieve(out, fit);
  else if (k == "sorbonne") sorbonne(out, fit);
  else return false;
  return true;
}

}  // namespace lmt14
}  // namespace geo
