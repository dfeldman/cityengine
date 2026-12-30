// paris/defense-famous/trinity.ts — TOUR TRINITY (La Defense), WHOLE FILE. Line-by-line; `// trinity.ts:N` tags.
// Uses enframe (registerRing, hull, ccwEN, tone, tools: poly/beam/prism), mesh_builder.hpp capPolygon, kit.hpp hex,
// models.hpp surfaceTag, jsnum.hpp (jsHypot, jsMin, jsMax). fit.groundAt is an empty std::function when absent (TS `?.`).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <utility>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {

namespace trinity_ts {  // trinity.ts's file-local constants and helpers
using EN = enframe::EN;
// trinity.ts:15
inline const double GLASS = surfaceTag("glass"), METAL = surfaceTag("metal"), CONCRETE = surfaceTag("concrete");
// trinity.ts:16
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// trinity.ts:18 a wall of an anticlockwise E/N ring, tagged
inline void wallK(MeshBuilder& out, const enframe::Frame& F, const EN& a, const EN& b, double lo, double hi, const Rgb& col, double kind) {
  const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
  if (l < 0.05) return;
  const V3 n = F.n(V3{(b[1] - a[1]) / l, -(b[0] - a[0]) / l, 0});
  out.quad({F.p(a[0], a[1], lo), F.p(b[0], b[1], lo), F.p(b[0], b[1], hi), F.p(a[0], a[1], hi)}, n, UV, col, kind);
}
// trinity.ts:23
inline void prismK(MeshBuilder& out, const enframe::Frame& F, const std::vector<EN>& plan, double lo, double hi, const Rgb& side, double kind,
                   const std::optional<Rgb>& top = std::nullopt) {
  const std::vector<EN> r = enframe::ccwEN(plan);
  for (size_t i = 0; i < r.size(); i++) wallK(out, F, r[i], r[(i + 1) % r.size()], lo, hi, side, kind);
  if (top) {
    Ring rr;
    for (const EN& en : r) rr.push_back(F.xz(en[0], en[1]));
    capPolygon(out, rr, F.y0 + hi, *top, METAL);
  }
}

// trinity.ts:31 tunables (colours, metres)
inline const char* TR_GLASS = "#b4c6d0";      // pale sky-reflecting glass
inline const char* TR_BAND = "#eceeec";       // white floor bands
inline const char* TR_CORE = "#dfe2e0";       // the core's white frame
inline const char* TR_LIFTGLASS = "#7f98a6";  // the lift shafts' glazing, darker (interior shows)
inline const char* TR_CAR = "#f4f4ee";        // lift cars
inline const char* TR_DECK = "#cfcfc8";       // deck fascia, pale concrete
inline const char* TR_SOFFIT = "#77746e";     // deck underside, shadowed concrete
inline const char* TR_COLUMN = "#a9a8a2";
inline const char* TR_RAIL = "#cfe0e6";       // terrace glass railings
inline const char* TR_ROOF = "#8c9396";
inline const double TR_DALLE_RISE = 8.0;      // deck top above the road at the centroid (game: road ~21, dalle ~29)
inline const double TR_DECK_T = 2.6;          // deck thickness
inline const double TR_LIDAR_DALLE = 5;       // the dalle in the lidar's frame: block heights below are lidar - this, above the deck
inline const double TR_FLOOR = 4.0;           // storey height
inline const double TR_BAND_H = 0.9;
inline const double TR_TERRACE_EVERY = 3;     // a terrace notch every N storeys on the corners
inline const double TR_COL_STEP = 9;          // column spacing along the road
inline const double TR_COL_R = 0.6;
inline const double TR_OVERHANG = 1.5;        // the deck edge beyond the tower

// trinity.ts:50 OSM ring in E/N metres about the centroid (world x/z - (-6657.6, 3607.5))
inline const std::vector<EN> RING = {{-2.4, -33.5}, {2.6, -30.5}, {11.6, -24.5}, {17.6, -21.5}, {12.6, 25.5}, {3.6, 29.5}, {2.6, 39.5}, {-17.4, 48.5}, {-13.4, -8.5}, {-4.4, -7.5}, {-3.4, -17.5}};
// trinity.ts:51
inline double eastE(double n) { return 17.6 - (n + 21.5) * 5 / 47; }
// trinity.ts:52
inline double westE(double n) { return -13.4 - (n + 8.5) * 4 / 57; }
// trinity.ts:53 the blocks: plan, lidar roof height
struct Block { std::vector<EN> plan; double top; bool terraces; };
inline const std::vector<Block> BLOCKS = {
    {{{-2.4, -33.5}, {2.6, -30.5}, {11.6, -24.5}, {17.6, -21.5}, {eastE(-10), -10}, {-1, -10}, {-3.4, -17.5}}, 131, true},
    {{{3.2, -10}, {eastE(-10), -10}, {eastE(20), 20}, {3.2, 20}}, 135, true},
    {{{westE(-2), -2}, {0.8, -2}, {0.8, 22}, {westE(22), 22}}, 143, false},
    {{{-13.4, -8.5}, {-4.4, -7.5}, {-4, -2}, {westE(-2), -2}}, 119, false},
    {{{westE(22), 22}, {eastE(22), 22}, {12.6, 25.5}, {3.6, 29.5}, {2.6, 39.5}, {-17.4, 48.5}}, 108, true},
};
// trinity.ts:60 roads under the deck (E/N lines): the columns stand between them
inline double N192(double n) { return 2.6 - (n + 30.5) * 11 / 134; }
inline double D992(double n) { return 11.6 - (n + 24.5) * 11 / 130; }

// trinity.ts:63 even-odd point-in-ring
inline bool inside(const EN& p, const std::vector<EN>& r) {
  bool c = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    const EN a = r[i], b = r[j];
    if ((a[1] > p[1]) != (b[1] > p[1]) && p[0] < (b[0] - a[0]) * (p[1] - a[1]) / (b[1] - a[1]) + a[0]) c = !c;
  }
  return c;
}
// trinity.ts:150
inline double signedArea(const std::vector<EN>& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const EN p = r[i], q = r[(i + 1) % r.size()]; a += p[0] * q[1] - q[0] * p[1]; }
  return a / 2;
}
}  // namespace trinity_ts

