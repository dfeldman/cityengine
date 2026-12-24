// lmT10: sf/batches/s1.ts (s1_presidio_theatre_32650566, s1_sutro_baths_32776564, pier7Promenade). Line-by-line; `// s1.ts:N` tags.
// s1_pier_14_23605173 is not exported in S1 (unplaced): not ported.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../rocks.hpp"
#include "../tune.hpp"

namespace geo {
namespace lmt10 {
namespace s1_ts {

inline const Rgb STUCCO_CREAM{0.88, 0.86, 0.82};  // s1.ts:21
inline const Rgb TILE_RED{0.55, 0.28, 0.2};

// s1.ts:41
inline void s1_presidio_theatre_32650566(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double stucco = surfaceTag("stucco");
  const double tile = surfaceTag("tile");
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : ring) {
    x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x);
    z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z);
  }
  const bool alongZ = (z1 - z0) >= (x1 - x0);
  const double cx = (x0 + x1) / 2;
  const double cz = (z0 + z1) / 2;
  const double hx = (x1 - x0) / 2;
  const double hz = (z1 - z0) / 2;
  const double eaves = 10.5;
  const double ridgeH = eaves + 4.5;
  TowerFace wf; wf.kind = FaceKind::blank; wf.wall = STUCCO_CREAM; wf.material = "stucco";
  faceBand(out, ring, 0, eaves, wf);  // s1.ts:67
  const int frontEdge = alongZ ? 0 : 3;
  const EdgeAt e = edgeAt(ring, frontEdge);
  ArcadeOpts ao; ao.depth = hz * 0.15; ao.colour = STUCCO_CREAM; ao.material = "stucco";
  arcade(out, e.a, e.b, 0, 6.5, 5, ao);  // s1.ts:74
  // s1.ts:77 pent roof over arcade
  for (int i = 0; i < jsMax(3, jsRound(e.L / hz)); i++) {
    const double u = e.L * (i + 0.5) / jsMax(3, jsRound(e.L / hz));
    const double ox = e.a.x + e.tx * u;
    const double oz = e.a.z + e.tz * u;
    const double w = (e.L / jsMax(3, jsRound(e.L / hz))) / 2;
    box(out, ox, 7, oz + e.nx * hz * 0.15 / 2, w, 0.08, hz * 0.15 / 2, TILE_RED, tile);
  }
  // s1.ts:90
  const int backEdge = alongZ ? (int)(ring.size() / 2) : 1;
  const EdgeAt eb = edgeAt(ring, backEdge);
  for (size_t i = 0; i < ring.size(); i++) {  // s1.ts:97
    const P2 p1 = ring[i];
    const P2 p2 = ring[(i + 1) % ring.size()];
    const EdgeAt edge = edgeAt(ring, (int)i);
    if (std::fabs(edge.nx * eb.tx + edge.nz * eb.tz) > 0.8) {
      box(out, (p1.x + p2.x) / 2, (eaves + ridgeH) / 2, (p1.z + p2.z) / 2,
          edge.L / 2, (ridgeH - eaves) / 2, (std::fabs(hz * 1.2 / 2)) / 2, TILE_RED, tile);
    }
  }
  box(out, cx, ridgeH, cz, hx, 0.2, hz, TILE_RED, tile);  // s1.ts:112
  // s1.ts:115 gable wall
  const double gableW = e.L * 0.5;
  const double gablePeakH = ridgeH + 1.5;
  out.quad({{{e.mid.x - gableW / 2, eaves, e.mid.z + e.nx * hz * 0.1},
             {e.mid.x + gableW / 2, eaves, e.mid.z + e.nx * hz * 0.1},
             {e.mid.x, gablePeakH, e.mid.z + e.nx * (hz * 0.1 + 0.1)},
             {e.mid.x, gablePeakH, e.mid.z + e.nx * (hz * 0.1 + 0.1)}}},
           {e.nx, 0.7, e.nz}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, STUCCO_CREAM, stucco);
}

