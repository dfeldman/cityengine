// lmT14: paris/audit/mairie-15e.ts (mairie15e), paris/batch2/unesco-patios.ts (unescoPatios). `// file.ts:N` tags. Names in geo::lmt14.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "../roofs.hpp"
#include "../topiary_cone.hpp"
#include "paris_audit_evolution.hpp"

namespace geo {
namespace lmt14 {

namespace m15_ts {
// mairie-15e.ts:25
constexpr double rust = 4.6, floor2 = 5.0, eaves = 15.4, mansardRise = 5.0, mansardInset = 4.2, frontDepth = 14.5, bay = 3.7, winW = 1.3, winH = 2.7;
constexpr double pavW = 14.0, pavProj = 1.8, pavTop = 20.5, pedRise = 2.4, pyrRise = 8.5, pyrInset = 1.4, lanternH = 5.0, lanternR = 1.35, capH = 2.2;
constexpr double wingEaves = 15.4, wingRoofRise = 4.6, wingInset = 4.0;
// mairie-15e.ts:34
inline void obox(MeshBuilder& out, double cx, double cy, double cz, double hx, double hy, double hz, const P2& t, const Rgb& col, double tag = 0) {
  boxAlong(out, cx, cy, cz, hx, hy, hz, jsAtan2(-t.z, t.x), col, tag);
}
}  // namespace m15_ts

// mairie-15e.ts:38
inline void mairie15e(MeshBuilder& out, const Fit& fit) {
  using namespace m15_ts;
  const Rgb STONE{0.84, 0.79, 0.67}, TRIM{0.88, 0.84, 0.74}, SLATE{0.27, 0.3, 0.33};
  const Rgb GLASS{0.17, 0.2, 0.24}, DARKR{0.2, 0.22, 0.25}, GOLD{0.72, 0.6, 0.25}, CLOCK{0.93, 0.92, 0.85};
  const double GLASSY = surfaceTag("glass"), STUCCO = surfaceTag("stucco"), METAL = surfaceTag("metal");
  const Ring ring = fit.ring ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};  // mairie-15e.ts:39
  double zMin = INFINITY;
  for (const P2& p : ring) zMin = jsMin(zMin, p.z);
  Ring near;
  for (const P2& p : ring) if (p.z < zMin + 3.2) near.push_back(p);
  double xa = INFINITY, xb = -INFINITY;
  for (const P2& p : near) xa = jsMin(xa, p.x);
  for (const P2& p : near) xb = jsMax(xb, p.x);
  double zs = 0;
  for (const P2& p : near) zs += p.z;
  const double zf = zs / near.size();
  const P2 t{1, 0};
  const double cx = (xa + xb) / 2, hxF = (xb - xa) / 2;
  const double D = jsMin(frontDepth, fit.hz * 2 - 2);
  const double topY = rust + 2 * floor2;  // mairie-15e.ts:49
  obox(out, cx, rust / 2, zf + D / 2, hxF, rust / 2, D / 2, t, {0.8, 0.76, 0.66});
  obox(out, cx, rust + floor2, zf + D / 2, hxF, floor2, D / 2, t, STONE);
  obox(out, cx, topY + 0.35, zf + D / 2, hxF + 0.35, 0.35, D / 2 + 0.35, t, TRIM);
  const double nb = jsMax(4, jsRound((hxF * 2 - 2) / bay));  // mairie-15e.ts:56
  const double step = (hxF * 2 - 2) / nb;
  for (int i = 0; i < (int)nb; i++) {
    const double x = cx - hxF + 1 + step * (i + 0.5);
    if (std::fabs(x - cx) < pavW / 2) continue;
    const double zz = zf - 0.04;
    obox(out, x, 1.9, zz, 0.75, 1.9, 0.05, t, GLASS, GLASSY);  // mairie-15e.ts:62
    prism(out, x, zz - 0.02, 3.8, 3.82, 0.75, 8, GLASS, 0, 0.75, false);
    for (int f = 0; f < 2; f++) {
      const double y = rust + f * floor2 + 0.9 + winH / 2;
      obox(out, x, y, zz - 0.02, winW / 2 + 0.2, winH / 2 + 0.2, 0.05, t, TRIM);
      obox(out, x, y, zz - 0.06, winW / 2, winH / 2, 0.05, t, GLASS, GLASSY);
    }
    const double dy = topY + 0.7 + 1.3;  // mairie-15e.ts:70
    const double dz = zf + mansardInset * 0.28;
    obox(out, x, dy, dz, 0.75, 1.0, 0.7, t, TRIM);
    obox(out, x, dy + 1.05, dz, 0.9, 0.12, 0.85, t, SLATE, STUCCO);
    obox(out, x, dy, dz - 0.72, 0.5, 0.65, 0.04, t, GLASS, GLASSY);
  }
  for (int i = 0; i < 8; i++) obox(out, cx - hxF + 6 + (hxF * 2 - 12) * (i / 7.0), topY + 0.7 + mansardRise + 0.9, zf + D / 2, 0.5, 1.3, 0.5, t, {0.55, 0.38, 0.32});  // mairie-15e.ts:77
  const double pw = pavW / 2;  // mairie-15e.ts:80
  obox(out, cx, rust / 2, zf + D / 2 - pavProj / 2, pw, rust / 2, D / 2 + pavProj / 2, t, {0.8, 0.76, 0.66});
  obox(out, cx, rust + floor2, zf + D / 2 - pavProj / 2, pw, floor2, D / 2 + pavProj / 2, t, STONE);
  const double pTop = pavTop;
  obox(out, cx, topY + (pTop - topY) / 2, zf + D / 2 - pavProj / 2, pw, (pTop - topY) / 2 + 0.01, D / 2 + pavProj / 2, t, STONE);
  const double fz = zf - pavProj;
  for (double dx : {-3.8, 0.0, 3.8}) {  // mairie-15e.ts:86
    obox(out, cx + dx, 2.4, fz - 0.03, dx == 0 ? 1.7 : 1.25, 2.4, 0.06, t, DARKR, GLASSY);
    obox(out, cx + dx, rust + 0.9 + 2.2, fz - 0.03, dx == 0 ? 1.45 : 1.0, 2.6, 0.06, t, GLASS, GLASSY);
  }
  obox(out, cx, rust + 0.5, fz - 0.4, pw + 0.3, 0.3, 0.45, t, TRIM);
  for (double dx : {-5.6, 5.6}) obox(out, cx + dx, rust + floor2 + 0.1, fz - 0.05, 0.55, 2.4, 0.5, t, TRIM);
  for (double dx : {-3.2, 3.2}) obox(out, cx + dx, topY - 1.9, fz - 0.03, 0.6, 1.4, 0.06, t, GLASS, GLASSY);
  prism(out, cx, fz - 0.1, topY - 1.9 - 0.9, topY - 1.9 + 0.9, 0.95, 12, CLOCK, METAL, 0.95, false);
  const double py0 = pTop, hw = pw + 0.5;  // mairie-15e.ts:96
  out.quad({{{cx - hw, py0, fz - 0.6}, {cx + hw, py0, fz - 0.6}, {cx + 0.0, py0 + pedRise, fz - 0.6}, {cx - 0.0, py0 + pedRise, fz - 0.6}}}, {0, 0, -1}, evolution_ts::UV01, TRIM, 0);
  obox(out, cx, py0 + 0.25, fz - 0.3, hw, 0.25, 0.7, t, TRIM);
  const Ring PR{{cx - pw, zf - pavProj + 0.2}, {cx + pw, zf - pavProj + 0.2}, {cx + pw, zf + D}, {cx - pw, zf + D}};  // mairie-15e.ts:100
  const Ring PR2 = evolution_ts::inset(PR, pw - 2.6);
  evolution_ts::band3(out, PR, pTop + 0.4, PR2, pTop + 0.4 + pyrRise, SLATE, STUCCO);
  const double ty = pTop + 0.4 + pyrRise;
  evolution_ts::cap(out, PR2, ty, SLATE, STUCCO);
  const double lx = cx, lz = (PR2[0].z + PR2[2].z) / 2;
  box(out, lx, ty + 0.4, lz, 2.7, 0.4, 2.7, TRIM);
  prism(out, lx, lz, ty + 0.8, ty + 0.8 + lanternH, lanternR, 8, TRIM, 0, lanternR, true, M_PI / 8);
  for (int i = 0; i < 4; i++) {  // mairie-15e.ts:109
    const double a = (i * M_PI) / 2;
    obox(out, lx + jsSin(a) * (lanternR + 0.02), ty + 0.8 + lanternH * 0.55, lz + jsCos(a) * (lanternR + 0.02), 0.45, 1.0, 0.05, P2{jsCos(a), -jsSin(a)}, GLASS, GLASSY);
  }
  prism(out, lx, lz, ty + 0.8 + lanternH, ty + 0.8 + lanternH + capH, lanternR + 0.25, 8, SLATE, 0, 0.05, true, M_PI / 8);
  box(out, lx, ty + 0.8 + lanternH + capH + 1.0, lz, 0.05, 1.0, 0.05, GOLD);
  const size_t n = ring.size();  // mairie-15e.ts:116
  double area = 0;
  for (size_t i = 0; i < n; i++) { const size_t j = (i + 1) % n; area += ring[i].x * ring[j].z - ring[j].x * ring[i].z; }
  const double s = area > 0 ? 1 : -1;
  for (size_t i = 0; i < n; i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 0.5) continue;
    const double nx = e.nx * s, nz = e.nz * s;
    out.quad({{{e.a.x, 0, e.a.z}, {e.b.x, 0, e.b.z}, {e.b.x, wingEaves, e.b.z}, {e.a.x, wingEaves, e.a.z}}}, {nx, 0, nz}, {{{0, 0}, {e.L / 3, 0}, {e.L / 3, 1}, {0, 1}}}, STONE, 0);
  }
  std::vector<Ring> holes;  // mairie-15e.ts:126
  if (fit.holes) for (const Ring& h : *fit.holes) holes.push_back(Ring(h.rbegin(), h.rend()));
  RoofSpec rs; rs.shape = "hipped"; rs.y = wingEaves; rs.height = wingRoofRise; rs.colour = SLATE;
  if (!holes.empty()) buildRoofAroundCourts(out, ring, holes, rs);
  else buildRoof(out, ring, rs);
}

