// landmarks/paris/audit/saint-eugene-sainte-cecile.ts — saintEugeneSainteCecile. `// saint-eugene-sainte-cecile.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_catholic_common.hpp"

namespace geo {
namespace saint_eugene_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
constexpr double PI = 3.141592653589793;
constexpr double AXIS_DEG = 265.2;   // saint-eugene-sainte-cecile.ts:19
constexpr double HALF = 12.5, U_END = 48;
constexpr double NAVE_HALF = 7.0, NAVE_EAVE = 19.8, NAVE_RIDGE = 25.5;
constexpr double AISLE_EAVE = 11.0, AISLE_RIDGE = 15.6, BAY_PIER = 0.7;
constexpr int BAYS = 9;
constexpr double FACE_PEAK = 26.2, ROSE_Y = 16.2, ROSE_R = 2.6;
constexpr double ANNEX_V = 16.2, ANNEX_U0 = 6.5, ANNEX_U1 = 47.9, ANNEX_H = 8.5;
inline std::vector<EN> makeRing() {   // saint-eugene-sainte-cecile.ts:27
  const std::vector<EN> raw = {{1100.9, 1453.8}, {1125.7, 1451.7}, {1126.8, 1451.7}, {1126.3, 1446.1}, {1128.4, 1445.2}, {1127.1, 1421.2}, {1127.0, 1403.6}, {1122.2, 1403.7}, {1103.8, 1404.3}, {1099.7, 1405.7}, {1096.4, 1406.2}, {1096.3, 1411.5}, {1097.2, 1416.4}, {1097.7, 1421.4}, {1098.3, 1426.4}, {1099.1, 1436.3}, {1100.2, 1446.3}};
  std::vector<EN> r;
  for (const EN& p : raw) r.push_back({p[0] - 1112, p[1] - 1428});
  return r;
}
}  // namespace saint_eugene_ts

