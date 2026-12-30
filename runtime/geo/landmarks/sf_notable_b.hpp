// landmarks/sf/districts/notable.ts — small builders (lmT13). Line-by-line; `// notable.ts:N` tags. sign() is a documented no-op (signage.hpp): omitted.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "models.hpp"
#include "sf_notable_a.hpp"
#include "sf_ec4_helpers.hpp"
#include "sf_lmt1.hpp"
#include "sf_lmt2_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_notable_b_ts {

using sf_notable_a_ts::ecInset;
using sf_notable_a_ts::sgn;
using sf_ec4_ts::walls;
using std::array;
static const array<V2, 4> UVN = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// notable.ts: the ring preamble used by several builders — fit.ring or the box, closing vertex dropped, anticlockwise.
inline Ring ringOf(const Fit& fit) {
  Ring ring = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  if (ring.size() > 3 && std::hypot(ring[0].x - ring.back().x, ring[0].z - ring.back().z) < 0.3) ring.pop_back();
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(ring.begin(), ring.end());
  return ring;
}
// the front edge: the long (> 8 m) edge whose normal z is least
inline int frontEdge(const Ring& ring) {
  int fi = 0; double fz = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    const double nz = -(b.x - a.x) / jsOr1(L);
    if (L > 8 && nz < fz) { fz = nz; fi = (int)i; }
  }
  return fi;
}
// ec4-podium.ts:59 soffit
inline void ecSoffit(MeshBuilder& out, const Ring& outer, const Ring& inner, double y, const Rgb& c, double tag) {
  for (size_t i = 0; i < outer.size(); i++) {
    const size_t j = (i + 1) % outer.size();
    const P2 a{(outer[i].x + inner[i].x) / 2, (outer[i].z + inner[i].z) / 2}, b{(outer[j].x + inner[j].x) / 2, (outer[j].z + inner[j].z) / 2};
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 0.3) continue;
    const double depth = std::hypot(outer[i].x - inner[i].x, outer[i].z - inner[i].z);
    const P2 u = sf_ec4_ts::norm(b.x - a.x, b.z - a.z);
    sf_ec4_ts::orientedBox(out, (a.x + b.x) / 2, y + 0.12, (a.z + b.z) / 2, L / 2 + depth / 2, 0.12, depth / 2 + 0.05, u.x, u.z, c, tag);
  }
}

// notable.ts:8145
inline void telephoneExchange_743_Washington(MeshBuilder& out, const Fit& fit) {
  const Rgb RED{0.6, 0.1, 0.08}, TILE{0.18, 0.42, 0.3}, WALL{0.82, 0.74, 0.58}, GOLD{0.8, 0.62, 0.22};
  const double CN = surfaceTag("stucco"), TL = surfaceTag("tile"), GL = surfaceTag("glass");
  const double hx = jsMax(4, fit.hx), hz = jsMax(4, fit.hz);
  box(out, 0, 3.6, 0, hx - 0.6, 3.6, hz - 0.6, WALL, CN);
  box(out, 0, 1.8, -hz + 0.55, hx - 1.2, 1.6, 0.05, Rgb{0.14, 0.15, 0.17}, GL);
  box(out, 0, 5.4, -hz + 0.55, hx - 1.2, 1.1, 0.05, Rgb{0.2, 0.22, 0.25}, GL);
  for (double u = -hx + 0.8; u <= hx - 0.7; u += (2 * hx - 1.6) / 4) prism(out, u, -hz + 0.4, 0, 7.2, 0.28, 8, RED, 0);
  box(out, 0, 7.4, -hz + 0.4, hx, 0.25, 0.3, GOLD, 0);
  const double tiers[3][3] = {{7.6, hx + 1.0, hz + 1.0}, {10.6, hx * 0.72, hz * 0.72}, {13.2, hx * 0.48, hz * 0.48}};
  for (int i = 0; i < 3; i++) {
    const double y = tiers[i][0], rx = tiers[i][1], rz = tiers[i][2];
    box(out, 0, y + 0.15, 0, rx, 0.15, rz, TILE, TL);
    for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) box(out, sx * rx, y + 0.45, sz * rz, 0.2, 0.3, 0.2, TILE, TL);
    if (i < 2) {
      box(out, 0, y + 1.4, 0, rx * 0.72, 1.1, rz * 0.72, i == 0 ? RED : WALL, CN);
      box(out, 0, y + 2.6, 0, rx * 0.74, 0.12, rz * 0.74, GOLD, 0);
    } else {
      prism(out, 0, 0, y + 0.3, y + 1.8, jsMax(rx, rz), 4, TILE, TL, 0.15);
      prism(out, 0, 0, y + 1.8, y + 2.6, 0.15, 6, GOLD, 0);
    }
  }
}

// notable.ts:8175
inline void sixCompanies_843_Stockton(MeshBuilder& out, const Fit& fit) {
  const Rgb CREAM{0.84, 0.8, 0.68}, TILE{0.15, 0.4, 0.32}, RED{0.62, 0.12, 0.1}, BLUE{0.2, 0.42, 0.5}, GOLD{0.8, 0.62, 0.22};
  const double ST = surfaceTag("stucco"), TL = surfaceTag("tile"), GL = surfaceTag("glass");
  const double hx = fit.hx, hz = fit.hz, TOP = 13.5, fz = -hz;
  box(out, 0, TOP / 2, 0.6, hx, TOP / 2, hz - 0.6, CREAM, ST);
  box(out, 0, 1.9, fz + 0.65, hx - 0.8, 1.7, 0.06, Rgb{0.14, 0.15, 0.17}, GL);
  const double YY[2][2] = {{4.4, 8.0}, {8.4, 11.8}};
  for (const auto& yy : YY) {
    const double y0 = yy[0], y1 = yy[1];
    box(out, 0, (y0 + y1) / 2, fz + 1.15, hx - 0.6, (y1 - y0) / 2, 0.05, Rgb{0.24, 0.22, 0.2}, GL);
    box(out, 0, y0 - 0.15, fz + 0.6, hx, 0.15, 0.6, CREAM, ST);
    box(out, 0, y0 + 0.55, fz + 0.15, hx - 0.4, 0.5, 0.05, RED, 0);
    int k = 0;
    for (double u = -hx + 0.45; u <= hx - 0.4; u += (2 * hx - 0.9) / 4, k++) box(out, u, (y0 + y1) / 2, fz + 0.2, 0.22, (y1 - y0) / 2, 0.22, (k % 2) ? BLUE : RED, 0);
  }
  box(out, 0, 12.3, fz + 0.6, hx, 0.5, 0.6, GOLD, 0);
  box(out, 0, TOP + 0.2, fz + 1.0, hx + 0.9, 0.22, 1.5, TILE, TL);
  for (double sx : {-1.0, 1.0}) box(out, sx * (hx + 0.9), TOP + 0.55, fz - 0.4, 0.2, 0.35, 0.2, TILE, TL);
  box(out, 0, TOP + 0.9, fz + 1.4, hx, 0.5, 0.9, TILE, TL);
  box(out, 0, TOP + 1.5, fz + 1.4, hx - 0.6, 0.12, 0.12, GOLD, 0);
  box(out, 0, 3.75, fz - 0.6, 2.4, 0.2, 1.0, TILE, TL);
  for (double sx : {-1.0, 1.0}) { box(out, sx * 2.6, 4.0, fz - 1.5, 0.15, 0.3, 0.15, TILE, TL); box(out, sx * 1.9, 1.8, fz - 1.3, 0.14, 1.8, 0.14, RED, 0); }
}

// bridges.ts:462
inline const Ring& CATHEDRAL_PLAZA_RING() {
  static const Ring r = {{-55.6, -64.2}, {-54.2, -72.8}, {-52.8, -81.4}, {-30.3, -77.7}, {-25.5, -107.7}, {-8.7, -105}, {-2.8, -104},
    {27.3, -99}, {33, -98.1}, {50.1, -95.2}, {45.4, -65.4}, {66, -62.2}, {64.6, -53.6}, {63.2, -44.8}, {42.6, -47.8}, {38, -19}, {19.6, -22},
    {15.6, 4.3}, {11, 35.3}, {-9.1, 31.9}, {-28.5, 28.7}, {-24, -1.7}, {-19.9, -28.3}, {-37.7, -31.1}, {-33.1, -60.2}};
  return r;
}
inline const Ring& CATHEDRAL_HOLE() {
  static const Ring r = {{-34.5, -33.3}, {35.2, -22.3}, {46.6, -92.4}, {-22.8, -103.5}};
  return r;
}

