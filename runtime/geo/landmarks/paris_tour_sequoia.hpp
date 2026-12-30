// paris/defense2/tourSequoia.ts — Tour Séquoia, whole file. Line-by-line; `// tourSequoia.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_sequoia_ts {  // tourSequoia.ts's file-local tunables
// tourSequoia.ts:12
constexpr double HEIGHT = 119;
// tourSequoia.ts:13
constexpr double LOBBY_H = 8;
// tourSequoia.ts:14
inline const char* MULLION = "#c4ccd2";
inline const char* GLASS = "#8ea6b8";
inline const char* ROOF = "#7d858b";
inline const char* LOBBY = "#4a5c68";
inline const char* LOBBY_WALL = "#9aa3a9";
inline const char* SAIL = "#9fb3c2";
// tourSequoia.ts:15
constexpr double FLOOR = 3.6, PITCH = 1.35, SAIL_H = 10;
}  // namespace tour_sequoia_ts

// tourSequoia.ts:17 — tourSequoia: a glass office shaft whose top is cut on a slant (sliced crown)
inline void tourSequoia(MeshBuilder& out, const Fit& fit) {
  Fit f = fit;  // tourSequoia.ts:17 `{ ...fit, height: HEIGHT - SAIL_H / 2 }`
  f.height = tour_sequoia_ts::HEIGHT - tour_sequoia_ts::SAIL_H / 2;
  TowerSpec spec;  // tourSequoia.ts:18
  spec.height = tour_sequoia_ts::HEIGHT - tour_sequoia_ts::SAIL_H / 2;
  spec.roof = hex(tour_sequoia_ts::ROOF);
  BaseSpec base;  // tourSequoia.ts:19
  base.height = tour_sequoia_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(tour_sequoia_ts::LOBBY_WALL);
  base.face.glass = hex(tour_sequoia_ts::LOBBY);
  base.face.floor = tour_sequoia_ts::LOBBY_H;
  base.face.pitch = 3;
  base.face.material = "glass";
  spec.base = base;
  Tier t;  // tourSequoia.ts:20
  t.to = 1;
  t.face.kind = FaceKind::curtain;
  t.face.wall = hex(tour_sequoia_ts::MULLION);
  t.face.glass = hex(tour_sequoia_ts::GLASS);
  t.face.floor = tour_sequoia_ts::FLOOR;
  t.face.pitch = tour_sequoia_ts::PITCH;
  t.face.material = "glass";
  spec.tiers = {t};
  Crown crown;  // tourSequoia.ts:21
  crown.kind = "sliced";
  crown.height = tour_sequoia_ts::SAIL_H;
  crown.colour = hex(tour_sequoia_ts::SAIL);
  crown.material = "glass";
  spec.crown = crown;
  tower(out, f, spec);  // tourSequoia.ts:17-23
}

}  // namespace geo
