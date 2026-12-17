// lmT31 (e): paris/catholic/saint-honore-eylau-nouvelle.ts. Line-by-line; `// file.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_catholic_common.hpp"

namespace geo {
namespace lmt31 {
namespace e_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;

namespace he {
constexpr double AXIS_DEG = 9.3;  // :15
constexpr double U_FRONT = -29.7, U_AISLE_END = 21, U_NAVE_END = 28.5, U_EAST = 30.8;
constexpr double AISLE_V = 13.4, NAVE_V = 5.4;
constexpr double AISLE_EAVE = 8.2, AISLE_HI = 10.6;
constexpr double CLERE_EAVE = 13.0, RIDGE_H = 15.4;
constexpr double FACADE_EAVE = 10.8, FACADE_APEX = 16.4;
constexpr double BELL_H = 21.0, BELL_PEAK = 22.6, BELL_V = 3.7;
constexpr double EAST_V0 = -10.2, EAST_V1 = 8.6, EAST_H = 8.6;
constexpr double DOORS[5] = {-10.8, -5.4, 0, 5.4, 10.8};
inline const std::vector<EN>& RING() {
  static const std::vector<EN> r = {{15.7, 16.1}, {0.6, 13.6}, {-15.1, 10.9}, {-31.0, 8.3}, {-30.0, 0.3}, {-28.2, -9.7}, {-26.9, -17.5}, {-26.4, -17.9}, {-11.2, -15.4}, {5.1, -12.8}, {21.0, -10.2}, {20.5, -7.2}, {24.1, -6.7}, {24.1, -4.3}, {27.0, -1.1}, {29.6, -0.6}, {30.9, 2.1}, {29.8, 8.6}, {27.2, 10.1}, {26.7, 12.8}, {25.9, 17.5}, {20.7, 16.9}};
  return r;
}
}  // namespace he

inline void saintHonoreEylauNouvelle(MeshBuilder& out, const Fit& fit) {  // :27
  using namespace he;
  const enframe::Frame F = enframe::registerRing(RING(), fit);
  enframe::Tools T = enframe::tools(out, F);
  const Rgb brick = hex("#c9964f"), stone = hex("#d9cfb4"), roofC = hex("#5a626d"), glass = hex("#2b3a66"), door = hex("#6a4020"), gold = hex("#e8c24e"), dark = hex("#2a2622");
  const ChurchKit k(AXIS_DEG, T, roofC, brick, stone, 12, 0.5, 0.25);
  const std::optional<Rgb> none;
  auto P = [&](double u, double v, double h) { return k.P(u, v, h); };
  auto hint = [&](double a, double b) { const EN e = k.en(a, b); return V3{e[0], e[1], 0}; };
  auto band = [&](double u0, double u1, double v0, double v1, double y, double h = 0.4, double o = 0.12) { k.solid(u0 - o, u1 + o, v0 - o, v1 + o, y, y + h, stone, std::optional<Rgb>(stone), 0); };
  auto S = [&](double u0, double u1, double v0, double v1, double y0, double y1) { k.solid(u0, u1, v0, v1, y0, y1, stone, std::optional<Rgb>(stone), 0); };

  for (const int s : {-1, 1}) {
    k.solid(U_FRONT, U_AISLE_END, s * NAVE_V, s * AISLE_V, 0, AISLE_EAVE, brick, none, 3);
    const EN e = k.en(0, s);
    T.poly({P(U_FRONT - 0.3, s * (AISLE_V + 0.35), AISLE_EAVE - 0.2), P(U_AISLE_END + 0.3, s * (AISLE_V + 0.35), AISLE_EAVE - 0.2), P(U_AISLE_END + 0.3, s * NAVE_V, AISLE_HI), P(U_FRONT - 0.3, s * NAVE_V, AISLE_HI)}, roofC, {e[0], e[1], 0.8});
    k.cornice(U_FRONT, U_AISLE_END, s > 0 ? AISLE_V - 0.1 : -AISLE_V, s > 0 ? AISLE_V : -AISLE_V + 0.1, AISLE_EAVE, 0.5, 0.2);
    band(U_FRONT, U_AISLE_END, s > 0 ? AISLE_V : -AISLE_V - 0.1, s > 0 ? AISLE_V + 0.1 : -AISLE_V, 3.0, 0.35, 0.1);
  }
  const int nb = 9;
  const double bl = (U_AISLE_END - U_FRONT) / nb;
  for (int i = 0; i <= nb; i++) for (const int s : {-1, 1}) S(U_FRONT + i * bl - 0.35, U_FRONT + i * bl + 0.35, s > 0 ? AISLE_V : -AISLE_V - 0.35, s > 0 ? AISLE_V + 0.35 : -AISLE_V, 0, AISLE_EAVE + 0.4);
  for (int i = 0; i < nb; i++) for (const int s : {-1, 1}) {
    const double u = U_FRONT + (i + 0.5) * bl;
    k.decal(u, s * AISLE_V, 0, s, 0.05, k.round(0, 3.6, 2.2, 3.8), stone); k.decal(u, s * AISLE_V, 0, s, 0.1, k.round(0, 3.7, 1.7, 3.5), glass);
  }

  k.solid(U_FRONT, U_NAVE_END, -NAVE_V, NAVE_V, AISLE_HI - 0.5, CLERE_EAVE, brick, none, 3);
  k.cornice(U_FRONT, U_NAVE_END, -NAVE_V, NAVE_V, CLERE_EAVE, 0.5, 0.25);
  k.ridge('u', U_FRONT, U_NAVE_END, 0, NAVE_V + 0.3, CLERE_EAVE, RIDGE_H);
  for (int i = 0; i < nb; i++) for (const int s : {-1, 1}) {
    const double u = U_FRONT + (i + 0.5) * bl;
    k.decal(u, s * NAVE_V, 0, s, 0.05, k.round(0, 10.8, 1.7, 2.1), stone); k.decal(u, s * NAVE_V, 0, s, 0.1, k.round(0, 10.9, 1.3, 1.9), glass);
  }
  k.gable('v', U_NAVE_END, 0, NAVE_V + 0.3, CLERE_EAVE, RIDGE_H, 1, brick);
  k.decal(U_NAVE_END, 0, 1, 0, 0.06, k.round(0, 7.5, 2.4, 5.2), glass);

  k.solid(U_AISLE_END, U_EAST, EAST_V0, EAST_V1, 0, EAST_H, brick, std::optional<Rgb>(roofC), 3);
  k.cornice(U_AISLE_END, U_EAST, EAST_V0, EAST_V1, EAST_H, 0.5, 0.2);
  for (int j = 0; j < 3; j++) k.decal(U_AISLE_END + 3 + j * 2.8, EAST_V0, 0, -1, 0.05, k.round(0, 3.4, 1.6, 3.2), glass);

  k.solid(U_FRONT - 0.3, U_FRONT + 0.5, -AISLE_V, AISLE_V, 0, FACADE_EAVE, brick, none, 3);
  k.gable('v', U_FRONT - 0.3, 0, AISLE_V, FACADE_EAVE, FACADE_APEX, -1, brick);
  for (const int s : {-1, 1}) T.poly({P(U_FRONT - 0.4, s * AISLE_V, FACADE_EAVE - 0.1), P(U_FRONT - 0.4, s * (AISLE_V - 0.4), FACADE_EAVE + 0.5), P(U_FRONT - 0.4, 0, FACADE_APEX + 0.4), P(U_FRONT - 0.4, 0, FACADE_APEX - 0.1)}, stone, hint(-1, 0));
  k.ridge('u', U_FRONT - 0.2, U_FRONT + 0.8, 0, AISLE_V, FACADE_EAVE - 0.1, FACADE_APEX);
  for (const double v : {-AISLE_V, -4.4, 4.4, AISLE_V}) S(U_FRONT - 0.6, U_FRONT + 0.4, v - 0.7, v + 0.7, 0, v == -4.4 || v == 4.4 ? FACADE_APEX - (FACADE_APEX - FACADE_EAVE) * 4.4 / AISLE_V + 0.2 : FACADE_EAVE + 0.5);
  for (const double v : {-4.4, 4.4}) S(U_FRONT - 0.7, U_FRONT + 0.5, v - 0.85, v + 0.85, FACADE_APEX - (FACADE_APEX - FACADE_EAVE) * 4.4 / AISLE_V + 0.2, FACADE_APEX - (FACADE_APEX - FACADE_EAVE) * 4.4 / AISLE_V + 0.7);
  for (const double y : {5.2, 9.1}) band(U_FRONT - 0.5, U_FRONT, -AISLE_V, AISLE_V, y, 0.45, 0.0);
  for (const double v : DOORS) {
    const double w = v == 0 ? 3.4 : 2.7, h = v == 0 ? 5.4 : 4.6;
    k.decal(U_FRONT, 0, -1, 0, 0.28, k.round(v, 0, w + 0.7, h + 0.35), stone); k.decal(U_FRONT, 0, -1, 0, 0.34, k.round(v, 0, w, h), door);
    k.decal(U_FRONT, 0, -1, 0, 0.4, k.round(v, h * 0.62, w * 0.8, h * 0.36), glass);
  }
  for (const double v : {-10.8, -8.6, -6.4, -3.0, -1.0, 1.0, 3.0, 6.4, 8.6, 10.8}) {
    k.decal(U_FRONT, 0, -1, 0, 0.3, k.round(v, 5.8, 1.9, 3.1), shade(stone, 0.95)); k.decal(U_FRONT, 0, -1, 0, 0.36, k.round(v, 5.95, 1.6, 2.8), gold);
    k.decal(U_FRONT, 0, -1, 0, 0.42, {{v - 0.28, 6.1}, {v + 0.28, 6.1}, {v + 0.22, 8.2}, {v - 0.22, 8.2}}, shade(hex("#4d6aa0"), 1));
  }
  auto win = [&](double v, double w, double y0, double h) {
    k.decal(U_FRONT, 0, -1, 0, 0.3, k.round(v, y0 - 0.3, w + 0.9, h + 0.55), stone); k.decal(U_FRONT, 0, -1, 0, 0.36, k.round(v, y0, w, h), glass);
    for (int j = 1; j < 6; j++) k.decal(U_FRONT, 0, -1, 0, 0.42, {{v - w / 2, y0 + (h - w / 2) * j / 6}, {v + w / 2, y0 + (h - w / 2) * j / 6}, {v + w / 2, y0 + (h - w / 2) * j / 6 + 0.1}, {v - w / 2, y0 + (h - w / 2) * j / 6 + 0.1}}, shade(glass, 1.5));
  };
  win(0, 3.4, 9.9, 6.0); win(-8.6, 2.7, 9.9, 3.7); win(8.6, 2.7, 9.9, 3.7);
  k.solid(U_FRONT - 0.1, U_FRONT + 1.0, -BELL_V, BELL_V, FACADE_APEX - 0.6, BELL_H, brick, none, 3);
  for (const double v : {-2.2, 0.0, 2.2}) { k.decal(U_FRONT - 0.1, 0, -1, 0, 0.06, k.round(v, 17.8, 1.5, 2.6), stone); k.decal(U_FRONT - 0.1, 0, -1, 0, 0.12, k.round(v, 17.9, 1.2, 2.4), dark); }
  T.poly({P(U_FRONT - 0.3, -BELL_V - 0.3, BELL_H), P(U_FRONT - 0.3, BELL_V + 0.3, BELL_H), P(U_FRONT - 0.3, 0, BELL_PEAK)}, stone, hint(-1, 0));
  T.poly({P(U_FRONT + 1.2, -BELL_V - 0.3, BELL_H), P(U_FRONT + 1.2, BELL_V + 0.3, BELL_H), P(U_FRONT + 1.2, 0, BELL_PEAK)}, stone, hint(1, 0));
  for (const int s : {-1, 1}) {
    const EN e = k.en(0, s);
    T.poly({P(U_FRONT - 0.3, s * (BELL_V + 0.3), BELL_H), P(U_FRONT + 1.2, s * (BELL_V + 0.3), BELL_H), P(U_FRONT + 1.2, 0, BELL_PEAK), P(U_FRONT - 0.3, 0, BELL_PEAK)}, stone, {e[0], e[1], 1});
  }
  S(U_FRONT + 0.1, U_FRONT + 0.6, -0.15, 0.15, BELL_PEAK, BELL_PEAK + 1.4);
  S(U_FRONT + 0.1, U_FRONT + 0.6, -0.6, 0.6, BELL_PEAK + 0.8, BELL_PEAK + 1.1);
}

}  // namespace e_ts
}  // namespace lmt31
}  // namespace geo
