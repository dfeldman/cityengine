// landmarks/sf/strawberry-hill.ts — huntingtonFalls, goldenGatePavilion, goldenGateCarousel, tideGaugeHouse. `// strawberry-hill.ts:N`.
// NOT ported: musicConcourse (out.decks trees side channel). out.water pushes go to MeshBuilder.water.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_lmt5_strawberry_hill_ts {

inline double h(double a, double b) { const double v = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return v - std::floor(v); }  // :28

// strawberry-hill.ts:30
inline void huntingtonFalls(MeshBuilder& out, const Fit& fit) {
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : jsMax(0, (22 - x) * 0.55); };  // :41
  const double ROCK_TAG = surfaceTag("rock");
  const Rgb WATER{0.42, 0.56, 0.6}, WOOD{0.46, 0.3, 0.2}, WOOD_DK{0.34, 0.22, 0.15};
  auto rockC = [&](double k) -> Rgb {  // :46
    const double t = h(k, 4), m = h(k, 5);
    const Rgb base = m < 0.25 ? Rgb{0.27, 0.28, 0.22} : t < 0.5 ? Rgb{0.37, 0.31, 0.25} : Rgb{0.29, 0.25, 0.21};
    const double v = 0.9 + h(k, 6) * 0.2;
    return {base[0] * v, base[1] * v, base[2] * v};
  };
  const std::array<Rgb, 4> GREENS = {{{0.13, 0.22, 0.09}, {0.17, 0.26, 0.11}, {0.11, 0.19, 0.09}, {0.2, 0.28, 0.12}}};
  auto both = [&](std::array<V3, 4> q, const V3& n, const Rgb& c) {  // :53
    out.quad(q, n, UVQ, c, 0);
    std::array<V3, 4> r = {{q[3], q[2], q[1], q[0]}};
    out.quad(r, {-n[0], -n[1], -n[2]}, UVQ, c, 0);
  };
  auto zAt = [](double x) -> double { return -3 + ((x + 26) / 48) * 6; };  // :58
  std::array<std::array<double, 3>, 3> tiers = {{{-28, -15, g(-28, zAt(-28)) + 0.6}, {-14, -1, g(-14, zAt(-14)) - 0.5}, {0, 12, g(0, zAt(0)) - 0.5}}};  // :60
  const double W = 8;
  double k = 0;
  for (size_t ti = 0; ti < tiers.size(); ti++) {  // :66
    const double x0 = tiers[ti][0], xf = tiers[ti][1], top = tiers[ti][2];
    const double next = ti + 1 < tiers.size() ? tiers[ti + 1][2] : g(xf + 4, zAt(xf + 4));
    for (double x = x0; x <= xf; x += 2.1) {  // :69
      for (double z = -W; z <= W; z += 2.2) {
        k++;
        const double cz = zAt(x) + z + (h(k, 1) - 0.5) * 0.8;
        const double side = std::fabs(z) / W;
        const double lift = side > 0.35 ? 0.6 + side * 3 * h(k, 2) : -0.25;
        const double y1 = top + lift + (h(k, 3) - 0.5) * 0.4;
        const double y0 = jsMin(g(x, cz) - 2.5 - h(k, 15) * 0.4, y1 - 0.5);
        const double r = 1.4 + h(k, 7) * 0.8;
        boxAlong(out, x + (h(k, 8) - 0.5) * 0.6, (y0 + y1) / 2, cz, r, (y1 - y0) / 2, r * (0.7 + h(k, 10) * 0.4), h(k, 13) * M_PI, rockC(k), ROCK_TAG);
      }
    }
    for (double y = next - 0.5; y < top; y += 1.3) {  // :86
      for (double z = -W + 1; z <= W - 1; z += 1.7) {
        k++;
        if (std::fabs(z) < 3) continue;
        const double r = 1 + h(k, 7) * 1.1;
        const double cx = xf + 0.2 + h(k, 2) * 1.6;
        const double yy = y + (h(k, 11) - 0.5) * 0.8;
        const double hh = r * (0.45 + h(k, 3) * 0.35);
        boxAlong(out, cx, yy + hh, zAt(xf) + z + (h(k, 12) - 0.5) * 0.8, r, hh, r * (0.6 + h(k, 9) * 0.5), h(k, 14) * M_PI, rockC(k), ROCK_TAG);
      }
    }
    const double zc = zAt(xf);  // :99
    both({{{xf + 0.4, next, zc - 2.8}, {xf + 0.4, next, zc + 2.8}, {xf + 0.4, top, zc + 2.8}, {xf + 0.4, top, zc - 2.8}}}, {1, 0, 0}, {0.2, 0.17, 0.14});
    for (double sz : {-1.0, 1.0}) boxAlong(out, xf + 1.3, (next + top) / 2, zc + sz * 2.6, 1.2, (top - next) / 2, 0.4, 0, rockC(k + sz * 31), ROCK_TAG);  // :101
    out.quad({{{x0 + 2, top + 0.12, zAt(x0 + 2) + 1.2}, {xf + 0.9, top + 0.12, zc + 1.4}, {xf + 0.9, top + 0.12, zc - 1.4}, {x0 + 2, top + 0.12, zAt(x0 + 2) - 1.2}}}, {0, 1, 0}, UVQ, WATER, 0);  // :103
    {  // :103 the falls themselves, MOVING: each a sheet leaving the lip eastward, white where it lands
      const double rib0[2][2] = {{-0.8, 1.0}, {0.8, 0.7}}, rib1[1][2] = {{-0.2, 1.6}};
      const int nrib = ti == 0 ? 2 : 1;
      for (int ri = 0; ri < nrib; ri++) {
        const double dz = ti == 0 ? rib0[ri][0] : rib1[ri][0], w = ti == 0 ? rib0[ri][1] : rib1[ri][1];
        out.water.push_back(water::sheetF({xf + 1.4, top + 0.1, zc + dz - w / 2}, {xf + 1.4, top + 0.1, zc + dz + w / 2}, 0.9, top - next - 0.1));
        out.water.push_back(water::splashF({xf + 2.3, next + 0.32, zc + dz}, 0.9 + w * 0.4));
      }
    }
    prism(out, xf + 2.2, zc, next - 0.05, next + 0.3, 1.6, 10, WATER, 0, 1.2);  // :115
    for (int n = 0; n < 26; n++) {  // :118
      k++;
      const double x = x0 + h(k, 1) * (xf - x0 + 1);
      const double z = (h(k, 2) < 0.5 ? -1 : 1) * (1.8 + h(k, 3) * (W - 1.5));
      const double r = 0.6 + h(k, 4) * 1.1;
      const double y = top + (std::fabs(z) / W > 0.35 ? 0.6 + (std::fabs(z) / W) * 1.5 * h(k, 5) : 0);
      prism(out, x, zAt(x) + z, y - 0.2, y + r * (0.8 + h(k, 6)), r, 6, GREENS[n % 4], 0, r * 0.35);
    }
  }
  for (int bi = 0; bi < 2; bi++) {  // :128
    const double bx = tiers[bi][1] - 2.5, top = tiers[bi][2];
    const double zc = zAt(bx), y = top + 0.9, half = 3.4;
    box(out, bx, y, zc, 0.8, 0.07, half, WOOD, 0);
    for (double sx : {-0.75, 0.75}) {
      for (double zz = -half; zz <= half + 0.01; zz += half) box(out, bx + sx, y + 0.55, zc + zz, 0.06, 0.55, 0.06, WOOD_DK, 0);
      box(out, bx + sx, y + 1.08, zc, 0.05, 0.05, half, WOOD, 0);
      box(out, bx + sx, y + 0.12, zc, 0.04, 0.04, half, WOOD, 0);
      for (int pj = 0; pj < 2; pj++) {
        const double za = pj == 0 ? -half : 0, zb = pj == 0 ? 0 : half;
        strut(out, {bx + sx, y + 0.12, zc + za}, {bx + sx, y + 1.05, zc + zb}, 0.04, 0.04, WOOD, 0);
        strut(out, {bx + sx, y + 1.05, zc + za}, {bx + sx, y + 0.12, zc + zb}, 0.04, 0.04, WOOD, 0);
      }
    }
  }
  const double xl = tiers[2][1] + 6, zl = zAt(xl), yl = g(xl, zl);  // :142
  prism(out, xl, zl, yl - 0.2, yl + 0.05, 6.5, 16, {0.16, 0.22, 0.2}, 0);
  {  // :137-139 foot ring and its pool
    std::vector<P2> foot;
    for (int i = 0; i < 24; i++) { const double a = (i / 24.0) * M_PI * 2; foot.push_back({xl + jsCos(a) * 6.4, zl + jsSin(a) * 6.4}); }
    out.water.push_back(water::poolF(foot, yl + 0.2, {0.2, 0.3, 0.28}));
  }
  for (int i = 0; i < 16; i++) {  // :148
    const double a = (i / 16.0) * M_PI * 1.6 - 0.8 + M_PI, r = 0.5 + h(i, 8) * 0.6;
    prism(out, xl + jsCos(a) * 6.6, zl + jsSin(a) * 6.6, yl - 2.5, yl + r * 0.9, r, 6, rockC(i + 900), 0, r * 0.6);
  }
}

