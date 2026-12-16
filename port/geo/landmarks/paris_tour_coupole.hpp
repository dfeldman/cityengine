// paris/defense-famous/tourCoupole.ts — TOUR COUPOLE (La Defense), WHOLE FILE. Line-by-line; `// tourCoupole.ts:N` tags.
// Uses enframe (registerRing, Tools, ccwEN, hull, mix), kit.hpp hex, jsnum.hpp (jsHypot, jsMin).
#pragma once
#include <cmath>
#include <functional>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {

namespace tour_coupole_ts {  // tourCoupole.ts's file-local tunables and rings
// tourCoupole.ts:17
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// tourCoupole.ts:18
inline const double GLASS = surfaceTag("glass");
// tourCoupole.ts:19
inline const double METAL = surfaceTag("metal");
// tourCoupole.ts:22
inline const char* CP_DARK = "#4a5866";
// tourCoupole.ts:23
inline const char* CP_SKY = "#a9bdd0";
// tourCoupole.ts:24
inline const double CP_TOP_LIFT = 0.3;
// tourCoupole.ts:25
inline const char* CP_BAND = "#3d4954";
// tourCoupole.ts:26
inline const char* CP_FRAME = "#d3d8dc";
// tourCoupole.ts:27
inline const char* CP_ROOF = "#55585a";
// tourCoupole.ts:28
inline const char* CP_PLANT = "#6c7073";
// tourCoupole.ts:29
inline const char* CP_PAVILION = "#4a5560";
// tourCoupole.ts:30
inline const double CP_FLOOR = 3.8;
// tourCoupole.ts:31
inline const double CP_BAND_H = 0.5;
// tourCoupole.ts:32
inline const double CP_FOOT = -6;
// tourCoupole.ts:33
inline const enframe::EN CP_SKY_DIR = {0.35, -0.94};

// tourCoupole.ts:36 lobe rings (E/N metres) with MNS tops above the dalle
struct Lobe { double top; std::vector<enframe::EN> ring; };
// tourCoupole.ts:36
inline const std::vector<Lobe> LOBES = {
    {179, {{-12.9, -0.2}, {-10.5, -8.2}, {-1.1, -13.2}, {11.5, -19.3}, {12.4, -18.9}, {17.4, -10.4}, {8.0, 18.0}, {-1.2, 21.8}, {-2.2, 21.4}, {-8.4, 8.9}}},
    {110, {{8.0, 18.0}, {17.4, -10.4}, {21.9, -2.8}, {25.0, 2.4}, {21.1, 12.1}, {15.9, 14.7}}},
    {161, {{-24.9, 28.3}, {-21.8, 19.2}, {-11.6, 14.0}, {-8.4, 8.9}, {-2.2, 21.4}, {-1.2, 21.8}, {-6.8, 36.2}, {-4.9, 40.0}, {-4.0, 41.8}, {-6.8, 49.2}, {-7.8, 49.7}, {-15.6, 47.1}}},
    {135, {{-4.5, -29.8}, {-1.3, -39.1}, {18.2, -48.5}, {25.7, -45.8}, {26.5, -44.8}, {25.1, -40.7}, {24.1, -36.8}, {18.4, -33.9}, {12.4, -18.9}, {11.5, -19.3}, {-1.1, -13.2}, {0.5, -19.4}}},
    {44, {{-41.9, 4.9}, {-39.2, -2.8}, {-38.2, -3.4}, {-28.4, -8.0}, {-19.3, -12.3}, {-10.5, -8.2}, {-12.9, -0.2}, {-8.4, 8.9}, {-11.6, 14.0}, {-21.8, 19.2}, {-24.9, 28.3}, {-32.3, 25.0}}},
    {34, {{-31.6, -24.7}, {-28.9, -31.8}, {-8.5, -41.5}, {-1.3, -39.1}, {-4.5, -29.8}, {0.5, -19.4}, {-1.1, -13.2}, {-10.5, -8.2}, {-19.3, -12.3}, {-28.4, -8.0}, {-26.3, -14.0}, {-31.2, -23.8}}},
};
// tourCoupole.ts:44
inline const std::vector<std::vector<enframe::EN>> PAVILIONS = {
    {{12.4, -18.9}, {18.4, -33.9}, {24.1, -36.8}, {25.1, -40.7}, {27.2, -37.0}, {40.6, -44.3}, {45.5, -42.6}, {44.3, -39.1}, {47.9, -37.7}, {46.6, -34.1}, {50.1, -32.9}, {48.3, -27.7}, {39.7, -23.9}, {42.1, -18.8}, {32.5, -13.9}, {34.6, -9.2}, {21.9, -2.8}, {17.4, -10.4}},
    {{-6.8, 36.2}, {-1.2, 21.8}, {8.0, 18.0}, {15.9, 14.7}, {17.3, 17.4}, {7.5, 22.3}, {9.6, 26.7}, {0.3, 31.3}, {2.5, 36.4}, {-4.9, 40.0}},
};
// tourCoupole.ts:48
inline const double PAVILION_H = 5;
// tourCoupole.ts:49
inline const std::vector<enframe::EN> PLANT = {{-3, -8}, {9, -13}, {12, -6}, {0, -1}};
// tourCoupole.ts:50
inline const double PLANT_H = 4;

// tourCoupole.ts:52
inline double hullArea(const std::vector<enframe::EN>& r) {
  const std::vector<enframe::EN> h = enframe::hull(r);
  double A = 0;
  for (size_t i = 0; i < h.size(); i++) {
    const enframe::EN p = h[i], q = h[(i + 1) % h.size()];
    A += p[0] * q[1] - q[0] * p[1];
  }
  return std::fabs(A) / 2;
}
}  // namespace tour_coupole_ts

