// lmT12b a: paris/buren-columns.ts (burenColumns), paris/carnavalet-court.ts (carnavaletCourt), paris/carrousel-montmartre.ts (carrouselMontmartre).

#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <utility>
#include <vector>
#include "sf_wharf_kit.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace buren_columns_ts {
constexpr double FIXED_ = 0;
constexpr int NX = 20, NZ = 13;
constexpr double PITCH = 3.19, R = 0.45;
constexpr int SIDES = 16;
constexpr double HEIGHTS[3] = {0.087, 0.35, 0.62};
constexpr int TRENCH_I[3] = {3, 8, 13};
constexpr double SLAB_H = 0.03, TRENCH_FLOOR = 0.04, BAR_W = 0.09, BAR_PITCH = 0.42, BAR_H = 0.012;
inline const Rgb WHITE{0.93, 0.93, 0.91}, BLACK{0.07, 0.07, 0.08}, ASPHALT{0.2, 0.2, 0.21}, WATER{0.1, 0.16, 0.24}, STEEL{0.34, 0.35, 0.37};
}  // namespace buren_columns_ts

inline void burenColumns(MeshBuilder& out, const Fit&) {  // buren-columns.ts:30
  using namespace buren_columns_ts;
  const double MARBLE = surfaceTag("stucco"), METAL = surfaceTag("metal");
  auto tb = [&](double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c, double tag) {
    box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, tag);
  };
  auto cx = [&](int i) { return (i - (NX - 1.0) / 2) * PITCH; };
  auto cz = [&](int j) { return (j - (NZ - 1.0) / 2) * PITCH; };
  const double hx = NX * PITCH / 2, hz = NZ * PITCH / 2;
  std::set<int> trench(TRENCH_I, TRENCH_I + 3);
  double x0 = -hx;
  std::vector<std::pair<double, double>> strips;
  for (int i = 0; i <= NX; i++) {
    const double edge = -hx + i * PITCH;
    const bool isT = i < NX && trench.count(i);
    if (isT || i == NX) { if (edge > x0 + 1e-6) strips.push_back({x0, edge}); x0 = edge + PITCH; }
  }
  for (auto& s : strips) tb(s.first, s.second, -hz, hz, 0, SLAB_H, ASPHALT, METAL);
  for (int i : TRENCH_I) {
    const double a = cx(i) - PITCH / 2, b = cx(i) + PITCH / 2;
    tb(a, b, -hz, hz, 0, TRENCH_FLOOR, WATER, METAL);
    for (double z = -hz + BAR_PITCH / 2; z < hz; z += BAR_PITCH) tb(a, b, z - BAR_W / 2, z + BAR_W / 2, TRENCH_FLOOR, TRENCH_FLOOR + BAR_H, STEEL, METAL);
  }
  auto ring = [&](double x, double z, double h, double y0) {
    auto pt = [&](int k, double y) -> V3 {
      const double a = (double(k) / SIDES) * M_PI * 2 + M_PI / SIDES;
      return {x + jsSin(a) * R, y, z + jsCos(a) * R};
    };
    for (int k = 0; k < SIDES; k++) {
      const V3 p0 = pt(k, y0), p1 = pt(k + 1, y0), q1 = pt(k + 1, h), q0 = pt(k, h);
      const double am = ((k + 0.5) / SIDES) * M_PI * 2 + M_PI / SIDES;
      out.quad({{p0, p1, q1, q0}}, V3{jsSin(am), 0, jsCos(am)}, UVQ, (k % 2) ? BLACK : WHITE, 0 /* FIXED | MARBLE: JS | truncates the fractional tag to 0 */);
    }
    for (int k = 0; k < SIDES; k += 2) out.quad({{pt(k, h), pt(k + 1, h), pt(k + 2, h), V3{x, h, z}}}, V3{0, 1, 0}, UVQ, WHITE, 0);
  };
  for (int i = 0; i < NX; i++) {
    for (int j = 0; j < NZ; j++) {
      const bool sunk = trench.count(i) != 0;
      const double h = sunk ? TRENCH_FLOOR + 0.05 : SLAB_H + HEIGHTS[((i * 5 + j * 3 + (i * j) % 4) % 9) / 3];
      ring(cx(i), cz(j), h, sunk ? TRENCH_FLOOR : 0);
    }
  }
}

