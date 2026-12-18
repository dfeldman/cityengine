// landmarks/paris/batch2/parks.ts — batch 2's parks' structures, line-by-line. `// parks.ts:N` tags (batch2).
// File-local names live in geo::batch2_parks_ts. Ported: bellevilleCascade, bellevilleBelvedere, bellevilleVines, batignollesRocks, batignollesKiosk,
// serresAuteuil, acclimVoliere, acclimSeoul, acclimRocher. Side channel `out.water` (pools, sheets) goes to MeshBuilder.water.
// NOT ported: COULEE_VIADUCT (couleeViaduct1..8: needs sub-MeshBuilder `placed`, arcade/archRing, out.decks).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_batch1_parks.hpp"

namespace geo {
namespace batch2_parks_ts {

// parks.ts:17-18
inline const Rgb STONE = hex("#c9c0ad"), STONE_DK = shade(STONE, 0.78), IRON = hex("#23272a");
inline const Rgb CONCRETE = hex("#8f8a7e"), DARK_ROCK = hex("#39373a"), WATER{0.27, 0.38, 0.41};
// parks.ts:20
inline double groundOf(const Fit& fit, double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); }
// parks.ts:21
inline double hash(double a, double b) { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }

// tag.ts:5 kit.ts `block` with a surface tag
inline void tb(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour, double tag = 0) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}

// parks.ts:27 a crag of Alphand's layered artificial rock
inline void crag(MeshBuilder& out, double cx, double cz, double y0, double h, double r, double seed, const Rgb& c) {
  const int n = 8;
  const double tag = surfaceTag("rock");
  const double layers = jsMax(2, jsRound(h / 1.2));
  auto ring = [&](double t, double s, double grow) {
    std::vector<std::array<double, 2>> v;
    for (int k = 0; k < n; k++) {
      const double a = ((double)k / n) * M_PI * 2 + seed;
      const double m = (1 - t * 0.55) * (0.72 + hash(seed + k, s) * 0.55) * grow;
      v.push_back({cx + jsCos(a) * r * m, cz + jsSin(a) * r * m * (0.8 + hash(seed, k) * 0.35)});
    }
    return v;
  };
  for (int l = 0; l < layers; l++) {
    const double t = l / layers, ya = y0 + (l * h) / layers, yb = y0 + ((l + 1) * h) / layers, tint0 = 0.8 + hash(seed, l + 9) * 0.45;
    const Rgb tint = shade(c, tint0);
    const auto lo = ring(t, l, 0.94), hi = ring(t, l, 1.04);
    for (int k = 0; k < n; k++) {
      const int j = (k + 1) % n;
      const double nx = jsCos(((k + 0.5) / n) * M_PI * 2 + seed), nz = jsSin(((k + 0.5) / n) * M_PI * 2 + seed);
      out.quad({{{lo[k][0], ya, lo[k][1]}, {lo[j][0], ya, lo[j][1]}, {hi[j][0], yb, hi[j][1]}, {hi[k][0], yb, hi[k][1]}}}, {nx, 0.15, nz}, UVQ, shade(tint, 0.84 + hash(k, l + seed) * 0.3), tag);
    }
    for (int k = 1; k + 1 < n; k++) out.quad({{{hi[0][0], yb, hi[0][1]}, {hi[k + 1][0], yb, hi[k + 1][1]}, {hi[k][0], yb, hi[k][1]}, {hi[k][0], yb, hi[k][1]}}}, {0, 1, 0}, UVQ, shade(tint, 1.05), tag);
  }
}

// parks.ts:166 colours of the glasshouses
inline const Rgb GL = hex("#7d9ea6"), GL_HI = hex("#94b4ba"), RIB = hex("#e4e6e0"), BRICK = hex("#7a4c39");
inline const double glass = surfaceTag("glass");

