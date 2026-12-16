// paris/audit/towers.ts — tourHorizons and hotelMeridienEtoile (the two big towers the audit found missing), line by line.
// `// towers.ts:N` tags on every block. Uses enframe (paris_museums_enframe.hpp: registerRingEN, ccwEN, tools, Frame) and
// tower-free MeshBuilder calls: capPolygonWithHoles from mesh_builder.hpp, hex from kit.hpp, jsnum.hpp for Math.*.
// The ring data are the TS arrays copied in as braces (HOR, MER, MER_HOLE and the SLAB of MERIDIEN).
#pragma once
#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {

namespace audit_towers_ts {  // towers.ts's file-local names
using EN = enframe::EN;

// towers.ts:16
inline const std::vector<EN> HOR = {{-7244.9, -3603.9}, {-7201.0, -3682.4}, {-7192.3, -3674.4}, {-7166.7, -3651.2}, {-7164.2, -3648.2}, {-7157.0, -3639.3}, {-7177.9, -3602.0}, {-7189.1, -3582.2}, {-7193.3, -3574.7}, {-7211.0, -3584.8}, {-7210.0, -3586.7}, {-7202.9, -3599.5}, {-7218.8, -3608.4}, {-7226.1, -3595.7}, {-7227.1, -3593.9}};
// towers.ts:17
inline const std::vector<EN> MER = {{-3465.0, 2061.8}, {-3460.7, 2060.3}, {-3452.8, 2051.1}, {-3446.2, 2056.3}, {-3450.5, 2061.4}, {-3432.8, 2077.4}, {-3426.1, 2083.4}, {-3419.4, 2089.5}, {-3412.7, 2081.2}, {-3411.8, 2080.1}, {-3408.5, 2076.1}, {-3398.9, 2064.2}, {-3397.1, 2062.1}, {-3393.5, 2057.7}, {-3373.8, 2073.9}, {-3371.1, 2076.3}, {-3368.9, 2078.6}, {-3367.3, 2080.6}, {-3365.9, 2082.5}, {-3364.4, 2081.6}, {-3350.4, 2093.1}, {-3351.1, 2096.5}, {-3349.5, 2096.8}, {-3350.1, 2100.1}, {-3347.7, 2100.5}, {-3350.1, 2113.7}, {-3352.6, 2128.4}, {-3353.3, 2131.8}, {-3346.5, 2147.9}, {-3342.9, 2156.4}, {-3356.8, 2161.9}, {-3359.8, 2163.1}, {-3360.6, 2161.2}, {-3363.8, 2162.4}, {-3367.4, 2153.8}, {-3364.3, 2152.4}, {-3366.4, 2147.3}, {-3376.5, 2151.3}, {-3397.3, 2132.3}, {-3393.4, 2124.4}, {-3398.1, 2122.7}, {-3399.2, 2122.2}, {-3402.1, 2120.8}, {-3431.4, 2129.0}, {-3424.1, 2155.3}, {-3420.4, 2155.8}, {-3420.6, 2158.7}, {-3417.8, 2159.0}, {-3418.0, 2160.1}, {-3419.1, 2170.5}, {-3419.8, 2176.7}, {-3420.5, 2183.0}, {-3426.8, 2182.1}, {-3427.4, 2179.9}, {-3429.8, 2180.6}, {-3430.7, 2177.5}, {-3431.7, 2174.0}, {-3432.7, 2174.3}, {-3449.8, 2114.5}};
// towers.ts:18
inline const std::vector<EN> MER_HOLE = {{-3402.9, 2110.1}, {-3400.7, 2105.0}, {-3395.1, 2097.4}, {-3388.3, 2091.9}, {-3382.3, 2088.9}, {-3381.3, 2089.0}, {-3380.1, 2089.6}, {-3379.6, 2090.1}, {-3374.2, 2100.4}, {-3373.1, 2105.1}, {-3373.2, 2115.4}, {-3373.7, 2116.9}, {-3374.4, 2117.6}, {-3375.9, 2118.1}, {-3386.5, 2118.1}, {-3394.8, 2115.5}};

// towers.ts:24 — HORIZONS: the lidar rectangle of the tower, east/north metres about (city x -7195.0, z -3639.5)
inline const double HZ_CX = -7195.0, HZ_CZ = -3639.5;
inline const std::vector<EN> HZ_TOWER = {{-30, 20.3}, {2.3, 35.3}, {27.8, -10.5}, {-0.8, -27.8}};
inline const double HZ_H = 88, HZ_BASE_H = 27, HZ_FLOOR = 4, HZ_WIN_LO = 1.1, HZ_WIN_HI = 3.0;
// towers.ts:30 — stacked volumes: the height each tone band ends at, and its tone
inline const std::vector<std::pair<double, const char*>> HZ_BANDS = {{27, "#b3452c"}, {47, "#d7582b"}, {66, "#e0702e"}, {88, "#cf4a27"}};
inline const char* HZ_BASE = "#9c3b2b";
inline const char* HZ_GLASS = "#2b2523";
inline const char* HZ_ROOF = "#6a625c";
inline const char* HZ_LEDGE = "#7d2f22";
inline const double HZ_LEDGE_OUT = 1.012;

// towers.ts:42 — MERIDIEN
inline const std::vector<EN> MER_SLAB = {{-3431.1, 2181.5}, {-3418.6, 2180.7}, {-3418.7, 2158.2}, {-3429.4, 2129.3}, {-3434.4, 2111.9}, {-3446.0, 2075.5}, {-3454.3, 2056.4}, {-3463.0, 2061.4}};
inline const double MD_WING_H = 26, MD_SLAB_H = 33, MD_FLOOR = 3, MD_WIN_LO = 0.9, MD_WIN_HI = 2.2;
inline const char* MD_WALL = "#d9d4c8";
inline const char* MD_SLAB_WALL = "#cfcabd";
inline const char* MD_GLASS = "#2a3138";
inline const char* MD_ROOF = "#8c8a84";
inline const double MD_BASEH = 4.5;

// towers.ts:34 — ribbons(T, ringIn, y0, y1, floor, lo, hi, glass, inward): a dark ribbon of window per floor on every wall,
// standing proud of the wall by 0.09 m
inline void ribbons(enframe::Tools& T, std::vector<EN> ringIn, double y0, double y1, double floor_, double lo, double hi, const Rgb& glass,
                    bool inward = false) {
  std::vector<EN> ring = enframe::ccwEN(ringIn);
  if (inward) std::reverse(ring.begin(), ring.end());
  for (size_t i = 0; i < ring.size(); i++) {
    const EN a = ring[i], b = ring[(i + 1) % ring.size()];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 2.5) continue;
    const double ox = (b[1] - a[1]) / l * 0.09, oy = -(b[0] - a[0]) / l * 0.09;
    // trim the ends so the ribbon stops short of the corners
    const double t = jsMin(0.45, 0.6 / l);
    const EN A{a[0] + (b[0] - a[0]) * t + ox, a[1] + (b[1] - a[1]) * t + oy};
    const EN B{b[0] - (b[0] - a[0]) * t + ox, b[1] - (b[1] - a[1]) * t + oy};
    for (double y = y0; y + hi <= y1; y += floor_)
      T.poly({V3{A[0], A[1], y + lo}, V3{B[0], B[1], y + lo}, V3{B[0], B[1], y + hi}, V3{A[0], A[1], y + hi}}, glass,
             V3{(b[1] - a[1]) / l * (inward ? -1 : 1), -(b[0] - a[0]) / l * (inward ? -1 : 1), 0});
  }
}

