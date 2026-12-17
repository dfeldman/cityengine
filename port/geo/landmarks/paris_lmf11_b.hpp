// lmF11 (b): paris/monuments saint-alexandre-nevsky.ts, saint-jean-montmartre.ts. Line-by-line; `// file.ts:N`. Names in geo::lmf11, file-local in <file>_ts.
#pragma once
#include <array>
#include <cmath>
#include <tuple>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace lmf11 {

// ---- saint-alexandre-nevsky.ts
namespace nevsky_ts {
constexpr double HX = 13.65;  // :11
constexpr double HZ = 16.35;
inline const Rgb STONE = hex("#e8dcbd");  // :14
inline const Rgb TRIM = hex("#f2e9d0");
inline const Rgb DEEP = hex("#c4b591");
inline const Rgb TENT = hex("#e2d7bc");
inline const Rgb GOLD = hex("#e8b53f");
inline const Rgb COPPER = hex("#62756c");
inline const Rgb GLASS = hex("#23262c");
inline const Rgb DOOR = hex("#3c2a20");
inline const Rgb RED = hex("#6c3f33");
constexpr double CX = -0.4;  // :24
constexpr double CZ = 1.0;
constexpr double F = 1.6;
constexpr double CORNICE = 15.5;

// saint-alexandre-nevsky.ts:119
inline void tent(MeshBuilder& out, double x, double z, double y0, double r0, double y1, double r1, int rows) {
  prism(out, x, z, y0, y1, r0, 8, TENT, FIXED, r1, true);
  for (int i = 0; i < 8; i++) {
    const double a = (i / 8.0) * M_PI * 2;
    beam(out, {x + jsSin(a) * r0, y0, z + jsCos(a) * r0}, {x + jsSin(a) * r1, y1, z + jsCos(a) * r1}, 0.06 + r0 * 0.012, TRIM);
  }
  const double rise = y1 - y0;
  const double apothem = jsCos(M_PI / 8);
  for (int k = 0; k < rows; k++) {
    const double t = rows == 1 ? 0.42 : 0.2 + ((double)k / rows) * 0.72;
    const double y = y0 + rise * t;
    const double r = (r0 + (r1 - r0) * t) * apothem;
    const int n = k == rows - 1 && rows > 1 ? 4 : 8;
    const double w = 0.32 + r0 * 0.055;
    for (int i = 0; i < n; i++) {
      const double a = ((i + 0.5) / 8) * M_PI * 2 * (8.0 / n);
      const double nx = jsSin(a);
      const double nz = jsCos(a);
      const double cx = x + nx * r;
      const double cz = z + nz * r;
      boxAlong(out, cx + nx * 0.1, y + w * 0.75, cz + nz * 0.1, w * 0.75, w * 0.8, w * 0.42, jsAtan2(nz, -nx) * -1 + M_PI / 2 + M_PI / 2, TRIM);
      monuments::archAlong(out, cx + nx * (0.1 + w * 0.46), cz + nz * (0.1 + w * 0.46), nz, -nx, nx, nz, y + 0.08, w * 0.85, w * 1.2, GLASS);
    }
  }
}

// saint-alexandre-nevsky.ts:149
inline void small(MeshBuilder& out, double x, double z, double r, const std::array<double, 2>& face) {
  prism(out, x, z, 0, F + 0.3, r + 0.14, 14, DEEP, FIXED, r + 0.14, false);
  prism(out, x, z, F + 0.3, CORNICE, r, 14, STONE, FIXED, r, false);
  prism(out, x, z, CORNICE - 0.25, CORNICE + 0.35, r + 0.28, 14, TRIM, FIXED, r + 0.28, false);
  const double r2 = r - 0.18;
  prism(out, x, z, CORNICE + 0.3, 18.4, r2, 14, STONE, FIXED, r2, false);
  prism(out, x, z, 18.3, 18.65, r2 + 0.22, 14, TRIM, FIXED, r2 + 0.22, false);
  const double L = jsHypot({face[0], face[1]});
  const double nx = face[0] / L;
  const double nz = face[1] / L;
  ClockOpts co;
  co.dial = TRIM; co.rim = GOLD; co.marks = DEEP; co.hands = GLASS; co.out = 0.06;
  clockFace(out, x + nx * r2, 17.0, z + nz * r2, nx, nz, 0.72, co);
  clockFace(out, x + nz * r2, 17.0, z - nx * r2, nz, -nx, 0.72, co);
  clockFace(out, x - nz * r2, 17.0, z + nx * r2, -nz, nx, 0.72, co);
  prism(out, x, z, 18.6, 23.0, r2 - 0.1, 14, STONE, FIXED, r2 - 0.1, false);
  const Rgb gl = shade(GLASS, 1.1);
  monuments::drumArches(out, x, z, r2 - 0.1, 19.2, 4, 1.65, 3.2, gl, &TRIM);
  prism(out, x, z, 22.9, 23.3, r2 + 0.2, 14, TRIM, FIXED, r2 + 0.2, false);
  tent(out, x, z, 23.2, r2 + 0.05, 29.5, 0.42, 1);
  prism(out, x, z, 29.4, 29.8, 0.34, 8, TRIM, FIXED, 0.3, false);
  monuments::DomeOpts o;
  o.sides = 12; o.steps = 10;
  monuments::domeOf(out, x, z, 29.75, 0.72, 1.7, GOLD, monuments::onion, o);
  monuments::orthodoxCross(out, x, z, 31.35, 1.45, GOLD);
}

// saint-alexandre-nevsky.ts:182
inline void gable(MeshBuilder& out, double x, double z, double heading, double r, bool gold) {
  const double nx = -jsSin(heading);
  const double nz = -jsCos(heading);
  const double tx = -nz;
  const double tz = nx;
  const double y = CORNICE;
  const int seg = 14;
  auto P = [&](double a, double rr, double d) -> V3 { return {x + tx * jsCos(a) * rr + nx * d, y + jsSin(a) * rr, z + tz * jsCos(a) * rr + nz * d}; };
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI;
    const double a1 = ((double)(i + 1) / seg) * M_PI;
    const double am = (a0 + a1) / 2;
    const V3 up = {tx * jsCos(am), jsSin(am), tz * jsCos(am)};
    out.quad({{P(a0, r, 0), P(a0, r, -4), P(a1, r, -4), P(a1, r, 0)}}, up, UVQ, COPPER, FIXED);
    out.quad({{P(a0, r - 0.55, 0.12), P(a0, r + 0.1, 0.12), P(a1, r + 0.1, 0.12), P(a1, r - 0.55, 0.12)}}, {nx, 0, nz}, UVQ, TRIM, FIXED);
    out.quad({{P(a0, 0, 0.06), P(a0, r - 0.5, 0.06), P(a1, r - 0.5, 0.06), P(a1, 0, 0.06)}}, {nx, 0, nz}, UVQ, gold ? GOLD : STONE, FIXED);
  }
  if (gold) {
    const double fx = x + nx * 0.1;
    const double fz = z + nz * 0.1;
    auto Q = [&](double u0, double u1, double y0, double y1, const Rgb& c) {
      const V3 a = {fx + tx * u0, y0, fz + tz * u0};
      const V3 b = {fx + tx * u1, y0, fz + tz * u1};
      const V3 d = {fx + tx * u1, y1, fz + tz * u1};
      const V3 e = {fx + tx * u0, y1, fz + tz * u0};
      out.quad({{a, b, d, e}}, {nx, 0, nz}, UVQ, c, FIXED);
    };
    Q(-0.8, 0.8, y + 0.2, y + 2.6, hex("#39506f"));
    Q(-0.55, 0.3, y + 0.2, y + 2.2, RED);
    Q(-0.28, 0.28, y + 2.6, y + 3.2, hex("#d4a988"));
    Q(-0.5, 0.5, y + 3.1, y + 3.55, hex("#fbe9a9"));
  }
}

