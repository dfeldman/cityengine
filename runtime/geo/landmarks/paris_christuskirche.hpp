// landmarks/paris/protestant.ts — Christuskirche (German Lutheran church, Paris). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace christuskirche_ts {
using enframe::EN;
using enframe::tone;

constexpr std::array<EN, 6> CK_RING = {EN{25.4, 15.7}, EN{-7.3, 10.5}, EN{-13.4, 9.6}, EN{-10.7, -3.4}, EN{13.0, 0.4}, EN{25.5, 3.4}};   // protestant.ts:1146
constexpr EN CK_FA = {25.4, 15.7}, CK_FB = {25.5, 3.4};   // protestant.ts:1147 front, north to south (outward = east)
const Rgb CK_STONE = {0.77, 0.71, 0.58};                  // protestant.ts:1148
const Rgb CK_SLATE = {0.30, 0.31, 0.34};                  // protestant.ts:1149
const Rgb CK_GLASS = {0.12, 0.14, 0.19};                  // protestant.ts:1150
const Rgb CK_OAK = {0.30, 0.17, 0.09};                    // protestant.ts:1151
const Rgb CK_IRON = {0.08, 0.08, 0.09};                   // protestant.ts:1152
constexpr double CK_FRONT_H = 16.0;                       // protestant.ts:1153 top of the cornice
constexpr double CK_CORNICE_H = 1.0;                      // protestant.ts:1154
constexpr double CK_ATTIC_H = 3.4;                        // protestant.ts:1155 stone attic storey above the cornice
constexpr double CK_ATTIC_SET = 1.3;                      // protestant.ts:1156 its setback
constexpr double CK_NAVE_H = 14.0;                        // protestant.ts:1157 nave eaves behind the front
constexpr double CK_RIDGE = 3.0;                          // protestant.ts:1158
constexpr double CK_DOOR_T = 0.62;                        // protestant.ts:1159 door centre as a fraction from the north end
constexpr double CK_DOOR_W = 3.1;                         // protestant.ts:1160
constexpr double CK_DOOR_H = 5.4;                         // protestant.ts:1161 to the apex of the arch
constexpr double CK_LINTEL_H = 2.0;                       // protestant.ts:1162 carved eagle frieze above the door arch
constexpr double CK_SM_Y = 1.7;                           // protestant.ts:1163 small ground windows
constexpr double CK_SM_W = 1.1;                           // protestant.ts:1164
constexpr double CK_SM_H = 2.8;                           // protestant.ts:1165
constexpr double CK_UP_Y = 8.0;                           // protestant.ts:1166 upper windows
constexpr double CK_UP_H = 4.4;                           // protestant.ts:1167
constexpr double CK_TRI_W = 4.0;                          // protestant.ts:1168 the triple-light window
constexpr double CK_ARC_Y = 13.1;                         // protestant.ts:1169 arcade of small arches
constexpr double CK_ARC_H = 2.3;                          // protestant.ts:1170
constexpr int CK_ARC_N = 8;                               // protestant.ts:1171

}  // namespace christuskirche_ts

