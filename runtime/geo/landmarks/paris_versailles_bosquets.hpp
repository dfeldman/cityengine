// landmarks/paris/versailles/minor/bosquets.ts — the bosquets' minor architecture: stone curbs round OSM's water, the Dômes' balustrade, the
// Obélisque's stepped curb, Othoniel's three Belles Danses. Complete line-by-line port (7 builders); `// bosquets.ts:N` tags.
// File-local names live in geo::bosquets_ts. The Modly statues are not geometry code; ENFANTS_STANDIN stays false as in the TS.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_monuments_common.hpp"
#include "paris_versailles_gilt_kit.hpp"

namespace geo {
namespace bosquets_ts {

using R2 = std::vector<std::array<double, 2>>;

// bosquets.ts:17-21 tunables
struct CurbT { double out, h, depth, cope, copeH; };
constexpr CurbT CURB{0.5, 0.3, 0.3, 0.05, 0.07};
struct StepT { double w, h; };
constexpr StepT STEP{0.55, 0.14};
struct BalT { double h, base, w, post, pitch, pier, pierH, out; };
constexpr BalT BAL{1.0, 0.3, 0.32, 0.07, 0.34, 0.5, 1.45, 0.4};
constexpr double BEAD_R = 0.09, BEAD_STEP = 0.19;
constexpr int BEAD_SIDES = 6;
struct BelleT { double h, r0, r1; int strands; double turns, sway; };
constexpr BelleT BELLE{4.2, 0.5, 1.7, 7, 1.4, 0.3};
// bosquets.ts:22
inline const Rgb STONE = hex("#c9c3b2"), MARBLE = hex("#e6e2d6"), GOLD = hex("#d9a82e"), LEAD = hex("#7d6a36"), BRONZE = hex("#3b3a2c");

// bosquets.ts:24
inline double groundAt0(const Fit& fit, double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); }
// bosquets.ts:25
inline Ring toP(const R2& r) { Ring o; for (const auto& p : r) o.push_back({p[0], p[1]}); return o; }

// bosquets.ts:51
inline std::array<double, 2> unit(double x, double z) { const double l = jsOr1(jsHypot({x, z})); return {x / l, z / l}; }

// bosquets.ts:28 a counter-clockwise ring moved outward by d (mitred corners, clamped)
inline Ring offset(const Ring& ring, double d) {
  const int n = ring.size();
  Ring res;
  for (int i = 0; i < n; i++) {
    const P2 p = ring[i], a = ring[(i + n - 1) % n], b = ring[(i + 1) % n];
    const auto n1 = unit(p.z - a.z, a.x - p.x), n2 = unit(b.z - p.z, p.x - b.x);
    double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
    const double l = jsHypot({mx, mz});
    if (l < 1e-6) { res.push_back({p.x + n1[0] * d, p.z + n1[1] * d}); continue; }
    mx /= l; mz /= l;
    const double k = jsMin(2.5, 1 / jsMax(0.4, mx * n1[0] + mz * n1[1]));
    res.push_back({p.x + mx * d * k, p.z + mz * d * k});
  }
  return res;
}

// bosquets.ts:54 vertical wall along a ccw ring, facing outward (or inward)
inline void wall(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, bool inward) {
  const int n = ring.size();
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const auto u = unit(b.x - a.x, b.z - a.z);
    const double s = inward ? -1 : 1;
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, {u[1] * s, 0, -u[0] * s}, UVQ, c, FIXED);
  }
}

struct CurbOpts { std::optional<double> h, out; std::optional<int> steps; std::optional<Rgb> c; };