// notable.ts:8209
inline void cathedralPlaza_Geary(MeshBuilder& out, const Fit&) {
  const Rgb CON{0.72, 0.7, 0.66}, TERRA{0.66, 0.36, 0.27}, CREAM{0.9, 0.86, 0.78}, GREEN{0.24, 0.36, 0.18}, LINE{0.92, 0.9, 0.84};
  const double CN = surfaceTag("concrete"), TL = surfaceTag("tile");
  const double th = (8.6 * M_PI) / 180, cu = std::cos(th), su = std::sin(th);
  const P2 O{-4.8, 3};
  auto G = [&](double u, double v) -> P2 { return {O.x + u * cu - v * su, O.z + u * su + v * cu}; };
  const double head = std::atan2(-su, cu);
  auto gbox = [&](double u, double v, double y, double hu, double hy, double hv, const Rgb& c, double tag) {
    const P2 p = G(u, v); boxAlong(out, p.x, y, p.z, hu, hy, hv, head, c, tag);
  };
  const Ring& RING = CATHEDRAL_PLAZA_RING();
  capPolygonWithHoles(out, {RING, CATHEDRAL_HOLE()}, 0, CON, CN);
  for (size_t i = 0; i < RING.size(); i++) {
    const P2 a = RING[i], b = RING[(i + 1) % RING.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
    out.quad({{{a.x, -2.6, a.z}, {b.x, -2.6, b.z}, {b.x, 0, b.z}, {a.x, 0, a.z}}}, {nx, 0, nz}, UVN, CON, CN);
    if (!(a.z > 25 && b.z > 25)) boxAlong(out, (a.x + b.x) / 2 - nx * 0.15, 0.45, (a.z + b.z) / 2 - nz * 0.15, L / 2, 0.45, 0.15, std::atan2(nx, nz), CON, CN);
  }
  gbox(0, 2, 0.02, 15, 0.02, 26, TERRA, TL);
  for (double u = -13.5; u <= 13.6; u += 4.5) for (double v = -22; v <= 26; v += 4.5) {
    const P2 c = G(u, v); const double r = 1.25;
    const double DD[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    for (const auto& d : DD) {
      const double dx = d[0], dz = d[1];
      const double ex = c.x + (dx * cu - dz * su) * r * 0.5, ez = c.z + (dx * su + dz * cu) * r * 0.5;
      boxAlong(out, ex, 0.05, ez, r * 0.72, 0.012, 0.09, head + (dx * dz > 0 ? M_PI / 4 : -M_PI / 4), CREAM, TL);
    }
    const double D2[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (const auto& d : D2) {
      const double du = d[0], dv = d[1];
      const P2 q = G(u + du * r * 0.62, v + dv * r * 0.62);
      boxAlong(out, q.x, 0.055, q.z, du != 0 ? 0.09 : r * 0.62, 0.012, du != 0 ? r * 0.62 : 0.09, head, CREAM, TL);
    }
  }
  const double CT[2][4] = {{-58, -22, -26, 11}, {21, 59, -11, 29}};
  for (const auto& ct : CT) {
    const double u0 = ct[0], u1 = ct[1], v0 = ct[2], v1 = ct[3];
    const double uc = (u0 + u1) / 2, vc = (v0 + v1) / 2, hu = (u1 - u0) / 2, hv = (v1 - v0) / 2;
    gbox(uc, vc, -1.47, hu, 0.03, hv, TERRA, TL);
    for (double s : {-1.0, 1.0}) {
      gbox(uc, vc + s * (hv - 0.6), -1.43, hu, 0.012, 0.6, Rgb{0.6, 0.33, 0.25}, TL);
      for (double u = u0 + 2.5; u < u1 - 2; u += 2.7) gbox(u, vc + s * (hv - 3.2), -1.43, 0.06, 0.012, 2.6, LINE, 0);
    }
    gbox(uc, vc, -1.0, 3.2, 0.5, 3.2, CON, CN);
    gbox(uc, vc, -0.4, 2.9, 0.15, 2.9, GREEN, surfaceTag("foliage"));
    const double us = u0 < 0 ? -21 : 21.5, dir = u0 < 0 ? -1 : 1;
    for (int k = 0; k < 6; k++) gbox(us + dir * (0.5 + k * 0.35), (u0 < 0 ? -2 : 8), -0.13 - k * 0.25, 0.18, 0.13, 2.2, Rgb{0.93, 0.92, 0.9}, CN);
  }
}

// notable.ts:8264
inline void office_2_Bryant(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE{0.9, 0.9, 0.88}, GLZ{0.24, 0.42, 0.46}, GREY{0.55, 0.57, 0.6}, DARK{0.18, 0.2, 0.22};
  const double CN = surfaceTag("stucco"), GL = surfaceTag("glass"), MT = surfaceTag("metal");
  const Ring ring = ringOf(fit);
  const double FL = 4.4, N = 3, TOP = N * FL + 1.4;
  const int fi = frontEdge(ring);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 0.5) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, {nx, 0, nz}, UVN, c, tag);
    };
    panel(0, L, 0, TOP, 0, WHITE, CN);
    const double n = jsMax(1, jsRound(L / 4.2)), w = L / n;
    for (int f = 0; f < N; f++) {
      const double y0 = f * FL + (f == 0 ? 0.4 : 1.0), y1 = f * FL + FL - 0.5;
      for (int k = 0; k < n; k++) {
        const double u0 = k * w + 0.45, u1 = (k + 1) * w - 0.45;
        panel(u0, u1, y0, y1, 0.04, (f == 0 && (int)i == fi && k == std::floor(n / 2)) ? DARK : GLZ, GL);
        for (int j = 1; j < 3; j++) panel(u0 + ((u1 - u0) * j) / 3 - 0.04, u0 + ((u1 - u0) * j) / 3 + 0.04, y0, y1, 0.07, GREY, MT);
        boxAlong(out, a.x + tx * (u0 + u1) / 2 + nx * 0.55, y1 + 0.15, a.z + tz * (u0 + u1) / 2 + nz * 0.55, (u1 - u0) / 2 + 0.1, 0.05, 0.55, h, GREY, MT);
      }
    }
    boxAlong(out, a.x + tx * L / 2 + nx * 0.15, TOP - 0.5, a.z + tz * L / 2 + nz * 0.15, L / 2 + 0.15, 0.5, 0.15, h, WHITE, CN);
  }
  capPolygonWithHoles(out, {ring}, TOP - 0.2, Rgb{0.5, 0.5, 0.5}, CN);
  { SignSpec ss; ss.type = "flat"; ss.text = "2 BRYANT"; ss.h = 0.7; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.3, 0.32, 0.35}; ss.lit = "none"; SignPlace sp; sp.ring = ring; sp.edge = fi; sp.y = FL * 2 + 0.3; sp.along = 0.5; sign(out, ss, sp); }  // notable.ts:8303
}

// notable.ts:8589
inline void hotelKabuki_1625_Post(MeshBuilder& out, const Fit& fit) {
  const double CN = surfaceTag("concrete"), GL = surfaceTag("glass");
  const Rgb BEIGE{0.8, 0.74, 0.62}, SHADE{0.55, 0.5, 0.42}, GLZ{0.2, 0.22, 0.25};
  const Ring ring = ringOf(fit);
  const double N = 15, FL = 3.05, BASE = 4.2, TOP = BASE + (N - 1) * FL;
  const Ring core = ecInset(ring, 1.1);
  walls(out, core, 0, BASE, Rgb{0.16, 0.17, 0.18}, GL);
  walls(out, core, BASE, TOP, GLZ, GL);
  for (const P2& p : ring) box(out, p.x * 0.97, TOP / 2, p.z * 0.97, 0.45, TOP / 2, 0.45, BEIGE, CN);
  for (int f = 0; f < N; f++) {
    const double y = BASE + f * FL;
    walls(out, ring, y - 0.3, y + 0.95, BEIGE, CN);
    ecSoffit(out, ring, core, y - 0.3, SHADE, CN);
  }
  capPolygonWithHoles(out, {core}, TOP + 0.2, Rgb{0.5, 0.48, 0.45}, CN);
  const Ring eave = ecInset(ring, -1.8);
  walls(out, eave, TOP + 0.9, TOP + 1.5, BEIGE, CN);
  ecSoffit(out, eave, ring, TOP + 0.9, SHADE, CN);
  capPolygonWithHoles(out, {eave}, TOP + 1.5, Rgb{0.55, 0.53, 0.5}, CN);
  walls(out, ring, TOP, TOP + 0.9, SHADE, CN);
}

