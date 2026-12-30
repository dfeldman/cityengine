// lmF10: Paris fountains from landmarks/paris/monuments/ — fontaine-palmier.ts, fontaine-quatre-saisons.ts, fontaine-saint-sulpice.ts
// (with plaza-common.ts lyingLion), fontaine-varsovie.ts, fontaine-stravinsky.ts. Line-by-line; `// file.ts:N` tags.
// Names live in geo::lmf6::d_ts (per-file sub-namespaces).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "column.hpp"
#include "topiary_cone.hpp"
#include "paris_lmt4_kit.hpp"
#include "paris_monuments_common.hpp"
#include "paris_monuments_plaza_common.hpp"
#include "paris_palaces_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmf6 {
namespace d_ts {
constexpr double PI = 3.141592653589793;
constexpr double G = plaza_common_ts::G;

// plaza-common.ts:116 A lion lying with its head up, 1 unit long and looking toward +z.
inline void lyingLion(MeshBuilder& q, const Rgb& c) {
  using plaza_common_ts::blob;
  beam(q, {0, 0.18, -0.46}, {0, 0.22, 0.12}, 0.15, c, 0.17);
  blob(q, 0, 0.2, -0.42, 0.17, 0.19, 0.2, c, 7, 4);
  blob(q, 0, 0.36, 0.14, 0.2, 0.24, 0.2, c, 8, 5);
  blob(q, 0, 0.47, 0.27, 0.11, 0.11, 0.11, c, 6, 4);
  beam(q, {0, 0.43, 0.34}, {0, 0.42, 0.42}, 0.05, c);
  for (const int s : {-1, 1}) beam(q, {s * 0.1, 0.05, 0.15}, {s * 0.1, 0.04, 0.5}, 0.05, c, 0.04);
  beam(q, {0.14, 0.04, -0.58}, {0.2, 0.03, -0.22}, 0.02, c);
}
}  // namespace d_ts

