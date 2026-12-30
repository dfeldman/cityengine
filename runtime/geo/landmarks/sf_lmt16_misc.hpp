// lmT16: saintNicholasCathedral (sf/civic-center.ts) and deYoungHedges (sf/de-young.ts). Line-by-line; names live in geo::lmt16::misc_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "sf_de_young.hpp"
#include "sf_lmt1.hpp"
#include "sf_lmt2_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt16 {
namespace misc_ts {

// civic-center.ts:62
inline void saintNicholasCathedral(MeshBuilder& out, const Fit& fit) {
  const Rgb YELLOW{0.9, 0.82, 0.48}, WHITE{0.93, 0.92, 0.88}, SLATE{0.2, 0.22, 0.26}, TEAL{0.25, 0.55, 0.55};
  const double H = 9;
  {
    TowerSpec sp; sp.height = H;
    Tier t; t.to = H;
    t.face.kind = FaceKind::punched; t.face.wall = YELLOW; t.face.glass = Rgb{0.3, 0.26, 0.3}; t.face.pitch = 3.6; t.face.floor = H; t.face.solid = 0.65; t.face.arched = true; t.face.material = "clapboard";
    TierCornice tc; tc.depth = 0.2; tc.height = 0.25; tc.colour = WHITE; t.cornice = tc;
    sp.tiers.push_back(t);
    sp.roof = SLATE;
    Crown c; c.kind = "hip"; c.height = 4; c.inset = 0.2; c.colour = SLATE; c.material = "tile"; sp.crown = c;
    tower(out, fit, sp);
  }
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring));
  const double cb = surfaceTag("clapboard");
  const auto at = [&](double o, double& x, double& z) { x = e.mid.x + e.nx * o; z = e.mid.z + e.nz * o; };
  double x, z;
  at(-0.5, x, z);
  boxAlong(out, x, 8, z, 1.9, 8, 1.9, e.heading, YELLOW, cb);
  boxAlong(out, x, 14.5, z, 2.0, 0.15, 2.0, e.heading, WHITE, cb);
  at(1.42, x, z);
  boxAlong(out, x, 12.5, z, 0.45, 1.1, 0.04, e.heading, {0.22, 0.22, 0.24}, 0);
  boxAlong(out, x, 7, z, 1.0, 2.2, 0.04, e.heading, {0.3, 0.26, 0.3}, 0);
  boxAlong(out, x, 1.4, z, 0.8, 1.4, 0.04, e.heading, {0.45, 0.16, 0.12}, 0);
  at(-0.5, x, z);
  prism(out, x, z, 14.6, 21, 2.2, 4, SLATE, surfaceTag("tile"), 0.25);
  prism(out, x, z, 21, 21.6, 0.3, 12, TEAL, surfaceTag("copper"), 0.75);
  prism(out, x, z, 21.6, 22.4, 0.75, 12, TEAL, surfaceTag("copper"), 0.12);
  box(out, x, 23.2, z, 0.05, 0.8, 0.05, {0.78, 0.65, 0.3}, 0);
  box(out, x, 23.5, z, 0.32, 0.05, 0.05, {0.78, 0.65, 0.3}, 0);
}

// de-young.ts:179
inline void hedge(MeshBuilder& out, double cx, double cz, double y0, double tx, double tz, double hw, double hl, double h, const Rgb& c, double tag) {
  const double nx = -tz, nz = tx;
  const auto P = [&](double u, double v, double y) -> V3 { return {cx + tx * u + nx * v, y, cz + tz * u + nz * v}; };
  struct S { double u0, v0, u1, v1; V3 n; };
  const S sides[4] = {{hw, -hl, hw, hl, {tx, 0, tz}}, {-hw, hl, -hw, -hl, {-tx, 0, -tz}}, {-hw, -hl, hw, -hl, {-nx, 0, -nz}}, {hw, hl, -hw, hl, {nx, 0, nz}}};
  const double yb = y0 - 0.3, ye = y0 + h - 0.25;
  for (const S& s : sides) out.quad({{P(s.u0, s.v0, yb), P(s.u1, s.v1, yb), P(s.u1, s.v1, ye), P(s.u0, s.v0, ye)}}, s.n, UVQ, c, tag);
  const double i = 0.22;
  out.quad({{P(-hw + i, -hl + i, y0 + h), P(hw - i, -hl + i, y0 + h), P(hw - i, hl - i, y0 + h), P(-hw + i, hl - i, y0 + h)}}, {0, 1, 0}, UVQ, deyoung::shadeOf(c, 1.08), tag);
  const auto top = [&](double a0, double a1, double b0, double b1, double ai0, double ai1, double bi0, double bi1, const V3& n) {
    out.quad({{P(a0, a1, ye), P(b0, b1, ye), P(bi0, bi1, y0 + h), P(ai0, ai1, y0 + h)}}, n, UVQ, c, tag);
  };
  top(hw, -hl, hw, hl, hw - i, -hl + i, hw - i, hl - i, {tx * 0.7, 0.7, tz * 0.7});
  top(-hw, hl, -hw, -hl, -hw + i, hl - i, -hw + i, -hl + i, {-tx * 0.7, 0.7, -tz * 0.7});
  top(-hw, -hl, hw, -hl, -hw + i, -hl + i, hw - i, -hl + i, {-nx * 0.7, 0.7, -nz * 0.7});
  top(hw, hl, -hw, hl, hw - i, hl - i, -hw + i, hl - i, {nx * 0.7, 0.7, nz * 0.7});
}