TUNE(double, BATHS_WATER, 0.42);   // (port) the pools' water over the ruin's foot: under their walls' tops (0.6), over the sea's swell, which runs through under it (OSM's coast is the pools' inner edge)
// s1.ts:123
inline void s1_sutro_baths_32776564(MeshBuilder& out, const Fit& fit) {
  const double concrete = surfaceTag("concrete");
  const double W = jsMin(fit.hx, 60);
  const double L = jsMin(fit.hz, 80);
  const Rgb OLD{0.66, 0.64, 0.6};
  const Rgb DARK{0.46, 0.45, 0.42};
  const Rgb POOL{0.08, 0.15, 0.14};
  const double bx0 = -W, bx1 = W * 0.15;
  box(out, (bx0 + bx1) / 2, -0.05, 0, (bx1 - bx0) / 2, 0.08, L * 0.9, POOL, 0);
  out.water.push_back(water::poolF({{bx0, -L * 0.9}, {bx1, -L * 0.9}, {bx1, L * 0.9}, {bx0, L * 0.9}}, BATHS_WATER, {POOL[0], POOL[1], POOL[2]}));
  auto wall = [&](double x0, double z0, double x1, double z1, double h = 1.1, double t = 0.9, const Rgb* cp = nullptr) {
    const Rgb& c = cp ? *cp : OLD;
    const double cx = (x0 + x1) / 2, cz = (z0 + z1) / 2;
    box(out, cx, h / 2 - 0.4, cz, jsMax(t / 2, std::fabs(x1 - x0) / 2), (h + 0.4) / 2, jsMax(t / 2, std::fabs(z1 - z0) / 2), c, concrete);
  };
  wall(bx0, -L * 0.9, bx1, -L * 0.9);
  wall(bx0, L * 0.9, bx1, L * 0.9);
  wall(bx1, -L * 0.9, bx1, L * 0.9);
  wall(bx0 + (bx1 - bx0) * 0.55, -L * 0.9, bx0 + (bx1 - bx0) * 0.55, L * 0.35);
  for (int k = 0; k <= 6; k++) {
    const double z = -L * 0.9 + (k * L * 1.8) / 6;
    wall(bx0 + (bx1 - bx0) * 0.55, z, bx1, z, 0.9, 0.7);
  }
  wall(bx0, L * 0.35, bx0 + (bx1 - bx0) * 0.55, L * 0.35, 0.8, 0.7);
  wall(bx0 - 2, -L * 0.95, bx0 - 2, L * 0.15, 3.2, 3.2, &DARK);
  wall(bx0 - 2, L * 0.32, bx0 - 2, L * 0.95, 3.2, 3.2, &DARK);
  const double zs[3][2] = {{L * 0.2, 1.6}, {L * 0.24, 1.1}, {L * 0.28, 1.4}};
  for (const auto& zsv : zs) { const double z = zsv[0], s = zsv[1]; rocks::rock(out, bx0 - 3 + s * 0.3, z, -s * 0.4, s, s * 1.1, s, z, DARK, surfaceTag("rock"), z, rocks::LOW); }
  auto gAt = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0; };
  for (int t = 0; t < 4; t++) {
    const double x0 = bx1 + 2 + t * ((W - bx1) / 4), hw = (W - bx1) / 8, xc = x0 + hw, hl = L * (0.8 - t * 0.12);
    double y = INFINITY;
    for (int k = -4; k <= 4; k++) y = jsMin(y, gAt(xc, ((double)k / 4) * hl));
    y = jsMax(1, y + 0.3);
    box(out, xc, y - 0.6, 0, hw, 0.6, hl, OLD, concrete);
    for (int k = -4; k <= 4; k++) { const double q = k * 2.7 + t * 1.9, s = 0.5 + 0.25 * jsSin(q * 5); rocks::rock(out, x0 + 2 + 0.6 * jsSin(q * 3), k * L * 0.16 * (hl / (L * 0.8)) + jsSin(q), y - 0.15, y + s, s * 1.35, s, q, DARK, surfaceTag("rock"), q, rocks::LOW); }
  }
  box(out, bx0 + 6, 4, L * 0.98, 6, 4, 3, DARK, concrete);
  box(out, bx0 + 6, 2.2, L * 0.98 - 3.05, 2.2, 2.4, 0.1, {0.06, 0.06, 0.07}, 0);
}

