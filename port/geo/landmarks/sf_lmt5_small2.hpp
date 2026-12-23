// lmT5 small SF builders (batch 2): fireboat-station, fort-point, bank-of-california, portals, tiburon-depot, bus-ramp-bridge, hyde-pier,
// embarcadero-plaza (bocceLanes), sausalito-docks. Line-by-line; `// file.ts:N`. signText is a documented no-op.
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
#include "signage.hpp"
#include "../harbour.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_lmt5_small2_ts {

// ---- fireboat-station.ts ----
inline void fireboatStation(MeshBuilder& out, const Fit&) {
  const Rgb STEEL{0.30, 0.32, 0.34}, CLAD{0.62, 0.64, 0.65}, RED{0.66, 0.12, 0.10}, ROOF{0.36, 0.38, 0.40}, GLASS{0.36, 0.46, 0.52}, DECK{0.48, 0.47, 0.44};
  const Rgb BOAT_RED{0.72, 0.10, 0.08}, WHITE{0.92, 0.92, 0.90};
  const double METAL = surfaceTag("metal"), G = surfaceTag("glass"), C = surfaceTag("concrete");
  const double L = 26.4, W = 14.6;
  box(out, 0, -1.2, 0, L, 2.2, W, STEEL, METAL);
  box(out, 0, 1.05, 0, L, 0.05, W, DECK, C);
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) prism(out, sx * (L + 0.8), sz * (W + 0.8), -6, 9, 0.55, 10, {0.22, 0.22, 0.22}, METAL);
  const double bz = -3.5, bw = 10.5, bl = 22;
  box(out, 0, 1.1 + 3.4, bz, bl, 3.4, bw, CLAD, METAL);
  box(out, 0, 1.1 + 6.8 + 2.4, bz, bl, 2.4, bw, CLAD, METAL);
  box(out, 0, 1.1 + 6.8, bz, bl + 0.05, 0.35, bw + 0.05, RED, METAL);
  box(out, 0, 1.1 + 11.6, bz, bl + 0.4, 0.25, bw + 0.4, RED, METAL);
  const double y0 = 1.1 + 11.8, rise = 4.2;
  for (double s : {-1.0, 1.0}) {
    out.quad({{{-bl - 0.4, y0, bz + s * (bw + 0.6)}, {bl + 0.4, y0, bz + s * (bw + 0.6)}, {bl + 0.4, y0 + rise, bz}, {-bl - 0.4, y0 + rise, bz}}}, {0, 0.92, s * 0.38}, UVQ, ROOF, METAL);
    out.quad({{{s * bl, y0, bz - bw}, {s * bl, y0, bz + bw}, {s * bl, y0 + rise, bz}, {s * bl, y0 + rise, bz}}}, {s, 0, 0}, UVQ, CLAD, METAL);
  }
  for (int k = 0; k < 4; k++) {
    const double x = -15 + k * 10;
    box(out, x, 1.1 + 2.9, bz + bw + 0.06, 3.6, 2.9, 0.05, GLASS, G);
    box(out, x, 1.1 + 5.9, bz + bw + 0.08, 3.8, 0.18, 0.06, RED, METAL);
    for (double s : {-1.0, 1.0}) box(out, x + s * 3.7, 1.1 + 2.9, bz + bw + 0.08, 0.18, 2.9, 0.06, RED, METAL);
  }
  for (double s : {-1.0, 1.0}) box(out, 0, 1.1 + 9.4, bz + s * (bw + 0.05), bl - 1.5, 0.9, 0.04, GLASS, G);
  box(out, -bl - 0.05, 1.1 + 9.2, bz, 0.04, 1.2, 2.2, RED, METAL);
  auto boat = [&](double x) {
    box(out, x, 0.2, W - 3.2, 9, 0.9, 2.6, BOAT_RED, METAL);
    box(out, x - 1.5, 1.9, W - 3.2, 4, 0.9, 1.9, WHITE, METAL);
    box(out, x - 2, 3.2, W - 3.2, 2, 0.5, 1.4, GLASS, G);
    prism(out, x + 3.5, W - 3.2, 1.1, 3.4, 0.25, 8, BOAT_RED, METAL);
  };
  boat(-10);
  boat(12);
}

