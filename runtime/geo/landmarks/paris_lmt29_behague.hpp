// lmT29: paris/hotel-behague.ts (hotelBehague). `// hotel-behague.ts:N` tags. Names in geo::lmt29::behague_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "paris_lmt29_hk.hpp"

namespace geo {
namespace lmt29 {
namespace behague_ts {
using namespace hk;
using geo::block; using geo::beam; using geo::hex; using geo::shade;
inline const double TURN = (25 * M_PI) / 180;  // hotel-behague.ts:21
constexpr double FLOOR = 0.5;
constexpr double SCREEN_U[2] = {-2.5, 17.5};
constexpr double SCREEN_V = 45, SCREEN_SAG = 2.0, SCREEN_H = 5.9, SCREEN_THICK = 0.7, RUST = 0.85;
constexpr double GATE_U[2] = {5.1, 9.9};
constexpr double GATE_W = 2.9, GATE_SPRING = 3.2, GATE_TOP = 4.7;
struct Mass { double u0, u1, v0, v1, eave, brk, top, inB, inT; std::string sides; std::vector<double> storeys; bool ped = false; };  // :34
inline const std::vector<Mass> MASSES = {  // :35
  {-22, 0, -10, 10, 14, 19, 23.5, 3.2, 7.5, "NSEW", {0.6, 5.2, 9.6}},
  {0.5, 14.5, 29, 40, 11.6, 15.5, 19.5, 2.4, 4.4, "NSEW", {0.6, 5.0, 8.4}, true},
  {0.5, 14.5, 10, 29, 9, 11.5, 13, 2.2, 5, "EW", {0.6, 4.6}},
  {8, 28, -8, 12, 12.5, 16.5, 19, 3, 7, "NSE", {0.6, 5, 8.8}},
  {0, 8, -8, 10, 9, 11.5, 13, 2.2, 3.5, "NS", {0.6, 4.6}},
  {-25.5, -14, 10, 26, 11.5, 14.5, 17.5, 2.5, 4.5, "NWE", {0.6, 4.8, 8.2}},
  {-25.5, -14, -22, -10, 11.5, 14.5, 17.5, 2.5, 4.5, "SWE", {0.6, 4.8, 8.2}},
};
constexpr double BAY = 3.3, WIN_W = 1.25, WIN_H = 2.7;
constexpr int DORMER_EVERY = 1;
constexpr double PED_RISE = 2.6;
constexpr double URNS[5] = {-2.5, 2.4, 7.5, 12.6, 17.5};
inline const Rgb STONE = hex("#d8c298");  // :53
inline const Rgb STONE_D = shade(STONE, 0.82);
inline const Rgb STONE_L = hex("#e6d9b8");
inline const Rgb SLATE = hex("#4a5163");
inline const Rgb SLATE_HI = hex("#5a6377");
inline const Rgb GLASS = {0.2, 0.25, 0.3};
inline const Rgb DOOR = hex("#9b6a38");
inline const Rgb DOOR_D = hex("#5d3e22");
inline const Rgb IRON = {0.1, 0.1, 0.11};
inline const Rgb BRICK = hex("#9b6a55");

// hotel-behague.ts:91 A window on a face at s: stone surround, glass, a central bar; the piano nobile carries an iron balcony.
inline void window(MeshBuilder& q, const Face& f, double s, double y, bool nobile) {
  const double hw = WIN_W / 2;
  const double h = nobile ? WIN_H + 0.6 : WIN_H;
  rect(q, f, s - hw - 0.22, s + hw + 0.22, y - 0.1, y + h + 0.25, 0.04, STONE_L);
  rect(q, f, s - hw, s + hw, y, y + h, 0.08, GLASS);
  rect(q, f, s - 0.04, s + 0.04, y, y + h, 0.1, STONE_L);
  rect(q, f, s - hw, s + hw, y + h * 0.65, y + h * 0.65 + 0.07, 0.1, STONE_L);
  if (nobile) {
    rect(q, f, s - hw - 0.3, s + hw + 0.3, y, y + 0.9, 0.34, IRON);
    rect(q, f, s - hw - 0.35, s + hw + 0.35, y - 0.12, y + 0.02, 0.36, STONE_L);
  }
}
struct Out { P o; P t; P n; double len; };
// hotel-behague.ts:105
inline Out OUT(char k, const Mass& m) {
  switch (k) {
    case 'N': return {{m.u0, m.v1}, {1, 0}, {0, 1}, m.u1 - m.u0};
    case 'S': return {{m.u0, m.v0}, {1, 0}, {0, -1}, m.u1 - m.u0};
    case 'E': return {{m.u1, m.v0}, {0, 1}, {1, 0}, m.v1 - m.v0};
    default: return {{m.u0, m.v0}, {0, 1}, {-1, 0}, m.v1 - m.v0};
  }
}
// hotel-behague.ts:145 The mansard
inline void roof(MeshBuilder& q, const Mass& m) {
  const double ov = 0.35;
  auto ring = [&](double inset, double y) -> std::array<V3, 4> {
    const double u0 = m.u0 + inset - (inset == 0 ? ov : 0), u1 = m.u1 - inset + (inset == 0 ? ov : 0);
    const double v0 = m.v0 + inset - (inset == 0 ? ov : 0), v1 = m.v1 - inset + (inset == 0 ? ov : 0);
    return {{V3{u0, y, v0}, V3{u1, y, v0}, V3{u1, y, v1}, V3{u0, y, v1}}};
  };
  const auto rE = ring(0, m.eave), rB = ring(m.inB, m.brk);
  const double inT = std::min(m.inT, std::min(m.u1 - m.u0, m.v1 - m.v0) / 2 - 0.2);
  const auto rT = ring(inT, m.top);
  for (int i = 0; i < 4; i++) {
    const int j = (i + 1) % 4;
    sheet(q, {{rE[i], rE[j], rB[j], rB[i]}}, SLATE);
    sheet(q, {{rB[i], rB[j], rT[j], rT[i]}}, SLATE_HI);
  }
  sheet(q, {{rT[0], rT[1], rT[2], rT[3]}}, SLATE_HI);
  for (char k : std::string("NSEW")) {  // hotel-behague.ts:164
    const Out g = OUT(k, m);
    const double L = g.len;
    const double nb = std::max(1.0, jsRound(L / BAY));
    const double bw = L / nb;
    const Face f{g.o, g.t, g.n};
    for (int i = 0; i < nb; i += DORMER_EVERY) {
      const double s = (i + 0.5) * bw;
      if (m.ped && k == 'N' && std::abs(s - L / 2) < L * 0.4) continue;
      const double y0 = m.eave + (m.brk - m.eave) * 0.12, d = m.inB * 0.5;
      rect(q, f, s - 0.7, s + 0.7, y0, y0 + 1.9, d, STONE_L);
      rect(q, f, s - 0.45, s + 0.45, y0 + 0.3, y0 + 1.6, d + 0.04, GLASS);
      const V3 a = at(f, s - 0.8, y0 + 1.9, d + 0.1), b = at(f, s + 0.8, y0 + 1.9, d + 0.1), c = at(f, s, y0 + 2.6, d - 0.8);
      sheet(q, {{a, b, c, c}}, SLATE_HI);
    }
  }
  const double lx = (m.u0 + m.u1) / 2, lz = (m.v0 + m.v1) / 2;  // hotel-behague.ts:181
  const bool lng = m.u1 - m.u0 >= m.v1 - m.v0;
  if (lng) beam(q, {rT[0][0], m.top + 0.4, lz}, {rT[1][0], m.top + 0.4, lz}, 0.06, IRON);
  else beam(q, {lx, m.top + 0.4, rT[0][2]}, {lx, m.top + 0.4, rT[3][2]}, 0.06, IRON);
  for (double t : {0.3, 0.7}) {
    const double x = lng ? m.u0 + (m.u1 - m.u0) * t : lx, z = lng ? lz : m.v0 + (m.v1 - m.v0) * t;
    block(q, x - 0.6, x + 0.6, z - 0.4, z + 0.4, m.top - 0.5, m.top + 2.3, BRICK);
    block(q, x - 0.7, x + 0.7, z - 0.5, z + 0.5, m.top + 2.3, m.top + 2.6, STONE_L);
  }
}
// hotel-behague.ts:115
inline void mass(MeshBuilder& q, const Mass& m) {
  block(q, m.u0, m.u1, m.v0, m.v1, 0, m.eave, STONE);
  for (char k : m.sides) {
    const Out g = OUT(k, m);
    const Face f{g.o, g.t, g.n};
    const double L = g.len;
    const double nb = std::max(1.0, jsRound(L / BAY)), bw = L / nb;
    rect(q, f, 0, L, m.storeys[1] - 0.35, m.storeys[1] - 0.1, 0.06, STONE_D);
    rect(q, f, -0.1, L + 0.1, m.eave - 0.55, m.eave, 0.4, STONE_L);
    rect(q, f, 0, L, m.eave - 0.8, m.eave - 0.55, 0.2, STONE_D);
    for (int i = 0; i < nb; i++) {
      const double s = (i + 0.5) * bw;
      for (size_t j = 0; j < m.storeys.size(); j++) {
        const double y = m.storeys[j];
        if (m.ped && k == 'N') {
          if (j == m.storeys.size() - 1) {
            const double hw = 0.65;
            rect(q, f, s - hw - 0.2, s + hw + 0.2, y + 0.3, y + 2.1, 0.04, STONE_L);
            rect(q, f, s - hw, s + hw, y + 0.5, y + 1.9, 0.08, GLASS);
          }
          continue;
        }
        if (j == 0) arch(q, f, s, WIN_W + 0.2, y + 0.3, y + 2.2, y + 3.1, 0.07, GLASS);
        else window(q, f, s, y, j == 1 && m.storeys.size() > 2);
      }
    }
    rect(q, f, 0, 0.4, 0, m.eave - 0.8, 0.05, STONE_L);
    rect(q, f, L - 0.4, L, 0, m.eave - 0.8, 0.05, STONE_L);
  }
  roof(q, m);
}
// hotel-behague.ts:195 The pediment on the street face of the pavilion
inline void pediment(MeshBuilder& q, const Mass& m) {
  const Out g = OUT('N', m);
  const Face f{g.o, g.t, g.n};
  const double L = g.len;
  const double c = L / 2, hw = L * 0.34;
  rect(q, f, c - hw, c + hw, m.eave - 0.8, m.eave, 0.5, STONE_L);
  tri(q, f, {c - hw - 0.3, m.eave}, {c + hw + 0.3, m.eave}, {c, m.eave + PED_RISE}, 0.5, STONE_L);
  tri(q, f, {c - hw + 0.4, m.eave + 0.25}, {c + hw - 0.4, m.eave + 0.25}, {c, m.eave + PED_RISE - 0.7}, 0.56, STONE_D);
  rect(q, f, c - 0.5, c + 0.5, m.eave + 0.35, m.eave + 1.15, 0.62, STONE_L);
}
// hotel-behague.ts:208
inline void screen(MeshBuilder& q) {
  const int N = 16;
  const double u0 = SCREEN_U[0], u1 = SCREEN_U[1];
  const double c = (u0 + u1) / 2, hw = (u1 - u0) / 2;
  auto vAt = [&](double u) { return SCREEN_V - SCREEN_SAG * (1 - std::pow((u - c) / hw, 2)); };
  std::vector<P> pts;
  for (int i = 0; i <= N; i++) { const double u = u1 - (u1 - u0) * i / N; pts.push_back({u, vAt(u)}); }
  struct TN { P t, n; };
  auto dir = [](const P& a, const P& b) -> TN { const double L = jsHypot({b[0] - a[0], b[1] - a[1]}); const P t = {(b[0] - a[0]) / L, (b[1] - a[1]) / L}; return {t, {t[1], -t[0]}}; };
  for (int i = 0; i < N; i++) {  // hotel-behague.ts:219
    const P a = pts[i], b = pts[i + 1];
    const TN tn = dir(a, b);
    const P t = tn.t, n = tn.n;
    const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
    const Face f{a, t, n};
    rect(q, f, 0, L, 0, SCREEN_H, 0, STONE);
    for (double y = RUST; y < SCREEN_H - 0.3; y += RUST) rect(q, f, 0, L, y, y + 0.06, 0.03, STONE_D);
    rect(q, f, -0.02, L + 0.02, SCREEN_H, SCREEN_H + 0.35, 0.28, STONE_L);
    rect(q, f, -0.02, L + 0.02, SCREEN_H + 0.35, SCREEN_H + 0.75, 0.1, STONE);
    rect(q, f, -0.02, L + 0.02, 0, 0.35, 0.08, STONE_D);
    const Face g{{a[0] - n[0] * SCREEN_THICK, a[1] - n[1] * SCREEN_THICK}, t, {-n[0], -n[1]}};
    rect(q, g, 0, L, 0, SCREEN_H + 0.2, 0, shade(STONE, 0.9));
    q.quad({{at(f, 0, SCREEN_H + 0.75, 0.1), at(f, L, SCREEN_H + 0.75, 0.1), at(f, L, SCREEN_H + 0.75, -SCREEN_THICK), at(f, 0, SCREEN_H + 0.75, -SCREEN_THICK)}}, {0, 1, 0}, UV, STONE, FIXED);
  }
  for (double gu : GATE_U) {  // hotel-behague.ts:236
    const int i = (int)std::min((double)(N - 1), std::max(0.0, std::floor((u1 - gu) / ((u1 - u0) / N))));
    const P a = pts[i], b = pts[i + 1];
    const TN tn = dir(a, b);
    const Face f{a, tn.t, tn.n};
    const double s = jsHypot({gu - a[0], vAt(gu) - a[1]});
    arch(q, f, s, GATE_W + 0.9, 0.35, GATE_SPRING, GATE_TOP + 0.45, 0.06, STONE_L);
    arch(q, f, s, GATE_W, 0.35, GATE_SPRING, GATE_TOP, 0.1, DOOR_D);
    arch(q, f, s, GATE_W - 0.5, 0.35, GATE_SPRING - 0.05, GATE_TOP - 0.3, 0.12, DOOR);
    rect(q, f, s - 0.05, s + 0.05, 0.35, GATE_SPRING + 0.9, 0.14, DOOR_D);
    for (int k = 0; k < 7; k++) {
      const double a0 = M_PI * (k + 0.5) / 7;
      const double px = s - jsCos(a0) * (GATE_W / 2 + 0.2), py = GATE_SPRING + jsSin(a0) * (GATE_TOP - GATE_SPRING + 0.1);
      rect(q, f, px - 0.07, px + 0.07, py - 0.12, py + 0.12, 0.16, STONE_D);
    }
    rect(q, f, s - 0.3, s + 0.3, GATE_TOP + 0.1, GATE_TOP + 0.75, 0.18, STONE_L);
  }
  for (double u : URNS) {  // hotel-behague.ts:251
    const double v = vAt(u);
    block(q, u - 0.45, u + 0.45, v - 0.4, v + 0.1, SCREEN_H + 0.75, SCREEN_H + 1.1, STONE_L);
    block(q, u - 0.28, u + 0.28, v - 0.25, v + 0.0, SCREEN_H + 1.1, SCREEN_H + 1.8, STONE_L);
    block(q, u - 0.38, u + 0.38, v - 0.33, v + 0.08, SCREEN_H + 1.8, SCREEN_H + 2.2, STONE_L);
  }
  for (double u : {u0, u1}) block(q, u - 0.5, u + 0.5, vAt(u) - 4, vAt(u) + 0.1, 0, SCREEN_H + 0.75, STONE);  // :258
}
}  // namespace behague_ts

// hotel-behague.ts:263
inline void hotelBehague(MeshBuilder& out, const Fit&) {
  using namespace behague_ts;
  const size_t first = out.positions.size() / 3;
  MeshBuilder q;
  for (const Mass& m : MASSES) {
    mass(q, m);
    if (m.ped) pediment(q, m);
  }
  screen(q);
  louvre_palace_ts::into(out, q, {0, 0}, jsCos(TURN), jsSin(TURN));
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmt29
}  // namespace geo
