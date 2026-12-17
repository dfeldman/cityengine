// lmF7 (f): paris/venues/serres.ts (grandesSerres). Line-by-line; `// serres.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {
namespace lmf4 {
namespace serres_ts {
using bowl_ts::quadN;
using Pr = std::array<double, 2>;
inline const Rgb IRON = {0.13, 0.25, 0.2};  // :24
inline const Rgb PALE = {0.62, 0.72, 0.6};
inline const Rgb PANE = {0.36, 0.33, 0.44};
inline const Rgb WHITE_GL = {0.78, 0.82, 0.8};
inline const Rgb STONE = {0.78, 0.72, 0.6};

// :30
inline void glassWall(MeshBuilder& out, const Pr& a, const Pr& b, double y0, double y1, const Pr& n, const Rgb& pane, const Rgb& frame, double bay,
                      const std::vector<double>& transoms, int heavy = 4) {
  const double gl = surfaceTag("glass");
  const double met = surfaceTag("metal");
  quadN(out, {{{a[0], y0, a[1]}, {b[0], y0, b[1]}, {b[0], y1, b[1]}, {a[0], y1, a[1]}}}, {n[0], 0, n[1]}, pane, gl);
  const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
  const double m = std::max(1.0, jsRound(L / bay));
  for (int i = 0; i <= (int)m; i++) {
    const double f = i / m;
    const double x = a[0] + (b[0] - a[0]) * f + n[0] * 0.08;
    const double z = a[1] + (b[1] - a[1]) * f + n[1] * 0.08;
    const bool big = i % heavy == 0;
    strut(out, {x, y0, z}, {x, y1, z}, big ? 0.3 : 0.1, big ? 0.3 : 0.1, frame, met, false);
  }
  for (const double t : transoms) strut(out, {a[0] + n[0] * 0.1, t, a[1] + n[1] * 0.1}, {b[0] + n[0] * 0.1, t, b[1] + n[1] * 0.1}, 0.14, 0.14, frame, met, false);
}

// :47
inline void rail(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, const Rgb& c) {
  const double met = surfaceTag("metal");
  const Pr pts[4] = {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}};
  for (int i = 0; i < 4; i++) {
    const Pr p = pts[i], q = pts[(i + 1) % 4];
    strut(out, {p[0], y + 1, p[1]}, {q[0], y + 1, q[1]}, 0.06, 0.06, c, met, false);
    const double L = jsHypot({q[0] - p[0], q[1] - p[1]});
    const double m = std::max(1.0, jsRound(L / 1.5));
    for (int k = 0; k < (int)m; k++) {
      const double f = k / m;
      strut(out, {p[0] + (q[0] - p[0]) * f, y, p[1] + (q[1] - p[1]) * f}, {p[0] + (q[0] - p[0]) * f, y + 1, p[1] + (q[1] - p[1]) * f}, 0.05, 0.05, c, met, false);
    }
  }
}

// :63
inline void curvedRoof(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double rise, double inset, const Rgb& c) {
  const int n = 4;
  for (int k = 0; k < n; k++) {
    const double t0 = (double)k / n, t1 = (double)(k + 1) / n;
    const double i0 = inset * (1 - jsCos((t0 * M_PI) / 2)), i1 = inset * (1 - jsCos((t1 * M_PI) / 2));
    const double h0 = rise * jsSin((t0 * M_PI) / 2), h1 = rise * jsSin((t1 * M_PI) / 2);
    roof(out, x0 + i0, x1 - i0, z0 + i0, z1 - i0, y0 + h0, h1 - h0, i1 - i0, i1 - i0, c);
  }
}

// :73
inline void pavilion(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0) {
  const double H = 11.5;
  const double eaves = y0 + H;
  box(out, (x0 + x1) / 2, y0 + 0.4, (z0 + z1) / 2, (x1 - x0) / 2 + 0.2, 0.4, (z1 - z0) / 2 + 0.2, STONE, surfaceTag("ashlar"));
  struct W { Pr a, b, n; };
  const W walls[4] = {{{x0, z0}, {x1, z0}, {0, -1}}, {{x1, z1}, {x0, z1}, {0, 1}}, {{x0, z1}, {x0, z0}, {-1, 0}}, {{x1, z0}, {x1, z1}, {1, 0}}};
  for (const W& w : walls) glassWall(out, w.a, w.b, y0 + 0.8, eaves, w.n, PANE, IRON, 1.15, {y0 + 4.2, y0 + 8.2, eaves - 1.1});
  box(out, (x0 + x1) / 2, eaves + 0.2, (z0 + z1) / 2, (x1 - x0) / 2 + 0.35, 0.3, (z1 - z0) / 2 + 0.35, IRON, surfaceTag("metal"));
  curvedRoof(out, x0 - 0.2, x1 + 0.2, z0 - 0.2, z1 + 0.2, eaves + 0.5, 4.2, 4.2, {0.28, 0.36, 0.36});
  const double tx0 = x0 + 4, tx1 = x1 - 4, tz0 = z0 + 4, tz1 = z1 - 4;
  box(out, (tx0 + tx1) / 2, eaves + 4.7 + 1.0, (tz0 + tz1) / 2, (tx1 - tx0) / 2 - 0.4, 1.0, (tz1 - tz0) / 2 - 0.4, PANE, surfaceTag("glass"));
  box(out, (tx0 + tx1) / 2, eaves + 6.85, (tz0 + tz1) / 2, (tx1 - tx0) / 2 - 0.2, 0.15, (tz1 - tz0) / 2 - 0.2, IRON, surfaceTag("metal"));
  rail(out, tx0 + 0.2, tx1 - 0.2, tz0 + 0.2, tz1 - 0.2, eaves + 7, IRON);
  for (double x = x0; x <= x1 + 0.01; x += (x1 - x0) / 8) {
    for (const Pr& zz : {Pr{z0 - 0.2, tz0}, Pr{z1 + 0.2, tz1}}) {
      const double zA = zz[0], zB = zz[1];
      const double xs = x0 + 4 + ((x - x0) / (x1 - x0)) * (tx1 - tx0);
      strut(out, {x, eaves + 0.55, zA}, {xs, eaves + 4.75, zB}, 0.12, 0.12, IRON, surfaceTag("metal"), false);
    }
  }
}

// :99
inline void grandesSerres(MeshBuilder& out, const Fit& fit) {
  const double ash = surfaceTag("ashlar");
  const double met = surfaceTag("metal");
  const double gl = surfaceTag("glass");
  auto G = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.5; };

