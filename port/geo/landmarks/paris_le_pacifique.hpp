// paris/defense2/lePacifique.ts — Le Pacifique, whole file. Line-by-line; `// lePacifique.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace le_pacifique_ts {  // lePacifique.ts's file-local tunables
// lePacifique.ts:9
constexpr double HEIGHT = 44, LOBBY_H = 4.5, FLOOR = 2.85, SLAB_SHARE = 0.36, PARAPET_H = 1;
// lePacifique.ts:10
inline const char* SLAB = "#ebe5d8";
inline const char* WINDOW = "#5e676e";
inline const char* LOBBY = "#3a4248";
inline const char* LOBBY_WALL = "#c9c1b2";
inline const char* ROOF = "#78756f";
}  // namespace le_pacifique_ts

// lePacifique.ts:12 — lePacifique: slab-banded tower over a glazed lobby with a canopy, parapet crown
inline void lePacifique(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // lePacifique.ts:13
  spec.height = le_pacifique_ts::HEIGHT;
  spec.roof = hex(le_pacifique_ts::ROOF);
  BaseSpec base;  // lePacifique.ts:14
  base.height = le_pacifique_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(le_pacifique_ts::LOBBY_WALL);
  base.face.glass = hex(le_pacifique_ts::LOBBY);
  base.face.floor = le_pacifique_ts::LOBBY_H;
  base.face.pitch = 4;
  base.face.material = "glass";
  BaseSpec::Canopy canopy;  // lePacifique.ts:14 — canopy: { depth: 1.2, colour: SLAB }
  canopy.depth = 1.2;
  canopy.colour = hex(le_pacifique_ts::SLAB);
  base.canopy = canopy;
  spec.base = base;
  Tier t;  // lePacifique.ts:15
  t.to = 1;
  t.face.kind = FaceKind::bands;
  t.face.wall = hex(le_pacifique_ts::SLAB);
  t.face.glass = hex(le_pacifique_ts::WINDOW);
  t.face.floor = le_pacifique_ts::FLOOR;
  t.face.solid = le_pacifique_ts::SLAB_SHARE;
  t.face.material = "stucco";
  spec.tiers = {t};
  Crown crown;  // lePacifique.ts:16
  crown.kind = "parapet";
  crown.height = le_pacifique_ts::PARAPET_H;
  crown.colour = hex(le_pacifique_ts::SLAB);
  spec.crown = crown;
  tower(out, fit, spec);  // lePacifique.ts:12-17
}

}  // namespace geo
