// landmarks/paris/citeu/fondation-deutsch.ts — the Fondation Deutsch de la Meurthe (Pavillon Appell ranges) and the Pavillon Poincare (Fondation Emile et Louise),
// plus the shared exports other Cite U files import (BRICK, STONE, SLATE, GLASS, G, FL, LEVELS, EAVES, windowAt, range, gable). `// fondation-deutsch.ts:N` tags.
// block() is batch2_tag::block, qualified at every call (ADL also finds geo::block). Names live in geo::citeu_deutsch_ts. `wall === BRICK` (TS identity) is a value comparison here.
#pragma once
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_batch2_fronts.hpp"

namespace geo {
namespace citeu_deutsch_ts {

using palaces::rectOn;

// fondation-deutsch.ts:15-16
inline const Rgb BRICK = hex("#c9a77c"), STONE = hex("#e2d8c2"), SLATE = hex("#4d5058"), GLASS = hex("#2f363d");
inline const Rgb CLOCK = hex("#a2483a"), FRAME_C = hex("#d9d2c0");
inline const double brick = surfaceTag("brick");
// fondation-deutsch.ts:19-23
constexpr double G = 3.4, FL = 3.0, LEVELS = 3, EAVES = G + (LEVELS - 1) * FL;
constexpr double WIN_W = 1.1, WIN_H = 1.7, BAY = 3.2, FRAME = 0.14, PLINTH = 0.8;
constexpr double ROOF_H = 7, GABLE_W = 6.5, GABLE_H = 5.5, GABLE_PROUD = 0.5, COPE_BACK = 0.15;
constexpr double TURRET_ROOF = 4.5;

using Box = std::array<double, 4>;  // x0, x1, z0, z1
struct FaceRow { Face f; double plane, t0, t1; };

// fondation-deutsch.ts:30
inline std::array<FaceRow, 4> faces(const Box& b) {
  return {{{Face::mz, b[2], b[0], b[1]}, {Face::pz, b[3], b[0], b[1]}, {Face::mx, b[0], b[2], b[3]}, {Face::px, b[1], b[2], b[3]}}};
}
inline bool isNeg(Face f) { return f == Face::mz || f == Face::mx; }   // f[0] === '-'
inline bool isZ(Face f) { return f == Face::mz || f == Face::pz; }     // f[1] === 'z'
inline bool eqRgb(const Rgb& a, const Rgb& b) { return a[0] == b[0] && a[1] == b[1] && a[2] == b[2]; }

// fondation-deutsch.ts:34
inline void windowAt(MeshBuilder& out, Face f, double plane, double t, double y, double w = WIN_W, double h = WIN_H, const Rgb& frame = FRAME_C, double fw = FRAME) {
  rectOn(out, f, plane, t - w / 2 - fw, t + w / 2 + fw, y - fw, y + h + fw, frame, 0.04);
  rectOn(out, f, plane, t - w / 2, t + w / 2, y, y + h, GLASS, 0.07);
}

// fondation-deutsch.ts:40 a brick range with stone plinth and string course, windows on every face not skipped, and a slate roof
inline void range(MeshBuilder& out, double y, const Box& b, bool ridgeX, const std::vector<Face>& skip = {}, double eaves = EAVES, double roofH = ROOF_H,
                  const Rgb& wall = BRICK, const Rgb& frame = FRAME_C, double fw = FRAME) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  batch2_tag::block(out, x0, x1, z0, z1, y, y + eaves, wall, eqRgb(wall, BRICK) ? brick : 0);
  batch2_tag::block(out, x0 - 0.08, x1 + 0.08, z0 - 0.08, z1 + 0.08, y, y + PLINTH, STONE);
  batch2_tag::block(out, x0 - 0.06, x1 + 0.06, z0 - 0.06, z1 + 0.06, y + G - 0.2, y + G, STONE);
  batch2_tag::block(out, x0 - 0.1, x1 + 0.1, z0 - 0.1, z1 + 0.1, y + eaves - 0.3, y + eaves, STONE);
  for (const FaceRow& r : faces(b)) {
    bool skipped = false;
    for (Face s : skip) if (s == r.f) skipped = true;
    if (skipped) continue;
    const double n = jsMax(1, std::floor((r.t1 - r.t0 - 1) / BAY)), step = (r.t1 - r.t0) / n;
    const double levels = jsRound((eaves - G) / FL) + 1;
    for (int i = 0; i < n; i++) {
      for (int s = 0; s < levels; s++) windowAt(out, r.f, r.plane, r.t0 + step * (i + 0.5), y + (s == 0 ? 1.1 : G + (s - 1) * FL + 0.55), WIN_W, WIN_H, frame, fw);
    }
  }
  const double o = 0.4;
  roof(out, x0 - o, x1 + o, z0 - o, z1 + o, y + eaves, roofH, ridgeX ? 0 : (x1 - x0) / 2 + o, ridgeX ? (z1 - z0) / 2 + o : 0, SLATE);
}

// fondation-deutsch.ts:62 a stone-coped cross gable standing proud of a face, with a tall mullioned window up into it
inline void gable(MeshBuilder& out, double y, Face f, double plane, double t, double w = GABLE_W, double h = GABLE_H) {
  const double s = isNeg(f) ? -1 : 1, yr = y + EAVES, hw = w / 2;
  const double n0 = plane + s * GABLE_PROUD, n1 = plane - s * 3;
  const double lo = jsMin(n0, n1), hi = jsMax(n0, n1);
  const bool along = !isZ(f) ? false : true;  // f[1] === 'z'
  auto bx = [&](double a, double b, double c, double d) -> Box { return along ? Box{a, b, c, d} : Box{c, d, a, b}; };
  const Box A = bx(t - hw, t + hw, lo, hi);
  batch2_tag::block(out, A[0], A[1], A[2], A[3], y, yr, BRICK, brick);
  // brick gable triangle at the face; the stone coping sits just behind it, showing only as a rim
  const double back = n0 - s * COPE_BACK, lo2 = jsMin(back, n1), hi2 = jsMax(back, n1);
  const Box W = bx(t - hw, t + hw, jsMin(n0, back), jsMax(n0, back));
  roof(out, W[0], W[1], W[2], W[3], yr - 0.01, h, along ? hw : 0, along ? 0 : hw, BRICK);
  const Box C = bx(t - hw - 0.3, t + hw + 0.3, jsMin(back, back - s * 0.2), jsMax(back, back - s * 0.2));
  roof(out, C[0], C[1], C[2], C[3], yr - 0.2, h + 0.3, along ? hw + 0.3 : 0, along ? 0 : hw + 0.3, STONE);
  const Box R = bx(t - hw - 0.2, t + hw + 0.2, lo2, hi2);
  roof(out, R[0], R[1], R[2], R[3], yr - 0.1, h, along ? hw + 0.2 : 0, along ? 0 : hw + 0.2, SLATE);
  for (int s2 = 0; s2 <= LEVELS; s2++) {
    const double ys = y + (s2 == 0 ? 1.1 : G + (s2 - 1) * FL + 0.55);
    windowAt(out, f, n0, t, ys, s2 == LEVELS ? 1.0 : 2.2);
  }
}

// fondation-deutsch.ts:88 the Pavillon Appell: plain gabled brick ranges
inline const Box MAIN = {-14.3, 14.4, -5.2, 8.2};
inline const Box FRONT = {-7.6, 7.6, -9.5, -5.2};
inline const Box BACK = {-7.2, 9.3, 8.2, 12.4};
inline const std::vector<std::pair<Face, double>> MAIN_GABLES = {{Face::mz, -11}, {Face::mz, 11}, {Face::pz, -11}, {Face::mx, 1.5}, {Face::px, 1.5}};

inline void fondationDeutschMeurthe(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  range(out, y, MAIN, true);
  range(out, y, FRONT, false, {Face::pz});
  range(out, y, BACK, true, {Face::mz}, EAVES - FL);
  gable(out, y, Face::mz, FRONT[2], 0);
  for (const auto& g : MAIN_GABLES) {
    const Face f = g.first;
    const double plane = f == Face::mz ? MAIN[2] : f == Face::pz ? MAIN[3] : f == Face::mx ? MAIN[0] : MAIN[1];
    gable(out, y, f, plane, g.second);
  }
}

// fondation-deutsch.ts:112 the Pavillon Poincare (Fondation Emile et Louise): the main house
inline const Box P_NORTH = {-9.3, 8.0, 1.6, 9.5};
inline const Box P_MID = {-3.0, 7.6, -4.2, 1.6};
inline const Box P_SOUTH = {-3.1, 7.5, -16.0, -4.2};
inline const std::array<double, 3> P_STAIR = {-3.4, -7.3, 1.1};
inline const std::array<std::array<double, 2>, 2> P_TURRETS = {{{-5.2, 9.4}, {4.0, 9.4}}};
constexpr double P_BAY_T = -0.6;
inline const std::vector<std::pair<Face, double>> P_GABLES = {{Face::mx, 5.5}, {Face::mz, 2.2}, {Face::px, -10}};
inline const std::array<double, 3> TOWER = {-6.4, 0.6, 2.2};
constexpr double P_TURRET_HW = 1.6, P_TURRET_H = EAVES + 2, P_BAY_W = 7;
constexpr double MERLON = 0.9, MERLON_H = 0.6;
inline const std::array<std::array<double, 2>, 2> CHIMNEYS = {{{-8.6, 5.5}, {7.3, 5.5}}};
constexpr double TOWER_H = 19, BELFRY_R = 2.0, BELFRY_H = 3.2, SPIRE_H = 9;

inline void fondationEmileLouise(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  range(out, y, P_NORTH, true);
  range(out, y, P_MID, false, {Face::pz, Face::mz});
  range(out, y, P_SOUTH, false, {Face::pz});
  const double sx = P_STAIR[0], sz = P_STAIR[1], sr = P_STAIR[2];
  turret(out, sx, sz, y + 0.01, y + EAVES + 1.5, sr, 3.5, BRICK, SLATE);
  const double zf = P_NORTH[3];
  for (const auto& tt : P_TURRETS) {  // square stone turrets
    const double x = tt[0];
    const double tx0 = x - P_TURRET_HW, tx1 = x + P_TURRET_HW, tz0 = zf - 1.5, tz1 = zf + 1.2;
    batch2_tag::block(out, tx0, tx1, tz0, tz1, y, y + P_TURRET_H, STONE);
    for (double yy : {1.4, G + 0.6, G + FL + 0.6}) rectOn(out, Face::pz, tz1, x - 0.3, x + 0.3, y + yy, y + yy + 1.6, GLASS, 0.07);
    roof(out, tx0 - 0.2, tx1 + 0.2, tz0 - 0.2, tz1 + 0.2, y + P_TURRET_H, TURRET_ROOF, P_TURRET_HW + 0.2, 1.55, SLATE);
  }
  for (double x = P_NORTH[0] + 0.5; x < P_NORTH[1] - 0.5; x += MERLON * 2) {  // stepped parapet
    if (std::fabs(x - P_BAY_T) < P_BAY_W / 2 + 0.5) continue;
    batch2_tag::block(out, x, x + MERLON, zf - 0.3, zf + 0.12, y + EAVES, y + EAVES + MERLON_H, STONE);
  }
  for (const auto& ch : CHIMNEYS) batch2_tag::block(out, ch[0] - 0.6, ch[0] + 0.6, ch[1] - 0.4, ch[1] + 0.4, y + EAVES, y + EAVES + ROOF_H + 1.2, BRICK, brick);
  // the central gable: a huge mullioned window stepped up into it, over a balustraded balcony
  gable(out, y, Face::pz, zf, P_BAY_T, P_BAY_W, 7.5);
  const double bf = zf + GABLE_PROUD;
  rectOn(out, Face::pz, bf, P_BAY_T - 2.6, P_BAY_T + 2.6, y + G + 0.4, y + EAVES + 1.5, STONE, 0.05);
  rectOn(out, Face::pz, bf, P_BAY_T - 2.3, P_BAY_T + 2.3, y + G + 0.6, y + EAVES + 0.6, GLASS, 0.08);
  rectOn(out, Face::pz, bf, P_BAY_T - 1.2, P_BAY_T + 1.2, y + EAVES + 0.6, y + EAVES + 2.6, GLASS, 0.08);
  for (double d : {-1.15, 0.0, 1.15}) rectOn(out, Face::pz, bf, P_BAY_T + d - 0.07, P_BAY_T + d + 0.07, y + G + 0.6, y + EAVES + (d != 0 ? 0.6 : 2.6), STONE, 0.1);
  batch2_tag::block(out, P_BAY_T - 3, P_BAY_T + 3, bf, bf + 1.3, y + G - 0.35, y + G, STONE);  // balcony slab
  batch2_tag::block(out, P_BAY_T - 3, P_BAY_T + 3, bf + 1.15, bf + 1.3, y + G, y + G + 1, STONE);  // balustrade
  for (double d : {-2.4, 2.4}) batch2_tag::block(out, P_BAY_T + d - 0.25, P_BAY_T + d + 0.25, bf, bf + 1.2, y + G - 1.2, y + G - 0.35, STONE);
  rectOn(out, Face::pz, bf, P_BAY_T - 0.8, P_BAY_T + 0.8, y, y + 2.8, GLASS, 0.08);  // the door
  for (double d : {-2.0, 2.0}) rectOn(out, Face::pz, bf, P_BAY_T + d - 0.5, P_BAY_T + d + 0.5, y + 0.9, y + 2.6, GLASS, 0.08);
  for (const auto& g : P_GABLES) {
    const Face f = g.first;
    const double plane = f == Face::mx ? P_NORTH[0] : f == Face::px ? P_SOUTH[1] : P_SOUTH[2];
    gable(out, y, f, plane, g.second);
  }
  // the clock tower: brick shaft with two clock faces, open belfry with corner pinnacles, tall slate spire
  const double tx = TOWER[0], tz = TOWER[1], th = TOWER[2], yt = y + TOWER_H;
  batch2_tag::block(out, tx - th, tx + th, tz - th, tz + th, y, yt, BRICK, brick);
  batch2_tag::block(out, tx - th - 0.25, tx + th + 0.25, tz - th - 0.25, tz + th + 0.25, yt - 0.5, yt, STONE);
  for (const FaceRow& r : faces({tx - th, tx + th, tz - th, tz + th})) {
    const double c = isZ(r.f) ? tx : tz;
    if (r.f == Face::pz || r.f == Face::mx) rectOn(out, r.f, r.plane, c - 1.1, c + 1.1, yt - 4, yt - 1.8, CLOCK, 0.06);
  }
  batch2_tag::block(out, tx - BELFRY_R, tx + BELFRY_R, tz - BELFRY_R, tz + BELFRY_R, yt, yt + BELFRY_H, BRICK, brick);
  for (const FaceRow& r : faces({tx - BELFRY_R, tx + BELFRY_R, tz - BELFRY_R, tz + BELFRY_R})) {
    const double c = isZ(r.f) ? tx : tz;
    for (double d : {-0.7, 0.7}) rectOn(out, r.f, r.plane, c + d - 0.3, c + d + 0.3, yt + 0.6, yt + BELFRY_H - 0.5, GLASS, 0.07);
  }
  roof(out, tx - BELFRY_R - 0.3, tx + BELFRY_R + 0.3, tz - BELFRY_R - 0.3, tz + BELFRY_R + 0.3, yt + BELFRY_H, SPIRE_H, BELFRY_R + 0.3, BELFRY_R + 0.3, SLATE);
  for (int dx : {-1, 1}) for (int dz : {-1, 1}) pinnacle(out, tx + dx * th, tz + dz * th, yt, 2.2, 0.5, STONE);
}

}  // namespace citeu_deutsch_ts

inline void fondationDeutschMeurthe(MeshBuilder& out, const Fit& fit) { citeu_deutsch_ts::fondationDeutschMeurthe(out, fit); }
inline void fondationEmileLouise(MeshBuilder& out, const Fit& fit) { citeu_deutsch_ts::fondationEmileLouise(out, fit); }

}  // namespace geo
