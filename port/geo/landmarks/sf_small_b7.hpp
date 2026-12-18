// agent sfB7: fontanaTower (tierA-6.ts:15, 2 keys) and hooperBar (mission-bay.ts:962, 2 keys). Line-by-line; signText is a documented no-op.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "signage.hpp"

namespace geo {
namespace sf_small_b7_ts {

// tierA-6.ts:15
inline void fontanaTower(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const Rgb FONTANA_WHITE{0.9, 0.89, 0.86};
  const double H = 55, LOBBY = 4.6, FLOOR = (H - 2.4 - LOBBY) / 17;
  const Rgb glass{0.3, 0.36, 0.41};
  TowerFace f1; f1.kind = FaceKind::curtain; f1.wall = Rgb{0.8, 0.79, 0.76}; f1.glass = glass; f1.pitch = 2.4; f1.material = "concrete";
  faceBand(out, ring, 0, LOBBY, f1);
  TowerFace f2; f2.kind = FaceKind::bands; f2.wall = FONTANA_WHITE; f2.glass = glass; f2.floor = FLOOR; f2.solid = 0.38; f2.material = "concrete";
  faceBand(out, ring, LOBBY, H - 2.4, f2);
  const Ring lip = offsetRing(ring, 1.5);
  const Ring railRing = offsetRing(ring, 1.42);
  TowerFace bl; bl.kind = FaceKind::blank; bl.wall = FONTANA_WHITE; bl.material = "concrete";
  TowerFace rail; rail.kind = FaceKind::blank; rail.wall = Rgb{0.95, 0.95, 0.93}; rail.material = "metal";
  for (int k = 0; k <= 17; k++) {
    const double y = LOBBY + k * FLOOR;
    faceBand(out, lip, y - 0.45, y, bl);
    capPolygon(out, lip, y, Rgb{0.82, 0.81, 0.78}, 0);
    if (k < 17) faceBand(out, railRing, y + 0.9, y + 1.08, rail);
  }
  faceBand(out, ring, H - 2.4, H, bl);
  capPolygon(out, ring, H, Rgb{0.7, 0.7, 0.68}, 0);
  const Ring plant = insetRing(ring, 6);
  TowerFace pl; pl.kind = FaceKind::blank; pl.wall = Rgb{0.84, 0.83, 0.8}; pl.material = "concrete";
  faceBand(out, plant, H, H + 3.5, pl);
  capPolygon(out, plant, H + 3.5, Rgb{0.66, 0.66, 0.64}, 0);
}

// mission-bay.ts:952
inline int endZ(const Ring& ring) {
  int best = 0;
  for (size_t i = 0; i < ring.size(); i++) if (edgeAt(ring, (int)i).L > 5 && edgeAt(ring, (int)i).nz > edgeAt(ring, best).nz) best = (int)i;
  return best;
}

// mission-bay.ts:962
inline void hooperBar(MeshBuilder& out, const Fit& fit, bool rear) {
  const double G = 6, FL = 4.5, TOP = G + 3 * FL, H = TOP + 1.2;
  const Rgb PALE{0.82, 0.81, 0.78}, BRONZE{0.29, 0.21, 0.16}, DARK{0.12, 0.14, 0.17};
  const double conc = surfaceTag("concrete");
  Ring ring = towerRing(fit);
  const int RN = (int)ring.size();
  if (!rear) {
    const int nearEnd = endZ(ring);
    const EdgeAt e = edgeAt(ring, nearEnd);
    const int ci = e.a.x > e.b.x ? nearEnd : (nearEnd + 1) % RN;
    const P2 p = ring[ci], prev = ring[(ci - 1 + RN) % RN], next = ring[(ci + 1) % RN];
    double d0 = std::hypot(p.x - prev.x, p.z - prev.z); if (d0 == 0) d0 = 1;
    double d1 = std::hypot(next.x - p.x, next.z - p.z); if (d1 == 0) d1 = 1;
    const double r = jsMin(jsMin(11, d0 / 2), d1 / 2);
    const P2 a{p.x + ((prev.x - p.x) / d0) * r, p.z + ((prev.z - p.z) / d0) * r};
    const P2 b{p.x + ((next.x - p.x) / d1) * r, p.z + ((next.z - p.z) / d1) * r};
    Ring arc;
    for (int k = 0; k <= 6; k++) {
      const double t = k / 6.0, u = 1 - t;
      arc.push_back({u * u * a.x + 2 * u * t * p.x + t * t * b.x, u * u * a.z + 2 * u * t * p.z + t * t * b.z});
    }
    Ring nr(ring.begin(), ring.begin() + ci);
    nr.insert(nr.end(), arc.begin(), arc.end());
    nr.insert(nr.end(), ring.begin() + ci + 1, ring.end());
    ring = nr;
  }
  std::vector<int> nearIdx;
  if (rear) nearIdx.push_back(endZ(ring));
  TowerFace blank; blank.kind = FaceKind::blank; blank.wall = Rgb{0.66, 0.65, 0.62}; blank.material = "concrete";
  TowerSpec spec; spec.height = H;
  BaseSpec base; base.height = G;
  base.face.kind = FaceKind::fins; base.face.wall = PALE; base.face.glass = DARK; base.face.pitch = 9; base.face.solid = 0.12; base.face.depth = 0.5; base.face.floor = G; base.face.material = "concrete";
  spec.base = base;
  Tier t; t.to = TOP;
  t.face.kind = FaceKind::punched; t.face.wall = BRONZE; t.face.glass = DARK; t.face.pitch = 3.2; t.face.solid = 0.4; t.face.floor = FL; t.face.material = "metal";
  if (!nearIdx.empty()) { FaceOverride fo; fo.edges = nearIdx; fo.face = blank; t.faceOverrides.push_back(fo); }
  spec.tiers = {t};
  spec.roof = Rgb{0.5, 0.5, 0.5};
  Crown cr; cr.kind = "parapet"; cr.height = 1.2; cr.colour = PALE; cr.material = "concrete"; spec.crown = cr;
  Fit f2 = fit; f2.ring = ring; f2.height = H;
  tower(out, f2, spec);
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (std::find(nearIdx.begin(), nearIdx.end(), (int)i) != nearIdx.end()) continue;
    auto at = [&](double u, double y, double w, double h, double d) {
      boxAlong(out, e.mid.x + e.tx * u + e.nx * (d / 2), y, e.mid.z + e.tz * u + e.nz * (d / 2), w / 2, h / 2, d / 2, e.heading, PALE, conc);
    };
    for (int k = 0; k < 3; k++) at(0, G + k * FL + 0.2, e.L + 0.3, 0.45, 0.4);
    if (e.L < 12) continue;
    const double n = jsMax(1, std::round(e.L / 22));
    for (int k = 0; k <= n; k++) at(-e.L / 2 + (k * e.L) / n, (G + TOP) / 2, 1.1, TOP - G, 0.45);
  }
  for (int i : nearIdx) {
    const EdgeAt e = edgeAt(ring, i);
    const double gx = e.mid.x + e.tx * (e.L / 2 - 4) + e.nx * 0.05, gz = e.mid.z + e.tz * (e.L / 2 - 4) + e.nz * 0.05;
    boxAlong(out, gx, (G + TOP) / 2, gz, 3, (TOP - G) / 2, 0.05, e.heading, DARK, surfaceTag("glass"));
    const double sx = e.mid.x + e.tx * (-e.L / 2 + 6) + e.nx * 0.12, sz = e.mid.z + e.tz * (-e.L / 2 + 6) + e.nz * 0.12;  // mission-bay.ts:1015
    signText(out, "Adobe", sx, TOP - 1.3, sz, 1.3, Rgb{0.86, 0.12, 0.1}, e.heading);
  }
}

inline bool has(const std::string& key) { return key == "fontanaEast" || key == "fontanaWest" || key == "hooperOffices" || key == "hooperOfficesRear"; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "fontanaEast" || key == "fontanaWest") { fontanaTower(out, fit); return true; }  // tierA-6.ts:79-80
  if (key == "hooperOffices") { hooperBar(out, fit, false); return true; }  // mission-bay.ts:1019
  if (key == "hooperOfficesRear") { hooperBar(out, fit, true); return true; }  // :1020
  return false;
}

}  // namespace sf_small_b7_ts
}  // namespace geo
