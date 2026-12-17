// landmarks/paris/audit/saint-esprit.ts — saintEspritDaumesnil. `// saint-esprit.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_catholic_common.hpp"

namespace geo {
namespace saint_esprit_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
constexpr double PI = 3.141592653589793;
constexpr double AXIS = 36;   // saint-esprit.ts:21
constexpr double U_BACK = -38, U_CROSS0 = -19, U_CROSS1 = 8, U_FRONT = 20;
constexpr double V0 = -15, V1 = 18;
constexpr double CV0 = -11, CV1 = 14;
constexpr double H_AISLE = 15, H_CHOIR = 16.5, H_CROSS = 27, H_NARTHEX = 21.5;
constexpr double DOME_U = -5.5, DOME_V = 1.5, DOME_R = 13, DOME_DRUM = 2.0, DOME_CROWN = 37;
constexpr int DOME_N = 28, DRUM_WIN = 24;
constexpr double PORTAL_W = 9, PORTAL_H = 17;
constexpr double LINK_U1 = 33, LINK_V0 = 2, LINK_V1 = 12, H_LINK = 10;
constexpr double TOWER_AXIS = 55, TU = 38.4, TV = -6.1;
constexpr double T_W0 = 8.6, T_H0 = 42;
constexpr double T_W1 = 6.6, T_H1 = 48;
constexpr double T_W2 = 4.6, T_H2 = 53;
constexpr double SPIRE_R = 1.9, SPIRE_TOP = 62, CROSS_H = 3.5;
const std::vector<EN> OSM = {{21.4,37.1},{16.1,27.5},{18.1,26.5},{17.5,25.3},{20.5,23.7},{16.2,17.3},{13.8,16.2},{8.4,23.7},{6.1,26.4},{2.4,23.7},{-36.1,-3.4},{-29.3,-12.9},{-25.5,-18.3},{-21.3,-18.6},{-19.9,-20},{-32.4,-29.6},{-28.1,-35.1},{-22.4,-37.1},{-12.9,-29.8},{-3,-22.3},{6.8,-15.1},{16.5,-7.9},{27,-0.1},{18.8,11.1},{19.8,14.9},{24.4,21.7},{28.4,19.4},{29.1,20.5},{30.9,19.6},{36.1,28.9},{28.7,33},{21.4,37.1}};

// saint-esprit.ts:42 a surface of revolution about (uc, vc): profile [radius, height] bottom to top
inline void lathe(enframe::Tools& T, const ChurchKit& k, double uc, double vc, const std::vector<Pt2>& prof, int n, const Rgb& col) {
  for (size_t s = 0; s + 1 < prof.size(); s++) {
    const double r0 = prof[s][0], h0 = prof[s][1], r1 = prof[s + 1][0], h1 = prof[s + 1][1];
    const Rgb c = shade(col, s % 2 ? 1.03 : 0.97);
    for (int i = 0; i < n; i++) {
      const double a0 = (double(i) / n) * PI * 2, a1 = (double(i + 1) / n) * PI * 2, am = (a0 + a1) / 2;
      auto q = [&](double a, double r, double h) -> V3 { return k.P(uc + r * jsCos(a), vc + r * jsSin(a), h); };
      std::vector<V3> pts;
      if (r1 < 1e-6) pts = {q(a0, r0, h0), q(a1, r0, h0), q(am, 0, h1)};
      else pts = {q(a0, r0, h0), q(a1, r0, h0), q(a1, r1, h1), q(a0, r1, h1)};
      const double dh = std::max(h1 - h0, 0.02);
      const EN e = k.en(jsCos(am) * dh, jsSin(am) * dh);
      T.poly(pts, c, {e[0], e[1], r0 - r1});
    }
  }
}
}  // namespace saint_esprit_ts

