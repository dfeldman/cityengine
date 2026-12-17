// paris/defense2/tourVoltaire.ts — Tour Voltaire, whole file. Line-by-line; `// tourVoltaire.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_voltaire_ts {  // tourVoltaire.ts's file-local tunables
// tourVoltaire.ts:12
constexpr double HEIGHT = 84, MAST_H = 4;
// tourVoltaire.ts:13
constexpr double LOBBY_H = 6;
// tourVoltaire.ts:14
inline const char* WALL = "#cdc9bf";
inline const char* GLASS = "#5f6e7a";
inline const char* ROOF = "#8a8780";
inline const char* LOBBY = "#3a3e42";
inline const char* LOBBY_GLASS = "#2f3a42";
inline const char* PARAPET = "#bdb9af";
// tourVoltaire.ts:15
constexpr double FLOOR = 3.6, PITCH = 1.5, SOLID = 0.45, PARAPET_H = 2;
}  // namespace tour_voltaire_ts

// tourVoltaire.ts:17 — tourVoltaire: a squat chamfered block in fine pale concrete, punched windows, a mast on the roof
inline void tourVoltaire(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // tourVoltaire.ts:18
  spec.height = tour_voltaire_ts::HEIGHT;
  spec.roof = hex(tour_voltaire_ts::ROOF);
  spec.penthouse = 2;
  BaseSpec base;  // tourVoltaire.ts:19
  base.height = tour_voltaire_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(tour_voltaire_ts::LOBBY);
  base.face.glass = hex(tour_voltaire_ts::LOBBY_GLASS);
  base.face.pitch = 3;
  base.face.material = "concrete";
  spec.base = base;
  Tier t;  // tourVoltaire.ts:20
  t.to = 1;
  t.face.kind = FaceKind::punched;
  t.face.wall = hex(tour_voltaire_ts::WALL);
  t.face.glass = hex(tour_voltaire_ts::GLASS);
  t.face.floor = tour_voltaire_ts::FLOOR;
  t.face.pitch = tour_voltaire_ts::PITCH;
  t.face.solid = tour_voltaire_ts::SOLID;
  t.face.material = "concrete";
  spec.tiers = {t};
  Crown crown;  // tourVoltaire.ts:21
  crown.kind = "mast";
  crown.height = tour_voltaire_ts::MAST_H + tour_voltaire_ts::PARAPET_H;
  crown.colour = hex(tour_voltaire_ts::PARAPET);
  crown.width = 0.6;
  spec.crown = crown;
  tower(out, fit, spec);  // tourVoltaire.ts:17-22
}

}  // namespace geo
