// landmarks/paris/batch6/parks.ts — batch 6's parks' small structures, line-by-line. `// parks.ts:N` tags (batch6).
// File-local names live in geo::batch6_parks_ts. Ported: brassensHalls, closHut, brassensAmphi, bagatelleRocher, kahnVillage, kahnSerre,
// billancourtParasols, cloudCascade, cloudBasins, cloudGrandJet.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_batch3_parks.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace batch6_parks_ts {

// parks.ts:11
inline double groundOf(const Fit& fit, double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); }
// parks.ts:12
inline const Rgb STONE = hex("#b6ab94"), STONE_DK = shade(STONE, 0.78), IRON = hex("#1f2527"), TILE = hex("#6a3526"), SLATE = hex("#4a5155");
// parks.ts:13
inline const Rgb GILT{0.72, 0.56, 0.2}, WATER{0.13, 0.2, 0.21}, FOAM{0.66, 0.7, 0.68};
// parks.ts:14
inline const double ash = surfaceTag("ashlar"), metal = surfaceTag("metal");

// parks.ts:17 a flat ring of `n` wedges at y, from r0 to r1 round (x, z), a0..a1 in radians from +x
inline void flatRing(MeshBuilder& out, double x, double z, double y, double r0, double r1, double a0, double a1, int n, const Rgb& c, double rz = 1) {
  for (int i = 0; i < n; i++) {
    const double p = a0 + ((a1 - a0) * i) / n, q = a0 + ((a1 - a0) * (i + 1)) / n;
    out.quad({{{x + jsCos(p) * r0, y, z + jsSin(p) * r0 * rz}, {x + jsCos(q) * r0, y, z + jsSin(q) * r0 * rz},
               {x + jsCos(q) * r1, y, z + jsSin(q) * r1 * rz}, {x + jsCos(p) * r1, y, z + jsSin(p) * r1 * rz}}}, {0, 1, 0}, UVQ, c, 0);
  }
}

// parks.ts:27 a round basin: a low stone kerb, its coping and the water
inline void basin(MeshBuilder& out, double x, double z, double y, double r, double rz = 1) {
  const int n = 32;
  const double h = 0.45;
  for (int i = 0; i < n; i++) {
    const double p = ((double)i / n) * M_PI * 2, q = ((double)(i + 1) / n) * M_PI * 2, m = (p + q) / 2;
    out.quad({{{x + jsCos(p) * (r + 0.7), y - 1, z + jsSin(p) * (r + 0.7) * rz}, {x + jsCos(q) * (r + 0.7), y - 1, z + jsSin(q) * (r + 0.7) * rz},
               {x + jsCos(q) * (r + 0.7), y + h, z + jsSin(q) * (r + 0.7) * rz}, {x + jsCos(p) * (r + 0.7), y + h, z + jsSin(p) * (r + 0.7) * rz}}},
             {jsCos(m), 0, jsSin(m)}, UVQ, STONE_DK, 0);
  }
  flatRing(out, x, z, y + h, r, r + 0.7, 0, M_PI * 2, n, STONE, rz);
  flatRing(out, x, z, y + 0.2, 0, r, 0, M_PI * 2, n, WATER, rz);
}

constexpr double HALL_BAY = 11;   // parks.ts:42

