// paris/defense-famous/coeurDefense.ts — CŒUR DÉFENSE (Viguier, 2001), WHOLE FILE. Line-by-line; `// coeurDefense.ts:N` tags.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {

using enframe::EN;
using enframe::hull;

namespace coeur_defense_ts {  // coeurDefense.ts's file-local constants, outlines and helpers
// coeurDefense.ts:14
inline const std::array<std::array<double, 2>, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// coeurDefense.ts:15
inline const double GLASS = surfaceTag("glass");
// coeurDefense.ts:16
inline const double METAL = surfaceTag("metal");

// tunables  coeurDefense.ts:19-35
inline const std::string CD_PANEL = "#e8dcbc";        // pale cream-silver spandrel
inline const std::string CD_PANEL_SHADE = "#cbbf9f";  // the spandrel on the shaded side
inline const std::string CD_GLASS = "#8a9088";        // grey-green window band
inline const std::string CD_GLASS_SKY = "#b3bab2";    // the window band catching sky
inline const std::string CD_CORNICE = "#e8e4d6";
inline const std::string CD_BLOCK_GLASS = "#5d6a72";  // the lower block's grid glass
inline const std::string CD_BLOCK_FRAME = "#c9ccc9";
inline const std::string CD_ROOF = "#8a8a86";
inline const std::string CD_PLANT = "#a3a39c";
inline constexpr double CD_FLOOR = 3.75;              // storey height, m
inline constexpr double CD_WIN = 1.25;                // window band height within a storey
inline constexpr double CD_FOOT = -6;                 // walls run below the dalle so the foot never floats
inline const EN CD_SKY_DIR{0.3, -0.95};
inline constexpr double TOWER_TOP = 149;
inline constexpr double PLANT_TOP = 154;
inline constexpr double CORNICE_H = 4;
inline constexpr double BLOCK_TOP = 36.5;

// coeurDefense.ts:37 — tower A (east), anticlockwise, metres east/north
inline const std::vector<EN> TOWER_A{{-42.4, 26.6}, {-42.2, 25.2}, {-41.8, 23.6}, {-41.0, 21.8}, {-40.0, 20.2}, {-38.5, 18.5}, {-37.0, 17.3}, {-34.1, 16.0}, {-31.7, 15.5}, {-29.6, 15.4}, {-28.2, 15.6}, {-25.9, 16.2}, {-24.4, 16.9}, {-22.7, 18.0}, {-21.4, 19.3}, {-20.2, 21.0}, {-10.6, 40.6}, {-9.5, 42.9}, {-7.8, 46.4}, {4.5, 72.0}, {5.0, 73.7}, {5.2, 75.7}, {5.0, 77.4}, {4.5, 79.6}, {4.0, 81.0}, {2.9, 82.8}, {0.7, 85.1}, {-1.3, 86.5}, {-3.0, 87.2}, {-5.3, 87.7}, {-7.2, 87.8}, {-9.1, 87.6}, {-10.8, 87.2}, {-12.0, 86.7}, {-13.8, 85.6}, {-15.1, 84.6}, {-16.4, 83.0}, {-29.3, 56.8}, {-31.4, 52.3}, {-37.0, 41.1}, {-41.3, 32.2}, {-42.0, 30.3}, {-42.3, 28.7}};
// coeurDefense.ts:38 — tower B (west)
inline const std::vector<EN> TOWER_B{{-87.5, 18.9}, {-87.5, 16.9}, {-87.1, 14.7}, {-86.6, 13.5}, {-85.7, 11.6}, {-84.4, 9.8}, {-82.9, 8.6}, {-81.7, 7.7}, {-79.1, 6.5}, {-76.6, 6.1}, {-74.0, 6.1}, {-71.8, 6.7}, {-69.3, 7.8}, {-68.5, 8.4}, {-67.2, 9.5}, {-66.6, 10.3}, {-64.2, 14.0}, {-48.6, 46.6}, {-43.0, 58.2}, {-41.0, 62.4}, {-40.3, 63.6}, {-39.8, 65.7}, {-39.7, 68.0}, {-40.0, 70.3}, {-40.7, 72.3}, {-41.6, 74.0}, {-43.2, 75.9}, {-44.7, 77.2}, {-46.5, 78.3}, {-48.5, 79.0}, {-50.4, 79.3}, {-52.3, 79.4}, {-54.4, 79.1}, {-55.8, 78.7}, {-57.7, 77.8}, {-59.4, 76.7}, {-60.9, 75.1}, {-62.3, 73.0}, {-62.5, 72.7}, {-86.7, 22.6}, {-87.3, 20.8}};
// coeurDefense.ts:42 — relation 3071676's outline: the spine and the three south fingers (small entrance bumps dropped)
inline const std::vector<EN> BLOCK{{-67.2, 9.5}, {-51.4, -1.0}, {-58.6, -16.1}, {-59.1, -18.0}, {-59.2, -20.4}, {-58.5, -23.0}, {-57.3, -25.2}, {-55.5, -26.9}, {-53.4, -28.1}, {-51.2, -28.7}, {-48.6, -28.7}, {-46.2, -28.1}, {-44.3, -27.0}, {-42.7, -25.5}, {-41.8, -24.2}, {-34.5, -9.1}, {-24.5, -13.8}, {-18.1, -16.9}, {-25.5, -32.1}, {-25.8, -33.7}, {-26.0, -35.8}, {-25.6, -38.0}, {-24.7, -40.2}, {-23.0, -42.2}, {-22.1, -43.0}, {-20.6, -43.9}, {-18.1, -44.6}, {-15.5, -44.7}, {-13.3, -44.1}, {-11.0, -42.9}, {-9.7, -41.7}, {-8.6, -40.2}, {-1.2, -24.9}, {15.2, -32.8}, {8.0, -47.7}, {7.4, -50.2}, {7.3, -51.8}, {7.6, -53.6}, {8.7, -56.1}, {10.3, -58.1}, {12.4, -59.5}, {15.0, -60.4}, {17.2, -60.5}, {19.8, -60.0}, {22.1, -58.8}, {23.8, -57.2}, {24.8, -55.8}, {32.0, -40.8}, {36.7, -31.2}, {48.9, -5.8}, {67.0, 31.6}, {42.1, 43.5}, {34.7, 26.4}, {33.0, 22.6}, {24.0, 26.7}, {25.7, 30.4}, {33.7, 47.6}, {8.9, 59.4}, {0.7, 42.4}, {-1.0, 38.8}, {-9.5, 42.9}, {-10.6, 40.6}, {-20.2, 21.0}, {-21.4, 19.3}, {-22.7, 18.0}, {-24.4, 16.9}, {-25.9, 16.2}, {-28.2, 15.6}, {-29.6, 15.4}, {-31.7, 15.5}, {-34.1, 16.0}, {-37.0, 17.3}, {-38.5, 18.5}, {-40.0, 20.2}, {-41.0, 21.8}, {-41.8, 23.6}, {-42.2, 25.2}, {-42.4, 26.6}, {-42.3, 28.7}, {-42.0, 30.3}, {-41.3, 32.2}, {-37.0, 41.1}, {-48.6, 46.6}, {-64.2, 14.0}, {-66.6, 10.3}};

// coeurDefense.ts:44 — const hullArea = (r) => |shoelace of hull(r)| / 2
inline double hullArea(const std::vector<EN>& r) {
  const std::vector<EN> h = hull(r);
  double A = 0;
  for (size_t i = 0; i < h.size(); i++) { const EN p = h[i], q = h[(i + 1) % h.size()]; A += p[0] * q[1] - q[0] * p[1]; }
  return std::fabs(A) / 2;
}
// coeurDefense.ts:47 — a plant box inset along a tower's long axis (the middle 60%, 55% of the width)
inline std::vector<EN> plantOf(const std::vector<EN>& r) {
  EN c{0, 0};
  for (const EN& p : r) { c = EN{c[0] + p[0] / r.size(), c[1] + p[1] / r.size()}; }
  std::vector<EN> out;
  for (const EN& p : r) out.push_back(EN{c[0] + (p[0] - c[0]) * 0.55, c[1] + (p[1] - c[1]) * 0.55});
  return out;
}
}  // namespace coeur_defense_ts

