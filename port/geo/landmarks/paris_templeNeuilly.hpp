// landmarks/paris/protestant.ts — templeNeuilly (60 rue Perronet, Neuilly-sur-Seine). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace templeNeuilly_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:1769 the ring (way/81248340), main front south to north
const std::vector<EN> NE_RING_V = {EN{-4208.04, 2736.05}, EN{-4199.95, 2733.81}, EN{-4191.9, 2731.58}, EN{-4189.99, 2738.37}, EN{-4187.07, 2737.77}, EN{-4184.06, 2748.84}, EN{-4201.08, 2753.42}, EN{-4203.74, 2753.9}, EN{-4204.4, 2751.36}, EN{-4205.65, 2750.0}, EN{-4205.67, 2747.86}, EN{-4206.12, 2746.16}, EN{-4206.9, 2745.53}, EN{-4206.74, 2742.77}};
constexpr EN NE_FA = {-4206.5, 2742.4}, NE_FB = {-4205.3, 2751.1};     // protestant.ts:1770 main front, south to north (outward = west, onto the garden)
const Rgb NE_STONE = {0.74, 0.66, 0.50};        // protestant.ts:1771
const Rgb NE_SLATE = {0.32, 0.33, 0.37};        // protestant.ts:1772
const Rgb NE_GLASS = {0.13, 0.15, 0.20};        // protestant.ts:1773
const Rgb NE_RED = {0.52, 0.10, 0.10};          // protestant.ts:1774
const Rgb NE_IRON = {0.07, 0.07, 0.08};         // protestant.ts:1775
constexpr double NE_EAVE = 6.6;                 // protestant.ts:1776 front wall top / nave eaves
constexpr double NE_PEAK = 9.8;                 // protestant.ts:1777 main gable apex
constexpr double NE_BAY_W = 4.8, NE_BAY_OUT = 0.35, NE_BAY_PEAK = 8.7, NE_BAY_EAVE = 6.4;   // protestant.ts:1778 projecting central bay
constexpr double NE_NAVE_D = 14.0;              // protestant.ts:1779 nave length behind the front
constexpr double NE_HALL_D = 15.0, NE_HALL_H = 4.6, NE_HALL_SOUTH = 7.2;   // protestant.ts:1780 south hall: depth, height, extent south of the front
constexpr double NE_ROSE_Y = 7.0, NE_ROSE_R = 1.0;   // protestant.ts:1781
constexpr double NE_PORCH_W = 2.6, NE_PORCH_H = 3.9, NE_DOOR_W = 1.5, NE_DOOR_H = 2.7;   // protestant.ts:1782
constexpr double NE_SIDE_X = 2.9;               // protestant.ts:1783 side window offset from the centre line
constexpr double NE_BELL_Y0 = 9.4, NE_BELL_Y1 = 11.6, NE_BELL_R = 0.85, NE_CROSS_Y = 13.2;   // protestant.ts:1784
constexpr double NE_WALL_H = 2.4, NE_WALL_V = 3.0;   // protestant.ts:1785 garden wall along the front

}  // namespace templeNeuilly_ts

