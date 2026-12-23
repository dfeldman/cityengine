// landmarks/paris/audit/notre-dame-des-victoires.ts — the Paris basilica (SF's church of the same name stays in sf_lmf5.hpp). `// :N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"
#include "paris_catholic_common.hpp"

namespace geo {
namespace paris_audit {
namespace ndv_ts {
constexpr double AXIS_DEG = 75.5;   // notre-dame-des-victoires.ts:19
constexpr double V0 = -11.4, V1 = 12.6, VC = 0.6;
constexpr double U_END = 58;
constexpr double LOW_H = 12.4;
constexpr double UP_HALF = 6.6, UP_H = 21.6, PED_RISE = 4.2;
constexpr double NAVE_HALF = 6.8, NAVE_EAVE = 22, NAVE_RIDGE = 28.2;
constexpr double CHAP_H = 14.5;
constexpr double TR_U0 = 27.5, TR_U1 = 35, TR_EAVE = 20, TR_RIDGE = 26;
constexpr double FLECHE_U = 51.4, FLECHE_H = 33.5;
constexpr double PIL_W = 0.9;
inline const Rgb STONE = hex("#c8aa7e"), TRIM = hex("#d4bb90"), ROOF = hex("#4f535b"), GLASS = hex("#2f3440"), DOOR = hex("#9a3b36"), LOUVRE = hex("#3a3a3c");   // :29

inline std::vector<enframe::EN> ringEN() {   // :31
  std::vector<enframe::EN> r = {{661.0, 667.0}, {656.2, 668.4}, {642.3, 672.1}, {637.8, 673.1}, {638.6, 675.9}, {644.4, 698.0}, {652.7, 728.6}, {655.0, 729.9}, {658.7, 727.9}, {662.3, 729.9}, {667.8, 729.7}, {670.1, 724.9}, {675.8, 722.9}, {668.0, 693.5}};
  for (auto& p : r) p = {p[0] - 650, p[1] - 670};
  return r;
}
}  // namespace ndv_ts

// :33
inline void notreDameDesVictoires(MeshBuilder& out, const Fit& fit) {
  using namespace ndv_ts;
  using Pts = std::vector<catholic_ts::Pt2>;
  const enframe::Frame F = enframe::registerRing(ringEN(), fit);
  enframe::Tools T = enframe::tools(out, F);
  const Rgb stone = STONE, trim = TRIM, roofC = ROOF, glass = GLASS, door = DOOR, louvre = LOUVRE;
  const catholic_ts::ChurchKit kit(AXIS_DEG, T, roofC, stone, trim, 16, 0.7, 0.35);
  auto en = [&](double u, double v) { return kit.en(u, v); };
  auto P = [&](double u, double v, double h) { return kit.P(u, v, h); };
  auto solid = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& side, const std::optional<Rgb>& top, double mottle) { kit.solid(u0, u1, v0, v1, y0, y1, side, top, mottle); };
  auto decal = [&](double u, double v, double nu, double nv, double off, const Pts& pts, const Rgb& col) { kit.decal(u, v, nu, nv, off, pts, col); };
  auto arch = [&](double t, double y0, double w, double h) { return kit.round(t, y0, w, h); };
  auto cornice = [&](double u0, double u1, double v0, double v1, double y, double h, double o) { kit.cornice(u0, u1, v0, v1, y, h, o); };
  auto rectd = [](double t, double y0, double w, double h) -> Pts { return {{t - w / 2, y0}, {t + w / 2, y0}, {t + w / 2, y0 + h}, {t - w / 2, y0 + h}}; };
  const double FACE = -1;   // :38
  auto fd = [&](double off, const Pts& pts, const Rgb& col) { Pts m; for (const auto& p : pts) m.push_back({-p[0], p[1]}); decal(0, VC, FACE, 0, off, m, col); };
  auto dir3 = [](const enframe::EN& e, double h) -> V3 { return {e[0], e[1], h}; };

