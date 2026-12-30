// landmarks/paris/versailles/neptune.ts — versaillesNeptune (the Bassin de Neptune: a pilastered wall, 22 vases on piers, groups'
// plinths, a terrace and stairs, turf terraces round the rim). `// neptune.ts:N` tags.
// Side channel: out.water (the lames' sheets and the splash) goes to MeshBuilder.water; formerly documented no-ops.
#pragma once
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "../js_atrig.hpp"
#include "../jsnum.hpp"
#include "column.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"

namespace geo {

namespace neptune_ts {
// neptune.ts:21-44 NEPTUNE: the wall, its thickness, the share the ends keep clear, the plinth course and its projection
constexpr double N_WALL = 4.2, N_THICK = 2.4, N_END_CLEAR = 1.2, N_PLINTH = 1.1, N_PLINTH_OUT = 0.3;
// the string course: height share of the wall, projection, thickness; the cornice's height and projection
constexpr double N_STRING = 0.58, N_STRING_OUT = 0.2, N_STRING_H = 0.3, N_CORNICE = 0.5, N_CORNICE_OUT = 0.45;
// pilasters between the bays: width, projection
constexpr double N_PILASTER = 0.7, N_PILASTER_OUT = 0.22;
// the tablette's balustrade: height, baluster spacing and section, rail height
constexpr double N_BAL_H = 1.05, N_BAL_STEP = 0.55, N_BAL_SEC = 0.12, N_BAL_RAIL = 0.14;
// the vases: count, pier width and height, urn height and radius
constexpr int N_VASES_COUNT = 22;
constexpr double N_VASES_PIER = 0.9, N_VASES_PIER_H = 1.35, N_VASES_URN = 1.9, N_VASES_R = 0.42;
// the groups' plinths on the wall's face: offset along the wall, width, height over the basin edge, projection into the basin
struct Group {
  double u, w, h, out;
};
constexpr Group N_GROUPS[5] = {{0, 9, 2.6, 2.4}, {-29, 5.5, 2.1, 1.8}, {29, 5.5, 2.1, 1.8}, {-50, 4.4, 1.8, 1.5}, {50, 4.4, 1.8, 1.5}};
// the terrace behind the wall (depth), the grass slope's steepness, the stair: width, riser, tread, inset from each end
constexpr double N_TERRACE = 9, N_SLOPE = 2.2;
constexpr double N_STAIR_W = 3.2, N_STAIR_RISER = 0.17, N_STAIR_TREAD = 0.32, N_STAIR_INSET = 5;
// the lames: a sheet per bay, its width share of the bay, its speed out, the splash radius
constexpr double N_LAMES_SHARE = 0.45, N_LAMES_OUT = 0.25, N_LAMES_SPLASH = 0.55;
// the amphitheatre round the arc: terraces, each one's width and rise; the curb's width and height
constexpr int N_TIERS = 3;
constexpr double N_TIER_W = 3.4, N_TIER_RISE = 0.7, N_CURB = 0.45, N_CURB_H = 0.35;
// colours (darkStone is declared in NEPTUNE but never read)
constexpr const char* N_STONE = "#d6cdb6";
constexpr const char* N_LEAD = "#4f5753";
constexpr const char* N_GRASS = "#4a6b30";
constexpr const char* N_GRASS2 = "#3f5e2a";
constexpr const char* N_STAIR_COL = "#cfc6af";
// the water level and the wall's face shift into the basin from the hull's edge
constexpr double N_WATER = -0.15, N_FACE_SHIFT = 7;

// neptune.ts:46 cross product of (o→a) and (o→b)
inline double cross(const P2& o, const P2& a, const P2& b) { return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x); }

// neptune.ts:47 monotone-chain convex hull (anticlockwise, no repeated end point)
inline Ring hull(const Ring& ps) {
  Ring s = ps;
  std::stable_sort(s.begin(), s.end(), [](const P2& a, const P2& b) { return a.x < b.x || (a.x == b.x && a.z < b.z); });
  Ring lo, up;
  for (const P2& p : s) {
    while (lo.size() >= 2 && cross(lo[lo.size() - 2], lo.back(), p) <= 0) lo.pop_back();
    lo.push_back(p);
  }
  for (auto it = s.rbegin(); it != s.rend(); ++it) {
    const P2& p = *it;
    while (up.size() >= 2 && cross(up[up.size() - 2], up.back(), p) <= 0) up.pop_back();
    up.push_back(p);
  }
  Ring r;
  for (size_t i = 0; i + 1 < lo.size(); i++) r.push_back(lo[i]);
  for (size_t i = 0; i + 1 < up.size(); i++) r.push_back(up[i]);
  return r;
}
}  // namespace neptune_ts