// bosquets.ts:63 a stone kerb round a water ring: outer face, coping, flat top with the water as its hole, inner face down below the water
inline void curb(MeshBuilder& out, double g, const R2& water0, const CurbOpts& o = {}) {
  const double h = o.h.value_or(CURB.h), w = o.out.value_or(CURB.out);
  const Rgb c = o.c.value_or(STONE);
  const Ring water = monuments::ccw(toP(water0));
  const int nst = o.steps.value_or(0);
  for (int k = nst; k >= 1; k--) {
    const double d = w + k * STEP.w, top = g + STEP.h * (nst - k + 1) * 0.8;
    wall(out, monuments::ccw(offset(water, d)), g - 0.05, top, shade(c, 0.95), false);
    Ring inner = monuments::ccw(offset(water, d - STEP.w));
    std::reverse(inner.begin(), inner.end());
    capPolygonWithHoles(out, {monuments::ccw(offset(water, d)), inner}, top, shade(c, 1.04 - k * 0.02), FIXED);
  }
  const Ring outer = monuments::ccw(offset(water, w)), cope = monuments::ccw(offset(water, w + CURB.cope));
  wall(out, outer, g - 0.05, g + h, c, false);
  wall(out, cope, g + h - CURB.copeH, g + h, shade(c, 1.05), false);
  Ring wr = water;
  std::reverse(wr.begin(), wr.end());
  capPolygonWithHoles(out, {cope, wr}, g + h, shade(c, 1.08), FIXED);
  wall(out, water, g - CURB.depth, g + h, shade(c, 0.82), true);
}

// bosquets.ts:77 the kerb as separate slabs along the edges `keep` accepts
template <class Keep>
inline void rim(MeshBuilder& out, double g, const R2& water0, Keep keep, const Rgb& c = STONE) {
  const Ring water = monuments::ccw(toP(water0)), outer = monuments::ccw(offset(water, CURB.out));
  const int n = water.size();
  const double h = CURB.h;
  for (int i = 0; i < n; i++) {
    const P2 a = water[i], b = water[(i + 1) % n], A = outer[i], B = outer[(i + 1) % n];
    if (!keep((a.x + b.x) / 2, (a.z + b.z) / 2)) continue;
    const auto u = unit(b.x - a.x, b.z - a.z);
    out.quad({{{a.x, g + h, a.z}, {b.x, g + h, b.z}, {B.x, g + h, B.z}, {A.x, g + h, A.z}}}, {0, 1, 0}, UVQ, shade(c, 1.08), FIXED);
    out.quad({{{A.x, g - 0.05, A.z}, {B.x, g - 0.05, B.z}, {B.x, g + h, B.z}, {A.x, g + h, A.z}}}, {u[1], 0, -u[0]}, UVQ, c, FIXED);
    out.quad({{{b.x, g - CURB.depth, b.z}, {a.x, g - CURB.depth, a.z}, {a.x, g + h, a.z}, {b.x, g + h, b.z}}}, {-u[1], 0, u[0]}, UVQ, shade(c, 0.82), FIXED);
  }
}

// bosquets.ts:92 a gilded bead: a six-sided sphere (lathe)
inline void bead(MeshBuilder& out, double x, double y, double z, double r) {
  column_ts::lathe(out, x, z, {{0.01, y - r}, {r * 0.87, y - r * 0.5}, {r, y}, {r * 0.87, y + r * 0.5}, {0.01, y + r}}, BEAD_SIDES, GOLD);
}

// bosquets.ts:97 a strand of beads along a polyline (spacing BEAD.step)
inline void strand(MeshBuilder& out, const std::vector<V3>& pts) {
  double carry = 0;
  for (size_t i = 0; i + 1 < pts.size(); i++) {
    const V3 a = pts[i], b = pts[i + 1];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1], b[2] - a[2]});
    for (double t = carry; t < l; t += BEAD_STEP) bead(out, a[0] + ((b[0] - a[0]) * t) / l, a[1] + ((b[1] - a[1]) * t) / l, a[2] + ((b[2] - a[2]) * t) / l, BEAD_R);
    carry = std::fmod(std::fmod(carry - l, BEAD_STEP) + BEAD_STEP, BEAD_STEP);
  }
}

