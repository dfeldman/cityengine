// landmarks/paris/audit/saint-philippe-du-roule.ts — saintPhilippeDuRoule. `// saint-philippe-du-roule.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "paris_catholic_common.hpp"

namespace geo {
namespace saint_philippe_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
constexpr double PI = 3.141592653589793;
constexpr double AXIS_DEG = 65;   // saint-philippe-du-roule.ts:18
constexpr double U_F = 4.6, U_APSE = 59;
constexpr double AISLE_V = 13.5, AISLE_H = 11, PARAPET = 0.9;
constexpr double NAVE_V = 6.9, NAVE_EAVE = 19.2, NAVE_RIDGE = 22.4;
constexpr double BAY = 4.2;
constexpr double COL_R = 0.62, COL_H = 8.6, COL_PITCH = 3.9, COL_U = 1.1;
constexpr int COL_N = 4;
constexpr double ENTAB = 1.7, PED_RISE = 2.5, PORT_V = 8.0;
constexpr int STEPS = 5;
inline std::vector<EN> makeRing() {   // :29
  const std::vector<EN> raw = {{-1582.8, 1440.9}, {-1585.6, 1435.3}, {-1584.6, 1434.8}, {-1594.8, 1413.8}, {-1595.0, 1414.0}, {-1599.1, 1406.0}, {-1574.9, 1393.8}, {-1573.9, 1395.8}, {-1570.8, 1401.8}, {-1571.1, 1402.0}, {-1560.8, 1422.8}, {-1559.4, 1422.1}, {-1557.8, 1425.3}, {-1555.9, 1429.0}, {-1556.4, 1429.2}, {-1546.3, 1449.3}, {-1552.2, 1452.2}, {-1551.0, 1454.7}, {-1554.3, 1456.3}, {-1554.2, 1457.0}, {-1554.4, 1458.2}, {-1554.6, 1458.8}, {-1555.2, 1459.7}, {-1555.7, 1460.2}, {-1556.5, 1460.8}, {-1557.2, 1461.1}, {-1558.4, 1461.3}, {-1559.5, 1461.2}, {-1560.6, 1460.7}, {-1561.1, 1460.4}, {-1561.6, 1460.0}, {-1564.9, 1461.7}, {-1566.2, 1459.2}, {-1571.7, 1461.9}, {-1574.9, 1455.6}};
  std::vector<EN> r;
  for (const EN& p : raw) r.push_back({p[0] + 1587, p[1] - 1400});
  return r;
}
}  // namespace saint_philippe_ts

