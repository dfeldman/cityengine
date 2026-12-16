// paris/defense2/residenceLouisPouey.ts — Residence Louis Pouey, whole file. Line-by-line; `// residenceLouisPouey.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace residence_louis_pouey_ts {  // residenceLouisPouey.ts's file-local tunables
// residenceLouisPouey.ts:9
constexpr double HEIGHT = 42.6, LOBBY_H = 3.6;
// residenceLouisPouey.ts:10
inline const char* WALL = "#ecebe6";
inline const char* GLASS = "#6f8292";
inline const char* ROOF = "#9a9892";
inline const char* LOBBY = "#4a4f53";
inline const char* PARAPET = "#e2e1db";
// residenceLouisPouey.ts:11
constexpr double FLOOR = 2.45, PITCH = 2.6, SOLID = 0.45, PARAPET_H = 0.9;
}  // namespace residence_louis_pouey_ts

// residenceLouisPouey.ts:13 — residenceLouisPouey: punched rendered slab on a dark recessed lobby, flat parapet roof
inline void residenceLouisPouey(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // residenceLouisPouey.ts:14
  spec.height = residence_louis_pouey_ts::HEIGHT;
  spec.roof = hex(residence_louis_pouey_ts::ROOF);
  BaseSpec base;  // residenceLouisPouey.ts:15
  base.height = residence_louis_pouey_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(residence_louis_pouey_ts::LOBBY);
  base.face.glass = hex(residence_louis_pouey_ts::GLASS);
  base.face.floor = residence_louis_pouey_ts::LOBBY_H;
  base.face.pitch = 3;
  base.face.material = "concrete";
  spec.base = base;
  Tier t;  // residenceLouisPouey.ts:16
  t.to = 1;
  t.face.kind = FaceKind::punched;
  t.face.wall = hex(residence_louis_pouey_ts::WALL);
  t.face.glass = hex(residence_louis_pouey_ts::GLASS);
  t.face.floor = residence_louis_pouey_ts::FLOOR;
  t.face.pitch = residence_louis_pouey_ts::PITCH;
  t.face.solid = residence_louis_pouey_ts::SOLID;
  t.face.material = "concrete";
  spec.tiers = {t};
  Crown crown;  // residenceLouisPouey.ts:17
  crown.kind = "parapet";
  crown.height = residence_louis_pouey_ts::PARAPET_H;
  crown.colour = hex(residence_louis_pouey_ts::PARAPET);
  spec.crown = crown;
  tower(out, fit, spec);  // residenceLouisPouey.ts:13-18
}

}  // namespace geo