// parks.ts:45 a run of the market's transverse roofs, x0..x1, over open cast-iron bays
inline void marketRun(MeshBuilder& out, double x0, double x1, double hz, double y) {
  const double bays = jsMax(1, jsRound((x1 - x0) / HALL_BAY)), w = (x1 - x0) / bays, E = y + 5.4, R = y + 9.2;
  const Rgb LAN = hex("#6f797a"), PAINT = hex("#3a4a45");
  for (int k = 0; k < bays; k++) {
    const double a = x0 + k * w, b = a + w, m = (a + b) / 2, lw = 1.5;
    auto slope = [&](double s, double f0, double f1, const Rgb& c) {
      const double e = s < 0 ? a : b, n = jsHypot({R - E, w / 2});
      auto P = [&](double f, double z) -> V3 { return {e + (m - e) * f, E + (R - E) * f, z}; };
      out.quad({{P(f0, -hz), P(f1, -hz), P(f1, hz), P(f0, hz)}}, {(s * (R - E)) / n, (w / 2) / n, 0}, UVQ, c, 0);
    };
    for (const double s : {-1.0, 1.0}) { slope(s, 0, 0.68, shade(TILE, s < 0 ? 1 : 0.92)); slope(s, 0.68, 1, LAN); }
    block(out, m - lw, m + lw, -hz, hz, R, R + 0.55, shade(LAN, 1.05));
    block(out, m - lw - 0.15, m + lw + 0.15, -hz - 0.1, hz + 0.1, R + 0.55, R + 0.7, SLATE);
    for (const double z : {-hz, hz}) {
      const double nz = jsSign(z);
      out.quad({{{a, E, z}, {b, E, z}, {m, R, z}, {m, R, z}}}, {0, 0, nz}, UVQ, hex("#6c7472"), 0);
      for (const double t : {0.25, 0.5, 0.75}) strut(out, {a + (b - a) * t, E, z}, {m, E + (R - E) * (1 - std::fabs(t - 0.5) * 2) + 0.02, z}, 0.1, 0.1, PAINT, 0, false);
      block(out, a, b, z - 0.18, z + 0.18, E - 0.5, E, PAINT);
    }
    for (const double z : {-hz, -hz / 3, hz / 3, hz}) {
      block(out, a - 0.14, a + 0.14, z - 0.14, z + 0.14, y, E, PAINT);
      if (k == bays - 1) block(out, b - 0.14, b + 0.14, z - 0.14, z + 0.14, y, E, PAINT);
    }
    block(out, a - 0.1, a + 0.1, -hz, hz, E - 0.35, E, PAINT);
    for (const double z : {-hz * 0.55, hz * 0.55}) block(out, m - w * 0.36, m + w * 0.36, z - 0.65, z + 0.65, y, y + 0.95, hex("#4c5a47"));
  }
  block(out, x0, x1, -hz, hz, y - 0.3, y + 0.04, hex("#6e695f"));
}

// parks.ts:128 a low Japanese house
inline void nihonHouse(MeshBuilder& out, double x, double z, double y, double w, double d, double roofH = 2.4) {
  const Rgb WOOD = hex("#3b2c20"), PAPER = hex("#c9c3ae"), TL = hex("#3c4242");
  block(out, x - w / 2 - 0.1, x + w / 2 + 0.1, z - d / 2 - 0.1, z + d / 2 + 0.1, y, y + 0.45, STONE_DK);
  block(out, x - w / 2 - 0.2, x + w / 2 + 0.2, z - d / 2 - 1.05, z - d / 2 + 0.1, y + 0.38, y + 0.5, hex("#60442d"));
  block(out, x - w / 2, x + w / 2, z - d / 2, z + d / 2, y + 0.45, y + 2.75, PAPER);
  const double bays = jsRound(w / 1.6), step = w / bays;
  for (int i = 0; i <= bays; i++) {
    const double t = x - w / 2 + i * step;
    for (const double f : {z - d / 2, z + d / 2}) block(out, t - 0.07, t + 0.07, f - 0.09, f + 0.09, y + 0.45, y + 2.75, WOOD);
    if (i < bays) {
      block(out, t + 0.02, t + step - 0.02, z - d / 2 - 0.04, z - d / 2 + 0.01, y + 2.05, y + 2.14, WOOD);
      block(out, t + 0.02, t + step - 0.02, z - d / 2 - 0.04, z - d / 2 + 0.01, y + 1, y + 1.08, WOOD);
    }
  }
  for (int i = 0; i <= jsRound(d / 1.6); i++) {
    const double t = z - d / 2 + (i * d) / jsRound(d / 1.6);
    for (const double f : {x - w / 2, x + w / 2}) block(out, f - 0.09, f + 0.09, t - 0.07, t + 0.07, y + 0.45, y + 2.75, WOOD);
  }
  block(out, x - w / 2, x + w / 2, z - d / 2 - 0.06, z + d / 2 + 0.06, y + 2.75, y + 3, WOOD);
  for (const double t : {-0.5, 0.0, 0.5}) block(out, x + t * w - 0.07, x + t * w + 0.07, z - d / 2 - 1.05, z - d / 2 - 0.93, y + 0.5, y + 2.7, WOOD);
  const double E = y + 3, o = 1.25;
  roof(out, x - w / 2 - o, x + w / 2 + o, z - d / 2 - o - 0.4, z + d / 2 + o, E - 0.3, 0.7, o * 0.9, o * 0.9, shade(TL, 0.92));
  roof(out, x - w / 2 - 0.1, x + w / 2 + 0.1, z - d / 2 - 0.3, z + d / 2 + 0.1, E + 0.4, roofH, jsMin(w, d) * 0.3, (d + 0.4) / 2, TL);
  block(out, x - w * 0.22, x + w * 0.22, z - 0.15, z + 0.15, E + 0.4 + roofH - 0.05, E + 0.4 + roofH + 0.18, hex("#2a2d2d"));
}

