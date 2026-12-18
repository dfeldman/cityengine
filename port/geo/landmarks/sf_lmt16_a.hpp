// lmT16: sf/argenta.ts (e12_argenta_940206084), sf/districts/stations.ts (powellStreetCanopy, unionSquareHeadhouse). Line-by-line.
// signText() is a documented no-op (signage side channel). Names live in geo::lmt16::a_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt16 {
namespace a_ts {

// argenta.ts:44
inline const Rgb WALL{0.58, 0.56, 0.5};
inline const Rgb WALL_DARK{0.42, 0.4, 0.36};
inline const Rgb GLASS_C{0.16, 0.19, 0.22};
inline const Rgb RAIL{0.14, 0.15, 0.16};
inline const Rgb SLAB{0.66, 0.64, 0.58};
inline const Rgb BASE{0.3, 0.29, 0.27};
inline const Rgb ROOF{0.3, 0.29, 0.29};
inline double T_CONCRETE() { return surfaceTag("concrete"); }
inline double T_GLASS() { return surfaceTag("glass"); }
inline double T_METAL() { return surfaceTag("metal"); }
inline const V3 UP{0, 1, 0};
inline const V3 DOWN{0, -1, 0};

// argenta.ts:67 curvedRun: the edge indices of the plan's curved corner (empty = null)
inline std::vector<int> curvedRun(const Ring& ring) {
  const int n = (int)ring.size();
  const auto len = [&](int i) -> double {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % n];
    return jsHypot({b.x - a.x, b.z - a.z});
  };
  double longest = -INFINITY;
  for (int i = 0; i < n; i++) longest = jsMax(longest, len(i));
  const auto shortE = [&](int i) -> bool { return len(i) < longest * 0.4; };
  const auto turn = [&](int i) -> double {
    const P2 a = ring[(i - 1 + n) % n];
    const P2 b = ring[i];
    const P2 c = ring[(i + 1) % n];
    double d = jsAtan2(c.z - b.z, c.x - b.x) - jsAtan2(b.z - a.z, b.x - a.x);
    while (d > M_PI) d -= M_PI * 2;
    while (d < -M_PI) d += M_PI * 2;
    return d;
  };
  std::vector<int> best, cur;
  for (int k = 0; k < n * 2; k++) {
    const int i = k % n;
    const bool ok = shortE((i - 1 + n) % n) && shortE(i) && turn(i) > 0.05 && turn(i) < 0.9;
    if (ok && (int)cur.size() < n) cur.push_back(i);
    else { if (cur.size() > best.size()) best = cur; cur.clear(); }
  }
  if (cur.size() > best.size()) best = cur;
  if (best.size() < 3) return {};
  const int from = (best[0] - 1 + n) % n;
  const int to = best.back();
  std::vector<int> edges;
  for (int i = from;; i = (i + 1) % n) {
    edges.push_back(i);
    if (i == to) break;
    if ((int)edges.size() > n) break;
  }
  return edges;
}

// argenta.ts:100 curtainEdge
inline void curtainEdge(MeshBuilder& out, const P2& a, const P2& b, double y0, double y1, double floor, double pitch, const Rgb& wall, const Rgb& glass) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 0.3) return;
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  const auto P = [&](double u, double y, double o) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
  out.quad({{P(0, y0, 0), P(L, y0, 0), P(L, y1, 0), P(0, y1, 0)}}, {nx, 0, nz}, UVQ, glass, T_GLASS());
  const double bays = jsMax(1, jsRound(L / pitch));
  const double bw = L / bays;
  for (int k = 1; k < bays; k++) {
    const double u = k * bw;
    out.quad({{P(u - 0.06, y0, 0.04), P(u + 0.06, y0, 0.04), P(u + 0.06, y1, 0.04), P(u - 0.06, y1, 0.04)}}, {nx, 0, nz}, UVQ, wall, T_METAL());
  }
  const double floors = jsMax(1, jsRound((y1 - y0) / floor));
  const double fh = (y1 - y0) / floors;
  for (int fl = 1; fl < floors; fl++) {
    const double y = y0 + fl * fh;
    out.quad({{P(0, y - 0.1, 0.04), P(L, y - 0.1, 0.04), P(L, y + 0.1, 0.04), P(0, y + 0.1, 0.04)}}, {nx, 0, nz}, UVQ, wall, T_METAL());
  }
}