// protestant.ts:1173 christuskirche
inline void christuskirche(MeshBuilder& out, const Fit& fit) {
  using namespace christuskirche_ts;
  const enframe::Frame F = enframe::registerRing(std::vector<EN>(CK_RING.begin(), CK_RING.end()), fit);
  enframe::Tools T = enframe::tools(out, F);
  // protestant.ts:1174 the front's own axis
  const double L = jsHypot({CK_FB[0] - CK_FA[0], CK_FB[1] - CK_FA[1]});
  const EN fu = {(CK_FB[0] - CK_FA[0]) / L, (CK_FB[1] - CK_FA[1]) / L};
  const EN fn = {-fu[1], fu[0]};
  auto ENP = [&](double u, double v) -> EN { return {CK_FA[0] + fu[0] * u + fn[0] * v, CK_FA[1] + fu[1] * u + fn[1] * v}; };
  auto P = [&](double u, double v, double y) -> V3 { const EN p = ENP(u, v); return {p[0], p[1], y}; };
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {ENP(u0, v0), ENP(u1, v0), ENP(u1, v1), ENP(u0, v1)}; };
  const V3 hint = {fn[0], fn[1], 0};
  const double W = L, mid = W / 2;
  const Rgb stone = CK_STONE;
  auto uOf = [&](double e, double n) -> double { return (e - CK_FA[0]) * fu[0] + (n - CK_FA[1]) * fu[1]; };
  auto tu = [&](double t) -> double { return W * (1 - t); };   // photo fraction (left=south) to u from the north end

  // protestant.ts:1186 nave from the OSM plan, with a low slate ridge; the front block; the attic storey
  T.prism(std::vector<EN>(CK_RING.begin(), CK_RING.end()), 0, CK_NAVE_H, tone(stone, 0.92), CK_SLATE, 0.9, 0.12);
  auto ridgeAt = [&](double e, double n) -> double { return CK_NAVE_H + CK_RIDGE * jsMax(0.0, 1 - std::fabs(uOf(e, n) - mid) / (mid - 0.5)); };
  T.prism(rect(0.5, W - 0.5, -34, -3), CK_NAVE_H - 0.1, ridgeAt, CK_SLATE, tone(CK_SLATE, 0.9));
  T.prism(rect(0, W, -3.5, 0), 0, CK_FRONT_H, tone(stone, 1.03), tone(stone, 0.9));
  T.prism(rect(0, W, -3.5, 0.4), CK_FRONT_H - CK_CORNICE_H, CK_FRONT_H, tone(stone, 1.1), tone(stone, 0.85));   // cornice
  T.prism(rect(0.15, W - 0.15, -6, -CK_ATTIC_SET), CK_FRONT_H, CK_FRONT_H + CK_ATTIC_H, tone(stone, 1.0), CK_SLATE, 0.8, 0.2);
  T.poly({P(0, 0.12, 0), P(W, 0.12, 0), P(W, 0.12, 1.1), P(0, 0.12, 1.1)}, tone(stone, 0.82), hint);   // footing

  auto arch = [&](double uc, double y0, double w, double h, double v, const Rgb& col) {
    const double r = w / 2;
    std::vector<V3> pts = {P(uc - r, v, y0), P(uc + r, v, y0)};
    for (int i = 0; i <= 10; i++) {
      const double a = (double(i) / 10) * protestant_ts::PI;
      pts.push_back(P(uc + jsCos(a) * r, v, y0 + h - r + jsSin(a) * r));
    }
    T.poly(pts, col, hint);
  };
  auto bar = [&](double uc, double y0, double y1, double hw, double v, const Rgb& col) {
    T.poly({P(uc - hw, v, y0), P(uc + hw, v, y0), P(uc + hw, v, y1), P(uc - hw, v, y1)}, col, hint);
  };

  // protestant.ts:1215 ground floor: great arched door, carved eagle frieze, iron gates, four small arched windows
  const double du = tu(CK_DOOR_T), dr = CK_DOOR_W / 2;
  arch(du, 0.1, CK_DOOR_W + 1.0, CK_DOOR_H + 0.5, 0.1, tone(stone, 1.12));   // archivolt
  arch(du, 0.12, CK_DOOR_W, CK_DOOR_H, 0.2, CK_OAK);
  for (double k : {-1.5, -0.5, 0.5, 1.5}) bar(du + k * CK_DOOR_W / 4.4, 0.4, CK_DOOR_H - 1.6, 0.05, 0.25, tone(CK_OAK, 0.6));
  bar(du, 0.4, CK_DOOR_H - 1.6, 0.04, 0.26, CK_IRON);
  for (double s : {-1.0, 1.0})
    for (int k = 0; k < 4; k++) bar(du + s * (0.25 + k * 0.38), 0.3, 1.6, 0.025, 0.4, CK_IRON);   // gate bars
  T.poly({P(du - dr - 0.6, 0.2, CK_DOOR_H + 0.1), P(du + dr + 0.6, 0.2, CK_DOOR_H + 0.1), P(du + dr + 0.6, 0.2, CK_DOOR_H + CK_LINTEL_H), P(du - dr - 0.6, 0.2, CK_DOOR_H + CK_LINTEL_H)}, tone(stone, 0.9), hint);
  for (double s : {-1.0, 1.0}) arch(du + s * (dr - 0.2), CK_DOOR_H + 0.35, 0.9, 1.1, 0.26, tone(stone, 1.15));   // eagle roundels
  for (double k : {0.06, 0.14, 0.74, 0.9}) {
    const double uc = tu(k);
    arch(uc, CK_SM_Y - 0.1, CK_SM_W + 0.5, CK_SM_H + 0.2, 0.1, tone(stone, 1.1));
    arch(uc, CK_SM_Y, CK_SM_W, CK_SM_H, 0.16, CK_GLASS);
    bar(uc, CK_SM_Y, CK_SM_Y + CK_SM_H * 0.6, 0.03, 0.2, CK_IRON);
    bar(uc, CK_SM_Y - 0.4, CK_SM_Y - 0.1, CK_SM_W / 2 + 0.2, 0.14, tone(stone, 0.8));   // zigzag sill
  }
  T.poly({P(0, 0.14, 6.9), P(W, 0.14, 6.9), P(W, 0.14, 7.2), P(0, 0.14, 7.2)}, tone(stone, 1.08), hint);   // string course

  // protestant.ts:1245 first floor: triple-light round window, two flanking windows with carved arches
  const double tc = tu(0.38);
  arch(tc, CK_UP_Y - 0.2, CK_TRI_W + 1.0, CK_UP_H + 0.5, 0.1, tone(stone, 1.1));
  arch(tc, CK_UP_Y, CK_TRI_W, CK_UP_H, 0.16, CK_GLASS);
  for (double k : {-1.0, -0.33, 0.33, 1.0}) bar(tc + k * CK_TRI_W / 2.2, CK_UP_Y, CK_UP_Y + CK_UP_H * 0.5, 0.08, 0.22, tone(stone, 1.0));
  for (const auto& kw : std::array<std::array<double, 2>, 2>{{{0.08, 1.5}, {0.78, 2.1}}}) {
    const double uc = tu(kw[0]), w = kw[1];
    arch(uc, CK_UP_Y - 0.1, w + 0.8, CK_UP_H + 0.2, 0.1, tone(stone, 1.1));
    arch(uc, CK_UP_Y + 0.2, w, CK_UP_H - 0.4, 0.16, CK_GLASS);
    bar(uc, CK_UP_Y + 0.2, CK_UP_Y + 2.0, 0.04, 0.2, tone(stone, 1.0));
  }
  T.poly({P(0, 0.14, 12.3), P(W, 0.14, 12.3), P(W, 0.14, 12.7), P(0, 0.14, 12.7)}, tone(stone, 1.08), hint);   // string course

  // protestant.ts:1264 arcade of small round arches on colonnettes under the cornice
  const double pitch = (W - 1.4) / CK_ARC_N;
  for (int i = 0; i < CK_ARC_N; i++) {
    const double uc = 0.7 + pitch * (i + 0.5);
    arch(uc, CK_ARC_Y, pitch * 0.62, CK_ARC_H, 0.12, tone(stone, 0.72));
    bar(uc + pitch / 2, CK_ARC_Y, CK_ARC_Y + CK_ARC_H - 0.5, 0.09, 0.18, Rgb{0.5, 0.42, 0.45});
  }
  T.poly({P(0.1, 0.45, CK_FRONT_H - CK_CORNICE_H + 0.25), P(W - 0.1, 0.45, CK_FRONT_H - CK_CORNICE_H + 0.25), P(W - 0.1, 0.45, CK_FRONT_H - 0.15), P(0.1, 0.45, CK_FRONT_H - 0.15)}, tone(stone, 0.78), hint);   // carved band

  // protestant.ts:1277 attic storey: three plain windows
  for (double k : {0.2, 0.5, 0.8}) {
    const double uc = W * k;
    T.poly({P(uc - 0.55, -CK_ATTIC_SET + 0.06, CK_FRONT_H + 0.8), P(uc + 0.55, -CK_ATTIC_SET + 0.06, CK_FRONT_H + 0.8), P(uc + 0.55, -CK_ATTIC_SET + 0.06, CK_FRONT_H + 2.7), P(uc - 0.55, -CK_ATTIC_SET + 0.06, CK_FRONT_H + 2.7)}, CK_GLASS, hint);
  }

  // protestant.ts:1285 clerestory windows on the long walls, behind the neighbours
  auto rw = [&](const EN& c, const EN& u, const EN& nrm, double y0, double w, double h, const Rgb& col, double off) {
    const double r = w / 2;
    auto q = [&](double t, double y) -> V3 { return {c[0] + u[0] * t + nrm[0] * off, c[1] + u[1] * t + nrm[1] * off, y}; };
    std::vector<V3> pts = {q(-r, y0), q(r, y0)};
    for (int i = 0; i <= 8; i++) {
      const double a = (double(i) / 8) * protestant_ts::PI;
      pts.push_back(q(jsCos(a) * r, y0 + h - r + jsSin(a) * r));
    }
    T.poly(pts, col, {nrm[0], nrm[1], 0});
  };
  for (const auto& uwSgn : std::array<std::array<double, 2>, 2>{{{0.5, -1}, {W - 0.5, 1}}}) {
    const double uw = uwSgn[0], sgn = uwSgn[1];
    const EN nrm = {fu[0] * sgn, fu[1] * sgn}, u = {-fn[0], -fn[1]};
    for (int k = 0; k < 5; k++) rw(ENP(uw, -6 - k * 5), u, nrm, 9.0, 1.2, 3.6, CK_GLASS, 0.08);
  }
}

}  // namespace geo
