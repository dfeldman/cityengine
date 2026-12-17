// landmarks/paris/carousels.ts — parisManege (acclimCarrousel shares it). `// carousels.ts:N`. The turning deck and its riders (car, plane,
// elephant, horse) go to out.rotors (MeshBuilder::rotors), their own mesh, spun by the renderer.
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
#include "../js_atrig.hpp"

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
// carousels.ts:37 a child's car on the deck, nose along the way it turns (`a` from +x about the vertical), from (x, y, z)
inline void car(MeshBuilder& mb, double x, double y, double z, double a, const Rgb& c, double tag) {
  const double cs = jsCos(a), sn = jsSin(a);
  auto P = [&](double u, double v, double w) -> V3 { return {x + u * cs - w * sn, y + v, z + u * sn + w * cs}; };
  tube(mb, P(-0.45, 0.32, 0), P(0.45, 0.32, 0), 0.24, 8, c, tag, 0.2);
  tube(mb, P(-0.15, 0.55, 0), P(0.12, 0.55, 0), 0.16, 8, {0.15, 0.15, 0.16}, tag, 0.14);  // carousels.ts:42 the seat's back
  const double wh[4][2] = {{-0.3, 0.24}, {0.3, 0.24}, {-0.3, -0.24}, {0.3, -0.24}};
  for (const auto& q : wh) tube(mb, P(q[0], 0.13, q[1] - 0.04), P(q[0], 0.13, q[1] + 0.04), 0.13, 8, {0.1, 0.1, 0.1}, tag);
  tube(mb, P(0.25, 0.55, 0), P(0.3, 0.75, 0), 0.02, 4, {0.85, 0.7, 0.3}, tag);  // carousels.ts:44 the steering wheel's column
}
// carousels.ts:48 an aeroplane on its pole: the fuselage, the wings, the tail, a propeller
inline void plane(MeshBuilder& mb, double x, double y, double z, double a, const Rgb& c, double tag) {
  const double cs = jsCos(a), sn = jsSin(a);
  auto P = [&](double u, double v, double w) -> V3 { return {x + u * cs - w * sn, y + v, z + u * sn + w * cs}; };
  tube(mb, P(-0.6, 0.9, 0), P(0.55, 0.95, 0), 0.2, 8, c, tag, 0.16);
  tube(mb, P(0.05, 0.88, -0.75), P(0.05, 0.88, 0.75), 0.12, 4, {0.95, 0.94, 0.9}, tag);  // carousels.ts:53 the wings
  tube(mb, P(-0.55, 1.0, 0), P(-0.6, 1.3, 0), 0.08, 4, c, tag, 0.04);  // carousels.ts:54 the tail fin
  tube(mb, P(0.58, 0.7, 0), P(0.58, 1.2, 0), 0.03, 4, {0.2, 0.2, 0.2}, tag);  // carousels.ts:55 the propeller
}
// carousels.ts:59 an elephant: the barrel, the head, the trunk curled down, four legs, the ears
inline void elephant(MeshBuilder& mb, double x, double y, double z, double a, double tag) {
  const double cs = jsCos(a), sn = jsSin(a); const Rgb G{0.62, 0.62, 0.66};
  auto P = [&](double u, double v, double w) -> V3 { return {x + u * cs - w * sn, y + v, z + u * sn + w * cs}; };
  tube(mb, P(-0.45, 0.85, 0), P(0.35, 0.88, 0), 0.32, 8, G, tag, 0.3);
  tube(mb, P(0.35, 1.0, 0), P(0.6, 1.05, 0), 0.22, 8, G, tag, 0.18);
  tube(mb, P(0.66, 1.0, 0), P(0.75, 0.45, 0), 0.07, 6, G, tag, 0.045);
  for (const double w : {-0.18, 0.18}) {  // carousels.ts:65
    tube(mb, P(-0.3, 0.6, w), P(-0.3, 0.1, w), 0.09, 6, G, tag);
    tube(mb, P(0.22, 0.6, w), P(0.22, 0.1, w), 0.09, 6, G, tag);
    tube(mb, P(0.42, 1.05, w * 1.6), P(0.4, 0.85, w * 2.2), 0.14, 4, {0.85, 0.55, 0.6}, tag, 0.06);  // carousels.ts:68 the ears
  }
  tube(mb, P(-0.05, 1.18, 0), P(0.15, 1.18, 0), 0.24, 8, {0.8, 0.2, 0.25}, tag, 0.24);  // carousels.ts:70 the saddle cloth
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
  // carousels.ts:122 what turns: the deck, the mirrored drum round the centre pole, the riders on their brass poles
  Rotor rot; MeshBuilder& turn = *rot.mb;
  const Rgb BRASS{0.86, 0.72, 0.36}, DECK{0.5, 0.36, 0.25};
  prism(turn, 0, 0, y0 + 0.22, y0 + 0.4, R, 24, DECK, WT);
  prism(turn, 0, 0, y0 + 0.4, y0 + TOP - 0.1, 0.55, 10, C2, WT);
  prism(turn, 0, 0, y0 + 1.0, y0 + 2.0, 0.58, 10, {0.75, 0.82, 0.88}, surfaceTag("glass"));
  const Rgb coats[5] = {{0.95, 0.94, 0.9}, {0.55, 0.36, 0.22}, {0.25, 0.2, 0.18}, {0.92, 0.82, 0.62}, {0.7, 0.7, 0.72}};
  const Rgb others[4] = {C1, PANEL, {0.95, 0.75, 0.2}, {0.3, 0.6, 0.35}};
  std::vector<std::array<double, 2>> rings;  // carousels.ts:130
  if (R > 3.6) rings = {{R - 0.6, 12}, {R - 1.7, 8}}; else rings = {{R - 0.6, jsMax(6, jsRound(R * 2.6))}};
  int n = 0;
  for (const auto& rc : rings) {
    const double rr = rc[0], cnt = rc[1];
    for (int k = 0; k < cnt; k++) {
      const double a = ((k + (rr < R - 1 ? 0.5 : 0)) / cnt) * PI * 2;  // carousels.ts:134
      const double x = jsSin(a) * rr, z = jsCos(a) * rr;
      const double heading = jsAtan2(-jsSin(a), jsCos(a));
      const double kind = hash(seed, 10 + n);
      const double fl = y0 + 0.4;
      if (kind < 0.62) {  // carousels.ts:140
        const double bob = 0.2 * jsSin(k * 1.9 + rr);
        tube(turn, {x, fl, z}, {x, y0 + TOP - 0.6, z}, 0.03, 6, BRASS, MT);
        sf_wharf_kit::horse(turn, x, fl + 0.25 + bob, z, heading, coats[n % 5], others[n % 4], WT);
      } else if (kind < 0.8) {
        car(turn, x, fl, z, heading, others[(n + 1) % 4], WT);
      } else if (kind < 0.92) {
        tube(turn, {x, fl, z}, {x, y0 + TOP - 0.6, z}, 0.03, 6, BRASS, MT);
        plane(turn, x, fl + 0.3, z, heading, others[(n + 2) % 4], WT);
      } else {
        elephant(turn, x, fl, z, heading, WT);
      }
      n++;
    }
  }
  rot.x = 0; rot.y = 0; rot.z = 0; rot.nx = 0; rot.ny = 1; rot.nz = 0; rot.rpm = 4 + hash(seed, 3) * 2;  // carousels.ts:154
  out.rotors.push_back(rot);
}
inline void acclimCarrousel(MeshBuilder& out, const Fit& fit) { parisManege(out, fit); }
}  // namespace geo
