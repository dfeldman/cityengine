// landmarks/paris/batch10/fetes.ts — the Place des Fetes towers (19e, 1970s), line-by-line. `// batch10/fetes.ts:N` tags.
// The 9 ready rows: tourFetes, fetesNord, fetesOuest, fetesCream15..19, fetesGrey. One shared builder; constants are the knobs.
// Side channels: none of these builders calls sign()/clocks/water, so there are no no-ops here.
#pragma once
#include <string>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace fetes_ts {  // fetes.ts file-local names
// fetes.ts:12-19
inline const std::string PIER = "#eeece4";   // white piers
inline const std::string PANEL = "#8f7352";  // tan spandrel/window column seen between piers
inline const std::string SAND = "#d9c39c";   // the plainer sand-coloured slab (west side)
inline constexpr double BAY = 2.8;           // one pane per bay, no finer (shimmer)
inline constexpr double FLOOR = 2.9;
inline constexpr double BASE_H = 4.5;
// fetes.ts:19-20
inline const std::string CREAM = "#e4ddcc";  // cream punched grids
inline const std::string GREY = "#9c9a93";   // the darker grey tower east of Tour Occident

// fetes.ts:22 — interface FetesOpts { height, style: 'piers' | 'sand' | 'cream' | 'grey' }
struct FetesOpts { double height; std::string style; };

// fetes.ts:24 — plainFace(wall)
inline TowerFace plainFace(const std::string& wall) {
  TowerFace f;
  f.kind = FaceKind::punched; f.wall = hex(wall); f.glass = hex("#4c5257"); f.pitch = BAY; f.solid = 0.5; f.floor = FLOOR; f.depth = 0.25; f.material = "stucco";
  return f;
}
// fetes.ts:12-34 — the style's wall colour: piers -> PIER, sand -> SAND, cream -> CREAM, grey -> GREY
inline std::string styleColour(const std::string& style) {
  return style == "piers" ? PIER : style == "sand" ? SAND : style == "cream" ? CREAM : GREY;
}
}  // namespace fetes_ts

namespace fetes {
using namespace fetes_ts;

// fetes.ts:26 — fetesTower(o) = (out, fit) => tower(out, fit, {...})
inline void fetesTower(MeshBuilder& out, const Fit& fit, const FetesOpts& o) {
  TowerSpec s;
  s.height = o.height; s.roof = hex("#7d7a74");
  // fetes.ts:28 — base: curtain face with glass, pitch 2.4, floor BASE_H, metal
  BaseSpec b; b.height = BASE_H;
  b.face.kind = FaceKind::curtain; b.face.wall = hex("#4a4d50"); b.face.glass = hex("#55636b"); b.face.pitch = 2.4; b.face.floor = BASE_H; b.face.material = "metal";
  s.base = b;
  // fetes.ts:29-33 — one tier: fins with white piers and tan panels, or the plain punched face
  Tier t; t.to = 1;
  if (o.style == "piers") {
    t.face.kind = FaceKind::fins; t.face.wall = hex(PIER); t.face.glass = hex(PANEL); t.face.pitch = BAY; t.face.solid = 0.4; t.face.floor = FLOOR; t.face.depth = 0.35; t.face.material = "stucco";
  } else {
    t.face = plainFace(styleColour(o.style));
  }
  s.tiers = {t};
  // fetes.ts:34 — crown: parapet, height 1.0, colour by style, material stucco
  Crown c; c.kind = "parapet"; c.height = 1.0; c.colour = hex(styleColour(o.style)); c.material = "stucco";
  s.crown = c;
  tower(out, fit, s);
}

// fetes.ts:38 — tourFetes
inline void tourFetes(MeshBuilder& out, const Fit& fit) { fetesTower(out, fit, {80, "piers"}); }
// fetes.ts:40 — fetesNord
inline void fetesNord(MeshBuilder& out, const Fit& fit) { fetesTower(out, fit, {58, "piers"}); }
// fetes.ts:42 — fetesOuest
inline void fetesOuest(MeshBuilder& out, const Fit& fit) { fetesTower(out, fit, {47, "sand"}); }
// fetes.ts:44 — fetesCream19
inline void fetesCream19(MeshBuilder& out, const Fit& fit) { fetesTower(out, fit, {58, "cream"}); }
// fetes.ts:45 — fetesCream18
inline void fetesCream18(MeshBuilder& out, const Fit& fit) { fetesTower(out, fit, {55, "cream"}); }
// fetes.ts:46 — fetesCream17
inline void fetesCream17(MeshBuilder& out, const Fit& fit) { fetesTower(out, fit, {52, "cream"}); }
// fetes.ts:47 — fetesCream16
inline void fetesCream16(MeshBuilder& out, const Fit& fit) { fetesTower(out, fit, {49, "cream"}); }
// fetes.ts:48 — fetesCream15
inline void fetesCream15(MeshBuilder& out, const Fit& fit) { fetesTower(out, fit, {46, "cream"}); }
// fetes.ts:50 — fetesGrey
inline void fetesGrey(MeshBuilder& out, const Fit& fit) { fetesTower(out, fit, {55, "grey"}); }

}  // namespace fetes

}  // namespace geo
