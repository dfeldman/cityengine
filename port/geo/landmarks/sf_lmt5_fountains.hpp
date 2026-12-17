// landmarks/sf/fountains.ts — yodaFountain, sanFranciscoMint, leviPlazaFountain, auroraFountain. `// fountains.ts:N`.
// out.water pushes (pool/sheet/jet/splash) are documented no-ops; signText is a no-op.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "sf_lmt2_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_lmt5_fountains_ts {

// fountains.ts:23
inline void yodaFountain(MeshBuilder& out, const Fit&) {
  const Rgb STONE{0.6, 0.55, 0.48}, TAN{0.72, 0.64, 0.52}, FLOOR{0.2, 0.25, 0.26}, BRONZE{0.38, 0.4, 0.33};
  const double st = surfaceTag("granite"), metal = surfaceTag("metal");
  const int n = 20;
  for (int i = 0; i < n; i++) {  // :28
    const double a = ((i + 0.5) / n) * M_PI * 2;
    box(out, jsCos(a) * 2.15, 0.27, jsSin(a) * 2.15, 0.36, 0.27, 0.22, STONE, st);
  }
  prism(out, 0, 0, 0, 0.06, 1.97, 20, FLOOR, 0);
  const double POOL = 0.3;
  prism(out, 0, 0, POOL, 1.25, 0.95, 6, TAN, st, 0.75);  // :39
  prism(out, 0, 0, 1.25, 1.55, 0.6, 6, TAN, st, 0.55);
  prism(out, 0, 0, 1.55, 2.35, 0.36, 8, BRONZE, metal, 0.2);  // :53
  prism(out, 0, 0, 2.35, 2.65, 0.2, 8, BRONZE, metal, 0.17);
  for (double s : {-1.0, 1.0}) strut(out, {s * 0.12, 2.55, 0}, {s * 0.5, 2.68, -0.04}, 0.16, 0.04, BRONZE, metal);
  strut(out, {0.24, 1.55, 0.16}, {0.26, 2.2, 0.14}, 0.05, 0.05, BRONZE, metal);
}

// fountains.ts:76
inline void sanFranciscoMint(MeshBuilder& out, const Fit& fit) {
  const Rgb GRANITE{0.86, 0.86, 0.84}, SHADE{0.74, 0.74, 0.72}, GLASS{0.13, 0.16, 0.2};
  const Rgb RUBBLE{0.4, 0.36, 0.31}, ROCK{0.42, 0.4, 0.37};
  const double st = surfaceTag("granite");
  const Ring ring = towerRing(fit);
  const double ROCKH = 12;
  const Ring wall = insetRing(ring, -4);
  { TowerFace f; f.kind = FaceKind::blank; f.wall = RUBBLE; f.material = "granite"; faceBand(out, wall, -2, ROCKH, f); }  // :84
  capPolygon(out, wall, ROCKH, ROCK, surfaceTag("concrete"));
  const double B = ROCKH, H1 = 13, ATT = 6;
  { TowerFace f; f.kind = FaceKind::fins; f.wall = GRANITE; f.glass = GLASS; f.pitch = 3.6; f.solid = 0.55; f.depth = 0.25; f.floor = H1; f.material = "granite"; faceBand(out, ring, B, B + H1, f); }  // :88
  { TowerFace f; f.kind = FaceKind::blank; f.wall = SHADE; f.material = "granite"; faceBand(out, ring, B + H1, B + H1 + 0.7, f); }
  { TowerFace f; f.kind = FaceKind::punched; f.wall = GRANITE; f.glass = GLASS; f.pitch = 4.2; f.solid = 0.88; f.floor = ATT; f.material = "granite"; faceBand(out, insetRing(ring, 1.2), B + H1 + 0.7, B + H1 + 0.7 + ATT, f); }
  capPolygon(out, insetRing(ring, 1.2), B + H1 + 0.7 + ATT, {0.55, 0.55, 0.55}, surfaceTag("concrete"));
  capPolygon(out, ring, B + H1 + 0.7, SHADE, st);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring));  // :93
  // :94 signText UNITED STATES MINT: no-op
  box(out, e.mid.x - e.nx * 6, B + H1 + 0.7 + ATT + 5, e.mid.z - e.nz * 6, 0.07, 5, 0.07, {0.8, 0.8, 0.8}, surfaceTag("metal"));
  box(out, e.mid.x - e.nx * 6 + e.tx * 1.1, B + H1 + 0.7 + ATT + 9.2, e.mid.z - e.nz * 6 + e.tz * 1.1, 1, 0.6, 0.02, {0.7, 0.18, 0.16}, 0);
}