// strawberry-hill.ts:155
inline void goldenGatePavilion(MeshBuilder& out, const Fit& fit) {
  const double R = jsMax(3.2, jsMin(fit.hx, fit.hz) * 0.95);
  const double stone = surfaceTag("granite"), tile = surfaceTag("tile");
  const Rgb RED{0.74, 0.14, 0.13}, CELADON{0.5, 0.76, 0.68}, FRIEZE{0.32, 0.55, 0.55}, WHITE{0.9, 0.9, 0.87};
  auto hex = [&](double r, double k) -> std::array<double, 2> { return {jsCos((k / 6) * M_PI * 2) * r, jsSin((k / 6) * M_PI * 2) * r}; };  // :163
  prism(out, 0, 0, -0.3, 0.6, R + 1.3, 6, {0.6, 0.6, 0.58}, stone);
  for (int k = 0; k < 6; k++) {
    const auto a = hex(R + 1.1, k), b = hex(R + 1.1, k + 1);
    strut(out, {a[0], 1.45, a[1]}, {b[0], 1.45, b[1]}, 0.14, 0.12, WHITE, stone);
    for (double t = 0; t < 1; t += 0.25) {
      const double px = a[0] + (b[0] - a[0]) * t, pz = a[1] + (b[1] - a[1]) * t;
      box(out, px, 1.05, pz, 0.11, 0.45, 0.11, WHITE, stone);
    }
  }
  for (int k = 0; k < 6; k++) { const auto c = hex(R, k); prism(out, c[0], c[1], 0.6, 4.3, 0.24, 10, RED, 0); }  // :174
  prism(out, 0, 0, 4.3, 4.85, R + 0.15, 6, FRIEZE, 0);
  prism(out, 0, 0, 4.85, 5.0, R + 0.3, 6, RED, 0);
  const std::array<std::array<double, 3>, 4> bands = {{{5.0, R + 2.0, R + 1.1}, {5.45, R + 1.1, R * 0.62}, {6.3, R * 0.62, R * 0.32}, {7.4, R * 0.32, 0.25}}};  // :178
  double y = 5.0;
  for (const auto& bd : bands) {
    const double y0 = bd[0], r0 = bd[1], r1 = bd[2];
    const double y1 = y0 == 5.0 ? 5.45 : y0 == 5.45 ? 6.3 : y0 == 6.3 ? 7.4 : 8.3;
    prism(out, 0, 0, y0, y1, r0, 6, CELADON, tile, r1);
    y = y1;
  }
  for (int k = 0; k < 6; k++) {  // :186
    const auto e = hex(R + 2.0, k), m = hex(R + 1.1, k), t = hex(0.3, k);
    strut(out, {t[0], y - 0.1, t[1]}, {m[0], 5.5, m[1]}, 0.18, 0.18, CELADON, tile);
    strut(out, {m[0], 5.5, m[1]}, {e[0] * 1.08, 5.75, e[1] * 1.08}, 0.2, 0.2, CELADON, tile);
  }
  prism(out, 0, 0, y, y + 0.4, 0.25, 8, CELADON, tile, 0.4);  // :191
  prism(out, 0, 0, y + 0.4, y + 1.0, 0.4, 8, CELADON, tile, 0.12);
  prism(out, 0, 0, y + 1.0, y + 1.3, 0.12, 8, CELADON, tile, 0.04);
}

