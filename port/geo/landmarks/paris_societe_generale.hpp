// paris/defense2/societeGenerale.ts — Société Générale tower, whole file. Line-by-line; `// societeGenerale.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace societe_generale_ts {  // societeGenerale.ts's file-local tunables
// societeGenerale.ts:13
constexpr double HEIGHT = 42.8, LOBBY_H = 6, LOBBY_RECESS = 2, FLOOR = 3.5, PITCH = 1.5, SOLID = 0.1, PARAPET_H = 0.6;
// societeGenerale.ts:14
inline const char* GLASS = "#3f5363";
inline const char* MULLION = "#6e7f8b";
inline const char* LOBBY = "#2c3a44";
inline const char* SOFFIT = "#4a565e";
inline const char* ROOF = "#5e6468";
}  // namespace societe_generale_ts

// societeGenerale.ts:16 — societeGenerale: a recessed glazed lobby under a proud glass shaft
inline void societeGenerale(MeshBuilder& out, const Fit& fit) {
  TowerSpec spec;  // societeGenerale.ts:17
  spec.height = societe_generale_ts::HEIGHT;
  spec.roof = hex(societe_generale_ts::ROOF);
  Tier lobby;  // societeGenerale.ts:18
  lobby.to = societe_generale_ts::LOBBY_H;
  lobby.inset = societe_generale_ts::LOBBY_RECESS;
  lobby.face.kind = FaceKind::curtain;
  lobby.face.wall = hex(societe_generale_ts::MULLION);
  lobby.face.glass = hex(societe_generale_ts::LOBBY);
  lobby.face.floor = societe_generale_ts::LOBBY_H;
  lobby.face.pitch = 3;
  lobby.face.material = "glass";
  Tier shaft;  // societeGenerale.ts:19
  shaft.to = 1;
  shaft.inset = -societe_generale_ts::LOBBY_RECESS;
  shaft.face.kind = FaceKind::curtain;
  shaft.face.wall = hex(societe_generale_ts::MULLION);
  shaft.face.glass = hex(societe_generale_ts::GLASS);
  shaft.face.floor = societe_generale_ts::FLOOR;
  shaft.face.pitch = societe_generale_ts::PITCH;
  shaft.face.solid = societe_generale_ts::SOLID;
  shaft.face.material = "glass";
  spec.tiers = {lobby, shaft};
  CornicePlace c;  // societeGenerale.ts:20
  c.at = societe_generale_ts::LOBBY_H;
  c.depth = 0.05;
  c.height = 0.6;
  c.colour = hex(societe_generale_ts::SOFFIT);
  spec.cornices = {c};
  Crown crown;  // societeGenerale.ts:21
  crown.kind = "parapet";
  crown.height = societe_generale_ts::PARAPET_H;
  crown.colour = hex(societe_generale_ts::GLASS);
  crown.material = "glass";
  spec.crown = crown;
  tower(out, fit, spec);  // societeGenerale.ts:16-22
}

}  // namespace geo