// parks.ts:170 one gabled glass span, its ridge along z
inline void span(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double wall, double ridge, double bay, bool ends) {
  const double xm = (x0 + x1) / 2, Y = y + wall, R = y + ridge, D = 0.7;
  tb(out, x0, x1, z0, z1, y, y + D, BRICK, surfaceTag("brick"));
  const double hw = (x1 - x0) / 2, run = jsHypot({hw, R - Y});
  const double xs[2][2] = {{x0, -1}, {x1, 1}};
  for (const auto& xa_s : xs) {
    const double xa = xa_s[0], s = xa_s[1];
    out.quad({{{xa, y + D, z0}, {xa, y + D, z1}, {xa, Y, z1}, {xa, Y, z0}}}, {s, 0, 0}, UVQ, GL, glass);
    out.quad({{{xa, Y, z0}, {xa, Y, z1}, {xm, R, z1}, {xm, R, z0}}}, {s * (R - Y) / run, hw / run, 0}, UVQ, GL_HI, glass);
  }
  if (ends) {
    const double zs[2][2] = {{z0, -1}, {z1, 1}};
    for (const auto& z_s : zs) {
      const double z = z_s[0], s = z_s[1];
      out.quad({{{x0, y + D, z}, {x1, y + D, z}, {x1, Y, z}, {x0, Y, z}}}, {0, 0, s}, UVQ, GL, glass);
      out.quad({{{x0, Y, z}, {x1, Y, z}, {xm, R, z}, {xm, R, z}}}, {0, 0, s}, UVQ, GL, glass);
    }
  }
  const double nb = jsMax(1, jsRound((z1 - z0) / bay));
  for (int i = 0; i <= nb; i++) {
    const double z = z0 + (i * (z1 - z0)) / nb;
    for (const double xa : {x0, x1}) {
      tb(out, xa - 0.05, xa + 0.05, z - 0.05, z + 0.05, y + D, Y, RIB);
      strut(out, {xa, Y, z}, {xm, R + 0.04, z}, 0.08, 0.1, RIB);
    }
  }
  tb(out, xm - 0.08, xm + 0.08, z0, z1, R, R + 0.14, RIB);
  for (const double xa : {x0, x1}) tb(out, xa - 0.08, xa + 0.08, z0, z1, Y - 0.06, Y + 0.06, RIB);
}

}  // namespace batch2_parks_ts

// parks.ts:48 the cascade of the Parc de Belleville
inline void bellevilleCascade(MeshBuilder& out, const Fit& fit) {
  using namespace batch2_parks_ts;
  const double HZ = fit.hz, W = 2.2, tag = surfaceTag("concrete");
  const int n = 18;
  auto g = [&](double x, double z) { return groundOf(fit, x, z); };
  struct At { double z0, z1, y; };
  auto at = [&](int k) -> At {
    const double z0 = -HZ + (k * 2 * HZ) / n, z1 = z0 + (2 * HZ) / n;
    return {z0, z1, g(0, (z0 + z1) / 2) + 0.25};
  };
  for (int k = 0; k < n; k++) {
    const At a = at(k);
    const double z0 = a.z0, z1 = a.z1, y = a.y;
    const double low = y - jsMax(1.2, (k + 1 < n ? y - at(k + 1).y : 0) + 0.6);
    tb(out, -W, W, z0, z1, low, y - 0.1, shade(CONCRETE, 0.9), tag);
    for (const double s : {-1.0, 1.0}) tb(out, jsMin(s * W, s * (W + 0.5)), jsMax(s * W, s * (W + 0.5)), z0, z1, low, y + 0.55, CONCRETE, tag);
    tb(out, -W, W, z1 - 0.3, z1, low, y + 0.08, shade(CONCRETE, 1.08), tag);
    out.water.push_back(water::poolF({{-W, z0}, {W, z0}, {W, z1 - 0.3}, {-W, z1 - 0.3}}, y + 0.02, WATER));  // :63
    if (k + 1 < n) {
      const double drop = y - at(k + 1).y;  // :65
      if (drop > 0.15) out.water.push_back(water::sheetF({-W + 0.2, y + 0.06, z1}, {W - 0.2, y + 0.06, z1}, 0.15, drop));
    }
  }
  const double top = at(0).y;
  tb(out, -W - 1, W + 1, -HZ - 1.6, -HZ, top - 1, top + 1.6, shade(CONCRETE, 0.96), tag);
  tb(out, -0.9, 0.9, -HZ - 0.08, -HZ, top + 0.1, top + 0.8, hex("#23282a"));
  out.water.push_back(water::sheetF({-0.8, top + 0.75, -HZ + 0.02}, {0.8, top + 0.75, -HZ + 0.02}, 0.12, 0.7));  // :73
  const double y1 = g(0, HZ + 4) + 0.2;
  tb(out, -5, 5, HZ, HZ + 8, y1 - 1.2, y1 - 0.08, shade(CONCRETE, 0.86), tag);
  const double Bk[3][4] = {{-5.5, -5, HZ, HZ + 8}, {5, 5.5, HZ, HZ + 8}, {-5.5, 5.5, HZ + 8, HZ + 8.5}};
  for (const auto& q : Bk) tb(out, q[0], q[1], q[2], q[3], y1 - 1.2, y1 + 0.4, CONCRETE, tag);
  out.water.push_back(water::poolF({{-5, HZ}, {5, HZ}, {5, HZ + 8}, {-5, HZ + 8}}, y1 + 0.05, WATER));  // :77
}

