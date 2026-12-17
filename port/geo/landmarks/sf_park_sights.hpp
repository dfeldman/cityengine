// landmarks/sf/park-sights.ts — bisonPaddock, landsEndLabyrinth, bernalLabyrinth, graceLabyrinth, waveOrgan, portalsOfThePast,
// sutroParapet, tiledSteps, hiddenGardenSteps. Line-by-line; `// park-sights.ts:N` tags. File-local names in geo::sf_park_sights_ts.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_park_sights_ts {

inline double hash(double i, double k) { const double s = jsSin(i * 12.9898 + k * 78.233) * 43758.5453; return s - std::floor(s); }  // :23

constexpr Rgb POST{0.42, 0.34, 0.26};  // :25
constexpr Rgb WIRE{0.5, 0.5, 0.5};
constexpr Rgb BISON{0.22, 0.16, 0.12};
constexpr Rgb MANE{0.34, 0.24, 0.16};
constexpr Rgb HORN{0.12, 0.11, 0.1};

// park-sights.ts:32 bison
inline void bison(MeshBuilder& out, double x, double z, double a, bool grazing) {
  const double ca = jsCos(a), sa = jsSin(a);
  auto P = [&](double u, double v) -> std::array<double, 2> { return {x + ca * u - sa * v, z + sa * u + ca * v}; };  // :34
  auto piece = [&](double u, double y, double hu, double hy, double hv, const Rgb& c) {  // :35
    const auto p = P(u, 0);
    box(out, p[0], y, p[1], std::fabs(ca) * hu + std::fabs(sa) * hv, hy, std::fabs(sa) * hu + std::fabs(ca) * hv, c, 0);
  };
  piece(-0.75, 1.0, 0.7, 0.42, 0.5, BISON);
  piece(0.3, 1.18, 0.6, 0.62, 0.62, MANE);
  piece(0.25, 1.75, 0.45, 0.2, 0.42, MANE);
  const double hy = grazing ? 0.45 : 0.95;
  piece(1.05, hy, 0.32, 0.3, 0.32, MANE);
  for (int s : {-1, 1}) { const auto h = P(1.05, s * 0.36); box(out, h[0], hy + 0.3, h[1], 0.06, 0.1, 0.06, HORN, 0); }  // :45
  for (double u : {-1.1, 0.55}) for (int s : {-1, 1}) { const auto l = P(u, s * 0.3); box(out, l[0], 0.32, l[1], 0.1, 0.32, 0.1, BISON, 0); }
}

// park-sights.ts:50 bisonPaddock
inline void bisonPaddock(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx, hz = fit.hz;
  auto run = [&](double x0, double z0, double x1, double z1) {  // :53
    const double L = jsHypot({x1 - x0, z1 - z0});
    const int n = (int)jsMax(1, jsRound(L / 4));
    for (int i = 0; i <= n; i++) box(out, x0 + ((x1 - x0) * i) / n, 0.7, z0 + ((z1 - z0) * i) / n, 0.07, 0.7, 0.07, POST, 0);
    for (double y : {0.45, 0.85, 1.25}) {
      for (int i = 0; i < n; i++) {
        const double ax = x0 + ((x1 - x0) * i) / n, az = z0 + ((z1 - z0) * i) / n;
        const double bx = x0 + ((x1 - x0) * (i + 1)) / n, bz = z0 + ((z1 - z0) * (i + 1)) / n;
        box(out, (ax + bx) / 2, y, (az + bz) / 2, jsMax(0.015, std::fabs(bx - ax) / 2), 0.015, jsMax(0.015, std::fabs(bz - az) / 2), WIRE, 0);
      }
    }
  };
  run(-hx, -hz, hx, -hz); run(hx, -hz, hx, hz); run(hx, hz, -hx, hz); run(-hx, hz, -hx, -hz);  // :67
  for (int i = 0; i < 12; i++) {
    const double x = (hash(i, 1) * 2 - 1) * hx * 0.55;
    const double z = (hash(i, 2) * 2 - 1) * hz * 0.55;
    bison(out, x, z, hash(i, 3) * M_PI * 2, hash(i, 4) < 0.7);
  }
}

constexpr Rgb STONE{0.6, 0.58, 0.54};  // :78

