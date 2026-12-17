// landmarks/paris/minor/quarter.ts — ceinturePavilion, extensionDrums, bergeresCupolas, tourBoucry, aubervilliersWarehouse, aubervilliersShed,
// puteauxCemetery, valDeGraceCloitre. `// quarter.ts:N` tags. File-local names in geo::quarter_ts. Uses paris_museums_modern.hpp (wound, hull).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_museums_modern.hpp"

namespace geo {
namespace quarter_ts {
inline const std::array<V2, 4> UV{{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}};
// quarter.ts:12 — a ring for a builder fitted to OSM, or the fit's box in a test
inline Ring ringOf(const Fit& fit) {
  if (fit.ring && fit.ring->size() >= 3) return *fit.ring;
  return Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
}
// quarter.ts:243 — rows of graves: [row, from, to]
inline const std::vector<double> ROWS = {-28,4,6,-28,11,12,-27,3,6,-27,11,15,-27,20,20,-26,3,6,-26,11,15,-26,20,22,-25,2,6,-25,11,15,-25,20,23,-24,2,6,-24,11,15,-24,20,23,-23,2,6,-23,11,15,-23,20,23,-23,28,30,-22,14,15,-22,20,23,-22,28,30,-21,35,35,-20,35,35,-19,-3,-2,-19,2,6,-19,11,15,-19,19,23,-19,28,30,-19,35,35,-18,-3,-2,-18,2,6,-18,11,15,-18,19,23,-18,28,30,-17,-4,-2,-17,2,6,-17,11,15,-17,19,23,-17,28,30,-16,-5,-2,-16,2,6,-16,11,15,-16,19,23,-16,28,30,-15,-5,-2,-15,2,6,-15,11,15,-15,19,23,-15,28,30,-11,-6,-2,-11,2,6,-11,10,15,-11,19,23,-11,28,30,-10,-6,-2,-10,2,6,-10,10,15,-10,19,23,-10,28,30,-9,-6,-2,-9,2,6,-9,10,15,-9,19,23,-9,28,30,-8,-6,-2,-8,2,6,-8,11,15,-8,19,23,-8,28,30,-7,-6,-2,-7,2,6,-7,11,15,-7,19,23,-7,28,30,-4,-6,-2,-4,2,6,-4,11,15,-4,19,23,-4,28,30,-3,-6,-2,-3,2,6,-3,11,15,-3,19,23,-3,28,30,-2,-6,-2,-2,2,6,-2,11,15,-2,19,23,-2,28,30,-1,-6,-2,-1,2,6,-1,11,15,-1,19,23,-1,28,30,0,-6,-3,0,2,6,0,11,15,0,19,23,0,28,30,3,19,23,3,28,30,4,-7,-3,4,2,6,4,10,14,4,19,23,4,28,30,5,-7,-3,5,2,6,5,10,14,5,19,23,5,28,30,6,-7,-3,6,2,6,6,10,14,6,19,23,6,28,30,7,-7,-3,7,2,6,7,10,14,7,19,23,7,28,30,11,-7,-3,11,2,6,11,10,14,11,19,23,11,28,30,12,-7,-3,12,2,6,12,10,14,12,19,23,12,28,30,13,-7,-3,13,2,6,13,10,14,13,19,23,13,28,30,14,-4,-3,14,2,6,14,10,14,14,19,23,14,28,30,15,2,6,15,10,14,15,19,23,15,28,30,16,19,23,16,28,30};
}  // namespace quarter_ts

// quarter.ts:22 — #11 a pavilion on a bridge over the Petite Ceinture
inline void ceinturePavilion(MeshBuilder& out, const Fit& fit) {
  using namespace quarter_ts;
  const double g = fit.grade.value_or(0.5);
  const double hx = jsMax(fit.hx, 10), hz = jsMax(fit.hz, 5);
  const double yD = g + 3.4, yE = g + 9.6, yR = g + 11.6;
  const Rgb CONC = hex("#a5a29a"), PALE = hex("#c9bfa6"), SLATE = hex("#3a3f46"), GLASS = hex("#47606e"), STEEL = hex("#9aa0a2"), DECK = hex("#a39783");
  const double gl = surfaceTag("glass"), met = surfaceTag("metal");
  auto q = [&](const std::array<V3, 4>& p, const V3& n, const Rgb& c, double tag = 0) { out.quad(p, n, UV, c, tag); };
  // quarter.ts:29 — the deck on its piers, the whole length
  block(out, -hx, hx, -hz, hz, yD - 0.8, yD, CONC);
  for (double x : {-hx + 2, -hx * 0.35, hx * 0.3, hx - 2}) for (double z : {-hz + 1.5, hz - 1.5}) block(out, x - 0.5, x + 0.5, z - 0.5, z + 0.5, 0, yD - 0.8, shade(CONC, 0.85));
  q({{V3{-hx, yD + 0.05, -hz}, V3{hx, yD + 0.05, -hz}, V3{hx, yD + 0.05, hz}, V3{-hx, yD + 0.05, hz}}}, V3{0, 1, 0}, DECK);
  // quarter.ts:33 — the terrace's rail, along the three open sides
  const double xS = -hx * 0.05;
  const double RAIL[3][4] = {{-hx, -hz, xS, -hz}, {-hx, hz, xS, hz}, {-hx, -hz, -hx, hz}};
  for (const auto& r : RAIL) {
    const double a0 = r[0], a1 = r[1], b0 = r[2], b1 = r[3];
    beam(out, V3{a0, yD + 1.1, a1}, V3{b0, yD + 1.1, b1}, 0.04, STEEL);
    const double L = jsHypot({b0 - a0, b1 - a1}), n = jsRound(L / 2);
    for (int i = 0; i <= n; i++) { const double x = a0 + ((b0 - a0) * i) / n, z = a1 + ((b1 - a1) * i) / n; block(out, x - 0.03, x + 0.03, z - 0.03, z + 0.03, yD, yD + 1.1, STEEL); }
  }
  // quarter.ts:39 — the hall: glass on every side between slim frames, a band of pale panel over it
  const double x0 = xS, x1 = hx - 0.6, z0 = -hz + 1.8, z1 = hz - 1.8;
  const double ZS[2][2] = {{z0, -1}, {z1, 1}};
  for (const auto& zs : ZS) {
    const double z = zs[0], s = zs[1];
    q({{V3{x0, yD, z}, V3{x1, yD, z}, V3{x1, yE - 1.5, z}, V3{x0, yE - 1.5, z}}}, V3{0, 0, s}, GLASS, gl);
    q({{V3{x0, yE - 1.5, z}, V3{x1, yE - 1.5, z}, V3{x1, yE, z}, V3{x0, yE, z}}}, V3{0, 0, s}, PALE, met);
    for (double x = x0; x <= x1 + 0.01; x += 3) block(out, x - 0.05, x + 0.05, z - 0.05, z + 0.05, yD, yE - 1.5, STEEL);
  }
  const double XS[2][2] = {{x0, -1}, {x1, 1}};
  for (const auto& xs : XS) {
    const double x = xs[0], s = xs[1];
    q({{V3{x, yD, z0}, V3{x, yD, z1}, V3{x, yE - 1.5, z1}, V3{x, yE - 1.5, z0}}}, V3{s, 0, 0}, GLASS, gl);
    q({{V3{x, yE - 1.5, z0}, V3{x, yE - 1.5, z1}, V3{x, yE, z1}, V3{x, yE, z0}}}, V3{s, 0, 0}, PALE, met);
  }
  // quarter.ts:50 — the three dark gabled roofs, their ridges across the hall, on a soffit that sweeps out over the glass
  const int n = 3;
  const double w = (x1 - x0) / n;
  for (int i = 0; i < n; i++) {
    const double a = x0 + i * w, b = a + w, m = a + w / 2;
    q({{V3{a, yE, -hz}, V3{m, yR, -hz}, V3{m, yR, hz}, V3{a, yE, hz}}}, V3{-0.5, 0.85, 0}, SLATE, met);
    q({{V3{m, yR, -hz}, V3{b, yE, -hz}, V3{b, yE, hz}, V3{m, yR, hz}}}, V3{0.5, 0.85, 0}, shade(SLATE, 0.9), met);
    const double ZZ[2][2] = {{-hz, -1}, {hz, 1}};
    for (const auto& zz : ZZ) { const double z = zz[0], s = zz[1]; q({{V3{a, yE, z}, V3{b, yE, z}, V3{m, yR, z}, V3{m, yR, z}}}, V3{0, 0, s}, PALE, met); }
  }
  const double ZS2[2][2] = {{z0, -1}, {z1, 1}};
  for (const auto& zz : ZS2) {
    const double z0s = zz[0], s = zz[1];
    // quarter.ts:62 — the curved soffit, in three leaning planes from the glass's head out to the eave
    const double prof[4][2] = {{0, yE - 2.6}, {0.5, yE - 1.4}, {1.1, yE - 0.5}, {1.8, yE}};
    for (int k = 0; k + 1 < 4; k++) {
      const double d0 = prof[k][0], y0 = prof[k][1], d1 = prof[k + 1][0], y1 = prof[k + 1][1];
      q({{V3{x0, y0, z0s + s * d0}, V3{x1, y0, z0s + s * d0}, V3{x1, y1, z0s + s * d1}, V3{x0, y1, z0s + s * d1}}}, V3{0, -0.8, s * 0.5}, hex("#b3a78d"), met);
    }
  }
  // quarter.ts:68 — the terrace's planters, from the aerial
  const double PL[3][4] = {{-hx * 0.7, 0, 3.6, 2.4}, {-hx * 0.35, -3, 2.6, 1.6}, {-hx * 0.35, 3.5, 2.2, 2}};
  for (const auto& pl : PL) {
    const double x = pl[0], z = pl[1], a = pl[2], b = pl[3];
    block(out, x - a, x + a, z - b, z + b, yD, yD + 0.45, hex("#8a7a60"));
    q({{V3{x - a + 0.2, yD + 0.5, z - b + 0.2}, V3{x + a - 0.2, yD + 0.5, z - b + 0.2}, V3{x + a - 0.2, yD + 0.5, z + b - 0.2}, V3{x - a + 0.2, yD + 0.5, z + b - 0.2}}}, V3{0, 1, 0}, hex("#57713f"), surfaceTag("foliage"));
  }
}

// quarter.ts:83 — #14 the red round drums
inline void extensionDrums(MeshBuilder& out, const Fit& fit) {
  using namespace quarter_ts;
  const double g = fit.grade.value_or(0.5);
  const Rgb RED = hex("#a63f2c"), CAP = hex("#e2d8bf"), GLASS = hex("#7d98a4");
  const double brick = surfaceTag("terracotta"), gl = surfaceTag("glass");
  const double DR[3][5] = {{20.3, 4.9, 9.4, 21.5, 0}, {-36.8, -45.4, 10, 21.5, 0}, {38.8, 45.5, 8, 26, 1}};
  for (const auto& d : DR) {
    const double x = d[0], z = d[1], r = d[2], h = d[3];
    const bool lattice = d[4] != 0;
    prism(out, x, z, 0, g + h, r, 24, RED, brick, r, false);
    for (double y : {5.0, 10.0, 15.0, 20.0}) prism(out, x, z, g + y - 0.18, g + y + 0.18, r + 0.12, 24, shade(CAP, 0.95), 0, r + 0.12, false);
    prism(out, x, z, g + h, g + h + 0.7, r + 0.35, 24, CAP, 0, r + 0.35, true);
    if (lattice) {
      // quarter.ts:92 — the open lattice of its top
      for (int i = 0; i < 12; i++) {
        const double a = ((double)i / 12) * M_PI * 2;
        beam(out, V3{x + jsCos(a) * r, g + h + 0.7, z + jsSin(a) * r}, V3{x + jsCos(a + 0.5) * r, g + h + 4, z + jsSin(a + 0.5) * r}, 0.08, RED);
      }
      prism(out, x, z, g + h + 3.9, g + h + 4.3, r + 0.1, 24, RED, brick, r + 0.1, false);
    } else {
      // quarter.ts:98 — the half-moon glazed light
      const int n = 8;
      for (int i = 0; i < n; i++) {
        const double a0 = ((double)i / n) * M_PI, a1 = ((double)(i + 1) / n) * M_PI;
        auto P = [&](double a, double rr, double y) -> V3 { return V3{x + jsCos(a + 0.7) * rr, y, z + jsSin(a + 0.7) * rr}; };
        out.quad({{P(a0, r * 0.25, g + h + 2.2), P(a0, r * 0.8, g + h + 0.75), P(a1, r * 0.8, g + h + 0.75), P(a1, r * 0.25, g + h + 2.2)}},
                 V3{jsCos((a0 + a1) / 2 + 0.7) * 0.6, 0.8, jsSin((a0 + a1) / 2 + 0.7) * 0.6}, UV, GLASS, gl);
      }
    }
  }
}

// quarter.ts:107
inline const double CUPOLA_DECK = 24.7, CUPOLA_Z = 3, SUBLIME_DECK = 47.3;
inline const double CUPOLA_X[2] = {-11, 8};
// quarter.ts:114 — #17 the two gilded cupolas and Le Sublime's copper pavilion
inline void bergeresCupolas(MeshBuilder& out, const Fit& fit) {
  const double g = fit.grade.value_or(0.5);
  const Rgb GOLD = hex("#c79a3f"), STONE = hex("#e4dac4"), COPPER = hex("#6f9a8a");
  const double y = g + CUPOLA_DECK;
  for (double x : CUPOLA_X) {
    prism(out, x, CUPOLA_Z, y, y + 3.2, 3.1, 12, STONE, 0, 3.1, false);
    dome(out, x, CUPOLA_Z, y + 3.2, 3.1, 3.2, GOLD, 12);
    prism(out, x, CUPOLA_Z, y + 6.3, y + 8, 0.34, 6, GOLD, 0, 0.08);
  }
  // quarter.ts:124 — Le Sublime's point: a square copper pavilion
  const double X = -106, Z = 104, Y = g + SUBLIME_DECK + 4;
  block(out, X - 7, X + 7, Z - 7, Z + 7, Y - 4, Y + 0.6, STONE);
  dome(out, X, Z, Y + 0.6, 7.6, 5.5, COPPER, 8);
  prism(out, X, Z, Y + 6, Y + 9, 1.1, 8, STONE, 0, 0.9);
  dome(out, X, Z, Y + 9, 1.15, 1.2, COPPER, 8);
}

// quarter.ts:137 — #31 the Tour Boucry: every floor a white balcony slab running round, dark behind
inline void tourBoucry(MeshBuilder& out, const Fit& fit) {
  using namespace quarter_ts;
  const Ring ring = modern_ts::wound({ringOf(fit)})[0];
  const double H = 99, F = 30, s = (H - 3.4) / F;
  const Rgb WHITE = hex("#e4e2da"), DARK = hex("#3a4148"), PALE = hex("#cfccc2");
  const double gl = surfaceTag("glass");
  const Ring edge = offsetRing(ring, 0.05);
  const Ring core = offsetRing(ring, -1.2);
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) {
    const P2 a = edge[i], b = edge[(i + 1) % n], c0 = core[i], c1 = core[(i + 1) % n];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
    // quarter.ts:150 — the dark wall, set back behind the balconies: one sheet, floor to roof
    out.quad({{V3{c0.x, 3.4, c0.z}, V3{c1.x, 3.4, c1.z}, V3{c1.x, H, c1.z}, V3{c0.x, H, c0.z}}}, V3{nx, 0, nz}, UV, DARK, gl);
    const double fins = jsMax(1, jsRound(L / 3.5));
    for (int f = 0; f <= F; f++) {
      const double y = 3.4 + f * s;
      // quarter.ts:155 — the slab: its white lip, with a parapet's height, and its top seen from above
      out.quad({{V3{a.x, y - 0.25, a.z}, V3{b.x, y - 0.25, b.z}, V3{b.x, y + 0.85, b.z}, V3{a.x, y + 0.85, a.z}}}, V3{nx, 0, nz}, UV, WHITE, 0);
      out.quad({{V3{a.x, y - 0.25, a.z}, V3{b.x, y - 0.25, b.z}, V3{c1.x, y - 0.25, c1.z}, V3{c0.x, y - 0.25, c0.z}}}, V3{0, -1, 0}, UV, shade(PALE, 0.8), 0);
      if (f < F) for (int k = 1; k < fins; k += 1) {
        const double t = (double)k / fins;
        const P2 p{a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t}, q{c0.x + (c1.x - c0.x) * t, c0.z + (c1.z - c0.z) * t};
        out.quad({{V3{p.x, y + 0.85, p.z}, V3{q.x, y + 0.85, q.z}, V3{q.x, y + s - 0.25, q.z}, V3{p.x, y + s - 0.25, p.z}}}, V3{(b.x - a.x) / L, 0, (b.z - a.z) / L}, UV, PALE, 0);
      }
    }
  }
  // quarter.ts:167 — the roof and its plant
  modern_ts::hull(out, {core}, H, H + 0.4, WHITE, hex("#8c8a84"));
  double cx = 0, cz = 0;
  for (const P2& p : ring) cx += p.x;
  for (const P2& p : ring) cz += p.z;
  cx /= n; cz /= n;
  block(out, cx - 4, cx + 4, cz - 10, cz + 10, H + 0.4, H + 3.2, PALE);
  // quarter.ts:171 — the open ground floor under it, dark, on the podium's level
  modern_ts::hull(out, {offsetRing(ring, -2.2)}, 0, 3.4, hex("#25282b"), hex("#25282b"));
}