// strawberry-hill.ts:290
inline void goldenGateCarousel(MeshBuilder& out, const Fit& fit) {
  const Rgb CREAM{0.88, 0.85, 0.75}, GLASS{0.12, 0.13, 0.14}, METAL{0.36, 0.38, 0.4};
  const double st = surfaceTag("stucco"), metal = surfaceTag("metal");
  const double R = jsMax(8, jsMin(fit.hx, fit.hz) - 0.3);
  const int N = 12;
  const double COL = 6.4, ENT = 1.8;
  prism(out, 0, 0, 0, 0.4, R + 0.6, 24, {0.7, 0.68, 0.62}, st);
  prism(out, 0, 0, 0.4, COL + 0.4, R - 0.8, 24, GLASS, surfaceTag("glass"));
  for (int k = 0; k < N; k++) {
    const double a = (k / (double)N) * M_PI * 2;
    prism(out, jsSin(a) * (R - 0.2), jsCos(a) * (R - 0.2), 0.4, 1, 0.62, 8, CREAM, st);
    prism(out, jsSin(a) * (R - 0.2), jsCos(a) * (R - 0.2), 1, COL + 0.4, 0.42, 12, CREAM, st, 0.38);
  }
  prism(out, 0, 0, COL + 0.4, COL + 0.4 + ENT, R + 0.3, 24, CREAM, st);
  prism(out, 0, 0, COL + 0.4 + ENT, COL + 0.4 + ENT + 0.35, R + 0.6, 24, CREAM, st);
  const double y0 = COL + 0.75 + ENT;
  prism(out, 0, 0, y0, y0 + 0.9, R - 0.2, 24, METAL, metal, R - 1.4);
  prism(out, 0, 0, y0 + 0.9, y0 + 1.3, R - 1.6, 24, METAL, metal);
  const double D = 3.6;
  for (int i = 0; i < 6; i++) {
    const double t0 = i / 6.0, t1 = (i + 1) / 6.0;
    const double r0 = (R - 1.6) * jsCos(t0 * M_PI / 2), r1 = (R - 1.6) * jsCos(t1 * M_PI / 2) + 0.01;
    prism(out, 0, 0, y0 + 1.3 + D * jsSin(t0 * M_PI / 2), y0 + 1.3 + D * jsSin(t1 * M_PI / 2), r0, 24, METAL, metal, jsMax(1.2, r1));
  }
  prism(out, 0, 0, y0 + 1.3 + D, y0 + 2.2 + D, 1.2, 12, METAL, metal, 0.9);
}