// saint-eugene-sainte-cecile.ts:29
inline void saintEugeneSainteCecile(MeshBuilder& out, const Fit& fit) {
  using namespace saint_eugene_ts;
  const enframe::Frame F = enframe::registerRing(makeRing(), fit);
  enframe::Tools T = enframe::tools(out, F);   // saint-eugene-sainte-cecile.ts:30
  const Rgb stone = hex("#d6c59c"), trim = hex("#e2d4b0"), roofC = hex("#575b64"), glass = hex("#2e3540"), door = hex("#7a2a2a");   // :31
  const ChurchKit kit(AXIS_DEG, T, roofC, stone, trim, 20, 0.5, 0.25);   // :32
  auto en = [&](double u, double v) { return kit.en(u, v); };
  auto P = [&](double u, double v, double h) { return kit.P(u, v, h); };
  auto solid = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& side, const std::optional<Rgb>& top, double mot) { kit.solid(u0, u1, v0, v1, y0, y1, side, top, mot); };
  auto decal = [&](double u, double v, double nu, double nv, double off, const std::vector<Pt2>& pts, const Rgb& col) { kit.decal(u, v, nu, nv, off, pts, col); };
  auto pointed = [&](double t, double y0, double w, double h) { return kit.pointed(t, y0, w, h); };
  auto disc = [&](double t, double y, double r) { return kit.disc(t, y, r); };
  const double FACE = -1;   // :33
  auto fd = [&](double off, const std::vector<Pt2>& pts, const Rgb& col) {   // :34
    std::vector<Pt2> q; for (const Pt2& p : pts) q.push_back({-p[0], p[1]});
    decal(0, 0, FACE, 0, off, q, col);
  };
  auto lancet = [&](double u, double v, double nv, double y0, double w, double h) {   // :35
    decal(u, v, 0, nv, 0.04, pointed(0, y0 - 0.15, w + 0.6, h + 0.3), trim);
    decal(u, v, 0, nv, 0.09, pointed(0, y0, w, h), glass);
  };
  // aisles and nave   // :40
  solid(0, U_END, -HALF, HALF, 0, AISLE_EAVE, stone, std::nullopt, 3);
  solid(-0.1, U_END + 0.1, -HALF - 0.12, HALF + 0.12, 0, 1.0, shade(stone, 0.9), shade(stone, 0.9), 2);
  const double bay = (U_END - 3) / BAYS, u0 = 1.5;
  for (int i = 0; i < BAYS; i++) {
    const double uc = u0 + (i + 0.5) * bay, half = bay / 2 - BAY_PIER / 2;
    for (const int s : {-1, 1}) {
      const double vE = s * HALF;
      kit.ridge('v', s * NAVE_HALF, vE, uc, half, AISLE_EAVE, AISLE_RIDGE, 0.15);
      kit.gable('v', vE, uc, half, AISLE_EAVE, AISLE_RIDGE, s, stone);
      lancet(uc, vE, s, 3.0, 1.9, 6.3);
      decal(uc, vE, 0, s, 0.06, {{-1.6, 1.0}, {1.6, 1.0}, {1.6, 1.3}, {-1.6, 1.3}}, shade(stone, 0.88));
    }
  }
  for (int i = 0; i <= BAYS; i++) for (const int s : {-1, 1}) {   // :54
    const double u = u0 + i * bay;
    solid(u - 0.4, u + 0.4, s > 0 ? HALF : -HALF - 0.45, s > 0 ? HALF + 0.45 : -HALF, 0, AISLE_EAVE + 0.4, shade(stone, 1.03), trim, 0);
  }
  solid(0, U_END, -NAVE_HALF, NAVE_HALF, AISLE_EAVE, NAVE_EAVE, stone, std::nullopt, 3);
  kit.cornice(0, U_END, -NAVE_HALF, NAVE_HALF, NAVE_EAVE, 0.5, 0.25);
  kit.ridge('u', 0, U_END, 0, NAVE_HALF + 0.25, NAVE_EAVE, NAVE_RIDGE, 0.3);
  for (int i = 0; i < BAYS; i++) {   // :60
    const double uc = u0 + (i + 0.5) * bay;
    for (const int s : {-1, 1}) lancet(uc, s * NAVE_HALF, s, AISLE_RIDGE + 0.3, 1.7, NAVE_EAVE - AISLE_RIDGE - 0.7);
  }
  kit.gable('u', U_END, 0, NAVE_HALF + 0.25, NAVE_EAVE, NAVE_RIDGE, 1, stone);
  // east annex   // :66
  solid(ANNEX_U0, ANNEX_U1, HALF - 0.1, ANNEX_V, 0, ANNEX_H, shade(stone, 0.96), shade(roofC, 1.1), 3);
  for (int i = 0; i < 6; i++) { const double u = ANNEX_U0 + 3 + i * ((ANNEX_U1 - ANNEX_U0 - 4) / 5); lancet(u, ANNEX_V, 1, 2.4, 1.3, 4.2); }
  // facade   // :70
  const double FV = HALF;
  solid(-0.5, 0.1, -FV, FV, 0, AISLE_EAVE - 1.5, shade(stone, 1.02), std::nullopt, 3);
  for (const int s : {-1, 1}) {
    T.poly({P(-0.5, s * FV, AISLE_EAVE - 1.5), P(-0.5, s * NAVE_HALF, AISLE_EAVE + 2.2), P(0.1, s * NAVE_HALF, AISLE_EAVE + 2.2), P(0.1, s * FV, AISLE_EAVE - 1.5)}, shade(stone, 0.8), {0, 0, 1});
    const double vc = s * (NAVE_HALF + FV) / 2;
    for (const double dv : {-1.1, 1.1}) { fd(0.62, pointed(vc + dv, 3.4, 1.0, 3.6), trim); fd(0.67, pointed(vc + dv, 3.55, 0.7, 3.3), glass); }
    fd(0.62, disc(vc, 8.0, 0.75), trim); fd(0.67, disc(vc, 8.0, 0.55), glass);
  }
  solid(-0.7, 0.2, -NAVE_HALF, NAVE_HALF, AISLE_EAVE - 1.5, NAVE_EAVE, stone, std::nullopt, 3);   // :79
  kit.gable('u', -0.7, 0, NAVE_HALF + 0.25, NAVE_EAVE, FACE_PEAK, -1, shade(stone, 1.02));
  solid(0.0, 0.8, -NAVE_HALF - 0.05, NAVE_HALF + 0.05, 0, 0.3, stone, stone, 0);
  fd(0.85, disc(0, ROSE_Y, ROSE_R + 0.45), trim); fd(0.9, disc(0, ROSE_Y, ROSE_R), glass);   // :83
  for (int kk = 0; kk < 8; kk++) { const double a = (double(kk) / 8) * PI * 2; fd(0.95, {{jsCos(a) * 0.15 - 0.06, ROSE_Y + jsSin(a) * 0.15}, {jsCos(a) * ROSE_R, ROSE_Y + jsSin(a) * ROSE_R}, {jsCos(a) * 0.15 + 0.06, ROSE_Y + jsSin(a) * 0.15}}, trim); }
  fd(0.8, pointed(0, 0, 5.4, 8.6), trim); fd(0.86, pointed(0, 0, 4.4, 7.8), door);   // :85
  fd(0.78, {{-3.0, 8.2}, {3.0, 8.2}, {0, 12.8}}, trim); fd(0.82, {{-2.2, 8.8}, {2.2, 8.8}, {0, 11.8}}, shade(stone, 0.93));
  for (const int s : {-1, 1}) fd(0.8, pointed(s * 5.2, 5.0, 1.4, 5.0), shade(stone, 0.86));
  for (const int s : {-1, 1}) { fd(0.8, pointed(s * 5.0, 9.8, 1.5, 4.4), trim); fd(0.86, pointed(s * 5.0, 9.95, 1.1, 4.1), glass); }
  for (const int s : {-1, 1}) for (const std::array<double, 2>& vh : {std::array<double, 2>{NAVE_HALF + 0.2, 23}, std::array<double, 2>{HALF - 0.2, 14.5}}) {   // :91
    const double v = vh[0], h = vh[1];
    const double w = 0.6;
    solid(-1.2, 0.2, s * v - w, s * v + w, 0, h, shade(stone, 1.03), trim, 0);
    const int n = 8; const double rr = 0.6;
    std::vector<EN> ring;
    for (int i = 0; i < n; i++) { const double a = (double(i) / n) * PI * 2 + PI / 8; ring.push_back({-0.5 + jsCos(a) * rr, s * v + jsSin(a) * rr}); }
    { std::vector<EN> pr; for (const EN& q : ring) pr.push_back(en(q[0], q[1])); T.prism(pr, h, h + 2.0, trim, std::nullopt, 0); }
    for (int i = 0; i < n; i++) { const EN& ab = ring[i]; const EN& cd = ring[(i + 1) % n]; const EN e = en(ab[0] + cd[0] + 1, ab[1] + cd[1]); T.poly({P(ab[0], ab[1], h + 2.0), P(cd[0], cd[1], h + 2.0), P(-0.5, s * v, h + 5.0)}, roofC, {e[0], e[1], 0.4}); }
  }
  solid(-0.75, -0.55, -0.1, 0.1, FACE_PEAK, FACE_PEAK + 2.2, trim, trim, 0);   // :100
  solid(-0.75, -0.55, -0.5, 0.5, FACE_PEAK + 1.3, FACE_PEAK + 1.6, trim, trim, 0);
}
}  // namespace geo