// saint-alexandre-nevsky.ts:217
inline void porch(MeshBuilder& out) {
  const double x0 = -2.8;
  const double x1 = 1.7;
  const double xm = (x0 + x1) / 2;
  const double z0 = -13.0;
  for (int k = 0; k < 8; k++) block(out, xm - 3.0 + k * 0.05, xm + 3.0 - k * 0.05, -16.3 + k * 0.42, -10.0, 0, (F * (k + 1)) / 8, k % 2 ? DEEP : shade(DEEP, 1.08));
  for (const double x : {x0, x1 - 0.8}) {
    block(out, x, x + 0.8, z0, -9.8, F, 6.0, TRIM);
    block(out, x - 0.08, x + 0.88, z0 - 0.08, z0 + 0.72, 5.9, 6.3, STONE);
  }
  block(out, x0, x1, z0, -9.8, 6.2, 7.4, TRIM);
  palaces::rectOn(out, Face::mz, z0, x0 + 0.8, x1 - 0.8, F, 6.3, DOOR, -0.25);
  for (int i = 0; i < 3; i++) {
    const double x = x0 + 0.8 + ((x1 - x0 - 1.6) * (i + 0.5)) / 3;
    palaces::rectOn(out, Face::mz, z0, x - 0.35, x + 0.35, F + 2.6, 6.0, GLASS, -0.18);
  }
  palaces::archOn(out, Face::mz, z0, xm, 5.3, 3.0, 2.0, GLASS, 0.03);
  palaces::archOn(out, Face::mz, z0, xm, 5.2, 3.6, 2.5, DEEP, 0.015);
  const double r = (x1 - x0) / 2 + 0.05;
  for (int i = 0; i < 10; i++) {
    const double a0 = (i / 10.0) * M_PI;
    const double a1 = ((i + 1) / 10.0) * M_PI;
    auto X = [&](double a, double rr) { return xm + jsCos(a) * rr; };
    auto Y = [&](double a, double rr) { return 7.4 + jsSin(a) * rr * 0.55; };
    out.quad({{{X(a0, r), Y(a0, r), z0 - 0.02}, {X(a1, r), Y(a1, r), z0 - 0.02}, {xm, 7.4, z0 - 0.02}, {xm, 7.4, z0 - 0.02}}}, {0, 0, -1}, UVQ, TRIM, FIXED);
    out.quad({{{X(a0, r + 0.1), Y(a0, r + 0.1), z0 - 0.12}, {X(a0, r + 0.1), Y(a0, r + 0.1), -9.6}, {X(a1, r + 0.1), Y(a1, r + 0.1), -9.6}, {X(a1, r + 0.1), Y(a1, r + 0.1), z0 - 0.12}}},
             {jsCos((a0 + a1) / 2), jsSin((a0 + a1) / 2), 0}, UVQ, COPPER, FIXED);
  }
  box(out, xm, 8.75, z0 + 0.1, 0.1, 0.1, 0.1, GOLD, FIXED);
}

