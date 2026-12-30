// paris/defense2/tourPascalB.ts — Tour Pascal B, whole file. Line-by-line; `// tourPascalB.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_pascal_b_ts {  // tourPascalB.ts's file-local tunables
// tourPascalB.ts:9
constexpr double HEIGHT = 88.1, LOBBY_H = 7;
// tourPascalB.ts:10
inline const char* FRAME = "#b9c0c4";
inline const char* GLASS = "#6c8494";
inline const char* ROOF = "#8e908e";
inline const char* LOBBY = "#5c666c";
inline const char* PARAPET = "#d0d2d0";
// tourPascalB.ts:11
constexpr double FLOOR = 3.3, PITCH = 2.7, SOLID = 0.22, RELIEF = 0.4, CROWN_H = 2.5;
}  // namespace tour_pascal_b_ts

// tourPascalB.ts:13 — tourPascalB: punched frame tower on a glazed lobby, glass-coloured parapet
inline void tourPascalB(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // tourPascalB.ts:14
  spec.height = tour_pascal_b_ts::HEIGHT;
  spec.roof = hex(tour_pascal_b_ts::ROOF);
  BaseSpec base;  // tourPascalB.ts:15
  base.height = tour_pascal_b_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(tour_pascal_b_ts::FRAME);
  base.face.glass = hex(tour_pascal_b_ts::LOBBY);
  base.face.floor = tour_pascal_b_ts::LOBBY_H;
  base.face.pitch = 3;
  base.face.material = "glass";
  spec.base = base;
  Tier t;  // tourPascalB.ts:16
  t.to = 1;
  t.face.kind = FaceKind::punched;
  t.face.wall = hex(tour_pascal_b_ts::FRAME);
  t.face.glass = hex(tour_pascal_b_ts::GLASS);
  t.face.floor = tour_pascal_b_ts::FLOOR;
  t.face.pitch = tour_pascal_b_ts::PITCH;
  t.face.solid = tour_pascal_b_ts::SOLID;
  t.face.depth = tour_pascal_b_ts::RELIEF;
  t.face.material = "metal";
  spec.tiers = {t};
  Crown crown;  // tourPascalB.ts:17
  crown.kind = "parapet";
  crown.height = tour_pascal_b_ts::CROWN_H;
  crown.colour = hex(tour_pascal_b_ts::PARAPET);
  crown.material = "glass";
  spec.crown = crown;
  tower(out, fit, spec);  // tourPascalB.ts:13-18
}

}  // namespace geo