// towers.ts:50 — grow(r, k): the ring scaled by k about its vertex average
inline std::vector<EN> grow(const std::vector<EN>& r, double k) {
  double sx = 0, sy = 0;
  for (const EN& p : r) sx += p[0];
  for (const EN& p : r) sy += p[1];
  const double cx = sx / r.size(), cy = sy / r.size();
  std::vector<EN> o;
  for (const EN& p : r) o.push_back(EN{cx + (p[0] - cx) * k, cy + (p[1] - cy) * k});
  return o;
}

}  // namespace audit_towers_ts

namespace audit_towers {
using namespace audit_towers_ts;

// towers.ts:54 — tourHorizons: Boulogne-Billancourt, a 36 x 55 m rotated tower to 88 m in a 27 m U-shaped base
inline void tourHorizons(MeshBuilder& out, const Fit& fit) {
  const enframe::Frame F = enframe::registerRingEN(HOR, fit);
  enframe::Tools T = enframe::tools(out, F);
  std::vector<EN> tower;
  for (const EN& p : HZ_TOWER) tower.push_back(EN{HZ_CX + p[0], HZ_CZ + p[1]});
  // the U-shaped base: the whole OSM outline at base height; the tower stands through it
  T.prism(HOR, 0.0, HZ_BASE_H, hex(HZ_BASE), std::optional<Rgb>(hex(HZ_ROOF)), 4, 0.05);
  ribbons(T, HOR, 3, HZ_BASE_H, 3.5, 1.0, 2.6, hex(HZ_GLASS));
  // the tower: tone bands, a ledge at each change, ribbon windows every floor
  double lo = 0;
  for (const auto& band : HZ_BANDS) {
    const double hi = band.first;
    const Rgb c = hex(band.second);
    T.prism(tower, lo, hi, c, hi >= HZ_H ? std::optional<Rgb>(hex(HZ_ROOF)) : std::nullopt, 4, 0.05);
    if (hi < HZ_H) T.prism(grow(tower, HZ_LEDGE_OUT), hi - 0.5, hi + 0.3, hex(HZ_LEDGE), std::optional<Rgb>(hex(HZ_LEDGE)));
    lo = hi;
  }
  ribbons(T, tower, HZ_BASE_H + 1, HZ_H - 2, HZ_FLOOR, HZ_WIN_LO, HZ_WIN_HI, hex(HZ_GLASS));
  // roof plant
  T.prism(grow(tower, 0.55), HZ_H, HZ_H + 3.5, hex("#8a847d"), std::optional<Rgb>(hex(HZ_ROOF)));
}

// towers.ts:76 — hotelMeridienEtoile: 81 bd Gouvion-Saint-Cyr, 1972; a wing round a courtyard and a slab rising on the west
inline void hotelMeridienEtoile(MeshBuilder& out, const Fit& fit) {
  const enframe::Frame F = enframe::registerRingEN(MER, fit);
  enframe::Tools T = enframe::tools(out, F);
  const std::vector<EN> ring = enframe::ccwEN(MER);
  std::vector<EN> hole = enframe::ccwEN(MER_HOLE);
  std::reverse(hole.begin(), hole.end());
  const Rgb wallC = hex(MD_WALL);
  for (size_t i = 0; i < ring.size(); i++) T.wall(ring[i], ring[(i + 1) % ring.size()], 0.0, MD_WING_H, wallC, 4, 0.04);
  for (size_t i = 0; i < hole.size(); i++) T.wall(hole[i], hole[(i + 1) % hole.size()], 0.0, MD_WING_H, wallC, 4, 0.04);
  std::vector<Ring> rings;
  for (const std::vector<EN>* r : std::vector<const std::vector<EN>*>{&ring, &hole}) {
    Ring xz;
    for (const EN& p : *r) xz.push_back(F.xz(p[0], p[1]));
    rings.push_back(xz);
  }
  capPolygonWithHoles(out, rings, F.y0 + MD_WING_H, hex(MD_ROOF), 0);
  ribbons(T, MER, MD_BASEH, MD_WING_H, MD_FLOOR, MD_WIN_LO, MD_WIN_HI, hex(MD_GLASS));
  ribbons(T, MER_HOLE, MD_BASEH, MD_WING_H, MD_FLOOR, MD_WIN_LO, MD_WIN_HI, hex(MD_GLASS), true);
  // the slab rising above the wing on the west
  T.prism(MER_SLAB, MD_WING_H, MD_SLAB_H, hex(MD_SLAB_WALL), std::optional<Rgb>(hex(MD_ROOF)), 4, 0.04);
  ribbons(T, MER_SLAB, MD_WING_H, MD_SLAB_H, MD_FLOOR, MD_WIN_LO, MD_WIN_HI, hex(MD_GLASS));
}

}  // namespace audit_towers

}  // namespace geo