// saint-alexandre-nevsky.ts:34
inline void nevsky(MeshBuilder& out) {
  block(out, -5.9, 5.1, -4.7, 7.0, 0, CORNICE + 0.2, STONE);
  block(out, -5.1, 4.3, -6.0, 12.0, 0, CORNICE, STONE);
  block(out, -9.6, 9.0, -2.2, 7.4, 0, CORNICE, STONE);
  struct Apse { double x, z, r; int a; };  // a: 0 side, 1 back, 2 front
  for (const Apse& ap : std::vector<Apse>{{-9.3, 2.65, 4.4, 0}, {9.1, 2.45, 4.6, 0}, {0.45, 11.7, 4.6, 1}, {-0.4, -6.0, 4.7, 2}}) {
    const double x = ap.x, z = ap.z, r = ap.r;
    prism(out, x, z, 0, F + 0.3, r + 0.1, 18, DEEP, FIXED, r + 0.1, false);
    const double eaves = ap.a == 2 ? 10.2 : 11.6;
    prism(out, x, z, F + 0.3, eaves, r, 18, STONE, FIXED, r, false);
    prism(out, x, z, eaves - 0.1, eaves + 0.45, r + 0.3, 18, TRIM, FIXED, r + 0.3, true);
    {
      monuments::DomeOpts o;
      o.sides = 18; o.steps = 6;
      monuments::domeOf(out, x, z, eaves + 0.45, r + 0.1, ap.a == 2 ? 3.1 : 2.8, COPPER, monuments::quarter, o);
    }
    if (ap.a != 2) monuments::drumArches(out, x, z, r, 5.0, 8, 1.1, 4.4, GLASS);
    else {
      prism(out, x, z, eaves + 3.2, eaves + 4.1, 0.75, 10, COPPER, FIXED, 0.62, false);
      monuments::DomeOpts o;
      o.sides = 14; o.steps = 12;
      monuments::domeOf(out, x, z, eaves + 4.0, 1.15, 2.6, GOLD, monuments::onion, o);
      monuments::orthodoxCross(out, x, z, eaves + 6.5, 1.5, GOLD);
    }
  }
  block(out, -6.2, 5.4, -5.0, 7.3, CORNICE, CORNICE + 0.5, TRIM);
  block(out, -5.4, 4.6, -6.3, 11.9, CORNICE - 0.5, CORNICE, TRIM);
  block(out, -9.6, 9.0, -2.5, 7.7, CORNICE - 0.5, CORNICE, TRIM);

  gable(out, -0.4, -6.0, 0, 5.2, true);
  gable(out, 0.45, 11.9, M_PI, 5.0, false);
  gable(out, -9.6, 2.65, -M_PI / 2, 4.8, false);
  gable(out, 9.0, 2.45, M_PI / 2, 4.8, false);

  const double R = 5.7;
  prism(out, CX, CZ, CORNICE, 28.6, R, 16, STONE, FIXED, R, false);
  prism(out, CX, CZ, 19.0, 19.4, R + 0.25, 16, TRIM, FIXED, R + 0.25, false);
  prism(out, CX, CZ, 28.3, 28.8, R + 0.35, 16, TRIM, FIXED, R + 0.35, false);
  for (int i = 0; i < 8; i++) {
    const double a = ((i + 0.5) / 8) * M_PI * 2;
    const double nx = jsSin(a);
    const double nz = jsCos(a);
    const double px = CX + nx * (R + 0.02);
    const double pz = CZ + nz * (R + 0.02);
    monuments::archAlong(out, px + nx * 0.04, pz + nz * 0.04, nz, -nx, nx, nz, 20.1, 3.5, 7.3, DEEP);
    for (const double u : {-0.72, 0.72}) monuments::archAlong(out, px + nx * 0.08 + nz * u, pz + nz * 0.08 - nx * u, nz, -nx, nx, nz, 20.5, 1.15, 6.2, GLASS);
    const double qx = CX + nx * (R + 0.2);
    const double qz = CZ + nz * (R + 0.2);
    monuments::archAlong(out, qx, qz, nz, -nx, nx, nz, 28.8, 3.9, 2.0, TRIM);
    monuments::archAlong(out, qx + nx * 0.05, qz + nz * 0.05, nz, -nx, nx, nz, 28.95, 2.6, 1.3, COPPER);
    prism(out, qx + nx * 0.1, qz + nz * 0.1, 29.05, 29.75, 0.28, 8, GOLD, FIXED, 0.28, true);
  }
  tent(out, CX, CZ, 28.8, 5.45, 42.6, 0.95, 3);
  prism(out, CX, CZ, 42.5, 43.2, 0.72, 10, TRIM, FIXED, 0.6, false);
  prism(out, CX, CZ, 43.2, 43.45, 0.86, 10, GOLD, FIXED, 0.86, false);
  {
    monuments::DomeOpts o;
    o.sides = 16; o.steps = 12;
    monuments::domeOf(out, CX, CZ, 43.4, 1.25, 2.7, GOLD, monuments::onion, o);
  }
  monuments::orthodoxCross(out, CX, CZ, 45.9, 2.1, GOLD);

  small(out, -7.9, -4.65, 2.45, {-1, -1});
  small(out, 6.85, -4.9, 2.45, {1, -1});
  small(out, -6.8, 10.1, 2.45, {-1, 1});
  small(out, 7.5, 9.5, 2.45, {1, 1});

  porch(out);
}
}  // namespace nevsky_ts

