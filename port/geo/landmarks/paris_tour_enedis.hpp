// paris/defense2/tourEnedis.ts — Tour Enedis (Tour Blanche), whole file. Line-by-line; `// tourEnedis.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_enedis_ts {  // tourEnedis.ts's file-local tunables
// tourEnedis.ts:10
constexpr double HEIGHT = 92, LOBBY_H = 7;
// tourEnedis.ts:11
inline const char* BLADE = "#eceae4";
inline const char* GLASS = "#7f8f9a";
inline const char* ROOF = "#8c8d8b";
inline const char* LOBBY = "#56636c";
inline const char* PARAPET = "#e6e4de";
// tourEnedis.ts:12
constexpr double FLOOR = 3.4, PITCH = 1.5, SOLID = 0.5, BLADE_DEPTH = 0.2, CROWN_H = 1.5;
}  // namespace tour_enedis_ts

// tourEnedis.ts:14 — tourEnedis: white blade tower, plain grid of small punched windows, glazed lobby, parapet
inline void tourEnedis(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;
  spec.height = tour_enedis_ts::HEIGHT;
  spec.roof = hex(tour_enedis_ts::ROOF);
  BaseSpec base;  // tourEnedis.ts:16
  base.height = tour_enedis_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(tour_enedis_ts::BLADE);
  base.face.glass = hex(tour_enedis_ts::LOBBY);
  base.face.floor = tour_enedis_ts::LOBBY_H;
  base.face.pitch = 3.4;
  base.face.material = "glass";
  spec.base = base;
  Tier t;  // tourEnedis.ts:17
  t.to = 1;
  t.face.kind = FaceKind::punched;
  t.face.wall = hex(tour_enedis_ts::BLADE);
  t.face.glass = hex(tour_enedis_ts::GLASS);
  t.face.floor = tour_enedis_ts::FLOOR;
  t.face.pitch = tour_enedis_ts::PITCH;
  t.face.solid = tour_enedis_ts::SOLID;
  t.face.depth = tour_enedis_ts::BLADE_DEPTH;
  t.face.material = "concrete";
  spec.tiers = {t};
  Crown crown;  // tourEnedis.ts:18
  crown.kind = "parapet";
  crown.height = tour_enedis_ts::CROWN_H;
  crown.colour = hex(tour_enedis_ts::PARAPET);
  crown.material = "metal";
  spec.crown = crown;
  tower(out, fit, spec);  // tourEnedis.ts:14-19
}

}  // namespace geo
