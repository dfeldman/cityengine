// lmT15: landmarks/paris/minor/stations.ts (platformRoof, nanterreUniversite, pontCardinet), line-by-line in geo::minor_stations_ts.
// `// stations.ts:N` tags. signText (signage side channel) is a documented no-op.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_rivegauche_common.hpp"
#include "paris_museums_modern.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace minor_stations_ts {

constexpr double FIXED = 0;
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline void quad(MeshBuilder& out, const std::array<V3, 4>& q, const V3& n, const Rgb& c, double tag = FIXED) { out.quad(q, n, UV, c, tag); }  // stations.ts:24
// rivegauche/common.ts:66 cap
inline void cap(MeshBuilder& out, const Ring& ring, double y, const Rgb& c, double tag = FIXED) { capPolygonWithHoles(out, modern_ts::wound({ring}), y, c, tag); }
inline void signText(MeshBuilder&, const char*, double, double, double, double, const Rgb&) {}  // parts.ts signText: a documented no-op
using At = std::function<double(double, double)>;

// stations.ts:27
inline void platformRoof(MeshBuilder& out, const P2& a, const P2& b, double hw, const At& at, double h, const Rgb& roof, const Rgb& under, double pitch = 12) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
  const double nx = -tz, nz = tx;
  const double n = jsMax(1, jsRound(L / pitch));
  const Rgb steel{0.24, 0.27, 0.29};
  const double metal = surfaceTag("metal");
  for (int i = 0; i < n; i++) {
    const double u0 = (L * i) / n, u1 = (L * (i + 1)) / n;
    auto P = [&](double u) { return P2{a.x + tx * u, a.z + tz * u}; };
    const P2 p0 = P(u0), p1 = P(u1);
    const double y0 = at(p0.x, p0.z) + h, y1 = at(p1.x, p1.z) + h;
    auto C = [&](const P2& p, double y, double s) { return V3{p.x + nx * s * hw, y, p.z + nz * s * hw}; };
    quad(out, {C(p0, y0, -1), C(p1, y1, -1), V3{p1.x, y1 - 0.25, p1.z}, V3{p0.x, y0 - 0.25, p0.z}}, {-nx * 0.1, 1, -nz * 0.1}, roof, FIXED);
    quad(out, {V3{p0.x, y0 - 0.25, p0.z}, V3{p1.x, y1 - 0.25, p1.z}, C(p1, y1, 1), C(p0, y0, 1)}, {nx * 0.1, 1, nz * 0.1}, shade(roof, 0.92), FIXED);
    quad(out, {C(p0, y0 - 0.3, -1), C(p1, y1 - 0.3, -1), C(p1, y1 - 0.3, 1), C(p0, y0 - 0.3, 1)}, {0, -1, 0}, under, FIXED);
    const P2 m = P((u0 + u1) / 2);
    const double ym = at(m.x, m.z);
    prism(out, m.x, m.z, ym, ym + h - 0.3, 0.14, 6, steel, metal, 0.12, false);
    beam(out, C(m, ym + h - 0.35, -1), C(m, ym + h - 0.35, 1), 0.07, steel, 0.12);
  }
}

inline At atOf(const Fit& fit, double g) {
  return [&fit, g](double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : g; };
}

