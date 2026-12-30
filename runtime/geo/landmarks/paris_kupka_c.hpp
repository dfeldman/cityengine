// paris/defense2/kupkaC.ts — Kupka C, whole file. Line-by-line; `// kupkaC.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace kupka_c_ts {  // kupkaC.ts's file-local tunables
// kupkaC.ts:11
constexpr double HEIGHT = 36, LOBBY_H = 4.5, FLOOR = 3.5, PITCH = 1.6, SOLID = 0.35, PARAPET_H = 1.2;
// kupkaC.ts:12
inline const char* BAND = "#e2e3df";
inline const char* GLASS = "#8aa0ae";
inline const char* LOBBY = "#4d5d67";
inline const char* LOBBY_WALL = "#b8bcbc";
inline const char* ROOF = "#8a8e90";
inline const char* PARAPET = "#dcddd9";
}  // namespace kupka_c_ts

// kupkaC.ts:14 — kupkaC: rounded pale glass block banded by floor spandrels, flat parapet
inline void kupkaC(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;
  spec.height = kupka_c_ts::HEIGHT;
  spec.roof = hex(kupka_c_ts::ROOF);
  BaseSpec base;
  base.height = kupka_c_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(kupka_c_ts::LOBBY_WALL);
  base.face.glass = hex(kupka_c_ts::LOBBY);
  base.face.floor = kupka_c_ts::LOBBY_H;
  base.face.pitch = 3;
  base.face.material = "glass";
  spec.base = base;
  Tier t;
  t.to = 1;
  t.face.kind = FaceKind::curtain;
  t.face.wall = hex(kupka_c_ts::BAND);
  t.face.glass = hex(kupka_c_ts::GLASS);
  t.face.floor = kupka_c_ts::FLOOR;
  t.face.pitch = kupka_c_ts::PITCH;
  t.face.solid = kupka_c_ts::SOLID;
  t.face.material = "glass";
  spec.tiers = {t};
  Crown crown;
  crown.kind = "parapet";
  crown.height = kupka_c_ts::PARAPET_H;
  crown.colour = hex(kupka_c_ts::PARAPET);
  crown.material = "metal";
  spec.crown = crown;
  tower(out, fit, spec);
}

}  // namespace geo
