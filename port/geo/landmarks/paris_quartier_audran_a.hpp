// paris/defense2/quartierAudranA.ts — Quartier Audran A, whole file. Line-by-line; `// quartierAudranA.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace quartier_audran_a_ts {  // quartierAudranA.ts's file-local tunables
// quartierAudranA.ts:11
constexpr double HEIGHT = 44.4;
// quartierAudranA.ts:12
inline const char* WALL = "#ecebe6";
inline const char* WINDOW = "#4d555c";
inline const char* LOBBY = "#5a5b5c";
inline const char* ROOF = "#8e8d89";
// quartierAudranA.ts:13
constexpr double FLOOR = 2.6, PITCH = 2.7, SOLID = 0.48, LOBBY_H = 4;
}  // namespace quartier_audran_a_ts

// quartierAudranA.ts:15 — quartierAudranA: white punched square block on a dark glazed lobby, parapet crown
inline void quartierAudranA(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // quartierAudranA.ts:15
  spec.height = quartier_audran_a_ts::HEIGHT;
  spec.roof = hex(quartier_audran_a_ts::ROOF);
  BaseSpec base;  // quartierAudranA.ts:15
  base.height = quartier_audran_a_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(quartier_audran_a_ts::LOBBY);
  base.face.glass = hex("#3e4548");
  base.face.floor = quartier_audran_a_ts::LOBBY_H;
  base.face.pitch = 3;
  spec.base = base;
  Tier t;  // quartierAudranA.ts:15
  t.to = 1;
  t.face.kind = FaceKind::punched;
  t.face.wall = hex(quartier_audran_a_ts::WALL);
  t.face.glass = hex(quartier_audran_a_ts::WINDOW);
  t.face.floor = quartier_audran_a_ts::FLOOR;
  t.face.pitch = quartier_audran_a_ts::PITCH;
  t.face.solid = quartier_audran_a_ts::SOLID;
  t.face.material = "concrete";
  spec.tiers = {t};
  Crown crown;  // quartierAudranA.ts:15
  crown.kind = "parapet";
  crown.height = 1.2;
  crown.colour = hex(quartier_audran_a_ts::WALL);
  spec.crown = crown;
  tower(out, fit, spec);  // quartierAudranA.ts:15
}

}  // namespace geo
