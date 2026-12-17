// paris/commercial1/franceTelevisions.ts — France Televisions HQ (Paris 15e), whole file. Line-by-line; `// franceTelevisions.ts:N` tags.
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

namespace ftv_ts {  // franceTelevisions.ts's file-local names
using P2e = enframe::EN;
// franceTelevisions.ts:5
inline const std::vector<P2e> RING = {{-71.8, -15.8}, {-21.1, 68.0}, {-2.7, 72.2}, {8.0, 57.7}, {1.6, 46.4}, {5.8, 43.8}, {-4.4, 26.0}, {-0.6, 25.1}, {3.9, 23.5}, {17.8, 46.4}, {18.6, 45.5}, {26.3, 35.9}, {35.2, 23.9}, {82.4, -31.9}, {108.9, -64.3}, {90.0, -64.1}, {74.9, -61.1}, {-26.1, -30.0}, {-27.5, -29.6}, {-25.5, -26.0}, {-30.4, -24.6}, {-33.9, -23.6}, {-39.2, -32.9}, {-41.4, -31.6}, {-44.2, -30.0}, {-41.2, -25.5}};
// franceTelevisions.ts:7
struct FtvConst {
  double WEST_H, EAST_H, SPLIT_E, FLOOR, GROUND, SPANDREL, BAND_OUT;
  double FIN_EVERY, FIN_W, FIN_OUT, CANOPY, CANOPY_T, PARAPET, MIN_EDGE;
  double PLANT_H, PLANT_INSET;
};
inline const FtvConst FTV = {27, 32, 17, 3.3, 4.8, 0.75, 0.25, 7.5, 0.35, 0.6, 2.2, 0.5, 0.6, 3, 2.6, 9};
// franceTelevisions.ts:14 Sutherland-Hodgman clip of a ring to e >= s (keep = 1) or e <= s (keep = -1)
inline std::vector<P2e> clipE(const std::vector<P2e>& r, double s, int keep) {
  std::vector<P2e> o;
  auto inside = [&](const P2e& p) -> bool { return (p[0] - s) * keep >= 0; };  // franceTelevisions.ts:15
  for (size_t i = 0; i < r.size(); i++) {  // franceTelevisions.ts:16
    const P2e a = r[i], b = r[(i + 1) % r.size()];
    if (inside(a)) o.push_back(a);
    if (inside(a) != inside(b)) { const double t = (s - a[0]) / (b[0] - a[0]); o.push_back(P2e{s, a[1] + t * (b[1] - a[1])}); }  // franceTelevisions.ts:19
  }
  return o;
}
// franceTelevisions.ts:25
inline std::vector<P2e> shrink(const std::vector<P2e>& r, double d) {
  P2e c{0, 0};
  for (const P2e& p : r) c = P2e{c[0] + p[0] / r.size(), c[1] + p[1] / r.size()};  // franceTelevisions.ts:26 reduce
  std::vector<P2e> o;
  for (const P2e& p : r) {  // franceTelevisions.ts:27
    const double dx = p[0] - c[0], dy = p[1] - c[1], l0 = jsHypot({dx, dy}), l = l0 == 0 ? 1 : l0;
    const double k = jsMax(0.2, 1 - d / l);
    o.push_back(P2e{c[0] + dx * k, c[1] + dy * k});
  }
  return o;
}
}  // namespace ftv_ts

