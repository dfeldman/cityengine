// paris/commercial1/passyKennedy.ts — Passy Kennedy office complex (Paris 16e), whole file. Line-by-line; `// passyKennedy.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {

namespace passy_ts {  // passyKennedy.ts's file-local names
using P2e = enframe::EN;
// passyKennedy.ts:6
inline const std::vector<P2e> RING = {{-71.2, -24.9}, {-70.2, -34.5}, {-68.5, -38.8}, {-63.9, -45.1}, {-60.6, -48.7}, {-56.4, -47.3}, {-49.7, -46.3}, {-43.2, -46.8}, {-36.7, -49.1}, {-31.1, -53.4}, {-27.4, -58.4}, {-24.4, -65.6}, {-24.0, -70.8}, {-18.9, -69.4}, {-9.8, -63.9}, {-5.4, -59.7}, {-2.4, -54.8}, {0.0, -49.1}, {1.5, -41.3}, {-6.2, -40.6}, {-12.9, -38.3}, {-17.2, -35.0}, {-21.9, -30.0}, {-25.0, -24.1}, {-26.8, -18.0}, {-26.5, -13.5}, {-25.3, -7.5}, {-22.2, -0.3}, {-10.5, 15.5}, {-1.4, 24.5}, {5.1, 30.0}, {21.5, 39.7}, {31.2, 43.8}, {40.5, 45.7}, {51.9, 46.8}, {59.6, 46.5}, {71.5, 44.9}, {93.6, 39.6}, {98.8, 37.9}, {102.7, 46.8}, {103.9, 55.8}, {102.4, 64.5}, {99.8, 70.1}, {94.8, 68.9}, {74.7, 66.5}, {67.7, 66.1}, {55.5, 66.8}, {42.6, 66.3}, {24.5, 62.6}, {18.8, 60.7}, {7.4, 55.6}, {1.1, 52.2}, {-11.4, 42.9}, {-23.2, 31.8}, {-30.3, 23.8}, {-35.5, 16.8}, {-41.2, 7.2}, {-45.4, -1.9}, {-48.5, -6.6}, {-53.1, -10.6}, {-59.2, -14.2}, {-63.3, -15.5}, {-70.0, -16.1}};
// passyKennedy.ts:7
struct Part { double h; std::vector<P2e> ring; };
inline const std::vector<Part> PARTS = {
  {37, {{-13.6, 40.8}, {1.9, 27.5}, {8.1, 32.2}, {17.0, 37.4}, {31.2, 43.8}, {29.4, 53.0}, {24.5, 62.6}, {18.8, 60.7}, {4.1, 53.9}, {-7.1, 46.3}}},
  {32, {{24.5, 62.6}, {29.4, 53.0}, {31.2, 43.8}, {40.5, 45.7}, {47.3, 46.5}, {51.9, 46.8}, {52.5, 56.4}, {51.7, 66.6}, {42.6, 66.3}}},
  {29, {{51.7, 66.6}, {52.5, 56.4}, {51.9, 46.8}, {59.6, 46.5}, {67.1, 45.5}, {68.7, 54.9}, {67.7, 66.1}}},
  {27, {{67.1, 45.5}, {71.5, 44.9}, {93.6, 39.6}, {96.7, 46.1}, {98.2, 53.2}, {97.4, 62.1}, {94.8, 68.9}, {67.7, 66.1}, {68.7, 54.9}}},
  {24, {{93.6, 39.6}, {98.8, 37.9}, {101.6, 43.8}, {102.7, 46.8}, {103.6, 52.7}, {103.9, 55.8}, {103.2, 61.6}, {101.4, 67.3}, {99.8, 70.1}, {94.8, 68.9}, {97.4, 62.1}, {98.2, 53.2}, {96.7, 46.1}}},
};
// passyKennedy.ts:15
struct PassyConst { double LOBE_H, FLOOR, GROUND, SPANDREL, SLAB_OUT, PARAPET, PARAPET_OUT, PLANT_H, MIN_EDGE, SHARED_TOL; };
inline const PassyConst PASSY = {37, 3.4, 4.6, 1.15, 0.22, 0.9, 0.18, 3.2, 1.0, 0.7};
// passyKennedy.ts:20 the lobe: the ring from the outer end of the first arm part, round the south-west end, to its inner end
inline std::vector<P2e> makeLobe() {
  std::vector<P2e> o = {{-13.6, 40.8}};
  for (size_t i = 52; i < RING.size(); i++) o.push_back(RING[i]);
  for (size_t i = 0; i < 31; i++) o.push_back(RING[i]);
  o.push_back({1.9, 27.5});
  return o;
}
// passyKennedy.ts:21
struct Plant { P2e c; double w, d, h; };
inline const std::vector<Plant> PLANTS = {{{-22, 14}, 9, 6, 3.2}, {{-50, -38}, 6, 5, 2.6}};
// passyKennedy.ts:23
inline double segDist(const P2e& p, const P2e& a, const P2e& b) {
  const double dx = b[0] - a[0], dy = b[1] - a[1], l20 = dx * dx + dy * dy, l2 = l20 == 0 ? 1 : l20;
  const double t = jsMax(0, jsMin(1, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l2));
  return jsHypot({p[0] - a[0] - t * dx, p[1] - a[1] - t * dy});
}
}  // namespace passy_ts

