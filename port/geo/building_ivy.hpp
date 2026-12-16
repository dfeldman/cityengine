// building_ivy.hpp — src/render/building-ivy.ts (which walls of generic buildings carry ivy) and src/render/landmarks/ivy.ts ivyWall (the mantle itself: a sheet and clumps in the
// cartoon `foliage` surface). Line-by-line port, TS names kept, `// building-ivy.ts:N` tags. The Babylon tail (Mesh, cartoonMaterial 'cartoonStatic') is the caller's
// (city_buildings.hpp hands the MeshBuilder to the ground part "ivy:<tile>"). `?ivy=N` is `IVY_MULT` (default 1); IVY_PLACED (window.__ivy) is not kept.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "landmarks/models.hpp"
#include "mesh_builder.hpp"

namespace geo {
namespace ivy {

inline const Rgb IVY_GREEN{0.21, 0.33, 0.16};  // ivy.ts:30

/** ivy.ts:36 IvyOpts (optionals as flags) */
struct IvyOpts {
  bool fromGround = true;       // from: 'ground' | 'top'
  double y = 0;
  double reach = 0;
  std::optional<double> vary, max, taper;
  std::function<double(double)> extent;  // empty = undefined
  std::function<bool(double)> skip;
  std::optional<std::array<double, 2>> taperEnds;
  std::optional<Rgb> colour;
  std::optional<double> seed;
  std::optional<double> lift;
};

inline double hash(double x) { const double s = jsSin(x * 127.1 + 311.7) * 43758.5453; return s - std::floor(s); }  // ivy.ts:62

/** ivy.ts:69 ivyWall: ivy over the wall from `a` to `b` whose outward normal is `n` (unit, horizontal) */
inline void ivyWall(MeshBuilder& m, const P2& a, const P2& b, const P2& n, const IvyOpts& o) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 0.25) return;
  const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
  const double seed = o.seed ? *o.seed : jsRound(a.x * 7 + a.z * 13);
  const double ph = hash(seed) * 6.283;
  const double vary = o.vary ? *o.vary : o.reach / 3;
  const double taper = o.taper ? *o.taper : 1.4;
  const double tag = surfaceTag("foliage");
  const Rgb base = o.colour ? *o.colour : IVY_GREEN;
  const double INF = std::numeric_limits<double>::infinity();
  auto reachAt = [&](double u) -> double {
    if (o.skip && o.skip(u)) return 0;
    double r = o.extent ? o.extent(u) : o.reach + vary * (0.55 * jsSin(u * 0.21 + ph) + 0.3 * jsSin(u * 0.53 + ph * 2.3) + 0.15 * jsSin(u * 1.37 + ph * 3.1));
    const double t0 = o.taperEnds ? (*o.taperEnds)[0] : taper, t1 = o.taperEnds ? (*o.taperEnds)[1] : taper;
    if (t0 > 0) r *= jsMin(1, u / t0);
    if (t1 > 0) r *= jsMin(1, (L - u) / t1);
    return jsMin(o.max ? *o.max : INF, r);
  };
  const double up = o.fromGround ? 1 : -1;
  const double lift = o.lift ? *o.lift : 0;
  auto P = [&](double u, double y, double off) -> V3 { return {a.x + tx * u + n.x * (off + lift), y, a.z + tz * u + n.z * (off + lift)}; };
  const double cell = 0.45;
  const int nc = (int)jsMax(1, jsRound(L / cell));
  const double du = L / nc;
  std::vector<double> edge;
  for (int c = 0; c <= nc; c++) {
    const double r = reachAt(c * du);
    edge.push_back(r < 0.3 ? 0 : jsMax(0, r + (hash(seed + c * 3.7) - 0.5) * 0.3));
  }
  auto tone = [&](double c, double k) -> Rgb { const double s = 0.9 + hash(seed * 0.37 + c * 1.9 + k) * 0.16; return {base[0] * s, base[1] * s, base[2] * s}; };
  const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  for (int c = 0; c < nc; c++) {
    const double r0 = edge[(size_t)c], r1 = edge[(size_t)c + 1];
    if (r0 <= 0 && r1 <= 0) continue;
    const double u0 = c * du, u1 = u0 + du;
    const double e0 = o.y + up * r0, e1 = o.y + up * r1;
    const std::array<V3, 4> q = up > 0 ? std::array<V3, 4>{{P(u0, o.y, 0.06), P(u1, o.y, 0.06), P(u1, e1, 0.06), P(u0, e0, 0.06)}}
                                       : std::array<V3, 4>{{P(u0, e0, 0.06), P(u1, e1, 0.06), P(u1, o.y, 0.06), P(u0, o.y, 0.06)}};
    m.quad(q, {n.x, 0, n.z}, UV, tone(c, 0), tag);
  }
  auto lerpEdge = [&](double u) -> double {
    const int k = (int)jsMin(nc - 1, jsMax(0, std::floor(u / du))); const double f = u / du - k;
    return edge[(size_t)k] * (1 - f) + edge[(size_t)k + 1] * f;
  };
  const double gu = 1.05, gy = 0.95;
  for (int i = 0; i * gu < L; i++) {
    for (int j = 0;; j++) {
      const double h1 = hash(seed + i * 13.1 + j * 7.7), h2 = hash(seed + i * 5.3 + j * 11.9), h3 = hash(seed + i * 2.9 + j * 3.3);
      const double u = (i + 0.2 + h1 * 0.6) * gu, d = (j + 0.25 + h2 * 0.5) * gy;
      const double r = lerpEdge(jsMin(u, L - 0.01));
      if (d > r - 0.35 || j > 60) break;
      if (h3 < 0.42) continue;
      const double w = 0.45 + h1 * 0.6, hh = 0.35 + h2 * 0.5, off = 0.12 + h3 * 0.14;
      const double w0 = jsMax(0, u - w / 2), w1 = jsMin(L, u + w / 2);
      const double y0 = o.y + up * (d - hh / 2), y1 = o.y + up * (d + hh / 2);
      const double lo = jsMin(y0, y1), hi = jsMax(y0, y1);
      const Rgb t = tone(i * 7 + j, 1); const Rgb col{t[0] * 1.06, t[1] * 1.06, t[2] * 1.04};
      m.quad({{P(w0, lo, off), P(w1, lo, off), P(w1, hi, off), P(w0, hi, off)}}, {n.x, 0, n.z}, UV, col, tag);
      m.quad({{P(w0, hi, 0.06), P(w0, hi, off), P(w1, hi, off), P(w1, hi, 0.06)}}, {0, 1, 0}, UV, tone(i + j, 2), tag);
      m.quad({{P(w1, lo, 0.06), P(w1, lo, off), P(w0, lo, off), P(w0, lo, 0.06)}}, {0, -1, 0}, UV, tone(i + j, 2), tag);
      m.quad({{P(w0, lo, 0.06), P(w0, lo, off), P(w0, hi, off), P(w0, hi, 0.06)}}, {-tx, 0, -tz}, UV, tone(i + j, 3), tag);
      m.quad({{P(w1, hi, 0.06), P(w1, hi, off), P(w1, lo, off), P(w1, lo, 0.06)}}, {tx, 0, tz}, UV, tone(i + j, 3), tag);
    }
  }
}

