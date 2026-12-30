// landmarks/paris/audit/{soubise,matignon,grand-hotel}.ts — hotelSoubise, hotelMatignon, grandHotel. `// soubise.ts:N` etc.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "paris_lmt18_hotelkit.hpp"

namespace geo {
namespace lmt18_soubise_ts {
using namespace hotel_kit_ts;
constexpr double SOUBISE_FLOOR = 0.5, WING_EAVE = 12.6, WING_ROOF = 4.2, HEAD_EAVE = 14.6, HEAD_TOP = 21.0, HEAD_DEPTH = 14.5, BAY = 3.9;   // soubise.ts:11
inline const Poly SOUBISE_OUTER = {{-43.5, -32.2}, {-41.9, -37.0}, {-36.9, -41.6}, {-34.9, -40.1}, {-31.7, -40.3}, {-27.5, -43.5}, {-28.3, -44.5}, {-26.9, -45.8}, {-26.0, -44.9}, {-23.0, -47.6}, {-23.9, -48.5}, {-22.5, -49.9}, {-21.6, -48.9}, {-20.0, -50.2}, {-17.4, -55.1}, {-19.1, -58.9}, {-13.7, -64.0}, {-13.8, -66.4}, {6.8, -47.2}, {40.9, -2.1}, {26.1, 9.7}, {45.2, 34.5}, {28.2, 47.4}, {34.7, 55.9}, {25.1, 63.1}, {14.6, 49.1}, {30.7, 36.8}, {12.9, 13.1}, {3.9, 19.9}, {3.6, 24.0}, {-1.0, 28.1}, {-4.6, 23.9}, {-4.1, 19.1}, {-6.5, 19.5}, {-43.3, -29.6}};
inline const Poly SOUBISE_COURT = {{-30.4, -32.1}, {-26.2, -38.7}, {-15.5, -46.9}, {-4.6, -48.3}, {5.0, -42.9}, {31.3, -7.9}, {-2.6, 17.4}, {-28.6, -16.6}, {-31.5, -25.4}};
constexpr int HEAD0 = 5, HEAD1 = 6;
}  // namespace lmt18_soubise_ts

// soubise.ts:33
inline void hotelSoubise(MeshBuilder& out, const Fit&) {
  using namespace lmt18_soubise_ts;
  lifted(out, SOUBISE_FLOOR, [&]() {
    const Poly& outer = SOUBISE_OUTER; const Poly& court = SOUBISE_COURT;
    ringMass(out, outer, {court}, WING_EAVE, WING_ROOF);
    const std::vector<Row> rows = storeyRows(WING_EAVE);
    WinOpts a1; a1.arched = 1;
    for (size_t i = 0; i < outer.size(); i++) windowFace(out, faceOf(outer, (int)i), WING_EAVE, BAY, rows, a1);
    for (size_t i = 0; i < court.size(); i++) if ((int)i != HEAD0) windowFace(out, faceOf(court, (int)i), WING_EAVE, BAY, rows, a1);
    const P a = court[HEAD0], b = court[HEAD1];   // soubise.ts:41
    const HFace f = faceOf(court, HEAD0);
    const double nx = f.n[0] * HEAD_DEPTH, nz = f.n[1] * HEAD_DEPTH;
    const Poly block = {{a[0], a[1]}, {a[0] + nx, a[1] + nz}, {b[0] + nx, b[1] + nz}, {b[0], b[1]}};
    mass(out, block, HEAD_EAVE, HEAD_TOP, MassOpts{3.2, 2.2, false});
    for (const int i : {0, 1, 2}) windowFace(out, faceOf(block, i), HEAD_EAVE, BAY, storeyRows(HEAD_EAVE), a1);
    for (const double k : {0.2, 0.4, 0.6, 0.8}) {
      const double px = a[0] + (b[0] - a[0]) * k + nx * 0.55, pz = a[1] + (b[1] - a[1]) * k + nz * 0.55;
      chimney(out, px, pz, HEAD_TOP, 2.6);
    }
  });
}

namespace lmt18_matignon_ts {
using namespace hotel_kit_ts;
constexpr double MATIGNON_FLOOR = 0.5, WING_EAVE = 10.8, WING_ROOF = 4.0, MAIN_EAVE = 13.2, MAIN_TOP = 18.2, BAY = 3.6;   // matignon.ts:19
constexpr int AVANT_BAYS = 3, STEPS = 5;
constexpr double AVANT_OUT = 1.1, GATE_W = 3.9, GATE_SPRING = 3.4, GATE_TOP = 5.3, GATE_PIER = 2.2, GATE_ENT = 7.2;
inline const Poly MATIGNON_OUTER = {{-35.0, -24.6}, {-29.0, -25.3}, {-28.1, -21.2}, {-20.5, -22.2}, {-22.8, -36.5}, {-7.4, -38.1}, {-5.7, -40.2}, {-0.9, -40.8}, {1.6, -39.4}, {16.3, -42.6}, {18.1, -31.9}, {26.0, -33.1}, {31.7, 18.4}, {22.9, 21.5}, {19.7, 19.7}, {8.9, 21.6}, {6.5, 24.8}, {7.1, 27.4}, {-22.3, 38.7}};
inline const std::vector<Poly> MATIGNON_HOLES = {
  {{-6.7, 1.3}, {-6.3, 3.6}, {-2.5, 3.9}, {-0.5, 15.9}, {-20.1, 19.2}, {-23.2, 3.8}},
  {{-18.7, -14.0}, {-13.5, -14.8}, {-13.0, -12.1}, {-15.2, -11.7}, {-14.2, -4.6}, {-18.8, -3.9}, {-20.2, -11.7}},
  {{-2.7, -16.6}, {-3.4, -20.6}, {3.7, -21.7}, {7.0, -20.3}, {10.4, -20.9}, {12.1, -22.9}, {19.2, -24.1}, {19.9, -20.1}, {22.0, -20.5}, {26.4, 8.3}, {24.2, 8.5}, {23.3, 14.5}, {20.9, 17.2}, {16.1, 19.8}, {8.5, 19.7}, {3.8, 17.2}, {1.5, 12.2}, {-0.4, 12.5}, {-5.1, -16.1}}};
inline const Poly MAIN_BLOCK = {{-22.8, -36.5}, {16.3, -42.6}, {18.1, -31.9}, {19.2, -24.1}, {-3.4, -20.6}, {-20.5, -22.2}};
constexpr int STREET_EDGE = 17;

// matignon.ts:35
inline void avantCorps(MeshBuilder& q, const HFace& f, double sc, double eave, bool perron) {
  const double w = AVANT_BAYS * BAY;
  const double s0 = sc - w / 2, s1 = sc + w / 2;
  obox(q, f, s0, s1, 0, eave, 0, AVANT_OUT, STONE_L);
  const double d = AVANT_OUT + 0.04;
  const double sh = eave / 3;
  for (int i = 0; i < AVANT_BAYS; i++) {
    const double s = s0 + (i + 0.5) * BAY;
    arch(q, f, s, 1.9, 0.5, 3.3, 4.8, d + 0.05, STONE_L);
    arch(q, f, s, 1.5, 0.5, 3.3, 4.6, d + 0.1, GLASS);
    rect(q, f, s - 0.03, s + 0.03, 0.5, 3.3, d + 0.12, STONE_L);
    sqWin(q, f, s, sh + 1.0, 2 * sh - 0.1, 1.4, d);
    obox(q, f, s - 0.95, s + 0.95, sh + 0.9, sh + 1.9, d, d + 0.25, IRON);
    sqWin(q, f, s, 2 * sh + 1.0, eave - 1.5, 1.0, d);
  }
  for (const double s : {s0 + 0.35, s1 - 0.35}) obox(q, f, s - 0.3, s + 0.3, 0.6, eave, AVANT_OUT, AVANT_OUT + 0.15, STONE_D);   // :54
  ledge(q, f, s0 - 0.2, s1 + 0.2, eave - 0.7, eave + 0.1, AVANT_OUT + 0.4, STONE_L);
  gable(q, f, s0 - 0.2, s1 + 0.2, eave + 0.1, 2.3, AVANT_OUT + 0.4, STONE_L);
  rect(q, f, sc - 0.7, sc + 0.7, eave + 0.5, eave + 1.5, AVANT_OUT + 0.45, STONE_D);
  if (perron) for (int k = 0; k < STEPS; k++) obox(q, f, s0 - 1.2 - k * 0.15, s1 + 1.2 + k * 0.15, 0, 0.9 - k * 0.18, AVANT_OUT, AVANT_OUT + 0.5 + (k + 1) * 0.4, STONE_L);
}
// matignon.ts:62
inline void balustrade(MeshBuilder& q, const HFace& f, double y) {
  ledge(q, f, 0, f.len, y, y + 0.15, 0.25, STONE_L);
  rect(q, f, 0, f.len, y + 0.15, y + 0.95, 0.1, STONE_D);
  for (double s = 0.4; s < f.len; s += 0.8) rect(q, f, s - 0.1, s + 0.1, y + 0.15, y + 0.95, 0.14, STONE_L);
  ledge(q, f, 0, f.len, y + 0.95, y + 1.1, 0.3, STONE_L);
}
// matignon.ts:69
inline void streetGate(MeshBuilder& q, const HFace& f) {
  const double sc = f.len / 2, half = GATE_W / 2 + GATE_PIER;
  obox(q, f, sc - half, sc + half, 0, GATE_ENT, 0, 0.35, STONE_L);
  for (double y = 0.5; y < GATE_ENT; y += 0.62) rect(q, f, sc - half, sc + half, y - 0.03, y + 0.03, 0.37, STONE_D);
  arch(q, f, sc, GATE_W + 0.5, 0, GATE_SPRING, GATE_TOP + 0.3, 0.4, STONE_D);
  arch(q, f, sc, GATE_W, 0, GATE_SPRING, GATE_TOP, 0.45, IRON);
  rect(q, f, sc - 0.3, sc + 0.3, GATE_TOP, GATE_TOP + 0.9, 0.5, STONE_L);
  ledge(q, f, sc - half - 0.2, sc + half + 0.2, GATE_ENT, GATE_ENT + 0.5, 0.7, STONE_L);
  gable(q, f, sc - half - 0.2, sc + half + 0.2, GATE_ENT + 0.5, 1.5, 0.7, STONE_L);
  obox(q, f, sc - 1.6, sc + 1.6, GATE_ENT + 1.0, GATE_ENT + 1.8, 0.5, 0.75, STONE_D);
}
}  // namespace lmt18_matignon_ts

// matignon.ts:80
inline void hotelMatignon(MeshBuilder& out, const Fit&) {
  using namespace lmt18_matignon_ts;
  lifted(out, MATIGNON_FLOOR, [&]() {
    const Poly& outer = MATIGNON_OUTER;
    ringMass(out, outer, MATIGNON_HOLES, WING_EAVE, WING_ROOF);
    const std::vector<Row> wrows = storeyRows(WING_EAVE);
    for (size_t i = 0; i < outer.size(); i++) if ((int)i != STREET_EDGE) windowFace(out, faceOf(outer, (int)i), WING_EAVE, BAY, wrows);
    for (const Poly& h : MATIGNON_HOLES) for (size_t i = 0; i < h.size(); i++) windowFace(out, faceOf(h, (int)i), WING_EAVE, BAY, wrows);
    const HFace sf = faceOf(outer, STREET_EDGE);   // :88
    { WinOpts o; o.skip = [&](double s) { return std::fabs(s - sf.len / 2) < 4.6; }; windowFace(out, sf, WING_EAVE, BAY, std::vector<Row>(wrows.begin() + 1, wrows.end()), o); }
    streetGate(out, sf);
    const Poly main = ccw(MAIN_BLOCK);   // :92
    mass(out, main, MAIN_EAVE, MAIN_TOP, MassOpts{3.0, 2.0, false});
    const std::vector<Row> rows = storeyRows(MAIN_EAVE);
    const HFace garden = faceOf(main, 0), court = faceOf(main, 3);
    for (const HFace* fp : {&garden, &court}) {
      const HFace& f = *fp; const bool perron = true;
      WinOpts o; o.arched = 1; o.skip = [&](double s) { return std::fabs(s - f.len / 2) < AVANT_BAYS * BAY / 2 + 0.5; };
      windowFace(out, f, MAIN_EAVE, BAY, rows, o);
      avantCorps(out, f, f.len / 2, MAIN_EAVE, perron);
      balustrade(out, f, MAIN_EAVE + 0.1);
    }
    windowFace(out, faceOf(main, 1), MAIN_EAVE, BAY, rows);
    windowFace(out, faceOf(main, 4), MAIN_EAVE, BAY, rows);
    windowFace(out, faceOf(main, 5), MAIN_EAVE, BAY, rows);
    for (const double k : {0.15, 0.35, 0.65, 0.85}) {   // :107
      const P a = garden.o; const HFace& f = garden;
      chimney(out, a[0] + f.t[0] * f.len * k - f.n[0] * 8, a[1] + f.t[1] * f.len * k - f.n[1] * 8, MAIN_TOP, 2.6);
    }
  });
}

namespace lmt18_grand_ts {
using namespace hotel_kit_ts;
// grand-hotel.ts:17 GH
constexpr double SINK = 2.0, EAVE = 23.5, ROOF_H = 4.0, BAY = 4.1, GF_TOP = 5.0;
constexpr double ENT0 = 5.6, ENT1 = 8.0, BALC1 = 8.9, CORN = 20.0, ATTIC0 = 20.7, ATTIC1 = 22.6, WIN_W = 1.45, ATTIC_W = 1.2, PIL_W = 0.55, PIER_W = 0.9;
constexpr double DORMER0 = 0.3, DORMER1 = 2.4, DORMER2 = 0.75;
constexpr double CHIMNEY_EVERY = 13, CHIMNEY_IN = 6.0, MIN_FACE = 3.0, CAFE_X0 = 38;
constexpr double AWN_Y0 = 3.3, AWN_Y1 = 4.4, AWN_OUT = 3.0, AWN_GAP = 0.25, SCREEN_H = 1.3;
constexpr double DOME_Y0 = 9.0, DOME_TOP = 15.0; constexpr int DOME_RINGS = 4;
constexpr double ROWS[3][2] = {{9.6, 12.4}, {13.3, 15.9}, {16.8, 19.0}};
inline const Rgb STONE_C = hex("#d6ccb2"), ZINC = hex("#3f4853"), ZINC_D = hex("#353c46"), DOME_GLASS = hex("#6f8792"), AWNING = hex("#2e5b3a"), GOLD = hex("#c7a24a"), SCREEN = hex("#7d8d90");
inline const Poly GH_OUTER = {{-39.6, -23.4}, {-38.7, -23.7}, {-39, -26}, {-39.1, -27.5}, {-38.6, -29.9}, {-37.7, -31.6}, {-36.5, -32.9}, {-35, -34.1}, {-32.9, -34.8}, {-30.5, -35.2}, {-28.1, -35}, {-27.8, -36}, {26.7, -21.8}, {81.2, -7.6}, {83, -7.1}, {80.6, 1.5}, {76.5, 15.9}, {74.2, 23.9}, {73.6, 23.7}, {39.6, 52.8}, {6, 81.6}, {-0.9, 79.6}, {-7.2, 77.8}, {-10.7, 66.7}, {-17, 47.1}, {-34.4, -6.9}};
inline const std::vector<Poly> GH_COURTS = {
  {{-22.9, -16.7}, {-16.5, 3.5}, {-9.2, 5.2}, {-3.7, -15.4}, {-20, -19.1}},
  {{-8, 27.3}, {2, 58.7}, {8.5, 60.3}, {32.1, 40.4}, {33.9, 39.3}, {37, 40.5}, {38.4, 39.3}, {38.8, 35.4}, {36.5, 33.4}, {26.4, 30.9}, {0.2, 24.2}, {-7.2, 22.3}},
  {{4.2, 14}, {27.5, 20.5}, {33.3, -2.5}, {9.8, -8.8}},
  {{44.1, 21.8}, {47.9, 25.9}, {56.8, 18.2}, {55.6, 16.6}, {56, 14.4}, {59.3, 15.3}, {61.7, 6.7}, {60.1, 3.8}, {49.8, 1.8}}};
inline const Poly GH_DOME = {{-2.5, 34.4}, {0.2, 24.2}, {26.4, 30.9}, {24.7, 38.7}, {23.6, 40.9}, {21.7, 44.1}, {17.6, 46.5}, {14.1, 47.5}, {11.2, 47.5}, {7.4, 46.6}, {2.1, 44}, {-1, 39.4}};

// grand-hotel.ts:61
inline void face4(MeshBuilder& q, const V3& a, const V3& b, const V3& c, const V3& d, const Rgb& col) {
  const V3 u = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v = {d[0] - a[0], d[1] - a[1], d[2] - a[2]};
  V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  n = {n[0] / l, n[1] / l, n[2] / l};
  if (n[1] < 0) n = {-n[0], -n[1], -n[2]};
  q.quad({a, b, c, d}, n, UV, col, 0);
}
// grand-hotel.ts:70
inline void domeGH(MeshBuilder& q) {
  const Poly ring = ccw(GH_DOME); const int N = DOME_RINGS;
  double sx = 0, sz = 0;
  for (const P& p : ring) sx += p[0];
  for (const P& p : ring) sz += p[1];
  const double cx = sx / ring.size(), cz = sz / ring.size();
  auto lvl = [&](int k) {
    const double a = ((double(k) / N) * M_PI) / 2, sc = jsCos(a), y = DOME_Y0 + (DOME_TOP - DOME_Y0) * jsSin(a);
    std::vector<V3> r;
    for (const P& p : ring) r.push_back(V3{cx + (p[0] - cx) * sc, y, cz + (p[1] - cz) * sc});
    return r;
  };
  for (size_t i = 0; i < ring.size(); i++) { const HFace f = faceOf(ring, (int)i); rect(q, f, 0, f.len, 0, DOME_Y0, 0, STONE_C); }
  for (int k = 0; k < N; k++) {
    const std::vector<V3> lo = lvl(k), hi = lvl(k + 1);
    for (size_t i = 0; i < ring.size(); i++) { const size_t j = (i + 1) % ring.size(); face4(q, lo[i], lo[j], hi[j], hi[i], DOME_GLASS); }
  }
}
// grand-hotel.ts:87
inline void awning(MeshBuilder& q, const HFace& f, double s0, double s1) {
  const double y0 = AWN_Y0, y1 = AWN_Y1;
  const V3 a = at(f, s0, y1, 0), b = at(f, s1, y1, 0), c = at(f, s1, y0, AWN_OUT), d = at(f, s0, y0, AWN_OUT);
  const double run = AWN_OUT, rise = y1 - y0, l = jsHypot({run, rise});
  q.quad({a, b, c, d}, V3{f.n[0] * rise / l, run / l, f.n[1] * rise / l}, UV, AWNING, 0);
  rect(q, f, s0, s1, y0 - 0.4, y0, AWN_OUT, AWNING);
}
// grand-hotel.ts:96
inline void front(MeshBuilder& q, const HFace& f, bool cafe, bool named) {
  ledge(q, f, 0, f.len, BALC1 - 0.25, BALC1, 0.7, STONE_L);
  rect(q, f, 0, f.len, BALC1, BALC1 + 0.95, 0.62, IRON);
  ledge(q, f, 0, f.len, CORN - 0.6, CORN, 0.75, STONE_L);
  rect(q, f, 0, f.len, CORN - 1.0, CORN - 0.6, 0.06, STONE_D);
  rect(q, f, 0, f.len, CORN, CORN + 0.95, 0.68, IRON);
  ledge(q, f, 0, f.len, EAVE - 0.35, EAVE, 0.45, STONE_L);
  rect(q, f, 0, f.len, -SINK, 0.5, 0.05, STONE_D);
  if (f.len < MIN_FACE) return;
  if (cafe) rect(q, f, f.len * 0.2, f.len * 0.8, BALC1 + 0.25, BALC1 + 0.75, 0.66, GOLD);
  if (named) rect(q, f, f.len * 0.3, f.len * 0.7, CORN + 0.25, CORN + 0.75, 0.72, GOLD);
  const double nb = std::max(1.0, jsRound(f.len / BAY)), b = f.len / nb;
  for (int i = 0; i < nb; i++) {
    const double s = (i + 0.5) * b, s0 = i * b, s1 = (i + 1) * b;
    rect(q, f, s0 + PIER_W / 2, s1 - PIER_W / 2, 0, GF_TOP, 0.03, GLASS);
    rect(q, f, s0 + PIER_W / 2, s1 - PIER_W / 2, GF_TOP - 0.9, GF_TOP - 0.8, 0.06, IRON);
    archWin(q, f, s, ENT0, ENT1 - 0.7, ENT1, b - PIER_W - 0.9, 0.04);
    if (i > 0) rect(q, f, s0 - PIL_W / 2, s0 + PIL_W / 2, BALC1 + 0.1, CORN - 1.0, 0.12, STONE_L);
    for (const auto& r : ROWS) sqWin(q, f, s, r[0], r[1], WIN_W, 0.04);
    sqWin(q, f, s, ATTIC0, ATTIC1, ATTIC_W, 0.04);
    const double dy0 = DORMER0, dy1 = DORMER1, dw = DORMER2;
    obox(q, f, s - dw, s + dw, EAVE + dy0, EAVE + dy1, -2.6, -0.35, ZINC_D);
    rect(q, f, s - dw + 0.18, s + dw - 0.18, EAVE + dy0 + 0.2, EAVE + dy1 - 0.35, -0.3, GLASS);
    if (cafe) {
      awning(q, f, s0 + AWN_GAP, s1 - AWN_GAP);
      rect(q, f, s0 + 0.05, s1 - 0.05, 0, SCREEN_H, AWN_OUT - 0.15, SCREEN);
    }
  }
}
}  // namespace lmt18_grand_ts

// grand-hotel.ts:130
inline void grandHotel(MeshBuilder& out, const Fit&) {
  using namespace lmt18_grand_ts;
  const Poly outer = ccw(GH_OUTER);
  std::vector<Poly> courts; for (const Poly& c : GH_COURTS) courts.push_back(ccw(c));
  std::vector<Poly> all = {outer}; all.insert(all.end(), courts.begin(), courts.end());
  for (const Poly& poly : all) for (size_t i = 0; i < poly.size(); i++) {
    const HFace f = faceOf(poly, (int)i);
    rect(out, f, 0, f.len, -SINK, EAVE, 0, STONE_C);
  }
  { std::vector<Ring> hs; for (const Poly& c : courts) hs.push_back(toPts(Poly(c.rbegin(), c.rend())));
    RoofSpec s; s.shape = "mansard"; s.y = EAVE; s.height = ROOF_H; s.colour = ZINC;
    buildRoofAroundCourts(out, toPts(outer), hs, s); }
  domeGH(out);
  for (size_t i = 0; i < outer.size(); i++) {   // :143
    const HFace f = faceOf(outer, (int)i);
    const double mx = f.o[0] + f.t[0] * f.len / 2;
    const bool cafe = mx > CAFE_X0 && f.n[1] < 0.45;
    const bool named = cafe && f.n[0] > 0.8;
    front(out, f, cafe, named);
    if (f.len > CHIMNEY_EVERY) for (double s = CHIMNEY_EVERY / 2; s < f.len; s += CHIMNEY_EVERY) {
      const V3 p = at(f, s, 0, -CHIMNEY_IN);
      chimney(out, p[0], p[2], EAVE + ROOF_H - 0.2, 1.8);
    }
  }
}
}  // namespace geo
