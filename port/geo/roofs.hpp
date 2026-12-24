// geo::roofs — src/render/roofs.ts, line by line. Roof geometry (inset-and-raise hip/mansard/pyramid, ridge gable,
// skillion), courtyard roofs, and the Paris roofscape (chimney stacks, dormers, NY water tanks). Doubles throughout;
// every `// roofs.ts:N` is the TS line the function starts on. docs/NATIVE-PORT-PLAN.md workstream A.
//
// JS semantics reproduced: Math.hypot is V8's scaled/Kahan algorithm (not std::hypot), Math.min/max propagate NaN,
// Math.sign keeps NaN/zero, Math.round via jsnum.hpp, `%` = fmod, `^`/`>>>`/Math.imul are 32-bit, `||` treats 0/NaN
// as falsy, `??` only null/undefined (std::optional).
#pragma once
#include "smoke_book.hpp"
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>
#include "earcut.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"

namespace geo {

using Pt = P2;
using Colour = V3;

// ---- JS number helpers -------------------------------------------------------------------------------------------
// jsSign, jsOr1, jsHypot: jsnum.hpp

// ---- types -------------------------------------------------------------------------------------------------------
// roofs.ts:221
struct RoofSpec {
  std::string shape;                // RoofShape: flat gabled hipped pyramidal skillion mansard dome ...
  double y = 0;                     // eaves height, in metres
  double height = 0;
  std::optional<double> direction;  // `direction?: number`; undefined is not 0
  Colour colour{0, 0, 0};
  bool walled = false;              // a skillion's walls come up to its slope
};

// roofs.ts:489
struct Roofscape { bool chimneys = false; bool dormers = false; std::optional<std::string> pots; bool waterTanks = false; };

// roofs.ts:491
struct DormerUV { double u0, v0, u1, v1; };
struct RoofscapeContext {
  Colour wall{0, 0, 0};                 // the building's wall colour
  double bayWidth = 0;                  // the facade plan's bay width
  std::optional<DormerUV> dormerUV;     // the atlas cell a dormer's face shows, or null
  double seed = 0;
  std::optional<double> levels;         // storeys
};

struct Stack { double x, z, top; };
struct Dormer { double x, z, y; };
struct RoofscapeResult { std::vector<Stack> stacks; std::vector<Dormer> dormers; };

// forward declarations (the TS leans on hoisting / late-bound consts)
inline Ring shrinkToCentroid(const Ring& ring, double by);
inline Pt norm(double x, double z);
inline double rectangularity(const Ring& ring, double dir);
inline void skirt(MeshBuilder& out, const Ring& lower, const Ring& upper, double y0, double y1, const Colour& colour);
inline std::array<Pt, 2> ridgeLine(const Ring& ring, double dir, double h, double y);
inline void gable(MeshBuilder& out, const Ring& ring, double dir, double y, double h, const Colour& colour, const std::array<Pt, 2>& ridge);
inline std::vector<uint32_t> earcutRing(const Ring& ring);
inline void box(MeshBuilder& out, double cx, double cz, double y0, double y1, double w, double d, double ang, const Colour& tint);
inline void cylinder(MeshBuilder& out, double cx, double cz, double y0, double y1, double radius, const Colour& tint);
inline void cone(MeshBuilder& out, double cx, double cz, double y0, double y1, double radius, const Colour& tint);
inline Colour hexToRgb(const std::string& hex);

// roofs.ts:32  Signed area x 2; positive for one winding.
inline double area2(const Ring& ring) {
  double a = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const Pt& p = ring[i];
    const Pt& q = ring[(i + 1) % ring.size()];
    a += p.x * q.z - q.x * p.z;
  }
  return a;
}

namespace roofs {  // roofs.ts's insetRing; tower.ts has a different geo::insetRing (landmarks/tower.hpp)
// roofs.ts:60  Move every vertex inwards along the bisector of its two edges. Never amplified at a reflex corner;
// a folded / collapsed result (area sign flipped, < quarter kept, non-finite) falls back to a centroid shrink.
inline Ring insetRing(const Ring& ring, double by) {
  const size_t n = ring.size();
  const double a0 = area2(ring);
  const double sign = a0 > 0 ? 1 : -1;
  Ring out;

  for (size_t i = 0; i < n; i++) {
    const Pt& prev = ring[(i + n - 1) % n];
    const Pt& cur = ring[i];
    const Pt& next = ring[(i + 1) % n];

    const Pt e1 = norm(cur.x - prev.x, cur.z - prev.z);
    const Pt e2 = norm(next.x - cur.x, next.z - cur.z);
    const Pt n1{-e1.z * sign, e1.x * sign};
    const Pt n2{-e2.z * sign, e2.x * sign};
    double bx = n1.x + n2.x;
    double bz = n1.z + n2.z;
    const double len = jsHypot({bx, bz});
    if (len < 1e-4) {
      // the two edges double back on each other; step off one of them
      out.push_back({cur.x + n1.x * by, cur.z + n1.z * by});
      continue;
    }
    bx /= len;
    bz /= len;
    const double cos = bx * n1.x + bz * n1.z;
    // cos <= 0 is a reflex corner: step by `by` along the bisector and no further
    // clamped by magnitude, so a negative `by` (pushing outward) is limited the same way
    const double step = cos > 0.45 ? jsSign(by) * jsMin(std::fabs(by) / cos, std::fabs(by) * 2.2) : by;
    out.push_back({cur.x + bx * step, cur.z + bz * step});
  }

  const double a1 = area2(out);
  const double kept = std::fabs(a1) / jsMax(1e-6, std::fabs(a0));
  bool allFinite = true;
  for (const Pt& p : out) if (!(std::isfinite(p.x) && std::isfinite(p.z))) { allFinite = false; break; }
  const double s1 = jsSign(a1), s0 = jsSign(a0);
  if (!(s1 == s0) || kept < 0.25 || !allFinite) {  // JS `!==`: NaN !== NaN is true
    return shrinkToCentroid(ring, by);
  }
  return out;
}
}  // namespace roofs

