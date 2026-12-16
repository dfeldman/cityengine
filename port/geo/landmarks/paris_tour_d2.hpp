// paris/defense-famous/tourD2.ts — TOUR D2 (La Defense), WHOLE FILE. Line-by-line; `// tourD2.ts:N` tags.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include "fit.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_d2_ts {  // tourD2.ts's file-local constants
// tourD2.ts:12
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// tourD2.ts:13
inline const double GLASS = surfaceTag("glass");
// tourD2.ts:12-14 (Math.PI as a constant; Math.round, Math.hypot from jsnum.hpp)
inline const double kPI = 3.141592653589793;
// tourD2.ts:14
inline const double METAL = surfaceTag("metal");

// tourD2.ts:17 — tunables (photos: fr.wikipedia Tour_D2_Septembre_2022.jpeg, Commons La-defense-2016-2.jpg)
struct D2Spec {
  double height = 171;
  double squareness = 2.3;  // plan superellipse exponent (2 = ellipse)
  double foot = 0.9, bulge = 1.03, shoulder = 0.96, bulgeAt = 0.4;  // plan scale: foot, widest, and where the nose starts
  double noseAt = 0.66;  // fraction of H where the bullet nose begins
  double tip = 0.1;  // plan scale at the very top
  double storey = 4.2, segs = 40;
  double gridPitch = 15, gridRise = 12.5, gridWidth = 1.7, gridOff = 0.8;  // diagrid: m round the foot, m per half-diamond, strut width, standoff
  const char* glass = "#7f9bad";
  const char* floorLine = "#8597a2";
  const char* roof = "#9aa6ab";
  const char* steel = "#f1f2ef";
};
inline const D2Spec D2{};

// tourD2.ts:28
using At = std::function<Ring(double)>;

// tourD2.ts:28
inline void loft(MeshBuilder& out, const At& at, double y0, double y1, double step, const Rgb& glass, const Rgb& line, const Rgb& roof) {
  const double n = std::max(1.0, jsRound((y1 - y0) / step)), h = (y1 - y0) / n;
  for (int k = 0; k < n; k++) {
    const double ya = y0 + k * h, yb = ya + h, t = 0.7 / h;
    const Ring ra = at(ya), rb = at(yb);
    for (size_t i = 0; i < ra.size(); i++) {
      const size_t j = (i + 1) % ra.size();
      const P2 a = ra[i], b = ra[j], c = rb[j], d = rb[i];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 0.1) continue;
      const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L, o = 0.06;
      out.quad({V3{a.x, ya, a.z}, V3{b.x, ya, b.z}, V3{c.x, yb, c.z}, V3{d.x, yb, d.z}}, V3{nx, 0, nz}, UV, glass, GLASS);
      const P2 e{a.x + (d.x - a.x) * t, a.z + (d.z - a.z) * t}, f{b.x + (c.x - b.x) * t, b.z + (c.z - b.z) * t};
      out.quad({V3{a.x + nx * o, ya, a.z + nz * o}, V3{b.x + nx * o, ya, b.z + nz * o}, V3{f.x + nx * o, ya + 0.7, f.z + nz * o}, V3{e.x + nx * o, ya + 0.7, e.z + nz * o}}, V3{nx, 0, nz}, UV, line, METAL);
    }
  }
  capPolygon(out, at(y1), y1, roof, 0);
}

// tourD2.ts:45
struct DPt { double x, z, nx, nz; };
inline void diagrid(MeshBuilder& out, const At& at, double y0, double y1, const Rgb& colour) {
  const auto perim = [](const Ring& r) -> double {
    double s = 0;
    for (size_t i = 0; i < r.size(); i++) s += jsHypot({r[(i + 1) % r.size()].x - r[i].x, r[(i + 1) % r.size()].z - r[i].z});
    return s;
  };
  const auto pt = [](const Ring& r, double tot, double t) -> DPt {
    const double m1 = std::fmod(t, 1), m2 = std::fmod(m1 + 1, 1);  // ((t % 1) + 1) % 1
    double s = m2 * tot;
    for (size_t i = 0; i < r.size(); i++) {
      const P2 a = r[i], b = r[(i + 1) % r.size()];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (s <= L && L > 0) {
        const double u = s / L, nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
        return DPt{a.x + (b.x - a.x) * u + nx * D2.gridOff, a.z + (b.z - a.z) * u + nz * D2.gridOff, nx, nz};
      }
      s -= L;
    }
    return DPt{r[0].x, r[0].z, 1, 0};
  };
  const double cols = std::max(4.0, jsRound(perim(at(y0)) / D2.gridPitch));
  const double rows = std::max(1.0, jsRound((y1 - y0) / D2.gridRise)), h = (y1 - y0) / rows, w = D2.gridWidth / 2;
  for (int row = 0; row < rows; row++) {
    const double ya = y0 + row * h, yb = ya + h;
    const Ring ra = at(ya), rb = at(yb);
    const double pa = perim(ra), pb = perim(rb);
    for (int c = 0; c < cols; c++)
      for (int dir : {1, -1}) {
        const double ta = (c + (row % 2 ? 0.5 : 0)) / cols;
        const DPt a = pt(ra, pa, ta), b = pt(rb, pb, ta + (dir * 0.5) / cols);
        const double sx = a.nz * w, sz = -a.nx * w, bx = b.nz * w, bz = -b.nx * w;
        out.quad({V3{a.x - sx, ya, a.z - sz}, V3{a.x + sx, ya, a.z + sz}, V3{b.x + bx, yb, b.z + bz}, V3{b.x - bx, yb, b.z - bz}}, V3{a.nx, 0, a.nz}, UV, colour, METAL);
      }
  }
}