// fountains.ts:109
inline void leviPlazaFountain(MeshBuilder& out, const Fit& fit) {
  const Rgb CONC{0.74, 0.72, 0.68}, GRANITE{0.4, 0.33, 0.28}, PALE{0.68, 0.64, 0.58};
  const Rgb FLOOR{0.24, 0.28, 0.27}, HEDGE{0.2, 0.33, 0.18};
  const double conc = surfaceTag("concrete"), st = surfaceTag("granite");
  const double hx = jsMax(8, fit.hx), hz = jsMax(6, fit.hz);
  const Ring ring = towerRing(fit);
  { TowerFace f; f.kind = FaceKind::blank; f.wall = CONC; f.material = "concrete"; faceBand(out, ring, 0, 0.5, f); }  // :116
  const Ring ins = insetRing(ring, 0.6);
  { TowerFace f; f.kind = FaceKind::blank; f.wall = CONC; f.material = "concrete"; faceBand(out, ins, 0, 0.5, f); }
  {
    const Ring& a = ring;
    const Ring b = insetRing(ring, 0.6);
    for (int i = 0; i < 4; i++) {  // :119
      const P2 p = a.at(i), q = a.at((i + 1) % 4), P = b.at(i), Q = b.at((i + 1) % 4);
      out.quad({{{p.x, 0.5, p.z}, {q.x, 0.5, q.z}, {Q.x, 0.5, Q.z}, {P.x, 0.5, P.z}}}, {0, 1, 0}, UVQ, CONC, conc);
    }
  }
  capPolygon(out, insetRing(ring, 0.6), 0.05, FLOOR, 0);  // :132
  const double px = hx - 5;  // :140
  const std::array<std::array<double, 2>, 4> tiers = {{{4.2, 0.7}, {3.3, 1.3}, {2.4, 1.9}, {1.5, 2.5}}};
  double y0 = 0;
  for (const auto& t : tiers) { const double r = t[0], y1 = t[1]; box(out, px, (y0 + y1) / 2, 0, r, (y1 - y0) / 2, r, GRANITE, st); y0 = y1; }
  for (int k = 0; k < 6; k++) box(out, px - 4.2 - 0.35 - k * 0.45, 0.25 + (5 - k) * 0.38, 0, 0.23, 0.25 + (5 - k) * 0.19 + 0.01, 1.1, PALE, conc);  // :144
  // :146-172 jets, sheets, splashes and the tier skins: out.water only (no-op)
  const std::array<std::array<double, 4>, 3> weirs = {{{-hx * 0.15, -hz * 0.35, hz * 0.5, 0.85}, {hx * 0.25, hz * 0.3, hz * 0.45, 0.75}, {-hx * 0.55, hz * 0.2, hz * 0.4, 0.65}}};  // :174
  for (const auto& w : weirs) {
    const double x = w[0], z = w[1], half = w[2], top = w[3];
    box(out, x, top / 2, z, 0.45, top / 2, half, GRANITE, st);
  }
  for (int k = 0; k < 7; k++) box(out, -hx * 0.8 + k * 1.5, 0.45, -hz * 0.65 + (k % 2) * 0.6, 0.6, 0.07, 0.6, PALE, conc);  // :183
  box(out, -hx * 0.35, 0.6, hz * 0.62, 2.2, 0.6, 1.6, CONC, conc);
  box(out, -hx * 0.35, 1.55, hz * 0.62, 2, 0.35, 1.4, HEDGE, 0);
}

// fountains.ts:196
inline void auroraFountain(MeshBuilder& out, const Fit& fit) {
  const Rgb STEEL{0.74, 0.76, 0.78}, TILE{0.16, 0.24, 0.52}, RIM{0.78, 0.76, 0.72};
  const double R = jsMax(2.8, jsMin(fit.hx, fit.hz));
  prism(out, 0, 0, 0, 0.45, R, 24, RIM, surfaceTag("concrete"));
  prism(out, 0, 0, 0.44, 0.47, R - 0.3, 24, TILE, surfaceTag("tile"));
  const double C = 2.7, rIn = 1.3, rOut = 2.35;
  const int N = 24;
  const double metal = surfaceTag("metal");
  auto station = [&](int i) -> std::array<V3, 4> {  // :154
    const double a = (i / (double)N) * M_PI * 2;
    const bool deep = i % 2 == 0;
    const double d = deep ? 0.75 : 0.18, rm = deep ? (rIn + rOut) / 2 + 0.15 : (rIn + rOut) / 2 - 0.1;
    const double ri = deep ? rIn - 0.15 : rIn + 0.2, ro = deep ? rOut + 0.25 : rOut - 0.1;
    auto P = [&](double r, double z) -> V3 { return {jsCos(a) * r, C + jsSin(a) * r, z}; };
    return {{P(ri, 0), P(rm, d), P(ro, 0), P(rm, -d)}};
  };
  auto nrm = [](const std::array<V3, 4>& p) -> V3 {  // :160
    const double u[3] = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]}, v[3] = {p[3][0] - p[0][0], p[3][1] - p[0][1], p[3][2] - p[0][2]};
    return {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  };
  for (int i = 0; i < N; i++) {  // :166
    const auto A = station(i), B = station(i + 1);
    for (int k = 0; k < 4; k++) {
      const std::array<V3, 4> q = {{A[k], B[k], B[(k + 1) % 4], A[(k + 1) % 4]}};
      out.quad(q, nrm(q), UVQ, STEEL, metal);
      const std::array<V3, 4> r = {{q[3], q[2], q[1], q[0]}};
      out.quad(r, nrm(r), UVQ, STEEL, metal);
    }
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "yodaFountain") yodaFountain(out, f);
  else if (k == "sanFranciscoMint") sanFranciscoMint(out, f);
  else if (k == "leviPlazaFountain") leviPlazaFountain(out, f);
  else if (k == "auroraFountain") auroraFountain(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "yodaFountain" || k == "sanFranciscoMint" || k == "leviPlazaFountain" || k == "auroraFountain"; }

}  // namespace sf_lmt5_fountains_ts
}  // namespace geo