// ---- fort-point.ts ----
inline void fortPoint(MeshBuilder& out, const Fit& fit) {
  const Rgb BRICK{0.56, 0.33, 0.25}, BRICK_DARK{0.42, 0.24, 0.19}, GRANITE{0.66, 0.64, 0.6}, ARCH{0.12, 0.1, 0.1}, PARADE{0.58, 0.55, 0.5}, IRON{0.18, 0.2, 0.2};
  const Ring ring = towerRing(fit);
  const Ring court = insetRing(ring, jsMin(fit.hx, fit.hz) * 0.42);
  const double H = 18;
  const double brick = surfaceTag("brick"), stone = surfaceTag("granite");
  { TowerFace f; f.kind = FaceKind::blank; f.wall = GRANITE; f.material = "granite"; faceBand(out, ring, 0, 2.2, f); }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = BRICK; f.material = "brick"; faceBand(out, ring, 2.2, H, f); }
  { Ring rc(court.rbegin(), court.rend()); TowerFace f; f.kind = FaceKind::punched; f.wall = BRICK; f.glass = ARCH; f.pitch = 4.2; f.floor = 4.4; f.solid = 0.45; f.material = "brick"; faceBand(out, rc, 0, H, f); }
  capPolygonWithHoles(out, std::vector<Ring>{ring, court}, H, {0.5, 0.48, 0.45}, stone);
  capPolygon(out, court, 0.6, PARADE, stone);
  { TowerFace f; f.kind = FaceKind::blank; f.wall = BRICK_DARK; f.material = "brick"; faceBand(out, ring, H, H + 1.6, f); }
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 8) continue;
    const double n = jsMax(2, jsRound(e.L / 4.4));
    for (int tier = 0; tier < 3; tier++) {
      const double y = 3.2 + tier * 4.8;
      for (int k = 0; k < n; k++) {
        const double t = (k + 0.5) / n;
        boxAlong(out, e.a.x + e.tx * e.L * t + e.nx * 0.04, y + 1.2, e.a.z + e.tz * e.L * t + e.nz * 0.04, 0.75, 1.2, 0.05, e.heading, ARCH, brick);
        boxAlong(out, e.a.x + e.tx * e.L * t + e.nx * 0.05, y + 2.55, e.a.z + e.tz * e.L * t + e.nz * 0.05, 0.5, 0.18, 0.05, e.heading, ARCH, brick);
      }
      boxAlong(out, e.a.x + e.tx * e.L * 0.5 + e.nx * 0.1, y - 0.6, e.a.z + e.tz * e.L * 0.5 + e.nz * 0.1, e.L / 2, 0.15, 0.1, e.heading, GRANITE, stone);
    }
  }
  P2 far = ring[0];
  for (const P2& p : ring) if (jsHypot({p.x, p.z}) > jsHypot({far.x, far.z})) far = p;
  const double lx = far.x * 0.8, lz = far.z * 0.8;
  prism(out, lx, lz, H, H + 7, 1.6, 6, IRON, surfaceTag("metal"), 1.0);
  prism(out, lx, lz, H + 7, H + 9, 1.3, 8, {0.85, 0.82, 0.62}, surfaceTag("glass"));
  prism(out, lx, lz, H + 9, H + 10, 1.5, 8, IRON, surfaceTag("metal"), 0.2);
  const Ring wall = insetRing(ring, -9);
  { TowerFace f; f.kind = FaceKind::blank; f.wall = GRANITE; f.material = "granite"; faceBand(out, wall, -2, 1.5, f); }
}

// ---- bank-of-california.ts ----
inline void bankOfCalifornia(MeshBuilder& out, const Fit& fit) {
  const Rgb GRANITE{0.6, 0.6, 0.58}, SHADE{0.52, 0.52, 0.5}, DARK{0.13, 0.14, 0.16}, ROOF{0.46, 0.46, 0.45};
  const double G = jsMax(0, fit.grade.value_or(0));
  const double st = surfaceTag("granite");
  const Ring ring = towerRing(fit);
  const double COLS = 15, ENT = 2.6, H = G + 1.2 + COLS + ENT;
  const double RECESS = 2.6;
  const Ring inner = insetRing(ring, RECESS);
  { TowerFace f; f.kind = FaceKind::punched; f.wall = SHADE; f.glass = DARK; f.pitch = 4.2; f.solid = 0.55; f.floor = COLS * 0.75; f.material = "ashlar"; faceBand(out, inner, 0, G + 1.2 + COLS, f); }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = SHADE; f.material = "ashlar"; faceBand(out, ring, 0, G + 1.2, f); }
  capPolygon(out, ring, G + 1.2, SHADE, st);
  { TowerFace f; f.kind = FaceKind::blank; f.wall = GRANITE; f.material = "ashlar"; faceBand(out, ring, G + 1.2 + COLS, H, f); }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = SHADE; f.material = "ashlar"; faceBand(out, insetRing(ring, -0.5), H - 0.9, H - 0.2, f); }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = GRANITE; f.material = "ashlar"; faceBand(out, insetRing(ring, 0.8), H, H + 1.8, f); }
  capPolygon(out, insetRing(ring, 0.8), H + 1.8, ROOF, surfaceTag("concrete"));
  auto best = [&](double dx, double dz) -> int {
    int k = 0;
    double s = -INFINITY;
    for (size_t i = 0; i < ring.size(); i++) {
      const EdgeAt e = edgeAt(ring, (int)i);
      const double d = (e.nx * dx + e.nz * dz) * jsMin(1, e.L / 15);
      if (d > s) { s = d; k = (int)i; }
    }
    return k;
  };
  const double PIER = 4.2;
  const int idx[2] = {best(0, -1), best(1, 0)};
  const double ns[2] = {6, 8};
  const bool labels[2] = {true, false};
  for (int q = 0; q < 2; q++) {
    const int i = idx[q];
    const double n = ns[q];
    const EdgeAt e = edgeAt(ring, i);
    for (double s : {-1.0, 1.0}) {
      const double u = s * (e.L / 2 - PIER / 2);
      boxAlong(out, e.mid.x + e.tx * u - e.nx * (RECESS / 2), G + 1.2 + COLS / 2, e.mid.z + e.tz * u - e.nz * (RECESS / 2), PIER / 2, COLS / 2, RECESS / 2, e.heading, GRANITE, st);
    }
    const P2 a{e.a.x + e.tx * PIER - e.nx * 1.3, e.a.z + e.tz * PIER - e.nz * 1.3};
    const P2 b{e.b.x - e.tx * PIER - e.nx * 1.3, e.b.z - e.tz * PIER - e.nz * 1.3};
    ColonnadeOpts co; co.order = ColumnOrder::corinthian; co.colour = GRANITE; co.material = "granite"; co.radius = 0.78; co.out = 1.2; co.entablature = 0.01; co.flutes = true;
    colonnade(out, a, b, G + 1.2, COLS - 0.2, n, co);
    if (labels[q]) {
      boxAlong(out, e.mid.x - e.nx * (RECESS - 0.05), G + 1.2 + 3.4, e.mid.z - e.nz * (RECESS - 0.05), 1.7, 3.4, 0.08, e.heading, {0.3, 0.25, 0.18}, 0);
      signText(out, "THE BANK OF CALIFORNIA", e.mid.x + e.nx * 0.06, G + 1.2 + COLS + ENT * 0.55, e.mid.z + e.nz * 0.06, 0.62, Rgb{0.42, 0.41, 0.39}, e.heading);  // bank-of-california.ts:68
    }
  }
}