inline void carnavaletCourt(MeshBuilder& out, const Fit& fit) {  // carnavalet-court.ts:15
  const Rgb stone = hex("#cfc2a8"), trim = hex("#dacdb3"), dark = hex("#2d2c2a"), bronze = hex("#3d4a40"), slate = hex("#6a7076");
  const double hx = fit.hx, hz = fit.hz;
  const double g = 0.7;
  block(out, -hx, hx, -hz, hz, 0, 0.56, hex("#cfc6b3"));
  block(out, -hx - 2, hx + 2, hz, hz + 10, 0, 12, stone);
  roof(out, -hx - 2.3, hx + 2.3, hz - 0.3, hz + 10.3, 12, 6.5, 2.4, 5.3, slate);
  MeshBuilder q;
  CourtFacadeOpts o{stone, trim, dark}; o.reliefs = true; o.lucarnes = true;
  courtFacade(q, 2 * hx + 4, 12, o);
  placed(out, q, 0, 0, hz);
  for (int k = 0; k < 4; k++) {
    const double x = -hx * 0.75 + k * hx * 0.5;
    pane(out, Face::mz, hz - 0.36, x, g + 6.8, 0.9, 2.9, hex("#e6dbc6"), 0.03);
    pane(out, Face::mz, hz - 0.38, x, g + 7.4, 0.42, 1.8, hex("#c9bfae"), 0.03);
  }
  block(out, -1.4, 1.4, -1.4, 1.4, g, g + 2.8, trim);
  block(out, -1.6, 1.6, -1.6, 1.6, g + 2.8, g + 3.1, stone);
  prism(out, 0, 0, g + 3.1, g + 4.9, 0.45, 8, bronze, 0, 0.5);
  prism(out, 0, 0, g + 4.9, g + 5.9, 0.42, 8, bronze, 0, 0.32);
  prism(out, 0, 0, g + 5.9, g + 6.4, 0.24, 8, bronze);
  beam(out, {0.3, g + 5.5, 0}, {1.05, g + 4.8, -0.35}, 0.09, bronze);
  for (int a = 0; a < 16; a++) {
    const double t = (double(a) / 16) * M_PI * 2;
    prism(out, jsSin(t) * 2.6, jsCos(t) * 2.6, g, g + 0.9, 0.04, 4, dark);
  }
  const double zs = -hz - 9;
  block(out, -4.5, 4.5, zs, zs + 1.2, 0, 9, stone);
  for (double y = g + 0.6; y < 6; y += 0.7) block(out, -4.6, 4.6, zs - 0.05, zs + 0.1, y, y + 0.08, shade(stone, 0.86));
  archedPane(out, zs - 0.06, 0, g, 3.4, 5.4, dark);
  pane(out, Face::mz, zs - 0.1, 0, 6.3, 3.2, 1.5, hex("#f4eee0"), 0.03);
  pane(out, Face::mz, zs - 0.12, 0, 6.5, 1.2, 1.0, hex("#cfc4b1"), 0.03);
  pediment(out, -4.8, 4.8, zs - 0.3, 9, 1.8, 1.5, trim);
  for (int s : {-1, 1}) {
    const double x = s * 3.2;
    block(out, x - 0.7, x + 0.7, zs - 1.6, zs - 0.1, 0, 1.4, trim);
    block(out, x - 0.55, x + 0.55, zs - 1.5, zs - 0.3, 1.4, 1.95, hex("#d9cdb4"));
    block(out, x - 0.3, x + 0.3, zs - 1.75, zs - 1.2, 1.7, 2.35, hex("#d9cdb4"));
  }
}