  const double tY = std::max(G(-24, -9), G(11, -9)) + 2.4;
  box(out, -10, tY - 2.25, -0.5, 30, 2.25, 10.5, STONE, ash);
  for (const double x : {-38.0, -26.0, -13.0, 1.0, 13.0, 20.0}) box(out, x, tY + 0.55, -11, 0.35, 0.6, 0.35, STONE, ash);
  strut(out, {-39.5, tY + 1.0, -11}, {19.5, tY + 1.0, -11}, 0.1, 0.1, IRON, met, false);
  quadN(out, {{{-11, G(-6, -26) - 0.2, -26}, {-1, G(-6, -26) - 0.2, -26}, {-1, tY, -11}, {-11, tY, -11}}}, {0, 1, -0.2}, {0.72, 0.7, 0.66}, surfaceTag("concrete"));
  for (int k = 0; k < 10; k++) {
    const double top = tY - 0.24 * k;
    const double bot = tY - 4.5;
    box(out, -24, (top + bot) / 2, -11 - 0.32 * k - 0.16, 3, (top - bot) / 2, 0.16, STONE, ash);
  }

  pavilion(out, -34, -14, -7.4, 5.9, tY);
  pavilion(out, 0.8, 21.1, -7.2, 6.1, tY);
  for (const std::array<double, 4>& l : {std::array<double, 4>{-39, -34, -3.4, 5.5}, std::array<double, 4>{21.1, 25.5, -3.2, 5}}) {
    const double x0 = l[0], x1 = l[1], z0 = l[2], z1 = l[3];
    box(out, (x0 + x1) / 2, tY + 2.5, (z0 + z1) / 2, (x1 - x0) / 2, 2.5, (z1 - z0) / 2, PANE, gl);
    box(out, (x0 + x1) / 2, tY + 5.15, (z0 + z1) / 2, (x1 - x0) / 2 + 0.2, 0.15, (z1 - z0) / 2 + 0.2, IRON, met);
  }