// saint-esprit.ts:58
inline void saintEspritDaumesnil(MeshBuilder& out, const Fit& fit) {
  using namespace saint_esprit_ts;
  const enframe::Frame F = enframe::registerRing(OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // saint-esprit.ts:59
  const Rgb brick = hex("#a95a45"), brickDk = hex("#8e4a3a"), conc = hex("#8f8a80"), dome = hex("#7d9b8a"), roof = hex("#55504c"), glass = hex("#2f3a44"), door = hex("#3b2e26");   // saint-esprit.ts:60
  const ChurchKit k(AXIS, T, roof, brick, conc, 12, 0.6, 0.35);   // saint-esprit.ts:61
  auto solid = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& side, const Rgb& top, double mot) { k.solid(u0, u1, v0, v1, y0, y1, side, top, mot); };
  auto decal = [&](double u, double v, double nu, double nv, double off, const std::vector<Pt2>& pts, const Rgb& col) { k.decal(u, v, nu, nv, off, pts, col); };
  auto round = [&](double t, double y0, double w, double h) { return k.round(t, y0, w, h); };
  auto cornice = [&](double u0, double u1, double v0, double v1, double y, double h, double o) { k.cornice(u0, u1, v0, v1, y, h, o); };
  auto arch = [&](double u, double v, double nu, double nv, double t, double y0, double w, double h) {   // saint-esprit.ts:63
    decal(u, v, nu, nv, 0.05, round(t, y0 - 0.3, w + 0.8, h + 0.5), conc);
    decal(u, v, nu, nv, 0.1, round(t, y0, w, h), glass);
  };
  // the low body   // saint-esprit.ts:69
  solid(U_BACK, U_FRONT - 0.5, V0, V1, 0, H_AISLE, brick, roof, 3);
  cornice(U_BACK, U_FRONT - 0.5, V0, V1, H_AISLE, 0.5, 0.25);
  solid(U_BACK, U_CROSS0, CV0 + 1, CV1 - 1, H_AISLE - 0.5, H_CHOIR, brick, roof, 3);
  cornice(U_BACK, U_CROSS0, CV0 + 1, CV1 - 1, H_CHOIR, 0.5, 0.25);
  for (const std::array<double, 2>& vs : {std::array<double, 2>{V0, -1}, std::array<double, 2>{V1, 1}})
    for (double u = U_BACK + 4; u < U_FRONT - 3; u += 4.5) arch(u, vs[0], 0, vs[1], 0, 4, 2.2, 7.5);   // saint-esprit.ts:75
  for (double v = CV0 + 3; v < CV1 - 2; v += 4.5) arch(U_BACK, v, -1, 0, 0, 4, 2.2, 7.5);
  // the crossing block   // saint-esprit.ts:79
  solid(U_CROSS0, U_CROSS1, CV0, CV1, H_AISLE - 0.5, H_CROSS, brick, roof, 3);
  cornice(U_CROSS0, U_CROSS1, CV0, CV1, H_CROSS, 0.7, 0.4);
  const double cu = (U_CROSS0 + U_CROSS1) / 2, cv = (CV0 + CV1) / 2;
  arch(cu, CV0, 0, -1, 0, H_AISLE + 1.2, 14, 9.5);
  arch(cu, CV1, 0, 1, 0, H_AISLE + 1.2, 14, 9.5);
  arch(U_CROSS0, cv, -1, 0, 0, H_CHOIR + 1, 13, 8.5);
  for (const double u : {U_CROSS0, U_CROSS1}) for (const double v : {CV0, CV1}) solid(u - 1.2, u + 1.2, v - 1.2, v + 1.2, 0, H_CROSS + 1.2, brickDk, conc, 2);   // saint-esprit.ts:86
  // the dome   // saint-esprit.ts:88
  const double dTop = H_CROSS + DOME_DRUM;
  lathe(T, k, DOME_U, DOME_V, {{DOME_R, H_CROSS - 0.5}, {DOME_R, dTop}}, DOME_N, brickDk);
  for (int i = 0; i < DRUM_WIN; i++) {
    const double a = (double(i) / DRUM_WIN) * PI * 2, nu = jsCos(a), nv = jsSin(a);
    decal(DOME_U + nu * DOME_R, DOME_V + nv * DOME_R, nu, nv, 0.08, round(0, H_CROSS + 0.25, 0.9, 1.5), glass);
  }
  const double rise = DOME_CROWN - dTop, RS = (DOME_R * DOME_R + rise * rise) / (2 * rise);   // saint-esprit.ts:94
  std::vector<Pt2> prof;
  for (int i = 0; i <= 6; i++) { const double r = DOME_R * (1 - double(i) / 6); prof.push_back({r, dTop + std::sqrt(RS * RS - r * r) - (RS - rise)}); }
  std::vector<Pt2> full = {{DOME_R + 0.4, dTop}}; full.insert(full.end(), prof.begin(), prof.end());
  lathe(T, k, DOME_U, DOME_V, full, DOME_N, dome);
  lathe(T, k, DOME_U, DOME_V, {{0.25, DOME_CROWN - 0.05}, {0.25, DOME_CROWN + 1.6}, {0, DOME_CROWN + 1.7}}, 6, conc);
  solid(DOME_U - 0.08, DOME_U + 0.08, DOME_V - 0.6, DOME_V + 0.6, DOME_CROWN + 1.1, DOME_CROWN + 1.3, conc, conc, 0);
  // the narthex   // saint-esprit.ts:101
  solid(U_CROSS1, U_FRONT, CV0 - 1, CV1 + 1, H_AISLE - 0.5, H_NARTHEX, brick, roof, 3);
  cornice(U_CROSS1, U_FRONT, CV0 - 1, CV1 + 1, H_NARTHEX, 0.6, 0.3);
  decal(U_FRONT, cv, 1, 0, 0.05, round(0, 0, PORTAL_W + 2, PORTAL_H + 1), conc);
  decal(U_FRONT, cv, 1, 0, 0.1, round(0, 0.3, PORTAL_W, PORTAL_H), glass);
  decal(U_FRONT, cv, 1, 0, 0.14, round(0, 0, PORTAL_W * 0.45, PORTAL_H * 0.42), door);
  for (const double t : {-PORTAL_W / 2, -PORTAL_W / 6, PORTAL_W / 6, PORTAL_W / 2}) solid(U_FRONT, U_FRONT + 0.8, cv + t - 0.35, cv + t + 0.35, 0, PORTAL_H - PORTAL_W / 2, conc, conc, 0);
  solid(U_FRONT - 0.1, U_FRONT + 2.2, cv - PORTAL_W / 2 - 1.5, cv + PORTAL_W / 2 + 1.5, 0, 0.5, conc, conc, 0);
  for (const int s : {-1, 1}) arch(U_FRONT, cv + s * (PORTAL_W / 2 + 5), 1, 0, 0, 3, 2.2, 6);   // saint-esprit.ts:110
  // a low brick link to the tower   // saint-esprit.ts:112
  solid(U_FRONT - 0.5, LINK_U1, LINK_V0, LINK_V1, 0, H_LINK, brick, roof, 3);
  cornice(U_FRONT - 0.5, LINK_U1, LINK_V0, LINK_V1, H_LINK, 0.4, 0.2);
  // the bell tower   // saint-esprit.ts:116
  const ChurchKit t(TOWER_AXIS, T, roof, brick, conc, 12);
  auto box = [&](double w, double y0, double y1, const Rgb& col) { t.solid(TU - w / 2, TU + w / 2, TV - w / 2, TV + w / 2, y0, y1, col, conc, 3); };
  box(T_W0, 0, T_H0, brick);
  t.cornice(TU - T_W0 / 2, TU + T_W0 / 2, TV - T_W0 / 2, TV + T_W0 / 2, T_H0, 0.6, 0.3);
  box(T_W1, T_H0, T_H1, brick);
  t.cornice(TU - T_W1 / 2, TU + T_W1 / 2, TV - T_W1 / 2, TV + T_W1 / 2, T_H1, 0.5, 0.25);
  box(T_W2, T_H1, T_H2, brickDk);
  for (const std::array<double, 2>& nn : {std::array<double, 2>{1, 0}, std::array<double, 2>{-1, 0}, std::array<double, 2>{0, 1}, std::array<double, 2>{0, -1}}) {   // saint-esprit.ts:123
    const double nu = nn[0], nv = nn[1];
    const double fu = TU + nu * T_W0 / 2, fv = TV + nv * T_W0 / 2;
    for (const double s : {-1.9, 0.0, 1.9}) t.decal(fu, fv, nu, nv, 0.06, t.round(s, T_H0 - 13, 1.1, 11), shade(glass, 1.2));
    for (const double s : {-1.9, 0.0, 1.9}) t.decal(fu, fv, nu, nv, 0.06, {{s - 0.3, 6}, {s + 0.3, 6}, {s + 0.3, T_H0 - 16}, {s - 0.3, T_H0 - 16}}, brickDk);
    const double gu = TU + nu * T_W1 / 2, gv = TV + nv * T_W1 / 2;
    for (const double s : {-1.2, 1.2}) t.decal(gu, gv, nu, nv, 0.06, t.round(s, T_H0 + 1, 0.9, 4.2), glass);
    const double hu = TU + nu * T_W2 / 2, hv = TV + nv * T_W2 / 2;
    t.decal(hu, hv, nu, nv, 0.06, t.round(0, T_H1 + 1, 1.4, 3.4), glass);
  }
  t.decal(TU + T_W0 / 2, TV, 1, 0, 0.06, t.round(0, 0, 3.2, 5.5), conc);   // saint-esprit.ts:134
  t.decal(TU + T_W0 / 2, TV, 1, 0, 0.1, t.round(0, 0, 2.4, 5), door);
  lathe(T, t, TU, TV, {{SPIRE_R * 1.3, T_H2}, {SPIRE_R, T_H2 + 1}, {0, SPIRE_TOP}}, 8, conc);
  t.solid(TU - 0.1, TU + 0.1, TV - 0.1, TV + 0.1, SPIRE_TOP - 0.3, SPIRE_TOP + CROSS_H, conc, conc, 0);
  t.solid(TU - 0.1, TU + 0.1, TV - 0.9, TV + 0.9, SPIRE_TOP + CROSS_H * 0.6, SPIRE_TOP + CROSS_H * 0.6 + 0.25, conc, conc, 0);
}
}  // namespace geo