// bosquets.ts:107 one of Othoniel's Belles Danses
inline void belleDanse(MeshBuilder& out, double cx, double cz, double y0, double phase) {
  const BelleT& B = BELLE;
  prism(out, cx, cz, y0, y0 + 0.25, 0.8, 12, BRONZE, FIXED, 0.8);
  for (int s = 0; s < B.strands; s++) {
    std::vector<V3> pts;
    const int N = 36;
    for (int i = 0; i <= N; i++) {
      const double t = (double)i / N;
      const double prof = B.r0 + (B.r1 - B.r0) * t * t * (1.2 - 0.2 * t);
      const double a = phase + ((double)s / B.strands) * M_PI * 2 + t * B.turns * M_PI * 2 + jsSin(t * 9 + s) * B.sway * 0.3;
      pts.push_back({cx + jsCos(a) * prof, y0 + 0.25 + t * (B.h - 0.25), cz + jsSin(a) * prof});
    }
    strand(out, pts);
  }
}

// bosquets.ts:128-170 the works: OSM's rings, metres about each entry's lat/lon
inline const R2 THEATRE = {{-8.08, 14.16}, {-12.8, 12.41}, {-13.31, 7.7}, {-13.23, 3.42}, {-11.68, -0.59}, {-10.36, -2.52}, {-8.52, -4.27}, {-5.18, -6.66}, {-1.33, -8.2}, {3.12, -8.8}, {6.8, -8.29}, {10.32, -6.75}, {12.55, -4.87}, {15.46, -2.05}, {16.57, 0.43}, {14.8, 4.87}, {4.86, 10.03}};
inline const R2 THEATRE_MOAT = {{-41.48, 27.82}, {-41.13, 25.32}, {-39.47, 24.14}, {-39.19, 23.17}, {-38.15, 18.17}, {-36.55, 13.87}, {-34.95, 12.55}, {-29.39, 10.12}, {-27.93, 10.61}, {-25.57, 11.72}, {-22.23, 14.36}, {-19.73, 16.09}, {-16.11, 16.92}, {-14.17, 16.71}, {-2.77, 12.89}, {4.91, 10.29}, {16.2, 4.36}, {19.26, 2.15}, {25.86, -8.9}, {33.16, -11.32}, {58.11, -12.37}, {61.86, -2.92}, {43.17, 14.14}, {36.63, 16.99}, {22.88, 12.69}, {20.51, 13.74}, {-6.68, 25.91}, {-11.73, 28.17}, {-13.79, 33.27}, {-15.45, 38.12}, {-17.05, 41.18}, {-20.73, 42.42}, {-24.14, 42.29}, {-27.69, 40.83}, {-30.75, 39.65}, {-33.77, 38.02}, {-34.67, 38.71}, {-35.37, 38.23}, {-37.38, 36.84}, {-39.95, 34.96}, {-41.34, 31.77}};
inline const R2 ENFANTS = {{-3.89, 4.44}, {-2.77, 5.34}, {-1.69, 5.96}, {-0.34, 6.47}, {0.95, 6.52}, {2.08, 6.21}, {3.48, 5.62}, {4.93, 4.44}, {5.9, 2.83}, {6.32, 1.0}, {6.39, -0.77}, {5.98, -2.72}, {5.13, -4.42}, {4.28, -5.39}, {2.88, -6.42}, {0.93, -7.03}, {-0.98, -7.19}, {-2.5, -6.81}, {-4.1, -5.63}, {-5.04, -4.27}, {-5.62, -2.82}, {-5.95, -1.18}, {-6.02, 0.53}, {-5.6, 1.99}, {-4.76, 3.29}};
inline const R2 DOMES = {{2.43, 7.94}, {7.62, 3.28}, {7.52, 2.57}, {8.04, 1.99}, {6.71, -5.0}, {6.04, -5.28}, {5.85, -5.95}, {-0.91, -8.28}, {-1.58, -7.99}, {-2.19, -7.99}, {-7.63, -3.1}, {-7.58, -2.33}, {-8.15, -1.77}, {-6.73, 4.75}, {-6.06, 5.18}, {-5.77, 6.0}, {0.81, 8.18}, {1.57, 7.8}};
inline const R2 OBELISQUE = {{-15.58, 9.55}, {1.21, 18.26}, {4.59, 16.57}, {16.29, -5.73}, {15.61, -9.44}, {-1.18, -18.15}, {-4.62, -16.67}, {-16.32, 5.61}};
inline const R2 DAUPHIN = {{0.42, 4.57}, {2.31, 3.89}, {3.73, 2.52}, {4.36, 1.19}, {4.53, -0.57}, {4.19, -1.96}, {3.37, -3.27}, {2.04, -4.33}, {0.34, -4.86}, {-1.54, -4.69}, {-3.27, -3.77}, {-4.51, -2.16}, {-4.97, -0.28}, {-4.62, 1.65}, {-3.57, 3.24}, {-2.11, 4.22}, {-0.69, 4.59}};
inline const R2 FRANCE = {{-2.4, 3.1}, {-3.3, 2.25}, {-3.61, 1.49}, {-2.61, -0.89}, {-1.86, -1.65}, {-0.83, -2.21}, {0.44, -2.0}, {1.97, -1.51}, {2.02, -1.14}, {2.53, -0.97}, {3.0, -0.82}, {3.19, -0.1}, {1.46, 4.44}};
inline const std::vector<R2> TROIS = {
  {{-7.03, -17.75}, {-5.25, -18.76}, {-4.3, -20.32}, {-4.14, -21.75}, {-4.64, -23.41}, {-5.72, -24.6}, {-7.08, -25.22}, {-8.43, -25.3}, {-9.64, -24.95}, {-10.88, -24.0}, {-11.7, -22.47}, {-11.77, -20.81}, {-11.1, -19.23}, {-9.97, -18.2}, {-8.51, -17.67}},
  {{-3.32, 2.29}, {-8.15, -10.6}, {-0.62, -13.41}, {4.21, -0.52}, {2.84, -0.06}, {2.74, 0.97}, {2.45, 1.54}, {2.07, 2.01}, {1.46, 2.48}, {0.89, 2.72}, {0.19, 2.85}, {-0.32, 2.81}, {-0.85, 2.69}, {-1.45, 2.4}, {-2.15, 1.82}},
  {{5.36, 28.9}, {15.93, 24.99}, {12.02, 14.49}, {1.45, 18.42}},
};
struct Isle { double x, z, r; };
constexpr Isle THEATRE_ISLE{44.7, -0.9, 6.4};   // bosquets.ts:131
constexpr double BELLES[3][3] = {{-5.5, 1.5, 0.0}, {5.0, -2.5, 2.1}, {4.5, 5.5, 4.2}};   // bosquets.ts:132

