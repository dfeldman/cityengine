// shore.hpp — src/render/shore.ts (270 lines): a beach is a set of BANDS by distance from the coastline (rip-rap revetment, dry sand, wet sand, water).
// buildShore indexes the sea's rings (segments along the rideable box dropped), shoreDistance asks it, beachTint is the colour of a point of sand,
// riprapTint / revetmentBand lay the mapped seawall's rubble ribbon. Line by line, TS names kept; yields dropped. Golden: golden/shore.ts -> tests/shore_test.cpp.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <string>
#include <optional>
#include <vector>
#include "js_trig.hpp"
#include "jsnum.hpp"

namespace geo {
namespace shore {

struct ShorePoint { double x, z; };                                                  // shore.ts:38
using C3 = std::array<double, 3>;
struct ShoreBox { double x0, x1, z0, z1; };

// shore.ts:41 the coastline, bucketed into a grid of segments (per cell [ax, az, bx, bz, ...])
struct ShoreIndex {
  double cell = 0, x0 = 0, z0 = 0;
  int nx = 0, nz = 0;
  std::vector<std::vector<double>> cells;
  double cap = 0;
};

constexpr double SHORE_CAP = 140;                                                    // shore.ts:63
constexpr double SHORE_CELL = 72;                                                    // shore.ts:65

// shore.ts:72 buildShore (nullopt = TS null)
inline std::optional<ShoreIndex> buildShore(const std::vector<std::vector<ShorePoint>>& rings, const ShoreBox* box = nullptr) {
  const double EPS = 0.75;
  auto onBox = [&](const ShorePoint& a, const ShorePoint& b) -> bool {
    if (!box) return false;
    return (std::fabs(a.x - box->x0) < EPS && std::fabs(b.x - box->x0) < EPS)
      || (std::fabs(a.x - box->x1) < EPS && std::fabs(b.x - box->x1) < EPS)
      || (std::fabs(a.z - box->z0) < EPS && std::fabs(b.z - box->z0) < EPS)
      || (std::fabs(a.z - box->z1) < EPS && std::fabs(b.z - box->z1) < EPS);
  };
  std::vector<double> segs;
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const auto& ring : rings) {
    if (ring.size() < 2) continue;
    for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
      const ShorePoint& a = ring[j]; const ShorePoint& b = ring[i];
      if (a.x == b.x && a.z == b.z) continue;
      if (onBox(a, b)) continue;
      segs.push_back(a.x); segs.push_back(a.z); segs.push_back(b.x); segs.push_back(b.z);
      x0 = jsMin(jsMin(x0, a.x), b.x); x1 = jsMax(jsMax(x1, a.x), b.x); z0 = jsMin(jsMin(z0, a.z), b.z); z1 = jsMax(jsMax(z1, a.z), b.z);
    }
  }
  if (segs.empty()) return std::nullopt;
  const double cell = SHORE_CELL;
  const int nx = (int)jsMax(1, std::ceil((x1 - x0) / cell) + 1);
  const int nz = (int)jsMax(1, std::ceil((z1 - z0) / cell) + 1);
  std::vector<std::vector<double>> lists((size_t)nx * nz);
  auto col = [&](double x) -> int { return (int)jsMin(nx - 1, jsMax(0, std::floor((x - x0) / cell))); };
  auto row = [&](double z) -> int { return (int)jsMin(nz - 1, jsMax(0, std::floor((z - z0) / cell))); };
  for (size_t s = 0; s < segs.size(); s += 4) {
    const int cx0 = col(jsMin(segs[s], segs[s + 2])), cx1 = col(jsMax(segs[s], segs[s + 2]));
    const int cz0 = row(jsMin(segs[s + 1], segs[s + 3])), cz1 = row(jsMax(segs[s + 1], segs[s + 3]));
    for (int cz = cz0; cz <= cz1; cz++)
      for (int cx = cx0; cx <= cx1; cx++) {
        auto& l = lists[(size_t)cz * nx + cx];
        l.push_back(segs[s]); l.push_back(segs[s + 1]); l.push_back(segs[s + 2]); l.push_back(segs[s + 3]);
      }
  }
  ShoreIndex ix; ix.cell = cell; ix.x0 = x0; ix.z0 = z0; ix.nx = nx; ix.nz = nz; ix.cells = std::move(lists); ix.cap = SHORE_CAP;
  return ix;
}

