// paris/defense2/apollonia.ts — Apollonia, whole file. Line-by-line; `// apollonia.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace apollonia_ts {  // apollonia.ts's file-local tunables
// apollonia.ts:9
constexpr double HEIGHT = 40, LOBBY_H = 4.5, FLOOR = 3.3, BAND_SHARE = 0.48, PARAPET_H = 1.2;
// apollonia.ts:10
inline const char* BAND = "#eceae4";
inline const char* RIBBON = "#56687a";
inline const char* LOBBY = "#3e4b56";
inline const char* LOBBY_WALL = "#d9d7d0";
inline const char* ROOF = "#8a8c8e";
}  // namespace apollonia_ts

// apollonia.ts:12 — apollonia: banded ribbon tower on a glazed lobby with a canopy, metal-capped parapet
inline void apollonia(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // apollonia.ts:13
  spec.height = apollonia_ts::HEIGHT;
  spec.roof = hex(apollonia_ts::ROOF);
  BaseSpec base;  // apollonia.ts:14
  base.height = apollonia_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(apollonia_ts::LOBBY_WALL);
  base.face.glass = hex(apollonia_ts::LOBBY);
  base.face.floor = apollonia_ts::LOBBY_H;
  base.face.pitch = 2.4;
  base.face.material = "glass";
  base.canopy = BaseSpec::Canopy{0.8, hex(apollonia_ts::BAND)};
  spec.base = base;
  Tier t;  // apollonia.ts:15
  t.to = 1;
  t.face.kind = FaceKind::bands;
  t.face.wall = hex(apollonia_ts::BAND);
  t.face.glass = hex(apollonia_ts::RIBBON);
  t.face.floor = apollonia_ts::FLOOR;
  t.face.solid = apollonia_ts::BAND_SHARE;
  t.face.material = "metal";
  spec.tiers = {t};
  Crown crown;  // apollonia.ts:16
  crown.kind = "parapet";
  crown.height = apollonia_ts::PARAPET_H;
  crown.colour = hex(apollonia_ts::BAND);
  crown.material = "metal";
  spec.crown = crown;
  tower(out, fit, spec);  // apollonia.ts:12-17
}

}  // namespace geo