// parks.ts:155 a stone lantern, the toro
inline void lantern(MeshBuilder& out, double x, double z, double y, double h = 1.5) {
  const Rgb S = hex("#5e5c52");
  prism(out, x, z, y, y + 0.14, 0.32, 6, S);
  prism(out, x, z, y + 0.14, y + h * 0.52, 0.1, 6, S);
  prism(out, x, z, y + h * 0.52, y + h * 0.62, 0.28, 6, S);
  prism(out, x, z, y + h * 0.62, y + h * 0.8, 0.2, 6, hex("#2d2c28"));
  prism(out, x, z, y + h * 0.8, y + h * 0.92, 0.42, 6, S, 0, 0.14);
  prism(out, x, z, y + h * 0.92, y + h, 0.08, 5, S, 0, 0.02);
}

// parks.ts:165 a red hump bridge
inline void redBridge(MeshBuilder& out, double x, double z, double y, double s, double w, char along) {
  const Rgb RED = hex("#a12b1f"), DECK = hex("#5e3b26");
  const int n = 8;
  auto P = [&](double t, double side, double up) -> V3 {
    const double u = -s + (2 * s * t) / n, h = y + 0.55 + (1 - std::pow(u / s, 2)) * (s * 0.24) + up;
    return along == 'z' ? V3{x + side, h, z + u} : V3{x + u, h, z + side};
  };
  for (int t = 0; t < n; t++) {
    strut(out, P(t, 0, 0), P(t + 1, 0, 0), along == 'z' ? w : 0.2, 0.18, DECK, 0);
    if (along == 'x') strut(out, P(t, 0, 0), P(t + 1, 0, 0), w, 0.18, DECK, 0);
    for (const double side : {-w / 2, w / 2}) {
      strut(out, P(t, side, 0.95), P(t + 1, side, 0.95), 0.09, 0.09, RED, 0, false);
      strut(out, P(t, side, 0.5), P(t + 1, side, 0.5), 0.06, 0.06, RED, 0, false);
    }
  }
  for (int t = 0; t <= n; t += 2) {
    for (const double side : {-w / 2, w / 2}) {
      const V3 a = P(t, side, 0.02), b = P(t, side, 1.1);
      strut(out, a, b, 0.11, 0.11, RED, 0);
      box(out, b[0], b[1] + 0.06, b[2], 0.08, 0.08, 0.08, GILT, metal);
    }
  }
  for (const int t : {2, 4, 6}) {
    for (const double side : {-w / 2, w / 2}) {
      const V3 a = P(t, side, 0);
      strut(out, a, {a[0], y - 0.2, a[2]}, 0.13, 0.13, RED, 0);
    }
  }
}

// parks.ts:244 a statue block: a heap of plinth and a figure's mass, a stand-in
inline void figure(MeshBuilder& out, double x, double z, double y, double h, const Rgb& c) {
  block(out, x - 0.5, x + 0.5, z - 0.5, z + 0.5, y, y + 0.5, STONE);
  prism(out, x, z, y + 0.5, y + 0.5 + h * 0.65, h * 0.2, 7, c, 0, h * 0.14);
  prism(out, x, z, y + 0.5 + h * 0.65, y + 0.5 + h, h * 0.11, 6, c, 0, 0.03);
}

}  // namespace batch6_parks_ts

// parks.ts:77 the market halls of the Vaugirard horse market
inline void brassensHalls(MeshBuilder& out, const Fit& fit) {
  using namespace batch6_parks_ts;
  const double y = fit.grade.value_or(0), L = fit.hx, H = jsMin(fit.hz, 13);
  marketRun(out, -L, L * 0.4, H, y);
  marketRun(out, L * 0.59, L, H, y);
}

