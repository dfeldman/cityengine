// sf/de-young.ts — deYoungMuseum only (line-by-line). `// de-young.ts:N` tags on every block.
// deYoungHedges is a separate row and is not ported here. The outline data is in sf_de_young_rings.hpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>
#include "../earcut.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "sf_de_young_rings.hpp"

namespace geo {
namespace deyoung {  // de-young.ts module scope

// de-young.ts:34-40
constexpr Rgb COPPER{0.30, 0.21, 0.15};
constexpr Rgb COPPER_DARK{0.22, 0.16, 0.12};
constexpr Rgb ROOF{0.21, 0.19, 0.18};
constexpr Rgb GLASS{0.20, 0.24, 0.27};
constexpr Rgb SKYLIGHT{0.55, 0.62, 0.66};
constexpr Rgb SOFFIT{0.26, 0.19, 0.14};
constexpr Rgb COURT_FLOOR{0.22, 0.25, 0.19};
// de-young.ts:42 the roof, OSM's height
constexpr double H = 13;
// de-young.ts:44 the glazed ground floor, set back under the copper
constexpr double GROUND = 4.4;
constexpr double SETBACK = 1.4;

// de-young.ts:48 the model's placement, in city metres
constexpr std::array<double, 2> ANCHOR{-4984.74, -2392.48};
const double ROT = (138 * M_PI) / 180;
const double CR = jsCos(ROT);
const double SR = jsSin(ROT);

// de-young.ts:52 a city point (x east, z north) into the model's frame
inline P2 M(const std::array<double, 2>& p) {
  const double dx = p[0] - ANCHOR[0];
  const double dz = p[1] - ANCHOR[1];
  return P2{dx * CR - dz * SR, dx * SR + dz * CR};
}
// de-young.ts:56
inline std::vector<P2> ring(const R2& r) {
  std::vector<P2> res;
  for (const auto& p : r) res.push_back(M(p));
  return res;
}

// de-young.ts:206 the three skylight bands, in city metres
const std::array<std::array<std::array<double, 2>, 2>, 3> BANDS = {{
    {{{-5047.79, -2410.18}, {-5010.59, -2376.78}}},
    {{{-5007.7, -2411.5}, {-4976.8, -2393.4}}},
    {{{-5004.6, -2446.1}, {-4964.6, -2414.1}}},
}};

// de-young.ts:271 the centroid of a ring (average of its vertices)
inline P2 centroid(const std::vector<P2>& r) {
  double sx = 0, sz = 0;
  for (const P2& p : r) sx += p.x;
  for (const P2& p : r) sz += p.z;
  return P2{sx / r.size(), sz / r.size()};
}
// de-young.ts:272
inline bool hasVertex(const std::vector<P2>& r, const P2& p) {
  for (const P2& q : r) {
    if (jsHypot({q.x - p.x, q.z - p.z}) < 0.05) return true;
  }
  return false;
}
// de-young.ts:273 the nearest vertex (reduce with no start value: the first vertex is the seed)
inline P2 nearest(const std::vector<P2>& r, const P2& p) {
  P2 best = r[0];
  for (size_t i = 1; i < r.size(); i++) {
    const P2 q = r[i];
    if (jsHypot({q.x - p.x, q.z - p.z}) < jsHypot({best.x - p.x, best.z - p.z})) best = q;
  }
  return best;
}
// de-young.ts:274
inline Rgb shadeOf(const Rgb& c, double f) { return Rgb{std::min(1.0, c[0] * f), std::min(1.0, c[1] * f), std::min(1.0, c[2] * f)}; }

// de-young.ts:275 even-odd point in ring
inline bool inside(const P2& p, const std::vector<P2>& r) {
  bool hit = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    if ((r[i].z > p.z) != (r[j].z > p.z) && p.x < ((r[j].x - r[i].x) * (p.z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) hit = !hit;
  }
  return hit;
}

// de-young.ts:283 inside the ring, or within d of one of its edges
inline bool near(const P2& p, const std::vector<P2>& r, double d) {
  if (inside(p, r)) return true;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i];
    const P2 b = r[(i + 1) % r.size()];
    const double L2 = std::pow(b.x - a.x, 2.0) + std::pow(b.z - a.z, 2.0);
    const double t = (L2 != 0 && !std::isnan(L2)) ? std::max(0.0, std::min(1.0, ((p.x - a.x) * (b.x - a.x) + (p.z - a.z) * (b.z - a.z)) / L2)) : 0;
    if (jsHypot({p.x - a.x - t * (b.x - a.x), p.z - a.z - t * (b.z - a.z)}) < d) return true;
  }
  return false;
}

// de-young.ts:258 the area of a ring, signed (shoelace / 2)
inline double area(const std::vector<P2>& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const size_t j = (i + 1) % r.size();
    a += r[i].x * r[j].z - r[j].x * r[i].z;
  }
  return a / 2;
}

