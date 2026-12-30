// landmarks/paris/protestant.ts — egliseSuedoise (Église suédoise, rue Médéric). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <functional>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace egliseSuedoise_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:2448 the footprint ring and the frame
const std::vector<EN> SW_RING = {EN{-1.3, 1.9}, EN{-8.4, 11.6}, EN{-3.3, 15.3}, EN{3.1, 20.1}, EN{8.3, 13.6}, EN{10.2, 11.2}, EN{11.0, 10.1}, EN{12.6, 8.2}, EN{18.5, 0.6}, EN{9.4, -6.1}, EN{7.4, -3.5}, EN{1.8, 3.9}, EN{-1.1, 1.7}};
constexpr EN SW_M = {13.95, -2.75};                 // protestant.ts:2449 middle of the gable edge on the street
constexpr EN SW_N = {0.593, -0.805};                // protestant.ts:2450 its outward normal (towards rue Médéric)
const Rgb SW_BRICK = {0.56, 0.27, 0.19};            // protestant.ts:2451
const Rgb SW_TILE = {0.68, 0.31, 0.18};             // protestant.ts:2452
const Rgb SW_STONE = {0.80, 0.72, 0.54};            // protestant.ts:2453
const Rgb SW_GRANITE = {0.55, 0.50, 0.46};          // protestant.ts:2454
const Rgb SW_COPPER = {0.40, 0.52, 0.46};           // protestant.ts:2455
const Rgb SW_GLASS = {0.18, 0.21, 0.28};            // protestant.ts:2456
const Rgb SW_GOLD = {0.85, 0.68, 0.22};             // protestant.ts:2457
constexpr double SW_T0 = -5.6, SW_T1 = 5.1;         // protestant.ts:2458 nave walls, across
constexpr double SW_B1 = 24.7;                      // protestant.ts:2459 nave length
constexpr double SW_EAVE = 11.0;                    // protestant.ts:2460 nave wall top
constexpr double SW_RIDGE = 21.0;                   // protestant.ts:2461 roof ridge (steep: ~62 degrees)
constexpr double SW_COPING = 0.45;                  // protestant.ts:2462 stone rake coping, vertical depth
constexpr double SW_FRONT_WIN_W = 1.9, SW_FRONT_WIN_Y0 = 8.0, SW_FRONT_WIN_H = 6.4;   // protestant.ts:2463
constexpr int SW_BAYS = 5;                          // protestant.ts:2464 flank windows: first centre and spacing along b
constexpr double SW_BAY0 = 3.0, SW_BAY_PITCH = 4.2;   // protestant.ts:2464
constexpr double SW_WIN_W = 1.5, SW_WIN_Y0 = 4.6, SW_WIN_H = 5.2;   // protestant.ts:2465
constexpr double SW_TOWER_B0 = 12.7, SW_TOWER_B1 = 16.5;   // protestant.ts:2466 tower along the nave
constexpr double SW_TOWER_T0 = -9.4;                // protestant.ts:2467 and out to the flank (its east face is the nave wall)
constexpr double SW_TOWER_SHAFT = 25.0;             // protestant.ts:2468 top of the shaft
constexpr double SW_TOWER_BELFRY = 27.0;            // protestant.ts:2469 top of the belfry stage
constexpr double SW_TOWER_CAP = 29.5;               // protestant.ts:2470 copper cap top
constexpr double SW_TOWER_TIP = 38.0;               // protestant.ts:2471 spire tip
constexpr double SW_ANNEX_H = 6.5;                  // protestant.ts:2472 the low annex behind the tower
constexpr double SW_PLINTH = 1.1;                   // protestant.ts:2473 granite base
constexpr double SW_OFF = 0.04;                     // protestant.ts:2490 OFF

}  // namespace egliseSuedoise_ts