// argenta.ts:129 balconyStack
inline void balconyStack(MeshBuilder& out, const P2& a, const P2& b, double y0, double y1, double floor, double depth, const Rgb& wall, const Rgb& glass) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 0.3) return;
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  const double floors = jsMax(1, jsRound((y1 - y0) / floor));
  const double fh = (y1 - y0) / floors;
  const double railH = jsMin(1.0, fh * 0.3);
  const double slabH = jsMin(0.22, fh * 0.06);
  const auto P = [&](double u, double y, double o) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
  const double mull = jsMax(1, jsRound(L / 2.6));
  const double mw = L / mull;
  for (int fl = 0; fl < floors; fl++) {
    const double yf = y0 + fl * fh;
    for (int k = 0; k < mull; k++) {
      out.quad({{P(k * mw + 0.05, yf + slabH + railH, -0.06), P((k + 1) * mw - 0.05, yf + slabH + railH, -0.06),
        P((k + 1) * mw - 0.05, yf + fh, -0.06), P(k * mw + 0.05, yf + fh, -0.06)}}, {nx, 0, nz}, UVQ, glass, T_GLASS());
    }
    out.quad({{P(0, yf + slabH, depth), P(L, yf + slabH, depth), P(L, yf + slabH, 0), P(0, yf + slabH, 0)}}, UP, UVQ, SLAB, T_CONCRETE());
    out.quad({{P(0, yf, depth), P(L, yf, depth), P(L, yf + slabH, depth), P(0, yf + slabH, depth)}}, {nx, 0, nz}, UVQ, wall, T_CONCRETE());
    out.quad({{P(0, yf, 0), P(L, yf, 0), P(L, yf, depth), P(0, yf, depth)}}, DOWN, UVQ, WALL_DARK, T_CONCRETE());
    out.quad({{P(0, yf + slabH, depth), P(L, yf + slabH, depth), P(L, yf + slabH + railH, depth), P(0, yf + slabH + railH, depth)}},
      {nx, 0, nz}, UVQ, RAIL, T_METAL());
    for (int k = 0; k <= mull; k++) {
      const double u = jsMin(L, k * mw);
      out.quad({{P(u - 0.04, yf + slabH, depth + 0.04), P(u + 0.04, yf + slabH, depth + 0.04),
        P(u + 0.04, yf + slabH + railH, depth + 0.04), P(u - 0.04, yf + slabH + railH, depth + 0.04)}}, {nx, 0, nz}, UVQ, RAIL, T_METAL());
    }
  }
  for (const auto& us : {std::array<double, 2>{0, -1}, std::array<double, 2>{L, 1}}) {
    const double u = us[0], s = us[1];
    out.quad({{P(u, y0, 0), P(u, y0, depth), P(u, y1, depth), P(u, y1, 0)}}, {tx * s, 0, tz * s}, UVQ, WALL_DARK, T_CONCRETE());
  }
}

// argenta.ts:171
inline void e12_argenta_940206084(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 40 && fit.height < 100 ? fit.height : 68;
  const Ring ring = towerRing(fit);
  const std::vector<int> cr = curvedRun(ring);
  const std::set<int> curved(cr.begin(), cr.end());
  const double baseH = H * 0.08;
  const double shaftTop = H - H * 0.06;
  const double storeyH = (shaftTop - baseH) / jsMax(6, jsRound((shaftTop - baseH) / 3.15));
  { TowerFace f; f.kind = FaceKind::blank; f.wall = BASE; f.material = "concrete"; faceBand(out, ring, 0, baseH, f); }
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    if (curved.count((int)i)) balconyStack(out, a, b, baseH, shaftTop, storeyH, jsMin(1.1, fit.hz * 0.045), WALL, GLASS_C);
    else curtainEdge(out, a, b, baseH, shaftTop, storeyH, 1.8, WALL, GLASS_C);
  }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = WALL_DARK; f.material = "concrete"; faceBand(out, ring, shaftTop, H, f); }
  const double parapetH = jsMax(0.4, H * 0.012);
  { TowerFace f; f.kind = FaceKind::blank; f.wall = WALL_DARK; f.material = "concrete"; faceBand(out, ring, H, H + parapetH, f); }
  capPolygon(out, ring, H + parapetH, ROOF, 0);
}