namespace unp_ts {
// unesco-patios.ts:24
constexpr double COLS[3] = {27.9, -0.5, -28.9}, ROWS[2] = {19.2, -21.0};
constexpr double PA = 15, PB = 25, HEDGE_W = 1.0, HEDGE_H = 1.1, PATIO_DEPTH = 0;
constexpr double HEADING_A = -M_PI / 4;
}  // namespace unp_ts

// unesco-patios.ts:42
inline void unescoPatios(MeshBuilder& out, const Fit& fit) {
  using namespace unp_ts;
  (void)fit;
  const Rgb PAVE = hex("#9c9890"), PAVE_LT = hex("#cfcac0"), POOL = hex("#3f9fd0"), COPING = hex("#e3e0d8");
  const Rgb HEDGE = hex("#2f4a2a"), BED = hex("#4f6e34"), LEAF = hex("#5d7d3a"), TRUNK = hex("#5a4634");
  const Rgb CONC = hex("#a9a598"), WIN = hex("#6f8792");
  const double R = M_SQRT1_2;
  const double y = 0;
  const double stone = surfaceTag("concrete"), tile = surfaceTag("tile"), leaf = surfaceTag("foliage"), glass = surfaceTag("glass");
  int n = 0;
  for (double ca : COLS) for (double cb : ROWS) {
    const int i = n++;
    const double fp = i % 2 ? -1 : 1, fq = i >= 3 ? -1 : 1;
    auto W = [&](double p, double q, double h) -> V3 {
      const double a = ca + p * fp, b = cb + q * fq;
      return {(a - b) * R, h, (a + b) * R};
    };
    auto bx = [&](double p0, double p1, double q0, double q1, double y0, double y1, const Rgb& c, double tag) {  // unesco-patios.ts:56
      const V3 A = W(p0, q0, 0), B = W(p1, q0, 0), C = W(p1, q1, 0), D = W(p0, q1, 0);
      auto at = [](const V3& P, double h) -> V3 { return {P[0], h, P[2]}; };
      out.quad({{at(A, y1), at(B, y1), at(C, y1), at(D, y1)}}, {0, 1, 0}, UVQ, c, tag);
      const std::array<std::array<V3, 2>, 4> sides = {{{{A, B}}, {{B, C}}, {{C, D}}, {{D, A}}}};
      for (const auto& PQ : sides) {
        const V3& P = PQ[0]; const V3& Q = PQ[1];
        const double dx = Q[0] - P[0], dz = Q[2] - P[2], L = jsOr1(jsHypot({dx, dz}));
        const double mx = (P[0] + Q[0]) / 2 - (A[0] + C[0]) / 2, mz = (P[2] + Q[2]) / 2 - (A[2] + C[2]) / 2;
        double nx = dz / L, nz = -dx / L;
        if (nx * mx + nz * mz < 0) { nx = -nx; nz = -nz; }
        out.quad({{at(P, y0), at(Q, y0), at(Q, y1), at(P, y1)}}, {nx, 0, nz}, UVQ, shade(c, 0.9), tag);
      }
    };
    const double fl = y - PATIO_DEPTH, ha = PA / 2, hb = PB / 2;  // unesco-patios.ts:71
    bx(-ha, ha, -hb, hb, fl - 0.1, fl + 0.04, PAVE, stone);
    bx(-ha + 0.4, 0, hb - 5.5, hb - 0.4, fl + 0.04, fl + 0.08, PAVE_LT, stone);
    bx(-ha + 1.2, -1.2, -hb + 1.2, 3, fl + 0.04, fl + 0.2, COPING, stone);
    bx(-ha + 1.2, ha - 4.5, -hb + 1.2, -hb + 4.6, fl + 0.04, fl + 0.2, COPING, stone);
    bx(-ha + 1.5, -1.5, -hb + 1.5, 2.7, fl + 0.2, fl + 0.22, POOL, tile);
    bx(-ha + 1.5, ha - 4.8, -hb + 1.5, -hb + 4.3, fl + 0.2, fl + 0.22, POOL, tile);
    bx(0.4, ha - 1.0, -1.5, hb - 6.5, fl + 0.04, fl + 0.55, BED, leaf);
    const V3 T = W(ha / 2, (hb - 8) / 2, 0);
    { TopiaryOpts o; o.seed = 31 + i; o.sink = 0; topiaryStandard(out, T[0], fl + 0.55, T[2], 1.8, 1.4, LEAF, TRUNK, o); }
    bx(ha - 3.0, ha - 1.2, -hb + 1.2, -hb + 3.0, fl + 0.04, fl + 2.6, CONC, stone);
    for (double sg : {-1.0, 1.0}) {  // unesco-patios.ts:86
      const V3 L = W(sg * (ha + HEDGE_W / 2), 0, 0);
      { TopiaryOpts o; o.seed = 7 * i + sg; tp::topiaryBox(out, L[0], y, L[2], HEDGE_W, PB + 2 * HEDGE_W, HEDGE_H, HEDGE, o, HEADING_A); }
      const V3 S = W(0, sg * (hb + HEDGE_W / 2), 0);
      { TopiaryOpts o; o.seed = 7 * i + sg + 3; tp::topiaryBox(out, S[0], y, S[2], PA, HEDGE_W, HEDGE_H, HEDGE, o, HEADING_A); }
    }
    if (PATIO_DEPTH > 0) {  // unesco-patios.ts:94
      const double quads[4][4] = {{-ha, -hb, ha, -hb}, {ha, -hb, ha, hb}, {ha, hb, -ha, hb}, {-ha, hb, -ha, -hb}};
      for (const auto& qd : quads) {
        const V3 A = W(qd[0], qd[1], 0), B = W(qd[2], qd[3], 0), C = W(0, 0, 0);
        const double mx = (A[0] + B[0]) / 2 - C[0], mz = (A[2] + B[2]) / 2 - C[2], L = jsOr1(jsHypot({mx, mz}));
        const V3 nn{-mx / L, 0, -mz / L};
        const double floors = jsMax(1, jsRound(PATIO_DEPTH / 3.3));
        for (int f = 0; f < (int)floors; f++) {
          const double h0 = fl + (PATIO_DEPTH * f) / floors, h1 = fl + (PATIO_DEPTH * (f + 1)) / floors;
          out.quad({{{A[0], h0, A[2]}, {B[0], h0, B[2]}, {B[0], h0 + 0.9, B[2]}, {A[0], h0 + 0.9, A[2]}}}, nn, UVQ, CONC, stone);
          out.quad({{{A[0], h0 + 0.9, A[2]}, {B[0], h0 + 0.9, B[2]}, {B[0], h1 - 0.5, B[2]}, {A[0], h1 - 0.5, A[2]}}}, nn, UVQ, WIN, glass);
          out.quad({{{A[0], h1 - 0.5, A[2]}, {B[0], h1 - 0.5, B[2]}, {B[0], h1, B[2]}, {A[0], h1, A[2]}}}, nn, UVQ, CONC, stone);
        }
      }
    }
  }
}

inline bool aHas(const std::string& k) { return k == "mairie15e" || k == "unescoPatios"; }
inline bool aBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "mairie15e") mairie15e(out, fit);
  else if (k == "unescoPatios") unescoPatios(out, fit);
  else return false;
  return true;
}

}  // namespace lmt14
}  // namespace geo
