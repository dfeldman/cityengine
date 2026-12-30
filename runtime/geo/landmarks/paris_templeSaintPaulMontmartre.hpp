// landmarks/paris/protestant.ts — templeSaintPaulMontmartre (Église luthérienne Saint-Paul de Montmartre, boulevard Barbès, Aug. Rey 1896).
// Line-by-line; `// protestant.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace templeSaintPaulMontmartre_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:1507-1530 the ring and photo-measured constants (E/N metres from the hull-registered origin)
const std::vector<EN> SPM_RING = {EN{1306.4, 3387.6}, EN{1329.6, 3387.4}, EN{1325.8, 3374.4}, EN{1324.8, 3370.9}, EN{1323.7, 3366.7}, EN{1323, 3364.3}, EN{1319.8, 3364.3}, EN{1319.9, 3374.4}, EN{1310.6, 3374.4}, EN{1310.5, 3366}, EN{1314.6, 3365.9}, EN{1314.6, 3364.4}, EN{1304.4, 3364.5}, EN{1304.4, 3375}, EN{1306.3, 3375}, EN{1306.3, 3377.1}, EN{1305.9, 3377.1}, EN{1305.9, 3378.6}, EN{1305.4, 3378.6}, EN{1305.5, 3383.8}, EN{1306, 3383.8}, EN{1306, 3385.2}, EN{1306.3, 3385.2}};
constexpr EN SPM_FA = {1305.4, 3375.1}, SPM_FB = {1305.4, 3387.6};   // protestant.ts:1508 front, south to north (outward = west, onto boulevard Barbès)
const Rgb SPM_STONE = {0.80, 0.72, 0.54};       // protestant.ts:1509
const Rgb SPM_SLATE = {0.30, 0.31, 0.35};       // protestant.ts:1510
const Rgb SPM_WOOD = {0.24, 0.10, 0.07};        // protestant.ts:1511
const Rgb SPM_GLASS = {0.14, 0.17, 0.24};       // protestant.ts:1512
const Rgb SPM_IRON = {0.06, 0.07, 0.07};        // protestant.ts:1513
const Rgb SPM_RED = {0.55, 0.12, 0.10};         // protestant.ts:1514
constexpr double SPM_MX = 0.0197;               // protestant.ts:1515 metres per photo pixel across the front
constexpr double SPM_CX = 460;                  // protestant.ts:1516 photo x of the front's centre line
constexpr double SPM_PORTAL_PX = 468;           // protestant.ts:1517 photo x of the door
constexpr double SPM_SIDE_H = 9.0;              // protestant.ts:1518 the side bays' cornice
constexpr double SPM_TOWER_H = 11.4;            // protestant.ts:1519 the central block's eaves
constexpr double SPM_GABLE_H = 14.2;            // protestant.ts:1520 the stepped gable's top
constexpr double SPM_NAVE_H = 10.6, SPM_RIDGE = 5.0, SPM_ROOF_INSET = 0.4;   // protestant.ts:1521 roof over the whole body
constexpr double SPM_TOWER_W = 6.8;             // protestant.ts:1522 central block width
constexpr double SPM_DOOR_W = 2.2, SPM_DOOR_H = 3.6;   // protestant.ts:1523
constexpr double SPM_HOOD_W = 6.0, SPM_HOOD_PEAK = 6.9;   // protestant.ts:1524
constexpr double SPM_WIN_W = 1.5, SPM_WIN_Y0 = 7.6, SPM_WIN_Y1 = 12.2;   // protestant.ts:1525
constexpr double SPM_SPIRE_D = 5.0, SPM_SPIRE_R = 1.8, SPM_SPIRE_Y0 = SPM_GABLE_H - 0.6, SPM_SPIRE_Y1 = 29;   // protestant.ts:1526
constexpr double SPM_RAIL_V = 1.1, SPM_RAIL_H = 1.5, SPM_RAIL_STEP = 0.22;   // protestant.ts:1527

}  // namespace templeSaintPaulMontmartre_ts