// ---- portals.ts ----
inline void tunnelPortal(MeshBuilder& out, const Fit& fit) {
  const Rgb CONCRETE{0.66, 0.65, 0.62}, COPING{0.72, 0.71, 0.68}, DARK{0.03, 0.03, 0.035};
  const double conc = surfaceTag("concrete");
  const double W = jsMax(5.2, fit.hx * 0.65), H = 5.6, T = 1.2, D = 30;
  for (double s : {-1.0, 1.0}) box(out, s * (W + 1.0), (H + 2.2) / 2, 0, 1.0, (H + 2.2) / 2, T / 2, CONCRETE, conc);
  box(out, 0, H + 1.1, 0, W + 2.0, 1.1, T / 2, CONCRETE, conc);
  box(out, 0, H + 2.3, 0.05, W + 2.2, 0.1, T / 2 + 0.15, COPING, conc);
  for (double s : {-1.0, 1.0}) {
    for (int k = 0; k < 4; k++) {
      const double h = H + 2.2 - k * 1.8;
      box(out, s * (W + 2.0 + 0.3), h / 2, T / 2 + 1.5 + k * 3, 0.3, h / 2, 1.5, CONCRETE, conc);
    }
  }
  box(out, 0, H + 0.1, -D / 2, W, 0.1, D / 2, DARK, 0);
  for (double s : {-1.0, 1.0}) box(out, s * (W + 0.1), H / 2, -D / 2, 0.1, H / 2, D / 2, DARK, 0);
  box(out, 0, H / 2, -D + 0.1, W, H / 2, 0.1, DARK, 0);
  box(out, 0, 0.02, -D / 2, W, 0.02, D / 2, DARK, 0);
  box(out, 0, H + 1.7, -D / 2 - T / 2, W + 2.0, 1.7, D / 2, {0.33, 0.4, 0.26}, 0);
}
inline void rampPortal(MeshBuilder& out, const Fit& fit) {
  const Rgb CONCRETE{0.66, 0.65, 0.62}, COPING{0.72, 0.71, 0.68}, DARK{0.03, 0.03, 0.035};
  const double conc = surfaceTag("concrete");
  const double W = jsMax(4.6, fit.hx * 0.6), L = 34;
  for (double s : {-1.0, 1.0}) {
    box(out, s * (W + 0.2), 0.55, L / 2, 0.2, 0.55, L / 2, CONCRETE, conc);
    box(out, s * (W + 0.2), 1.13, L / 2, 0.26, 0.03, L / 2, COPING, conc);
  }
  for (int k = 0; k < 8; k++) {
    const double t = k / 8.0, z0 = L * t, z1 = L * (t + 1.0 / 8);
    const double shade = 0.06 + 0.3 * t;
    box(out, 0, 0.03, (z0 + z1) / 2, W, 0.03, (z1 - z0) / 2, {shade * 0.9, shade * 0.9, shade * 0.85}, 0);
  }
  box(out, 0, 0.75, -0.6, W + 0.4, 0.75, 0.6, CONCRETE, conc);
  box(out, 0, 1.53, -0.6, W + 0.5, 0.03, 0.7, COPING, conc);
  box(out, 0, 0.6, 0.02, W - 0.2, 0.6, 0.02, DARK, 0);
}