// s1.ts:181
inline const double PIER7[][2] = {{-78.13, -67.46}, {-76.55, -66.26}, {-73.82, -64.16}, {-70.59, -61.62}, {-70.23, -61.03}, {-69.99, -60.41}, {-69.87, -59.74}, {-69.9, -59.06}, {-70.04, -58.42}, {-70.3, -57.82}, {-71.04, -56.81}, {5.07, -0.88}, {7.62, -0.52}, {8.16, -1.27}, {13.04, -0.73}, {21.95, 5.79}, {24.0, 10.48}, {23.49, 11.19}, {24.41, 13.37}, {114.11, 79.12}, {115.48, 77.34}, {120.51, 77.82}, {123.47, 73.95}, {129.0, 77.84}, {127.97, 86.73}, {121.05, 96.27}, {113.14, 99.71}, {107.5, 95.68}, {110.43, 91.79}, {108.52, 86.93}, {109.87, 85.2}, {20.05, 19.41}, {17.65, 19.15}, {17.06, 19.91}, {12.17, 19.42}, {3.17, 12.66}, {1.13, 8.29}, {1.71, 7.44}, {0.76, 5.3}, {-75.48, -50.66}, {-77.11, -48.9}, {-77.75, -48.6}, {-78.48, -48.48}, {-79.23, -48.59}, {-79.89, -48.8}, {-83.73, -51.46}, {-86.46, -47.85}, {-90.51, -50.84}, {-83.35, -60.43}};
inline void pier7Promenade(MeshBuilder& out, const Fit&) {
  Ring ring;
  for (const auto& p : PIER7) ring.push_back({p[0], p[1]});
  const double wood = surfaceTag("clapboard");
  const double metal = surfaceTag("metal");
  const Rgb DECK{0.5, 0.42, 0.33};
  const double deckY = 0.35;
  capPolygon(out, ring, deckY, DECK, wood);
  TowerFace bf; bf.kind = FaceKind::blank; bf.wall = {0.32, 0.28, 0.24}; bf.material = "clapboard";
  faceBand(out, ring, -0.6, deckY, bf);
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    for (double u = 0; u < e.L; u += 6) box(out, e.a.x + e.tx * u, -3, e.a.z + e.tz * u, 0.22, 3, 0.22, {0.24, 0.2, 0.17}, wood);
  }
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 1) continue;
    const double n = jsMax(1, jsRound(e.L / 2.5));
    for (int j = 0; j <= n; j++) {
      const double u = (e.L * j) / n;
      box(out, e.a.x + e.tx * u - e.nx * 0.12, deckY + 0.55, e.a.z + e.tz * u - e.nz * 0.12, 0.04, 0.55, 0.04, {0.08, 0.08, 0.09}, metal);
    }
    box(out, e.mid.x - e.nx * 0.12, deckY + 1.08, e.mid.z - e.nz * 0.12, e.L / 2, 0.035, 0.035, {0.08, 0.08, 0.09}, metal);
    if (e.L > 30) for (double u = 10; u < e.L - 5; u += 20) {
      const double x = e.a.x + e.tx * u - e.nx * 0.5, z = e.a.z + e.tz * u - e.nz * 0.5;
      box(out, x, deckY + 2.2, z, 0.07, 2.2, 0.07, {0.1, 0.1, 0.11}, metal);
      box(out, x, deckY + 4.5, z, 0.22, 0.22, 0.22, {0.95, 0.88, 0.7}, 0);
    }
  }
}

}  // namespace s1_ts

inline bool hasS1(const std::string& k) { return k == "s1_presidio_theatre_32650566" || k == "s1_sutro_baths_32776564" || k == "pier7Promenade"; }
inline bool buildS1(const std::string& k, MeshBuilder& out, const Fit& fit) {
  using namespace s1_ts;
  if (k == "s1_presidio_theatre_32650566") s1_presidio_theatre_32650566(out, fit);
  else if (k == "s1_sutro_baths_32776564") s1_sutro_baths_32776564(out, fit);
  else if (k == "pier7Promenade") pier7Promenade(out, fit);
  else return false;
  return true;
}

}  // namespace lmt10
}  // namespace geo