// notable.ts:8627
inline void apartments_4th_Harrison(MeshBuilder& out, const Fit& fit) {
  const double CN = surfaceTag("stucco"), GL = surfaceTag("glass"), MT = surfaceTag("metal");
  const Rgb PALE{0.84, 0.84, 0.82}, GREY{0.62, 0.64, 0.66}, GLZ{0.22, 0.25, 0.29}, RAIL{0.3, 0.32, 0.34};
  const Ring ring = ringOf(fit);
  const double FL = 3.1, G = 4.4, N = 6, TOP = G + (N - 1) * FL;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 0.3) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, {nx, 0, nz}, UVN, c, tag);
    };
    panel(0, L, 0, G, -0.05, GLZ, GL);
    panel(0, L, G, TOP, 0, i % 3 == 0 ? GREY : PALE, CN);
    if (L < 2.5) continue;
    const double n = jsMax(1, jsRound(L / 3.2)), w = L / n;
    for (int f = 0; f < N - 1; f++) {
      const double y = G + f * FL;
      for (int k = 0; k < n; k++) panel(k * w + 0.5, (k + 1) * w - 0.5, y + 0.9, y + 2.6, 0.04, GLZ, GL);
      if (L > 5) {
        boxAlong(out, a.x + tx * L / 2 + nx * 0.7, y + 0.08, a.z + tz * L / 2 + nz * 0.7, L / 2 - 0.4, 0.08, 0.7, h, PALE, CN);
        boxAlong(out, a.x + tx * L / 2 + nx * 1.38, y + 0.6, a.z + tz * L / 2 + nz * 1.38, L / 2 - 0.4, 0.45, 0.02, h, RAIL, MT);
      }
    }
    boxAlong(out, a.x + tx * L / 2 + nx * 0.1, TOP + 0.3, a.z + tz * L / 2 + nz * 0.1, L / 2 + 0.1, 0.3, 0.12, h, PALE, CN);
  }
  capPolygonWithHoles(out, {ring}, TOP, Rgb{0.5, 0.5, 0.5}, CN);
  P2 c = ring[0];
  for (const P2& p : ring) if (p.x + p.z < c.x + c.z) c = p;
  const double cx = c.x + 6, cz = c.z + 6, R = 7.5;
  prism(out, cx, cz, 0, G, R - 0.2, 20, GLZ, GL);
  prism(out, cx, cz, G, TOP + FL, R, 20, PALE, CN);
  for (int f = 0; f < N; f++) prism(out, cx, cz, G + f * FL + 0.9, G + f * FL + 2.6, R + 0.03, 20, GLZ, GL);
  for (int f = 0; f < N; f++) prism(out, cx, cz, G + f * FL - 0.1, G + f * FL + 0.12, R + 0.5, 20, PALE, CN);
  prism(out, cx, cz, TOP + FL, TOP + FL + 1.2, R + 0.3, 20, GREY, CN, R + 0.1);
}

// notable.ts:8679
inline void kongChowTemple_855_Stockton(MeshBuilder& out, const Fit& fit) {
  const Rgb BROWN{0.42, 0.3, 0.22}, GLZ{0.12, 0.13, 0.15}, CON{0.8, 0.78, 0.72}, RED{0.6, 0.14, 0.1}, TILE{0.55, 0.32, 0.18}, GOLD{0.8, 0.62, 0.22};
  const double BK = surfaceTag("tile"), GL = surfaceTag("glass"), CN = surfaceTag("concrete");
  const double hx = fit.hx, hz = fit.hz, fz = -hz, BAND = 13, TOP = 16.5;
  box(out, 0, BAND / 2, 0, hx, BAND / 2, hz, BROWN, BK);
  box(out, 0, 7.5, fz - 0.03, hx * 0.42, 5.2, 0.05, GLZ, GL);
  for (int k = -2; k <= 2; k++) box(out, (k * hx * 0.42) / 2.5, 7.5, fz - 0.07, 0.05, 5.2, 0.05, Rgb{0.3, 0.3, 0.32}, 0);
  box(out, 0, 1.6, fz - 0.03, hx - 0.6, 1.5, 0.05, Rgb{0.18, 0.19, 0.2}, GL);
  { SignSpec ss; ss.type = "flat"; ss.text = "UNITED STATES POST OFFICE"; ss.h = 0.32; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.92, 0.92, 0.9}; ss.panel = Rgb{0.12, 0.12, 0.13}; ss.lit = "none"; sign(out, ss, signPoint(0, 3.4, fz - 0.1, SIGN_PI)); }  // notable.ts:8689
  box(out, 0, BAND + 0.9, 0, hx + 0.2, 0.9, hz + 0.2, CON, CN);
  { SignSpec ss; ss.type = "flat"; ss.text = "\xE5\xBB\x9F""\xE5\x8F\xA4""\xE5\xB7\x9E""\xE5\xB2\xA1"; ss.h = 1.1; ss.face = "roman"; ss.weight = "bold"; ss.colour = Rgb{0.25, 0.22, 0.2}; ss.tracking = 0.6; ss.lit = "front"; sign(out, ss, signPoint(0, BAND + 0.9, fz - 0.3, SIGN_PI)); }  // notable.ts:8693
  box(out, 0, (BAND + 1.8 + TOP) / 2, 0.6, hx - 1.2, (TOP - BAND - 1.8) / 2, hz - 1.8, CON, CN);
  box(out, 0, BAND + 2.4, fz + 0.15, hx, 0.05, 0.05, RED, 0);
  for (double x = -hx + 0.2; x <= hx; x += 0.5) box(out, x, BAND + 2.1, fz + 0.15, 0.03, 0.3, 0.03, RED, 0);
  for (double x : {-hx + 1.4, -hx / 3, hx / 3, hx - 1.4}) box(out, x, (BAND + 1.8 + TOP) / 2, fz + 1.3, 0.18, (TOP - BAND - 1.8) / 2, 0.18, RED, 0);
  box(out, 0, TOP + 0.25, 0, hx + 0.8, 0.25, hz + 0.8, TILE, surfaceTag("tile"));
  box(out, 0, TOP - 0.25, fz - 0.6, hx + 0.6, 0.35, 0.08, CON, CN);
  for (double sx : {-1.0, 1.0}) box(out, sx * (hx + 0.8), TOP + 0.6, fz - 0.8, 0.2, 0.35, 0.2, TILE, BK);
  { SignSpec ss; ss.type = "flat"; ss.text = "KONG CHOW TEMPLE"; ss.h = 0.45; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.3, 0.3, 0.34}; ss.lit = "none"; sign(out, ss, signPoint(0, TOP - 0.25, fz - 0.7, SIGN_PI)); }  // notable.ts:8704
  box(out, -hx + 1.2, TOP - 1.3, fz + 1.15, 0.6, 0.6, 0.05, GLZ, GL);
  box(out, hx - 0.8, 8, fz - 0.4, 0.5, 3.5, 0.1, Rgb{0.42, 0.18, 0.12}, 0);
  box(out, hx - 0.8, 8, fz - 0.52, 0.3, 3.0, 0.02, GOLD, 0);
}

