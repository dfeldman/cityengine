// lmT10: sf/scratch-3.ts (clementinaScallopedTower, uberHqCorner, uberHqWing, clementinaCurvedTurret). Line-by-line; `// scratch-3.ts:N` tags.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "sf_pier39.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lmt10 {
namespace scratch3_ts {

// scratch-3.ts:23
inline Ring ccw(const Ring& ring) {
  double a = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 p = ring[i]; const P2 q = ring[(i + 1) % ring.size()]; a += p.x * q.z - q.x * p.z; }
  if (a >= 0) return ring;
  return Ring(ring.rbegin(), ring.rend());
}
inline Ring baseRing(const Fit& fit, size_t minN) { return ccw(fit.ring && fit.ring->size() >= minN ? *fit.ring : towerRing(fit)); }
inline TowerFace face(FaceKind k, const Rgb& wall, const std::string& material) { TowerFace f; f.kind = k; f.wall = wall; f.material = material; return f; }

// scratch-3.ts:38
inline const Rgb CLEM_WALL{0.82, 0.79, 0.72};
inline const Rgb CLEM_BALC{0.38, 0.5, 0.32};

// scratch-3.ts:41
inline void clementinaScallopedTower(MeshBuilder& out, const Fit& fit) {
  const Ring raw = baseRing(fit, 6);
  const Ring ring = simplifyRing(raw, 3.4, 0.12);
  const double H = fit.height > 20 && fit.height < 70 ? fit.height : 52;
  TowerFace f = face(FaceKind::bays, CLEM_WALL, "concrete");
  f.glass = CLEM_BALC; f.floor = 3.15; f.pitch = 3.2; f.bay = TowerFace::Bay{0.85, true};
  faceBand(out, ring, 0, H, f);
  capPolygon(out, ring, H, CLEM_WALL, surfaceTag("concrete"));
  const Ring flat = offsetRing(ring, -0.6);
  TowerFace b = face(FaceKind::blank, {0.72, 0.7, 0.65}, "concrete");
  const std::vector<int> e0{0};
  faceBand(out, flat, H * 0.02, H * 1.03, b, &e0);
}

inline const Rgb UBER_GLASS{0.22, 0.33, 0.44};
inline const Rgb UBER_FRAME{0.1, 0.11, 0.13};
inline const Rgb UBER_ORANGE{0.82, 0.42, 0.1};
inline const Rgb UBER_WOOD{0.55, 0.38, 0.24};
inline const Rgb UBER_SCREEN{0.2, 0.21, 0.22};

// scratch-3.ts:72
inline void orangeCornice(MeshBuilder& out, const Ring& ring, double y) {
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    boxAlong(out, e.mid.x + e.nx * 0.12, y, e.mid.z + e.nz * 0.12, e.L / 2, 0.22, 0.12, e.heading, UBER_ORANGE, surfaceTag("metal"));
  }
}
inline TowerFace curtain(double floor) {
  TowerFace f = face(FaceKind::curtain, UBER_FRAME, "metal");
  f.glass = UBER_GLASS; f.pitch = 1.6; f.floor = floor;
  return f;
}

// scratch-3.ts:90
inline void uberHqCorner(MeshBuilder& out, const Fit& fit) {
  const Ring raw = baseRing(fit, 6);
  const Ring ring = roundRing(raw, 3.2, 5);
  const double H = fit.height > 20 && fit.height < 65 ? fit.height : 48;
  const double podiumH = jsMin(5.5, H * 0.14);
  faceBand(out, ring, 0, podiumH, face(FaceKind::blank, UBER_SCREEN, "metal"));
  faceBand(out, ring, podiumH, H * 0.78, curtain(4.1));
  orangeCornice(out, ring, H * 0.78);
  const Ring upper = offsetRing(ring, -0.7);
  faceBand(out, upper, H * 0.8, H, curtain(4.1));
  capPolygon(out, upper, H, UBER_FRAME, surfaceTag("metal"));
}

// scratch-3.ts:116
inline void uberHqWing(MeshBuilder& out, const Fit& fit) {
  const Ring raw = baseRing(fit, 6);
  const Ring ring = roundRing(raw, 3.2, 5);
  const double H = fit.height > 18 && fit.height < 60 ? fit.height : 44;
  const double podiumH = jsMin(5.5, H * 0.15);
  faceBand(out, ring, 0, podiumH, face(FaceKind::blank, UBER_SCREEN, "metal"));
  faceBand(out, ring, podiumH, H * 0.85, curtain(4.0));
  orangeCornice(out, ring, H * 0.85);
  const Ring upper = offsetRing(ring, -1.5);
  faceBand(out, upper, H * 0.85, H, curtain(4.0));
  capPolygon(out, ring, H * 0.85 + 0.6, UBER_FRAME, surfaceTag("metal"));
  capPolygon(out, upper, H, UBER_FRAME, surfaceTag("metal"));
  std::vector<double> lengths;
  for (size_t i = 0; i < ring.size(); i++) lengths.push_back(edgeAt(ring, (int)i).L);
  double total = 0;
  for (double l : lengths) total = total + l;  // reduce((a, b) => a + b, 0)
  double acc = 0;
  std::vector<int> woodEdges;
  for (size_t i = 0; i < ring.size(); i++) {
    acc += lengths[i];
    if (acc > total * 0.55 && acc < total * 0.85) woodEdges.push_back((int)i);
  }
  for (int i : woodEdges) {
    const EdgeAt e = edgeAt(ring, i);
    const double rows = jsMax(2, jsRound((H * 0.85 - podiumH) / (H * 0.85 * 0.16)));
    for (int r = 0; r < rows; r++) {
      const double y0 = podiumH + (r / rows) * (H * 0.85 - podiumH);
      const double y1 = podiumH + ((r + 1) / rows) * (H * 0.85 - podiumH);
      const double mid = (y0 + y1) / 2;
      const double dir = r % 2 == 0 ? 1 : -1;
      boxAlong(out, e.mid.x + e.nx * 0.22, mid, e.mid.z + e.nz * 0.22, e.L / 2 - 0.2, (y1 - y0) / 2 - 0.15, 0.06, e.heading + dir * 0.18, UBER_WOOD, surfaceTag("clapboard"));
    }
  }
}