// stations.ts:19
inline const Rgb GRANITE_C{0.45, 0.44, 0.43};
inline const Rgb PAVER{0.55, 0.32, 0.26};
inline const Rgb STEEL{0.71, 0.70, 0.66};
inline const Rgb DARK_C{0.27, 0.28, 0.29};
inline const Rgb TREAD{0.5, 0.51, 0.52};
inline const Rgb GLASS_S{0.74, 0.82, 0.84};
inline const Rgb ARTGLASS{0.9, 0.94, 0.95};
inline const Rgb VOID_C{0.05, 0.05, 0.06};
inline const Rgb LIT{0.95, 0.93, 0.87};
inline const Rgb BART_BLUE{0.1, 0.32, 0.62};
inline const Rgb MUNI_RED{0.84, 0.2, 0.14};

// stations.ts:41 stairWell
inline void stairWell(MeshBuilder& out, double cx, double hw, double z0, double z1, bool cheeks = true) {
  const double granite = surfaceTag("granite"), metal = surfaceTag("metal");
  const double cz = (z0 + z1) / 2;
  const double hz = (z0 - z1) / 2;
  box(out, cx, 0.05, cz, hw, 0.01, hz, VOID_C, FIXED);
  for (int k = 0; k < 20; k++) {
    const double z = z0 - 0.5 - k * 0.58;
    const double y = 0.08 - k * 0.2;
    if (z < z1 || y < -3.4) break;
    box(out, cx, y, z, hw - 0.12, 0.02, 0.16, TREAD, FIXED);
  }
  for (double s : {-1.0, 1.0}) {
    strut(out, {cx + s * (hw - 0.08), 0.85, z0 - 0.3}, {cx + s * (hw - 0.08), -2.6, z1 + 0.3}, 0.1, 0.44, STEEL, metal);
  }
  if (!cheeks) return;
  for (double s : {-1.0, 1.0}) box(out, cx + s * (hw + 0.22), 0.5, cz, 0.22, 0.5, hz + 0.22, GRANITE_C, granite);
  box(out, cx, 0.5, z1 - 0.22, hw + 0.44, 0.5, 0.22, GRANITE_C, granite);
}

// stations.ts:62 pylon (signText: documented no-op)
inline void pylon(MeshBuilder& out, double cx, double cz, const char* name) {
  const double metal = surfaceTag("metal");
  box(out, cx, 2.15, cz, 0.45, 2.15, 0.26, STEEL, metal);
  box(out, cx, 3.6, cz + 0.27, 0.3, 0.34, 0.02, BART_BLUE, EMIT);
  box(out, cx, 3.12, cz + 0.27, 0.3, 0.12, 0.02, MUNI_RED, EMIT);
  signText(out, name, cx, 1.45, cz + 0.28, 0.17, DARK_C);  // stations.ts:67
  for (double s : {-1.0, 1.0}) box(out, cx + s * 0.47, 3.85, cz, 0.04, 0.12, 0.12, STEEL, metal);
}

// stations.ts:78
inline void powellStreetCanopy(MeshBuilder& out, const Fit&) {
  const double metal = surfaceTag("metal"), glass = surfaceTag("glass");
  capPolygon(out, {{-7.4, -7.2}, {7.4, -7.2}, {7.4, 5.6}, {-7.4, 5.6}}, 0.02, PAVER, surfaceTag("tile"));
  stairWell(out, 0, 2.1, 4.2, -6.2);
  for (double s : {-1.0, 1.0}) {
    box(out, s * 2.35, 1.75, -1.0, 0.03, 1.25, 5.2, GLASS_S, glass);
    for (double z : {3.8, 0.6, -2.6, -5.8}) box(out, s * 2.35, 1.75, z, 0.05, 1.3, 0.05, STEEL, metal);
  }
  box(out, 0, 1.75, -6.22, 2.5, 1.25, 0.03, GLASS_S, glass);
  for (double sx : {-1.0, 1.0}) for (double sz : {1.0, -1.0}) prism(out, sx * 3.2, sz == 1 ? 1.9 : -3.9, 0, 4.78, 0.19, 8, STEEL, metal);
  box(out, 0, 4.95, -1.0, 5.6, 0.15, 5.5, {0.88, 0.86, 0.81}, metal);
  box(out, 0, 4.95, -1.0, 5.66, 0.07, 5.56, DARK_C, metal);
  box(out, 0, 4.79, -1.0, 5.3, 0.02, 5.2, LIT, EMIT);
  box(out, 0, 4.3, 3.9, 0.7, 0.25, 0.05, {0.08, 0.09, 0.11}, EMIT);
  pylon(out, -4.7, 3.6, "POWELL");
}