// protestant.ts:1531 templeSaintPaulMontmartre
inline void templeSaintPaulMontmartre(MeshBuilder& out, const Fit& fit) {
  using namespace templeSaintPaulMontmartre_ts;
  const enframe::Frame F = enframe::registerRing(SPM_RING, fit);   // protestant.ts:1532
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:1532
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:1533 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  const double L = jsHypot({SPM_FB[0] - SPM_FA[0], SPM_FB[1] - SPM_FA[1]});   // protestant.ts:1534
  const EN fu = {(SPM_FB[0] - SPM_FA[0]) / L, (SPM_FB[1] - SPM_FA[1]) / L}, fn = {-fu[1], fu[0]};   // protestant.ts:1535
  auto EN_ = [&](double u, double v) -> EN { return {SPM_FA[0] + fu[0] * u + fn[0] * v, SPM_FA[1] + fu[1] * u + fn[1] * v}; };   // protestant.ts:1536 (TS EN)
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };   // protestant.ts:1537
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };   // protestant.ts:1538
  const V3 hint = {fn[0], fn[1], 0};   // protestant.ts:1539
  const double W = L, mid = W / 2;   // protestant.ts:1539
  const Rgb stone = SPM_STONE;   // protestant.ts:1540
  auto uOfX = [&](double px) -> double { return mid - (px - SPM_CX) * SPM_MX; };   // protestant.ts:1541
  auto uOf = [&](double e, double n) -> double { return (e - SPM_FA[0]) * fu[0] + (n - SPM_FA[1]) * fu[1]; };   // protestant.ts:1542
  auto vOf = [&](double e, double n) -> double { return (e - SPM_FA[0]) * fn[0] + (n - SPM_FA[1]) * fn[1]; };   // protestant.ts:1543
  double depth = 0;   // protestant.ts:1544
  for (const EN& q : SPM_RING) depth = jsMax(depth, -vOf(q[0], q[1]));   // protestant.ts:1545
  const double uc = uOfX(SPM_PORTAL_PX), ut0 = uc - SPM_TOWER_W / 2, ut1 = uc + SPM_TOWER_W / 2;   // protestant.ts:1546
  auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {   // protestant.ts:1547
    poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hint);
  };

  // ---- nave walls with a slate roof, ridge along the long axis; the front block, side bays and stepped gable   (protestant.ts:1551)
  pr(SPM_RING, 0, SPM_NAVE_H, tone(stone, 0.88), SPM_SLATE, 0.9, 0.12);   // protestant.ts:1552
  double uLo = 0, uHi = W;   // protestant.ts:1553
  for (const EN& q : SPM_RING) { uLo = std::min(uLo, uOf(q[0], q[1])); uHi = jsMax(uHi, uOf(q[0], q[1])); }   // protestant.ts:1553
  const double um = (uLo + uHi) / 2;   // protestant.ts:1554
  {   // protestant.ts:1555 slate gable roof over the whole body, ridge running away from the street (a prism top is one flat polygon, so built from faces)
    const double u0 = uLo + SPM_ROOF_INSET, u1 = uHi - SPM_ROOF_INSET, vA = -1.0, vB = -(depth - SPM_ROOF_INSET), y0 = SPM_NAVE_H - 0.1, y1 = SPM_NAVE_H + SPM_RIDGE;
    poly({P(u0, vA, y0), P(um, vA, y1), P(um, vB, y1), P(u0, vB, y0)}, SPM_SLATE, V3{-fu[0] * 0.5 + 0.0, -fu[1] * 0.5, 1.0});   // protestant.ts:1557
    poly({P(u1, vB, y0), P(um, vB, y1), P(um, vA, y1), P(u1, vA, y0)}, tone(SPM_SLATE, 0.92), V3{fu[0] * 0.5, fu[1] * 0.5, 1.0});   // protestant.ts:1558
    poly({P(u0, vA, y0), P(u1, vA, y0), P(um, vA, y1)}, tone(stone, 0.88), hint);   // protestant.ts:1559
    poly({P(u1, vB, y0), P(u0, vB, y0), P(um, vB, y1)}, tone(stone, 0.88), V3{-hint[0], -hint[1], 0.0});   // protestant.ts:1560
  }
  pr(rect(0, W, -1.2, 0), 0, SPM_SIDE_H, tone(stone, 1.0), tone(stone, 0.9));   // protestant.ts:1562 side bays
  pr(rect(0, W, -1.0, 0.16), SPM_SIDE_H - 0.4, SPM_SIDE_H, tone(stone, 1.1), tone(stone, 0.85));   // protestant.ts:1563 their cornice
  pr(rect(ut0, ut1, -1.4, 0.05), 0, SPM_TOWER_H, tone(stone, 1.04), tone(stone, 0.92));   // protestant.ts:1564 central block
  pr(rect(ut0 - 0.1, ut1 + 0.1, -1.2, 0.18), SPM_TOWER_H - 0.35, SPM_TOWER_H, tone(stone, 1.12), tone(stone, 0.85));   // protestant.ts:1565
  // stepped gable: the block narrows to a ridge, with raking cornices   (protestant.ts:1566)
  pr(rect(ut0 + 0.5, ut1 - 0.5, -1.0, 0), SPM_TOWER_H - 0.1, [&](double e, double n) { return SPM_TOWER_H + (SPM_GABLE_H - SPM_TOWER_H) * jsMax(0, 1 - std::fabs(uOf(e, n) - uc) / (SPM_TOWER_W / 2 - 0.5)); }, tone(stone, 1.04), SPM_SLATE, 0.8, 0.2);   // protestant.ts:1567
  for (const double s : {-1.0, 1.0}) {   // protestant.ts:1568
    const double ua = uc + s * (SPM_TOWER_W / 2 - 0.5), ub = uc;
    poly({P(ua, 0.05, SPM_TOWER_H), P(ub, 0.05, SPM_GABLE_H), P(ub, 0.05, SPM_GABLE_H + 0.28), P(ua, 0.05, SPM_TOWER_H + 0.28)}, tone(stone, 1.14), hint);   // protestant.ts:1569
  }
  pr(rect(uc - 0.1, uc + 0.1, -0.25, 0.02), SPM_GABLE_H, SPM_GABLE_H + 0.9, tone(stone, 1.1), tone(stone, 0.95));   // protestant.ts:1571 finial
  band(0, W, 0, 0.7, 0.04, tone(stone, 0.78));   // protestant.ts:1572 plinth
  for (const double y : {3.4, 7.0}) band(0, W, y, y + 0.18, 0.1, tone(stone, 1.1));   // protestant.ts:1573 string courses
  // ashlar coursing as faint bands on the central block   (protestant.ts:1575)
  for (double y = 1.0; y < SPM_TOWER_H; y += 0.55) band(ut0, ut1, y, y + 0.03, 0.07, tone(stone, 0.86));   // protestant.ts:1576

  // ---- the portal: moulded round arch, gabled hood, inscription frieze   (protestant.ts:1578)
  auto arch = [&](double c, double w, double y0, double spring, double v, const Rgb& col) {   // protestant.ts:1579
    const double r = w / 2;
    std::vector<V3> pts = {P(c - r, v, y0), P(c + r, v, y0), P(c + r, v, spring)};
    for (int i = 1; i < 10; i++) { const double a = (double(i) / 10) * protestant_ts::PI; pts.push_back(P(c + jsCos(a) * r, v, spring + jsSin(a) * r)); }
    pts.push_back(P(c - r, v, spring));
    poly(pts, col, hint);
  };
  const double dsp = SPM_DOOR_H - SPM_DOOR_W / 2;   // protestant.ts:1586
  arch(uc, SPM_DOOR_W + 2.2, 0.7, dsp + 0.3, 0.12, tone(stone, 1.15));   // protestant.ts:1587
  arch(uc, SPM_DOOR_W + 1.3, 0.7, dsp + 0.2, 0.15, tone(stone, 0.88));   // protestant.ts:1588
  arch(uc, SPM_DOOR_W, 0.7, dsp, 0.19, SPM_WOOD);   // protestant.ts:1589
  band(uc - 0.05, uc + 0.05, 0.7, SPM_DOOR_H, 0.22, tone(SPM_WOOD, 1.5));   // protestant.ts:1590
  for (const double s : {-1.0, 1.0}) pr(rect(uc + s * 1.5 - 0.15, uc + s * 1.5 + 0.15, 0, 0.3), 0.7, 4.0, tone(stone, 1.15), tone(stone, 1.0));   // protestant.ts:1591 jamb shafts
  const double hy = 4.6, hw = SPM_HOOD_W / 2;   // protestant.ts:1592
  poly({P(uc - hw, 0.14, hy), P(uc + hw, 0.14, hy), P(uc, 0.14, SPM_HOOD_PEAK), P(uc - hw, 0.14, hy)}, tone(stone, 1.02), hint);   // protestant.ts:1593 gable field
  for (const double s : {-1.0, 1.0}) {   // protestant.ts:1594
    poly({P(uc + s * hw, 0.2, hy - 0.1), P(uc, 0.2, SPM_HOOD_PEAK), P(uc, 0.2, SPM_HOOD_PEAK + 0.32), P(uc + s * (hw + 0.2), 0.2, hy + 0.15)}, tone(stone, 1.2), hint);   // protestant.ts:1595
  }
  band(uc - hw - 0.2, uc + hw + 0.2, hy - 0.1, hy + 0.2, 0.2, tone(stone, 1.14));   // protestant.ts:1597
  band(uc - 1.9, uc + 1.9, hy + 0.35, hy + 0.9, 0.22, tone(SPM_WOOD, 1.7));   // protestant.ts:1598 lettered frieze
  for (int i = -2; i <= 2; i++) band(uc + i * 0.95 - 0.18, uc + i * 0.95 + 0.18, hy + 1.15, hy + 1.5, 0.22, SPM_RED);   // protestant.ts:1599 rosettes

  // ---- the tall narrow window with twin colonnettes, over the portal   (protestant.ts:1601)
  const double wu = uc, wy0 = SPM_WIN_Y0, wy1 = SPM_WIN_Y1;   // protestant.ts:1602
  arch(wu, SPM_WIN_W + 0.6, wy0 - 0.15, wy1 - 0.5, 0.1, tone(stone, 1.12));   // protestant.ts:1603
  arch(wu, SPM_WIN_W, wy0, wy1 - 0.5, 0.14, SPM_GLASS);   // protestant.ts:1604
  for (int k = 1; k < 4; k++) band(wu - SPM_WIN_W / 2, wu + SPM_WIN_W / 2, wy0 + ((wy1 - wy0) * k) / 4 - 0.5, wy0 + ((wy1 - wy0) * k) / 4 - 0.46, 0.17, tone(stone, 0.9));   // protestant.ts:1605 leading
  band(wu - 0.05, wu + 0.05, wy0, wy1 - 0.4, 0.2, tone(stone, 1.1));   // protestant.ts:1606 central mullion
  for (const double s : {-1.0, 1.0}) {   // protestant.ts:1607
    pr(rect(uc + s * 1.7 - 0.17, uc + s * 1.7 + 0.17, 0.02, 0.4), 7.3, SPM_TOWER_H + 1.4, tone(stone, 1.18), tone(stone, 1.05));   // protestant.ts:1608 colonnette
    pr(rect(uc + s * 1.7 - 0.3, uc + s * 1.7 + 0.3, 0.0, 0.48), 6.8, 7.4, tone(stone, 1.05), tone(stone, 0.95));   // protestant.ts:1609 corbel
  }

  // ---- side bays: narrow red-cross window (north), twin arched windows (south)   (protestant.ts:1612)
  const double un = uOfX(215), us = uOfX(695);   // protestant.ts:1613
  arch(un, 0.9, 3.2, 4.6, 0.1, tone(stone, 1.12)); arch(un, 0.55, 3.35, 4.6, 0.14, SPM_GLASS);   // protestant.ts:1614
  band(un - 0.12, un + 0.12, 5.3, 5.55, 0.15, SPM_RED); band(un - 0.04, un + 0.04, 5.15, 5.7, 0.15, SPM_RED);   // protestant.ts:1615
  for (const double d : {-0.45, 0.45}) { arch(us + d, 0.7, 5.7, 6.6, 0.1, tone(stone, 1.12)); arch(us + d, 0.42, 5.8, 6.6, 0.14, SPM_GLASS); }   // protestant.ts:1616
  { const double ud = uOfX(850);   // protestant.ts:1617 the big wooden gate beyond
    if (ud > 0.3) arch(ud, 1.6, 0.7, 3.0, 0.1, SPM_WOOD); }   // protestant.ts:1618

  // ---- iron railing along the boulevard edge   (protestant.ts:1620)
  for (double u = 0.1; u < W; u += SPM_RAIL_STEP) band(u - 0.02, u + 0.02, 0.5, SPM_RAIL_H, SPM_RAIL_V, SPM_IRON);   // protestant.ts:1621
  band(0, W, SPM_RAIL_H - 0.12, SPM_RAIL_H - 0.06, SPM_RAIL_V + 0.01, SPM_IRON);   // protestant.ts:1622
  band(0, W, 0.55, 0.61, SPM_RAIL_V + 0.01, SPM_IRON);   // protestant.ts:1623

  // ---- stone spire behind the gable, octagonal on a square base   (protestant.ts:1625)
  const EN sc = EN_(uc, -SPM_SPIRE_D);   // protestant.ts:1626
  pr(protestant_ts::rectPoly(sc, SPM_SPIRE_R, 8), SPM_SPIRE_Y0 - 0.3, SPM_SPIRE_Y0 + 0.6, tone(stone, 1.08), tone(stone, 0.9));   // protestant.ts:1627
  {   // protestant.ts:1628 eight faces to the tip
    const std::vector<EN> ring8 = protestant_ts::rectPoly(sc, SPM_SPIRE_R * 0.95, 8);   // protestant.ts:1629
    for (size_t i = 0; i < 8; i++) {   // protestant.ts:1630
      const EN p = ring8[i], q = ring8[(i + 1) % 8];
      const double mx = (p[0] + q[0]) / 2 - sc[0], my = (p[1] + q[1]) / 2 - sc[1];
      poly({V3{p[0], p[1], SPM_SPIRE_Y0}, V3{q[0], q[1], SPM_SPIRE_Y0}, V3{sc[0], sc[1], SPM_SPIRE_Y1}}, i % 2 ? tone(stone, 0.95) : tone(stone, 1.05), V3{mx, my, 0.15});   // protestant.ts:1631
    }
  }
}

}  // namespace geo