// ---- tiburon-depot.ts ----
inline void tiburonDepot(MeshBuilder& out, const Fit& fit) {
  const Rgb GREY{0.77, 0.79, 0.8}, TRIM{0.48, 0.44, 0.4}, GLASS{0.12, 0.13, 0.15}, ROOF{0.66, 0.72, 0.68};
  const double hx = jsMin(fit.hx, 9), hz = jsMin(fit.hz, 6);
  const double EAVES = 7.6, RISE = jsMin(2.6, hz * 0.45), BELT = 3.9;
  const double wood = surfaceTag("clapboard"), metal = surfaceTag("metal");
  box(out, 0, EAVES / 2, 0, hx, EAVES / 2, hz, GREY, wood);
  box(out, 0, BELT, 0, hx + 0.06, 0.16, hz + 0.06, TRIM, wood);
  for (double s : {-1.0, 1.0}) {
    for (double x = -hx + 0.3; x < hx; x += 0.75) box(out, x, EAVES / 2, s * (hz + 0.03), 0.04, EAVES / 2, 0.03, GREY, wood);
    for (double z = -hz + 0.3; z < hz; z += 0.75) box(out, s * (hx + 0.03), EAVES / 2, z, 0.03, EAVES / 2, 0.04, GREY, wood);
  }
  auto sash = [&](double x, double y, double z, bool alongX) {
    const double fx = alongX ? 0.55 : 0.06, fz = alongX ? 0.06 : 0.55;
    const double gx = alongX ? 0.42 : 0.08, gz = alongX ? 0.08 : 0.42;
    box(out, x, y, z, fx, 1.12, fz, TRIM, wood);
    box(out, x, y, z, gx, 0.98, gz, GLASS, 0);
    box(out, x, y - 1.15, z, alongX ? 0.62 : 0.12, 0.07, alongX ? 0.12 : 0.62, TRIM, wood);
  };
  const double n = jsMax(2, jsRound((2 * hx) / 3.4));
  for (int i = 0; i < n; i++) {
    const double x = -hx + (i + 0.5) * (2 * hx / n);
    for (double s : {-1.0, 1.0}) for (double y : {1.9, 5.7}) sash(x, y, s * (hz + 0.07), true);
  }
  for (double s : {-1.0, 1.0}) {
    for (double z : {-hz * 0.45, hz * 0.45}) sash(s * (hx + 0.07), 5.7, z, false);
    for (double z : {-hz * 0.62, -hz * 0.2}) sash(s * (hx + 0.07), 1.9, z, false);
  }
  box(out, hx + 0.08, 1.15, hz * 0.32, 0.06, 1.15, 0.55, {0.92, 0.92, 0.9}, wood);
  box(out, hx + 0.1, 1.2, hz * 0.32, 0.06, 1.25, 0.66, TRIM, 0);
  const double o = 0.45;
  const double x0 = -hx - o, x1 = hx + o, zE = hz + o, yR = EAVES + RISE;
  for (double s : {-1.0, 1.0}) {
    const double z = s * zE;
    const std::array<V3, 4> q = {{{x0, EAVES, z}, {x1, EAVES, z}, {x1, yR, 0}, {x0, yR, 0}}};
    const V3 nrm{0, zE, s * RISE};
    const std::array<V3, 4> qr = {{q[1], q[0], q[3], q[2]}};
    out.quad(s > 0 ? q : qr, nrm, UVQ, ROOF, metal);
    out.quad(s > 0 ? qr : q, {0, -zE, -s * RISE}, UVQ, ROOF, metal);
  }
  for (double s : {-1.0, 1.0}) {
    const double x = s * hx;
    const std::array<V3, 4> t = {{{x, EAVES, -hz}, {x, EAVES, hz}, {x, EAVES + RISE * (hz / zE), 0}, {x, EAVES + RISE * (hz / zE), 0}}};
    out.quad(t, {s, 0, 0}, UVQ, GREY, wood);
    out.quad({{t[1], t[0], t[3], t[2]}}, {s, 0, 0}, UVQ, GREY, wood);
    for (double k : {-1.0, 1.0}) {
      const V3 a = {x + s * 0.5, EAVES - 0.05, k * zE}, b = {x + s * 0.5, yR - 0.05, 0};
      const std::array<V3, 4> q = {{a, b, {b[0], b[1] - 0.3, 0}, {a[0], a[1] - 0.3, a[2]}}};
      out.quad(q, {s, 0, 0}, UVQ, TRIM, wood);
      out.quad({{q[1], q[0], q[3], q[2]}}, {s, 0, 0}, UVQ, TRIM, wood);
    }
  }
}

// ---- bus-ramp-bridge.ts ----
inline void transbayBusRampBridge(MeshBuilder& out, const Fit&) {
  const Rgb CONCRETE{0.80, 0.80, 0.78}, STAY{0.94, 0.94, 0.93};
  const std::vector<std::array<double, 2>> WAY_A = {{-63.9, 41.5}, {-53.2, 34.1}, {-41.7, 27.8}, {-29.1, 22.6}, {-16.7, 17.7}, {-4.2, 12.9}, {8.8, 7.1}, {22.3, 0.4}, {31.4, -7.8}, {40.9, -16.9}, {50.8, -26.7}, {60.7, -36.6}, {70.1, -47.0}};
  const std::vector<std::array<double, 2>> WAY_B = {{-71.4, 33.6}, {-60.4, 25.2}, {-49.2, 19.5}, {-37.5, 14.4}, {-25.8, 9.3}, {-15.7, 5.7}, {-3.4, 1.2}, {10.6, -4.7}, {23.8, -12.5}, {35.3, -22.0}, {45.4, -32.0}, {55.5, -41.9}, {66.3, -51.0}};
  const double DECK = 13.0, HEAD = 32;
  const double PX = 19.8, PZ = -3.8;
  std::vector<P2> line;
  for (const auto& a : WAY_A) {
    std::array<double, 2> best = WAY_B[0];
    double d = INFINITY;
    for (const auto& b : WAY_B) { const double e = jsHypot({b[0] - a[0], b[1] - a[1]}); if (e < d) { d = e; best = b; } }
    line.push_back({(a[0] + best[0]) / 2 - PX, (a[1] + best[1]) / 2 - PZ});
  }
  const int levels = 12;
  for (int k = 0; k < levels; k++) {
    const double y0 = ((DECK + HEAD) * k) / levels;
    const double y1 = ((DECK + HEAD) * (k + 1)) / levels;
    const double h = 1.5 - 0.35 * ((double)k / levels);
    box(out, 0, (y0 + y1) / 2, 0, h, (y1 - y0) / 2, h, CONCRETE, 0);
  }
  auto along = [&](double d, int sign) -> P2 {
    int i0 = 0;
    double best = INFINITY;
    for (size_t i = 0; i < line.size(); i++) { const double e = jsHypot({line[i].x, line[i].z}); if (e < best) { best = e; i0 = (int)i; } }
    double left = d;
    int i = i0;
    P2 p{0, 0};
    while (true) {
      const int j = i + sign;
      if (j < 0 || j >= (int)line.size()) return p;
      const P2 q = line[j];
      const double L = jsHypot({q.x - p.x, q.z - p.z});
      if (L >= left) return {p.x + ((q.x - p.x) * left) / L, p.z + ((q.z - p.z) * left) / L};
      left -= L;
      p = q;
      i = j;
    }
  };
  for (int sign : {1, -1}) {
    for (int k = 0; k < 8; k++) {
      const double d = 9 + k * 7.5;
      const P2 a = along(d, sign);
      const double top = DECK + HEAD - 1.5 - k * 2.4;
      gg::beam(out, {0, top, 0}, {a.x, DECK + 0.6, a.z}, 0.22, 0.22, STAY);
    }
  }
  box(out, 0, DECK - 0.4, 0, 6.5, 0.5, 1.4, CONCRETE, 0);
}

