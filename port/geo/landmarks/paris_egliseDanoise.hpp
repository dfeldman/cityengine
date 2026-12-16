// landmarks/paris/protestant.ts — egliseDanoise (Église danoise, rue Lord Byron). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace egliseDanoise_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:1899 the footprint ring
const std::vector<EN> DK_RING = {EN{-2410.8, 1451.1}, EN{-2418.4, 1435.6}, EN{-2400.4, 1426.7}, EN{-2398.8, 1429.9}, EN{-2397.1, 1433.1}, EN{-2392.8, 1442.0}, EN{-2401.7, 1446.5}};
constexpr EN DK_FA = {-2410.8, 1451.1}, DK_FB = {-2392.8, 1442.0};   // protestant.ts:1900
const Rgb DK_WALL = {0.86, 0.82, 0.66};    // protestant.ts:1901
const Rgb DK_GRANITE = {0.60, 0.60, 0.58};   // protestant.ts:1902
const Rgb DK_GLASS = {0.09, 0.10, 0.11};     // protestant.ts:1903
const Rgb DK_TILE = {0.21, 0.19, 0.19};      // protestant.ts:1904
const Rgb DK_WOOD = {0.27, 0.14, 0.07};      // protestant.ts:1905
constexpr double DK_EAVE = 9.7;              // protestant.ts:1906 wall top / street eave
constexpr double DK_RIDGE = 11.9;            // protestant.ts:1907 ridge height
constexpr double DK_PLINTH = 1.3;            // protestant.ts:1908 granite plinth height
constexpr double DK_BAY_W = 3.9;             // protestant.ts:1909 door bay width (west end)
constexpr double DK_PITCH = 3.25;            // protestant.ts:1910 window pitch
constexpr int DK_WIN_N = 5;                  // protestant.ts:1911 tall windows
constexpr double DK_WIN_W = 1.9, DK_WIN_Y0 = 3.5, DK_WIN_Y1 = 8.3;   // protestant.ts:1912
constexpr double DK_PILASTER = 0.3;          // protestant.ts:1913 strip width beside each window
constexpr double DK_DOOR_U0 = 0.6, DK_DOOR_W = 2.2, DK_DOOR_H = 3.0;   // protestant.ts:1914
constexpr double DK_SMALL_Y0 = 7.2, DK_SMALL_Y1 = 8.5, DK_SMALL_W = 1.8;   // protestant.ts:1915
constexpr double DK_MULL = 0.42;             // protestant.ts:1916 leaded-glass grid step

}  // namespace egliseDanoise_ts