// park-sights.ts:102 stoneRings
inline void stoneRings(MeshBuilder& out, const Fit& fit, int rings, const Rgb& colour) {
  const double R = jsMin(fit.hx, fit.hz) - 0.5;
  for (int k = 1; k <= rings; k++) {
    const double r = (R * k) / rings;
    const int n = (int)jsRound((2 * M_PI * r) / 0.45);
    const double gap = std::fmod(k * 2.1, M_PI * 2);  // :107
    for (int i = 0; i < n; i++) {
      const double a = ((double)i / n) * M_PI * 2;
      const double d = std::fabs(std::fmod(a - gap + M_PI * 3, M_PI * 2) - M_PI);
      if (d < 0.9 / r + 0.08) continue;
      const double s = 0.1 + hash(k * 100 + i, 1) * 0.06;
      box(out, jsCos(a) * r, s * 0.6, jsSin(a) * r, s, s * 0.6, s, colour, 0);
    }
  }
  box(out, 0, 0.12, 0, 0.3, 0.12, 0.3, colour, 0);
}

// park-sights.ts:80 landsEndLabyrinth
inline void landsEndLabyrinth(MeshBuilder& out, const Fit& fit) { stoneRings(out, fit, 7, STONE); }
// park-sights.ts:88 bernalLabyrinth
inline void bernalLabyrinth(MeshBuilder& out, const Fit& fit) { stoneRings(out, fit, 4, {0.56, 0.38, 0.3}); }

// park-sights.ts:109 graceLabyrinth
inline void graceLabyrinth(MeshBuilder& out, const Fit& fit) {
  const double R = jsMax(5, jsMin(fit.hx, fit.hz));
  const Rgb PALE{0.62, 0.6, 0.57}, LINE{0.3, 0.29, 0.29};
  auto disc = [&](double r, double y, const Rgb& c) {  // :113
    const int n = 48;
    for (int i = 0; i < n; i++) {
      const double a0 = ((double)i / n) * M_PI * 2, a1 = ((double)(i + 1) / n) * M_PI * 2;
      out.quad({{{0, y, 0}, {jsCos(a1) * r, y, jsSin(a1) * r}, {jsCos(a0) * r, y, jsSin(a0) * r}, {0, y, 0}}}, {0, 1, 0}, UVQ, c, 0);
    }
  };
  disc(R, 0.04, PALE);
  for (int k = 0; k <= 11; k++) {  // :122
    const double r = R * (0.25 + (0.73 * k) / 11);
    const int n = (int)jsRound((2 * M_PI * r) / 0.35);
    const double turn = k == 11 ? -M_PI / 2 : (std::fmod(k * 1.7, 2) < 1 ? 0 : M_PI);
    for (int i = 0; i < n; i++) {
      const double a = ((double)i / n) * M_PI * 2;
      const double d = std::fabs(std::fmod(a - turn + M_PI * 3, M_PI * 2) - M_PI);
      if (d * r < 0.45) continue;
      const double a1 = ((double)(i + 1) / n) * M_PI * 2;
      out.quad({{{jsCos(a) * (r - 0.04), 0.06, jsSin(a) * (r - 0.04)}, {jsCos(a1) * (r - 0.04), 0.06, jsSin(a1) * (r - 0.04)},
                 {jsCos(a1) * (r + 0.04), 0.06, jsSin(a1) * (r + 0.04)}, {jsCos(a) * (r + 0.04), 0.06, jsSin(a) * (r + 0.04)}}}, {0, 1, 0}, UVQ, LINE, 0);
    }
  }
  for (int p = 0; p < 6; p++) {  // :135
    const double a = ((double)p / 6) * M_PI * 2;
    const double cx = jsCos(a) * R * 0.13, cz = jsSin(a) * R * 0.13;
    const int n = 12;
    const double r = R * 0.1;
    for (int i = 0; i < n; i++) {
      const double b0 = ((double)i / n) * M_PI * 2, b1 = ((double)(i + 1) / n) * M_PI * 2;
      out.quad({{{cx + jsCos(b0) * (r - 0.04), 0.06, cz + jsSin(b0) * (r - 0.04)}, {cx + jsCos(b1) * (r - 0.04), 0.06, cz + jsSin(b1) * (r - 0.04)},
                 {cx + jsCos(b1) * (r + 0.04), 0.06, cz + jsSin(b1) * (r + 0.04)}, {cx + jsCos(b0) * (r + 0.04), 0.06, cz + jsSin(b0) * (r + 0.04)}}}, {0, 1, 0}, UVQ, LINE, 0);
    }
  }
}

constexpr Rgb MARBLE{0.82, 0.8, 0.76};  // :148