// quarter.ts:182 — #29 the long railway warehouses on the Rue d'Aubervilliers
inline void aubervilliersWarehouse(MeshBuilder& out, const Fit& fit) {
  using namespace quarter_ts;
  const Ring ring = ringOf(fit);
  const double g = fit.grade.value_or(0.5);
  const double h = g + 9;
  const Rgb WALL = hex("#9d9f9b"), ROOF = hex("#34373a"), SKY = hex("#c7ccc9"), WHITE = hex("#dcdcd8"), DOOR = hex("#3f464b");
  modern_ts::hull(out, {ring}, 0, h, WALL, ROOF);
  double x0 = std::numeric_limits<double>::infinity(), x1 = -x0, z0 = x0, z1 = -x0;
  for (const P2& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  // quarter.ts:190 — the parapets between the three roofs
  for (double f : {1.0 / 3, 2.0 / 3}) {
    const double x = x0 + (x1 - x0) * f;
    block(out, x - 0.25, x + 0.25, z0 + 1, z1 - 1, h, h + 0.5, WHITE);
  }
  // quarter.ts:195 — two rows of three skylights a roof
  const double met = surfaceTag("metal"), gl = surfaceTag("glass");
  for (int s = 0; s < 3; s++) {
    for (int i = 0; i < 3; i++) for (double k : {0.3, 0.7}) {
      const double x = x0 + ((x1 - x0) * (s + (i + 0.5 + (k > 0.5 ? 0.35 : 0)) / 3.35)) / 3;
      const double z = z0 + (z1 - z0) * k;
      block(out, x - 4.6, x + 4.6, z - 1.7, z + 1.7, h, h + 0.5, shade(SKY, 0.8));
      out.quad({{V3{x - 4.5, h + 0.9, z - 1.1}, V3{x + 4.5, h + 0.9, z - 1.1}, V3{x + 4.5, h + 0.9, z + 1.1}, V3{x - 4.5, h + 0.9, z + 1.1}}}, V3{0, 1, 0}, UV, SKY, gl);
    }
  }
  // quarter.ts:204 — loading doors and a band along the long walls
  const double LW[2][2] = {{z0, -1}, {z1, 1}};
  for (const auto& lw : LW) {
    const double z = lw[0], s = lw[1];
    const double n = jsRound((x1 - x0) / 9);
    for (int i = 0; i < n; i++) {
      const double x = x0 + ((x1 - x0) * (i + 0.5)) / n;
      out.quad({{V3{x - 2, g, z + s * 0.06}, V3{x + 2, g, z + s * 0.06}, V3{x + 2, g + 4.2, z + s * 0.06}, V3{x - 2, g + 4.2, z + s * 0.06}}}, V3{0, 0, s}, UV, DOOR, met);
    }
  }
}

// quarter.ts:215 — the long shed: its roof a saw of pale and dark across its width
inline void aubervilliersShed(MeshBuilder& out, const Fit& fit) {
  using namespace quarter_ts;
  const Ring ring = ringOf(fit);
  const double g = fit.grade.value_or(0.5);
  const Rgb WALL = hex("#8f8f8a"), PALE = hex("#d3d2cb"), DARK = hex("#3b3e42");
  const double EAVE = g + 8.2, RIDGE = g + 10.7;
  modern_ts::hull(out, {ring}, 0, EAVE, WALL, shade(DARK, 0.8));
  double x0 = std::numeric_limits<double>::infinity(), x1 = -x0;
  for (const P2& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); }
  auto span = [&](double x, double& lo, double& hi) -> bool {
    lo = std::numeric_limits<double>::infinity(); hi = -lo;
    for (size_t i = 0; i < ring.size(); i++) {
      const P2& a = ring[i]; const P2& b = ring[(i + 1) % ring.size()];
      if ((a.x <= x) != (b.x <= x)) { const double z = a.z + ((b.z - a.z) * (x - a.x)) / (b.x - a.x); lo = jsMin(lo, z); hi = jsMax(hi, z); }
    }
    return lo < hi;
  };
  const double pitch = 7.4;
  const int n = (int)std::floor((x1 - x0) / pitch);
  const double met = surfaceTag("metal"), gl = surfaceTag("glass");
  for (int i = 0; i < n; i++) {
    const double a = x0 + i * pitch, b = a + pitch, m = a + pitch * 0.6;
    double lo, hi;
    if (!span(m, lo, hi)) continue;
    if (hi - lo < 3) continue;
    out.quad({{V3{a, EAVE, lo}, V3{m, RIDGE, lo}, V3{m, RIDGE, hi}, V3{a, EAVE, hi}}}, V3{-0.45, 0.9, 0}, UV, DARK, met);
    out.quad({{V3{m, RIDGE, lo}, V3{b, EAVE, lo}, V3{b, EAVE, hi}, V3{m, RIDGE, hi}}}, V3{0.5, 0.86, 0}, UV, PALE, gl);
    const double ZZ[2][2] = {{lo, -1}, {hi, 1}};
    for (const auto& zz : ZZ) { const double z = zz[0], sg = zz[1]; out.quad({{V3{a, EAVE, z}, V3{b, EAVE, z}, V3{m, RIDGE, z}, V3{m, RIDGE, z}}}, V3{0, 0, sg}, UV, WALL, 0); }
  }
}

