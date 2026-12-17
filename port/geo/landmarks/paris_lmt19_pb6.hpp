// lmT19: paris/defense-famous/pb6.ts legende (Tour PB6 / EDF). Line-by-line; names in geo::lmt19::pb6_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt19 {
namespace pb6_ts {
// pb6.ts:23
inline const double GLASS = surfaceTag("glass"), METAL = surfaceTag("metal");
constexpr double PB_height = 165, PB_storey = 3.95, PB_lensSharp = 1.6, PB_coneTop = 105, PB_coneDepth = 17, PB_coneAxisOut = 6, PB_band = 1.8;
constexpr double PB_canopyR = 12, PB_canopyY = 8.5, PB_canopyDish = 1.6, PB_canopyOut = 4;
constexpr int PB_segs = 72;
// pb6.ts:38
template <class F> inline void loft(MeshBuilder& out, F at, double y0, double y1, const Rgb& glass, const Rgb& band) {
  const double n = jsMax(1, jsRound((y1 - y0) / PB_storey)), h = (y1 - y0) / n;
  for (int k = 0; k < n; k++) {
    const double ya = y0 + k * h, yb = ya + h, ym = ya + PB_band;
    const Ring ra = at(ya), rb = at(yb), rm = at(ym);
    for (size_t i = 0; i < ra.size(); i++) {
      const size_t j = (i + 1) % ra.size();
      const double L = jsHypot({ra[j].x - ra[i].x, ra[j].z - ra[i].z});
      if (L < 0.05) continue;
      const double nx = (ra[j].z - ra[i].z) / L, nz = -(ra[j].x - ra[i].x) / L;
      out.quad({{{ra[i].x, ya, ra[i].z}, {ra[j].x, ya, ra[j].z}, {rm[j].x, ym, rm[j].z}, {rm[i].x, ym, rm[i].z}}}, {nx, 0, nz}, UVQ, band, METAL);
      out.quad({{{rm[i].x, ym, rm[i].z}, {rm[j].x, ym, rm[j].z}, {rb[j].x, yb, rb[j].z}, {rb[i].x, yb, rb[i].z}}}, {nx, 0, nz}, UVQ, glass, GLASS);
    }
  }
}
// pb6.ts:52
inline double signedArea(const Ring& r) { double a = 0; for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; } return a / 2; }
}  // namespace pb6_ts

// pb6.ts:54
inline void legende(MeshBuilder& out, const Fit& fit) {
  using namespace pb6_ts;
  const Ring r = towerRing(fit);
  const double H = fit.height > 140 && fit.height < 190 ? fit.height : PB_height;
  double cx = 0, cz = 0;
  for (const P2& p : r) { cx += p.x / r.size(); cz += p.z / r.size(); }
  double sxx = 0, szz = 0, sxz = 0;
  for (const P2& p : r) { const double dx = p.x - cx, dz = p.z - cz; sxx += dx * dx; szz += dz * dz; sxz += dx * dz; }
  const double th = 0.5 * jsAtan2(2 * sxz, sxx - szz);
  double ux = jsCos(th), uz = jsSin(th);
  if (uz < 0) { ux = -ux; uz = -uz; }
  double A = 0, B = 0;
  for (const P2& p : r) { const double dx = p.x - cx, dz = p.z - cz; A = jsMax(A, std::fabs(dx * ux + dz * uz)); B = jsMax(B, std::fabs(-dx * uz + dz * ux)); }
  const double e = 2 / PB_lensSharp;
  Ring plan;
  for (int i = 0; i < PB_segs; i++) {
    const double t = ((double)i / PB_segs) * M_PI * 2, c = jsCos(t), s = jsSin(t);
    const double u = A * jsSign(c) * std::pow(std::fabs(c), e), v = B * jsSign(s) * std::pow(std::fabs(s), e);
    plan.push_back({cx + u * ux - v * uz, cz + u * uz + v * ux});
  }
  if (signedArea(plan) * signedArea(r) < 0) std::reverse(plan.begin(), plan.end());
  const P2 ax = {cx + ux * (A + PB_coneAxisOut), cz + uz * (A + PB_coneAxisOut)};
  auto coneR = [&](double y) -> double { return y >= PB_coneTop ? 0 : PB_coneAxisOut + (PB_coneDepth) * (1 - y / PB_coneTop); };
  auto at = [&](double y) -> Ring {
    const double R = coneR(y);
    Ring o;
    for (const P2& p : plan) {
      const double dx = p.x - ax.x, dz = p.z - ax.z, d = jsHypot({dx, dz});
      o.push_back(d < R && d > 1e-6 ? P2{ax.x + (dx / d) * R, ax.z + (dz / d) * R} : p);
    }
    return o;
  };
  const Rgb glass = hex("#c6d6e2"), band = hex("#eef1f3");
  loft(out, at, 0, PB_coneTop, glass, band);
  loft(out, at, PB_coneTop, H, glass, band);
  capPolygon(out, at(H), H, hex("#a9b0b5"), 0);
  const double k = PB_coneAxisOut + PB_coneDepth - PB_canopyOut;
  const P2 cc = {ax.x - ux * k, ax.z - uz * k};
  const int N = 32;
  const double Rr = PB_canopyR, yr = PB_canopyY, yc = yr - PB_canopyDish;
  const Rgb under = hex("#4a3c33"), top = hex("#8d9195");
  for (int i = 0; i < N; i++) {
    const double a0 = ((double)i / N) * M_PI * 2, a1 = ((double)(i + 1) / N) * M_PI * 2;
    const V3 p0 = {cc.x + jsCos(a0) * Rr, yr, cc.z + jsSin(a0) * Rr};
    const V3 p1 = {cc.x + jsCos(a1) * Rr, yr, cc.z + jsSin(a1) * Rr};
    const V3 q0 = {cc.x + jsCos(a0) * Rr * 0.08, yc, cc.z + jsSin(a0) * Rr * 0.08};
    const V3 q1 = {cc.x + jsCos(a1) * Rr * 0.08, yc, cc.z + jsSin(a1) * Rr * 0.08};
    out.quad({{q0, q1, p1, p0}}, {0, -1, 0}, UVQ, under, METAL);
    const V3 t0 = {p0[0], yr + 0.5, p0[2]}, t1 = {p1[0], yr + 0.5, p1[2]};
    out.quad({{p0, p1, t1, t0}}, {jsCos(a0), 0, jsSin(a0)}, UVQ, top, METAL);
  }
  Ring disc;
  for (int i = 0; i < N; i++) disc.push_back({cc.x + jsCos(((double)i / N) * M_PI * 2) * Rr, cc.z + jsSin(((double)i / N) * M_PI * 2) * Rr});
  capPolygon(out, disc, yr + 0.5, top, 0);
  const double cw = 0.6;
  const Rgb col = hex("#6b6f72");
  for (int i = 0; i < 8; i++) {
    const double a0 = ((double)i / 8) * M_PI * 2, a1 = ((double)(i + 1) / 8) * M_PI * 2;
    out.quad({{{cc.x + jsCos(a0) * cw, 0, cc.z + jsSin(a0) * cw}, {cc.x + jsCos(a1) * cw, 0, cc.z + jsSin(a1) * cw},
               {cc.x + jsCos(a1) * cw, yc, cc.z + jsSin(a1) * cw}, {cc.x + jsCos(a0) * cw, yc, cc.z + jsSin(a0) * cw}}}, {jsCos(a0), 0, jsSin(a0)}, UVQ, col, METAL);
  }
}
}  // namespace lmt19
}  // namespace geo