// parks.ts:84 the vignerons' hut
inline void closHut(MeshBuilder& out, const Fit& fit) {
  using namespace batch6_parks_ts;
  const double y = fit.grade.value_or(0);
  const Rgb W = hex("#b9ab90");
  block(out, -2.5, 2.5, -3, 3, y, y + 2.8, W);
  palaces::rectOn(out, Face::mz, -3, -0.6, 0.6, y, y + 2.1, hex("#3f3127"));
  palaces::rectOn(out, Face::mx, -2.5, -1, 1, y + 1, y + 2, hex("#2a2b2b"));
  roof(out, -3, 3, -3.5, 3.5, y + 2.8, 1.9, 3, 1.2, TILE);
}

// parks.ts:93 the little amphitheatre by the book market
inline void brassensAmphi(MeshBuilder& out, const Fit& fit) {
  using namespace batch6_parks_ts;
  const double axis = ((90 - 50) * M_PI) / 180;
  const double cs[2][3] = {{1, -2.5, 1.5}, {-1, 3, -2.5}};
  for (const auto& sc : cs) {
    const double s = sc[0], cx = sc[1], cz = sc[2];
    const double y = groundOf(fit, cx, cz);
    for (int i = 0; i < 4; i++) {
      const double r0 = 3 + i * 1.5, r1 = r0 + 1.5, top = y + 0.1 + (3 - i) * 0.0 + i * 0.32, a0 = axis + (s > 0 ? 0 : M_PI), a1 = a0 + M_PI;
      flatRing(out, cx, cz, top, r0, r1, a0, a1, 10, shade(STONE, 0.66 + i * 0.03));
      for (int k = 0; k < 10; k++) {
        const double p = a0 + (M_PI * k) / 10, q = a0 + (M_PI * (k + 1)) / 10, m = (p + q) / 2;
        out.quad({{{cx + jsCos(p) * r0, top - 0.34, cz + jsSin(p) * r0}, {cx + jsCos(q) * r0, top - 0.34, cz + jsSin(q) * r0},
                   {cx + jsCos(q) * r0, top, cz + jsSin(q) * r0}, {cx + jsCos(p) * r0, top, cz + jsSin(p) * r0}}},
                 {-jsCos(m), 0, -jsSin(m)}, UVQ, STONE_DK, 0);
      }
    }
  }
}

// parks.ts:114 Le Grand Rocher of Bagatelle
inline void bagatelleRocher(MeshBuilder& out, const Fit& fit) {
  using namespace batch6_parks_ts;
  const double y = fit.grade.value_or(0);
  const Rgb R = hex("#5c5547");
  batch3_parks::crag(out, 0, y - 0.5, 0.5, 7.5, 7.6, 6.5, 3.1, R);
  batch3_parks::crag(out, -4.6, y - 0.5, -0.8, 4.2, 4.5, 4, 7.3, R);
  batch3_parks::crag(out, 4.8, y - 0.5, -1, 3.8, 3.8, 4.2, 11.7, shade(R, 0.92));
  palaces::archOn(out, Face::mz, -5.6, -1.4, y, 3.2, 3.2, hex("#14130f"), 0.12);
  block(out, -3.3, 0.5, -6, -5.2, y + 3.1, y + 3.7, shade(R, 0.84));
  for (int i = 0; i < 3; i++) strut(out, {2.2 + i * 0.5, y + 5.6 - i * 0.2, -3.8 - i * 0.2}, {2.5 + i * 0.5, y + 0.1, -6 - i * 0.25}, 0.42, 0.12, FOAM, 0, false);
  for (int i = 0; i < 7; i++) block(out, -7.6 + i * 0.6, -6.1 + i * 0.6, -1 + i * 0.55, 0.6 + i * 0.55, y, y + 0.5 + i * 0.62, shade(R, 0.8));
}

