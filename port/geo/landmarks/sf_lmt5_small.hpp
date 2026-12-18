// lmT5 small SF builders: county-jail, pitstop, weill, marina-library, footbridges, point-bonita, new-mission, wiggle, mural-alleys,
// masonic, rocks, wharf. Line-by-line; `// file.ts:N`. sign()/signText are documented no-ops.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "golden_gate.hpp"
#include "sf_lmt1.hpp"
#include "sf_lmt2_common.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "signage.hpp"

namespace geo {
namespace sf_lmt5_small_ts {

// ---- county-jail.ts ----
inline void countyJailTwo(MeshBuilder& out, const Fit& fit) {
  const Rgb GLASS{0.28, 0.34, 0.42}, SPANDREL{0.48, 0.5, 0.54}, CONCRETE{0.66, 0.65, 0.62}, DARK{0.12, 0.13, 0.15};
  const double H = jsMax(15, jsMin(fit.height != 0 ? fit.height : 19, 25));  // `fit.height || 19`
  const Ring ring = towerRing(fit);
  { TowerFace f; f.kind = FaceKind::curtain; f.wall = DARK; f.glass = DARK; f.glassIsWall = true; f.pitch = 3; f.floor = 4.5; f.material = "glass"; faceBand(out, insetRing(ring, 2.5), 0, 4.5, f); }
  capPolygon(out, insetRing(ring, 2.5), 4.5, CONCRETE, surfaceTag("concrete"));
  { TowerFace f; f.kind = FaceKind::bands; f.wall = SPANDREL; f.glass = GLASS; f.floor = 3.6; f.solid = 0.22; f.material = "glass"; faceBand(out, ring, 4.5, H, f); }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = CONCRETE; f.material = "concrete"; faceBand(out, ring, H, H + 0.8, f); }
  capPolygon(out, ring, H + 0.8, {0.5, 0.5, 0.5}, surfaceTag("concrete"));
}

// ---- pitstop.ts ----
inline void pitStopToilet(MeshBuilder& out, const Fit&) {
  const Rgb GREEN{0.11, 0.25, 0.19}, GREEN_LIGHT{0.17, 0.33, 0.25}, STEEL{0.62, 0.64, 0.65}, WHITE{0.92, 0.92, 0.9};
  const double L = 1.25, W = 0.95, H = 2.55;
  const double metal = surfaceTag("metal");
  box(out, 0, H / 2, 0, L, H / 2, W, GREEN, metal);
  for (double s : {-1.0, 1.0}) prism(out, s * L, 0, 0, H, W, 14, GREEN, metal);
  box(out, 0, 0.08, 0, L + 0.06, 0.08, W + 0.06, {0.3, 0.31, 0.3}, 0);
  for (double s : {-1.0, 1.0}) prism(out, s * L, 0, 0, 0.16, W + 0.06, 14, {0.3, 0.31, 0.3}, 0);
  box(out, 0, H + 0.08, 0, L + 0.08, 0.08, W + 0.08, GREEN_LIGHT, metal);
  for (double s : {-1.0, 1.0}) prism(out, s * L, 0, H, H + 0.16, W + 0.08, 14, GREEN_LIGHT, metal);
  for (double s : {-1.0, 1.0}) for (int k = 0; k < 5; k++) {
    const double a = (M_PI / 2) * (k / 4.0) * 2 - M_PI / 2;
    const double x = s * (L + jsCos(a) * (W + 0.02)), z = jsSin(a) * (W + 0.02);
    box(out, x, H * 0.5, z, 0.05, H * 0.4, 0.05, GREEN_LIGHT, metal);
  }
  for (int k = -2; k <= 2; k++) box(out, k * 0.5, H * 0.5, W + 0.03, 0.05, H * 0.4, 0.03, GREEN_LIGHT, metal);
  dome(out, 0, 0, H + 0.16, W * 0.95, 0.5, GREEN, 12);
  prism(out, 0, 0, H + 0.62, H + 0.95, 0.05, 6, GREEN_LIGHT, metal);
  prism(out, 0, 0, H + 0.95, H + 1.05, 0.1, 8, GREEN_LIGHT, metal, 0.02);
  box(out, 0, 1.05, -W - 0.02, 0.5, 1.0, 0.03, STEEL, metal);
  box(out, 0, 2.1, -W - 0.03, 0.62, 0.05, 0.03, GREEN_LIGHT, metal);
  box(out, 0, 2.32, -W - 0.04, 0.85, 0.15, 0.03, WHITE, 0);
  for (double x : {-0.25, 0.0, 0.25}) box(out, x, 2.32, -W - 0.06, 0.05, 0.1, 0.02, GREEN, 0);
  box(out, 0.8, 1.2, -W - 0.03, 0.12, 0.2, 0.03, {0.2, 0.2, 0.22}, 0);
}

// ---- weill.ts ----
inline void weillNeurosciences(MeshBuilder& out, const Fit& fit) {
  const Rgb SILVER{0.84, 0.85, 0.86}, GLASS{0.42, 0.48, 0.54}, LOBBY{0.5, 0.47, 0.4}, WHITE{0.9, 0.9, 0.88};
  const double G = jsMax(0, fit.grade.value_or(0));
  const double BASE = G + 9.5, H = G + 30;
  const Ring ring = towerRing(fit);
  const double metal = surfaceTag("metal");
  const Ring inner = insetRing(ring, 2.4);
  { TowerFace f; f.kind = FaceKind::curtain; f.wall = Rgb{0.7, 0.71, 0.72}; f.glass = LOBBY; f.pitch = 3; f.floor = 4.75; f.material = "glass"; faceBand(out, inner, 0, BASE, f); }
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 6) continue;
    const double n = jsMax(1, jsRound(e.L / 9));
    for (int k = 0; k <= n; k++) {
      const double u = -e.L / 2 + 0.6 + (k / n) * (e.L - 1.2);
      box(out, e.mid.x + e.tx * u - e.nx * 0.8, BASE / 2, e.mid.z + e.tz * u - e.nz * 0.8, 0.28, BASE / 2, 0.28, WHITE, surfaceTag("concrete"));
    }
  }
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()], A = inner[i], B = inner[(i + 1) % ring.size()];
    out.quad({{{a.x, BASE, a.z}, {A.x, BASE, A.z}, {B.x, BASE, B.z}, {b.x, BASE, b.z}}}, {0, -1, 0}, UVQ, WHITE, 0);
    out.quad({{{b.x, BASE, b.z}, {B.x, BASE, B.z}, {A.x, BASE, A.z}, {a.x, BASE, a.z}}}, {0, -1, 0}, UVQ, WHITE, 0);
  }
  { TowerFace f; f.kind = FaceKind::fins; f.wall = SILVER; f.glass = GLASS; f.pitch = 0.9; f.solid = 0.18; f.depth = 0.25; f.floor = 4.1; f.material = "metal"; faceBand(out, insetRing(ring, -0.45), BASE, H + 1.6, f); }
  capPolygon(out, insetRing(ring, -0.45), H, {0.62, 0.63, 0.64}, metal);
}

