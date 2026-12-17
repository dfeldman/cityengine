// landmarks/paris/venues/parks.ts — sibylleTemple, chateauBagatelle, rotondeChartres, citroenGreenhouse (keys citroenSerreNord/Sud).
// Line-by-line; `// parks.ts:N`. File-local names in geo::venues_parks_ts.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {
namespace venues_parks_ts {
using bowl_ts::quadN;
// parks.ts:25
inline const Rgb STONE = hex("#e3dac6");
inline const Rgb STONE_DK = shade(STONE, 0.85);
inline const Rgb DARK = {0.16, 0.17, 0.18};
inline const Rgb ZINC = {0.48, 0.52, 0.54};

// parks.ts:31 — a drum's wall from y0 to y1 at radius r (to r1 at the top), n sides
inline void drum(MeshBuilder& out, double cx, double cz, double y0, double y1, double r, int n, const Rgb& c, double tag = 0, double r1 = -1) {
  if (r1 < 0) r1 = r;
  prism(out, cx, cz, y0, y1, r, n, c, tag, r1);
}

// parks.ts:36 — arched openings round a drum
inline void drumArches(MeshBuilder& out, double r, double y0, double h, double w, int n, double phase = 0) {
  for (int i = 0; i < n; i++) {
    const double a = ((i + phase) / n) * M_PI * 2;
    const double s = jsSin(a);
    const double c = jsCos(a);
    const double tx = c;
    const double tz = -s;
    auto P = [&](double u, double y) -> V3 { return {s * (r + 0.04) + tx * u, y, c * (r + 0.04) + tz * u}; };
    quadN(out, {{P(-w / 2, y0), P(w / 2, y0), P(w / 2, y0 + h - w / 2), P(-w / 2, y0 + h - w / 2)}}, V3{s, 0, c}, DARK);
    // parks.ts:46 — the round head as a fan of four
    for (int k = 0; k < 4; k++) {
      const double a0 = ((double)k / 4) * M_PI;
      const double a1 = ((double)(k + 1) / 4) * M_PI;
      const double yc = y0 + h - w / 2;
      quadN(out, {{P(0, yc), P(jsCos(a0) * w / 2, yc + jsSin(a0) * w / 2), P(jsCos(a1) * w / 2, yc + jsSin(a1) * w / 2), P(0, yc)}}, V3{s, 0, c}, DARK);
    }
  }
}
}  // namespace venues_parks_ts

// parks.ts:58 — Temple de la Sibylle
inline void sibylleTemple(MeshBuilder& out, const Fit& fit) {
  using namespace venues_parks_ts;
  const double conc = surfaceTag("ashlar");
  const double R = jsMin(jsMax(jsMin(fit.hx, fit.hz), 2.4), 4);
  const double g = fit.groundAt ? fit.groundAt(0, 0) : 0.5;
  // parks.ts:62 — the podium, three steps up
  for (int k = 0; k < 3; k++) drum(out, 0, 0, g - 0.6, g + 0.35 * (k + 1), R + 0.6 - k * 0.3, 24, STONE_DK, conc);
  const double y0 = g + 1.05;
  const double colH = 6.2;
  // parks.ts:66 — eight Corinthian columns
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2;
    const double x = jsSin(a) * (R - 0.35);
    const double z = jsCos(a) * (R - 0.35);
    column(out, x, z, y0, y0 + colH - 0.6, 0.3, STONE);
    prism(out, x, z, y0 + colH - 0.6, y0 + colH, 0.32, 8, STONE, 0, 0.42);
  }
  // parks.ts:73 — the entablature, the low dome on its drum, the finial
  drum(out, 0, 0, y0 + colH, y0 + colH + 1.1, R, 24, STONE, conc);
  drum(out, 0, 0, y0 + colH + 1.1, y0 + colH + 1.35, R + 0.15, 24, STONE_DK, conc);
  dome(out, 0, 0, y0 + colH + 1.35, R - 0.1, R * 0.62, STONE);
  prism(out, 0, 0, y0 + colH + 1.35 + R * 0.6, y0 + colH + 2.4 + R * 0.6, 0.25, 8, STONE, 0, 0.08);
  // parks.ts:78 — the dark cella's shadow behind the columns
  drum(out, 0, 0, y0, y0 + 0.1, R - 0.7, 16, STONE_DK, conc);
  quadN(out, {{V3{-R + 0.4, y0 + colH - 0.02, -R + 0.4}, V3{R - 0.4, y0 + colH - 0.02, -R + 0.4}, V3{R - 0.4, y0 + colH - 0.02, R - 0.4}, V3{-R + 0.4, y0 + colH - 0.02, R - 0.4}}}, V3{0, -1, 0}, shade(STONE, 0.6));
}

