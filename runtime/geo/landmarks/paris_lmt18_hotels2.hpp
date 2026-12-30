// landmarks/paris/audit/hotels-2.ts — hotelPaiva, hotelLambert. `// hotels-2.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "paris_lmt18_hotelkit.hpp"

namespace geo {
namespace lmt18_hotels2_ts {
using namespace hotel_kit_ts;
using Half = std::function<double(const P&)>;
// hotels-2.ts:22 Sutherland-Hodgman: the part of poly where keep(p) <= 0
inline Poly clip(const Poly& poly, const Half& keep) {
  Poly out;
  for (size_t i = 0; i < poly.size(); i++) {
    const P a = poly[i], b = poly[(i + 1) % poly.size()]; const double fa = keep(a), fb = keep(b);
    if (fa <= 0) out.push_back(a);
    if ((fa < 0 && fb > 0) || (fa > 0 && fb < 0)) {
      const double k = fa / (fa - fb);
      out.push_back(P{a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k});
    }
  }
  return out;
}
// :36 the face of poly whose outward normal is nearest n, among those at least minLen long
inline HFace faceToward(const Poly& poly, const P& n, double minLen = 3) {
  HFace best = faceOf(poly, 0); double bd = -2;
  for (size_t i = 0; i < poly.size(); i++) {
    const HFace f = faceOf(poly, (int)i);
    const double d = f.n[0] * n[0] + f.n[1] * n[1];
    if (f.len >= minLen && d > bd) { bd = d; best = f; }
  }
  return best;
}
// :46
inline void flat(MeshBuilder& q, const Poly& poly, double y, const Rgb& col) { RoofSpec s; s.shape = "flat"; s.y = y; s.height = 0; s.colour = col; buildRoof(q, toPts(ccw(poly)), s); }
// :47 a balustrade along s0..s1 of a face
inline void balustrade(MeshBuilder& q, const HFace& f, double s0, double s1, double y, double d, double h = 1.0) {
  ledge(q, f, s0, s1, y, y + 0.15, d + 0.25, STONE_L);
  rect(q, f, s0, s1, y + 0.15, y + h - 0.15, d, STONE_D);
  for (double s = s0 + 0.3; s < s1; s += 0.6) rect(q, f, s - 0.09, s + 0.09, y + 0.15, y + h - 0.15, d + 0.06, STONE_L);
  ledge(q, f, s0, s1, y + h - 0.15, y + h, d + 0.3, STONE_L);
}
// :54 an iron railing along a face line at d
inline void railing(MeshBuilder& q, const HFace& f, double s0, double s1, double y, double d, double h, double plinth = 0.5) {
  obox(q, f, s0, s1, y, y + plinth, d - 0.2, d + 0.2, STONE_D);
  for (double s = s0 + 0.12; s < s1; s += 0.24) {
    rect(q, f, s - 0.025, s + 0.025, y + plinth, y + h, d + 0.03, IRON);
    rect(q, f, s + 0.025, s - 0.025, y + plinth, y + h, d - 0.03, IRON);
  }
  for (const double yy : {y + plinth + 0.15, y + h - 0.12}) obox(q, f, s0, s1, yy, yy + 0.06, d - 0.04, d + 0.04, IRON);
}

constexpr double PAIVA_FLOOR = 0.3, PAIVA_EAVE = 13.6, PAIVA_TOP = 19.6, PAIVA_GROUND = 5.6, PAIVA_HOUSE_FROM = 20.2, PAIVA_HOUSE_TO = 48.4;
constexpr double PAIVA_DEP_EAVE = 9.4, PAIVA_DEP_TOP = 11.2, PAIVA_DEP_DEPTH = 12.1, PAIVA_END_FRAC = 0.21, PAIVA_AVANT_OUT = 0.55, PAIVA_RAIL_H = 2.4;
inline const Rgb PAIVA_DECK = hex("#5d636c");
inline const Poly PAIVA_OUTER = {{-18.8, -18.8}, {-0.2, -28.1}, {8.6, -9.6}, {19.6, 13.2}, {16.3, 14.9}, {21.3, 25.8}, {16.2, 28.2}, {5.9, 33.2}, {-8.8, 2.4}, {-11.2, -2.7}, {-18.1, -17.3}};
inline const Poly PAIVA_COURT = {{-9.1, -10.3}, {1.3, -15.3}, {4.7, -7.8}, {-5.6, -2.8}};
inline const P PAIVA_B = {-0.2, -28.1}, PAIVA_AX = {0.447, 0.894}, PAIVA_T = {0.894, -0.447};

// :86
inline void paivaFront(MeshBuilder& q, const HFace& f) {
  const double L = f.len, E = L * PAIVA_END_FRAC, G = PAIVA_GROUND, e = PAIVA_EAVE;
  const double a0 = E, a1 = L - E, ab = (a1 - a0) / 3, d = PAIVA_AVANT_OUT;
  const double sp = G * 0.6, tp = G * 0.86;
  obox(q, f, a0, a1, 0, e, 0, d, STONE_L);
  for (double y = 0.6; y < G; y += 0.6) rect(q, f, 0, L, y - 0.03, y + 0.03, 0.05, STONE_D);
  for (double y = 0.6; y < G; y += 0.6) rect(q, f, a0, a1, y - 0.03, y + 0.03, d + 0.05, STONE_D);
  ledge(q, f, 0, L, G, G + 0.4, 0.3, STONE_L);
  ledge(q, f, a0, a1, G, G + 0.4, d + 0.3, STONE_L);
  for (int i = 0; i < 3; i++) {
    const double s = a0 + (i + 0.5) * ab;
    arch(q, f, s, ab * 0.72, 0.2, sp, tp, d + 0.04, STONE_D);
    arch(q, f, s, ab * 0.58, 0.3, sp, tp - 0.25, d + 0.08, GLASS);
    rect(q, f, s - 0.28, s + 0.28, tp - 0.3, tp + 0.3, d + 0.1, STONE_L);
  }
  for (const double s : {E / 2, L - E / 2}) {
    arch(q, f, s, E * 0.6, 0.2, sp, tp - 0.2, 0.04, STONE_D);
    arch(q, f, s, E * 0.47, 0.3, sp, tp - 0.45, 0.08, GLASS);
  }
  obox(q, f, a0 - 0.2, a1 + 0.2, G + 0.2, G + 0.45, d, d + 1.0, STONE_L);
  balustrade(q, f, a0 - 0.2, a1 + 0.2, G + 0.45, d + 0.9, 1.0);
  const double y0 = G + 0.8, y1 = e - 2.0;
  for (int i = 0; i < 3; i++) {
    const double s = a0 + (i + 0.5) * ab;
    sqWin(q, f, s, y0, y1, std::min(1.9, ab * 0.5), d);
    if (i != 1) gable(q, f, s - 1.3, s + 1.3, y1 + 0.4, 0.7, d + 0.2, STONE_L);
    else arch(q, f, s, 2.4, y1 + 0.35, y1 + 0.35, y1 + 1.0, d + 0.15, STONE_L);
  }
  for (const double c : {E / 2, L - E / 2}) for (const double k : {-0.27, 0.27}) archWin(q, f, c + k * E, y0, y1 - 0.6, y1 + 0.2, E * 0.22, 0);
  for (const double s : {0.3, E - 0.3, L - E + 0.3, L - 0.3}) obox(q, f, s - 0.3, s + 0.3, G + 0.4, e - 0.6, 0, 0.18, STONE_L);
  for (const double s : {a0 + 0.35, a0 + ab, a1 - ab, a1 - 0.35}) obox(q, f, s - 0.28, s + 0.28, G + 0.4, e - 0.6, d, d + 0.18, STONE_L);
  rect(q, f, 0, L, e - 1.2, e - 0.6, 0.06, STONE_D);
  ledge(q, f, 0, L, e - 0.6, e, 0.55, STONE_L);
  ledge(q, f, a0, a1, e - 0.6, e, d + 0.55, STONE_L);
  balustrade(q, f, 0, a0, e, 0.3);
  balustrade(q, f, a1, L, e, 0.3);
  balustrade(q, f, a0, a1, e, d + 0.3);
  const double dd0 = -2.0, dd1 = -0.45;
  obox(q, f, L / 2 - 1.3, L / 2 + 1.3, e + 0.6, e + 3.8, dd0, dd1, STONE_L);
  sqWin(q, f, L / 2, e + 1.1, e + 3.2, 1.2, dd1);
  gable(q, f, L / 2 - 1.55, L / 2 + 1.55, e + 3.9, 1.1, dd1 + 0.1, STONE_L);
  for (const double s : {a0 + ab / 2, a1 - ab / 2}) {
    obox(q, f, s - 1.0, s + 1.0, e + 0.8, e + 2.9, dd0, dd1, STONE_L);
    const double c = e + 1.85;
    rect(q, f, s - 0.5, s + 0.5, c - 0.5, c + 0.5, dd1 + 0.05, GLASS);
    arch(q, f, s, 2.0, e + 2.9, e + 2.9, e + 3.7, dd1 + 0.02, STONE_L);
  }
}

constexpr double LAMBERT_EAVE = 14.2, LAMBERT_ROOF = 5.6, GAL_EAVE = 14.0, GAL_TOP = 20.4, GAL_T0 = 8.4, GAL_T1 = 24.6, GAL_N0 = 4.13, GAL_N1 = 13.85;
constexpr int BOW_SEGS = 10;
constexpr double TERRACE_H = 3.0, LAMBERT_BAY = 3.6, STATUE_H = 1.7;
inline const Poly LAMBERT_OUTER = {{-29, -5.5}, {-18.4, -11.4}, {-17.9, -10.6}, {-16.2, -11.5}, {-1.5, -20.4}, {9.3, -0.5}, {23.5, -8.5}, {26.1, -8.9}, {28.6, -7.2}, {27.8, -3.8}, {29.5, 1.4}, {25, 1.8}, {17.7, 5.8}, {16.8, 4.1}, {12.7, 6.3}, {13.3, 8.4}, {-9.9, 21.4}, {-7.2, 26.3}, {-9.9, 28.4}, {-15.4, 17.4}, {-22.3, 6.7}, {-23.4, 7.3}, {-24, 6.3}, {-22.9, 5.6}};
inline const Poly LAMBERT_COURT = {{-19.7, -2.2}, {-13.1, 9.8}, {-10.9, 11.3}, {-7.7, 10.8}, {0.2, 5.2}, {0.3, 2.4}, {-6.5, -9.6}};
inline const Poly LAMBERT_GARDEN = {{-1.5, -20.4}, {25.0, -34.0}, {29.5, -28.0}, {29.0, -10.0}, {23.5, -8.5}, {9.3, -0.5}};
inline const P GT = {0.871, -0.491}, GN = {0.491, 0.871};
inline P tn(double t, double n) { return P{t * GT[0] + n * GN[0], t * GT[1] + n * GN[1]}; }
constexpr double PORTAL_AT = 12.6;

// :189
inline void statue(MeshBuilder& q, double x, double z, double y) {
  block(q, x - 0.35, x + 0.35, z - 0.35, z + 0.35, y, y + 0.6, STONE_L);
  geo::prism(q, x, z, y + 0.6, y + 0.6 + STATUE_H, 0.24, 6, STONE, 0, 0.16);
  geo::prism(q, x, z, y + 0.6 + STATUE_H, y + 0.85 + STATUE_H, 0.15, 6, STONE);
}
}  // namespace lmt18_hotels2_ts

// hotels-2.ts:136
inline void hotelPaiva(MeshBuilder& out, const Fit&) {
  using namespace lmt18_hotels2_ts;
  using hotel_kit_ts::P;
  auto back = [&](const P& p) { return (p[0] - PAIVA_B[0]) * PAIVA_AX[0] + (p[1] - PAIVA_B[1]) * PAIVA_AX[1]; };
  auto along = [&](const P& p) { return (p[0] - PAIVA_B[0]) * PAIVA_T[0] + (p[1] - PAIVA_B[1]) * PAIVA_T[1]; };
  std::vector<double> cu; for (const P& p : PAIVA_COURT) cu.push_back(along(p));
  const double cuMin = *std::min_element(cu.begin(), cu.end()), cuMax = *std::max_element(cu.begin(), cu.end());
  const Poly& out0 = PAIVA_OUTER;
  lifted(out, PAIVA_FLOOR, [&]() {
    const Poly house = clip(clip(out0, [&](const P& p) { return PAIVA_HOUSE_FROM - back(p); }), [&](const P& p) { return back(p) - PAIVA_HOUSE_TO; });
    mass(out, house, PAIVA_EAVE, PAIVA_TOP, MassOpts{2.0, 1.8, false});
    const std::optional<Ring> deck = safeInset(toPts(house), 3.8);
    if (deck) { RoofSpec s; s.shape = "flat"; s.y = PAIVA_TOP + 0.03; s.height = 0; s.colour = PAIVA_DECK; buildRoof(out, *deck, s); }
    const HFace ff = faceToward(house, PAIVA_AX, 10);
    paivaFront(out, ff);
    for (size_t i = 0; i < house.size(); i++) {
      const HFace f = faceOf(house, (int)i);
      if (f.n[0] * PAIVA_AX[0] + f.n[1] * PAIVA_AX[1] > 0.9) continue;
      WinOpts o; o.arched = 1;
      windowFace(out, f, PAIVA_EAVE, 3.6, {{0.8, PAIVA_GROUND - 0.7, 1.4}, {PAIVA_GROUND + 0.8, PAIVA_EAVE - 2.0, 1.5}, {PAIVA_EAVE - 1.6, PAIVA_EAVE - 0.9, 0.9}}, o);
    }
    for (const double k : {0.05, 0.95}) {
      const double s = ff.len * k;
      chimney(out, ff.o[0] + ff.t[0] * s - ff.n[0] * 2.6, ff.o[1] + ff.t[1] * s - ff.n[1] * 2.6, PAIVA_TOP, 2.8);
    }
    const Poly fc = clip(out0, [&](const P& p) { return PAIVA_HOUSE_TO - back(p); });
    if (fc.size() >= 3) {
      flat(out, fc, 0.04, hex("#bfb6a3"));
      const HFace rf = faceToward(fc, PAIVA_AX, 8);
      railing(out, rf, 0, rf.len, 0, -0.3, PAIVA_RAIL_H);
      for (const double s : {0.4, rf.len / 2 - 1.8, rf.len / 2 + 1.8, rf.len - 0.4}) {
        obox(out, rf, s - 0.45, s + 0.45, 0, PAIVA_RAIL_H + 0.6, -0.75, 0.15, STONE_L);
        obox(out, rf, s - 0.55, s + 0.55, PAIVA_RAIL_H + 0.6, PAIVA_RAIL_H + 0.85, -0.85, 0.25, STONE_D);
      }
    }
    const Poly dep = clip(out0, [&](const P& p) { return back(p) - PAIVA_DEP_DEPTH; });
    mass(out, dep, PAIVA_DEP_EAVE, PAIVA_DEP_TOP, MassOpts{1.2, 1.0, false});
    for (size_t i = 0; i < dep.size(); i++) windowFace(out, faceOf(dep, (int)i), PAIVA_DEP_EAVE, 3.4, {{0.7, 3.6, 1.2}, {4.8, 7.6, 1.2}});
    const Poly slab = clip(clip(out0, [&](const P& p) { return PAIVA_DEP_DEPTH - back(p); }), [&](const P& p) { return back(p) - PAIVA_HOUSE_FROM; });
    const std::vector<Poly> ws = {clip(slab, [&](const P& p) { return along(p) - cuMin; }), clip(slab, [&](const P& p) { return cuMax - along(p); })};
    for (const Poly& w : ws) {
      if (w.size() < 3) continue;
      mass(out, w, PAIVA_DEP_EAVE, PAIVA_DEP_EAVE, MassOpts{std::nullopt, std::nullopt, true});
      flat(out, w, PAIVA_DEP_EAVE, SLATE);
    }
  });
}

// hotels-2.ts:203
inline void hotelLambert(MeshBuilder& out, const Fit&) {
  using namespace lmt18_hotels2_ts;
  using hotel_kit_ts::P;
  const Poly house = clip(LAMBERT_OUTER, [&](const P& p) { return p[0] * GT[0] + p[1] * GT[1] - GAL_T0 - 0.1; });
  ringMass(out, house, {ccw(LAMBERT_COURT)}, LAMBERT_EAVE, LAMBERT_ROOF);
  const std::vector<Row> rows = storeyRows(LAMBERT_EAVE);
  { WinOpts o; o.arched = 0; for (size_t i = 0; i < house.size(); i++) windowFace(out, faceOf(house, (int)i), LAMBERT_EAVE, LAMBERT_BAY, rows, o); }
  { WinOpts o; o.arched = 1; for (size_t i = 0; i < LAMBERT_COURT.size(); i++) windowFace(out, faceOf(LAMBERT_COURT, (int)i), LAMBERT_EAVE, LAMBERT_BAY, rows, o); }
  const HFace st = faceOf(Poly{{-29, -5.5}, {-1.5, -20.4}}, 0); const double sc = PORTAL_AT;
  obox(out, st, sc - 3.2, sc + 3.2, 0, 7.4, -1.0, 0.35, STONE_L);
  for (double y = 0.5; y < 7; y += 0.6) rect(out, st, sc - 3.2, sc + 3.2, y - 0.03, y + 0.03, 0.37, STONE_D);
  arch(out, st, sc, 4.0, 0, 3.6, 5.6, 0.4, STONE_D);
  arch(out, st, sc, 3.5, 0, 3.6, 5.4, 0.45, hex("#2c3a33"));
  ledge(out, st, sc - 3.4, sc + 3.4, 7.4, 7.9, 0.6, STONE_L);
  gable(out, st, sc - 3.4, sc + 3.4, 7.9, 1.4, 0.6, STONE_L);
  const Poly& g = LAMBERT_GARDEN;   // :221
  for (const int i : {0, 1, 2}) {
    const HFace f = faceOf(g, i);
    rect(out, f, 0, f.len, 0, TERRACE_H, 0, hex("#c9bfa6"));
    ledge(out, f, 0, f.len, TERRACE_H - 0.1, TERRACE_H + 0.2, 0.15, STONE_L);
    railing(out, f, 0.3, f.len - 0.3, TERRACE_H + 0.2, -0.2, 2.0, 0.3);
  }
  flat(out, g, TERRACE_H, hex("#6e8a4e"));
  const Poly gal = {tn(GAL_T0, GAL_N0), tn(GAL_T1, GAL_N0), tn(GAL_T1, GAL_N1), tn(GAL_T0, GAL_N1)};   // :229
  mass(out, gal, GAL_EAVE, GAL_TOP, MassOpts{2.6, 2.0, false});
  const std::vector<Row> grows = {{TERRACE_H + 0.6, TERRACE_H + 3.6, 1.4}, {TERRACE_H + 4.6, GAL_EAVE - 2.6, 1.6}, {GAL_EAVE - 1.9, GAL_EAVE - 0.9, 1.0}};
  const HFace gf = faceOf(gal, 0);
  { WinOpts o; o.arched = 1; windowFace(out, gf, GAL_EAVE, LAMBERT_BAY, grows, o); }
  {
    const HFace& f = gf;
    for (double s = 0.3; s < f.len; s += LAMBERT_BAY) obox(out, f, s - 0.25, s + 0.25, TERRACE_H, GAL_EAVE - 0.5, 0, 0.16, STONE_L);
    balustrade(out, f, 0, f.len, GAL_EAVE, 0.3);
    for (double s = LAMBERT_BAY; s < f.len - 1; s += LAMBERT_BAY * 2) {
      const double x = f.o[0] + f.t[0] * s + f.n[0] * 0.3, z = f.o[1] + f.t[1] * s + f.n[1] * 0.3;
      statue(out, x, z, GAL_EAVE + 1.0);
    }
  }
  for (const double k : {0.3, 0.7}) { const P p = tn(GAL_T0 + (GAL_T1 - GAL_T0) * k, (GAL_N0 + GAL_N1) / 2); chimney(out, p[0], p[1], GAL_TOP, 2.4); }
  const double R = (GAL_N1 - GAL_N0) / 2, nc = (GAL_N0 + GAL_N1) / 2;   // :247
  Poly bow;
  for (int i = 0; i <= BOW_SEGS; i++) {
    const double a = -M_PI / 2 + M_PI * i / BOW_SEGS;
    bow.push_back(tn(GAL_T1 + jsCos(a) * R, nc + jsSin(a) * R));
  }
  const Poly bowRing = ccw(bow);
  for (size_t i = 0; i < bowRing.size(); i++) {
    const HFace f = faceOf(bowRing, (int)i);
    if (f.len > 2 * R - 0.1) continue;
    rect(out, f, 0, f.len, 0, GAL_EAVE, 0, STONE);
    rect(out, f, 0, f.len, 0, TERRACE_H, 0.05, STONE_D);
    const double s = f.len / 2;
    archWin(out, f, s, TERRACE_H + 0.6, TERRACE_H + 2.8, TERRACE_H + 3.5, 1.1, 0.02);
    sqWin(out, f, s, TERRACE_H + 4.6, GAL_EAVE - 2.6, 1.2, 0.02);
    sqWin(out, f, s, GAL_EAVE - 1.9, GAL_EAVE - 0.9, 0.8, 0.02);
    obox(out, f, s - 0.85, s + 0.85, TERRACE_H + 4.2, TERRACE_H + 4.45, 0, 0.9, STONE_L);
    obox(out, f, s - 0.85, s + 0.85, TERRACE_H + 4.45, TERRACE_H + 5.4, 0.85, 0.9, IRON);
    obox(out, f, -0.2, 0.2, TERRACE_H, GAL_EAVE - 0.5, 0, 0.16, STONE_L);
    ledge(out, f, 0, f.len, GAL_EAVE - 0.5, GAL_EAVE, 0.45, STONE_L);
    balustrade(out, f, 0, f.len, GAL_EAVE, 0.3);
    if (i % 2 == 0) statue(out, f.o[0] + f.n[0] * 0.3, f.o[1] + f.n[1] * 0.3, GAL_EAVE + 1.0);
  }
  flat(out, bowRing, GAL_EAVE, hex("#7b8088"));
}
}  // namespace geo
