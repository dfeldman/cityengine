// landmarks/sf/showpieces/de-young-building.ts — deYoungBuilding (lmSPb). Line by line; `// de-young-building.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "parts.hpp"
#include "sf_lmt9_common.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace spb {
namespace de_young_ts {

// de-young-building.ts:39
constexpr double FIXED_ = 0;
inline double Tbrick() { return surfaceTag("brick"); }
inline double Tstone() { return surfaceTag("ashlar"); }
inline double Trock() { return surfaceTag("ashlar"); }
inline double Tglass() { return surfaceTag("glass"); }
inline double Tcopper() { return surfaceTag("copper"); }
inline double Tstucco() { return surfaceTag("stucco"); }
inline double Tmetal() { return surfaceTag("metal"); }
// de-young-building.ts:46
inline const Rgb BRICK{0.6, 0.33, 0.27};
inline const Rgb SPANDREL{0.5, 0.27, 0.23};
inline const Rgb PIER{0.63, 0.35, 0.28};
inline const Rgb STONE{0.58, 0.43, 0.37};
inline const Rgb STONE_DARK{0.45, 0.33, 0.29};
inline const Rgb CARVED{0.66, 0.5, 0.42};
inline const Rgb COPPER{0.36, 0.47, 0.42};
inline const Rgb GLASS{0.17, 0.2, 0.22};
inline const Rgb SHOP{0.13, 0.15, 0.17};
inline const Rgb SASH{0.8, 0.77, 0.7};
inline const Rgb DOOR{0.2, 0.15, 0.13};
inline const Rgb RENDER{0.88, 0.8, 0.64};
inline const Rgb RENDER_SHADE{0.76, 0.68, 0.54};
inline const Rgb TGLASS{0.27, 0.33, 0.4};
inline const Rgb DARK{0.2, 0.2, 0.22};
inline const Rgb ROOF{0.45, 0.45, 0.46};

// de-young-building.ts:65
struct Ys { double shop, f2, course1, brick, course2, arcade, spring, arcTop, f9, course4, f10, cornice, roof; };
inline const Ys Y{5.0, 5.8, 9.4, 10.1, 17.6, 18.3, 30.0, 33.0, 33.6, 37.1, 37.6, 44.8, 46.2};
constexpr double TOWER_TOP = 94.6;
constexpr double TFLOOR = 3.6;

// de-young-building.ts:85
struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline Fr frameOf(const P2& a, const P2& b) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {a.x, a.z, tx, tz, tz, -tx, L};
}
inline V3 P(const Fr& f, double u, double o, double y) { return {f.ox + f.tx * u + f.nx * o, y, f.oz + f.tz * u + f.nz * o}; }
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// de-young-building.ts:97
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
// de-young-building.ts:106
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
// de-young-building.ts:110
inline void archHead(MeshBuilder& out, const Fr& f, double u, double o, double spring, double r, const Rgb& c, double tag = FIXED_, int seg = 6) {
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    out.quad({P(f, u, o, spring), P(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r), P(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), P(f, u, o, spring)},
             V3{f.nx, 0, f.nz}, UV, c, tag);
  }
}
// de-young-building.ts:120
inline void windowAt(MeshBuilder& out, const Fr& f, double u, double w, double y0, double y1, int lights, const Rgb& glass = GLASS, const Rgb& sash = SASH) {
  panel(out, f, u - w / 2, u + w / 2, 0.03, y0, y1, glass, Tglass());
  for (int k = 1; k < lights; k++) {
    const double m = u - w / 2 + (w * k) / lights;
    panel(out, f, m - 0.06, m + 0.06, 0.05, y0, y1, sash);
  }
}
// de-young-building.ts:129
inline void course(MeshBuilder& out, const Fr& f, double y0, double y1, double o, const Rgb& c, double tag) {
  slab(out, f, -0.05, f.L + 0.05, -0.2, o, y0, y1, c, tag, true);
}