// parks.ts:86 — Chateau de Bagatelle
inline void chateauBagatelle(MeshBuilder& out, const Fit& fit) {
  using namespace venues_parks_ts;
  const double ash = surfaceTag("ashlar");
  const double hx = jsMin(jsMax(fit.hx, 7), 12);
  const double hz = jsMin(jsMax(fit.hz, 6), 11);
  const double g = fit.grade.value_or(0.5);
  const double bowDeep = 3.3 * (hz / 9.3);
  const double zf = -hz + bowDeep;
  const double eaves = g + 10;
  const Rgb glass = {0.2, 0.22, 0.24};
  // parks.ts:96 — the block, a plinth, two storeys of tall windows, the cornice and balustrade
  box(out, 0, (g - 0.5 + eaves) / 2, (zf + hz) / 2, hx, (eaves - g + 0.5) / 2, (hz - zf) / 2, STONE, ash);
  box(out, 0, g + 0.4, (zf + hz) / 2, hx + 0.3, 0.9, (hz - zf) / 2 + 0.3, STONE_DK, ash);
  box(out, 0, g + 5, (zf + hz) / 2, hx + 0.15, 0.25, (hz - zf) / 2 + 0.15, STONE_DK, ash);
  box(out, 0, eaves + 0.35, (zf + hz) / 2, hx + 0.45, 0.35, (hz - zf) / 2 + 0.45, STONE_DK, ash);
  const double zn[2][2] = {{zf - 0.03, -1}, {hz + 0.03, 1}};
  const double wins[2][2] = {{g + 1.5, 3.2}, {g + 6, 2.8}};
  for (const auto& zz : zn) {
    const double z = zz[0], n = zz[1];
    for (int i = 0; i < 5; i++) {
      const double x = -hx + 1.8 + ((2 * hx - 3.6) * i) / 4;
      if (n < 0 && std::fabs(x) < 4.5) continue;
      for (const auto& w : wins) box(out, x, w[0] + w[1] / 2, z, 0.65, w[1] / 2, 0.03, glass, 0);
    }
  }
  const double xn[2] = {-hx - 0.03, hx + 0.03};
  for (double x : xn) {
    for (int i = 0; i < 4; i++) {
      const double z = zf + 1.5 + ((hz - zf - 3) * i) / 3;
      for (const auto& w : wins) box(out, x, w[0] + w[1] / 2, z, 0.03, w[1] / 2, 0.65, glass, 0);
    }
  }
  // parks.ts:113 — the balustrade round the roof
  const double by = eaves + 0.7;
  const double sides[4][4] = {{-hx, zf, hx, zf}, {-hx, hz, hx, hz}, {-hx, zf, -hx, hz}, {hx, zf, hx, hz}};
  for (const auto& sd : sides) {
    const double x0 = sd[0], z0 = sd[1], x1 = sd[2], z1 = sd[3];
    const double L = jsHypot({x1 - x0, z1 - z0});
    const double m = jsRound(L / 0.5);
    for (int k = 0; k <= m; k++) box(out, x0 + ((x1 - x0) * k) / m, by + 0.45, z0 + ((z1 - z0) * k) / m, 0.09, 0.4, 0.09, STONE, ash);
    box(out, (x0 + x1) / 2, by + 0.95, (z0 + z1) / 2, jsMax(0.16, std::fabs(x1 - x0) / 2), 0.1, jsMax(0.16, std::fabs(z1 - z0) / 2), STONE, ash);
  }
  // parks.ts:120 — the flat roof behind the balustrade
  box(out, 0, eaves + 0.75, (zf + hz) / 2, hx - 0.3, 0.05, (hz - zf) / 2 - 0.3, ZINC, 0);
  // parks.ts:122 — the bow
  const double br = 4.4 * (hx / 9.6);
  const double bz = zf + br - bowDeep;
  for (int k = 0; k < 10; k++) {
    const double a0 = M_PI + ((double)k / 10) * M_PI;
    const double a1 = M_PI + ((double)(k + 1) / 10) * M_PI;
    auto P = [&](double a, double y, double r) -> V3 { return {jsCos(a) * r, y, bz + jsSin(a) * r}; };
    const double am = (a0 + a1) / 2;
    quadN(out, {{P(a0, g - 0.5, br), P(a1, g - 0.5, br), P(a1, eaves, br), P(a0, eaves, br)}}, V3{jsCos(am), 0, jsSin(am)}, STONE, ash);
    quadN(out, {{P(a0, eaves, br + 0.4), P(a1, eaves, br + 0.4), P(a1, eaves + 0.7, br + 0.4), P(a0, eaves + 0.7, br + 0.4)}}, V3{jsCos(am), 0, jsSin(am)}, STONE_DK, ash);
    if (k % 2 == 1) for (const auto& w : wins) {
      const double y0 = w[0], h = w[1];
      auto Q = [&](double u, double y) -> V3 { return {jsCos(am) * (br + 0.03) - jsSin(am) * u, y, bz + jsSin(am) * (br + 0.03) + jsCos(am) * u}; };
      quadN(out, {{Q(-0.6, y0), Q(0.6, y0), Q(0.6, y0 + h), Q(-0.6, y0 + h)}}, V3{jsCos(am), 0, jsSin(am)}, glass);
    }
  }
  drum(out, 0, bz + 1.2, eaves + 0.7, eaves + 2.2, br * 0.85, 20, STONE, ash);
  dome(out, 0, bz + 1.2, eaves + 2.2, br * 0.85, br * 0.42, ZINC);
  prism(out, 0, bz + 1.2, eaves + 2.2 + br * 0.4, eaves + 3.2 + br * 0.4, 0.5, 8, ZINC, 0, 0.3);
  // parks.ts:142 — the court front (+z): a frontispiece of four Tuscan columns carrying a balcony
  for (double x : {-3.0, -1.0, 1.0, 3.0}) column(out, x, hz + 1.1, g + 0.8, g + 4.8, 0.3, STONE);
  box(out, 0, g + 5.1, hz + 0.7, 3.8, 0.3, 0.9, STONE_DK, ash);
  box(out, 0, g + 2.4, hz + 0.03, 1.1, 1.6, 0.03, glass, 0);
}

