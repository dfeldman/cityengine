// landmarks/paris/batch8/highrises.ts — batch 8's high-rises, line-by-line. `// highrises.ts:N` tags on every block.
// The generic tower skins: highriseCream/White/Grey/Sand/Bands/Fins/Grid, the Italie 13 brutalist slabs (brutWhite/Grey/Band/Warm)
// and the Massena punched grids (massenaWhite/Beige). File-local names live in geo::batch8_highrises_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "tower.hpp"

namespace geo {

namespace batch8_highrises_ts {  // highrises.ts file-local names

// highrises.ts:10 — face(kind, wall, glass, pitch, solid, floor, depth = 0.3)
inline TowerFace face(FaceKind kind, const std::string& wall, const std::string& glass, double pitch, double solid, double floor, double depth = 0.3) {
  TowerFace f;
  f.kind = kind; f.wall = hex(wall); f.glass = hex(glass); f.pitch = pitch; f.solid = solid; f.floor = floor; f.depth = depth; f.material = "concrete";
  return f;
}

// highrises.ts:12 — build(f, roof, crown, height = 95)
inline TowerSpec build(const TowerFace& f, const std::string& roof, const std::string& crown, double height = 95) {
  TowerSpec s;
  s.height = height; s.roof = hex(roof);
  BaseSpec b; b.height = 4.5; b.face.kind = FaceKind::blank; b.face.wall = hex("#8b867a"); b.face.material = "concrete";
  s.base = b;
  Tier t; t.to = 1; t.face = f;
  s.tiers = {t};
  Crown c; c.kind = "parapet"; c.height = 1.1; c.colour = hex(crown); c.material = "concrete";
  s.crown = c;
  s.penthouse = 1;
  return s;
}

// highrises.ts:19 — make(spec) = (out, fit) => tower(out, fit, spec)
inline void make(MeshBuilder& out, const Fit& fit, const TowerSpec& spec) { tower(out, fit, spec); }

// highrises.ts:39 — BRUT (Italie 13 tunables)
inline constexpr double BRUT_podium = 5, BRUT_slabEvery = 4, BRUT_slabH = 0.55, BRUT_slabDepth = 0.35, BRUT_plantBoxes = 3;

// highrises.ts:45 — brut(wall, slab, glass, solid, floor, roof, height = 95)
inline TowerSpec brut(const std::string& wall, const std::string& slab, const std::string& glass, double solid, double floor, const std::string& roof, double height = 95) {
  TowerSpec s;
  s.height = height; s.roof = hex(roof);
  BaseSpec b; b.height = BRUT_podium; b.face.kind = FaceKind::blank; b.face.wall = hex("#9a978e"); b.face.material = "concrete";
  s.base = b;
  TowerFace f;
  f.kind = FaceKind::bands; f.wall = hex(wall); f.glass = hex(glass); f.pitch = 3; f.solid = solid; f.floor = floor; f.depth = 0.2; f.material = "concrete";
  Tier t; t.to = 1; t.face = f;
  s.tiers = {t};
  // Array.from({ length: floor((height - podium) / (floor * slabEvery)) }, (_, k) => ...)
  const double nD = std::floor((height - BRUT_podium) / (floor * BRUT_slabEvery));
  const int n = nD > 0 ? (int)nD : 0;
  for (int k = 0; k < n; k++) {
    CornicePlace cp;
    cp.at = BRUT_podium + floor * BRUT_slabEvery * (k + 1);
    cp.depth = BRUT_slabDepth;
    cp.height = BRUT_slabH;
    cp.colour = hex(slab);
    s.cornices.push_back(cp);
  }
  Crown c; c.kind = "parapet"; c.height = 1.0; c.colour = hex(slab); c.material = "concrete";
  s.crown = c;
  s.penthouse = BRUT_plantBoxes;
  return s;
}

// highrises.ts:63 — MAS (Masséna / Place de Vénétie tunables)
inline constexpr double MAS_podium = 4.5, MAS_pitch = 2.7, MAS_solid = 0.32, MAS_floor = 2.85, MAS_depth = 0.28, MAS_plant = 2;
inline const std::string MAS_glass = "#3b4044";

// highrises.ts:69 — massena(wall, crown, height = 100)
inline TowerSpec massena(const std::string& wall, const std::string& crown, double height = 100) {
  TowerSpec s;
  s.height = height; s.roof = hex("#87847c");
  BaseSpec b; b.height = MAS_podium; b.face.kind = FaceKind::blank; b.face.wall = hex("#8f8c84"); b.face.material = "concrete";
  s.base = b;
  TowerFace f;
  f.kind = FaceKind::punched; f.wall = hex(wall); f.glass = hex(MAS_glass); f.pitch = MAS_pitch; f.solid = MAS_solid; f.floor = MAS_floor; f.depth = MAS_depth; f.material = "concrete";
  Tier t; t.to = 1; t.face = f;
  s.tiers = {t};
  Crown c; c.kind = "parapet"; c.height = 1.0; c.colour = hex(crown); c.material = "concrete";
  s.crown = c;
  s.penthouse = MAS_plant;
  return s;
}

}  // namespace batch8_highrises_ts

namespace batch8_highrises {
using namespace batch8_highrises_ts;

// highrises.ts:22
inline void highriseCream(MeshBuilder& out, const Fit& fit) { make(out, fit, build(face(FaceKind::bands, "#d9d0b8", "#4a4f52", 3, 0.6, 3.0), "#8d887b", "#c4baa0")); }
// highrises.ts:24
inline void highriseWhite(MeshBuilder& out, const Fit& fit) { make(out, fit, build(face(FaceKind::punched, "#e4e0d4", "#46494b", 3.6, 0.58, 3.0), "#8e8b82", "#d2cdbf")); }
// highrises.ts:26
inline void highriseGrey(MeshBuilder& out, const Fit& fit) { make(out, fit, build(face(FaceKind::punched, "#bcb7aa", "#3d4144", 3.6, 0.56, 3.0), "#7d7a72", "#a8a395")); }
// highrises.ts:28
inline void highriseSand(MeshBuilder& out, const Fit& fit) { make(out, fit, build(face(FaceKind::bands, "#cdbc98", "#44474a", 3, 0.58, 3.0), "#867e6a", "#b8a982")); }
// highrises.ts:30
inline void highriseBands(MeshBuilder& out, const Fit& fit) { make(out, fit, build(face(FaceKind::bands, "#e6e3da", "#33383b", 3, 0.55, 3.1), "#8b8a84", "#d8d4c8")); }
// highrises.ts:32
inline void highriseFins(MeshBuilder& out, const Fit& fit) { make(out, fit, build(face(FaceKind::fins, "#e0dccf", "#3a3e41", 3.2, 0.5, 3.0, 0.5), "#8c8a82", "#cfcabe")); }
// highrises.ts:34
inline void highriseGrid(MeshBuilder& out, const Fit& fit) { make(out, fit, build(face(FaceKind::punched, "#d4c3b0", "#45484a", 3.6, 0.58, 3.0), "#85796d", "#c0aea0")); }

// highrises.ts:55
inline void brutWhite(MeshBuilder& out, const Fit& fit) { make(out, fit, brut("#e6e3da", "#efece4", "#2f3437", 0.5, 3.0, "#8e8b82", 105)); }
// highrises.ts:57
inline void brutGrey(MeshBuilder& out, const Fit& fit) { make(out, fit, brut("#c9c8c2", "#d9d8d2", "#30353a", 0.52, 3.0, "#7f7d77", 95)); }
// highrises.ts:59
inline void brutBand(MeshBuilder& out, const Fit& fit) { make(out, fit, brut("#dedbd0", "#e9e6dc", "#2b3033", 0.44, 3.1, "#898780", 100)); }
// highrises.ts:61
inline void brutWarm(MeshBuilder& out, const Fit& fit) { make(out, fit, brut("#d3cfc3", "#e0dcd0", "#363a3d", 0.58, 2.9, "#85827a", 95)); }

// highrises.ts:77
inline void massenaWhite(MeshBuilder& out, const Fit& fit) { make(out, fit, massena("#d6d6d2", "#e2e2de")); }
// highrises.ts:79
inline void massenaBeige(MeshBuilder& out, const Fit& fit) { make(out, fit, massena("#aaa69e", "#bab6ae")); }

}  // namespace batch8_highrises
}  // namespace geo
