// landmarks/paris/protestant.ts — templePlaisance (Temple protestant de Plaisance, rue de l'Ouest). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace templePlaisance_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:1380-1405 the ring and photo-measured constants (E/N metres from the hull-registered origin)
const std::vector<EN> PL_RING_V = {EN{-1112.6, -2927.3}, EN{-1104.5, -2918.7}, EN{-1122.2, -2898.0}, EN{-1129.9, -2889.2}, EN{-1131.5, -2890.5}, EN{-1138.1, -2896.1}, EN{-1130.7, -2905.2}, EN{-1127.5, -2909.0}};
constexpr EN PL_FA = {-1138.1, -2896.1}, PL_FB = {-1129.9, -2889.2};   // protestant.ts:1388 front, SW to NE (outward = north-west, onto rue de l'Ouest)
const Rgb PL_STONE = {0.78, 0.69, 0.50};        // protestant.ts:1389
const Rgb PL_SLATE = {0.30, 0.31, 0.34};        // protestant.ts:1390
const Rgb PL_GLASS = {0.13, 0.16, 0.21};        // protestant.ts:1391
const Rgb PL_BLACK = {0.07, 0.09, 0.08};        // protestant.ts:1392
const Rgb PL_BLUE = {0.12, 0.38, 0.50};         // protestant.ts:1393
constexpr double PL_M = 0.024;                  // protestant.ts:1394 metres per photo pixel, vertical
constexpr double PL_MX = 0.0228;                // protestant.ts:1395 and horizontal (466 px across the 10.7 m front)
constexpr double PL_GROUND = 730;               // protestant.ts:1396 photo y of the pavement
constexpr double PL_CX = 237;                   // protestant.ts:1397 photo x of the centre line
constexpr double PL_EAVES_H = 13.6;             // protestant.ts:1398 side walls and the gable's shoulders
constexpr double PL_PEAK_H = 16.6;              // protestant.ts:1399
constexpr double PL_NAVE_H = 13.2;              // protestant.ts:1400
constexpr double PL_RIDGE = 3.6;                // protestant.ts:1401
constexpr double PL_DOOR_W = 2.4, PL_DOOR_H = 5.6;   // protestant.ts:1402
const std::vector<std::pair<double, Rgb>> PL_DOORS = {{62, PL_BLACK}, {237, PL_BLACK}, {410, PL_BLUE}};   // protestant.ts:1403
const std::vector<double> PL_LOWER_WIN = {87, 237, 385};   // protestant.ts:1404
const std::vector<double> PL_UPPER_WIN = {112, 237, 358};  // protestant.ts:1404
const std::vector<double> PL_STRIPS = {30, 175, 310, 445}; // protestant.ts:1405

}  // namespace templePlaisance_ts