// parks.ts:150 — Rotonde de Chartres
inline void rotondeChartres(MeshBuilder& out, const Fit& fit) {
  using namespace venues_parks_ts;
  const double ash = surfaceTag("ashlar");
  const double R = jsMin(jsMax(jsMin(fit.hx, fit.hz), 5), 8.5);
  const double g = fit.groundAt ? fit.groundAt(0, 0) : 0.5;
  // parks.ts:154 — three steps, the core drum, the peristyle of sixteen columns, its entablature
  for (int k = 0; k < 3; k++) drum(out, 0, 0, g - 0.6, g + 0.25 * (k + 1), R - k * 0.3, 32, STONE_DK, ash);
  const double y0 = g + 0.75;
  const double core = R - 2.4;
  drum(out, 0, 0, y0, y0 + 7, core, 24, STONE, ash);
  drumArches(out, core, y0 + 0.6, 4.6, 1.4, 8);
  for (int i = 0; i < 16; i++) {
    const double a = ((i + 0.5) / 16) * M_PI * 2;
    const double x = jsSin(a) * (R - 0.75);
    const double z = jsCos(a) * (R - 0.75);
    column(out, x, z, y0, y0 + 6.2, 0.42, STONE);
    box(out, x, y0 + 6.3, z, 0.52, 0.1, 0.52, STONE, ash);
  }
  drum(out, 0, 0, y0 + 6.4, y0 + 7.4, R - 0.35, 32, STONE, ash);
  drum(out, 0, 0, y0 + 7.4, y0 + 7.8, R - 0.15, 32, STONE_DK, ash);
  // parks.ts:168 — the peristyle's ceiling, and the terrace round the upper drum
  drum(out, 0, 0, y0 + 7.8, y0 + 7.9, R - 0.2, 32, ZINC, 0, core + 0.5);
  // parks.ts:170 — the upper drum with its twelve arched windows, the cornice, the low zinc dome
  const double top = y0 + 7.8;
  drum(out, 0, 0, top, top + 7, core + 0.4, 24, STONE, ash);
  drumArches(out, core + 0.4, top + 1.2, 4, 1.3, 12, 0.5);
  drum(out, 0, 0, top + 7, top + 7.6, core + 0.8, 24, STONE_DK, ash);
  dome(out, 0, 0, top + 7.6, core + 0.6, 2.6, ZINC);
  prism(out, 0, 0, top + 9.9, top + 10.9, 0.7, 8, ZINC, 0, 0.5);
}

