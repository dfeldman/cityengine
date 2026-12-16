// paris/batch2/unesco-enclosure.ts — unescoEnclosure: the UNESCO rubble wall, white pickets, Fontenoy bars and gate piers.
// Line by line; `// unesco-enclosure.ts:N` tags on every block. The fit is not used (the TS says `void fit`), and the wall is
// draped: y = 0 is the ground under each vertex, as in the TS. File-local names live in geo::batch2_unesco_enclosure_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"

namespace geo {

namespace batch2_unesco_enclosure_ts {  // unesco-enclosure.ts's file-local names
// unesco-enclosure.ts:17 — a point on the ground: x east, z north
using Pt2 = std::array<double, 2>;

// unesco-enclosure.ts:19
inline const std::vector<std::vector<Pt2>> RUBBLE_RUNS = {
    {{-34.4, -158.7}, {-47.8, -145.6}, {-67.0, -126.8}, {-83.3, -110.9}, {-90.5, -103.9}, {-91.7, -102.7}, {-96.2, -98.3}, {-106.8, -88.0},
     {-120.3, -74.8}, {-131.8, -63.5}, {-142.7, -52.8}, {-154.8, -41.0}, {-162.8, -33.2}, {-151.6, -21.5}, {-122.5, 8.6}, {-92.3, 40.1},
     {-87.2, 45.4}, {-79.5, 53.3}},
    // the Avenue de Segur: way/105940418, then on in front of the hall's end to the Suffren corner (not in OSM)
    {{86.9, -9.9}, {74.3, -29.9}, {57.6, -55.0}, {27.2, -100.5}, {18.7, -113.3}, {-34.4, -158.7}},
};
// unesco-enclosure.ts:28 — tall bars: the Place de Fontenoy front, either side of the glass pavilion
inline const std::vector<std::vector<Pt2>> BAR_RUNS = {
    {{-79.0, 53.0}, {-91.7, 39.6}, {-86.9, 35.6}, {-73.7, 49.2}, {-70.2, 46.9}, {-60.6, 41.8}, {-52.0, 38.5}, {-46.2, 36.7}, {-43.3, 36.0},
     {-33.8, 33.7}},
    {{-15.7, 34.0}, {-9.1, 34.9}, {-6.2, 35.4}, {-0.4, 36.7}, {9.9, 40.1}, {18.6, 44.1}, {26.7, 48.8}, {30.7, 44.8}, {39.5, 36.2},
     {54.1, 22.0}, {66.7, 9.6}},
};
// unesco-enclosure.ts:38 — the gates: where the ride graph's drives, paths and the Garden of Peace's cycle exit cross the line (x, z, half-width)
inline const std::vector<std::array<double, 3>> GATES = {
    {-43.4, 36.0, 2.6}, {-6.3, 35.4, 2.6}, {39.5, 36.2, 2.6}, {54.1, 22.0, 1.6}, {-90.5, -103.9, 2.6}, {69.7, -36.8, 1.6}};
// unesco-enclosure.ts:41 — a gate pier's side and how far it stands above the fence's top
inline const double PIER = 0.55, PIER_UP = 0.15;
// unesco-enclosure.ts:43 — the rubble wall's height and thickness; the pickets' height above it, their spacing and width
inline const double RUBBLE_H = 1.15, RUBBLE_T = 0.5, PICKET_H = 1.6, PICKET_GAP = 0.2, PICKET_W = 0.045;
// unesco-enclosure.ts:45 — the Fontenoy curb, the bars' height above it, their spacing and width
inline const double CURB_H = 0.35, CURB_T = 0.45, BAR_H = 2.5, BAR_GAP = 0.15, BAR_W = 0.05;

// unesco-enclosure.ts:47
inline const Rgb RUBBLE = hex("#9a8f7a"), CAP = hex("#b3aa98"), PICKET = hex("#e6e6e2"), BAR = hex("#868a8e"), CURB = hex("#b8b4ab");
// unesco-enclosure.ts:48
inline const std::array<V2, 4> UVQ{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// unesco-enclosure.ts:49 — the surface tags the TS takes from surfaceTag()
inline const double ROCK_TAG = surfaceTag("rock"), METAL_TAG = surfaceTag("metal"), GRANITE_TAG = surfaceTag("granite");

// the TS `Math.hypot(dx, dz) || 1`: a zero (or NaN) length becomes 1
inline double lengthOrOne(double l) { return (l != 0 && !std::isnan(l)) ? l : 1; }

}  // namespace batch2_unesco_enclosure_ts

namespace batch2_unesco_enclosure {
using namespace batch2_unesco_enclosure_ts;
using batch2_unesco_enclosure_ts::UVQ;  // (tower.hpp has a geo::UVQ too)

// unesco-enclosure.ts:53 — wall(a, b, t, h0, h1, c, top, tag): a straight wall along a to b, t thick, from h0 to h1:
// both faces, the top and the two ends
inline void wall(MeshBuilder& out, Pt2 a, Pt2 b, double t, double h0, double h1, const Rgb& c, const Rgb& top, double tag) {
  const double dx = b[0] - a[0], dz = b[1] - a[1], l = lengthOrOne(jsHypot({dx, dz})), nx = dz / l, nz = -dx / l, o = t / 2;
  auto P = [&](Pt2 q, double s, double h) -> V3 { return {q[0] + nx * o * s, h, q[1] + nz * o * s}; };
  for (double s : {1.0, -1.0}) out.quad({P(a, s, h0), P(b, s, h0), P(b, s, h1), P(a, s, h1)}, {nx * s, 0, nz * s}, UVQ, c, tag);
  out.quad({P(a, 1, h1), P(b, 1, h1), P(b, -1, h1), P(a, -1, h1)}, {0, 1, 0}, UVQ, top, tag);
  for (const auto& qs : {std::pair<Pt2, double>{a, -1}, std::pair<Pt2, double>{b, 1}}) {
    const Pt2 q = qs.first;
    const double s = qs.second;
    out.quad({P(q, 1, h0), P(q, -1, h0), P(q, -1, h1), P(q, 1, h1)}, {(dx / l) * s, 0, (dz / l) * s}, UVQ, shade(c, 0.9), tag);
  }
}

// unesco-enclosure.ts:66 — bars(a, b, gap, w, h0, h1, c): upright flat bars along a to b, every gap, w wide, seen from both
// sides; and a rail along the top and the bottom
inline void bars(MeshBuilder& out, Pt2 a, Pt2 b, double gap, double w, double h0, double h1, const Rgb& c) {
  const double dx = b[0] - a[0], dz = b[1] - a[1], l = lengthOrOne(jsHypot({dx, dz})), tx = dx / l, tz = dz / l, nx = tz, nz = -tx;
  const double n = jsMax(1, jsRound(l / gap));
  for (int i = 0; i <= (int)n; i++) {
    const double cx = a[0] + (dx * i) / n, cz = a[1] + (dz * i) / n, hw = w / 2;
    const V3 A{cx - tx * hw, h0, cz - tz * hw}, B{cx + tx * hw, h0, cz + tz * hw};
    const V3 C{B[0], h1, B[2]}, D{A[0], h1, A[2]};
    out.quad({A, B, C, D}, {nx, 0, nz}, UVQ, c, METAL_TAG);
    out.quad({A, B, C, D}, {-nx, 0, -nz}, UVQ, shade(c, 0.9), METAL_TAG);
  }
  for (double h : {h1 - 0.12, h0 + 0.1}) {
    const V3 A{a[0], h, a[1]}, B{b[0], h, b[1]};
    const V3 C{b[0], h + 0.06, b[1]}, D{a[0], h + 0.06, a[1]};
    out.quad({A, B, C, D}, {nx, 0, nz}, UVQ, c, METAL_TAG);
    out.quad({A, B, C, D}, {-nx, 0, -nz}, UVQ, shade(c, 0.9), METAL_TAG);
  }
}

// unesco-enclosure.ts:83 — pierAt(x, z, top): a gate pier, a wall piece of the granite tag
inline void pierAt(MeshBuilder& out, double x, double z, double top) {
  wall(out, {x - PIER / 2, z}, {x + PIER / 2, z}, PIER, -0.3, top + PIER_UP, CURB, CAP, GRANITE_TAG);
}

// unesco-enclosure.ts:86 — pieces(a, b, top): the pieces of a to b left between the gates, a pier at each gate's side
inline std::vector<std::pair<Pt2, Pt2>> pieces(MeshBuilder& out, Pt2 a, Pt2 b, double top) {
  const double dx = b[0] - a[0], dz = b[1] - a[1], l = lengthOrOne(jsHypot({dx, dz}));
  std::vector<std::pair<double, double>> cut;
  for (const auto& g : GATES) {
    const double gx = g[0], gz = g[1], hw = g[2];
    const double t = ((gx - a[0]) * dx + (gz - a[1]) * dz) / (l * l), d = std::abs((gx - a[0]) * dz - (gz - a[1]) * dx) / l;
    if (d < 1.5 && t > -hw / l && t < 1 + hw / l) cut.push_back({t - hw / l, t + hw / l});
  }
  std::stable_sort(cut.begin(), cut.end(), [](const auto& p, const auto& q) { return p.first - q.first < 0; });
  std::vector<std::pair<Pt2, Pt2>> out_;
  double t0 = 0;
  auto P = [&](double t) -> Pt2 { return {a[0] + dx * t, a[1] + dz * t}; };
  for (const auto& c : cut) {
    const double c0 = c.first, c1 = c.second;
    if (c0 > t0) out_.push_back({P(t0), P(jsMin(1, c0))});
    for (double t : {c0, c1}) {
      if (t > 0 && t < 1) {
        const Pt2 pp = P(t);
        pierAt(out, pp[0], pp[1], top);
      }
    }
    t0 = jsMax(t0, c1);
  }
  if (t0 < 1) out_.push_back({P(t0), P(1)});
  return out_;
}

// unesco-enclosure.ts:99 — unescoEnclosure(out, fit): the rubble run with its pickets, then the Fontenoy curb with its bars
inline void unescoEnclosure(MeshBuilder& out, const Fit& fit) {
  (void)fit;  // TS: void fit
  for (const auto& run : RUBBLE_RUNS) {
    for (size_t i = 0; i + 1 < run.size(); i++) {
      for (const auto& ab : pieces(out, run[i], run[i + 1], RUBBLE_H + PICKET_H)) {
        wall(out, ab.first, ab.second, RUBBLE_T, -0.3, RUBBLE_H, RUBBLE, CAP, ROCK_TAG);
        bars(out, ab.first, ab.second, PICKET_GAP, PICKET_W, RUBBLE_H, RUBBLE_H + PICKET_H, PICKET);
      }
    }
  }
  for (const auto& run : BAR_RUNS) {
    for (size_t i = 0; i + 1 < run.size(); i++) {
      for (const auto& ab : pieces(out, run[i], run[i + 1], CURB_H + BAR_H)) {
        wall(out, ab.first, ab.second, CURB_T, -0.3, CURB_H, CURB, CURB, GRANITE_TAG);
        bars(out, ab.first, ab.second, BAR_GAP, BAR_W, CURB_H, CURB_H + BAR_H, BAR);
      }
    }
  }
}

}  // namespace batch2_unesco_enclosure

}  // namespace geo
