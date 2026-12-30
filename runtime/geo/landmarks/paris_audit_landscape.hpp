// paris/audit/landscape.ts — squareVertGalant and bnfEsplanadeDeck, line by line. `// landscape.ts:N` tags on every block.
// Uses models.hpp (box, prism, strut, surfaceTag-based tags, FIXED), boulevard_furniture.hpp (topiaryBall with TopiaryOpts), kit-free
// MeshBuilder::quad, jsnum.hpp / js_trig.hpp for Math.*. File-local names live in geo::landscape_ts; the exports in geo::audit_landscape.
// The TS `rng` is an LCG on 32-bit seeds (JS `>>> 0`), reproduced with uint32 wrap-around. The TS `void GRAVEL` statement is a no-op
// and is left out.
#pragma once
#include <algorithm>
#include <cmath>
#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <vector>
#include "fit.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "boulevard_furniture.hpp"

namespace geo {

namespace landscape_ts {  // landscape.ts's file-local names
using P = std::array<double, 2>;

// landscape.ts:24 surfaces and colours
inline const double STONE = surfaceTag("ashlar"), METAL = surfaceTag("metal"), LEAF = surfaceTag("foliage"), PLANKS = surfaceTag("planks");
inline const double GLASS = surfaceTag("glass"), NET = surfaceTag("net");

// ---- tunable: Vert-Galant (landscape.ts:31-)
inline const std::vector<P> VG_RING_WORLD = {{643, -348}, {636, -346}, {629, -342}, {622, -340}, {602, -332}, {600, -331}, {583, -324}, {563, -316}, {562, -317}, {561, -318}, {560, -320}, {561, -321}, {578, -335}, {580, -337}, {591, -345}, {593, -347}, {629, -373}, {630, -372}, {636, -364}, {637, -361}, {638, -359}, {640, -356}, {643, -350}};
inline const double VG_COPING_W = 0.45;      // the stone coping round the edge
inline const double VG_COPING_H = 0.3;
inline const double VG_WALL_DROP = 4.0;      // the embankment wall goes this far below the ground, down into the water
inline const double VG_RAIL_H = 0.95;        // the iron rail along the edge (the photographs show a low one)
inline const double VG_RAIL_STEP = 2.2;
inline const int VG_TREES = 15;             // chestnuts and planes down the middle
inline const std::array<double, 2> VG_TREE_H = {9, 15};
inline const double VG_WILLOW_R = 6.5;       // the weeping willow's crown at the point
inline const double VG_WILLOW_H = 9.5;
inline const int VG_BENCHES = 8;
inline const P VG_WILLOW_WORLD = {573, -324};   // the point, drawn in
inline const P VG_WALK_FROM = {585, -332};      // the benches stand along this walk, to the terre-plein end
inline const P VG_WALK_TO = {634, -355};
inline const Rgb STONE_COL{0.74, 0.69, 0.58};
inline const Rgb COPING_COL{0.82, 0.78, 0.68};
inline const Rgb IRON{0.12, 0.13, 0.12};
inline const Rgb LAWN{0.26, 0.37, 0.15};
inline const Rgb WOOD{0.4, 0.3, 0.2};

// ---- tunable: BnF (landscape.ts:50-)
inline const std::vector<P> BNF_GARDEN_WORLD = {{3287, -3041}, {3197, -2934}, {3194, -2937}, {3181, -2920}, {3184, -2917}, {3173, -2904}, {3134, -2935}, {3214, -3032}, {3216, -3031}, {3229, -3047}, {3228, -3048}, {3248, -3073}};
inline const double BNF_MARGIN = 2.0;        // the deck's opening outside the garden's own outline
inline const double BNF_DECK_T = 0.3;
inline const double BNF_PINE_GRID = 7.4;     // m between trees, jittered
inline const double BNF_PINE_SHARE = 0.68;   // the rest oak and birch
inline const std::array<double, 2> BNF_PINE_H = {13, 21};
inline const double BNF_RAIL_H = 1.1;
inline const double BNF_POST_STEP = 6;
inline const double BNF_FLOOR_PATH_W = 3.2;
inline const Rgb WOOD_DECK{0.52, 0.4, 0.28};
inline const Rgb STEEL{0.5, 0.53, 0.55};
inline const Rgb GLASS_COL{0.22, 0.3, 0.34};
inline const Rgb PINE{0.1, 0.22, 0.13};
inline const Rgb OAK{0.2, 0.34, 0.12};
inline const Rgb BIRCH{0.34, 0.5, 0.2};
inline const Rgb BARK{0.3, 0.2, 0.14};
inline const Rgb FLOOR_GREEN{0.17, 0.25, 0.11};

// landscape.ts:75 rng: the TS LCG `seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 4294967296`
struct Rng {
  uint32_t s;
  double operator()() {
    s = (uint32_t)((uint64_t)s * 1664525ULL + 1013904223ULL);
    return s / 4294967296.0;
  }
};

// landscape.ts:76 inside: even-odd point in polygon
inline bool inside(const std::vector<P>& poly, double x, double z) {
  bool c = false;
  for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
    const P pi = poly[i], pj = poly[j];
    if ((pi[1] > z) != (pj[1] > z) && x < ((pj[0] - pi[0]) * (z - pi[1])) / (pj[1] - pi[1]) + pi[0]) c = !c;
  }
  return c;
}

// landscape.ts:84 edgeDist: the distance from a point to the nearest edge of a ring
inline double edgeDist(const std::vector<P>& poly, double x, double z) {
  double best = 1e9;
  for (size_t i = 0; i < poly.size(); i++) {
    const P a = poly[i], b = poly[(i + 1) % poly.size()];
    const double dx = b[0] - a[0], dz = b[1] - a[1];
    const double t = jsMax(0, jsMin(1, ((x - a[0]) * dx + (z - a[1]) * dz) / jsOr1(dx * dx + dz * dz)));
    best = jsMin(best, jsHypot({x - a[0] - t * dx, z - a[1] - t * dz}));
  }
  return best;
}

// landscape.ts:93 toLocalRing: world ring into the model's frame; without fit.toLocal the ring is recentred on itself and, if `box`
// is given, scaled to fill that share of the footprint
inline std::vector<P> toLocalRing(const Fit& fit, const std::vector<P>& w, std::optional<std::array<double, 2>> box = std::nullopt) {
  std::vector<P> out;
  if (fit.toLocal) {
    for (const P& p : w) {
      const P2 l = fit.toLocal(p[0], p[1]);
      out.push_back(P{l.x, l.z});
    }
    return out;
  }
  double sx = 0, sz = 0;
  for (const P& p : w) sx += p[0];
  for (const P& p : w) sz += p[1];
  const double cx = sx / w.size(), cz = sz / w.size();
  double k = 1;
  if (box) {
    double ex = -std::numeric_limits<double>::infinity(), ez = -std::numeric_limits<double>::infinity();
    for (const P& p : w) ex = jsMax(ex, std::fabs(p[0] - cx));
    for (const P& p : w) ez = jsMax(ez, std::fabs(p[1] - cz));
    k = jsMin((*box)[0] / ex, (*box)[1] / ez);
  }
  for (const P& p : w) out.push_back(P{(p[0] - cx) * k, (p[1] - cz) * k});
  return out;
}

// landscape.ts:110 broadTree: a trunk and two masses of leaf
inline void broadTree(MeshBuilder& out, double x, double y, double z, double h, const Rgb& leaf, double seed) {
  const double r = h * 0.3;
  prism(out, x, z, y - 0.2, y + h * 0.5, jsMax(0.2, h * 0.022), 6, BARK, FIXED, jsMax(0.12, h * 0.014));
  topiaryBall(out, x, y + h * 0.36, z, r, leaf, TopiaryOpts{LEAF, seed, 0, 0.16});
  topiaryBall(out, x + r * 0.25, y + h * 0.6, z - r * 0.15, r * 0.75, leaf, TopiaryOpts{LEAF, seed + 1, 0.4, 0.16});
}

// landscape.ts:118 pine: a Scots pine: a tall bare trunk and three narrow tiers of dark needle at the top
inline void pine(MeshBuilder& out, double x, double y, double z, double h, double seed) {
  prism(out, x, z, y - 0.2, y + h * 0.9, jsMax(0.18, h * 0.014), 6, BARK, FIXED, 0.08);
  const double r = h * 0.17;
  for (int k = 0; k < 3; k++) {
    const double y0 = y + h * (0.5 + k * 0.17);
    prism(out, x, z, y0, y0 + h * 0.28, r * (1 - k * 0.22), 7, PINE, LEAF, r * 0.1, true, seed + k);
  }
}

}  // namespace landscape_ts

