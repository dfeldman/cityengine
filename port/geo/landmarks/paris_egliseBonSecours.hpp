// landmarks/paris/protestant.ts — egliseBonSecours (Église luthérienne du Bon-Secours, rue Titon). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace egliseBonSecours_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:1637-1657 the ring and the photo-measured constants
const std::vector<EN> BS_RING = {EN{4008.3, -942.1}, EN{3998.5, -943.6}, EN{3998.0, -939.5}, EN{3988.3, -940.6}, EN{3988.7, -945.0}, EN{3991.0, -944.8}, EN{3991.1, -956.4}, EN{4015.1, -953.1}, EN{4022.4, -952.1}, EN{4021.4, -949.1}, EN{4018.7, -940.5}};
constexpr EN BS_FA = {3991.0, -956.4}, BS_FB = {3991.0, -944.8};   // protestant.ts:1638 main front, south to north (outward = west, onto rue Titon)
const Rgb BS_STONE = {0.80, 0.72, 0.55};    // protestant.ts:1639
const Rgb BS_SLATE = {0.30, 0.32, 0.36};    // protestant.ts:1640
const Rgb BS_GLASS = {0.12, 0.15, 0.20};    // protestant.ts:1641
const Rgb BS_WOOD = {0.22, 0.12, 0.08};     // protestant.ts:1642
const Rgb BS_IRON = {0.07, 0.07, 0.08};     // protestant.ts:1643
constexpr double BS_M = 0.0219;             // protestant.ts:1644 metres per photo pixel (530 px across the 11.6 m main front)
constexpr double BS_GY = 1270;              // protestant.ts:1645 photo y of the ground
constexpr double BS_CX = 610;               // protestant.ts:1646 photo x of the centre line
constexpr double BS_NAVE_H = 9.6;           // protestant.ts:1647 shoulders of the front gable and the nave walls
constexpr double BS_PEAK_H = 13.4;          // protestant.ts:1648
constexpr double BS_RIDGE = 3.4;            // protestant.ts:1649
constexpr double BS_NAVE_D = 29;            // protestant.ts:1650 nave length behind the front
constexpr double BS_WING_W = 4.4, BS_WING_FWD = 2.4, BS_WING_D = 7.4, BS_WING_H = 6.3, BS_WING_RISE = 1.9;   // protestant.ts:1651
constexpr double BS_PORCH_W = 6.4, BS_PORCH_V = 1.5, BS_PORCH_EAVE = 3.6, BS_PORCH_PEAK = 5.7;   // protestant.ts:1652
constexpr double BS_ARCH_W = 4.6, BS_ARCH_H = 3.9, BS_DOOR_W = 2.5, BS_DOOR_H = 3.2;   // protestant.ts:1653
constexpr double BS_ROSE_Y = 7.7, BS_ROSE_R = 1.9, BS_ROSE_ARCH_W = 5.0, BS_ROSE_ARCH_Y0 = 4.0, BS_ROSE_ARCH_Y1 = 10.6;   // protestant.ts:1654
const std::vector<double> BS_SIDE_X = {425, 795}, BS_COL_X = {392, 462, 758, 832};   // protestant.ts:1655
constexpr double BS_BELFRY_Y0 = 14.4, BS_BELFRY_Y1 = 17.4, BS_BELFRY_R = 1.25, BS_SPIRE_Y1 = 21.3, BS_CROSS_Y = 22.7;   // protestant.ts:1656
constexpr double BS_RAIL_V = 3.2, BS_RAIL_H = 2.0, BS_RAIL_STEP = 0.28;   // protestant.ts:1657

}  // namespace egliseBonSecours_ts

