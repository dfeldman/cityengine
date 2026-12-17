// paris/commercial1/tourDGA.ts — DGA tower and low round block (Paris 15e Balard), whole file. Line-by-line; `// tourDGA.ts:N` tags.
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

namespace dga_ts {  // tourDGA.ts's file-local names
using P2e = enframe::EN;
// tourDGA.ts:5
inline const std::vector<P2e> OUTER = {{-60.9, -2.8}, {-60.5, -10.7}, {-59.2, -17.6}, {-57, -24.4}, {-53.6, -31.5}, {-50.1, -37.1}, {-45.5, -42.6}, {-40.5, -47.3}, {-34.6, -51.7}, {-28.5, -55}, {-21.8, -57.7}, {-14.6, -59.5}, {-8.2, -60.3}, {-0.3, -60.4}, {6.4, -59.5}, {13.5, -57.7}, {19.6, -55.3}, {26.3, -51.6}, {32, -47.4}, {37.3, -42.5}, {42, -36.7}, {45.6, -30.9}, {48.6, -24.7}, {50.9, -17.7}, {52.2, -10.6}, {52.6, -2.9}, {52.2, 3.7}, {50.9, 10.6}, {49.1, 16.1}, {46.8, 22.3}, {44, 27.3}, {48.9, 30.6}, {44.9, 36.2}, {38.8, 42.9}, {32.4, 48}, {26, 52}, {20.5, 54.7}, {18.2, 49.5}, {13.4, 51.1}, {5.6, 52.9}, {-0.1, 53.6}, {-8.1, 53.6}, {-14.6, 52.9}, {-21.8, 51}, {-28.6, 48.3}, {-35.2, 44.6}, {-40.5, 40.6}, {-45.5, 35.8}, {-50.1, 30.4}, {-54.1, 24}, {-57.2, 17.2}, {-59.3, 10.7}, {-60.5, 3.7}};
// tourDGA.ts:6
inline const std::vector<P2e> COURT = {{-20, 39}, {-10, 17}, {-7, 14}, {-4, 11}, {1, 10}, {5, 9}, {9, 10}, {11, 11}, {32, 24}, {27, 30}, {22, 34}, {15, 38}, {11, 40}, {4, 41}, {-1, 42}, {-9, 42}, {-17, 40}};
// tourDGA.ts:7
inline const std::vector<P2e> TOWER = {{0.8, -19.5}, {1, -21.2}, {2.1, -25}, {3.3, -26.9}, {6.4, -29.2}, {9.8, -30.7}, {17.8, -32.1}, {22.7, -31.9}, {29.5, -30.3}, {36.5, -26.2}, {41.7, -21.1}, {42.9, -16.9}, {43, -14.7}, {42.7, -12.8}, {41.8, -10.4}, {40.7, -8.8}, {39.1, -7.4}, {36.6, -6}, {30.9, -4.1}, {22.5, -3.4}, {18.9, -3.8}, {12.8, -5.8}, {3.9, -11.5}, {1.8, -15.2}};
// tourDGA.ts:9
struct DgaConst {
  double LOW_H, LOW_FLOOR, LOW_BASE;  // low block: ground storey, then office floors
  double WIN_LO, WIN_HI, BAND_OFF;
  double TOWER_H, T_FLOOR, T_BASE, CROWN, MULLION, FIN_D, FIN_W;
  double CANOPY_W, CANOPY_D, CANOPY_H;  // entrance canopy on boulevard Victor (south)
};
inline const DgaConst DGA = {21, 3.4, 4, 0.9, 2.6, 0.06, 66.5, 3.35, 6, 3.2, 2.2, 0.35, 0.12, 14, 5, 4.2};
// tourDGA.ts:17
inline std::vector<P2e> ccw(const std::vector<P2e>& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2e p = r[i], q = r[(i + 1) % r.size()]; a += p[0] * q[1] - q[0] * p[1]; }
  if (a > 0) return r;
  return std::vector<P2e>(r.rbegin(), r.rend());
}
}  // namespace dga_ts