// protestant.ts:1797 templeNeuilly
inline void templeNeuilly(MeshBuilder& out, const Fit& fit) {
  using namespace templeNeuilly_ts;
  const EN NA = NE_FA, NB = NE_FB;
  const enframe::Frame F = enframe::registerRing(NE_RING_V, fit);   // protestant.ts:1798
  enframe::Tools T = enframe::tools(out, F);
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:1799 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  const double L = jsHypot({NB[0] - NA[0], NB[1] - NA[1]});   // protestant.ts:1800
  const EN fu = {(NB[0] - NA[0]) / L, (NB[1] - NA[1]) / L}, fn = {-fu[1], fu[0]};   // protestant.ts:1801
  auto EN_ = [&](double u, double v) -> EN { return {NA[0] + fu[0] * u + fn[0] * v, NA[1] + fu[1] * u + fn[1] * v}; };   // protestant.ts:1802 (TS EN)
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };   // protestant.ts:1803
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };   // protestant.ts:1804
  const V3 hint = {fn[0], fn[1], 0};   // protestant.ts:1805
  const double W = L, mid = W / 2;   // protestant.ts:1805
  const Rgb stone = NE_STONE;
  auto uOf = [&](double e, double n) -> double { return (e - NA[0]) * fu[0] + (n - NA[1]) * fu[1]; };   // protestant.ts:1806
  auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {   // protestant.ts:1807
    poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hint);
  };
  auto og = [&](double c, double v, double y0, double w, double h, const Rgb& col, double off = 0) {   // protestant.ts:1808
    protestant_ts::ogive(T, EN_(c, v), fu, fn, y0, w, h, col, off);
  };
  auto disc = [&](double c, double y, double r, double v, const Rgb& col) {   // protestant.ts:1809
    std::vector<V3> pts;
    for (int i = 0; i < 20; i++) { const double a = (double(i) / 20) * protestant_ts::PI * 2; pts.push_back(P(c + jsCos(a) * r, v, y + jsSin(a) * r)); }
    poly(pts, col, hint);
  };

  // ---- nave: gabled front wall, slate ridge roof running east   (protestant.ts:1814)
  pr(rect(0, W, -NE_NAVE_D, -0.3), 0, NE_EAVE, tone(stone, 0.92), NE_SLATE);   // protestant.ts:1815
  pr(rect(0, W, -1.0, 0), 0, NE_EAVE - 0.05, tone(stone, 1.0), tone(stone, 0.9), 0.9, 0.1);   // protestant.ts:1816
  pr(rect(0, W, -0.9, -0.05), NE_EAVE - 0.1, enframe::Hgt([&](double e, double n) { return NE_EAVE + (NE_PEAK - NE_EAVE) * jsMax(0, 1 - std::fabs(uOf(e, n) - mid) / mid); }), tone(stone, 1.0), NE_SLATE, 0.8, 0.2);   // protestant.ts:1817
  {   // protestant.ts:1818
    const double u0 = 0.15, u1 = W - 0.15, vA = -0.4, vB = -NE_NAVE_D + 0.3, y0 = NE_EAVE - 0.1, y1 = NE_PEAK - 0.6;
    poly({P(u0, vA, y0), P(mid, vA, y1), P(mid, vB, y1), P(u0, vB, y0)}, NE_SLATE, V3{-fu[0] * 0.5, -fu[1] * 0.5, 1});   // protestant.ts:1819
    poly({P(u1, vB, y0), P(mid, vB, y1), P(mid, vA, y1), P(u1, vA, y0)}, tone(NE_SLATE, 0.92), V3{fu[0] * 0.5, fu[1] * 0.5, 1});   // protestant.ts:1820
    poly({P(u1, vB, y0), P(u0, vB, y0), P(mid, vB, y1)}, tone(stone, 0.88), V3{-fn[0], -fn[1], 0});   // protestant.ts:1821
  }
  for (const double s : {0.0, W}) poly({P(s, 0.14, NE_EAVE - 0.1), P(mid, 0.14, NE_PEAK - 0.1), P(mid, 0.14, NE_PEAK + 0.28), P(s, 0.14, NE_EAVE + 0.28)}, tone(stone, 1.14), hint);   // protestant.ts:1822 raking band
  band(0, W, 0, 0.6, 0.1, tone(stone, 0.8));   // protestant.ts:1823 plinth
  for (double y = 0.9; y < NE_EAVE; y += 0.45) band(0.5, W - 0.5, y, y + 0.03, 0.08, tone(stone, 0.84));   // protestant.ts:1824 coursing
  for (const double u : {0.35, W - 0.35}) pr(rect(u - 0.35, u + 0.35, -0.3, 0.2), 0, NE_EAVE + 0.2, tone(stone, 1.06), tone(stone, 0.9));   // protestant.ts:1825 corner buttress strips
  band(0.3, W - 0.3, 2.4, 2.5, 0.12, tone(stone, 1.14));   // protestant.ts:1826 string course

  // ---- projecting central bay with its own steep gable, rose window, porch   (protestant.ts:1828)
  {   // protestant.ts:1829
    const double c = mid, hw = NE_BAY_W / 2, v = NE_BAY_OUT;
    pr(rect(c - hw, c + hw, -0.2, v), 0, NE_BAY_EAVE, tone(stone, 1.02), tone(stone, 0.92));   // protestant.ts:1830
    poly({P(c - hw, v, NE_BAY_EAVE), P(c, v, NE_BAY_PEAK), P(c + hw, v, NE_BAY_EAVE)}, tone(stone, 1.0), hint);   // protestant.ts:1831
    for (const double s : {-1.0, 1.0}) {   // protestant.ts:1832
      poly({P(c + s * hw, v + 0.06, NE_BAY_EAVE - 0.1), P(c, v + 0.06, NE_BAY_PEAK - 0.1), P(c, v + 0.06, NE_BAY_PEAK + 0.3), P(c + s * (hw + 0.2), v + 0.06, NE_BAY_EAVE + 0.2)}, tone(stone, 1.18), hint);   // protestant.ts:1833
      poly({P(c, -0.3, NE_BAY_PEAK + 0.15), P(c, -0.3 - 0.6, NE_BAY_PEAK + 0.15), P(c + s * (hw + 0.2), -0.9, NE_BAY_EAVE + 0.2), P(c + s * (hw + 0.2), v, NE_BAY_EAVE + 0.2)}, NE_SLATE, V3{fn[0] * 0.5, fn[1] * 0.5, 1});   // protestant.ts:1834
      pr(rect(c + s * hw - 0.3, c + s * hw + 0.3, -0.1, v + 0.3), 0, NE_BAY_EAVE + 0.2, tone(stone, 1.1), tone(stone, 0.92));   // protestant.ts:1835 flanking buttress
    }
    band(c - hw, c + hw, 2.4, 2.5, v + 0.04, tone(stone, 1.14));   // protestant.ts:1837
    disc(c, NE_ROSE_Y, NE_ROSE_R + 0.35, v + 0.04, tone(stone, 1.15)); disc(c, NE_ROSE_Y, NE_ROSE_R + 0.15, v + 0.07, tone(stone, 0.85));   // protestant.ts:1838
    disc(c, NE_ROSE_Y, NE_ROSE_R, v + 0.1, NE_GLASS);   // protestant.ts:1839
    for (int i = 0; i < 8; i++) { const double a = (double(i) / 8) * protestant_ts::PI * 2; disc(c + jsCos(a) * NE_ROSE_R * 0.6, NE_ROSE_Y + jsSin(a) * NE_ROSE_R * 0.6, NE_ROSE_R * 0.24, v + 0.13, tone(stone, 1.1)); }   // protestant.ts:1840
    disc(c, NE_ROSE_Y, NE_ROSE_R * 0.22, v + 0.13, tone(stone, 1.1));   // protestant.ts:1841
    // pointed porch: moulded arch, red door, free colonnettes   (protestant.ts:1842)
    og(c, v, 0.15, NE_PORCH_W + 0.7, NE_PORCH_H + 0.3, tone(stone, 1.16), 0.05);   // protestant.ts:1843
    og(c, v, 0.15, NE_PORCH_W, NE_PORCH_H, tone(stone, 0.86), 0.08);   // protestant.ts:1844
    og(c, v, 0.15, NE_PORCH_W - 0.5, NE_PORCH_H - 0.4, tone(stone, 1.05), 0.1);   // protestant.ts:1845
    og(c, v, 0.2, NE_DOOR_W, NE_DOOR_H, NE_RED, 0.14); band(c - 0.03, c + 0.03, 0.2, NE_DOOR_H - 0.5, v + 0.17, tone(NE_RED, 1.5));   // protestant.ts:1846
    for (const double s : {-1.0, 1.0}) pr(rect(c + s * 0.95 - 0.12, c + s * 0.95 + 0.12, v + 0.05, v + 0.3), 0.15, 2.5, tone(stone, 1.15), tone(stone, 1.0));   // protestant.ts:1847
    for (int k = 0; k < 2; k++) pr(rect(c - 1.2 + k * 0.2, c + 1.2 - k * 0.2, v, v + 0.8 - k * 0.25), 0, 0.14 * (2 - k), tone(stone, 0.95), std::nullopt);   // protestant.ts:1848
  }

  // ---- narrow arched windows on both sides, two levels   (protestant.ts:1851)
  for (const double s : {-1.0, 1.0}) {   // protestant.ts:1852
    const double c = mid + s * NE_SIDE_X;
    og(c, 0.06, 0.8, 0.95, 2.4, tone(stone, 1.12), 0.0); og(c, 0.06, 0.95, 0.6, 2.1, NE_GLASS, 0.04);   // protestant.ts:1853
    og(c, 0.06, 3.6, 0.95, 2.5, tone(stone, 1.12), 0.0); og(c, 0.06, 3.75, 0.6, 2.2, NE_GLASS, 0.04);   // protestant.ts:1854
  }
  band(mid - 0.6, mid + 0.6, 2.9, 3.0, 0.2, tone(stone, 1.0));   // protestant.ts:1856

  // ---- gable crown: small bellcote on the ridge   (protestant.ts:1858)
  {   // protestant.ts:1859
    const EN c = EN_(mid, -1.0);
    const double r = NE_BELL_R;
    pr(protestant_ts::rectPoly(c, r * 1.1, 4), NE_PEAK - 0.7, NE_BELL_Y0, tone(stone, 1.06), tone(stone, 0.9));   // protestant.ts:1860
    pr(protestant_ts::rectPoly(c, r, 4), NE_BELL_Y0, NE_BELL_Y1, tone(stone, 1.0), tone(stone, 0.9));   // protestant.ts:1861
    og(mid, -1.0 + r * 0.7071 + 0.04, NE_BELL_Y0 + 0.2, 0.7, 1.7, NE_GLASS, 0.02);   // protestant.ts:1862
    const std::vector<EN> cap = protestant_ts::rectPoly(c, r * 1.1, 4);   // protestant.ts:1863
    for (int i = 0; i < 4; i++) poly({V3{cap[i][0], cap[i][1], NE_BELL_Y1}, V3{cap[(i + 1) % 4][0], cap[(i + 1) % 4][1], NE_BELL_Y1}, V3{c[0], c[1], NE_BELL_Y1 + 1.2}}, NE_SLATE, V3{cap[i][0] - c[0], cap[i][1] - c[1], 0.5});   // protestant.ts:1864
    pr(protestant_ts::rectPoly(c, 0.05, 4), NE_BELL_Y1 + 1.1, NE_CROSS_Y, NE_IRON, NE_IRON);   // protestant.ts:1865
    pr(protestant_ts::rectPoly(c, 0.25, 4), NE_CROSS_Y - 0.5, NE_CROSS_Y - 0.44, NE_IRON, NE_IRON);   // protestant.ts:1866
  }

  // ---- south hall (lower, gabled slate roof running east) and a low north annex from the OSM plan   (protestant.ts:1869)
  {   // protestant.ts:1870
    const double u0 = -NE_HALL_SOUTH, u1 = -0.1, v0 = -NE_HALL_D, v1 = 0.9;
    pr(rect(u0, u1, v0, v1), 0, NE_HALL_H, tone(stone, 0.96), NE_SLATE);   // protestant.ts:1871
    pr(rect(u0 - 0.1, u1 + 0.05, v0, v1 + 0.15), NE_HALL_H - 0.4, NE_HALL_H, tone(stone, 1.12), tone(stone, 0.9));   // protestant.ts:1872
    const double um = (u0 + u1) / 2;   // protestant.ts:1873
    poly({P(u0, v1, NE_HALL_H), P(um, v1, NE_HALL_H + 1.8), P(um, v0, NE_HALL_H + 1.8), P(u0, v0, NE_HALL_H)}, NE_SLATE, V3{-fu[0] * 0.5, -fu[1] * 0.5, 1});   // protestant.ts:1874
    poly({P(u1, v0, NE_HALL_H), P(um, v0, NE_HALL_H + 1.8), P(um, v1, NE_HALL_H + 1.8), P(u1, v1, NE_HALL_H)}, tone(NE_SLATE, 0.92), V3{fu[0] * 0.5, fu[1] * 0.5, 1});   // protestant.ts:1875
    poly({P(u0, v1 + 0.05, NE_HALL_H), P(um, v1 + 0.05, NE_HALL_H + 1.8), P(u1, v1 + 0.05, NE_HALL_H)}, tone(stone, 0.96), hint);   // protestant.ts:1876
    for (int k = 0; k < 3; k++) { const double c = u0 + 1.4 + k * 2.2; og(c, v1 + 0.02, 1.0, 0.8, 2.4, tone(stone, 1.12), 0.0); og(c, v1 + 0.02, 1.1, 0.55, 2.2, NE_GLASS, 0.04); }   // protestant.ts:1877
    const double a0 = W + 0.1, a1 = W + 3.0;   // protestant.ts:1878
    pr(rect(a0, a1, -6.5, 0.6), 0, 4.2, tone(stone, 0.98), NE_SLATE);   // protestant.ts:1879
    pr(rect(a0 - 0.1, a1 + 0.1, -6.5, 0.7), 3.8, 4.2, tone(stone, 1.12), tone(stone, 0.9));   // protestant.ts:1880
    og((a0 + a1) / 2, 0.62, 0.9, 0.9, 2.2, tone(stone, 1.12), 0.0); og((a0 + a1) / 2, 0.62, 1.0, 0.6, 2.0, NE_GLASS, 0.04);   // protestant.ts:1881
  }

  // ---- garden wall and iron railing along the front, with gate piers   (protestant.ts:1884)
  const double uR0 = -NE_HALL_SOUTH, uR1 = W + 3.0;   // protestant.ts:1885
  pr(rect(uR0, uR1, NE_WALL_V - 0.2, NE_WALL_V + 0.2), 0, 1.0, tone(stone, 1.05), tone(stone, 0.9));   // protestant.ts:1886
  for (double u = uR0; u <= uR1; u += 0.25) band(u - 0.02, u + 0.02, 1.0, NE_WALL_H, NE_WALL_V, NE_IRON);   // protestant.ts:1887
  band(uR0, uR1, NE_WALL_H - 0.12, NE_WALL_H - 0.06, NE_WALL_V + 0.01, NE_IRON);   // protestant.ts:1888
  for (const double u : {mid - 1.6, mid + 1.6}) pr(rect(u - 0.3, u + 0.3, NE_WALL_V - 0.3, NE_WALL_V + 0.3), 0, NE_WALL_H + 0.5, tone(stone, 1.1), tone(stone, 0.95));   // protestant.ts:1889
}

}  // namespace geo