// ---- Uber HQ (notable.ts:8294-8580) ----
inline const Rgb UB_GLASS{0.16, 0.22, 0.32}, UB_PANE{0.25, 0.33, 0.46}, UB_MULL{0.3, 0.33, 0.37}, UB_BRONZE{0.27, 0.19, 0.13}, UB_WOOD{0.62, 0.4, 0.24}, UB_GROUND{0.12, 0.13, 0.15}, UB_ROOF{0.46, 0.47, 0.48};
inline Ring pts(std::initializer_list<array<double, 2>> l) { Ring r; for (auto& p : l) r.push_back({p[0], p[1]}); return r; }
inline const Ring& UB1_OUTLINE() { static const Ring r = pts({{-38.8, 15.2}, {-36.5, -14.2}, {-21.9, -13.1}, {-18.6, -12.9}, {-17.5, -12.8}, {-14.2, -12.5}, {22.8, -9.6}, {36.8, -8.6}, {36.8, -7.5}, {34.6, 20.4}, {34.5, 20.9}, {20.5, 19.8}}); return r; }
inline const Ring& UB1_TOWER() { static const Ring r = pts({{-38.8, 15.2}, {-36.5, -14.2}, {22.8, -9.6}, {20.5, 19.8}}); return r; }
inline const Ring& UB1_PAVILION() { static const Ring r = pts({{20.5, 19.8}, {22.8, -9.6}, {36.8, -8.6}, {34.55, 20.6}}); return r; }
inline const Ring& UB2_OUTLINE() { static const Ring r = pts({{-19.9, 17.0}, {-13.9, -65.6}, {31.0, -62.5}, {24.9, 20.4}, {13.3, 19.5}, {9.9, 19.3}, {-10.9, 17.7}, {-14.4, 17.4}}); return r; }
inline const Ring& UB2_BLOCK() { static const Ring r = pts({{-19.9, 17.0}, {-13.9, -65.6}, {31.0, -62.5}, {24.9, 20.4}}); return r; }
struct UbBridge { P2 a, b; double hw, y0, y1; };
inline const std::vector<UbBridge>& UB_BRIDGES() {
  static const std::vector<UbBridge> v = {{{-12.7, 17.5}, {-5.2, 39.7}, 1.75, 13.8, 18.2}, {{11.55, 19.4}, {-0.8, 40.1}, 1.7, 22.6, 26.9}};
  return v;
}
struct Place { double c, s, tx, tz, res; };
inline P2 centroid(const Ring& r) {
  double a = 0, x = 0, z = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; const double k = p.x * q.z - q.x * p.z; a += k; x += (p.x + q.x) * k; z += (p.z + q.z) * k; }
  return {x / (3 * a), z / (3 * a)};
}
// notable.ts:8370
inline Place uberPlace(const Ring& plan, const std::optional<Ring>& ring, double front) {
  const double th0 = ((front + 180) * M_PI) / 180;
  const P2 ca = centroid(plan);
  if (!ring || ring->size() < 3) {
    const double c = std::cos(th0), s = std::sin(th0);
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const P2& p : plan) { const double X = p.x * c - p.z * s, Z = p.x * s + p.z * c; x0 = std::min(x0, X); x1 = std::max(x1, X); z0 = std::min(z0, Z); z1 = std::max(z1, Z); }
    return {c, s, -(x1 + x0) / 2, -(z1 + z0) / 2, -1};
  }
  const P2 cb = centroid(*ring);
  Place best{1, 0, 0, 0, INFINITY};
  for (double d = -45; d <= 45; d += 0.25) {
    const double th = th0 + (d * M_PI) / 180, c = std::cos(th), s = std::sin(th);
    const double tx = cb.x - (ca.x * c - ca.z * s), tz = cb.z - (ca.x * s + ca.z * c);
    Ring T;
    for (const P2& p : plan) T.push_back({p.x * c - p.z * s + tx, p.x * s + p.z * c + tz});
    double e = 0;
    for (const P2& v : *ring) {
      double dm = INFINITY;
      for (size_t i = 0; i < T.size(); i++) {
        const P2 p = T[i], q = T[(i + 1) % T.size()];
        const double dx = q.x - p.x, dz = q.z - p.z;
        const double dd = dx * dx + dz * dz;
        const double t = std::max(0.0, std::min(1.0, ((v.x - p.x) * dx + (v.z - p.z) * dz) / jsOr1(dd)));
        dm = std::min(dm, std::hypot(v.x - p.x - dx * t, v.z - p.z - dz * t));
      }
      e += dm * dm;
    }
    const double res = std::sqrt(e / ring->size());
    if (res < best.res) best = {c, s, tx, tz, res};
  }
  return best;
}
// notable.ts:8402
inline Ring uberCcw(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  Ring o = r; if (a < 0) std::reverse(o.begin(), o.end());
  return o;
}
// notable.ts:8409
inline Ring uberOffset(const Ring& r, double d) {
  const size_t n = r.size(); Ring o;
  for (size_t i = 0; i < n; i++) {
    const P2 p = r[i], a = r[(i + n - 1) % n], b = r[(i + 1) % n];
    const double l1 = std::hypot(p.x - a.x, p.z - a.z), l2 = std::hypot(b.x - p.x, b.z - p.z);
    const P2 n1{(p.z - a.z) / l1, -(p.x - a.x) / l1}, n2{(b.z - p.z) / l2, -(b.x - p.x) / l2};
    const double mx = n1.x + n2.x, mz = n1.z + n2.z, k = jsOr1(mx * n1.x + mz * n1.z);
    o.push_back({p.x + (mx / k) * d, p.z + (mz / k) * d});
  }
  return o;
}
// notable.ts:8421
inline void uberWalls(MeshBuilder& m, const Ring& r, double y0, double y1, const Rgb& c, double tag, bool inward = false) {
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 0.05) continue;
    const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L, sg = inward ? -1 : 1;
    m.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, {nx * sg, 0, nz * sg}, array<V2, 4>{{{0, 0}, {L / 4, 0}, {L / 4, (y1 - y0) / 4}, {0, (y1 - y0) / 4}}}, c, tag);
  }
}
// notable.ts:8432
inline double uberHash(double a, double b, double c) {
  const double v = jsSin(a * 127.1 + b * 311.7 + c * 74.7) * 43758.5453;
  return v - std::floor(v);
}
// notable.ts:8443
inline void uberSkin(MeshBuilder& m, const Ring& ring, double g, double top, double fl, double rec, double paneRate, double seed) {
  const double UB_GL = surfaceTag("glass"), UB_MT = surfaceTag("metal"), UB_WD = surfaceTag("metal");
  const Ring inner = uberOffset(ring, -rec);
  const size_t n = ring.size();
  auto rev = [](Ring r) { std::reverse(r.begin(), r.end()); return r; };
  uberWalls(m, inner, 0, g, UB_GROUND, UB_GL);
  capPolygonWithHoles(m, {ring, rev(inner)}, g, UB_WOOD, UB_WD);
  for (size_t i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n], ia = inner[i], ib = inner[(i + 1) % n];
    m.quad({{{a.x, g - 0.02, a.z}, {b.x, g - 0.02, b.z}, {ib.x, g - 0.02, ib.z}, {ia.x, g - 0.02, ia.z}}}, {0, -1, 0}, UVN, UB_WOOD, UB_WD);
  }
  const Ring can = uberOffset(ring, 1.2);
  uberWalls(m, can, g - 0.25, g + 0.75, UB_WOOD, UB_WD);
  capPolygonWithHoles(m, {can, rev(ring)}, g + 0.75, UB_MULL, UB_MT);
  for (size_t i = 0; i < n; i++) {
    const P2 a = can[i], b = can[(i + 1) % n], ia = ring[i], ib = ring[(i + 1) % n];
    m.quad({{{a.x, g - 0.25, a.z}, {b.x, g - 0.25, b.z}, {ib.x, g - 0.25, ib.z}, {ia.x, g - 0.25, ia.z}}}, {0, -1, 0}, UVN, UB_WOOD, UB_WD);
  }
  uberWalls(m, ring, g + 0.75, top + 1.1, UB_GLASS, UB_GL);
  uberWalls(m, uberOffset(ring, -0.3), top, top + 1.1, UB_ROOF, UB_MT, true);
  capPolygonWithHoles(m, {ring, rev(uberOffset(ring, -0.3))}, top + 1.1, UB_MULL, UB_MT);
  capPolygonWithHoles(m, {uberOffset(ring, -0.3)}, top, UB_ROOF, UB_MT);
  const double floors = jsRound((top - g) / fl);
  const double fh = (top - g) / floors;
  for (size_t i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 2) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    const double bays = jsMax(1, jsRound(L / 1.5)), w = L / bays;
    for (int k = 1; k < bays; k++) {
      const double u = k * w;
      m.quad({{P(u - 0.05, g + 0.75, 0.06), P(u + 0.05, g + 0.75, 0.06), P(u + 0.05, top + 1.1, 0.06), P(u - 0.05, top + 1.1, 0.06)}}, {nx, 0, nz}, UVN, UB_MULL, UB_MT);
    }
    for (int f = 1; f <= floors; f++) {
      const double y = g + f * fh;
      m.quad({{P(0, y - 0.14, 0.07), P(L, y - 0.14, 0.07), P(L, y + 0.14, 0.07), P(0, y + 0.14, 0.07)}}, {nx, 0, nz}, UVN, UB_MULL, UB_MT);
    }
    for (int f = 0; f < floors; f++) {
      for (int k = 1; k < bays - 1; k++) {
        const double diag = std::fmod(std::fmod((double)k - 2 * f + seed * 5 + (double)i * 3, 9.0) + 9, 9.0);
        const bool hit = diag < 2 ? uberHash((double)i + seed, k, f) < paneRate * 3.2 : uberHash(k, f, (double)i + seed) < paneRate * 0.25;
        if (!hit) continue;
        const double u0 = k * w + 0.06, u1 = (k + 1) * w - 0.06;
        const double yb = g + 0.75 + f * fh + 0.25, yt = g + 0.75 + (f + 1) * fh - 0.35, d = 0.55;
        const double hh = yt - yb, nl = std::hypot(hh, d);
        m.quad({{P(u0, yb, d), P(u1, yb, d), P(u1, yt, 0.02), P(u0, yt, 0.02)}}, {nx * hh / nl, d / nl, nz * hh / nl}, UVN, UB_PANE, UB_GL);
        m.quad({{P(u0, yb, 0.02), P(u1, yb, 0.02), P(u1, yb, d), P(u0, yb, d)}}, {0, -1, 0}, UVN, UB_GROUND, UB_MT);
        m.quad({{P(u0, yb, 0.02), P(u0, yb, d), P(u0, yt, 0.02), P(u0, yt, 0.02)}}, {-tx, 0, -tz}, UVN, UB_BRONZE, UB_MT);
        m.quad({{P(u1, yb, d), P(u1, yb, 0.02), P(u1, yt, 0.02), P(u1, yt, 0.02)}}, {tx, 0, tz}, UVN, UB_BRONZE, UB_MT);
      }
    }
  }
}
// notable.ts:8505 (emanuElCopy, :132)
inline void uberCopy(MeshBuilder& out, const MeshBuilder& m, const Place& pl) {
  const size_t base = out.positions.size() / 3;
  for (size_t i = 0; i < m.positions.size(); i += 3) {
    const double x = m.positions[i], z = m.positions[i + 2];
    out.positions.push_back(x * pl.c - z * pl.s + pl.tx); out.positions.push_back(m.positions[i + 1]); out.positions.push_back(x * pl.s + z * pl.c + pl.tz);
    const double nx = m.normals[i], nz = m.normals[i + 2];
    out.normals.push_back(nx * pl.c - nz * pl.s); out.normals.push_back(m.normals[i + 1]); out.normals.push_back(nx * pl.s + nz * pl.c);
  }
  out.uvs.insert(out.uvs.end(), m.uvs.begin(), m.uvs.end());
  out.colors.insert(out.colors.end(), m.colors.begin(), m.colors.end());
  for (uint32_t idx : m.indices) out.indices.push_back((uint32_t)base + idx);
}
// notable.ts:8516
inline void uberHQ1_1455_3rd(MeshBuilder& out, const Fit& fit) {
  const double UB_GL = surfaceTag("glass"), UB_MT = surfaceTag("metal"), UB_WD = surfaceTag("metal");
  MeshBuilder m;
  const double h = fit.height != 0 ? fit.height : 53.7;
  const double TOP = jsMax(48, jsMin(56, h)), G = 5.6;
  const Ring tower = uberCcw(UB1_TOWER()), pav = uberCcw(UB1_PAVILION());
  uberSkin(m, tower, G, TOP - 1.1, 4.35, 1.6, 0.05, 1);
  const Ring pen = uberOffset(tower, -7);
  uberWalls(m, pen, TOP - 1.1, TOP + 3, UB_MULL, UB_MT);
  capPolygonWithHoles(m, {pen}, TOP + 3, UB_ROOF, UB_MT);
  uberWalls(m, pav, 0, 4.4, UB_GLASS, UB_GL);
  uberWalls(m, uberOffset(pav, 0.1), 4.4, 5.1, UB_WOOD, UB_WD);
  capPolygonWithHoles(m, {uberOffset(pav, 0.1)}, 5.1, UB_ROOF, UB_MT);
  uberCopy(out, m, uberPlace(UB1_OUTLINE(), fit.ring, 265));
}
// notable.ts:8540
inline void uberHQ2_1515_3rd(MeshBuilder& out, const Fit& fit) {
  const double UB_MT = surfaceTag("metal");
  MeshBuilder m;
  const double h = fit.height != 0 ? fit.height : 31.9;
  const double TOP = jsMax(28, jsMin(34, h)), G = 5.4;
  const Ring blk = uberCcw(UB2_BLOCK());
  uberSkin(m, blk, G, TOP - 1.1, 4.35, 1.5, 0.12, 2);
  const size_t nb = blk.size();
  for (size_t i = 0; i < nb; i++) {
    const P2 p = blk[i], q = blk[(i + 1) % nb], o = blk[(i + nb - 1) % nb];
    const double L1 = std::hypot(q.x - p.x, q.z - p.z), L0 = std::hypot(p.x - o.x, p.z - o.z);
    const P2 t1{(q.x - p.x) / L1, (q.z - p.z) / L1}, t0{(p.x - o.x) / L0, (p.z - o.z) / L0};
    const Ring pier = uberCcw(Ring{{p.x - t0.x * 1.4, p.z - t0.z * 1.4}, {p.x, p.z}, {p.x + t1.x * 1.4, p.z + t1.z * 1.4}});
    const Ring fat = uberOffset(pier, 0.25);
    uberWalls(m, fat, G - 0.1, TOP + 0.3, UB_BRONZE, UB_MT);
    capPolygonWithHoles(m, {fat}, TOP + 0.3, UB_BRONZE, UB_MT);
  }
  for (size_t i = 0; i < nb; i++) {
    const P2 a = blk[i], b = blk[(i + 1) % nb];
    const double L = std::hypot(b.x - a.x, b.z - a.z), n = jsMax(1, jsRound(L / 9));
    const double hd = std::atan2(b.z - a.z, -(b.x - a.x)), nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
    for (int k = 1; k < n; k++) {
      const double u = (k * L) / n;
      boxAlong(m, a.x + ((b.x - a.x) * u) / L + nx * 0.2, (G + TOP) / 2, a.z + ((b.z - a.z) * u) / L + nz * 0.2, 0.22, (TOP - G) / 2, 0.22, hd, UB_BRONZE, UB_MT);
    }
  }
  uberWalls(m, uberOffset(blk, 0.3), TOP - 1.4, TOP + 0.3, UB_BRONZE, UB_MT);
  { Ring r2 = uberOffset(blk, -0.3); std::reverse(r2.begin(), r2.end()); capPolygonWithHoles(m, {uberOffset(blk, 0.3), r2}, TOP + 0.3, UB_BRONZE, UB_MT); }
  const Ring pen = uberOffset(blk, -13);
  uberWalls(m, pen, TOP - 1.1, TOP + 2.6, UB_MULL, UB_MT);
  capPolygonWithHoles(m, {pen}, TOP + 2.6, UB_ROOF, UB_MT);
  for (const UbBridge& br : UB_BRIDGES()) {
    const double dx = br.b.x - br.a.x, dz = br.b.z - br.a.z, L = std::hypot(dx, dz), ux = dx / L, uz = dz / L;
    const double cx = (br.a.x + br.b.x) / 2, cz = (br.a.z + br.b.z) / 2, h2 = std::atan2(ux, uz), hl = L / 2 + 1;
    boxAlong(m, cx, (br.y0 + br.y1) / 2, cz, br.hw - 0.05, (br.y1 - br.y0) / 2 - 0.35, hl, h2, UB_PANE, surfaceTag("glass"));
    boxAlong(m, cx, br.y0 + 0.2, cz, br.hw + 0.1, 0.2, hl, h2, UB_BRONZE, UB_MT);
    boxAlong(m, cx, br.y1 - 0.2, cz, br.hw + 0.1, 0.2, hl, h2, UB_BRONZE, UB_MT);
    for (double s = -L / 2 + 1.5; s < L / 2 - 1; s += 3) boxAlong(m, cx + ux * s, (br.y0 + br.y1) / 2, cz + uz * s, br.hw + 0.06, (br.y1 - br.y0) / 2 - 0.3, 0.08, h2, UB_MULL, UB_MT);
  }
  uberCopy(out, m, uberPlace(UB2_OUTLINE(), fit.ring, 265));
}

