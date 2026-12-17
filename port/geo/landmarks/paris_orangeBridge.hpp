// paris/commercial1/orangeBridge.ts — Orange HQ "Bridge" (Issy-les-Moulineaux), whole file. Line-by-line; `// orangeBridge.ts:N` tags.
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

namespace orangeBridge_ts {  // orangeBridge.ts's file-local names
using P2e = enframe::EN;
// orangeBridge.ts:11 OSM's outline: the frame the fit registers on
inline const std::vector<P2e> RING = {{-61.5, -4.2}, {-28.9, -18.8}, {-6.6, -28.8}, {7.5, -35.1}, {3.1, -43.6}, {21.3, -52.0}, {25.9, -43.4}, {32.1, -32.2}, {43.2, -10.7}, {63.9, 13.9}, {46.6, 24.7}, {10.7, 47.3}, {-10.8, 60.7}, {-35.3, 76.1}, {-49.3, 48.8}};
// orangeBridge.ts:13 lidar plateaus
inline const std::vector<P2e> WEST = {{-62, -2}, {-16, -18}, {-2, -24}, {14, 20}, {12, 40}, {-12, 42}, {-36, 30}, {-52, 14}};
inline const std::vector<P2e> EAST = {{-2, -24}, {4, -44}, {22, -52}, {26, -43}, {32, -32}, {43, -11}, {64, 14}, {60, 22}, {14, 20}};
// orangeBridge.ts:17
struct Crown { P2e c; double w, d, h; };
struct BridgeConst {
  double WEST_H, EAST_H, FLOOR, GROUND, BAND, BAND_OUT, PARAPET;
  double CANT_D, CANT_LO;  // the west block's south-west edge overhangs the plaza this far, from this height up
  double STEP, STEP_EVERY;  // the stacked boxes
  Crown CROWN;
};
inline const BridgeConst BRIDGE = {55, 60, 4.2, 6, 0.9, 0.35, 1.1, 9, 14, 1.6, 3, {{30, 2}, 22, 14, 3.5}};
// orangeBridge.ts:24 white skylight boxes on the green roofs (ortho)
struct Sky { P2e c; double w, d; };
inline const std::vector<Sky> SKY = {{{-30, 12}, 10, 22}, {{-6, 20}, 8, 18}, {{40, 2}, 9, 16}};
}  // namespace orangeBridge_ts