// parks.ts:84 the top of the Parc de Belleville
inline void bellevilleBelvedere(MeshBuilder& out, const Fit& fit) {
  using namespace batch2_parks_ts;
  auto g = [&](double x, double z) { return groundOf(fit, x, z); };
  const double tag = surfaceTag("ashlar");
  const Rgb WALL = hex("#8d8472");
  auto o = [](double e, double n) -> std::array<double, 2> { return {e - 10, n - 47}; };
  const double pv[6][2] = {{-8, 38}, {32, 38}, {34, 52}, {22, 60}, {2, 60}, {-8, 50}};
  std::vector<std::array<double, 2>> paved;
  for (const auto& p : pv) paved.push_back(o(p[0], p[1]));
  double mx = -INFINITY, mn = INFINITY;
  for (const auto& p : paved) { mx = jsMax(mx, g(p[0], p[1])); }
  const double yP = mx + 0.1;
  mn = yP - 1.2;
  for (const auto& p : paved) mn = jsMin(mn, g(p[0], p[1]));
  const double yFoot = mn;
  for (size_t k = 1; k + 1 < paved.size(); k++) {
    out.quad({{{paved[0][0], yP, paved[0][1]}, {paved[k + 1][0], yP, paved[k + 1][1]}, {paved[k][0], yP, paved[k][1]}, {paved[k][0], yP, paved[k][1]}}}, {0, 1, 0}, UVQ, hex("#b5b0a4"), surfaceTag("granite"));
  }
  for (size_t k = 0; k < paved.size(); k++) {
    const double ax = paved[k][0], az = paved[k][1], bx = paved[(k + 1) % paved.size()][0], bz = paved[(k + 1) % paved.size()][1];
    out.quad({{{ax, yFoot, az}, {bx, yFoot, bz}, {bx, yP, bz}, {ax, yP, az}}}, {bz - az, 0, ax - bx}, UVQ, WALL, tag);
  }
  const std::vector<std::vector<std::array<double, 2>>> lines = {
      {{-78, 35}, {-68, 37}, {-55, 38}, {-40, 30}, {-25, 27}, {-15, 33}, {-8, 38}},
      {{-8, 38}, {2, 32}, {0, 25}, {10, 22}, {20, 20}, {30, 10}, {38, 12}, {45, 15}, {52, 2}}};
  for (const auto& line : lines) {
    for (size_t k = 0; k + 1 < line.size(); k++) {
      const auto A = o(line[k][0], line[k][1]), B = o(line[k + 1][0], line[k + 1][1]);
      const double ax = A[0], az = A[1], bx = B[0], bz = B[1];
      const double L = jsHypot({bx - ax, bz - az}), m = jsMax(1, jsRound(L / 5));
      for (int i = 0; i < m; i++) {
        auto P = [&](double t) -> std::array<double, 2> { return {ax + ((bx - ax) * t) / m, az + ((bz - az) * t) / m}; };
        const auto p0 = P(i), q0 = P(i + 1);
        const double px = p0[0], pz = p0[1], qx = q0[0], qz = q0[1];
        const double ya = g(px, pz), yb = g(qx, qz);
        strut(out, {px, ya + 0.1, pz}, {qx, yb + 0.1, qz}, 0.55, 2.2, WALL, tag);
        strut(out, {px, ya + 1.28, pz}, {qx, yb + 1.28, qz}, 0.72, 0.14, shade(WALL, 1.1), tag);
        strut(out, {px, ya + 2.25, pz}, {qx, yb + 2.25, qz}, 0.05, 0.05, IRON);
        tb(out, px - 0.03, px + 0.03, pz - 0.03, pz + 0.03, ya + 1.3, ya + 2.25, IRON);
      }
    }
  }
  for (int i = 0; i <= 8; i++) {
    const double x = -14 + i * 4, z = 11.5;
    tb(out, x - 0.07, x + 0.07, z - 0.07, z + 0.07, yP, yP + 3, IRON);
    tb(out, x - 0.07, x + 0.07, z - 3.1, z - 2.97, yP, yP + 3, IRON);
    strut(out, {x, yP + 3.05, z + 0.3}, {x, yP + 3.05, z - 3.4}, 0.08, 0.12, IRON);
    if (i < 8) tb(out, x + 0.2, x + 3.8, z - 3 + hash(i, 2) * 2, z - 0.5 + hash(i, 3) * 0.5, yP + 3.1, yP + 3.55, shade(hex("#4c6b37"), 0.85 + hash(i, 5) * 0.3), surfaceTag("foliage"));
  }
}

