// paris/defense2/tourEmblem.ts — Tour Emblem, whole file. Line-by-line; `// tourEmblem.ts:N` tags.
#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include "jsnum.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_emblem_ts {  // tourEmblem.ts's file-local tunables
// tourEmblem.ts:12
constexpr double HEIGHT = 97.6;
// tourEmblem.ts:13
constexpr double LOBBY_H = 6;
// tourEmblem.ts:14
inline const char* GLASS = "#55697f";
inline const char* MULLION = "#aab4bb";
inline const char* FIN = "#e6e8e8";
inline const char* FIN_GLASS = "#485c72";
inline const char* ROOF = "#7a8084";
inline const char* LOBBY = "#3a4a55";
// tourEmblem.ts:15
constexpr double FLOOR = 3.6, PITCH = 1.5, FIN_PITCH = 1.6, FIN_DEPTH = 0.45, FIN_SOLID = 0.22, PARAPET_H = 2.5;
// tourEmblem.ts:17
constexpr double NARROW = 0.75;
}  // namespace tour_emblem_ts

// tourEmblem.ts:19 — tourEmblem: a glass tower whose narrow edges carry white fins (faceOverrides on the narrow edges)
inline void tourEmblem(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);  // tourEmblem.ts:20
  std::vector<double> len;  // tourEmblem.ts:21 ring.map(edge length)
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    len.push_back(jsHypot({b.x - a.x, b.z - a.z}));
  }
  double max = -std::numeric_limits<double>::infinity();  // tourEmblem.ts:22 Math.max(...len)
  for (double l : len) max = std::max(max, l);
  std::vector<int> narrow;  // tourEmblem.ts:23 (l < NARROW * max && l > 4 ? i : -1).filter(i >= 0)
  for (size_t i = 0; i < len.size(); i++) {
    const double l = len[i];
    if (l < tour_emblem_ts::NARROW * max && l > 4) narrow.push_back(static_cast<int>(i));
  }
  TowerFace fins;  // tourEmblem.ts:24
  fins.kind = FaceKind::fins;
  fins.wall = hex(tour_emblem_ts::FIN);
  fins.glass = hex(tour_emblem_ts::FIN_GLASS);
  fins.floor = tour_emblem_ts::FLOOR;
  fins.pitch = tour_emblem_ts::FIN_PITCH;
  fins.depth = tour_emblem_ts::FIN_DEPTH;
  fins.solid = tour_emblem_ts::FIN_SOLID;
  fins.continuous = true;
  fins.material = "metal";
  TowerSpec spec;  // tourEmblem.ts:25
  spec.height = tour_emblem_ts::HEIGHT;
  spec.roof = hex(tour_emblem_ts::ROOF);
  BaseSpec base;  // tourEmblem.ts:27
  base.height = tour_emblem_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(tour_emblem_ts::MULLION);
  base.face.glass = hex(tour_emblem_ts::LOBBY);
  base.face.floor = tour_emblem_ts::LOBBY_H;
  base.face.pitch = 3;
  base.face.material = "glass";
  spec.base = base;
  Tier t;  // tourEmblem.ts:28
  t.to = 1;
  t.face.kind = FaceKind::curtain;
  t.face.wall = hex(tour_emblem_ts::MULLION);
  t.face.glass = hex(tour_emblem_ts::GLASS);
  t.face.floor = tour_emblem_ts::FLOOR;
  t.face.pitch = tour_emblem_ts::PITCH;
  t.face.material = "glass";
  if (!narrow.empty()) t.faceOverrides = {FaceOverride{narrow, fins}};
  spec.tiers = {t};
  Crown crown;  // tourEmblem.ts:30
  crown.kind = "parapet";
  crown.height = tour_emblem_ts::PARAPET_H;
  crown.colour = hex(tour_emblem_ts::FIN);
  crown.material = "metal";
  spec.crown = crown;
  tower(out, fit, spec);  // tourEmblem.ts:19-29
}

}  // namespace geo
