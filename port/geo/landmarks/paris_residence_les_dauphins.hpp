// paris/defense2/residenceLesDauphins.ts — Résidence Les Dauphins, whole file. Line-by-line; `// residenceLesDauphins.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace residence_les_dauphins_ts {  // residenceLesDauphins.ts's file-local tunables
// residenceLesDauphins.ts:11
constexpr double HEIGHT = 48, LOBBY_H = 4, FLOOR = 2.95, SOLID = 0.4, PARAPET_H = 1.1;
// residenceLesDauphins.ts:12
inline const char* BALCONY = "#dcd8cc";
inline const char* WINDOW = "#4f5961";
inline const char* LOBBY = "#383d42";
inline const char* ROOF = "#8a8b88";
inline const char* PARAPET = "#cfcbc0";
}  // namespace residence_les_dauphins_ts

// residenceLesDauphins.ts:14 — residenceLesDauphins: pale precast flats with continuous balcony bands over dark glazing
inline void residenceLesDauphins(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // residenceLesDauphins.ts:15
  spec.height = residence_les_dauphins_ts::HEIGHT;
  spec.roof = hex(residence_les_dauphins_ts::ROOF);
  BaseSpec base;  // residenceLesDauphins.ts:16
  base.height = residence_les_dauphins_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(residence_les_dauphins_ts::LOBBY);
  base.face.glass = hex(residence_les_dauphins_ts::LOBBY);
  base.face.floor = residence_les_dauphins_ts::LOBBY_H;
  base.face.pitch = 4;
  spec.base = base;
  Tier t;  // residenceLesDauphins.ts:17
  t.to = 1;
  t.face.kind = FaceKind::bands;
  t.face.wall = hex(residence_les_dauphins_ts::BALCONY);
  t.face.glass = hex(residence_les_dauphins_ts::WINDOW);
  t.face.floor = residence_les_dauphins_ts::FLOOR;
  t.face.solid = residence_les_dauphins_ts::SOLID;
  t.face.depth = 0.5;
  t.face.material = "concrete";
  spec.tiers = {t};
  Crown crown;  // residenceLesDauphins.ts:18
  crown.kind = "parapet";
  crown.height = residence_les_dauphins_ts::PARAPET_H;
  crown.colour = hex(residence_les_dauphins_ts::PARAPET);
  crown.material = "concrete";
  spec.crown = crown;
  tower(out, fit, spec);  // residenceLesDauphins.ts:14-19
}

}  // namespace geo
