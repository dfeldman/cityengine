// lmT30: paris/venues/cent-quatre.ts. Line-by-line; `// cent-quatre.ts:N` tags. signText is a documented no-op (out.signs side channel).
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "paris_venues_bowl.hpp"
#include "paris_minor_sculpt.hpp"
#include "models.hpp"
#include "kit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt30 {
namespace cq_ts {
namespace B = ::geo::bowl_ts;
using ::geo::minor_sculpt::Relief;
inline const Rgb STONE = {0.82, 0.77, 0.65};  // :31
inline const Rgb STONE_DK = {0.7, 0.65, 0.54};
inline const Rgb BRICK = {0.6, 0.27, 0.19};
inline const Rgb GLASS = {0.5, 0.62, 0.66};
inline const Rgb GLASS2 = {0.42, 0.54, 0.6};
inline const Rgb DARK = {0.13, 0.15, 0.17};
inline const Rgb IRON = {0.26, 0.3, 0.32};
inline const Rgb SLATE = {0.38, 0.4, 0.44};
inline const Rgb ZINC = {0.55, 0.56, 0.56};
inline const Rgb PAVE = {0.66, 0.64, 0.6};
inline double cqClamp(double v, double lo, double hi) { return jsMin(jsMax(v, lo), hi); }  // shell.ts:14
inline void signText(MeshBuilder&, const char*, double, double, double, double, const Rgb&, double) {}  // parts.ts signText: no-op

// :43 a gable-roofed hall of glass
inline void glassHall(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, double bay, double glass, double metal) {
  const double zm = (z0 + z1) / 2;
  const double n = jsMax(2, jsRound((x1 - x0) / bay));
  for (int i = 0; i < n; i++) {
    const double a = x0 + ((x1 - x0) * i) / n;
    const double b = x0 + ((x1 - x0) * (i + 1)) / n;
    const double zs[2] = {z0, z1};
    const double ss[2] = {-1, 1};
    for (int k = 0; k < 2; k++) {
      B::quadN(out, {{{a, y0, zs[k]}, {b, y0, zs[k]}, {b, y1, zm}, {a, y1, zm}}}, {0, 0.8, ss[k]}, i % 2 ? GLASS : GLASS2, glass);
    }
  }
  for (int i = 0; i <= n; i++) {
    const double x = x0 + ((x1 - x0) * i) / n;
    for (double z : {z0, z1}) strut(out, {x, y0, z}, {x, y1 + 0.1, zm}, 0.5, 0.5, IRON, metal, false);
  }
  // :56
  for (double f : {0.33, 0.66}) {
    for (double z : {z0, z1}) {
      const double y = y0 + (y1 - y0) * f;
      const double zz = z + (zm - z) * f;
      strut(out, {x0, y + 0.1, zz}, {x1, y + 0.1, zz}, 0.24, 0.24, IRON, metal, false);
    }
  }
  box(out, (x0 + x1) / 2, y1 + 0.2, zm, (x1 - x0) / 2, 0.3, 0.8, IRON, metal);
}

// :66 the hall's end wall
inline void gable(MeshBuilder& out, double x, double s, double z0, double z1, double g, double y0, double y1, double stone, double brick, double glass, double metal) {
  const double zm = (z0 + z1) / 2;
  const double hw = (z1 - z0) / 2;
  const V3 n = {s, 0, 0};
  B::quadN(out, {{{x, g, z0}, {x, g, z1}, {x, y0, z1}, {x, y0, z0}}}, n, STONE, stone);
  B::quadN(out, {{{x, y0, z0}, {x, y0, z1}, {x, y1, zm}, {x, y1, zm}}}, n, STONE, stone);
  auto off = [&](double o) -> double { return x + s * o; };
  // :73
  for (double e : {z0, z1}) strut(out, {off(0.3), y0, e}, {off(0.3), y1 + 0.3, zm}, 1.1, 0.9, STONE_DK, stone, false);
  for (double yy : {g + 4, g + 8, g + 12}) {
    const double ab[2][2] = {{z0, zm - hw * 0.5}, {zm + hw * 0.5, z1}};
    for (int k = 0; k < 2; k++) { const double a = ab[k][0], b = ab[k][1]; box(out, off(0.1), yy, (a + b) / 2, 0.1, 0.45, std::fabs(b - a) / 2, BRICK, brick); }
  }
  // :78
  const double w = hw * 0.48;
  const double top = y0 - 2;
  box(out, off(0.1), (g + 0.2 + top) / 2, zm, 0.08, (top - g - 0.2) / 2, w, GLASS2, glass);
  const int m = 12;
  for (int i = 0; i < m; i++) {
    const double a0 = ((double)i / m) * M_PI;
    const double a1 = ((double)(i + 1) / m) * M_PI;
    B::quadN(out, {{{off(0.1), top, zm}, {off(0.1), top + jsSin(a0) * w, zm + jsCos(a0) * w}, {off(0.1), top + jsSin(a1) * w, zm + jsCos(a1) * w}, {off(0.1), top + jsSin(a1) * w, zm + jsCos(a1) * w}}}, n, GLASS2, glass);
    strut(out, {off(0.2), top + jsSin(a0) * (w + 0.5), zm + jsCos(a0) * (w + 0.5)}, {off(0.2), top + jsSin(a1) * (w + 0.5), zm + jsCos(a1) * (w + 0.5)}, 0.7, 0.7, BRICK, brick, false);
    strut(out, {off(0.18), top, zm}, {off(0.18), top + jsSin(a0) * w, zm + jsCos(a0) * w}, 0.14, 0.14, IRON, metal, false);
  }
  for (int i = 0; i <= 6; i++) box(out, off(0.18), (g + top) / 2, zm - w + (2 * w * i) / 6, 0.05, (top - g) / 2, 0.08, IRON, metal);
  // :88 the two oculi
  for (double d : {-1.0, 1.0}) {
    const double zc = zm + d * hw * 0.68;
    const double yc = y0 - 2;
    for (int i = 0; i < 12; i++) {
      const double a0 = ((double)i / 12) * M_PI * 2;
      const double a1 = ((double)(i + 1) / 12) * M_PI * 2;
      auto ring = [&](double r, const Rgb& c, double o, double tag) {
        B::quadN(out, {{{off(o), yc, zc}, {off(o), yc + jsSin(a0) * r, zc + jsCos(a0) * r}, {off(o), yc + jsSin(a1) * r, zc + jsCos(a1) * r}, {off(o), yc + jsSin(a1) * r, zc + jsCos(a1) * r}}}, n, c, tag);
      };
      ring(2, BRICK, 0.08, brick);
      ring(1.4, GLASS2, 0.14, glass);
    }
  }
}

// :107 the middle of the Rue d'Aubervilliers front
inline void frontispiece(MeshBuilder& q, double g, double stone, double dark) {
  const Rgb P = {0.84, 0.79, 0.66}, T = {0.9, 0.86, 0.74}, D = {0.72, 0.67, 0.55};
  auto quad = [&](double a, double b, double y0, double y1, double d, const Rgb& c, double tag) {
    q.quad({{{a, y0, -d}, {b, y0, -d}, {b, y1, -d}, {a, y1, -d}}}, {0, 0, -1}, UVQ, c, tag);
  };
  auto quadS = [&](double a, double b, double y0, double y1, double d, const Rgb& c) { quad(a, b, y0, y1, d, c, stone); };
  const double R = 4.3, spring = g + 5.4;
  const double crown = g + 7.8;
  auto arc = [&](double t) -> double { return spring + (crown - spring) * std::sqrt(jsMax(0, 1 - (t * t) / (R * R))); };
  // :115
  quadS(-13, -R, 0, g + 16, 0.12, P);
  quadS(R, 13, 0, g + 16, 0.12, P);
  const int n = 12;
  for (int i = 0; i < n; i++) {
    const double t0 = -R + (2 * R * i) / n, t1 = -R + (2 * R * (i + 1)) / n;
    q.quad({{{t0, arc(t0), -0.12}, {t1, arc(t1), -0.12}, {t1, g + 16, -0.12}, {t0, g + 16, -0.12}}}, {0, 0, -1}, UVQ, P, stone);
    q.quad({{{t0, g, -0.04}, {t1, g, -0.04}, {t1, arc(t1), -0.04}, {t0, arc(t0), -0.04}}}, {0, 0, -1}, UVQ, {0.1, 0.11, 0.12}, dark);
    const double a0 = arc(t0), a1 = arc(t1);
    q.quad({{{t0, a0, -0.28}, {t1, a1, -0.28}, {t1 * 1.09, a1 + 0.45, -0.28}, {t0 * 1.09, a0 + 0.45, -0.28}}}, {0, 0.1, -1}, UVQ, i % 2 ? T : D, stone);
    q.quad({{{t0, a0, -0.12}, {t1, a1, -0.12}, {t1, a1, -0.28}, {t0, a0, -0.28}}}, {0, -1, 0}, UVQ, D, stone);
  }
  for (int i = 0; i <= 10; i++) { const double t = -R + (2 * R * i) / 10; block(q, t - 0.04, t + 0.04, -0.1, -0.04, g, jsMin(g + 3.2, arc(t)), {0.16, 0.17, 0.17}); }
  // :129
  for (double s : {-1.0, 1.0}) {
    const double a = s < 0 ? -9 : R, b = s < 0 ? -R : 9;
    block(q, a, b, -0.34, -0.1, 0, spring, T);
    for (double y = g + 0.75; y < spring - 0.1; y += 0.75) block(q, a - 0.02, b + 0.02, -0.36, -0.32, y - 0.05, y + 0.05, D);
    const double c = s * 6.7;
    block(q, c - 1.05, c + 1.05, -0.38, -0.3, g + 2.7, g + 4.4, D);
    block(q, c - 0.85, c + 0.85, -0.4, -0.34, g + 2.9, g + 4.2, T);
    q.quad({{{c - 0.8, g, -0.36}, {c + 0.8, g, -0.36}, {c + 0.8, g + 2.2, -0.36}, {c - 0.8, g + 2.2, -0.36}}}, {0, 0, -1}, UVQ, {0.14, 0.15, 0.16}, dark);
    block(q, s < 0 ? -13.2 : R, s < 0 ? -R : 13.2, -0.5, -0.1, spring - 0.05, spring + 0.3, T);
    // :142 the great scroll
    Relief r(q, s * 6.6, spring + 0.3, -0.13, P, 0.5, s > 0);
    const int m = 10;
    for (int i = 0; i < m; i++) {
      const double u0 = ((double)i / m) * M_PI, u1 = ((double)(i + 1) / m) * M_PI;
      auto X = [&](double u, double rr) -> V3 { return {-jsCos(u) * rr * 1.25 - 0.0, jsSin(u) * rr, 0.26}; };
      r.face(X(u0, 2.05), X(u1, 2.05), X(u1, 1.65), X(u0, 1.65), {0, 0.2, 1}, T);
      r.face({X(u0, 1.65)[0], X(u0, 1.65)[1], 0.02}, {X(u1, 1.65)[0], X(u1, 1.65)[1], 0.02}, {0, 0.04, 0.02}, {0, 0.04, 0.02}, {0, 0, 1}, P);
    }
    r.disc({1.75, 0.95, 0.04}, 1.02, 0.42, 12);
    r.disc({1.75, 0.95, 0.42}, 0.5, 0.14, 8);
    // :153 the corbels
    for (double d : {-0.42, 0.42}) {
      const double t = s * 5.9 + d;
      block(q, t - 0.22, t + 0.22, -0.92, -0.1, g + 7.4, g + 9.6, T);
      block(q, t - 0.28, t + 0.28, -1.02, -0.1, g + 9.2, g + 9.7, T);
      block(q, t - 0.28, t + 0.28, -0.72, -0.1, g + 7.05, g + 7.45, D);
    }
  }
  // :160
  block(q, -5.4, 5.4, -0.24, -0.1, crown + 0.0, g + 9.7, T);
  // :162 the balcony
  block(q, -6.5, 6.5, -1.45, -0.1, g + 9.7, g + 10.1, T);
  for (int i = 0; i <= 18; i++) {
    const double t = -6.3 + (12.6 * i) / 18;
    block(q, t - 0.15, t + 0.15, -1.25, -0.2, g + 9.5, g + 9.7, D);
  }
  block(q, -6.5, 6.5, -1.4, -1.15, g + 10.1, g + 11.2, P);
  block(q, -6.65, 6.65, -1.5, -1.1, g + 11.2, g + 11.42, T);
  for (int i = 0; i < 9; i++) {
    const double t = -5.8 + (11.6 * (i + 0.5)) / 9;
    block(q, t - 0.5, t + 0.5, -1.44, -1.38, g + 10.25, g + 11.05, D);
    block(q, t - 0.36, t + 0.36, -1.47, -1.42, g + 10.37, g + 10.93, T);
  }
  // :173
  const double y0 = g + 10.2, y1 = g + 15.2;
  for (double t : {-5.05, 5.05}) block(q, t - 0.62, t + 0.62, -0.32, -0.1, y0, y1, T);
  for (int i = -1; i <= 1; i++) {
    const double t = i * 2.7;
    quadS(t - 1.14, t + 1.14, g + 11.4, g + 14.6, 0.15, D);
    q.quad({{{t - 0.92, g + 11.55, -0.17}, {t + 0.92, g + 11.55, -0.17}, {t + 0.92, g + 14.4, -0.17}, {t - 0.92, g + 14.4, -0.17}}}, {0, 0, -1}, UVQ, {0.12, 0.15, 0.17}, dark);
    block(q, t - 0.05, t + 0.05, -0.2, -0.17, g + 11.55, g + 14.4, T);
    block(q, t - 0.92, t + 0.92, -0.2, -0.17, g + 13.2, g + 13.3, T);
  }
  // :181 the wings
  for (double s : {-1.0, 1.0}) {
    const double t = s * 9.8;
    auto dk = [&](double a, double b, double ya, double yb, double d) { q.quad({{{a, ya, -d}, {b, ya, -d}, {b, yb, -d}, {a, yb, -d}}}, {0, 0, -1}, UVQ, {0.12, 0.15, 0.17}, dark); };
    quadS(t - 1.3, t + 1.3, g + 6.7, g + 10.2, 0.15, D);
    dk(t - 1.05, t + 1.05, g + 6.85, g + 10, 0.17);
    block(q, t - 1.4, t + 1.4, -0.4, -0.1, g + 6.5, g + 6.72, T);
    quadS(t - 1.3, t + 1.3, g + 11.6, g + 15, 0.15, D);
    dk(t - 1.05, t + 1.05, g + 11.75, g + 14.8, 0.17);
    block(q, t - 1.35, t + 1.35, -0.4, -0.1, g + 11.4, g + 11.6, T);
    block(q, t - 1.4, t + 1.4, -0.34, -0.1, g + 15.03, g + 15.3, T);
    for (double y = g + 6; y < g + 15.5; y += 1.1) {
      block(q, s * 12.1 - 0.9, s * 12.1 + 0.9, -0.2, -0.1, y, y + 0.55, T);
      block(q, s * 12.4 - 0.6, s * 12.4 + 0.6, -0.2, -0.1, y + 0.55, y + 1.1, D);
    }
  }
  // :196 the dentilled cornice
  block(q, -13.4, 13.4, -0.9, -0.1, g + 15.6, g + 16.15, T);
  block(q, -13.4, 13.4, -0.55, -0.1, g + 15.35, g + 15.6, D);
  for (int i = 0; i <= 48; i++) {
    const double t = -13 + (26.0 * i) / 48;
    block(q, t - 0.14, t + 0.14, -0.76, -0.5, g + 15.28, g + 15.6, T);
  }
  for (double t : {-5.05, 5.05}) block(q, t - 0.82, t + 0.82, -1.1, -0.1, g + 15.5, g + 16.2, T);
  // :204 the crown
  block(q, -6, 6, -0.6, 0.4, g + 16.15, g + 17.05, P);
  block(q, -6.2, 6.2, -0.7, 0.4, g + 17.05, g + 17.25, T);
  for (double s : {-1.0, 1.0}) {
    block(q, s * 5.5 - 0.5, s * 5.5 + 0.5, -0.75, 0.4, g + 16.15, g + 17.8, T);
    Relief u(q, s * 5.5, g + 17.8, -0.5, P, 0.4);
    u.lump({0, 0.3, 0.1}, 0.32, 0.36, 0.3, 5);
  }
  block(q, -2.6, 2.6, -0.6, 0.4, g + 16.15, g + 19.0, P);
  block(q, -1.5, 1.5, -0.68, -0.58, g + 17.2, g + 18.6, T);
  block(q, -2.8, 2.8, -0.74, 0.5, g + 19.0, g + 19.25, T);
  for (double s : {-1.0, 1.0}) {
    const double t = s * 2.15;
    block(q, t - 0.55, t + 0.55, -0.82, 0.4, g + 16.15, g + 19.25, T);
    Relief c(q, t, g + 19.25, -0.72, P, 0.5);
    c.disc({0, 0.5, 0.1}, 0.72, 0.3, 10);
    block(q, t - 0.72, t + 0.72, -0.8, 0.3, g + 19.25, g + 19.55, D);
  }
  // :221
  block(q, -0.03, 0.03, -0.2, -0.14, g + 19.25, g + 23.5, {0.25, 0.25, 0.25});
}
}  // namespace cq_ts

