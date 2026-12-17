// paris/defense2/egalite.ts — Égalité tower and its stepped-parts helper, whole file. Line-by-line; `// egalite.ts:N` tags.
#pragma once
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"
#include "tower.hpp"

namespace geo {

namespace egalite_ts {  // egalite.ts's file-local and exported names

// egalite.ts:13
struct StepPart { double h; std::vector<enframe::EN> ring; };
// egalite.ts:14
struct StepLook { TowerFace face; TowerFace lobby; double lobbyH; std::string roof; double parapet; std::string parapetColour; };

// egalite.ts:16 — steppedParts: one tower per OSM building part, each on the footprint registered to the OSM outline
inline void steppedParts(MeshBuilder& out, const Fit& fit, const std::vector<enframe::EN>& osm,
                         const std::vector<StepPart>& parts, const StepLook& look) {
  const enframe::Frame F = enframe::registerRing(osm, fit);  // egalite.ts:17 const F = registerRing(osm, fit)
  for (const StepPart& p : parts) {  // egalite.ts:18
    Ring ring;  // egalite.ts:19 const ring = p.ring.map(([e, n]) => F.xz(e, n))
    for (const enframe::EN& en : p.ring) ring.push_back(F.xz(en[0], en[1]));
    Fit sub = fit;  // egalite.ts:20 const sub: Fit = { ...fit, ring, holes: undefined, height: p.h }
    sub.ring = ring;
    sub.holes.reset();
    sub.height = p.h;
    TowerSpec spec;  // egalite.ts:21
    spec.height = p.h;
    spec.roof = hex(look.roof);
    if (p.h > look.lobbyH * 3) {  // egalite.ts:22 base: p.h > look.lobbyH * 3 ? { height, face: look.lobby } : undefined
      BaseSpec base;
      base.height = look.lobbyH;
      base.face = look.lobby;
      spec.base = base;
    }
    Tier t;  // egalite.ts:23 tiers: [{ to: 1, face: look.face }]
    t.to = 1;
    t.face = look.face;
    spec.tiers = {t};
    Crown crown;  // egalite.ts:24
    crown.kind = "parapet";
    crown.height = look.parapet;
    crown.colour = hex(look.parapetColour);
    spec.crown = crown;
    tower(out, sub, spec);  // egalite.ts:25
  }
}

// egalite.ts:35 — the Kalisz stepped-tower look (bands, lobby, roof, parapet)
inline const char* KALISZ_WALL = "#bdb5a8";
inline const char* KALISZ_WINDOW = "#6c7276";
inline const char* KALISZ_LOBBY = "#55534f";
inline const char* KALISZ_ROOF = "#8c8984";
// egalite.ts:36
constexpr double KALISZ_FLOOR = 2.9, KALISZ_SOLID = 0.45, KALISZ_DEPTH = 1.1;
// egalite.ts:37
inline StepLook kalisz() {
  StepLook k;
  k.face.kind = FaceKind::bands;
  k.face.wall = hex(KALISZ_WALL);
  k.face.glass = hex(KALISZ_WINDOW);
  k.face.floor = KALISZ_FLOOR;
  k.face.solid = KALISZ_SOLID;
  k.face.depth = KALISZ_DEPTH;
  k.lobby.kind = FaceKind::curtain;
  k.lobby.wall = hex(KALISZ_LOBBY);
  k.lobby.glass = hex("#3e4548");
  k.lobby.floor = 4;
  k.lobby.pitch = 3;
  k.lobbyH = 4;
  k.roof = KALISZ_ROOF;
  k.parapet = 1.1;
  k.parapetColour = KALISZ_WALL;
  return k;
}
inline const StepLook KALISZ = kalisz();  // egalite.ts:37-41

// egalite.ts:43 — the OSM outline of the whole Égalité site (east, north)
inline const std::vector<enframe::EN> OSM = {
    {-39.4, 21.2}, {-8.3, 6.3}, {-1.6, -12.9}, {-31.8, -75.4}, {-19.0, -81.6}, {-17.1, -82.5}, {8.7, -29.0},
    {15.7, -26.5}, {33.0, -34.7}, {37.0, -26.4}, {40.0, -20.1}, {13.8, -7.5}, {7.1, 11.6}, {23.1, 45.0},
    {16.1, 48.4}, {13.4, 49.7}, {8.5, 52.1}, {-3.3, 27.7}, {-5.0, 27.0}, {-9.0, 25.7}, {-10.3, 25.2}, {-32.3, 35.8}};

// egalite.ts:44 — the six stepped parts
inline const std::vector<StepPart> PARTS = {
    {51.4, {{-18.4, 11.1}, {-12.4, 8.1}, {-8.3, 6.2}, {-1.5, -12.9}, {-2.3, -14.3}, {-5.8, -21.6}, {6.7, -27.7}, {8.8, -28.9}, {15.7, -26.5}, {16.9, -25.2}, {23.3, -12.1}, {13.8, -7.5}, {7.1, 11.7}, {9.7, 17.2}, {12.2, 22.6}, {10.5, 23.5}, {-2.6, 29.2}, {-4.5, 25.5}, {-8.4, 24.4}, {-11.1, 25.6}, {-12.2, 23.4}}},
    {22.2, {{-28.8, -69.2}, {-31.8, -75.5}, {-27.1, -77.7}, {-22.0, -80.1}, {-17.1, -82.4}, {-4.0, -55.4}, {-18.9, -48.7}, {-25.0, -61.5}}},
    {33.8, {{-39.3, 21.2}, {-36.3, 19.6}, {-34.6, 18.8}, {-18.4, 11.1}, {-12.2, 23.4}, {-11.1, 25.6}, {-15.2, 27.6}, {-26.6, 33.0}, {-32.3, 35.9}}},
    {33.8, {{-5.8, -21.6}, {-18.9, -48.7}, {-4.0, -55.4}, {8.8, -28.9}, {6.7, -27.7}, {-5.3, -21.7}}},
    {33.8, {{8.3, 51.7}, {-2.6, 29.2}, {10.5, 23.5}, {12.2, 22.6}, {18.8, 35.9}, {23.2, 45.0}, {8.5, 52.0}}},
    {33.8, {{16.9, -25.2}, {15.8, -26.6}, {33.0, -34.8}, {38.9, -22.3}, {40.0, -20.1}, {37.3, -18.8}, {23.3, -12.1}}},
};

}  // namespace egalite_ts

// egalite.ts:54 — egalite: the stepped Égalité tower group
inline void egalite(MeshBuilder& out, const Fit& fit) {
  egalite_ts::steppedParts(out, fit, egalite_ts::OSM, egalite_ts::PARTS, egalite_ts::KALISZ);
}

}  // namespace geo