// parks.ts:131 the vines of Belleville
inline void bellevilleVines(MeshBuilder& out, const Fit& fit) {
  using namespace batch2_parks_ts;
  auto g = [&](double x, double z) { return groundOf(fit, x, z); };
  const Rgb LEAF = hex("#3a5126"), STOCK = hex("#40352a"), POST = hex("#6b6459");
  const double HX = fit.hx;
  const int ROWS = 9;
  for (int r = 0; r < ROWS; r++) {
    const double z = -fit.hz + 0.6 + (r * (2 * fit.hz - 1.2)) / (ROWS - 1);
    for (double x = -HX; x <= HX; x += 1.25) {
      const double j = hash(x, r), y = g(x, z);
      tb(out, x - 0.04, x + 0.04, z - 0.04, z + 0.04, y, y + 0.75, STOCK);
      const double w = 0.42 + j * 0.2, h = 0.5 + j * 0.25;
      tb(out, x - 0.55 - j * 0.1, x + 0.55 + j * 0.1, z - w / 2, z + w / 2, y + 0.65, y + 0.65 + h, shade(LEAF, 0.82 + j * 0.42), surfaceTag("foliage"));
    }
    for (double x = -HX; x <= HX + 0.1; x += 7.5) tb(out, x - 0.05, x + 0.05, z - 0.05, z + 0.05, g(x, z), g(x, z) + 1.5, POST);
    strut(out, {-HX, g(-HX, z) + 1.35, z}, {HX, g(HX, z) + 1.35, z}, 0.02, 0.02, IRON);
  }
}

// parks.ts:152 the pond of the Square des Batignolles's rockwork and Les Vautours
inline void batignollesRocks(MeshBuilder& out, const Fit& fit) {
  using namespace batch2_parks_ts;
  auto g = [&](double x, double z) { return groundOf(fit, x, z); };
  const double y0 = fit.grade.value_or(0);
  static const double POND[21][2] = {{10, -9}, {12, 2}, {12, 7}, {11, 11}, {7, 16}, {1, 18}, {-7, 17}, {-12, 12}, {-14, 10}, {-14, 4}, {-13, 1}, {-10, -5}, {-6, -9}, {-2, -12}, {4, -15}, {10, -12}, {12, -15}, {19, -21}, {25, -25}, {32, -32}, {35, -36}};
  for (int i = 0; i + 1 < 21; i++) {
    const double ax = POND[i][0], az = POND[i][1], bx = POND[i + 1][0], bz = POND[i + 1][1];
    const double L = jsHypot({bx - ax, bz - az}), m = jsMax(1, jsRound(L / 2.1));
    for (int k = 0; k < m; k++) {
      const double t = (k + 0.5) / m, x0 = ax + (bx - ax) * t, z0 = az + (bz - az) * t, d = jsOr1(jsHypot({x0 + 1, z0 - 5})), seed = i * 7 + k;
      const double out_ = 0.7 + hash(seed, 3) * 1, x = x0 + ((x0 + 1) / d) * out_, z = z0 + ((z0 - 5) / d) * out_;
      if (i >= 16 && hash(seed, 1) < 0.5) continue;
      const double north = 0.6 + jsMax(0, z - 5) * 0.06 + jsMax(0, -x) * 0.03;
      crag(out, x, z, g(x, z) - 0.3, 0.7 + hash(seed, 4) * 1.2 * north, 1.1 + hash(seed, 5) * 1, seed * 1.7, DARK_ROCK);
    }
  }
  for (int k = 0; k < 15; k++) {
    const double x = -18 + hash(k, 7) * 13, z = 13 + hash(k, 8) * 7, h = 1.6 + hash(k, 9) * 4;
    crag(out, x, z, g(x, z) - 0.3, h, 1.6 + hash(k, 10) * 1.4, k * 2.3, DARK_ROCK);
  }
  tb(out, -11.2, -9, 14, 15.4, y0 - 0.1, y0 + 1.5, hex("#14171a"));
  batch1_parks::fall(out, -6.4, -5.2, 15.5, y0 + 0.15, y0 + 3.3);
  batch1_parks::fall(out, -4.2, -3.5, 16.2, y0 + 0.15, y0 + 1.6);
  crag(out, -2.5, 2, y0 - 0.2, 1.2, 2.5, 11, DARK_ROCK);
  const Rgb V = hex("#222224");
  const double tag = surfaceTag("granite");
  const double VS[2][3] = {{-3.1, 2.4, 0.6}, {-1.7, 1.4, 2.4}};
  for (const auto& v : VS) {
    const double x = v[0], z = v[1], a = v[2];
    prism(out, x, z, y0 + 1.1, y0 + 2.2, 0.42, 7, V, tag, 0.26);
    prism(out, x + jsCos(a) * 0.22, z + jsSin(a) * 0.22, y0 + 2.2, y0 + 2.55, 0.12, 6, V, tag, 0.1);
    strut(out, {x, y0 + 1.95, z}, {x - jsSin(a) * 0.6, y0 + 1.3, z + jsCos(a) * 0.6}, 0.12, 0.42, V, tag);
    strut(out, {x, y0 + 1.95, z}, {x + jsSin(a) * 0.6, y0 + 1.3, z - jsCos(a) * 0.6}, 0.12, 0.42, V, tag);
  }
}