// protestant.ts:1659 egliseBonSecours
inline void egliseBonSecours(MeshBuilder& out, const Fit& fit) {
  using namespace egliseBonSecours_ts;
  const enframe::Frame F = enframe::registerRing(BS_RING, fit);   // protestant.ts:1660
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:1660
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:1661 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  const double L = jsHypot({BS_FB[0] - BS_FA[0], BS_FB[1] - BS_FA[1]});   // protestant.ts:1662
  const EN fu = {(BS_FB[0] - BS_FA[0]) / L, (BS_FB[1] - BS_FA[1]) / L}, fn = {-fu[1], fu[0]};   // protestant.ts:1663
  auto EN_ = [&](double u, double v) -> EN { return {BS_FA[0] + fu[0] * u + fn[0] * v, BS_FA[1] + fu[1] * u + fn[1] * v}; };   // protestant.ts:1664 (TS EN)
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };   // protestant.ts:1665
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };   // protestant.ts:1666
  const V3 hint = {fn[0], fn[1], 0};   // protestant.ts:1667
  const double W = L, mid = W / 2;   // protestant.ts:1667
  const Rgb stone = BS_STONE;   // protestant.ts:1668
  auto uOfX = [&](double px) -> double { return mid - (px - BS_CX) * BS_M; };   // protestant.ts:1669
  auto yOf = [&](double py) -> double { return (BS_GY - py) * BS_M; };   // protestant.ts:1670
  auto uOf = [&](double e, double n) -> double { return (e - BS_FA[0]) * fu[0] + (n - BS_FA[1]) * fu[1]; };   // protestant.ts:1671
  auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {   // protestant.ts:1672
    poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hint);
  };
  auto arch = [&](double c, double w, double y0, double spring, double v, const Rgb& col) {   // protestant.ts:1673 round arch, flat on the facade
    const double r = w / 2;
    std::vector<V3> pts = {P(c - r, v, y0), P(c + r, v, y0), P(c + r, v, spring)};
    for (int i = 1; i < 12; i++) { const double a = (double(i) / 12) * protestant_ts::PI; pts.push_back(P(c + jsCos(a) * r, v, spring + jsSin(a) * r)); }
    pts.push_back(P(c - r, v, spring)); poly(pts, col, hint);
  };
  auto disc = [&](double c, double y, double r, double v, const Rgb& col) {   // protestant.ts:1678
    std::vector<V3> pts;
    for (int i = 0; i < 20; i++) { const double a = (double(i) / 20) * protestant_ts::PI * 2; pts.push_back(P(c + jsCos(a) * r, v, y + jsSin(a) * r)); }
    poly(pts, col, hint);
  };

  // ---- nave and front block: gable front, slate ridge roof running back from the street   (protestant.ts:1683)
  pr(rect(0, W, -BS_NAVE_D, -0.3), 0, BS_NAVE_H, tone(stone, 0.9), BS_SLATE);   // protestant.ts:1684
  pr(rect(W, W + BS_WING_W - 0.2, -BS_NAVE_D, -BS_WING_D - 0.1), 0, 8.4, tone(stone, 0.88), BS_SLATE);   // protestant.ts:1685 rear widening toward the NE
  pr(rect(0, W, -1.2, 0), 0, BS_NAVE_H - 0.1, tone(stone, 1.0), tone(stone, 0.9), 0.9, 0.1);   // protestant.ts:1686
  pr(rect(0, W, -1.0, -0.05), BS_NAVE_H - 0.15, [&](double e, double n) { return BS_NAVE_H + (BS_PEAK_H - BS_NAVE_H) * jsMax(0, 1 - std::fabs(uOf(e, n) - mid) / mid); }, tone(stone, 1.0), BS_SLATE, 0.8, 0.2);   // protestant.ts:1687
  {   // protestant.ts:1688
    const double u0 = 0.2, u1 = W - 0.2, vA = -0.4, vB = -BS_NAVE_D + 0.3, y0 = BS_NAVE_H - 0.1, y1 = BS_NAVE_H + BS_RIDGE;
    poly({P(u0, vA, y0), P(mid, vA, y1), P(mid, vB, y1), P(u0, vB, y0)}, BS_SLATE, V3{-fu[0] * 0.5, -fu[1] * 0.5, 1});   // protestant.ts:1689
    poly({P(u1, vB, y0), P(mid, vB, y1), P(mid, vA, y1), P(u1, vA, y0)}, tone(BS_SLATE, 0.92), V3{fu[0] * 0.5, fu[1] * 0.5, 1});   // protestant.ts:1690
    poly({P(u1, vB, y0), P(u0, vB, y0), P(mid, vB, y1)}, tone(stone, 0.88), V3{-fn[0], -fn[1], 0});   // protestant.ts:1691
  }
  // raking cornice with carved band, corner pilasters, string courses, plinth   (protestant.ts:1692)
  for (const double s : {0.0, W}) poly({P(s, 0.16, BS_NAVE_H - 0.1), P(mid, 0.16, BS_PEAK_H - 0.1), P(mid, 0.16, BS_PEAK_H + 0.32), P(s, 0.16, BS_NAVE_H + 0.32)}, tone(stone, 1.14), hint);   // protestant.ts:1693
  for (const double s : {0.0, W}) poly({P(s, 0.2, BS_NAVE_H + 0.0), P(mid, 0.2, BS_PEAK_H), P(mid, 0.2, BS_PEAK_H + 0.12), P(s, 0.2, BS_NAVE_H + 0.12)}, tone(stone, 0.8), hint);   // protestant.ts:1694
  band(0, W, 0, 0.8, 0.1, tone(stone, 0.8));   // protestant.ts:1695
  band(0, W, yOf(1015), yOf(1005), 0.14, tone(stone, 1.12)); band(0, W, yOf(800), yOf(790), 0.14, tone(stone, 1.1));   // protestant.ts:1696
  for (const double u : {0.45, W - 0.45}) pr(rect(u - 0.45, u + 0.45, -0.3, 0.2), 0, BS_NAVE_H, tone(stone, 1.06), tone(stone, 0.9));   // protestant.ts:1697
  for (double y = 1.0; y < BS_NAVE_H; y += 0.5) band(0.9, W - 0.9, y, y + 0.03, 0.08, tone(stone, 0.86));   // protestant.ts:1698 ashlar coursing
  {   // protestant.ts:1699 gable crown: small arched niche and the belfry base
    const double uc = mid;
    arch(uc, 1.0, BS_PEAK_H - 1.5, BS_PEAK_H - 1.1, 0.1, tone(stone, 1.15)); arch(uc, 0.6, BS_PEAK_H - 1.4, BS_PEAK_H - 1.1, 0.13, BS_GLASS);   // protestant.ts:1700
  }

  // ---- great rose window in a moulded round arch   (protestant.ts:1702)
  {   // protestant.ts:1703
    const double c = mid, sp = BS_ROSE_ARCH_Y1 - BS_ROSE_ARCH_W / 2;
    arch(c, BS_ROSE_ARCH_W + 0.9, BS_ROSE_ARCH_Y0 - 0.2, sp - 0.4, 0.1, tone(stone, 1.16));   // protestant.ts:1704
    arch(c, BS_ROSE_ARCH_W + 0.4, BS_ROSE_ARCH_Y0 - 0.1, sp - 0.3, 0.12, tone(stone, 0.86));   // protestant.ts:1705
    arch(c, BS_ROSE_ARCH_W - 0.2, BS_ROSE_ARCH_Y0, sp - 0.1, 0.14, tone(stone, 1.05));   // protestant.ts:1706
    disc(c, BS_ROSE_Y, BS_ROSE_R + 0.18, 0.16, tone(stone, 1.2)); disc(c, BS_ROSE_Y, BS_ROSE_R, 0.19, BS_GLASS);   // protestant.ts:1707
    for (int i = 0; i < 6; i++) {   // protestant.ts:1708
      const double a = (double(i) / 6) * protestant_ts::PI * 2 + protestant_ts::PI / 6;
      disc(c + jsCos(a) * BS_ROSE_R * 0.62, BS_ROSE_Y + jsSin(a) * BS_ROSE_R * 0.62, BS_ROSE_R * 0.28, 0.22, tone(stone, 1.08));
      disc(c + jsCos(a) * BS_ROSE_R * 0.62, BS_ROSE_Y + jsSin(a) * BS_ROSE_R * 0.62, BS_ROSE_R * 0.22, 0.25, BS_GLASS);
    }
    disc(c, BS_ROSE_Y, BS_ROSE_R * 0.3, 0.22, tone(stone, 1.08)); disc(c, BS_ROSE_Y, BS_ROSE_R * 0.24, 0.25, BS_GLASS);   // protestant.ts:1709
    for (int k = -2; k <= 2; k++) arch(c + k * 0.78, 0.55, BS_ROSE_ARCH_Y0 + 0.1, BS_ROSE_ARCH_Y0 + 1.1, 0.19, BS_GLASS);    // protestant.ts:1710 lancets under the rose
  }
  // ---- side recesses with a tall lancet, free colonnettes   (protestant.ts:1712)
  for (const double px : BS_SIDE_X) {   // protestant.ts:1713
    const double c = uOfX(px);
    arch(c, 2.0, 2.6, 6.2, 0.1, tone(stone, 1.14)); arch(c, 1.6, 2.7, 6.2, 0.12, tone(stone, 0.9));   // protestant.ts:1714
    arch(c, 0.6, 3.0, 5.4, 0.16, BS_GLASS); band(c - 0.04, c + 0.04, 3.0, 6.3, 0.19, tone(stone, 1.0));   // protestant.ts:1715
  }
  for (const double px : BS_COL_X) { const double u = uOfX(px); pr(rect(u - 0.14, u + 0.14, 0, 0.32), 1.8, yOf(1020), tone(stone, 1.12), tone(stone, 1.0)); pr(rect(u - 0.22, u + 0.22, -0.05, 0.4), yOf(1020), yOf(1020) + 0.3, tone(stone, 1.0), tone(stone, 0.9)); }   // protestant.ts:1716
  for (const int s : {-1, 1}) {   // protestant.ts:1717 small ground windows beside the porch
    arch(mid + s * 4.8, 0.6, 0.9, 1.7, 0.1, tone(stone, 1.1));
    arch(mid + s * 4.8, 0.4, 1.0, 1.7, 0.14, BS_GLASS);
  }

  // ---- porch: projecting round arch under a gabled hood, inscription ring, dark door   (protestant.ts:1719)
  {   // protestant.ts:1720
    const double c = mid, hw = BS_PORCH_W / 2, v = BS_PORCH_V;
    pr(rect(c - hw, c + hw, 0, v), 0, BS_PORCH_EAVE, tone(stone, 1.02), tone(stone, 0.92));
    pr(rect(c - hw - 0.2, c + hw + 0.2, -0.05, v + 0.2), BS_PORCH_EAVE - 0.25, BS_PORCH_EAVE, tone(stone, 1.16), tone(stone, 0.9));
    poly({P(c - hw, v, BS_PORCH_EAVE), P(c, v, BS_PORCH_PEAK), P(c + hw, v, BS_PORCH_EAVE)}, tone(stone, 1.0), hint);
    for (const int s : {-1, 1}) poly({P(c + s * (hw + 0.3), v + 0.1, BS_PORCH_EAVE - 0.1), P(c, v + 0.1, BS_PORCH_PEAK + 0.1), P(c, v + 0.1, BS_PORCH_PEAK + 0.42), P(c + s * (hw + 0.3), v + 0.1, BS_PORCH_EAVE + 0.3)}, tone(stone, 1.2), hint);
    const double sp = BS_ARCH_H - BS_ARCH_W / 2;
    arch(c, BS_ARCH_W + 0.5, 0.2, sp, v + 0.05, tone(stone, 1.15)); arch(c, BS_ARCH_W - 0.3, 0.2, sp - 0.05, v + 0.08, tone(stone, 0.78));   // protestant.ts:1725 moulding and the inscription ring
    arch(c, BS_ARCH_W - 1.3, 0.2, sp - 0.2, v + 0.1, tone(stone, 1.0));
    arch(c, BS_DOOR_W, 0.3, BS_DOOR_H - BS_DOOR_W / 2, v + 0.14, BS_WOOD); band(c - 0.04, c + 0.04, 0.3, BS_DOOR_H, v + 0.17, tone(BS_WOOD, 1.5));   // protestant.ts:1726
    for (const int s : {-1, 1}) pr(rect(c + s * (hw - 0.3) - 0.4, c + s * (hw - 0.3) + 0.4, 0.1, v + 0.3), 1.8, 2.2, tone(stone, 1.1), tone(stone, 0.9));   // protestant.ts:1727 carved corbels
    for (int k = 0; k < 4; k++) pr(rect(c - 1.8 + k * 0.2, c + 1.8 - k * 0.2, 0.5, v + 1.2 - k * 0.3), 0, 0.12 * (4 - k), tone(stone, 0.95), std::nullopt);   // protestant.ts:1728 steps
  }

  // ---- north wing: three arched windows over two plain ones, hipped slate roof, pedimented door   (protestant.ts:1731)
  {   // protestant.ts:1732
    const double u0 = W, u1 = W + BS_WING_W, fv = BS_WING_FWD;
    pr(rect(u0, u1, -BS_WING_D, fv), 0, BS_WING_H, tone(stone, 0.98), BS_SLATE);   // protestant.ts:1733
    pr(rect(u0, u1 + 0.1, -BS_WING_D, fv + 0.15), BS_WING_H - 0.4, BS_WING_H, tone(stone, 1.12), tone(stone, 0.9));   // protestant.ts:1734
    poly({P(u0, fv, BS_WING_H), P(u0, -BS_WING_D, BS_WING_H + BS_WING_RISE), P(u1, -BS_WING_D, BS_WING_H + BS_WING_RISE), P(u1, fv, BS_WING_H)}, BS_SLATE, V3{fn[0] * 0.6, fn[1] * 0.6, 1});   // protestant.ts:1735
    band(u0, u1, 0, 0.8, fv + 0.03, tone(stone, 0.8)); band(u0, u1, 2.9, 3.05, fv + 0.05, tone(stone, 1.12)); band(u0, u1, 4.4, 4.5, fv + 0.05, tone(stone, 1.1));   // protestant.ts:1736
    auto cw = [&](int k) -> double { return u0 + (BS_WING_W * (k + 0.5)) / 3; };   // protestant.ts:1737
    for (int k = 0; k < 3; k++) { arch(cw(k), 1.0, 3.5, 4.5, fv + 0.06, tone(stone, 1.14)); arch(cw(k), 0.66, 3.6, 4.5, fv + 0.09, BS_GLASS); band(cw(k) - 0.03, cw(k) + 0.03, 3.6, 5.1, fv + 0.12, tone(stone, 1.0)); }   // protestant.ts:1738
    arch((u0 + u1) / 2, BS_WING_W - 0.5, 5.3, 5.55, fv + 0.04, tone(stone, 0.92)); band(u0 + 0.2, u1 - 0.2, 5.3, 5.55, fv + 0.05, tone(stone, 0.92));   // protestant.ts:1739
    for (const int k : {0, 2}) { band(cw(k) - 0.55, cw(k) + 0.55, 0.8, 2.5, fv + 0.06, tone(stone, 1.12)); band(cw(k) - 0.42, cw(k) + 0.42, 0.9, 2.4, fv + 0.1, BS_GLASS); }   // protestant.ts:1740
    poly({P(cw(0) - 0.8, fv + 0.1, 2.5), P(cw(0), fv + 0.1, 3.0), P(cw(0) + 0.8, fv + 0.1, 2.5)}, tone(stone, 1.15), hint);   // protestant.ts:1741 little pediment
  }

  // ---- bellcote on the ridge: stone base, slate louvred box with a lantern spire and cross   (protestant.ts:1744)
  {   // protestant.ts:1745
    const EN c = EN_(mid, -1.4);
    const double r = BS_BELFRY_R;
    pr(protestant_ts::rectPoly(c, r * 0.95, 4), BS_PEAK_H - 0.6, BS_BELFRY_Y0, tone(stone, 1.06), tone(stone, 0.9));   // protestant.ts:1746
    pr(protestant_ts::rectPoly(c, r * 1.1, 4), BS_BELFRY_Y0 - 0.25, BS_BELFRY_Y0 + 0.1, tone(stone, 1.12), tone(stone, 0.9));   // protestant.ts:1747
    pr(protestant_ts::rectPoly(c, r * 0.9, 4), BS_BELFRY_Y0, BS_BELFRY_Y1 - 0.3, BS_SLATE, tone(BS_SLATE, 0.9));   // protestant.ts:1748
    pr(protestant_ts::rectPoly(c, r * 1.12, 4), BS_BELFRY_Y1 - 0.3, BS_BELFRY_Y1 + 0.15, tone(BS_SLATE, 0.8), tone(BS_SLATE, 0.7));   // protestant.ts:1749
    const double cu = mid;   // protestant.ts:1750
    arch(cu, 1.0, BS_BELFRY_Y0 + 0.5, BS_BELFRY_Y0 + 1.7, -1.4 + r * 0.9 * 0.7071 + 0.03, BS_GLASS);   // protestant.ts:1751
    const std::vector<EN> ring8 = protestant_ts::rectPoly(c, r * 1.0, 8);   // protestant.ts:1752
    for (size_t i = 0; i < 8; i++) {   // protestant.ts:1753
      const EN p = ring8[i], q = ring8[(i + 1) % 8];
      const double mx = (p[0] + q[0]) / 2 - c[0], my = (p[1] + q[1]) / 2 - c[1];
      poly({V3{p[0], p[1], BS_BELFRY_Y1 + 0.15}, V3{q[0], q[1], BS_BELFRY_Y1 + 0.15}, V3{c[0], c[1], BS_SPIRE_Y1}}, i % 2 ? tone(BS_SLATE, 0.9) : BS_SLATE, V3{mx, my, 0.4});   // protestant.ts:1754
    }
    pr(protestant_ts::rectPoly(c, 0.05, 4), BS_SPIRE_Y1 - 0.2, BS_CROSS_Y, BS_IRON, BS_IRON);   // protestant.ts:1757
    pr(protestant_ts::rectPoly(c, 0.3, 4), BS_CROSS_Y - 0.8, BS_CROSS_Y - 0.72, BS_IRON, BS_IRON);   // protestant.ts:1758
  }

  // ---- iron railing along the street, with two gate piers   (protestant.ts:1761)
  const double uR0 = -0.4, uR1 = W + BS_WING_W + 0.4;   // protestant.ts:1762
  for (double u = uR0; u <= uR1; u += BS_RAIL_STEP) band(u - 0.02, u + 0.02, 0.15, BS_RAIL_H, BS_RAIL_V, BS_IRON);   // protestant.ts:1763
  band(uR0, uR1, BS_RAIL_H - 0.12, BS_RAIL_H - 0.06, BS_RAIL_V + 0.01, BS_IRON);   // protestant.ts:1764
  band(uR0, uR1, 0.3, 0.36, BS_RAIL_V + 0.01, BS_IRON);   // protestant.ts:1765
}

}  // namespace geo