// ---- marina-library.ts ----
inline void marinaLibrary(MeshBuilder& out, const Fit& fit) {
  const Rgb BRICK{0.5, 0.25, 0.2}, GLAZING{0.3, 0.42, 0.38}, MULLION{0.2, 0.22, 0.22}, SLAB{0.42, 0.41, 0.39}, SOFFIT{0.62, 0.6, 0.57};
  const double brick = surfaceTag("brick"), glass = surfaceTag("glass"), conc = surfaceTag("concrete");
  const double L = jsMax(10, fit.hx), W = jsMax(6, fit.hz);
  const double H = 3.9;
  box(out, 0, H / 2, 0, L, H / 2, W, BRICK, brick);
  const double g0 = -L + 2.2, g1 = L - 2.2;
  out.quad({{{g0, 0.7, W + 0.02}, {g1, 0.7, W + 0.02}, {g1, H - 0.5, W + 0.02}, {g0, H - 0.5, W + 0.02}}}, {0, 0, 1}, UVQ, GLAZING, glass);
  for (double x = g0; x <= g1 + 0.01; x += 1.25) box(out, x, (0.7 + H - 0.5) / 2, W + 0.05, 0.04, (H - 1.2) / 2, 0.04, MULLION, 0);
  box(out, 0, (0.7 + H - 0.5) / 2, W + 0.05, (g1 - g0) / 2, 0.035, 0.04, MULLION, 0);
  box(out, g0 + (g1 - g0) * 0.3, H / 2, W + 0.15, 0.45, H / 2, 0.2, BRICK, brick);
  for (double s : {-1.0, 1.0}) {
    out.quad({{{s * (L + 0.02), 0.7, W - 0.4}, {s * (L + 0.02), 0.7, W - 4}, {s * (L + 0.02), H - 0.5, W - 4}, {s * (L + 0.02), H - 0.5, W - 0.4}}}, {s, 0, 0}, UVQ, GLAZING, glass);
  }
  const double over = 1.8;
  box(out, 0, H + 0.15, over / 2 - 0.3, L + 0.6, 0.15, W + over / 2 + 0.3, SLAB, conc);
  out.quad({{{-L - 0.6, H - 0.01, W + over}, {L + 0.6, H - 0.01, W + over}, {L + 0.6, H - 0.01, W}, {-L - 0.6, H - 0.01, W}}}, {0, -1, 0}, UVQ, SOFFIT, conc);
  const double dx = g0 + (g1 - g0) * 0.3 + 1.6;
  box(out, dx, 1.15, W + 0.08, 0.9, 1.15, 0.04, {0.15, 0.17, 0.18}, glass);
  {  // marina-library.ts:46
    SignSpec ss; ss.type = "flat"; ss.text = "MARINA BRANCH LIBRARY"; ss.h = 0.28; ss.face = "grotesque"; ss.colour = Rgb{0.95, 0.94, 0.9}; ss.lit = "none";
    sign(out, ss, signPoint(g0 + (g1 - g0) * 0.62, H + 0.15, W + over + 0.32, 0.0));
  }
  for (double x : {-L * 0.65, L * 0.15, L * 0.7}) {
    box(out, x, 0.35, W + over + 2.5, jsMin(2.4, L * 0.18), 0.35, 0.6, BRICK, brick);
    box(out, x, 0.78, W + over + 2.5, jsMin(2.2, L * 0.16), 0.12, 0.45, {0.3, 0.45, 0.22}, 0);
  }
}