// coeurDefense.ts:52 — export function coeurDefense(out, fit)
inline void coeurDefense(MeshBuilder& out, const Fit& fit) {
  using namespace coeur_defense_ts;
  using namespace enframe;
  // coeurDefense.ts:54-58 — the loader hands the relation outline, the towers' outline, or the hull of everything: register on the nearest
  std::vector<EN> all = BLOCK;  // coeurDefense.ts:54
  all.insert(all.end(), TOWER_A.begin(), TOWER_A.end());
  all.insert(all.end(), TOWER_B.begin(), TOWER_B.end());
  std::vector<EN> towersAB = TOWER_A;  // [...TOWER_A, ...TOWER_B]
  towersAB.insert(towersAB.end(), TOWER_B.begin(), TOWER_B.end());
  const std::vector<std::vector<EN>> cands{all, BLOCK, towersAB, TOWER_A, TOWER_B};  // coeurDefense.ts:55
  std::vector<EN> reg = all;  // coeurDefense.ts:56
  if (fit.ring && fit.ring->size() >= 3) {  // coeurDefense.ts:57
    std::vector<EN> fr;
    for (const P2& q : *fit.ring) fr.push_back(EN{q.x, q.z});
    const double g = hullArea(fr);  // coeurDefense.ts:57
    std::vector<EN> best = all;  // coeurDefense.ts:58 — reduce starting from `all`
    for (const std::vector<EN>& c : cands) {
      if (std::fabs(hullArea(c) - g) < std::fabs(hullArea(best) - g)) best = c;
    }
    reg = best;  // coeurDefense.ts:58
  }
  const Frame F = registerRing(reg, fit);  // coeurDefense.ts:59
  Tools T(out, F);  // coeurDefense.ts:59

  // coeurDefense.ts:61 — walls of a ring: one quad per segment, a band of glass every floor, a cornice at the top
  using WallFn = std::function<Rgb(double)>;
  const auto skin = [&](const std::vector<EN>& ring, double top, const WallFn& wall, const WallFn* band, bool cornice) -> void {
    const std::vector<EN> r = ccwEN(ring);  // coeurDefense.ts:62
    for (size_t i = 0; i < r.size(); i++) {  // coeurDefense.ts:63
      const EN a = r[i], b = r[(i + 1) % r.size()];  // coeurDefense.ts:64
      const double L = jsHypot({b[0] - a[0], b[1] - a[1]});  // coeurDefense.ts:65
      if (L < 0.2) continue;  // coeurDefense.ts:66
      const EN ne{(b[1] - a[1]) / L, -(b[0] - a[0]) / L};  // coeurDefense.ts:67
      const V3 n = F.n(V3{ne[0], ne[1], 0});  // coeurDefense.ts:68
      const double f = 0.5 + 0.5 * (ne[0] * CD_SKY_DIR[0] + ne[1] * CD_SKY_DIR[1]);  // coeurDefense.ts:69
      const auto at = [&](const EN& p, double h, double o) -> V3 { return F.p(p[0] + ne[0] * o, p[1] + ne[1] * o, h); };  // coeurDefense.ts:70
      const auto q = [&](double y0, double y1, double o, const Rgb& c, double tag) -> void {  // coeurDefense.ts:71
        out.quad({at(a, y0, o), at(b, y0, o), at(b, y1, o), at(a, y1, o)}, n, UV, c, tag);
      };
      q(CD_FOOT, top, 0, wall(f), METAL);  // coeurDefense.ts:72
      if (band) for (double y = CD_FLOOR * 1.4; y < top - (cornice ? CORNICE_H : 1); y += CD_FLOOR) q(y, y + CD_WIN, 0.06, (*band)(f), GLASS);  // coeurDefense.ts:73
      if (cornice) q(top - CORNICE_H, top + 0.6, 0.35, hex(CD_CORNICE), METAL);  // coeurDefense.ts:74
    }  // coeurDefense.ts:75
  };
  // coeurDefense.ts:76-77
  const WallFn panel = [](double f) -> Rgb { return mix(hex(CD_PANEL_SHADE), hex(CD_PANEL), f); };
  const WallFn glass = [](double f) -> Rgb { return mix(hex(CD_GLASS), hex(CD_GLASS_SKY), f); };
  for (const std::vector<EN>* t : {&TOWER_A, &TOWER_B}) {  // coeurDefense.ts:78
    skin(*t, TOWER_TOP, panel, &glass, true);  // coeurDefense.ts:79
    T.cap(*t, TOWER_TOP + 0.6, hex(CD_ROOF));  // coeurDefense.ts:80
    const std::vector<EN> p = plantOf(*t);  // coeurDefense.ts:81
    const WallFn plant = [](double) -> Rgb { return hex(CD_PLANT); };
    skin(p, PLANT_TOP, plant, nullptr, false);  // coeurDefense.ts:82
    T.cap(p, PLANT_TOP, hex(CD_PLANT));  // coeurDefense.ts:83
  }  // coeurDefense.ts:84
  // coeurDefense.ts:85 — the block: grid glass with pale floor lines
  const Rgb bg = hex(CD_BLOCK_GLASS), bs = hex(CD_GLASS_SKY);  // coeurDefense.ts:86
  const WallFn blockWall = [bg, bs](double f) -> Rgb { return mix(bg, bs, 0.35 * f); };  // coeurDefense.ts:87
  const WallFn blockBand = [](double) -> Rgb { return hex(CD_BLOCK_FRAME); };
  skin(BLOCK, BLOCK_TOP, blockWall, &blockBand, false);  // coeurDefense.ts:87
  T.cap(BLOCK, BLOCK_TOP, hex(CD_ROOF));  // coeurDefense.ts:88
}  // coeurDefense.ts:89

}  // namespace geo