// roofs.ts:107  Is `top` a usable inset of `ring`: no edge crossing another, and every corner inside the original?
inline bool insetValid(const Ring& ring, const Ring& top) {
  const size_t n = top.size();
  auto f = [](const Pt& p, const Pt& q, const Pt& r) -> double { return (q.x - p.x) * (r.z - p.z) - (q.z - p.z) * (r.x - p.x); };
  auto cross = [&](const Pt& a, const Pt& b, const Pt& c, const Pt& d) -> bool {
    return f(a, b, c) * f(a, b, d) < 0 && f(c, d, a) * f(c, d, b) < 0;
  };
  for (size_t i = 0; i < n; i++) {
    for (size_t j = i + 2; j < n; j++) {
      if (i == 0 && j == n - 1) continue;
      if (cross(top[i], top[(i + 1) % n], top[j], top[(j + 1) % n])) return false;
    }
  }
  auto inside = [&](const Pt& p) -> bool {
    bool o = false;
    for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
      if ((ring[i].z > p.z) != (ring[j].z > p.z) && p.x < ((ring[j].x - ring[i].x) * (p.z - ring[i].z)) / (ring[j].z - ring[i].z) + ring[i].x) o = !o;
    }
    return o;
  };
  for (const Pt& p : top) if (!inside(p)) return false;
  return true;
}

// roofs.ts:130  The deepest inset up to `by` that stays valid (halving down to a quarter), or none.
inline std::optional<Ring> safeInset(const Ring& ring, double by) {
  for (double d = by; d >= by / 4 - 1e-6; d /= 2) {
    Ring top = roofs::insetRing(ring, d);
    if (insetValid(ring, top)) return top;
  }
  return std::nullopt;
}

// roofs.ts:139  A uniform shrink about the centroid: cruder than an offset, but it cannot fold a ring through itself.
inline Ring shrinkToCentroid(const Ring& ring, double by) {
  double cx = 0;
  double cz = 0;
  for (const Pt& p : ring) { cx += p.x; cz += p.z; }
  cx /= ring.size();
  cz /= ring.size();
  double reach = 0;
  for (const Pt& p : ring) reach = jsMax(reach, jsHypot({p.x - cx, p.z - cz}));
  const double k = jsMax(0.35, jsMin(0.92, 1 - by / jsMax(1e-3, reach)));
  Ring r;
  for (const Pt& p : ring) r.push_back({cx + (p.x - cx) * k, cz + (p.z - cz) * k});
  return r;
}

// roofs.ts:151
inline Pt norm(double x, double z) {
  const double l = jsOr1(jsHypot({x, z}));
  return {x / l, z / l};
}

// roofs.ts:157  Roughly how wide the footprint is, used to scale insets so a roof suits its building.
inline double ringSize(const Ring& ring) {
  const double inf = std::numeric_limits<double>::infinity();
  double minx = inf, maxx = -inf, minz = inf, maxz = -inf;
  for (const Pt& p : ring) {
    minx = jsMin(minx, p.x); maxx = jsMax(maxx, p.x);
    minz = jsMin(minz, p.z); maxz = jsMax(maxz, p.z);
  }
  return jsMin(maxx - minx, maxz - minz);
}

// roofs.ts:167  How nearly the footprint fills its own axis-aligned box, after rotating to its longest edge.
inline double rectangularity(const Ring& ring, double dir) {
  const double c = std::cos(-dir);
  const double s = std::sin(-dir);
  const double inf = std::numeric_limits<double>::infinity();
  double minu = inf, maxu = -inf, minv = inf, maxv = -inf;
  for (const Pt& p : ring) {
    const double u = p.x * c - p.z * s;
    const double v = p.x * s + p.z * c;
    minu = jsMin(minu, u); maxu = jsMax(maxu, u);
    minv = jsMin(minv, v); maxv = jsMax(maxv, v);
  }
  const double bx = (maxu - minu) * (maxv - minv);
  return bx < 1e-6 ? 0 : std::fabs(area2(ring) / 2) / bx;
}

// roofs.ts:182  The bearing of the footprint's longest edge — a good enough ridge direction for a real building.
inline double longestEdgeDirection(const Ring& ring) {
  double best = 0;
  double bestLen = -1;
  for (size_t i = 0; i < ring.size(); i++) {
    const Pt& a = ring[i];
    const Pt& b = ring[(i + 1) % ring.size()];
    const double l = jsHypot({b.x - a.x, b.z - a.z});
    if (l > bestLen) { bestLen = l; best = std::atan2(b.x - a.x, b.z - a.z); }
  }
  return best;
}

// roofs.ts:195  A band of wall between two rings at different heights — the sloping part of every roof here.
inline void skirt(MeshBuilder& out, const Ring& lower, const Ring& upper, double y0, double y1, const Colour& colour) {
  const size_t n = lower.size();
  for (size_t i = 0; i < n; i++) {
    const Pt& a = lower[i];
    const Pt& b = lower[(i + 1) % n];
    const Pt& c = upper[(i + 1) % n];
    const Pt& d = upper[i];
    // the face normal of the slope, so a roof catches the sun differently from the wall below it
    const double ex = b.x - a.x;
    const double ez = b.z - a.z;
    const double ux = d.x - a.x;
    const double uy = y1 - y0;
    const double uz = d.z - a.z;
    const double nx = ez * uy - 0 * uz;
    const double ny = 0 * ux - ex * uz + ex * uz;  // kept explicit; the slope's vertical component
    const double nz = ex * uy * -1;
    const double len = jsOr1(jsHypot({nx, ny, nz}));
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{c.x, y1, c.z}, V3{d.x, y1, d.z}},
             {nx / len, std::fabs(uy) > 0 ? 0.55 : 0, nz / len},
             {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, colour, 0);
  }
}