  const double wx0 = 25.5, wx1 = 80.3, wz0 = -8, wz1 = 12.2;
  const double wy = G(53, -9) + 0.1;
  const double wE = wy + 10.5;
  box(out, (wx0 + wx1) / 2, wy - 0.2, (wz0 + wz1) / 2, (wx1 - wx0) / 2 + 0.3, 0.7, (wz1 - wz0) / 2 + 0.3, STONE, ash);
  struct W { Pr a, b, n; };
  const W ww[4] = {{{wx0, wz0}, {wx1, wz0}, {0, -1}}, {{wx1, wz1}, {wx0, wz1}, {0, 1}}, {{wx0, wz1}, {wx0, wz0}, {-1, 0}}, {{wx1, wz0}, {wx1, wz1}, {1, 0}}};
  for (const W& w : ww) glassWall(out, w.a, w.b, wy + 0.5, wE, w.n, WHITE_GL, PALE, 1.0, {wy + 3.5, wE - 0.4}, 5);
  box(out, (wx0 + wx1) / 2, wE + 0.3, (wz0 + wz1) / 2, (wx1 - wx0) / 2 + 1.0, 0.3, (wz1 - wz0) / 2 + 1.0, PALE, met);
  for (double x = wx0; x <= wx1 + 0.01; x += (wx1 - wx0) / 18) {
    for (const Pr& zs : {Pr{wz0, -1}, Pr{wz1, 1}}) {
      const double z = zs[0], s = zs[1];
      quadN(out, {{{x, wE - 1.8, z + s * 0.05}, {x, wE, z + s * 0.05}, {x, wE, z + s * 1.0}, {x, wE, z + s * 1.0}}}, {1, 0, 0}, PALE, met);
      strut(out, {x, wE - 1.8, z + s * 0.1}, {x, wE, z + s * 0.95}, 0.18, 0.18, PALE, met, false);
    }
  }
  const double rise = 6.5;
  const double ins = 6.2;
  for (int k = 0; k < 4; k++) {
    const double t0 = k / 4.0, t1 = (k + 1) / 4.0;
    const double i0 = ins * std::pow(jsSin((t0 * M_PI) / 2), 1.4), i1 = ins * std::pow(jsSin((t1 * M_PI) / 2), 1.4);
    const double h0 = rise * t0, h1 = rise * t1;
    roof(out, wx0 - 0.8 + i0, wx1 + 0.8 - i0, wz0 - 0.8 + i0, wz1 + 0.8 - i0, wE + 0.6 + h0, h1 - h0, i1 - i0, i1 - i0, WHITE_GL);
  }
  for (double x = wx0 + ins - 0.8; x <= wx1 - ins + 0.81; x += (wx1 - wx0 - 2 * ins + 1.6) / 22) {
    for (const Pr& zz : {Pr{wz0 - 0.8, wz0 - 0.8 + ins}, Pr{wz1 + 0.8, wz1 + 0.8 - ins}}) {
      const double zA = zz[0], zB = zz[1];
      std::vector<V3> pts;
      for (int k = 0; k <= 4; k++) {
        const double t = k / 4.0;
        pts.push_back({x, wE + 0.65 + rise * t, zA + (zB - zA) * std::pow(jsSin((t * M_PI) / 2), 1.4)});
      }
      for (int k = 0; k < 4; k++) strut(out, pts[k], pts[k + 1], 0.12, 0.12, PALE, met, false);
    }
  }
  const double lz0 = wz0 - 0.8 + ins, lz1 = wz1 + 0.8 - ins;
  const double lY = wE + 0.6 + rise;
  box(out, (wx0 + wx1) / 2, lY + 1.2, (lz0 + lz1) / 2, (wx1 - wx0) / 2 - ins, 1.2, (lz1 - lz0) / 2 - 0.6, WHITE_GL, gl);
  box(out, (wx0 + wx1) / 2, lY + 2.5, (lz0 + lz1) / 2, (wx1 - wx0) / 2 - ins + 0.3, 0.12, (lz1 - lz0) / 2 - 0.3, PALE, met);
  rail(out, wx0 + ins, wx1 - ins, lz0 + 0.6, lz1 - 0.6, lY + 2.6, PALE);
  const double ly0 = wy, lyE = wy + 3.6;
  quadN(out, {{{wx0, ly0, -11.2}, {wx1, ly0, -11.2}, {wx1, lyE, -11.2}, {wx0, lyE, -11.2}}}, {0, 0, -1}, WHITE_GL, gl);
  for (const Pr& xs : {Pr{wx0, -1}, Pr{wx1, 1}}) {
    const double x = xs[0], s = xs[1];
    quadN(out, {{{x, ly0, -11.2}, {x, ly0, wz0}, {x, wy + 6, wz0}, {x, lyE, -11.2}}}, {s, 0, 0}, WHITE_GL, gl);
  }
  quadN(out, {{{wx0, lyE, -11.4}, {wx1, lyE, -11.4}, {wx1, wy + 6, wz0}, {wx0, wy + 6, wz0}}}, {0, 1, -0.6}, {0.5, 0.55, 0.56}, met);
  for (double x = wx0; x <= wx1 + 0.01; x += (wx1 - wx0) / 27) strut(out, {x, ly0, -11.25}, {x, lyE, -11.25}, 0.12, 0.12, PALE, met, false);
  strut(out, {wx0, lyE, -11.3}, {wx1, lyE, -11.3}, 0.2, 0.2, PALE, met, false);
  const double px = (wx0 + wx1) / 2;
  box(out, px, ly0 + 2.4, -12.5, 3, 2.4, 1.4, WHITE_GL, gl);
  quadN(out, {{{px - 3.2, ly0 + 4.8, -13.9}, {px, ly0 + 6.6, -13.9}, {px, ly0 + 6.6, -11.2}, {px - 3.2, ly0 + 4.8, -11.2}}}, {-0.5, 1, 0}, {0.5, 0.55, 0.56}, met);
  quadN(out, {{{px, ly0 + 6.6, -13.9}, {px + 3.2, ly0 + 4.8, -13.9}, {px + 3.2, ly0 + 4.8, -11.2}, {px, ly0 + 6.6, -11.2}}}, {0.5, 1, 0}, {0.5, 0.55, 0.56}, met);
  quadN(out, {{{px - 3, ly0 + 4.8, -13.92}, {px + 3, ly0 + 4.8, -13.92}, {px, ly0 + 6.5, -13.92}, {px, ly0 + 6.5, -13.92}}}, {0, 0, -1}, WHITE_GL, gl);

