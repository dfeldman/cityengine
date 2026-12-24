// cliffs.hpp — src/render/cliffs.ts: ROCKY CLIFFS, the per-tile geometry (cliffsLayer.build). In a zone with props.cliffs (Lands End, Sutro Baths) the steep
// ground and a ragged strip along the water's edge are bare rock: 2 m cells over the grass plus boulders, and jointed crag blocks on the steep slopes.
// Drawn with the rock-material shader (triplanar photographed rock; plain COLOR = the builder's tint, alpha unused).
// Every tunable is cliffs.ts's own constant (STEP, STEEP, SHORE, BLOCK_STEP, BLOCK_SHARE, ROCK).
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "terrain.hpp"
#include "rocks.hpp"
#include "tile.hpp"

namespace geo {
namespace cliffs {
using Rgb3 = std::array<double, 3>;
TUNE(double, STEP, 2); TUNE(double, STEEP, 0.36); TUNE(double, SHORE, 18); TUNE(double, BLOCK_STEP, 2.4); TUNE(double, BLOCK_SHARE, 0.8);  // cliffs.ts:27-47
TUNE(int, SCULPT, 1); TUNE(double, STONE_STEP, 4.8); TUNE(double, LEDGE, 1.5); TUNE(double, LEDGE_MAX, 2.0);  // (port) G9: 0 = the old boxes; one stone a so many metres; the ledges' height by the slope, and at most
constexpr Rgb3 ROCK{0.6, 0.59, 0.57};
constexpr double ROCK_TAG = 3.0 / 64.0;  // cliffs.ts:91 surfaceTag('granite') = SURFACES.granite / 64

struct Zone { std::vector<double> ring; double bbox[4] = {0, 0, 0, 0}; };  // map/adapt.ts:41 local metres, bbox x0 z0 x1 z1
struct WaterPoly { Flat ring; std::vector<Flat> holes; };
struct Way { Flat pts; double half = 1; };

inline bool inRingF(const Flat& ring, double x, double z) {  // zones.ts:53 inRing
  bool o = false;
  for (size_t i = 0, j = ring.size() - 2; i < ring.size(); j = i, i += 2)
    if ((ring[i + 1] > z) != (ring[j + 1] > z) && x < ((ring[j] - ring[i]) * (z - ring[i + 1])) / (ring[j + 1] - ring[i + 1]) + ring[i]) o = !o;
  return o;
}
inline double hash(double a, double b) {  // cliffs.ts:99
  const int32_t fa = toInt32(std::floor(a)) ^ toInt32(2654435769.0);       // 0x9e3779b9
  const int32_t t1 = imul(fa, 2246822507.0);                                // 0x85ebca6b
  const int32_t t2 = imul(std::floor(b), 3266489909.0);                     // 0xc2b2ae35
  const uint32_t h = (uint32_t)imul(t1 ^ t2, 668265261.0);                  // 0x27d4eb2d
  return h / 4294967296.0;
}
inline double patch(double x, double z, double scale) {  // cliffs.ts:103 smooth value noise, a feature every `scale` metres
  const double gx = x / scale, gz = z / scale;
  const double ix = std::floor(gx), iz = std::floor(gz), fx = gx - ix, fz = gz - iz;
  const double sx = fx * fx * (3 - 2 * fx), sz = fz * fz * (3 - 2 * fz);
  const double a = hash(ix, iz), b = hash(ix + 1, iz), c = hash(ix, iz + 1), d = hash(ix + 1, iz + 1);
  return (a + (b - a) * sx) + ((c + (d - c) * sx) - (a + (b - a) * sx)) * sz;
}

/** cliffs.ts:50 block: a jointed block of rock, a box turned `yaw`, its +z down the slope, from y0 up to y1 */
inline void block(MeshBuilder& out, double cx, double cz, double y0, double y1, double hx, double hz, double yaw, const Rgb3& tint, double tag) {
  const double c = jsCos(yaw), s = jsSin(yaw);
  using V = std::array<double, 3>;
  const auto P = [&](double lx, double y, double lz) -> V { return {cx + lx * c + lz * s, y, cz - lx * s + lz * c}; };
  const std::array<std::array<double, 2>, 4> uv{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  const Rgb3 top{tint[0] * 1.08, tint[1] * 1.08, tint[2] * 1.06};
  const auto j = [&](double k) { const double v = jsSin(cx * 12.9898 + cz * 78.233 + k * 37.719) * 43758.5453; return v - std::floor(v); };
  const double H = y1 - y0;
  const double t[4] = {y1 - j(1) * H * 0.18, y1 - j(2) * H * 0.18, y1 - j(3) * H * 0.18, y1 - j(4) * H * 0.18};
  const double ix = hx * (0.78 + 0.15 * j(5)), iz = hz * (0.75 + 0.15 * j(6)), lean = hz * 0.15 * j(7);
  const V b[4] = {P(-hx, y0, -hz), P(hx, y0, -hz), P(hx, y0, hz), P(-hx, y0, hz)};
  const V u[4] = {P(-ix, t[0], -iz), P(ix, t[1], -iz), P(ix, t[2], iz - lean), P(-ix, t[3], iz - lean)};
  const auto face = [&](const V& a, const V& bb, const V& cc, const V& d, const Rgb3& colour) {
    const double e1[3] = {bb[0] - a[0], bb[1] - a[1], bb[2] - a[2]}, e2[3] = {d[0] - a[0], d[1] - a[1], d[2] - a[2]};
    V n{e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
    const double L = jsOr1(jsHypot({n[0], n[1], n[2]}));
    const double mx = (a[0] + cc[0]) / 2 - cx, mz = (a[2] + cc[2]) / 2 - cz, my = (a[1] + cc[1]) / 2 - (y0 + y1) / 2;  // outward: away from the block's middle
    const double sgn = n[0] * mx + n[1] * my + n[2] * mz < 0 ? -1 : 1;
    out.quad({a, bb, cc, d}, {sgn * n[0] / L, sgn * n[1] / L, sgn * n[2] / L}, uv, colour, tag);
  };
  face(u[0], u[1], u[2], u[3], top);
  face(b[3], b[2], u[2], u[3], tint);
  face(b[1], b[0], u[0], u[1], tint);
  face(b[2], b[1], u[1], u[2], tint);
  face(b[0], b[3], u[3], u[0], tint);
}

/** cliffs.ts:115 waterMask: the water as drawn, rasterised once per tile at a metre (even-odd, as `inside` counts) */
struct WaterMask {
  double x0, z0; int cols, rows; std::vector<uint8_t> mask; const std::vector<WaterPoly>* water;
  WaterMask(const std::vector<WaterPoly>& w, double x0_, double z0_, double x1, double z1) : x0(x0_), z0(z0_), water(&w) {
    cols = (int)std::ceil(x1 - x0); rows = (int)std::ceil(z1 - z0);
    mask.assign((size_t)cols * rows, 0);
    for (const WaterPoly& wp : w) {
      std::vector<std::vector<double>> cross((size_t)rows);
      std::vector<const Flat*> rings{&wp.ring}; for (const Flat& h : wp.holes) rings.push_back(&h);
      for (const Flat* ring : rings) {
        for (size_t i = 0, j = ring->size() - 2; i < ring->size(); j = i, i += 2) {
          const double ax = (*ring)[i], az = (*ring)[i + 1], bx = (*ring)[j], bz = (*ring)[j + 1];
          if (az == bz) continue;
          const double lo = std::min(az, bz), hi = std::max(az, bz);
          const int r0 = std::max(0, (int)std::ceil(lo - z0 - 0.5)), r1 = std::min(rows - 1, (int)std::ceil(hi - z0 - 0.5) - 1);
          for (int r = r0; r <= r1; r++) {
            const double z = z0 + r + 0.5;
            if ((az > z) == (bz > z)) continue;
            cross[(size_t)r].push_back(((bx - ax) * (z - az)) / (bz - az) + ax);
          }
        }
      }
      for (int r = 0; r < rows; r++) {
        auto& c = cross[(size_t)r];
        if (c.size() < 2) continue;
        std::sort(c.begin(), c.end());
        for (size_t k = 0; k + 1 < c.size(); k += 2) {
          const int cA = std::max(0, (int)std::ceil(c[k] - x0 - 0.5)), cB = std::min(cols - 1, (int)std::ceil(c[k + 1] - x0 - 0.5) - 1);
          for (int col = cA; col <= cB; col++) mask[(size_t)r * cols + col] = 1;
        }
      }
    }
  }
  bool operator()(double x, double z) const {
    const int col = (int)std::floor(x - x0), r = (int)std::floor(z - z0);
    if (col < 0 || r < 0 || col >= cols || r >= rows) {  // off the grid: the polygons themselves
      for (const WaterPoly& w : *water) { if (!inRingF(w.ring, x, z)) continue; bool inHole = false; for (const Flat& h : w.holes) if (inRingF(h, x, z)) inHole = true; if (!inHole) return true; }
      return false;
    }
    return mask[(size_t)r * cols + col] == 1;
  }
};

/** cliffs.ts:156 wayIndex: the ways near a point, bucketed in 10 m cells */
struct WayIndex {
  struct Seg { double ax, az, bx, bz, half; };
  std::unordered_map<int32_t, std::vector<Seg>> cells;
  static int32_t key(int i, int j) { return ((i & 0x7fff) << 15) | (j & 0x7fff); }
  explicit WayIndex(const std::vector<Way>& ways) {
    const double REACH = 4.5;
    for (const Way& w : ways) {
      for (size_t i = 2; i + 1 < w.pts.size(); i += 2) {
        const double ax = w.pts[i - 2], az = w.pts[i - 1], bx = w.pts[i], bz = w.pts[i + 1], m = w.half + REACH;
        const Seg seg{ax, az, bx, bz, w.half};
        for (int gx = (int)std::floor((std::min(ax, bx) - m) / 10); gx <= (int)std::floor((std::max(ax, bx) + m) / 10); gx++)
          for (int gz = (int)std::floor((std::min(az, bz) - m) / 10); gz <= (int)std::floor((std::max(az, bz) + m) / 10); gz++) cells[key(gx, gz)].push_back(seg);
      }
    }
  }
  bool operator()(double x, double z, double r) const {
    const auto it = cells.find(key((int)std::floor(x / 10), (int)std::floor(z / 10)));
    if (it == cells.end()) return false;
    for (const Seg& sg : it->second) {
      const double dx = sg.bx - sg.ax, dz = sg.bz - sg.az; double L2 = dx * dx + dz * dz; if (L2 == 0) L2 = 1e-6;
      const double t = std::max(0.0, std::min(1.0, ((x - sg.ax) * dx + (z - sg.az) * dz) / L2));
      if (jsHypot({x - sg.ax - dx * t, z - sg.az - dz * t}) < r + sg.half) return true;
    }
    return false;
  }
};

/** cliffs.ts:196 cliffsLayer.build: one tile's rock. `zones` = the index zones with props.cliffs; water / ways from the tile and its neighbours. */
inline MeshBuilder tile(const std::vector<Zone>& zones, Terrain& terrain, std::optional<double> sea, double rx0, double rz0, double rx1, double rz1,
                        const std::vector<WaterPoly>& water, const std::vector<Way>& ways, double blockShare = BLOCK_SHARE, bool sculpt = SCULPT != 0) {
  MeshBuilder out;
  std::vector<const Zone*> here;
  for (const Zone& z : zones) if (z.bbox[0] < rx1 && z.bbox[2] > rx0 && z.bbox[1] < rz1 && z.bbox[3] > rz0) here.push_back(&z);
  if (here.empty()) return out;
  const auto inHere = [&](double x, double z) { for (const Zone* zn : here) if (inRingF(zn->ring, x, z)) return true; return false; };
  const WaterMask wet(water, rx0 - 28, rz0 - 28, rx1 + 28, rz1 + 28);  // out past the tile by the shore's furthest look, SHORE x 1.4, and a block's jitter
  const WayIndex onWay(ways);
  const auto wideSlope = [&](double x, double z) {
    return jsHypot({(terrain.rawHeightAt(x + 5, z) - terrain.rawHeightAt(x - 5, z)) / 10, (terrain.rawHeightAt(x, z + 5) - terrain.rawHeightAt(x, z - 5)) / 10});
  };
  static const std::array<std::array<double, 2>, 12> AROUND = [] { std::array<std::array<double, 2>, 12> a{}; for (int i = 0; i < 12; i++) a[(size_t)i] = {jsCos((i / 12.0) * 6.283185307179586), jsSin((i / 12.0) * 6.283185307179586)}; return a; }();
  if (sculpt) {  // (port) G9: ONE surface over the rocky cells, its corners shared, lifted in ledges and let into the soil at its rim; large stones bedded in it
    std::unordered_map<int64_t, int> cell; std::unordered_map<int64_t, std::array<double, 3>> corner; const auto id = [](int i, int j) { return ((int64_t)i << 32) ^ (uint32_t)j; };
    const auto X = [&](int i) { return rx0 + i * STEP; }; const auto Z = [&](int j) { return rz0 + j * STEP; };
    const auto isRock = [&](int i, int j) -> bool {
      const auto it = cell.find(id(i, j)); if (it != cell.end()) return it->second != 0; int& r = cell[id(i, j)]; r = 0; const double x = X(i), z = Z(j), cx = x + STEP / 2, cz = z + STEP / 2; if (!inHere(cx, cz)) return false;
      if (sea && std::max({terrain.rawHeightAt(x, z), terrain.rawHeightAt(x + STEP, z), terrain.rawHeightAt(x, z + STEP), terrain.rawHeightAt(x + STEP, z + STEP)}) < *sea + 0.3) return false;
      if (wet(cx, cz) || onWay(cx, cz, 1.5)) return false;
      if (wideSlope(cx, cz) < STEEP * (0.85 + 0.3 * hash(cx * 3, cz * 7))) { if (water.empty()) return false; const double reach = SHORE * (0.6 + 0.8 * patch(cx + 900, cz, 25)); bool near = false; for (const auto& d : AROUND) if (wet(cx + d[0] * reach, cz + d[1] * reach)) { near = true; break; } if (!near) return false; }
      r = 1; return true; };
    const auto at = [&](int i, int j) -> const std::array<double, 3>& {
      const auto it = corner.find(id(i, j)); if (it != corner.end()) return it->second; double x = X(i), z = Z(j);
      if (!(isRock(i, j) && isRock(i - 1, j) && isRock(i, j - 1) && isRock(i - 1, j - 1))) return corner[id(i, j)] = {x, terrain.rawHeightAt(x, z) - 0.12, z};
      const double slope = wideSlope(x, z), t = patch(x + 60, z, 6.5) * 3, f = t - std::floor(t), up = std::min(LEDGE_MAX, 0.25 + slope * LEDGE) * (onWay(x, z, 3.5) ? 0.35 : 1);
      const double lift = 0.12 + up * ((std::floor(t) + std::min(1.0, std::max(0.0, (f - 0.6) / 0.3))) / 3 * 0.8 + patch(x, z + 300, 2.7) * 0.35);
      x += (hash(x * 3, z) - 0.5) * STEP * 0.45; z += (hash(x, z * 3) - 0.5) * STEP * 0.45; return corner[id(i, j)] = {x, terrain.rawHeightAt(x, z) + lift, z}; };
    const int ni = (int)jsRound((rx1 - rx0) / STEP), nj = (int)jsRound((rz1 - rz0) / STEP);
    std::unordered_map<int64_t, uint32_t> made; const auto vert = [&](int i, int j) -> uint32_t {
      const auto it = made.find(id(i, j)); if (it != made.end()) return it->second; const std::array<double, 3> p = at(i, j), a = at(i - 1, j), b = at(i + 1, j), c = at(i, j - 1), d = at(i, j + 1);
      const double u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, w[3] = {d[0] - c[0], d[1] - c[1], d[2] - c[2]}; double n[3] = {u[2] * w[1] - u[1] * w[2], u[0] * w[2] - u[2] * w[0], u[1] * w[0] - u[0] * w[1]}; if (n[1] < 0) for (double& q : n) q = -q;
      const double L = std::max(1e-9, std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2])), hollow = std::min(0.22, std::max(-0.1, ((a[1] + b[1] + c[1] + d[1]) / 4 - p[1]) * 0.35)), v = (0.8 + 0.3 * patch(p[0], p[2], 9)) * (1 - hollow);
      const uint32_t q = rocks::vertex(out, p[0], p[1], p[2], {ROCK[0] * v, ROCK[1] * v * 0.985, ROCK[2] * v * 0.95}, ROCK_TAG); for (int k = 0; k < 3; k++) out.normals[q * 3 + k] = n[k] / L; return made[id(i, j)] = q; };
    for (int i = 0; i < ni; i++) for (int j = 0; j < nj; j++) if (isRock(i, j)) { const uint32_t a = vert(i, j), b = vert(i + 1, j), c = vert(i, j + 1), d = vert(i + 1, j + 1);
      if (hash(X(i) * 5, Z(j) * 3) < 0.5) out.indices.insert(out.indices.end(), {a, b, c, b, d, c}); else out.indices.insert(out.indices.end(), {a, b, d, a, d, c}); }
    for (double x = rx0; x < rx1; x += STONE_STEP) for (double z = rz0; z < rz1; z += STONE_STEP) {
      const double cx = x + STONE_STEP * (0.15 + 0.7 * hash(x * 3, z)), cz = z + STONE_STEP * (0.15 + 0.7 * hash(x, z * 3)); if (hash(cx * 17, cz * 19) > blockShare || !inHere(cx, cz)) continue;
      const double g = terrain.rawHeightAt(cx, cz), gx = (terrain.rawHeightAt(cx + 5, cz) - terrain.rawHeightAt(cx - 5, cz)) / 10, gz = (terrain.rawHeightAt(cx, cz + 5) - terrain.rawHeightAt(cx, cz - 5)) / 10, slope = jsHypot({gx, gz});
      if (slope < STEEP * 0.95 || (sea && g < *sea + 0.5) || wet(cx, cz)) continue; const double hx = 1.5 + hash(cx * 3, cz * 7) * 2.2, hz = 1.0 + hash(cx * 9, cz * 2) * 1.3; if (onWay(cx, cz, jsHypot({hx, hz}) + 0.8)) continue;
      const double t = 0.52 + 0.14 * patch(cx, cz, 14) + 0.06 * hash(cx, cz);
      rocks::rock(out, cx, cz, g - hz * slope - 0.4, g + 0.6 + std::min(LEDGE_MAX, slope * LEDGE) * 0.5 + hash(cx * 5, cz * 11) * (0.7 + slope), hx, hz, jsAtan2(-gx, -gz) + (hash(cx, cz * 5) - 0.5) * 0.8, {t, t * 0.985, t * 0.95}, ROCK_TAG, hash(cx, cz * 7) * 90, blockShare > 0.5 ? rocks::MIDDLE : rocks::LOW);  // (LOW places half the stones, and keeps 40 triangles each)
    }
    return out;
  }
  for (double x = rx0; x < rx1; x += STEP) {
    for (double z = rz0; z < rz1; z += STEP) {
      const double cx = x + STEP / 2, cz = z + STEP / 2;
      if (!inHere(cx, cz)) continue;
      const double h00 = terrain.rawHeightAt(x, z), h10 = terrain.rawHeightAt(x + STEP, z), h01 = terrain.rawHeightAt(x, z + STEP), h11 = terrain.rawHeightAt(x + STEP, z + STEP);
      const double gx = ((h10 - h00) + (h11 - h01)) / (2 * STEP), gz = ((h01 - h00) + (h11 - h10)) / (2 * STEP);
      const double slope = wideSlope(cx, cz);
      const double low = std::min(std::min(h00, h01), std::min(h10, h11));
      if ((sea && std::max(std::max(h00, h01), std::max(h10, h11)) < *sea + 0.3) || wet(cx, cz) || onWay(cx, cz, 1.5)) continue;
      const double ragged = 0.85 + 0.3 * hash(cx * 3, cz * 7);
      if (slope < STEEP * ragged) {
        if (water.empty()) continue;
        const double reach = SHORE * (0.6 + 0.8 * patch(cx + 900, cz, 25));
        bool near = false; for (const auto& d : AROUND) if (wet(cx + d[0] * reach, cz + d[1] * reach)) { near = true; break; }
        if (!near) continue;
      }
      const double n[3] = {-gx, 1, -gz}; const double L = jsHypot({n[0], n[1], n[2]});
      const double v = 0.8 + 0.3 * patch(cx, cz, 9) + 0.12 * patch(cx + 500, cz, 3);
      const Rgb3 c{ROCK[0] * v, ROCK[1] * v, ROCK[2] * v * 0.97};
      const double k = 1 - std::min(0.25, std::max(0.0, slope - STEEP) * 0.3);
      const double lift = 0.12 + std::min(0.4, slope * 0.1);
      out.quad({{{x, h00 + lift, z}, {x, h01 + lift, z + STEP}, {x + STEP, h11 + lift, z + STEP}, {x + STEP, h10 + lift, z}}}, {n[0] / L, n[1] / L, n[2] / L},
               {{{0, 0}, {0, 1}, {1, 1}, {1, 0}}}, {c[0] * k, c[1] * k, c[2] * k}, ROCK_TAG);
      if (hash(cx * 11, cz * 13) < 0.06 && !onWay(cx, cz, 2.2)) {  // a boulder now and then, on the ledges and at the feet
        const double r = 0.4 + hash(cx * 5, cz * 3) * 0.9, t = 0.5 + 0.2 * hash(cz * 2, cx);
        block(out, cx, cz, low - 0.3, low + r * (0.8 + hash(cz, cx) * 0.8), r, r * (0.6 + 0.5 * hash(cx, cz * 9)), hash(cx * 7, cz) * 3.141592653589793, {t, t * 0.98, t * 0.95}, ROCK_TAG);
      }
    }
  }
  // THE CRAGS: jointed blocks standing out of the steep ground, upright faces and level tops, stepping down the slope
  for (double x = rx0; x < rx1; x += BLOCK_STEP) {
    for (double z = rz0; z < rz1; z += BLOCK_STEP) {
      const double cx = x + BLOCK_STEP * (0.2 + 0.6 * hash(x * 3, z)), cz = z + BLOCK_STEP * (0.2 + 0.6 * hash(x, z * 3));
      if (hash(cx * 17, cz * 19) > blockShare || !inHere(cx, cz)) continue;
      const double g = terrain.rawHeightAt(cx, cz);
      const double gx = (terrain.rawHeightAt(cx + 5, cz) - terrain.rawHeightAt(cx - 5, cz)) / 10, gz = (terrain.rawHeightAt(cx, cz + 5) - terrain.rawHeightAt(cx, cz - 5)) / 10;
      const double slope = jsHypot({gx, gz});
      if (slope < STEEP * 0.95 || (sea && g < *sea + 0.5) || wet(cx, cz)) continue;
      const double yaw = jsAtan2(-gx, -gz) + (hash(cx, cz * 5) - 0.5) * 0.5;
      const double hx = 1.0 + hash(cx * 3, cz * 7) * 1.6, hz = 0.7 + hash(cx * 9, cz * 2) * 1.0;
      if (onWay(cx, cz, jsHypot({hx, hz}) + 0.8)) continue;
      const double y1 = g + 0.25 + hash(cx * 5, cz * 11) * (0.8 + slope * 1.2), y0 = g - hz * slope - 0.5;
      const double t = (0.5 + 0.18 * patch(cx, cz, 14) + 0.06 * hash(cx, cz)) * (1 - std::min(0.15, (slope - STEEP) * 0.12));
      block(out, cx, cz, y0, y1, hx, hz, yaw, {t, t * 0.985, t * 0.955}, ROCK_TAG);
      if (hash(cx * 23, cz * 29) < 0.3) {  // and now and then a smaller one stacked on it, set back into the slope
        const double bx = cx - jsSin(yaw) * hz * 0.5, bz = cz - jsCos(yaw) * hz * 0.5;
        block(out, bx, bz, y1 - 0.4, y1 + 0.5 + hash(cx, cz * 31) * 1.0, hx * 0.6, hz * 0.6, yaw + (hash(cz, cx) - 0.5) * 0.6, {t * 1.04, t * 1.02, t}, ROCK_TAG);
      }
    }
  }
  return out;
}
}  // namespace cliffs
}  // namespace geo
