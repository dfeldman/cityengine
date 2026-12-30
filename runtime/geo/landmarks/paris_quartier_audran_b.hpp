// paris/defense2/quartierAudranB.ts — Quartier Audran B, whole file. Line-by-line; `// quartierAudranB.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace quartier_audran_b_ts {  // quartierAudranB.ts's file-local tunables
// quartierAudranB.ts:11
constexpr double HEIGHT = 44.5;
// quartierAudranB.ts:12
inline const char* WALL = "#ecebe6";
inline const char* WINDOW = "#4d555c";
inline const char* LOBBY = "#5a5b5c";
inline const char* ROOF = "#8e8d89";
// quartierAudranB.ts:13
constexpr double FLOOR = 2.6, PITCH = 2.7, SOLID = 0.48, LOBBY_H = 4;
}  // namespace quartier_audran_b_ts

// quartierAudranB.ts:15 — quartierAudranB: white punched square block on a dark glazed lobby, parapet crown
inline void quartierAudranB(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // quartierAudranB.ts:15
  spec.height = quartier_audran_b_ts::HEIGHT;
  spec.roof = hex(quartier_audran_b_ts::ROOF);
  BaseSpec base;  // quartierAudranB.ts:15
  base.height = quartier_audran_b_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(quartier_audran_b_ts::LOBBY);
  base.face.glass = hex("#3e4548");
  base.face.floor = quartier_audran_b_ts::LOBBY_H;
  base.face.pitch = 3;
  spec.base = base;
  Tier t;  // quartierAudranB.ts:15
  t.to = 1;
  t.face.kind = FaceKind::punched;
  t.face.wall = hex(quartier_audran_b_ts::WALL);
  t.face.glass = hex(quartier_audran_b_ts::WINDOW);
  t.face.floor = quartier_audran_b_ts::FLOOR;
  t.face.pitch = quartier_audran_b_ts::PITCH;
  t.face.solid = quartier_audran_b_ts::SOLID;
  t.face.material = "concrete";
  spec.tiers = {t};
  Crown crown;  // quartierAudranB.ts:15
  crown.kind = "parapet";
  crown.height = 1.2;
  crown.colour = hex(quartier_audran_b_ts::WALL);
  spec.crown = crown;
  tower(out, fit, spec);  // quartierAudranB.ts:15
}

}  // namespace geo
