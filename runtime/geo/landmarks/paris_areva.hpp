// paris/defense-famous/areva.ts — TOUR ORANO (ex-Areva), WHOLE FILE. Line-by-line; `// areva.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace areva_ts {  // areva.ts's file-local tunables
// areva.ts:15
inline const char* OR_STONE = "#2a2b2e";
// areva.ts:16
inline const char* OR_GLASS = "#1d2730";
// areva.ts:17
inline const char* OR_BASE = "#232427";
// areva.ts:18
inline const char* OR_LOBBY_GLASS = "#3a4650";
// areva.ts:19
inline const double OR_ROOF_H = 178;
// areva.ts:20
inline const double OR_MAST = 6;
// areva.ts:21
inline const double OR_LOBBY = 9;
// areva.ts:22
inline const double OR_FLOOR = 3.9;
// areva.ts:23
inline const double OR_PITCH = 3.0;
// areva.ts:24
inline const double OR_PLANT = 0.955;
// areva.ts:26
inline const double OR_BANDS[4][2] = {{0.25, 0.7}, {0.5, 0.62}, {0.75, 0.54}, {OR_PLANT, 0.46}};

// areva.ts:28
inline TowerFace win(double solid) {
  TowerFace f;
  f.kind = FaceKind::punched;
  f.wall = hex(OR_STONE);
  f.glass = hex(OR_GLASS);
  f.floor = OR_FLOOR;
  f.pitch = OR_PITCH;
  f.solid = solid;
  f.material = "granite";
  return f;
}
}  // namespace areva_ts

// areva.ts:30 — export function areva(out, fit)
inline void areva(MeshBuilder& out, const Fit& fit) {
  using namespace areva_ts;
  TowerSpec spec;
  spec.height = OR_ROOF_H;  // areva.ts:32
  spec.roof = hex("#38393b");  // areva.ts:33
  // areva.ts:34
  BaseSpec base;
  base.height = OR_LOBBY;
  base.face.kind = FaceKind::fins;
  base.face.wall = hex(OR_BASE);
  base.face.glass = hex(OR_LOBBY_GLASS);
  base.face.pitch = 3;
  base.face.solid = 0.25;
  base.face.depth = 0.4;
  base.face.material = "granite";
  spec.base = base;
  // areva.ts:35-38
  for (const auto& band : OR_BANDS) {
    Tier t;
    t.to = band[0];
    t.face = win(band[1]);
    spec.tiers.push_back(t);
  }
  {
    Tier t;  // areva.ts:37
    t.to = 1;
    t.face.kind = FaceKind::bands;
    t.face.wall = hex(OR_STONE);
    t.face.glass = hex("#26292c");
    t.face.floor = 1.2;
    t.face.solid = 0.6;
    t.face.material = "granite";
    spec.tiers.push_back(t);
  }
  // areva.ts:39
  Crown crown;
  crown.kind = "mast";
  crown.height = OR_MAST;
  crown.colour = hex("#55585b");
  crown.width = 1.2;
  spec.crown = crown;
  tower(out, fit, spec);  // areva.ts:31-40
}

}  // namespace geo