// ---- footbridges.ts ----
inline void concreteFootbridge(MeshBuilder& out, const Fit& fit) {
  const Rgb CONCRETE{0.78, 0.74, 0.66}, UNDER{0.6, 0.57, 0.52}, RAIL{0.22, 0.23, 0.24};
  const double DECK = 0.7, RAIL_H = 1.1;
  const Ring ring = towerRing(fit);
  const double top = jsMax(3, fit.height - RAIL_H);
  const double bottom = top - DECK;
  const double conc = surfaceTag("concrete");
  auto cap = [&](double y, bool up, const Rgb& c) {
    for (size_t i = 1; i + 1 < ring.size(); i++) {
      const P2 a = ring[0], b = ring[i], d = ring[i + 1];
      std::array<V3, 4> q = {{{a.x, y, a.z}, {b.x, y, b.z}, {d.x, y, d.z}, {d.x, y, d.z}}};
      if (!up) q = {{q[3], q[2], q[1], q[0]}};
      out.quad(q, {0, up ? 1.0 : -1.0, 0}, UVQ, c, conc);
    }
  };
  cap(top, true, CONCRETE);
  cap(bottom, false, UNDER);
  struct Ed { double L, dx, dz; };
  std::vector<Ed> edges;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; edges.push_back({jsHypot({b.x - a.x, b.z - a.z}), b.x - a.x, b.z - a.z}); }
  const Ed* lp = &edges[0];
  for (const Ed& e : edges) if (e.L > lp->L) lp = &e;
  const Ed lg = *lp;
  auto alongLong = [&](const Ed& e) -> bool { return std::fabs((e.dx * lg.dx + e.dz * lg.dz) / jsOr1(e.L * lg.L)) > 0.9; };
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    out.quad({{{a.x, bottom, a.z}, {b.x, bottom, b.z}, {b.x, top, b.z}, {a.x, top, a.z}}}, {tz, 0, -tx}, UVQ, CONCRETE, conc);
    if (!alongLong(edges[i])) continue;
    const double ix = -tz * 0.1, iz = tx * 0.1;
    strut(out, {a.x + ix, top + RAIL_H, a.z + iz}, {b.x + ix, top + RAIL_H, b.z + iz}, 0.05, 0.05, RAIL);
    for (double u = 0.3; u < L - 0.2; u += 1.2) box(out, a.x + tx * u + ix, top + RAIL_H / 2, a.z + tz * u + iz, 0.025, RAIL_H / 2, 0.025, RAIL, 0);
  }
}

