// landmarks/paris/protestant.ts — Église protestante unie de Paris-Belleville (way/699...). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace templeBelleville_ts {
using enframe::EN;
using enframe::tone;

constexpr std::array<EN, 19> BV_RING = {EN{8.0, -9.2}, EN{15.4, -6.4}, EN{13.9, -2.4}, EN{13.1, -0.1}, EN{11.3, 4.7}, EN{9.3, 10.0}, EN{8.6, 11.8}, EN{6.8, 16.6}, EN{-1.6, 13.4}, EN{0.7, 7.0}, EN{-2.2, 5.9}, EN{-5.3, 12.0}, EN{-21.6, 5.9}, EN{-16.1, -10.6}, EN{-14.0, -9.9}, EN{-11.9, -16.8}, EN{-6.6, -14.8}, EN{-9.0, -8.5}, EN{7.4, -9.4}};   // protestant.ts:1050 (ring of the plot, local metres)
constexpr EN BV_FA = {9.3, 10.0}, BV_FB = {13.1, -0.1};   // protestant.ts:1051 the gable front, north to south (outward = ENE)
const Rgb BV_STONE = {0.78, 0.70, 0.54};                  // protestant.ts:1052
const Rgb BV_STONE_LO = {0.66, 0.60, 0.48};               // protestant.ts:1053
const Rgb BV_SLATE = {0.31, 0.32, 0.35};                  // protestant.ts:1054
const Rgb BV_GLASS = {0.12, 0.15, 0.21};                  // protestant.ts:1055
const Rgb BV_DOOR = {0.55, 0.08, 0.08};                   // protestant.ts:1056
constexpr double BV_W = 10.8;          // protestant.ts:1057 gable width (the nave)
constexpr double BV_D = 23.8;          // protestant.ts:1058 nave depth behind the front
constexpr double BV_EAVE = 10.6;       // protestant.ts:1059 nave eaves (gable shoulders)
constexpr double BV_RIDGE = 13.8;      // protestant.ts:1060 ridge
constexpr double BV_WING_H = 7.0;      // protestant.ts:1061 lower wings
constexpr double BV_PLINTH = 1.5;      // protestant.ts:1062 darker footing
constexpr double BV_PIL_W = 0.95;      // protestant.ts:1063 corner pilasters
constexpr double BV_PIL_OUT = 0.25;    // protestant.ts:1064
constexpr double BV_STRING_Y = 7.4;    // protestant.ts:1065 string course under the windows
constexpr double BV_WIN_DX = 1.95;     // protestant.ts:1066 spacing of the three windows
constexpr double BV_WIN_W = 1.1;       // protestant.ts:1067
constexpr double BV_WIN_Y = 7.6;       // protestant.ts:1068
constexpr double BV_WIN_H = 3.3;       // protestant.ts:1069
constexpr double BV_DOOR_W = 2.3;      // protestant.ts:1070
constexpr double BV_DOOR_H = 3.2;      // protestant.ts:1071
constexpr double BV_ARCH_R = 1.65;     // protestant.ts:1072 porch arch
constexpr double BV_ARCH_Y = 3.4;      // protestant.ts:1073 porch arch springing
constexpr double BV_HOOD_Y = 5.2;      // protestant.ts:1074 hood eaves
constexpr double BV_HOOD_RISE = 1.8;   // protestant.ts:1075
constexpr double BV_SIDE_DX = 3.7;     // protestant.ts:1076 small side windows
constexpr double BV_SIDE_Y = 1.9;      // protestant.ts:1077
constexpr double BV_SIDE_H = 2.9;      // protestant.ts:1078
constexpr double BV_SIDE_W = 0.9;      // protestant.ts:1079
constexpr double BV_PIN_H = 1.4;       // protestant.ts:1080 apex pinnacle
constexpr double BV_CLERE_PITCH = 4.4; // protestant.ts:1081 clerestory bays along the nave
constexpr double BV_CLERE_Y = 7.4;     // protestant.ts:1082
constexpr double BV_CLERE_H = 2.9;     // protestant.ts:1083
constexpr double BV_CLERE_W = 1.0;     // protestant.ts:1084

}  // namespace templeBelleville_ts