namespace audit_landscape {
namespace L = landscape_ts;

// landscape.ts:128 SQUARE DU VERT-GALANT (see the file header)
inline void squareVertGalant(MeshBuilder& out, const Fit& fit) {
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.0; };
  const std::vector<L::P> ring = L::toLocalRing(fit, L::VG_RING_WORLD, std::array<double, 2>{fit.hx * 0.9, fit.hz * 0.9});
  const size_t n = ring.size();
  // landscape.ts:131 the embankment: coping and the wall down into the water, along every edge
  for (size_t i = 0; i < n; i++) {
    const L::P a = ring[i], b = ring[(i + 1) % n];
    const double len = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (len < 0.3) continue;
    const double steps = jsMax(1, std::ceil(len / 6));
    for (int s = 0; s < steps; s++) {
      const double t0 = s / steps, t1 = (s + 1) / steps;
      const double x0 = a[0] + (b[0] - a[0]) * t0, z0 = a[1] + (b[1] - a[1]) * t0;
      const double x1 = a[0] + (b[0] - a[0]) * t1, z1 = a[1] + (b[1] - a[1]) * t1;
      const double cx = (x0 + x1) / 2, cz = (z0 + z1) / 2, y = jsMin(jsMin(g(cx, cz), g(x0, z0)), g(x1, z1));
      // a slab turned along the edge, as a strut: coping on top, the wall below it
      strut(out, V3{x0, y - L::VG_WALL_DROP / 2, z0}, V3{x1, y - L::VG_WALL_DROP / 2, z1}, 0.5, L::VG_WALL_DROP, L::STONE_COL, L::STONE, false);
      strut(out, V3{x0, y - L::VG_COPING_H / 2 + 0.02, z0}, V3{x1, y - L::VG_COPING_H / 2 + 0.02, z1}, L::VG_COPING_W * 2, L::VG_COPING_H,
            L::COPING_COL, L::STONE, false);
      // the low iron rail: a top bar and a post every VG_RAIL_STEP
      strut(out, V3{x0, y + L::VG_RAIL_H, z0}, V3{x1, y + L::VG_RAIL_H, z1}, 0.05, 0.05, L::IRON, L::METAL, false);
      strut(out, V3{x0, y + L::VG_RAIL_H * 0.45, z0}, V3{x1, y + L::VG_RAIL_H * 0.45, z1}, 0.03, 0.03, L::IRON, L::METAL, false);
      for (double p = 0; p < len / steps; p += L::VG_RAIL_STEP) {
        const double u = t0 + ((t1 - t0) * p) / (len / steps);
        box(out, a[0] + (b[0] - a[0]) * u, y + L::VG_RAIL_H / 2, a[1] + (b[1] - a[1]) * u, 0.03, L::VG_RAIL_H / 2, 0.03, L::IRON, L::METAL);
      }
    }
  }
  // landscape.ts:158 the lawn and its gravel walk down the middle: a thin skin just over the ground, in the polygon's own outline
  double x0 = std::numeric_limits<double>::infinity(), x1 = -std::numeric_limits<double>::infinity();
  double z0 = std::numeric_limits<double>::infinity(), z1 = -std::numeric_limits<double>::infinity();
  for (const L::P& p : ring) x0 = jsMin(x0, p[0]);
  for (const L::P& p : ring) x1 = jsMax(x1, p[0]);
  for (const L::P& p : ring) z0 = jsMin(z0, p[1]);
  for (const L::P& p : ring) z1 = jsMax(z1, p[1]);
  const double cell = 2.5;
  for (double x = x0; x < x1; x += cell) {
    for (double z = z0; z < z1; z += cell) {
      const double mx = x + cell / 2, mz = z + cell / 2;
      if (!L::inside(ring, mx, mz) || L::edgeDist(ring, mx, mz) < L::VG_COPING_W + 0.1) continue;
      const double y = g(mx, mz) + 0.04;
      out.quad({V3{x, y, z}, V3{x, y, z + cell}, V3{x + cell, y, z + cell}, V3{x + cell, y, z}}, V3{0, 1, 0},
               {V2{0, 0}, V2{0, 1}, V2{1, 1}, V2{1, 0}}, L::LAWN, FIXED);
    }
  }
  // landscape.ts:175 trees, deterministically placed inside, away from the edge: chestnuts and planes, a few tall ones
  L::Rng r{53570787};
  const std::vector<Rgb> leaves = {{0.14, 0.27, 0.09}, {0.18, 0.31, 0.1}, {0.21, 0.33, 0.12}};
  int placed = 0;
  for (int tries = 0; tries < 400 && placed < L::VG_TREES; tries++) {
    const double x = x0 + r() * (x1 - x0), z = z0 + r() * (z1 - z0);
    if (!L::inside(ring, x, z) || L::edgeDist(ring, x, z) < 2.2) continue;
    const double h = L::VG_TREE_H[0] + r() * (L::VG_TREE_H[1] - L::VG_TREE_H[0]);
    L::broadTree(out, x, g(x, z), z, h, leaves[placed % 3], placed * 3);
    placed++;
  }
  // landscape.ts:186 the weeping willow at the point (world coordinates, drawn in a few metres from the tip)
  const std::vector<L::P> w = fit.toLocal
                                  ? L::toLocalRing(fit, {L::VG_WILLOW_WORLD, L::VG_WALK_FROM, L::VG_WALK_TO})
                                  : std::vector<L::P>{{x0 + 3, (z0 + z1) / 2}, {x0 + 6, (z0 + z1) / 2}, {x1 - 6, (z0 + z1) / 2}};
  const double wx = w[0][0], wz = w[0][1];
  const double wy = g(wx, wz);
  prism(out, wx, wz, wy - 0.2, wy + L::VG_WILLOW_H * 0.35, 0.45, 7, L::BARK, FIXED, 0.3);
  topiaryBall(out, wx, wy + L::VG_WILLOW_H * 0.3, wz, L::VG_WILLOW_R, Rgb{0.3, 0.4, 0.14}, TopiaryOpts{L::LEAF, 7, 0, 0.2});
  // landscape.ts:194 the hanging curtain: long pale-green strands round the crown
  for (int i = 0; i < 18; i++) {
    const double a = (double(i) / 18) * M_PI * 2, rr = L::VG_WILLOW_R * (0.85 + 0.2 * jsSin(i * 2.7));
    const V3 top{wx + jsSin(a) * rr, wy + L::VG_WILLOW_H * 0.62, wz + jsCos(a) * rr};
    strut(out, top, V3{top[0] + jsSin(a) * 0.5, wy + 1.2 + 0.8 * std::fabs(jsSin(i * 1.9)), top[2] + jsCos(a) * 0.5}, 0.5, 0.25,
          Rgb{0.45, 0.55, 0.24}, L::LEAF, false);
  }
  // landscape.ts:200 benches along the middle walk (long axis), facing the water
  for (int i = 0; i < L::VG_BENCHES; i++) {
    const double t = (i + 0.5) / L::VG_BENCHES;
    const double bx = w[1][0] + (w[2][0] - w[1][0]) * t, bz = w[1][1] + (w[2][1] - w[1][1]) * t;
    if (!L::inside(ring, bx, bz) || L::edgeDist(ring, bx, bz) < 2) continue;
    const double by = g(bx, bz);
    box(out, bx, by + 0.45, bz, 0.9, 0.04, 0.22, L::WOOD, FIXED);
    box(out, bx, by + 0.75, bz - 0.2, 0.9, 0.2, 0.03, L::WOOD, FIXED);
    box(out, bx - 0.8, by + 0.22, bz, 0.04, 0.22, 0.2, L::IRON, L::METAL);
    box(out, bx + 0.8, by + 0.22, bz, 0.04, 0.22, 0.2, L::IRON, L::METAL);
  }
}