// roofs.ts:238  ROOF MATERIAL: every roof surface is tagged, in the vertex alpha's integer part, with a roof kind.
TUNE(int, ROOF_KIND_ZINC, 3); TUNE(int, ROOF_KIND_SLATE, 4); TUNE(int, ROOF_KIND_TILE, 5); TUNE(int, ROOF_KIND_FLAT, 6);
TUNE(double, ROOF_TILE_RED, 1.18);    // a roof whose r exceeds g by this ratio (and b by 1.3x) is clay tile
TUNE(double, ROOF_SLATE_ODDS, 0.35);  // of the grey pitched roofs, the share that is slate rather than zinc
inline thread_local int ROOF_SAID = 0;   // (port) this covering whatever the odds, for one building (marin_houses.hpp)
// roofs.ts:241
inline int roofKindOf(const Ring& ring, const RoofSpec& spec) {
  if (ROOF_SAID && spec.shape != "flat" && spec.height >= 0.3) return ROOF_SAID;
  if (spec.shape == "flat" || spec.height < 0.3) return ROOF_KIND_FLAT;
  const double r = spec.colour[0], g = spec.colour[1], b = spec.colour[2];
  if (r > g * ROOF_TILE_RED && r > b * 1.3) return ROOF_KIND_TILE;
  double hx = 0, hz = 0;
  for (const Pt& p : ring) { hx += p.x; hz += p.z; }
  const double h = std::fmod(std::fabs(std::sin(hx * 12.9898 + hz * 78.233) * 43758.5453), 1.0);
  return h < ROOF_SLATE_ODDS ? ROOF_KIND_SLATE : ROOF_KIND_ZINC;
}
// roofs.ts:250
inline void tagRoof(MeshBuilder& out, size_t c0, int kind) {
  auto& c = out.colors;
  for (size_t i = c0 + 3; i < c.size(); i += 4) if (c[i] == 0) c[i] = kind;
}

inline double buildRoofInner(MeshBuilder& out, const Ring& ring, const RoofSpec& spec);
inline double buildRoofAroundCourtsInner(MeshBuilder& out, const Ring& ring, const std::vector<Ring>& holes, const RoofSpec& spec);

// roofs.ts:254
inline double buildRoof(MeshBuilder& out, const Ring& ring, const RoofSpec& spec) {
  const size_t c0 = out.colors.size();
  const double r = buildRoofInner(out, ring, spec);
  tagRoof(out, c0, roofKindOf(ring, spec));
  return r;
}
// roofs.ts:260
inline double buildRoofAroundCourts(MeshBuilder& out, const Ring& ring, const std::vector<Ring>& holes, const RoofSpec& spec) {
  const size_t c0 = out.colors.size();
  const double r = buildRoofAroundCourtsInner(out, ring, holes, spec);
  tagRoof(out, c0, roofKindOf(ring, spec));
  return r;
}