// parks.ts:182 — the Citroen greenhouses
inline void citroenGreenhouse(MeshBuilder& out, const Fit& fit) {
  using namespace venues_parks_ts;
  const double glassT = surfaceTag("glass");
  const double metal = surfaceTag("metal");
  const double hx = jsMin(jsMax(fit.hx, 10), 26);
  const double hz = jsMin(jsMax(fit.hz, 5), 9);
  const double g = fit.grade.value_or(0.5);
  const double H = 15;
  const double ridge = H + 2.2;
  const Rgb GL = {0.6, 0.7, 0.72};
  const Rgb LEAF = {0.24, 0.38, 0.24};
  const Rgb FR = {0.38, 0.36, 0.33};
  const Rgb STONE_B = {0.72, 0.7, 0.66};
  // parks.ts:194 — a granite plinth
  box(out, 0, g + 0.2, 0, hx + 0.3, 0.7, hz + 0.3, STONE_B, surfaceTag("granite"));
  const double y0 = g + 0.9;
  // parks.ts:197 — the long walls and the two gable ends
  const double walls[4][6] = {
    {-hx, -hz, hx, -hz, 0, -1}, {hx, hz, -hx, hz, 0, 1}, {-hx, hz, -hx, -hz, -1, 0}, {hx, -hz, hx, hz, 1, 0},
  };
  for (const auto& w : walls) {
    const double a[2] = {w[0], w[1]}, b[2] = {w[2], w[3]}, n[2] = {w[4], w[5]};
    const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
    const double m = jsMax(2, jsRound(L / 2.5));
    const bool gable = n[1] == 0;
    for (int k = 0; k < m; k++) {
      const double f0 = k / m;
      const double f1 = (k + 1) / m;
      const double pa[2] = {a[0] + (b[0] - a[0]) * f0, a[1] + (b[1] - a[1]) * f0};
      const double pb[2] = {a[0] + (b[0] - a[0]) * f1, a[1] + (b[1] - a[1]) * f1};
      auto top = [&](const double* p) -> double { return gable ? H + (ridge - H) * (1 - std::fabs(p[1]) / hz) : H; };
      const double leaf = 3 + 3 * std::fabs(jsSin(k * 2.1 + a[0] * 0.13));
      quadN(out, {{V3{pa[0], y0, pa[1]}, V3{pb[0], y0, pb[1]}, V3{pb[0], g + leaf, pb[1]}, V3{pa[0], g + leaf, pa[1]}}}, V3{n[0], 0, n[1]}, LEAF, glassT);
      quadN(out, {{V3{pa[0], g + leaf, pa[1]}, V3{pb[0], g + leaf, pb[1]}, V3{pb[0], g + top(pb), pb[1]}, V3{pa[0], g + top(pa), pa[1]}}}, V3{n[0], 0, n[1]}, GL, glassT);
      strut(out, V3{pa[0] + n[0] * 0.1, y0, pa[1] + n[1] * 0.1}, V3{pa[0] + n[0] * 0.1, g + top(pa), pa[1] + n[1] * 0.1}, 0.22, 0.22, FR, metal, false);
    }
    // parks.ts:217 — the transoms, every three metres
    for (double y = 3; y < H; y += 3) strut(out, V3{a[0] + n[0] * 0.1, g + y, a[1] + n[1] * 0.1}, V3{b[0] + n[0] * 0.1, g + y, b[1] + n[1] * 0.1}, 0.16, 0.16, FR, metal, false);
  }
  // parks.ts:220 — the roof
  for (double s : {-1.0, 1.0}) {
    quadN(out, {{V3{-hx, g + H, s * hz}, V3{hx, g + H, s * hz}, V3{hx, g + ridge, 0}, V3{-hx, g + ridge, 0}}}, V3{0, 1, s * 0.3}, GL, glassT);
    for (double x = -hx; x <= hx + 0.01; x += 2.5) strut(out, V3{x, g + H + 0.1, s * hz}, V3{x, g + ridge + 0.1, 0}, 0.18, 0.18, FR, metal, false);
  }
  strut(out, V3{-hx, g + ridge + 0.15, 0}, V3{hx, g + ridge + 0.15, 0}, 0.35, 0.35, FR, metal, false);
  for (double s : {-1.0, 1.0}) strut(out, V3{-hx, g + H + 0.1, s * hz}, V3{hx, g + H + 0.1, s * hz}, 0.3, 0.3, FR, metal, false);
}
// parks.ts:230 — one name per greenhouse
inline void citroenSerreNord(MeshBuilder& o, const Fit& f) { citroenGreenhouse(o, f); }
inline void citroenSerreSud(MeshBuilder& o, const Fit& f) { citroenGreenhouse(o, f); }

}  // namespace geo