// bosquets.ts:145
inline std::array<double, 2> mean(const R2& r) {
  double sx = 0, sz = 0;
  for (const auto& p : r) sx += p[0];
  for (const auto& p : r) sz += p[1];
  return {sx / r.size(), sz / r.size()};
}

constexpr bool FRANCE_STANDIN = false;   // bosquets.ts:147
struct IsleT { double x, z, len, w, h, axis, swim; };
constexpr IsleT ENFANTS_ISLE{0.2, -0.3, 3.2, 1.5, 0.35, 0, 4.4};   // bosquets.ts:152
constexpr bool ENFANTS_STANDIN_ISLAND = false, ENFANTS_STANDIN_WATER = false;   // bosquets.ts:153
inline const Rgb ROCK = hex("#4a4038");   // bosquets.ts:154
struct SkirtT { int n; double r, h; };
constexpr SkirtT ISLE_SKIRT{10, 0.32, 0.55};   // bosquets.ts:156
struct PuttiT { int n; double h; };
constexpr PuttiT ENFANTS_PUTTI{6, 0.9};   // bosquets.ts:158

}  // namespace bosquets_ts

// bosquets.ts:161 the Théâtre d'Eau: the pool's kerb and Othoniel's three Belles Danses, on the pool's floor
inline void versaillesTheatreEau(MeshBuilder& out, const Fit& fit) {
  using namespace bosquets_ts;
  const double g = groundAt0(fit, 0, 0);
  curb(out, g, THEATRE_MOAT, {0.25});
  rim(out, g, THEATRE, [](double x, double z) { return !(z > 3 && x > -10 && x < 17) && z > -9.5; });
  const Isle I = THEATRE_ISLE;
  prism(out, I.x, I.z, g - 0.2, g + 0.3, I.r, 16, shade(STONE, 0.9), FIXED, I.r);
  for (const auto& b : BELLES) belleDanse(out, b[0], b[1], g - 0.15, b[2]);
}

