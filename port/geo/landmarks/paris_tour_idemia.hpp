// paris/defense2/tourIdemia.ts — Tour Idémia, whole file. Line-by-line; `// tourIdemia.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_idemia_ts {  // tourIdemia.ts's file-local tunables
// tourIdemia.ts:9
constexpr double HEIGHT = 45.6;
// tourIdemia.ts:10
constexpr double LOBBY_H = 5;
// tourIdemia.ts:11
inline const char* MULLION = "#c3cbd1";
inline const char* GLASS = "#8aa3b8";
inline const char* ROOF = "#7d8286";
inline const char* LOBBY = "#3d4b55";
inline const char* LOBBY_WALL = "#6f7a82";
inline const char* PARAPET = "#a9b5be";
// tourIdemia.ts:12
constexpr double FLOOR = 3.3, PITCH = 1.5, PARAPET_H = 1.5;
}  // namespace tour_idemia_ts

// tourIdemia.ts:14 — tourIdemia: a mullioned curtain-wall tower on a glazed lobby, glass-coloured parapet
inline void tourIdemia(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // tourIdemia.ts:15
  spec.height = tour_idemia_ts::HEIGHT;
  spec.roof = hex(tour_idemia_ts::ROOF);
  BaseSpec base;  // tourIdemia.ts:16
  base.height = tour_idemia_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(tour_idemia_ts::LOBBY_WALL);
  base.face.glass = hex(tour_idemia_ts::LOBBY);
  base.face.floor = tour_idemia_ts::LOBBY_H;
  base.face.pitch = 3;
  base.face.material = "glass";
  spec.base = base;
  Tier t;  // tourIdemia.ts:17
  t.to = 1;
  t.face.kind = FaceKind::curtain;
  t.face.wall = hex(tour_idemia_ts::MULLION);
  t.face.glass = hex(tour_idemia_ts::GLASS);
  t.face.floor = tour_idemia_ts::FLOOR;
  t.face.pitch = tour_idemia_ts::PITCH;
  t.face.material = "glass";
  spec.tiers = {t};
  Crown crown;  // tourIdemia.ts:18
  crown.kind = "parapet";
  crown.height = tour_idemia_ts::PARAPET_H;
  crown.colour = hex(tour_idemia_ts::PARAPET);
  crown.material = "glass";
  spec.crown = crown;
  tower(out, fit, spec);  // tourIdemia.ts:14-19
}

}  // namespace geo
