// paris/defense2/espace21.ts — Espace 21, whole file. Line-by-line; `// espace21.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace espace21_ts {  // espace21.ts's file-local tunables
// espace21.ts:13
constexpr double HEIGHT = 40, LOBBY_H = 4.5, FLOOR = 3.3, PITCH = 2.4, SOLID = 0.5, PARAPET_H = 1;
// espace21.ts:14
inline const char* PANEL = "#e6e4de";
inline const char* WINDOW = "#5f7484";
inline const char* LOBBY = "#4f6670";
inline const char* LOBBY_WALL = "#d6d4cd";
inline const char* ROOF = "#85888a";
}  // namespace espace21_ts

// espace21.ts:16 — espace21: white punched panel block on a glazed recessed lobby, thin metal-capped parapet
inline void espace21(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // espace21.ts:16
  spec.height = espace21_ts::HEIGHT;
  spec.roof = hex(espace21_ts::ROOF);
  BaseSpec base;  // espace21.ts:16
  base.height = espace21_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(espace21_ts::LOBBY_WALL);
  base.face.glass = hex(espace21_ts::LOBBY);
  base.face.floor = espace21_ts::LOBBY_H;
  base.face.pitch = 3;
  base.face.material = "glass";
  spec.base = base;
  Tier t;  // espace21.ts:16
  t.to = 1;
  t.face.kind = FaceKind::punched;
  t.face.wall = hex(espace21_ts::PANEL);
  t.face.glass = hex(espace21_ts::WINDOW);
  t.face.floor = espace21_ts::FLOOR;
  t.face.pitch = espace21_ts::PITCH;
  t.face.solid = espace21_ts::SOLID;
  t.face.material = "granite";
  spec.tiers = {t};
  Crown crown;  // espace21.ts:16
  crown.kind = "parapet";
  crown.height = espace21_ts::PARAPET_H;
  crown.colour = hex(espace21_ts::PANEL);
  crown.material = "metal";
  spec.crown = crown;
  tower(out, fit, spec);  // espace21.ts:16
}

}  // namespace geo