// park-sights.ts:155 waveOrgan
inline void waveOrgan(MeshBuilder& out, const Fit& fit) {
  const double R = jsMax(8, jsMin(fit.hx, fit.hz * 1.4));
  const Rgb G1{0.5, 0.5, 0.49}, G2{0.42, 0.42, 0.41}, G3{0.58, 0.57, 0.54};
  auto stone = [&](double k) -> Rgb { return hash(k, 5) < 0.15 ? MARBLE : hash(k, 6) < 0.5 ? G1 : hash(k, 7) < 0.5 ? G2 : G3; };  // :165
  const double tag = surfaceTag("granite");
  box(out, 0, 0.05, -R * 0.05, R * 0.95, 0.05, R * 0.6, {0.47, 0.46, 0.44}, tag);
  auto ring = [&](double r, double y0, double h, double depth, int n, int k0) {  // :170
    for (int i = 0; i < n; i++) {
      const double a0 = M_PI * (1 + ((double)i / n)), a1 = M_PI * (1 + ((double)(i + 1) / n));
      const double am = (a0 + a1) / 2;
      const double x = jsCos(am) * r, z = jsSin(am) * r * 0.72;
      const double seg = jsHypot({jsCos(a1) * r - jsCos(a0) * r, (jsSin(a1) - jsSin(a0)) * r * 0.72}) / 2;
      const int k = k0 + i;
      const double ang = jsAtan2(-(jsSin(a1) - jsSin(a0)) * 0.72, jsCos(a1) - jsCos(a0));
      MeshBuilder part;
      box(part, 0, y0 + h / 2, 0, seg - 0.04, h / 2 + (hash(k, 3) - 0.5) * 0.08, depth / 2, stone(k), tag);
      placed(out, part, ang, x, z);
    }
  };
  ring(R, 0, 0.55, 0.9, 16, 0);  // :183
  ring(R, 0.55, 0.5, 0.75, 13, 40);
  for (int t = 0; t < 3; t++) ring(R * (0.82 - t * 0.17), 0, 0.85 - t * 0.25, 0.8, 12 - t * 2, 100 + t * 20);
  for (int k = 0; k < 5; k++) box(out, 0, -0.2 - k * 0.32, R * 0.45 + k * 0.55, R * 0.62 - k * 0.5, 0.16, 0.28, k % 2 ? G2 : G1, tag);  // :188
  for (int i = 0; i < 4; i++) {  // :190
    const double a = M_PI * (1.15 + 0.7 * hash(i, 11)), r = R * (0.55 + 0.25 * hash(i, 12));
    prism(out, jsCos(a) * r, jsSin(a) * r * 0.72, 0, 0.7 + hash(i, 13) * 0.6, 0.32, 12, MARBLE, 0);
  }
  {
    const int n = 12;
    const double L = 2.4, rad = 0.3, cx = -R * 0.3, cz = R * 0.15;
    for (int k = 0; k < n; k++) { const double a = ((double)k / n) * M_PI * 2; box(out, cx, rad + jsSin(a) * rad, cz + jsCos(a) * rad, L / 2, 0.07, 0.07, MARBLE, 0); }
  }
  const Rgb PIPES[3] = {{0.62, 0.62, 0.6}, {0.7, 0.7, 0.68}, {0.36, 0.37, 0.38}};  // :200
  for (int i = 0; i < 22; i++) {
    const int cluster = i % 6;
    const double a = M_PI * (1.1 + (0.8 * (cluster + 0.5)) / 6) + (hash(i, 21) - 0.5) * 0.15;
    const double r = R * (0.5 + 0.4 * hash(i, 22));
    const double x = jsCos(a) * r, z = jsSin(a) * r * 0.72;
    const double h = 0.9 + hash(i, 23) * 0.9;
    const double rad = 0.09 + hash(i, 24) * 0.06;
    prism(out, x, z, 0, h, rad, 10, PIPES[(int)std::floor(hash(i, 25) * 3)], 0);
    prism(out, x, z, h, h + 0.2, rad * 1.1, 10, {0.78, 0.77, 0.74}, 0, rad * 2, true);
  }
}

constexpr Rgb MARBLE_W{0.9, 0.89, 0.85};  // :217

