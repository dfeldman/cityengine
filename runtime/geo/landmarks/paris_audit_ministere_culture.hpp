// paris/audit/ministere-culture.ts — ministereCulture (1er, rue des Bons-Enfants; Francis Soler's stainless-steel resille over a
// limestone block), line by line. `// ministere-culture.ts:N` tags on every block. Uses facade.hpp facade() (whole), models.hpp
// surfaceTag, fit.hpp Fit, mesh_builder.hpp quad, jsnum.hpp jsHypot/jsOr1/jsRound/jsMax/jsMin. File-local names live in
// geo::ministere_culture_ts; the export is geo::audit_ministere_culture.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <set>
#include <vector>
#include "facade.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"

namespace geo {

namespace ministere_culture_ts {  // ministere-culture.ts's file-local names

// ministere-culture.ts:25 — B: the stone block's storeys (ground, six, attic), mansard height, shopfront bay width
inline constexpr double B_GROUND = 1, B_SHAFT = 6, B_ATTIC = 1, B_MANSARD = 3.0, B_SHOP_BAY = 3.6;

// ministere-culture.ts:27 — LACE: panel width, metres out, simplifier tolerance, edge limits, storey range, variants
inline constexpr double LACE_PANEL_W = 2.7, LACE_OUT = 0.75, LACE_TOL = 0.7, LACE_MIN_EDGE = 1.2, LACE_HULL_TOL = 1.2;
inline constexpr double LACE_FROM = 1, LACE_TO = 7, LACE_VARIANTS = 16;

// ministere-culture.ts:28 — colours and the NET surface tag
inline constexpr Rgb STEEL{0.82, 0.85, 0.88};
inline constexpr Rgb SLATE{0.36, 0.39, 0.42};
inline const double NET = surfaceTag("net");

// ministere-culture.ts:33 — dpRun: one open run of Douglas–Peucker (the TS `run` closure, indices modulo the ring length)
inline void dpRun(const Ring& ring, long n, double tol, long s, long e, std::set<long>& keep) {
  const P2 a = ring[s % n], b = ring[e % n];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  long far = -1;
  double fd = tol;
  for (long k = s + 1; k < e; k++) {
    const P2 p = ring[k % n];
    const double d = std::fabs((b.x - a.x) * (a.z - p.z) - (a.x - p.x) * (b.z - a.z)) / L;
    if (d > fd) { fd = d; far = k; }
  }
  if (far >= 0) {
    keep.insert(far % n);
    dpRun(ring, n, tol, s, far, keep);
    dpRun(ring, n, tol, far, e, keep);
  }
}

// ministere-culture.ts:33 — simplify: Douglas–Peucker on a closed ring (indices kept)
inline Ring simplify(const Ring& ring, double tol) {
  const long n = (long)ring.size();
  // start from the two points furthest apart so the closed ring splits into two open runs
  long ia = 0, ib = 0;
  double best = -1;
  for (long i = 0; i < n; i++)
    for (long j = i + 1; j < n; j++) {
      const double d = jsHypot({ring[i].x - ring[j].x, ring[i].z - ring[j].z});
      if (d > best) { best = d; ia = i; ib = j; }
    }
  std::set<long> keep{ia, ib};
  dpRun(ring, n, tol, ia, ib, keep);
  dpRun(ring, n, tol, ib, ia + n, keep);
  Ring out;
  for (long k : keep) out.push_back(ring[k]);  // TS: sort by index, which the set already is
  return out;
}

// ministere-culture.ts:58 — crossHull: the monotone chain's cross product
inline double crossHull(const P2& o, const P2& a, const P2& b) { return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x); }

// ministere-culture.ts:58 — hull: convex hull (monotone chain), anticlockwise
inline Ring hull(const Ring& pts) {
  Ring s = pts;
  std::sort(s.begin(), s.end(), [](const P2& a, const P2& b) { return a.x < b.x || (a.x == b.x && a.z < b.z); });
  Ring lo, up;
  for (const P2& p : s) {
    while (lo.size() >= 2 && crossHull(lo[lo.size() - 2], lo.back(), p) <= 0) lo.pop_back();
    lo.push_back(p);
  }
  std::reverse(s.begin(), s.end());  // TS: s.reverse() in place
  for (const P2& p : s) {
    while (up.size() >= 2 && crossHull(up[up.size() - 2], up.back(), p) <= 0) up.pop_back();
    up.push_back(p);
  }
  if (!lo.empty()) lo.pop_back();  // TS: slice(0, -1)
  if (!up.empty()) up.pop_back();
  lo.insert(lo.end(), up.begin(), up.end());
  return lo;
}

// ministere-culture.ts:67 — distToHull: distance from p to the nearest edge of the hull h
inline double distToHull(const P2& p, const Ring& h) {
  double d = INFINITY;
  const size_t m = h.size();
  for (size_t i = 0; i < m; i++) {
    const P2 a = h[i], b = h[(i + 1) % m];
    const double L2 = jsOr1(std::pow(b.x - a.x, 2.0) + std::pow(b.z - a.z, 2.0));
    const double t = jsMax(0, jsMin(1, ((p.x - a.x) * (b.x - a.x) + (p.z - a.z) * (b.z - a.z)) / L2));
    d = jsMin(d, jsHypot({p.x - a.x - t * (b.x - a.x), p.z - a.z - t * (b.z - a.z)}));
  }
  return d;
}

// ministere-culture.ts:79 — lace: one NET quad per panel per storey, on the street (hull) edges of the outline
inline void lace(MeshBuilder& out, const Ring& ring, double storeyH) {
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    area += a.x * b.z - b.x * a.z;
  }
  const Ring r = area >= 0 ? ring : Ring(ring.rbegin(), ring.rend());
  const Ring line = simplify(r, LACE_TOL);
  const Ring h = hull(r);
  const long n = (long)line.size();
  std::vector<bool> onHull(line.size());
  for (size_t i = 0; i < line.size(); i++) onHull[i] = distToHull(line[i], h) < LACE_HULL_TOL;
  // outward unit normal of edge i (anticlockwise ring: the right-hand side of the direction of travel)
  auto nrm = [&](long i) -> P2 {
    const P2 a = line[i], b = line[(i + 1) % n];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    return P2{(b.z - a.z) / L, -(b.x - a.x) / L};
  };
  // a mitred offset vertex, so neighbouring runs meet round the rounded corners
  auto off = [&](long i) -> P2 {
    const P2 n0 = nrm((i - 1 + n) % n), n1 = nrm(i);
    const P2 m{n0.x + n1.x, n0.z + n1.z};
    const double ml = jsOr1(jsHypot({m.x, m.z}));
    const double k = LACE_OUT / jsMax(0.5, (m.x * n1.x + m.z * n1.z) / ml);
    return P2{line[i].x + (m.x / ml) * k, line[i].z + (m.z / ml) * k};
  };
  long panel = 0;
  for (long i = 0; i < n; i++) {
    const long j = (i + 1) % n;
    if (!onHull[i] || !onHull[j]) continue;
    const P2 a = off(i), b = off(j);
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < LACE_MIN_EDGE) continue;
    const P2 N = nrm(i);
    const double cols = jsMax(1, jsRound(L / LACE_PANEL_W));
    for (long c = 0; c < (long)cols; c++) {
      const P2 p0{a.x + ((b.x - a.x) * c) / cols, a.z + ((b.z - a.z) * c) / cols};
      const P2 p1{a.x + ((b.x - a.x) * (c + 1)) / cols, a.z + ((b.z - a.z) * (c + 1)) / cols};
      for (long s = (long)LACE_FROM; s < (long)LACE_TO; s++) {
        const double y0 = s * storeyH, y1 = (s + 1) * storeyH;
        // TS: ((panel++ * 2654435761) >>> 0) % variants
        const uint32_t vv = (uint32_t)((uint64_t)panel * 2654435761ULL) % (uint32_t)LACE_VARIANTS;
        panel++;
        const double v = vv;
        // the wall runs a -> b along +t; seen from outside (-N looking in) that is left to right, as the quad wants
        out.quad({V3{p0.x, y0, p0.z}, V3{p1.x, y0, p1.z}, V3{p1.x, y1, p1.z}, V3{p0.x, y1, p0.z}}, V3{N.x, 0, N.z},
                 std::array<V2, 4>{{{-2, v}, {-1, v}, {-1, v + 1}, {-2, v + 1}}}, STEEL, NET);
      }
    }
  }
}

}  // namespace ministere_culture_ts