// protestant.ts:1406 templePlaisance
inline void templePlaisance(MeshBuilder& out, const Fit& fit) {
  using namespace templePlaisance_ts;
  const enframe::Frame F = enframe::registerRing(PL_RING_V, fit);   // protestant.ts:1407
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:1407
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:1408 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  const double L = jsHypot({PL_FB[0] - PL_FA[0], PL_FB[1] - PL_FA[1]});   // protestant.ts:1409
  const EN fu = {(PL_FB[0] - PL_FA[0]) / L, (PL_FB[1] - PL_FA[1]) / L}, fn = {-fu[1], fu[0]};   // protestant.ts:1410
  auto EN_ = [&](double u, double v) -> EN { return {PL_FA[0] + fu[0] * u + fn[0] * v, PL_FA[1] + fu[1] * u + fn[1] * v}; };   // protestant.ts:1411 (TS EN)
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };   // protestant.ts:1412
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };   // protestant.ts:1413
  const V3 hint = {fn[0], fn[1], 0};   // protestant.ts:1414
  const double W = L, mid = W / 2;   // protestant.ts:1414
  const Rgb stone = PL_STONE;   // protestant.ts:1415
  // photo x (right = viewer's right, i.e. toward the SW end, u = 0) to u   (protestant.ts:1416)
  auto uOfX = [&](double px) -> double { return mid - (px - PL_CX) * PL_MX; };
  auto yOf = [&](double py) -> double { return (PL_GROUND - py) * PL_M; };   // protestant.ts:1417
  auto uOf = [&](double e, double n) -> double { return (e - PL_FA[0]) * fu[0] + (n - PL_FA[1]) * fu[1]; };   // protestant.ts:1418
  double depth = 0;   // protestant.ts:1419
  for (const EN& q : PL_RING_V) depth = jsMax(depth, -((q[0] - PL_FA[0]) * fn[0] + (q[1] - PL_FA[1]) * fn[1]));

  // ---- nave walls and slate roof along the long axis, front block, pediment   (protestant.ts:1421)
  pr(PL_RING_V, 0, PL_NAVE_H, tone(stone, 0.9), PL_SLATE, 0.9, 0.12);   // protestant.ts:1422
  pr(rect(0.3, W - 0.3, -(depth - 0.2), -0.2), PL_NAVE_H - 0.1, [&](double e, double n) { return PL_NAVE_H + PL_RIDGE * jsMax(0, 1 - std::fabs(uOf(e, n) - mid) / (mid - 0.3)); }, PL_SLATE, tone(PL_SLATE, 0.9));   // protestant.ts:1423
  pr(rect(0, W, -1.2, 0), 0, PL_EAVES_H, tone(stone, 1.0), tone(stone, 0.9));   // protestant.ts:1424
  pr(rect(0, W, -1.0, 0.18), PL_EAVES_H - 0.45, PL_EAVES_H, tone(stone, 1.1), tone(stone, 0.85));   // protestant.ts:1425 eaves cornice
  pr(rect(0, W, -1.0, -0.05), PL_EAVES_H - 0.1, [&](double e, double n) { return PL_EAVES_H + (PL_PEAK_H - PL_EAVES_H) * jsMax(0, 1 - std::fabs(uOf(e, n) - mid) / mid); }, tone(stone, 1.0), PL_SLATE, 0.8, 0.2);   // protestant.ts:1426
  {   // protestant.ts:1427 raking cornice: two bands up the pediment slopes
    auto rake = [&](double u0, double u1, double y0, double y1) {   // protestant.ts:1428
      const double t = 0.3;
      poly({P(u0, 0.16, y0), P(u1, 0.16, y1), P(u1, 0.16, y1 + t), P(u0, 0.16, y0 + t)}, tone(stone, 1.12), hint);
    };
    rake(0, mid, PL_EAVES_H, PL_PEAK_H); rake(W, mid, PL_EAVES_H, PL_PEAK_H);   // protestant.ts:1431
    pr(rect(mid - 0.12, mid + 0.12, -0.3, 0.05), PL_PEAK_H, PL_PEAK_H + 1.1, tone(stone, 1.05), tone(stone, 0.95));   // protestant.ts:1432 cross finial
    pr(rect(mid - 0.45, mid + 0.45, -0.3, 0.05), PL_PEAK_H + 0.6, PL_PEAK_H + 0.85, tone(stone, 1.05), tone(stone, 0.95));   // protestant.ts:1433
  }
  poly({P(0, 0.12, 0), P(W, 0.12, 0), P(W, 0.12, 0.8), P(0, 0.12, 0.8)}, tone(stone, 0.78), hint);   // protestant.ts:1435 plinth
  for (const std::array<double, 3>& hwk : std::array<std::array<double, 3>, 3>{{{yOf(425), 0.5, 1.12}, {yOf(405), 0.35, 1.1}, {yOf(160), 0.3, 1.1}}})   // protestant.ts:1436
    poly({P(0, 0.14, hwk[0]), P(W, 0.14, hwk[0]), P(W, 0.14, hwk[0] + hwk[1]), P(0, 0.14, hwk[0] + hwk[1])}, tone(stone, hwk[2]), hint);   // protestant.ts:1437 string courses
  for (const double px : PL_STRIPS) {   // protestant.ts:1438 flat pilaster strips
    const double u = uOfX(px), w = (px == 175 || px == 310) ? 0.5 : 0.4;   // protestant.ts:1439
    pr(rect(u - w / 2, u + w / 2, 0, 0.2), 0, PL_EAVES_H, tone(stone, 1.06), tone(stone, 0.9));   // protestant.ts:1440
  }
  {   // protestant.ts:1442 inscription band over the middle door (TS loops over the single pair [175, 305])
    const double ua = uOfX(305), ub = uOfX(175);
    poly({P(ua, 0.2, yOf(445)), P(ub, 0.2, yOf(445)), P(ub, 0.2, yOf(422)), P(ua, 0.2, yOf(422))}, tone(stone, 0.8), hint);   // protestant.ts:1443
  }
  { const double ua = uOfX(462), ub = uOfX(340);   // protestant.ts:1445
    poly({P(ua, 0.2, yOf(445)), P(ub, 0.2, yOf(445)), P(ub, 0.2, yOf(422)), P(ua, 0.2, yOf(422))}, tone(stone, 0.8), hint); }   // protestant.ts:1446

  // ---- doors: moulded round hood, dark leaf with a fanlight   (protestant.ts:1449)
  for (const std::pair<double, Rgb>& door : PL_DOORS) {   // protestant.ts:1450
    const double px = door.first;
    const Rgb& col = door.second;
    const EN c = EN_(uOfX(px), 0);   // protestant.ts:1451
    protestant_ts::ogive(T, c, fu, fn, 0.1, PL_DOOR_W + 1.0, PL_DOOR_H + 0.7, tone(stone, 1.14), 0.1);   // protestant.ts:1452
    protestant_ts::ogive(T, c, fu, fn, 0.12, PL_DOOR_W + 0.35, PL_DOOR_H + 0.15, tone(stone, 0.9), 0.14);   // protestant.ts:1453
    protestant_ts::ogive(T, c, fu, fn, 0.14, PL_DOOR_W, PL_DOOR_H, col, 0.2);   // protestant.ts:1454
    const double ua = uOfX(px) - PL_DOOR_W * 0.5, ub = uOfX(px) + PL_DOOR_W * 0.5;   // protestant.ts:1455
    poly({P(ua, 0.26, 3.6), P(ub, 0.26, 3.6), P(ub, 0.26, 3.8), P(ua, 0.26, 3.8)}, tone(col, 0.7), hint);   // protestant.ts:1456 transom bar
    poly({P(uOfX(px) - 0.05, 0.26, 0.15), P(uOfX(px) + 0.05, 0.26, 0.15), P(uOfX(px) + 0.05, 0.26, 3.6), P(uOfX(px) - 0.05, 0.26, 3.6)}, tone(col, 1.5), hint);   // protestant.ts:1457 meeting stile
  }

  // ---- windows   (protestant.ts:1461)
  auto sq = [&](double px, double wpx, double y0px, double y1px) {   // protestant.ts:1462
    const double u = uOfX(px), hw = (wpx * PL_MX) / 2, y0 = yOf(y0px), y1 = yOf(y1px);
    poly({P(u - hw - 0.18, 0.1, y0 - 0.15), P(u + hw + 0.18, 0.1, y0 - 0.15), P(u + hw + 0.18, 0.1, y1 + 0.12), P(u - hw - 0.18, 0.1, y1 + 0.12)}, tone(stone, 1.12), hint);   // protestant.ts:1463
    poly({P(u - hw, 0.14, y0), P(u + hw, 0.14, y0), P(u + hw, 0.14, y1), P(u - hw, 0.14, y1)}, PL_GLASS, hint);   // protestant.ts:1464
    for (const double f : {-0.33, 0.33}) poly({P(u + f * hw * 2 - 0.03, 0.17, y0), P(u + f * hw * 2 + 0.03, 0.17, y0), P(u + f * hw * 2 + 0.03, 0.17, y1), P(u + f * hw * 2 - 0.03, 0.17, y1)}, tone(stone, 1.0), hint);   // protestant.ts:1465
    const double ym = (y0 + y1) / 2;   // protestant.ts:1466
    poly({P(u - hw, 0.17, ym - 0.03), P(u + hw, 0.17, ym - 0.03), P(u + hw, 0.17, ym + 0.03), P(u - hw, 0.17, ym + 0.03)}, tone(stone, 1.0), hint);   // protestant.ts:1467
  };
  for (const double px : PL_LOWER_WIN) sq(px, 75, 405, 310);   // protestant.ts:1468
  for (const double px : PL_UPPER_WIN) {   // protestant.ts:1469 round-headed: a rect with a half-disc, under a hood arch
    const double u = uOfX(px), hw = 0.9, y0 = yOf(260), y1 = yOf(205), r = hw;   // protestant.ts:1470
    poly({P(u - hw - 0.2, 0.1, y0 - 0.12), P(u + hw + 0.2, 0.1, y0 - 0.12), P(u + hw + 0.2, 0.1, y1), P(u - hw - 0.2, 0.1, y1)}, tone(stone, 1.12), hint);   // protestant.ts:1471
    auto arc = [&](double rr, double off, const Rgb& col) {   // protestant.ts:1472
      std::vector<V3> pts = {P(u - rr, off, y0 - (rr == r ? 0 : 0.1))};
      pts.push_back(P(u + rr, off, y0 - (rr == r ? 0 : 0.1)));
      pts.push_back(P(u + rr, off, y1));
      for (int i = 1; i < 8; i++) { const double a = (double(i) / 8) * protestant_ts::PI; pts.push_back(P(u + jsCos(a) * rr, off, y1 + jsSin(a) * rr)); }
      pts.push_back(P(u - rr, off, y1));
      poly(pts, col, hint);
    };
    arc(r + 0.2, 0.1, tone(stone, 1.12));   // protestant.ts:1478
    arc(r, 0.14, PL_GLASS);   // protestant.ts:1479
    poly({P(u - 0.03, 0.17, y0), P(u + 0.03, 0.17, y0), P(u + 0.03, 0.17, y1 + r), P(u - 0.03, 0.17, y1 + r)}, tone(stone, 1.0), hint);   // protestant.ts:1480
    // protestant.ts:1481-1486 `hood` (raised label arch above) is defined in the TS but never called, so it is not translated
  }
  {   // protestant.ts:1488 oculus in the pediment
    const double uc = uOfX(PL_CX), cy = yOf(90), R = 0.75;   // protestant.ts:1489
    std::vector<V3> pts, ring;
    for (int i = 0; i < 20; i++) { const double a = (double(i) / 20) * protestant_ts::PI * 2; pts.push_back(P(uc + jsCos(a) * R, 0.2, cy + jsSin(a) * R)); ring.push_back(P(uc + jsCos(a) * R * 1.3, 0.17, cy + jsSin(a) * R * 1.3)); }
    poly(ring, tone(stone, 1.15), hint); poly(pts, tone(PL_GLASS, 1.3), hint);   // protestant.ts:1490
  }
}

}  // namespace geo