// de-young-building.ts:136
inline void shell(MeshBuilder& out, const Fr& f, bool street) {
  const double L = f.L;
  if (street) {
    panel(out, f, 0, L, 0, 0, Y.brick, STONE, Trock());
    for (double y = 0.75; y < Y.course1 - 0.2; y += 0.75) panel(out, f, 0, L, 0.015, y - 0.05, y + 0.05, STONE_DARK);
    panel(out, f, 0, L, 0, Y.brick, Y.cornice, BRICK, Tbrick());
    course(out, f, Y.course1, Y.brick, 0.25, STONE, Tstone());
    course(out, f, Y.course2, Y.arcade, 0.2, STONE, Tstone());
    course(out, f, Y.arcTop, Y.f9, 0.2, STONE, Tstone());
    course(out, f, Y.course4, Y.f10, 0.15, STONE, Tstone());
  } else {
    panel(out, f, 0, L, 0, 0, Y.cornice, BRICK, Tbrick());
  }
  panel(out, f, 0, L, 0.06, Y.cornice - 0.9, Y.cornice - 0.6, SPANDREL);
  slab(out, f, -0.4, L + 0.4, -0.2, street ? 0.75 : 0.45, Y.cornice, Y.cornice + 0.55, COPPER, Tcopper(), true);
  slab(out, f, -0.2, L + 0.2, -0.2, 0.35, Y.cornice + 0.55, Y.roof, COPPER, Tcopper());
}

// de-young-building.ts:161
inline void bays(MeshBuilder& out, const Fr& f, double n, bool skipGround = false) {
  const double e = 0.55;
  const double pw = 0.9;
  const double step = (f.L - 2 * e) / n;
  for (int k = 0; k <= n; k++) {
    const double u = e + k * step;
    slab(out, f, u - pw / 2, u + pw / 2, 0, 0.18, 0, Y.course1, STONE, Trock());
    slab(out, f, u - pw / 2, u + pw / 2, 0, 0.25, Y.arcade, Y.spring, PIER, Tbrick());
    slab(out, f, u - pw / 2 - 0.1, u + pw / 2 + 0.1, 0, 0.32, Y.spring, Y.spring + 0.35, STONE, Tstone(), true);
  }
  for (int k = 0; k < n; k++) {
    const double u = e + (k + 0.5) * step;
    const double cw = step - pw;
    const int lights = cw > 4.6 ? 3 : 2;
    if (!skipGround) {
      windowAt(out, f, u, cw - 0.5, 0.6, Y.shop, lights, SHOP);
      panel(out, f, u - cw / 2 + 0.25, u + cw / 2 - 0.25, 0.04, Y.shop - 0.12, Y.shop, STONE_DARK);
    }
    const double pair = std::min(1.5, (cw - 0.9) / 2);
    for (double s : {-1.0, 1.0}) windowAt(out, f, u + s * (pair / 2 + 0.25), pair, Y.f2, Y.course1 - 0.6, 2);
    for (double y0 : {Y.brick + 1.0, Y.brick + 4.7}) for (double s : {-1.0, 1.0}) windowAt(out, f, u + s * (pair / 2 + 0.25), pair, y0, y0 + 2.3, 2);
    const double aw = cw - 0.3;
    panel(out, f, u - aw / 2, u + aw / 2, 0.01, Y.arcade, Y.spring, SPANDREL, Tbrick());
    for (int fl = 0; fl < 3; fl++) {
      const double y0 = Y.arcade + 0.6 + fl * 2.9;
      windowAt(out, f, u, aw - 0.4, y0, y0 + 2.1, lights);
    }
    const double r = aw / 2;
    archHead(out, f, u, 0.02, Y.spring + 0.35, r + 0.05, STONE, Tstone(), 7);
    windowAt(out, f, u, aw - 0.4, Y.arcade + 9.3, Y.spring + 0.35, lights);
    archHead(out, f, u, 0.04, Y.spring + 0.35, r - 0.35, GLASS, Tglass(), 7);
    for (double s : {-1.0, 1.0}) windowAt(out, f, u + s * (pair / 2 + 0.3), pair, Y.f9 + 0.7, Y.course4 - 0.5, 2);
    slab(out, f, u - 0.17, u + 0.17, 0, 0.14, Y.f9 + 0.4, Y.course4 - 0.2, PIER, Tbrick());
    const double tw = std::min(cw - 0.8, 3.6);
    for (double y0 : {Y.f10 + 0.7, Y.f10 + 4.2}) windowAt(out, f, u, tw, y0, y0 + 2.1, 3);
  }
}