// tourCoupole.ts:54 — export function tourCoupole(out, fit)
inline void tourCoupole(MeshBuilder& out, const Fit& fit) {
  using namespace tour_coupole_ts;
  // tourCoupole.ts:55 the loader hands either the relation's own outline (the main lobe) or the parts' hull: register on whichever matches
  std::vector<enframe::EN> all;
  for (const Lobe& l : LOBES) all.insert(all.end(), l.ring.begin(), l.ring.end());
  for (const auto& p : PAVILIONS) all.insert(all.end(), p.begin(), p.end());
  std::vector<enframe::EN> reg = all;  // tourCoupole.ts:57
  if (fit.ring && fit.ring->size() >= 3) {  // tourCoupole.ts:58
    std::vector<enframe::EN> fr;
    for (const P2& q : *fit.ring) fr.push_back({q.x, q.z});
    const double g = hullArea(fr);  // tourCoupole.ts:59
    if (std::fabs(g - hullArea(LOBES[0].ring)) < std::fabs(g - hullArea(all))) reg = LOBES[0].ring;  // tourCoupole.ts:60
  }
  const enframe::Frame F = enframe::registerRing(reg, fit);  // tourCoupole.ts:62
  enframe::Tools T = enframe::tools(out, F);
  const Rgb dark = hex(CP_DARK), sky = hex(CP_SKY), band = hex(CP_BAND), frame = hex(CP_FRAME);  // tourCoupole.ts:63

  // tourCoupole.ts:65
  auto walls = [&](const std::vector<enframe::EN>& ring, double top, const std::function<Rgb(double, double)>& glass, bool floors) {
    const std::vector<enframe::EN> r = enframe::ccwEN(ring);  // tourCoupole.ts:66
    for (size_t i = 0; i < r.size(); i++) {
      const enframe::EN a = r[i], b = r[(i + 1) % r.size()];
      const double L = jsHypot({b[0] - a[0], b[1] - a[1]});  // tourCoupole.ts:69
      if (L < 0.3) continue;                                  // tourCoupole.ts:70
      const enframe::EN ne = {(b[1] - a[1]) / L, -(b[0] - a[0]) / L};  // tourCoupole.ts:71 outward for an anticlockwise ring
      const V3 n = F.n({ne[0], ne[1], 0});                              // tourCoupole.ts:72
      const double facing = 0.5 + 0.5 * (ne[0] * CP_SKY_DIR[0] + ne[1] * CP_SKY_DIR[1]);  // tourCoupole.ts:73
      auto at = [&](const enframe::EN& p, double h, double o) -> V3 { return F.p(p[0] + ne[0] * o, p[1] + ne[1] * o, h); };  // tourCoupole.ts:74
      // tourCoupole.ts:75 three tone bands up the face, brightening with height (the sky's reflection)
      const double cuts[4] = {CP_FOOT, top * 0.4, top * 0.75, top};  // tourCoupole.ts:76
      for (int k = 0; k < 3; k++) {  // tourCoupole.ts:77
        const double y0 = cuts[k], y1 = cuts[k + 1];
        if (y1 <= y0) continue;  // tourCoupole.ts:79
        out.quad({at(a, y0, 0), at(b, y0, 0), at(b, y1, 0), at(a, y1, 0)}, n, UV, glass(facing, k / 2.0), GLASS);  // tourCoupole.ts:80
      }
      if (floors)  // tourCoupole.ts:82
        for (double y = CP_FLOOR; y < top - 1; y += CP_FLOOR)
          out.quad({at(a, y, 0.05), at(b, y, 0.05), at(b, y + CP_BAND_H, 0.05), at(a, y + CP_BAND_H, 0.05)}, n, UV, band, METAL);
      // tourCoupole.ts:83 crease mullion at the face's start, and the coping
      const enframe::EN t = {(b[0] - a[0]) / L, (b[1] - a[1]) / L};
      const enframe::EN a2 = {a[0] + t[0] * 1.0, a[1] + t[1] * 1.0};  // tourCoupole.ts:84
      out.quad({at(a, CP_FOOT, 0.12), at(a2, CP_FOOT, 0.12), at(a2, top, 0.12), at(a, top, 0.12)}, n, UV, frame, METAL);  // tourCoupole.ts:85
      out.quad({at(a, top - 1, 0.12), at(b, top - 1, 0.12), at(b, top, 0.12), at(a, top, 0.12)}, n, UV, frame, METAL);    // tourCoupole.ts:86
    }
  };
  // tourCoupole.ts:89
  auto tower = [&](double f, double up) -> Rgb { return enframe::mix(dark, sky, jsMin(1, 0.2 + 0.45 * f + CP_TOP_LIFT * up)); };
  for (const Lobe& l : LOBES) {  // tourCoupole.ts:90
    walls(l.ring, l.top, tower, true);  // tourCoupole.ts:91
    T.cap(l.ring, l.top, hex(CP_ROOF));  // tourCoupole.ts:92
  }
  walls(PLANT, LOBES[0].top + PLANT_H, [](double, double) { return hex(CP_PLANT); }, false);  // tourCoupole.ts:94
  T.cap(PLANT, LOBES[0].top + PLANT_H, hex(CP_PLANT));                                        // tourCoupole.ts:95
  const Rgb pav = hex(CP_PAVILION);  // tourCoupole.ts:96
  for (const auto& p : PAVILIONS) {  // tourCoupole.ts:97
    walls(p, PAVILION_H, [pav, sky](double f, double) { return enframe::mix(pav, sky, 0.3 * f); }, false);  // tourCoupole.ts:98
    T.cap(p, PAVILION_H, hex(CP_ROOF));                                                         // tourCoupole.ts:99
  }
}

}  // namespace geo