// saint-alexandre-nevsky.ts:30
inline void saintAlexandreNevsky(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, nevsky_ts::HX, nevsky_ts::HZ, [](MeshBuilder& q) { nevsky_ts::nevsky(q); });
}

// ---- saint-jean-montmartre.ts
namespace jean_ts {
using monuments::pointedOn;
using monuments::roseOn;
constexpr double HX = 14.35;  // :10
constexpr double HZ = 27.1;
inline const Rgb BRICK = hex("#b5634a");  // :13
inline const Rgb CERAM = hex("#9cc4bd");
inline const Rgb CEMENT = hex("#8f9896");
inline const Rgb PALE = hex("#c8cfc8");
inline const Rgb BLUE = hex("#27406f");
inline const Rgb DARK = hex("#1c1d20");
inline const Rgb ZINC = hex("#3d4347");
inline const Rgb ROOF = hex("#5b5f60");
constexpr double AX = -3.4;  // :22
constexpr double FZ = -21.0;
constexpr double AISLE = 11.2;
inline const Ring OUTLINE = monuments::ring({7.3, -18.4, 7.7, -14.5, 9.6, -13.2, 9.9, -9.5, 8.8, -7.5, 9.0, -3.5, 9.4, 0.5, 12.5, 0.4, 13.7, 7.6, 14.3, 12.6, 12.1, 18.4, 13.4, 19.1,
  11.7, 23.8, 10.4, 23.2, 9.2, 26.2, 6.9, 27.1, 3.9, 26.0, 5.1, 22.3, -1.9, 22.9, -4.4, 21.3, -5.0, 20.8, -5.5, 14.9, -5.8, 14.5, -11.9, 14.7, -12.5, 14.9, -13.7, 13.2, -14.0, 12.7, -13.0, 11.1, -13.6, 10.4,
  -14.2, 3.8, -13.9, 3.2, -13.8, 3.4, -10.8, 3.0, -11.2, -0.6, -11.5, -1.2, -11.7, -5.2, -13.3, -6.5, -13.8, -9.9, -14.1, -10.5, -13.6, -10.6, -12.7, -11.9, -12.5, -12.3, -13.5, -19.1, -8.4, -19.8, -8.4, -20.7,
  -7.8, -21.6, -6.0, -21.7, -5.1, -21.0, -1.7, -20.8, -0.7, -22.3, 0.8, -22.6, 2.1, -21.8, 2.2, -20.9, 6.8, -21.5});
inline const Ring LOW = monuments::ring({14.0, -27.1, 12.8, -20.2, 11.1, -17.6, 8.6, -17.3, 7.3, -18.4, 6.8, -21.5, 6.2, -26.2});

// saint-jean-montmartre.ts:130
inline void turret(MeshBuilder& out, double x, double z) {
  const double r = 1.72;
  prism(out, x, z, 0, 22.0, r, 8, BRICK, FIXED, r, false);
  for (const double y : {7.4, 14.0, 21.8}) prism(out, x, z, y, y + 0.28, r + 0.1, 8, CERAM, FIXED, r + 0.1, false);
  for (const double y : {3.2, 9.6, 16.2}) {
    box(out, x, y + 1.0, z - r * 0.92, 0.17, 1.0, 0.04, DARK, FIXED);
  }
  prism(out, x, z, 22.0, 25.0, r - 0.05, 8, CERAM, FIXED, r - 0.05, false);
  monuments::drumArches(out, x, z, r - 0.05, 22.3, 8, 0.85, 2.3, DARK);
  prism(out, x, z, 25.0, 25.3, r + 0.42, 8, ZINC, FIXED, r + 0.42, false);
  prism(out, x, z, 25.3, 26.1, r + 0.42, 8, ZINC, FIXED, 0.5, true);
}

// saint-jean-montmartre.ts:187
inline void lozenges(MeshBuilder& out, double x0, double x1, double y0, double y1, double z, int n, const Rgb& c) {
  const double w = (x1 - x0) / n;
  const double ym = (y0 + y1) / 2;
  for (int i = 0; i < n; i++) {
    const double a = x0 + i * w;
    const double m = a + w / 2;
    const double b = a + w;
    beam(out, {a, ym, z}, {m, y1, z}, 0.05, c);
    beam(out, {m, y1, z}, {b, ym, z}, 0.05, c);
    beam(out, {b, ym, z}, {m, y0, z}, 0.05, c);
    beam(out, {m, y0, z}, {a, ym, z}, 0.05, c);
  }
}

// saint-jean-montmartre.ts:147
inline void crown(MeshBuilder& out) {
  const double z = FZ + 0.25;
  const double y0 = 21.8;
  auto rail = [&](std::array<double, 2> a, std::array<double, 2> b, double r) { beam(out, {AX + a[0], y0 + a[1], z}, {AX + b[0], y0 + b[1], z}, r, CEMENT); };
  block(out, AX - 3.6, AX + 3.6, z - 0.2, z + 0.2, y0 - 0.1, y0 + 0.25, CEMENT);
  const std::vector<std::array<double, 2>> prof = {{3.45, 0}, {3.5, 1.6}, {3.2, 3.2}, {2.3, 4.7}, {1.25, 5.65}, {0.55, 6.15}, {0, 6.45}};
  for (const double s : {-1.0, 1.0}) {
    for (size_t i = 0; i + 1 < prof.size(); i++) rail({s * prof[i][0], prof[i][1]}, {s * prof[i + 1][0], prof[i + 1][1]}, 0.2);
  }
  prism(out, AX, z, y0 + 6.35, y0 + 6.9, 0.28, 8, CEMENT, FIXED, 0.12, true);
  auto lancet = [&](double cx, double y, double w, double h) {
    rail({cx - w, y}, {cx - w, y + h * 0.55}, 0.09);
    rail({cx + w, y}, {cx + w, y + h * 0.55}, 0.09);
    rail({cx - w, y + h * 0.55}, {cx - w * 0.45, y + h * 0.86}, 0.09);
    rail({cx + w, y + h * 0.55}, {cx + w * 0.45, y + h * 0.86}, 0.09);
    rail({cx - w * 0.45, y + h * 0.86}, {cx, y + h}, 0.09);
    rail({cx + w * 0.45, y + h * 0.86}, {cx, y + h}, 0.09);
  };
  for (const double c : {-2.15, 0.0, 2.15}) lancet(c, 0.25, 0.95, 2.4);
  rail({-3.3, 2.65}, {3.3, 2.65}, 0.1);
  for (const double c : {-1.15, 1.15}) lancet(c, 2.65, 0.95, 2.1);
  rail({-2.3, 4.72}, {2.3, 4.72}, 0.08);
  lancet(0, 4.72, 0.6, 1.5);
}

// saint-jean-montmartre.ts:174
inline void aisle(MeshBuilder& out, double x, double z, double hw) {
  const double w = hw - 0.5;
  palaces::rectOn(out, Face::mz, z, x - 1.2, x + 1.2, 0, 3.4, CEMENT, 0.05);
  palaces::archOn(out, Face::mz, z, x, 0, 1.6, 2.9, DARK, 0.09);
  beam(out, {x - 1.25, 3.0, z - 0.25}, {x, 3.75, z - 0.25}, 0.09, PALE);
  beam(out, {x + 1.25, 3.0, z - 0.25}, {x, 3.75, z - 0.25}, 0.09, PALE);
  palaces::rectOn(out, Face::mz, z, x - 1.05, x + 1.05, 4.4, 6.2, PALE, 0.05);
  lozenges(out, x - 0.9, x + 0.9, 4.55, 6.05, z - 0.09, 2, BLUE);
  palaces::rectOn(out, Face::mz, z, x - w - 0.2, x + w + 0.2, 7.0, 9.8, PALE, 0.05);
  for (const double s : {-1.0, 1.0}) palaces::archOn(out, Face::mz, z, x + s * w / 2, 7.15, w * 0.88, 2.5, BLUE, 0.09);
  beam(out, {x - w - 0.2, 7.1, z - 0.11}, {x + w + 0.2, 7.1, z - 0.11}, 0.05, CEMENT);
  const double n = jsRound((hw * 2) / 1.2);
  const double u = (hw * 2) / n;
  const double y = AISLE + 0.02;
  beam(out, {x - hw, y, z + 0.15}, {x + hw, y, z + 0.15}, 0.1, CERAM);
  beam(out, {x - hw, y + 1.35, z + 0.15}, {x + hw, y + 1.35, z + 0.15}, 0.07, CERAM);
  for (int i = -1; i < n; i++) {
    const double c = x - hw + u * (i + 1);
    auto d = [&](double a) -> V3 { return {std::max(x - hw, std::min(x + hw, c + jsCos(a) * u)), y + jsSin(a) * 1.3, z + 0.15}; };
    for (int k = 0; k < 4; k++) beam(out, d((k / 4.0) * M_PI), d(((k + 1) / 4.0) * M_PI), 0.05, CERAM);
  }
}

// saint-jean-montmartre.ts:41
inline void draw(MeshBuilder& out) {
  monuments::walls(out, OUTLINE, 0, AISLE, BRICK, &ROOF);
  monuments::band(out, OUTLINE, AISLE - 0.3, 0.3, 0.12, CERAM);
  monuments::band(out, OUTLINE, 3.0, 0.14, 0.05, shade(BRICK, 0.82));
  monuments::archesOn(out, OUTLINE, 4.8, 1.5, 3.8, 4.8, shade(BLUE, 0.8), 4.0);

  block(out, -10.8, 4.0, -19.0, 15.0, AISLE, 19.5, BRICK);
  block(out, -11.0, 4.2, -19.2, 15.2, 19.5, 19.9, CERAM);
  block(out, -13.2, 12.5, 3.8, 13.2, AISLE, 17.2, BRICK);
  block(out, -13.4, 12.7, 3.6, 13.4, 17.2, 17.6, CERAM);
  block(out, -4.4, 8.6, 13.0, 22.0, AISLE, 16.0, BRICK);
  block(out, -4.6, 8.8, 12.8, 22.2, 16.0, 16.35, CERAM);
  for (const auto& e : std::vector<std::array<double, 5>>{{-10.8, 4.0, -19, 15, 19.9}, {-13.2, 12.5, 3.8, 13.2, 17.6}, {-4.4, 8.6, 13, 22, 16.35}}) block(out, e[0] + 0.2, e[1] - 0.2, e[2] + 0.2, e[3] - 0.2, e[4], e[4] + 0.1, ROOF);
  for (double z = -16; z < 3; z += 4.4) {
    pointedOn(out, Face::mx, -10.8, z, 12.6, 2.2, 5.6, BLUE);
    pointedOn(out, Face::px, 4.0, z, 12.6, 2.2, 5.6, BLUE);
  }
  pointedOn(out, Face::mx, -13.2, 8.5, 11.9, 3.8, 4.6, BLUE);
  pointedOn(out, Face::px, 12.5, 8.5, 11.9, 3.8, 4.6, BLUE);
  pointedOn(out, Face::pz, 22.0, 2.1, 11.4, 3.2, 4.2, BLUE);

  block(out, AX - 3.4, AX + 3.4, FZ, -16.0, 0, 21.8, BRICK);
  block(out, AX - 3.2, AX + 3.2, FZ + 0.2, -16.2, 21.8, 21.9, ROOF);
  for (const double s : {-1.0, 1.0}) turret(out, AX + s * 3.6, FZ - 0.1);
  pointedOn(out, Face::mz, FZ, AX, 7.6, 5.2, 9.8, BLUE);
  for (const double t : {-1.3, 0.0, 1.3}) palaces::rectOn(out, Face::mz, FZ, AX + t - 0.05, AX + t + 0.05, 7.6, 15.0, PALE, 0.11);
  for (const double y : {10.4, 13.0}) palaces::rectOn(out, Face::mz, FZ, AX - 2.6, AX + 2.6, y, y + 0.1, PALE, 0.11);
  beam(out, {AX - 2.6, 13.0, FZ - 0.13}, {AX, 17.2, FZ - 0.13}, 0.09, PALE);
  beam(out, {AX + 2.6, 13.0, FZ - 0.13}, {AX, 17.2, FZ - 0.13}, 0.09, PALE);
  for (const double s : {-1.0, 1.0}) {
    palaces::rectOn(out, Face::mz, FZ, AX + s * 2.95 - 0.26, AX + s * 2.95 + 0.26, 7.2, 17.0, CERAM, 0.04);
    for (double y = 8.0; y < 16.6; y += 1.7) roseOn(out, Face::mz, FZ, AX + s * 2.95, y, 0.16, PALE, CEMENT);
  }
  palaces::rectOn(out, Face::mz, FZ, AX - 2.9, AX + 2.9, 0, 7.0, CERAM, 0.03);
  block(out, AX - 2.65, AX - 1.9, FZ - 0.5, FZ, 0, 5.4, CEMENT);
  block(out, AX + 1.9, AX + 2.65, FZ - 0.5, FZ, 0, 5.4, CEMENT);
  palaces::archOn(out, Face::mz, FZ, AX, 0, 3.6, 4.4, CEMENT, 0.07);
  palaces::archOn(out, Face::mz, FZ, AX, 0, 3.0, 3.9, DARK, 0.12);
  auto ogee = [&](double w, double y, double h, double r, const Rgb& c, double z) {
    beam(out, {AX - w, y, z}, {AX - w * 0.75, y + h * 0.5, z}, r, c);
    beam(out, {AX - w * 0.75, y + h * 0.5, z}, {AX - w * 0.15, y + h * 0.82, z}, r, c);
    beam(out, {AX - w * 0.15, y + h * 0.82, z}, {AX, y + h, z}, r, c);
    beam(out, {AX + w, y, z}, {AX + w * 0.75, y + h * 0.5, z}, r, c);
    beam(out, {AX + w * 0.75, y + h * 0.5, z}, {AX + w * 0.15, y + h * 0.82, z}, r, c);
    beam(out, {AX + w * 0.15, y + h * 0.82, z}, {AX, y + h, z}, r, c);
  };
  ogee(2.9, 4.2, 3.2, 0.22, PALE, FZ - 0.5);
  ogee(2.3, 4.2, 2.5, 0.09, CEMENT, FZ - 0.28);
  lozenges(out, AX - 1.4, AX + 1.4, 4.8, 5.9, FZ - 0.14, 3, CEMENT);

  ogee(3.3, 16.7, 2.7, 0.14, PALE, FZ - 0.12);
  for (const double t : {-2.2, 0.0, 2.2}) pointedOn(out, Face::mz, FZ, AX + t, 19.2, 1.7, 2.4, DARK);

  crown(out);

  aisle(out, -10.95, -19.55, 2.55);
  aisle(out, 4.5, -21.2, 2.3);
  monuments::walls(out, LOW, 0, 5.6, BRICK, &ROOF);
  monuments::band(out, LOW, 5.4, 0.3, 0.1, CERAM);
  monuments::archesOn(out, LOW, 2.2, 1.4, 2.4, 3.0, shade(BLUE, 0.8), 3.0);
}
}  // namespace jean_ts

// saint-jean-montmartre.ts:37
inline void saintJeanMontmartre(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, jean_ts::HX, jean_ts::HZ, [](MeshBuilder& q) { jean_ts::draw(q); });
}

}  // namespace lmf11
}  // namespace geo
