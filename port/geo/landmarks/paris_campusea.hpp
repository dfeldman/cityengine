// paris/defense2/campusea.ts — Campuséa student residence, whole file. Line-by-line; `// campusea.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace campusea_ts {  // campusea.ts's file-local tunables
// campusea.ts:13
constexpr double HEIGHT = 62.9, CROWN_H = 8;
// campusea.ts:14
constexpr double LOBBY_H = 5;
// campusea.ts:15
inline const char* WALL = "#55606a";
inline const char* GLASS = "#6f8496";
inline const char* ROOF = "#4a5157";
inline const char* LOBBY = "#2a3036";
inline const char* LOBBY_GLASS = "#33404a";
inline const char* CROWN = "#5c6873";
// campusea.ts:16
constexpr double FLOOR = 2.85, PITCH = 1.2, SOLID = 0.2, DEPTH = 0.25;
}  // namespace campusea_ts

// campusea.ts:18 — campusea: slim grey-blue glass tower with fine vertical fins and a slanted crown
inline void campusea(MeshBuilder& out, const Fit& fit) {
  Fit f = fit;  // campusea.ts:18 `{ ...fit, height: HEIGHT }`
  f.height = campusea_ts::HEIGHT;
  TowerSpec spec;  // campusea.ts:19
  spec.height = campusea_ts::HEIGHT;
  spec.roof = hex(campusea_ts::ROOF);
  BaseSpec base;  // campusea.ts:20
  base.height = campusea_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(campusea_ts::LOBBY);
  base.face.glass = hex(campusea_ts::LOBBY_GLASS);
  base.face.pitch = 2.5;
  spec.base = base;
  Tier t;  // campusea.ts:21
  t.to = 1;
  t.face.kind = FaceKind::fins;
  t.face.wall = hex(campusea_ts::WALL);
  t.face.glass = hex(campusea_ts::GLASS);
  t.face.floor = campusea_ts::FLOOR;
  t.face.pitch = campusea_ts::PITCH;
  t.face.solid = campusea_ts::SOLID;
  t.face.depth = campusea_ts::DEPTH;
  spec.tiers = {t};
  Crown crown;  // campusea.ts:22
  crown.kind = "sliced";
  crown.height = campusea_ts::CROWN_H;
  crown.colour = hex(campusea_ts::CROWN);
  spec.crown = crown;
  tower(out, f, spec);  // campusea.ts:18-23
}

}  // namespace geo
