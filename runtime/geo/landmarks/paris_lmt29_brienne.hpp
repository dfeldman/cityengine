// lmT29: paris/hotel-brienne.ts (hotelBrienne). `// hotel-brienne.ts:N` tags. Names in geo::lmt29::brienne_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "paris_lmt29_hk.hpp"

namespace geo {
namespace lmt29 {
namespace brienne_ts {
using hk::Face; using hk::P; using hk::V3; using hk::UV; using hk::FIXED;
using hk::sheet; using hk::at; using hk::rect; using hk::tri; using hk::arch; using hk::ledge;
using geo::block; using geo::hex; using geo::shade;
inline const double TURN = (-28.2 * M_PI) / 180;  // hotel-brienne.ts:13
inline const P ORIGIN = {-0.7, -26.3};
constexpr double FLOOR = 0.5;
constexpr double DURET_X0 = -58, DURET_X1 = -36, DURET_D = 20;  // :17
constexpr double DURET_EAVE = 10.3, DURET_TOP = 13.8, DURET_IN = 3.0;
constexpr double GATE_X = -47;
constexpr double GATE_W = 3.5, GATE_SPRING = 4.4, GATE_TOP = 5.7;
constexpr double GATE_RING = 1.6;
constexpr double STREET_X0 = -36, STREET_X1 = 34, STREET_D = 8;
constexpr double STREET_EAVE = 6.9, STREET_TOP = 9.6, STREET_IN = 2.2;
constexpr double COURT_GATE_X = 1.5, COURT_GATE_W = 3.6, COURT_GATE_TOP = 4.6;
constexpr double WWING_X0 = -28, WWING_X1 = -19, WWING_Z1 = 29, WWING_EAVE = 7.4, WWING_TOP = 10.4;
constexpr double EWING_X0 = 22, EWING_X1 = 37, EWING_Z1 = 48, EWING_EAVE = 11.0, EWING_TOP = 14.6;
constexpr double MAIN_X0 = -13, MAIN_X1 = 22, MAIN_Z0 = 29, MAIN_Z1 = 50;
constexpr double MAIN_EAVE = 12.2, MAIN_TOP = 16.6, MAIN_IN = 4.2;
constexpr double LINK_X0 = -28, LINK_X1 = -13, LINK_EAVE = 10.0, LINK_TOP = 12.8;
constexpr double BAYS = 9, AVANT = 3, AVANT_OUT = 1.1, PED_H = 3.0, ARCH_TOP = 5.3, FIRST_SILL = 6.3, FIRST_HEAD = 11.0, STRING = 5.9;
inline const Rgb STONE = hex("#d9cba0");  // :39
inline const Rgb STONE_D = hex("#c4b588");
inline const Rgb STONE_L = hex("#e6dbb8");
inline const Rgb SLATE = hex("#454c59");
inline const Rgb SLATE_HI = hex("#535b69");
inline const Rgb GLASS = {0.3, 0.34, 0.4};
inline const Rgb DOOR = hex("#1f5a56");
inline const Rgb DOOR_D = hex("#174642");
inline const Rgb IRON = {0.07, 0.07, 0.08};
inline const Rgb GRAVEL = hex("#b8ab8f");
inline const Rgb CHIMNEY = hex("#cbbd98");

// hotel-brienne.ts:91
inline void strip(MeshBuilder& q, const Face& f, double s0, double s1, double y0, double y1, double d, double step = 0.6) {
  rect(q, f, s0, s1, y0, y1, d, STONE_D);
  for (double y = y0 + step; y < y1 - 0.1; y += step) rect(q, f, s0, s1, y, y + 0.07, d + 0.02, shade(STONE_D, 0.72));
}
// hotel-brienne.ts:95
inline void tallWin(MeshBuilder& q, const Face& f, double s, double y0, double y1, double w, double d, bool rail, bool round = false) {
  rect(q, f, s - w / 2 - 0.2, s + w / 2 + 0.2, y0 - 0.12, y1 + 0.25, d + 0.03, STONE_L);
  if (round) {
    arch(q, f, s, w + 0.5, y0 - 0.1, y1 - w / 2 - 0.1, y1 + 0.3, d + 0.03, STONE_L);
    arch(q, f, s, w, y0, y1 - w / 2, y1, d + 0.08, GLASS);
  } else rect(q, f, s - w / 2, s + w / 2, y0, y1, d + 0.08, GLASS);
  rect(q, f, s - 0.03, s + 0.03, y0, y1 - (round ? w / 2 : 0), d + 0.1, STONE_L);
  rect(q, f, s - w / 2, s + w / 2, y0 + (y1 - y0) * 0.55, y0 + (y1 - y0) * 0.55 + 0.06, d + 0.1, STONE_L);
  if (rail) {
    rect(q, f, s - w / 2 - 0.15, s + w / 2 + 0.15, y0 + 0.9, y0 + 0.97, d + 0.32, IRON);
    rect(q, f, s - w / 2 - 0.15, s + w / 2 + 0.15, y0, y0 + 0.07, d + 0.32, IRON);
    for (int k = -2; k <= 2; k++) rect(q, f, s + k * w / 5 - 0.02, s + k * w / 5 + 0.02, y0, y0 + 0.95, d + 0.31, IRON);
  }
  ledge(q, f, s - w / 2 - 0.3, s + w / 2 + 0.3, y0 - 0.22, y0 - 0.1, d + 0.18, STONE_L);
}
// hotel-brienne.ts:114
inline void mansard(MeshBuilder& q, double u0, double u1, double v0, double v1, double eave, double top, double inset) {
  const double inn = std::min(inset, std::min(u1 - u0, v1 - v0) / 2 - 0.2);
  auto ring = [&](double i, double y) -> std::array<V3, 4> { return {{V3{u0 + i, y, v0 + i}, V3{u1 - i, y, v0 + i}, V3{u1 - i, y, v1 - i}, V3{u0 + i, y, v1 - i}}}; };
  const auto rE = ring(0.1, eave), rT = ring(inn, top);
  for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; sheet(q, {{rE[i], rE[j], rT[j], rT[i]}}, SLATE); }
  sheet(q, {{rT[0], rT[1], rT[2], rT[3]}}, SLATE_HI);
}
inline void chimney(MeshBuilder& q, double x, double z, double y) {  // :122
  block(q, x - 0.6, x + 0.6, z - 0.4, z + 0.4, y - 0.2, y + 1.8, CHIMNEY);
  block(q, x - 0.7, x + 0.7, z - 0.5, z + 0.5, y + 1.8, y + 2.0, STONE_D);
}
// hotel-brienne.ts:126
inline void dormer(MeshBuilder& q, double x, double eave, double top, double inn, double frac) {
  const double y = eave + (top - eave) * frac, z = 0.1 + (inn - 0.1) * frac;
  block(q, x - 0.6, x + 0.6, z - 0.2, z + 1.0, y - 0.1, y + 1.2, STONE_L);
  const Face f{{0, z - 0.2}, {1, 0}, {0, -1}};
  rect(q, f, x - 0.4, x + 0.4, y + 0.1, y + 1.0, 0.03, GLASS);
  rect(q, f, x - 0.03, x + 0.03, y + 0.1, y + 1.0, 0.05, STONE_L);
  sheet(q, {{V3{x - 0.7, y + 1.2, z - 0.3}, V3{x + 0.7, y + 1.2, z - 0.3}, V3{x + 0.7, y + 1.5, z + 0.6}, V3{x - 0.7, y + 1.5, z + 0.6}}}, SLATE);
}
inline Face SOUTH(double x0, double z0) { return Face{{x0, z0}, {1, 0}, {0, -1}}; }  // :134
inline Face NORTH(double x1, double z1) { return Face{{x1, z1}, {-1, 0}, {0, 1}}; }
inline Face EAST(double x1, double z0) { return Face{{x1, z0}, {0, 1}, {1, 0}}; }
inline Face WEST(double x0, double z1) { return Face{{x0, z1}, {0, -1}, {-1, 0}}; }
// hotel-brienne.ts:139
inline void greatGate(MeshBuilder& q, const Face& f, double gc) {
  const double w = GATE_W, ring = GATE_RING, out = w + 2 * ring;
  strip(q, f, gc - out / 2 - 0.2, gc - w / 2, 0.5, GATE_SPRING + 0.4, 0.22, 0.5);
  strip(q, f, gc + w / 2, gc + out / 2 + 0.2, 0.5, GATE_SPRING + 0.4, 0.22, 0.5);
  rect(q, f, gc - out / 2 - 0.3, gc + out / 2 + 0.3, 0, 0.5, 0.26, STONE_D);
  arch(q, f, gc, out + 0.4, GATE_SPRING + 0.35, GATE_SPRING + 0.4, GATE_TOP + ring + 0.6, 0.12, shade(STONE_D, 0.86));
  arch(q, f, gc, out - 0.4, GATE_SPRING, GATE_SPRING + 0.4, GATE_TOP + ring + 0.2, 0.16, shade(STONE, 0.94));
  arch(q, f, gc, w + 0.6, 0.5, GATE_SPRING, GATE_TOP + 0.3, 0.3, STONE_L);
  arch(q, f, gc, w, 0.5, GATE_SPRING, GATE_TOP, 0.34, DOOR);
  rect(q, f, gc - w / 2, gc + w / 2, 3.15, 3.28, 0.38, DOOR_D);
  rect(q, f, gc - 0.03, gc + 0.03, 0.5, 3.15, 0.38, DOOR_D);
  for (double sg : {-1.0, 1.0}) {
    const double yy[2][2] = {{0.9, 2.9}, {0.7, 0.85}};
    for (const auto& y01 : yy) {
      const double y0 = y01[0], y1 = y01[1];
      const double a = gc + sg * 0.18, b = gc + sg * (w / 2 - 0.2);
      rect(q, f, std::min(a, b), std::max(a, b), y0, y1, 0.37, DOOR_D);
    }
  }
  rect(q, f, gc - w / 2 + 0.2, gc + w / 2 - 0.2, GATE_SPRING, GATE_SPRING + 0.7, 0.37, GLASS);
  rect(q, f, gc - 0.55, gc + 0.55, GATE_TOP + 0.5, GATE_TOP + 1.4, 0.4, shade(STONE, 0.8));
  rect(q, f, gc - 0.8, gc + 0.8, GATE_TOP + 1.3, GATE_TOP + 1.5, 0.38, STONE_L);
  for (double sg : {-1.0, 1.0}) {
    const double c = gc + sg * (out / 2 - 0.35);
    rect(q, f, c - 0.4, c + 0.4, GATE_SPRING - 1.6, GATE_SPRING + 0.2, 0.34, shade(STONE, 0.82));
    ledge(q, f, c - 0.7, c + 0.7, GATE_SPRING + 0.2, GATE_SPRING + 0.5, 0.45, STONE_L);
  }
}
// hotel-brienne.ts:166
inline void streetBays(MeshBuilder& q, const Face& f, double s0, double s1, double pitch, int storeys, double eave, const std::function<bool(double)>& skip) {
  const double n = std::max(1.0, jsRound((s1 - s0) / pitch)), bay = (s1 - s0) / n;
  rect(q, f, s0, s1, 0, 0.8, 0.06, shade(STONE_D, 0.85));
  ledge(q, f, s0, s1, STRING - 0.2, STRING + 0.12, 0.2, STONE_L);
  ledge(q, f, s0, s1, eave - 0.5, eave + 0.05, 0.42, STONE_L);
  if (storeys == 3) ledge(q, f, s0, s1, 8.4, 8.55, 0.16, STONE_L);
  for (int i = 0; i < n; i++) {
    const double s = s0 + (i + 0.5) * bay;
    if (skip(s)) continue;
    const double w = std::min(1.25, bay - 1.5);
    tallWin(q, f, s, 1.0, 3.7, w, 0.04, false);
    tallWin(q, f, s, STRING + 0.55, STRING + 3.0, w, 0.04, true, false);
    if (storeys == 3) tallWin(q, f, s, 8.9, eave - 0.9, w, 0.04, false);
  }
  strip(q, f, s0, s0 + 0.55, 0.8, eave - 0.5, 0.08);
  strip(q, f, s1 - 0.55, s1, 0.8, eave - 0.5, 0.08);
}
// hotel-brienne.ts:186
inline void mainFront(MeshBuilder& q, const Face& f, double len, bool door) {
  const double bay = len / BAYS, a0 = (BAYS - AVANT) / 2 * bay, a1 = a0 + AVANT * bay;
  rect(q, f, 0, len, 0, 0.6, 0.05, STONE_D);
  rect(q, f, a0 - 0.3, a1 + 0.3, 0.3, STRING + 0.1, AVANT_OUT, STONE);
  ledge(q, f, 0, len, STRING - 0.2, STRING + 0.12, 0.2, STONE_L);
  ledge(q, f, a0 - 0.3, a1 + 0.3, STRING - 0.25, STRING + 0.14, AVANT_OUT + 0.2, STONE_L);
  const double c2[2][2] = {{0, 0.8}, {len - 0.8, len}};
  for (const auto& r : c2) strip(q, f, r[0], r[1], 0.6, MAIN_EAVE - 0.7, 0.1, 0.65);
  const double c3[2][3] = {{a0 - 0.3, a0 + 0.3, AVANT_OUT + 0.08}, {a1 - 0.3, a1 + 0.3, AVANT_OUT + 0.08}};
  for (const auto& r : c3) strip(q, f, r[0], r[1], 0.6, MAIN_EAVE - 0.7, r[2], 0.65);
  for (int i = 0; i < BAYS; i++) {  // :196
    const double s = (i + 0.5) * bay;
    const bool c = i >= (BAYS - AVANT) / 2 && i < (BAYS + AVANT) / 2;
    const double d = c ? AVANT_OUT + 0.02 : 0.04;
    const double w = bay - 1.55;
    const bool mid = i == std::floor(BAYS / 2);
    const double g0 = mid && door ? 0.55 : 0.9;
    arch(q, f, s, w + 0.5, g0 - 0.1, ARCH_TOP - 1.2, ARCH_TOP + 0.15, d + 0.03, STONE_L);
    arch(q, f, s, w, g0, ARCH_TOP - 1.2, ARCH_TOP, d + 0.07, mid && door ? DOOR_D : GLASS);
    rect(q, f, s - 0.03, s + 0.03, g0, ARCH_TOP - 1.2, d + 0.09, STONE_L);
    rect(q, f, s - w / 2, s + w / 2, ARCH_TOP - 1.25, ARCH_TOP - 1.17, d + 0.09, STONE_L);
    rect(q, f, s - 0.3, s + 0.3, ARCH_TOP + 0.15, ARCH_TOP + 0.55, d + 0.1, shade(STONE, 0.85));
    tallWin(q, f, s, FIRST_SILL, FIRST_HEAD, w - 0.05, d, true);
  }
  if (door) {  // :213
    const double s = (std::floor(BAYS / 2) + 0.5) * bay;
    for (int k = 0; k < 4; k++) {
      const double e = AVANT_OUT + 0.6 + k * 0.28;
      sheet(q, {{at(f, s - 2.2, 0.15 * (3 - k) + 0.05, e), at(f, s + 2.2, 0.15 * (3 - k) + 0.05, e), at(f, s + 2.2, 0.15 * (3 - k) + 0.05, e + 0.28), at(f, s - 2.2, 0.15 * (3 - k) + 0.05, e + 0.28)}}, GRAVEL);
    }
  }
  ledge(q, f, 0, len, MAIN_EAVE - 0.9, MAIN_EAVE, 0.55, STONE_L);  // :220
  rect(q, f, 0, len, MAIN_EAVE - 1.5, MAIN_EAVE - 0.9, 0.08, shade(STONE, 0.95));
  ledge(q, f, a0 - 0.5, a1 + 0.5, MAIN_EAVE - 0.95, MAIN_EAVE + 0.05, AVANT_OUT + 0.7, STONE_L);
  const double pm = len / 2, ph = (a1 - a0) / 2 + 0.6;
  tri(q, f, {pm - ph, MAIN_EAVE + 0.05}, {pm + ph, MAIN_EAVE + 0.05}, {pm, MAIN_EAVE + 0.05 + PED_H}, AVANT_OUT + 0.65, STONE_L);
  tri(q, f, {pm - ph + 0.5, MAIN_EAVE + 0.2}, {pm + ph - 0.5, MAIN_EAVE + 0.2}, {pm, MAIN_EAVE + PED_H - 0.4}, AVANT_OUT + 0.7, shade(STONE, 0.9));
  rect(q, f, pm - 0.5, pm + 0.5, MAIN_EAVE + 0.5, MAIN_EAVE + 1.3, AVANT_OUT + 0.75, shade(STONE, 0.75));
  for (int i = 0; i <= BAYS; i += 1) {  // :228
    const double s = i * bay;
    if (i > 0 && i < BAYS && !(i == (BAYS - AVANT) / 2 || i == (BAYS + AVANT) / 2)) continue;
    rect(q, f, std::max(0.0, s - 0.3), std::min(len, s + 0.3), MAIN_EAVE - 1.5, MAIN_EAVE - 0.9, 0.12 + (i == 0 || i == BAYS ? 0 : AVANT_OUT), shade(STONE_D, 0.9));
  }
}
// hotel-brienne.ts:233
inline void pedimentRoof(MeshBuilder& q, double x0, double x1, double z0, double d) {
  const double y0 = MAIN_EAVE + 0.05;
  sheet(q, {{V3{x0, y0, z0 - d}, V3{x0, y0, z0 + 3}, V3{(x0 + x1) / 2, y0 + PED_H, z0 + 3}, V3{(x0 + x1) / 2, y0 + PED_H, z0 - d}}}, SLATE_HI);
  sheet(q, {{V3{x1, y0, z0 - d}, V3{x1, y0, z0 + 3}, V3{(x0 + x1) / 2, y0 + PED_H, z0 + 3}, V3{(x0 + x1) / 2, y0 + PED_H, z0 - d}}}, SLATE_HI);
}
// hotel-brienne.ts:238
inline void plainFace(MeshBuilder& q, const Face& f, double len, double pitch, double eave) {
  const double n = std::max(1.0, jsRound(len / pitch)), bay = len / n;
  rect(q, f, 0, len, 0, 0.6, 0.05, STONE_D);
  ledge(q, f, 0, len, eave - 0.5, eave, 0.4, STONE_L);
  const bool upper = eave > 9;
  ledge(q, f, 0, len, upper ? STRING - 0.2 : 3.9, upper ? STRING + 0.1 : 4.1, 0.15, STONE_L);
  for (int i = 0; i < n; i++) {
    const double s = (i + 0.5) * bay, w = std::min(1.25, bay - 1.5);
    if (upper) {
      tallWin(q, f, s, 0.9, ARCH_TOP - 0.7, w, 0.04, false, true);
      tallWin(q, f, s, FIRST_SILL, eave - 1.7, w, 0.04, true);
    } else { tallWin(q, f, s, 0.9, 3.5, w, 0.04, false, true); tallWin(q, f, s, 4.5, eave - 1.0, w, 0.04, true); }
  }
}
// hotel-brienne.ts:260 the Ministry's plain massing in the rest of the OSM outline [x0, x1, z0, z1, height]
inline const std::vector<std::array<double, 5>> FILL = {{-65,-62,-4,-1,20},{-62,-56,-4,-1,18},{-56,-47,-4,-1,14},{-47,-38,-4,-1,12},{-35,-32,-4,-1,10},{-65,-59,-1,2,20},{34,37,-1,2,8},{34,37,2,5,10},{34,37,5,8,20},{-17,-2,8,11,8},{10,19,8,11,8},{-68,-65,17,20,12},{-65,-62,17,20,14},{-62,-59,17,20,12},{-32,-29,20,23,8},{-59,-47,20,23,12},{-47,-44,20,23,14},{-11,-8,26,29,12},{16,22,26,29,12},{-71,-65,35,38,16},{-71,-68,38,41,14},{-68,-56,38,41,16},{-56,-53,38,41,14},{-53,-50,38,41,10},{-50,-47,38,41,16},{-47,-35,38,41,10},{-65,-47,41,44,16},{-47,-29,41,44,10},{-44,-38,44,47,10},{-38,-32,44,47,12},{-32,-29,44,47,10},{-29,-26,47,50,14},{-26,-20,47,50,16},{-20,-17,47,50,14},{-17,-14,47,50,16},{-26,-23,50,53,14},{-2,1,50,53,10},{1,7,50,53,16},{7,10,50,53,6},{10,19,50,53,14},{22,28,50,53,14},{28,31,50,53,8},{31,37,50,53,14}};
constexpr double FILL_STOREY = 3.3, FILL_PITCH = 3.2, FILL_WIN_W = 1.1;
inline const Rgb WALL_MIN = hex("#cfc3a6");
inline const Rgb ZINC = hex("#7f8791");
// hotel-brienne.ts:263
inline void ministry(MeshBuilder& q) {
  auto taken = [](double x, double z) -> bool {
    for (const auto& r : FILL) if (x > r[0] + 0.2 && x < r[1] - 0.2 && z > r[2] + 0.2 && z < r[3] - 0.2) return true;
    const double B[6][4] = {{DURET_X0, DURET_X1, 0, DURET_D}, {STREET_X0, STREET_X1, 0, STREET_D}, {WWING_X0, WWING_X1, STREET_D, WWING_Z1}, {EWING_X0, EWING_X1, STREET_D, EWING_Z1}, {MAIN_X0, MAIN_X1, MAIN_Z0, MAIN_Z1}, {LINK_X0, LINK_X1, MAIN_Z0 - 8, MAIN_Z1 - 4}};
    for (const auto& b : B) if (x > b[0] && x < b[1] && z > b[2] && z < b[3]) return true;
    return false;
  };
  for (const auto& r : FILL) {
    const double x0 = r[0], x1 = r[1], z0 = r[2], z1 = r[3], h = r[4];
    block(q, x0, x1, z0, z1, 0, h, WALL_MIN);
    block(q, x0, x1, z0, z1, h, h + 0.35, ZINC);
    struct FL { Face f; double len; P probe; };
    const FL faces[4] = {{SOUTH(x0, z0), x1 - x0, {(x0 + x1) / 2, z0 - 1.5}}, {NORTH(x1, z1), x1 - x0, {(x0 + x1) / 2, z1 + 1.5}}, {EAST(x1, z0), z1 - z0, {x1 + 1.5, (z0 + z1) / 2}}, {WEST(x0, z1), z1 - z0, {x0 - 1.5, (z0 + z1) / 2}}};
    for (const FL& fl : faces) {
      if (fl.len < 3 || taken(fl.probe[0], fl.probe[1])) continue;
      const double n = std::max(1.0, std::floor(fl.len / FILL_PITCH)), bay = fl.len / n;
      for (int i = 0; i < n; i++) for (double y = 1.0; y + 1.8 < h; y += FILL_STOREY) rect(q, fl.f, (i + 0.5) * bay - FILL_WIN_W / 2, (i + 0.5) * bay + FILL_WIN_W / 2, y, y + 1.8, 0.03, GLASS);
    }
  }
}
// hotel-brienne.ts:277
inline void buildings(MeshBuilder& q) {
  const Rgb E = STONE;
  ministry(q);
  block(q, DURET_X0, DURET_X1, 0, DURET_D, 0, DURET_EAVE, E);
  block(q, STREET_X0, STREET_X1, 0, STREET_D, 0, STREET_EAVE, E);
  block(q, WWING_X0, WWING_X1, STREET_D, WWING_Z1, 0, WWING_EAVE, E);
  block(q, LINK_X0, LINK_X1, MAIN_Z0 - 8, MAIN_Z1 - 4, 0, LINK_EAVE, E);
  block(q, EWING_X0, EWING_X1, STREET_D, EWING_Z1, 0, EWING_EAVE, E);
  block(q, MAIN_X0, MAIN_X1, MAIN_Z0, MAIN_Z1, 0, MAIN_EAVE, E);
  mansard(q, DURET_X0, DURET_X1, 0, DURET_D, DURET_EAVE, DURET_TOP, DURET_IN);
  mansard(q, STREET_X0, STREET_X1, 0, STREET_D, STREET_EAVE, STREET_TOP, STREET_IN);
  mansard(q, WWING_X0, WWING_X1, STREET_D, WWING_Z1, WWING_EAVE, WWING_TOP, 2.2);
  mansard(q, LINK_X0, LINK_X1, MAIN_Z0 - 8, MAIN_Z1 - 4, LINK_EAVE, LINK_TOP, 3.0);
  mansard(q, EWING_X0, EWING_X1, STREET_D, EWING_Z1, EWING_EAVE, EWING_TOP, 3.2);
  mansard(q, MAIN_X0, MAIN_X1, MAIN_Z0, MAIN_Z1, MAIN_EAVE, MAIN_TOP, MAIN_IN);
  const double pm = (MAIN_X0 + MAIN_X1) / 2, ph = (MAIN_X1 - MAIN_X0) / BAYS * AVANT / 2 + 0.6;
  pedimentRoof(q, pm - ph, pm + ph, MAIN_Z0, AVANT_OUT + 0.65);
  pedimentRoof(q, pm - ph, pm + ph, MAIN_Z1 + 0, -3.2);
  sheet(q, {{V3{WWING_X1, 0.12, STREET_D}, V3{EWING_X0, 0.12, STREET_D}, V3{EWING_X0, 0.12, MAIN_Z0 - 0.1}, V3{WWING_X1, 0.12, MAIN_Z0 - 0.1}}}, GRAVEL);
  const double ch[6][3] = {{-8, 38, MAIN_TOP}, {4, 44, MAIN_TOP}, {16, 38, MAIN_TOP}, {-52, 12, DURET_TOP}, {-42, 12, DURET_TOP}, {28, 40, EWING_TOP}};
  for (const auto& c : ch) chimney(q, c[0], c[1], c[2]);
  for (double x : {-55.5, -52.0, -44.0, -41.0, -38.2}) dormer(q, x, DURET_EAVE, DURET_TOP, DURET_IN, 0.4);
  for (double x = -32; x < 33; x += 3.8) dormer(q, x, STREET_EAVE, STREET_TOP, STREET_IN, 0.4);
  const double gx = GATE_X, wGate = GATE_W + 2 * GATE_RING;
  streetBays(q, SOUTH(0, 0), DURET_X0, DURET_X1, 3.2, 3, DURET_EAVE, [&](double s) { return std::abs(s - gx) < wGate / 2 + 0.3; });
  greatGate(q, SOUTH(0, 0), gx);
  streetBays(q, SOUTH(0, 0), STREET_X0, STREET_X1, 3.4, 2, STREET_EAVE, [&](double s) { return std::abs(s - COURT_GATE_X) < 2.6; });
  const double cg = COURT_GATE_X;
  strip(q, SOUTH(0, 0), cg - COURT_GATE_W / 2 - 0.9, cg - COURT_GATE_W / 2, 0.5, 3.4, 0.16, 0.55);
  strip(q, SOUTH(0, 0), cg + COURT_GATE_W / 2, cg + COURT_GATE_W / 2 + 0.9, 0.5, 3.4, 0.16, 0.55);
  arch(q, SOUTH(0, 0), cg, COURT_GATE_W + 1.8, 3.3, 3.4, COURT_GATE_TOP + 0.9, 0.17, STONE_D);
  arch(q, SOUTH(0, 0), cg, COURT_GATE_W, 0.5, 3.4, COURT_GATE_TOP, 0.24, DOOR);
  rect(q, SOUTH(0, 0), cg - 0.03, cg + 0.03, 0.5, 3.4, 0.28, DOOR_D);
  for (double sg : {-1.0, 1.0}) rect(q, SOUTH(0, 0), std::min(cg + sg * 0.2, cg + sg * 1.6), std::max(cg + sg * 0.2, cg + sg * 1.6), 0.8, 2.8, 0.27, DOOR_D);
  ledge(q, SOUTH(0, 0), cg - 2.0, cg + 2.0, STRING - 0.3, STRING + 0.1, 0.32, STONE_L);
  plainFace(q, WEST(DURET_X0, DURET_D), DURET_D, 3.4, DURET_EAVE);
  plainFace(q, NORTH(DURET_X1, DURET_D), DURET_X1 - DURET_X0, 3.4, DURET_EAVE);
  plainFace(q, EAST(WWING_X1, STREET_D), WWING_Z1 - STREET_D, 3.6, WWING_EAVE);
  plainFace(q, WEST(EWING_X0, EWING_Z1), EWING_Z1 - STREET_D, 3.6, EWING_EAVE);
  plainFace(q, NORTH(EWING_X0, STREET_D), EWING_X0 - WWING_X1, 3.6, STREET_EAVE);
  plainFace(q, EAST(EWING_X1, STREET_D), EWING_Z1 - STREET_D, 3.8, EWING_EAVE);
  mainFront(q, SOUTH(MAIN_X0, MAIN_Z0), MAIN_X1 - MAIN_X0, true);
  mainFront(q, NORTH(MAIN_X1, MAIN_Z1), MAIN_X1 - MAIN_X0, false);
  plainFace(q, WEST(MAIN_X0, MAIN_Z1), MAIN_Z1 - MAIN_Z0, 3.8, MAIN_EAVE);
  plainFace(q, WEST(LINK_X0, MAIN_Z1 - 4), MAIN_Z1 - 4 - (MAIN_Z0 - 8), 3.6, LINK_EAVE);
  plainFace(q, SOUTH(LINK_X0, MAIN_Z0 - 8), LINK_X1 - LINK_X0, 3.6, LINK_EAVE);
}
}  // namespace brienne_ts

// hotel-brienne.ts:343
inline void hotelBrienne(MeshBuilder& out, const Fit&) {
  using namespace brienne_ts;
  const size_t first = out.positions.size() / 3;
  MeshBuilder q;
  buildings(q);
  const double c = jsCos(TURN), s = jsSin(TURN);
  louvre_palace_ts::into(out, q, ORIGIN, c, s);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmt29
}  // namespace geo