// strawberry-hill.ts:337
inline void tideGaugeHouse(MeshBuilder& out, const Fit&) {
  const Rgb WHITE{0.93, 0.92, 0.88}, RED{0.62, 0.17, 0.13}, DECK{0.52, 0.45, 0.36}, PILE{0.3, 0.26, 0.22};
  const double wood = surfaceTag("clapboard");
  const double W = 2.4, H = 3.2;
  const double L = 110, DW = 2.2;
  box(out, 0, 0.15, 0, 4.2, 0.15, 4.2, DECK, wood);
  box(out, 0, 0.15, -4.2 - L / 2, DW, 0.15, L / 2, DECK, wood);
  for (double z = -4; z > -4.2 - L; z -= 6) for (double s : {-1.0, 1.0}) box(out, s * (DW - 0.15), -1.6, z, 0.15, 1.75, 0.15, PILE, 0);
  const double cs[4][2] = {{-4, -4}, {4, -4}, {-4, 4}, {4, 4}};
  for (const auto& c : cs) box(out, c[0], -1.6, c[1], 0.18, 1.75, 0.18, PILE, 0);
  for (double s : {-1.0, 1.0}) box(out, s * (DW - 0.05), 1.2, -4.2 - L / 2, 0.04, 0.04, L / 2, WHITE, 0);
  box(out, 0, 0.3 + H / 2, 0, W, H / 2, W, WHITE, wood);
  box(out, 0, 1.8, W + 0.02, 0.5, 1.1, 0.04, {0.3, 0.32, 0.34}, 0);
  for (double s : {-1.0, 1.0}) box(out, s * (W + 0.02), 2.2, 0, 0.04, 0.5, 0.6, {0.2, 0.22, 0.25}, 0);
  prism(out, 0, 0, 0.3 + H, 0.3 + H + 1.6, (W + 0.4) * M_SQRT2, 4, RED, surfaceTag("tile"), 0.15);
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "huntingtonFalls") huntingtonFalls(out, f);
  else if (k == "goldenGatePavilion") goldenGatePavilion(out, f);
  else if (k == "goldenGateCarousel") goldenGateCarousel(out, f);
  else if (k == "tideGaugeHouse") tideGaugeHouse(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "huntingtonFalls" || k == "goldenGatePavilion" || k == "goldenGateCarousel" || k == "tideGaugeHouse"; }

}  // namespace sf_lmt5_strawberry_hill_ts
}  // namespace geo
