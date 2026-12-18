// lmT16: sf/ferry-gates.ts (ferryGatesEFG, southBasinDeck). Line-by-line; `// ferry-gates.ts:N` tags.
// FERRY_GANGWAYS / FERRY_GATES_ORIGIN / gangwayY are from src/city/sf/bridges.ts:441-450 (copied here, small). signText() is a documented no-op.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include "signage.hpp"
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt16 {
namespace ferry_ts {

inline constexpr double ORIGIN_X = 1831, ORIGIN_Z = 192.5;  // bridges.ts:441
inline constexpr double FERRY_DECK_Y = -84.51 + 3.5;        // bridges.ts:447
inline constexpr double FERRY_FLOAT_Y = -84.51 + 0.5;
inline double gangwayY(double t) { return FERRY_DECK_Y + (FERRY_FLOAT_Y - FERRY_DECK_Y) * jsMax(0, jsMin(1, t)); }  // bridges.ts:450
struct Gangway { const char* gate; double from[2], to[2]; };
inline const Gangway FERRY_GANGWAYS[] = {{"E", {1750, 202}, {1778, 223}}, {"F", {1780, 162}, {1807, 182}}, {"G", {1809, 121}, {1837, 142}}};

inline constexpr double SEA = -84.51;  // ferry-gates.ts:31
inline const Rgb WHITE{0.92, 0.93, 0.92};
inline const Rgb GRANITE{0.6, 0.61, 0.6};
inline const Rgb STEEL{0.2, 0.21, 0.22};
inline const Rgb STAINLESS{0.72, 0.74, 0.75};

// ferry-gates.ts:42
inline V3 at(double x, double z, double h) { return {x - ORIGIN_X, h - SEA, z - ORIGIN_Z}; }

struct Gate { std::string name; std::array<std::array<double, 2>, 4> flt; std::vector<V3> gangway; };
// ferry-gates.ts:47
inline std::vector<V3> line(const std::string& gate) {
  const Gangway* g = nullptr;
  for (const auto& q : FERRY_GANGWAYS) if (gate == q.gate) { g = &q; break; }
  std::vector<V3> pts;
  for (int k = 0; k <= 5; k++) {
    const double t = k / 5.0;
    pts.push_back({g->from[0] + (g->to[0] - g->from[0]) * t, g->from[1] + (g->to[1] - g->from[1]) * t, gangwayY(t)});
  }
  return pts;
}
// ferry-gates.ts:56
inline std::vector<Gate> makeGates() {
  return {
    {"E", {{{1782.4, 217.6}, {1815, 241.4}, {1807.3, 251.9}, {1774.7, 228.1}}}, line("E")},
    {"F", {{{1811.2, 177}, {1844.3, 201.3}, {1836.7, 211.7}, {1803.6, 187.3}}}, line("F")},
    {"G", {{{1841.3, 136.3}, {1874.2, 160.5}, {1866.4, 171}, {1833.6, 146.9}}}, line("G")},
  };
}

// ferry-gates.ts:73
inline void floatPart(MeshBuilder& out, const Gate& g) {
  const double metal = surfaceTag("metal"), concrete = surfaceTag("concrete");
  Ring ring;
  for (const auto& p : g.flt) ring.push_back({p[0] - ORIGIN_X, p[1] - ORIGIN_Z});
  { TowerFace f; f.kind = FaceKind::blank; f.wall = STEEL; f.material = "metal"; faceBand(out, ring, -0.6, 0.42, f); }
  capPolygon(out, ring, 0.42, {0.42, 0.43, 0.43}, metal);
  P2 c{0, 0};
  for (const P2& p : ring) c = {c.x + p.x / 4, c.z + p.z / 4};
  for (const P2& p : ring) {
    const double x = p.x + (c.x - p.x) * 0.08, z = p.z + (c.z - p.z) * 0.25;
    prism(out, x, z, -1, 7.5, 0.55, 12, WHITE, concrete);
    prism(out, x, z, 7.5, 7.9, 0.6, 12, WHITE, concrete, 0.1);
  }
  const P2 a = ring[0], b = ring[3], d = ring[1];
  const double ux = (d.x - a.x), uz = (d.z - a.z), L = jsHypot({ux, uz});
  const double tx = ux / L, tz = uz / L;
  const P2 m{(a.x + b.x) / 2 + tx * 9, (a.z + b.z) / 2 + tz * 9};
  const double wx = b.x - a.x, wz = b.z - a.z, W = jsHypot({wx, wz}) * 0.42;
  const double sx = wx / jsHypot({wx, wz}), sz = wz / jsHypot({wx, wz});
  const int N = 8;
  for (int i = 0; i < N; i++) {
    const double t0 = -1 + (2.0 * i) / N, t1 = -1 + (2.0 * (i + 1)) / N;
    const double y0 = 3.6 + 1.1 * jsCos((t0 * M_PI) / 2), y1 = 3.6 + 1.1 * jsCos((t1 * M_PI) / 2);
    const auto q = [&](double t, double y, double s) -> V3 { return {m.x + sx * W * t + tx * s, y, m.z + sz * W * t + tz * s}; };
    out.quad({{q(t0, y0, -6), q(t1, y1, -6), q(t1, y1, 6), q(t0, y0, 6)}}, {0, 1, 0}, UVQ, WHITE, metal);
  }
  for (double s : {-1.0, 1.0}) for (double e : {-5.5, 5.5}) strut(out, {m.x + sx * W * s * 0.95 + tx * e, 0.5, m.z + sz * W * s * 0.95 + tz * e}, {m.x + sx * W * s * 0.95 + tx * e, 3.65, m.z + sz * W * s * 0.95 + tz * e}, 0.2, 0.2, WHITE);
}

// ferry-gates.ts:102
inline void gangwayPart(MeshBuilder& out, const Gate& g) {
  const double metal = surfaceTag("metal");
  std::vector<V3> P;
  for (const V3& q : g.gangway) P.push_back(at(q[0], q[1], q[2]));
  const double HW = 1.7, TOP = 2.5;
  for (size_t i = 1; i < P.size(); i++) {
    const V3 a = P[i - 1], b = P[i];
    const double dx = b[0] - a[0], dz = b[2] - a[2], L = jsHypot({dx, dz});
    const double nx = -dz / L, nz = dx / L;
    for (double s : {-1.0, 1.0}) {
      const auto o = [&](const V3& p, double y) -> V3 { return {p[0] + nx * HW * s, p[1] + y, p[2] + nz * HW * s}; };
      strut(out, o(a, 0.15), o(b, 0.15), 0.14, 0.14, WHITE);
      strut(out, o(a, TOP), o(b, TOP), 0.16, 0.16, WHITE);
      strut(out, o(a, 0.15), o(a, TOP), 0.12, 0.12, WHITE);
      strut(out, o(i % 2 ? a : b, 0.15), o(i % 2 ? b : a, TOP), 0.1, 0.1, WHITE);
      strut(out, o(a, 1.05), o(b, 1.05), 0.06, 0.06, STAINLESS);
    }
    const auto f = [&](const V3& p, double s) -> V3 { return {p[0] + nx * HW * s, p[1] + 0.04, p[2] + nz * HW * s}; };
    out.quad({{f(a, -1), f(b, -1), f(b, 1), f(a, 1)}}, {0, 1, 0}, UVQ, {0.55, 0.56, 0.56}, metal);
    const auto r = [&](const V3& p, double s, double y) -> V3 { return {p[0] + nx * (HW + 0.25) * s, p[1] + y, p[2] + nz * (HW + 0.25) * s}; };
    const auto ridge = [&](const V3& p) -> V3 { return {p[0], p[1] + TOP + 0.55, p[2]}; };
    out.quad({{r(a, -1, TOP + 0.1), r(b, -1, TOP + 0.1), ridge(b), ridge(a)}}, {0, 1, 0}, UVQ, WHITE, metal);
    out.quad({{ridge(a), ridge(b), r(b, 1, TOP + 0.1), r(a, 1, TOP + 0.1)}}, {0, 1, 0}, UVQ, WHITE, metal);
  }
  const V3 z = P[P.size() - 1], y = P[P.size() - 2];
  const double L = jsHypot({z[0] - y[0], z[2] - y[2]}), nx = -(z[2] - y[2]) / L, nz = (z[0] - y[0]) / L;
  for (double s : {-1.0, 1.0}) strut(out, {z[0] + nx * HW * s, z[1] + 0.15, z[2] + nz * HW * s}, {z[0] + nx * HW * s, z[1] + TOP, z[2] + nz * HW * s}, 0.12, 0.12, WHITE);
}

// ferry-gates.ts:128
inline void kioskPart(MeshBuilder& out, const Gate& g) {
  const V3 a = at(g.gangway[0][0], g.gangway[0][1], g.gangway[0][2]), b = at(g.gangway[1][0], g.gangway[1][1], g.gangway[1][2]);
  const double dx = a[0] - b[0], dz = a[2] - b[2], L = jsHypot({dx, dz});
  const double fx = dx / L, fz = dz / L;
  const double heading = jsAtan2(fx, fz);
  const double nx = fz, nz = -fx;
  const double cx = a[0] + fx * 2, cz = a[2] + fz * 2, y0 = a[1];
  const double gr = surfaceTag("granite");
  for (double s : {-1.0, 1.0}) boxAlong(out, cx + nx * 2.2 * s, y0 + 2.5, cz + nz * 2.2 * s, 0.6, 2.5, 2, heading, GRANITE, gr);
  boxAlong(out, cx, y0 + 5.4, cz, 2.9, 0.45, 2.1, heading, GRANITE, gr);
  boxAlong(out, cx, y0 + 6.0, cz, 3.2, 0.15, 2.4, heading, {0.66, 0.67, 0.66}, gr);
  for (int k = 0; k < 3; k++) boxAlong(out, cx, y0 + 6.4 + k * 0.3, cz, 2.6 - k * 0.85, 0.13, 2.2, heading, GRANITE, gr);
  boxAlong(out, cx + fx * 2.15, y0 + 4.1, cz + fz * 2.15, 2.1, 0.22, 0.25, heading, STAINLESS, surfaceTag("metal"));
  signText(out, "GATE " + g.name, cx + fx * 2.12, y0 + 5.35, cz + fz * 2.12, 0.55, Rgb{0.25, 0.26, 0.27}, heading);  // ferry-gates.ts:138
}

// ferry-gates.ts:143
inline void ferryGatesEFG(MeshBuilder& out, const Fit&) {
  for (const Gate& g : makeGates()) {
    floatPart(out, g);
    gangwayPart(out, g);
    kioskPart(out, g);
  }
  const V3 e = at(1750, 202, gangwayY(0));
  box(out, e[0], e[1] + 7.8, e[2], 0.04, 1, 0.04, STAINLESS, 0);
}

// ferry-gates.ts:162
inline const double BASIN[][2] = {{1737.2, 198.0}, {1728.2, 210.7}, {1712.2, 215.2}, {1673.1, 186.9}, {1715.7, 143.3}, {1748.9, 167.3}, {1770.5, 138.1}, {1791.2, 110.2}, {1766.1, 91.8}, {1769.1, 88.8}, {1793.5, 106.7}, {1797.4, 101.4}, {1800.2, 99.5}, {1803.5, 100.3}, {1805.2, 103.2}, {1804.2, 106.5}, {1801.4, 110.4}, {1811.4, 117.7}, {1806.9, 123.8}, {1796.9, 116.5}, {1773.0, 149.0}, {1771.6, 150.9}, {1781.8, 158.4}, {1777.3, 164.5}, {1767.2, 157.0}, {1743.2, 189.8}, {1742.0, 191.4}, {1752.6, 199.2}, {1747.8, 205.8}};
// ferry-gates.ts:165
inline void southBasinDeck(MeshBuilder& out, const Fit&) {
  const double BX = 1755, BZ = 190;
  Ring ring;
  for (const auto& p : BASIN) ring.push_back({p[0] - BX, p[1] - BZ});
  const double conc = surfaceTag("concrete");
  capPolygon(out, ring, 3.44, {0.56, 0.55, 0.53}, conc);
  { TowerFace f; f.kind = FaceKind::blank; f.wall = {0.36, 0.35, 0.34}; f.material = "concrete"; faceBand(out, ring, 2.4, 3.44, f); }
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    for (double t = 1.5; t < L; t += 6) prism(out, a.x + ((b.x - a.x) * t) / L, a.z + ((b.z - a.z) * t) / L, -1.5, 2.4, 0.3, 6, {0.22, 0.21, 0.2}, conc);
  }
}

}  // namespace ferry_ts

inline bool hasFerry(const std::string& k) { return k == "ferryGatesEFG" || k == "southBasinDeck"; }
inline bool buildFerry(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "ferryGatesEFG") ferry_ts::ferryGatesEFG(out, fit);
  else if (k == "southBasinDeck") ferry_ts::southBasinDeck(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