// ================================================================ fontaine-palmier.ts
namespace palmier_ts {
using namespace d_ts;
inline const Rgb STONE = hex("#c9c2b1");  // :11
inline const Rgb PALE = hex("#d8d2c4");
inline const Rgb DARK = hex("#a9a395");
inline const Rgb WATER = hex("#5d8596");
inline const Rgb SPRAY = hex("#dbe7ea");
inline const Rgb GILT = hex("#d2a632");
constexpr double R = 8;

// fontaine-palmier.ts:20 A sphinx lying on y = 0, facing +z.
inline void sphinx(MeshBuilder& q) {
  using plaza_common_ts::blob;
  beam(q, {0, 0.42, -1.0}, {0, 0.52, 0.2}, 0.5, STONE, 0.4);
  blob(q, 0, 0.45, -0.95, 0.55, 0.45, 0.45, STONE, 7, 4);
  for (const int s : {-1, 1}) {
    beam(q, {s * 0.28, 0.12, 0.1}, {s * 0.28, 0.1, 1.1}, 0.14, STONE, 0.1);
  }
  beam(q, {0, 0.55, 0.2}, {0, 1.2, 0.42}, 0.45, STONE, 0.3);
  blob(q, 0, 1.42, 0.42, 0.56, 0.42, 0.34, PALE, 7, 4);
  blob(q, 0, 1.68, 0.52, 0.27, 0.34, 0.26, PALE, 6, 4);
}

// :31
inline void urn(MeshBuilder& q, double x, double z, double y) {
  column_ts::lathe(q, x, z, {{0.2, y}, {0.13, y + 0.2}, {0.32, y + 0.55}, {0.36, y + 0.85}, {0.26, y + 1.15}, {0.34, y + 1.25}}, 8, PALE);
}

// :35
inline void draw(MeshBuilder& q) {
  using plaza_common_ts::blob;
  using plaza_common_ts::set;
  using mk_ts::basin;
  using mk_ts::circle;
  using mk_ts::spout;
  using monuments::ring;
  basin(q, circle(R, 32), circle(R - 0.45, 32), 0, G + 0.45, STONE, WATER);
  const Ring up = roundRing(ring({-4.95, -4.95, 4.95, -4.95, 4.95, 4.95, -4.95, 4.95}), 2.6, 5);
  basin(q, up, roundRing(ring({-4.5, -4.5, 4.5, -4.5, 4.5, 4.5, -4.5, 4.5}), 2.4, 5), 0, G + 2.1, STONE, WATER);
  for (const std::array<double, 2>& axz : std::vector<std::array<double, 2>>{{0, -1}, {0, 1}, {-1, 0}, {1, 0}}) {
    const double ax = axz[0], az = axz[1];
    const double ux = ax == 0 ? 1.0 : 0;
    const double uz = az == 0 ? 1.0 : 0;
    block(q, std::min(ax * 2.2, ax * 5.45) - ux, std::max(ax * 2.2, ax * 5.45) + ux, std::min(az * 2.2, az * 5.45) - uz, std::max(az * 2.2, az * 5.45) + uz, 0, G + 2.35, shade(STONE, 0.96));
    block(q, std::min(ax * 2.2, ax * 5.55) - ux - 0.1, std::max(ax * 2.2, ax * 5.55) + ux + 0.1, std::min(az * 2.2, az * 5.55) - uz - 0.1, std::max(az * 2.2, az * 5.55) + uz + 0.1, G + 2.35, G + 2.5, PALE);
  }
  const double top = G + 2.5;
  block(q, -2.25, 2.25, -2.25, 2.25, 0, top + 2.3, STONE);
  block(q, -2.55, 2.55, -2.55, 2.55, top + 2.3, top + 2.6, PALE);
  const double die = top + 2.6;
  block(q, -1.2, 1.2, -1.2, 1.2, die, die + 3.0, STONE);
  block(q, -1.55, 1.55, -1.55, 1.55, die + 3.0, die + 3.4, PALE);
  for (int k = 0; k < 4; k++) {
    const double a = (k * PI) / 2;
    const double sx = jsSin(a);
    const double cz = jsCos(a);
    set(q, sx * 3.3, top, cz * 3.3, a, 1.65, sphinx);
    spout(q, {sx * 4.3, top + 2.3, cz * 4.3}, {sx * 7.2, G + 0.4, cz * 7.2}, 0.5, 0.05, SPRAY);
    const double e = 1.24;
    const double ex = sx * e;
    const double ez = cz * e;
    const double tx = cz;
    const double tz = -sx;
    const double y = die + 1.6;
    beam(q, {ex, y - 0.5, ez}, {ex, y + 0.35, ez}, 0.17, PALE, 0.08);
    beam(q, {ex, y + 0.25, ez}, {ex + tx * 0.95, y + 0.6, ez + tz * 0.95}, 0.1, PALE, 0.04);
    beam(q, {ex, y + 0.25, ez}, {ex - tx * 0.95, y + 0.6, ez - tz * 0.95}, 0.1, PALE, 0.04);
  }
  for (const std::array<double, 2>& xz : std::vector<std::array<double, 2>>{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) urn(q, xz[0] * 2.05, xz[1] * 2.05, top + 2.6);
  const double y0 = die + 3.4;
  for (const std::array<double, 2>& xz : std::vector<std::array<double, 2>>{{0, -1}, {0, 1}, {-1, 0}, {1, 0}}) {
    const double x = xz[0], z = xz[1];
    blob(q, x * 0.92, y0 + 0.95, z * 0.92, 0.46, 1.0, 0.46, DARK, 7, 4);
    blob(q, x * 0.92, y0 + 2.12, z * 0.92, 0.17, 0.21, 0.17, DARK, 6, 3);
  }
  const double yc = y0 + 9.2;
  column_ts::lathe(q, 0, 0, {{0.68, y0}, {0.6, y0 + 0.4}, {0.5, yc}}, 16, STONE);
  for (int i = 0; i < 8; i++) {
    const double y = y0 + 1.0 + i * 1.08;
    const double r = 0.6 - (double(i) / 8) * 0.09;
    column_ts::lathe(q, 0, 0, {{r, y - 0.1}, {r + 0.075, y - 0.05}, {r + 0.075, y + 0.12}, {r, y + 0.17}}, 12, DARK);
  }
  column_ts::lathe(q, 0, 0, {{0.5, yc}, {0.72, yc + 0.5}, {0.62, yc + 0.72}}, 16, PALE);
  for (int i = 0; i < 12; i++) {
    const double a = (double(i) / 12) * PI * 2;
    const double sx = jsSin(a);
    const double cz = jsCos(a);
    beam(q, {sx * 0.45, yc + 0.3, cz * 0.45}, {sx * 0.86, yc + 0.72, cz * 0.86}, 0.06, PALE, 0.03);
    beam(q, {sx * 0.86, yc + 0.72, cz * 0.86}, {sx * 0.98, yc + 0.32, cz * 0.98}, 0.05, STONE, 0.025);
  }
  const double v = yc + 0.72;
  blob(q, 0, v + 0.16, 0, 0.26, 0.2, 0.26, GILT, 8, 4);
  column_ts::lathe(q, 0, 0, {{0.14, v + 0.3}, {0.3, v + 0.4}, {0.27, v + 1.1}, {0.27, v + 1.5}, {0.19, v + 1.85}, {0.07, v + 1.9}}, 8, GILT);
  blob(q, 0, v + 2.03, 0, 0.11, 0.14, 0.12, GILT, 6, 4);
  for (const int s : {-1, 1}) {
    beam(q, {s * 0.16, v + 1.8, 0}, {s * 0.62, v + 2.42, 0}, 0.05, GILT);
    prism(q, s * 0.68, 0, v + 2.42, v + 2.5, 0.24, 8, GILT, FIXED);
    q.quad({{V3{s * 0.1, v + 1.82, 0.16}, V3{s * 0.45, v + 1.7, 0.2}, V3{s * 0.5, v + 0.8, 0.26}, V3{s * 0.1, v + 0.5, 0.2}}}, V3{s * 0.25, 0, 1}, UVQ, GILT, FIXED);
    q.quad({{V3{s * 0.1, v + 1.82, 0.16}, V3{s * 0.45, v + 1.7, 0.2}, V3{s * 0.5, v + 0.8, 0.26}, V3{s * 0.1, v + 0.5, 0.2}}}, V3{-s * 0.25, 0, -1}, UVQ, GILT, FIXED);
  }
}
}  // namespace palmier_ts

inline void fontaineDuPalmier(MeshBuilder& out, const Fit& fit) {  // fontaine-palmier.ts:118
  palaces::fitted(out, fit, palmier_ts::R, palmier_ts::R, palmier_ts::draw);
}

// ================================================================ fontaine-quatre-saisons.ts
namespace quatre_ts {
using namespace d_ts;
inline const Rgb STONE = hex("#c2b89f");  // :12
inline const Rgb PALE = hex("#d4cbb4");
inline const Rgb BAND = hex("#9f9681");
inline const Rgb DOOR = hex("#2a3a3e");
inline const Rgb SLATE = hex("#27292d");
inline const Rgb BRONZE = hex("#3b3f39");
inline const Rgb FIGURE = hex("#d8d3c5");
constexpr double HX = 14.6;
constexpr double HZ = 4.6;
constexpr double RAD = 22;
constexpr double Z0 = 0.95;
inline double zAt(double t) { return Z0 - (RAD - std::sqrt(RAD * RAD - t * t)); }  // :23
inline V3 norm(double t) {  // :24
  const double z = zAt(t);
  const double cz = Z0 - RAD;
  return {-t / RAD, 0, (cz - z) / RAD};
}
inline V3 P(double t, double y, double d = 0) {  // :30
  const V3 n = norm(t);
  return {t + n[0] * d, y, zAt(t) + n[2] * d};
}

// :36 A band of wall along the curve from t0 to t1, `d` proud, in n pieces.
inline void strip(MeshBuilder& q, double t0, double t1, int n, double y0, double y1, double d, const Rgb& c) {
  for (int i = 0; i < n; i++) {
    const double a = t0 + ((t1 - t0) * i) / n;
    const double b = t0 + ((t1 - t0) * (i + 1)) / n;
    q.quad({{P(a, y0, d), P(b, y0, d), P(b, y1, d), P(a, y1, d)}}, norm((a + b) / 2), UVQ, c, FIXED);
  }
}

// :45 A cornice along the curve: its face and its top.
inline void ledge(MeshBuilder& q, double t0, double t1, int n, double y, double h, double d, const Rgb& c) {
  strip(q, t0, t1, n, y, y + h, d, c);
  for (int i = 0; i < n; i++) {
    const double a = t0 + ((t1 - t0) * i) / n;
    const double b = t0 + ((t1 - t0) * (i + 1)) / n;
    q.quad({{P(a, y + h, d), P(b, y + h, d), P(b, y + h, -0.1), P(a, y + h, -0.1)}}, V3{0, 1, 0}, UVQ, shade(c, 1.04), FIXED);
    q.quad({{P(a, y, d), P(b, y, d), P(b, y, -0.1), P(a, y, -0.1)}}, V3{0, -1, 0}, UVQ, shade(c, 0.7), FIXED);
  }
}

// :56 One wing's bays, from the centre out; `s` is which way along x.
inline void wing(MeshBuilder& q, double s) {
  using plaza_common_ts::blob;
  auto T = [&](double t) -> double { return s * t; };
  auto flat = [&](double t) -> std::array<double, 2> {
    const V3 n = norm(T(t));
    return {-n[2], n[0]};
  };
  const double tp = 9.1;
  const auto fxz = flat(tp);
  const double fx = fxz[0], fz = fxz[1];
  const V3 pp = P(T(tp), 0, 0.06);
  monuments::archAlong(q, pp[0], pp[2], fx, fz, norm(T(tp))[0], norm(T(tp))[2], G, 2.5, 4.3, DOOR);
  const V3 pe = P(T(tp), 0, 0.09);
  for (int i = 0; i < 5; i++) {
    const double a0 = (double(i) / 5) * PI;
    const double a1 = (double(i + 1) / 5) * PI;
    const double sy = G + 3.05;
    const double r = 1.42;
    beam(q, {pe[0] + fx * jsCos(a0) * r, sy + jsSin(a0) * r, pe[2] + fz * jsCos(a0) * r},
         {pe[0] + fx * jsCos(a1) * r, sy + jsSin(a1) * r, pe[2] + fz * jsCos(a1) * r}, 0.14, PALE);
  }
  strip(q, T(tp - 1.15), T(tp + 1.15), 2, 5.7, 8.3, 0.05, PALE);
  strip(q, T(tp - 0.92), T(tp + 0.92), 2, 5.92, 8.08, 0.1, STONE);
  const V3 a = P(T(tp), 7.05, 0.2);
  blob(q, a[0], a[1], a[2], 0.55, 0.78, 0.18, BAND, 6, 4);
  for (const double t : {5.0, 12.9}) {
    const double nx = norm(T(t))[0], nz = norm(T(t))[2];
    const auto dxz = flat(t);
    const double dx = dxz[0], dz = dxz[1];
    const V3 w = P(T(t), 0, 0.05);
    monuments::archAlong(q, w[0], w[2], dx, dz, nx, nz, 5.5, 1.75, 3.15, SLATE);
    const double rr = 0.92;
    const double sy = 5.5 + 3.15 - 0.875;
    const V3 e = P(T(t), 0, 0.09);
    for (int i = 0; i < 4; i++) {
      const double a0 = (double(i) / 4) * PI;
      const double a1 = (double(i + 1) / 4) * PI;
      beam(q, {e[0] + dx * jsCos(a0) * rr, sy + jsSin(a0) * rr, e[2] + dz * jsCos(a0) * rr},
           {e[0] + dx * jsCos(a1) * rr, sy + jsSin(a1) * rr, e[2] + dz * jsCos(a1) * rr}, 0.07, PALE);
    }
    const V3 f = P(T(t), 0, 0.3);
    block(q, f[0] - 0.45, f[0] + 0.45, f[2] - 0.32, f[2] + 0.32, 5.25, 5.62, PALE);
    monuments::figure(q, f[0], 5.62, f[2], 2.1, FIGURE);
    strip(q, T(t - 0.95), T(t + 0.95), 2, 3.95, 5.05, 0.05, PALE);
    strip(q, T(t - 0.82), T(t + 0.82), 2, 4.05, 4.95, 0.08, BAND);
  }
  for (const double t : {3.15, 7.2, 11.0, 14.5}) strip(q, T(t - 0.22), T(t + 0.22), 1, 3.85, 9.0, 0.08, PALE);
}

// :107
inline void draw(MeshBuilder& q) {
  using plaza_common_ts::blob;
  using plaza_common_ts::set;
  const int n = 6;
  for (const int si : {-1, 1}) {
    const double s = si;
    const double a = s * 3.0;
    const double b = s * 14.6;
    strip(q, a, b, n * 2, 0, 10.2, 0, STONE);
    strip(q, a, b, n * 2, 0, 3.6, 0.04, PALE);
    for (double y = 0.55; y < 3.5; y += 0.5) strip(q, a, b, n * 2, y, y + 0.08, 0.06, BAND);
    ledge(q, a, b, n, 3.6, 0.3, 0.16, PALE);
    ledge(q, a, b, n, 9.0, 0.32, 0.26, PALE);
    strip(q, a, b, n, 8.82, 9.0, 0.1, BAND);
    strip(q, a, b, n, 9.32, 10.2, -0.3, shade(STONE, 1.06));
    ledge(q, a, b, n, 10.2, 0.12, -0.2, PALE);
    wing(q, s);
    const V3 e = P(b, 0);
    const V3 m = norm(b);
    q.quad({{V3{e[0], 0, e[2]}, V3{e[0] + m[2] * s * 4, 0, e[2] - m[0] * s * 4}, V3{e[0] + m[2] * s * 4, 10.32, e[2] - m[0] * s * 4}, V3{e[0], 10.32, e[2]}}}, V3{s, 0, 0}, UVQ, STONE, FIXED);
  }
  block(q, -HX, HX, 3.5, HZ, 0, 10.2, shade(STONE, 0.8));

  const double w = 3.0;
  const double zf = -2.65;
  const double zb = 1.5;
  block(q, -w, w, zf, zb, 0, 3.75, PALE);
  for (double y = 0.55; y < 3.6; y += 0.5) block(q, -w - 0.02, w + 0.02, zf - 0.02, zb, y, y + 0.08, BAND);
  for (const double x : {-2.1, -0.7, 0.7, 2.1}) {
    blob(q, x, G + 0.82, zf - 0.09, 0.2, 0.25, 0.12, BRONZE, 6, 3);
    q.quad({{V3{x + 0.1, G, zf - 0.03}, V3{x - 0.1, G, zf - 0.03}, V3{x - 0.1, G + 0.7, zf - 0.03}, V3{x + 0.1, G + 0.7, zf - 0.03}}}, V3{0, 0, -1}, UVQ, shade(BAND, 0.8), FIXED);
  }
  block(q, -1.35, 1.35, zf - 0.07, zf, 1.9, 3.1, PALE);
  block(q, -3.3, 3.3, zf - 0.65, zb, 3.75, 4.2, PALE);
  block(q, -3.45, 3.45, zf - 0.75, zb, 4.2, 4.32, BAND);
  set(q, 0, 4.32, zf - 0.1, PI, 2.5, [](MeshBuilder& mm) { plaza_common_ts::seated(mm, FIGURE, FIGURE); });
  for (const int si : {-1, 1}) {
    const double s = si;
    const double y = 4.32;
    beam(q, {s * 0.6, y + 0.35, zf - 0.4}, {s * 2.7, y + 0.25, zf - 0.45}, 0.32, FIGURE, 0.26);
    blob(q, s * 0.75, y + 0.9, zf - 0.4, 0.34, 0.45, 0.3, FIGURE, 6, 3);
    blob(q, s * 0.75, y + 1.45, zf - 0.38, 0.17, 0.2, 0.17, FIGURE, 6, 3);
    blob(q, s * 2.6, y + 0.25, zf - 0.4, 0.3, 0.3, 0.32, BAND, 6, 3);
  }
  const double y0 = 4.32;
  const double yc = 8.45;
  block(q, -w, w, zf + 0.75, zb, y0, yc + 1.5, STONE);
  q.quad({{V3{1.0, y0 + 1.75, zf + 0.72}, V3{-1.0, y0 + 1.75, zf + 0.72}, V3{-1.0, yc - 0.15, zf + 0.72}, V3{1.0, yc - 0.15, zf + 0.72}}}, V3{0, 0, -1}, UVQ, SLATE, FIXED);
  block(q, -1.2, 1.2, zf + 0.66, zf + 0.75, yc + 0.0, yc + 0.18, PALE);
  for (const double x : {-2.5, -1.55, 1.55, 2.5}) {
    ColumnOpts co;
    co.order = ColumnOrder::ionic;
    co.tier = ColumnTier::near;
    co.flutes = true;
    co.trim = PALE;
    classicalColumn(q, x, zf + 0.42, y0, yc, 0.27, STONE, co);
  }
  block(q, -3.15, 3.15, zf, zb, yc, yc + 0.95, STONE);
  block(q, -3.3, 3.3, zf - 0.15, zb, yc + 0.95, yc + 1.2, PALE);
  block(q, -3.45, 3.45, zf - 0.26, zb, yc + 1.2, yc + 1.34, BAND);
  const double yp = yc + 1.34;
  q.quad({{V3{3.45, yp, zf - 0.26}, V3{-3.45, yp, zf - 0.26}, V3{0, yp + 1.25, zf - 0.26}, V3{0, yp + 1.25, zf - 0.26}}}, V3{0, 0, -1}, UVQ, PALE, FIXED);
  q.quad({{V3{-3.45, yp, zf - 0.26}, V3{-3.45, yp, zb}, V3{0, yp + 1.25, zb}, V3{0, yp + 1.25, zf - 0.26}}}, V3{-0.34, 0.94, 0}, UVQ, shade(STONE, 0.9), FIXED);
  q.quad({{V3{3.45, yp, zf - 0.26}, V3{3.45, yp, zb}, V3{0, yp + 1.25, zb}, V3{0, yp + 1.25, zf - 0.26}}}, V3{0.34, 0.94, 0}, UVQ, shade(STONE, 0.9), FIXED);
  blob(q, 0, yp + 0.5, zf - 0.3, 0.42, 0.42, 0.08, BAND, 8, 3);
}
}  // namespace quatre_ts

inline void fontaineQuatreSaisons(MeshBuilder& out, const Fit& fit) {  // fontaine-quatre-saisons.ts:179
  palaces::fitted(out, fit, quatre_ts::HX, quatre_ts::HZ, quatre_ts::draw);
}

// ================================================================ fontaine-saint-sulpice.ts
namespace sulpice_ts {
using namespace d_ts;
inline const Rgb STONE = hex("#d6cfbf");  // :11
inline const Rgb PALE = hex("#e2dccd");
inline const Rgb SHADOW = hex("#a39c8c");
inline const Rgb FIGURE = hex("#c9c2b1");
inline const Rgb WATER = hex("#6d93a0");
inline const Rgb FALL = hex("#b6cbd0");
constexpr double R = 11;
constexpr double SHRINE = 6;

// :22 (drawn on the -z face; the caller `set`s it round the centre)
inline void shrineFace(MeshBuilder& q, double y0) {
  using plaza_common_ts::blob;
  using plaza_common_ts::set;
  const double hw = 2.0;
  const double yt = y0 + SHRINE;
  monuments::archAlong(q, 0, -hw - 0.03, 1, 0, 0, -1, y0 + 1.1, 2.5, 4.7, SHADOW);
  set(q, 0, y0 + 1.1, -hw - 0.15, PI, 2.1, [](MeshBuilder& mm) { plaza_common_ts::seated(mm, FIGURE, shade(STONE, 0.92)); });
  block(q, -1.5, 1.5, -hw - 0.12, -hw, y0 + 0.08, y0 + 1.1, PALE);
  const double r = 1.3;
  const double sy = y0 + 1.1 + 4.7 - 1.25;
  for (int i = 0; i < 6; i++) {
    const double a0 = (double(i) / 6) * PI;
    const double a1 = (double(i + 1) / 6) * PI;
    beam(q, {jsCos(a0) * r, sy + jsSin(a0) * r, -hw - 0.08}, {jsCos(a1) * r, sy + jsSin(a1) * r, -hw - 0.08}, 0.09, PALE);
  }
  const double yp = yt + 0.46;
  q.quad({{V3{hw + 0.1, yp, -hw - 0.3}, V3{-hw - 0.1, yp, -hw - 0.3}, V3{0, yp + 0.8, -hw - 0.3}, V3{0, yp + 0.8, -hw - 0.3}}}, V3{0, 0, -1}, UVQ, PALE, FIXED);
  q.quad({{V3{-hw - 0.1, yp, -hw - 0.3}, V3{-hw - 0.1, yp, -hw + 0.6}, V3{0, yp + 0.8, -hw + 0.6}, V3{0, yp + 0.8, -hw - 0.3}}}, V3{-0.6, 0.8, 0}, UVQ, STONE, FIXED);
  q.quad({{V3{hw + 0.1, yp, -hw - 0.3}, V3{hw + 0.1, yp, -hw + 0.6}, V3{0, yp + 0.8, -hw + 0.6}, V3{0, yp + 0.8, -hw - 0.3}}}, V3{0.6, 0.8, 0}, UVQ, STONE, FIXED);
  blob(q, 0, yp + 0.34, -hw - 0.32, 0.26, 0.28, 0.08, SHADOW, 6, 3);
}

// :54
inline void draw(MeshBuilder& q) {
  using plaza_common_ts::blob;
  using plaza_common_ts::set;
  using mk_ts::basin;
  using mk_ts::falls;
  using mk_ts::octagon;
  basin(q, octagon(R), octagon(R - 0.5), 0, G + 0.4, STONE, WATER);
  basin(q, octagon(7.7), octagon(7.35), 0, G + 1.45, STONE, WATER);
  falls(q, octagon(7.7), G + 0.4, G + 1.4, FALL);
  basin(q, octagon(4.6), octagon(4.25), G + 1.3, G + 2.9, STONE, WATER);
  falls(q, octagon(4.6), G + 1.45, G + 2.85, FALL);
  block(q, -2.55, 2.55, -2.55, 2.55, G + 2.8, G + 3.95, STONE);
  block(q, -2.75, 2.75, -2.75, 2.75, G + 3.95, G + 4.15, PALE);
  for (int k = 0; k < 4; k++) {
    const double a = PI / 4 + (k * PI) / 2;
    const double sx = jsSin(a);
    const double cz = jsCos(a);
    set(q, sx * 5.6, G + 1.45, cz * 5.6, a, 2.3, [](MeshBuilder& mm) { lyingLion(mm, PALE); });
    blob(q, sx * 7.72, G + 0.85, cz * 7.72, 0.55 * std::abs(cz) + 0.08, 0.55, 0.55 * std::abs(sx) + 0.08, SHADOW, 6, 3);
    const double vx = sx * 1.4142135623730951 * 2.45;
    const double vz = cz * 1.4142135623730951 * 2.45;
    column_ts::lathe(q, vx, vz, {{0.28, G + 3.95}, {0.2, G + 4.25}, {0.46, G + 4.65}, {0.5, G + 5.0}, {0.34, G + 5.2}, {0.42, G + 5.32}}, 8, PALE);
  }
  const double y0 = G + 4.15;
  const double hw = 2.0;
  const double yt = y0 + SHRINE;
  block(q, -hw, hw, -hw, hw, y0, yt, STONE);
  for (const std::array<double, 2>& xz : std::vector<std::array<double, 2>>{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) {
    ColumnOpts co;
    co.order = ColumnOrder::corinthian;
    co.tier = ColumnTier::mid;
    classicalColumn(q, xz[0] * (hw - 0.05), xz[1] * (hw - 0.05), y0, yt, 0.2, PALE, co);
  }
  block(q, -hw - 0.3, hw + 0.3, -hw - 0.3, hw + 0.3, yt, yt + 0.28, PALE);
  block(q, -hw - 0.42, hw + 0.42, -hw - 0.42, hw + 0.42, yt + 0.28, yt + 0.46, STONE);
  for (int k = 0; k < 4; k++) set(q, 0, 0, 0, (k * PI) / 2, 1, [y0](MeshBuilder& mm) { shrineFace(mm, y0); });
  const double yd = yt + 0.46;
  LatheProfile profile;
  for (int k = 0; k <= 6; k++) {
    const double t = double(k) / 6;
    profile.push_back({0.1 + 2.25 * std::pow(jsCos(t * PI / 2), 0.8), yd + 1.9 * jsSin(t * PI / 2)});
  }
  column_ts::lathe(q, 0, 0, profile, 20, PALE);
  column_ts::lathe(q, 0, 0, {{0.34, yd + 1.85}, {0.16, yd + 2.05}, {0.26, yd + 2.35}, {0.09, yd + 2.65}}, 10, STONE);
  block(q, -0.05, 0.05, -0.05, 0.05, yd + 2.6, yd + 3.2, STONE);
  block(q, -0.2, 0.2, -0.05, 0.05, yd + 2.92, yd + 3.02, STONE);
}
}  // namespace sulpice_ts

inline void fontaineSaintSulpice(MeshBuilder& out, const Fit& fit) {  // fontaine-saint-sulpice.ts:101
  palaces::fitted(out, fit, sulpice_ts::R, sulpice_ts::R, sulpice_ts::draw);
}

// ================================================================ fontaine-varsovie.ts
namespace varsovie_ts {
using namespace d_ts;
inline const Rgb STONE = hex("#c9c1ae");  // :29
inline const Rgb WATER = hex("#5f8ba0");
inline const Rgb YEW = hex("#3d5a34");
inline const Ring BASIN = monuments::ring({12.4, 41.3, 11.7, -52.4, 5.6, -59.4, 0.7, -60.7, -5.5, -59.8, -10.5, -55.7, -12.8, -48.6, -12.1, 41.1, -29.6, 41.2, -29.5, 49.8, 29.6, 49.3, 29.6, 41.2});
constexpr double W = 0.14;
constexpr bool VARSOVIE_PYLONS = false;
struct DrumT { double x, z, r, step, y; };
constexpr DrumT DRUM = {17, 56.75, 1.8, 1.75, 2.35};

// :36 A pool: kerb walls round `plan`, the water `W` inside, its floor at `y`.
inline void pool(MeshBuilder& out, const Ring& plan, double y, double kerb = 0.7, double h = 0.42) {
  const Ring inner = monuments::ccw(plan);
  const Ring outer = offsetRing(inner, kerb);
  monuments::walls(out, outer, y, y + h, shade(STONE, 0.92));
  capPolygonWithHoles(out, {outer, Ring(inner.rbegin(), inner.rend())}, y + h, STONE, FIXED);
  capPolygonWithHoles(out, {inner}, y + W, WATER, FIXED);
  monuments::walls(out, inner, y + W, y + h, shade(STONE, 0.72));
}
inline Ring rect(double x0, double z0, double x1, double z1) { return monuments::ring({x0, z0, x1, z0, x1, z1, x0, z1}); }  // :44

inline void fontaineVarsovie_(MeshBuilder& out) {  // :56
  using monuments::ccw;
  pool(out, BASIN, 0);
  for (const int s : {-1, 1}) {
    block(out, s > 0 ? 13.1 : -15.1, s > 0 ? 15.1 : -13.1, -47, 40.5, 0, 0.75, STONE);
    for (double z = -45; z <= 38; z += 6.9) {
      prism(out, s * 14.1, z, 0.75, 0.95, 0.75, 10, shade(STONE, 0.9));
      tp::topiaryCone(out, s * 14.1, 0.95, z, 2.25, 0.72, YEW, TopiaryOpts{std::nullopt, z * s, 0.02, std::nullopt});
    }
  }
  std::vector<double> cres;
  for (int i = 0; i <= 16; i++) {
    const double a = PI + (double(i) / 16) * PI;
    cres.push_back(jsCos(a) * 21);
    cres.push_back(-44 + jsSin(a) * 24);
  }
  const Ring crescent = monuments::ring(cres);
  capPolygonWithHoles(out, {ccw(crescent)}, 0.06, shade(WATER, 0.95), FIXED);
  monuments::walls(out, offsetRing(ccw(crescent), 0.5), 0, 0.3, STONE, &STONE);
  for (const int s : {-1, 1}) {
    block(out, s * 19.5 - 1.3, s * 19.5 + 1.3, -45.5, -42.5, 0, 0.9, STONE);
    if (VARSOVIE_PYLONS) {
      block(out, s * 21.5 - 1.1, s * 21.5 + 1.1, -45, -43, 0.9, 5.2, STONE);
      block(out, s * 21.5 - 1.2, s * 21.5 + 1.2, -45.1, -42.9, 5.2, 5.5, shade(STONE, 1.05));
      block(out, s * 21.5 - 0.8, s * 21.5 + 0.8, -45.25, -42.75, 1.6, 4.6, shade(STONE, 0.86));
    }
    block(out, s > 0 ? 13.1 : -19.5, s > 0 ? 19.5 : -13.1, -44.5, -43.5, 0, 0.75, STONE);
  }
  for (const std::array<double, 2>& ry : std::vector<std::array<double, 2>>{{6.2, 0.35}, {4.6, 0.7}, {3.0, 1.05}}) {
    const double r = ry[0], y = ry[1];
    prism(out, 0, 42.5, 0, y, r, 24, shade(STONE, 0.95), FIXED, r, true);
    prism(out, 0, 42.5, y - 0.02, y + 0.01, r - 0.35, 24, WATER, FIXED, r - 0.35, true);
  }
  const double top = 1.6;
  for (const int s : {-1, 1}) block(out, s > 0 ? 3.4 : -30.3, s > 0 ? 30.3 : -3.4, 49.8, 51.2, 0, top, STONE);
  for (int i = 0; i < 8; i++) {
    const double z0 = 49.8 + i * 1.0;
    block(out, -3.4, 3.4, z0, z0 + 1.0, 0, 0.2 * (i + 1), shade(STONE, i % 2 ? 0.96 : 1.0));
    block(out, -2.9, 2.9, z0 + 0.05, z0 + 0.95, 0.2 * (i + 1), 0.2 * (i + 1) + 0.02, WATER);
  }
  for (const int s : {-1, 1}) block(out, s * 3.4 - 0.35, s * 3.4 + 0.35, 49.8, 58, 0, top + 0.3, STONE);
  for (const int s : {-1, 1}) {
    const double x0 = s > 0 ? 5 : -28.5, x1 = s > 0 ? 28.5 : -5;
    pool(out, rect(x0, 51.6, x1, 62), top - 0.42);
    prism(out, s * DRUM.x, DRUM.z, top - 0.45, DRUM.step, DRUM.r + 0.5, 24, shade(STONE, 0.95), FIXED, DRUM.r + 0.5, true);
    prism(out, s * DRUM.x, DRUM.z, DRUM.step - 0.02, DRUM.y, DRUM.r, 24, STONE, FIXED, DRUM.r, true);
    prism(out, s * DRUM.x, DRUM.z, DRUM.y - 0.02, DRUM.y + 0.01, DRUM.r - 0.15, 24, WATER, FIXED, DRUM.r - 0.15, true);
  }
  block(out, -30.3, 30.3, 62.6, 63.6, 0, top + 1.6, STONE);
  block(out, -30.6, 30.6, 62.5, 63.7, top + 1.6, top + 1.75, shade(STONE, 1.05));
}
}  // namespace varsovie_ts

inline void fontaineVarsovie(MeshBuilder& out, const Fit&) { varsovie_ts::fontaineVarsovie_(out); }

// ================================================================ fontaine-stravinsky.ts
namespace strav_ts {
using namespace d_ts;
using V3s = std::vector<V3>;
using UVs = std::vector<std::array<double, 2>>;
inline const Rgb BLACK = hex("#17171a");  // :24
inline const Rgb RED = hex("#d81c27");
inline const Rgb BLUE = hex("#1c6fcb");
inline const Rgb YEL = hex("#f7cb1d");
inline const Rgb GRN = hex("#27a24f");
inline const Rgb MAG = hex("#d93484");
inline const Rgb ORG = hex("#ef7c20");
inline const Rgb WHT = hex("#f3efe6");
inline const Rgb STEEL = hex("#9aa2a6");
inline const Rgb SPRAY = hex("#e4eff3");
inline const Rgb WATER = hex("#4a6e60");
inline const Ring BASIN = monuments::ring({9.0, 16.7, 9.1, -16.5, 8.6, -17.5, 7.4, -18.1, -7.6, -18.1, -8.4, -17.7, -9.1, -16.4, -9.1, 16.9, -8.4, 17.9, -7.3, 18.1, 7.7, 18.0, 8.8, 17.4});
constexpr double W = 1.05;

// :41 A ball drawn out to (rx, ry, rz), its courses cycling through `cs`: Saint Phalle's stripes.
inline void blob(MeshBuilder& out, double x, double y, double z, double rx, double ry, double rz, const std::vector<Rgb>& cs, int sides = 10, int rows = 7) {
  for (int k = 0; k < rows; k++) {
    const double p0 = -PI / 2 + (double(k) / rows) * PI;
    const double p1 = -PI / 2 + (double(k + 1) / rows) * PI;
    const Rgb c = cs[k % cs.size()];
    for (int i = 0; i < sides; i++) {
      const double a0 = (double(i) / sides) * PI * 2;
      const double a1 = (double(i + 1) / sides) * PI * 2;
      const double am = (a0 + a1) / 2;
      const double pm = (p0 + p1) / 2;
      auto Pt = [&](double a, double p) -> V3 { return {x + jsSin(a) * jsCos(p) * rx, y + jsSin(p) * ry, z + jsCos(a) * jsCos(p) * rz}; };
      out.quad({{Pt(a0, p0), Pt(a1, p0), Pt(a1, p1), Pt(a0, p1)}}, V3{jsSin(am) * jsCos(pm) / rx, jsSin(pm) / ry, jsCos(am) * jsCos(pm) / rz}, UVQ, c, FIXED);
    }
  }
}

// :58 A tube down a list of points, each length a bar, its colours cycling. `rv` makes it a ribbon on edge.
inline void tube(MeshBuilder& out, const V3s& pts, double r, const std::vector<Rgb>& cs, double rv = NAN) {
  if (std::isnan(rv)) rv = r;
  for (size_t i = 0; i + 1 < pts.size(); i++) beam(out, pts[i], pts[i + 1], r, cs[i % cs.size()], rv);
}

// :63 A drawn figure in the (x, y) plane at (x, z), scaled, on a post from the water.
inline V3s curve(double x, double y, double z, double s, const UVs& uv, double turn = 0) {
  const double c = jsCos(turn);
  const double si = jsSin(turn);
  V3s r;
  for (const auto& p : uv) r.push_back({x + p[0] * s * c, y + p[1] * s, z + p[0] * s * si});
  return r;
}

// :69 A Tinguely wheel on edge.
inline void wheel(MeshBuilder& out, double x, double y, double z, double r, double turn = 0, int spokes = 5) {
  const int n = 12;
  UVs rim;
  for (int i = 0; i <= n; i++) rim.push_back({jsCos((double(i) / n) * PI * 2) * r, jsSin((double(i) / n) * PI * 2) * r});
  tube(out, curve(x, y, z, 1, rim, turn), 0.07, {BLACK}, 0.09);
  for (int i = 0; i < spokes; i++) {
    const double a = (double(i) / spokes) * PI * 2;
    tube(out, curve(x, y, z, 1, UVs{{0, 0}, {jsCos(a) * r, jsSin(a) * r}}, turn), 0.045, {BLACK});
  }
}

// :79 The post a work stands on, from the water.
inline void foot(MeshBuilder& out, double x, double z, double y1, double r = 0.14) {
  prism(out, x, z, W, W + 0.03, 0.8, 10, shade(WATER, 1.14), FIXED, 0.8, true);
  prism(out, x, z, W, y1, r, 6, BLACK, FIXED, r * 0.85, false);
}

// :85 A thin arc of water.
inline void jet(MeshBuilder& out, double x, double y, double z, double dx, double dz, double h) {
  const int n = 7;
  V3s pts;
  const double fall = y + h - W;
  for (int i = 0; i <= n; i++) {
    const double t = double(i) / n;
    const double v = t < 0.4 ? y + h * (1 - std::pow((0.4 - t) / 0.4, 2)) : y + h - fall * std::pow((t - 0.4) / 0.6, 2);
    pts.push_back({x + dx * t, v, z + dz * t});
  }
  tube(out, pts, 0.035, {SPRAY});
}

inline UVs spiral(double r, double turns, int n) {  // :110
  UVs o;
  for (int i = 0; i <= n; i++) {
    const double t = double(i) / n;
    const double a = t * turns * PI * 2;
    o.push_back({jsCos(a) * r * (0.12 + 0.88 * t), jsSin(a) * r * (0.12 + 0.88 * t)});
  }
  return o;
}

// :99 The great red LIPS.
inline void lips(MeshBuilder& out, double x, double z) {
  foot(out, x, z, 2.5, 0.12);
  const double y = 2.85;
  blob(out, x - 0.58, y + 0.27, z, 0.95, 0.38, 0.34, {RED}, 12, 7);
  blob(out, x + 0.58, y + 0.27, z, 0.95, 0.38, 0.34, {RED}, 12, 7);
  blob(out, x, y - 0.24, z, 1.4, 0.44, 0.38, {RED}, 12, 7);
  blob(out, x, y + 0.02, z - 0.34, 1.2, 0.05, 0.05, {hex("#6c0c13")}, 8, 3);
  tube(out, curve(x + 1.3, 1.3, z + 0.1, 1, spiral(0.8, 1.6, 12)), 0.05, {BLACK}, 0.12);
}

// :120 The FIREBIRD.
inline void firebird(MeshBuilder& out, double x, double z) {
  foot(out, x, z, 2.5, 0.24);
  wheel(out, x + 0.2, 1.75, z - 0.2, 0.7, 0.4, 4);
  blob(out, x, 3.5, z, 1.05, 1.45, 0.85, {BLUE, YEL, RED, GRN, MAG, YEL, BLUE}, 12, 7);
  blob(out, x - 1.5, 4.0, z + 0.05, 1.15, 0.7, 0.2, {GRN, RED, WHT, BLUE}, 10, 5);
  blob(out, x + 1.45, 3.75, z + 0.05, 1.05, 0.62, 0.2, {YEL, BLUE, RED, GRN}, 10, 5);
  tube(out, {{x, 4.7, z}, {x + 0.18, 5.3, z}, {x + 0.12, 5.9, z}, {x - 0.05, 6.35, z}}, 0.26, {YEL, RED, BLUE});
  blob(out, x - 0.08, 6.6, z, 0.42, 0.4, 0.38, {WHT, WHT, MAG});
  beam(out, {x - 0.08, 6.6, z - 0.3}, {x - 0.15, 6.5, z - 0.95}, 0.08, ORG);
  for (int i = 0; i < 5; i++) {
    const double u = (i - 2) * 0.24;
    const V3 tip = {x - 0.08 + u * 1.6, 7.6 - std::abs(i - 2) * 0.1, z};
    beam(out, {x - 0.08 + u * 0.7, 6.95, z}, tip, 0.055, YEL);
    blob(out, tip[0], tip[1], tip[2], 0.12, 0.12, 0.12, {i % 2 ? RED : YEL}, 6, 4);
  }
  tube(out, curve(x, 2.2, z + 0.75, 1, UVs{{0, 0}, {0.9, -0.05}, {1.8, 0.25}, {2.4, 0.9}, {2.55, 1.7}}), 0.13, {MAG, YEL, GRN, RED});
  tube(out, curve(x, 2.3, z + 0.8, 1, UVs{{0, 0}, {-0.9, -0.1}, {-1.9, 0.15}, {-2.5, 0.8}, {-2.7, 1.5}}), 0.13, {BLUE, RED, YEL, GRN});
}

// :146 LA CLEF DE SOL.
inline void clef(MeshBuilder& out, double x, double z) {
  foot(out, x, z, 1.7, 0.1);
  const UVs uv = {{-0.3, 0.45}, {-0.45, 0.25}, {-0.3, 0.05}, {0, 0}, {0.2, 0.25}, {0.15, 1}, {0.05, 2}, {0, 3}, {0.1, 3.8}, {0.3, 4.4}, {0.3, 4.9},
                  {0.05, 4.7}, {-0.15, 4}, {-0.15, 3.3}, {-0.6, 2.6}, {-0.85, 1.9}, {-0.7, 1.35}, {-0.2, 1.05}, {0.35, 1.15}, {0.6, 1.6}, {0.45, 2.05}, {0, 2.2}, {-0.35, 1.95}, {-0.3, 1.6}};
  tube(out, curve(x, 1.25, z, 0.95, uv, 0.5), 0.05, {BLACK}, 0.1);
}

// :154 LA SPIRALE.
inline void spirale(MeshBuilder& out, double x, double z) {
  foot(out, x, z, 1.5, 0.15);
  tube(out, curve(x, 2.4, z, 1, spiral(1.45, 2.6, 30), -0.35), 0.06, {BLACK}, 0.11);
  beam(out, {x - 1.0, W, z + 0.5}, {x + 1.4, 2.0, z - 0.3}, 0.06, BLACK);
}

// :160 LE COEUR.
inline void coeur(MeshBuilder& out, double x, double z) {
  foot(out, x, z, 2.2);
  blob(out, x - 0.42, 3.25, z, 0.55, 0.52, 0.3, {RED});
  blob(out, x + 0.42, 3.25, z, 0.55, 0.52, 0.3, {RED});
  prism(out, x, z, 2.05, 3.05, 0.03, 8, RED, FIXED, 0.82, false);
}

// :167 L'ELEPHANT.
inline void elephant(MeshBuilder& out, double x, double z) {
  foot(out, x, z, 1.6, 0.25);
  blob(out, x, 2.45, z, 1.3, 1.05, 0.85, {BLUE, YEL, RED, BLUE, GRN}, 10, 6);
  blob(out, x + 1.1, 3.1, z, 0.72, 0.68, 0.6, {YEL, MAG, BLUE});
  blob(out, x + 0.95, 3.25, z + 0.72, 0.5, 0.58, 0.1, {RED, YEL}, 8, 5);
  blob(out, x + 0.95, 3.25, z - 0.72, 0.5, 0.58, 0.1, {RED, YEL}, 8, 5);
  const V3s t = {{x + 1.65, 3.0, z}, {x + 2.05, 2.4, z}, {x + 2.2, 1.85, z}, {x + 2.6, 1.75, z}, {x + 2.85, 2.1, z}};
  tube(out, t, 0.14, {MAG, YEL, BLUE, RED});
  jet(out, x + 2.85, 2.1, z, 1.4, 0.6, 0.7);
}

// :178 LA SIRENE.
inline void sirene(MeshBuilder& out, double x, double z) {
  foot(out, x, z, 1.6, 0.2);
  blob(out, x, 2.6, z, 0.75, 1.05, 0.6, {MAG, YEL, GRN, RED}, 10, 6);
  blob(out, x - 0.15, 4.0, z, 0.42, 0.45, 0.4, {hex("#6a3b2a"), YEL, YEL});
  tube(out, {{x + 0.3, 2.0, z}, {x + 1.2, 1.7, z}, {x + 2, 2, z}, {x + 2.4, 2.7, z}}, 0.26, {BLUE, GRN, YEL});
  blob(out, x + 2.55, 3.05, z, 0.42, 0.45, 0.14, {RED, YEL}, 8, 4);
  tube(out, {{x - 0.6, 3.1, z}, {x - 1.25, 3.5, z}, {x - 1.15, 4.1, z}}, 0.1, {YEL});
}

// :187 LE SERPENT.
inline void serpent(MeshBuilder& out, double x, double z) {
  V3s pts;
  for (int i = 0; i <= 10; i++) {
    const double t = double(i) / 10;
    pts.push_back({x + jsSin(t * 7) * 0.85 * (1 - t * 0.5), W + t * 3.0, z + jsCos(t * 7) * 0.5});
  }
  prism(out, x, z, W, W + 0.03, 1.1, 10, shade(WATER, 1.14), FIXED, 1.1, true);
  tube(out, pts, 0.2, {GRN, YEL, RED, BLUE});
  const V3 h = pts[pts.size() - 1];
  blob(out, h[0], h[1] + 0.1, h[2], 0.36, 0.26, 0.5, {YEL, RED});
}

// :199 LA GRENOUILLE.
inline void grenouille(MeshBuilder& out, double x, double z) {
  foot(out, x, z, 1.5, 0.2);
  blob(out, x, 1.9, z, 0.85, 0.5, 0.65, {GRN, YEL, GRN, BLUE});
  for (const int s : {-1, 1}) blob(out, x + s * 0.32, 2.42, z - 0.25, 0.2, 0.2, 0.2, {WHT, BLACK});
  jet(out, x, 2.2, z - 0.6, 0.7, -2.0, 0.7);
}

// :206 LE ROSSIGNOL.
inline void rossignol(MeshBuilder& out, double x, double z) {
  foot(out, x, z, 2.0, 0.1);
  blob(out, x, 2.8, z, 0.75, 0.65, 0.6, {ORG, BLUE, YEL, RED}, 10, 5);
  blob(out, x + 0.55, 3.45, z, 0.32, 0.32, 0.3, {YEL, RED});
  beam(out, {x + 0.8, 3.45, z}, {x + 1.2, 3.5, z}, 0.06, RED);
  tube(out, {{x - 0.6, 2.9, z}, {x - 1.2, 3.3, z}, {x - 1.4, 3.95, z}}, 0.13, {BLUE, GRN});
}

// :214 LE RENARD.
inline void renard(MeshBuilder& out, double x, double z) {
  foot(out, x, z, 1.5, 0.18);
  blob(out, x, 2.2, z, 1.0, 0.55, 0.5, {ORG, YEL, ORG});
  blob(out, x + 0.95, 2.75, z, 0.38, 0.38, 0.33, {ORG, WHT});
  beam(out, {x + 1.2, 2.72, z}, {x + 1.75, 2.55, z}, 0.1, WHT);
  tube(out, {{x - 0.85, 2.2, z}, {x - 1.45, 2.5, z}, {x - 1.6, 3.2, z}}, 0.2, {ORG, WHT});
}

enum class MK { mort, chapeau, vie, ragtime, diagonale };
// :222 The black machines.
inline void machine(MeshBuilder& out, double x, double z, MK kind) {
  foot(out, x, z, 1.5, 0.13);
  switch (kind) {
    case MK::mort:
      wheel(out, x, 2.7, z, 1.2, 0.8);
      blob(out, x, 2.7, z, 0.34, 0.38, 0.32, {WHT}, 8, 5);
      jet(out, x, 3.6, z, -1.2, 1.5, 0.8);
      break;
    case MK::chapeau:
      prism(out, x, z, 1.5, 3.1, 0.7, 8, BLACK, FIXED, 0.14, true);
      wheel(out, x + 0.75, 2.3, z, 0.55, 0.2, 3);
      wheel(out, x - 0.75, 2.05, z, 0.42, -0.3, 3);
      break;
    case MK::vie:
      wheel(out, x - 0.5, 2.15, z, 0.72, 0.1, 4);
      wheel(out, x + 0.75, 2.75, z, 0.5, 0.1, 4);
      beam(out, {x - 0.5, 2.15, z}, {x + 0.75, 2.75, z}, 0.05, BLACK);
      jet(out, x + 0.75, 3.3, z, 1.3, -0.8, 0.8);
      break;
    case MK::ragtime:
      beam(out, {x - 1.2, W, z}, {x, 3.7, z}, 0.07, BLACK);
      beam(out, {x + 1.2, W, z}, {x, 3.7, z}, 0.07, BLACK);
      for (const double y : {1.8, 2.5, 3.1}) beam(out, {x - (3.7 - y) * 0.45, y, z}, {x + (3.7 - y) * 0.45, y, z}, 0.04, BLACK);
      wheel(out, x, 3.7, z, 0.58, 0.9, 4);
      break;
    default:
      beam(out, {x - 1.9, 1.4, z + 0.5}, {x + 1.9, 4.2, z - 0.5}, 0.08, BLACK);
      wheel(out, x - 0.3, 2.15, z, 0.62, 0.3, 4);
      jet(out, x + 1.9, 4.2, z - 0.5, 1.2, 0.4, 0.3);
  }
}

// :246
inline void fontaineStravinsky_(MeshBuilder& out) {
  const Ring inner = monuments::ccw(BASIN);
  const Ring middle = offsetRing(inner, 0.35);
  const Ring outer = offsetRing(inner, 0.8);
  monuments::walls(out, outer, 0, 0.82, shade(STEEL, 0.9));
  capPolygonWithHoles(out, {outer, middle}, 0.82, STEEL, FIXED);
  monuments::walls(out, middle, 0.82, 1.25, shade(STEEL, 0.96));
  capPolygonWithHoles(out, {middle, inner}, 1.25, shade(STEEL, 1.1), FIXED);
  monuments::walls(out, inner, W - 0.02, 1.25, shade(STEEL, 0.7));
  capPolygonWithHoles(out, {inner}, W, WATER, FIXED);

  lips(out, -3.0, -9.2);
  spirale(out, 4.6, -8.4);
  firebird(out, 3.6, -1.6);
  clef(out, -2.6, -1.8);
  machine(out, -5.6, 5.2, MK::mort);
  elephant(out, 4.2, 6.4);
  coeur(out, 0.2, 8.2);
  sirene(out, -5.6, 12.0);
  renard(out, 4.4, 12.6);
  machine(out, 0.4, 13.6, MK::chapeau);
  serpent(out, 1.2, 3.2);
  machine(out, -2.2, 3.6, MK::vie);
  grenouille(out, -6.2, -4.4);
  machine(out, 0.8, -13.2, MK::diagonale);
  rossignol(out, -6.0, -13.6);
  machine(out, 6.2, -13.8, MK::ragtime);

  jet(out, -3.0, 3.0, -9.2, 2.4, 1.8, 1.2);
  jet(out, 4.6, 3.0, -8.4, -1.6, 3.0, 1.0);
  jet(out, 0.2, 3.8, 8.2, -1.4, -2.2, 0.7);
  jet(out, -2.6, 5.8, -1.8, -1.8, 2.0, 0.5);
  jet(out, 1.2, 4.2, 3.2, 1.6, -2.4, 0.7);
  jet(out, -5.6, 3.0, 12.0, 2.4, -1.6, 0.8);
  jet(out, 4.4, 2.9, 12.6, -1.6, -2.0, 0.8);
}
}  // namespace strav_ts

inline void fontaineStravinsky(MeshBuilder& out, const Fit&) { strav_ts::fontaineStravinsky_(out); }

}  // namespace lmf6
}  // namespace geo