// ---- point-bonita.ts ----
inline void pointBonitaLighthouse(MeshBuilder& out, const Fit&) {
  const Rgb WHITE{0.93, 0.93, 0.9}, BLACK{0.12, 0.12, 0.13}, RED{0.62, 0.15, 0.12};
  const double st = surfaceTag("stucco"), metal = surfaceTag("metal");
  prism(out, 0, 0, 0, 5.5, 1.9, 8, WHITE, st, 1.6);
  prism(out, 0, 0, 5.5, 5.8, 2.3, 12, BLACK, metal, 2.3);
  prism(out, 0, 0, 5.8, 7.4, 1.2, 12, {0.75, 0.82, 0.85}, surfaceTag("glass"), 1.2);
  prism(out, 0, 0, 7.4, 8.4, 1.35, 12, RED, metal, 0.2);
  box(out, 0, 8.8, 0, 0.06, 0.4, 0.06, BLACK, metal);
  box(out, 3.4, 1.5, 0, 1.6, 1.5, 2.2, WHITE, st);
  box(out, 3.4, 3.15, 0, 1.75, 0.15, 2.35, RED, metal);
}
inline void pointBonitaBridge(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE{0.93, 0.93, 0.9}, BLACK{0.12, 0.12, 0.13};
  const double L = fit.hx, metal = surfaceTag("metal");
  const double T = 6.5, sag = 4.2;
  for (double s : {-1.0, 1.0}) {
    for (double zz : {-1.4, 1.4}) box(out, s * (L - 1), T / 2, zz, 0.25, T / 2, 0.25, WHITE, metal);
    box(out, s * (L - 1), T - 0.2, 0, 0.3, 0.2, 1.6, WHITE, metal);
  }
  for (double zz : {-1.4, 1.4}) {
    const int N = 12;
    V3 prev = {-(L - 1), T, zz};
    for (int k = 1; k <= N; k++) {
      const double x = -(L - 1) + (2 * (L - 1) * k) / N, f = x / (L - 1);
      const double y = T - sag * (1 - f * f);
      const V3 p = {x, y, zz};
      strut(out, prev, p, 0.09, 0.09, BLACK, metal, false);
      if (k < N) strut(out, {x, y, zz}, {x, 0.7, zz}, 0.02, 0.02, BLACK, metal, false);
      prev = p;
    }
  }
  box(out, 0, 0.55, 0, L - 1, 0.1, 1.2, {0.5, 0.4, 0.3}, surfaceTag("clapboard"));
  for (double zz : {-1.2, 1.2}) box(out, 0, 1.6, zz, L - 1, 0.04, 0.04, BLACK, metal);
}

// ---- new-mission.ts ----
inline void newMissionTheater(MeshBuilder& out, const Fit& fit) {
  const Rgb BRICK{0.52, 0.19, 0.14}, STUCCO{0.72, 0.67, 0.6}, CREAM{0.95, 0.9, 0.76};
  const double G = jsMax(0, fit.grade.value_or(0));
  const double H = G + 14;
  {
    TowerSpec s;
    s.height = H;
    Tier t = lmt1::mkTier(H, lmt1::TFB(FaceKind::blank, STUCCO).mat("stucco"));
    TierCornice c; c.depth = 0.3; c.height = 0.5; c.colour = STUCCO; t.cornice = c;
    s.tiers = {t};
    s.roof = Rgb{0.42, 0.42, 0.42};
    s.crown = lmt1::mkCrown("flat", 0);
    tower(out, fit, s);
  }
  const Ring ring = towerRing(fit);
  int k = 0;
  double s = -INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    const double d = -e.nz * jsMin(1, e.L / 6);
    if (d > s) { s = d; k = (int)i; }
  }
  const EdgeAt e = edgeAt(ring, k);
  const double brick = surfaceTag("brick");
  boxAlong(out, e.mid.x + e.nx * 0.15, G + 7, e.mid.z + e.nz * 0.15, e.L / 2, 7, 0.15, e.heading, BRICK, brick);
  boxAlong(out, e.mid.x + e.nx * 0.32, G + 1.8, e.mid.z + e.nz * 0.32, e.L * 0.32, 1.8, 0.04, e.heading, {0.12, 0.12, 0.13}, 0);
  { lmt1::MarqueeOpts mo; mo.body = Rgb{0.6, 0.17, 0.13}; mo.heading = e.heading;
    lmt1::marquee(out, e.mid.x + e.nx * 0.3, G + 4.6, e.mid.z + e.nz * 0.3, jsMin(5.2, e.L / 2 - 0.3), 3, "NEW MISSION", mo); }
  const double P = 4.6;
  const double cx = e.mid.x + e.nx * (P / 2 - 1), cz = e.mid.z + e.nz * (P / 2 - 1);
  const double along = e.heading + M_PI / 2;
  boxAlong(out, cx, G + 13, cz, P / 2, 13, 0.55, along, BRICK, brick);
  boxAlong(out, cx, G + 26.2, cz, P / 2 + 0.2, 0.25, 0.7, along, BRICK, brick);
  for (double sg : {-1.0, 1.0}) {  // new-mission.ts:52
    const double tx = cx + jsSin(along) * sg * 0.58, tz = cz + jsCos(along) * sg * 0.58;
    const double hd = sg > 0 ? along : along + M_PI;
    { SignTextOpts o; o.lit = true; o.heading = hd; signText(out, "NEW", tx, G + 24.4, tz, 0.9, CREAM, o); }
    { SignTextOpts o; o.lit = true; o.vertical = true; o.heading = hd; signText(out, "MISSION", tx, G + 15, tz, 2.1, CREAM, o); }
  }
}