// franceTelevisions.ts:30 — franceTelevisions: two wings of ribbon glazing between white spandrel bands, fins, roof canopy and plant
inline void franceTelevisions(MeshBuilder& out, const Fit& fit) {
  using ftv_ts::P2e;
  const ftv_ts::FtvConst& K = ftv_ts::FTV;  // franceTelevisions.ts:31
  enframe::Tools T = enframe::tools(out, enframe::registerRing(ftv_ts::RING, fit));  // franceTelevisions.ts:31
  const Rgb white = hex("#eef0ee"), whiteDk = hex("#d3d6d4"), glass = hex("#5f7a7c"), glassDk = hex("#34434a"), roof = hex("#9a9a96"), plant = hex("#b4b6b3");  // franceTelevisions.ts:32
  const std::vector<P2e> ring = enframe::ccwEN(ftv_ts::RING);  // franceTelevisions.ts:33
  struct Reg { std::vector<P2e> r; double h; };
  const Reg regions[2] = {{ftv_ts::clipE(ring, K.SPLIT_E, -1), K.WEST_H}, {ftv_ts::clipE(ring, K.SPLIT_E, 1), K.EAST_H}};  // franceTelevisions.ts:34
  for (int ri = 0; ri < 2; ri++) {  // franceTelevisions.ts:35
    const std::vector<P2e>& r = regions[ri].r;
    const double H = regions[ri].h;
    for (size_t i = 0; i < r.size(); i++) {  // franceTelevisions.ts:37
      const P2e a = r[i], b = r[(i + 1) % r.size()];
      const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
      if (l < 0.05) continue;
      if (std::fabs(a[0] - K.SPLIT_E) < 1e-6 && std::fabs(b[0] - K.SPLIT_E) < 1e-6) {  // franceTelevisions.ts:40 the shared cut
        if (ri == 1) T.wall(a, b, K.WEST_H, H + K.PARAPET, white);
        continue;
      }
      const double nx = (b[1] - a[1]) / l, ny = -(b[0] - a[0]) / l, ux = (b[0] - a[0]) / l, uy = (b[1] - a[1]) / l;  // franceTelevisions.ts:44
      auto off = [&](const P2e& p, double d) -> P2e { return P2e{p[0] + nx * d, p[1] + ny * d}; };  // franceTelevisions.ts:45
      T.wall(a, b, 0, K.GROUND, glassDk);  // franceTelevisions.ts:46
      const double top = H - 0.3;  // franceTelevisions.ts:47
      for (double y = K.GROUND; y < top - 0.3; y += K.FLOOR) {  // franceTelevisions.ts:48
        const double y1 = jsMin(y + K.FLOOR, top);
        T.wall(a, b, y, y1 - K.SPANDREL, glass);  // franceTelevisions.ts:50
        if (l >= K.MIN_EDGE) T.wall(off(a, K.BAND_OUT), off(b, K.BAND_OUT), y1 - K.SPANDREL, y1, white);  // franceTelevisions.ts:51
        else T.wall(a, b, y1 - K.SPANDREL, y1, white);  // franceTelevisions.ts:52
      }
      T.wall(a, b, top, H + K.PARAPET, white);  // franceTelevisions.ts:54
      if (l >= K.MIN_EDGE) {  // franceTelevisions.ts:55
        const double n = std::floor(l / K.FIN_EVERY);
        for (double f = 1; f < n; f++) {  // franceTelevisions.ts:57
          const double t = (f * l) / n;
          const P2e c{a[0] + ux * t, a[1] + uy * t};
          const P2e p0{c[0] - ux * K.FIN_W / 2, c[1] - uy * K.FIN_W / 2}, p1{c[0] + ux * K.FIN_W / 2, c[1] + uy * K.FIN_W / 2};  // franceTelevisions.ts:59
          T.prism({p0, p1, off(p1, K.FIN_OUT), off(p0, K.FIN_OUT)}, K.GROUND, top, whiteDk, std::nullopt);  // franceTelevisions.ts:60
        }
        // franceTelevisions.ts:62 roof canopy: a thin white slab beyond the face
        T.prism({a, b, off(b, K.CANOPY), off(a, K.CANOPY)}, H + K.PARAPET, H + K.PARAPET + K.CANOPY_T, white, white);  // franceTelevisions.ts:63
      }
    }
    T.cap(r, H + K.PARAPET, roof);  // franceTelevisions.ts:66
    T.prism(ftv_ts::shrink(r, K.PLANT_INSET), H + K.PARAPET, H + K.PARAPET + K.PLANT_H, plant, whiteDk);  // franceTelevisions.ts:67
  }
}

}  // namespace geo
