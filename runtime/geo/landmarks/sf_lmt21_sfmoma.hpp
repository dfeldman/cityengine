// lmT21: sf/sfmoma.ts (sfmoma_151_third). Line-by-line; `// sfmoma.ts:N`. File-local names in geo::sf_lmt21_sfmoma_ts.
#pragma once
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "facade.hpp"
#include "models.hpp"
#include "fit.hpp"
#include "sf_lmt2_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_lmt21_sfmoma_ts {

inline const Rgb BRICK = materialColour("brick");  // :64
inline const Rgb BRICK_DARK{BRICK[0] * 0.58, BRICK[1] * 0.58, BRICK[2] * 0.58};
inline const Rgb STONE_LIGHT = materialColour("marble");
const Rgb STONE_DARK{0.15, 0.15, 0.16};
const Rgb FRP{0.99, 0.99, 0.97}, FRP_DARK{0.86, 0.86, 0.83}, ROOF{0.3, 0.29, 0.29}, GLASS_C{0.2, 0.26, 0.3}, OCULUS{0.42, 0.52, 0.56};  // :79
inline const double T_BRICK = surfaceTag("brick"), T_STONE = surfaceTag("ashlar");
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};  // :88

// :98
inline Ring rippleRing(const Ring& ring, double amp, double wavelength) {
  Ring out;
  double dist = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 1e-6) continue;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double nx = tz;
    const double nz = -tx;
    const double segs = jsMin(10, jsMax(1, jsRound(L / (wavelength / 3))));
    for (int k = 0; k < (int)segs; k++) {
      const double t = k / segs;
      const double d = dist + L * t;
      const double off = amp * jsSin((2 * M_PI * d) / wavelength);
      out.push_back({a.x + tx * L * t + nx * off, a.z + tz * L * t + nz * off});
    }
    dist += L;
  }
  return out;
}