// passyKennedy.ts:29 — passyKennedy: stepped lobes of glazed storeys between cream slab bands, shared walls shown only where heights differ
inline void passyKennedy(MeshBuilder& out, const Fit& fit) {
  using passy_ts::P2e;
  using passy_ts::segDist;
  const passy_ts::PassyConst& K = passy_ts::PASSY;  // passyKennedy.ts:30
  enframe::Tools T = enframe::tools(out, enframe::registerRing(passy_ts::RING, fit));  // passyKennedy.ts:30
  const Rgb cream = hex("#e8e2d3"), creamDk = hex("#cfc8b6"), glass = hex("#566b79"), plinth = hex("#3e464b"), roof = hex("#8c8a86"), plant = hex("#a6a7a4");  // passyKennedy.ts:31
  struct Region { std::vector<P2e> ring; double h; };
  std::vector<Region> regions;  // passyKennedy.ts:32
  regions.push_back({enframe::ccwEN(passy_ts::makeLobe()), K.LOBE_H});
  for (const passy_ts::Part& p : passy_ts::PARTS) regions.push_back({enframe::ccwEN(p.ring), p.h});
  // passyKennedy.ts:33
  auto sharedWith = [&](const P2e& a, const P2e& b, int self) -> int {
    const P2e m{(a[0] + b[0]) / 2, (a[1] + b[1]) / 2};  // passyKennedy.ts:34
    for (int j = 0; j < (int)regions.size(); j++) {  // passyKennedy.ts:35
      if (j == self) continue;
      const std::vector<P2e>& r = regions[j].ring;
      for (size_t i = 0; i < r.size(); i++) if (segDist(m, r[i], r[(i + 1) % r.size()]) < K.SHARED_TOL && segDist(a, r[i], r[(i + 1) % r.size()]) < K.SHARED_TOL && segDist(b, r[i], r[(i + 1) % r.size()]) < K.SHARED_TOL) return j;  // passyKennedy.ts:38
    }
    return -1;  // passyKennedy.ts:40
  };
  for (int ri = 0; ri < (int)regions.size(); ri++) {  // passyKennedy.ts:42
    const std::vector<P2e>& r = regions[ri].ring;
    const double H = regions[ri].h;
    for (size_t i = 0; i < r.size(); i++) {  // passyKennedy.ts:44
      const P2e a = r[i], b = r[(i + 1) % r.size()];
      const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
      if (l < 0.05) continue;
      const int sj = sharedWith(a, b, ri);  // passyKennedy.ts:47
      if (sj >= 0) { if (regions[sj].h < H) T.wall(a, b, regions[sj].h, H + K.PARAPET, cream); continue; }  // passyKennedy.ts:48
      const double nx = (b[1] - a[1]) / l, ny = -(b[0] - a[0]) / l;  // passyKennedy.ts:49
      auto off = [&](double d) -> std::array<P2e, 2> { return {P2e{a[0] + nx * d, a[1] + ny * d}, P2e{b[0] + nx * d, b[1] + ny * d}}; };  // passyKennedy.ts:50
      T.wall(a, b, 0, K.GROUND, plinth);  // passyKennedy.ts:51
      { const auto o = off(K.SLAB_OUT); T.wall(o[0], o[1], K.GROUND - 0.5, K.GROUND, creamDk); }  // passyKennedy.ts:52
      const double top = H - 0.2;  // passyKennedy.ts:53
      for (double y = K.GROUND; y < top - 0.3; y += K.FLOOR) {  // passyKennedy.ts:54
        const double y1 = jsMin(y + K.FLOOR, top);
        T.wall(a, b, y, y1 - K.SPANDREL, glass);  // passyKennedy.ts:56
        if (l >= K.MIN_EDGE) { const auto o = off(K.SLAB_OUT); T.wall(o[0], o[1], y1 - K.SPANDREL, y1, cream); }  // passyKennedy.ts:57
        else T.wall(a, b, y1 - K.SPANDREL, y1, cream);  // passyKennedy.ts:58
      }
      T.wall(a, b, top, H, cream);  // passyKennedy.ts:60
      { const auto o = off(K.PARAPET_OUT); T.wall(o[0], o[1], H, H + K.PARAPET, cream); }  // passyKennedy.ts:61
    }
    T.cap(r, H + K.PARAPET, roof);  // passyKennedy.ts:63
  }
  for (const passy_ts::Plant& p : passy_ts::PLANTS) {  // passyKennedy.ts:65
    const std::vector<P2e> ring = {{p.c[0] - p.w / 2, p.c[1] - p.d / 2}, {p.c[0] + p.w / 2, p.c[1] - p.d / 2}, {p.c[0] + p.w / 2, p.c[1] + p.d / 2}, {p.c[0] - p.w / 2, p.c[1] + p.d / 2}};  // passyKennedy.ts:66
    T.prism(ring, K.LOBE_H + K.PARAPET, K.LOBE_H + K.PARAPET + p.h, plant, creamDk);  // passyKennedy.ts:67
  }
}

}  // namespace geo