// quarter.ts:249 — #20 the Cimetiere Nouveau de Puteaux: rows of grey slabs and headstones, and the war memorial
inline void puteauxCemetery(MeshBuilder& out, const Fit& /*fit*/) {
  using namespace quarter_ts;
  const double b = (61.5 * M_PI) / 180;
  const double ux = jsSin(b), uz = jsCos(b), vx = uz, vz = -ux;
  const Rgb SLABS[5] = {hex("#8f8d88"), hex("#a3a19b"), hex("#77767a"), hex("#b1aea6"), hex("#6d6a66")};
  auto noise = [](double a, double c) -> double { const double v = jsSin(a * 127.1 + c * 311.7) * 43758.5453; return v - std::floor(v); };
  for (size_t r = 0; r < ROWS.size(); r += 3) {
    const double j = ROWS[r];
    for (double i = ROWS[r + 1]; i <= ROWS[r + 2]; i++) {
      const double u = i * 3.1 + (noise(i, j) - 0.5) * 0.3, v = j * 4.2;
      const double cx = ux * u + vx * v, cz = uz * u + vz * v;
      const Rgb c = SLABS[(int)std::floor(noise(j, i) * 5)];
      auto P = [&](double du, double dv, double y) -> V3 { return V3{cx + ux * du + vx * dv, y, cz + uz * du + vz * dv}; };
      // quarter.ts:260 — the slab, lying across the row, and its headstone at the head
      out.quad({{P(-0.55, -1.15, 0.45), P(0.55, -1.15, 0.45), P(0.55, 1.15, 0.45), P(-0.55, 1.15, 0.45)}}, V3{0, 1, 0}, UV, c, 0);
      out.quad({{P(-0.55, 1.15, 0), P(0.55, 1.15, 0), P(0.55, 1.15, 0.45), P(-0.55, 1.15, 0.45)}}, V3{vx, 0, vz}, UV, shade(c, 0.8), 0);
      const double h = 0.9 + noise(i, j + 3) * 0.7;
      out.quad({{P(-0.5, -1.15, 0.45), P(0.5, -1.15, 0.45), P(0.5, -1.15, 0.45 + h), P(-0.5, -1.15, 0.45 + h)}}, V3{-vx, 0, -vz}, UV, shade(c, 0.92), 0);
    }
  }
  // quarter.ts:267 — the memorial
  const double X = -4.1, Z = 60.1;
  const Rgb STONE = hex("#c5bfb0");
  block(out, X - 3.6, X + 3.6, Z - 3.6, Z + 3.6, -0.2, 0.4, STONE);
  block(out, X - 2.6, X + 2.6, Z - 2.6, Z + 2.6, 0.4, 0.9, shade(STONE, 0.94));
  block(out, X - 1.3, X + 1.3, Z - 1.3, Z + 1.3, 0.9, 2.6, STONE);
  prism(out, X, Z, 2.6, 8.4, 0.95, 4, STONE, 0, 0.42);
  prism(out, X, Z, 8.4, 9.1, 0.42, 4, shade(STONE, 0.9), 0, 0.02);
}