// de-young-building.ts:210
inline void cantedBay(MeshBuilder& out, const Fr& f) {
  const double m = f.L / 2;
  const double r = 1.7;
  slab(out, f, m - r - 0.7, m + r + 0.7, 0, 0.3, 0, Y.course1, STONE, Trock());
  archHead(out, f, m, 0.31, 3.6, r + 0.5, STONE_DARK, Trock(), 8);
  panel(out, f, m - r, m + r, 0.32, 0, 3.6, DOOR);
  archHead(out, f, m, 0.33, 3.6, r, DOOR, FIXED_, 8);
  panel(out, f, m - r, m + r, 0.34, 3.0, 3.12, SASH);
  slab(out, f, m - 2.4, m + 2.4, 0, 1.1, Y.course1 - 0.3, Y.brick, STONE, Tstone(), true);
  slab(out, f, m - 2.4, m + 2.4, 0.95, 1.1, Y.brick, Y.brick + 1.0, STONE, Tstone());
  for (double s : {-1.0, 1.0}) {
    const double u = m + s * 1.75;
    slab(out, f, u - 0.32, u + 0.32, 0, 0.25, Y.brick + 1.0, Y.spring + 0.4, STONE, Tstone());
    for (double y = Y.brick + 3.4; y < Y.spring; y += 3.6) panel(out, f, u - 0.26, u + 0.26, 0.26, y, y + 0.9, CARVED);
  }
  for (double y = Y.brick + 1.3; y < Y.spring - 2; y += 3.7) windowAt(out, f, m, 1.7, y, y + 2.4, 2);
  windowAt(out, f, m, 1.7, Y.spring - 1.4, Y.spring + 0.8, 2);
  archHead(out, f, m, 0.03, Y.spring + 0.8, 0.95, STONE, Tstone(), 6);
  archHead(out, f, m, 0.04, Y.spring + 0.8, 0.85, GLASS, Tglass(), 6);
  panel(out, f, m - 1.2, m + 1.2, 0.03, Y.f9 + 0.1, Y.f9 + 0.55, CARVED);
  for (double s : {-1.0, 1.0}) windowAt(out, f, m + s * 0.85, 1.2, Y.f9 + 0.7, Y.course4 - 0.5, 2);
  for (double y0 : {Y.f10 + 0.7, Y.f10 + 4.2}) windowAt(out, f, m, 2.6, y0, y0 + 2.1, 3);
}

// de-young-building.ts:240
inline void partyWall(MeshBuilder& out, const Fr& f) {
  shell(out, f, false);
  if (f.L < 4) return;
  const double n = std::max(1.0, std::floor(f.L / 3.5));
  const double step = f.L / n;
  for (int k = 0; k < n; k++) {
    const double u = (k + 0.5) * step;
    for (double y0 : {Y.f9 + 0.7, Y.f10 + 0.7, Y.f10 + 4.2}) windowAt(out, f, u, 1.3, y0, y0 + 2.0, 2);
  }
}

// de-young-building.ts:254
inline void towerTier(MeshBuilder& out, const std::vector<P2>& ring, double y0, double y1, bool last) {
  const size_t n = ring.size();
  for (size_t i = 0; i < n; i++) {
    const Fr f = frameOf(ring[i], ring[(i + 1) % n]);
    if (f.L < 0.5) continue;
    panel(out, f, 0, f.L, 0, y0, y1, RENDER, Tstucco());
    const double floors = std::max(1.0, jsRound((y1 - y0) / TFLOOR));
    const double fh = (y1 - y0) / floors;
    const double bays = std::max(1.0, jsRound(f.L / 4.2));
    const double bw = f.L / bays;
    if (f.L > 2.5) {
      for (int k = 0; k < bays; k++) {
        const double u = (k + 0.5) * bw;
        if (k > 0) panel(out, f, k * bw - 0.2, k * bw + 0.2, 0.06, y0, y1, RENDER_SHADE, Tstucco());
        for (int fl = 0; fl < floors; fl++) {
          const double ya = y0 + fl * fh + 0.85;
          windowAt(out, f, u, std::min(3.3, bw - 0.9), ya - 0.15, ya + 2.0, 3, TGLASS, RENDER);
        }
      }
    }
    for (int fl = 3; fl < floors; fl += 3) slab(out, f, -0.1, f.L + 0.1, -0.1, 0.4, y0 + fl * fh - 0.15, y0 + fl * fh + 0.15, DARK, Tmetal(), true);
    const double d = last ? 1.3 : 0.95;
    slab(out, f, -d, f.L + d, -0.3, d, y1 - 0.15, y1 + 0.35, DARK, Tmetal(), true);
  }
}