// tourDGA.ts:19 — tourDGA: low round block with a court, window bands, the glazed lens tower with mullion fins, crown, plant box and a south canopy
inline void tourDGA(MeshBuilder& out, const Fit& fit) {
  using dga_ts::P2e;
  const dga_ts::DgaConst& K = dga_ts::DGA;  // tourDGA.ts:20
  enframe::Tools T = enframe::tools(out, enframe::registerRing(dga_ts::OUTER, fit));  // tourDGA.ts:20
  const Rgb stone = hex("#d6d1c6"), glass = hex("#3c4852"), roofC = hex("#8f8c86"), silver = hex("#aab4bc"), tglass = hex("#8494a0"), fin = hex("#e2e6e9"), dark = hex("#2a3138");  // tourDGA.ts:21
  const std::vector<P2e> outer = dga_ts::ccw(dga_ts::OUTER), court = dga_ts::ccw(dga_ts::COURT), tower = dga_ts::ccw(dga_ts::TOWER);  // tourDGA.ts:22
  // tourDGA.ts:23 low block: outer walls, court walls (facing in: run the court clockwise), roof with the court as a keyhole
  T.prism(outer, 0, K.LOW_H, stone, std::nullopt);  // tourDGA.ts:24
  const std::vector<P2e> cw(court.rbegin(), court.rend());  // tourDGA.ts:25
  for (size_t i = 0; i < cw.size(); i++) T.wall(cw[i], cw[(i + 1) % cw.size()], 0, K.LOW_H, stone);  // tourDGA.ts:26
  {  // tourDGA.ts:27
    std::vector<P2e> keyhole = outer;
    keyhole.push_back(outer[0]); keyhole.push_back(cw[0]);
    for (size_t i = 1; i < cw.size(); i++) keyhole.push_back(cw[i]);
    keyhole.push_back(cw[0]);
    T.cap(keyhole, K.LOW_H, roofC);
  }
  // tourDGA.ts:29 window bands: one dark strip per floor on every outer and court edge, glazed ground storey
  auto bands = [&](const std::vector<P2e>& ring) {
    for (size_t i = 0; i < ring.size(); i++) {  // tourDGA.ts:31
      const P2e a = ring[i], b = ring[(i + 1) % ring.size()];
      const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
      if (l < 1) continue;
      const double nx = (b[1] - a[1]) / l * K.BAND_OFF, ny = -(b[0] - a[0]) / l * K.BAND_OFF;  // tourDGA.ts:34
      const P2e A{a[0] + nx, a[1] + ny}, B{b[0] + nx, b[1] + ny};  // tourDGA.ts:35
      T.wall(A, B, 0.3, K.LOW_BASE - 0.4, dark);  // tourDGA.ts:36
      for (double y = K.LOW_BASE; y + K.WIN_HI < K.LOW_H - 0.8; y += K.LOW_FLOOR) T.wall(A, B, y + K.WIN_LO, y + K.WIN_HI, glass);  // tourDGA.ts:37
    }
  };
  bands(outer); bands(cw);  // tourDGA.ts:40
  // tourDGA.ts:41 Tour A: glazed lens with tight mullion fins, a recessed glass base and a solid crown
  const double top = K.TOWER_H - K.CROWN;  // tourDGA.ts:42
  T.prism(tower, K.LOW_H, top, tglass, std::nullopt);  // tourDGA.ts:43
  T.prism(tower, top, K.TOWER_H, silver, roofC);  // tourDGA.ts:44
  for (size_t i = 0; i < tower.size(); i++) {  // tourDGA.ts:45
    const P2e a = tower[i], b = tower[(i + 1) % tower.size()];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]}), ux = (b[0] - a[0]) / l, uy = (b[1] - a[1]) / l;
    const double n = jsMax(1, jsRound(l / K.MULLION));  // tourDGA.ts:47
    for (double j = 0; j < n; j++) {  // tourDGA.ts:48
      const double s = (j + 0.5) * l / n;
      const P2e c{a[0] + ux * s, a[1] + uy * s};  // tourDGA.ts:49
      const P2e p{c[0] + uy * K.FIN_D - ux * K.FIN_W, c[1] - ux * K.FIN_D - uy * K.FIN_W}, q{c[0] + uy * K.FIN_D + ux * K.FIN_W, c[1] - ux * K.FIN_D + uy * K.FIN_W};  // tourDGA.ts:50
      T.wall(p, q, K.LOW_H, top, fin);  // tourDGA.ts:51
    }
    // tourDGA.ts:53 slab edges every floor, slightly proud
    const double o = 0.08;
    const P2e A{a[0] + uy * o, a[1] - ux * o}, B{b[0] + uy * o, b[1] - ux * o};  // tourDGA.ts:54
    for (double y = K.LOW_H + K.T_FLOOR; y < top; y += K.T_FLOOR) T.wall(A, B, y - 0.25, y, enframe::tone(silver, 0.9));  // tourDGA.ts:55
  }
  // tourDGA.ts:57 plant enclosure on the crown, set back
  double sx = 0, sy = 0;
  for (const P2e& p : tower) sx += p[0];
  for (const P2e& p : tower) sy += p[1];
  const double cx = sx / tower.size(), cy = sy / tower.size();  // tourDGA.ts:58
  std::vector<P2e> plantR;
  for (const P2e& p : tower) plantR.push_back(P2e{cx + (p[0] - cx) * 0.55, cy + (p[1] - cy) * 0.45});
  T.prism(plantR, K.TOWER_H, K.TOWER_H + 3, enframe::tone(silver, 0.85), roofC);  // tourDGA.ts:59
  // tourDGA.ts:60 entrance on the south rim: a flat canopy on posts before a full-height glazed lobby
  const double se = 4, sn = -60.4, w = K.CANOPY_W / 2;  // tourDGA.ts:61
  T.prism({{se - w, sn - K.CANOPY_D}, {se + w, sn - K.CANOPY_D}, {se + w, sn + 0.5}, {se - w, sn + 0.5}}, K.CANOPY_H, K.CANOPY_H + 0.45, silver, silver);  // tourDGA.ts:62
  T.wall({se - w + 1, sn - 0.15}, {se + w - 1, sn - 0.15}, 0, K.CANOPY_H, glass);  // tourDGA.ts:63
  for (const double e : {se - w + 0.6, se + w - 0.6}) T.prism({{e - 0.2, sn - K.CANOPY_D + 0.4}, {e + 0.2, sn - K.CANOPY_D + 0.4}, {e + 0.2, sn - K.CANOPY_D + 0.8}, {e - 0.2, sn - K.CANOPY_D + 0.8}}, 0, K.CANOPY_H, silver, std::nullopt);  // tourDGA.ts:64
}

}  // namespace geo
