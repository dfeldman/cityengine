// landmarks/paris/carousels.ts — parisManege (acclimCarrousel shares it). `// carousels.ts:N`. out.rotors (the turning deck and its riders) is a
// side channel with its own mesh, not in the static mesh: documented no-op, so car/plane/elephant (rotor-only) are not ported.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "sf_wharf_kit.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace carousels_ts {
using sf_wharf_kit::tube;
// carousels.ts:26 the canopy's two colours and the rounding board's panel, by seed
inline const std::array<std::array<Rgb, 3>, 5> SCHEMES = {{
  {{{0.78, 0.16, 0.16}, {0.96, 0.93, 0.86}, {0.2, 0.36, 0.6}}},
  {{{0.16, 0.34, 0.66}, {0.96, 0.94, 0.88}, {0.8, 0.22, 0.2}}},
  {{{0.18, 0.44, 0.3}, {0.92, 0.84, 0.55}, {0.75, 0.2, 0.3}}},
  {{{0.86, 0.45, 0.6}, {0.97, 0.95, 0.92}, {0.3, 0.55, 0.75}}},
  {{{0.92, 0.72, 0.2}, {0.96, 0.94, 0.9}, {0.22, 0.4, 0.62}}},
}};
// carousels.ts:34
inline double hash(double seed, double k) {
  const uint32_t a = (uint32_t)(toInt32(seed) ^ imul(k, 0x9e3779b1)) >> 0;
  const uint32_t b = (uint32_t)imul((double)a, 0x85ebca6b);
  return double(b % 1000) / 1000;
}
}  // namespace carousels_ts