// parks.ts:186 the bandstand of the Square des Batignolles
inline void batignollesKiosk(MeshBuilder& out, const Fit& fit) {
  using namespace batch2_parks_ts;
  const double y = fit.grade.value_or(0), R = jsMin(fit.hx, fit.hz);
  const int n = 8;
  const Rgb ZINC = hex("#6f7b7e"), GREEN = hex("#2f4a40");
  prism(out, 0, 0, y - 0.3, y + 1, R, n, STONE, surfaceTag("ashlar"));
  prism(out, 0, 0, y + 1, y + 1.08, R + 0.15, n, shade(STONE, 1.08), surfaceTag("ashlar"));
  for (int k = 0; k < n; k++) {
    const double a = ((k + 0.5) / n) * M_PI * 2, x = jsCos(a) * (R - 0.35), z = jsSin(a) * (R - 0.35);
    prism(out, x, z, y + 1.08, y + 4.3, 0.07, 6, GREEN, surfaceTag("metal"));
    const double a2 = ((k + 1.5) / n) * M_PI * 2, x2 = jsCos(a2) * (R - 0.35), z2 = jsSin(a2) * (R - 0.35);
    strut(out, {x, y + 4, z}, {x2, y + 4, z2}, 0.08, 0.5, GREEN);
    strut(out, {x, y + 2, z}, {x2, y + 2, z2}, 0.05, 0.05, GREEN);
  }
  prism(out, 0, 0, y + 4.3, y + 4.5, R + 0.3, n, GREEN);
  prism(out, 0, 0, y + 4.5, y + 6.1, R + 0.3, n, ZINC, surfaceTag("metal"), 0.5);
  prism(out, 0, 0, y + 6.1, y + 6.8, 0.5, n, ZINC, surfaceTag("metal"), 0.06);
}