// roofs.ts:271  Build a roof on `ring`, returning the height it reaches.
inline double buildRoofInner(MeshBuilder& out, const Ring& ring, const RoofSpec& spec) {
  const double y = spec.y;
  const Colour& colour = spec.colour;
  const double size = ringSize(ring);
  const double h = jsMax(0, jsMin(spec.height, size * 0.9));

  if (spec.shape == "flat" || h < 0.3 || ring.size() < 3) {
    capPolygon(out, ring, y, colour, 0);
    return y;
  }

  const std::string& shape = spec.shape;
  bool hippedFall = false;  // 'gabled' that is not a box falls through to hipped

  if (shape == "pyramidal") {
    // every edge rises to a single point: a tower cap, a small pavilion
    double cx = 0;
    double cz = 0;
    for (const Pt& p : ring) { cx += p.x; cz += p.z; }
    cx /= ring.size();
    cz /= ring.size();
    // Only where every edge can see the apex (the ring is star-shaped about it); otherwise the roof is flat.
    double area = 0;
    for (size_t i = 0; i < ring.size(); i++) { const Pt& a = ring[i]; const Pt& b = ring[(i + 1) % ring.size()]; area += a.x * b.z - b.x * a.z; }
    for (size_t i = 0; i < ring.size(); i++) {
      const Pt& a = ring[i]; const Pt& b = ring[(i + 1) % ring.size()];
      if (((b.x - a.x) * (cz - a.z) - (b.z - a.z) * (cx - a.x)) * area <= 0) { capPolygon(out, ring, y, colour, 0); return y; }
    }
    for (size_t i = 0; i < ring.size(); i++) {
      const Pt& a = ring[i];
      const Pt& b = ring[(i + 1) % ring.size()];
      const uint32_t base = (uint32_t)(out.positions.size() / 3);
      const double nx = (a.z - b.z);
      const double nz = (b.x - a.x);
      const double l = jsOr1(jsHypot({nx, nz}));
      const V3 vs[3] = {{a.x, y, a.z}, {b.x, y, b.z}, {cx, y + h, cz}};
      for (const V3& v : vs) {
        out.positions.insert(out.positions.end(), {v[0], v[1], v[2]});
        out.normals.insert(out.normals.end(), {nx / l * 0.7, 0.7, nz / l * 0.7});
        out.uvs.insert(out.uvs.end(), {0, 0});
        out.colors.insert(out.colors.end(), {colour[0], colour[1], colour[2], 0});
      }
      out.indices.insert(out.indices.end(), {base, base + 2, base + 1});
    }
    return y + h;
  }

  if (shape == "mansard") {
    // Paris. A steep lower slope that is most of the roof's height, then a shallow deck on top.
    // both insets checked for folding (see `insetValid`); failing that, a flat top — never a slab in the air
    const auto steep = safeInset(ring, jsMin(size * 0.16, h * 0.7));
    if (!steep) { capPolygon(out, ring, y, colour, 0); return y; }
    skirt(out, ring, *steep, y, y + h * 0.78, colour);
    const auto deck = safeInset(*steep, jsMin(size * 0.1, h * 0.3));
    if (!deck) { capPolygon(out, *steep, y + h * 0.78, colour, 0); return y + h * 0.78; }
    skirt(out, *steep, *deck, y + h * 0.78, y + h, colour);
    capPolygon(out, *deck, y + h, colour, 0);
    return y + h;
  }

  if (shape == "skillion") {
    // one flat plane tilted to a single fall — a lean-to, a modern extension
    const double dir = spec.direction ? *spec.direction : longestEdgeDirection(ring);
    const double ux = std::cos(dir);
    const double uz = -std::sin(dir);
    const double inf = std::numeric_limits<double>::infinity();
    double lo = inf;
    double hi = -inf;
    for (const Pt& p : ring) {
      const double t = p.x * ux + p.z * uz;
      lo = jsMin(lo, t); hi = jsMax(hi, t);
    }
    const double span = jsMax(1e-3, hi - lo);
    const Ring raised = ring;
    // build it as a cap whose vertices are lifted by where they fall across the slope
    const uint32_t base = (uint32_t)(out.positions.size() / 3);
    for (const Pt& p : raised) {
      const double t = (p.x * ux + p.z * uz - lo) / span;
      out.positions.insert(out.positions.end(), {p.x, y + h * t, p.z});
      out.normals.insert(out.normals.end(), {-ux * 0.5, 0.86, -uz * 0.5});
      out.uvs.insert(out.uvs.end(), {p.x / 2.4, p.z / 2.4});
      out.colors.insert(out.colors.end(), {colour[0], colour[1], colour[2], 0});
    }
    const auto tris = earcutRing(raised);
    const bool flip = area2(raised) > 0;
    for (size_t i = 0; i < tris.size(); i += 3) {
      if (flip) out.indices.insert(out.indices.end(), {base + tris[i], base + tris[i + 2], base + tris[i + 1]});
      else out.indices.insert(out.indices.end(), {base + tris[i], base + tris[i + 1], base + tris[i + 2]});
    }
    // and the gable wall it leaves at the high end
    skirt(out, ring, ring, y, y, colour);
    // …which had no height, and the walls stop at the eaves: where a region asks (`walled`), up to the plane all round.
    if (spec.walled) {
      for (size_t i = 0; i < ring.size(); i++) {
        const Pt& a = ring[i]; const Pt& b = ring[(i + 1) % ring.size()];
        const double ya = y + h * ((a.x * ux + a.z * uz - lo) / span), yb = y + h * ((b.x * ux + b.z * uz - lo) / span);
        const double ex = b.x - a.x, ez = b.z - a.z, l = jsOr1(jsHypot({ex, ez}));
        const V3 n{ez / l * (area2(ring) > 0 ? 1 : -1), 0, -ex / l * (area2(ring) > 0 ? 1 : -1)};
        // (both ways round: a ring's winding is not promised here, and the wedge is seen from outside only)
        out.quad({V3{a.x, y, a.z}, V3{b.x, y, b.z}, V3{b.x, yb, b.z}, V3{a.x, ya, a.z}}, n, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, colour, 0);
        out.quad({V3{b.x, y, b.z}, V3{a.x, y, a.z}, V3{a.x, ya, a.z}, V3{b.x, yb, b.z}}, V3{-n[0], 0, -n[2]}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, colour, 0);
      }
    }
    return y + h;
  }

  if (shape == "gabled") {
    const double dir = spec.direction ? *spec.direction : longestEdgeDirection(ring);
    // A gable only makes sense on something shaped like a box. On an L or a crescent the ridge would run
    // out through a wall, so those get a hip, which always fits.
    if (rectangularity(ring, dir) > 0.78) {
      const auto ridge = ridgeLine(ring, dir, h, y);
      gable(out, ring, dir, y, h, colour, ridge);
      return y + h;
    }
    hippedFall = true;  // fall through to hipped
  }
  (void)hippedFall;

  // 'hipped' and default (including 'dome' and anything unknown)
  {
    const double inset = jsMin(size * 0.38, h * 1.1);
    const auto top = safeInset(ring, inset);
    // nothing valid (a very concave footprint): a flat roof is wrong for the style but never floats
    if (!top) { capPolygon(out, ring, y, colour, 0); return y; }
    // a shallower inset keeps the slope: the roof rises only as high as its reduced inset allows
    const double got = ringSize(*top) < size ? jsMin(h, (size - ringSize(*top)) * 1.4) : h;
    skirt(out, ring, *top, y, y + got, colour);
    capPolygon(out, *top, y + got, colour, 0);
    return y + got;
  }
}

