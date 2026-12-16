// paris/defense2/leColisee.ts — Le Colisee, whole file. Line-by-line; `// leColisee.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace le_colisee_ts {  // leColisee.ts's file-local tunables
// leColisee.ts:8
constexpr double HEIGHT = 40;
constexpr double BASE_H = 7;
// leColisee.ts:9
inline const char* WALL = "#ddd3bf";
inline const char* GLASS = "#7b93a6";
inline const char* ROOF = "#7f7c76";
inline const char* GRANITE = "#7a4a3a";
inline const char* GRANITE_GLASS = "#3a434a";
inline const char* PARAPET = "#d4cab6";
// leColisee.ts:10
constexpr double FLOOR = 3.1, SOLID = 0.5, PARAPET_H = 1.2;
}  // namespace le_colisee_ts

// leColisee.ts:12 — leColisee: granite punched base under a banded concrete tower, parapet crown
inline void leColisee(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // leColisee.ts:13
  spec.height = le_colisee_ts::HEIGHT;
  spec.roof = hex(le_colisee_ts::ROOF);
  BaseSpec base;  // leColisee.ts:14
  base.height = le_colisee_ts::BASE_H;
  base.face.kind = FaceKind::punched;
  base.face.wall = hex(le_colisee_ts::GRANITE);
  base.face.glass = hex(le_colisee_ts::GRANITE_GLASS);
  base.face.floor = le_colisee_ts::BASE_H / 2;
  base.face.pitch = 3;
  base.face.solid = 0.45;
  base.face.material = "granite";
  spec.base = base;
  Tier t;  // leColisee.ts:15
  t.to = 1;
  t.face.kind = FaceKind::bands;
  t.face.wall = hex(le_colisee_ts::WALL);
  t.face.glass = hex(le_colisee_ts::GLASS);
  t.face.floor = le_colisee_ts::FLOOR;
  t.face.solid = le_colisee_ts::SOLID;
  t.face.material = "concrete";
  spec.tiers = {t};
  Crown crown;  // leColisee.ts:16
  crown.kind = "parapet";
  crown.height = le_colisee_ts::PARAPET_H;
  crown.colour = hex(le_colisee_ts::PARAPET);
  spec.crown = crown;
  tower(out, fit, spec);  // leColisee.ts:12-17
}

}  // namespace geo
