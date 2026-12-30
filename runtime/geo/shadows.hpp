// shadows.hpp — src/render/shadows.ts: the baked ground shadow of a building (+ addLeafShade, the tree shade) (hull of the footprint and its copy slid along the sun, hard core + penumbra
// skirt). `// shadows.ts:<line>` marks where each piece starts in the TS. Not ported here: the materials (runtime/godot/shaders/port/shadows*.gdshader),
// the moving blobs (life.ts). city.ts:7018 call site: shadows_port.h.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "mesh_builder.hpp"

namespace geo {
namespace shadows {

struct XZv { double x, z; };
struct XZw { double x, z, w; };

// shadows.ts:454 stencil bit the static shadows mark; shadows.ts:458 the one height every static shadow is drawn at
TUNE(double, SHADOW_STENCIL, 2); TUNE(double, SHADOW_Y, 0.172);
// shadows.ts:462 `?softshadows=0` off switch (a constant here)
TUNE(bool, SOFT_SHADOWS, true);
// shadows.ts:466 how dark the hard core of a static shadow is (red channel × shade)
TUNE(double, SHADOW_DARK, 0.85);
// shadows.ts:468 penumbra width, metres, at the caster's foot, and per metre the edge lies from its caster, and the most
TUNE(double, PENUMBRA_MIN, 0.35); TUNE(double, PENUMBRA_PER_M, 0.05); TUNE(double, PENUMBRA_MAX, 4.5);
// shadows.ts:472 segments in each rounded penumbra corner; :474 at most this fraction of the narrowest width goes to penumbra; :476 cap on the inset at a sharp corner
constexpr int PENUMBRA_CORNER = 3;
TUNE(double, PENUMBRA_NARROW, 0.7); TUNE(double, PENUMBRA_MITER, 2.2);

// shadows.ts:497 shadowOffset: how far and which way a shadow runs per metre of height (sun = the TS-frame sun direction)
inline XZv shadowOffset(double sx, double sy, double sz) {
  const double down = jsMax(0.15, -sy);
  return {sx / down, sz / down};
}

// shadows.ts:520 the convex hull of the points (monotone chain; duplicates and collinear points dropped)
template <class T> std::vector<T> hull(const std::vector<T>& pts) {
  std::vector<T> p = pts;
  std::stable_sort(p.begin(), p.end(), [](const T& a, const T& b) { return (a.x - b.x) != 0 ? (a.x - b.x) < 0 : (a.z - b.z) < 0; });  // (a.x - b.x) || (a.z - b.z)
  auto cross = [](const T& o, const T& a, const T& b) { return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x); };
  auto half = [&](const std::vector<T>& src) {
    std::vector<T> out;
    for (const T& q : src) {
      while (out.size() >= 2 && cross(out[out.size() - 2], out[out.size() - 1], q) <= 0) out.pop_back();
      out.push_back(q);
    }
    out.pop_back();
    return out;
  };
  std::vector<T> a = half(p);
  std::vector<T> r(p.rbegin(), p.rend());
  std::vector<T> b = half(r);
  a.insert(a.end(), b.begin(), b.end());
  return a;
}

// shadows.ts:503 the footprint's shadow polygon: the hull of the ring and the ring slid along the sun by height
inline std::vector<XZv> shadowHull(const Ring& ring, double height, const XZv& off) {
  std::vector<XZv> pts;
  for (const P2& p : ring) {
    pts.push_back({p.x, p.z});
    pts.push_back({p.x + off.x * height, p.z + off.z * height});
  }
  return hull(pts);
}

// shadows.ts:575 the penumbra width a shadow edge `d` metres from what casts it gets
inline double penumbra(double d) { return jsMin(PENUMBRA_MAX, PENUMBRA_MIN + PENUMBRA_PER_M * d); }

inline Ring toRing(const std::vector<XZv>& v) { Ring r; r.reserve(v.size()); for (const XZv& p : v) r.push_back({p.x, p.z}); return r; }

// shadows.ts:592 a convex polygon as a hard core (inset by half each vertex's width, into `core`) and a skirt round it (into `soft`)
inline void softPolygon(MeshBuilder& core, MeshBuilder& soft, const std::vector<XZw>& poly, double y) {
  const size_t n = poly.size();
  if (n < 3) return;
  double area = 0;
  for (size_t i = 0; i < n; i++) { const XZw& p = poly[i]; const XZw& q = poly[(i + 1) % n]; area += p.x * q.z - q.x * p.z; }
  const double sgn = area > 0 ? 1 : -1;
  // outward normal of each edge i → i+1
  std::vector<double> nx, nz;
  for (size_t i = 0; i < n; i++) {
    const XZw& p = poly[i]; const XZw& q = poly[(i + 1) % n];
    double l = jsHypot({q.x - p.x, q.z - p.z}); if (l == 0) l = 1;  // || 1
    nx.push_back(sgn * (q.z - p.z) / l); nz.push_back(-sgn * (q.x - p.x) / l);
  }
  // the narrowest the polygon is across: no inset may meet the one opposite
  double narrow = INFINITY;
  for (size_t i = 0; i < n; i++) {
    double far = 0;
    for (const XZw& v : poly) far = jsMax(far, -((v.x - poly[i].x) * nx[i] + (v.z - poly[i].z) * nz[i]));
    narrow = jsMin(narrow, far);
  }
  const double wmax = narrow * PENUMBRA_NARROW;
  std::vector<XZv> inner;
  std::vector<std::vector<XZv>> arcs;
  for (size_t i = 0; i < n; i++) {
    const XZw& v = poly[i];
    const double w = jsMin(v.w, wmax) / 2;
    const size_t a = (i + n - 1) % n;
    const double ax = nx[a], az = nz[a], bx = nx[i], bz = nz[i];
    // inset along the miter, capped so a sharp tip does not shoot inwards
    const double d = 1 + ax * bx + az * bz;
    const double mk = jsMin(PENUMBRA_MITER, 1 / jsMax(0.05, d));
    inner.push_back({v.x - (ax + bx) * mk * w, v.z - (az + bz) * mk * w});
    std::vector<XZv> arc;
    for (int k = 0; k <= PENUMBRA_CORNER; k++) {
      const double t = (double)k / PENUMBRA_CORNER;
      double ux = ax + (bx - ax) * t, uz = az + (bz - az) * t;
      double ul = jsHypot({ux, uz}); if (ul == 0) ul = 1;  // || 1
      ux /= ul; uz /= ul;
      arc.push_back({v.x + ux * w, v.z + uz * w});
    }
    arcs.push_back(std::move(arc));
  }
  capPolygon(core, toRing(inner), y, {SHADOW_DARK, 0, 0}, 0, 1);
  auto put = [&](const XZv& p, double g) -> uint32_t {
    soft.positions.insert(soft.positions.end(), {p.x, y, p.z});
    soft.normals.insert(soft.normals.end(), {0, 1, 0});
    soft.uvs.insert(soft.uvs.end(), {0, 0});
    soft.colors.insert(soft.colors.end(), {SHADOW_DARK, g, 0, 0});
    return (uint32_t)(soft.positions.size() / 3 - 1);
  };
  std::vector<uint32_t> ii;
  for (const XZv& p : inner) ii.push_back(put(p, 1));
  std::vector<std::vector<uint32_t>> ai;
  for (const auto& arc : arcs) { std::vector<uint32_t> row; for (const XZv& p : arc) row.push_back(put(p, 0)); ai.push_back(std::move(row)); }
  for (size_t i = 0; i < n; i++) {
    const size_t j = (i + 1) % n;
    for (int k = 0; k < PENUMBRA_CORNER; k++) soft.indices.insert(soft.indices.end(), {ii[i], ai[i][(size_t)k], ai[i][(size_t)k + 1]});
    // the edge i → j, from the end of i's corner to the start of j's
    soft.indices.insert(soft.indices.end(), {ii[i], ai[i][PENUMBRA_CORNER], ai[j][0], ii[i], ai[j][0], ii[j]});
  }
}

// shadows.ts:535 one building's shadow into a tile's shadow mesh `out` (and, with soft, the penumbra skirt into `soft`)
inline void addShadow(MeshBuilder& out, const Ring& ring, double height, const XZv& off, double y, MeshBuilder* soft = nullptr) {
  if (ring.size() < 3 || height < 1) return;
  // the red channel carries how dark this vertex is; shadows are darkest at the building's own foot
  if (!soft || !SOFT_SHADOWS) { capPolygon(out, toRing(shadowHull(ring, height, off)), y, {SHADOW_DARK, 0, 0}, 0, 1); return; }
  const double reach = height * jsHypot({off.x, off.z});
  std::vector<XZw> pts;
  for (const P2& p : ring) {
    pts.push_back({p.x, p.z, PENUMBRA_MIN});
    pts.push_back({p.x + off.x * height, p.z + off.z * height, penumbra(reach)});
  }
  softPolygon(out, *soft, hull(pts), y);
}

// shadows.ts:484 tree shade: how dark (red channel), the crown's centre as a fraction of the tree's height, its rim x the crown; :488 segments; :490 the trunk's shade
// runs to this fraction of the height, and is this fraction of the height wide
TUNE(double, LEAF_DARK, 0.8); TUNE(double, LEAF_CROWN_Y, 0.62); TUNE(double, LEAF_RIM, 1.25); TUNE(double, LEAF_TRUNK_TOP, 0.42); TUNE(double, LEAF_TRUNK_W, 0.03);
constexpr int LEAF_SEGS = 10;
constexpr double LEAF_PI = 3.141592653589793;  // Math.PI
// shadows.ts:497 the dapple (the leaf shader's leafA = clump, gap, cover, coreEdge; leafB = near, far, farDim, sway)
struct LeafTune { double clump = 1.7, gap = 0.42, cover = 0.66, coreEdge = 0.55, nearM = 45, farM = 110, farDim = 0.72, sway = 0.06; };
// shadows.ts:624 one tree's shade into a leaf-shade mesh: an ellipse where the crown's sphere lands, and a thin dark strip for the trunk. Green is the edge
// coverage (1 at the middle, 0 at the rim), blue 1 for the trunk (no sunflecks), alpha a per-tree seed so two crowns overlapping do not leave the same holes.
inline void addLeafShade(MeshBuilder& out, double x, double z, double height, double crown, const XZv& off, double y, double seed) {
  const double reach = jsHypot({off.x, off.z});
  const double ux = reach > 1e-3 ? off.x / reach : 1, uz = reach > 1e-3 ? off.z / reach : 0;
  const double cy = height * LEAF_CROWN_Y;
  const double cx = x + off.x * cy, cz = z + off.z * cy;
  const double along = crown * std::sqrt(1 + reach * reach) * LEAF_RIM, across = crown * LEAF_RIM;
  const double s = std::fmod(seed, 997.0) / 997;
  auto put = [&](double px, double pz, double g, double solid) -> uint32_t {
    out.positions.insert(out.positions.end(), {px, y, pz});
    out.normals.insert(out.normals.end(), {0, 1, 0});
    out.uvs.insert(out.uvs.end(), {0, 0});
    out.colors.insert(out.colors.end(), {LEAF_DARK, g, solid, s});
    return (uint32_t)(out.positions.size() / 3 - 1);
  };
  const uint32_t c = put(cx, cz, 1, 0);
  uint32_t rim[LEAF_SEGS];
  for (int i = 0; i < LEAF_SEGS; i++) {
    const double a = ((double)i / LEAF_SEGS) * LEAF_PI * 2;
    const double pa = jsCos(a) * along, pc = jsSin(a) * across;
    rim[i] = put(cx + ux * pa - uz * pc, cz + uz * pa + ux * pc, 0, 0);
  }
  for (int i = 0; i < LEAF_SEGS; i++) out.indices.insert(out.indices.end(), {c, rim[i], rim[(i + 1) % LEAF_SEGS]});
  // the trunk: from its foot to where the crown's shade begins
  const double t1 = height * LEAF_TRUNK_TOP;
  const double hw = jsMax(0.12, height * LEAF_TRUNK_W) / 2;
  const double ex = x + off.x * t1, ez = z + off.z * t1;
  if (t1 * reach > crown * 0.3) {
    const uint32_t a = put(x - uz * hw, z + ux * hw, 1, 1), b = put(x + uz * hw, z - ux * hw, 1, 1);
    const uint32_t d = put(ex - uz * hw, ez + ux * hw, 1, 1), e = put(ex + uz * hw, ez - ux * hw, 1, 1);
    out.indices.insert(out.indices.end(), {a, b, e, a, e, d});
  }
}

}  // namespace shadows
}  // namespace geo