// neptune.ts:55-178 the basin's south wall, its vases and groups, the terrace and stairs, the rim terraces and the lames
inline void versaillesNeptune(MeshBuilder& out, const Fit& fit) {
  using namespace neptune_ts;
  const double y = fit.grade.value_or(0);
  const Rgb STONE = hex(N_STONE), LEAD = hex(N_LEAD);
  const double ASH = surfaceTag("ashlar");
  // neptune.ts:59-60 the footprint ring (or the box of hx, hz)
  const Ring ring = (fit.ring && fit.ring->size() > 2) ? *fit.ring
                    : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double sumX = 0, sumZ = 0;
  for (const P2& p : ring) { sumX += p.x; sumZ += p.z; }
  const P2 c{sumX / ring.size(), sumZ / ring.size()};
  // neptune.ts:63-66 the wall: the hull's longest edge
  const Ring h = hull(ring);
  size_t bi = 0;
  double bl = 0;
  for (size_t i = 0; i < h.size(); i++) {
    const P2 p = h[i], q = h[(i + 1) % h.size()];
    const double l = jsHypot({q.x - p.x, q.z - p.z});
    if (l > bl) { bl = l; bi = i; }
  }
  const P2 A = h[bi], B = h[(bi + 1) % h.size()];
  double tx = (B.x - A.x) / bl, tz = (B.z - A.z) / bl;
  double nx = -tz, nz = tx;
  if ((c.x - A.x) * nx + (c.z - A.z) * nz < 0) { nx = -nx; nz = -nz; tx = -tx; tz = -tz; }
  // neptune.ts:69-71 the wall's own frame: u along the wall, v from its face into the basin
  const P2 M{(A.x + B.x) / 2 + nx * N_FACE_SHIFT, (A.z + B.z) / 2 + nz * N_FACE_SHIFT};
  auto W = [&](double u, double v) -> P2 { return P2{M.x + tx * u + nx * v, M.z + tz * u + nz * v}; };
  const double heading = jsAtan2(-tz, tx);
  const double Lh = bl / 2 - N_END_CLEAR;
  // neptune.ts:76 a box in the wall's frame: u0..u1 along, v0..v1 from the face, heights over the base
  auto bx = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& col, double tag = 0) {
    const P2 m = W((u0 + u1) / 2, (v0 + v1) / 2);
    boxAlong(out, m.x, y + (y0 + y1) / 2, m.z, (u1 - u0) / 2, (y1 - y0) / 2, (v1 - v0) / 2, heading, col, tag);
  };
  const double H = N_WALL;
  // neptune.ts:81-84 the wall's body, its plinth course, the string course and the cornice
  bx(-Lh, Lh, -N_THICK, 0, -0.5, H, STONE, ASH);
  bx(-Lh, Lh, 0, N_PLINTH_OUT, -0.5, N_PLINTH, shade(STONE, 0.9), ASH);
  bx(-Lh, Lh, 0, N_STRING_OUT, H * N_STRING, H * N_STRING + N_STRING_H, shade(STONE, 1.04), ASH);
  bx(-Lh, Lh, -0.6, N_CORNICE_OUT, H - N_CORNICE, H, shade(STONE, 1.06), ASH);
  // neptune.ts:87-94 the bays: a vase on a pier over every pilaster
  const int nv = N_VASES_COUNT;
  const double pitch = (2 * Lh - N_VASES_PIER * 2) / (nv - 1);
  auto uv = [&](int k) -> double { return -Lh + N_VASES_PIER + k * pitch; };
  for (int k = 0; k < nv; k++) {
    const double u = uv(k);
    bx(u - N_PILASTER / 2, u + N_PILASTER / 2, 0, N_PILASTER_OUT, N_PLINTH, H - N_CORNICE, shade(STONE, 1.03), ASH);
  }
  // neptune.ts:97-106 the tablette: a plinth, the balustrade rails and balusters between the piers
  bx(-Lh, Lh, -0.5, 0.35, H, H + 0.18, shade(STONE, 1.08), ASH);
  const double by0 = H + 0.18;
  bx(-Lh, Lh, -0.2, 0.2, by0, by0 + N_BAL_RAIL, STONE, ASH);
  bx(-Lh, Lh, -0.22, 0.22, by0 + N_BAL_H - N_BAL_RAIL, by0 + N_BAL_H, STONE, ASH);
  for (double u = -Lh + 0.3; u < Lh - 0.2; u += N_BAL_STEP) {
    bool atPier = false;
    for (int k = 0; k < nv; k++) {
      if (std::fabs(u - uv(k)) < N_VASES_PIER * 0.7) { atPier = true; break; }
    }
    if (atPier) continue;
    bx(u - N_BAL_SEC / 2, u + N_BAL_SEC / 2, -N_BAL_SEC / 2, N_BAL_SEC / 2, by0 + N_BAL_RAIL, by0 + N_BAL_H - N_BAL_RAIL, shade(STONE, 1.02));
  }
  // neptune.ts:107-110 the urn profile: [radius, height], the heights scaled to the urn's height
  const double vr = N_VASES_R;
  std::vector<std::pair<double, double>> urn = {{0.0, 0}, {vr * 0.55, 0}, {vr * 0.55, 0.15}, {vr * 0.4, 0.3}, {vr * 0.75, 0.55},
                                                {vr * 1.05, 0.95}, {vr, 1.35}, {vr * 0.6, 1.65}, {vr * 0.7, 1.75}, {0, 1.78}};
  for (auto& rt : urn) rt.second = rt.second * (N_VASES_URN / 1.78);
  // neptune.ts:111-116 each vase: its pier, the cap, the urn on top
  for (int k = 0; k < nv; k++) {
    const double u = uv(k);
    const P2 p = W(u, 0);
    bx(u - N_VASES_PIER / 2, u + N_VASES_PIER / 2, -N_VASES_PIER / 2, N_VASES_PIER / 2, by0, by0 + N_VASES_PIER_H, shade(STONE, 1.05), ASH);
    bx(u - N_VASES_PIER * 0.6, u + N_VASES_PIER * 0.6, -N_VASES_PIER * 0.6, N_VASES_PIER * 0.6, by0 + N_VASES_PIER_H,
       by0 + N_VASES_PIER_H + 0.12, shade(STONE, 1.1), ASH);
    LatheProfile prof;
    for (const auto& rt : urn) prof.push_back({rt.first, y + by0 + N_VASES_PIER_H + 0.12 + rt.second});
    column_ts::lathe(out, p.x, p.z, prof, 10, LEAD);
  }
  // neptune.ts:118-122 the groups' plinths: a stepped base from the basin floor, a cap
  for (const Group& g : N_GROUPS) {
    bx(g.u - g.w / 2, g.u + g.w / 2, 0, g.out, -0.5, g.h, shade(STONE, 0.95), ASH);
    bx(g.u - g.w / 2 - 0.25, g.u + g.w / 2 + 0.25, 0, g.out + 0.25, g.h, g.h + 0.22, shade(STONE, 1.08), ASH);
    bx(g.u - g.w / 2 - 0.2, g.u + g.w / 2 + 0.2, 0, g.out + 0.2, -0.5, 0.45, shade(STONE, 0.85), ASH);
  }
  // neptune.ts:124-136 the terrace behind, and the grass falling from it in segments
  const double tb = -N_THICK, tT = tb - N_TERRACE;
  bx(-Lh - 2, Lh + 2, tT, tb, -0.5, H, shade(STONE, 0.78), surfaceTag("setts"));
  const double run = H * N_SLOPE;
  const Rgb GR = hex(N_GRASS), GR2 = hex(N_GRASS2);
  const double nseg = std::ceil((2 * Lh + 4) / 12);
  for (int s = 0; s < nseg; s++) {
    const double u0 = -Lh - 2 + (s / nseg) * (2 * Lh + 4), u1 = -Lh - 2 + ((s + 1) / nseg) * (2 * Lh + 4);
    auto Pt = [&](double u, double v, double yy) -> V3 { const P2 q = W(u, v); return {q.x, y + yy, q.z}; };
    out.quad({{Pt(u0, tT, H - 0.05), Pt(u1, tT, H - 0.05), Pt(u1, tT - run, -0.2), Pt(u0, tT - run, -0.2)}}, {-nx, 0.4, -nz}, UVQ,
             (s % 2 != 0) ? GR : GR2, 0);
  }
  // neptune.ts:137-145 a stair at each end
  const double nst = std::ceil((H - 0.3) / N_STAIR_RISER);
  for (int sgn : {-1, 1}) {
    const double uc = sgn * (Lh - N_STAIR_INSET);
    for (int i = 0; i < nst; i++) {
      const double top = H - (i + 1) * N_STAIR_RISER;
      if (top < 0) break;
      bx(uc - N_STAIR_W / 2, uc + N_STAIR_W / 2, tT - i * N_STAIR_TREAD - N_STAIR_TREAD, tT - i * N_STAIR_TREAD, -0.4, top + 0.0,
         hex(N_STAIR_COL), ASH);
    }
  }
  // neptune.ts:147-160 the amphitheatre round the arc: outward normals per ring point
  const size_t rn = ring.size();
  std::vector<P2> nrm(rn);
  for (size_t i = 0; i < rn; i++) {
    const P2 a = ring[(i + rn - 1) % rn], b = ring[(i + 1) % rn];
    double ex = b.x - a.x, ez = b.z - a.z;
    double l = jsHypot({ex, ez});
    if (l == 0 || std::isnan(l)) l = 1;
    ex /= l; ez /= l;
    double ox = ez, oz = -ex;
    if ((ring[i].x - c.x) * ox + (ring[i].z - c.z) * oz < 0) { ox = -ox; oz = -oz; }
    nrm[i] = P2{ox, oz};
  }
  auto vOf = [&](const P2& p) -> double { return (p.x - M.x) * nx + (p.z - M.z) * nz; };
  auto offs = [&](size_t i, double d) -> P2 { return P2{ring[i].x + nrm[i].x * d, ring[i].z + nrm[i].z * d}; };
  for (size_t i = 0; i < rn; i++) {
    const size_t j = (i + 1) % rn;
    const P2 p = ring[i], q = ring[j];
    if (vOf(p) < 1.5 || vOf(q) < 1.5) continue;
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.4) continue;
    const double hd = jsAtan2(-(q.z - p.z), q.x - p.x);
    // the curb along the edge, on the basin side
    const P2 mid{(p.x + q.x) / 2 + nrm[i].x * N_CURB / 2, (p.z + q.z) / 2 + nrm[i].z * N_CURB / 2};
    boxAlong(out, mid.x, y + N_CURB_H / 2 - 0.1, mid.z, L / 2 + 0.05, N_CURB_H / 2 + 0.1, N_CURB / 2, hd, STONE, ASH);
    for (int k = 0; k < N_TIERS; k++) {
      const double d0 = N_CURB + k * N_TIER_W, d1 = d0 + N_TIER_W;
      const double y0 = N_CURB_H + k * N_TIER_RISE, y1 = y0 + N_TIER_RISE;
      const P2 a0 = offs(i, d0), b0 = offs(j, d0), a1 = offs(i, d1), b1 = offs(j, d1);
      const Rgb col = ((i + k) % 2 != 0) ? GR : GR2;
      // the tread (a gentle slope up), then the riser's face
      out.quad({{{a0.x, y + y0 - 0.05, a0.z}, {b0.x, y + y0 - 0.05, b0.z}, {b1.x, y + y1 - 0.2, b1.z}, {a1.x, y + y1 - 0.2, a1.z}}},
               {0, 1, 0}, UVQ, col, 0);
      out.quad({{{a1.x, y + y1 - 0.2, a1.z}, {b1.x, y + y1 - 0.2, b1.z}, {b1.x, y + y1, b1.z}, {a1.x, y + y1, a1.z}}},
               {nrm[i].x, 0, nrm[i].z}, UVQ, shade(col, 0.8), 0);
    }
  }
  // neptune.ts:165 the lames: a sheet from the string course over every bay (the middle ones leave a gap for the groups' plinths)
  const double lipY = y + H * N_STRING + N_STRING_H;
  for (int k = 0; k < nv - 1; k++) {
    const double u = (uv(k) + uv(k + 1)) / 2;
    bool skip = false;
    for (const Group& g : N_GROUPS) {
      if (std::fabs(u - g.u) < g.w / 2 + 0.4) { skip = true; break; }
    }
    if (skip) continue;
    const double w = pitch * N_LAMES_SHARE;  // :170
    const P2 a = W(u - w / 2, N_STRING_OUT), b = W(u + w / 2, N_STRING_OUT);
    const double right = (b.z - a.z) * nx - (b.x - a.x) * nz;  // :172 a to b has the basin on its right
    const P2 p = right > 0 ? a : b, q = right > 0 ? b : a;
    out.water.push_back(water::sheetF({p.x, lipY, p.z}, {q.x, lipY, q.z}, N_LAMES_OUT, lipY - y - N_WATER));
    const P2 s = W(u, N_STRING_OUT + 0.5);
    out.water.push_back(water::splashF({s.x, y + N_WATER, s.z}, N_LAMES_SPLASH));
  }
}

}  // namespace geo
