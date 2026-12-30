// lmT16: sf/dahlia-dell.ts (dahliaDell), sf/civic-plaza.ts (civicCenterPlaza). Line-by-line; `// file.ts:N` tags.
// out.plants (dahlia plant requests) fills MeshBuilder.plants; out.grounds / out.decks go to MeshBuilder.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../sports.hpp"
#include "../tile.hpp"

namespace geo {
namespace lmt16 {
namespace gardens_ts {

// dahlia-dell.ts:18
inline const Rgb SOIL{0.29, 0.21, 0.15};
inline const double AT[2] = {-4035.6, -2266.2};
inline const std::vector<std::vector<std::array<double, 2>>> PATHS = {  // dahlia-dell.ts:22
  {{-4051.4, -2241.3}, {-4059.5, -2262.2}, {-4071.3, -2275.2}, {-4074.7, -2277.3}},
  {{-4074.7, -2277.3}, {-4065.2, -2285.7}, {-4053.6, -2296.4}, {-4038.8, -2305.1}, {-4026.3, -2317.3}},
  {{-4026.3, -2317.3}, {-4017.0, -2278.1}, {-4011.3, -2260.1}, {-4007.9, -2249.8}, {-4003.7, -2236.4}},
};
inline const double RINGS[4] = {4.5, 8, 11.5, 15};  // dahlia-dell.ts:30
inline constexpr double BED = 1.7;
inline constexpr double WALK = 2.4;
inline constexpr double PITCH = 0.85;

// dahlia-dell.ts:73
inline double distToLine(double x, double z, const std::vector<std::array<double, 2>>& line) {
  double best = INFINITY;
  for (size_t i = 0; i + 1 < line.size(); i++) {
    const double ax = line[i][0], az = line[i][1], bx = line[i + 1][0], bz = line[i + 1][1];
    const double L2 = std::pow(bx - ax, 2) + std::pow(bz - az, 2);
    const double t = L2 != 0 ? jsMax(0, jsMin(1, ((x - ax) * (bx - ax) + (z - az) * (bz - az)) / L2)) : 0;
    best = jsMin(best, jsHypot({x - ax - t * (bx - ax), z - az - t * (bz - az)}));
  }
  return best;
}

// dahlia-dell.ts:33
inline void dahliaDell(MeshBuilder& out, const Fit& fit) {
  const auto ground = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.5; };
  const auto clear = [&](double x, double z) -> bool {
    for (const auto& p : PATHS) if (!(distToLine(x + AT[0], z + AT[1], p) > 3)) return false;
    return true;
  };
  int k = 0;  // dahlia-dell.ts:35
  for (double r : RINGS) {
    const int n = (int)jsMax(16, jsRound((2 * M_PI * r) / 1.2));
    for (int i = 0; i < n; i++) {
      const double a0 = ((double)i / n) * M_PI * 2, a1 = ((double)(i + 1) / n) * M_PI * 2, am = (a0 + a1) / 2;
      const auto along = [&](double a) -> double {
        double m = INFINITY;
        for (int q = 0; q < 4; q++) m = jsMin(m, std::fabs(jsSin(a - (q * M_PI) / 2)) * r);
        return m;
      };
      if (along(am) < WALK / 2 + 0.4) continue;
      const auto P = [&](double a, double rr) -> V3 { const double x = jsSin(a) * rr, z = jsCos(a) * rr; return {x, ground(x, z) + 0.04, z}; };
      const double mx = jsSin(am) * r, mz = jsCos(am) * r;
      if (!clear(mx, mz)) continue;
      out.quad({{P(a0, r - BED / 2), P(a1, r - BED / 2), P(a1, r + BED / 2), P(a0, r + BED / 2)}}, {0, 1, 0}, UVQ, SOIL, 0);
    }
    // dahlia-dell.ts:49 the dahlias: two staggered rows along the bed
    const double drs[2] = {-0.42, 0.42}, offs[2] = {0, 0.5};
    for (int ri = 0; ri < 2; ri++) {
      const double dr = drs[ri], off = offs[ri];
      const double rr = r + dr;
      const int m = (int)jsRound((2 * M_PI * rr) / PITCH);
      for (int j = 0; j < m; j++) {
        const double a = ((j + off) / m) * M_PI * 2;
        const double x = jsSin(a) * rr, z = jsCos(a) * rr;
        double nearWalk = INFINITY;
        for (int q = 0; q < 4; q++) nearWalk = jsMin(nearWalk, std::fabs(jsSin(a - (q * M_PI) / 2)) * rr);
        if (nearWalk < WALK / 2 + 0.6 || !clear(x, z)) continue;
        ++k;
        const double sv = jsSin(k * 12.9898) * 43758.5453;
        const double h = 0.95 + 0.55 * (sv - std::floor(sv));
        PlantReq q; q.x = x; q.z = z; q.species = "dahlia"; q.h = h; q.spin = k * 2.399; out.plants.push_back(q);
      }
    }
  }
}

// civic-plaza.ts:28
inline const double C_LAT = 37.779491, C_LON = -122.417617;
inline std::array<double, 2> L(double lat, double lon) { return {(lon - C_LON) * 87960, (lat - C_LAT) * 111132}; }
inline const double A = (9 * M_PI) / 180;
inline const double Ux = jsCos(A), Uz = jsSin(A);
inline const double Vx = -jsSin(A), Vz = jsCos(A);
inline std::array<double, 2> at(double u, double v) { return {Ux * u + Vx * v, Uz * u + Vz * v}; }
inline const Rgb DG{0.72, 0.62, 0.46};
inline const Rgb PAVE{0.62, 0.61, 0.58};
inline const Rgb STEEL{0.78, 0.8, 0.82};

// civic-plaza.ts:41
inline void slab(MeshBuilder& out, double u0, double u1, double v0, double v1, double y, const Rgb& c, double tag = 0) {
  const auto p = [&](double u, double v) -> V3 { const auto xz = at(u, v); return {xz[0], y, xz[1]}; };
  out.quad({{p(u0, v0), p(u1, v0), p(u1, v1), p(u0, v1)}}, {0, 1, 0}, UVQ, c, tag);
}

// civic-plaza.ts:46
inline void civicCenterPlaza(MeshBuilder& out, const Fit&) {
  const double HALF_U = 58;
  {
    Ring ring;
    for (const auto& q : {at(-HALF_U, -15), at(HALF_U, -15), at(HALF_U, 15), at(-HALF_U, 15)}) ring.push_back({q[0], q[1]});
    out.grounds.push_back(ring);
  }
  slab(out, -HALF_U, HALF_U, -15, 15, 0.03, PAVE, surfaceTag("concrete"));
  slab(out, -HALF_U, HALF_U, -7, 7, 0.08, DG, surfaceTag("concrete"));
  for (double v : {-25.0, -31.0, 25.0, 31.0}) {
    Ring strip;
    for (const auto& q : {at(-HALF_U + 4, v - 0.6), at(HALF_U - 4, v - 0.6), at(HALF_U - 4, v + 0.6), at(-HALF_U + 4, v + 0.6)}) strip.push_back({q[0], q[1]});
    DeckReq dk; dk.ring = strip; dk.y = 0.5; dk.hasTrees = true; dk.trees = true; dk.hasSpacing = true; dk.spacing = 7; dk.hasKeepOff = true; dk.keepOff = 0;
    out.decks.push_back(dk);
  }
  for (const auto& uv : {std::array<double, 2>{-38, -50}, {-12, -52}, {-38, 50}, {-12, 52}}) {
    const auto xz = at(uv[0], uv[1]);
    const double x = xz[0], z = xz[1];
    prism(out, x, z, 0, 6.5, 1.3, 16, STEEL, surfaceTag("metal"));
    prism(out, x, z, 6.5, 6.9, 1.45, 16, {0.6, 0.62, 0.64}, surfaceTag("metal"));
    for (int k = 0; k < 4; k++) prism(out, x, z, 1.2 + k * 1.2, 1.35 + k * 1.2, 1.32, 16, {0.5, 0.52, 0.54}, surfaceTag("metal"));
  }
  for (const auto& uv : {std::array<double, 2>{-50, -30}, {-50, 30}}) {
    const auto xz = at(uv[0], uv[1]);
    const double x = xz[0], z = xz[1];
    box(out, x, 1.6, z, 2.2, 1.6, 2.2, {0.55, 0.58, 0.6}, surfaceTag("glass"));
    box(out, x, 3.36, z, 2.5, 0.12, 2.5, {0.85, 0.85, 0.83}, surfaceTag("metal"));
  }
  for (const auto& ll : {std::array<double, 2>{37.77995, -122.417336}, {37.779121, -122.417168}}) {
    const auto xz = L(ll[0], ll[1]);
    const double x = xz[0], z = xz[1];
    const double heading = (-81 * M_PI) / 180;
    const double c = jsCos(heading), sn = jsSin(heading);
    Ring g;
    for (const auto& uv : {std::array<double, 2>{-18, -10.75}, {18, -10.75}, {18, 10.75}, {-18, 10.75}}) g.push_back({x + uv[0] * c - uv[1] * sn, z + uv[0] * sn + uv[1] * c});
    out.grounds.push_back(g);
  }
  { const auto xz = L(37.779121, -122.417168); sports::climbingNet(out, xz[0] - 6, xz[1] + 2, 4.5); }
  for (int k : {0, 1}) {
    const auto xz = at(-50 + k * 19, 64);
    PackedCourt pc; pc.sport = "basketball"; pc.x = xz[0]; pc.z = xz[1]; pc.heading = A + M_PI / 2; pc.len = 14; pc.wid = 15.24; pc.half = true;
    sports::court(out, pc);
  }
}

}  // namespace gardens_ts

inline bool hasGardens(const std::string& k) { return k == "dahliaDell" || k == "civicCenterPlaza"; }
inline bool buildGardens(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "dahliaDell") gardens_ts::dahliaDell(out, fit);
  else if (k == "civicCenterPlaza") gardens_ts::civicCenterPlaza(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