// roofs.ts:411  The two ends of the ridge, along `dir`, centred across the footprint.
inline std::array<Pt, 2> ridgeLine(const Ring& ring, double dir, double /*_h*/, double /*_y*/) {
  const double ux = std::sin(dir);
  const double uz = std::cos(dir);
  const double px = std::cos(dir);
  const double pz = -std::sin(dir);
  const double inf = std::numeric_limits<double>::infinity();
  double lo = inf;
  double hi = -inf;
  for (const Pt& p : ring) {
    const double t = p.x * ux + p.z * uz;
    lo = jsMin(lo, t); hi = jsMax(hi, t);
  }
  // the middle of the footprint across the ridge, not the mean of its corners
  double clo = inf, chi = -inf;
  for (const Pt& p : ring) { const double v = p.x * px + p.z * pz; clo = jsMin(clo, v); chi = jsMax(chi, v); }
  const double c = (clo + chi) / 2;
  const double shrink = (hi - lo) * 0.0;
  return {Pt{ux * (lo + shrink) + px * c, uz * (lo + shrink) + pz * c},
          Pt{ux * (hi - shrink) + px * c, uz * (hi - shrink) + pz * c}};
}

// roofs.ts:440  Two slopes meeting at a ridge, with a triangular gable wall at each end.
inline void gable(MeshBuilder& out, const Ring& ring, double dir, double y, double h, const Colour& colour, const std::array<Pt, 2>& ridge) {
  const double ux = std::sin(dir);
  const double uz = std::cos(dir);
  auto along = [&](const Pt& p) -> double { return p.x * ux + p.z * uz; };
  const double r0 = along(ridge[0]);
  const double r1 = along(ridge[1]);
  const double wound = -area2(ring);

  for (size_t i = 0; i < ring.size(); i++) {
    const Pt& a = ring[i];
    const Pt& b = ring[(i + 1) % ring.size()];
    // where each eave point projects onto the ridge
    const double ta = jsMin(1, jsMax(0, (along(a) - r0) / jsOr1(r1 - r0)));
    const double tb = jsMin(1, jsMax(0, (along(b) - r0) / jsOr1(r1 - r0)));
    const Pt ra{ridge[0].x + (ridge[1].x - ridge[0].x) * ta, ridge[0].z + (ridge[1].z - ridge[0].z) * ta};
    const Pt rb{ridge[0].x + (ridge[1].x - ridge[0].x) * tb, ridge[0].z + (ridge[1].z - ridge[0].z) * tb};
    // the slope's outward normal, whichever way the footprint is wound
    const double sgn = wound > 0 ? 1 : -1;
    const double nx = (a.z - b.z) * sgn;
    const double nz = (b.x - a.x) * sgn;
    const double l = jsOr1(jsHypot({nx, nz}));
    out.quad({V3{a.x, y, a.z}, V3{b.x, y, b.z}, V3{rb.x, y + h, rb.z}, V3{ra.x, y + h, ra.z}},
             {(nx / l) * 0.6, 0.8, (nz / l) * 0.6},
             {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, colour, 0);
  }
}

// roofs.ts:475  earcut on a single ring, kept here so roofs do not need to know about the atlas.
inline std::vector<uint32_t> earcutRing(const Ring& ring) {
  std::vector<double> flat;
  for (const Pt& p : ring) { flat.push_back(p.x); flat.push_back(p.z); }
  return earcut(flat, {});
}

TUNE(double, KIND_WALL_PAGE, 0);
TUNE(double, KIND_ATLAS_CELL, 1);

// roofs.ts:507  Where a roof's slope is, `yo` metres above the eaves: how far in from the wall it has come.
struct SlopeRun { double run, rise; };
inline std::optional<SlopeRun> slopeRun(const RoofSpec& spec, const Ring& ring) {
  const double size = ringSize(ring);
  const double h = jsMax(0, jsMin(spec.height, size * 0.9));
  if (h < 0.3) return std::nullopt;
  if (spec.shape == "mansard") return SlopeRun{jsMin(size * 0.16, h * 0.7), h * 0.78};
  if (spec.shape == "hipped") return SlopeRun{jsMin(size * 0.38, h * 1.1), h};
  return std::nullopt;
}

// roofs.ts:547 rngOf — mulberry32 on 32-bit unsigned arithmetic (JS: >>> 0, Math.imul, ^ all wrap mod 2^32)
struct RoofRng {
  uint32_t a;
  explicit RoofRng(double seed) : a((uint32_t)toInt32(seed)) {}
  double operator()() {
    a = a + 0x6d2b79f5u;
    uint32_t t = a;
    t = (t ^ (t >> 15)) * (t | 1u);
    t ^= t + (t ^ (t >> 7)) * (t | 61u);
    return (double)(t ^ (t >> 14)) / 4294967296.0;
  }
};
inline RoofRng rngOf(double seed) { return RoofRng(seed); }

// roofs.ts:521  Chimney stacks and dormers, added to a roof `buildRoof` has already built.
inline RoofscapeResult addRoofscape(MeshBuilder& out, const Ring& ring, const RoofSpec& spec, const Roofscape& rs, const RoofscapeContext& ctx) {
  RoofscapeResult res;
  auto& stacks = res.stacks;
  auto& dormers = res.dormers;
  if (ring.size() < 3) return res;
  const double size = ringSize(ring);
  const double h = jsMax(0, jsMin(spec.height, size * 0.9));
  const double top = spec.y + (spec.shape == "flat" ? 0 : h);
  RoofRng r = rngOf((double)(toInt32(ctx.seed) ^ 0x3c6ef372));

  // the walls, outward normal (uz, −ux) for a counter-clockwise ring
  struct Wall { Pt a, b; double len, ux, uz; };
  std::vector<Wall> walls;
  for (size_t i = 0; i < ring.size(); i++) {
    const Pt& a = ring[i];
    const Pt& b = ring[(i + 1) % ring.size()];
    const double len = jsHypot({b.x - a.x, b.z - a.z});
    walls.push_back({a, b, len, (b.x - a.x) / jsOr1(len), (b.z - a.z) / jsOr1(len)});
  }
  // (uz, −ux) points out of a ring whose signed area is positive, which is how the bake packs them
  const double ccw = area2(ring) > 0 ? 1 : -1;

  if (rs.chimneys) {
    // One stack per 9 m of the longest wall, 0.5 m in from it, rising 1.6 m clear of the roof, with a row of pots.
    const Wall* w = &walls[0];
    for (size_t i = 1; i < walls.size(); i++) if (walls[i].len > w->len) w = &walls[i];
    const double n = jsMax(1, std::floor(w->len / 9));
    const Colour stone{ctx.wall[0] * 0.8, ctx.wall[1] * 0.8, ctx.wall[2] * 0.8};
    const bool terracotta = !rs.pots || *rs.pots == "terracotta" || rs.pots->empty();
    const Colour pot = hexToRgb(terracotta ? std::string("#b4532a") : *rs.pots);
    const double nx = w->uz * ccw;
    const double nz = -w->ux * ccw;
    // clear of the roof, but no taller than a real stack: on a steep pavilion roof ridge + 1.6 m is a pillar
    const double stackTop = jsMin(top + 1.6, spec.y + 5.5);
    for (double k = 0; k < n; k++) {
      const double t = (w->len * (k + 0.5)) / n;
      const double cx = w->a.x + w->ux * t - nx * 0.8;
      const double cz = w->a.z + w->uz * t - nz * 0.8;
      const double ang = std::atan2(w->ux, w->uz);
      box(out, cx, cz, spec.y - 0.2, stackTop, 0.9, 0.6, ang, stone);
      // a coping slab, a little proud, then the pots
      box(out, cx, cz, stackTop, stackTop + 0.08, 1.0, 0.7, ang, Colour{stone[0] * 0.9, stone[1] * 0.9, stone[2] * 0.9});
      const double pots = 2 + std::floor(r() * 3);
      for (double j = 0; j < pots; j++) {
        const double along = ((j + 0.5) / pots - 0.5) * 0.7;
        cylinder(out, cx + w->ux * along, cz + w->uz * along, stackTop + 0.08, stackTop + 0.58, 0.125, pot);
      }
      stacks.push_back({cx, cz, stackTop + 0.58}); smokeAt(cx, stackTop + 0.58, cz);
    }
  }

  // New York's rooftop water tanks: a cedar barrel on a steel stand with a conical cap, on one flat roof in three
  // above four storeys, set back from the parapet.
  if (rs.waterTanks && spec.shape == "flat" && (ctx.levels ? *ctx.levels : 0) > 4 && r() < 1.0 / 3 && size > 9) {
    // somewhere inside the roof, 3 m in from the edge: a point on the ring moved inwards
    const Ring inner = roofs::insetRing(ring, 3);
    if (inner.size() >= 3) {
      const size_t pi = (size_t)std::floor(r() * (double)inner.size());
      const Pt& p = inner[pi];
      const Pt& q = inner[(pi + 1) % inner.size()];
      const double cx = (p.x + q.x) / 2;
      const double cz = (p.z + q.z) / 2;
      const Colour steel{0.2, 0.2, 0.22};
      const Colour cedar{0.45, 0.32, 0.22};
      const double dd[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
      for (const auto& d : dd) box(out, cx + d[0] * 1.1, cz + d[1] * 1.1, top, top + 2, 0.12, 0.12, 0, steel);
      box(out, cx, cz, top + 1.9, top + 2.05, 3.2, 3.2, 0, steel);
      cylinder(out, cx, cz, top + 2.05, top + 6.05, 1.5, cedar);
      cone(out, cx, cz, top + 6.05, top + 7.1, 1.6, steel);
      stacks.push_back({cx, cz, top + 7.1});
    }
  }

  const auto slope = rs.dormers ? slopeRun(spec, ring) : std::nullopt;
  if (slope) {
    // Dormers: one over every other bay of the wall below, set into the steep slope a metre above the eaves.
    // The face stands vertical where the slope is at that height, and the cheeks run back into the roof until the
    // slope has passed over the dormer's own top — so it always meets the roof, whatever the pitch.
    const double W = 1.2;
    const double H = 1.5;
    const double base = 1.0;
    const double capRise = 0.45;
    if (base + H + capRise < slope->rise) {
      auto inAt = [&](double yo) -> double { return (slope->run * yo) / slope->rise; };
      for (const Wall& w : walls) {
        if (w.len < 4) continue;
        const double bays = jsMax(1, jsRound(w.len / jsMax(1.6, ctx.bayWidth)));
        const double nx = w.uz * ccw;
        const double nz = -w.ux * ccw;
        const double face = inAt(base);
        const double back = inAt(base + H + capRise) + 0.3;
        // every other bay, never the end bays, where the hips meet
        for (double i = 1; i < bays - 1; i += 2) {
          const double t = (w.len * (i + 0.5)) / bays;
          auto p = [&](double dt, double off, double y) -> V3 {
            return {w.a.x + w.ux * (t + dt) - nx * off, spec.y + y, w.a.z + w.uz * (t + dt) - nz * off};
          };
          const double y0 = base;
          const double y1 = base + H;
          const double hw = W / 2;
          // the face, with a window in it
          const auto& uv = ctx.dormerUV;
          out.quad({p(-hw, face, y0), p(hw, face, y0), p(hw, face, y1), p(-hw, face, y1)}, V3{nx, 0, nz},
                   uv ? std::array<V2, 4>{V2{uv->u0, uv->v1}, V2{uv->u1, uv->v1}, V2{uv->u1, uv->v0}, V2{uv->u0, uv->v0}}
                      : std::array<V2, 4>{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}},
                   ctx.wall, uv ? KIND_ATLAS_CELL : KIND_WALL_PAGE);
          // the cheeks, running back into the slope
          out.quad({p(-hw, back, y0), p(-hw, face, y0), p(-hw, face, y1), p(-hw, back, y1)}, V3{-w.ux, 0, -w.uz},
                   {V2{0, 0}, V2{0.4, 0}, V2{0.4, 0.6}, V2{0, 0.6}}, ctx.wall, KIND_WALL_PAGE);
          out.quad({p(hw, face, y0), p(hw, back, y0), p(hw, back, y1), p(hw, face, y1)}, V3{w.ux, 0, w.uz},
                   {V2{0, 0}, V2{0.4, 0}, V2{0.4, 0.6}, V2{0, 0.6}}, ctx.wall, KIND_WALL_PAGE);
          // a small pitched cap in the roof's colour, ridge running back into the roof
          const double ridge = y1 + capRise;
          out.quad({p(-hw - 0.08, face - 0.1, y1), p(0, face - 0.1, ridge), p(0, back, ridge), p(-hw - 0.08, back, y1)},
                   V3{-w.ux * 0.6, 0.8, -w.uz * 0.6}, {V2{0, 0}, V2{0.3, 0}, V2{0.3, 0.6}, V2{0, 0.6}}, spec.colour, KIND_WALL_PAGE);
          out.quad({p(0, face - 0.1, ridge), p(hw + 0.08, face - 0.1, y1), p(hw + 0.08, back, y1), p(0, back, ridge)},
                   V3{w.ux * 0.6, 0.8, w.uz * 0.6}, {V2{0, 0}, V2{0.3, 0}, V2{0.3, 0.6}, V2{0, 0.6}}, spec.colour, KIND_WALL_PAGE);
          // and the little gable over the face
          out.quad({p(-hw - 0.08, face - 0.1, y1), p(hw + 0.08, face - 0.1, y1), p(0, face - 0.1, ridge), p(0, face - 0.1, ridge)},
                   V3{nx, 0, nz}, {V2{0, 0}, V2{0.4, 0}, V2{0.2, 0.2}, V2{0.2, 0.2}}, ctx.wall, KIND_WALL_PAGE);
          const V3 c = p(0, face, y0);
          dormers.push_back({c[0], c[2], c[1]});
        }
      }
    }
  }
  return res;
}

// roofs.ts:651  An upright box on the wall page, rotated by `ang` (a bearing), no bottom.
inline void box(MeshBuilder& out, double cx, double cz, double y0, double y1, double w, double d, double ang, const Colour& tint) {
  const double s = std::sin(ang);
  const double c = std::cos(ang);
  // local x along the bearing's right, z along it
  auto pt = [&](double lx, double lz, double y) -> V3 { return {cx + lx * c + lz * s, y, cz - lx * s + lz * c}; };
  const double hx = w / 2;
  const double hz = d / 2;
  struct Side { double ax, az, bx, bz; V3 n; };
  const Side sides[4] = {
    {-hx, -hz, hx, -hz, {-s, 0, -c}}, {hx, -hz, hx, hz, {c, 0, -s}},
    {hx, hz, -hx, hz, {s, 0, c}}, {-hx, hz, -hx, -hz, {-c, 0, s}},
  };
  const double tall = (y1 - y0) / 2.4;
  for (const Side& sd : sides) {
    out.quad({pt(sd.ax, sd.az, y0), pt(sd.bx, sd.bz, y0), pt(sd.bx, sd.bz, y1), pt(sd.ax, sd.az, y1)}, sd.n,
             {V2{0, 0}, V2{w / 2.4, 0}, V2{w / 2.4, tall}, V2{0, tall}}, tint, KIND_WALL_PAGE);
  }
  out.quad({pt(-hx, -hz, y1), pt(hx, -hz, y1), pt(hx, hz, y1), pt(-hx, hz, y1)}, V3{0, 1, 0},
           {V2{0, 0}, V2{0.3, 0}, V2{0.3, 0.3}, V2{0, 0.3}}, tint, KIND_WALL_PAGE);
}

// roofs.ts:674  An eight-sided pot, open-topped look given by a darker rim.
inline void cylinder(MeshBuilder& out, double cx, double cz, double y0, double y1, double radius, const Colour& tint) {
  const int n = 8;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2;
    const double a1 = ((double)(i + 1) / n) * M_PI * 2;
    const double am = (a0 + a1) / 2;
    out.quad({V3{cx + std::sin(a0) * radius, y0, cz + std::cos(a0) * radius},
              V3{cx + std::sin(a1) * radius, y0, cz + std::cos(a1) * radius},
              V3{cx + std::sin(a1) * radius * 0.85, y1, cz + std::cos(a1) * radius * 0.85},
              V3{cx + std::sin(a0) * radius * 0.85, y1, cz + std::cos(a0) * radius * 0.85}},
             V3{std::sin(am), 0.1, std::cos(am)}, {V2{0, 0}, V2{0.1, 0}, V2{0.1, 0.2}, V2{0, 0.2}}, tint, KIND_WALL_PAGE);
  }
  const Colour dark{tint[0] * 0.35, tint[1] * 0.35, tint[2] * 0.35};
  V3 pts[8];
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    pts[i] = {cx + std::sin(a) * radius * 0.85, y1, cz + std::cos(a) * radius * 0.85};
  }
  for (int i = 0; i < n; i += 2) {
    out.quad({pts[i], pts[(i + 1) % n], pts[(i + 2) % n], V3{cx, y1, cz}}, V3{0, 1, 0},
             {V2{0, 0}, V2{0.05, 0}, V2{0.05, 0.05}, V2{0, 0.05}}, dark, KIND_WALL_PAGE);
  }
}