// notable.ts:8731
inline void oceanClimateCenter_CrissyField(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE{0.93, 0.93, 0.9}, RED{0.5, 0.17, 0.13}, DARK{0.15, 0.17, 0.2}, BRICK{0.45, 0.25, 0.18};
  const double CB = surfaceTag("clapboard"), TL = surfaceTag("tile"), GL = surfaceTag("glass");
  const double hx = jsMax(4, fit.hx), hz = jsMax(4, fit.hz), E = 5.6;
  box(out, 0, E / 2, 0, hx, E / 2, hz, WHITE, CB);
  const double YY[2][2] = {{0.9, 2.4}, {3.4, 4.9}};
  for (const auto& yy : YY) {
    const double y0 = yy[0], y1 = yy[1];
    for (double u = -hx + 1.6; u < hx - 1; u += 2.4) for (double s : {-1.0, 1.0}) box(out, u, (y0 + y1) / 2, s * (hz + 0.02), 0.45, (y1 - y0) / 2, 0.04, DARK, GL);
    for (double u = -hz + 1.6; u < hz - 1; u += 2.4) for (double s : {-1.0, 1.0}) box(out, s * (hx + 0.02), (y0 + y1) / 2, u, 0.04, (y1 - y0) / 2, 0.45, DARK, GL);
  }
  const double Ky = E + 2.8, Kz = hz - 1.0, Ry = E + 4.4;
  for (double s : {-1.0, 1.0}) {
    out.quad({{{-hx - 0.3, E - 0.1, s * (hz + 0.35)}, {hx + 0.3, E - 0.1, s * (hz + 0.35)}, {hx + 0.3, Ky, s * Kz}, {-hx - 0.3, Ky, s * Kz}}}, {0, 0.35, s}, UVN, RED, TL);
    out.quad({{{-hx - 0.3, Ky, s * Kz}, {hx + 0.3, Ky, s * Kz}, {hx + 0.3, Ry, 0}, {-hx - 0.3, Ry, 0}}}, {0, 1, s * 0.25}, UVN, RED, TL);
    const double gx = s * (hx + 0.02);
    out.quad({{{gx, E, -hz}, {gx, E, hz}, {gx, Ky, Kz}, {gx, Ky, -Kz}}}, {s, 0, 0}, UVN, WHITE, CB);
    out.quad({{{gx, Ky, -Kz}, {gx, Ky, Kz}, {gx, Ry, 0}, {gx, Ry, 0}}}, {s, 0, 0}, UVN, WHITE, CB);
    box(out, s * (hx + 0.03), E + 2.0, 0, 0.04, 0.6, 0.45, DARK, GL);
    for (double u : {-hx * 0.45, hx * 0.45}) {
      box(out, u, E + 1.6, s * (hz - 0.2), 0.9, 0.9, 0.6, WHITE, CB);
      box(out, u, E + 2.6, s * (hz - 0.2), 1.05, 0.12, 0.75, RED, TL);
      box(out, u, E + 1.6, s * (hz + 0.42), 0.5, 0.55, 0.03, DARK, GL);
    }
  }
  box(out, 0, Ry + 0.8, 0, 0.9, 0.8, 0.9, WHITE, CB);
  for (double s : {-1.0, 1.0}) box(out, 0, Ry + 0.8, s * 0.92, 0.6, 0.45, 0.03, DARK, GL);
  prism(out, 0, 0, Ry + 1.6, Ry + 2.5, 1.3, 4, RED, TL, 0.1);
  for (double x : {-hx * 0.7, hx * 0.7}) box(out, x, Ry + 0.4, 0, 0.35, 1.2, 0.35, BRICK, surfaceTag("brick"));
  box(out, 0, 2.7, -hz - 1.3, hx * 0.5, 0.12, 1.4, RED, TL);
  for (double x : {-hx * 0.45, hx * 0.45}) box(out, x, 1.3, -hz - 2.5, 0.1, 1.3, 0.1, WHITE, CB);
}

