// landmarks/paris/citeu/maison-agroparistech.ts, maison-industries-agricoles.ts. `// file.ts:N` tags.
// Names live in geo::citeu_h_ts. onWall and cap are citeu_tunisie_ts's (the same four lines).
#pragma once
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../earcut.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_citeu_tunisie.hpp"

namespace geo {
namespace citeu_h_ts {

using V = V3;
using P = P2;
using citeu_tunisie_ts::onWall;
using citeu_tunisie_ts::cap;

namespace agro {
// maison-agroparistech.ts:16-33
inline const Rgb RENDER = hex("#ebe6d8"), BRICK = hex("#d6bf8c"), SLATE = hex("#4b5059"), ROOF = hex("#5e626a");
inline const Rgb GLASS = hex("#3a4048"), SILL = hex("#f3f0e7"), IVY = hex("#4d6a2c"), CHIMNEY = hex("#b89a6a");
inline const double plaster = surfaceTag("stucco"), brickTag = surfaceTag("brick"), glassTag = surfaceTag("glass");
constexpr double STOREYS = 5, GF = 3.6, FL = 3.0;
constexpr double RENDER_TOP = 3;
constexpr double MANSARD_H = 3.4, MANSARD_IN = 1.0;
constexpr double GABLE_H = 5.5, GABLE_MIN = 8, GABLE_MAX = 13, GABLE_NEIGHBOUR = 15;
constexpr double BAY = 3.1, WIN_W = 1.25, WIN_H = 1.75, GF_WIN_H = 2.1, SILL_Y = 0.9;
constexpr double DORMER_W = 1.5, DORMER_H = 1.9, DORMER_PEAK = 0.8, DORMER_MIN_EDGE = 6;
constexpr double IVY_TOP = 10, IVY_EVERY = 2;
constexpr double CHIMNEY_W = 1.1, CHIMNEY_D = 0.7, CHIMNEY_UP = 2.2;

// maison-agroparistech.ts:40
inline void tri(MeshBuilder& out, const V& p, const V& q, const V& r, const V& n, const Rgb& c, double tag = FIXED) {
  out.quad({{p, q, r, r}}, n, {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}}, c, tag);
}

// maison-agroparistech.ts:43
inline void box(MeshBuilder& out, double cx, double cz, double ux, double uz, double w, double d, double y0, double y1, const Rgb& c) {
  const double vx = -uz, vz = ux, hw = w / 2, hd = d / 2;
  auto k = [&](double s, double t) -> P { return {cx + ux * s + vx * t, cz + uz * s + vz * t}; };
  const std::array<P, 4> cs = {k(-hw, -hd), k(hw, -hd), k(hw, hd), k(-hw, hd)};
  for (int i = 0; i < 4; i++) {
    const P a = cs[i], b = cs[(i + 1) % 4];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    onWall(out, a, b, {(b.z - a.z) / L, 0, -(b.x - a.x) / L}, 0, L, y0, y1, c, 0);
  }
  std::array<V, 4> v;
  for (int i = 0; i < 4; i++) v[3 - i] = {cs[i].x, y1, cs[i].z};
  out.quad(v, {0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, FIXED);
}

// maison-agroparistech.ts:68
inline std::vector<P> ringOf(const Fit& fit) {
  if (fit.ring && fit.ring->size() >= 3) return *fit.ring;
  return {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
}
}  // namespace agro

// maison-agroparistech.ts:71
inline void maisonAgroParisTech(MeshBuilder& out, const Fit& fit) {
  using namespace agro;
  const std::vector<P> ring = ringOf(fit);
  const int N = (int)ring.size();
  const double eave = GF + (STOREYS - 1) * FL, top = eave + MANSARD_H;
  double area = 0;
  for (int i = 0; i < N; i++) { const P a = ring[i], b = ring[(i + 1) % N]; area += a.x * b.z - b.x * a.z; }
  const bool ccw = area > 0;
  std::vector<double> len;
  for (int i = 0; i < N; i++) { const P a = ring[i], b = ring[(i + 1) % N]; len.push_back(jsHypot({b.x - a.x, b.z - a.z})); }
  std::vector<V> nrm;
  for (int i = 0; i < N; i++) {
    const P a = ring[i], b = ring[(i + 1) % N];
    const double L = jsOr1(len[i]), dx = (b.x - a.x) / L, dz = (b.z - a.z) / L;
    nrm.push_back(ccw ? V{dz, 0, -dx} : V{-dz, 0, dx});
  }
  std::vector<bool> gable;
  for (int i = 0; i < N; i++) { const double L = len[i]; gable.push_back(L >= GABLE_MIN && L <= GABLE_MAX && len[(i + N - 1) % N] > GABLE_NEIGHBOUR && len[(i + 1) % N] > GABLE_NEIGHBOUR); }
  // the mansard's upper ring: every corner mitred inward
  std::vector<P> inner;
  for (int i = 0; i < N; i++) {
    const P p = ring[i];
    const V n1 = nrm[(i + N - 1) % N], n2 = nrm[i];
    const double s = 1 + n1[0] * n2[0] + n1[2] * n2[2];
    inner.push_back({p.x - MANSARD_IN * (n1[0] + n2[0]) / s, p.z - MANSARD_IN * (n1[2] + n2[2]) / s});
  }
  const double renderY = GF + (RENDER_TOP - 1) * FL;

  for (int i = 0; i < N; i++) {
    const P a = ring[i], b = ring[(i + 1) % N];
    const double L = len[i];
    const V n = nrm[i];
    if (L < 0.3) continue;
    onWall(out, a, b, n, 0, L, -0.3, renderY, RENDER, 0, plaster);
    onWall(out, a, b, n, 0, L, renderY, eave, BRICK, 0, brickTag);
    onWall(out, a, b, n, 0, L, eave - 0.25, eave + 0.1, SILL, 0.06);
    onWall(out, a, b, n, 0, L, renderY - 0.1, renderY + 0.15, SILL, 0.04);
    // the mansard slope
    const P ia = inner[i], ib = inner[(i + 1) % N];
    const V sn = {n[0] * 0.95, 0.3, n[2] * 0.95};
    out.quad({{{a.x, eave, a.z}, {b.x, eave, b.z}, {ib.x, top, ib.z}, {ia.x, top, ia.z}}}, sn,
             {{{0, 0}, {L, 0}, {L, MANSARD_H}, {0, MANSARD_H}}}, SLATE, FIXED);
    if (L < 2.4) continue;
    const double cols = std::max(1.0, jsRound(L / BAY)), step = L / cols;
    const bool ivy = !gable[i] && L > 15 && std::fmod((double)i, IVY_EVERY) == 0;
    for (int s = 0; s < (int)STOREYS; s++) {
      const double fy = s == 0 ? 0 : GF + (s - 1) * FL, wy = fy + (s == 0 ? 0.8 : SILL_Y), wh = s == 0 ? GF_WIN_H : WIN_H;
      for (int k = 0; k < (int)cols; k++) {
        const double t = (k + 0.5) * step, w = std::min(WIN_W, step - 0.5);
        onWall(out, a, b, n, t - w / 2, t + w / 2, wy, wy + wh, GLASS, 0.04, glassTag);
        onWall(out, a, b, n, t - w / 2 - 0.12, t + w / 2 + 0.12, wy - 0.15, wy, SILL, 0.08);
      }
    }
    if (ivy) for (int k = 0; k <= (int)cols; k++) {
      const double t = k * step, w = std::min(step - WIN_W - 0.3, 1.4), h = IVY_TOP * (0.6 + 0.4 * (double)((k * 7 + i) % 3) / 2);
      if (w > 0.3) onWall(out, a, b, n, std::max(0.0, t - w / 2), std::min(L, t + w / 2), 0, h, IVY, 0.1);
    }
    if (gable[i]) {
      // the wing end rises into a steep pointed gable, a chimney stack behind its apex
      const P m = {(a.x + b.x) / 2, (a.z + b.z) / 2};
      tri(out, {a.x, eave, a.z}, {b.x, eave, b.z}, {m.x, eave + GABLE_H, m.z}, n, BRICK);
      const double s0 = 0.4;
      const P k0 = {a.x + n[0] * s0, a.z + n[2] * s0}, k1 = {b.x + n[0] * s0, b.z + n[2] * s0};
      const V r0 = {m.x - n[0] * L, eave + GABLE_H, m.z - n[2] * L}, apex = {m.x + n[0] * s0, eave + GABLE_H + 0.2, m.z + n[2] * s0};
      // two slate pitches running back from the gable onto the mansard
      tri(out, {k0.x, eave - 0.1, k0.z}, apex, r0, {-(b.z - a.z) / L, 0.7, (b.x - a.x) / L}, SLATE);
      tri(out, apex, {k1.x, eave - 0.1, k1.z}, r0, {(b.z - a.z) / L, 0.7, -(b.x - a.x) / L}, SLATE);
      box(out, m.x - n[0] * 1.2, m.z - n[2] * 1.2, (b.x - a.x) / L, (b.z - a.z) / L, CHIMNEY_W, CHIMNEY_D, eave, eave + GABLE_H + CHIMNEY_UP, CHIMNEY);
      continue;
    }
    if (L >= DORMER_MIN_EDGE) {
      // gabled dormers, one over each window column
      const double d = MANSARD_IN * 0.45, y0 = eave + 0.25, y1 = y0 + DORMER_H;
      for (int k = 0; k < (int)cols; k++) {
        const double t = (k + 0.5) * step, h = DORMER_W / 2;
        onWall(out, a, b, n, t - h, t + h, y0, y1, RENDER, -d, plaster);
        onWall(out, a, b, n, t - h + 0.25, t + h - 0.25, y0 + 0.2, y1 - 0.15, GLASS, -d + 0.03, glassTag);
        const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
        auto at = [&](double tt, double y, double dd) -> V { return {a.x + ux * tt + n[0] * dd, y, a.z + uz * tt + n[2] * dd}; };
        tri(out, at(t - h, y1, -d), at(t + h, y1, -d), at(t, y1 + DORMER_PEAK, -d), n, RENDER, plaster);
        const double back = -MANSARD_IN;
        out.quad({{at(t - h - 0.1, y1, -d + 0.05), at(t, y1 + DORMER_PEAK + 0.05, -d + 0.05), at(t, y1 + DORMER_PEAK, back), at(t - h, y1, back)}},
                 {-ux, 0.8, -uz}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, SLATE, FIXED);
        out.quad({{at(t, y1 + DORMER_PEAK + 0.05, -d + 0.05), at(t + h + 0.1, y1, -d + 0.05), at(t + h, y1, back), at(t, y1 + DORMER_PEAK, back)}},
                 {ux, 0.8, uz}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, SLATE, FIXED);
      }
      if (L > 18) box(out, inner[i].x + (ib.x - ia.x) * 0.5 - n[0] * 0.6, inner[i].z + (ib.z - ia.z) * 0.5 - n[2] * 0.6,
                      (b.x - a.x) / L, (b.z - a.z) / L, CHIMNEY_W, CHIMNEY_D, top - 0.5, top + CHIMNEY_UP, CHIMNEY);
    }
  }
  cap(out, inner, top, ROOF);
}

namespace ia {
// maison-industries-agricoles.ts:15-26
inline const Rgb RENDER = hex("#ece6d6"), CORE = hex("#d8c49a"), GLASS = hex("#3f4a52"), FRAME = hex("#f4f2ec");
inline const Rgb ROOF = hex("#8e8b85"), BAND = hex("#e2dccb");
inline const double plaster = surfaceTag("stucco"), glassTag = surfaceTag("glass");
constexpr double STOREYS = 5, GF = 3.4, FL = 2.9;
constexpr double BAY = 3.0, WIN_W = 2.55, WIN_H = 1.45, SILL = 0.85, GF_WIN_H = 2.2;
constexpr double PARAPET = 0.6, CORE_MAX = 4.5;
constexpr double SLOT_W = 0.9, DOOR_W = 3.2;
}  // namespace ia

// maison-industries-agricoles.ts:45
inline void maisonIndustriesAgricoles(MeshBuilder& out, const Fit& fit) {
  using namespace ia;
  const std::vector<P> ring = agro::ringOf(fit);
  const int N = (int)ring.size();
  const double g = 0, top = g + GF + (STOREYS - 1) * FL;
  double area = 0;
  for (int i = 0; i < N; i++) { const P a = ring[i], b = ring[(i + 1) % N]; area += a.x * b.z - b.x * a.z; }
  const bool ccw = area > 0;
  // the entrance: the front-facing core jog nearest the middle
  int door = -1;
  double best = INFINITY;
  for (int i = 0; i < N; i++) {
    const P a = ring[i], b = ring[(i + 1) % N];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double nz = (ccw ? -(b.x - a.x) : b.x - a.x) / L;
    if (L >= DOOR_W + 0.4 && L < CORE_MAX && nz < -0.8 && std::fabs(a.x + b.x) < best) { best = std::fabs(a.x + b.x); door = i; }
  }
  for (int i = 0; i < N; i++) {
    const P a = ring[i], b = ring[(i + 1) % N];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.3) continue;
    const double dx = (b.x - a.x) / L, dz = (b.z - a.z) / L;
    const V n = ccw ? V{dz, 0, -dx} : V{-dz, 0, dx};
    const bool core = L < CORE_MAX;
    onWall(out, a, b, n, 0, L, -0.3, top + PARAPET, core ? CORE : RENDER, 0, plaster);
    onWall(out, a, b, n, 0, L, top, top + PARAPET, FRAME, 0.03);
    if (core) {
      if (L < SLOT_W + 0.4) continue;
      // tall slot glazing up the stair core, the entrance below on the garden side
      const double y0 = i == door ? g + GF + 0.3 : g + 0.9;
      onWall(out, a, b, n, L / 2 - SLOT_W / 2, L / 2 + SLOT_W / 2, y0, top - 0.6, GLASS, 0.05, glassTag);
      if (i == door) onWall(out, a, b, n, L / 2 - DOOR_W / 2, L / 2 + DOOR_W / 2, g, g + GF - 0.2, GLASS, 0.05, glassTag);
      continue;
    }
    const double cols = std::max(1.0, jsRound(L / BAY)), step = L / cols;
    for (int s = 0; s < (int)STOREYS; s++) {
      const double fy = s == 0 ? g : g + GF + (s - 1) * FL;
      const double wy = s == 0 ? fy + 0.7 : fy + SILL, wh = s == 0 ? GF_WIN_H : WIN_H;
      // a ribbon band per storey, the windows set in it
      onWall(out, a, b, n, 0.25, L - 0.25, wy - 0.12, wy + wh + 0.12, FRAME, 0.02);
      if (s > 0) onWall(out, a, b, n, 0, L, fy - 0.05, fy + 0.12, BAND, 0.025);
      for (int k = 0; k < (int)cols; k++) {
        const double t = (k + 0.5) * step, w = std::min(WIN_W, step - 0.3);
        onWall(out, a, b, n, t - w / 2, t + w / 2, wy, wy + wh, GLASS, 0.04, glassTag);
      }
    }
  }
  cap(out, ring, top + PARAPET - 0.15, ROOF);
}

}  // namespace citeu_h_ts
}  // namespace geo