// park-sights.ts:220 portalsOfThePast
inline void portalsOfThePast(MeshBuilder& out, const Fit& fit) {
  const double W = jsMax(5, fit.hx);
  const double D = jsMin(jsMax(1.5, fit.hz), 3);
  for (int k = 0; k < 3; k++) box(out, 0, 0.18 + k * 0.36, 0, W + 1.2 - k * 0.4, 0.18, D + 1.0 - k * 0.35, MARBLE_W, 0);
  const double y0 = 1.08;
  const double H = 7.2;
  for (int i = 0; i < 6; i++) {  // :230
    const double x = -W + 0.6 + (i * (2 * W - 1.2)) / 5;
    box(out, x, y0 + 0.15, 0, 0.42, 0.15, 0.42, MARBLE_W, 0);
    prism(out, x, 0, y0 + 0.3, y0 + H - 0.4, 0.32, 12, MARBLE_W, 0, 0.27, false);
    box(out, x, y0 + H - 0.25, 0, 0.48, 0.15, 0.3, MARBLE_W, 0);
    for (int s : {-1, 1}) box(out, x + s * 0.42, y0 + H - 0.3, 0, 0.1, 0.16, 0.32, MARBLE_W, 0);
  }
  box(out, 0, y0 + H + 0.25, 0, W + 0.1, 0.25, 0.45, MARBLE_W, 0);  // :240
  box(out, 0, y0 + H + 0.8, 0, W + 0.1, 0.3, 0.42, {0.86, 0.85, 0.81}, 0);
  box(out, 0, y0 + H + 1.25, 0, W + 0.45, 0.15, 0.7, MARBLE_W, 0);
}

constexpr Rgb RUBBLE{0.56, 0.54, 0.5};  // :244
constexpr Rgb CAP{0.7, 0.68, 0.64};

// park-sights.ts:249 sutroParapet
inline void sutroParapet(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(10, fit.hx), hz = jsMax(7, fit.hz);
  const double H = 2.6;
  box(out, 0, (H - 3) / 2, 0, hx, (H + 3) / 2, hz, RUBBLE, 0);
  box(out, 0, H + 0.02, 0, hx - 0.3, 0.02, hz - 0.3, {0.72, 0.68, 0.6}, 0);
  auto wall = [&](double x0, double z0, double x1, double z1) {  // :257
    const double L = jsHypot({x1 - x0, z1 - z0});
    const int n = (int)jsMax(2, jsRound(L / 1.6));
    const bool ax = std::fabs(x1 - x0) > std::fabs(z1 - z0);
    box(out, (x0 + x1) / 2, H + 0.45, (z0 + z1) / 2, ax ? L / 2 : 0.3, 0.45, ax ? 0.3 : L / 2, RUBBLE, 0);
    for (int i = 0; i < n; i += 2) {
      const double t = (i + 0.5) / n;
      box(out, x0 + (x1 - x0) * t, H + 1.1, z0 + (z1 - z0) * t, ax ? L / n / 2 : 0.33, 0.2, ax ? 0.33 : L / n / 2, CAP, 0);
    }
  };
  wall(-hx, hz, hx, hz);
  wall(-hx, -hz, -hx, hz);
  wall(hx, -hz, hx, hz);
  for (int k = 0; k < 8; k++) box(out, 0, (k + 1) * (H / 8) / 2, -hz - 0.35 * (8 - k), 2.2, (k + 1) * (H / 8) / 2, 0.18, CAP, 0);  // :275
}

inline Rgb mixc(const Rgb& a, const Rgb& b, double t) { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; }

// park-sights.ts:282 seaToSun
inline Rgb seaToSun(double t, double zc, double i, double c) {
  const Rgb SEA{0.05, 0.22, 0.42}, SEA2{0.1, 0.45, 0.6}, SKY{0.45, 0.7, 0.9}, SKY2{0.75, 0.85, 0.95};
  const Rgb SUN{0.98, 0.78, 0.2}, SUN2{0.95, 0.45, 0.15};
  Rgb col = t < 0.35 ? mixc(SEA, SEA2, t / 0.35) : t < 0.75 ? mixc(SKY, SKY2, (t - 0.35) / 0.4) : mixc(SKY2, {0.95, 0.9, 0.8}, (t - 0.75) / 0.25);
  const double ds = jsHypot({(t - 0.88) * 3.2, zc * 0.9});
  if (ds < 0.45) col = mixc(SUN, SUN2, ds / 0.45);
  const double h = std::fmod(std::fabs(jsSin(i * 12.9898 + c * 78.233) * 43758.5), 1);
  if (t < 0.33 && h < 0.08) col = {0.95, 0.55, 0.15};
  if (t > 0.4 && t < 0.75 && h < 0.05) col = {0.2, 0.2, 0.25};
  return col;
}