// ============================================================ building-ivy.ts
struct IvyPick { bool all = true; double reach = 0; };  // building-ivy.ts:24 (walls 'all' | 'side')
inline const std::map<long long, IvyPick>& IVY_PICKS() {  // :35
  static const std::map<long long, IvyPick> m{
    {86424813, {true, 0.92}}, {82228541, {true, 0.14}}, {82557203, {true, 0.3}}, {83235595, {true, 0.6}}, {79804346, {true, 0.85}}, {63649303, {true, 0.55}},
  };
  return m;
}

struct BuildingIvyT {  // :44 BUILDING_IVY
  std::map<std::string, double> rate{
    {"brick", 0.05}, {"brownstone", 0.035}, {"classical", 0.03}, {"marais", 0.025}, {"vosges", 0.03}, {"victorian", 0.012}, {"edwardian", 0.012},
    {"stucco", 0.015}, {"sfapartment", 0.008}, {"tenement", 0.01}, {"haussmann", 0.006}, {"bauhaus", 0.01}, {"brutalist", 0.006},
    {"skyscraper", 0}, {"operaGlass", 0}, {"opera", 0}, {"chinatown", 0},
  };
  double other = 0.01;
  double sideWall = 0.65;
  double front = 0.35;
  double frontMaxH = 11;
  double reach[2] = {0.3, 0.8};
  double maxReach = 12;
  double minWall = 3.5;
  double clearance = 0.7;
  double vary = 0.3;
  double taper = 2.2;
  double lift = 0.24;
  Rgb colour{0.24, 0.37, 0.17};
  double underTop = 0.4;
};
inline BuildingIvyT BUILDING_IVY;
inline double IVY_MULT = 1;  // :78 ?ivy=N (0 = none)

inline double hash01(double id, double salt) {  // :83
  const int32_t x = toInt32(id * 131 + salt) ^ (int32_t)0x2c1b3c6d;
  const uint32_t v = (uint32_t)imul((double)x, (double)(int32_t)0x85ebca6bu);
  return (double)(v % 10007u) / 10007.0;
}

/** :88 Whether a building carries any ivy: a pick, or its style's random share */
inline bool hasIvy(double id, const std::string& style) {
  if (IVY_PICKS().count((long long)id)) return true;
  const auto it = BUILDING_IVY.rate.find(style);
  return hash01(id, 7) < (it != BUILDING_IVY.rate.end() ? it->second : BUILDING_IVY.other) * IVY_MULT;
}