// :122
inline void sfmoma_151_third(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 0));
  const double H = fit.height;
  const double W = e.L;
  const double ux = e.tx, uz = e.tz, vx = -e.nx, vz = -e.nz;
  const auto vOf = [&](const P2& p) -> double { return (p.x - e.mid.x) * vx + (p.z - e.mid.z) * vz; };
  const auto P = [&](double u, double v, double y) -> V3 { return {e.mid.x + ux * u + vx * v, y, e.mid.z + uz * u + vz * v}; };
  double D = -INFINITY;
  for (const P2& p : ring) D = jsMax(D, vOf(p));

  const auto slab = [&](double ua, double ub, double va, double vb, double y0, double y1, const Rgb& c, double tag) {  // :138
    const auto q = [&](double u, double v, double y) -> V3 { return P(u, v, y); };
    out.quad({q(ua, va, y0), q(ub, va, y0), q(ub, va, y1), q(ua, va, y1)}, V3{-vx, 0, -vz}, UV, c, tag);
    out.quad({q(ub, vb, y0), q(ua, vb, y0), q(ua, vb, y1), q(ub, vb, y1)}, V3{vx, 0, vz}, UV, c, tag);
    out.quad({q(ub, va, y0), q(ub, vb, y0), q(ub, vb, y1), q(ub, va, y1)}, V3{ux, 0, uz}, UV, c, tag);
    out.quad({q(ua, vb, y0), q(ua, va, y0), q(ua, va, y1), q(ua, vb, y1)}, V3{-ux, 0, -uz}, UV, c, tag);
    out.quad({q(ua, va, y1), q(ub, va, y1), q(ub, vb, y1), q(ua, vb, y1)}, V3{0, 1, 0}, UV, c, tag);
  };
  const auto tier = [&](double ua, double ub, double va, double vb, double y0, double y1) {  // :149
    const double band = jsMax(0.4, H * 0.025);
    slab(ua, ub, va, vb, y0, y1 - band, BRICK, T_BRICK);
    slab(ua + 0.3, ub - 0.3, va + 0.3, vb, y1 - band, y1, BRICK_DARK, T_BRICK);
  };
  const auto cutAt = [&](double ang, double yFront, double yBack) -> double {  // :163
    return (yFront + yBack) / 2 + ((yBack - yFront) / 2) * jsCos(ang);
  };
  const auto drum = [&](double cu, double cv, double r, double y0, double yFront, double yBack, int seg, int stripes, bool vertical) {  // :165
    for (int i = 0; i < seg; i++) {
      const double a0 = (i / (double)seg) * M_PI * 2;
      const double a1 = ((i + 1) / (double)seg) * M_PI * 2;
      const double am = (a0 + a1) / 2;
      const auto p = [&](double a) -> std::array<double, 2> { return {cu + jsSin(a) * r, cv + jsCos(a) * r}; };
      const auto p0 = p(a0);
      const auto p1 = p(a1);
      const V3 n{ux * jsSin(am) + vx * jsCos(am), 0, uz * jsSin(am) + vz * jsCos(am)};
      if (vertical) {
        out.quad({P(p0[0], p0[1], y0), P(p1[0], p1[1], y0), P(p1[0], p1[1], cutAt(a1, yFront, yBack)), P(p0[0], p0[1], cutAt(a0, yFront, yBack))},
                 n, UV, i % 2 == 0 ? STONE_LIGHT : STONE_DARK, T_STONE);
      } else {
        const double yc = cutAt(am, yFront, yBack);
        for (int k = 0; k < stripes; k++) {
          const double ya = y0 + ((yc - y0) * k) / stripes;
          const double yb = y0 + ((yc - y0) * (k + 1)) / stripes;
          out.quad({P(p0[0], p0[1], ya), P(p1[0], p1[1], ya), P(p1[0], p1[1], yb), P(p0[0], p0[1], yb)},
                   n, UV, k % 2 == 0 ? STONE_LIGHT : STONE_DARK, T_STONE);
        }
      }
    }
  };

  const double gy = H * 0.21;  // :195
  { TowerFace f; f.kind = FaceKind::blank; f.wall = GLASS_C; f.material = "glass"; faceBand(out, insetRing(ring, jsMax(1.5, W * 0.035)), 0, gy, f); }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = BRICK; f.material = "brick"; faceBand(out, ring, gy, H * 0.36, f); }  // :199
  capPolygon(out, ring, H * 0.36, ROOF, 0);
  tier(-W / 2 + 0.2, W / 2 - 0.2, 0.2, D * 0.1, gy, H * 0.44);  // :204
  tier(-W / 2, W / 2, D * 0.1, D * 0.19, gy, H * 0.64);
  for (double s : {-1.0, 1.0}) {
    tier(jsMin(s * W * 0.15, s * W * 0.5), jsMax(s * W * 0.15, s * W * 0.5), D * 0.19, D * 0.28, gy, H * 0.85);
    tier(jsMin(s * W * 0.13, s * W * 0.43), jsMax(s * W * 0.13, s * W * 0.43), D * 0.28, D * 0.36, gy, H);
  }
  tier(-W * 0.15, W * 0.15, D * 0.19, D * 0.36, gy, H * 0.5);
  const int cols = 9;  // :213
  for (int i = 0; i < cols; i++) {
    const double cu = -W * 0.42 + (W * 0.84 * i) / (cols - 1);
    drum(cu, W * 0.02, jsMax(0.45, W * 0.013), 0, gy, gy, 8, 6, false);
  }

  const double R = W * 0.19;  // :220
  const double cv = D * 0.24;
  drum(0, cv, R * 0.6, H * 0.36, H * 0.62, H * 0.62, 18, 9, false);
  const double yF = H * 1.15, yB = H * 1.8;
  const int seg = 32;
  drum(0, cv, R, H * 0.5, yF, yB, seg, 1, true);
  const double pitch = jsAtan2(yB - yF, 2 * R);  // :231
  const V3 nSlope{vx * jsSin(pitch), jsCos(pitch), vz * jsSin(pitch)};
  const double inner = R * 0.74;
  for (int i = 0; i < seg; i++) {
    const double a0 = (i / (double)seg) * M_PI * 2;
    const double a1 = ((i + 1) / (double)seg) * M_PI * 2;
    const auto qi = [&](double a, double rr) -> V3 {
      const double u = jsSin(a) * rr;
      const double v = jsCos(a) * rr;
      return P(u, cv + v, (yF + yB) / 2 + ((yB - yF) / 2) * (v / R));
    };
    out.quad({qi(a0, inner), qi(a1, inner), qi(a1, R), qi(a0, R)}, nSlope, UV, i % 2 == 0 ? STONE_LIGHT : STONE_DARK, T_STONE);
    out.quad({P(0, cv, (yF + yB) / 2), qi(a0, inner), qi(a1, inner), P(0, cv, (yF + yB) / 2)}, nSlope, UV, OCULUS, 0);
  }

  const double vSplit = D * 0.34;  // :268
  Ring rear;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double va = vOf(a);
    const double vb = vOf(b);
    if (va >= vSplit) rear.push_back(a);
    if ((va - vSplit) * (vb - vSplit) < 0) {
      const double t = (vSplit - va) / (vb - va);
      rear.push_back({a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t});
    }
  }
  const Ring rippled = rippleRing(rear, jsMax(1.2, W * 0.018), jsMax(10, W * 0.16));  // :291

  if (rippled.size() >= 3) {
    struct Terrace { double inset, y0, y1, floor; };
    const Terrace terraces[3] = {
      {0, H * 0.25, H * 1.75, H * 0.05},
      {jsMax(1.5, W * 0.035), H * 1.75, H * 2.05, H * 0.045},
      {jsMax(2.5, W * 0.07), H * 2.05, H * 2.25, H * 0.04},
    };
    bool havePrev = false;
    Ring prevFoot;
    std::vector<Ring> feet;
    for (const Terrace& t : terraces) {
      const Ring foot = t.inset > 0 ? offsetRing(rippled, -t.inset) : rippled;
      feet.push_back(foot);
      if (havePrev) capPolygon(out, prevFoot, t.y0, ROOF, 0);
      TowerFace f; f.kind = FaceKind::bands; f.wall = FRP; f.glass = FRP_DARK; f.floor = t.floor; f.solid = 0.97; f.depth = 0.1; f.material = "stucco";
      faceBand(out, foot, t.y0, t.y1, f);
      prevFoot = foot; havePrev = true;
    }
    if (havePrev) capPolygon(out, prevFoot, terraces[2].y1, ROOF, 0);

    const auto slot = [&](const Ring& foot, int edgeIdx, double y0, double y1) {  // :318
      if (edgeIdx >= (int)foot.size()) return;
      const EdgeAt ed = edgeAt(foot, edgeIdx);
      if (ed.L < 6) return;
      const double u0 = ed.L * 0.22;
      const double u1 = ed.L * 0.78;
      const auto Q = [&](double u, double y) -> V3 { return {ed.a.x + ed.tx * u + ed.nx * 0.05, y, ed.a.z + ed.tz * u + ed.nz * 0.05}; };
      out.quad({Q(u0, y0), Q(u1, y0), Q(u1, y1), Q(u0, y1)}, V3{ed.nx, 0, ed.nz}, UV, GLASS_C, 0);
    };
    slot(feet[0], 0, H * 0.55, H * 0.62);
    slot(feet[0], (int)std::floor(feet[0].size() / 2.0), H * 0.9, H * 0.98);
  }
}

}  // namespace sf_lmt21_sfmoma_ts
}  // namespace geo