// :224
inline void centQuatre(MeshBuilder& out, const Fit& fit) {
  using namespace cq_ts;
  const double stone = surfaceTag("ashlar");
  const double brick = surfaceTag("brick");
  const double glass = surfaceTag("glass");
  const double metal = surfaceTag("metal");
  const double conc = surfaceTag("concrete");
  const double hx = cqClamp(fit.hx, 30, 115);
  const double hz = cqClamp(fit.hz, 15, 40);
  const double sx = hx / 111.6;
  const double sz = hz / 36.7;
  const double g = B::groundMid(fit);
  auto S = [&](double x0, double x1, double z0, double z1, double y1, const Rgb& c, double tag) {
    box(out, ((x0 + x1) / 2) * sx, y1 / 2, ((z0 + z1) / 2) * sz, ((x1 - x0) / 2) * sx, y1 / 2, ((z1 - z0) / 2) * sz, c, tag);
  };
  auto S0 = [&](double x0, double x1, double z0, double z1, double y1) { S(x0, x1, z0, z1, y1, STONE, stone); };

  // :237 the paved floor of the courts
  B::quadN(out, {{{-hx, g + 0.05, -hz}, {hx, g + 0.05, -hz}, {hx, g + 0.05, hz}, {-hx, g + 0.05, hz}}}, {0, 1, 0}, PAVE, conc);

  // :240 the long ranges
  const double eaves = g + 13;
  const double flank[2][3] = {{-36.7, -26, -1}, {26, 36.7, 1}};
  for (int fi = 0; fi < 2; fi++) {
    const double z0 = flank[fi][0], z1 = flank[fi][1], face = flank[fi][2];
    S0(-111.6, 111.6, z0, z1, eaves);
    box(out, 0, eaves + 0.2, ((z0 + z1) / 2) * sz, hx, 0.25, ((z1 - z0) / 2) * sz, ZINC, metal);
    const double zf = (face < 0 ? z0 : z1) * sz + face * 0.05;
    const double n = jsRound(hx / 3.4);
    for (int i = 0; i < n; i++) {
      const double x = -hx + ((2 * hx) * (i + 0.5)) / n;
      const double yh[2][2] = {{g + 1.2, 3.6}, {g + 7, 4}};
      for (int k = 0; k < 2; k++) {
        const double y = yh[k][0], h = yh[k][1];
        box(out, x, y + h / 2, zf, 1.3, h / 2, 0.05, DARK, glass);
        box(out, x, y + h + 0.2, zf + face * 0.04, 1.6, 0.26, 0.05, BRICK, brick);
      }
      if (i % 2) box(out, x + hx / n, (g + 12) / 2 + 0.3, zf + face * 0.1, 0.32, 6, 0.1, STONE_DK, stone);
    }
    box(out, 0, g + 6.2, zf + face * 0.08, hx, 0.26, 0.08, BRICK, brick);
    box(out, 0, eaves - 0.5, zf + face * 0.16, hx + 0.2, 0.5, 0.16, STONE_DK, stone);
  }

  // :258 the stone range on each street
  const double rangeTop = g + 17;
  const double rng[2][3] = {{-111.6, -101, -1}, {100, 111.6, 1}};
  for (int ri = 0; ri < 2; ri++) {
    const double x0 = rng[ri][0], x1 = rng[ri][1], face = rng[ri][2];
    S0(x0, x1, -36.7, 36.7, rangeTop);
    const double xc = ((x0 + x1) / 2) * sx;
    roof(out, x0 * sx + 0.4, x1 * sx - 0.4, -hz + 0.4, hz - 0.4, rangeTop + 0.6, 4, ((x1 - x0) / 2) * sx - 1.4, 1.4, SLATE);
    box(out, xc, rangeTop + 0.2, 0, ((x1 - x0) / 2) * sx + 0.4, 0.45, hz + 0.3, STONE_DK, stone);
    const double xf = (face < 0 ? x0 : x1) * sx + face * 0.06;
    const int n = 15;
    for (int f = 0; f < 3; f++) {
      for (int i = 0; i < n; i++) {
        const double z = -hz + ((2 * hz) * (i + 0.5)) / n;
        if (face < 0 ? std::fabs(z) < 13.6 : (std::fabs(z) < 5.5 && f == 0)) continue;
        box(out, xf, g + 2 + f * 4.9 + 1.5, z, 0.05, 1.7, 1, DARK, glass);
      }
    }
    // :269
    if (face < 0) continue;
    box(out, xf + face * 0.04, g + 3, 0, 0.05, 3.6, 4, DARK, glass);
    for (int i = 0; i < 10; i++) {
      const double a0 = ((double)i / 10) * M_PI;
      const double a1 = ((double)(i + 1) / 10) * M_PI;
      auto P = [&](double a, double r) -> V3 { return {xf + face * 0.04, g + 6.6 + jsSin(a) * r, jsCos(a) * r}; };
      B::quadN(out, {{P(a0, 0), P(a0, 4), P(a1, 4), P(a1, 4)}}, {face, 0, 0}, DARK, glass);
      strut(out, P(a0, 4.5), P(a1, 4.5), 0.9, 0.9, STONE_DK, stone, false);
    }
    box(out, xf + face * 0.6, g + 11.4, 0, 0.6, 0.2, 5, STONE_DK, stone);
    box(out, xf + face * 0.1, g + 10.2, 0, 0.1, 0.5, 5.2, STONE, stone);
  }
  // :279 the frontispiece
  MeshBuilder front;
  frontispiece(front, g, stone, glass);
  const double fx = -111.6 * sx - 0.02;
  placed(out, front, M_PI / 2, fx, 0);
  signText(out, "SERVICE MUNICIPAL", fx - 0.28, g + 9.02, 0, 0.42, {0.2, 0.17, 0.13}, -M_PI / 2);
  signText(out, "DES POMPES FUNEBRES DE PARIS", fx - 0.28, g + 8.52, 0, 0.42, {0.2, 0.17, 0.13}, -M_PI / 2);

  // :286 the cross ranges
  S0(-31, -19, -26, -15, eaves);
  S0(-31, -19, 16, 26, eaves);
  S0(87, 100, -26, -22, eaves);
  S0(87, 100, 24, 26, eaves);

  // :292 the halls
  const double Z0 = -26 * sz;
  const double Z1 = 26 * sz;
  const double rid = g + 29;
  glassHall(out, -19 * sx, 87 * sx, Z0, Z1, eaves, rid, 8.8, glass, metal);
  gable(out, 87 * sx, 1, Z0, Z1, g, eaves, rid, stone, brick, glass, metal);
  gable(out, -19 * sx, -1, Z0, Z1, g, eaves, rid, stone, brick, glass, metal);
  const double rid2 = g + 24;
  glassHall(out, -90 * sx, -33 * sx, Z0, Z1, eaves, rid2, 8, glass, metal);
  gable(out, -33 * sx, 1, Z0, Z1, g, eaves, rid2, stone, brick, glass, metal);
  B::quadN(out, {{{-90 * sx, g, Z0}, {-90 * sx, g, Z1}, {-90 * sx, rid2, 0}, {-90 * sx, rid2, 0}}}, {-1, 0, 0}, STONE, stone);
  B::quadN(out, {{{-90 * sx, g, Z0}, {-90 * sx, g, Z1}, {-90 * sx, eaves, Z1}, {-90 * sx, eaves, Z0}}}, {-1, 0, 0}, STONE, stone);
}

}  // namespace lmt30
}  // namespace geo