/** :99 buildingIvy: ivy over building `id`'s walls (ring anticlockwise, walls from y to y + height; absolute heights) into `out` */
inline void buildingIvy(MeshBuilder& out, double id, const std::string& style, const std::vector<P2>& ring, double y, double height, bool noShops,
                        const std::function<bool(int)>& streetOf, const std::function<double(double, double)>& groundAt, const std::function<bool(double, double)>& clear) {
  if (!hasIvy(id, style) || height < 2.5) return;
  const auto pk = IVY_PICKS().find((long long)id);
  const IvyPick* pick = pk == IVY_PICKS().end() ? nullptr : &pk->second;
  const BuildingIvyT& C = BUILDING_IVY;
  const int n = (int)ring.size();
  std::vector<double> share((size_t)n, 0.0), ground((size_t)n, 0.0);
  for (int i = 0; i < n; i++) {
    const P2& a = ring[(size_t)i]; const P2& b = ring[(size_t)((i + 1) % n)];
    const double len = jsHypot({b.x - a.x, b.z - a.z});
    if (len < C.minWall) continue;
    const bool street = streetOf(i);
    if (pick) {
      if (!pick->all && street) continue;  // (every pick is 'all')
    } else {
      const double r = hash01(id, 31 + i);
      if (street ? !(noShops && height <= C.frontMaxH && r < C.front) : r >= C.sideWall) continue;
    }
    const double nx = (b.z - a.z) / len, nz = -(b.x - a.x) / len;
    bool open = true;
    for (double t : {0.15, 0.5, 0.85}) if (!clear(a.x + (b.x - a.x) * t + nx * C.clearance, a.z + (b.z - a.z) * t + nz * C.clearance)) { open = false; break; }
    if (!open) continue;
    share[(size_t)i] = pick ? pick->reach : C.reach[0] + (C.reach[1] - C.reach[0]) * hash01(id, 97);
    ground[(size_t)i] = jsMax(y, jsMin(groundAt(a.x + nx * 0.8, a.z + nz * 0.8), groundAt(b.x + nx * 0.8, b.z + nz * 0.8)));
  }
  for (int i = 0; i < n; i++) {  // :133 a short return between two grown walls is grown over too
    const P2& a = ring[(size_t)i]; const P2& b = ring[(size_t)((i + 1) % n)];
    const double len = jsHypot({b.x - a.x, b.z - a.z});
    if (share[(size_t)i] > 0 || len >= C.minWall || len < 0.3) continue;
    const double p = share[(size_t)((i + n - 1) % n)], q = share[(size_t)((i + 1) % n)];
    if (p <= 0 && q <= 0) continue;
    const double nx = (b.z - a.z) / len, nz = -(b.x - a.x) / len;
    if (!clear((a.x + b.x) / 2 + nx * C.clearance, (a.z + b.z) / 2 + nz * C.clearance)) continue;
    share[(size_t)i] = jsMax(p, q);
    ground[(size_t)i] = jsMax(y, jsMin(groundAt(a.x + nx * 0.8, a.z + nz * 0.8), groundAt(b.x + nx * 0.8, b.z + nz * 0.8)));
  }
  const double top = y + height - C.underTop;
  const double ph = hash01(id, 5) * 6.283;
  double u0 = 0;
  const double INF = std::numeric_limits<double>::infinity();
  for (int i = 0; i < n; i++) {
    const P2& a = ring[(size_t)i]; const P2& b = ring[(size_t)((i + 1) % n)];
    const double len = jsHypot({b.x - a.x, b.z - a.z});
    const double start = u0;
    u0 += len;
    if (share[(size_t)i] <= 0) continue;
    const double g = ground[(size_t)i];
    const double reach = jsMin(jsMin(pick ? INF : C.maxReach, share[(size_t)i] * height), top - g);
    if (reach < 0.8) continue;
    const double nx = (b.z - a.z) / len, nz = -(b.x - a.x) / len;
    auto lenOf = [&](int j) { return jsHypot({ring[(size_t)((j + 1) % n)].x - ring[(size_t)j].x, ring[(size_t)((j + 1) % n)].z - ring[(size_t)j].z}); };
    auto runs = [&](int j) { return share[(size_t)j] > 0 || lenOf(j) < C.minWall; };
    const std::array<double, 2> taperEnds{runs((i + n - 1) % n) ? 0 : C.taper, runs((i + 1) % n) ? 0 : C.taper};
    const double vary = reach * C.vary;
    auto extent = [=](double u) -> double {
      const double s = start + u;
      return 0.25 + reach + vary * (0.55 * jsSin(s * 0.21 + ph) + 0.3 * jsSin(s * 0.53 + ph * 2.3) + 0.15 * jsSin(s * 1.37 + ph * 3.1));
    };
    IvyOpts o; o.fromGround = true; o.y = g - 0.25; o.reach = 0; o.extent = extent; o.taperEnds = taperEnds;
    o.max = top - g + 0.25; o.seed = id * 7 + i * 13; o.lift = C.lift; o.colour = C.colour;
    ivyWall(out, a, P2{b.x, b.z}, P2{nx, nz}, o);
  }
}

}  // namespace ivy
}  // namespace geo
