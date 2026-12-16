// paris/defense2/residenceVision80.ts — Résidence Vision 80, whole file. Line-by-line; `// residenceVision80.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace residence_vision80_ts {  // residenceVision80.ts's file-local tunables
// residenceVision80.ts:9
constexpr double HEIGHT = 44.3;
// residenceVision80.ts:10
constexpr double LOBBY_H = 4;
// residenceVision80.ts:11
inline const char* WALL = "#e9e5da";
inline const char* GLASS = "#7b8e9c";
inline const char* ROOF = "#9a9892";
inline const char* LOBBY = "#4c5257";
inline const char* PARAPET = "#dedad0";
// residenceVision80.ts:12
constexpr double FLOOR = 2.7, SOLID = 0.5, PARAPET_H = 1;
}  // namespace residence_vision80_ts

// residenceVision80.ts:14 — residenceVision80: pale slab with continuous balcony bands over recessed glazing
inline void residenceVision80(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // residenceVision80.ts:15
  spec.height = residence_vision80_ts::HEIGHT;
  spec.roof = hex(residence_vision80_ts::ROOF);
  BaseSpec base;  // residenceVision80.ts:16
  base.height = residence_vision80_ts::LOBBY_H;
  base.face.kind = FaceKind::blank;
  base.face.wall = hex(residence_vision80_ts::LOBBY);
  base.face.material = "concrete";
  spec.base = base;
  Tier t;  // residenceVision80.ts:17
  t.to = 1;
  t.face.kind = FaceKind::bands;
  t.face.wall = hex(residence_vision80_ts::WALL);
  t.face.glass = hex(residence_vision80_ts::GLASS);
  t.face.floor = residence_vision80_ts::FLOOR;
  t.face.solid = residence_vision80_ts::SOLID;
  t.face.depth = 0.4;
  t.face.material = "concrete";
  spec.tiers = {t};
  Crown crown;  // residenceVision80.ts:18
  crown.kind = "parapet";
  crown.height = residence_vision80_ts::PARAPET_H;
  crown.colour = hex(residence_vision80_ts::PARAPET);
  spec.crown = crown;
  tower(out, fit, spec);  // residenceVision80.ts:14-19
}

}  // namespace geo