// stations.ts:52
inline void nanterreUniversite(MeshBuilder& out, const Fit& fit) {
  const double g = fit.grade ? *fit.grade : 0.5;
  const At at = atOf(fit, g);
  const double conc = surfaceTag("concrete"), glass = surfaceTag("glass"), metal = surfaceTag("metal"), plank = surfaceTag("planks");
  const Rgb PANEL = hex("#d9d6cc"), PANEL2 = hex("#c4c2b8"), WHITE = hex("#bdbdb8"), GLASS = hex("#3b4a50"), TIMBER = hex("#a9743f"), CONC = hex("#9d9a92"), STEEL = hex("#c9cbc9");
  const Ring roof = {{-22.45, -30.35}, {31.25, -30.35}, {21.65, 30.35}, {-31.25, 21.05}};
  auto centre = [](const Ring& r) { double sx = 0, sz = 0; for (const P2& p : r) { sx += p.x; sz += p.z; } return P2{sx / 4, sz / 4}; };
  auto inset = [&](const Ring& r, double k) { const P2 c = centre(r); Ring o; for (const P2& p : r) o.push_back({c.x + (p.x - c.x) * k, c.z + (p.z - c.z) * k}); return o; };
  const Ring deck = inset(roof, 0.96), hall = inset(roof, 0.74), box = inset(roof, 0.66);
  const double yDeck = g + 0.05, yBox = g + 4.6, yEaves = g + 9.8;
  cap(out, deck, yDeck, CONC, conc);  // stations.ts:64
  for (int i = 0; i < 4; i++) {
    const P2 a = deck[i], b = deck[(i + 1) % 4];
    rivegauche_ts::panel(out, {V3{a.x, yDeck, a.z}, V3{b.x, yDeck, b.z}, V3{b.x, yDeck - 1.3, b.z}, V3{a.x, yDeck - 1.3, a.z}}, {0, g, 0}, shade(CONC, 0.85), conc);
  }
  for (int i = -2; i <= 2; i++) {
    for (double z : {-20.0, -2.0, 16.0}) {
      const double x = i * 10;
      const double y = at(x, z);
      if (y < g - 1.5) block(out, x - 0.6, x + 0.6, z - 0.6, z + 0.6, y - 0.5, yDeck - 1.2, shade(CONC, 0.8));
    }
  }
  using Each = std::function<void(const P2&, const P2&, double, double, double)>;
  auto walls = [&](const Ring& r, double, double, const Each& each) {  // stations.ts:78
    const P2 c = centre(r);
    for (int i = 0; i < 4; i++) {
      const P2 a = r[i], b = r[(i + 1) % 4];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
      if ((a.x + b.x) / 2 * nx - c.x * nx + ((a.z + b.z) / 2 - c.z) * nz < 0) { nx = -nx; nz = -nz; }
      each(a, b, nx, nz, L);
    }
  };
  walls(hall, yDeck, yBox, [&](const P2& a, const P2& b, double nx, double nz, double L) {
    quad(out, {V3{a.x, yDeck, a.z}, V3{b.x, yDeck, b.z}, V3{b.x, yBox, b.z}, V3{a.x, yBox, a.z}}, {nx, 0, nz}, GLASS, glass);
    const double n = jsRound(L / 3.2);
    for (int i = 0; i <= n; i++) {
      const double x = a.x + ((b.x - a.x) * i) / n, z = a.z + ((b.z - a.z) * i) / n;
      block(out, x - 0.06 + nx * 0.1, x + 0.06 + nx * 0.1, z - 0.06 + nz * 0.1, z + 0.06 + nz * 0.1, yDeck, yBox, STEEL);
    }
  });
  cap(out, hall, yBox, shade(CONC, 0.9), conc);
  walls(box, yBox, yEaves, [&](const P2& a, const P2& b, double nx, double nz, double L) {
    const double n = jsRound(L / 2.4);
    for (int i = 0; i < n; i++) {
      const double u0 = i / n, u1 = (i + 1) / n;
      const V3 A{a.x + (b.x - a.x) * u0, 0, a.z + (b.z - a.z) * u0}, B{a.x + (b.x - a.x) * u1, 0, a.z + (b.z - a.z) * u1};
      quad(out, {V3{A[0], yBox, A[2]}, V3{B[0], yBox, B[2]}, V3{B[0], yEaves, B[2]}, V3{A[0], yEaves, A[2]}}, {nx, 0, nz}, i % 2 ? PANEL : PANEL2, FIXED);
      if (i % 3 == 1) {
        const double m = 0.04;
        quad(out, {V3{A[0] + nx * m, yBox + 2.5, A[2] + nz * m}, V3{B[0] + nx * m, yBox + 2.5, B[2] + nz * m}, V3{B[0] + nx * m, yBox + 3.9, B[2] + nz * m}, V3{A[0] + nx * m, yBox + 3.9, A[2] + nz * m}}, {nx, 0, nz}, GLASS, glass);
      }
    }
  });
  auto rise = [&](const P2& p) { return yEaves + 1.0 + (30.35 - p.z) * 0.03; };  // stations.ts:111
  std::array<V3, 4> R, up;
  for (int i = 0; i < 4; i++) R[i] = V3{roof[i].x, rise(roof[i]), roof[i].z};
  quad(out, R, {0, -1, 0}, TIMBER, plank);
  for (int i = 0; i < 4; i++) up[i] = V3{R[i][0], R[i][1] + 0.55, R[i][2]};
  quad(out, up, {0, 1, 0}, WHITE, FIXED);
  for (int i = 0; i < 4; i++) {
    const V3 a = R[i], b = R[(i + 1) % 4], c = up[(i + 1) % 4], d = up[i];
    rivegauche_ts::panel(out, {a, b, c, d}, {0, a[1], 0}, shade(WHITE, 0.82), metal);
  }
  const double sky[3][3] = {{3, -15, 11}, {2, -1, 13}, {0, 13, 11}};
  for (const auto& sk : sky) {
    const double cx = sk[0], cz = sk[1], hl = sk[2];
    const double y = rise(P2{cx, cz}) + 0.62;
    quad(out, {V3{cx - hl, y, cz - 1.1}, V3{cx + hl, y, cz - 1.1}, V3{cx + hl, y, cz + 1.1}, V3{cx - hl, y, cz + 1.1}}, {0, 1, 0}, GLASS, glass);
    block(out, cx - hl, cx + hl, cz - 0.08, cz + 0.08, y, y + 0.28, STEEL);
  }
  walls(inset(roof, 0.9), 0, 0, [&](const P2& a, const P2& b, double nx, double nz, double L) {  // stations.ts:128
    const double n = jsRound(L / 9);
    for (int i = 0; i < n; i++) {
      const double t = (i + 0.5) / n;
      const double x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;
      const double fy = yBox - 0.1, fx = x - nx * 6, fz = z - nz * 6;
      const double top = rise(P2{x, z}) - 0.05;
      for (int s : {-1, 1}) beam(out, {fx, fy, fz}, {x + (s * (b.x - a.x)) / L * 1.6, top, z + (s * (b.z - a.z)) / L * 1.6}, 0.16, WHITE);
      block(out, fx - 0.22, fx + 0.22, fz - 0.22, fz + 0.22, yDeck, fy, STEEL);
    }
  });
  {  // stations.ts:142
    const V3 a = R[3], b = R[0];
    for (int i = 0; i <= 26; i++) {
      const double t = i / 26.0;
      const double x = a[0] + (b[0] - a[0]) * t, y = a[1] + (b[1] - a[1]) * t, z = a[2] + (b[2] - a[2]) * t;
      block(out, x - 0.04, x + 0.04, z - 0.04, z + 0.04, y + 0.5, y + 1.5, WHITE);
    }
  }
  for (double z : {-13.0, 2.0}) {  // stations.ts:151
    const V3 top{-26, yBox - 1.2, z};
    const double yb = at(-46, z) + 1.1;
    beam(out, top, {-46, yb, z}, 1.2, WHITE, 0.95);
    beam(out, {top[0], top[1] + 0.95, z - 1.1}, {-46, yb + 0.95, z - 1.1}, 0.05, STEEL);
    beam(out, {top[0], top[1] + 0.95, z + 1.1}, {-46, yb + 0.95, z + 1.1}, 0.05, STEEL);
  }
  signText(out, "NANTERRE UNIVERSITE", 4, rise(P2{4, -30.35}) + 0.28, -30.45, 0.42, Rgb{0.14, 0.2, 0.42});
  const Rgb glassRoof = hex("#65757a"), under = hex("#c9c6bc");  // stations.ts:163
  auto canopy = [&](double ax, double az, double bx, double bz) { platformRoof(out, {ax, az}, {bx, bz}, 2.6, at, 4.6, glassRoof, under, 13); };
  canopy(-30, -14, -112, -20.5);
  canopy(-30, -2, -112, -9);
  canopy(-30, 11, -112, 0);
}