// tourD2.ts:67
inline double signedArea(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i], q = r[(i + 1) % r.size()];
    a += p.x * q.z - q.x * p.z;
  }
  return a / 2;
}
}  // namespace tour_d2_ts

// tourD2.ts:69 — export function tourD2(out, fit)
inline void tourD2(MeshBuilder& out, const Fit& fit) {
  using namespace tour_d2_ts;
  const Ring r = towerRing(fit);  // tourD2.ts:70
  const double H = fit.height > 140 && fit.height < 200 ? fit.height : D2.height;
  double cx = 0, cz = 0;  // tourD2.ts:71
  for (const P2& p : r) { cx += p.x / r.size(); cz += p.z / r.size(); }  // tourD2.ts:72
  double sxx = 0, szz = 0, sxz = 0;  // tourD2.ts:73
  for (const P2& p : r) { const double dx = p.x - cx, dz = p.z - cz; sxx += dx * dx; szz += dz * dz; sxz += dx * dz; }  // tourD2.ts:74
  const double th = 0.5 * jsAtan2(2 * sxz, sxx - szz), ux = jsCos(th), uz = jsSin(th);  // tourD2.ts:75
  double A = 0, B = 0;  // tourD2.ts:76
  for (const P2& p : r) { const double dx = p.x - cx, dz = p.z - cz; A = std::max(A, std::fabs(dx * ux + dz * uz)); B = std::max(B, std::fabs(-dx * uz + dz * ux)); }  // tourD2.ts:77
  const double e = 2 / D2.squareness;  // tourD2.ts:78
  Ring plan;
  for (int i = 0; i < D2.segs; i++) {  // tourD2.ts:79
    const double t = (i / D2.segs) * kPI * 2, c = jsCos(t), s = jsSin(t);  // tourD2.ts:80
    const double u = A * jsSign(c) * std::pow(std::fabs(c), e), v = B * jsSign(s) * std::pow(std::fabs(s), e);  // tourD2.ts:81
    plan.push_back(P2{u * ux - v * uz, u * uz + v * ux});  // tourD2.ts:82
  }  // tourD2.ts:83
  if (signedArea(plan) * signedArea(r) < 0) std::reverse(plan.begin(), plan.end());  // tourD2.ts:84
  // tourD2.ts:85
  const auto scale = [H](double y) -> double {
    const double t = y / H;
    if (t >= D2.noseAt) { const double u = std::min(1.0, (t - D2.noseAt) / (1 - D2.noseAt)); return std::max(D2.tip, D2.shoulder * std::sqrt(1 - u * u)); }  // tourD2.ts:87
    return t < D2.bulgeAt  // tourD2.ts:88
               ? D2.foot + (D2.bulge - D2.foot) * jsSin((t / D2.bulgeAt) * kPI / 2)  // tourD2.ts:89
               : D2.shoulder + (D2.bulge - D2.shoulder) * jsCos(((t - D2.bulgeAt) / (D2.noseAt - D2.bulgeAt)) * kPI / 2);  // tourD2.ts:90
  };
  // tourD2.ts:92
  const At at = [&](double y) -> Ring {
    const double k = scale(y);
    Ring out_ring;
    for (const P2& p : plan) out_ring.push_back(P2{cx + p.x * k, cz + p.z * k});
    return out_ring;
  };
  loft(out, at, 0, H, D2.storey, hex(D2.glass), hex(D2.floorLine), hex(D2.roof));  // tourD2.ts:93
  diagrid(out, at, 0, H, hex(D2.steel));  // tourD2.ts:94
}  // tourD2.ts:95

}  // namespace geo