  const double gx0 = -87.9, gx1 = -39, gz0 = -4, gz1 = 6.8;
  const double gy = G((gx0 + gx1) / 2, gz0) + 0.1;
  const double gH = 7.2;
  box(out, (gx0 + gx1) / 2, gy + gH / 2 - 0.3, gz1 - 0.4, (gx1 - gx0) / 2, gH / 2 + 0.3, 0.4, STONE, ash);
  box(out, (gx0 + gx1) / 2, gy + 0.3, (gz0 + gz1) / 2, (gx1 - gx0) / 2, 0.7, (gz1 - gz0) / 2, STONE, ash);
  const double R = gz1 - 0.8 - gz0;
  auto arcP = [&](double t) -> Pr { return {gz1 - 0.8 - jsCos(t) * R, gy + 1 + jsSin(t) * (gH - 1)}; };
  for (int k = 0; k < 6; k++) {
    const Pr a = arcP(((double)k / 6) * (M_PI / 2));
    const Pr b = arcP(((double)(k + 1) / 6) * (M_PI / 2));
    quadN(out, {{{gx0, a[1], a[0]}, {gx1, a[1], a[0]}, {gx1, b[1], b[0]}, {gx0, b[1], b[0]}}}, {0, jsCos(((k + 0.5) / 6) * (M_PI / 2)) * 0 + 0.6, -1}, {0.66, 0.72, 0.74}, gl);
  }
  for (double x = gx0; x <= gx1 + 0.01; x += (gx1 - gx0) / 16) {
    for (int k = 0; k < 6; k++) {
      const Pr a = arcP(((double)k / 6) * (M_PI / 2));
      const Pr b = arcP(((double)(k + 1) / 6) * (M_PI / 2));
      strut(out, {x, a[1] + 0.08, a[0] - 0.05}, {x, b[1] + 0.08, b[0] - 0.05}, 0.35, 0.12, {0.92, 0.92, 0.9}, met, false);
    }
  }
  for (const double x : {gx0, gx1}) box(out, x, gy + gH / 2, (gz0 + gz1) / 2, 0.3, gH / 2, (gz1 - gz0) / 2, STONE, ash);
  for (const double x : {-44.0, -64.6}) {
    prism(out, x, 7.2, gy, gy + 5, 1.7, 12, STONE, ash);
    prism(out, x, 7.2, gy + 5, gy + 5.8, 1.9, 12, IRON, met, 0.3);
  }
}
}  // namespace serres_ts
}  // namespace lmf4
}  // namespace geo