// de-young-building.ts:284
inline void deYoungBuilding(MeshBuilder& out, const Fit& fit) {
  const std::vector<P2> raw = fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : std::vector<P2>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  std::vector<P2> ring0 = raw;
  if (!(area >= 0)) std::reverse(ring0.begin(), ring0.end());
  const std::vector<P2> ring = lmt9::simplifyRing(ring0, 0.4);
  const int n = (int)ring.size();
  int k0 = 0;
  for (int i = 0; i < n; i++) if (frameOf(ring[i], ring[(i + 1) % n]).L > frameOf(ring[k0], ring[(k0 + 1) % n]).L) k0 = i;
  // de-young-building.ts:295 — 0 kearny, 1 corner, 2 canted, 3 market, 4 party
  auto role = [&](int i) -> int {
    const int d = (i - k0 + n) % n;
    if (d == 0) return 0;
    const double L = frameOf(ring[i], ring[(i + 1) % n]).L;
    if (d == 1) return 1;
    if (d == 2) return L < 10 ? 2 : 3;
    if (d == 3 && frameOf(ring[(k0 + 2) % n], ring[(k0 + 3) % n]).L < 10) return 3;
    return 4;
  };
  for (int i = 0; i < n; i++) {
    const Fr f = frameOf(ring[i], ring[(i + 1) % n]);
    const int r = role(i);
    if (r == 4) { partyWall(out, f); continue; }
    shell(out, f, true);
    if (r == 2) { cantedBay(out, f); continue; }
    const double nb = r == 1 ? 2 : std::max(1.0, jsRound((f.L - 1.1) / (r == 3 ? 4.5 : 5)));
    bays(out, f, nb);
  }
  capPolygon(out, ring, Y.roof, ROOF, Tmetal());

  // de-young-building.ts:316
  const std::vector<P2> base = lmt9::simplifyRing(ring0, 1.6);
  std::vector<P2> cur = geo::offsetRing(base, -0.6);
  const double steps[5] = {Y.roof, 64.2, 75.0, 85.8, TOWER_TOP};
  for (int s = 0; s < 4; s++) {
    if (s > 0) {
      std::vector<P2> next = geo::offsetRing(cur, -(s == 3 ? 1.6 : 1.1));
      capPolygon(out, cur, steps[s] + 0.35, DARK, Tmetal());
      cur = next;
    }
    towerTier(out, cur, steps[s], steps[s + 1], s == 3);
  }
  capPolygon(out, cur, TOWER_TOP + 0.35, ROOF, Tmetal());
  const std::vector<P2> plant = geo::offsetRing(cur, -3.2);
  const size_t pn = plant.size();
  for (size_t i = 0; i < pn; i++) {
    const Fr f = frameOf(plant[i], plant[(i + 1) % pn]);
    panel(out, f, 0, f.L, 0, TOWER_TOP + 0.35, TOWER_TOP + 3.4, RENDER_SHADE, Tstucco());
    slab(out, f, -0.4, f.L + 0.4, -0.2, 0.4, TOWER_TOP + 3.4, TOWER_TOP + 3.7, DARK, Tmetal());
  }
  capPolygon(out, plant, TOWER_TOP + 3.7, DARK, Tmetal());
}

}  // namespace de_young_ts
}  // namespace spb
}  // namespace geo