namespace audit_ministere_culture {

// ministere-culture.ts:124 — ministereCulture(out, fit): the stone block as facade(), then the resille on its hull
inline void ministereCulture(MeshBuilder& out, const Fit& fit) {
  using ministere_culture_ts::B_GROUND;
  using ministere_culture_ts::B_SHAFT;
  using ministere_culture_ts::B_ATTIC;
  using ministere_culture_ts::B_MANSARD;
  using ministere_culture_ts::B_SHOP_BAY;
  using ministere_culture_ts::SLATE;
  using ministere_culture_ts::lace;
  const double total = B_GROUND + B_SHAFT + B_ATTIC;
  const double H = fit.height > 3 ? fit.height : 29;
  // ministere-culture.ts:127 — the footprint, or a rectangle from hx/hz when the fit has no ring
  const Ring ring = (fit.ring && fit.ring->size() >= 3)
                        ? *fit.ring
                        : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double longest = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    longest = jsMax(longest, jsHypot({b.x - a.x, b.z - a.z}));
  }
  // ministere-culture.ts:131 — the stone block: shopfront ground, six balanced storeys, attic, mansard crown
  FacadeSpec spec;
  Ground ground;
  ground.kind = "shopfronts";
  ground.bays = jsMax(3, jsRound(longest / B_SHOP_BAY));
  ground.storeys = B_GROUND;
  ground.material = "limestone";
  spec.ground = ground;
  Shaft shaft;
  shaft.storeys = B_SHAFT;
  shaft.windows = "balanced";
  shaft.material = "limestone";
  spec.shaft = shaft;
  Top top;
  top.kind = "attic";
  top.storeys = B_ATTIC;
  top.material = "limestone";
  spec.top = top;
  spec.bands = Bands{"cornice", "cornice", "cornice"};
  Crown crown;
  crown.kind = "mansard";
  crown.height = B_MANSARD;
  crown.inset = 1.0;
  crown.colour = SLATE;
  crown.dormers = 3;
  spec.crown = crown;
  spec.material = "limestone";
  facade(out, fit, spec);
  lace(out, ring, H / total);
}

}  // namespace audit_ministere_culture

}  // namespace geo