// parks.ts:204 the Japanese village of Albert Kahn
inline void kahnVillage(MeshBuilder& out, const Fit& fit) {
  using namespace batch6_parks_ts;
  auto G = [&](double x, double z) { return groundOf(fit, x, z); };
  redBridge(out, -20, -1, G(-20, -1), 5.5, 1.7, 'z');
  redBridge(out, 20.5, 5.6, G(20.5, 5.6), 4.5, 1.5, 'x');
  nihonHouse(out, -11, 27, G(-11, 27), 8.5, 5.6);
  nihonHouse(out, 4, 31, G(4, 31), 7, 5);
  nihonHouse(out, 30, -9, G(30, -9), 4.6, 4.2, 1.9);
  const double L[8][2] = {{-24, 5}, {-16, -7}, {-5, 14}, {9, 21}, {26, 11}, {14, 0}, {27, -2}, {-1, -8}};
  for (const auto& xz : L) lantern(out, xz[0], xz[1], G(xz[0], xz[1]), std::fmod(xz[1], 2) != 0 ? 1.5 : 1.9);
}

// parks.ts:217 La Serre
inline void kahnSerre(MeshBuilder& out, const Fit& fit) {
  using namespace batch6_parks_ts;
  const double y = fit.grade.value_or(0), HX = fit.hx, HZ = jsMax(4, fit.hz - 2.4);
  const Rgb GL = hex("#8fa39e"), BAR = hex("#d4d6cf"), BASE = hex("#a89d88");
  const double E = y + 4.2, R = y + 6.2;
  block(out, -HX, HX, -HZ, HZ, y, y + 0.7, BASE);
  block(out, -HX, HX, -HZ + 0.03, HZ - 0.03, y + 0.7, E, GL);
  for (const double s : {-1.0, 1.0}) {
    const double n = jsHypot({R - E, HZ});
    out.quad({{{-HX, E, s * HZ}, {HX, E, s * HZ}, {HX, R, 0}, {-HX, R, 0}}}, {0, HZ / n, (s * (R - E)) / n}, UVQ, shade(GL, 1.08), 0);
    for (double x = -HX; x <= HX + 0.01; x += 2) {
      strut(out, {x, E, s * (HZ + 0.03)}, {x, R, 0}, 0.09, 0.09, BAR, 0, false);
      block(out, x - 0.05, x + 0.05, s * HZ - 0.06, s * HZ + 0.06, y + 0.7, E, BAR);
    }
  }
  for (const double x : {-HX, HX}) {
    for (double z = -HZ; z <= HZ + 0.01; z += 2) block(out, x - 0.06, x + 0.06, z - 0.05, z + 0.05, y + 0.7, E + (R - E) * (1 - std::fabs(z) / HZ), BAR);
    out.quad({{{x, E, -HZ}, {x, E, HZ}, {x, R, 0}, {x, R, 0}}}, {jsSign(x), 0, 0}, UVQ, GL, 0);
  }
  block(out, -HX, HX, -HZ - 0.05, HZ + 0.05, E - 0.1, E + 0.05, BAR);
  block(out, -HX, HX, -0.1, 0.1, R - 0.05, R + 0.15, BAR);
  const double Z = -2, r = 6.4;
  prism(out, 0, Z, y, y + 0.8, r + 0.25, 8, BASE);
  prism(out, 0, Z, y + 0.8, y + 6.4, r, 8, GL);
  prism(out, 0, Z, y + 6.4, y + 6.65, r + 0.15, 8, BAR);
  prism(out, 0, Z, y + 6.65, y + 9.6, r, 8, shade(GL, 1.1), 0, 1.5);
  for (int i = 0; i < 8; i++) {
    const double a = (((double)i + 0.5) / 8) * M_PI * 2, cx = jsCos(a), cz = jsSin(a);
    strut(out, {cx * (r + 0.03), y + 0.8, Z + cz * (r + 0.03)}, {cx * (r + 0.03), y + 6.4, Z + cz * (r + 0.03)}, 0.12, 0.12, BAR, 0, false);
    strut(out, {cx * (r + 0.03), y + 6.65, Z + cz * (r + 0.03)}, {cx * 1.5, y + 9.6, Z + cz * 1.5}, 0.12, 0.12, BAR, 0, false);
  }
  prism(out, 0, Z, y + 9.6, y + 10.4, 1.5, 8, GL, 0, 1.3);
  prism(out, 0, Z, y + 10.4, y + 10.7, 1.45, 8, BAR, 0, 0.1);
  block(out, -2.6, 2.6, Z - r - 1.2, Z - r + 0.4, y, y + 0.3, BASE);
}