inline const Rgb TURRET_WALL{0.9, 0.88, 0.82};
inline const Rgb TURRET_TRIM{0.24, 0.23, 0.22};
inline const Rgb TURRET_GLASS{0.28, 0.34, 0.38};

// scratch-3.ts:178
inline Ring bowOneCorner(const Ring& ring, const P2& near, double r, int n = 8) {
  size_t best = 0;
  double bestD = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const double d = jsHypot({ring[i].x - near.x, ring[i].z - near.z});
    if (d < bestD) { bestD = d; best = i; }
  }
  const P2 p = ring[best];
  const P2 prev = ring[(best + ring.size() - 1) % ring.size()];
  const P2 next = ring[(best + 1) % ring.size()];
  const double d0 = jsOr1(jsHypot({p.x - prev.x, p.z - prev.z}));
  const double d1 = jsOr1(jsHypot({next.x - p.x, next.z - p.z}));
  const double rr = jsMin(jsMin(r, d0 * 0.4), d1 * 0.4);
  const P2 a{p.x + ((prev.x - p.x) / d0) * rr, p.z + ((prev.z - p.z) / d0) * rr};
  const P2 b{p.x + ((next.x - p.x) / d1) * rr, p.z + ((next.z - p.z) / d1) * rr};
  Ring arc;
  for (int k = 0; k <= n; k++) {
    const double t = (double)k / n;
    const double u = 1 - t;
    arc.push_back({u * u * a.x + 2 * u * t * p.x + t * t * b.x, u * u * a.z + 2 * u * t * p.z + t * t * b.z});
  }
  Ring res(ring.begin(), ring.begin() + best);
  res.insert(res.end(), arc.begin(), arc.end());
  res.insert(res.end(), ring.begin() + best + 1, ring.end());
  return res;
}

// scratch-3.ts:203
inline void clementinaCurvedTurret(MeshBuilder& out, const Fit& fit) {
  const Ring simplified = baseRing(fit, 4);
  const Ring ring = bowOneCorner(simplified, {-19, 8}, 7, 8);
  const double H = fit.height > 20 && fit.height < 65 ? fit.height : 52;
  const double baseH = jsMin(7, H * 0.14);
  TowerFace a = face(FaceKind::punched, TURRET_TRIM, "concrete");
  a.glass = TURRET_GLASS; a.floor = 3.5; a.solid = 0.35;
  faceBand(out, ring, 0, baseH, a);
  TowerFace b = face(FaceKind::punched, TURRET_WALL, "stucco");
  b.glass = TURRET_GLASS; b.floor = 3.05; b.pitch = 2.4; b.solid = 0.32;
  faceBand(out, ring, baseH, H, b);
  capPolygon(out, ring, H, TURRET_WALL, surfaceTag("stucco"));
  const double floors = jsRound((H - baseH) / 3.05);
  for (int fl = 2; fl < floors; fl += 3) {
    const double y = baseH + fl * 3.05;
    std::vector<P2> line;
    for (size_t idx = 0; idx < ring.size(); idx++) {
      const EdgeAt e = edgeAt(ring, (int)idx);
      line.push_back({ring[idx].x + e.nx * 0.15, ring[idx].z + e.nz * 0.15});
    }
    line.push_back(line[0]);
    sf_pier39_ts::RailOpts ro; ro.kind = "solid"; ro.height = 0.9; ro.colour = TURRET_TRIM; ro.material = "concrete";
    sf_pier39_ts::railing(out, line, y, ro);
  }
}

}  // namespace scratch3_ts

inline bool hasScratch3(const std::string& k) { return k == "clementinaScallopedTower" || k == "uberHqCorner" || k == "uberHqWing" || k == "clementinaCurvedTurret"; }
inline bool buildScratch3(const std::string& k, MeshBuilder& out, const Fit& fit) {
  using namespace scratch3_ts;
  if (k == "clementinaScallopedTower") clementinaScallopedTower(out, fit);
  else if (k == "uberHqCorner") uberHqCorner(out, fit);
  else if (k == "uberHqWing") uberHqWing(out, fit);
  else if (k == "clementinaCurvedTurret") clementinaCurvedTurret(out, fit);
  else return false;
  return true;
}

}  // namespace lmt10
}  // namespace geo
