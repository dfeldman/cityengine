// lmT16: sf/ggp-buildings.ts (pioneerLogCabin, anglersLodge, countyFairBuilding, kahveKiosk; conservatoryGlasshouse is sf_conservatory_glasshouse.hpp).
// Line-by-line; `// ggp-buildings.ts:N` tags. Names live in geo::lmt16::ggp_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt16 {
namespace ggp_ts {

// ggp-buildings.ts:10 both: a quad and its flipped twin
inline void both(MeshBuilder& out, const std::array<V3, 4>& q, const Rgb& c, double tag = 0) {
  const double e1[3] = {q[1][0] - q[0][0], q[1][1] - q[0][1], q[1][2] - q[0][2]}, e2[3] = {q[3][0] - q[0][0], q[3][1] - q[0][1], q[3][2] - q[0][2]};
  const V3 n{e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
  out.quad(q, n, UVQ, c, tag);
  out.quad({{q[3], q[2], q[1], q[0]}}, {-n[0], -n[1], -n[2]}, UVQ, c, tag);
}

inline const Rgb WHITE{0.92, 0.92, 0.9};  // ggp-buildings.ts:17
inline const Rgb MILK{0.74, 0.79, 0.8};

// ggp-buildings.ts:237 hipRoof
inline void hipRoof(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double rise, const Rgb& c) {
  const double tag = surfaceTag("tile");
  const double zm = (z0 + z1) / 2, inset = jsMin((x1 - x0) / 2, (z1 - z0) / 2);
  const V3 r0{x0 + inset, y + rise, zm}, r1{x1 - inset, y + rise, zm};
  both(out, {{{x0, y, z0}, {x1, y, z0}, r1, r0}}, c, tag);
  both(out, {{{x1, y, z1}, {x0, y, z1}, r0, r1}}, c, tag);
  both(out, {{{x0, y, z1}, {x0, y, z0}, r0, r0}}, c, tag);
  both(out, {{{x1, y, z0}, {x1, y, z1}, r1, r1}}, c, tag);
}

// ggp-buildings.ts:125
inline void pioneerLogCabin(MeshBuilder& out, const Fit& fit) {
  const Rgb LOG[3] = {{0.42, 0.33, 0.25}, {0.36, 0.28, 0.21}, {0.47, 0.38, 0.29}};
  const Rgb END{0.6, 0.5, 0.38};
  const Rgb ROOF{0.36, 0.24, 0.17};
  const double wood = surfaceTag("clapboard");
  const double hx = jsMin(fit.hx - 1, 9), hz = jsMin(fit.hz - 1, 3.8);
  const double PORCH = 3, WALL = 2.6, RISE = hz * 0.85;
  const double wx = hx - PORCH;
  int n = 0;
  for (double y = 0.17; y < WALL; y += 0.32) {
    n++;
    const Rgb& c = LOG[n % 3];
    for (double s : {-1.0, 1.0}) {
      strut(out, {-hx - 0.4, y, s * hz}, {wx + 0.4, y, s * hz}, 0.34, 0.32, c, wood, true);
      strut(out, {s < 0 ? -hx : wx, y + 0.16, -hz - 0.4}, {s < 0 ? -hx : wx, y + 0.16, hz + 0.4}, 0.34, 0.32, LOG[(n + 1) % 3], wood, true);
    }
  }
  for (double x : {-hx - 0.4, wx + 0.4}) for (double z : {-hz, hz}) box(out, x, WALL / 2, z, 0.02, WALL / 2, 0.16, END, wood);
  for (double x : {-hx, wx}) {
    for (double y = WALL; y < WALL + RISE - 0.2; y += 0.32) {
      const double w = hz * (1 - (y - WALL) / RISE);
      strut(out, {x, y, -w}, {x, y, w}, 0.3, 0.3, LOG[(int)std::floor(y * 3) % 3], wood, true);
    }
  }
  const double o = 0.6, xa = -hx - 0.7, xb = hx + 0.3;
  for (double s : {-1.0, 1.0}) {
    both(out, {{{xa, WALL - 0.2, s * (hz + o)}, {xb, WALL - 0.2, s * (hz + o)}, {xb, WALL + RISE, 0}, {xa, WALL + RISE, 0}}}, ROOF, surfaceTag("tile"));
    strut(out, {xa, WALL - 0.25, s * (hz + o)}, {xb, WALL - 0.25, s * (hz + o)}, 0.12, 0.12, {0.3, 0.22, 0.17}, wood);
  }
  strut(out, {xa, WALL + RISE + 0.05, 0}, {xb, WALL + RISE + 0.05, 0}, 0.18, 0.12, {0.28, 0.21, 0.17}, wood);
  for (double z : {-hz + 0.2, -hz / 3, hz / 3, hz - 0.2}) strut(out, {hx - 0.2, 0, z}, {hx - 0.2, WALL - 0.2, z}, 0.22, 0.22, LOG[1], wood);
  strut(out, {hx - 0.2, WALL - 0.15, -hz - 0.3}, {hx - 0.2, WALL - 0.15, hz + 0.3}, 0.26, 0.26, LOG[0], wood);
  box(out, (wx + hx) / 2, 0.1, 0, (hx - wx) / 2, 0.1, hz, {0.4, 0.32, 0.24}, wood);
  for (double x : {-hx + 1.6, -hx + 4.2}) box(out, x, 1.3, -hz - 0.2, 0.45, 0.5, 0.05, {0.33, 0.22, 0.16}, wood);
  box(out, wx - 1.4, 1, -hz - 0.2, 0.5, 1, 0.05, {0.3, 0.2, 0.14}, wood);
  box(out, wx + 0.18, 1, 0, 0.05, 1, 0.5, {0.3, 0.2, 0.14}, wood);
}

// ggp-buildings.ts:168
inline void anglersLodge(MeshBuilder& out, const Fit& fit) {
  const Rgb BOARD{0.3, 0.15, 0.13}, TRIM{0.24, 0.11, 0.1}, SHINGLE{0.24, 0.24, 0.24};
  const Rgb STONE[4] = {{0.42, 0.34, 0.3}, {0.36, 0.29, 0.26}, {0.47, 0.38, 0.33}, {0.32, 0.26, 0.24}};
  const double wood = surfaceTag("clapboard"), stone = 0;
  const double hx = jsMin(fit.hx - 0.5, 10), hz = jsMin(fit.hz - 0.5, 6);
  const double W = 3.2;
  const double lx0 = -hx, lx1 = 0.5;
  box(out, (lx0 + lx1) / 2, W / 2, 0, (lx1 - lx0) / 2, W / 2, hz - 1, BOARD, wood);
  for (double x : {lx0 + 1.6, lx0 + 3.2}) {
    box(out, x, 1.8, -hz + 0.95, 0.75, 0.75, 0.06, {0.15, 0.4, 0.22}, wood);
    box(out, x, 1.8, -hz + 0.93, 0.62, 0.62, 0.06, {0.14, 0.17, 0.19}, 0);
  }
  hipRoof(out, lx0 - 0.5, lx1, -hz + 0.5, hz - 0.5, W, 1.7, SHINGLE);
  for (double y = 0; y < W + 2.6; y += 0.35) box(out, lx0 + 1.2, y + 0.17, hz - 2, 0.6, 0.17, 0.6, STONE[(int)std::floor(y * 7) % 4], stone);
  box(out, lx0 + 1.2, W + 2.8, hz - 2, 0.25, 0.25, 0.25, {0.12, 0.12, 0.12}, 0);
  const double gx0 = 2.6, gx1 = hx, GR = 1.8;
  box(out, (gx0 + gx1) / 2, W / 2, 0, (gx1 - gx0) / 2, W / 2, hz, BOARD, wood);
  for (double x : {gx0 + 1.6, gx1 - 1.6}) box(out, x, 1.2, -hz - 0.05, 0.75, 1.2, 0.05, TRIM, wood);
  for (double s : {-1.0, 1.0}) {
    std::array<V3, 4> q = {{{gx0 - 0.3, W, -hz - 0.4}, {gx1 + 0.3, W, -hz - 0.4}, {gx1 + 0.3, W + GR, 0}, {gx0 - 0.3, W + GR, 0}}};
    for (V3& p : q) p = {p[0], p[1], p[2] * s};
    both(out, q, SHINGLE, surfaceTag("tile"));
  }
  const double gz = -hz - 0.05, gm = (gx0 + gx1) / 2, gw = (gx1 - gx0) / 2;
  both(out, {{{gx0, W, gz}, {gx1, W, gz}, {gm, W + GR, gz}, {gm, W + GR, gz}}}, BOARD, wood);
  for (int k = 1; k < 5; k++) {
    const double t = k / 5.0;
    strut(out, {gx0 + gw * t, W + 0.05, gz - 0.03}, {gm, W + GR * (1 - t) + 0.05, gz - 0.03}, 0.05, 0.05, TRIM, wood);
    strut(out, {gx1 - gw * t, W + 0.05, gz - 0.03}, {gm, W + GR * (1 - t) + 0.05, gz - 0.03}, 0.05, 0.05, TRIM, wood);
  }
  box(out, gm, W + 0.1, gz - 0.05, gw + 0.3, 0.1, 0.08, {0.55, 0.2, 0.15}, wood);
  const double ex0 = lx1, ex1 = gx0;
  int k = 0;
  for (double y = 0.15; y < W; y += 0.3) for (double x = ex0 + 0.2; x < ex1; x += 0.45) {
    k++;
    const bool door = std::fabs(x - (ex0 + ex1) / 2) < 0.7 && y < 2.4;
    if (door) continue;
    box(out, x + ((k % 2) * 0.2 - 0.1), y, -hz + 0.6, 0.24, 0.15, 0.25, STONE[k % 4], stone);
  }
  box(out, (ex0 + ex1) / 2, W / 2, -hz + 0.9, (ex1 - ex0) / 2, W / 2, 0.3, STONE[1], stone);
  box(out, (ex0 + ex1) / 2, 1.1, -hz + 0.4, 0.6, 1.1, 0.04, {0.42, 0.3, 0.2}, wood);
  prism(out, (ex0 + ex1) / 2, -hz + 0.4, 2.15, 2.4, 0.6, 8, {0.42, 0.3, 0.2}, wood);
}

// ggp-buildings.ts:251
inline void countyFairBuilding(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const Rgb BRICK{0.46, 0.33, 0.26}, SLAB{0.85, 0.85, 0.82};
  const double H = 5;
  { TowerFace f; f.kind = FaceKind::blank; f.wall = BRICK; f.material = "brick"; faceBand(out, ring, 0, H, f); }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = {0.16, 0.18, 0.2}; f.material = "glass"; faceBand(out, insetRing(ring, 0.05), H - 0.9, H, f); }
  const Ring slab = insetRing(ring, -2.4);
  { TowerFace f; f.kind = FaceKind::blank; f.wall = SLAB; f.material = "concrete"; faceBand(out, slab, H, H + 0.85, f); }
  capPolygon(out, slab, H + 0.85, {0.4, 0.4, 0.39}, surfaceTag("concrete"));
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()], A = slab[i], B = slab[(i + 1) % slab.size()];
    both(out, {{{a.x, H, a.z}, {b.x, H, b.z}, {B.x, H, B.z}, {A.x, H, A.z}}}, {0.7, 0.7, 0.68});
  }
}