// saint-philippe-du-roule.ts:34
inline void saintPhilippeDuRoule(MeshBuilder& out, const Fit& fit) {
  using namespace saint_philippe_ts;
  const double A = (AXIS_DEG * PI) / 180;   // :32
  const enframe::Frame F = enframe::registerRing(makeRing(), fit);
  enframe::Tools T = enframe::tools(out, F);   // :35
  const Rgb stone = hex("#cfc3a4"), trim = hex("#dbd0b4"), roofC = hex("#6b7077"), lead = hex("#767b80"), glass = hex("#343c4c"), door = hex("#4a3f36");   // :36
  const ChurchKit kit(AXIS_DEG, T, roofC, stone, trim, 16, 0.6, 0.35);   // :37
  auto en = [&](double u, double v) { return kit.en(u, v); };
  auto P = [&](double u, double v, double h) { return kit.P(u, v, h); };
  auto solid = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& side, const std::optional<Rgb>& top, double mot) { kit.solid(u0, u1, v0, v1, y0, y1, side, top, mot); };
  auto decal = [&](double u, double v, double nu, double nv, double off, const std::vector<Pt2>& pts, const Rgb& col) { kit.decal(u, v, nu, nv, off, pts, col); };
  auto arch = [&](double t, double y0, double w, double h) { return kit.round(t, y0, w, h); };
  auto cornice = [&](double u0, double u1, double v0, double v1, double y, double h, double o) { kit.cornice(u0, u1, v0, v1, y, h, o); };
  auto win = [&](double u, double v, double nu, double nv, double t, double y0, double w, double h) {   // :38
    decal(u, v, nu, nv, 0.04, arch(t, y0 - 0.15, w + 0.6, h + 0.3), trim);
    decal(u, v, nu, nv, 0.09, arch(t, y0, w, h), glass);
  };
  // aisles   // :43
  solid(U_F, U_APSE, -AISLE_V, AISLE_V, 0, AISLE_H, stone, lead, 3);
  cornice(U_F, U_APSE, -AISLE_V, AISLE_V, AISLE_H, 0.7, 0.4);
  for (const int s : {-1, 1}) solid(U_F - 0.4, U_APSE + 0.4, s > 0 ? AISLE_V - 0.5 : -AISLE_V - 0.1, s > 0 ? AISLE_V + 0.1 : -AISLE_V + 0.5, AISLE_H, AISLE_H + PARAPET, trim, trim, 0);
  const double nb = jsRound((U_APSE - U_F - 2) / BAY), u0 = U_F + 1;   // :46
  for (int i = 0; i < nb; i++) {
    const double u = u0 + (i + 0.5) * ((U_APSE - U_F - 2) / nb);
    for (const int s : {-1, 1}) {
      win(u, s * AISLE_V, 0, s, 0, 3.4, 2.2, 5.6);
      decal(u, s * AISLE_V, 0, s, 0.03, {{-1.5, 1.2}, {1.5, 1.2}, {1.5, 1.45}, {-1.5, 1.45}}, shade(stone, 0.9));
    }
  }
  for (int i = 0; i <= nb; i++) {   // :53
    const double u = u0 + i * ((U_APSE - U_F - 2) / nb);
    for (const int s : {-1, 1}) solid(u - 0.3, u + 0.3, s > 0 ? AISLE_V : -AISLE_V - 0.12, s > 0 ? AISLE_V + 0.12 : -AISLE_V, 0, AISLE_H, shade(stone, 0.98), std::nullopt, 0);
  }
  solid(U_F - 0.1, U_APSE + 0.1, -AISLE_V - 0.18, AISLE_V + 0.18, 0, 1.2, shade(stone, 0.9), shade(stone, 0.9), 2);   // :58
  // nave   // :60
  solid(U_F, U_APSE, -NAVE_V, NAVE_V, AISLE_H, NAVE_EAVE, stone, std::nullopt, 3);
  cornice(U_F, U_APSE, -NAVE_V, NAVE_V, NAVE_EAVE, 0.8, 0.45);
  kit.ridge('u', U_F, U_APSE, 0, NAVE_V + 0.4, NAVE_EAVE, NAVE_RIDGE, 0.5);
  const double nn = jsRound((U_APSE - U_F - 2) / BAY);
  for (int i = 0; i < nn; i++) {
    const double u = u0 + (i + 0.5) * ((U_APSE - U_F - 2) / nn);
    for (const int s : {-1, 1}) win(u, s * NAVE_V, 0, s, 0, 13.4, 2.0, 4.8);
  }
  // apse   // :69
  const int arcN = 14; const double cr = NAVE_V;
  std::vector<EN> apse, ring2;
  for (int i = 0; i <= arcN; i++) { const double a = -PI / 2 + (double(i) / arcN) * PI; apse.push_back(en(U_APSE + cr * jsCos(a), cr * jsSin(a))); }
  for (int i = 0; i <= arcN; i++) { const double a = -PI / 2 + (double(i) / arcN) * PI; ring2.push_back(en(U_APSE + (cr + 0.4) * jsCos(a), (cr + 0.4) * jsSin(a))); }
  { std::vector<EN> p = apse; p.push_back(en(U_APSE, cr)); p.push_back(en(U_APSE, -cr)); T.prism(p, 0, AISLE_H + 5.5, stone, std::nullopt, 3); }
  { std::vector<EN> p = ring2; p.push_back(en(U_APSE, cr + 0.4)); p.push_back(en(U_APSE, -cr - 0.4)); T.prism(p, NAVE_EAVE - 0.8 - 2.2, NAVE_EAVE - 2.2, trim, std::nullopt, 0); }
  { std::vector<EN> p = apse; p.push_back(en(U_APSE, cr)); p.push_back(en(U_APSE, -cr)); T.prism(p, AISLE_H + 5.5, NAVE_EAVE - 3, stone, std::nullopt, 3); }
  for (int i = 0; i < arcN; i++) {   // :75
    const double a0 = -PI / 2 + (double(i) / arcN) * PI, a1 = -PI / 2 + (double(i + 1) / arcN) * PI, R = cr + 0.4;
    const EN e = en(jsCos((a0 + a1) / 2), jsSin((a0 + a1) / 2));
    T.poly({P(U_APSE + R * jsCos(a0), R * jsSin(a0), NAVE_EAVE - 3), P(U_APSE + R * jsCos(a1), R * jsSin(a1), NAVE_EAVE - 3), P(U_APSE, 0, NAVE_EAVE + 1.6)}, roofC, {e[0], e[1], 0.8});
  }
  for (const int kk : {-1, 0, 1}) {   // :78
    const double a = kk * 0.8, u = U_APSE + cr * jsCos(a), v = cr * jsSin(a), nu = jsCos(a), nv = jsSin(a);
    std::vector<V3> q;
    for (const Pt2& ty : arch(0, 5, 1.9, 6)) q.push_back(P(u - nv * ty[0] + nu * 0.05, v + nu * ty[0] + nv * 0.05, ty[1]));
    const EN e = en(nu, nv);
    T.poly(q, glass, {e[0], e[1], 0});
  }
  // west front   // :83
  const double WU = U_F;
  decal(WU, 0, -1, 0, 0.03, {{-AISLE_V, 0}, {AISLE_V, 0}, {AISLE_V, 0.9}, {-AISLE_V, 0.9}}, shade(stone, 0.9));
  for (const std::array<double, 3>& twh : {std::array<double, 3>{0, 3.4, 6.4}, std::array<double, 3>{-6.6, 2.2, 4.6}, std::array<double, 3>{6.6, 2.2, 4.6}}) {
    const double t = twh[0], w = twh[1], h = twh[2];
    decal(WU, 0, -1, 0, 0.05, arch(t, 0, w + 0.7, h + 0.4), trim);
    decal(WU, 0, -1, 0, 0.1, arch(t, 0, w, h), door);
  }
  for (const double t : {-6.6, 0.0, 6.6}) {   // :89
    decal(WU, 0, -1, 0, 0.05, {{t - 1.1, 8.2}, {t + 1.1, 8.2}, {t + 1.1, 11.3}, {t - 1.1, 11.3}}, trim);
    decal(WU, 0, -1, 0, 0.1, {{t - 0.8, 8.5}, {t + 0.8, 8.5}, {t + 0.8, 11.0}, {t - 0.8, 11.0}}, glass);
  }
  win(WU, 0, -1, 0, -10.2, 2.2, 1.8, 5.6); win(WU, 0, -1, 0, 10.2, 2.2, 1.8, 5.6);
  decal(WU, 0, -1, 0, 0.05, {{-AISLE_V, AISLE_H - 0.5}, {AISLE_V, AISLE_H - 0.5}, {AISLE_V, AISLE_H}, {-AISLE_V, AISLE_H}}, trim);
  kit.gable('u', U_F, 0, NAVE_V + 0.4, NAVE_EAVE, NAVE_RIDGE, -1);
  decal(WU, 0, -1, 0, 0.06, arch(0, 14.3, 2.6, 3.6), shade(stone, 0.88));
  decal(WU, 0, -1, 0, 0.1, arch(0, 14.5, 1.9, 3.1), glass);
  // portico   // :100
  const double colU = COL_U, c0 = -((COL_N - 1) / 2.0) * COL_PITCH;
  for (int kk = 0; kk < STEPS; kk++) solid(-1.9 + kk * 0.5 + 0.4, U_F, -PORT_V - 1 + kk * 0.1, PORT_V + 1 - kk * 0.1, 0, 0.22 * (kk + 1) + 0.0, shade(stone, 0.95), shade(stone, 0.9), 0);
  const double base = 0.22 * STEPS;
  solid(-0.9, U_F, -PORT_V, PORT_V, 0, base + 0.15, shade(stone, 0.95), shade(stone, 0.92), 0);
  for (int i = 0; i < COL_N; i++) {   // :105
    const EN ee = en(colU, c0 + i * COL_PITCH); const P2 p = F.xz(ee[0], ee[1]);
    geo::prism(out, p.x, p.z, F.y0 + base, F.y0 + base + COL_H, COL_R, 14, shade(stone, 1.02), 0, COL_R * 0.88, true, 0);
    geo::prism(out, p.x, p.z, F.y0 + base + COL_H, F.y0 + base + COL_H + 0.3, COL_R * 1.15, 4, trim, 0, COL_R * 1.2, true, PI / 4 + A);
  }
  const double yE = base + COL_H + 0.3;
  solid(-0.2, U_F, -PORT_V, PORT_V, yE, yE + ENTAB, trim, trim, 0);
  for (int i = -6; i <= 6; i++) {   // :111
    const double t = i * 1.2;
    decal(-0.2, 0, -1, 0, 0.03, {{t - 0.18, yE + 0.8}, {t + 0.18, yE + 0.8}, {t + 0.18, yE + ENTAB - 0.05}, {t - 0.18, yE + ENTAB - 0.05}}, shade(stone, 0.75));
  }
  solid(-0.6, U_F, -PORT_V - 0.4, PORT_V + 0.4, yE + ENTAB, yE + ENTAB + 0.5, trim, trim, 0);
  const double yP = yE + ENTAB + 0.5;
  kit.ridge('u', -0.6, U_F, 0, PORT_V + 0.4, yP, yP + PED_RISE, 0.1);
  kit.gable('u', -0.6, 0, PORT_V + 0.4, yP, yP + PED_RISE, -1, shade(stone, 0.93));
  for (const int s : {-1, 1}) solid(-0.2, U_F, s * (PORT_V - 0.5) - 0.5, s * (PORT_V - 0.5) + 0.5, base, yE, shade(stone, 0.97), std::nullopt, 0);
  for (const int s : {-1, 1}) solid(U_F - 0.3, U_F + 0.5, s * AISLE_V - 0.5 + (s > 0 ? 0 : 0), s * AISLE_V + 0.5, 0, AISLE_H + PARAPET, shade(stone, 0.97), trim, 0);
}
}  // namespace geo