  solid(0, U_END, V0, V1, 0, CHAP_H, stone, shade(stone, 0.7), 3);   // :42
  solid(-0.15, U_END + 0.15, V0 - 0.15, V1 + 0.15, 0, 1.1, shade(stone, 0.9), shade(stone, 0.9), 2);
  cornice(0, U_END, V0, V1, CHAP_H, 0.8, 0.4);
  solid(0, U_END, -NAVE_HALF, NAVE_HALF, CHAP_H, NAVE_EAVE, stone, std::nullopt, 3);
  cornice(0, U_END, -NAVE_HALF, NAVE_HALF, NAVE_EAVE, 0.8, 0.4);
  kit.ridge('u', 0, U_END, 0, NAVE_HALF + 0.3, NAVE_EAVE, NAVE_RIDGE, 0.4);
  solid(TR_U0, TR_U1, V0, V1, CHAP_H, TR_EAVE, stone, std::nullopt, 3);   // :49
  cornice(TR_U0, TR_U1, V0, V1, TR_EAVE, 0.8, 0.4);
  const double uc = (TR_U0 + TR_U1) / 2, half = (TR_U1 - TR_U0) / 2;
  for (const double s : {-1.0, 1.0}) T.poly({P(uc + s * (half + 0.4), V0 - 0.4, TR_EAVE - 0.3), P(uc + s * (half + 0.4), V1 + 0.4, TR_EAVE - 0.3), P(uc, V1 + 0.4, TR_RIDGE), P(uc, V0 - 0.4, TR_RIDGE)}, roofC, dir3(en(s, 0), 1));
  kit.gable('v', V1, uc, half + 0.4, TR_EAVE, TR_RIDGE, 1, stone);
  kit.gable('v', V0, uc, half + 0.4, TR_EAVE, TR_RIDGE, -1, stone);
  kit.gable('u', U_END, 0, NAVE_HALF + 0.3, NAVE_EAVE, NAVE_RIDGE, 1, stone);   // :56
  T.prism({en(FLECHE_U - 1.1, -1.1), en(FLECHE_U + 1.1, -1.1), en(FLECHE_U + 1.1, 1.1), en(FLECHE_U - 1.1, 1.1)}, NAVE_RIDGE - 0.5, FLECHE_H - 3.5, stone, std::optional<Rgb>(roofC), 1);
  const double spire[4][2] = {{-1.3, -1.3}, {1.3, -1.3}, {1.3, 1.3}, {-1.3, 1.3}};
  for (int i = 0; i < 4; i++) {
    const double a0 = spire[i][0], b0 = spire[i][1], a1 = spire[(i + 1) % 4][0], b1 = spire[(i + 1) % 4][1];
    T.poly({P(FLECHE_U + a0, b0, FLECHE_H - 3.5), P(FLECHE_U + a1, b1, FLECHE_H - 3.5), P(FLECHE_U, 0, FLECHE_H + 3)}, roofC, dir3(en((a0 + a1), (b0 + b1)), 0.3));
  }

  const int nb = 8;   // :65
  const double bay = (U_END - 6) / nb;
  for (int i = 0; i < nb; i++) {
    const double u = 4 + (i + 0.5) * bay;
    for (const double s : {-1.0, 1.0}) {
      const double v = s > 0 ? V1 : V0;
      decal(u, v, 0, s, 0.05, arch(0, 4.2, 2.2, 5.4), trim);
      decal(u, v, 0, s, 0.1, arch(0, 4.4, 1.7, 5.0), glass);
      decal(u, v, 0, s, 0.05, rectd(0, 8.9, 2.4, 2.0), shade(stone, 0.9));
    }
  }
  for (int i = 0; i <= nb; i++) for (const double s : {-1.0, 1.0}) {   // :75
    const double u = 4 + i * bay, v = s > 0 ? V1 : V0;
    solid(u - 0.35, u + 0.35, s > 0 ? v : v - 0.14, s > 0 ? v + 0.14 : v, 1.1, CHAP_H, shade(stone, 1.03), std::nullopt, 0);
  }
  for (const double s : {-1.0, 1.0}) {   // :79
    for (int i = 0; i < 6; i++) {
      const double u = 8 + i * 8, v = s * NAVE_HALF;
      decal(u, v, 0, s, 0.05, arch(0, 16.5, 1.8, 4.2), glass);
    }
  }

