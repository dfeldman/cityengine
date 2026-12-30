// landmarks/paris/defense-famous/cnitVault.ts — the CNIT shell (the builder the game's registry uses). `// cnitVault.ts:N`.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace defense_famous {
namespace cnit_ts {
constexpr double PI = 3.141592653589793;
struct P { double x, z; };
inline const double CONCRETE = surfaceTag("concrete");   // cnitVault.ts:24
inline const double GLASS = surfaceTag("glass");
inline const double METAL = surfaceTag("metal");
constexpr P CN_A{-107.7, -93.0}, CN_B{107.7, -93.0}, CN_C{-2.2, 93.9};   // :29
constexpr double CN_H = 46.3;
constexpr double ARCH_H = 41;
constexpr double ARCH_POW = 0.62;
constexpr double CROWN_POW = 1.6;
constexpr int FOLDS = 34;
constexpr double FOLD_AMP = 2.6;
constexpr double FOLD_FADE = 0.85;
constexpr int RINGS = 9;
constexpr double RIM_OUT = 3.0;
constexpr double RIM_DEPTH = 2.2;
constexpr double GLASS_LEAN = 3.5;
constexpr double MULL_EVERY = 2.6;
constexpr double MULL_W = 0.35;
constexpr double MULL_D = 0.9;
constexpr double TRANSOM_EVERY = 4.6;
constexpr double ABUT_R = 9;
constexpr double ABUT_H = 5;
inline const Rgb SHELL = hex("#d9d5ca");   // :49
inline const Rgb RIM = hex("#f2f0ea");
inline const Rgb GLASS_C = hex("#8fa6b3");
inline const Rgb GLASS_LOW = hex("#5d6e78");
inline const Rgb MULL_C = hex("#d6dcdf");
inline const Rgb ABUT_C = hex("#b7b2a6");
inline const Rgb INSIDE_C = hex("#4c565d");

// :61
inline void build(MeshBuilder& q) {
  const P C[3] = {CN_A, CN_B, CN_C};
  const P O{(CN_A.x + CN_B.x + CN_C.x) / 3, (CN_A.z + CN_B.z + CN_C.z) / 3};
  auto face = [&](const std::vector<V3>& pts, const Rgb& col, double tag, bool lit = true, bool up = true) {   // :64
    const V3 a = pts[0], b = pts[1], c = pts[2];
    const V3 u{b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v{c[0] - a[0], c[1] - a[1], c[2] - a[2]};
    V3 n{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
    const double L = jsOr1(jsHypot({n[0], n[1], n[2]})); n = {n[0] / L, n[1] / L, n[2] / L};
    const double cx = (a[0] + b[0] + c[0]) / 3 - O.x, cz = (a[2] + b[2] + c[2]) / 3 - O.z;
    const double outd = up ? n[1] : n[0] * cx + n[2] * cz;
    if (outd < 0) n = {-n[0], -n[1], -n[2]};
    const double t = lit ? 0.7 + 0.22 * n[1] + 0.22 * (n[0] * -0.5 + n[2] * -0.6) : 1;
    q.quad({{pts[0], pts[1], pts[2], pts.size() == 3 ? pts[2] : pts[3]}}, n, UVQ, shade(col, t), tag);
  };
  auto arch = [](double s) { return ARCH_H * std::pow(std::max(0.0, jsSin(PI * s)), ARCH_POW); };   // :77

  for (int e = 0; e < 3; e++) {
    const P a = C[e], b = C[(e + 1) % 3];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    double nx = tz, nz = -tx;
    const double mx = (a.x + b.x) / 2 - O.x, mz = (a.z + b.z) / 2 - O.z;
    if (nx * mx + nz * mz < 0) { nx = -nx; nz = -nz; }
    auto edge = [&](double s, double d = 0) -> P { return {a.x + (b.x - a.x) * s + nx * d, a.z + (b.z - a.z) * s + nz * d}; };   // :86
    auto shellPt = [&](int i, int r) -> V3 {   // :89
      const double s = double(i) / FOLDS;
      const double t = double(r) / RINGS;
      const P rim = edge(s, RIM_OUT * jsSin(PI * s));
      const double x = rim.x + (O.x - rim.x) * t, z = rim.z + (O.z - rim.z) * t;
      const double y0 = arch(s);
      double y = y0 + (CN_H - y0) * (1 - std::pow(1 - t, CROWN_POW));
      const double fold = (i % 2 == 0 ? 1 : -1) * FOLD_AMP * (1 - FOLD_FADE * t) * std::pow(jsSin(PI * s), 0.5);
      if (i > 0 && i < FOLDS && r < RINGS) y += fold;
      return {x, y, z};
    };
    for (int i = 0; i < FOLDS; i++) {   // :100
      for (int r = 0; r < RINGS; r++) {
        const V3 p00 = shellPt(i, r), p10 = shellPt(i + 1, r), p01 = shellPt(i, r + 1), p11 = shellPt(i + 1, r + 1);
        if (r == RINGS - 1) face({p00, p10, p01}, SHELL, CONCRETE);
        else { face({p00, p10, p11}, SHELL, CONCRETE); face({p00, p11, p01}, SHELL, CONCRETE); }
      }
    }
    const int K = 48;   // :109
    for (int k = 0; k < K; k++) {
      const double s0 = double(k) / K, s1 = double(k + 1) / K;
      const P r0 = edge(s0, RIM_OUT * jsSin(PI * s0)), r1 = edge(s1, RIM_OUT * jsSin(PI * s1));
      const double y0 = arch(s0), y1 = arch(s1);
      face({{r0.x, y0 - RIM_DEPTH * jsSin(PI * s0), r0.z}, {r1.x, y1 - RIM_DEPTH * jsSin(PI * s1), r1.z}, {r1.x, y1, r1.z}, {r0.x, y0, r0.z}}, RIM, CONCRETE, true, false);
      const P g0 = edge(s0, -GLASS_LEAN * (y0 / ARCH_H)), g1 = edge(s1, -GLASS_LEAN * (y1 / ARCH_H));   // :116
      const double h0 = std::max(0.0, y0 - RIM_DEPTH * jsSin(PI * s0)), h1 = std::max(0.0, y1 - RIM_DEPTH * jsSin(PI * s1));
      face({{r0.x, h0, r0.z}, {r1.x, h1, r1.z}, {g1.x, h1, g1.z}, {g0.x, h0, g0.z}}, shade(SHELL, 0.7), CONCRETE, false);
      const P b0 = edge(s0, 0), b1 = edge(s1, 0);
      const double lowH = std::min({6.0, h0, h1});
      auto lerp = [](const P& bp, const P& gp, double y, double h) -> V3 { const double f = h > 0 ? y / h : 0; return {bp.x + (gp.x - bp.x) * f, y, bp.z + (gp.z - bp.z) * f}; };
      face({lerp(b0, g0, 0, h0), lerp(b1, g1, 0, h1), lerp(b1, g1, lowH, h1), lerp(b0, g0, lowH, h0)}, GLASS_LOW, GLASS, false, false);
      if (h0 > lowH || h1 > lowH) face({lerp(b0, g0, lowH, h0), lerp(b1, g1, lowH, h1), lerp(b1, g1, h1, h1), lerp(b0, g0, h0, h0)}, GLASS_C, GLASS, false, false);
    }
    const double nm = jsRound(L / MULL_EVERY);   // :127
    for (int m = 1; m < nm; m++) {
      const double s = m / nm, h = std::max(0.0, arch(s) - RIM_DEPTH * jsSin(PI * s));
      if (h < 1) continue;
      const double w = MULL_W / 2 / L;
      auto g = [&](double ss, double y, double d) -> V3 { const P p = edge(ss, d - GLASS_LEAN * (y / ARCH_H)); return {p.x, y, p.z}; };
      face({g(s - w, 0, MULL_D), g(s + w, 0, MULL_D), g(s + w, h, MULL_D), g(s - w, h, MULL_D)}, MULL_C, METAL, false, false);
      face({g(s, 0, 0), g(s, 0, MULL_D), g(s, h, MULL_D), g(s, h, 0)}, shade(MULL_C, 0.82), METAL, false, false);
    }
    for (double y = TRANSOM_EVERY; y < ARCH_H - 2; y += TRANSOM_EVERY) {   // :137
      double lo = 0, hi = 0.5;
      for (int it = 0; it < 20; it++) { const double m = (lo + hi) / 2; if (arch(m) - RIM_DEPTH * jsSin(PI * m) < y) lo = m; else hi = m; }
      const double sa = hi, sb = 1 - hi;
      const double d = 0.25 - GLASS_LEAN * (y / ARCH_H);
      const P pa = edge(sa, d), pb = edge(sb, d);
      face({{pa.x, y, pa.z}, {pb.x, y, pb.z}, {pb.x, y + 0.3, pb.z}, {pa.x, y + 0.3, pa.z}}, MULL_C, METAL, false, false);
    }
    const P ia = edge(0.3, -14), ib = edge(0.7, -14), ic = edge(0.7, -34), id = edge(0.3, -34);   // :146
    const double H = 24;
    face({{ia.x, 0, ia.z}, {ib.x, 0, ib.z}, {ib.x, H, ib.z}, {ia.x, H, ia.z}}, INSIDE_C, GLASS, false, false);
    face({{ib.x, 0, ib.z}, {ic.x, 0, ic.z}, {ic.x, H, ic.z}, {ib.x, H, ib.z}}, INSIDE_C, GLASS, false, false);
    face({{id.x, 0, id.z}, {ia.x, 0, ia.z}, {ia.x, H, ia.z}, {id.x, H, id.z}}, INSIDE_C, GLASS, false, false);
    face({{ia.x, H, ia.z}, {ib.x, H, ib.z}, {ic.x, H, ic.z}, {id.x, H, id.z}}, shade(INSIDE_C, 1.2), CONCRETE, false);
  }

  for (const P& c : C) {   // :156
    const double dx = O.x - c.x, dz = O.z - c.z, l = jsHypot({dx, dz});
    const double ux = dx / l, uz = dz / l, vx = -uz, vz = ux;
    auto p = [&](double f, double s, double y) -> V3 { return {c.x + ux * f + vx * s, y, c.z + uz * f + vz * s}; };
    const V3 tip = p(-2, 0, 0), l1 = p(ABUT_R * 1.6, -ABUT_R, 0), r1 = p(ABUT_R * 1.6, ABUT_R, 0);
    const V3 top = p(ABUT_R * 1.2, 0, ABUT_H);
    face({tip, l1, top}, ABUT_C, CONCRETE);
    face({tip, top, r1}, ABUT_C, CONCRETE);
    face({l1, r1, top}, ABUT_C, CONCRETE);
  }
}
}  // namespace cnit_ts

// :57
inline void cnitVault(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, 107.7, 93.9, cnit_ts::build); }
}  // namespace defense_famous
}  // namespace geo