// ggp-buildings.ts:277
inline void kahveKiosk(MeshBuilder& out, const Fit& fit) {
  const Rgb STUCCO{0.88, 0.87, 0.82}, GREEN{0.13, 0.27, 0.19}, GLASS{0.15, 0.18, 0.2};
  const Rgb ROOF{0.44, 0.17, 0.12}, WOODC{0.55, 0.36, 0.2};
  const double st = surfaceTag("stucco"), wood = surfaceTag("clapboard");
  const double hx = jsMin(fit.hx, 4.2), hz = jsMin(fit.hz, 3.8), H = 3.8;
  box(out, 0, H / 2, 0, hx, H / 2, hz, STUCCO, st);
  box(out, 0, H + 0.12, 0, hx + 0.2, 0.12, hz + 0.2, STUCCO, st);
  hipRoof(out, -hx - 0.45, hx + 0.45, -hz - 0.45, hz + 0.45, H + 0.24, jsMin(hx, hz) * 0.55, ROOF);
  const auto arch = [&](double u, char side, double s, double w, bool counter) {
    const auto put = [&](double a, double y, double hw, double hh, double d, const Rgb& c, double tag) {
      if (side == 'z') box(out, a, y, s * (hz + d), hw, hh, 0.05, c, tag);
      else box(out, s * (hx + d), y, a, 0.05, hh, hw, c, tag);
    };
    const double y0 = counter ? 1.1 : 0.8, y1 = 2.6;
    put(u, (y0 + y1) / 2, w / 2 + 0.1, (y1 - y0) / 2 + 0.05, 0.02, GREEN, wood);
    put(u, (y0 + y1) / 2, w / 2 - 0.05, (y1 - y0) / 2 - 0.05, 0.05, counter ? Rgb{0.08, 0.08, 0.09} : GLASS, 0);
    for (int k = 0; k < 4; k++) {
      const double a = (k / 4.0) * M_PI, b = ((k + 1) / 4.0) * M_PI;
      const double r = w / 2 + 0.05;
      const double ax = u + jsCos(a) * r, ay = y1 + jsSin(a) * r, bx = u + jsCos(b) * r, by = y1 + jsSin(b) * r;
      if (side == 'z') strut(out, {ax, ay, s * (hz + 0.04)}, {bx, by, s * (hz + 0.04)}, 0.1, 0.1, GREEN, wood);
      else strut(out, {s * (hx + 0.04), ay, ax}, {s * (hx + 0.04), by, bx}, 0.1, 0.1, GREEN, wood);
    }
    put(u, y1 + w * 0.22, w / 2 - 0.15, w * 0.2, 0.04, GLASS, 0);
    if (counter) put(u, y0 - 0.05, w / 2 + 0.25, 0.05, 0.25, {0.9, 0.9, 0.88}, st);
  };
  for (double u : {-hx * 0.5, hx * 0.5}) arch(u, 'z', 1, 1.3, false);
  arch(0, 'z', -1, 1.8, true);
  for (double u : {-hx * 0.55, hx * 0.55}) arch(u, 'z', -1, 1.1, false);
  for (double s : {-1.0, 1.0}) arch(0, 'x', s, 1.3, false);
  prism(out, 0, -hz - 0.12, 2.75, 2.8, 0.38, 14, WOODC, wood);
  box(out, 0, 3.05, -hz - 0.1, 0.38, 0.38, 0.03, WOODC, wood);
  for (double u : {-1.4, 1.4}) box(out, u, 1.7, -hz - 0.35, 0.4, 0.55, 0.03, {0.86, 0.78, 0.6}, wood);
  for (double u : {-hx + 0.6, hx - 0.6}) {
    box(out, u, 0.3, -hz - 0.5, 0.45, 0.3, 0.3, {0.6, 0.35, 0.25}, 0);
    prism(out, u, -hz - 0.5, 0.6, 1.2, 0.45, 7, {0.2, 0.36, 0.17}, 0, 0.2);
  }
}

}  // namespace ggp_ts

inline bool hasGgp(const std::string& k) { return k == "pioneerLogCabin" || k == "anglersLodge" || k == "countyFairBuilding" || k == "kahveKiosk"; }
inline bool buildGgp(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "pioneerLogCabin") ggp_ts::pioneerLogCabin(out, fit);
  else if (k == "anglersLodge") ggp_ts::anglersLodge(out, fit);
  else if (k == "countyFairBuilding") ggp_ts::countyFairBuilding(out, fit);
  else if (k == "kahveKiosk") ggp_ts::kahveKiosk(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
