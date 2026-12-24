// landmarks/sf/strawberry-hill.ts — huntingtonFalls, goldenGatePavilion, goldenGateCarousel, tideGaugeHouse. `// strawberry-hill.ts:N`.
// NOT ported: musicConcourse (out.decks trees side channel). out.water pushes go to MeshBuilder.water.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "../tune.hpp"
#include "kit.hpp"
#include "../cliffs.hpp"
#include "../rocks.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_lmt5_strawberry_hill_ts {

TUNE(double, FALLS_LIP, 0.45); TUNE(double, FALLS_LIP_MID, 0.45);  // a lip over its ground, share of the tier's whole drop (1 = the old level beds)
inline double h(double a, double b) { const double v = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return v - std::floor(v); }  // :28

// strawberry-hill.ts:30
inline void huntingtonFalls(MeshBuilder& out, const Fit& fit) {
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : jsMax(0, (22 - x) * 0.55); };  // :41
  const double ROCK_TAG = surfaceTag("rock");
  const Rgb WATER{0.42, 0.56, 0.6}, WOOD{0.46, 0.3, 0.2}, WOOD_DK{0.34, 0.22, 0.15};
  auto rockC = [&](double k) -> Rgb {  // :46
    const double t = h(k, 4) * 0.35;  // (port) one stone for the whole hill, some a little darker: three colours by chance read as camouflage
    const Rgb base{0.345 - 0.05 * t, 0.298 - 0.04 * t, 0.248 - 0.03 * t};
    const double v = 0.9 + h(k, 6) * 0.2;
    return {base[0] * v, base[1] * v, base[2] * v};
  };
  auto zAt = [](double x) -> double { return -3 + ((x + 26) / 48) * 6; };  // :58
  std::array<std::array<double, 3>, 3> tiers = {{{-28, -15, g(-28, zAt(-28)) + 0.6}, {-14, -1, g(-14, zAt(-14)) - 0.5}, {0, 12, g(0, zAt(0)) - 0.5}}};  // :60
  // (port) G9: each bed goes down towards its own ground by two small steps. Held level for its 13 m a tier stood 8 m over its foot and hid the falls above it
  const auto lipOf = [&](size_t ti) { const double f = g(tiers[ti][1], zAt(tiers[ti][1])); return jsMin(tiers[ti][2], f + (tiers[ti][2] - f) * (ti == 1 ? FALLS_LIP_MID : FALLS_LIP)); };
  const auto bedAt = [&](size_t ti, double x) { const double t = (x - tiers[ti][0]) / (tiers[ti][1] - tiers[ti][0]), d = tiers[ti][2] - lipOf(ti), a = jsMax(0, jsMin(1, (t - 0.30) / 0.05)), b = jsMax(0, jsMin(1, (t - 0.64) / 0.05)); return tiers[ti][2] - d * 0.5 * (a + b); };
  if (std::getenv("ROCK_LOG")) for (size_t ti = 0; ti < 3; ti++) std::printf("FALLS tier %d top %.1f lip %.1f ground at x0 %.1f lip %.1f foot %.1f, sides %.1f %.1f\n", (int)ti, tiers[ti][2], lipOf(ti), g(tiers[ti][0], zAt(tiers[ti][0])), g(tiers[ti][1], zAt(tiers[ti][1])), g(tiers[ti][1] + 3, zAt(tiers[ti][1] + 3)), g(tiers[ti][1], zAt(tiers[ti][1]) - 7), g(tiers[ti][1], zAt(tiers[ti][1]) + 7));
  const double W = 8;
  double k = 0;
  for (size_t ti = 0; ti < tiers.size(); ti++) {  // :66
    const double x0 = tiers[ti][0], xf = tiers[ti][1], top = lipOf(ti);  // (port) top: the lip
    const double next = ti + 1 < tiers.size() ? tiers[ti + 1][2] : g(xf + 4, zAt(xf + 4));
    // (port) G9: one jointed face instead of the boxes: the bed from behind to the lip, then over it and down to the next pool; the channel (|z| < 2.2) stays free for the water
    const auto n2 = [](double a, double b, double scale) { return cliffs::patch(a + 400, b + 400, scale); };
    const int NU = 18, NB = 6, NF = 8; const double lipZ = zAt(xf);
    rocks::sheet(out, NU, NB + NF, ROCK_TAG, true, [&](double u, double v, V3& p, V3& c) {
      const double z = (u * 2 - 1) * (W + 1), az = std::fabs(z), bank = jsMax(0, jsMin(1, (az - 2.0) / 1.6)), s = bank * bank * (3 - 2 * bank), vv = v * (NB + NF), jag = n2(z * 1.7, ti * 40 + vv * 0.9, 1.5) - 0.5;
      const double reach = 0.5 + s * (0.5 + 1.6 * n2(z, ti * 31, 2.3)); double x, y;  // how far the face stands out from the lip's line
      const double lift = -0.25 + s * (0.75 + (az / W) * 2.6 * n2(z + 9, ti * 17 + (vv <= NB ? vv : NB) * 2.0, 3.2));
      if (vv <= NB) { static const double T[7] = {0, 0.34, 0.41, 0.66, 0.73, 0.88, 1}; const double t = T[(int)(vv + 0.5)]; x = x0 - 1.5 + (xf + reach * 0.75 - x0 + 1.5) * t + s * jag * 0.8; y = bedAt(ti, jsMin(x, xf)) + lift - (t == 0 ? 1.2 : 0) + s * jag * 0.3; }
      else { const double t = (vv - NB) / NF, ledge = std::floor(t * 3.999) / 4; y = top + lift + (next - 0.7 - top - lift) * t + (t < 1 ? s * jag * 0.35 : 0); x = xf + reach * (0.8 + 0.5 * t) + s * (ledge * 1.1 + jag * 0.8) + (1 - s) * 0.12 * jag; }
      const double cz = (vv <= NB ? zAt(x) : lipZ) + z + s * 1.9 * (n2(vv * 1.3 + u * 40, ti * 23 + 11, 1.6) - 0.5); if (u == 0 || u == 1) y = jsMin(y, g(x, cz)) - 0.5;
      const double wet = 1 - jsMax(0, jsMin(1, (az - 2.4) / 1.6)), tone = (0.86 + 0.3 * n2(x * 2, z * 2 + y * 3, 2.1)) * (1 - 0.42 * wet), weed = wet * (0.25 + 0.35 * n2(x + 70, z + y, 2.6));
      const Rgb dry{0.36, 0.305, 0.25}, green{0.23, 0.27, 0.16}; for (int q = 0; q < 3; q++) c[q] = (dry[q] + (green[q] - dry[q]) * weed) * tone; p = {x, y, cz}; });
    for (int n = 0; n < 12; n++) {  // and large stones bedded in it, at the banks and the foot
      k++; const double sz = n % 2 ? 1 : -1, z = sz * (3.4 + h(k, 1) * (W - 3.4)), r = 0.9 + h(k, 2) * 0.9; const bool foot = n >= 8; const double x = foot ? xf + 2.2 + h(k, 3) * 1.2 : x0 + 1 + h(k, 3) * (xf - x0 - 1);
      const double cz = zAt(x) + z, base = foot ? next : bedAt(ti, x) + 0.3 + (std::fabs(z) / W) * 0.8; if (!foot && ti < 2 && std::fabs(x - xf + 2.5) < 2.2 && std::fabs(z) < 5) continue;  // the bridge
      rocks::rock(out, x, cz, base - 0.9, base + r * (0.7 + 0.5 * h(k, 5)), r * 1.15, r * 0.95, h(k, 13) * M_PI, rockC(k), ROCK_TAG, k, foot ? rocks::MIDDLE : rocks::LOW);
    }
    const double zc = zAt(xf);  // :99
    {  // the water on the bed: three reaches, a small moving step between them
      const double L = xf - x0, at[4] = {x0 + 0.5, x0 + 0.30 * L, x0 + 0.64 * L, xf + 0.9};
      for (int q = 0; q < 3; q++) {
        const double a = at[q] + (q ? 1.0 : 0), b = at[q + 1], y = bedAt(ti, b < xf ? b - 0.05 : xf) + 0.12;
        out.quad({{{a, y, zAt(a) + 1.3}, {b, y, zAt(b) + 1.4}, {b, y, zAt(b) - 1.4}, {a, y, zAt(a) - 1.3}}}, {0, 1, 0}, UVQ, WATER, 0);  // :103
        const double drop = (tiers[ti][2] - top) * 0.5;
        if (q < 2 && drop > 0.2) { out.water.push_back(water::sheetF({b, y, zAt(b) - 1.3}, {b, y, zAt(b) + 1.3}, 0.8, drop)); out.water.push_back(water::splashF({b + 1.1, y - drop + 0.1, zAt(b)}, 0.8)); }
      }
    }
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
      const double y = bedAt(ti, jsMin(x, xf)) + (std::fabs(z) / W > 0.35 ? 0.6 + (std::fabs(z) / W) * 1.5 * h(k, 5) : 0);
      if (n % 3) continue;  // (port) G9: a fern or bracken of the library (24 and 42 triangles), a third as many, instead of a flat-sided green prism
      PlantReq q; q.x = x; q.z = zAt(x) + z; q.species = n % 2 ? "bracken" : "fern"; q.h = 0.7 + 0.6 * h(k, 6); q.spin = h(k, 7) * M_PI * 2; q.hasDy = true; q.dy = y - g(q.x, q.z); out.plants.push_back(q);
    }
  }
  for (int bi = 0; bi < 2; bi++) {  // :128
    const double bx = tiers[bi][1] - 2.5, top = lipOf(bi);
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
  {  // (port) G9: from the last splash down to the pool the hill's own grass covered the rock and the pool's near half: a stony run laid on that ground, water in its middle
    const double xa = tiers[2][1] + 0.9, xb = xl - 1.5; const auto over = [&](double x, double z) { return jsMax(g(x, z), yl) + 0.12; };
    rocks::sheet(out, 8, 6, ROCK_TAG, true, [&](double u, double v, V3& p, V3& c) {
      const double z = (u * 2 - 1) * (3.2 + 1.3 * cliffs::patch(v * 5 + 400, u * 3 + 90, 1.4)), x = xa + (xb - xa) * v, az = std::fabs(u * 2 - 1), n = cliffs::patch(x * 1.6 + 70, z * 1.6 + 400, 1.3), cz = zAt(x) + z;
      const bool rim = u == 0 || u == 1 || v == 1; const double y = rim ? over(x, cz) - 0.6 : over(x, cz) + (az > 0.4 ? 0.2 + 0.6 * n : 0.02), tone = (0.7 + 0.4 * n) * (az > 0.4 ? 1 : 0.7); p = {x, y, cz}; c = {0.33 * tone, 0.29 * tone, 0.24 * tone}; });
    V3 q0{xa + 0.8, over(xa + 0.8, zAt(xa + 0.8)) + 0.16, zAt(xa + 0.8)};
    for (int i = 1; i <= 3; i++) { const double x = xa + 0.8 + (xb - xa - 0.8) * i / 3; const V3 q{x, over(x, zAt(x)) + 0.16, zAt(x)}; const double fall = q0[1] - q[1];
      if (fall > 0.05) out.water.push_back(water::sheetF({q0[0], q0[1], q0[2] - 0.8}, {q0[0], q0[1], q0[2] + 0.8}, q[0] - q0[0], fall)); q0 = q; }
  }
  {  // :137-139 foot ring and its pool
    std::vector<P2> foot;
    for (int i = 0; i < 24; i++) { const double a = (i / 24.0) * M_PI * 2; foot.push_back({xl + jsCos(a) * 6.4, zl + jsSin(a) * 6.4}); }
    out.water.push_back(water::poolF(foot, yl + 0.2, {0.2, 0.3, 0.28}));
  }
  for (int i = 0; i < 16; i++) {  // :148
    const double a = (i / 16.0) * M_PI * 1.6 - 0.8 + M_PI, r = 0.5 + h(i, 8) * 0.6;
    const double sx = xl + jsCos(a) * 6.6, sz = zl + jsSin(a) * 6.6, sg = g(sx, sz);  // (port) G9: a real stone bedded in ITS ground: the prism from yl - 2.5 stood free as a pillar where the slope falls away
    rocks::rock(out, sx, sz, sg - 0.4, jsMax(sg + r * 0.8, jsMin(yl + r * 0.9, sg + 1.4)), r * 1.15, r, h(i, 9) * M_PI, rockC(i + 900), ROCK_TAG, i + 900, rocks::LOW);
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
