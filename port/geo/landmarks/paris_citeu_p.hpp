// landmarks/paris/citeu/pavillon-administratif.ts. `// file.ts:N` tags. Names live in geo::citeu_p_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"

namespace geo {
namespace citeu_p_ts {

using V = V3;
using P = P2;

// pavillon-administratif.ts:16-33
inline const Rgb STONE = hex("#e3d6b8"), BRICK = hex("#b06a4e"), SLATE = hex("#4a4e55"), GLASS = hex("#3a3f46");
inline const Rgb DECK = hex("#6d6a63"), SHADOW = hex("#2e3030");
inline const double stoneTag = surfaceTag("ashlar"), brickTag = surfaceTag("brick"), glassTag = surfaceTag("glass");
constexpr double GF = 4.4, FL = 3.6, STOREYS = 3;
constexpr double CORNICE = 0.5, CORNICE_OUT = 0.35;
constexpr double ROOF_LOW = 8.5, ROOF_LOW_IN = 3.2, ROOF_TOP = 2.2;
constexpr double BAY = 3.3, WIN_W = 1.25, WIN_H = 2.2, SILL = 0.9, SURROUND = 0.14, QUOIN = 0.5;
constexpr double DORMER_W = 1.5, DORMER_H = 2.2, DORMER_OUT = 1.0, DORMER_BASE = 0.6;
constexpr double CHIMNEY_W = 1.1, CHIMNEY_D = 0.8, CHIMNEY_UP = 1.8;
constexpr double ARC_H = 5.6, ARC_TOP = 7.2, ARCHES = 7, PIER_W = 1.0, ARCH_SEGS = 6;
constexpr double BAL_H = 1.0, BAL_T = 0.3;

struct R { double x0, x1, z0, z1; };
struct Plan { R W, E, A; };

// pavillon-administratif.ts:40 Pavilions = the x-spans of the ring's forward points (z < 0), full z extent; the arcade is the gap between.
inline Plan plan(const Fit& fit) {
  const std::vector<P> ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring : std::vector<P>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  std::vector<P> fwd;
  for (const P& p : ring) if (p.z < 0) fwd.push_back(p);
  double sum = 0;
  for (const P& p : fwd) sum += p.x;
  const double cx = sum / std::max(1.0, (double)fwd.size());
  auto span = [](const std::vector<P>& pts) -> std::array<double, 2> {
    double lo = INFINITY, hi = -INFINITY;
    for (const P& p : pts) { lo = std::min(lo, p.x); hi = std::max(hi, p.x); }
    return {lo, hi};
  };
  std::vector<P> wl, el;
  for (const P& p : fwd) (p.x < cx ? wl : el).push_back(p);
  const auto ws = !wl.empty() ? span(wl) : std::array<double, 2>{-fit.hx, -fit.hx * 0.4};
  const auto es = !el.empty() ? span(el) : std::array<double, 2>{fit.hx * 0.4, fit.hx};
  const double wx0 = ws[0], wx1 = ws[1], ex0 = es[0], ex1 = es[1];
  auto zmm = [&](double a, double b) -> std::array<double, 2> {
    double lo = INFINITY, hi = -INFINITY;
    for (const P& p : ring) if (p.x >= a - 0.5 && p.x <= b + 0.5) { lo = std::min(lo, p.z); hi = std::max(hi, p.z); }
    return {lo, hi};
  };
  const auto wz = zmm(wx0, wx1), ez = zmm(ex0, ex1);
  const R W = {wx0, wx1, wz[0], wz[1]};
  const R E = {ex0, ex1, ez[0], ez[1]};
  double mlo = INFINITY, mhi = -INFINITY;
  bool any = false;
  for (const P& p : ring) if (p.x > wx1 + 0.5 && p.x < ex0 - 0.5) { any = true; mlo = std::min(mlo, p.z); mhi = std::max(mhi, p.z); }
  const R A = {wx1, ex0, any ? mlo : -2, any ? mhi : 2};
  return {W, E, A};
}

// pavillon-administratif.ts:61 A flat rectangle on a face: axis 'x' faces run along x at plane z (normal ±z); 'z' faces run along z at plane x.
inline void rect(MeshBuilder& out, char axis, double plane, double sgn, double t0, double t1, double y0, double y1, const Rgb& c, double tag = FIXED) {
  const V n = axis == 'x' ? V{0, 0, sgn} : V{sgn, 0, 0};
  auto p = [&](double t, double y) -> V { return axis == 'x' ? V{t, y, plane} : V{plane, y, t}; };
  const std::array<V, 4> q = (axis == 'x') == (sgn > 0) ? std::array<V, 4>{p(t0, y0), p(t1, y0), p(t1, y1), p(t0, y1)} : std::array<V, 4>{p(t1, y0), p(t0, y0), p(t0, y1), p(t1, y1)};
  out.quad(q, n, {{{0, 0}, {t1 - t0, 0}, {t1 - t0, y1 - y0}, {0, y1 - y0}}}, c, tag);
}

// pavillon-administratif.ts:69
inline void facade(MeshBuilder& out, char axis, double plane, double sgn, double t0, double t1, double eave) {
  const double L = t1 - t0, d = sgn * 0.04;
  // brick quoins at the corners, brick storey bands
  rect(out, axis, plane + d, sgn, t0, t0 + QUOIN, 0, eave, BRICK, brickTag);
  rect(out, axis, plane + d, sgn, t1 - QUOIN, t1, 0, eave, BRICK, brickTag);
  for (int s = 1; s < (int)STOREYS; s++) {
    const double y = GF + (s - 1) * FL;
    rect(out, axis, plane + d, sgn, t0, t1, y - 0.15, y + 0.2, BRICK, brickTag);
  }
  const double cols = std::max(1.0, jsRound((L - 2 * QUOIN) / BAY)), step = (L - 2 * QUOIN) / cols;
  for (int s = 0; s < (int)STOREYS; s++) {
    const double y0 = s == 0 ? 1.0 : GF + (s - 1) * FL + SILL, h = s == 0 ? WIN_H + 0.4 : WIN_H;
    for (int k = 0; k < (int)cols; k++) {
      const double t = t0 + QUOIN + (k + 0.5) * step;
      rect(out, axis, plane + d * 1.5, sgn, t - WIN_W / 2 - SURROUND, t + WIN_W / 2 + SURROUND, y0 - SURROUND, y0 + h + SURROUND, BRICK, brickTag);
      rect(out, axis, plane + d * 2.5, sgn, t - WIN_W / 2, t + WIN_W / 2, y0, y0 + h, GLASS, glassTag);
    }
  }
}

// pavillon-administratif.ts:89
inline void dormer(MeshBuilder& out, char axis, double plane, double sgn, double t, double y) {
  // a stone-and-brick dormer standing out from the roof slope, with a little pyramid cap
  const double hw = DORMER_W / 2 + 0.25, cxz = plane - sgn * DORMER_OUT / 2;
  if (axis == 'x') {
    box(out, t, y + DORMER_H / 2, cxz, hw, DORMER_H / 2, DORMER_OUT / 2, BRICK, brickTag);
    roof(out, t - hw - 0.1, t + hw + 0.1, cxz - DORMER_OUT / 2 - 0.1, cxz + DORMER_OUT / 2 + 0.1, y + DORMER_H, 1.0, hw + 0.1, 0, SLATE);
  } else {
    box(out, cxz, y + DORMER_H / 2, t, DORMER_OUT / 2, DORMER_H / 2, hw, BRICK, brickTag);
    roof(out, cxz - DORMER_OUT / 2 - 0.1, cxz + DORMER_OUT / 2 + 0.1, t - hw - 0.1, t + hw + 0.1, y + DORMER_H, 1.0, 0, hw + 0.1, SLATE);
  }
  rect(out, axis, plane + sgn * 0.02, sgn, t - DORMER_W / 2 + 0.2, t + DORMER_W / 2 - 0.2, y + 0.25, y + DORMER_H - 0.25, GLASS, glassTag);
}

// pavillon-administratif.ts:102 (skipEdge: 0 = 'x0', 1 = 'x1')
inline void pavilion(MeshBuilder& out, const R& r, int skipEdge) {
  const double eave = GF + (STOREYS - 1) * FL + 1.0;
  box(out, (r.x0 + r.x1) / 2, (eave - 0.3) / 2, (r.z0 + r.z1) / 2, (r.x1 - r.x0) / 2, (eave + 0.3) / 2, (r.z1 - r.z0) / 2, STONE, stoneTag);
  facade(out, 'x', r.z0, -1, r.x0, r.x1, eave);
  facade(out, 'x', r.z1, 1, r.x0, r.x1, eave);
  facade(out, 'z', r.x0, -1, r.z0, r.z1, eave);
  facade(out, 'z', r.x1, 1, r.z0, r.z1, eave);
  box(out, (r.x0 + r.x1) / 2, eave + CORNICE / 2, (r.z0 + r.z1) / 2, (r.x1 - r.x0) / 2 + CORNICE_OUT, CORNICE / 2,
      (r.z1 - r.z0) / 2 + CORNICE_OUT, STONE, stoneTag);
  const double y0 = eave + CORNICE, w = r.x1 - r.x0, l = r.z1 - r.z0;
  const double ix = std::min(ROOF_LOW_IN, w / 2 - 0.5), iz = std::min(ROOF_LOW_IN, l / 2 - 0.5);
  roof(out, r.x0, r.x1, r.z0, r.z1, y0, ROOF_LOW, ix, iz, SLATE);
  const double tw = w - 2 * ix, tl = l - 2 * iz;
  const bool ridgeX = tl > tw;
  roof(out, r.x0 + ix, r.x1 - ix, r.z0 + iz, r.z1 - iz, y0 + ROOF_LOW, ROOF_TOP, ridgeX ? tw / 2 : 0.6 * tw / 2, ridgeX ? 0.6 * tl / 4 : tl / 2, SLATE);
  // dormers on the slope, one per bay pair, set in from the wall line
  const double dy = y0 + DORMER_BASE, slopeIn = ROOF_LOW_IN * (DORMER_BASE / ROOF_LOW) + 0.4;
  auto along = [&](double t0, double t1, const std::function<void(double)>& f) {
    const double n = std::max(1.0, jsRound((t1 - t0 - 2 * QUOIN) / (BAY * 1.5))), st = (t1 - t0 - 2 * QUOIN) / n;
    for (int k = 0; k < (int)n; k++) f(t0 + QUOIN + (k + 0.5) * st);
  };
  along(r.x0 + 1, r.x1 - 1, [&](double t) { dormer(out, 'x', r.z0 + slopeIn, -1, t, dy); dormer(out, 'x', r.z1 - slopeIn, 1, t, dy); });
  along(r.z0 + 1, r.z1 - 1, [&](double t) {
    if (skipEdge != 0) dormer(out, 'z', r.x0 + slopeIn, -1, t, dy);
    if (skipEdge != 1) dormer(out, 'z', r.x1 - slopeIn, 1, t, dy);
  });
  // tall brick chimneys rising from the slopes near the ends
  const double ctop = y0 + ROOF_LOW + ROOF_TOP + CHIMNEY_UP;
  for (double fz : {0.12, 0.5, 0.88}) for (double fx : {0.32, 0.68}) {
    if (fz == 0.5 && fx == 0.82) continue;
    const double x = r.x0 + w * fx, z = r.z0 + l * fz;
    box(out, x, (y0 + ctop) / 2, z, CHIMNEY_W / 2, (ctop - y0) / 2, CHIMNEY_D / 2, BRICK, brickTag);
    box(out, x, ctop + 0.15, z, CHIMNEY_W / 2 + 0.12, 0.15, CHIMNEY_D / 2 + 0.12, STONE, stoneTag);
  }
}

// pavillon-administratif.ts:136 One face of the arcade's wall: piers and round-arch spandrels, open through.
inline void arcadeFace(MeshBuilder& out, double z, double sgn, double x0, double x1) {
  const double step = (x1 - x0) / ARCHES, r = (step - PIER_W) / 2, spring = ARC_H - r;
  rect(out, 'x', z, sgn, x0, x1, ARC_H, ARC_TOP, STONE, stoneTag);
  for (int k = 0; k < (int)ARCHES; k++) {
    const double cx = x0 + (k + 0.5) * step;
    // piers either side of the bay
    rect(out, 'x', z, sgn, cx - step / 2, cx - r, 0, ARC_H, STONE, stoneTag);
    if (k == (int)ARCHES - 1) rect(out, 'x', z, sgn, cx + r, cx + step / 2, 0, ARC_H, STONE, stoneTag);
    // spandrel between the arch curve and the line at ARC_H
    for (int i = 0; i < (int)ARCH_SEGS; i++) {
      const double a0 = M_PI * i / ARCH_SEGS, a1 = M_PI * (i + 1) / ARCH_SEGS;
      const double xa = cx - r * jsCos(a0), xb = cx - r * jsCos(a1);
      const double ya = spring + r * jsSin(a0), yb = spring + r * jsSin(a1);
      const std::array<V, 4> q = {{{xa, ya, z}, {xb, yb, z}, {xb, ARC_H, z}, {xa, ARC_H, z}}};
      const std::array<V, 4> qq = sgn > 0 ? q : std::array<V, 4>{q[1], q[0], q[3], q[2]};
      out.quad(qq, {0, 0, sgn}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, STONE, stoneTag);
    }
  }
}

// pavillon-administratif.ts:156
inline void arcade(MeshBuilder& out, const R& a) {
  arcadeFace(out, a.z0, -1, a.x0, a.x1);
  arcadeFace(out, a.z1, 1, a.x0, a.x1);
  const double step = (a.x1 - a.x0) / ARCHES, r = (step - PIER_W) / 2;
  // pier sides and vault soffit (dark, so the arches read as openings)
  for (int k = 0; k <= (int)ARCHES; k++) {
    const double x = a.x0 + k * step;
    if (k > 0) rect(out, 'z', x - PIER_W / 2, -1, a.z0, a.z1, 0, ARC_H - r, STONE, stoneTag);
    if (k < (int)ARCHES) rect(out, 'z', x + PIER_W / 2, 1, a.z0, a.z1, 0, ARC_H - r, STONE, stoneTag);
  }
  box(out, (a.x0 + a.x1) / 2, ARC_H + 0.05, (a.z0 + a.z1) / 2, (a.x1 - a.x0) / 2, 0.05, (a.z1 - a.z0) / 2 - 0.05, SHADOW);
  // the terrace: a dark deck sunk inside a stone balustrade
  box(out, (a.x0 + a.x1) / 2, ARC_TOP - 0.05, (a.z0 + a.z1) / 2, (a.x1 - a.x0) / 2, 0.05, (a.z1 - a.z0) / 2, DECK);
  for (double z : {a.z0 + BAL_T / 2, a.z1 - BAL_T / 2})
    box(out, (a.x0 + a.x1) / 2, ARC_TOP + BAL_H / 2, z, (a.x1 - a.x0) / 2, BAL_H / 2, BAL_T / 2, STONE, stoneTag);
}

// pavillon-administratif.ts:166
inline void pavillonAdministratif(MeshBuilder& out, const Fit& fit) {
  const Plan pl = plan(fit);
  pavilion(out, pl.W, 1);
  pavilion(out, pl.E, 0);
  if (pl.A.x1 - pl.A.x0 > 3) arcade(out, pl.A);
}

}  // namespace citeu_p_ts
}  // namespace geo
