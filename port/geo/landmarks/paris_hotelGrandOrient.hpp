// landmarks/paris/worship.ts — hotelGrandOrient (Hotel du Grand Orient de France, 16 rue Cadet: a Haussmann-height block whose
// street front is a bowed screen of silver fluted fins over a glazed shopfront). Line-by-line; `// worship.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "kit.hpp"
#include "jsnum.hpp"

namespace geo {
namespace hotelGrandOrient_ts {

// worship.ts:3735-3742 — constants
constexpr double GOF_H = 24;           // eaves height of the block, metres
constexpr double GOF_SHOP_H = 4.6;     // glazed ground storey
constexpr double GOF_FINS = 22;        // fluted fins across the front
constexpr double GOF_FIN_FILL = 0.74;  // fin width / pitch (the rest is the dark glazed slot)
constexpr double GOF_BOW = 1.5;        // how far the screen bellies out at its middle, metres
constexpr double GOF_FLARE = 0.9;      // extra outward lean at the top
constexpr double GOF_MULLION = 1.6;    // shopfront mullion pitch
// worship.ts:3735 — outward normal of the street edge in the fit frame
constexpr double GOF_FRONT_X = 0;
constexpr double GOF_FRONT_Z = -1;

}  // namespace hotelGrandOrient_ts

// worship.ts:3743 hotelGrandOrient
inline void hotelGrandOrient(MeshBuilder& out, const Fit& fit) {
  using hotelGrandOrient_ts::GOF_H;
  using hotelGrandOrient_ts::GOF_SHOP_H;
  using hotelGrandOrient_ts::GOF_FINS;
  using hotelGrandOrient_ts::GOF_FIN_FILL;
  using hotelGrandOrient_ts::GOF_BOW;
  using hotelGrandOrient_ts::GOF_FLARE;
  using hotelGrandOrient_ts::GOF_MULLION;
  using hotelGrandOrient_ts::GOF_FRONT_X;
  using hotelGrandOrient_ts::GOF_FRONT_Z;

  // worship.ts:3744-3745
  const Rgb stone = hex("#cbc3ae"), roofc = hex("#8d8e8c"), alu = hex("#c9ced3"), aluD = hex("#a9afb6"), glass = hex("#2a3238"),
            dark = hex("#1d2124"), frame = hex("#3a3f44");
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  // worship.ts:3746-3747 — default footprint when the fit has no ring
  const Ring r0 = fit.ring ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < r0.size(); i++) {
    const P2 p = r0[i], q = r0[(i + 1) % r0.size()];
    area += p.x * q.z - q.x * p.z;
  }
  const Ring ring = area < 0 ? Ring(r0.rbegin(), r0.rend()) : r0;
  const size_t n = ring.size();