// bosquets.ts:172 the Bassin des Enfants dorés
inline void versaillesEnfantsDores(MeshBuilder& out, const Fit& fit) {
  using namespace bosquets_ts;
  using gilt_kit_ts::rockPile;
  const double g = groundAt0(fit, 0, 0);
  const PuttiT P = ENFANTS_PUTTI;
  const IsleT I = ENFANTS_ISLE;
  curb(out, g, ENFANTS, {0.34});
  const double a = (I.axis * M_PI) / 180, ux = jsSin(a), uz = jsCos(a);
  auto at = [&](double t, double s = 0) -> std::array<double, 2> { return {I.x + ux * t - uz * s, I.z + uz * t + ux * s}; };
  for (const double t : {-0.36, -0.18, 0.0, 0.18, 0.36}) {
    const auto xz = at(t * I.len, (std::fmod(std::fabs(t), 0.36) != 0 ? 0.12 : -0.08) * I.w);
    const double k = 1 - std::fabs(t);
    prism(out, xz[0], xz[1], g - 0.6, g + I.h * k, (I.w / 2) * (0.75 + 0.25 * k), 9, shade(ROCK, 0.85 + 0.15 * k), FIXED, I.w * 0.38);
  }
  for (int i = 0; i < ISLE_SKIRT.n; i++) {
    const double t = (((double)i + 0.5) / ISLE_SKIRT.n - 0.5) * 2, side = i % 2 ? 1 : -1;
    const auto xz = at(t * I.len * 0.5, side * I.w * 0.5 * (1 - 0.5 * t * t));
    rockPile(out, xz[0], g - 0.05, xz[1], I.w * ISLE_SKIRT.r, I.h * ISLE_SKIRT.h, ROCK, i * 7.1, 4);
  }
  if (ENFANTS_STANDIN_ISLAND) for (int i = 0; i < P.n; i++) {
    const auto xz = at((((double)i + 0.5) / P.n - 0.5) * I.len * 0.9, (i % 2 ? 0.3 : -0.3) * I.w * 0.5);
    const double y = g + I.h * 0.8;
    beam(out, {xz[0], y, xz[1]}, {xz[0], y + P.h * 0.6, xz[1]}, 0.11, GOLD);
    prism(out, xz[0], xz[1], y + P.h * 0.6, y + P.h * 0.85, 0.09, 7, GOLD, FIXED, 0.08);
  }
  if (ENFANTS_STANDIN_WATER) for (const double s : {-1.0, 1.0}) {
    const auto p0 = at(s * I.swim), p1 = at(s * (I.swim - 0.8));
    beam(out, {p0[0], g - 0.05, p0[1]}, {p1[0], g + 0.1, p1[1]}, 0.13, GOLD);
  }
}

// bosquets.ts:201 the Bosquet des Trois Fontaines: three kerbed basins stepping up a slope, each at its own ground height
inline void versaillesTroisFontaines(MeshBuilder& out, const Fit& fit) {
  using namespace bosquets_ts;
  for (const R2& r : TROIS) { const auto c = mean(r); curb(out, groundAt0(fit, c[0], c[1]), r, {0.35}); }
}