// de-young.ts:263 an anticlockwise ring moved d inward (negative: outward), whichever way offsetRing counts
inline std::vector<P2> inset(const std::vector<P2>& r, double d) {
  return offsetRing(r, area(r) > 0 ? -d : d);
}

// de-young.ts:229 walls on every edge of a ring between y0 and y1, facing out of it (or into it when `into`)
inline void walls(MeshBuilder& out, const std::vector<P2>& r, double y0, double y1, const Rgb& c, double tag, bool into = false,
                  const std::function<bool(const P2&, const P2&)>& skip = nullptr) {
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i];
    const P2 b = r[(i + 1) % r.size()];
    if (skip && skip(a, b)) continue;
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double s = into ? -1 : 1;
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}, V3{s * tz, 0, -s * tx},
             std::array<V2, 4>{V2{0, 0}, V2{L / 3, 0}, V2{L / 3, (y1 - y0) / 3}, V2{0, (y1 - y0) / 3}}, c, tag);
  }
}

// de-young.ts:242 a flat polygon (the first ring the outline, the rest holes) at y, facing up or down (earcut)
inline void cap(MeshBuilder& out, const std::vector<std::vector<P2>>& rings, double y, bool up, const Rgb& c, double tag) {
  std::vector<double> flat;
  std::vector<uint32_t> holes;
  std::vector<P2> all;
  for (size_t i = 0; i < rings.size(); i++) {
    if (i > 0) holes.push_back((uint32_t)all.size());
    for (const P2& p : rings[i]) {
      flat.push_back(p.x);
      flat.push_back(p.z);
      all.push_back(p);
    }
  }
  const std::vector<uint32_t> tris = earcut(flat, holes);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (const P2& p : all) {
    out.positions.push_back(p.x);
    out.positions.push_back(y);
    out.positions.push_back(p.z);
    out.normals.push_back(0);
    out.normals.push_back(up ? 1 : -1);
    out.normals.push_back(0);
    out.uvs.push_back(p.x / 3);
    out.uvs.push_back(p.z / 3);
    out.colors.push_back(c[0]);
    out.colors.push_back(c[1]);
    out.colors.push_back(c[2]);
    out.colors.push_back(tag);
  }
  for (size_t i = 0; i < tris.size(); i += 3) {
    const P2 a = all[tris[i]];
    const P2 b = all[tris[i + 1]];
    const P2 d = all[tris[i + 2]];
    // the y of (b - a) x (d - a); negative is the side drawn (buildings.ts pushUpward)
    const double ny = (b.z - a.z) * (d.x - a.x) - (b.x - a.x) * (d.z - a.z);
    if ((ny <= 0) == up) {
      out.indices.push_back(base + tris[i]);
      out.indices.push_back(base + tris[i + 1]);
      out.indices.push_back(base + tris[i + 2]);
    } else {
      out.indices.push_back(base + tris[i]);
      out.indices.push_back(base + tris[i + 2]);
      out.indices.push_back(base + tris[i + 1]);
    }
  }
}

