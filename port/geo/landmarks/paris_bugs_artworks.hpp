// landmarks/paris/bugs/artworks.ts — Charlie Parker, La Vasque Paris 2024, the Tunisian Campaign books, Chronos 10, Mind Accumulation,
// Tierra de Mexico, Rougemont's Interpenetration, the Globe symbolique and the two Spherades, line-by-line. `// artworks.ts:N` tags.
// Public: geo::bugs_artworks. Side channels: none. Math.sin/cos/asin via js_trig / avatarkit::jsAsin; `%` on doubles -> std::fmod.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <utility>
#include <vector>
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "../avatarkit/jsmath.hpp"
#include "../models.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"

namespace geo {
namespace bugs_artworks {

inline constexpr double kPi = 3.141592653589793;

// artworks.ts:20-21
inline const Rgb PINK = {0.78, 0.6, 0.55};
inline const Rgb PINK_CUT = {0.84, 0.66, 0.6};

// artworks.ts:23
inline void charlieParker(MeshBuilder& out, const Fit&) {
  const double rough = surfaceTag("rock");
  const double cut = surfaceTag("granite");
  const double R = 3.2;
  for (int i = 0; i < 5; i++) {  // artworks.ts:27
    const double a = ((double)i / 5) * kPi * 2;
    const double cx = jsSin(a) * R;
    const double cz = jsCos(a) * R;
    box(out, cx, 0.65, cz, 0.7, 0.65, 0.65, PINK, rough);  // artworks.ts:32
    const double y = 1.3;
    switch (i) {  // artworks.ts:35
      case 0:
        box(out, cx, y + 0.3, cz, 0.7, 0.3, 0.65, PINK_CUT, cut);
        box(out, cx - 0.2, y + 0.9, cz - 0.15, 0.45, 0.3, 0.45, PINK_CUT, cut);
        break;
      case 1:
        wedge(out, cx, y + 0.6, cz, 0.7, 0.6, 0.65, 0.68, PINK_CUT, cut);
        break;
      case 2:
        prism(out, cx, cz, y, y + 1.0, 0.85, 4, PINK_CUT, cut);
        break;
      case 3:
        prism(out, cx, cz, y, y + 1.2, 0.62, 12, PINK_CUT, cut);
        break;
      default:
        box(out, cx - 0.42, y + 0.6, cz, 0.28, 0.6, 0.65, PINK_CUT, cut);
        box(out, cx + 0.42, y + 0.45, cz, 0.28, 0.45, 0.65, PINK_CUT, cut);
    }
  }
}

// artworks.ts:56
inline void vasque(MeshBuilder& out, const Fit&) {
  prism(out, 0, 0, 0, 0.4, 5, 24, {0.55, 0.55, 0.53}, surfaceTag("metal"));
}

// artworks.ts:63 what rises: the flame ring, its frame and the balloon over it
inline void vasqueFloat(MeshBuilder& out) {
  const double metal = surfaceTag("metal");
  const double skin = surfaceTag("stucco");
  const Rgb flame = {1.0, 0.62, 0.22};
  const Rgb steel = {0.72, 0.72, 0.7};
  const Rgb white = {0.95, 0.95, 0.93};
  const double yr = 2.2;  // artworks.ts:70
  prism(out, 0, 0, yr - 0.5, yr, 3.5, 32, steel, metal, 3.5, false);
  prism(out, 0, 0, yr - 0.5, yr, 3.2, 32, steel, metal, 3.2, false);
  prism(out, 0, 0, yr, yr + 1.6, 3.4, 32, flame, skin, 2.6, true);
  for (int i = 0; i < 6; i++) {  // artworks.ts:75
    const double a = ((double)i / 6) * kPi * 2;
    box(out, jsSin(a) * 3.3, 0.4 + (yr - 0.4) / 2, jsCos(a) * 3.3, 0.08, (yr - 0.4) / 2, 0.08, steel, metal);
  }
  prism(out, 0, 0, yr, 8, 0.25, 8, steel, metal);  // artworks.ts:79
  const double r = 11;  // artworks.ts:81
  const double c = 8 + r;
  const int bands = 14;
  for (int k = 0; k < bands; k++) {
    const double t0 = -kPi / 2 + ((double)k / bands) * kPi;
    const double t1 = -kPi / 2 + ((double)(k + 1) / bands) * kPi;
    prism(out, 0, 0, c + jsSin(t0) * r, c + jsSin(t1) * r, std::max(0.05, jsCos(t0) * r), 28, white, skin, std::max(0.05, jsCos(t1) * r), false);
  }
}

// artworks.ts:98
inline void tunisieBooks(MeshBuilder& out, const Fit& fit) {
  const double granite = surfaceTag("granite");
  const double gild = surfaceTag("metal");
  const Rgb PLINTH = {0.62, 0.48, 0.44};
  const Rgb GILT = {0.78, 0.64, 0.32};
  const double hx = fit.hx, hz = fit.hz;
  box(out, 0, 0.09, 0, hx, 0.09, hz, PLINTH, granite);  // artworks.ts:105
  box(out, 0, 0.24, 0, hx - 0.18, 0.06, hz - 0.18, PLINTH, granite);
  auto book = [&](double cx, double cz, double bx, double bz, double y, double h) -> double {  // artworks.ts:108
    const double c = 0.05;
    box(out, cx, y + c / 2, cz, bx, c / 2, bz, PINK, granite);
    box(out, cx - 0.02, y + h / 2, cz - 0.03, bx - 0.05, h / 2 - c, bz - 0.05, GILT, gild);
    box(out, cx, y + h / 2, cz + bz - 0.04, bx, h / 2, 0.04, PINK, granite);
    box(out, cx, y + h - c / 2, cz, bx, c / 2, bz, PINK, granite);
    return y + h;
  };
  const double big = book(0, 0, hx - 0.32, hz - 0.32, 0.3, 0.42);  // artworks.ts:116
  box(out, (hx - 0.32) * 0.35, big + 0.01, 0, (hx - 0.32) * 0.6, 0.012, hz - 0.45, {0.4, 0.45, 0.42}, surfaceTag("stucco"));  // artworks.ts:118
  const double x2 = -(hx - 0.32) * 0.45;
  const double mid = book(x2, -0.05, (hx - 0.32) * 0.5, hz - 0.55, big, 0.26);
  const double top = book(x2 + 0.1, -0.15, (hx - 0.32) * 0.36, hz - 0.85, mid, 0.2);
  prism(out, x2 - 0.25, hz - 1.4, top, top + 0.05, 0.28, 14, {0.36, 0.32, 0.27}, gild);  // artworks.ts:123
}

// artworks.ts:132
inline void chronos10(MeshBuilder& out, const Fit&) {
  const double mirror = surfaceTag("mirror");
  const Rgb STEEL = {0.78, 0.8, 0.83};
  const Rgb DARK = {0.3, 0.32, 0.34};
  prism(out, 0, 0, 0, 2.3, 1.25, 24, {0.88, 0.88, 0.86}, surfaceTag("stucco"));  // artworks.ts:137
  prism(out, 0, 0, 2.3, 3.2, 1.32, 24, DARK, mirror);
  const double y0 = 3.2, y1 = 10.5;  // artworks.ts:140
  const double h0 = 0.8, h1 = 1.15;
  auto half = [&](double y) -> double { return h0 + ((y - y0) / (y1 - y0)) * (h1 - h0); };
  const double C[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (const auto& sxz : C) {  // artworks.ts:144
    const double sx = sxz[0], sz = sxz[1];
    beam(out, {sx * h0, y0, sz * h0}, {sx * h1, y1, sz * h1}, 0.05, STEEL);
    beam(out, {sx * h0 * 0.35, y0, sz * h0}, {sx * h1 * 0.35, y1, sz * h1}, 0.035, STEEL);
    beam(out, {sx * h0, y0, sz * h0 * 0.35}, {sx * h1, y1, sz * h1 * 0.35}, 0.035, STEEL);
  }
  for (int k = 0; k <= 8; k++) {  // artworks.ts:149
    const double y = y0 + 0.4 + ((double)k / 8) * (y1 - y0 - 0.4);
    const double h = half(y);
    for (int i = 0; i < 4; i++) {
      const double ax = C[i][0], az = C[i][1], bx = C[(i + 1) % 4][0], bz = C[(i + 1) % 4][1];
      beam(out, {ax * h, y, az * h}, {bx * h, y, bz * h}, 0.03, STEEL);
    }
  }
  double s = 10;  // artworks.ts:158
  auto rnd = [&]() -> double { s = std::fmod(s * 16807, 2147483647.0); return s / 2147483647.0; };
  for (int i = 0; i < 16; i++) {  // artworks.ts:160
    const double y = y0 + 2.5 + rnd() * (y1 - y0 - 1.5);
    const double a = rnd() * kPi * 2;
    const double L = 1.6 + rnd() * 1.4;
    const double tilt = (rnd() - 0.4) * 0.8;
    const double h = half(y) * 0.6;
    const V3 A = {jsCos(a) * h * -0.6, y, jsSin(a) * h * -0.6};
    const V3 B = {jsCos(a) * L, y + tilt * L, jsSin(a) * L};
    beam(out, A, B, 0.035, STEEL);
    if (i % 4 == 3) continue;
    const double r = 0.35 + rnd() * 0.25;  // artworks.ts:171
    const int n = 14;
    const bool flat = i % 3 == 0;
    const V3 u = flat ? V3{1, 0, 0} : V3{-jsSin(a), 0, jsCos(a)};
    const V3 v = flat ? V3{0, 0, 1} : V3{0, 1, 0};
    const V3 nn = flat ? V3{0, 1, 0} : V3{jsCos(a), 0, jsSin(a)};
    auto P = [&](double t) -> V3 {
      return {B[0] + (u[0] * jsCos(t) + v[0] * jsSin(t)) * r, B[1] + (u[1] * jsCos(t) + v[1] * jsSin(t)) * r, B[2] + (u[2] * jsCos(t) + v[2] * jsSin(t)) * r};
    };
    for (int j = 0; j < n; j++) {  // artworks.ts:178
      const double t0 = ((double)j / n) * kPi * 2, t1 = ((double)(j + 1) / n) * kPi * 2;
      out.quad({{B, P(t0), P(t1), B}}, nn, UVQ, STEEL, mirror);
      out.quad({{B, P(t1), P(t0), B}}, {-nn[0], -nn[1], -nn[2]}, UVQ, STEEL, mirror);
    }
  }
}

// artworks.ts:192
inline void mindAccumulation(MeshBuilder& out, const Fit&) {
  const double mirror = surfaceTag("mirror");
  const double metal = surfaceTag("metal");
  const Rgb STEEL = {0.75, 0.77, 0.79};
  const Rgb WOOD = {0.55, 0.47, 0.36};
  const double cx = -2, cz = -0.5;  // artworks.ts:198
  const int n = 24;
  auto ring = [&](int k, double sc) -> std::array<double, 2> {
    return {jsCos(((double)k / n) * kPi * 2) * 0.85 * sc, jsSin(((double)k / n) * kPi * 2) * 0.55 * sc};
  };
  for (int k = 0; k < n; k++) {  // artworks.ts:201
    const auto ab = ring(k, 1), cd = ring(k + 1, 1);
    const double ax = ab[0], ay = ab[1], bx = cd[0], by = cd[1];
    const auto ij = ring(k, 0.94), kl = ring(k + 1, 0.94);
    const double ix = ij[0], iy = ij[1], jx = kl[0], jy = kl[1];
    auto P = [&](double x, double y, double z) -> V3 { return {cx + x, 0.55 + y, cz + z}; };
    const double nx = (ax + bx) / 2 / 0.85, ny = (ay + by) / 2 / 0.55, l = jsHypot({nx, ny});
    out.quad({{P(ax, ay, -1.2), P(bx, by, -1.2), P(bx, by, 1.2), P(ax, ay, 1.2)}}, {nx / l, ny / l, 0}, UVQ, STEEL, mirror);  // artworks.ts:206
    out.quad({{P(jx, jy, -1.2), P(ix, iy, -1.2), P(ix, iy, 1.2), P(jx, jy, 1.2)}}, {-nx / l, -ny / l, 0}, UVQ, shade(STEEL, 0.8), metal);
    for (double z : {-1.2, 1.2}) out.quad({{P(ax, ay, z), P(bx, by, z), P(jx, jy, z), P(ix, iy, z)}}, {0, 0, jsSign(z)}, UVQ, STEEL, metal);  // artworks.ts:208
  }
  // artworks.ts:211 a pipe through points: straight runs between them, rounded by a Catmull-Rom pass
  auto pipe = [&](const std::vector<V3>& pts, bool closed) {
    const int m = (int)pts.size();
    auto get = [&](int i) -> V3 { return pts[closed ? ((i % m) + m) % m : std::max(0, std::min(m - 1, i))]; };
    const int seg = closed ? m : m - 1;
    std::optional<V3> prev;
    for (int i = 0; i < seg; i++) {  // artworks.ts:216
      const V3 p0 = get(i - 1), p1 = get(i), p2 = get(i + 1), p3 = get(i + 2);
      for (int s = 0; s <= 6; s++) {
        const double t = s / 6.0, t2 = t * t, t3 = t2 * t;
        V3 q;
        for (int c = 0; c < 3; c++) q[c] = 0.5 * (2 * p1[c] + (-p0[c] + p2[c]) * t + (2 * p0[c] - 5 * p1[c] + 4 * p2[c] - p3[c]) * t2 + (-p0[c] + 3 * p1[c] - 3 * p2[c] + p3[c]) * t3);  // artworks.ts:220
        if (prev) beam(out, *prev, q, 0.06, STEEL);
        prev = q;
      }
    }
  };
  const double g = 0.07;  // artworks.ts:226
  pipe({{-2, g, 0.9}, {-4.5, g, 1.8}, {-7.5, g, 1.6}, {-8.5, g, 3.2}, {-6, g, 4.6}, {-2, g, 4.8}, {1.5, g, 4.4},
        {2.6, g, 3.4}, {1.4, g, 2.4}, {0.2, g, 3.2}, {1.2, g, 4.4}, {3.2, g, 4.9}, {4.4, g, 4.2}}, false);  // artworks.ts:228
  const double y = 0.95;  // artworks.ts:231
  const std::vector<V3> loopA = {{1, y, -1.2}, {3, y, -2.6}, {5.5, y, -2.4}, {6.2, y, -1}, {4.6, y, 0.2}, {2, y, 0.4}};
  const std::vector<V3> loopB = {{6.2, y, -1}, {8.5, y, -2.2}, {10.5, y, -1.6}, {11, y, 0.2}, {9, y, 0.9}, {6.4, y, 0.6}};
  pipe(loopA, true);
  pipe({{1.2, y + 0.25, -0.9}, {3.2, y + 0.25, -2.2}, {5.4, y + 0.25, -2.0}, {5.9, y + 0.25, -1}, {4.5, y + 0.25, -0.1}, {2.2, y + 0.25, 0}}, true);
  pipe(loopB, false);
  prism(out, 11.6, 0.6, 0, 1.3, 0.35, 16, STEEL, mirror, 0.75, true);  // artworks.ts:238
  const std::vector<V3> horses = {{1.8, -1.6, 0.6}, {4.6, -2.5, 0}, {6, -0.2, 1.2}, {3, 0.4, 0}, {8.6, -2, 0.3}, {10.8, -0.6, 1.4}, {8.4, 0.8, 0}};
  for (const V3& xza : horses) {  // artworks.ts:240
    const double x = xza[0], z = xza[1], a = xza[2];
    const double ca = jsCos(a), sa = jsSin(a);
    const double L = 0.55, top = y - 0.08;
    auto P = [&](double u, double v, double h) -> V3 { return {x + ca * u - sa * v, h, z + sa * u + ca * v}; };
    beam(out, P(-L, 0, top), P(L, 0, top), 0.05, WOOD);
    for (double u : {-L + 0.1, L - 0.1}) for (double v : {-0.3, 0.3}) beam(out, P(u, 0, top), P(u * 1.15, v, 0), 0.03, WOOD);
  }
}

// artworks.ts:256
inline void tierraDeMexico(MeshBuilder& out, const Fit&) {
  const double mirror = surfaceTag("mirror");
  const Rgb STEEL = {0.72, 0.74, 0.77};
  using Pt = std::optional<V3>;
  auto sheet = [&](const std::function<Pt(double, double)>& point, int nu, int nv, const Rgb& c) {  // artworks.ts:260
    for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) {
      const Pt a = point((double)i / nu, (double)j / nv), b = point((double)(i + 1) / nu, (double)j / nv);
      const Pt d = point((double)(i + 1) / nu, (double)(j + 1) / nv), e = point((double)i / nu, (double)(j + 1) / nv);
      if (!a || !b || !d || !e) continue;
      const double ux = (*b)[0] - (*a)[0], uy = (*b)[1] - (*a)[1], uz = (*b)[2] - (*a)[2];
      const double vx = (*e)[0] - (*a)[0], vy = (*e)[1] - (*a)[1], vz = (*e)[2] - (*a)[2];
      double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
      const double l = jsOr1(jsHypot({nx, ny, nz}));
      nx /= l; ny /= l; nz /= l;
      out.quad({{*a, *b, *d, *e}}, {nx, ny, nz}, UVQ, c, mirror);  // artworks.ts:269
      out.quad({{*e, *d, *b, *a}}, {-nx, -ny, -nz}, UVQ, shade(c, 0.85), mirror);
    }
  };
  const double H0 = 7.2, H1 = 8.0;  // artworks.ts:274
  auto gash = [&](double v, double y) -> bool {
    if (y < 1.4) return false;
    const double w = 0.05 + 0.06 * ((y - 1.4) / 6.6) + 0.025 * jsSin(y * 7.3) + 0.02 * jsSin(y * 17.1);
    return std::abs(v - 0.5 - 0.03 * jsSin(y * 3.1)) < w;
  };
  sheet([&](double u, double v) -> Pt {  // artworks.ts:280
    const double a = u * kPi * 2;
    const double top = H0 + (H1 - H0) * (0.5 + 0.5 * jsCos(a));
    const double y = v * top;
    if (gash(u, y)) return std::nullopt;
    return V3{jsCos(a) * 0.55, y, jsSin(a) * 0.55};
  }, 48, 32, STEEL);
  sheet([&](double u, double v) -> Pt {  // artworks.ts:290
    const double a = -1.55 + u * 3.3;
    const double top = 8.8 - 1.4 * u;
    const double y = v * top;
    const double edge = std::max(0.0, (u - 0.75) / 0.25);
    const double foot = std::max(0.0, 1 - y / 3);
    const double r = 0.78 + 0.25 * edge * edge * (0.4 + foot) + 0.04 * jsSin(y * 1.3);
    const double lean = 0.03 * y;
    const double twist = 0.5 * edge * foot * foot;
    return V3{jsCos(a + twist) * r + lean, y, jsSin(a + twist) * r};
  }, 40, 32, shade(STEEL, 1.08));
  prism(out, 0, 0, 0, 0.25, 2.4, 20, {0.42, 0.36, 0.3}, surfaceTag("rock"));  // artworks.ts:302
  prism(out, 0, 0, 0.25, 0.4, 2.3, 20, {0.4, 0.5, 0.26}, surfaceTag("foliage"), 2.1);
}

// artworks.ts:312
inline void rougemontEspaces(MeshBuilder& out, const Fit&) {
  const double paint = surfaceTag("stucco");
  const Rgb B = {0.15, 0.42, 0.78}, R = {0.85, 0.2, 0.15}, O = {0.92, 0.48, 0.15}, G = {0.1, 0.5, 0.35};
  const Rgb W = {0.94, 0.94, 0.92}, K = {0.1, 0.1, 0.12};
  box(out, 0, 0.12, 0, 4.6, 0.12, 0.8, {0.66, 0.65, 0.62}, surfaceTag("concrete"));  // artworks.ts:316
  const double y0 = 0.24;
  struct Pole { double x, z; std::vector<std::pair<Rgb, double>> bands; };
  const std::vector<Pole> poles = {  // artworks.ts:319
    {-4.1, 0.1, {{K, 0.2}, {W, 0.2}, {R, 0.08}, {B, 0.06}, {W, 0.35}, {G, 0.2}, {W, 0.08}, {B, 1.4}, {R, 0.25}, {O, 0.5}, {G, 0.08}, {W, 0.25}, {B, 0.5}}},
    {-3.2, -0.1, {{B, 0.2}, {W, 0.4}, {K, 0.08}, {W, 0.15}, {O, 1.4}, {G, 0.2}, {W, 0.08}, {B, 0.5}, {W, 0.08}, {K, 0.08}, {R, 0.35}}},
    {-1.6, 0.0, {{W, 0.35}, {B, 1.1}, {K, 0.4}, {O, 0.55}, {W, 0.25}, {R, 1.1}, {W, 0.08}, {K, 0.4}, {O, 0.1}, {G, 0.3}}},
    {-0.75, 0.15, {{W, 0.25}, {B, 0.4}, {G, 0.06}, {K, 0.2}, {W, 0.2}, {R, 1.6}, {B, 0.15}, {W, 0.08}, {B, 0.12}, {W, 0.2}, {O, 0.25}, {K, 0.15}}},
  };
  for (const Pole& pl : poles) {  // artworks.ts:325
    double y = y0;
    for (const auto& ch : pl.bands) { prism(out, pl.x, pl.z, y, y + ch.second, 0.11, 12, ch.first, paint, 0.11, false); y += ch.second; }
    prism(out, pl.x, pl.z, y - 0.01, y, 0.11, 12, pl.bands.back().first, paint);
  }
  struct Drum { double x, z, h; std::array<Rgb, 4> cs; };
  const std::vector<Drum> drums = {  // artworks.ts:331
    {-2.5, 0.25, 0.65, {W, O, B, B}}, {0.6, 0.1, 1.15, {R, K, G, W}}, {3.0, 0.15, 1.45, {O, B, W, R}}, {4.0, -0.05, 2.15, {K, O, B, W}},
  };
  const double r = 0.24;
  const int n = 16, rows = 6;
  for (const Drum& d : drums) {  // artworks.ts:335
    const double x = d.x, z = d.z, h = d.h;
    for (int i = 0; i < n; i++) for (int j = 0; j < rows; j++) {
      const double a0 = ((double)i / n) * kPi * 2, a1 = ((double)(i + 1) / n) * kPi * 2;
      const double ya = y0 + ((double)j / rows) * h, yb = y0 + ((double)(j + 1) / rows) * h;
      const int k = (int)std::floor(std::fmod(((double)i / n) * 4 + ((double)j / rows) * 1.6 + 4, 4.0));  // artworks.ts:340
      const double am = (a0 + a1) / 2;
      out.quad({{{x + jsSin(a0) * r, ya, z + jsCos(a0) * r}, {x + jsSin(a1) * r, ya, z + jsCos(a1) * r},
                 {x + jsSin(a1) * r, yb, z + jsCos(a1) * r}, {x + jsSin(a0) * r, yb, z + jsCos(a0) * r}}}, {jsSin(am), 0, jsCos(am)}, UVQ, d.cs[k], paint);
    }
    prism(out, x, z, y0 + h - 0.01, y0 + h, r, n, K, paint);  // artworks.ts:345
  }
}

// artworks.ts:354
inline void globeSymbolique(MeshBuilder& out, const Fit&) {
  const Rgb STEEL = {0.82, 0.84, 0.86};
  const double R = 5, cy = R - 0.25;
  const int merid = 40, par = 20;
  auto P = [&](double lat, double lon) -> V3 { return {jsCos(lat) * jsCos(lon) * R, cy + jsSin(lat) * R, jsCos(lat) * jsSin(lon) * R}; };
  const double sinBot = -cy / R;  // artworks.ts:359
  const double latMin = avatarkit::jsAsin(std::max(-1.0, sinBot));
  for (int i = 0; i < merid; i++) {  // artworks.ts:361
    const double lon = ((double)i / merid) * kPi * 2;
    for (int j = 0; j < par; j++) {
      const double la0 = latMin + ((double)j / par) * (kPi / 2 - latMin);
      const double la1 = latMin + ((double)(j + 1) / par) * (kPi / 2 - latMin);
      beam(out, P(la0, lon), P(la1, lon), 0.035, STEEL);
    }
  }
  for (int j = 0; j <= par; j++) {  // artworks.ts:369
    const double lat = -kPi / 2 + ((j + 0.5) / (par + 1)) * kPi;
    if (lat < latMin) continue;
    for (int i = 0; i < merid; i++) beam(out, P(lat, ((double)i / merid) * kPi * 2), P(lat, ((double)(i + 1) / merid) * kPi * 2), 0.03, STEEL);
  }
  const double rr = jsCos(latMin) * R;  // artworks.ts:375
  prism(out, 0, 0, 0, 0.15, rr + 0.3, 32, {0.6, 0.6, 0.6}, surfaceTag("concrete"));
}

// artworks.ts:387
inline constexpr double SPHERADE_TABLE_Y = 0.62, SPHERADE_TABLE_R = 2.05;
// artworks.ts:388
inline void spherades(MeshBuilder& out, const Fit& fit, const std::vector<std::array<double, 2>>& balls) {
  const double mirror = surfaceTag("mirror");
  const double granite = surfaceTag("granite");
  const Rgb STONE = {0.26, 0.26, 0.28};
  const Rgb WATER = {0.22, 0.32, 0.3};
  const Rgb STEEL = {0.8, 0.82, 0.85};
  const double hx = (fit.hx == 0 || std::isnan(fit.hx)) ? 2.9 : fit.hx;  // artworks.ts:394 fit.hx || 2.9
  const double hz = (fit.hz == 0 || std::isnan(fit.hz)) ? 2.6 : fit.hz;
  const double k = 0.3, h = 0.3;  // artworks.ts:396
  const Rgb KERB = {0.62, 0.6, 0.56};
  box(out, 0, h / 2, -hz + k / 2, hx, h / 2, k / 2, KERB, granite);  // artworks.ts:398
  box(out, 0, h / 2, hz - k / 2, hx, h / 2, k / 2, KERB, granite);
  box(out, -hx + k / 2, h / 2, 0, k / 2, h / 2, hz - k, KERB, granite);
  box(out, hx - k / 2, h / 2, 0, k / 2, h / 2, hz - k, KERB, granite);
  box(out, 0, 0.1, 0, hx - k, 0.1, hz - k, WATER, surfaceTag("glass"));  // artworks.ts:402
  const double y = SPHERADE_TABLE_Y, r = SPHERADE_TABLE_R;  // artworks.ts:404
  prism(out, 0, 0, 0, y - 0.1, r * 0.8, 8, STONE, granite, r * 0.8, true);
  prism(out, 0, 0, y - 0.1, y, r, 8, STEEL, mirror, r, true);
  prism(out, 0, 0, y, y + 0.01, r - 0.06, 8, {0.2, 0.24, 0.24}, surfaceTag("glass"), r - 0.06, true);
  const double R = 0.45;  // artworks.ts:409
  for (const auto& xz : balls) {  // artworks.ts:410
    const double x = xz[0], z = xz[1];
    const double cy = y + 0.12 + R;
    prism(out, x, z, y, y + 0.14, 0.04, 6, STEEL, mirror);
    const int bands = 12;
    for (int j = 0; j < bands; j++) {  // artworks.ts:414
      const double a0 = -kPi / 2 + ((double)j / bands) * kPi, a1 = -kPi / 2 + ((double)(j + 1) / bands) * kPi;
      const double g = j >= bands / 2 ? 1.02 : 1;
      prism(out, x, z, cy + jsSin(a0) * R, cy + jsSin(a1) * R, std::max(0.01, jsCos(a0) * R * g), 18, STEEL, mirror, std::max(0.01, jsCos(a1) * R * g), false);
    }
    prism(out, x, z, cy - 0.015, cy + 0.015, R * 1.035, 18, {0.45, 0.47, 0.5}, mirror);  // artworks.ts:420
  }
}

// artworks.ts:425
inline void spheradesWest(MeshBuilder& out, const Fit& fit) {
  spherades(out, fit, {{-1.25, -0.75}, {-0.42, -0.85}, {0.42, -0.8}, {1.25, -0.7}, {-1.45, 0.05}, {-0.62, 0.0}, {0.22, 0.05}, {1.05, 0.08},
                       {-0.95, 0.85}, {-0.12, 0.88}, {0.72, 0.85}, {1.5, 0.75}});
}
// artworks.ts:429
inline void spheradesEast(MeshBuilder& out, const Fit& fit) {
  spherades(out, fit, {{-1.3, -0.7}, {-0.45, -0.82}, {0.4, -0.85}, {1.22, -0.72}, {-1.05, 0.1}, {-0.2, 0.02}, {0.65, 0.05}, {1.5, 0.1},
                       {-1.4, 0.85}, {-0.55, 0.9}, {0.3, 0.88}, {1.1, 0.82}});
}

}  // namespace bugs_artworks
}  // namespace geo