// trinity.ts:70 — export function trinity(out, fit)
inline void trinity(MeshBuilder& out, const Fit& fit) {
  using namespace trinity_ts;
  const enframe::Frame F = enframe::registerRing(RING, fit);  // trinity.ts:71
  enframe::Tools T = enframe::tools(out, F);                  // trinity.ts:72
  // trinity.ts:74 heights in the frame are above F.y0; the road at the centroid is the reference
  const P2 c = F.xz(0, 0);
  const double road = (fit.groundAt ? fit.groundAt(c.x, c.z) : 0) - F.y0;
  const double deckTop = road + TR_DALLE_RISE, soffit = deckTop - TR_DECK_T;  // trinity.ts:76
  const Rgb glass = hex(TR_GLASS), band = hex(TR_BAND);  // trinity.ts:77

  // trinity.ts:79 the deck over the trench: fascia, top, a shadowed soffit, columns between the carriageways
  std::vector<EN> H;
  for (const EN& en : enframe::hull(RING)) {
    const double e = en[0], n = en[1];
    double d = jsHypot({e, n});
    if (d == 0) d = 1;  // `|| 1`
    H.push_back({e + e / d * TR_OVERHANG, n + n / d * TR_OVERHANG});
  }
  prismK(out, F, H, soffit, deckTop, hex(TR_DECK), CONCRETE, hex(TR_DECK));  // trinity.ts:83
  std::vector<V3> soff;
  for (const EN& en : H) soff.push_back(V3{en[0], en[1], soffit});
  T.poly(soff, hex(TR_SOFFIT), V3{0, 0, -1});  // trinity.ts:84
  // trinity.ts:86 soffit beams across the road, so the ceiling reads as structure
  for (double n = -32; n <= 46; n += TR_COL_STEP) {
    const std::vector<EN> row = {{N192(n) - 9, n}, {N192(n) - 3.8, n}, {(N192(n) + D992(n)) / 2, n}, {D992(n) + 4, n}};  // trinity.ts:87
    for (const EN& p : row) if (inside(p, H)) T.beam(V3{p[0], p[1], road - 3}, V3{p[0], p[1], soffit}, TR_COL_R, hex(TR_COLUMN));  // trinity.ts:88
    const EN a = row[0], b = row[3];  // trinity.ts:89
    T.beam(V3{a[0], n, soffit - 0.45}, V3{b[0], n, soffit - 0.45}, 0.4, enframe::tone(hex(TR_SOFFIT), 1.15), 0.45);  // trinity.ts:90
  }

  // trinity.ts:93 the blocks: banded glass, a white storey band every floor, terrace notches with glass rails on the corners
  for (const trinity_ts::Block& b : BLOCKS) {
    const double top = b.top - TR_LIDAR_DALLE;  // above the dalle
    const double y1 = deckTop + top;  // trinity.ts:95
    prismK(out, F, b.plan, deckTop, y1, glass, GLASS, hex(TR_ROOF));  // trinity.ts:96
    const int floors = (int)std::floor((y1 - deckTop) / TR_FLOOR);  // trinity.ts:97
    const std::vector<EN>& ring = b.plan;  // trinity.ts:98
    for (int f = 1; f <= floors; f++) {  // trinity.ts:99
      const double y = deckTop + f * TR_FLOOR;  // trinity.ts:100
      for (size_t i = 0; i < ring.size(); i++) {  // trinity.ts:101
        const EN p = ring[i], q = ring[(i + 1) % ring.size()];
        const double L = jsHypot({q[0] - p[0], q[1] - p[1]});
        if (L < 1) continue;  // trinity.ts:103
        // trinity.ts:104 band stood 0.15 m proud of the glass
        const double ox = (q[1] - p[1]) / L * 0.15, on = -(q[0] - p[0]) / L * 0.15;
        const double s = signedArea(ring) > 0 ? 1 : -1;  // trinity.ts:105
        const EN A = {p[0] + ox * s, p[1] + on * s}, B = {q[0] + ox * s, q[1] + on * s};  // trinity.ts:106
        wallK(out, F, s > 0 ? A : B, s > 0 ? B : A, y - TR_BAND_H, y, band, METAL);  // trinity.ts:107
        // trinity.ts:108 terraces: a glass rail on the corner storeys
        if (b.terraces && (f % (int)TR_TERRACE_EVERY) == 0 && L > 6) {
          const double k = jsMin(5, L * 0.3) / L;  // trinity.ts:110
          const EN R0 = {A[0] + (B[0] - A[0]) * (1 - k), A[1] + (B[1] - A[1]) * (1 - k)};  // trinity.ts:111
          wallK(out, F, s > 0 ? R0 : B, s > 0 ? B : R0, y, y + 1.1, hex(TR_RAIL), GLASS);  // trinity.ts:113
        }
      }
    }
  }

  // trinity.ts:119 the core in the slot between the west and east blocks: a white frame, glazed lift shafts, cars at varied floors
  const double coreTop = deckTop + 143 - TR_LIDAR_DALLE - 6;  // trinity.ts:120
  const double e0 = 0.8, e1 = 3.2;  // trinity.ts:121
  const std::vector<std::pair<double, double>> shafts = {{-9, -5.5}, {-4.5, -1}, {0, 3.5}};  // trinity.ts:122
  for (const auto& sh : shafts) {
    prismK(out, F, {{e0, sh.first}, {e1, sh.first}, {e1, sh.second}, {e0, sh.second}}, deckTop, coreTop, hex(TR_LIFTGLASS), GLASS, hex(TR_ROOF));  // trinity.ts:123
  }
  prismK(out, F, {{e0, -10}, {e1, -10}, {e1, -9}, {e0, -9}}, deckTop, coreTop + 2, hex(TR_CORE), METAL, hex(TR_CORE));  // trinity.ts:125
  prismK(out, F, {{e0, 3.5}, {e1, 3.5}, {e1, 20}, {e0, 20}}, deckTop, coreTop + 2, hex(TR_CORE), METAL, hex(TR_CORE));  // trinity.ts:126
  const double NS[3] = {-7.2, -2.7, 1.8};  // trinity.ts:127
  for (int i = 0; i < 6; i++) {
    const double y = deckTop + 10 + ((i * 47) % 110), n = NS[i % 3];  // trinity.ts:128
    prismK(out, F, {{e1 - 0.2, n - 1.3}, {e1 + 0.15, n - 1.3}, {e1 + 0.15, n + 1.3}, {e1 - 0.2, n + 1.3}}, y, y + 2.8, hex(TR_CAR), METAL, hex(TR_CAR));  // trinity.ts:129
  }
}

}  // namespace geo