// bosquets.ts:207 the Bassin des Dômes: its marble balustrade round the water
inline void versaillesBassinDomes(MeshBuilder& out, const Fit& fit) {
  using namespace bosquets_ts;
  const double g = groundAt0(fit, 0, 0);
  const BalT B = BAL;
  const Ring water = monuments::ccw(toP(DOMES)), ring = monuments::ccw(offset(water, B.out));
  wall(out, water, g - 0.3, g + 0.1, shade(MARBLE, 0.85), true);
  const int n = ring.size();
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot({b.x - a.x, b.z - a.z});
    if (l < 1) continue;
    const auto u = unit(b.x - a.x, b.z - a.z);
    const double ux = u[0], uz = u[1], nx = uz, nz = -ux;
    auto quad = [&](double y0, double y1, double d, const Rgb& c) {
      auto q = [&](double t, double s, double y) -> V3 { return {a.x + ux * t + nx * s, y, a.z + uz * t + nz * s}; };
      out.quad({{q(0, d, y1), q(l, d, y1), q(l, -d, y1), q(0, -d, y1)}}, {0, 1, 0}, UVQ, shade(c, 1.06), FIXED);
      out.quad({{q(0, d, y0), q(l, d, y0), q(l, d, y1), q(0, d, y1)}}, {nx, 0, nz}, UVQ, c, FIXED);
      out.quad({{q(l, -d, y0), q(0, -d, y0), q(0, -d, y1), q(l, -d, y1)}}, {-nx, 0, -nz}, UVQ, shade(c, 0.9), FIXED);
    };
    quad(g, g + B.base, B.w / 2, MARBLE);
    quad(g + B.h - 0.12, g + B.h, B.w / 2 + 0.03, MARBLE);
    const int m = (int)jsMax(1, jsRound(l / B.pitch));
    for (int k = 0; k < m; k++) {
      const double t = (((double)k + 0.5) / m) * l;
      column_ts::lathe(out, a.x + ux * t, a.z + uz * t, {{B.post * 0.8, g + B.base}, {B.post * 0.55, g + B.base + 0.1}, {B.post, g + B.base + 0.3}, {B.post * 0.55, g + B.h - 0.3}, {B.post * 0.8, g + B.h - 0.12}}, 6, MARBLE);
    }
  }
  for (int i = 0; i < n; i++) {
    const P2 p = ring[i], a = ring[(i + n - 1) % n], b = ring[(i + 1) % n];
    if (jsHypot({p.x - a.x, p.z - a.z}) < 1.5 && jsHypot({b.x - p.x, b.z - p.z}) < 1.5) continue;
    prism(out, p.x, p.z, g, g + B.pierH, B.pier / 2, 4, MARBLE, FIXED, B.pier * 0.4);
    column_ts::lathe(out, p.x, p.z, {{0.02, g + B.pierH}, {0.17, g + B.pierH + 0.1}, {0.2, g + B.pierH + 0.3}, {0.1, g + B.pierH + 0.5}, {0.13, g + B.pierH + 0.6}}, 8, MARBLE);
  }
}

// bosquets.ts:232 the Obélisque's basin: a kerb of two steps all round OSM's long octagon
inline void versaillesObeliscBasin(MeshBuilder& out, const Fit& fit) {
  using namespace bosquets_ts;
  curb(out, groundAt0(fit, 0, 0), OBELISQUE, {0.3, std::nullopt, 2});
}

// bosquets.ts:237 the Dauphin's basin and La France triomphante's
inline void versaillesBassinDauphin(MeshBuilder& out, const Fit& fit) {
  using namespace bosquets_ts;
  curb(out, groundAt0(fit, 0, 0), DAUPHIN);
}
inline void versaillesBassinFranceTriomphante(MeshBuilder& out, const Fit& fit) {
  using namespace bosquets_ts;
  const double g = groundAt0(fit, 0, 0);
  curb(out, g, FRANCE, {std::nullopt, std::nullopt, std::nullopt, shade(STONE, 0.95)});
  const auto c = mean(FRANCE);
  prism(out, c[0], c[1], g, g + 0.5, 0.9, 8, shade(STONE, 0.8), FIXED, 0.8);
  if (FRANCE_STANDIN) beam(out, {c[0], g + 0.5, c[1]}, {c[0], g + 1.9, c[1]}, 0.2, LEAD);
}

}  // namespace geo