// de-young.ts:213 the skylights: three bands of glass panels along the long axis, kept clear of the court walls
inline void skylights(MeshBuilder& out, const std::vector<std::vector<P2>>& outers, const std::vector<std::vector<P2>>& courts) {
  const double glass = surfaceTag("glass");
  for (const auto& band : BANDS) {
    const P2 a = M(band[0]);
    const P2 b = M(band[1]);
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double nx = -tz;
    const double nz = tx;
    for (double u = 2; u + 4 <= L; u += 5.6) {
      const std::array<std::array<double, 2>, 4> uv4 = {{{u, -2.5}, {u + 4, -2.5}, {u + 4, 2.5}, {u, 2.5}}};
      std::vector<P2> corners;
      for (const auto& sv : uv4) corners.push_back(P2{a.x + tx * sv[0] + nx * sv[1], a.z + tz * sv[0] + nz * sv[1]});
      bool ok = true;
      for (const P2& c : corners) {
        bool inOuter = false;
        for (const auto& o : outers) {
          if (inside(c, o)) { inOuter = true; break; }
        }
        bool nearCourt = false;
        for (const auto& k : courts) {
          if (near(c, k, 1.5)) { nearCourt = true; break; }
        }
        if (!(inOuter && !nearCourt)) { ok = false; break; }
      }
      if (!ok) continue;
      out.quad({V3{corners[0].x, H + 0.06, corners[0].z}, V3{corners[1].x, H + 0.06, corners[1].z},
                V3{corners[2].x, H + 0.06, corners[2].z}, V3{corners[3].x, H + 0.06, corners[3].z}},
               V3{0, 1, 0}, UVQ, SKYLIGHT, glass);
    }
  }
}