// notable.ts:8824
inline void metroTheatre_2055_Union(MeshBuilder& out, const Fit& fit) {
  const Rgb TAN{0.74, 0.68, 0.56}, DK{0.2, 0.2, 0.22}, GLZ{0.18, 0.22, 0.26};
  const double ST = surfaceTag("stucco"), GL = surfaceTag("glass");
  const double hx = fit.hx, hz = fit.hz, H = 12, fz = -hz;
  box(out, 0, H / 2, 0, hx, H / 2, hz, TAN, ST);
  box(out, 0, H + 0.4, fz + 0.4, hx, 0.4, 0.4, TAN, ST);
  box(out, 0, 2.1, fz - 0.03, hx - 0.5, 1.8, 0.05, DK, GL);
  box(out, 0, 4.3, fz - 0.15, hx, 0.25, 0.2, Rgb{0.6, 0.55, 0.45}, ST);
  for (double x = -hx + 0.4; x <= hx; x += (2 * hx - 0.8) / 5) box(out, x, H / 2 + 2, fz - 0.12, 0.35, H / 2 - 2, 0.12, Rgb{0.8, 0.74, 0.62}, ST);
  for (double y : {6.2, 9.4}) for (double x = -hx + 2.2; x < hx - 1.5; x += (2 * hx - 4.4) / 4) {
    if (std::fabs(x) < 3) continue;
    for (double d : {-0.55, 0.55}) box(out, x + d, y, fz - 0.03, 0.45, 0.9, 0.05, GLZ, GL);
  }
  lmt1::MarqueeOpts mo; mo.body = Rgb{0.12, 0.12, 0.14}; mo.band = Rgb{0.95, 0.93, 0.86}; mo.letters = Rgb{0.12, 0.12, 0.14}; mo.heading = M_PI;
  lmt1::marquee(out, 0, 4.6, fz, 7, 1.6, "METRO", mo);
  lmt2::BladeOpts bo; bo.body = Rgb{0.14, 0.14, 0.16}; bo.letters = Rgb{0.95, 0.75, 0.3}; bo.width = 1.3; bo.out = 1.0; bo.heading = M_PI;
  lmt2::bladeSign(out, 0, H + 4, fz, 6.5, "METRO", bo);
}

// notable.ts:8848
inline void lightHouse_651_Dolores(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE{0.9, 0.89, 0.85}, SHADE{0.74, 0.73, 0.7}, DOME{0.5, 0.5, 0.5}, DARK{0.18, 0.18, 0.2};
  const double ST = surfaceTag("stucco"), GL = surfaceTag("glass");
  const double hx = fit.hx, hz = fit.hz, H = 11, fz = -hz;
  box(out, 0, H / 2, 0, hx, H / 2, hz, WHITE, ST);
  box(out, 0, H + 0.45, 0, hx + 0.5, 0.45, hz + 0.5, WHITE, ST);
  box(out, 0, H - 0.8, fz - 0.06, hx, 0.6, 0.06, SHADE, ST);
  { SignSpec ss; ss.type = "flat"; ss.text = "THE LIGHT HOUSE"; ss.h = 0.5; ss.face = "roman"; ss.colour = Rgb{0.45, 0.44, 0.42}; ss.tracking = 0.25; ss.lit = "none"; sign(out, ss, signPoint(0, H - 0.8, fz - 0.14, SIGN_PI)); }  // notable.ts:8855
  const double bw = jsMin(5, hx * 0.45);
  box(out, 0, (H - 1.4) / 2, fz - 0.8, bw, (H - 1.4) / 2, 0.8, WHITE, ST);
  for (double s : {-1.0, 1.0}) prism(out, s * bw * 0.62, fz - 1.75, 1.6, H - 1.6, 0.4, 12, WHITE, ST);
  box(out, 0, 4.0, fz - 1.62, bw * 0.38, 2.4, 0.05, DARK, GL);
  for (int k = 0; k < 6; k++) box(out, 0, 1.4 - 0.25 * k - 0.12, fz - 1.9 - 0.4 * k, bw + 0.3, 0.12 + 0.25 * k / 2, 0.2, SHADE, ST);
  for (double s : {-1.0, 1.0}) for (double z = -hz + 2; z < hz - 1; z += 3.2) {
    box(out, s * (hx + 0.1), H / 2, z, 0.12, H / 2 - 0.3, 0.35, SHADE, ST);
    box(out, s * (hx + 0.03), 5.5, z + 1.6, 0.05, 2.6, 0.6, DARK, GL);
  }
  for (int k = 0; k < 6; k++) {
    const double t = k / 6.0, t1 = (k + 1) / 6.0, R = jsMin(hx, hz) * 0.7;
    prism(out, 0, hz * 0.15, H + 0.9 + std::sin(t * M_PI / 2) * R * 0.5, H + 0.9 + std::sin(t1 * M_PI / 2) * R * 0.5,
          R * std::cos(t * M_PI / 2) + 0.3, 16, DOME, surfaceTag("metal"), R * std::cos(t1 * M_PI / 2) + 0.3);
  }
}

