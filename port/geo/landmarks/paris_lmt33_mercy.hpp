// lmT33: paris/hotel-mercy-argenteau.ts (hotelMercyArgenteau). `// hotel-mercy-argenteau.ts:N` tags. Names in geo::lmt29::merc_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "paris_lmt29_hk.hpp"
#include "../earcut.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt29 {
namespace merc_ts {
using hk::P; using hk::V3; using hk::UV; using hk::FIXED;
using geo::hex; using geo::shade;
inline const P ORIGIN = {-26.9, 0.5};  // hotel-mercy-argenteau.ts:11
inline const double TURN = jsAtan2(-3.7, 14.8);
constexpr double FLOOR = 0.5;
inline const std::vector<P> RING = {{-26.9, 0.5}, {-19.3, -1.4}, {-12.1, -3.2}, {-10.8, 4.3}, {0.3, 2.4}, {1.2, 7.1}, {2.2, 15.5}, {-8.5, 17.3}, {-5.8, 32.7}, {-18.2, 35.8}};
constexpr int BAYS = 5;
constexpr double GROUND = 5.0;
constexpr double STOREYS[4] = {4.4, 3.6, 3.2, 2.9};
inline const double EAVE = GROUND + (((0 + STOREYS[0]) + STOREYS[1]) + STOREYS[2]) + STOREYS[3];  // reduce((a,b)=>a+b, 0)
inline const double TOP = EAVE + 4.0;
constexpr double SLOPE_IN = 2.4, BACK_EAVE = 19.0, BACK_TOP = 23.0, WIN_W = 1.25, BALCONY = 0.65;
inline const Rgb STONE = hex("#d9cdb0");
inline const Rgb STONE_D = hex("#bfb18f");
inline const Rgb STONE_L = hex("#e6dcc3");
inline const Rgb GLASS = {0.15, 0.19, 0.25};
inline const Rgb IRON = {0.06, 0.06, 0.07};
inline const Rgb DOOR = hex("#6b4426");
inline const Rgb SHOP = hex("#3b3a38");
inline const Rgb AWN = hex("#8a2b2f");
inline const Rgb ZINC = hex("#7d8791");
inline const Rgb ZINC_HI = hex("#8e98a2");
inline const Rgb BACK = hex("#cdbf9f");

// :41 up = true flips a downward normal; up = false leaves it
inline void sheet(MeshBuilder& q, const std::array<V3, 4>& p, const Rgb& col, bool up = true) {
  V3 n = hk::normalOf(p[0], p[1], p[2]);
  if (up && n[1] < 0) n = {-n[0], -n[1], -n[2]};
  q.quad(p, n, UV, col, FIXED);
}
inline V3 F(double s, double y, double d) { return {s, y, -d}; }
inline void rect(MeshBuilder& q, double s0, double s1, double y0, double y1, double d, const Rgb& col) {
  q.quad({{F(s0, y0, d), F(s1, y0, d), F(s1, y1, d), F(s0, y1, d)}}, {0, 0, -1}, UV, col, FIXED);
}
inline void ledge(MeshBuilder& q, double s0, double s1, double y0, double y1, double out, const Rgb& col) {
  rect(q, s0, s1, y0, y1, out, col);
  sheet(q, {{F(s0, y1, 0), F(s1, y1, 0), F(s1, y1, out), F(s0, y1, out)}}, shade(col, 0.92));
  sheet(q, {{F(s0, y0, out), F(s1, y0, out), F(s1, y0, 0), F(s0, y0, 0)}}, shade(col, 0.7), false);
}
inline void wall(MeshBuilder& q, const P& a, const P& b, double y0, double y1, const Rgb& col) {
  const double dx = b[0] - a[0], dz = b[1] - a[1];
  double l = jsHypot({dx, dz});
  if (l == 0) l = 1;
  q.quad({{V3{a[0], y0, a[1]}, V3{b[0], y0, b[1]}, V3{b[0], y1, b[1]}, V3{a[0], y1, a[1]}}}, {dz / l, 0, -dx / l}, UV, col, FIXED);
}
inline void frontWindow(MeshBuilder& q, double s, double y0, double y1, bool rail, bool tall) {
  const double w = WIN_W;
  rect(q, s - w / 2 - 0.2, s + w / 2 + 0.2, y0 - 0.1, y1 + 0.28, 0.04, STONE_L);
  rect(q, s - w / 2, s + w / 2, y0, y1, 0.09, GLASS);
  rect(q, s - 0.025, s + 0.025, y0, y1, 0.11, STONE_L);
  rect(q, s - w / 2, s + w / 2, y0 + (y1 - y0) * (tall ? 0.72 : 0.7), y0 + (y1 - y0) * (tall ? 0.72 : 0.7) + 0.05, 0.11, STONE_L);
  if (rail) rect(q, s - w / 2 - 0.1, s + w / 2 + 0.1, y0 - 0.02, y0 + 0.9, 0.13, IRON);
}
inline void front(MeshBuilder& q, double W) {
  const double bw = W / BAYS;
  std::vector<double> yF = {GROUND};
  for (double h : STOREYS) yF.push_back(yF.back() + h);
  rect(q, 0, W, 0, EAVE, 0, STONE);
  for (double y = 0.9; y < GROUND - 0.2; y += 0.9) rect(q, 0, W, y, y + 0.06, 0.02, shade(STONE_D, 0.8));
  for (int i = 0; i < BAYS; i++) {
    const double c = (i + 0.5) * bw;
    if (i == 3) { rect(q, c - 0.95, c + 0.95, 0, 3.5, 0.06, DOOR); rect(q, c - 1.15, c + 1.15, 3.5, 3.75, 0.08, STONE_L); continue; }
    rect(q, c - 1.15, c + 1.15, 0.45, 3.5, 0.06, SHOP);
    rect(q, c - 1.15, c + 1.15, 3.5, 3.9, 0.07, i == 1 ? AWN : STONE_D);
  }
  for (int i = 0; i <= BAYS; i++) rect(q, i * bw - 0.12, i * bw + 0.12, 0, GROUND, 0.05, STONE_D);
  ledge(q, 0, W, GROUND - 0.1, GROUND + 0.3, 0.2, STONE_L);
  ledge(q, 0, W, yF[0] + 0.3, yF[0] + 0.55, BALCONY, STONE_L);
  rect(q, 0, W, yF[0] + 0.55, yF[0] + 1.45, BALCONY - 0.05, IRON);
  for (int k = 0; k < 4; k++) {
    const double y0 = yF[k] + (k == 0 ? 0.6 : 0.55), y1 = yF[k + 1] - (k == 0 ? 0.75 : 0.65);
    for (int i = 0; i < BAYS; i++) frontWindow(q, (i + 0.5) * bw, y0, y1, k == 0 || k == 2 || k == 3, k == 0);
    if (k == 1) ledge(q, 0, W, yF[2] - 0.12, yF[2] + 0.12, 0.18, STONE_L);
    if (k == 2) { ledge(q, 0, W, yF[3] + 0.0, yF[3] + 0.2, 0.45, STONE_L); rect(q, 0, W, yF[3] + 0.2, yF[3] + 0.95, 0.4, IRON); }
  }
  for (double s : {0.0, W - 0.6}) for (double y = GROUND + 0.3; y < EAVE - 0.5; y += 0.9) rect(q, s, s + 0.6, y, y + 0.8, 0.03, STONE_L);
  ledge(q, -0.1, W + 0.1, EAVE - 0.5, EAVE, 0.55, STONE_L);
  for (double s = 0.3; s < W; s += 0.5) rect(q, s, s + 0.2, EAVE - 0.9, EAVE - 0.5, 0.35, STONE_D);
  const double y = EAVE;
  sheet(q, {{F(-0.1, y, 0.5), F(W + 0.1, y, 0.5), F(W + 0.1 - 0.3, TOP, -SLOPE_IN), F(0.3 - 0.1, TOP, -SLOPE_IN)}}, ZINC, true);
  for (int i = 0; i < BAYS; i++) {
    const double c = (i + 0.5) * bw, yb = EAVE + 0.7, dep = -0.6;
    rect(q, c - 0.7, c + 0.7, yb, yb + 1.5, dep, ZINC_HI);
    rect(q, c - 0.45, c + 0.45, yb + 0.15, yb + 1.3, dep + 0.03, GLASS);
    sheet(q, {{F(c - 0.8, yb + 1.5, dep + 0.05), F(c + 0.8, yb + 1.5, dep + 0.05), F(c + 0.8, yb + 1.9, dep - 0.9), F(c - 0.8, yb + 1.9, dep - 0.9)}}, shade(ZINC, 0.75));
  }
}
inline void buildings(MeshBuilder& q, double W, const std::vector<P>& ring) {
  const size_t n = ring.size();
  std::vector<P> inRing;
  for (size_t i = 0; i < n; i++) inRing.push_back(i <= 2 ? P{ring[i][0], ring[i][1] + SLOPE_IN} : ring[i]);
  inRing[0] = {0, SLOPE_IN}; inRing[1] = {ring[1][0], SLOPE_IN}; inRing[2] = {W, SLOPE_IN};
  for (size_t i = 2; i < n; i++) {
    const P a = ring[i], b = ring[(i + 1) % n];
    wall(q, a, b, 0, BACK_EAVE, BACK);
    wall(q, a, b, BACK_EAVE, BACK_TOP, ZINC);
  }
  std::vector<double> flat;
  for (const P& p : inRing) { flat.push_back(p[0]); flat.push_back(p[1]); }
  const std::vector<uint32_t> idx = ::geo::earcut(flat, {});
  const uint32_t base = (uint32_t)(q.positions.size() / 3);
  for (const P& p : inRing) {
    q.positions.insert(q.positions.end(), {p[0], BACK_TOP, p[1]});
    q.normals.insert(q.normals.end(), {0, 1, 0});
    q.uvs.insert(q.uvs.end(), {p[0] / 8, p[1] / 8});
    q.colors.insert(q.colors.end(), {ZINC_HI[0], ZINC_HI[1], ZINC_HI[2], FIXED});
  }
  for (size_t i = 0; i < idx.size(); i += 3) q.indices.insert(q.indices.end(), {base + idx[i], base + idx[i + 2], base + idx[i + 1]});
}
}  // namespace merc_ts

// hotel-mercy-argenteau.ts:141
inline void hotelMercyArgenteau(MeshBuilder& out, const Fit&) {
  using namespace merc_ts;
  const size_t first = out.positions.size() / 3;
  const double c = jsCos(TURN), s = jsSin(TURN);
  std::vector<P> ring;
  for (const P& xz : RING) { const double dx = xz[0] - ORIGIN[0], dz = xz[1] - ORIGIN[1]; ring.push_back({dx * c + dz * s, -dx * s + dz * c}); }
  const double W = ring[2][0];
  MeshBuilder q;
  buildings(q, W, ring);
  front(q, W);
  louvre_palace_ts::into(out, q, ORIGIN, c, s);
  for (size_t i = first; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += FLOOR;
}
}  // namespace lmt29
}  // namespace geo