// shore.ts:116
inline double segDist2(double px, double pz, double ax, double az, double bx, double bz) {
  const double dx = bx - ax, dz = bz - az;
  const double len2 = dx * dx + dz * dz;
  double t = len2 > 0 ? ((px - ax) * dx + (pz - az) * dz) / len2 : 0;
  if (t < 0) t = 0; else if (t > 1) t = 1;
  const double qx = ax + dx * t, qz = az + dz * t;
  return (px - qx) * (px - qx) + (pz - qz) * (pz - qz);
}

// shore.ts:126 distance from (x, z) to the nearest coastline segment, clamped at the index's cap
inline double shoreDistance(const ShoreIndex& ix, double x, double z) {
  const int cx = (int)std::floor((x - ix.x0) / ix.cell);
  const int cz = (int)std::floor((z - ix.z0) / ix.cell);
  double best = ix.cap * ix.cap;
  const int r = (int)jsMax(1, std::ceil(ix.cap / ix.cell));
  for (int j = cz - r; j <= cz + r; j++) {
    if (j < 0 || j >= ix.nz) continue;
    for (int i = cx - r; i <= cx + r; i++) {
      if (i < 0 || i >= ix.nx) continue;
      const auto& seg = ix.cells[(size_t)j * ix.nx + i];
      for (size_t s = 0; s < seg.size(); s += 4) {
        const double d2 = segDist2(x, z, seg[s], seg[s + 1], seg[s + 2], seg[s + 3]);
        if (d2 < best) best = d2;
      }
    }
  }
  return std::sqrt(best);
}

// ---- the bands, as colours (shore.ts:152) ----
inline constexpr C3 WET{0.50, 0.455, 0.385};                                         // :158
constexpr double WET_BAND = 9;                                                       // :164
constexpr double WET_EDGE = 2.5;                                                     // :166
inline constexpr C3 DUNE{0.47, 0.51, 0.33};                                          // :168
constexpr double DUNE_START = 100;                                                   // :177
constexpr double DUNE_FULL = 138;                                                    // :178

// shore.ts:181 a cheap hash in [0,1)
inline double mottle(double x, double z, double scale) {
  const double s = jsSin(x * scale) * 43758.5453 + jsCos(z * scale * 1.31) * 27183.1234;
  return s - std::floor(s);
}
inline double mix(double a, double b, double t) { return a + (b - a) * t; }          // :186
inline double clamp01(double v) { return jsMin(1, jsMax(0, v)); }

// shore.ts:193 the tint of a point of sand, given its distance from the water
inline C3 beachTint(const C3& dry, double d, double x, double z) {
  double r = dry[0], g = dry[1], b = dry[2];
  const double ripple = (mottle(x, z, 3.1) - 0.5) * 0.030 + (mottle(x, z, 0.37) - 0.5) * 0.045;
  r += ripple; g += ripple; b += ripple;
  if (d < WET_BAND + WET_EDGE) {
    const double w = 1 - jsMin(1, jsMax(0, (d - WET_BAND) / WET_EDGE));
    const double surf = 1 - jsMin(1, d / 2.5);
    r = mix(r, WET[0] * (1 - surf * 0.10), w);
    g = mix(g, WET[1] * (1 - surf * 0.10), w);
    b = mix(b, WET[2] * (1 - surf * 0.10), w);
  }
  if (d > DUNE_START && d < SHORE_CAP) {
    const double patch = mottle(x, z, 0.21) * 0.6 + mottle(x, z, 0.73) * 0.4;
    const double t = jsMin(1, (d - DUNE_START) / (DUNE_FULL - DUNE_START)) * (0.15 + 0.60 * patch);
    r = mix(r, DUNE[0], t); g = mix(g, DUNE[1], t); b = mix(b, DUNE[2], t);
  }
  return {clamp01(r), clamp01(g), clamp01(b)};
}

// ---- band 1: the revetment (shore.ts:233) ----
inline constexpr C3 RIPRAP{0.42, 0.405, 0.385};                                      // :246
constexpr double RIPRAP_HALF = 4.5;                                                  // :248