// notable.ts:8882
inline void kearnyTopPlanters(MeshBuilder& out, const Fit&) {
  const Rgb CON{0.7, 0.68, 0.64}, GREEN{0.24, 0.38, 0.18}, STEEL{0.22, 0.24, 0.26};
  const double CN = surfaceTag("concrete");
  for (double x : {-2.9, 0.0, 2.9}) {
    box(out, x, 0.4, 0, 0.75, 0.4, 0.75, CON, CN);
    box(out, x, 1.0, 0, 0.6, 0.3, 0.6, GREEN, surfaceTag("foliage"));
  }
  const double XX[2][2] = {{-3.65, -2.15}, {2.15, 3.65}};
  for (const auto& xx : XX) {
    const double x0 = xx[0], x1 = xx[1];
    box(out, (x0 + x1) / 2, 0.95, 0.9, (x1 - x0) / 2, 0.03, 0.03, STEEL, 0);
    for (double x : {x0, x1}) box(out, x, 0.5, 0.9, 0.03, 0.5, 0.03, STEEL, 0);
  }
}

// notable.ts:8900
inline void coastGuardStation_CrissyField(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE{0.92, 0.92, 0.9}, RED{0.5, 0.18, 0.14}, DARK{0.15, 0.17, 0.2};
  const double CB = surfaceTag("clapboard"), TL = surfaceTag("tile"), GL = surfaceTag("glass");
  const double hx = jsMax(4, jsMin(fit.hx, 11)), hz = jsMax(4, jsMin(fit.hz, 8)), E = 6.8;
  box(out, 0, E / 2, 0, hx, E / 2, hz, WHITE, CB);
  const double YY[2][2] = {{0.9, 2.5}, {4.0, 5.8}};
  for (const auto& yy : YY) {
    const double y0 = yy[0], y1 = yy[1];
    for (double u = -hx + 1.2; u < hx - 0.8; u += 2.2) for (double sd : {-1.0, 1.0}) box(out, u, (y0 + y1) / 2, sd * (hz + 0.02), 0.45, (y1 - y0) / 2, 0.04, DARK, GL);
    for (double u = -hz + 1.2; u < hz - 0.8; u += 2.2) for (double sd : {-1.0, 1.0}) box(out, sd * (hx + 0.02), (y0 + y1) / 2, u, 0.04, (y1 - y0) / 2, 0.45, DARK, GL);
  }
  {
    const double Y = E, ex = hx + 0.5, ez = hz + 0.5, rise = jsMin(hx, hz) * 0.5;
    const double r = std::fabs(ex - ez); const bool alongX = ex >= ez;
    const V3 A = alongX ? V3{-r, Y + rise, 0} : V3{0, Y + rise, -r}, B = alongX ? V3{r, Y + rise, 0} : V3{0, Y + rise, r};
    auto c = [&](double x, double z) { return V3{x, Y, z}; };
    if (alongX) {
      out.quad({c(-ex, -ez), c(ex, -ez), B, A}, V3{0, ez, -rise}, UVN, RED, TL); out.quad({c(ex, ez), c(-ex, ez), A, B}, V3{0, ez, rise}, UVN, RED, TL);
      out.quad({c(ex, -ez), c(ex, ez), B, B}, V3{rise, ex, 0}, UVN, RED, TL); out.quad({c(-ex, ez), c(-ex, -ez), A, A}, V3{-rise, ex, 0}, UVN, RED, TL);
    } else {
      out.quad({c(ex, -ez), c(ex, ez), B, A}, V3{rise, ex, 0}, UVN, RED, TL); out.quad({c(-ex, ez), c(-ex, -ez), A, B}, V3{-rise, ex, 0}, UVN, RED, TL);
      out.quad({c(-ex, -ez), c(ex, -ez), A, A}, V3{0, ez, -rise}, UVN, RED, TL); out.quad({c(ex, ez), c(-ex, ez), B, B}, V3{0, ez, rise}, UVN, RED, TL);
    }
  }
  const double ry = E + jsMin(hx, hz) * 0.5;
  box(out, 0, ry + 0.6, 0, 1.4, 0.9, 1.4, WHITE, CB);
  for (double sd : {-1.0, 1.0}) { box(out, 0, ry + 0.8, sd * 1.42, 1.1, 0.45, 0.02, DARK, GL); box(out, sd * 1.42, ry + 0.8, 0, 0.02, 0.45, 1.1, DARK, GL); }
  box(out, 0, ry + 1.6, 0, 1.7, 0.12, 1.7, RED, TL);
  box(out, 0, 3.0, -hz - 1.3, hx * 0.8, 0.12, 1.4, RED, TL);
  for (double x = -hx * 0.8 + 0.2; x <= hx * 0.8; x += hx * 0.4) box(out, x, 1.5, -hz - 2.6, 0.1, 1.5, 0.1, WHITE, CB);
}

// notable.ts:8937
inline void torpedoAssembly_YBI(MeshBuilder& out, const Fit& fit) {
  const Rgb BRICK{0.36, 0.22, 0.17}, ROOF{0.34, 0.33, 0.33}, DOOR{0.55, 0.52, 0.47};
  const double BK = surfaceTag("brick"), TL = surfaceTag("metal");
  const bool alongX = fit.hx >= fit.hz;
  const double L = alongX ? fit.hx : fit.hz, W = alongX ? fit.hz : fit.hx, E = 6.5, R = W * 0.42;
  auto P = [&](double u, double y, double v) -> V3 { return alongX ? V3{u, y, v} : V3{v, y, u}; };
  if (alongX) box(out, 0, E / 2, 0, L, E / 2, W, BRICK, BK); else box(out, 0, E / 2, 0, W, E / 2, L, BRICK, BK);
  for (double s : {-1.0, 1.0}) {
    out.quad({{P(-L - 0.3, E, s * (W + 0.4)), P(L + 0.3, E, s * (W + 0.4)), P(L + 0.3, E + R, 0), P(-L - 0.3, E + R, 0)}}, alongX ? V3{0, W, s * R} : V3{s * R, W, 0}, UVN, ROOF, TL);
    const double u = s * (L + 0.02);
    out.quad({{P(u, E, -W), P(u, E, W), P(u, E + R, 0), P(u, E + R, 0)}}, alongX ? V3{s, 0, 0} : V3{0, 0, s}, UVN, BRICK, BK);
    auto opening = [&](double v, double y0, double h, double w) {
      const V3 c = P(u + s * 0.03, y0 + h / 2, v);
      if (alongX) box(out, c[0], c[1], c[2], 0.04, h / 2, w / 2, DOOR, 0); else box(out, c[0], c[1], c[2], w / 2, h / 2, 0.04, DOOR, 0);
      const V3 t = P(u + s * 0.03, y0 + h + w * 0.22, v);
      if (alongX) box(out, t[0], t[1], t[2], 0.04, w * 0.22, w * 0.36, DOOR, 0); else box(out, t[0], t[1], t[2], w * 0.36, w * 0.22, 0.04, DOOR, 0);
    };
    opening(0, 0, 4.2, 3.4);
    opening(-W * 0.6, 1.2, 2.8, 1.6);
    opening(W * 0.6, 1.2, 2.8, 1.6);
    opening(0, E + 0.3, 0.6, 2.2);
  }
  for (double s : {-1.0, 1.0}) for (double u = -L + 3; u < L - 2; u += 4.5) {
    const V3 c = P(u, 3.2, s * (W + 0.03));
    if (alongX) box(out, c[0], c[1], c[2], 0.8, 1.4, 0.04, DOOR, 0); else box(out, c[0], c[1], c[2], 0.04, 1.4, 0.8, DOOR, 0);
  }
}

