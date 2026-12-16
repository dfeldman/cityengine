// paris/defense2/kupkaAB.ts — Kupka A & B, whole file. Line-by-line; `// kupkaAB.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace kupka_ab_ts {  // kupkaAB.ts's file-local tunables
// kupkaAB.ts:11
constexpr double HEIGHT = 70, LOBBY_H = 5, FLOOR = 3.6, PITCH = 2.7, SOLID = 0.42, PARAPET_H = 1.4;
// kupkaAB.ts:12
inline const char* FRAME = "#eceeec";
inline const char* GLASS = "#6f8492";
inline const char* LOBBY = "#46555e";
inline const char* LOBBY_WALL = "#c9cdcd";
inline const char* ROOF = "#8b8f91";
inline const char* PARAPET = "#e4e6e4";
}  // namespace kupka_ab_ts

// kupkaAB.ts:14 — kupkaAB: white-framed punched offices on a glazed lobby, flat parapet
inline void kupkaAB(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;
  spec.height = kupka_ab_ts::HEIGHT;
  spec.roof = hex(kupka_ab_ts::ROOF);
  BaseSpec base;
  base.height = kupka_ab_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(kupka_ab_ts::LOBBY_WALL);
  base.face.glass = hex(kupka_ab_ts::LOBBY);
  base.face.floor = kupka_ab_ts::LOBBY_H;
  base.face.pitch = 3;
  base.face.material = "glass";
  spec.base = base;
  Tier t;
  t.to = 1;
  t.face.kind = FaceKind::punched;
  t.face.wall = hex(kupka_ab_ts::FRAME);
  t.face.glass = hex(kupka_ab_ts::GLASS);
  t.face.floor = kupka_ab_ts::FLOOR;
  t.face.pitch = kupka_ab_ts::PITCH;
  t.face.solid = kupka_ab_ts::SOLID;
  t.face.material = "panel";
  spec.tiers = {t};
  Crown crown;
  crown.kind = "parapet";
  crown.height = kupka_ab_ts::PARAPET_H;
  crown.colour = hex(kupka_ab_ts::PARAPET);
  crown.material = "panel";
  spec.crown = crown;
  tower(out, fit, spec);
}

}  // namespace geo