// park-sights.ts:301 mosaicSteps
inline void mosaicSteps(MeshBuilder& out, const Fit& fit, int N, const std::function<Rgb(double, double, double, double)>& colour) {
  const double L = fit.hx, W = jsMin(fit.hz, 2.2);
  const int CELLS = 8;
  for (int i = 0; i < N; i++) {
    const double x = -L + ((i + 0.5) / N) * 2 * L;
    const double t = (double)i / (N - 1);
    for (int c = 0; c < CELLS; c++) {
      const double z0 = -W + ((double)c / CELLS) * 2 * W, z1 = -W + ((double)(c + 1) / CELLS) * 2 * W;
      const double zc = (z0 + z1) / 2 / W;
      const Rgb col = colour(t, zc, i, c);
      const double xn = x + (2 * L) / N;
      out.quad({{{x, 0, z1}, {x, 0, z0}, {x, 0.17, z0}, {x, 0.17, z1}}}, {-1, 0, 0}, UVQ, col, 0);
      out.quad({{{x, 0.17, z0}, {x, 0.17, z1}, {x + (xn - x) * 0.7, 0.17, z1}, {x + (xn - x) * 0.7, 0.17, z0}}}, {0, 1, 0}, UVQ, col, 0);
    }
    const double xn = x + (2 * L) / N;
    out.quad({{{x + (xn - x) * 0.7, 0.17, -W}, {x + (xn - x) * 0.7, 0.17, W}, {xn, 0.17, W}, {xn, 0.17, -W}}}, {0, 1, 0}, UVQ, {0.7, 0.69, 0.66}, 0);
  }
  for (int s : {-1, 1}) {  // :322
    for (int k = 0; k <= 16; k++) box(out, -L + (k * 2 * L) / 16, 0.5, s * (W + 0.1), 0.03, 0.5, 0.03, {0.3, 0.32, 0.3}, 0);
    for (int k = 0; k < 16; k++) box(out, -L + ((k + 0.5) * 2 * L) / 16, 1.0, s * (W + 0.1), L / 16, 0.025, 0.025, {0.3, 0.32, 0.3}, 0);
  }
}

// park-sights.ts:279 tiledSteps
inline void tiledSteps(MeshBuilder& out, const Fit& fit) { mosaicSteps(out, fit, 163, seaToSun); }

// park-sights.ts:332 garden
inline Rgb garden(double t, double zc, double i, double c) {
  const double h = std::fmod(std::fabs(jsSin(i * 12.9898 + c * 78.233) * 43758.5), 1);
  const Rgb SOIL{0.3, 0.2, 0.12}, LEAF{0.2, 0.5, 0.22}, LEAF2{0.45, 0.7, 0.3}, SKY{0.78, 0.88, 0.92};
  const Rgb FLOWERS[5] = {{0.9, 0.2, 0.3}, {0.95, 0.75, 0.15}, {0.6, 0.3, 0.75}, {0.95, 0.5, 0.2}, {0.95, 0.95, 0.9}};
  if (t < 0.12) return h < 0.15 ? LEAF : SOIL;
  if (t > 0.85) return h < 0.04 ? Rgb{0.2, 0.45, 0.6} : SKY;
  const bool stem = std::fabs(std::fmod((zc + 1) * 4 + jsSin(t * 9) * 0.3, 1) - 0.5) < 0.12;
  if (h < 0.06 + t * 0.16) return FLOWERS[(int)std::fmod(std::floor(h * 100), 5)];
  return stem ? LEAF : (h < 0.5 ? LEAF2 : Rgb{0.32, 0.6, 0.28});
}

// park-sights.ts:330 hiddenGardenSteps
inline void hiddenGardenSteps(MeshBuilder& out, const Fit& fit) { mosaicSteps(out, fit, 148, garden); }

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "bisonPaddock") bisonPaddock(out, f);
  else if (k == "landsEndLabyrinth") landsEndLabyrinth(out, f);
  else if (k == "bernalLabyrinth") bernalLabyrinth(out, f);
  else if (k == "graceLabyrinth") graceLabyrinth(out, f);
  else if (k == "waveOrgan") waveOrgan(out, f);
  else if (k == "portalsOfThePast") portalsOfThePast(out, f);
  else if (k == "sutroParapet") sutroParapet(out, f);
  else if (k == "tiledSteps") tiledSteps(out, f);
  else if (k == "hiddenGardenSteps") hiddenGardenSteps(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) {
  return k == "bisonPaddock" || k == "landsEndLabyrinth" || k == "bernalLabyrinth" || k == "graceLabyrinth" || k == "waveOrgan" ||
         k == "portalsOfThePast" || k == "sutroParapet" || k == "tiledSteps" || k == "hiddenGardenSteps";
}

}  // namespace sf_park_sights_ts
}  // namespace geo