// shore.ts:252
inline C3 riprapTint(double x, double z, double t) {
  const double m = mottle(x, z, 1.7) * 0.5 + mottle(x, z, 0.6) * 0.5;
  const double v = (m - 0.5) * 0.16;
  double r = RIPRAP[0] + v, g = RIPRAP[1] + v, b = RIPRAP[2] + v;
  if (m < 0.34 && t < 0.6) {
    const double w = (0.34 - m) * 1.6;
    r = mix(r, 0.34, w); g = mix(g, 0.40, w); b = mix(b, 0.24, w);
  }
  return {clamp01(r), clamp01(g), clamp01(b)};
}

// shore.ts:277 the revetment band along a mapped wall, as a flat ribbon of triangles; `push` is the caller's vertex sink, `tri` its index sink
inline void revetmentBand(const std::vector<ShorePoint>& points, double y,
                          const std::function<int(double, double, double, const C3&)>& push,
                          const std::function<void(int, int, int)>& tri,
                          double half = RIPRAP_HALF, double step = 3) {
  if (points.size() < 2) return;
  const int ACROSS = 3;
  std::vector<int> prev; bool hasPrev = false;
  for (size_t i = 0; i + 1 < points.size(); i++) {
    const ShorePoint& a = points[i]; const ShorePoint& b = points[i + 1];
    const double len = std::hypot(b.x - a.x, b.z - a.z);
    if (len < 0.01) continue;
    const double nx = -(b.z - a.z) / len, nz = (b.x - a.x) / len;
    const double n = jsMax(1, std::round(len / step));  // (JS Math.round: halves go up; len/step is never a negative half)
    for (double s = i == 0 ? 0 : 1; s <= n; s++) {
      const double t = s / n;
      const double px = a.x + (b.x - a.x) * t, pz = a.z + (b.z - a.z) * t;
      std::vector<int> row;
      for (int k = 0; k <= ACROSS; k++) {
        const double u = ((double)k / ACROSS) * 2 - 1;
        const double ragged = 1 - std::fabs(u) < 0.001 ? 0.72 + 0.28 * mottle(px + k, pz - k, 2.3) : 1;
        const double off = u * half * ragged;
        row.push_back(push(px + nx * off, y, pz + nz * off, riprapTint(px + nx * off, pz + nz * off, std::fabs(u))));
      }
      if (hasPrev) for (int k = 0; k < ACROSS; k++) {
        tri(prev[k], prev[k + 1], row[k]);
        tri(row[k], prev[k + 1], row[k + 1]);
      }
      prev = row; hasPrev = true;
    }
  }
}

// ---- city.ts:3354 `revetments`: the mapped walls that are sea defences, cut by the tile each piece falls in (a long wall is drawn in all of them, once each) ----
constexpr double REVETMENT_OF_SHORE = 250;                                           // city.ts:3358
struct ShoreWall { std::vector<double> points; bool sea = false, railing = false; };  // PackedWall: points flat x,z; `sea`; `railing`
using RevetmentMap = std::map<std::string, std::vector<std::vector<ShorePoint>>>;
inline RevetmentMap revetmentFiling(const std::optional<ShoreIndex>& shore, const std::vector<ShoreWall>& walls,
                                    const std::function<std::string(double, double)>& keyAt) {
  RevetmentMap out;
  for (const ShoreWall& w : walls) {
    if (w.railing) continue;          // (a park's enclosure, not a revetment: `railingsOf`)
    std::vector<ShorePoint> pts;
    for (size_t i = 0; i + 1 < w.points.size(); i += 2) pts.push_back({w.points[i], w.points[i + 1]});
    if (pts.size() < 2) continue;
    if (!w.sea) {
      if (!shore) continue;
      const ShorePoint& m = pts[pts.size() / 2];  // the wall's own midpoint answers for it
      if (shoreDistance(*shore, m.x, m.z) >= REVETMENT_OF_SHORE) continue;
    }
    std::vector<ShorePoint> run{pts[0]};
    std::string at = keyAt(pts[0].x, pts[0].z);
    auto flush = [&]() { if (run.size() > 1) out[at].push_back(run); };
    for (size_t i = 1; i < pts.size(); i++) {
      const std::string t = keyAt(pts[i].x, pts[i].z);
      run.push_back(pts[i]);
      if (t != at) { flush(); at = t; run = {pts[i]}; }
    }
    flush();
  }
  return out;
}

}  // namespace shore
}  // namespace geo