// stations.ts:172
inline double ogee(double w, double t) { return w * std::pow(jsCos((t * M_PI) / 2), 0.72); }

// stations.ts:174
inline void gable(MeshBuilder& out, double cx, double z, double y0, double y1, double w, double depth, const Rgb& stone, const Rgb& roofC, const Rgb& red, const Rgb& glass) {
  const int n = 12;
  auto P = [&](int i, double ww) { const double t = (double)i / n; return std::array<double, 2>{ogee(ww, t), y0 + (y1 - y0) * t}; };
  const double gl = surfaceTag("glass");
  const double cop = surfaceTag("copper");
  const double st = surfaceTag("stucco");
  for (int i = 0; i < n; i++) {
    const auto pa = P(i, w), pn = P(i + 1, w);
    const double a0 = pa[0], y = pa[1], a1 = pn[0], yn = pn[1];
    const double b0 = ogee(w - 0.95, (double)i / n), b1 = ogee(w - 0.95, (double)(i + 1) / n);
    const double yb = y0 + (y1 - 0.8 - y0) * ((double)i / n), ybn = y0 + (y1 - 0.8 - y0) * ((double)(i + 1) / n);
    for (int s : {-1, 1}) {
      quad(out, {V3{cx, yb, z - 0.02}, V3{cx + s * b0, yb, z - 0.02}, V3{cx + s * b1, ybn, z - 0.02}, V3{cx, ybn, z - 0.02}}, {0, 0, -1}, glass, gl);
      quad(out, {V3{cx + s * b0, yb, z - 0.45}, V3{cx + s * a0, y, z - 0.45}, V3{cx + s * a1, yn, z - 0.45}, V3{cx + s * b1, ybn, z - 0.45}}, {0, 0.1, -1}, stone, st);
      quad(out, {V3{cx + s * a0, y, z - 0.45}, V3{cx + s * a0, y, z + 0.1}, V3{cx + s * a1, yn, z + 0.1}, V3{cx + s * a1, yn, z - 0.45}}, {s * 0.7, 0.7, 0}, shade(stone, 0.92), st);
      quad(out, {V3{cx + s * b0, yb, z - 0.45}, V3{cx + s * b0, yb, z}, V3{cx + s * b1, ybn, z}, V3{cx + s * b1, ybn, z - 0.45}}, {-s * 0.7, -0.5, 0}, shade(stone, 0.75), st);
      const double ang = ((i + 0.5) / n) * M_PI / 2;
      quad(out, {V3{cx + s * a0, y, z}, V3{cx + s * a0, y, z + depth}, V3{cx + s * a1, yn, z + depth}, V3{cx + s * a1, yn, z}}, {s * jsCos(ang), jsSin(ang), 0}, roofC, cop);
    }
  }
  const double bars = jsRound((2 * (w - 0.95)) / 1.25);  // stations.ts:198
  for (int i = 1; i < bars; i++) {
    const double x = -(w - 0.95) + ((2 * (w - 0.95)) * i) / bars;
    const double t = (2 / M_PI) * jsAcos(jsMin(1, std::pow(std::fabs(x) / (w - 0.95), 1 / 0.72)));
    const double y = y0 + (y1 - 0.8 - y0) * t;
    block(out, cx + x - 0.06, cx + x + 0.06, z - 0.06, z, y0, y, red);
  }
  for (double f : {0.34, 0.68}) {
    const double yy = y0 + (y1 - 0.8 - y0) * f;
    const double ww = ogee(w - 0.95, f);
    block(out, cx - ww, cx + ww, z - 0.06, z, yy - 0.06, yy + 0.06, red);
  }
  quad(out, {V3{cx - w, y0, z + depth}, V3{cx + w, y0, z + depth}, V3{cx + ogee(w, 0.5), y0 + (y1 - y0) * 0.5, z + depth}, V3{cx - ogee(w, 0.5), y0 + (y1 - y0) * 0.5, z + depth}}, {0, 0, 1}, stone, st);
  quad(out, {V3{cx - ogee(w, 0.5), y0 + (y1 - y0) * 0.5, z + depth}, V3{cx + ogee(w, 0.5), y0 + (y1 - y0) * 0.5, z + depth}, V3{cx, y1, z + depth}, V3{cx, y1, z + depth}}, {0, 0, 1}, stone, st);
}

