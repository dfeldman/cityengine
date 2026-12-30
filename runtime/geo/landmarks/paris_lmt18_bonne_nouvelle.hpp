// landmarks/paris/audit/notre-dame-de-bonne-nouvelle.ts — notreDameDeBonneNouvelle. `// notre-dame-de-bonne-nouvelle.ts:N`.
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
namespace bonne_nouvelle_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
constexpr double PI = 3.141592653589793;
constexpr double AXIS_DEG = 267;   // :19
constexpr double HALF = 14.5, U_END = 38.5, U_F = 5.2;
constexpr double AISLE_H = 11.0, BASE_H = 3.8;
constexpr double NAVE_HALF = 8.3, NAVE_EAVE = 15.6, NAVE_RIDGE = 19.6;
constexpr double ANNEX_V = 28.4, ANNEX_H = 10.2;
constexpr double COL_PITCH = 4.5, COL_R = 0.78, COL_H = 8.6, COL_U = 2.4;
constexpr int COL_N = 4, STEPS = 4;
constexpr double ENTAB = 1.6, PED_RISE = 2.6, PORT_V = 8.6;
constexpr double TOWER_U = 40.3, TOWER_V = -13.7, TOWER_W = 2.4, TOWER_H = 22, BELL_H = 3.6;
inline std::vector<EN> makeRing() {   // :29
  const std::vector<EN> raw = {{1345.5, 995.1}, {1335.0, 991.3}, {1327.4, 989.5}, {1305.8, 984.6}, {1300.8, 982.9}, {1301.0, 988.2}, {1301.9, 1003.3}, {1302.9, 1025.9}, {1310.4, 1025.4}, {1323.0, 1024.7}, {1330.0, 1024.1}, {1331.6, 1023.7}, {1333.7, 1015.7}, {1334.7, 1014.0}, {1336.6, 1009.1}, {1340.4, 1009.9}, {1341.8, 1010.2}};
  std::vector<EN> r;
  for (const EN& p : raw) r.push_back({p[0] - 1320, p[1] - 1005});
  return r;
}
}  // namespace bonne_nouvelle_ts