// ---- hyde-pier.ts ----
inline void hydeStreetPier(MeshBuilder& out, const Fit&) {
  const double ANCHOR_LAT = 37.8087873, ANCHOR_LON = -122.4209278;
  const double KX = 111320 * jsCos((ANCHOR_LAT * M_PI) / 180);
  const double KZ = 110540;
  static const std::vector<std::array<double, 2>> RING_LL = {
  {37.8087873, -122.4209278}, {37.8087758, -122.4210114}, {37.8088124, -122.4211318}, {37.8091682, -122.4215645},
  {37.8091988, -122.4215261}, {37.809426, -122.4218252}, {37.8096324, -122.4221024}, {37.8100939, -122.4227275},
  {37.8100766, -122.422748}, {37.8101468, -122.4228429}, {37.8101653, -122.4228211}, {37.8102105, -122.4228811},
  {37.8102497, -122.4228337}, {37.8100836, -122.4226105}, {37.8099581, -122.422442}, {37.8097723, -122.4221923},
  {37.8096663, -122.4220434}, {37.8092384, -122.4214653}, {37.8091775, -122.4213682}, {37.8092411, -122.4212412},
  {37.8090073, -122.4210732}, {37.8090092, -122.4210562}, {37.8089941, -122.4210535}, {37.8089658, -122.4210485},
  {37.8089771, -122.4209684},
  };
  const double SHORE_LAT = 37.80895;
  const Rgb PLANK{0.44, 0.38, 0.31}, FASCIA{0.36, 0.29, 0.22}, PILE{0.27, 0.22, 0.17}, RAIL{0.42, 0.34, 0.26}, IRON{0.13, 0.14, 0.13};
  struct Pt { double x, z, lat; };
  std::vector<Pt> ring;
  for (const auto& ll : RING_LL) ring.push_back({(ll[1] - ANCHOR_LON) * KX, (ll[0] - ANCHOR_LAT) * KZ, ll[0]});
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const Pt a = ring[i], b = ring[(i + 1) % ring.size()]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(ring.begin(), ring.end());
  const double TOP = 0.08, SLAB = 1.6, DOWN = -6;
  { Ring r2; for (const Pt& p : ring) r2.push_back({p.x, p.z}); capPolygon(out, r2, TOP, PLANK, surfaceTag("planks")); }
  double run = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const Pt a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
    const double nx = uz, nz = -ux;
    const bool shore = (a.lat + b.lat) / 2 < SHORE_LAT;
    out.quad({{{a.x, TOP, a.z}, {b.x, TOP, b.z}, {b.x, TOP - SLAB, b.z}, {a.x, TOP - SLAB, a.z}}}, {nx, 0, nz}, {{{0, 0}, {L, 0}, {L, SLAB}, {0, SLAB}}}, FASCIA, FIXED);
    if (shore) { run += L; continue; }
    const double ix = -nx * 0.2, iz = -nz * 0.2;
    for (double h : {0.5, 0.95}) strut(out, {a.x + ix, TOP + h, a.z + iz}, {b.x + ix, TOP + h, b.z + iz}, 0.12, 0.08, RAIL, FIXED, false);
    for (double s = std::fmod(2.4 - std::fmod(run, 2.4), 2.4); s < L; s += 2.4) {
      const double x = a.x + ux * s + ix, z = a.z + uz * s + iz;
      box(out, x, TOP + 0.5, z, 0.08, 0.5, 0.08, RAIL, FIXED);
    }
    for (double s = std::fmod(5 - std::fmod(run, 5), 5); s < L; s += 5) {
      const double x = a.x + ux * s - nx * 0.5, z = a.z + uz * s - nz * 0.5;
      prism(out, x, z, DOWN, TOP - SLAB + 0.2, 0.22, 7, PILE, FIXED);
      if (std::fmod(jsRound((run + s) / 5), 5) == 0 && L > 8) {
        const double lx = a.x + ux * s - nx * 0.6, lz = a.z + uz * s - nz * 0.6;
        prism(out, lx, lz, TOP, TOP + 0.4, 0.16, 8, IRON, FIXED);
        prism(out, lx, lz, TOP + 0.4, TOP + 3.6, 0.07, 8, IRON, FIXED);
        prism(out, lx, lz, TOP + 3.6, TOP + 4.1, 0.2, 8, {1.0, 0.92, 0.7}, EMIT, 0.14);
        prism(out, lx, lz, TOP + 4.1, TOP + 4.25, 0.24, 8, IRON, FIXED, 0.05);
      }
    }
    run += L;
  }
}