// ---- wiggle.ts ----
inline void wiggleSharrows(MeshBuilder& out, const Fit&) {
  const double ORIGIN_X = -1752, ORIGIN_Z = -2452;
  const double ROUTE[7][2] = {{-1509, -2620}, {-1723, -2636}, {-1752, -2452}, {-1897, -2476}, {-1913, -2372}, {-2058, -2395}, {-2108, -2083}};
  const Rgb GREEN{0.18, 0.5, 0.24}, WHITE{0.92, 0.92, 0.9};
  const double Y = 0.1;
  const V3 up{0, 1, 0};
  auto rect = [&](double cx, double cz, double ax, double az, double a0, double a1, double c0, double c1, double y, const Rgb& col) {
    const double px = -az, pz = ax;
    auto p = [&](double a, double c) -> V3 { return {cx + ax * a + px * c, y, cz + az * a + pz * c}; };
    out.quad({{p(a0, c0), p(a1, c0), p(a1, c1), p(a0, c1)}}, up, UVQ, col, 0);
  };
  auto sharrow = [&](double cx, double cz, double ax, double az) {
    rect(cx, cz, ax, az, -1.9, 1.9, -0.75, 0.75, Y, GREEN);
    for (double k : {0.6, 1.2}) {
      const double px = -az, pz = ax;
      for (double s : {-1.0, 1.0}) {
        const double a0 = k - 0.45, a1 = k;
        auto b = [&](double a, double c) -> V3 { return {cx + ax * a + px * c, Y + 0.03, cz + az * a + pz * c}; };
        out.quad({{b(a0, s * 0.55), b(a0 + 0.14, s * 0.55), b(a1 + 0.14, 0), b(a1, 0)}}, up, UVQ, WHITE, 0);
      }
    }
    for (double a : {-1.45, -0.55}) rect(cx, cz, ax, az, a - 0.22, a + 0.22, -0.22, 0.22, Y + 0.03, WHITE);
    rect(cx, cz, ax, az, -1.25, -0.75, -0.05, 0.05, Y + 0.03, WHITE);
  };
  for (int i = 1; i < 7; i++) {
    const double x0 = ROUTE[i - 1][0], z0 = ROUTE[i - 1][1], x1 = ROUTE[i][0], z1 = ROUTE[i][1];
    const double L = jsHypot({x1 - x0, z1 - z0});
    const double ax = (x1 - x0) / L, az = (z1 - z0) / L;
    const double px = -az, pz = ax;
    for (double t = 14; t < L - 10; t += 35) {
      const double x = x0 + ax * t - ORIGIN_X, z = z0 + az * t - ORIGIN_Z;
      sharrow(x - px * 2.6, z - pz * 2.6, ax, az);
      sharrow(x + px * 2.6, z + pz * 2.6, -ax, -az);
    }
  }
}