// protestant.ts:1050 templeBelleville
inline void templeBelleville(MeshBuilder& out, const Fit& fit) {
  using namespace templeBelleville_ts;
  const enframe::Frame F = enframe::registerRing(std::vector<EN>(BV_RING.begin(), BV_RING.end()), fit);
  enframe::Tools T = enframe::tools(out, F);
  const auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };
  const auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  // protestant.ts:1051 frame
  const double L = jsHypot({BV_FB[0] - BV_FA[0], BV_FB[1] - BV_FA[1]});
  const EN fu = {(BV_FB[0] - BV_FA[0]) / L, (BV_FB[1] - BV_FA[1]) / L}, fn = {-fu[1], fu[0]};
  const auto EN_ = [&](double u, double v) -> EN { return {BV_FA[0] + fu[0] * u + fn[0] * v, BV_FA[1] + fu[1] * u + fn[1] * v}; };
  const auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };
  const auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };
  const V3 hint = {fn[0], fn[1], 0};
  const double mid = BV_W / 2;
  const auto uOf = [&](double e, double n) -> double { return (e - BV_FA[0]) * fu[0] + (n - BV_FA[1]) * fu[1]; };
  const Rgb stone = BV_STONE, lo = BV_STONE_LO;
  const std::vector<EN> ringV(BV_RING.begin(), BV_RING.end());

  // protestant.ts:1059 plot: low wings, and the nave with its gabled slate roof (ridge runs back from the front)
  pr(ringV, 0, BV_WING_H, tone(stone, 0.95), BV_SLATE, 0.9, 0.12);
  const auto ridgeAt = [&](double e, double n) -> double { return BV_EAVE + (BV_RIDGE - BV_EAVE) * jsMax(0.0, 1 - std::fabs(uOf(e, n) - mid) / mid); };
  pr(rect(0, BV_W, -BV_D, 0), 0, ridgeAt, stone, BV_SLATE, 0.5, 0.18);

  // protestant.ts:1070 front: plinth, corner pilasters with sloped caps, string course, rake band
  poly({P(0, 0.1, 0), P(BV_W, 0.1, 0), P(BV_W, 0.1, BV_PLINTH), P(0, 0.1, BV_PLINTH)}, lo, hint);
  for (const double u0 : {0.0, BV_W - BV_PIL_W}) {
    pr(rect(u0, u0 + BV_PIL_W, 0, BV_PIL_OUT), 0, BV_EAVE - 0.8, tone(stone, 1.04), tone(stone, 0.9));
    pr(rect(u0 - 0.05, u0 + BV_PIL_W + 0.05, 0, BV_PIL_OUT + 0.15), BV_STRING_Y - 1.2, BV_STRING_Y - 0.7, tone(stone, 0.8), tone(stone, 0.7));   // dark sloped cap
  }
  poly({P(BV_PIL_W, 0.1, BV_STRING_Y), P(BV_W - BV_PIL_W, 0.1, BV_STRING_Y), P(BV_W - BV_PIL_W, 0.1, BV_STRING_Y + 0.22), P(BV_PIL_W, 0.1, BV_STRING_Y + 0.22)}, tone(stone, 1.08), hint);
  poly({P(BV_PIL_W, 0.1, BV_EAVE - 0.15), P(BV_W - BV_PIL_W, 0.1, BV_EAVE - 0.15), P(BV_W - BV_PIL_W, 0.1, BV_EAVE + 0.1), P(BV_PIL_W, 0.1, BV_EAVE + 0.1)}, tone(stone, 1.06), hint);
  for (const double s : {0.0, 1.0}) {   // rake band
    const double uA = s != 0.0 ? BV_W : 0, uB = mid;
    poly({P(uA, 0.14, BV_EAVE - 0.55), P(uB, 0.14, BV_RIDGE - 0.55), P(uB, 0.14, BV_RIDGE + 0.05), P(uA, 0.14, BV_EAVE + 0.05)}, tone(stone, 1.08), hint);
    for (int k = 1; k <= 5; k++) {   // square tiles on the rake
      const double t = (k - 0.5) / 5.5, u = uA + (uB - uA) * t, y = BV_EAVE + (BV_RIDGE - BV_EAVE) * t - 0.9;
      poly({P(u - 0.22, 0.12, y - 0.22), P(u + 0.22, 0.12, y - 0.22), P(u + 0.22, 0.12, y + 0.22), P(u - 0.22, 0.12, y + 0.22)}, tone(stone, 0.8), hint);
    }
  }
  poly({P(mid - 0.2, 0.1, BV_RIDGE - 1.7), P(mid + 0.2, 0.1, BV_RIDGE - 1.7), P(mid + 0.2, 0.1, BV_RIDGE - 1.1), P(mid - 0.2, 0.1, BV_RIDGE - 1.1)}, Rgb{0.14, 0.12, 0.1}, hint);   // louvre vent
  pr(protestant_ts::rectPoly(EN_(mid, -0.3), 0.32, 4), BV_RIDGE - 0.4, BV_RIDGE + BV_PIN_H, tone(stone, 1.02), tone(stone, 0.88));      // apex pinnacle
  pr(protestant_ts::rectPoly(EN_(mid, -0.3), 0.14, 4), BV_RIDGE + BV_PIN_H, BV_RIDGE + BV_PIN_H + 0.7, tone(stone, 0.9), tone(stone, 0.8));

  // protestant.ts:1098 arched helper (round head): base y0, width w, height h, on the front plane at offset v
  const auto arch = [&](double uc, double y0, double w, double h, double v, const Rgb& col) {
    const double r = w / 2;
    std::vector<V3> pts = {P(uc - r, v, y0), P(uc + r, v, y0)};
    for (int i = 0; i <= 10; i++) { const double a = (double(i) / 10) * protestant_ts::PI; pts.push_back(P(uc + jsCos(a) * r, v, y0 + h - r + jsSin(a) * r)); }
    poly(pts, col, hint);
  };
  // protestant.ts:1107 three tall windows with a stone surround, and the sills below
  for (const int k : {-1, 0, 1}) {
    const double uc = mid + k * BV_WIN_DX;
    arch(uc, BV_WIN_Y - 0.15, BV_WIN_W + 0.5, BV_WIN_H + 0.3, 0.1, tone(stone, 1.1));
    arch(uc, BV_WIN_Y, BV_WIN_W, BV_WIN_H, 0.16, BV_GLASS);
    poly({P(uc - 0.04, 0.2, BV_WIN_Y), P(uc + 0.04, 0.2, BV_WIN_Y), P(uc + 0.04, 0.2, BV_WIN_Y + BV_WIN_H - BV_WIN_W / 2), P(uc - 0.04, 0.2, BV_WIN_Y + BV_WIN_H - BV_WIN_W / 2)}, tone(stone, 1.05), hint);
    poly({P(uc - 0.45, 0.14, BV_WIN_Y - 0.9), P(uc + 0.45, 0.14, BV_WIN_Y - 0.9), P(uc + 0.45, 0.14, BV_WIN_Y - 0.25), P(uc - 0.45, 0.14, BV_WIN_Y - 0.25)}, tone(stone, 0.86), hint);   // blind panel under each
  }
  for (const double s : {-1.0, 1.0}) {   // small arched side windows
    arch(mid + s * BV_SIDE_DX, BV_SIDE_Y - 0.12, BV_SIDE_W + 0.4, BV_SIDE_H + 0.24, 0.1, tone(stone, 1.1));
    arch(mid + s * BV_SIDE_DX, BV_SIDE_Y, BV_SIDE_W, BV_SIDE_H, 0.16, BV_GLASS);
  }

  // protestant.ts:1123 porch: stone arch, red door, pedimented hood
  const double pm = mid, py = BV_ARCH_Y;
  arch(pm, 0.05, BV_ARCH_R * 2 + 0.9, py + BV_ARCH_R + 0.45, 0.12, tone(stone, 1.12));      // archivolt
  arch(pm, 0.1, BV_ARCH_R * 2, py + BV_ARCH_R, 0.18, tone(stone, 0.7));                      // tympanum recess
  poly({P(pm - BV_DOOR_W / 2, 0.24, 0.35), P(pm + BV_DOOR_W / 2, 0.24, 0.35), P(pm + BV_DOOR_W / 2, 0.24, 0.35 + BV_DOOR_H), P(pm - BV_DOOR_W / 2, 0.24, 0.35 + BV_DOOR_H)}, BV_DOOR, hint);
  poly({P(pm - 0.03, 0.27, 0.35), P(pm + 0.03, 0.27, 0.35), P(pm + 0.03, 0.27, 0.35 + BV_DOOR_H), P(pm - 0.03, 0.27, 0.35 + BV_DOOR_H)}, Rgb{0.3, 0.05, 0.05}, hint);
  poly({P(pm - 0.6, 0.24, py + 0.55), P(pm + 0.6, 0.24, py + 0.55), P(pm + 0.6, 0.24, py + 1.05), P(pm - 0.6, 0.24, py + 1.05)}, tone(stone, 0.95), hint);   // inscription plaque
  for (int k = 0; k < 3; k++) pr(rect(pm - 1.5 - k * 0.1, pm + 1.5 + k * 0.1, 0, 0.8 - k * 0.25), 0, 0.15 * (3 - k), tone(stone, 0.9), tone(stone, 1.0));   // steps
  for (const double s : {-1.0, 1.0}) pr(rect(pm + s * (BV_ARCH_R + 0.45) - 0.22, pm + s * (BV_ARCH_R + 0.45) + 0.22, 0, 0.4), 0, BV_ARCH_Y, tone(stone, 1.08), tone(stone, 0.9));   // jamb shafts
  const auto hoodAt = [&](double e, double n) -> double { return BV_HOOD_Y + BV_HOOD_RISE * jsMax(0.0, 1 - std::fabs(uOf(e, n) - pm) / (BV_ARCH_R + 0.9)); };
  pr(rect(pm - BV_ARCH_R - 0.9, pm + BV_ARCH_R + 0.9, 0, 0.45), BV_HOOD_Y - 0.4, hoodAt, tone(stone, 1.1), tone(stone, 0.75));
  pr(protestant_ts::rectPoly(EN_(pm, 0.3), 0.18, 6), BV_HOOD_Y + BV_HOOD_RISE, BV_HOOD_Y + BV_HOOD_RISE + 0.45, tone(stone, 1.1), tone(stone, 0.9));   // finial on the hood

  // protestant.ts:1149 clerestory windows on the nave's long walls, above the wings
  const auto rw = [&](const EN& c, const EN& u, const EN& nrm, double y0, double w, double h, const Rgb& col, double off) {
    const double r = w / 2;
    const auto q = [&](double t, double y) -> V3 { return {c[0] + u[0] * t + nrm[0] * off, c[1] + u[1] * t + nrm[1] * off, y}; };
    std::vector<V3> pts = {q(-r, y0), q(r, y0)};
    for (int i = 0; i <= 8; i++) { const double a = (double(i) / 8) * protestant_ts::PI; pts.push_back(q(jsCos(a) * r, y0 + h - r + jsSin(a) * r)); }
    poly(pts, col, {nrm[0], nrm[1], 0});
  };
  const int nb = int(std::floor((BV_D - 3) / BV_CLERE_PITCH));
  for (const auto& uwSgn : std::array<std::array<double, 2>, 2>{{{0, -1}, {BV_W, 1}}}) {
    const double uw = uwSgn[0], sgn = uwSgn[1];
    const EN nrm = {fu[0] * sgn, fu[1] * sgn}, u = {-fn[0], -fn[1]};
    for (int k = 0; k < nb; k++) {
      const double v = -(BV_D - (nb - 1) * BV_CLERE_PITCH) / 2 - k * BV_CLERE_PITCH;
      const EN cc = EN_(uw, v);
      rw(cc, u, nrm, BV_CLERE_Y - 0.12, BV_CLERE_W + 0.4, BV_CLERE_H + 0.24, tone(stone, 1.1), 0.04);
      rw(cc, u, nrm, BV_CLERE_Y, BV_CLERE_W, BV_CLERE_H, BV_GLASS, 0.08);
    }
  }
}

}  // namespace geo