// ---- embarcadero-plaza.ts ----
inline void ball(MeshBuilder& out, double x, double y, double z, double r, const Rgb& c, double tag, int rings = 16, int segs = 26) {
  auto pt = [&](int i, int j) -> V3 {
    const double t = ((double)i / rings) * M_PI, a = ((double)j / segs) * M_PI * 2;
    return {x + r * jsSin(t) * jsCos(a), y + r * jsCos(t), z + r * jsSin(t) * jsSin(a)};
  };
  for (int i = 0; i < rings; i++) for (int j = 0; j < segs; j++) {
    const V3 p[4] = {pt(i, j), pt(i, j + 1), pt(i + 1, j + 1), pt(i + 1, j)};
    V3 m{0, 0, 0};
    for (const V3& q : p) m = {m[0] + q[0] / 4, m[1] + q[1] / 4, m[2] + q[2] / 4};
    out.quad({{p[0], p[3], p[2], p[1]}}, {m[0] - x, m[1] - y, m[2] - z}, UVQ, c, tag);
  }
}
inline void railingE(MeshBuilder& out, double x, double z0, double z1, double h) {
  const Rgb RAIL_BLUE{0.2, 0.38, 0.5};
  const double n = jsMax(2, jsRound((z1 - z0) / 1.4));
  for (int i = 0; i <= n; i++) box(out, x, h / 2, z0 + ((z1 - z0) * i) / n, 0.04, h / 2, 0.04, RAIL_BLUE, surfaceTag("metal"));
  const double zm = (z0 + z1) / 2, hz = (z1 - z0) / 2;
  box(out, x, h, zm, 0.03, 0.03, hz, RAIL_BLUE, surfaceTag("metal"));
  box(out, x, 0.25, zm, 0.025, 0.025, hz, RAIL_BLUE, surfaceTag("metal"));
  for (int i = 0; i < n; i++) {
    const double za = z0 + ((z1 - z0) * i) / n, zb = z0 + ((z1 - z0) * (i + 1)) / n;
    for (double f : {1.0 / 3, 2.0 / 3}) box(out, x, (h + 0.25) / 2, za + (zb - za) * f, 0.015, (h - 0.25) / 2, 0.015, RAIL_BLUE, surfaceTag("metal"));
  }
}
inline void drapeOn(MeshBuilder& out, const Fit& fit, size_t v0) {
  if (!fit.groundAt) return;
  for (size_t i = v0; i < out.positions.size(); i += 3) out.positions[i + 1] += fit.groundAt(out.positions[i], out.positions[i + 2]);
}
inline void bocceLanes(MeshBuilder& out, const Fit& fit) {
  const Rgb CONCRETE{0.72, 0.71, 0.68}, GRAVEL{0.52, 0.5, 0.45}, GRANITE{0.62, 0.61, 0.58};
  const size_t v0 = out.positions.size();
  const double conc = surfaceTag("concrete");
  const double L = 14, W = 2.1, K = 0.22;
  for (double zc : {-2.65, 2.65}) {
    out.quad({{{-L, 0.08, zc - W}, {L, 0.08, zc - W}, {L, 0.08, zc + W}, {-L, 0.08, zc + W}}}, {0, 1, 0}, UVQ, GRAVEL, conc);
    for (double s : {-1.0, 1.0}) box(out, 0, 0.13, zc + s * (W + K / 2), L + K, 0.13, K / 2, CONCRETE, conc);
    for (double s : {-1.0, 1.0}) box(out, s * (L + K / 2), 0.13, zc, K / 2, 0.13, W, CONCRETE, conc);
    for (double s : {-1.0, 1.0}) {
      railingE(out, s * (L + K / 2), zc - W, zc + W, 1.0);
      box(out, s * (L - 0.04), 0.3, zc, 0.04, 0.2, W, {0.5, 0.42, 0.32}, 0);
    }
  }
  const double bl[2][2] = {{-18.5, -4}, {18.5, 4}};
  for (const auto& p : bl) {
    box(out, p[0], 0.2, p[1], 0.85, 0.2, 0.85, {0.5, 0.49, 0.47}, conc);
    ball(out, p[0], 0.4 + 0.75, p[1], 0.78, GRANITE, conc);
  }
  drapeOn(out, fit, v0);
}