// protestant.ts:1918 egliseDanoise
inline void egliseDanoise(MeshBuilder& out, const Fit& fit) {
  using namespace egliseDanoise_ts;
  const enframe::Frame F = enframe::registerRing(DK_RING, fit);   // protestant.ts:1919
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:1919
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:1920 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  const double L = jsHypot({DK_FB[0] - DK_FA[0], DK_FB[1] - DK_FA[1]});   // protestant.ts:1921
  const EN fu = {(DK_FB[0] - DK_FA[0]) / L, (DK_FB[1] - DK_FA[1]) / L}, fn = {-fu[1], fu[0]};   // protestant.ts:1922
  auto EN_ = [&](double u, double v) -> EN { return {DK_FA[0] + fu[0] * u + fn[0] * v, DK_FA[1] + fu[1] * u + fn[1] * v}; };   // protestant.ts:1923
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };   // protestant.ts:1924
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };   // protestant.ts:1925
  const V3 hint = {fn[0], fn[1], 0};   // protestant.ts:1926
  auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {   // protestant.ts:1927
    poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hint);
  };
  double depth = 0;   // protestant.ts:1929
  for (const EN& q : DK_RING) depth = jsMax(depth, -((q[0] - DK_FA[0]) * fn[0] + (q[1] - DK_FA[1]) * fn[1]));   // protestant.ts:1930

  // ---- body and the low tiled roof falling to the street   (protestant.ts:1932)
  pr(DK_RING, 0.0, DK_EAVE, DK_WALL, DK_TILE);   // protestant.ts:1933
  {   // protestant.ts:1934
    const double vA = 0.3, vR = -depth / 2, vB = -depth + 0.1, y0 = DK_EAVE - 0.05;
    poly({P(-0.1, vA, y0), P(L + 0.1, vA, y0), P(L + 0.1, vR, DK_RIDGE), P(-0.1, vR, DK_RIDGE)}, DK_TILE, V3{fn[0] * 0.3, fn[1] * 0.3, 1});   // protestant.ts:1935
    poly({P(-0.1, vB, y0), P(L + 0.1, vB, y0), P(L + 0.1, vR, DK_RIDGE), P(-0.1, vR, DK_RIDGE)}, tone(DK_TILE, 0.9), V3{-fn[0] * 0.3, -fn[1] * 0.3, 1});   // protestant.ts:1936
    for (const double u : {-0.1, L + 0.1}) poly({P(u, vA, y0), P(u, vB, y0), P(u, vR, DK_RIDGE)}, DK_WALL, V3{fu[0] * (u < 1 ? -1 : 1), fu[1] * (u < 1 ? -1 : 1), 0});   // protestant.ts:1937
    band(-0.1, L + 0.1, DK_EAVE - 0.35, DK_EAVE + 0.02, 0.3, tone(DK_WALL, 1.08));   // protestant.ts:1938 eaves fascia
  }
  band(0, L, 0, DK_PLINTH, 0.05, DK_GRANITE);   // protestant.ts:1939 granite plinth
  band(0, L, DK_PLINTH, DK_PLINTH + 0.18, 0.1, tone(DK_WALL, 1.1));   // protestant.ts:1940 plinth ledge
  band(0, L, DK_EAVE - 1.0, DK_EAVE - 0.7, 0.1, tone(DK_WALL, 1.1));   // protestant.ts:1941 upper frieze band

  // ---- pilaster grid: vertical strips beside each window, top and bottom rails   (protestant.ts:1943)
  auto strip = [&](double u) { pr(rect(u - DK_PILASTER / 2, u + DK_PILASTER / 2, 0, 0.14), DK_PLINTH, DK_EAVE - 0.35, tone(DK_WALL, 1.1), tone(DK_WALL, 1.0)); };   // protestant.ts:1944
  strip(0.2); strip(DK_BAY_W);   // protestant.ts:1945
  auto wc = [&](int i) -> double { return DK_BAY_W + DK_PITCH * (i + 0.5); };   // protestant.ts:1946
  for (int i = 0; i < DK_WIN_N; i++) {   // protestant.ts:1947
    const double c = wc(i), hw = DK_WIN_W / 2;   // protestant.ts:1948
    strip(DK_BAY_W + DK_PITCH * (i + 1));   // protestant.ts:1949
    band(c - hw - 0.12, c + hw + 0.12, DK_WIN_Y0 - 0.12, DK_WIN_Y1 + 0.12, 0.1, tone(DK_WALL, 1.12));   // protestant.ts:1950 window reveal
    band(c - hw, c + hw, DK_WIN_Y0, DK_WIN_Y1, 0.14, DK_GLASS);   // protestant.ts:1951
    for (double y = DK_WIN_Y0 + DK_MULL; y < DK_WIN_Y1; y += DK_MULL) band(c - hw, c + hw, y - 0.025, y + 0.025, 0.16, tone(DK_WALL, 0.45));   // protestant.ts:1952
    for (double u = c - hw + DK_MULL; u < c + hw - 0.1; u += DK_MULL) band(u - 0.025, u + 0.025, DK_WIN_Y0, DK_WIN_Y1, 0.16, tone(DK_WALL, 0.45));   // protestant.ts:1953
    band(c - hw + 0.1, c + hw - 0.1, DK_PLINTH + 0.5, DK_WIN_Y0 - 0.5, 0.11, tone(DK_WALL, 0.93));   // protestant.ts:1954 sunk panel below
  }

  // ---- the door bay: oak double door, laurel cross, small square window   (protestant.ts:1957)
  const double d0 = DK_DOOR_U0, d1 = DK_DOOR_U0 + DK_DOOR_W, dc = (d0 + d1) / 2;   // protestant.ts:1958
  band(d0 - 0.1, d1 + 0.1, 0, DK_DOOR_H + 0.1, 0.1, tone(DK_WALL, 1.1));   // protestant.ts:1959
  band(d0, d1, 0, DK_DOOR_H, 0.16, DK_WOOD);   // protestant.ts:1960
  band(dc - 0.03, dc + 0.03, 0, DK_DOOR_H, 0.18, tone(DK_WOOD, 0.6));   // protestant.ts:1961
  for (double y = 0.5; y < DK_DOOR_H; y += 0.45) band(d0 + 0.1, d1 - 0.1, y, y + 0.03, 0.18, tone(DK_WOOD, 1.4));   // protestant.ts:1962
  band(dc - 0.55, dc + 0.55, 5.45, 5.6, 0.18, tone(DK_WALL, 1.25));   // protestant.ts:1963 cross: arm
  band(dc - 0.08, dc + 0.08, 4.1, 6.9, 0.18, tone(DK_WALL, 1.25));   // protestant.ts:1964 cross: stem
  for (const int s : {-1, 1}) band(dc + s * 0.32 - 0.05, dc + s * 0.32 + 0.05, 4.3, 5.6, 0.16, tone(DK_WALL, 0.8));   // protestant.ts:1965 laurel sprays
  band(dc - DK_SMALL_W / 2, dc + DK_SMALL_W / 2, DK_SMALL_Y0, DK_SMALL_Y1, 0.14, DK_GLASS);   // protestant.ts:1966
  band(dc - DK_SMALL_W / 2 - 0.15, dc + DK_SMALL_W / 2 + 0.15, DK_SMALL_Y0 - 0.15, DK_SMALL_Y0, 0.13, tone(DK_WALL, 1.15));   // protestant.ts:1967 sill
  band(dc - 0.03, dc + 0.03, DK_SMALL_Y0, DK_SMALL_Y1, 0.16, tone(DK_WALL, 0.45));   // protestant.ts:1968
  band(dc - DK_SMALL_W / 2, dc + DK_SMALL_W / 2, (DK_SMALL_Y0 + DK_SMALL_Y1) / 2 - 0.03, (DK_SMALL_Y0 + DK_SMALL_Y1) / 2 + 0.03, 0.16, tone(DK_WALL, 0.45));   // protestant.ts:1969
}

}  // namespace geo