// roofs.ts:701  A conical cap: eight sloping triangles to a point.
inline void cone(MeshBuilder& out, double cx, double cz, double y0, double y1, double radius, const Colour& tint) {
  const int n = 8;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2;
    const double a1 = ((double)(i + 1) / n) * M_PI * 2;
    const double am = (a0 + a1) / 2;
    out.quad({V3{cx + std::sin(a0) * radius, y0, cz + std::cos(a0) * radius},
              V3{cx + std::sin(a1) * radius, y0, cz + std::cos(a1) * radius},
              V3{cx, y1, cz}, V3{cx, y1, cz}},
             V3{std::sin(am) * 0.7, 0.7, std::cos(am) * 0.7}, {V2{0, 0}, V2{0.1, 0}, V2{0.1, 0.1}, V2{0, 0.1}}, tint, KIND_WALL_PAGE);
  }
}

// roofs.ts:716  '#rrggbb' -> 0..1 triples; parseInt(…,16) of a non-hex slice is NaN (e.g. 'metal').
inline double parseInt16(const std::string& s) {
  size_t i = 0;
  while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) i++;
  bool neg = false;
  if (i < s.size() && (s[i] == '+' || s[i] == '-')) { neg = s[i] == '-'; i++; }
  if (i + 1 < s.size() && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')) i += 2;
  double v = 0;
  size_t digits = 0;
  for (; i < s.size(); i++) {
    const char c = s[i];
    int d;
    if (c >= '0' && c <= '9') d = c - '0';
    else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
    else break;
    v = v * 16 + d;
    digits++;
  }
  if (!digits) return std::numeric_limits<double>::quiet_NaN();
  return neg ? -v : v;
}
inline Colour hexToRgb(const std::string& hex) {
  std::string h = hex;
  const size_t k = h.find('#');
  if (k != std::string::npos) h.erase(k, 1);  // JS replace(string) removes the first only
  auto sl = [&](size_t a, size_t b) { return a >= h.size() ? std::string() : h.substr(a, std::min(b, h.size()) - a); };
  return {parseInt16(sl(0, 2)) / 255, parseInt16(sl(2, 4)) / 255, parseInt16(sl(4, 6)) / 255};
}

