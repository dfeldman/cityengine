// paris/defense2/tourBasalte.ts — Tour Basalte, whole file. Line-by-line; `// tourBasalte.ts:N` tags.
#pragma once
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_basalte_ts {  // tourBasalte.ts's file-local tunables
// tourBasalte.ts:11
constexpr double HEIGHT = 52, LOBBY_H = 6, FLOOR = 4, PITCH = 1.5, SOLID = 0.12, CANOPY = 3, PARAPET_H = 2.5;
// tourBasalte.ts:13 — white end fin (proud of the +x end, full height) and the upturned podium canopy (rises toward -x)
constexpr double FIN_T = 2.2, FIN_PROUD = 1.2, FIN_OVER = 3, FIN_WIDE = 1.1;
// tourBasalte.ts:14
constexpr double CAN_Y = 6.5, CAN_RISE = 4, CAN_OUT = 6, CAN_T = 0.7;
constexpr int CAN_STEPS = 6;
// tourBasalte.ts:15
inline const char* SHELF = "#b9c4c4";
inline const char* GLASS = "#5f8a8c";
inline const char* LOBBY = "#3f5459";
inline const char* PODIUM = "#eeeeea";
inline const char* ROOF = "#7f8587";
inline const char* PARAPET = "#e8e9e6";
}  // namespace tour_basalte_ts

// tourBasalte.ts:27 — the tower spec (SPEC in the TS): a curtain-wall shaft on a canopied white podium
inline TowerSpec tour_basalte_spec() {
  TowerSpec spec;
  spec.height = tour_basalte_ts::HEIGHT;
  spec.roof = hex(tour_basalte_ts::ROOF);
  BaseSpec base;
  base.height = tour_basalte_ts::LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(tour_basalte_ts::PODIUM);
  base.face.glass = hex(tour_basalte_ts::LOBBY);
  base.face.floor = tour_basalte_ts::LOBBY_H;
  base.face.pitch = 4;
  base.face.material = "glass";
  base.canopy = BaseSpec::Canopy{tour_basalte_ts::CANOPY, hex(tour_basalte_ts::PODIUM)};
  spec.base = base;
  Tier t;
  t.to = 1;
  t.face.kind = FaceKind::curtain;
  t.face.wall = hex(tour_basalte_ts::SHELF);
  t.face.glass = hex(tour_basalte_ts::GLASS);
  t.face.floor = tour_basalte_ts::FLOOR;
  t.face.pitch = tour_basalte_ts::PITCH;
  t.face.solid = tour_basalte_ts::SOLID;
  t.face.depth = 0.5;
  t.face.material = "glass";
  spec.tiers = {t};
  Crown crown;
  crown.kind = "parapet";
  crown.height = tour_basalte_ts::PARAPET_H;
  crown.colour = hex(tour_basalte_ts::PARAPET);
  crown.material = "panel";
  spec.crown = crown;
  return spec;
}

// tourBasalte.ts:17 — tourBasalte: a shaft with a white end fin and an upturned podium canopy
inline void tourBasalte(MeshBuilder& out, const Fit& fit) {
  tower(out, fit, tour_basalte_spec());  // tourBasalte.ts:18
  const double hx = fit.hx, hz = fit.hz;  // tourBasalte.ts:19
  const double h = (fit.height > 0.6 * tour_basalte_ts::HEIGHT && fit.height < 1.6 * tour_basalte_ts::HEIGHT) ? fit.height : tour_basalte_ts::HEIGHT;
  const Rgb white = hex(tour_basalte_ts::PODIUM);
  block(out, hx - tour_basalte_ts::FIN_T + tour_basalte_ts::FIN_PROUD, hx + tour_basalte_ts::FIN_PROUD, -hz * tour_basalte_ts::FIN_WIDE, hz * tour_basalte_ts::FIN_WIDE, 0, h + tour_basalte_ts::FIN_OVER, white);
  for (int i = 0; i < tour_basalte_ts::CAN_STEPS; i++) {  // tourBasalte.ts:20
    const double x0 = -hx - tour_basalte_ts::CAN_OUT + (i * (2 * hx + tour_basalte_ts::CAN_OUT)) / tour_basalte_ts::CAN_STEPS;
    const double x1 = -hx - tour_basalte_ts::CAN_OUT + ((i + 1) * (2 * hx + tour_basalte_ts::CAN_OUT)) / tour_basalte_ts::CAN_STEPS;
    const double y = tour_basalte_ts::CAN_Y + tour_basalte_ts::CAN_RISE * (1 - (i + 0.5) / tour_basalte_ts::CAN_STEPS);
    block(out, x0, x1, -hz - tour_basalte_ts::CAN_OUT, -hz, y, y + tour_basalte_ts::CAN_T, white);
  }
}

}  // namespace geo