namespace carrousel_montmartre_ts {
constexpr double R_MAX = 5.3, R_MARGIN = 0.3, BASE_H = 0.22, TOP = 3.6, BOARD_H = 0.7, PEAK_RISE = 2.4, OVERHANG = 0.5;
constexpr int POSTS = 12, STRIPES = 24, PANELS = 36;
inline const Rgb RED{0.74, 0.14, 0.16}, CREAM{0.95, 0.9, 0.78}, GOLD{0.88, 0.72, 0.3}, BLUE{0.2, 0.36, 0.62};
}  // namespace carrousel_montmartre_ts

inline void carrouselMontmartre(MeshBuilder& out, const Fit& fit) {  // carrousel-montmartre.ts:46
  using namespace carrousel_montmartre_ts;
  using sf_wharf_kit::tube;
  const double y0 = fit.grade.value_or(0);
  const double R = jsMax(3, jsMin(R_MAX, jsMin(fit.hx, fit.hz) - R_MARGIN));
  const double MT = surfaceTag("metal"), WT = surfaceTag("clapboard");
  const double TWO = M_PI * 2;
  auto at = [&](double a, double r, double y) -> V3 { return {jsSin(a) * r, y0 + y, jsCos(a) * r}; };
  prism(out, 0, 0, y0, y0 + BASE_H, R + 0.35, 32, {0.58, 0.56, 0.52}, surfaceTag("concrete"));
  for (int k = 0; k < POSTS; k++) {
    const double a = ((k + 0.5) / POSTS) * TWO;
    tube(out, at(a, R + 0.1, BASE_H), at(a, R + 0.1, TOP - BOARD_H), 0.07, 6, (k % 2) ? GOLD : CREAM, MT);
  }
  for (int k = 0; k < PANELS; k++) {
    const double a0 = (double(k) / PANELS) * TWO, a1 = (double(k + 1) / PANELS) * TWO, am = (a0 + a1) / 2;
    const V3 n{jsSin(am), 0, jsCos(am)};
    const double rb = R + OVERHANG * 0.5;
    out.quad({{at(a0, rb, TOP - BOARD_H), at(a1, rb, TOP - BOARD_H), at(a1, rb, TOP), at(a0, rb, TOP)}}, n, UVQ, (k % 2) ? BLUE : RED, WT);
    out.quad({{at(a0, rb + 0.01, TOP - 0.08), at(a1, rb + 0.01, TOP - 0.08), at(a1, rb + 0.01, TOP + 0.05), at(a0, rb + 0.01, TOP + 0.05)}}, n, UVQ, GOLD, MT);
    out.quad({{at(a0, rb + 0.01, TOP - BOARD_H), at(a1, rb + 0.01, TOP - BOARD_H), at(a1, rb + 0.01, TOP - BOARD_H + 0.08), at(a0, rb + 0.01, TOP - BOARD_H + 0.08)}}, n, UVQ, GOLD, MT);
    const V3 b = at(am, rb + 0.04, TOP - BOARD_H - 0.08);
    box(out, b[0], b[1], b[2], 0.05, 0.05, 0.05, {1, 0.92, 0.6}, EMIT);
  }
  const double PEAK = TOP + PEAK_RISE;
  for (int k = 0; k < STRIPES; k++) {
    const double a0 = (double(k) / STRIPES) * TWO, a1 = (double(k + 1) / STRIPES) * TWO, am = (a0 + a1) / 2;
    const Rgb col = (k % 2) ? CREAM : RED;
    auto rim = [&](double a) { return at(a, R + OVERHANG + 0.15, TOP); };
    auto mid = [&](double a) { return at(a, R * 0.45, TOP + PEAK_RISE * 0.7); };
    const V3 apex{0, y0 + PEAK, 0};
    out.quad({{rim(a0), rim(a1), mid(a1), mid(a0)}}, V3{jsSin(am) * 0.5, 1, jsCos(am) * 0.5}, UVQ, col, WT);
    out.quad({{mid(a0), mid(a1), apex, apex}}, V3{jsSin(am) * 0.9, 1, jsCos(am) * 0.9}, UVQ, col, WT);
  }
  tube(out, {0, y0 + PEAK - 0.1, 0}, {0, y0 + PEAK + 1.0, 0}, 0.04, 6, GOLD, MT);
  prism(out, 0, 0, y0 + PEAK + 0.05, y0 + PEAK + 0.3, 0.16, 8, RED, MT, 0.02);
  out.quad({{V3{0, y0 + PEAK + 0.95, 0}, V3{0.7, y0 + PEAK + 0.8, 0.05}, V3{0.7, y0 + PEAK + 0.8, 0.05}, V3{0, y0 + PEAK + 0.6, 0}}}, V3{0, 0, 1}, UVQ, RED, WT);
  out.quad({{V3{0, y0 + PEAK + 0.95, 0}, V3{0, y0 + PEAK + 0.6, 0}, V3{0.7, y0 + PEAK + 0.8, 0.05}, V3{0.7, y0 + PEAK + 0.8, 0.05}}}, V3{0, 0, -1}, UVQ, CREAM, WT);
  // carrousel-montmartre.ts:94 the turning part: deck, centre drum with mirrors, brass poles with painted horses
  const Rgb DECK{0.45, 0.3, 0.2}, BRASS{0.86, 0.72, 0.36};
  const Rgb COATS[6] = {{0.95, 0.94, 0.9}, {0.55, 0.36, 0.22}, {0.25, 0.2, 0.18}, {0.92, 0.82, 0.62}, {0.7, 0.7, 0.72}, {0.8, 0.5, 0.25}};
  const Rgb TRIMS[4] = {RED, BLUE, {0.95, 0.75, 0.2}, {0.3, 0.6, 0.35}};
  constexpr double DECK_H = 0.45, DRUM_R = 0.8, HORSE_LIFT = 0.28, BOB = 0.22, RPM = 4.5;
  const double RINGS[3][2] = {{-0.55, 16}, {-1.7, 12}, {-2.8, 8}};
  Rotor rot; MeshBuilder& turn = *rot.mb;
  prism(turn, 0, 0, y0 + BASE_H, y0 + DECK_H, R, 32, DECK, WT);
  prism(turn, 0, 0, y0 + DECK_H, y0 + TOP - BOARD_H, DRUM_R, 12, RED, WT);
  prism(turn, 0, 0, y0 + 1.0, y0 + 2.4, DRUM_R + 0.03, 12, Rgb{0.75, 0.82, 0.88}, surfaceTag("glass"));
  int n = 0;
  for (const auto& rg : RINGS) {
    const double off = rg[0], cnt = rg[1];
    const double rr = R + off;
    if (rr < DRUM_R + 0.7) continue;
    for (int k = 0; k < cnt; k++) {
      const double a = ((k + ((n % 2) ? 0.5 : 0)) / cnt) * TWO;
      const double x = jsSin(a) * rr, z = jsCos(a) * rr;
      const double heading = jsAtan2(-jsSin(a), jsCos(a));
      const double bob = BOB * jsSin(k * 1.9 + rr);
      tube(turn, {x, y0 + DECK_H, z}, {x, y0 + TOP - BOARD_H - 0.1, z}, 0.03, 6, BRASS, MT);
      sf_wharf_kit::horse(turn, x, y0 + DECK_H + HORSE_LIFT + bob, z, heading, COATS[(k + n) % 6], TRIMS[(k * 3 + n) % 4], WT);
    }
    n++;
  }
  rot.x = 0; rot.y = 0; rot.z = 0; rot.nx = 0; rot.ny = 1; rot.nz = 0; rot.rpm = RPM;
  out.rotors.push_back(rot);
}
}  // namespace geo
