// paris/defense2/hotelRenaissance.ts — Hôtel Renaissance, whole file. Line-by-line; `// hotelRenaissance.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace hotel_renaissance_ts {  // hotelRenaissance.ts's file-local tunables
// hotelRenaissance.ts:9
constexpr double HEIGHT = 40.7;
// hotelRenaissance.ts:10
constexpr double LOBBY_H = 5.5;
// hotelRenaissance.ts:11
inline const char* STONE = "#d8ccb4";
inline const char* GLASS = "#5d7f9e";
inline const char* ROOF = "#77746e";
inline const char* LOBBY = "#2f383f";
inline const char* LOBBY_WALL = "#5b5650";
inline const char* CANOPY = "#3a3a3a";
// hotelRenaissance.ts:12
constexpr double FLOOR = 3.5, PITCH = 6.5, SOLID = 0.38, DEPTH = 0.45, PARAPET_H = 1;
}  // namespace hotel_renaissance_ts

// hotelRenaissance.ts:14 — hotelRenaissance: stone-faced fins over a glazed lobby with a canopy, parapet crown
inline void hotelRenaissance(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // hotelRenaissance.ts:15
  spec.height = hotel_renaissance_ts::HEIGHT;
  spec.roof = hex(hotel_renaissance_ts::ROOF);
  BaseSpec base;  // hotelRenaissance.ts:16
  base.height = hotel_renaissance_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(hotel_renaissance_ts::LOBBY_WALL);
  base.face.glass = hex(hotel_renaissance_ts::LOBBY);
  base.face.floor = hotel_renaissance_ts::LOBBY_H;
  base.face.pitch = 3;
  base.face.material = "glass";
  BaseSpec::Canopy canopy;  // hotelRenaissance.ts:16 — canopy: { depth: 2.5, colour: CANOPY }
  canopy.depth = 2.5;
  canopy.colour = hex(hotel_renaissance_ts::CANOPY);
  base.canopy = canopy;
  spec.base = base;
  Tier t;  // hotelRenaissance.ts:17
  t.to = 1;
  t.face.kind = FaceKind::fins;
  t.face.wall = hex(hotel_renaissance_ts::STONE);
  t.face.glass = hex(hotel_renaissance_ts::GLASS);
  t.face.floor = hotel_renaissance_ts::FLOOR;
  t.face.pitch = hotel_renaissance_ts::PITCH;
  t.face.solid = hotel_renaissance_ts::SOLID;
  t.face.depth = hotel_renaissance_ts::DEPTH;
  t.face.continuous = true;
  t.face.material = "concrete";
  spec.tiers = {t};
  Crown crown;  // hotelRenaissance.ts:18
  crown.kind = "parapet";
  crown.height = hotel_renaissance_ts::PARAPET_H;
  crown.colour = hex(hotel_renaissance_ts::STONE);
  spec.crown = crown;
  tower(out, fit, spec);  // hotelRenaissance.ts:14-19
}

}  // namespace geo
