// paris/defense2/tourFranklin.ts — Tour Franklin, whole file. Line-by-line; `// tourFranklin.ts:N` tags.
#pragma once
#include "jsnum.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_franklin_ts {  // tourFranklin.ts's file-local tunables
// tourFranklin.ts:13
constexpr double HEIGHT = 115, LOW_H = 98;
// tourFranklin.ts:15
constexpr double SPLIT = 0.15;
constexpr bool TALL_POSITIVE = true;
// tourFranklin.ts:16
constexpr double LOBBY_H = 6;
// tourFranklin.ts:17
inline const char* MULLION = "#2d2a27";
inline const char* GLASS = "#1c1d1f";
inline const char* ROOF = "#3d3c3a";
inline const char* LOBBY = "#1a1d20";
inline const char* LOBBY_WALL = "#36332f";
inline const char* PARAPET = "#2a2826";
// tourFranklin.ts:18
constexpr double FLOOR = 3.4, PITCH = 1.5, PARAPET_H = 2;

// tourFranklin.ts:22 — clip a ring at x = c, keeping the side where s*(x-c) >= 0
inline Ring clip(const Ring& ring, double c, double s) {
  Ring out;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double da = s * (a.x - c), db = s * (b.x - c);
    if (da >= 0) out.push_back(a);
    if (da * db < 0) {
      const double t = da / (da - db);
      out.push_back(P2{a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t});
    }
  }
  return out;
}

// tourFranklin.ts:33 — the tower spec for one height
inline TowerSpec spec(double h) {
  TowerSpec s;
  s.height = h;
  s.roof = hex(ROOF);
  BaseSpec base;
  base.height = LOBBY_H;
  base.face.kind = FaceKind::curtain;
  base.face.wall = hex(LOBBY_WALL);
  base.face.glass = hex(LOBBY);
  base.face.floor = LOBBY_H;
  base.face.pitch = 3;
  base.face.material = "glass";
  s.base = base;
  Tier t;
  t.to = 1;
  t.face.kind = FaceKind::curtain;
  t.face.wall = hex(MULLION);
  t.face.glass = hex(GLASS);
  t.face.floor = FLOOR;
  t.face.pitch = PITCH;
  t.face.material = "glass";
  s.tiers = {t};
  Crown crown;
  crown.kind = "parapet";
  crown.height = PARAPET_H;
  crown.colour = hex(PARAPET);
  crown.material = "metal";
  s.crown = crown;
  return s;
}
}  // namespace tour_franklin_ts

// tourFranklin.ts:40 — tourFranklin: the footprint split at 15% of its half-length into a tall and a low tower
inline void tourFranklin(MeshBuilder& out, const Fit& fit) {
  Ring ring;  // tourFranklin.ts:41
  if (fit.ring && fit.ring->size() >= 3) {
    ring = *fit.ring;
  } else {
    ring = {P2{-fit.hx, -fit.hz}, P2{fit.hx, -fit.hz}, P2{fit.hx, fit.hz}, P2{-fit.hx, fit.hz}};
  }
  const double c = tour_franklin_ts::SPLIT * fit.hx;  // tourFranklin.ts:42
  const double s = tour_franklin_ts::TALL_POSITIVE ? 1 : -1;
  const Ring tall = tour_franklin_ts::clip(ring, c, s);  // tourFranklin.ts:43
  const Ring low = tour_franklin_ts::clip(ring, c, -s);
  if (tall.size() >= 3) {  // tourFranklin.ts:44 { ...fit, ring: tall, height: HEIGHT }
    Fit f = fit;
    f.ring = tall;
    f.height = tour_franklin_ts::HEIGHT;
    tower(out, f, tour_franklin_ts::spec(tour_franklin_ts::HEIGHT));
  }
  if (low.size() >= 3) {  // tourFranklin.ts:45
    Fit f = fit;
    f.ring = low;
    f.height = tour_franklin_ts::LOW_H;
    tower(out, f, tour_franklin_ts::spec(tour_franklin_ts::LOW_H));
  }
}

}  // namespace geo