// carousels.ts:90
inline void parisManege(MeshBuilder& out, const Fit& fit) {
  using namespace carousels_ts;
  const double y0 = fit.grade.value_or(0);
  const double R = jsMax(2.6, jsMin(5.0, jsMin(fit.hx, fit.hz) - 0.4));
  const double ringLen = fit.ring ? double(fit.ring->size()) : 0;
  const double ringX = (fit.ring && !fit.ring->empty()) ? (*fit.ring)[0].x : 0;
  const double seed = jsRound(fit.hx * 1000 + fit.hz * 37 + ringLen * 7 + ringX * 13);
  const auto& sch = SCHEMES[size_t(std::floor(hash(seed, 1) * 5))];
  const Rgb C1 = sch[0], C2 = sch[1], PANEL = sch[2];
  const Rgb GOLD{0.86, 0.7, 0.3};
  const double MT = surfaceTag("metal"), WT = surfaceTag("clapboard");
  const double TOP = 2.9 + R * 0.12, PEAK = TOP + 1.2 + R * 0.25;
  const double PI = 3.141592653589793;
  // carousels.ts:97 the standing parts
  prism(out, 0, 0, y0, y0 + 0.22, R + 0.5, 24, {0.58, 0.56, 0.52}, surfaceTag("concrete"));
  const int FN = 28;
  for (int k = 0; k < FN; k++) {
    if (k == 0 || k == 1) continue;
    const double a0 = (double(k) / FN) * PI * 2, a1 = (double(k + 1) / FN) * PI * 2;
    auto q = [&](double a, double y) -> V3 { return {jsSin(a) * (R + 1.4), y0 + y, jsCos(a) * (R + 1.4)}; };
    tube(out, q(a0, 0), q(a0, 0.75), 0.02, 4, {0.15, 0.25, 0.2}, MT);
    tube(out, q(a0, 0.72), q(a1, 0.72), 0.018, 4, {0.15, 0.25, 0.2}, MT);
  }
  const int POSTS = R > 3.5 ? 12 : 8;
  for (int k = 0; k < POSTS; k++) {
    const double a = ((k + 0.5) / POSTS) * PI * 2;
    tube(out, {jsSin(a) * (R + 0.3), y0 + 0.22, jsCos(a) * (R + 0.3)}, {jsSin(a) * (R + 0.3), y0 + TOP, jsCos(a) * (R + 0.3)}, 0.06, 6, (k % 2) ? GOLD : C2, MT);
  }
  // carousels.ts:112 the rounding board
  const int N = 24;
  for (int k = 0; k < N; k++) {
    const double a0 = (double(k) / N) * PI * 2, a1 = (double(k + 1) / N) * PI * 2, am = (a0 + a1) / 2;
    auto q = [&](double a, double y) -> V3 { return {jsSin(a) * (R + 0.45), y0 + y, jsCos(a) * (R + 0.45)}; };
    const V3 nm{jsSin(am), 0, jsCos(am)};
    out.quad({{q(a0, TOP - 0.6), q(a1, TOP - 0.6), q(a1, TOP), q(a0, TOP)}}, nm, UVQ, (k % 2) ? PANEL : C2, WT);
    out.quad({{q(a0, TOP - 0.05), q(a1, TOP - 0.05), q(a1, TOP + 0.06), q(a0, TOP + 0.06)}}, nm, UVQ, GOLD, MT);
    out.quad({{q(a0, TOP - 0.66), q(a1, TOP - 0.66), q(a1, TOP - 0.56), q(a0, TOP - 0.56)}}, nm, UVQ, GOLD, MT);
    const V3 b = q(am, TOP - 0.3);
    box(out, b[0] * 1.01, b[1], b[2] * 1.01, 0.05, 0.05, 0.05, {1, 0.92, 0.6}, EMIT);
    const V3 v{jsSin(am) * (R + 0.47), y0 + TOP - 0.95, jsCos(am) * (R + 0.47)};
    out.quad({{q(a0, TOP - 0.66), q(a1, TOP - 0.66), v, v}}, nm, UVQ, (k % 2) ? C1 : C2, WT);
  }
  // carousels.ts:129 the canopy
  const int SEG = 16;
  for (int k = 0; k < SEG; k++) {
    const double a0 = (double(k) / SEG) * PI * 2, a1 = (double(k + 1) / SEG) * PI * 2, am = (a0 + a1) / 2;
    auto rim = [&](double a) -> V3 { return {jsSin(a) * (R + 0.6), y0 + TOP, jsCos(a) * (R + 0.6)}; };
    auto mid = [&](double a) -> V3 { return {jsSin(a) * (R * 0.45), y0 + TOP + (PEAK - TOP) * 0.6, jsCos(a) * (R * 0.45)}; };
    const V3 apex{0, y0 + PEAK, 0};
    const Rgb col = (k % 2) ? C1 : C2;
    out.quad({{rim(a0), rim(a1), mid(a1), mid(a0)}}, V3{jsSin(am) * 0.6, 1, jsCos(am) * 0.6}, UVQ, col, WT);
    out.quad({{mid(a0), mid(a1), apex, apex}}, V3{jsSin(am) * 0.9, 1, jsCos(am) * 0.9}, UVQ, col, WT);
  }
  tube(out, {0, y0 + PEAK - 0.1, 0}, {0, y0 + PEAK + 1.0, 0}, 0.04, 6, GOLD, MT);
  prism(out, 0, 0, y0 + PEAK + 0.05, y0 + PEAK + 0.3, 0.15, 8, C1, MT, 0.02);
  out.quad({{V3{0, y0 + PEAK + 0.95, 0}, V3{0.7, y0 + PEAK + 0.8, 0.05}, V3{0.7, y0 + PEAK + 0.8, 0.05}, V3{0, y0 + PEAK + 0.6, 0}}}, V3{0, 0, 1}, UVQ, C1, WT);
  out.quad({{V3{0, y0 + PEAK + 0.95, 0}, V3{0, y0 + PEAK + 0.6, 0}, V3{0.7, y0 + PEAK + 0.8, 0.05}, V3{0.7, y0 + PEAK + 0.8, 0.05}}}, V3{0, 0, -1}, UVQ, C2, WT);
  // carousels.ts:151 what turns (deck, drum, riders): out.rotors, a separate animated mesh — not in the static mesh
}
inline void acclimCarrousel(MeshBuilder& out, const Fit& fit) { parisManege(out, fit); }
}  // namespace geo
