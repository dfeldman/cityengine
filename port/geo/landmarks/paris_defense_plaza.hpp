// paris/defense2/defensePlaza.ts — Défense Plaza, whole file. Line-by-line; `// defensePlaza.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace defense_plaza_ts {  // defensePlaza.ts's file-local tunables
// defensePlaza.ts:11
constexpr double HEIGHT = 50, LOBBY_H = 6, FLOOR = 3.8, PITCH = 1.5, SOLID = 0.28, PARAPET_H = 1.5;
// defensePlaza.ts:12
inline const char* BAND = "#c9ced2";
inline const char* GLASS = "#7f98ab";
inline const char* LOBBY = "#4a5c68";
inline const char* LOBBY_WALL = "#9aa3a8";
inline const char* ROOF = "#80878b";
inline const char* PARAPET = "#bfc5c9";
}  // namespace defense_plaza_ts

// defensePlaza.ts:14 — defensePlaza: curved glass office block with a glazed lobby and a parapet
inline void defensePlaza(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;
  spec.height = defense_plaza_ts::HEIGHT;
  spec.roof = hex(defense_plaza_ts::ROOF);
  BaseSpec base;  // defensePlaza.ts:16
  base.height = defense_plaza_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(defense_plaza_ts::LOBBY_WALL);
  base.face.glass = hex(defense_plaza_ts::LOBBY);
  base.face.floor = defense_plaza_ts::LOBBY_H;
  base.face.pitch = 3;
  base.face.material = "glass";
  spec.base = base;
  Tier t;  // defensePlaza.ts:17
  t.to = 1;
  t.face.kind = FaceKind::curtain;
  t.face.wall = hex(defense_plaza_ts::BAND);
  t.face.glass = hex(defense_plaza_ts::GLASS);
  t.face.floor = defense_plaza_ts::FLOOR;
  t.face.pitch = defense_plaza_ts::PITCH;
  t.face.solid = defense_plaza_ts::SOLID;
  t.face.material = "glass";
  spec.tiers = {t};
  Crown crown;  // defensePlaza.ts:18
  crown.kind = "parapet";
  crown.height = defense_plaza_ts::PARAPET_H;
  crown.colour = hex(defense_plaza_ts::PARAPET);
  crown.material = "metal";
  spec.crown = crown;
  tower(out, fit, spec);
}

}  // namespace geo