// notre-dame-de-bonne-nouvelle.ts:34
inline void notreDameDeBonneNouvelle(MeshBuilder& out, const Fit& fit) {
  using namespace bonne_nouvelle_ts;
  const double A = (AXIS_DEG * PI) / 180;   // :32
  const enframe::Frame F = enframe::registerRing(makeRing(), fit);
  enframe::Tools T = enframe::tools(out, F);   // :35
  const Rgb stone = hex("#cdbd97"), trim = hex("#d9cba6"), base = hex("#b9a982"), roofC = hex("#5b5f66"), lead = hex("#7a8086"), glass = hex("#2f3641"), door = hex("#4a3b30");   // :36
  const ChurchKit kit(AXIS_DEG, T, roofC, stone, trim, 16, 0.6, 0.3);   // :37
  auto en = [&](double u, double v) { return kit.en(u, v); };
  auto P = [&](double u, double v, double h) { return kit.P(u, v, h); };
  auto solid = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& side, const std::optional<Rgb>& top, double mot) { kit.solid(u0, u1, v0, v1, y0, y1, side, top, mot); };
  auto decal = [&](double u, double v, double nu, double nv, double off, const std::vector<Pt2>& pts, const Rgb& col) { kit.decal(u, v, nu, nv, off, pts, col); };
  auto arch = [&](double t, double y0, double w, double h) { return kit.round(t, y0, w, h); };
  auto cornice = [&](double u0, double u1, double v0, double v1, double y, double h, double o) { kit.cornice(u0, u1, v0, v1, y, h, o); };
  auto win = [&](double u, double v, double nv, double y0, double w, double h) {   // :38
    decal(u, v, 0, nv, 0.04, arch(0, y0 - 0.12, w + 0.5, h + 0.25), trim);
    decal(u, v, 0, nv, 0.09, arch(0, y0, w, h), glass);
  };
  // aisles and rusticated base   // :43
  solid(U_F, U_END, -HALF, HALF, 0, AISLE_H, stone, lead, 3);
  solid(U_F - 0.1, U_END + 0.1, -HALF - 0.12, HALF + 0.12, 0, BASE_H, base, base, 2);
  for (double y = 0.9; y < BASE_H; y += 0.9) for (const int s : {-1, 1}) solid(U_F, U_END, s > 0 ? HALF + 0.12 : -HALF - 0.17, s > 0 ? HALF + 0.17 : -HALF - 0.12, y, y + 0.08, shade(base, 0.8), std::nullopt, 0);
  cornice(U_F, U_END, -HALF, HALF, AISLE_H, 0.8, 0.35);
  // nave   // :47
  solid(U_F, U_END, -NAVE_HALF, NAVE_HALF, AISLE_H, NAVE_EAVE, stone, std::nullopt, 3);
  cornice(U_F, U_END, -NAVE_HALF, NAVE_HALF, NAVE_EAVE, 0.7, 0.35);
  kit.ridge('u', U_F, U_END, 0, NAVE_HALF + 0.35, NAVE_EAVE, NAVE_RIDGE, 0.35);
  kit.gable('u', U_END, 0, NAVE_HALF + 0.35, NAVE_EAVE, NAVE_RIDGE, 1, stone);
  for (const int s : {-1, 1}) { const EN e = en(0, s); T.poly({P(U_F, s * HALF, AISLE_H), P(U_END, s * HALF, AISLE_H), P(U_END, s * NAVE_HALF, AISLE_H + 1.8), P(U_F, s * NAVE_HALF, AISLE_H + 1.8)}, lead, {e[0], e[1], 1}); }   // :53
  const int nb = 8; const double bay = (U_END - U_F - 2) / nb;   // :55
  for (int i = 0; i < nb; i++) {
    const double u = U_F + 1 + (i + 0.5) * bay;
    for (const int s : {-1, 1}) {
      win(u, s * HALF, s, 4.9, 2.1, 5.2);
      decal(u, s * HALF, 0, s, 0.05, {{-1.5, 4.1}, {1.5, 4.1}, {1.5, 4.4}, {-1.5, 4.4}}, shade(stone, 0.9));
      win(u, s * NAVE_HALF, s, AISLE_H + 2.2, 1.7, NAVE_EAVE - AISLE_H - 2.6);
    }
  }
  for (int i = 0; i <= nb; i++) for (const int s : {-1, 1}) {   // :64
    const double u = U_F + 1 + i * bay;
    solid(u - 0.3, u + 0.3, s > 0 ? HALF : -HALF - 0.1, s > 0 ? HALF + 0.1 : -HALF, BASE_H, AISLE_H, shade(stone, 1.03), std::nullopt, 0);
  }
  // east annexes   // :69
  solid(U_F + 4, U_END - 8, HALF - 0.1, ANNEX_V, 0, ANNEX_H, shade(stone, 0.95), lead, 3);
  solid(U_END - 3.8, U_END + 1.2, HALF - 0.1, ANNEX_V + 0.5, 0, ANNEX_H - 0.5, shade(stone, 0.95), lead, 3);
  for (int i = 0; i < 4; i++) win(U_F + 7 + i * 5.2, ANNEX_V, 1, 2.4, 1.5, 3.8);
  // west front wall and portico   // :74
  decal(U_F, 0, -1, 0, 0.04, {{-HALF, 0}, {HALF, 0}, {HALF, BASE_H}, {-HALF, BASE_H}}, base);
  kit.gable('u', U_F - 0.2, 0, NAVE_HALF + 0.35, NAVE_EAVE, NAVE_RIDGE, -1, stone);
  decal(U_F, 0, -1, 0, 0.1, arch(0, BASE_H + 1.0, 5.5, 7.5), shade(stone, 0.88));
  decal(U_F, 0, -1, 0, 0.14, {{-1.7, BASE_H - 3.5}, {1.7, BASE_H - 3.5}, {1.7, BASE_H + 4.8}, {-1.7, BASE_H + 4.8}}, door);
  const double rise = 0.2;   // :79
  for (int kk = 0; kk < STEPS; kk++) solid(COL_U - 1.9 + kk * 0.45, U_F, -PORT_V - 1.2 + kk * 0.1, PORT_V + 1.2 - kk * 0.1, 0, rise * (kk + 1), shade(base, 1.04), shade(base, 1.0), 0);
  const double bs = rise * STEPS;
  solid(COL_U - 1.0, U_F, -PORT_V, PORT_V, 0, bs + 0.2, shade(base, 1.04), shade(base, 1.0), 0);
  const double c0 = -((COL_N - 1) / 2.0) * COL_PITCH;
  for (int i = 0; i < COL_N; i++) {   // :83
    const EN ee = en(COL_U, c0 + i * COL_PITCH); const P2 p = F.xz(ee[0], ee[1]);
    geo::prism(out, p.x, p.z, F.y0 + bs, F.y0 + bs + COL_H, COL_R, 16, shade(stone, 1.03), 0, COL_R * 0.86, true, 0);
    geo::prism(out, p.x, p.z, F.y0 + bs + COL_H, F.y0 + bs + COL_H + 0.35, COL_R * 1.2, 4, trim, 0, COL_R * 1.2, true, PI / 4 + A);
  }
  const double yE = bs + COL_H + 0.35;
  solid(COL_U - 0.8, U_F, -PORT_V, PORT_V, yE, yE + ENTAB, trim, trim, 0);
  for (int i = -6; i <= 6; i++) decal(COL_U - 0.8, 0, -1, 0, 0.03, {{i * 1.25 - 0.2, yE + 0.7}, {i * 1.25 + 0.2, yE + 0.7}, {i * 1.25 + 0.2, yE + ENTAB - 0.1}, {i * 1.25 - 0.2, yE + ENTAB - 0.1}}, shade(stone, 0.78));
  solid(COL_U - 1.1, U_F, -PORT_V - 0.35, PORT_V + 0.35, yE + ENTAB, yE + ENTAB + 0.5, trim, trim, 0);
  const double yP = yE + ENTAB + 0.5;
  kit.ridge('u', COL_U - 1.1, U_F, 0, PORT_V + 0.35, yP, yP + PED_RISE, 0.05);
  kit.gable('u', COL_U - 1.1, 0, PORT_V + 0.35, yP, yP + PED_RISE, -1, shade(stone, 0.96));
  for (const int s : {-1, 1}) solid(COL_U - 0.8, U_F, s * (PORT_V - 0.6) - 0.6, s * (PORT_V - 0.6) + 0.6, bs, yE, shade(stone, 0.98), std::nullopt, 0);
  // belfry   // :96
  const double tw = TOWER_W;
  solid(TOWER_U - tw, TOWER_U + tw, TOWER_V - tw, TOWER_V + tw, 0, TOWER_H, stone, std::nullopt, 3);
  cornice(TOWER_U - tw, TOWER_U + tw, TOWER_V - tw, TOWER_V + tw, TOWER_H, 0.6, 0.25);
  solid(TOWER_U - tw + 0.2, TOWER_U + tw - 0.2, TOWER_V - tw + 0.2, TOWER_V + tw - 0.2, TOWER_H, TOWER_H + BELL_H, shade(stone, 1.02), std::nullopt, 0);
  for (const std::array<double, 2>& nn : {std::array<double, 2>{1, 0}, std::array<double, 2>{-1, 0}, std::array<double, 2>{0, 1}, std::array<double, 2>{0, -1}}) {   // :100
    const double nu = nn[0], nv = nn[1];
    const double u = TOWER_U + nu * (tw - 0.2), v = TOWER_V + nv * (tw - 0.2);
    decal(u, v, nu, nv, 0.04, arch(0, TOWER_H + 0.5, 1.5, 2.6), glass);
    decal(TOWER_U + nu * tw, TOWER_V + nv * tw, nu, nv, 0.05, arch(0, 5.0, 1.0, 2.6), glass);
  }
  const double th = TOWER_H + BELL_H, w2 = tw - 0.2;   // :105
  const std::array<std::array<double, 2>, 4> cc = {{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}};
  for (int i = 0; i < 4; i++) {
    const double a0 = cc[i][0], b0 = cc[i][1], a1 = cc[(i + 1) % 4][0], b1 = cc[(i + 1) % 4][1];
    const EN e = en(a0 + a1, b0 + b1);
    T.poly({P(TOWER_U + a0 * w2, TOWER_V + b0 * w2, th), P(TOWER_U + a1 * w2, TOWER_V + b1 * w2, th), P(TOWER_U + a1 * 0.4, TOWER_V + b1 * 0.4, th + 2.2), P(TOWER_U + a0 * 0.4, TOWER_V + b0 * 0.4, th + 2.2)}, lead, {e[0], e[1], 0.5});
  }
  solid(TOWER_U - 0.4, TOWER_U + 0.4, TOWER_V - 0.4, TOWER_V + 0.4, th + 2.2, th + 3.0, lead, lead, 0);
  for (int i = 0; i < 4; i++) {   // :113
    const double a0 = cc[i][0], b0 = cc[i][1], a1 = cc[(i + 1) % 4][0], b1 = cc[(i + 1) % 4][1];
    const EN e = en(a0 + a1, b0 + b1);
    T.poly({P(TOWER_U + a0 * 0.4, TOWER_V + b0 * 0.4, th + 3.0), P(TOWER_U + a1 * 0.4, TOWER_V + b1 * 0.4, th + 3.0), P(TOWER_U, TOWER_V, th + 4.8)}, lead, {e[0], e[1], 0.6});
  }
}
}  // namespace geo
