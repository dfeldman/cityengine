// lmT33: paris/hotel-saint-florentin.ts (hotelSaintFlorentin). `// hotel-saint-florentin.ts:N` tags. Names in geo::lmt29::flor_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "paris_lmt29_hk.hpp"
#include "column.hpp"

namespace geo {
namespace lmt29 {
namespace flor_ts {
using hk::Face; using hk::P; using hk::V3; using hk::UV; using hk::FIXED;
using hk::sheet; using hk::at; using hk::rect; using hk::tri; using hk::arch;
using geo::block; using geo::beam; using geo::hex; using geo::shade;
inline const double TURN = (-26.08 * M_PI) / 180;  // hotel-saint-florentin.ts:17
constexpr double FLOOR = 0.0, EAVE = 18.0, PARAPET = 1.5, RIDGE = 21.0;
struct Mass { double x0, x1, z0, z1, eave; bool low; };
inline const Mass MASSES[6] = {
  {0, 38.8, 0, 16.6, EAVE, false}, {24, 38.7, 16.4, 37, EAVE, false}, {24, 34, 37, 56, EAVE, false},
  {-0.3, 34, 34.2, 50.9, EAVE, false}, {7.5, 34, 50.9, 56, EAVE, false}, {34, 38.6, 37, 56, 10.5, true},
};
struct HT { double basementTop, basementSill, groundSill, groundTop, railTop, consoleTop, string, balconyTop, nobileTop, hood, atticSill, atticTop, frieze; };
constexpr HT H = {1.9, 0.5, 2.7, 6.0, 3.6, 6.5, 7.0, 8.0, 12.2, 12.7, 14.5, 16.9, 17.0};
constexpr double WIN_W = 1.3, PED_RISE = 1.0, RUST = 0.78, SCREEN_H = 6.6;
constexpr double SCREEN_COLS[6] = {18.9, 21.2, 23.0, 28.0, 29.8, 32.1};
constexpr double COL_R = 0.36, GATE[2] = {23.7, 27.3}, GATE_TOP = 5.3;
inline const Rgb STONE = hex("#cbbb98");
inline const Rgb TRIM = shade(STONE, 1.13);
inline const Rgb BAND = shade(STONE, 0.8);
inline const Rgb DEEP = shade(STONE, 0.62);
inline const Rgb GLASS = {0.15, 0.17, 0.19};
inline const Rgb IRON = {0.09, 0.09, 0.1};
inline const Rgb ZINC = hex("#6f777b");
inline const Rgb BRICK = hex("#8b5a48");
inline const Rgb GATE_C = hex("#2e4a3d");
struct Style { int bays; double margin; bool pediments = false, consoles = false, balusters = false; };

// :103
inline void elevation(MeshBuilder& q, const Face& f, double L, const Style& st, double eave = EAVE) {
  const double top = std::min(eave, EAVE);
  const double pitch = (L - 2 * st.margin) / st.bays;
  const double hw = WIN_W / 2;
  for (double y = RUST; y < H.consoleTop - 0.2; y += RUST) rect(q, f, 0, L, y, y + 0.05, 0.02, BAND);
  rect(q, f, -0.05, L + 0.05, H.consoleTop, H.string, 0.14, TRIM);
  rect(q, f, -0.05, L + 0.05, H.hood + 0.55, H.hood + 0.7, 0.07, BAND);
  rect(q, f, -0.05, L + 0.05, H.frieze, top - 0.55, 0.05, BAND);
  rect(q, f, -0.1, L + 0.1, top - 0.55, top - 0.25, 0.32, TRIM);
  rect(q, f, -0.15, L + 0.15, top - 0.25, top, 0.55, TRIM);
  rect(q, f, 0, 0.9, 0, top - 0.5, 0.06, TRIM);
  rect(q, f, L - 0.9, L, 0, top - 0.5, 0.06, TRIM);
  for (int i = 0; i < st.bays; i++) {
    const double s = st.margin + (i + 0.5) * pitch;
    const bool mid = st.pediments && i >= 3 && i <= 5;
    rect(q, f, s - 0.55, s + 0.55, H.basementSill, H.basementTop, 0.05, GLASS);
    rect(q, f, s - 0.55, s + 0.55, H.basementSill, H.basementTop, 0.1, IRON);
    rect(q, f, s - 0.5, s + 0.5, H.basementSill + 0.12, H.basementTop - 0.12, 0.11, GLASS);
    rect(q, f, s - hw - 0.12, s + hw + 0.12, H.groundSill - 0.1, H.groundTop + 0.12, 0.06, BAND);
    rect(q, f, s - hw, s + hw, H.groundSill, H.groundTop, 0.1, GLASS);
    rect(q, f, s - 0.03, s + 0.03, H.groundSill, H.groundTop, 0.12, TRIM);
    rect(q, f, s - hw - 0.1, s + hw + 0.1, H.groundSill, H.railTop, 0.3, IRON);
    if (st.consoles) rect(q, f, s + pitch / 2 - 0.25, s + pitch / 2 + 0.25, H.consoleTop - 0.9, H.consoleTop, 0.12, TRIM);
    rect(q, f, s - hw - (mid ? pitch / 2 - hw : 0.18), s + hw + (mid ? pitch / 2 - hw : 0.18), H.string, H.balconyTop, 0.3, TRIM);
    rect(q, f, s - hw - 0.1, s + hw + 0.1, H.string + 0.2, H.balconyTop - 0.2, 0.31, BAND);
    rect(q, f, s - hw - 0.16, s + hw + 0.16, H.balconyTop - 0.05, H.nobileTop + 0.1, 0.06, TRIM);
    rect(q, f, s - hw, s + hw, H.balconyTop + 0.1, H.nobileTop, 0.1, GLASS);
    rect(q, f, s - 0.04, s + 0.04, H.balconyTop + 0.1, H.nobileTop, 0.12, TRIM);
    rect(q, f, s - hw, s + hw, H.nobileTop - 1.2, H.nobileTop - 1.14, 0.12, TRIM);
    if (mid) {
      if (i == 4) arch(q, f, s, 2 * hw + 0.5, H.nobileTop + 0.1, H.nobileTop + 0.1, H.nobileTop + 0.1 + PED_RISE * 0.8, 0.2, TRIM);
      else tri(q, f, {s - hw - 0.35, H.nobileTop + 0.1}, {s + hw + 0.35, H.nobileTop + 0.1}, {s, H.nobileTop + 0.1 + PED_RISE}, 0.22, TRIM);
      rect(q, f, s - hw - 0.35, s + hw + 0.35, H.nobileTop, H.nobileTop + 0.15, 0.24, TRIM);
    } else {
      rect(q, f, s - hw - 0.3, s + hw + 0.3, H.nobileTop, H.hood, 0.22, TRIM);
    }
    rect(q, f, s - 0.6 - 0.12, s + 0.6 + 0.12, H.atticSill - 0.08, H.atticTop + 0.1, 0.05, TRIM);
    rect(q, f, s - 0.6, s + 0.6, H.atticSill, H.atticTop, 0.09, GLASS);
    rect(q, f, s - 0.03, s + 0.03, H.atticSill, H.atticTop, 0.11, TRIM);
    rect(q, f, s - 0.75, s + 0.75, H.atticSill - 0.16, H.atticSill - 0.06, 0.16, TRIM);
  }
  const double y0 = top, y1 = top + PARAPET;
  rect(q, f, -0.1, L + 0.1, y0, y0 + 0.25, 0.3, TRIM);
  rect(q, f, -0.1, L + 0.1, y1 - 0.2, y1, 0.3, TRIM);
  rect(q, f, 0, L, y0 + 0.25, y1 - 0.2, 0.2, BAND);
  if (st.balusters) {
    const double n = jsRound(L / 0.55);
    for (int i = 0; i < n; i++) {
      const double s = (i + 0.5) * (L / n);
      rect(q, f, s - 0.1, s + 0.1, y0 + 0.25, y1 - 0.2, 0.22, TRIM);
    }
  }
}
// :171
inline const Style FRONT = {10, 1.2, true, true, true};
inline Style FLANK(int bays) { return Style{bays, 1.0, false, true, true}; }
inline Style COURT(int bays) { return Style{bays, 1.0}; }
inline Style PLAIN(int bays) { return Style{bays, 1.0}; }
// :176
inline void roof(MeshBuilder& q, const Mass& m) {
  if (m.low) return;
  auto ring = [&](double inset, double y) -> std::array<V3, 4> {
    return {{V3{m.x0 + inset, y, m.z0 + inset}, V3{m.x1 - inset, y, m.z0 + inset}, V3{m.x1 - inset, y, m.z1 - inset}, V3{m.x0 + inset, y, m.z1 - inset}}};
  };
  const double w = std::min(m.x1 - m.x0, m.z1 - m.z0);
  const auto rE = ring(0.35, m.eave + 0.2), rT = ring(std::min(3.2, w / 2 - 0.3), RIDGE);
  for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; sheet(q, {{rE[i], rE[j], rT[j], rT[i]}}, ZINC); }
  sheet(q, {{rT[0], rT[1], rT[2], rT[3]}}, ZINC);
}
// :186
inline void chimney(MeshBuilder& q, double x, double z) {
  block(q, x - 0.5, x + 0.5, z - 0.35, z + 0.35, RIDGE - 0.4, RIDGE + 2.2, BRICK);
  block(q, x - 0.6, x + 0.6, z - 0.45, z + 0.45, RIDGE + 2.2, RIDGE + 2.45, TRIM);
}
// :190
inline void courtEnd(MeshBuilder& q) {
  const Face f{{24, 16.4}, {0, 1}, {-1, 0}};
  elevation(q, f, 18.4, COURT(5));
  const double sc = 9.2;
  arch(q, f, sc, 2.6, 0, 3.3, 5.1, 0.14, DEEP);
  arch(q, f, sc, 2.2, 0, 3.2, 4.8, 0.17, GATE_C);
  ColumnOpts co; co.order = ColumnOrder::doric; co.tier = ColumnTier::mid;
  for (double s : {sc - 2.0, sc + 2.0}) classicalColumn(q, 24 - 0.9, 16.4 + s, 0, 5.3, 0.3, TRIM, co);
  block(q, 24 - 1.2, 24, 16.4 + sc - 2.5, 16.4 + sc + 2.5, 5.3, 5.8, TRIM);
}
// :199
inline void screen(MeshBuilder& q) {
  const double x = -0.55;
  const double z0 = 16.7, z1 = 34.2;
  const Face f{{x, 0}, {0, 1}, {-1, 0}};
  const double ends[2][2] = {{z0, z0 + 1.4}, {z1 - 1.4, z1}};
  for (const auto& ab : ends) block(q, x - 0.5, x + 0.5, ab[0], ab[1], 0, SCREEN_H, STONE);
  block(q, x - 0.3, x + 0.4, GATE[0], GATE[1], 0, SCREEN_H, STONE);
  const double gc = (GATE[0] + GATE[1]) / 2;
  arch(q, f, gc, 2.6, 0.2, 3.2, GATE_TOP + 0.4, 0.34, DEEP);
  arch(q, f, gc, 2.3, 0.2, 3.2, GATE_TOP, 0.37, GATE_C);
  rect(q, f, gc - 0.04, gc + 0.04, 0.2, 3.9, 0.39, IRON);
  rect(q, f, gc - 0.3, gc + 0.3, GATE_TOP + 0.05, GATE_TOP + 0.65, 0.4, TRIM);
  const double gr[2][2] = {{z0 + 1.4, GATE[0]}, {GATE[1], z1 - 1.4}};
  for (const auto& ab : gr) {
    rect(q, f, ab[0], ab[1], 0.3, 3.4, 0.0, IRON);
    block(q, x - 0.1, x + 0.1, ab[0], ab[1], 0, 0.3, BAND);
  }
  ColumnOpts co; co.order = ColumnOrder::doric; co.tier = ColumnTier::mid;
  for (double z : SCREEN_COLS) classicalColumn(q, x - 0.35, z, 0.2, SCREEN_H, COL_R, TRIM, co);
  block(q, x - 0.9, x + 0.5, z0 - 0.1, z1 + 0.1, SCREEN_H, SCREEN_H + 0.7, TRIM);
  block(q, x - 1.05, x + 0.5, z0 - 0.15, z1 + 0.15, SCREEN_H + 0.7, SCREEN_H + 1.0, STONE);
  block(q, x - 0.7, x + 0.3, z0, z1, SCREEN_H + 1.0, SCREEN_H + 1.5, BAND);
}
}  // namespace flor_ts

// hotel-saint-florentin.ts:228
inline void hotelSaintFlorentin(MeshBuilder& out, const Fit&) {
  using namespace flor_ts;
  const size_t first = out.positions.size() / 3;
  MeshBuilder q;
  for (const Mass& m : MASSES) {
    block(q, m.x0, m.x1, m.z0, m.z1, 0, m.eave, STONE);
    roof(q, m);
  }
  block(q, 34, 38.6, 37, 56, 10.5, 11.2, BAND);
  elevation(q, Face{{0, 0}, {1, 0}, {0, -1}}, 38.8, FRONT);
  elevation(q, Face{{38.7, 0}, {0, 1}, {1, 0}}, 37, FLANK(10));
  elevation(q, Face{{0, 0}, {0, 1}, {-1, 0}}, 16.6, FLANK(4));
  elevation(q, Face{{-0.3, 34.2}, {0, 1}, {-1, 0}}, 16.7, FLANK(4));
  elevation(q, Face{{7.5, 56}, {1, 0}, {0, 1}}, 26.5, PLAIN(7));
  elevation(q, Face{{-0.3, 50.9}, {1, 0}, {0, 1}}, 7.8, PLAIN(2));
  elevation(q, Face{{7.5, 50.9}, {0, 1}, {-1, 0}}, 5.0, PLAIN(1));
  elevation(q, Face{{0, 16.6}, {1, 0}, {0, 1}}, 24, COURT(7));
  elevation(q, Face{{0, 34.2}, {1, 0}, {0, -1}}, 24, COURT(7));
  courtEnd(q);
  screen(q);
  const double ch[10][2] = {{8, 5}, {19, 5}, {30, 5}, {8, 11}, {30, 11}, {28, 25}, {30, 44}, {16, 41}, {16, 47}, {4, 41}};
  for (const auto& xz : ch) chimney(q, xz[0], xz[1]);
  beam(q, {8, RIDGE + 0.4, 8}, {31, RIDGE + 0.4, 8}, 0.05, IRON);
  louvre_palace_ts::into(out, q, P{0, 0}, jsCos(TURN), jsSin(TURN));
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmt29
}  // namespace geo