// orangeBridge.ts:26 — orangeBridge: dark glass blocks with bronze floor bands jutting in stacked boxes, west block cantilevered over the plaza
inline void orangeBridge(MeshBuilder& out, const Fit& fit) {
  using orangeBridge_ts::P2e;
  const orangeBridge_ts::BridgeConst& K = orangeBridge_ts::BRIDGE;  // orangeBridge.ts:27
  const enframe::Frame F = enframe::registerRing(orangeBridge_ts::RING, fit);  // orangeBridge.ts:27
  enframe::Tools T = enframe::tools(out, F);  // orangeBridge.ts:27
  const Rgb glass = hex("#3c4a55"), glassLo = hex("#2c353c"), bronze = hex("#5a5048"), green = hex("#6f8458"), white = hex("#e6e6e2"), plant = hex("#9a9b98");  // orangeBridge.ts:28
  // orangeBridge.ts:29
  auto block = [&](const std::vector<P2e>& ring0, double H, int cantEdge) {
    const std::vector<P2e> r = enframe::ccwEN(ring0);  // orangeBridge.ts:30
    // orangeBridge.ts:32 the overhung edge: the first edge of the given ring, moved in for the lower storeys
    P2e a0{0, 0}, b0{0, 0};
    if (cantEdge >= 0) { a0 = ring0[cantEdge]; b0 = ring0[(cantEdge + 1) % ring0.size()]; }
    auto same = [](const P2e& p, const P2e& q) { return p[0] == q[0] && p[1] == q[1]; };
    auto isCant = [&](const P2e& a, const P2e& b) -> bool { return cantEdge >= 0 && ((same(a, a0) && same(b, b0)) || (same(a, b0) && same(b, a0))); };  // orangeBridge.ts:34
    for (size_t i = 0; i < r.size(); i++) {  // orangeBridge.ts:35
      const P2e a = r[i], b = r[(i + 1) % r.size()];
      const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
      if (l < 0.05) continue;
      const double nx = (b[1] - a[1]) / l, ny = -(b[0] - a[0]) / l;  // orangeBridge.ts:38
      auto off = [&](double d) -> std::array<P2e, 2> { return {P2e{a[0] + nx * d, a[1] + ny * d}, P2e{b[0] + nx * d, b[1] + ny * d}}; };  // orangeBridge.ts:39
      const bool cant = isCant(a, b);
      const double lo = cant ? K.CANT_LO : 0;  // orangeBridge.ts:40
      if (cant) {  // orangeBridge.ts:41
        const std::array<P2e, 2> ib2 = off(-K.CANT_D);
        const P2e ia = ib2[0], ib = ib2[1];
        T.wall(ia, ib, 0, K.CANT_LO, glassLo);  // orangeBridge.ts:43
        // orangeBridge.ts:45 the soffit: a downward face between the recessed and the outer line
        T.poly({F.p(a[0], a[1], K.CANT_LO), F.p(ia[0], ia[1], K.CANT_LO), F.p(ib[0], ib[1], K.CANT_LO), F.p(b[0], b[1], K.CANT_LO)}, bronze, {0, -1, 0});
      } else T.wall(a, b, 0, K.GROUND, glassLo);  // orangeBridge.ts:46
      const double top = H - 0.3;  // orangeBridge.ts:47
      double y = cant ? K.CANT_LO : K.GROUND;
      double f = 0;
      for (; y < top - 0.3; y += K.FLOOR, f++) {  // orangeBridge.ts:48
        const double y1 = jsMin(y + K.FLOOR, top), jut = K.BAND_OUT + (std::fmod(std::floor(f / K.STEP_EVERY), 2)) * K.STEP;  // orangeBridge.ts:49
        T.wall(a, b, y, y1 - K.BAND, glass);  // orangeBridge.ts:50
        const std::array<P2e, 2> oj = off(jut);
        T.wall(oj[0], oj[1], y1 - K.BAND, y1, bronze);  // orangeBridge.ts:51
      }
      T.wall(a, b, jsMax(lo, top - 0.3), H + K.PARAPET, bronze);  // orangeBridge.ts:53
    }
    // orangeBridge.ts:55 cut the end walls between the recessed lower storeys and the outer line: covered by the side walls' lower run
    T.cap(r, H, green);  // orangeBridge.ts:56
  };
  block(orangeBridge_ts::WEST, K.WEST_H, 0);  // orangeBridge.ts:58
  block(orangeBridge_ts::EAST, K.EAST_H, -1);  // orangeBridge.ts:59
  // orangeBridge.ts:60
  auto box = [](const P2e& c, double w, double d) -> std::vector<P2e> { return {{c[0] - w / 2, c[1] - d / 2}, {c[0] + w / 2, c[1] - d / 2}, {c[0] + w / 2, c[1] + d / 2}, {c[0] - w / 2, c[1] + d / 2}}; };
  for (const orangeBridge_ts::Sky& s : orangeBridge_ts::SKY) T.prism(box(s.c, s.w, s.d), s.c[0] < 10 ? K.WEST_H : K.EAST_H, (s.c[0] < 10 ? K.WEST_H : K.EAST_H) + 1.8, white, white);  // orangeBridge.ts:61
  T.prism(box(K.CROWN.c, K.CROWN.w, K.CROWN.d), K.EAST_H, K.EAST_H + K.CROWN.h, plant, plant);  // orangeBridge.ts:62
}

}  // namespace geo