// ---- mural-alleys.ts ----
inline double mhash(double a, double b) { const double s = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return s - std::floor(s); }
inline void muralAlley(MeshBuilder& out, const Fit& fit) {
  const std::array<Rgb, 8> FIELDS = {{{0.2, 0.45, 0.8}, {0.9, 0.35, 0.2}, {0.95, 0.8, 0.2}, {0.2, 0.6, 0.4}, {0.6, 0.25, 0.6}, {0.95, 0.55, 0.65}, {0.15, 0.2, 0.35}, {0.3, 0.7, 0.8}}};
  const bool along = fit.hx >= fit.hz;
  const double L = along ? fit.hx : fit.hz;
  const double W = jsMin(fit.hx, fit.hz);
  auto B = [&](double x, double y, double z, double hx, double hy, double hz, const Rgb& c) {
    if (along) box(out, x, y, z, hx, hy, hz, c, 0); else box(out, z, y, x, hz, hy, hx, c, 0);
  };
  for (double side : {-1.0, 1.0}) {
    double u = -L;
    int k = 0;
    while (u < L - 1) {
      const double w = jsMin(L - u, 2.5 + mhash(k, side) * 3.5);
      const double h = 3 + mhash(k, side + 7) * 3;
      const Rgb c = FIELDS[(size_t)std::floor(mhash(k, side + 3) * FIELDS.size())];
      const double z = side * W;
      B(u + w / 2, h / 2 - 0.3, z + side * 0.15, w / 2, h / 2 + 0.3, 0.15, c);
      for (int j = 0; j < 4; j++) {
        const Rgb sc = FIELDS[(size_t)std::floor(mhash(k * 7 + j, side + 11) * FIELDS.size())];
        const double sw = 0.6 + mhash(k, j + 20) * (w * 0.45), sh = 0.6 + mhash(k, j + 30) * (h * 0.45);
        const double sx = u + 0.3 + mhash(k, j + 40) * jsMax(0, w - 0.6 - sw) + sw / 2;
        const double sy = 0.3 + mhash(k, j + 50) * (h - 0.6 - sh) + sh / 2;
        B(sx, sy, z - side * 0.03, sw / 2, sh / 2, 0.015, sc);
      }
      u += w;
      k++;
    }
  }
}

// ---- masonic.ts ----
inline void masonicTemple(MeshBuilder& out, const Fit& fit) {
  const Rgb MARBLE{0.9, 0.9, 0.88}, SHADE{0.8, 0.8, 0.78}, GLASS{0.16, 0.19, 0.22}, BRONZE{0.42, 0.34, 0.22};
  const double G = jsMax(0, fit.grade.value_or(0));
  const double H = G + 24;
  {
    TowerSpec s;
    s.height = H;
    Tier t = lmt1::mkTier(H, lmt1::TFB(FaceKind::blank, MARBLE).mat("ashlar"));
    TierCornice c; c.depth = 0.5; c.height = 1.2; c.colour = MARBLE; t.cornice = c;
    s.tiers = {t};
    s.roof = Rgb{0.5, 0.5, 0.5};
    s.crown = lmt1::mkCrown("flat", 0);
    tower(out, fit, s);
  }
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring));
  const double st = surfaceTag("ashlar");
  const double east = e.tx >= 0 ? -1 : 1;
  auto on = [&](double u, double y0, double o, double w, double h, double d, const Rgb& c, double tag) {
    boxAlong(out, e.mid.x + e.tx * u * east + e.nx * o, G + y0, e.mid.z + e.tz * u * east + e.nz * o, w / 2, h / 2, d / 2, e.heading, c, tag);
  };
  const double L = e.L;
  const double lobby = L * 0.5, lu = -L / 2 + 2 + lobby / 2;
  on(lu, 4, 0.04, lobby, 8, 0.06, GLASS, 0);
  for (int k = 0; k <= 8; k++) on(lu - lobby / 2 + (k * lobby) / 8, 4, 0.1, 0.18, 8, 0.12, BRONZE, surfaceTag("metal"));
  on(lu, 8.6, 0.6, lobby + 1, 1.2, 1.2, SHADE, st);
  for (double s : {-1.0, 1.0}) {
    const double u = lu + s * lobby * 0.22;
    const double x = e.mid.x + e.tx * u * east + e.nx * 3.5, z = e.mid.z + e.tz * u * east + e.nz * 3.5;
    prism(out, x, z, G, G + 7, 0.55, 12, MARBLE, st);
    prism(out, x, z, G + 7, G + 7.4, 0.8, 12, SHADE, st);
    prism(out, x, z, G + 7.4, G + 7.9, 0.45, 12, BRONZE, surfaceTag("metal"), 0.85);
    prism(out, x, z, G + 7.9, G + 8.6, 0.85, 12, BRONZE, surfaceTag("metal"), 0.85);
    prism(out, x, z, G + 8.6, G + 9.2, 0.85, 12, BRONZE, surfaceTag("metal"), 0.4);
  }
  const double su = L / 2 - 4;
  for (int k = 0; k < 4; k++) on(su - k * 2.6, 19.5, 0.25, 1.4, 3.7, 0.5, SHADE, st);
  for (int k = 0; k < 14; k++) on(su - 11 - k * 1.1, 19, 0.18, 0.55, 1.6 + (k % 3) * 0.3, 0.36, SHADE, st);
  on(su - 13, 16.4, 0.03, 26, 0.5, 0.06, {0.45, 0.45, 0.45}, 0);
}