  // worship.ts:3752-3757 — a quad, its winding turned to face the outward normal o
  auto quad = [&](std::array<std::array<double, 3>, 4> p, std::array<double, 3> o, const Rgb& col, double tag) -> void {
    const double ux = p[1][0] - p[0][0], uy = p[1][1] - p[0][1], uz = p[1][2] - p[0][2];
    const double vx = p[2][0] - p[0][0], vy = p[2][1] - p[0][1], vz = p[2][2] - p[0][2];
    const std::array<double, 3> c{uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
    const std::array<std::array<double, 3>, 4> pts = c[0] * o[0] + c[1] * o[1] + c[2] * o[2] > 0
                                                       ? std::array<std::array<double, 3>, 4>{p[3], p[2], p[1], p[0]}
                                                       : p;
    out.quad(pts, o, std::array<V2, 4>{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, col, tag);
  };
  // worship.ts:3758-3759
  const double fl = jsHypot({GOF_FRONT_X, GOF_FRONT_Z}), nx = GOF_FRONT_X / fl, nz = GOF_FRONT_Z / fl, ex = -nz, ez = nx;
  double dmax = -INFINITY;
  for (const P2& p : ring) dmax = jsMax(dmax, p.x * nx + p.z * nz);
  // worship.ts:3760
  double u0 = INFINITY, u1 = -INFINITY;
  for (const P2& p : ring)
    if (p.x * nx + p.z * nz > dmax - 2.5) {
      const double u = p.x * ex + p.z * ez;
      u0 = jsMin(u0, u);
      u1 = jsMax(u1, u);
    }
  const double span = u1 - u0;
  // worship.ts:3762
  auto W = [&](double u, double y, double d) -> std::array<double, 3> {
    return {ex * u + nx * (dmax + d), y, ez * u + nz * (dmax + d)};
  };
  // side and rear walls in pale stone, flat zinc roof (worship.ts:3764-3770)
  for (size_t i = 0; i < n; i++) {
    const P2 p = ring[i], q = ring[(i + 1) % n];
    const double l = std::hypot(q.x - p.x, q.z - p.z);
    if (l < 0.05) continue;
    quad({{{p.x, 0, p.z}, {q.x, 0, q.z}, {q.x, GOF_H, q.z}, {p.x, GOF_H, p.z}}}, {(q.z - p.z) / l, 0, -(q.x - p.x) / l}, stone, STU);
  }
  capPolygon(out, ring, GOF_H, roofc, MET);
  if (span < 2) return;
  // worship.ts:3772-3774
  const std::array<double, 3> o{nx, 0, nz};
  auto bow = [&](double t) -> double { return GOF_BOW * (1 - (2 * t - 1) * (2 * t - 1)); };
  auto F = [&](double a, double b, double y0, double y1, double d0, double d1, const Rgb& col, double tag, double flare = 0) -> void {
    auto f = [&](double y) -> double { return flare * ((y - GOF_SHOP_H) / (GOF_H - GOF_SHOP_H)); };
    quad({{W(u0 + a * span, y0, d0 + f(y0)), W(u0 + b * span, y0, d1 + f(y0)), W(u0 + b * span, y1, d1 + f(y1)),
           W(u0 + a * span, y1, d0 + f(y1))}},
         o, col, tag);
  };
  // glazed shopfront: dark base wall, glass between slim mullions, transom band (worship.ts:3779-3781)
  F(0, 1, 0, GOF_SHOP_H, 0.02, 0.02, glass, 0);
  F(0, 1, GOF_SHOP_H - 0.5, GOF_SHOP_H, 0.06, 0.06, dark, MET);
  F(0, 1, 0, 0.5, 0.06, 0.06, dark, MET);
  // worship.ts:3782-3785
  const double nm = jsMax(2, jsRound(span / GOF_MULLION));
  for (double k = 0; k <= nm; k++) {
    const double t = k / nm, a = jsMax(0, t - 0.5 / span), b = jsMin(1, t + 0.5 / span);
    F(a, b, 0, GOF_SHOP_H, 0.07, 0.07, frame, MET);
  }
  // the silver screen: dark slot behind, fluted fins on top, each fin a pair of facets so the flutes catch light (worship.ts:3787-3794)
  F(0, 1, GOF_SHOP_H, GOF_H, 0.02, 0.02, glass, 0);
  for (double k = 0; k < GOF_FINS; k++) {
    const double ta = k / GOF_FINS, tb = (k + GOF_FIN_FILL) / GOF_FINS, tm = (ta + tb) / 2;
    const double da = bow(ta) + 0.1, db = bow(tb) + 0.1, dm = bow(tm) + 0.1 + 0.08;
    F(ta, tm, GOF_SHOP_H, GOF_H, da, dm, alu, MET, GOF_FLARE);
    F(tm, tb, GOF_SHOP_H, GOF_H, dm, db, aluD, MET, GOF_FLARE);
  }
  // projecting sill over the shopfront and a thin parapet cap (worship.ts:3796-3797)
  F(0, 1, GOF_SHOP_H, GOF_SHOP_H + 0.25, 0.3, 0.3, dark, MET);
}

}  // namespace geo