// parks.ts:238 the serres d'Auteuil
inline void serresAuteuil(MeshBuilder& out, const Fit& fit) {
  using namespace batch2_parks_ts;
  const double y = fit.grade.value_or(0);
  const double PL[2][3] = {{-37.5, 32, 55.6}, {38.4, 29, 55.6}};
  for (const auto& p : PL) {
    const double cx = p[0], cz = p[1], L = p[2];
    for (int k = 0; k < 3; k++) span(out, cx - 14 + k * 9.33, cx - 14 + (k + 1) * 9.33, cz - L / 2, cz + L / 2, y, 3.6, 6.2, 3.4, true);
    tb(out, cx - 14, cx + 14, cz + L / 2, cz + L / 2 + 0.3, y, y + 1.4, BRICK, surfaceTag("brick"));
  }
  const double SH[2][2] = {{-39.2, -6.6}, {37, -9.7}};
  for (const auto& p : SH) span(out, p[0] - 14.4, p[0] + 14.4, p[1] - 6.6, p[1] + 6.6, y, 4, 6.8, 3.2, true);
  auto vault = [&](double x0, double x1, double z0, double z1, double H) {
    tb(out, x0, x1, z0, z1, y, y + 1, STONE_DK, surfaceTag("ashlar"));
    const int n = 8;
    const double W = (z1 - z0) / 2, zm = (z0 + z1) / 2, Y0 = y + 3.8;
    auto P = [&](double a) -> std::array<double, 2> { return {zm + jsCos(a) * W, Y0 + jsSin(a) * (H - 3.8)}; };
    for (int k = 0; k < n; k++) {
      const double a0 = ((double)k / n) * M_PI, a1 = ((double)(k + 1) / n) * M_PI, am = (a0 + a1) / 2;
      const auto p0 = P(a0), p1 = P(a1);
      out.quad({{{x1, p0[1], p0[0]}, {x0, p0[1], p0[0]}, {x0, p1[1], p1[0]}, {x1, p1[1], p1[0]}}}, {0, jsSin(am), jsCos(am)}, UVQ, k % 2 ? GL : GL_HI, glass);
    }
    const double zs[2][2] = {{z0, -1}, {z1, 1}};
    for (const auto& zz : zs) out.quad({{{x0, y + 1, zz[0]}, {x1, y + 1, zz[0]}, {x1, Y0, zz[0]}, {x0, Y0, zz[0]}}}, {0, 0, zz[1]}, UVQ, GL, glass);
    for (const double x : {x0, x1}) {
      out.quad({{{x, y + 1, z0}, {x, y + 1, z1}, {x, Y0, z1}, {x, Y0, z0}}}, {x == x0 ? -1.0 : 1.0, 0, 0}, UVQ, GL, glass);
      for (int k = 0; k < n; k++) {
        const auto p0 = P(((double)k / n) * M_PI), p1 = P(((double)(k + 1) / n) * M_PI);
        out.quad({{{x, Y0, zm}, {x, p0[1], p0[0]}, {x, p1[1], p1[0]}, {x, p1[1], p1[0]}}}, {x == x0 ? -1.0 : 1.0, 0, 0}, UVQ, GL_HI, glass);
      }
    }
    const double nb = jsRound((x1 - x0) / 3);
    for (int i = 0; i <= nb; i++) {
      const double x = x0 + (i * (x1 - x0)) / nb;
      for (int k = 0; k < n; k++) {
        const auto p0 = P(((double)k / n) * M_PI), p1 = P(((double)(k + 1) / n) * M_PI);
        strut(out, {x, p0[1], p0[0]}, {x, p1[1], p1[0]}, 0.07, 0.1, RIB);
      }
      for (const double z : {z0, z1}) tb(out, x - 0.05, x + 0.05, z - 0.05, z + 0.05, y + 1, Y0, RIB);
    }
    tb(out, x0, x1, z0 - 0.08, z0 + 0.08, Y0 - 0.06, Y0 + 0.06, RIB);
    tb(out, x0, x1, z1 - 0.08, z1 + 0.08, Y0 - 0.06, Y0 + 0.06, RIB);
  };
  vault(-52.4, -22.5, -38.2, -22.6, 9.5);
  vault(18.5, 48.3, -41.2, -25.6, 9.5);
  vault(-22.5, -11, -41, -23, 11.5);
  vault(7, 18.5, -41, -23, 11.5);
  const double cx = -2, cz = -32, HW = 9, b0 = y + 1.2, b1 = y + 7.4;
  tb(out, cx - HW - 0.3, cx + HW + 0.3, cz - HW - 0.3, cz + HW + 0.3, y, b0, STONE, surfaceTag("ashlar"));
  const double WL[4][8] = {{-1, 1, -1, -1, 0, 0, -1, 0}, {1, -1, 1, 1, 0, 0, 1, 0}, {-1, -1, 1, -1, -1, 0, 0, 0}, {1, 1, -1, 1, 1, 0, 0, 0}};
  for (const auto& w : WL) {
    const double a = w[0], b = w[1], c = w[2], d = w[3];
    out.quad({{{cx + a * HW, b0, cz + c * HW}, {cx + b * HW, b0, cz + d * HW}, {cx + b * HW, b1, cz + d * HW}, {cx + a * HW, b1, cz + c * HW}}}, {w[4], w[5], w[6]}, UVQ, GL, glass);
  }
  const int bands = 7;
  for (int k = 0; k < bands; k++) {
    const double a0 = (((double)k / bands) * M_PI) / 2, a1 = (((double)(k + 1) / bands) * M_PI) / 2;
    const double w0 = HW * jsCos(a0), w1 = jsMax(0.9, HW * jsCos(a1)), ya = b1 + jsSin(a0) * 7.4, yb = b1 + jsSin(a1) * 7.4;
    const Rgb tint = k % 2 ? GL : GL_HI;
    roof(out, cx - w0, cx + w0, cz - w0, cz + w0, ya, yb - ya, w0 - w1, w0 - w1, tint);
    if (k < bands - 1) {
      const double SS[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
      for (const auto& s : SS) strut(out, {cx + s[0] * w0, ya, cz + s[1] * w0}, {cx + s[0] * w1, yb, cz + s[1] * w1}, 0.14, 0.14, RIB);
    }
    for (const double s : {-1.0, 1.0}) {
      tb(out, cx - w0, cx + w0, cz + s * w0 - 0.06, cz + s * w0 + 0.06, ya - 0.05, ya + 0.05, RIB);
      tb(out, cx + s * w0 - 0.06, cx + s * w0 + 0.06, cz - w0, cz + w0, ya - 0.05, ya + 0.05, RIB);
    }
  }
  for (int i = -3; i <= 3; i++) for (const double s : {-1.0, 1.0}) {
    tb(out, cx + i * 3 - 0.06, cx + i * 3 + 0.06, cz + s * HW - 0.06, cz + s * HW + 0.06, b0, b1, RIB);
    tb(out, cx + s * HW - 0.06, cx + s * HW + 0.06, cz + i * 3 - 0.06, cz + i * 3 + 0.06, b0, b1, RIB);
  }
  prism(out, cx, cz, b1 + 7.4, b1 + 8.6, 0.9, 8, GL_HI, glass, 0.7);
  prism(out, cx, cz, b1 + 8.6, b1 + 9.6, 0.14, 6, IRON, surfaceTag("metal"), 0.04);
  prism(out, cx, cz, b0, y + 7, HW - 1.2, 8, hex("#3f5a3e"), surfaceTag("foliage"), HW - 3);
}

// parks.ts:304 la grande voliere
inline void acclimVoliere(MeshBuilder& out, const Fit& fit) {
  using namespace batch2_parks_ts;
  const double y = fit.grade.value_or(0), L = fit.hx, W = fit.hz, H = 9;
  const int n = 8;
  const Rgb M = hex("#8e9795");
  const double tag = surfaceTag("glass");
  tb(out, -L, L, -W, W, y, y + 0.5, STONE_DK, surfaceTag("ashlar"));
  auto P = [&](double a) -> std::array<double, 2> { return {jsCos(a) * W, y + 2 + jsSin(a) * (H - 2)}; };
  for (int k = 0; k < n; k++) {
    const double a0 = ((double)k / n) * M_PI, a1 = ((double)(k + 1) / n) * M_PI, am = (a0 + a1) / 2;
    const auto p0 = P(a0), p1 = P(a1);
    out.quad({{{L, p0[1], p0[0]}, {-L, p0[1], p0[0]}, {-L, p1[1], p1[0]}, {L, p1[1], p1[0]}}}, {0, jsSin(am), jsCos(am)}, UVQ, M, tag);
  }
  for (const double s : {-1.0, 1.0}) {
    out.quad({{{-L, y + 0.5, s * W}, {L, y + 0.5, s * W}, {L, y + 2, s * W}, {-L, y + 2, s * W}}}, {0, 0, s}, UVQ, M, tag);
    for (int k = 0; k < n; k++) {
      const auto p0 = P(((double)k / n) * M_PI), p1 = P(((double)(k + 1) / n) * M_PI);
      out.quad({{{s * L, y + 2, 0}, {s * L, p0[1], p0[0]}, {s * L, p1[1], p1[0]}, {s * L, p1[1], p1[0]}}}, {s, 0, 0}, UVQ, M, tag);
    }
  }
  const double hoops = jsRound((L * 2) / 4.5);
  for (int i = 0; i <= hoops; i++) {
    const double x = -L + (i * 2 * L) / hoops;
    for (int k = 0; k < n; k++) {
      const auto p0 = P(((double)k / n) * M_PI), p1 = P(((double)(k + 1) / n) * M_PI);
      strut(out, {x, p0[1], p0[0]}, {x, p1[1], p1[0]}, 0.1, 0.14, IRON);
    }
    for (const double s : {-1.0, 1.0}) tb(out, x - 0.06, x + 0.06, s * W - 0.06, s * W + 0.06, y, y + 2, IRON);
  }
  tb(out, -L + 0.3, L - 0.3, -W + 0.3, W - 0.3, y + 0.5, y + 0.55, hex("#5d7040"));
  for (int k = 0; k < 9; k++) {
    const double x = -L + 4 + (k * (2 * L - 8)) / 8;
    prism(out, x, (hash(k, 1) - 0.5) * W, y + 0.5, y + 4 + hash(k, 2) * 2, 0.1, 5, hex("#4a3b2e"), 0, 0.04);
  }
}

// parks.ts:328 the Jardin de Seoul's pavilion
inline void acclimSeoul(MeshBuilder& out, const Fit& fit) {
  using namespace batch2_parks_ts;
  const double y = fit.grade.value_or(0), HW = 3.4;
  const Rgb W = hex("#6a3d2c"), T = hex("#555a5c");
  const double tag = surfaceTag("tile");
  tb(out, -HW - 0.6, HW + 0.6, -HW - 0.6, HW + 0.6, y - 0.3, y + 0.7, hex("#8f897c"), surfaceTag("granite"));
  tb(out, -HW - 0.1, HW + 0.1, -HW - 0.1, HW + 0.1, y + 0.7, y + 0.82, hex("#7a5a3e"), surfaceTag("planks"));
  for (const double x : {-HW, -HW / 3, HW / 3, HW}) for (const double z : {-HW, -HW / 3, HW / 3, HW}) {
    if (std::fabs(x) < HW && std::fabs(z) < HW) continue;
    prism(out, x, z, y + 0.82, y + 3.5, 0.13, 8, W);
  }
  for (const double s : {-1.0, 1.0}) {
    tb(out, -HW, HW, s * HW - 0.1, s * HW + 0.1, y + 3.2, y + 3.55, shade(W, 0.9));
    tb(out, s * HW - 0.1, s * HW + 0.1, -HW, HW, y + 3.2, y + 3.55, shade(W, 0.9));
  }
  const double E = HW + 1.5;
  const double SD[4][6] = {{-E, -E, E, -E, 0, -1}, {E, -E, E, E, 1, 0}, {E, E, -E, E, 0, 1}, {-E, E, -E, -E, -1, 0}};
  for (const auto& sd : SD) {
    const double ax = sd[0], az = sd[1], bx = sd[2], bz = sd[3], nx = sd[4], nz = sd[5];
    const int m = 6;
    for (int i = 0; i < m; i++) {
      const double u0 = (double)i / m, u1 = (double)(i + 1) / m;
      auto rise = [](double u) -> double { return 0.55 * std::pow(2 * std::fabs(u - 0.5), 2.2); };
      auto P = [&](double u, double t) -> V3 {
        const double x = ax + (bx - ax) * u, z = az + (bz - az) * u;
        const double k = 1 - t * 0.5;
        return {x * k, y + 3.7 + rise(u) * (1 - t) + t * 1.3, z * k};
      };
      out.quad({{P(u0, 0), P(u1, 0), P(u1, 1), P(u0, 1)}}, {nx * 0.55, 0.83, nz * 0.55}, UVQ, T, tag);
    }
  }
  roof(out, -E * 0.5, E * 0.5, -E * 0.5, E * 0.5, y + 5, 1.5, E * 0.5, E * 0.5 - 0.3, shade(T, 0.92));
  prism(out, 0, 0, y + 6.4, y + 6.9, 0.2, 8, shade(T, 0.7), tag, 0.08);
}

// parks.ts:357 le rocher alpin
inline void acclimRocher(MeshBuilder& out, const Fit& fit) {
  using namespace batch2_parks_ts;
  auto g = [&](double x, double z) { return groundOf(fit, x, z); };
  const double R = fit.hx, Z = fit.hz;
  const int N = 46;
  for (int k = 0; k < N; k++) {
    const double a = hash(k, 1), b = hash(k, 2) * 2 - 1;
    const double x = (a * 2 - 1) * R * 0.92, z = b * Z * 0.8 * (1 - std::fabs(a * 2 - 1) * 0.5);
    const double ridge = (1 - std::fabs(z) / Z) * (1 - std::pow(std::fabs(x) / R, 2));
    const double h = 1.2 + ridge * (5 + hash(k, 3) * 5), r = 2.3 + hash(k, 4) * 2.6;
    crag(out, x, z, g(x, z) - 0.4, h, r, k * 1.3, DARK_ROCK);
  }
  const double CV[2][2] = {{-R * 0.35, Z * 0.72}, {R * 0.25, -Z * 0.72}};
  for (const auto& c : CV) tb(out, c[0] - 1.2, c[0] + 1.2, c[1] - 0.8, c[1] + 0.8, g(c[0], c[1]), g(c[0], c[1]) + 1.8, hex("#14171a"));
  for (const double s : {-1.0, 1.0}) tb(out, -R, R, s * Z - 0.03, s * Z + 0.03, g(0, s * Z) + 1, g(0, s * Z) + 1.06, IRON);
}

}  // namespace geo