// landscape.ts:214 THE BnF ESPLANADE (see the file header). Local frame as the entry places it: x along the deck's long axis.
inline void bnfEsplanadeDeck(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx, hz = fit.hz;
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.0; };
  const std::vector<L::P> gr = L::toLocalRing(fit, L::BNF_GARDEN_WORLD, std::array<double, 2>{hx * 0.6, hz * 0.45});
  double gx0 = std::numeric_limits<double>::infinity(), gx1 = -std::numeric_limits<double>::infinity();
  double gz0 = std::numeric_limits<double>::infinity(), gz1 = -std::numeric_limits<double>::infinity();
  for (const L::P& p : gr) gx0 = jsMin(gx0, p[0]);
  for (const L::P& p : gr) gx1 = jsMax(gx1, p[0]);
  for (const L::P& p : gr) gz0 = jsMin(gz0, p[1]);
  for (const L::P& p : gr) gz1 = jsMax(gz1, p[1]);
  const double ox0 = gx0 - L::BNF_MARGIN, ox1 = gx1 + L::BNF_MARGIN;
  const double oz0 = gz0 - L::BNF_MARGIN, oz1 = gz1 + L::BNF_MARGIN;
  const double ocx = (ox0 + ox1) / 2, ocz = (oz0 + oz1) / 2;
  const double floor = g(ocx, ocz);
  // the deck's level: the median of the ground just outside the opening on four sides (the corners hold the towers' stairs)
  std::array<double, 4> around = {g(ox0 - 10, ocz), g(ox1 + 10, ocz), g(ocx, oz0 - 10), g(ocx, oz1 + 10)};
  std::sort(around.begin(), around.end());
  const double deck = fit.groundAt ? (around[1] + around[2]) / 2 + 0.08 : floor + 14;
  // the deck: four slabs of planks round the opening
  auto slab = [&](double x0, double x1, double z0, double z1) {
    box(out, (x0 + x1) / 2, deck - L::BNF_DECK_T / 2, (z0 + z1) / 2, (x1 - x0) / 2, L::BNF_DECK_T / 2, (z1 - z0) / 2, L::WOOD_DECK, L::PLANKS);
  };
  slab(-hx, hx, oz1, hz);
  slab(-hx, hx, -hz, oz0);
  slab(-hx, ox0, oz0, oz1);
  slab(ox1, hx, oz0, oz1);
  // the cloister: glass down from the deck edge to the garden, steel-mesh screens just inside it, and a glass-and-steel rail on top
  const double mid = (deck + floor) / 2, half = (deck - floor) / 2;
  auto wall = [&](double x0, double z0, double x1, double z1) {
    const double cx = (x0 + x1) / 2, cz = (z0 + z1) / 2, hxw = std::fabs(x1 - x0) / 2, hzw = std::fabs(z1 - z0) / 2;
    const bool alongX = hxw > hzw;
    const double inwardX = alongX ? 0 : (cx < ocx ? 1 : -1), inwardZ = alongX ? (cz < ocz ? 1 : -1) : 0;
    box(out, cx, mid, cz, alongX ? hxw : 0.08, half, alongX ? 0.08 : hzw, L::GLASS_COL, L::GLASS);
    // the screen, a hand's breadth in front, on a steel frame
    box(out, cx + inwardX * 0.5, mid, cz + inwardZ * 0.5, alongX ? hxw : 0.03, half * 0.96, alongX ? 0.03 : hzw, L::STEEL, L::NET);
    // balustrade
    box(out, cx, deck + L::BNF_RAIL_H, cz, alongX ? hxw : 0.04, 0.04, alongX ? 0.04 : hzw, L::STEEL, L::METAL);
    box(out, cx, deck + L::BNF_RAIL_H * 0.5, cz, alongX ? hxw : 0.02, L::BNF_RAIL_H * 0.5, alongX ? 0.02 : hzw, L::GLASS_COL, L::GLASS);
    const double len = alongX ? hxw * 2 : hzw * 2;
    for (double p = 0; p <= len; p += L::BNF_POST_STEP) {
      const double px = alongX ? x0 + p : cx, pz = alongX ? cz : jsMin(z0, z1) + p;
      box(out, px, mid, pz, 0.1, half, 0.1, L::STEEL, L::METAL);
      box(out, px, deck + L::BNF_RAIL_H / 2, pz, 0.04, L::BNF_RAIL_H / 2, 0.04, L::STEEL, L::METAL);
    }
    for (double y = floor + 3.4; y < deck - 0.5; y += 3.4)
      box(out, cx, y, cz, alongX ? hxw : 0.07, 0.05, alongX ? 0.07 : hzw, L::STEEL, L::METAL);
  };
  wall(ox0, oz0, ox1, oz0);
  wall(ox0, oz1, ox1, oz1);
  wall(ox0, oz0, ox0, oz1);
  wall(ox1, oz0, ox1, oz1);
  // the forest floor, and a path down the garden's length
  const double FL = floor + 0.05;
  out.quad({V3{ox0, FL, oz0}, V3{ox0, FL, oz1}, V3{ox1, FL, oz1}, V3{ox1, FL, oz0}}, V3{0, 1, 0},
           {V2{0, 0}, V2{0, 1}, V2{1, 1}, V2{1, 0}}, L::FLOOR_GREEN, FIXED);
  box(out, ocx, FL + 0.03, ocz, (ox1 - ox0) / 2 - 1, 0.02, L::BNF_FLOOR_PATH_W / 2, Rgb{0.55, 0.48, 0.36}, FIXED);
  // the pine forest: a jittered grid inside the garden, a few metres back from the glass
  L::Rng r{23823660};
  int i = 0;
  for (double x = ox0 + 3; x < ox1 - 3; x += L::BNF_PINE_GRID) {
    for (double z = oz0 + 3; z < oz1 - 3; z += L::BNF_PINE_GRID) {
      const double tx = x + (r() - 0.5) * L::BNF_PINE_GRID * 0.8;
      const double tz = z + (r() - 0.5) * L::BNF_PINE_GRID * 0.8;
      if (std::fabs(tz - ocz) < L::BNF_FLOOR_PATH_W / 2 + 1.2) continue;
      const double h = L::BNF_PINE_H[0] + r() * (L::BNF_PINE_H[1] - L::BNF_PINE_H[0]);
      if (r() < L::BNF_PINE_SHARE) {
        L::pine(out, tx, floor, tz, h, i);
      } else {
        const Rgb& leaf = r() < 0.5 ? L::OAK : L::BIRCH;
        L::broadTree(out, tx, floor, tz, h * 0.7, leaf, i);
      }
      i++;
    }
  }
}

}  // namespace audit_landscape

}  // namespace geo