// ---- sausalito-docks.ts ----
inline void turned(MeshBuilder& out, double cx, double cy, double cz, double hx, double hy, double hz, double h, const Rgb& c, double tag = FIXED) {
  const double s = jsSin(h), co = jsCos(h);
  auto P = [&](double dx, double dy, double dz) -> V3 { return {cx + dx * co + dz * s, cy + dy, cz - dx * s + dz * co}; };
  struct F { std::array<V3, 4> q; V3 n; };
  const F faces[5] = {
    {{{P(-hx, hy, -hz), P(-hx, hy, hz), P(hx, hy, hz), P(hx, hy, -hz)}}, {0, 1, 0}},
    {{{P(-hx, -hy, hz), P(hx, -hy, hz), P(hx, hy, hz), P(-hx, hy, hz)}}, {s, 0, co}},
    {{{P(hx, -hy, -hz), P(-hx, -hy, -hz), P(-hx, hy, -hz), P(hx, hy, -hz)}}, {-s, 0, -co}},
    {{{P(hx, -hy, hz), P(hx, -hy, -hz), P(hx, hy, -hz), P(hx, hy, hz)}}, {co, 0, -s}},
    {{{P(-hx, -hy, -hz), P(-hx, -hy, hz), P(-hx, hy, hz), P(-hx, hy, -hz)}}, {-co, 0, s}},
  };
  for (const F& f : faces) out.quad(f.q, f.n, UVQ, c, tag);
}
inline void sausalitoHouseboatDocks(MeshBuilder& out, const Fit&) {
  const double ANCHOR_LAT = 37.861127, ANCHOR_LON = -122.481682;
  const double KX = 111320 * jsCos((ANCHOR_LAT * M_PI) / 180);
  const double KZ = 110540;
  static const std::vector<std::vector<std::array<double, 2>>> DOCKS = {
  {{37.8608972, -122.4827173}, {37.860834, -122.4825939}, {37.8607758, -122.4824803}, {37.8599895, -122.4831398}},
  {{37.8610397, -122.4829006}, {37.8611136, -122.4830368}, {37.8611514, -122.4831066}, {37.8602519, -122.4838785}, {37.8602099, -122.4837964}, {37.8601242, -122.4836391}, {37.8601207, -122.4835677}, {37.8599673, -122.4832748}},
  {{37.8607558, -122.4807662}, {37.8588178, -122.4824018}, {37.8588088, -122.4824095}, {37.8587944, -122.4824216}},
  {{37.859912, -122.479891}, {37.8599957, -122.4798173}, {37.8600985, -122.480005}, {37.8601862, -122.4801653}, {37.859391, -122.4808459}, {37.8593076, -122.4809173}},
  {{37.8590922, -122.4829503}, {37.8591317, -122.4829147}, {37.85917, -122.4828803}, {37.8597183, -122.482425}},
  {{37.8597219, -122.4821909}, {37.8596346, -122.4822607}, {37.8597183, -122.482425}, {37.8597685, -122.4825182}, {37.8598574, -122.4824462}},
  {{37.8577312, -122.4803724}, {37.8577694, -122.480339}, {37.8584215, -122.4797675}, {37.8587275, -122.4795781}, {37.858746, -122.4796123}, {37.8587741, -122.479664}, {37.8587787, -122.479672}, {37.8587881, -122.4796882}, {37.8588104, -122.4797267}, {37.8588456, -122.4797875}, {37.8588746, -122.4798376}, {37.8589084, -122.4798959}, {37.8590266, -122.4797795}},
  {{37.8588746, -122.4798376}, {37.858995, -122.4797307}},
  {{37.8588456, -122.4797875}, {37.8589564, -122.4796713}},
  {{37.8597895, -122.4794413}, {37.8599072, -122.4796467}},
  {{37.859391, -122.4808459}, {37.8592228, -122.4805307}},
  {{37.8597826, -122.4793114}, {37.8597115, -122.4792628}, {37.8595294, -122.4791386}},
  {{37.8597412, -122.4791861}, {37.8596784, -122.4791448}, {37.8595435, -122.479056}},
  {{37.8596998, -122.4790708}, {37.859662, -122.4790424}, {37.8595508, -122.4789591}},
  {{37.8596565, -122.4789603}, {37.8596253, -122.4789349}, {37.8595649, -122.4788857}},
  {{37.8596285, -122.4828259}, {37.8596659, -122.4829038}, {37.859673, -122.4829184}, {37.8592866, -122.4832315}, {37.8592421, -122.4831441}},
  {{37.8596905, -122.482836}, {37.859744, -122.4829426}, {37.8597625, -122.482927}, {37.8602416, -122.4825255}, {37.8602199, -122.4824672}, {37.859934, -122.4819066}},
  {{37.8588906, -122.482613}, {37.8590497, -122.4829214}, {37.8590832, -122.4829368}, {37.8591273, -122.4830206}},
  {{37.8591056, -122.4829375}, {37.8591194, -122.4827808}},
  {{37.85917, -122.4828803}, {37.8591194, -122.4827808}},
  {{37.8591192, -122.4829257}, {37.8591596, -122.4830029}},
  {{37.8590497, -122.4829214}, {37.8590632, -122.4827817}},
  {{37.8588088, -122.4824095}, {37.8589386, -122.4824581}},
  {{37.8589386, -122.4824581}, {37.858823, -122.4822406}},
  {{37.8602912, -122.48254}, {37.8601468, -122.4826623}, {37.8598658, -122.4829003}, {37.859771, -122.4829805}, {37.8597621, -122.4829881}, {37.8597543, -122.4829947}},
  {{37.8610428, -122.4817657}, {37.8603236, -122.4823804}, {37.8602638, -122.4824316}},
  {{37.8609851, -122.4811943}, {37.8600755, -122.4819646}, {37.8600498, -122.4819864}},
  {{37.8611085, -122.4818854}, {37.8610884, -122.4818489}, {37.8610428, -122.4817657}, {37.8610106, -122.4817041}, {37.8610188, -122.4816749}, {37.8611268, -122.4815857}},
  {{37.8610884, -122.4818489}, {37.8612178, -122.4817372}},
  {{37.861641, -122.4825906}, {37.8611136, -122.4830368}},
  {{37.8616944, -122.4826862}, {37.861641, -122.4825906}, {37.8615708, -122.4824649}},
  {{37.8600035, -122.4831849}, {37.8600805, -122.4833294}},
  {{37.8613968, -122.4821194}, {37.860834, -122.4825939}},
  {{37.8614625, -122.4822429}, {37.8613968, -122.4821194}, {37.8613291, -122.4819921}},
  {{37.8600985, -122.480005}, {37.8603612, -122.4800499}, {37.8603567, -122.4801037}},
  };
  const Rgb DECK{0.46, 0.4, 0.33}, FLOAT{0.78, 0.78, 0.76};
  for (const auto& line : DOCKS) {
    std::vector<P2> p;
    for (const auto& ll : line) p.push_back({(ll[1] - ANCHOR_LON) * KX, (ll[0] - ANCHOR_LAT) * KZ});
    for (size_t i = 1; i < p.size(); i++) {
      const P2 a = p[i - 1], b = p[i];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 0.3) continue;
      const double h = jsAtan2(b.x - a.x, b.z - a.z);
      const double cx = (a.x + b.x) / 2, cz = (a.z + b.z) / 2;
      turned(out, cx, -0.25, cz, 1.2, 0.3, L / 2 + 0.6, h, FLOAT);
      turned(out, cx, 0.08, cz, 1.1, 0.08, L / 2 + 0.55, h, DECK, surfaceTag("planks"));
    }
  }
  if (!harbour::SINK) return;
  // the port's own: homes and yachts in rows down both sides of each dock, stern to it, clear of each other, of every dock and of the houseboats OSM has (geo/boat_fleet4.hpp)
  const double PITCH = 8.8, R = 3.5, HOMES = .72; std::vector<P2> taken; std::vector<std::pair<P2, P2>> legs;
  for (const auto& line : DOCKS) for (size_t i = 1; i < line.size(); i++) legs.push_back({{(line[i - 1][1] - ANCHOR_LON) * KX, (line[i - 1][0] - ANCHOR_LAT) * KZ}, {(line[i][1] - ANCHOR_LON) * KX, (line[i][0] - ANCHOR_LAT) * KZ}});
  for (const P2& c : {P2{-3, -2}, P2{-7.6, -8.5}, P2{1.6, 4.5}, P2{-114, -143}, P2{-85, -98}}) for (int k = 0; k < 2; k++) taken.push_back({c.x + k * 2.0, c.z});
  for (int k = 0; k < 6; k++) for (int j : {-1, 0, 1}) taken.push_back({-3 - .82 * (14 + 7 * k) + j * 3.4, -2 + .57 * (14 + 7 * k) + j * 4.9});   // the view of the Taj Mahal houseboat's front stays open
  const auto off = [](P2 p, P2 a, P2 b) { const double dx = b.x - a.x, dz = b.z - a.z, t = std::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / std::max(dx * dx + dz * dz, 1e-9), 0.0, 1.0); return std::hypot(p.x - a.x - t * dx, p.z - a.z - t * dz); };
  for (const auto& g : legs) { const double dx = g.second.x - g.first.x, dz = g.second.z - g.first.z, L = std::hypot(dx, dz); if (L < 12) continue; const int n = (int)(L / PITCH); for (int k = 0; k < n; k++) for (int s : {-1, 1}) {
    const double nx = s * dz / L, nz = -s * dx / L, t = (k + .5) / n, X = g.first.x + dx * t, Z = g.first.z + dz * t; const auto h = [&](double a) { const double v = std::sin(X * a + Z * 78.233 + s) * 43758.5453; return v - std::floor(v); };
    const bool home = h(12.9898) < HOMES; const int kind = home ? 4 + (int)(h(3.71) * 5) % 5 : h(5.13) < .7 ? 0 : 1; const double len = kind == 8 ? 16 : home ? 12 + 2.5 * h(9.2) : 10 + 3 * h(9.2), out_ = 1.6 + len / 2; P2 c[3]; bool ok = true;
    for (int q = 0; q < 3; q++) { const double r = out_ + (q - 1) * (len / 2 - R); c[q] = {X + nx * r, Z + nz * r}; for (const P2& o : taken) ok &= std::hypot(o.x - c[q].x, o.z - c[q].z) > 2 * R; for (const auto& e : legs) if (&e != &g) ok &= off(c[q], e.first, e.second) > R + 1.2; }
    if (!ok) continue; for (const P2& q : c) taken.push_back(q); harbour::SINK->push_back({kind, len, X + nx * out_, Z + nz * out_, std::atan2(nx, nz), std::floor(h(7.77) * 1e6)}); } }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "fireboatStation") fireboatStation(out, f);
  else if (k == "fortPoint") fortPoint(out, f);
  else if (k == "bankOfCalifornia") bankOfCalifornia(out, f);
  else if (k == "tunnelPortal") tunnelPortal(out, f);
  else if (k == "rampPortal") rampPortal(out, f);
  else if (k == "tiburonDepot") tiburonDepot(out, f);
  else if (k == "transbayBusRampBridge") transbayBusRampBridge(out, f);
  else if (k == "hydeStreetPier") hydeStreetPier(out, f);
  else if (k == "bocceLanes") bocceLanes(out, f);
  else if (k == "sausalitoHouseboatDocks") sausalitoHouseboatDocks(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) {
  return k == "fireboatStation" || k == "fortPoint" || k == "bankOfCalifornia" || k == "tunnelPortal" || k == "rampPortal" || k == "tiburonDepot" ||
         k == "transbayBusRampBridge" || k == "hydeStreetPier" || k == "bocceLanes" || k == "sausalitoHouseboatDocks";
}

}  // namespace sf_lmt5_small2_ts
}  // namespace geo
