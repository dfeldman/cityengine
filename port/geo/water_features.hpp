// water_features.hpp — src/render/water.ts: a landmark's moving water (jets, sheets, pools, splashes) as three meshes (flow / pool / splash).
// water.ts:232-373 geometry only; the shaders are port/godot/shaders/port/water-{flow,pool,splash}. Vertex data (CUSTOM0 in the shaders):
//   flow   uv = (across -1..1, seconds along the flight), colour = (seed, flight length s, 1 jet | 0 sheet, 1)
//   pool   colour = (tint rgb, 1)
//   splash uv = (-1..1, -1..1) disc corner, colour = (seed, 0, 0, 1)
// Frame: the builder's own (local, base at 0); the caller moves the vertices into the world (Water.raise parents the meshes to the placed landmark).
// NOTE: nothing in port/geo feeds this yet: every TS builder that pushes `out.water` (27 files: legionFountain, Versailles, Huntington ...) is unported.
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <vector>
#include "earcut.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"

namespace geo {
namespace water {
using V3w = std::array<double, 3>;
struct XZp { double x, z; };

struct Feature {  // water.ts:41 WaterFeature
  enum Kind { Jet, Sheet, Pool, Splash } kind = Jet;
  V3w at{}, v{};                 // jet: nozzle, velocity (m/s)
  double width = 0.08, spread = 0.25;  // jet (water.ts:210 defaults)
  bool hasLand = false; double land = 0;
  V3w a{}, b{};                  // sheet: the lip a -> b
  double out = 0.6, drop = 0;    // sheet (out defaults 0.6)
  std::vector<XZp> ring; double y = 0; V3w colour{0.18, 0.34, 0.38};  // pool
  double r = 0;                  // splash radius (at = centre)
};

constexpr double G = 9.81;  // water.ts:56

struct Geo {  // water.ts:178 class Geo
  MeshBuilder m;
  uint32_t v(double x, double y, double z, double u, double w, const std::array<double, 4>& c) {
    m.positions.insert(m.positions.end(), {x, y, z}); m.uvs.insert(m.uvs.end(), {u, w}); m.colors.insert(m.colors.end(), {c[0], c[1], c[2], c[3]});
    return (uint32_t)(m.positions.size() / 3 - 1);
  }
  void tri(uint32_t a, uint32_t b, uint32_t c) { m.indices.insert(m.indices.end(), {a, b, c}); }
  uint32_t count() const { return (uint32_t)(m.positions.size() / 3); }
};

inline V3w along(const V3w& at, const V3w& vel, double t) {  // water.ts:196
  return {at[0] + vel[0] * t, at[1] + vel[1] * t - 0.5 * G * t * t, at[2] + vel[2] * t};
}
inline double flight(const V3w& at, const V3w& vel, double floor) {  // water.ts:202 seconds until a jet is back down to `floor`
  const double a = 0.5 * G, b = -vel[1], c = floor - at[1];
  const double d = b * b - 4 * a * c;
  return d < 0 ? 0.5 : (-b + std::sqrt(d)) / (2 * a);
}

inline void addJet(Geo& g, const Feature& j, double seed, double floor) {  // water.ts:208
  const double T = flight(j.at, j.v, floor);
  const int N = 24;
  const double w0 = j.width, spread = j.spread;
  const double horiz = jsHypot({j.v[0], j.v[2]});
  const double fx = horiz > 0.05 ? j.v[0] / horiz : 1, fz = horiz > 0.05 ? j.v[2] / horiz : 0;
  const V3w sides[2] = {horiz > 0.05 ? V3w{-fz, 0, fx} : V3w{1, 0, 0}, horiz > 0.05 ? V3w{0, 1, 0} : V3w{0, 0, 1}};
  for (int k = 0; k < 2; k++) {
    const V3w& side = sides[k];
    const uint32_t base = g.count();
    for (int s = 0; s <= N; s++) {
      const double t = ((double)s / N) * T;
      const V3w p = along(j.at, j.v, t);
      const double w = w0 + spread * (t / T) * (horiz > 0.05 ? 1 : 1.6);
      const double ww = k == 1 && horiz > 0.05 ? w * 0.5 : w;
      for (double u : {-1.0, 1.0}) g.v(p[0] + side[0] * ww * u, p[1] + side[1] * ww * u, p[2] + side[2] * ww * u, u, t, {seed, T, 1, 1});
    }
    for (int s = 0; s < N; s++) { const uint32_t a = base + (uint32_t)s * 2; g.tri(a, a + 1, a + 3); g.tri(a, a + 3, a + 2); }
  }
}

inline void addSheet(Geo& g, const Feature& sh, double seed) {  // water.ts:233
  const double T = std::sqrt((2 * sh.drop) / G);
  const double dx = sh.b[0] - sh.a[0], dz = sh.b[2] - sh.a[2];
  const double L = jsOr1(jsHypot({dx, dz}));
  const double nx = dz / L, nz = -dx / L;
  const int N = 14; const int M = (int)std::max(2.0, jsRound(L / 1.5));
  const uint32_t base = g.count();
  for (int s = 0; s <= N; s++) {
    const double t = ((double)s / N) * T;
    for (int m = 0; m <= M; m++) {
      const double f = (double)m / M;
      const double x = sh.a[0] + dx * f + nx * sh.out * t, z = sh.a[2] + dz * f + nz * sh.out * t;
      const double y = sh.a[1] + (sh.b[1] - sh.a[1]) * f - 0.5 * G * t * t;
      g.v(x, y, z, f * 2 - 1, t, {seed, T, 0, 1});
    }
  }
  for (int s = 0; s < N; s++) for (int m = 0; m < M; m++) {
    const uint32_t a = base + (uint32_t)(s * (M + 1) + m);
    g.tri(a, a + 1, a + (uint32_t)M + 2); g.tri(a, a + (uint32_t)M + 2, a + (uint32_t)M + 1);
  }
}

inline void addPool(Geo& g, const Feature& pl) {  // water.ts:255 (earcut, not a fan: a pond that is not convex)
  const uint32_t first = g.count();
  std::vector<double> flat;
  for (const XZp& q : pl.ring) { g.v(q.x, pl.y, q.z, 0, 0, {pl.colour[0], pl.colour[1], pl.colour[2], 1}); flat.push_back(q.x); flat.push_back(q.z); }
  for (uint32_t k : earcut(flat, {})) g.m.indices.push_back(first + k);
}

inline void addSplash(Geo& g, const Feature& sp, double seed) {  // water.ts:264
  const uint32_t base = g.count();
  const double uw[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (const auto& q : uw) g.v(sp.at[0] + q[0] * sp.r, sp.at[1], sp.at[2] + q[1] * sp.r, q[0], q[1], {seed, 0, 0, 1});
  g.tri(base, base + 1, base + 2); g.tri(base, base + 2, base + 3);
}

inline bool inside(const std::vector<XZp>& ring, double x, double z) {  // water.ts:274
  bool hit = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const XZp &a = ring[i], &b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit;
  }
  return hit;
}

/** water.ts:288 landing: the highest pool below the apex the jet comes down INTO, else the lowest pool, else the ground */
inline double landing(const Feature& j, const std::vector<const Feature*>& pools) {
  if (j.hasLand) return j.land;
  if (pools.empty()) return 0;
  const double vy = std::max(0.0, j.v[1]), apex = j.at[1] + vy * vy / (2 * G);
  std::vector<const Feature*> sorted = pools;
  std::stable_sort(sorted.begin(), sorted.end(), [](const Feature* a, const Feature* b) { return b->y < a->y; });
  for (const Feature* p : sorted) {
    if (p->y >= apex) continue;
    const V3w q = along(j.at, j.v, flight(j.at, j.v, p->y));
    if (inside(p->ring, q[0], q[2])) return p->y;
  }
  double lo = pools[0]->y; for (const Feature* p : pools) lo = std::min(lo, p->y);
  return lo;
}

struct Meshes { MeshBuilder flow, pool, splash; };
/** water.ts:310 Water.raise: the features of one landmark -> its three meshes (the same `seed = (k * 0.618) % 1`) */
inline Meshes raise(const std::vector<Feature>& features) {
  Geo flow, pool, splash;
  std::vector<const Feature*> pools;
  for (const Feature& f : features) if (f.kind == Feature::Pool) pools.push_back(&f);
  for (size_t k = 0; k < features.size(); k++) {
    const Feature& f = features[k];
    const double seed = std::fmod((double)k * 0.618, 1.0);
    if (f.kind == Feature::Jet) addJet(flow, f, seed, landing(f, pools));
    else if (f.kind == Feature::Sheet) addSheet(flow, f, seed);
    else if (f.kind == Feature::Pool) addPool(pool, f);
    else addSplash(splash, f, seed);
  }
  return {std::move(flow.m), std::move(pool.m), std::move(splash.m)};
}
}  // namespace water
}  // namespace geo