// parks.ts:256 the parasols on the round place at Billancourt
inline void billancourtParasols(MeshBuilder& out, const Fit& fit) {
  using namespace batch6_parks_ts;
  const Rgb W = hex("#a4a49c");
  const double P[5][3] = {{0, 0, 3}, {-5, 2.4, 2.2}, {4.8, -2.6, 2.4}, {-1.8, -4.8, 1.9}, {3.6, 3.8, 1.8}};
  for (const auto& q : P) {
    const double x = q[0], z = q[1], r = q[2];
    const double y = groundOf(fit, x, z), h = 3 + r * 0.25;
    prism(out, x, z, y, y + h, 0.07, 6, IRON);
    prism(out, x, z, y + h, y + h + 0.5, r, 12, W, 0, 0.15);
    prism(out, x, z, y + h - 0.1, y + h, r, 12, shade(W, 0.8));
    block(out, x + r * 0.55, x + r * 0.55 + 1.5, z - 0.22, z + 0.22, y + 0.38, y + 0.46, hex("#6c5a44"));
    block(out, x + r * 0.55 + 0.1, x + r * 0.55 + 1.4, z - 0.15, z + 0.15, y, y + 0.38, IRON);
  }
}

// parks.ts:280 La Grande Cascade de Saint-Cloud
inline void cloudCascade(MeshBuilder& out, const Fit& fit) {
  using namespace batch6_parks_ts;
  const double y = fit.grade.value_or(0), HX = fit.hx, HZ = fit.hz;
  const Rgb ST = hex("#a59983"), DK = shade(ST, 0.72);
  const double W = 7.5;
  const int tiers = 8;
  const double rise = 1.25, run = (2 * HZ - 10) / tiers;
  for (int i = 0; i < tiers; i++) {
    const double z0 = -HZ + i * run, z1 = z0 + run, top = y + (i + 1) * rise;
    for (const double s : {-1.0, 1.0}) {
      const double a = s < 0 ? -HX : W + 1, b = s < 0 ? -W - 1 : HX;
      block(out, a, b, z0, HZ, y, top - 0.02, i % 2 ? ST : shade(ST, 0.94));
      for (const double t : {-0.28, 0.28}) palaces::archOn(out, Face::mz, z0, (a + b) / 2 + t * (b - a), top - rise, 1.5, 1.1, hex("#22221e"), 0.04);
      for (const double u : {W + 1.6, HX - 1.2}) {
        prism(out, s * u, z0 + 0.8, top, top + 0.4, 0.34, 6, DK);
        prism(out, s * u, z0 + 0.8, top + 0.4, top + 1.1, 0.42, 6, ST, 0, 0.24);
      }
      block(out, jsMin(s * (W + 1), s * HX), jsMax(s * (W + 1), s * HX), z0 - 0.02, z0 + 0.18, top, top + 0.55, shade(ST, 1.05));
    }
    block(out, -W - 1, -W, z0, HZ, y, top + 0.3, DK);
    block(out, W, W + 1, z0, HZ, y, top + 0.3, DK);
    out.quad({{{-W, top - rise, z0 - 0.02}, {W, top - rise, z0 - 0.02}, {W, top, z0 - 0.02}, {-W, top, z0 - 0.02}}}, {0, 0, -1}, UVQ, FOAM, 0);
    out.quad({{{-W, top - 0.06, z0}, {W, top - 0.06, z0}, {W, top - 0.06, z1}, {-W, top - 0.06, z1}}}, {0, 1, 0}, UVQ, WATER, 0);
    block(out, -W, W, z0 + 0.02, z1, y, top - 0.08, DK);
  }
  const double T = y + tiers * rise, Z = HZ - 10;
  block(out, -HX, HX, Z, HZ, y, T + 0.5, ST);
  block(out, -HX - 0.1, HX + 0.1, Z - 0.1, Z + 0.3, T + 0.5, T + 1.1, shade(ST, 1.05));
  for (const double x : {-4.2, 4.2}) figure(out, x, Z + 2.4, T + 0.5, 3.4, hex("#7e7a68"));
  batch3_parks::crag(out, 0, T + 0.2, Z + 3.6, 3.5, 3.4, 2.4, 5.5, hex("#8c8370"));
  for (int i = 1; i < tiers; i += 2) {
    const double z = -HZ + (i + 0.5) * run, top = y + (i + 1) * rise;
    prism(out, 0, z, top, top + 2.6, 0.18, 5, FOAM, 0, 0.04);
    prism(out, 0, z, top, top + 0.25, 0.5, 8, FOAM, 0, 0.3);
  }
}