// quarter.ts:281 — #33 the Val-de-Grace cloister: four wings round a court, corner pavilions, the embroidered parterre
inline void valDeGraceCloitre(MeshBuilder& out, const Fit& fit) {
  using namespace quarter_ts;
  const double g = fit.grade.value_or(0.5);
  MeshBuilder q;
  const palaces::Pal p = palaces::palette("#dfd5bd", "#566067");
  const double HX = 31.8, HZ = 28, CX = 17.5, CZ = 15;
  const double E = 13.2;
  palaces::Storey s0; s0.y = 0; s0.h = 3.4; s0.arched = true; s0.sill = 0.5;
  palaces::Storey s1; s1.y = 4.6; s1.h = 2.8;
  palaces::Storey s2; s2.y = 9; s2.h = 2.5;
  const std::vector<palaces::Storey> st = {s0, s1, s2};
  palaces::RangeOpts O;
  O.eaves = E; O.storeys = st; O.bay = 3.9; O.win = 1.6; O.courses = true; O.cornice = 0.5;
  palaces::RangeOpts Oz = O; Oz.faces = std::vector<Face>{Face::mz, Face::pz};
  palaces::RangeOpts Ox = O; Ox.faces = std::vector<Face>{Face::mx, Face::px};
  palaces::range(q, -HX, HX, -HZ, -CZ, p, Oz);
  palaces::range(q, -HX, HX, CZ, HZ, p, Oz);
  palaces::range(q, -HX, -CX, -CZ, CZ, p, Ox);
  palaces::range(q, CX, HX, -CZ, CZ, p, Ox);
  // quarter.ts:295 — the roofs: each wing's own ridge; the dormers along the outer slopes and in the court
  const double R = 6.8;
  palaces::hipRoof(q, -HX, HX, -HZ, -CZ, E, R, p.slate);
  palaces::hipRoof(q, -HX, HX, CZ, HZ, E, R, p.slate);
  palaces::hipRoof(q, -HX, -CX, -HZ + 6, HZ - 6, E, R, p.slate);
  palaces::hipRoof(q, CX, HX, -HZ + 6, HZ - 6, E, R, p.slate);
  palaces::DormOpts d1; d1.every = 2; d1.set = 1.2;
  palaces::dormers(q, Face::mz, -HZ, -HX + 5, HX - 5, E + 0.2, 3.9, p, d1);
  palaces::dormers(q, Face::pz, HZ, -HX + 5, HX - 5, E + 0.2, 3.9, p, d1);
  palaces::dormers(q, Face::mx, -HX, -HZ + 5, HZ - 5, E + 0.2, 3.9, p, d1);
  palaces::dormers(q, Face::px, HX, -HZ + 5, HZ - 5, E + 0.2, 3.9, p, d1);
  palaces::DormOpts d2 = d1; d2.w = 1.1;
  palaces::dormers(q, Face::pz, -CZ, -CX + 2, CX - 2, E + 0.2, 3.9, p, d2);
  palaces::dormers(q, Face::mz, CZ, -CX + 2, CX - 2, E + 0.2, 3.9, p, d2);
  // quarter.ts:307 — the corner pavilions: a storey higher, standing out from the corners, each under a steep roof
  const double CORN[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (const auto& cn : CORN) {
    const double sx = cn[0], sz = cn[1];
    const double x0 = sx > 0 ? HX - 5 : -HX - 6, x1 = sx > 0 ? HX + 6 : -HX + 5;
    const double z0 = sz > 0 ? HZ - 5 : -HZ - 6, z1 = sz > 0 ? HZ + 6 : -HZ + 5;
    palaces::Storey s3; s3.y = 12.9; s3.h = 2;
    palaces::RangeOpts po;
    po.eaves = E + 3; po.storeys = {s0, s1, s2, s3}; po.bay = 3.3; po.win = 1.5; po.cornice = 0.5; po.quoins = true;
    palaces::range(q, x0, x1, z0, z1, p, po);
    palaces::PavOpts pv; pv.top = 2.4;
    palaces::pavilionRoof(q, x0, x1, z0, z1, E + 3, 6.2, p, pv);
  }
  // quarter.ts:315 — the court: raked pink gravel, the four embroidered quarters and the round bed
  const Rgb G = hex("#b09880"), BOX = hex("#3f5f34"), SAND = hex("#d8cfae");
  const double fl = 0.08;
  q.quad({{V3{-CX, fl, -CZ}, V3{CX, fl, -CZ}, V3{CX, fl, CZ}, V3{-CX, fl, CZ}}}, V3{0, 1, 0}, UV, G, 0);
  for (const auto& cn : CORN) {
    const double sx = cn[0], sz = cn[1];
    const double cx = sx * 8.6, cz = sz * 7.4, hx = 6.6, hz = 5.3;
    q.quad({{V3{cx - hx, fl + 0.03, cz - hz}, V3{cx + hx, fl + 0.03, cz - hz}, V3{cx + hx, fl + 0.03, cz + hz}, V3{cx - hx, fl + 0.03, cz + hz}}}, V3{0, 1, 0}, UV, SAND, 0);
    // quarter.ts:320 — the hedge round it and its scrolls: two spirals of box, in short raised lengths
    auto seg = [&](double x0, double z0, double x1, double z1, double w = 0.28) { strut(q, V3{x0, fl + 0.22, z0}, V3{x1, fl + 0.22, z1}, w, 0.4, BOX, surfaceTag("foliage"), false); };
    seg(cx - hx, cz - hz, cx + hx, cz - hz); seg(cx + hx, cz - hz, cx + hx, cz + hz); seg(cx + hx, cz + hz, cx - hx, cz + hz); seg(cx - hx, cz + hz, cx - hx, cz - hz);
    for (double dir : {-1.0, 1.0}) {
      const double ox = cx + dir * hx * 0.42;
      double px = ox, pz = cz;
      for (int i = 1; i <= 16; i++) {
        const double a = i * 0.72, r = 0.28 * i * 0.3 + 0.12 * i;
        const double nx = ox + jsCos(a) * r * dir * 1.25, nz = cz + jsSin(a) * r * sx * sz;
        seg(px, pz, nx, nz, 0.22);
        px = nx; pz = nz;
      }
    }
  }
  prism(q, 0, 0, fl, fl + 0.5, 3, 16, BOX, surfaceTag("foliage"), 2.8, true);
  prism(q, 0, 0, fl, fl + 0.1, 4.1, 16, SAND, 0, 4.1, true);
  // quarter.ts:337 — the low balustrade over the south front's middle
  palaces::SideOpts so; so.sides = std::vector<Face>{Face::mz}; so.h = 0.8;
  palaces::balustrade(q, -14, 14, -HZ - 0.6, -HZ, E - 0.2, p, so);
  // quarter.ts:339 — all of it sits at the grade
  for (size_t i = 1; i < q.positions.size(); i += 3) q.positions[i] += g;
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (double v : q.positions) out.positions.push_back(v);
  for (double v : q.normals) out.normals.push_back(v);
  for (double v : q.uvs) out.uvs.push_back(v);
  for (double v : q.colors) out.colors.push_back(v);
  for (uint32_t i : q.indices) out.indices.push_back(base + i);
  // quarter.ts:346 — and the walls go down to the base
  block(out, -HX, HX, -HZ, -CZ, 0, g, p.deep);
  block(out, -HX, HX, CZ, HZ, 0, g, p.deep);
  block(out, -HX, -CX, -CZ, CZ, 0, g, p.deep);
  block(out, CX, HX, -CZ, CZ, 0, g, p.deep);
}

}  // namespace geo