// de-young-rings.ts:17 GARDEN_HEDGES
inline const std::vector<std::array<std::array<double, 2>, 2>> GARDEN_HEDGES = {
  {{{-5042.6, -2491.96}, {-5066.69, -2469.78}}}, {{{-5031.26, -2502.15}, {-5039.79, -2494.47}}},
  {{{-5069.6, -2467.22}, {-5078.68, -2458.49}}}, {{{-5032.79, -2520.41}, {-5008.57, -2467.96}}}};

// de-young.ts:129
inline void deYoungHedges(MeshBuilder& out, const Fit& fit) {
  const double leaf = surfaceTag("foliage");
  const Rgb COLOURS[6] = {{0.60, 0.76, 0.16}, {0.62, 0.12, 0.15}, {0.86, 0.46, 0.12}, {0.18, 0.34, 0.15}, {0.84, 0.68, 0.18}, {0.20, 0.42, 0.16}};
  struct Face { std::array<double, 2> a, b; std::vector<std::array<double, 2>> runs; };
  const std::vector<Face> faces = {
    {{-5017.31, -2473.45}, {-4949.48, -2412.03}, {{12, 32}, {66, 89}}},
    {{-4941.29, -2404.48}, {-4910.3, -2376.15}, {{14, 40}}},
  };
  const P2 SPHINXES[2] = {deyoung::M({-4952.0, -2424.8}), deyoung::M({-4965.0, -2436.8})};
  int k = 0;
  for (const Face& f : faces) {
    const P2 a = deyoung::M(f.a), b = deyoung::M(f.b);
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    const double nx = tz, nz = -tx;
    for (const auto& run : f.runs) {
      const double u0 = run[0], u1 = run[1];
      for (double u = u0; u <= u1; u += 3.0) {
        const Rgb& c = COLOURS[k++ % 6];
        const double h = 1.3 + 0.4 * (double)((k * 7) % 3) / 2;
        for (int s = 0; s < 3; s++) {
          const double n0 = 3 + s * 5.4, n1 = n0 + 5.0;
          const double cx = a.x + tx * u + nx * (n0 + n1) / 2, cz = a.z + tz * u + nz * (n0 + n1) / 2;
          bool skip = false;
          for (const P2& q : SPHINXES) if (std::fabs((q.x - cx) * tx + (q.z - cz) * tz) < 2.6 && std::fabs((q.x - cx) * nx + (q.z - cz) * nz) < 5.0) { skip = true; break; }
          if (skip) continue;
          const double g = fit.groundAt ? fit.groundAt(cx, cz) : 0.5;
          hedge(out, cx, cz, g, tx, tz, 0.65, (n1 - n0) / 2, h, c, leaf);
        }
      }
    }
  }
  for (const auto& line : GARDEN_HEDGES) {
    const P2 p = deyoung::M(line[0]), q = deyoung::M(line[1]);
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    const double steps = jsMax(1, jsRound(L / 6));
    for (int s = 0; s < steps; s++) {
      const double m0 = s / steps, m1 = (s + 1) / steps;
      const double cx = p.x + (q.x - p.x) * (m0 + m1) / 2, cz = p.z + (q.z - p.z) * (m0 + m1) / 2;
      const double g = fit.groundAt ? fit.groundAt(cx, cz) : 0.5;
      hedge(out, cx, cz, g, (q.x - p.x) / L, (q.z - p.z) / L, (L / steps) / 2 + 0.3, 0.6, 1.8, {0.16, 0.30, 0.13}, leaf);
    }
  }
}

}  // namespace misc_ts

// batteries.ts:580 BATTERIES.batteryBoutelle = batteryCrosby, :581 batteryCranston = batteryGodfrey
inline bool hasMisc(const std::string& k) { return k == "saintNicholasCathedral" || k == "deYoungHedges" || k == "batteryBoutelle" || k == "batteryCranston"; }
inline bool buildMisc(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "saintNicholasCathedral") misc_ts::saintNicholasCathedral(out, fit);
  else if (k == "deYoungHedges") misc_ts::deYoungHedges(out, fit);
  else if (k == "batteryBoutelle") lmt1::build("batteryCrosby", out, fit);
  else if (k == "batteryCranston") lmt1::build("batteryGodfrey", out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