// stations.ts:104
inline void unionSquareHeadhouse(MeshBuilder& out, const Fit&) {
  const double metal = surfaceTag("metal"), glass = surfaceTag("glass"), granite = surfaceTag("granite"), concrete = surfaceTag("concrete");
  const Rgb STONE{0.76, 0.68, 0.64};
  capPolygon(out, {{-8.5, -4.6}, {8.5, -4.6}, {8.5, 7.5}, {-8.5, 7.5}}, 0.02, {0.62, 0.61, 0.59}, concrete);
  box(out, -5.5, 2.1, 0, 1.0, 2.1, 3.5, STONE, granite);
  box(out, -0.45, 2.1, -3.15, 4.05, 2.1, 0.35, STONE, granite);
  box(out, 3.1, 2.1, 0, 0.5, 2.1, 3.5, STONE, granite);
  box(out, 6.0, 2.1, 0, 0.5, 2.1, 3.5, STONE, granite);
  box(out, 4.55, 2.1, -1.7, 0.95, 2.1, 1.8, STONE, granite);
  box(out, 4.55, 1.75, 3.4, 0.95, 1.75, 0.06, ARTGLASS, glass);
  box(out, 4.55, 3.75, 3.4, 0.95, 0.45, 0.08, STONE, granite);
  box(out, 5.52, 1.75, 2.2, 0.04, 1.75, 1.2, ARTGLASS, glass);
  box(out, 4.55, 0.06, 2.6, 0.9, 0.06, 0.8, {0.3, 0.31, 0.32}, metal);
  box(out, -0.95, 4.05, 0.6, 3.55, 0.06, 2.8, LIT, EMIT);
  box(out, -0.95, 2.0, -2.7, 3.55, 2.0, 0.08, {0.86, 0.85, 0.82}, concrete);
  for (double x : {-4.48, 2.58}) box(out, x, 2.0, 0.6, 0.04, 2.0, 2.8, {0.86, 0.85, 0.82}, concrete);
  stairWell(out, -1.6, 1.4, 1.4, -2.7, false);
  box(out, 1.9, 1.2, 1.4, 0.65, 1.2, 0.05, GLASS_S, glass);
  box(out, -0.25, 4.4, 0, 6.75, 0.2, 3.5, STONE, granite);
  box(out, -0.25, 5.05, 3.42, 6.75, 0.45, 0.05, ARTGLASS, glass);
  box(out, -0.25, 5.05, -3.42, 6.75, 0.45, 0.05, ARTGLASS, glass);
  for (double x : {-6.92, 6.42}) box(out, x, 5.05, 0, 0.05, 0.45, 3.5, ARTGLASS, glass);
  for (double x : {-6.9, 6.4}) for (double z : {3.4, -3.4}) box(out, x, 4.9, z, 0.3, 0.3, 0.3, STONE, granite);
  box(out, -0.25, 4.62, 0, 6.6, 0.03, 3.4, {0.55, 0.54, 0.52}, concrete);
  box(out, -0.95, 3.72, 4.2, 3.6, 0.06, 1.3, DARK_C, metal);
  for (int k = 0; k < 5; k++) box(out, -0.95 + (k - 2) * 1.7, 3.62, 4.2, 0.05, 0.1, 1.3, DARK_C, metal);
  box(out, -0.95, 3.66, 2.95, 3.6, 0.14, 0.12, DARK_C, metal);
  for (double s : {-1.0, 1.0}) strut(out, {-0.95 + s * 3.5, 4.18, 3.0}, {-0.95 + s * 3.5, 3.78, 5.4}, 0.06, 0.06, DARK_C, metal);
  disc(out, 3.1, 3.5, 3.56, 0.32, MUNI_RED, EMIT);
  { SignTextOpts o; o.lit = true; signText(out, "UNION SQUARE", -1.4, 3.35, -2.6, 0.16, DARK_C, o); }  // stations.ts:143
}

}  // namespace a_ts

inline bool hasA(const std::string& k) { return k == "e12_argenta_940206084" || k == "powellStreetCanopy" || k == "unionSquareHeadhouse"; }
inline bool buildA(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "e12_argenta_940206084") a_ts::e12_argenta_940206084(out, fit);
  else if (k == "powellStreetCanopy") a_ts::powellStreetCanopy(out, fit);
  else if (k == "unionSquareHeadhouse") a_ts::unionSquareHeadhouse(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
