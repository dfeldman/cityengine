// paris/defense2/lesGemeaux.ts — Les Gémeaux, whole file. Line-by-line; `// lesGemeaux.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace les_gemeaux_ts {  // lesGemeaux.ts's file-local tunables
// lesGemeaux.ts:13
constexpr double HEIGHT = 63.7;
// lesGemeaux.ts:14
constexpr double LOBBY_H = 4.5;
// lesGemeaux.ts:15
inline const char* WALL = "#cfc8b8";
inline const char* GLASS = "#7d93a3";
inline const char* ROOF = "#7a7770";
inline const char* LOBBY = "#33373b";
inline const char* LOBBY_GLASS = "#2d363d";
inline const char* PARAPET = "#b3ad9f";
// lesGemeaux.ts:16
constexpr double FLOOR = 2.85, SOLID = 0.45, PARAPET_H = 1.8;
}  // namespace les_gemeaux_ts

// lesGemeaux.ts:18 — lesGemeaux: a banded concrete tower on a dark curtain lobby, with a parapet
inline void lesGemeaux(MeshBuilder& out, const Fit& fit) {
  Fit f = fit;  // lesGemeaux.ts:18 `{ ...fit, height: HEIGHT }`
  f.height = les_gemeaux_ts::HEIGHT;
  TowerSpec spec;  // lesGemeaux.ts:19
  spec.height = les_gemeaux_ts::HEIGHT;
  spec.roof = hex(les_gemeaux_ts::ROOF);
  spec.penthouse = 2;
  BaseSpec base;  // lesGemeaux.ts:20
  base.height = les_gemeaux_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(les_gemeaux_ts::LOBBY);
  base.face.glass = hex(les_gemeaux_ts::LOBBY_GLASS);
  base.face.pitch = 3;
  base.face.material = "concrete";
  spec.base = base;
  Tier t;  // lesGemeaux.ts:21
  t.to = 1;
  t.face.kind = FaceKind::bands;
  t.face.wall = hex(les_gemeaux_ts::WALL);
  t.face.glass = hex(les_gemeaux_ts::GLASS);
  t.face.floor = les_gemeaux_ts::FLOOR;
  t.face.solid = les_gemeaux_ts::SOLID;
  t.face.material = "concrete";
  spec.tiers = {t};
  Crown crown;  // lesGemeaux.ts:22
  crown.kind = "parapet";
  crown.height = les_gemeaux_ts::PARAPET_H;
  crown.colour = hex(les_gemeaux_ts::PARAPET);
  spec.crown = crown;
  tower(out, f, spec);  // lesGemeaux.ts:18-23
}

}  // namespace geo