  solid(-0.55, 0.05, V0 + 0.2, V1 - 0.2, 0, LOW_H, shade(stone, 1.02), std::nullopt, 3);   // :87
  auto pil = [&](double t) { solid(-0.9, -0.5, VC + t - PIL_W / 2, VC + t + PIL_W / 2, 1.1, LOW_H - 0.9, shade(trim, 1.0), shade(trim, 0.95), 0); };
  for (const double t : {-11.3, -10.1, -3.0, -1.9, 1.9, 3.0, 10.1, 11.3}) pil(t);
  solid(-0.95, -0.5, V0 + 0.1, V1 - 0.1, LOW_H - 0.9, LOW_H, trim, trim, 0);
  solid(-1.25, -0.4, V0 + 0.0, V1 - 0.0, LOW_H, LOW_H + 0.6, trim, trim, 0);
  fd(0.62, arch(0, 0, 4.0, 7.4), trim); fd(0.68, arch(0, 0, 3.2, 6.8), door);   // :94
  for (const double t : {-8.0, 8.0}) { fd(0.62, arch(t, 0, 3.0, 5.6), trim); fd(0.68, arch(t, 0, 2.3, 5.1), door); }
  for (const double t : {-6.3, 6.3}) { fd(0.6, rectd(t, 3.8, 1.5, 3.2), shade(stone, 0.88)); fd(0.66, rectd(t, 4.0, 1.1, 2.8), shade(stone, 0.8)); }
  solid(-1.6, -0.5, VC - 3, VC + 3, 0, 0.35, shade(stone, 0.9), shade(stone, 0.85), 0);   // :98
  for (const double s : {-1.0, 1.0}) {   // :100
    const int steps = 5;
    for (int k = 0; k < steps; k++) {
      const double f0 = double(k) / steps, f1 = double(k + 1) / steps;
      const double vOut = VC + s * (UP_HALF + (V1 - VC - UP_HALF - 0.3) * (1 - std::pow(f0, 0.9)));
      const double vIn = VC + s * UP_HALF;
      const double y1 = LOW_H + 0.6 + (UP_H - LOW_H - 4) * std::pow(f1, 0.8) + 0.2;
      solid(-0.1, 2.4, std::min(vOut, vIn), std::max(vOut, vIn), LOW_H, y1, stone, shade(stone, 0.8), 2);
    }
    const double pv = VC + s * (UP_HALF + 1.0);   // :110
    solid(-0.3, 0.9, pv - 0.6, pv + 0.6, UP_H - 3.4, UP_H - 2.4, trim, trim, 0);
    T.prism({en(0.0, pv - 0.4), en(0.8, pv - 0.4), en(0.8, pv + 0.4), en(0.0, pv + 0.4)}, UP_H - 2.4, UP_H + 1.0, stone, std::optional<Rgb>(trim), 1);
    for (int q = 0; q < 4; q++) {
      const double c[4][2] = {{0, -0.4}, {0.8, -0.4}, {0.8, 0.4}, {0, 0.4}};
      const double a0 = c[q][0], b0 = c[q][1], a1 = c[(q + 1) % 4][0], b1 = c[(q + 1) % 4][1];
      T.poly({P(a0, pv + b0, UP_H + 1.0), P(a1, pv + b1, UP_H + 1.0), P(0.4, pv, UP_H + 2.6)}, stone, dir3(en(a0 + a1 - 0.8, b0 + b1), 0.5));
    }
  }
  solid(-0.3, 2.4, VC - UP_HALF, VC + UP_HALF, LOW_H, UP_H, stone, std::nullopt, 3);   // :116
  solid(-0.9, -0.2, VC - UP_HALF - 0.1, VC + UP_HALF + 0.1, LOW_H, LOW_H + 0.5, trim, trim, 0);
  for (const double t : {-UP_HALF + 0.5, -2.2, 2.2, UP_HALF - 0.5}) solid(-0.75, -0.25, VC + t - 0.45, VC + t + 0.45, LOW_H + 0.5, UP_H - 0.9, shade(trim, 1.0), shade(trim, 0.95), 0);
  solid(-0.85, -0.2, VC - UP_HALF - 0.1, VC + UP_HALF + 0.1, UP_H - 0.9, UP_H, trim, trim, 0);
  fd(0.35, arch(0, 15.4, 3.4, 5.6), trim); fd(0.4, arch(0, 15.6, 2.6, 5.2), louvre);
  Pts clock;   // :121
  for (int i = 0; i < 16; i++) clock.push_back({jsCos((double(i) / 16) * catholic_ts::PI * 2) * 0.8, 13.6 + jsSin((double(i) / 16) * catholic_ts::PI * 2) * 0.8});
  Pts inner;
  for (const auto& p : clock) inner.push_back({p[0] * 0.82, 13.6 + (p[1] - 13.6) * 0.82});
  fd(0.5, clock, shade(trim, 1.1)); fd(0.55, inner, shade(stone, 1.25));
  solid(-1.05, 2.4, VC - UP_HALF - 0.2, VC + UP_HALF + 0.2, UP_H, UP_H + 0.5, trim, trim, 0);   // :124
  for (const double s : {-1.0, 1.0}) T.poly({P(-1.05, VC + s * (UP_HALF + 0.2), UP_H + 0.5), P(2.4, VC + s * (UP_HALF + 0.2), UP_H + 0.5), P(2.4, VC, UP_H + 0.5 + PED_RISE), P(-1.05, VC, UP_H + 0.5 + PED_RISE)}, roofC, dir3(en(0, s), 1));
  decal(-1.05, VC, FACE, 0, 0.0, {{-UP_HALF - 0.2, UP_H + 0.5}, {UP_HALF + 0.2, UP_H + 0.5}, {0, UP_H + 0.5 + PED_RISE}}, shade(stone, 1.0));
  decal(-1.05, VC, FACE, 0, 0.04, {{-UP_HALF * 0.6, UP_H + 0.9}, {UP_HALF * 0.6, UP_H + 0.9}, {0, UP_H + 0.5 + PED_RISE * 0.62}}, shade(stone, 0.88));
  const double cu = 0.7, cv = VC, cy = UP_H + 0.5 + PED_RISE;   // :129
  solid(cu - 0.1, cu + 0.1, cv - 0.1, cv + 0.1, cy, cy + 2.2, trim, trim, 0);
  solid(cu - 0.1, cu + 0.1, cv - 0.5, cv + 0.5, cy + 1.3, cy + 1.6, trim, trim, 0);
}
}  // namespace paris_audit
}  // namespace geo
