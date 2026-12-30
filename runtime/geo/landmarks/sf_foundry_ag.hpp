// landmarks/sf/foundry.ts (the four Foundry Square towers) and sf/ag-building.ts (the Agriculture Building): tower() rows with a little extra.
// Line-by-line; `// foundry.ts:N` / `// ag-building.ts:N` tags.
#pragma once
#include <optional>
#include <string>
#include "kit.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_foundry_ag_ts {
constexpr Rgb CLEAR{0.56, 0.71, 0.77}, MULLION{0.78, 0.80, 0.82}, LOBBY_GLASS{0.62, 0.74, 0.78};  // foundry.ts:5-7
constexpr Rgb BRICK{0.5, 0.22, 0.17}, BUFF{0.74, 0.58, 0.38}, BASE{0.6, 0.6, 0.58}, TILE{0.55, 0.27, 0.18}, GLASS{0.18, 0.2, 0.22};  // ag-building.ts:7-11

// foundry.ts:9 foundry(fins) — builds the spec, then tower(out, { ...fit, height: 45 }, spec)
inline void foundry(MeshBuilder& out, const Fit& fit, bool horizontal) {
  TowerFace bf;  // :12
  bf.kind = FaceKind::curtain; bf.wall = MULLION; bf.glass = LOBBY_GLASS; bf.pitch = 3; bf.floor = 8.6; bf.material = "glass";
  BaseSpec base; base.height = 8.6; base.face = bf; base.canopy = BaseSpec::Canopy{2.4, MULLION};
  Tier t0;  // :14
  t0.to = 40.5;
  TowerFace f0;
  if (horizontal) { f0.kind = FaceKind::bands; f0.wall = MULLION; f0.glass = CLEAR; f0.floor = 4.3; f0.solid = 0.14; f0.depth = 0.55; f0.material = "metal"; }  // :15
  else { f0.kind = FaceKind::fins; f0.wall = MULLION; f0.glass = CLEAR; f0.floor = 4.3; f0.pitch = 1.5; f0.solid = 0.12; f0.depth = 0.45; f0.material = "metal"; }  // :16
  t0.face = f0;
  Tier t1;  // :18
  t1.to = 45; t1.inset = 2.2;
  TowerFace f1; f1.kind = FaceKind::curtain; f1.wall = MULLION; f1.glass = CLEAR; f1.pitch = 1.5; f1.floor = 4.5; f1.material = "glass";
  t1.face = f1;
  CornicePlace cp; cp.at = 40.5; cp.depth = 0.6; cp.height = 0.35; cp.colour = MULLION;  // :20
  Crown cr; cr.kind = "parapet"; cr.height = 1.1; cr.colour = MULLION;  // :21
  TowerSpec spec; spec.height = 45; spec.base = base; spec.tiers = {t0, t1}; spec.cornices = {cp}; spec.crown = cr; spec.penthouse = 1;
  Fit f = fit; f.height = 45;  // :24
  tower(out, f, spec);  // :24
}

// ag-building.ts:13 agricultureBuilding
inline void agricultureBuilding(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 9 && fit.height < 20 ? fit.height : 15;  // :14
  const double EAVES = H - 3;  // :15
  TowerFace bf; bf.kind = FaceKind::blank; bf.material = "concrete"; bf.wall = BASE;  // :18
  BaseSpec base; base.height = 1.2; base.face = bf;
  TowerFace f0;  // :20
  f0.kind = FaceKind::punched; f0.material = "ashlar"; f0.wall = BUFF; f0.glass = GLASS; f0.pitch = 3.6; f0.solid = 0.45; f0.floor = 3.4; f0.arched = true;
  Tier t0; t0.to = 4.6; t0.face = f0;
  TierCornice c0; c0.depth = 0.3; c0.height = 0.4; c0.colour = BUFF; t0.cornice = c0;
  TowerFace f1;  // :21
  f1.kind = FaceKind::punched; f1.material = "brick"; f1.wall = BRICK; f1.glass = GLASS; f1.pitch = 3.6; f1.solid = 0.5; f1.floor = 3.3; f1.head = "architrave";
  Tier t1; t1.to = EAVES; t1.face = f1;
  TierCornice c1; c1.depth = 0.5; c1.height = 0.6; c1.colour = BUFF; t1.cornice = c1;
  TowerSpec spec; spec.height = EAVES; spec.base = base; spec.tiers = {t0, t1}; spec.roof = TILE;
  Fit f = fit; f.height = EAVES;  // :16
  tower(out, f, spec);  // :16
  const double stone = surfaceTag("ashlar");  // :24
  // the quoins: buff blocks, long and short in turn, up every corner of the brick
  const Ring ring = towerRing(fit);  // :26
  for (const P2& p : ring) {  // :27
    int k = 0;
    for (double y = 4.6; y < EAVES - 0.3; y += 0.7, k++) {  // :28
      const double w = k % 2 ? 0.55 : 0.85;  // :29
      box(out, p.x, y + 0.33, p.z, w, 0.3, w, BUFF, stone);  // :30
    }
  }
  // the deep eave and the low hipped roof of clay tile over the whole block
  const double o = 1.0;  // :35
  const double hx = fit.hx + o, hz = fit.hz + o;  // :36
  box(out, 0, EAVES + 0.15, 0, hx, 0.15, hz, BUFF, stone);  // :37
  const double m = jsMin(hx, hz);  // :38
  roof(out, -hx, hx, -hz, hz, EAVES + 0.3, m * 0.24, m, m, TILE);  // :39
}

inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "foundrySquareI" || key == "foundrySquareIII") { foundry(out, fit, true); return true; }  // foundry.ts:36,40
  if (key == "foundrySquareII" || key == "foundrySquareIV") { foundry(out, fit, false); return true; }  // foundry.ts:38,42
  if (key == "agricultureBuilding") { agricultureBuilding(out, fit); return true; }
  return false;
}

inline bool has(const std::string& key) {
  for (const char* k : {"foundrySquareI", "foundrySquareII", "foundrySquareIII", "foundrySquareIV", "agricultureBuilding"}) if (key == k) return true;
  return false;
}

}  // namespace sf_foundry_ag_ts
}  // namespace geo
