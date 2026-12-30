// paris/defense2/residenceMarechalLeclerc.ts — Résidence Maréchal Leclerc, whole file. Line-by-line; `// residenceMarechalLeclerc.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace residence_marechal_leclerc_ts {  // residenceMarechalLeclerc.ts's file-local tunables
// residenceMarechalLeclerc.ts:11
constexpr double HEIGHT = 55, LOBBY_H = 4, FLOOR = 3, SOLID = 0.45, PARAPET_H = 1.2;
// residenceMarechalLeclerc.ts:12
inline const char* BALCONY = "#e4e1d8";
inline const char* WINDOW = "#56616a";
inline const char* LOBBY = "#3a4045";
inline const char* ROOF = "#8d8f8e";
inline const char* PARAPET = "#d8d5cc";
}  // namespace residence_marechal_leclerc_ts

// residenceMarechalLeclerc.ts:14 — residenceMarechalLeclerc: pale precast flats with continuous balcony bands over dark glazing
inline void residenceMarechalLeclerc(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // residenceMarechalLeclerc.ts:15
  spec.height = residence_marechal_leclerc_ts::HEIGHT;
  spec.roof = hex(residence_marechal_leclerc_ts::ROOF);
  BaseSpec base;  // residenceMarechalLeclerc.ts:16
  base.height = residence_marechal_leclerc_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(residence_marechal_leclerc_ts::LOBBY);
  base.face.glass = hex(residence_marechal_leclerc_ts::LOBBY);
  base.face.floor = residence_marechal_leclerc_ts::LOBBY_H;
  base.face.pitch = 4;
  spec.base = base;
  Tier t;  // residenceMarechalLeclerc.ts:17
  t.to = 1;
  t.face.kind = FaceKind::bands;
  t.face.wall = hex(residence_marechal_leclerc_ts::BALCONY);
  t.face.glass = hex(residence_marechal_leclerc_ts::WINDOW);
  t.face.floor = residence_marechal_leclerc_ts::FLOOR;
  t.face.solid = residence_marechal_leclerc_ts::SOLID;
  t.face.depth = 0.6;
  t.face.material = "concrete";
  spec.tiers = {t};
  Crown crown;  // residenceMarechalLeclerc.ts:18
  crown.kind = "parapet";
  crown.height = residence_marechal_leclerc_ts::PARAPET_H;
  crown.colour = hex(residence_marechal_leclerc_ts::PARAPET);
  crown.material = "concrete";
  spec.crown = crown;
  tower(out, fit, spec);  // residenceMarechalLeclerc.ts:14-19
}

}  // namespace geo