// roofs.ts:739  A roof round courtyards: sloping up from the outer walls AND from the court walls to a flat top between
// them, courts open to the sky. Where the band is too thin for both slopes: a flat top with holes instead.
inline Ring grow(const Ring& hole, double d);
inline double buildRoofAroundCourtsInner(MeshBuilder& out, const Ring& ring, const std::vector<Ring>& holes, const RoofSpec& spec) {
  const double y = spec.y;
  const Colour& colour = spec.colour;
  auto flat = [&]() -> double {
    std::vector<Ring> rings{ring};
    rings.insert(rings.end(), holes.begin(), holes.end());
    capPolygonWithHoles(out, rings, y, colour, 0);
    return y;
  };
  if (spec.shape == "flat" || spec.height < 0.3) return flat();
  // how deep the slopes may run: tried deep first, then shallower until the band takes them
  const double size = ringSize(ring);
  auto inside = [](const Ring& r, const Pt& p) -> bool {
    bool o = false;
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
      if ((r[i].z > p.z) != (r[j].z > p.z) && p.x < ((r[j].x - r[i].x) * (p.z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o;
    }
    return o;
  };
  for (double d = jsMin(jsMin(size * 0.16, spec.height * 0.9), 4); d >= 0.75; d *= 0.7) {
    const auto outer = safeInset(ring, d);
    if (!outer) continue;
    std::vector<Ring> grown;
    for (const Ring& hh : holes) grown.push_back(grow(hh, d));
    bool ok = true;
    for (size_t k = 0; k < grown.size() && ok; k++) {
      const Ring& g = grown[k];
      bool a = true;
      for (const Pt& p : g) if (!inside(*outer, p)) { a = false; break; }
      bool b = a;
      for (size_t m = 0; b && m < grown.size(); m++) {
        if (m == k) continue;
        for (const Pt& p : g) if (inside(grown[m], p)) { b = false; break; }
      }
      // grown, not folded: the same winding as the court and a larger area
      ok = a && b && jsSign(area2(g)) == jsSign(area2(holes[k])) && std::fabs(area2(g)) > std::fabs(area2(holes[k]));
    }
    if (!ok) continue;
    // a steep roof whatever the depth: a mansard-like pitch, never a gentle slope on a narrow band
    const double h = jsMin(spec.height, jsMax(d * 1.25, 2.5));
    skirt(out, ring, *outer, y, y + h, colour);
    for (size_t k = 0; k < holes.size(); k++) skirt(out, holes[k], grown[k], y, y + h, colour);
    std::vector<Ring> rings{*outer};
    rings.insert(rings.end(), grown.begin(), grown.end());
    capPolygonWithHoles(out, rings, y + h, colour, 0);
    return y + h;
  }
  return flat();
}

// roofs.ts:772  A clockwise court ring pushed outward (into the building) by `d`.
inline Ring grow(const Ring& hole, double d) {
  // insetRing moves toward a ring's interior whatever its winding; a negative inset pushes out into the building
  return roofs::insetRing(hole, -d);
}

}  // namespace geo