// de-young.ts:58 deYoungMuseum: the main block and its wing (the roof, the copper walls, the glazed floor), the courtyards,
// the skylights, and the Hamon Tower's ruled copper skin with its glazed observation floor and lid
inline void deYoungMuseum(MeshBuilder& out, const Fit& _fit) {
  (void)_fit;
  const double copper = surfaceTag("copper");  // de-young.ts:59
  const double glass = surfaceTag("glass");    // de-young.ts:60
  std::vector<std::vector<P2>> outers;         // de-young.ts:61
  for (const auto& r : OUTERS) outers.push_back(ring(r));
  std::vector<std::vector<P2>> courts;         // de-young.ts:62
  for (const auto& r : COURTS) courts.push_back(ring(r));

  for (size_t oi = 0; oi < outers.size(); oi++) {  // de-young.ts:64
    const std::vector<P2> o = outers[oi];
    std::vector<std::vector<P2>> mine;
    for (const auto& c : courts) {
      if (inside(centroid(c), o)) mine.push_back(c);
    }
    // the roof, with the courtyards cut through it
    std::vector<Ring> roofRings;
    roofRings.push_back(o);
    for (const auto& c : mine) roofRings.push_back(std::vector<P2>(c.rbegin(), c.rend()));
    capPolygonWithHoles(out, roofRings, H, ROOF, copper);
    // the copper walls from the glazed floor up, on every edge but the one the main block and the wing share
    auto shared = [&outers, oi](const P2& a, const P2& b) -> bool {
      for (size_t pi = 0; pi < outers.size(); pi++) {
        if (pi != oi && hasVertex(outers[pi], a) && hasVertex(outers[pi], b)) return true;
      }
      return false;
    };
    walls(out, o, GROUND, H, COPPER, copper, false, shared);
    // the ground floor's glass, set back, and the copper soffit over it
    const std::vector<P2> back = inset(o, SETBACK);
    walls(out, back, 0, GROUND, GLASS, glass, false, [&](const P2& a, const P2& b) -> bool { return shared(nearest(o, a), nearest(o, b)); });
    cap(out, {o, std::vector<P2>(back.rbegin(), back.rend())}, GROUND, false, SOFFIT, copper);
    // the courtyards: glass walls facing into the court, a band of copper under the roof edge, a dark planted floor
    for (const auto& c : mine) {
      walls(out, c, 0, H - 2.2, GLASS, glass, true);
      walls(out, c, H - 2.2, H, COPPER_DARK, copper, true);
      cap(out, {c}, 0.55, true, COURT_FLOOR, surfaceTag("concrete"));
    }
  }

  // de-young.ts:103 the skylights
  skylights(out, outers, courts);

  // de-young.ts:86-99 THE HAMON TOWER: the slices are matched corner to corner and skinned with one ruled copper surface
  std::vector<std::vector<P2>> rings;  // de-young.ts:90
  for (const auto& t : TOWER) rings.push_back(ring(t.ring));
  for (size_t k = 1; k < rings.size(); k++) {
    const std::vector<P2> prev = rings[k - 1];
    const std::vector<P2> r = rings[k];
    size_t best = 0;
    double bestD = INFINITY;
    for (size_t s = 0; s < r.size(); s++) {
      double d = 0;
      for (size_t j = 0; j < prev.size(); j++) {
        d += jsHypot({r[(j + s) % r.size()].x - prev[j].x, r[(j + s) % r.size()].z - prev[j].z});
      }
      if (d < bestD) {
        bestD = d;
        best = s;
      }
    }
    std::vector<P2> matched;
    for (size_t j = 0; j < prev.size(); j++) matched.push_back(r[(j + best) % r.size()]);
    rings[k] = matched;
  }
  const size_t last = TOWER.size() - 1;  // de-young.ts:100
  std::vector<double> ys;                // de-young.ts:101
  for (size_t k = 0; k < TOWER.size(); k++) {
    ys.push_back(k == 0 ? H : k == last ? TOWER[k].y0 : (TOWER[k].y0 + TOWER[k].y1) / 2);
  }
  for (size_t k = 0; k < last; k++) {  // de-young.ts:102
    const std::vector<P2>& a = rings[k];
    const std::vector<P2>& b = rings[k + 1];
    for (size_t j = 0; j < a.size(); j++) {
      const size_t j1 = (j + 1) % a.size();
      const double tx = a[j1].x - a[j].x + b[j1].x - b[j].x;
      const double tz = a[j1].z - a[j].z + b[j1].z - b[j].z;
      const double L = jsHypot({tx, tz});
      out.quad({V3{a[j].x, ys[k], a[j].z}, V3{a[j1].x, ys[k], a[j1].z}, V3{b[j1].x, ys[k + 1], b[j1].z}, V3{b[j].x, ys[k + 1], b[j].z}},
               V3{tz / L, 0, -tx / L}, UVQ, (k % 2) ? COPPER : shadeOf(COPPER, 0.93), copper);
    }
  }
  // de-young.ts:112-117 the glazed observation floor on top, under an overhanging copper lid
  const TowerSlice& t = TOWER[last];
  const std::vector<P2> r = rings[last];
  walls(out, r, t.y0, t.y1 - 1.0, GLASS, glass);
  const std::vector<P2> lid = inset(r, -0.8);
  walls(out, lid, t.y1 - 1.0, t.y1, COPPER_DARK, copper);
  cap(out, {lid}, t.y1, true, COPPER_DARK, copper);
  cap(out, {lid, std::vector<P2>(r.rbegin(), r.rend())}, t.y1 - 1.0, false, SOFFIT, copper);
  cap(out, {r}, t.y1 - 1.0, false, SOFFIT, copper);
}

}  // namespace deyoung

// de-young.ts:58 (geo-level entry point, as the other builders are)
inline void deYoungMuseum(MeshBuilder& out, const Fit& fit) { deyoung::deYoungMuseum(out, fit); }

}  // namespace geo