// protestant.ts:2475 egliseSuedoise
inline void egliseSuedoise(MeshBuilder& out, const Fit& fit) {
  using namespace egliseSuedoise_ts;
  const enframe::Frame F = enframe::registerRing(SW_RING, fit);   // protestant.ts:2476
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:2476
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:2477 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  const EN bu = {-SW_N[0], -SW_N[1]};                  // protestant.ts:2478 along the nave; to the viewer's right at the front
  const EN tv = {-SW_N[1], SW_N[0]};                   // protestant.ts:2479
  auto EN_ = [&](double t, double b) -> EN { return {SW_M[0] + tv[0] * t + bu[0] * b, SW_M[1] + tv[1] * t + bu[1] * b}; };   // protestant.ts:2481
  auto P = [&](double t, double b, double y) -> V3 { const EN p = EN_(t, b); return {p[0], p[1], y}; };   // protestant.ts:2482
  auto rect = [&](double t0, double t1, double b0, double b1) -> std::vector<EN> { return {EN_(t0, b0), EN_(t1, b0), EN_(t1, b1), EN_(t0, b1)}; };   // protestant.ts:2483
  const V3 nf = {SW_N[0], SW_N[1], 0}, nb = {bu[0], bu[1], 0}, nr = {tv[0], tv[1], 0}, nl = {-tv[0], -tv[1], 0};   // protestant.ts:2484
  const double tc = (SW_T0 + SW_T1) / 2;   // protestant.ts:2485
  const double OFF = SW_OFF;   // protestant.ts:2486
  using Map = std::function<V3(double, double)>;
  // a round-headed window or panel standing on a wall: map(u, y) puts a point on the wall, uc the centre
  auto roundWin = [&](const Map& map, const V3& hint, double uc, double y0, double w, double h, const Rgb& col) {   // protestant.ts:2489
    const double r = w / 2, ys = y0 + h - r;
    std::vector<V3> pts = {map(uc - r, y0), map(uc + r, y0), map(uc + r, ys)};
    for (int i = 1; i < 8; i++) { const double a = (double(i) / 8) * protestant_ts::PI; pts.push_back(map(uc + r * jsCos(a), ys + r * jsSin(a))); }
    pts.push_back(map(uc - r, ys));
    poly(pts, col, hint);
  };
  auto win = [&](const Map& map, const V3& hint, double uc, double y0, double w, double h) {   // protestant.ts:2497
    roundWin([&](double u, double y) -> V3 { const V3 p = map(u, y); return {p[0] + hint[0] * 0.02, p[1] + hint[1] * 0.02, p[2]}; }, hint, uc, y0 - 0.2, w + 0.5, h + 0.3, SW_STONE);
    roundWin([&](double u, double y) -> V3 { const V3 p = map(u, y); return {p[0] + hint[0] * 0.06, p[1] + hint[1] * 0.06, p[2]}; }, hint, uc, y0, w, h, SW_GLASS);
  };

  // ---- the nave, the tower and the low annex   (protestant.ts:2501)
  pr(rect(SW_T0, SW_T1, 0, SW_B1), 0.0, SW_EAVE, SW_BRICK, std::nullopt, 3, 0.05);   // protestant.ts:2502
  pr(rect(SW_TOWER_T0, SW_T0, SW_TOWER_B0, SW_TOWER_B1), 0.0, SW_TOWER_SHAFT, SW_BRICK, SW_STONE, 3, 0.05);   // protestant.ts:2503
  pr(rect(SW_TOWER_T0, SW_T0, SW_TOWER_B1, SW_B1), 0.0, SW_ANNEX_H, SW_BRICK, SW_TILE, 3, 0.05);   // protestant.ts:2504
  // ---- the roof: two steep terracotta slopes, brick gables at both ends, stone raking copings at the street end   (protestant.ts:2505)
  auto slope = [&](double t0, const V3& hint) { poly({P(t0, 0, SW_EAVE), P(t0, SW_B1, SW_EAVE), P(tc, SW_B1, SW_RIDGE), P(tc, 0, SW_RIDGE)}, SW_TILE, hint); };   // protestant.ts:2506
  slope(SW_T0, V3{nl[0] * 0.6, nl[1] * 0.6, 0.8}); slope(SW_T1, V3{nr[0] * 0.6, nr[1] * 0.6, 0.8});   // protestant.ts:2506
  poly({P(SW_T0, 0, SW_EAVE), P(SW_T1, 0, SW_EAVE), P(tc, 0, SW_RIDGE)}, SW_BRICK, nf);   // protestant.ts:2507
  poly({P(SW_T0, SW_B1, SW_EAVE), P(SW_T1, SW_B1, SW_EAVE), P(tc, SW_B1, SW_RIDGE)}, SW_BRICK, nb);   // protestant.ts:2508
  for (const double t0 : {SW_T0, SW_T1}) {   // protestant.ts:2509
    poly({P(t0, -OFF, SW_EAVE), P(tc, -OFF, SW_RIDGE), P(tc, -OFF, SW_RIDGE - SW_COPING), P(t0, -OFF, SW_EAVE - SW_COPING)}, SW_STONE, nf);   // protestant.ts:2510
    poly({P(t0, SW_B1 + OFF, SW_EAVE), P(tc, SW_B1 + OFF, SW_RIDGE), P(tc, SW_B1 + OFF, SW_RIDGE - SW_COPING), P(t0, SW_B1 + OFF, SW_EAVE - SW_COPING)}, SW_STONE, nb);   // protestant.ts:2511
  }
  pr(rect(tc - 0.12, tc + 0.12, 0.05, 0.3), SW_RIDGE, SW_RIDGE + 1.7, SW_GOLD, SW_GOLD);   // protestant.ts:2513 the gilt finial on the gable
  // ---- the street gable: granite base, one tall round-headed window, a stone string course under the eaves   (protestant.ts:2514)
  poly({P(SW_T0, -OFF, 0), P(SW_T1, -OFF, 0), P(SW_T1, -OFF, SW_PLINTH), P(SW_T0, -OFF, SW_PLINTH)}, SW_GRANITE, nf);   // protestant.ts:2515
  poly({P(SW_T0, -OFF, SW_EAVE - 0.5), P(SW_T1, -OFF, SW_EAVE - 0.5), P(SW_T1, -OFF, SW_EAVE - 0.2), P(SW_T0, -OFF, SW_EAVE - 0.2)}, SW_STONE, nf);   // protestant.ts:2516
  win([&](double u, double y) -> V3 { return P(u, -OFF, y); }, nf, tc, SW_FRONT_WIN_Y0, SW_FRONT_WIN_W, SW_FRONT_WIN_H);   // protestant.ts:2517
  // ---- the flanks: a rank of round-headed windows (the south-west flank only where the tower and annex do not cover it)   (protestant.ts:2518)
  for (int i = 0; i < SW_BAYS; i++) {   // protestant.ts:2519
    const double b = SW_BAY0 + i * SW_BAY_PITCH;   // protestant.ts:2520
    win([&](double u, double y) -> V3 { return P(SW_T1 + OFF, u, y); }, nr, b, SW_WIN_Y0, SW_WIN_W, SW_WIN_H);   // protestant.ts:2521
    if (b + SW_WIN_W < SW_TOWER_B0 - 0.4) win([&](double u, double y) -> V3 { return P(SW_T0 - OFF, u, y); }, nl, b, SW_WIN_Y0, SW_WIN_W, SW_WIN_H);   // protestant.ts:2522
  }
  // ---- the tower: slit windows, a stone string course, a belfry stage, a flared copper cap and a needle spire   (protestant.ts:2524)
  const double tt0 = SW_TOWER_T0, tt1 = SW_T0, tb0 = SW_TOWER_B0, tb1 = SW_TOWER_B1;   // protestant.ts:2525
  struct TowerFace { std::array<double, 2> a, c; V3 h; };   // protestant.ts:2526
  const std::vector<TowerFace> faces = {
    TowerFace{{tt0, tb0}, {tt1, tb0}, nf}, TowerFace{{tt0, tb1}, {tt1, tb1}, nb}, TowerFace{{tt0, tb0}, {tt0, tb1}, nl},
  };   // protestant.ts:2527
  for (const TowerFace& f : faces) {   // protestant.ts:2529
    auto mid = [&](const std::array<double, 2>& p, const std::array<double, 2>& q, double s) -> EN { return EN_(p[0] + (q[0] - p[0]) * s, p[1] + (q[1] - p[1]) * s); };   // protestant.ts:2530
    auto o = [&](const EN& p, double y) -> V3 { return {p[0] + f.h[0] * OFF, p[1] + f.h[1] * OFF, y}; };   // protestant.ts:2531
    const EN cx = mid(f.a, f.c, 0.5);   // protestant.ts:2532
    const EN ux = {(EN_(f.c[0], f.c[1])[0] - EN_(f.a[0], f.a[1])[0]) / 3.8, (EN_(f.c[0], f.c[1])[1] - EN_(f.a[0], f.a[1])[1]) / 3.8};   // protestant.ts:2532
    auto at = [&](double du, double y) -> V3 { return o({cx[0] + ux[0] * du, cx[1] + ux[1] * du}, y); };   // protestant.ts:2533
    for (const std::array<double, 2>& yr : std::vector<std::array<double, 2>>{{8, 11.5}, {15, 18.5}, {20, 23}}) poly({at(-0.1, yr[0]), at(0.1, yr[0]), at(0.1, yr[1]), at(-0.1, yr[1])}, SW_GLASS, f.h);   // protestant.ts:2534
    poly({at(-1.9, SW_TOWER_SHAFT - 0.7), at(1.9, SW_TOWER_SHAFT - 0.7), at(1.9, SW_TOWER_SHAFT), at(-1.9, SW_TOWER_SHAFT)}, SW_STONE, f.h);   // protestant.ts:2535 string course
    for (const double du : {-0.9, 0.0, 0.9}) poly({at(du - 0.25, 25.6), at(du + 0.25, 25.6), at(du + 0.25, 26.6), at(du - 0.25, 26.6)}, Rgb{0.28, 0.42, 0.36}, f.h);   // protestant.ts:2536 belfry louvres
  }
  pr(rect(tt0, tt1, tb0, tb1), SW_TOWER_SHAFT, SW_TOWER_BELFRY, tone(SW_BRICK, 1.05), SW_STONE, 3, 0.05);   // protestant.ts:2538
  const double cx = (tt0 + tt1) / 2, cb = (tb0 + tb1) / 2, hw = (tt1 - tt0) / 2;   // protestant.ts:2539
  auto sq = [&](double r, double y) -> std::vector<V3> { return {P(cx - r, cb - r, y), P(cx + r, cb - r, y), P(cx + r, cb + r, y), P(cx - r, cb + r, y)}; };   // protestant.ts:2540
  auto frustum = [&](double r0, double y0, double r1, double y1, const Rgb& col) {   // protestant.ts:2541
    const std::vector<V3> A = sq(r0, y0), B = sq(r1, y1);
    for (int k = 0; k < 4; k++) {   // protestant.ts:2542
      const int k2 = (k + 1) % 4;
      const V3 c0 = P(cx, cb, 0);
      const V3 m = {(A[k][0] + A[k2][0]) / 2 - c0[0], (A[k][1] + A[k2][1]) / 2 - c0[1], 0};   // protestant.ts:2543
      poly({A[k], A[k2], B[k2], B[k]}, col, V3{m[0], m[1], 0.3});   // protestant.ts:2544
    }
  };
  frustum(hw, SW_TOWER_BELFRY, hw * 0.55, SW_TOWER_CAP, SW_COPPER);   // protestant.ts:2548
  const V3 tip = P(cx, cb, SW_TOWER_TIP);   // protestant.ts:2549
  frustum(hw * 0.55, SW_TOWER_CAP, hw * 0.28, SW_TOWER_CAP + 0.4, tone(SW_COPPER, 0.8));   // protestant.ts:2550
  const std::vector<V3> sb = sq(hw * 0.28, SW_TOWER_CAP + 0.4);   // protestant.ts:2551
  for (int k = 0; k < 4; k++) {   // protestant.ts:2552
    const int k2 = (k + 1) % 4;
    const V3 c0 = P(cx, cb, 0);
    const V3 m = {(sb[k][0] + sb[k2][0]) / 2 - c0[0], (sb[k][1] + sb[k2][1]) / 2 - c0[1], 0};   // protestant.ts:2553
    poly({sb[k], sb[k2], tip}, tone(SW_COPPER, 0.9), V3{m[0], m[1], 0.5});   // protestant.ts:2554
  }
}

}  // namespace geo
