// landmarks/paris/worship.ts — synagogueSainteIsaure (:569). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_helpers.hpp"

namespace geo {
namespace worship_more_ts {

// worship.ts:554-567 constants
constexpr double SI_REF_HX = 12.0, SI_REF_HZ = 14.3, SI_NOTCH = 3.5, SI_XL = -5.5, SI_XR = 4.5, SI_H_CENTRE = 12.5, SI_H_TOWER = 14.5,
                 SI_H_LEFT = 6.2, SI_H_RIGHT = 9.4, SI_ROSE_Y = 10.5, SI_ROSE_R = 1.55, SI_COL_H = 4.4, SI_GRILLE_H = 2.7;
constexpr double SI_TOWER[2] = {-4.2, 3.2};
constexpr double SI_PORCH_X[2] = {-5.0, 4.0};
constexpr double SI_COL_X[2] = {-1.6, 0.8};
constexpr int SI_ARCH_STEPS = 5;

}  // namespace worship_more_ts

// worship.ts:569 synagogueSainteIsaure
inline void synagogueSainteIsaure(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb cream = hex("#e6dbbd"), lite = hex("#d6c8a4"), dark = hex("#1c1c20"), brown = hex("#4a2a20"),
            red = hex("#8a3326"), glass = hex("#3f4a5c"), gold = hex("#c8a24a"), roofc = hex("#9a9a96"), stoneG = hex("#b8b0a0");
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  const double sx = fit.hx / SI_REF_HX, sz = fit.hz / SI_REF_HZ;  // worship.ts:574
  auto X = [&](double x) { return x * sx; };
  auto Z = [&](double z) { return z * sz; };
  const double zf = -fit.hz, zEnd = Z(8.5), zc = zf + SI_NOTCH * sz, R = SI_NOTCH * sz;  // worship.ts:577
  const double xl = X(SI_XL), xr = X(SI_XR);
  auto plank = [&](const Ring& ring, double y0, double y1, const Rgb& col, double tag) {  // worship.ts:579
    double a = 0;
    for (size_t i = 0; i < ring.size(); i++) { const P2& p = ring[i]; const P2& q = ring[(i + 1) % ring.size()]; a += p.x * q.z - q.x * p.z; }
    const Ring r = a < 0 ? Ring(ring.rbegin(), ring.rend()) : ring;
    for (size_t i = 0; i < r.size(); i++) {
      const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()];
      const double L = jsHypot({q.x - p.x, q.z - p.z});
      if (L < 0.05) continue;
      out.quad({{{p.x, y0, p.z}, {q.x, y0, q.z}, {q.x, y1, q.z}, {p.x, y1, p.z}}}, {(q.z - p.z) / L, 0, -(q.x - p.x) / L}, UVQ, col, tag);
    }
    capPolygon(out, r, y1, col, tag);
  };
  auto arc = [&](double cx, double cz, double a0, double a1) -> Ring {  // worship.ts:590
    Ring v;
    for (int i = 0; i < SI_ARCH_STEPS + 1; i++) { const double a = a0 + ((a1 - a0) * i) / SI_ARCH_STEPS; v.push_back({cx + jsCos(a) * R, cz + jsSin(a) * R}); }
    return v;
  };
  auto cat = [](Ring a, const Ring& b, const Ring& c) { a.insert(a.end(), b.begin(), b.end()); a.insert(a.end(), c.begin(), c.end()); return a; };
  const double xlc = xl - R, xrc = xr + R;  // worship.ts:594
  {
    Ring a = {{-fit.hx, zf}, {xlc, zf}};
    a = cat(a, arc(xlc, zc, -M_PI / 2, 0), Ring{{xl, Z(-6.4)}, {-fit.hx, Z(-6.4)}});
    plank(a, 0, SI_H_LEFT, cream, STU);
  }
  {
    Ring a = {{fit.hx, zf}, {fit.hx, Z(7.8)}, {xr, Z(7.8)}, {xr, zc}};
    a = cat(a, arc(xrc, zc, M_PI, 1.5 * M_PI), Ring{});
    plank(a, 0, SI_H_RIGHT, cream, STU);
  }
  plank({{xl, zc}, {xr, zc}, {xr, zEnd}, {xl, zEnd}}, 0, SI_H_CENTRE, cream, STU);  // worship.ts:601
  const double t0 = X(SI_TOWER[0]), t1 = X(SI_TOWER[1]);
  plank({{t0, zc}, {t1, zc}, {t1, zc + 9}, {t0, zc + 9}}, SI_H_CENTRE, SI_H_TOWER, cream, STU);
  block2(out, t0 - 0.15, t1 + 0.15, zc - 0.2, zc + 9.2, SI_H_TOWER, SI_H_TOWER + 0.25, lite, STU);
  block2(out, xl, xr, zc - 0.15, zEnd, SI_H_CENTRE, SI_H_CENTRE + 0.2, roofc, MET);
  block2(out, xrc, fit.hx + 0.05, zf - 0.12, zf + 0.1, 5.4, 5.7, lite, STU);  // worship.ts:607
  block2(out, -fit.hx - 0.05, xlc, zf - 0.12, zf + 0.1, 3.6, 3.85, lite, STU);
  const double rx = (t0 + t1) / 2, zr = zc - 0.02;  // worship.ts:610
  discZ(out, zr - 0.02, rx, SI_ROSE_Y, SI_ROSE_R + 0.25, lite, 0.03);
  discZ(out, zr - 0.06, rx, SI_ROSE_Y, SI_ROSE_R, glass, 0.03);
  for (const double s : {1.0, -1.0}) {  // worship.ts:613
    const double r = SI_ROSE_R * 0.92, y = SI_ROSE_Y;
    out.quad({{{rx - s * r * 0.87, y - s * r * 0.5, zr - 0.12}, {rx + s * r * 0.87, y - s * r * 0.5, zr - 0.12}, {rx, y + s * r, zr - 0.12}, {rx, y + s * r, zr - 0.12}}},
             {0, 0, -1}, UVQ, gold, 0);
  }
  block2(out, rx - 0.55, rx + 0.55, zc - 0.18, zc, SI_ROSE_Y - SI_ROSE_R - 2.35, SI_ROSE_Y - SI_ROSE_R - 0.35, stoneG, 0);  // worship.ts:618
  block2(out, rx - 0.9, rx + 0.9, zc - 0.5, zc, SI_ROSE_Y - SI_ROSE_R - 2.7, SI_ROSE_Y - SI_ROSE_R - 2.35, lite, STU);
  const double px0 = X(SI_COL_X[0]) - 1.1, px1 = X(SI_COL_X[1]) + 1.1;  // worship.ts:621
  block2(out, px0 - 0.3, px1 + 0.3, zc - 0.25, zc, 0, SI_COL_H + 0.5, lite, STU);
  pane(out, Face::mz, zc, (px0 + px1) / 2, 0, px1 - px0, SI_COL_H, dark, 0.05);
  pane(out, Face::mz, zc, (px0 + px1) / 2, 0.2, (px1 - px0) * 0.5, SI_COL_H - 0.8, brown, 0.08);
  for (const double cx : SI_COL_X) block2(out, X(cx) - 0.28, X(cx) + 0.28, zc - 1.1, zc - 0.55, 0, SI_COL_H, red, 0);
  const double g0 = X(SI_PORCH_X[0]), g1 = X(SI_PORCH_X[1]), zg = zc - 1.5;  // worship.ts:626
  block2(out, g0, g1, zg - 0.05, zg + 0.05, 0, 0.5, dark, MET);
  block2(out, g0, g1, zg - 0.05, zg + 0.05, SI_GRILLE_H - 0.1, SI_GRILLE_H, dark, MET);
  const double nb = std::floor((g1 - g0) / 0.42);
  for (int i = 0; i <= nb; i++) block2(out, g0 + ((g1 - g0) * i) / nb - 0.03, g0 + ((g1 - g0) * i) / nb + 0.03, zg - 0.04, zg + 0.04, 0.5, SI_GRILLE_H, dark, MET);
  for (const double f : {0.2, 0.4, 0.6, 0.8}) pane(out, Face::mz, zg, g0 + (g1 - g0) * f, 1.1, 0.35, 0.4, gold, 0.08);  // worship.ts:631
  for (const double t : {-fit.hx + 0.8 * sx + 0.0, -fit.hx + 2.35 * sx}) {  // worship.ts:633
    archedPane(out, zf - 0.02, t, 2.9, 1.3, 2.7, lite); archedPane(out, zf - 0.06, t, 3.0, 0.95, 2.4, glass);
  }
  for (const double t : {xrc + 1.0 * sx, fit.hx - 1.0 * sx}) {  // worship.ts:636
    archedPane(out, zf - 0.02, t, 5.9, 1.5, 3.2, lite); archedPane(out, zf - 0.06, t, 6.0, 1.1, 2.9, glass);
  }
  pane(out, Face::mz, zf, fit.hx - 1.6 * sx, 0, 3.0, 3.4, dark, 0.07);  // worship.ts:639
  pane(out, Face::mz, zf, fit.hx - 1.6 * sx, 0.1, 2.6, 3.0, brown, 0.12);
}

}  // namespace geo