// ---- rocks.ts ----
inline double rh(double a, double b) { const double v = jsSin(a * 91.3 + b * 47.7) * 43758.5; return v - std::floor(v); }
inline void crag(MeshBuilder& out, double cx, double cz, double y0, double y1, double hx, double hz, double yaw, double high, double tag) {
  const double c = jsCos(yaw), s = jsSin(yaw);
  auto P = [&](double lx, double y, double lz) -> V3 { return {cx + lx * c + lz * s, y, cz - lx * s + lz * c}; };
  auto j = [&](double k) -> double { return rh(cx * 0.37 + k, cz * 0.53 + k * 3.1); };
  const double H = y1 - y0;
  const double t[4] = {y1 - j(1) * H * 0.15, y1 - j(2) * H * 0.15, y1 - j(3) * H * 0.15, y1 - j(4) * H * 0.15};
  const double ix = hx * (0.7 + 0.2 * j(5)), iz = hz * (0.7 + 0.2 * j(6));
  const V3 b[4] = {P(-hx, y0, -hz), P(hx, y0, -hz), P(hx, y0, hz), P(-hx, y0, hz)};
  const V3 u[4] = {P(-ix, t[0], -iz), P(ix, t[1], -iz), P(ix, t[2], iz), P(-ix, t[3], iz)};
  const V3 side{0.25 + 0.05 * j(7), 0.24 + 0.04 * j(7), 0.23};
  const V3 top = high > 0.5 ? V3{0.62, 0.61, 0.58} : V3{0.3, 0.29, 0.27};
  auto face = [&](const V3& a, const V3& bb, const V3& cc, const V3& d, const V3& col) {
    const double e1[3] = {bb[0] - a[0], bb[1] - a[1], bb[2] - a[2]}, e2[3] = {d[0] - a[0], d[1] - a[1], d[2] - a[2]};
    const double nn[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
    const double L = jsOr1(jsHypot({nn[0], nn[1], nn[2]}));
    const double mx = (a[0] + cc[0]) / 2 - cx, my = (a[1] + cc[1]) / 2 - (y0 + y1) / 2, mz = (a[2] + cc[2]) / 2 - cz;
    const double sg = nn[0] * mx + nn[1] * my + nn[2] * mz < 0 ? -1 : 1;
    out.quad({{a, bb, cc, d}}, {sg * nn[0] / L, sg * nn[1] / L, sg * nn[2] / L}, UVQ, col, tag);
  };
  face(u[0], u[1], u[2], u[3], top);
  face(b[3], b[2], u[2], u[3], side);
  face(b[1], b[0], u[0], u[1], side);
  face(b[2], b[1], u[1], u[2], side);
  face(b[0], b[3], u[3], u[0], side);
}
inline void seaStacks(MeshBuilder& out, const Fit& fit) {
  const double R = jsMax(10, jsMin(fit.hx, fit.hz));
  const double rock = surfaceTag("rock");
  struct St { double x, z, r, H; };
  std::vector<St> stacks = {{0, 0, R * 0.6, R * 0.85}};
  for (int i = 1; i < 6; i++) {
    const double a = rh(i, 1) * M_PI * 2, d = (0.45 + rh(i, 2) * 0.5) * R;
    stacks.push_back({jsCos(a) * d, jsSin(a) * d, R * (0.14 + rh(i, 3) * 0.2), R * (0.2 + rh(i, 4) * 0.45)});
  }
  for (size_t si = 0; si < stacks.size(); si++) {
    const St& st = stacks[si];
    const double n = jsRound(14 + st.r * 3.2);
    for (int k = 0; k < n; k++) {
      const double a = rh(si * 31 + k, 5) * M_PI * 2, d = std::sqrt(rh(si * 31 + k, 6)) * st.r;
      const double x = st.x + jsCos(a) * d, z = st.z + jsSin(a) * d;
      const double top = st.H * (1 - std::pow(d / st.r, 1.6)) * (0.7 + 0.45 * rh(si * 31 + k, 7));
      if (top < 0.6) continue;
      const double hx = st.r * (0.14 + 0.18 * rh(si * 31 + k, 8)), hz = st.r * (0.12 + 0.16 * rh(si * 31 + k, 9));
      crag(out, x, z, -2.5, top, hx, hz, rh(si * 31 + k, 10) * M_PI, top / jsMax(1, st.H), rock);
    }
  }
}

// ---- wharf.ts ----
inline void ghirardelliSign(MeshBuilder& out, const Fit&) {
  const double LETTER = 5.0, span = 46, deck = 9.5;
  const Rgb STEEL_D{0.42, 0.43, 0.45};
  const int bays = 12;
  for (int i = 0; i <= bays; i++) {
    const double x = -span / 2 + (i * span) / bays;
    box(out, x, deck / 2, 0, 0.1, deck / 2, 0.1, STEEL_D, 0);
    if (i == bays) continue;
    const double x2 = -span / 2 + ((i + 1) * span) / bays;
    const double ys[2][2] = {{0.4, deck - 0.4}, {deck - 0.4, 0.4}};
    for (const auto& y : ys) gg::beam(out, {x, y[0], 0}, {x2, y[1], 0}, 0.07, 0.07, STEEL_D, false);
  }
  for (double y : {0.35, deck - 0.35}) box(out, 0, y, 0, span / 2, 0.1, 0.12, STEEL_D, 0);
  for (int i = 0; i <= bays; i += 2) {
    const double x = -span / 2 + (i * span) / bays;
    box(out, x, deck + LETTER / 2, 0.25, 0.07, LETTER / 2, 0.07, STEEL_D, 0);
  }
  {  // wharf.ts:59
    SignSpec ss; ss.type = "extruded"; ss.text = "Ghirardelli"; ss.h = LETTER; ss.model = "signs/ghirardelli.glb"; ss.lit = "front";
    sign(out, ss, signPoint(0, deck + LETTER / 2 + 0.4, 0.3, 0.0));
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "countyJailTwo") countyJailTwo(out, f);
  else if (k == "pitStopToilet") pitStopToilet(out, f);
  else if (k == "weillNeurosciences") weillNeurosciences(out, f);
  else if (k == "marinaLibrary") marinaLibrary(out, f);
  else if (k == "concreteFootbridge") concreteFootbridge(out, f);
  else if (k == "pointBonitaLighthouse") pointBonitaLighthouse(out, f);
  else if (k == "pointBonitaBridge") pointBonitaBridge(out, f);
  else if (k == "newMissionTheater") newMissionTheater(out, f);
  else if (k == "wiggleSharrows") wiggleSharrows(out, f);
  else if (k == "balmyAlley" || k == "clarionAlley") muralAlley(out, f);
  else if (k == "masonicTemple") masonicTemple(out, f);
  else if (k == "seaStacks") seaStacks(out, f);
  else if (k == "ghirardelliSign") ghirardelliSign(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) {
  return k == "countyJailTwo" || k == "pitStopToilet" || k == "weillNeurosciences" || k == "marinaLibrary" || k == "concreteFootbridge" || k == "pointBonitaLighthouse" ||
         k == "pointBonitaBridge" || k == "newMissionTheater" || k == "wiggleSharrows" || k == "balmyAlley" || k == "clarionAlley" || k == "masonicTemple" || k == "seaStacks" || k == "ghirardelliSign";
}

}  // namespace sf_lmt5_small_ts
}  // namespace geo