// stations.ts:216
inline void pontCardinet(MeshBuilder& out, const Fit& fit) {
  const double g = fit.grade ? *fit.grade : 0.5;
  const At at = atOf(fit, g);
  const double st = surfaceTag("stucco"), gl = surfaceTag("glass");
  const Rgb CREAM = hex("#c9bf98"), TRIM = hex("#d3ccb4"), BRICK = hex("#8d7346"), RED = hex("#8e2b23"), RGLASS = hex("#47241f"), ZINC = hex("#59625f"), COPPER = hex("#6f917f"), DARK = hex("#2b2d2e"), WHITE = hex("#bebeb8"), GLASS = hex("#4c5d63");
  const double Z0 = -21;
  auto bays = [&](double x0, double x1, int n, double y0, double y1, double z) {  // stations.ts:223
    block(out, x0, x1, z, z + 0.3, y0, y1, CREAM);
    const double w = (x1 - x0) / n;
    for (int i = 0; i < n; i++) {
      const double cx = x0 + w * (i + 0.5);
      block(out, cx - w * 0.36, cx + w * 0.36, z - 0.03, z + 0.1, y0 + 0.9, y1 - 0.55, BRICK);
      quad(out, {V3{cx - w * 0.2, y0 + 1.2, z - 0.05}, V3{cx + w * 0.2, y0 + 1.2, z - 0.05}, V3{cx + w * 0.2, y1 - 1, z - 0.05}, V3{cx - w * 0.2, y1 - 1, z - 0.05}}, {0, 0, -1}, RGLASS, gl);
      for (int k : {-1, 0, 1}) block(out, cx + (k * w) / 5 - 0.04, cx + (k * w) / 5 + 0.04, z - 0.09, z - 0.03, y0 + 1.2, y1 - 1, RED);
      block(out, cx - w * 0.2, cx + w * 0.2, z - 0.09, z - 0.03, (y0 + y1) / 2 - 0.04, (y0 + y1) / 2 + 0.04, RED);
      block(out, cx - w * 0.26, cx + w * 0.26, z - 0.22, z + 0.05, y0 + 1, y0 + 1.2, TRIM);
    }
    block(out, x0 - 0.1, x1 + 0.1, z - 0.14, z + 0.1, y0, y0 + 0.75, shade(CREAM, 0.9));
    block(out, x0 - 0.15, x1 + 0.15, z - 0.22, z + 0.4, y1 - 0.55, y1, TRIM);
  };
  const double wy = g + 5.4;  // stations.ts:239
  bays(-28, -14, 4, g, wy, Z0);
  block(out, -28, -14, Z0 + 0.3, -3, g - 0.5, wy - 0.05, CREAM);
  quad(out, {V3{-27.5, wy, Z0 + 0.5}, V3{-14.5, wy, Z0 + 0.5}, V3{-14.5, wy + 2.2, -9}, V3{-27.5, wy + 2.2, -9}}, {0, 0.9, -0.4}, ZINC, FIXED);
  quad(out, {V3{-27.5, wy + 2.2, -9}, V3{-14.5, wy + 2.2, -9}, V3{-14.5, wy, -3}, V3{-27.5, wy, -3}}, {0, 0.9, 0.4}, ZINC, FIXED);
  block(out, -28.2, -27.9, Z0, -3, g, wy, CREAM);
  const double cx = -6, w = 8.2;  // stations.ts:249
  const double gy = g + 6.0;
  block(out, cx - w, cx + w, Z0, -3, g - 0.5, gy, CREAM);
  quad(out, {V3{cx - 5.6, g + 0.3, Z0 - 0.04}, V3{cx + 2.6, g + 0.3, Z0 - 0.04}, V3{cx + 2.6, g + 4, Z0 - 0.04}, V3{cx - 5.6, g + 4, Z0 - 0.04}}, {0, 0, -1}, DARK, gl);
  for (double x : {cx - 5.6, cx - 1.4, cx + 2.6}) block(out, x - 0.45, x + 0.45, Z0 - 0.18, Z0, g, g + 4.2, TRIM);
  quad(out, {V3{cx + 3.6, g + 0.9, Z0 - 0.04}, V3{cx + 7, g + 0.9, Z0 - 0.04}, V3{cx + 7, g + 3.9, Z0 - 0.04}, V3{cx + 3.6, g + 3.9, Z0 - 0.04}}, {0, 0, -1}, RGLASS, gl);
  for (double x : {cx - w + 0.7, cx + w - 0.7}) block(out, x - 0.42, x + 0.42, Z0 - 0.06, Z0, g + 1.2, g + 3.8, BRICK);
  gable(out, cx, Z0 + 1.8, gy, g + 14.2, w, 15.5, TRIM, COPPER, RED, RGLASS);
  block(out, cx - w - 0.3, cx + w + 0.3, Z0 + 1.2, Z0 + 2.1, gy - 0.5, gy + 0.25, TRIM);
  for (int s : {-1, 1}) prism(out, cx + s * (w + 0.1), Z0 + 1.2, gy + 0.2, gy + 1.5, 0.55, 6, TRIM, st, 0.4);
  const double cz0 = Z0 - 3;  // stations.ts:262
  block(out, -17, 7.5, cz0, Z0 + 0.1, g + 4.4, g + 4.85, shade(TRIM, 0.96));
  block(out, -17.1, 7.6, cz0 - 0.1, cz0 + 0.1, g + 4.3, g + 5, shade(TRIM, 0.9));
  for (double x = -15; x <= 6; x += 4.2) {
    block(out, x - 0.14, x + 0.14, cz0 + 0.5, Z0, g + 4.05, g + 4.4, shade(TRIM, 0.85));
  }
  bays(2.2, 11, 2, g, g + 6.2, Z0);  // stations.ts:269
  block(out, 2.2, 11, Z0 + 0.3, -3, g - 0.5, g + 6.15, CREAM);
  block(out, 3, 10.2, Z0 - 0.22, Z0 + 0.1, g + 6.15, g + 7.5, TRIM);
  block(out, 3.3, 9.9, Z0 - 0.26, Z0 - 0.1, g + 6.3, g + 7.3, hex("#8b6b45"));
  signText(out, "PONT CARDINET", 6.6, g + 6.8, Z0 - 0.3, 0.46, Rgb{0.93, 0.89, 0.74});
  gable(out, 8.2, -9.5, g + 6, g + 12, 5.2, 9.5, TRIM, COPPER, RED, RGLASS);
  block(out, 2.2, 13.4, -9.5, 0, g, g + 6, CREAM);
  const double hy = g + 6.2;  // stations.ts:279
  block(out, -24, 28.5, 1, 14, g - 0.8, g + 0.2, shade(WHITE, 0.72));
  quad(out, {V3{-24, g + 0.2, 1}, V3{28.5, g + 0.2, 1}, V3{28.5, hy, 1}, V3{-24, hy, 1}}, {0, 0, -1}, GLASS, gl);
  quad(out, {V3{-24, g + 0.2, 14}, V3{28.5, g + 0.2, 14}, V3{28.5, hy, 14}, V3{-24, hy, 14}}, {0, 0, 1}, GLASS, gl);
  for (double x = -24; x <= 28.5; x += 3.75) for (double z : {1.0, 14.0}) block(out, x - 0.08, x + 0.08, z - 0.08, z + 0.08, g + 0.2, hy, WHITE);
  for (double x : {-24.0, 28.5}) block(out, x - 0.1, x + 0.1, 1, 14, g + 0.2, hy, WHITE);
  block(out, -24.6, 29.1, 0.4, 14.6, hy, hy + 0.55, WHITE);
  for (double x : {-14.0, 1.0, 16.0}) quad(out, {V3{x - 4, hy + 0.62, 4}, V3{x + 4, hy + 0.62, 4}, V3{x + 4, hy + 0.62, 11}, V3{x - 4, hy + 0.62, 11}}, {0, 1, 0}, GLASS, gl);
  for (double x : {1.6, 15.6, 28.2}) {
    const double yb = at(x, 18) + 0.8;
    block(out, x - 1.9, x + 1.9, 14, 23, jsMin(yb, g - 0.5), hy - 1.6, WHITE);
    quad(out, {V3{x - 1.92, yb + 1, 18.5}, V3{x - 1.92, yb + 1, 22.8}, V3{x - 1.92, hy - 2, 22.8}, V3{x - 1.92, hy - 2, 18.5}}, {-1, 0, 0}, GLASS, gl);
  }
  const Rgb roofC = hex("#5f6f74"), under = hex("#bfbcb0");  // stations.ts:296
  for (double x : {2.8, 15.65, 28.2}) platformRoof(out, {x, 23}, {x, 89.7}, 3.1, at, 4.8, roofC, under, 11.5);
  platformRoof(out, {-24.5, 14.4}, {-29.5, 59.8}, 3.2, at, 4.8, roofC, under, 11.5);
}

}  // namespace minor_stations_ts
}  // namespace geo