// notable.ts:8974
inline void chinatownYWCA_965_Clay(MeshBuilder& out, const Fit& fit) {
  const Rgb BRICK{0.31, 0.16, 0.12}, TILE{0.25, 0.4, 0.33}, STONE{0.65, 0.6, 0.52}, DARK{0.16, 0.17, 0.19};
  const double BK = surfaceTag("brick"), TL = surfaceTag("tile"), GL = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  const double H = 8.5;
  walls(out, ring, 0, H, BRICK, BK);
  capPolygonWithHoles(out, {ring}, H, Rgb{0.4, 0.38, 0.36}, surfaceTag("concrete"));
  walls(out, ecInset(ring, -0.25), H, H + 0.45, TILE, TL);
  const int fi = frontEdge(ring);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 4) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, h = std::atan2(nx, nz);
    const double n = std::floor(L / 3.4);
    for (int k = 0; k < n; k++) {
      const double u = (k + 0.5) * (L / n);
      if ((int)i == fi && std::fabs(u - L * 0.55) < 2.4) continue;
      for (double y : {2.2, 5.9}) boxAlong(out, a.x + tx * u + nx * 0.04, y, a.z + tz * u + nz * 0.04, 0.6, 0.9, 0.04, h, DARK, GL);
    }
    if ((int)i == fi) {
      const double u = L * 0.55, cx = a.x + tx * u, cz = a.z + tz * u;
      boxAlong(out, cx + nx * 0.06, 2.2, cz + nz * 0.06, 1.7, 2.2, 0.08, h, STONE, surfaceTag("ashlar"));
      boxAlong(out, cx + nx * 0.12, 1.6, cz + nz * 0.12, 1.0, 1.6, 0.05, h, Rgb{0.22, 0.24, 0.2}, 0);
      boxAlong(out, cx + nx * 0.12, 3.6, cz + nz * 0.12, 1.0, 0.45, 0.05, h, DARK, GL);
      { SignSpec ss; ss.type = "flat"; ss.text = "YWCA"; ss.h = 0.35; ss.face = "roman"; ss.weight = "bold"; ss.colour = Rgb{0.85, 0.8, 0.7}; ss.panel = Rgb{0.35, 0.3, 0.32}; ss.vertical = true; ss.lit = "none"; sign(out, ss, signPoint(cx - tx * 3 + nx * 0.2, 4.2, cz - tz * 3 + nz * 0.2, jsAtan2(nx, nz))); }  // notable.ts:9006
    }
  }
  P2 c = ring[0];
  for (const P2& p : ring) if (p.z > c.z) c = p;
  const double cx = c.x * 0.8, cz = c.z * 0.8;
  box(out, cx, (H + 4) / 2 + 2, cz, 1.9, (H + 4) / 2, 1.9, BRICK, BK);
  for (double sd : {-1.0, 1.0}) { box(out, cx, H + 4.5, cz + sd * 1.92, 0.6, 0.6, 0.03, DARK, GL); box(out, cx + sd * 1.92, H + 4.5, cz, 0.03, 0.6, 0.6, DARK, GL); }
  prism(out, cx, cz, H + 6, H + 7.6, 2.6, 4, TILE, TL, 0.15);
}

// notable.ts:9025
inline void juliusCastle_1541_Montgomery(MeshBuilder& out, const Fit& fit) {
  const Rgb SAGE{0.52, 0.54, 0.48}, STONE{0.62, 0.62, 0.58}, DARK{0.15, 0.17, 0.19};
  const double SH = surfaceTag("clapboard"), CN = surfaceTag("concrete"), GL = surfaceTag("glass");
  const double hx = jsMax(6, jsMin(fit.hx, 12)), hz = jsMax(4, jsMin(fit.hz, 8)), B = 3.0, E = B + 6.2, fz = -hz;
  box(out, 0, B / 2, 0, hx, B / 2, hz, STONE, CN);
  box(out, 0, (B + E) / 2, 0, hx, (E - B) / 2, hz, SAGE, SH);
  const double YY[2][2] = {{B + 0.6, B + 2.6}, {B + 3.6, B + 5.4}};
  for (const auto& yy : YY) {
    const double y0 = yy[0], y1 = yy[1];
    for (double x = -hx + 1.2; x < hx - 0.8; x += 2.0) box(out, x, (y0 + y1) / 2, fz - 0.03, 0.8, (y1 - y0) / 2, 0.04, DARK, GL);
    for (double z = -hz + 1.2; z < hz - 0.8; z += 2.0) for (double sd : {-1.0, 1.0}) box(out, sd * (hx + 0.03), (y0 + y1) / 2, z, 0.04, (y1 - y0) / 2, 0.8, DARK, GL);
  }
  box(out, 0, E + 0.4, 0, hx, 0.4, hz, SAGE, SH);
  for (double x = -hx + 0.4; x <= hx; x += 1.2) for (double sd : {-1.0, 1.0}) box(out, x, E + 1.0, sd * (hz - 0.2), 0.3, 0.25, 0.2, SAGE, SH);
  for (double z = -hz + 0.4; z <= hz; z += 1.2) for (double sd : {-1.0, 1.0}) box(out, sd * (hx - 0.2), E + 1.0, z, 0.2, 0.25, 0.3, SAGE, SH);
  { SignSpec ss; ss.type = "flat"; ss.text = "JULIUS' CASTLE"; ss.h = 0.9; ss.face = "roman"; ss.weight = "bold"; ss.colour = Rgb{0.95, 0.94, 0.9}; ss.lit = "front"; sign(out, ss, signPoint(hx * 0.2, E - 0.3, fz - 0.08, SIGN_PI)); }  // notable.ts:9041
  const double tx = -hx + 1.6, tz = fz + 0.8;
  prism(out, tx, tz, 0, E + 3.2, 2.1, 12, SAGE, SH);
  for (double y : {B + 1.5, B + 4.5, E + 1.6}) for (int k = 0; k < 4; k++) {
    const double a = M_PI + (k - 1.5) * 0.6;
    boxAlong(out, tx + std::sin(a) * 2.12, y, tz + std::cos(a) * 2.12, 0.3, 0.6, 0.03, a, DARK, GL);
  }
  prism(out, tx, tz, E + 3.2, E + 3.6, 2.35, 12, SAGE, SH);
  for (int k = 0; k < 10; k++) { const double a = (k / 10.0) * M_PI * 2; box(out, tx + std::cos(a) * 2.15, E + 4.0, tz + std::sin(a) * 2.15, 0.28, 0.4, 0.28, SAGE, SH); }
}

// notable.ts:9055 — the lettering is a sign() no-op; only the band is drawn
inline void chineseHospitalSign(MeshBuilder& out, const Fit&) {
  box(out, 0, 4.2, -0.06, 4.2, 0.4, 0.05, Rgb{0.86, 0.83, 0.76}, surfaceTag("concrete"));
  { SignSpec ss; ss.type = "flat"; ss.text = "CHINESE \xE6\x9D\xB1""\xE8\x8F\xAF""\xE9\x86\xAB""\xE9\x99\xA2"" HOSPITAL"; ss.h = 0.45; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.15, 0.17, 0.2}; ss.panel = Rgb{0.88, 0.85, 0.78}; ss.lit = "none"; sign(out, ss, signPoint(0, 4.2, 0, 0)); }  // notable.ts:9057
}

inline bool has(const std::string& key) {
  static const char* const K[] = {"telephoneExchange_743_Washington", "sixCompanies_843_Stockton", "cathedralPlaza_Geary", "office_2_Bryant", "hotelKabuki_1625_Post",
    "apartments_4th_Harrison", "kongChowTemple_855_Stockton", "uberHQ1_1455_3rd", "uberHQ2_1515_3rd", "oceanClimateCenter_CrissyField", "metroTheatre_2055_Union",
    "lightHouse_651_Dolores", "kearnyTopPlanters", "coastGuardStation_CrissyField", "torpedoAssembly_YBI", "chinatownYWCA_965_Clay", "juliusCastle_1541_Montgomery", "chineseHospitalSign"};
  for (const char* k : K) if (key == k) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "telephoneExchange_743_Washington") telephoneExchange_743_Washington(out, fit);
  else if (key == "sixCompanies_843_Stockton") sixCompanies_843_Stockton(out, fit);
  else if (key == "cathedralPlaza_Geary") cathedralPlaza_Geary(out, fit);
  else if (key == "office_2_Bryant") office_2_Bryant(out, fit);
  else if (key == "hotelKabuki_1625_Post") hotelKabuki_1625_Post(out, fit);
  else if (key == "apartments_4th_Harrison") apartments_4th_Harrison(out, fit);
  else if (key == "kongChowTemple_855_Stockton") kongChowTemple_855_Stockton(out, fit);
  else if (key == "uberHQ1_1455_3rd") uberHQ1_1455_3rd(out, fit);
  else if (key == "uberHQ2_1515_3rd") uberHQ2_1515_3rd(out, fit);
  else if (key == "oceanClimateCenter_CrissyField") oceanClimateCenter_CrissyField(out, fit);
  else if (key == "metroTheatre_2055_Union") metroTheatre_2055_Union(out, fit);
  else if (key == "lightHouse_651_Dolores") lightHouse_651_Dolores(out, fit);
  else if (key == "kearnyTopPlanters") kearnyTopPlanters(out, fit);
  else if (key == "coastGuardStation_CrissyField") coastGuardStation_CrissyField(out, fit);
  else if (key == "torpedoAssembly_YBI") torpedoAssembly_YBI(out, fit);
  else if (key == "chinatownYWCA_965_Clay") chinatownYWCA_965_Clay(out, fit);
  else if (key == "juliusCastle_1541_Montgomery") juliusCastle_1541_Montgomery(out, fit);
  else if (key == "chineseHospitalSign") chineseHospitalSign(out, fit);
  else return false;
  return true;
}

}  // namespace sf_notable_b_ts
}  // namespace geo