// parks.ts:322 the basins below the Cascade
inline void cloudBasins(MeshBuilder& out, const Fit& fit) {
  using namespace batch6_parks_ts;
  auto G = [&](double x, double z) { return groundOf(fit, x, z); };
  auto px = [](double x, double y) -> std::array<double, 2> { return {(x - 640) * 0.3, (730 - y) * 0.3}; };
  const auto ab = px(485, 690), cd = px(820, 755);
  const double a = ab[0], b = ab[1], c = cd[0], d = cd[1];
  basin(out, a, b, G(a, b), 12.4);
  flatRing(out, a, b, G(a, b) + 0.06, 13.1, 15.6, 0, M_PI * 2, 32, hex("#7f7a66"));
  basin(out, c, d, G(c, d), 14.6);
  const std::array<std::array<double, 2>, 4> Q = {px(562, 680), px(780, 720), px(770, 775), px(545, 735)};
  const double y = jsMin(G(Q[0][0], Q[0][1]), G(Q[2][0], Q[2][1])) + 0.2;
  out.quad({{{Q[0][0], y, Q[0][1]}, {Q[1][0], y, Q[1][1]}, {Q[2][0], y, Q[2][1]}, {Q[3][0], y, Q[3][1]}}}, {0, 1, 0}, UVQ, WATER, 0);
  for (int i = 0; i < 4; i++) strut(out, {Q[i][0], y + 0.05, Q[i][1]}, {Q[(i + 1) % 4][0], y + 0.05, Q[(i + 1) % 4][1]}, 0.8, 0.7, STONE, ash);
  for (int k = 1; k < 8; k++) {
    const double t = k / 8.0, x = Q[3][0] + (Q[2][0] - Q[3][0]) * t + (Q[0][0] - Q[3][0]) * 0.5, z = Q[3][1] + (Q[2][1] - Q[3][1]) * t + (Q[0][1] - Q[3][1]) * 0.5;
    prism(out, x, z, y, y + 1.9, 0.09, 5, FOAM, 0, 0.03);
  }
}

// parks.ts:341 Le Grand Jet
inline void cloudGrandJet(MeshBuilder& out, const Fit& fit) {
  using namespace batch6_parks_ts;
  const double y = fit.grade.value_or(0), W = 19;
  const double R[8][2] = {{-W, -W + 3}, {-W + 3, -W}, {W - 3, -W}, {W, -W + 3}, {W, W - 3}, {W - 3, W}, {-W + 3, W}, {-W, W - 3}};
  auto V = [&](int i, double yy) -> V3 { return {R[i][0], yy, R[i][1]}; };
  out.quad({{V(0, y + 0.2), V(3, y + 0.2), V(4, y + 0.2), V(7, y + 0.2)}}, {0, 1, 0}, UVQ, WATER, 0);
  out.quad({{V(1, y + 0.2), V(2, y + 0.2), V(3, y + 0.2), V(0, y + 0.2)}}, {0, 1, 0}, UVQ, WATER, 0);
  out.quad({{V(7, y + 0.2), V(4, y + 0.2), V(5, y + 0.2), V(6, y + 0.2)}}, {0, 1, 0}, UVQ, WATER, 0);
  for (int i = 0; i < 8; i++) strut(out, V(i, y + 0.1), V((i + 1) % 8, y + 0.1), 0.8, 0.8, STONE, ash);
  prism(out, 0, 0, y + 0.2, y + 0.9, 1.1, 8, FOAM, 0, 0.5);
  prism(out, 0, 0, y + 0.9, y + 16, 0.5, 7, FOAM, 0, 0.32);
  prism(out, 0, 0, y + 16, y + 29, 0.32, 7, FOAM, 0, 0.12);
  dome(out, 0, 0, y + 28.6, 0.5, 1.2, FOAM, 7);
}

}  // namespace geo
