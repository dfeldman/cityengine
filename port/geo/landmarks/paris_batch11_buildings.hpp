// landmarks/paris/batch11/buildings.ts — batch 11's buildings, line-by-line. `// batch11/buildings.ts:N` tags on every block.
// The 9 ready rows: mouchotte, gareMontparnasseSlab, chateauEauMontmartre, usineElevatrice, archivesParis, fondationEtatsUnis,
// heronBuilding, woodUp, boisLePretre, and vaugirardSlab (montsud). File-local names live in geo::batch11_buildings_ts.
// Side channels: none of these builders calls sign()/clocks/water, so there are no no-ops here.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"

namespace geo {

namespace batch11_buildings_ts {  // buildings.ts file-local names
// buildings.ts:17 — face(kind, wall, glass, pitch, solid, floor, depth = 0.3, material = 'concrete')
inline TowerFace face(FaceKind kind, const std::string& wall, const std::string& glass, double pitch, double solid, double floor,
                      double depth = 0.3, const std::string& material = "concrete") {
  TowerFace f;
  f.kind = kind; f.wall = hex(wall); f.glass = hex(glass); f.pitch = pitch; f.solid = solid; f.floor = floor; f.depth = depth; f.material = material;
  return f;
}
// buildings.ts:19 — plinth(h, c) = { height: h, face: blank concrete face of colour c }
inline BaseSpec plinth(double h, const std::string& c) {
  BaseSpec b; b.height = h; b.face.kind = FaceKind::blank; b.face.wall = hex(c); b.face.material = "concrete";
  return b;
}
// buildings.ts:20 — make(spec) = (out, fit) => tower(out, fit, spec)
inline void make(MeshBuilder& out, const Fit& fit, const TowerSpec& spec) { tower(out, fit, spec); }
// the parapet crown (kind 'parapet', height, colour)
inline Crown parapet(double height, const std::string& colour) {
  Crown c; c.kind = "parapet"; c.height = height; c.colour = hex(colour);
  return c;
}
// buildings.ts:23 — DubuissonSlab: the Dubuisson slab knobs. `kind` is 'curtain' or 'punched' (curtain when isCurtain).
struct DubuissonSlab {
  double height, base, floor, pitch, solid;
  std::string frame, glass;
  double ledge, ledgeEvery;
  FaceKind kind;
  std::string plinth;
  bool plant;
};
}  // namespace batch11_buildings_ts

namespace batch11_buildings {
using namespace batch11_buildings_ts;

// buildings.ts:27 — MOUCHOTTE (Immeuble Mouchotte)
inline const DubuissonSlab MOUCHOTTE = {49, 4.5, 2.6, 2.7, 0.3, "#e6e5df", "#566b79", 0.12, 99, FaceKind::punched, "#3d3f41", true};
// buildings.ts:30 — GARE_SLAB = { ...MOUCHOTTE, height: 78, base: 16, floor: 3.0, glass, frame, plinth, plant: false }
inline const DubuissonSlab GARE_SLAB = {78, 16, 3.0, MOUCHOTTE.pitch, MOUCHOTTE.solid, "#dcdcd6", "#6a7c88", MOUCHOTTE.ledge, MOUCHOTTE.ledgeEvery,
                                        MOUCHOTTE.kind, "#55575a", false};
// buildings.ts:33 — MONTSUD_VAUGIRARD = { ...MOUCHOTTE, height: 56, base: 5.5, floor: 2.95 }
inline const DubuissonSlab MONTSUD_VAUGIRARD = {56, 5.5, 2.95, MOUCHOTTE.pitch, MOUCHOTTE.solid, MOUCHOTTE.frame, MOUCHOTTE.glass, MOUCHOTTE.ledge,
                                                MOUCHOTTE.ledgeEvery, MOUCHOTTE.kind, MOUCHOTTE.plinth, MOUCHOTTE.plant};

// buildings.ts:28 — dubuissonSlab(M) = (out, fit) => { ... }
inline void dubuissonSlab(MeshBuilder& out, const Fit& fit, const DubuissonSlab& M) {
  const double floors = jsRound((M.height - M.base) / M.floor);
  TowerSpec s;
  s.height = M.height; s.roof = hex("#8a8a86"); s.base = plinth(M.base, M.plinth);
  Tier t; t.to = 1;
  t.face = face(M.kind == FaceKind::curtain ? FaceKind::curtain : FaceKind::punched, M.frame, M.glass, M.pitch, M.solid, M.floor, 0.18,
                M.kind == FaceKind::curtain ? "metal" : "stucco");
  t.face.continuous = false;
  s.tiers = {t};
  // buildings.ts:33 — cornices: Array.from({ length: floor((floors - 1) / ledgeEvery) }) at base + floor * ledgeEvery * (k + 1)
  const int nCorn = (int)std::floor((floors - 1) / M.ledgeEvery);
  for (int k = 0; k < nCorn; k++) {
    CornicePlace p; p.at = M.base + M.floor * M.ledgeEvery * (k + 1); p.depth = 0.12; p.height = M.ledge; p.colour = hex(M.frame);
    s.cornices.push_back(p);
  }
  s.crown = parapet(1.0, "#e2e1dc"); s.penthouse = 2;
  tower(out, fit, s);
  if (!M.plant) return;
  // the plant box set back on the roof, and a service stair-tower at one end
  box(out, -fit.hx * 0.5, M.height + 1.8, 0, fit.hx * 0.22, 1.8, fit.hz * 0.45, hex("#9a9a96"));
  box(out, fit.hx * 0.7, M.height + 2.4, 0, fit.hx * 0.08, 2.4, fit.hz * 0.4, hex("#b4b3ad"));
}

// buildings.ts:41 — mouchotte
inline void mouchotte(MeshBuilder& out, const Fit& fit) { dubuissonSlab(out, fit, MOUCHOTTE); }
// buildings.ts:42 — gareMontparnasseSlab
inline void gareMontparnasseSlab(MeshBuilder& out, const Fit& fit) { dubuissonSlab(out, fit, GARE_SLAB); }

// buildings.ts:45 — chateauEauMontmartre
inline void chateauEauMontmartre(MeshBuilder& out, const Fit& fit) {
  const double r = std::min(std::min(fit.hx, fit.hz), 6.5);
  const Rgb pink = hex("#dca98e"), stone = hex("#b9aea0"), dark = hex("#4d403b"), roof = hex("#6f7c76");
  prism(out, 0, 0, 0, 3, r * 1.08, 20, stone);
  prism(out, 0, 0, 3, 31, r, 20, pink, 0, r * 0.82);  // the shaft narrows a little as it rises
  const double top = r * 0.82;
  const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (double y = 7; y < 29; y += 3.6) for (const auto& d : dirs) {  // slit windows up the shaft
    const int dx = d[0], dz = d[1];
    const double rr = r - (r - top) * ((y - 3) / 28) - 0.05;
    box(out, dx * rr, y, dz * rr, dx != 0 ? 0.14 : 0.3, 0.9, dz != 0 ? 0.14 : 0.3, dark);
  }
  prism(out, 0, 0, 31, 33, top * 1.28, 20, stone);                 // corbel
  prism(out, 0, 0, 33, 42, top * 1.22, 20, pink);                   // the tank drum
  prism(out, 0, 0, 36.5, 39.5, top * 1.235, 20, dark);             // its arcade, a dark band
  prism(out, 0, 0, 42, 43.2, top * 1.34, 20, stone);                // cornice
  prism(out, 0, 0, 43.2, 47.4, top * 1.2, 20, roof, 0, top * 0.2);  // the conical cap
  prism(out, 0, 0, 47.4, 49.2, top * 0.24, 8, hex("#d9d6cd"));      // lantern
  prism(out, 0, 0, 49.2, 52, 0.12, 4, hex("#555"), 0, 0.02);        // finial
}

// buildings.ts:65 — usineElevatrice
inline void usineElevatrice(MeshBuilder& out, const Fit& fit) {
  const Rgb white = hex("#ecebe4"), glass = hex("#4a5961"), grey = hex("#a5a49e");
  const double hx = fit.hx, hz = fit.hz, h = 13;
  box(out, 0, 0.6, 0, hx, 0.6, hz, grey);  // podium
  TowerSpec s;
  s.height = h; s.roof = hex("#7d7d78"); s.base = plinth(1.2, "#a5a49e");
  Tier t; t.to = 1; t.face = face(FaceKind::bands, "#a2452f", "#4a5961", 5, 0.32, 6.4, 0.2, "brick"); s.tiers = {t};
  CornicePlace cp; cp.at = 12.2; cp.depth = 0.35; cp.height = 0.5; cp.colour = white; s.cornices = {cp};
  s.crown = parapet(0.8, "#ecebe4");
  tower(out, fit, s);
  box(out, 0, 8.5, -hz - 0.15, hx * 0.62, 1.4, 0.2, white);  // the long white window band, standing proud on the front
  box(out, 0, 8.5, -hz - 0.2, hx * 0.58, 1.1, 0.12, glass);
  for (int i = 0; i < 6; i++) box(out, 0, 0.2 + i * 0.2, -hz - 1.4 + i * 0.01 - (6 - i) * 0.4 + 2.4, hx * 0.3, 0.1, 0.4, grey);  // steps
  box(out, 0, 4, -hz - 0.1, hx * 0.1, 2.6, 0.12, hex("#2d2b29"));  // the door
}

// buildings.ts:79 — archivesParis
inline void archivesParis(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 29; s.roof = hex("#86857f"); s.base = plinth(1, "#8d8a82");
  Tier t1; t1.to = 8; t1.face = face(FaceKind::curtain, "#c9c4b8", "#5c7480", 3, 0.25, 4, 0.25, "metal");
  Tier t2; t2.to = 1; t2.face = face(FaceKind::punched, "#d6d0c0", "#2c3033", 6, 0.9, 4.8, 0.3, "concrete"); t2.inset = 0.6;
  s.tiers = {t1, t2};
  s.crown = parapet(1.1, "#b3ada0"); s.penthouse = 1;
  make(out, fit, s);
}

// buildings.ts:89 — fondationEtatsUnis
inline void fondationEtatsUnis(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 19; s.roof = hex("#4c5359");
  Tier t; t.to = 15; t.face = face(FaceKind::punched, "#b5573d", "#e9e7e0", 3.2, 0.62, 3.4, 0.35, "brick");
  TierCornice tc; tc.depth = 0.5; tc.height = 0.6; tc.colour = hex("#ebe8de"); t.cornice = tc;
  s.tiers = {t};
  CornicePlace cp; cp.at = 3.4; cp.depth = 0.25; cp.height = 0.35; cp.colour = hex("#ebe8de"); s.cornices = {cp};
  Crown c; c.kind = "hip"; c.height = 4.2; c.inset = 2.2; c.colour = hex("#4c5359"); c.material = "metal"; c.dormers = 6;
  s.crown = c;
  tower(out, fit, s);
  const double hz = fit.hz;
  const Rgb wh = hex("#efece2");
  for (double dx : {-0.55, 0.0, 0.55}) box(out, dx * fit.hx, 7, -hz - 0.35, 1.1, 5, 0.4, wh);  // three white stucco bays on the front, two storeys each
  box(out, 0, 3.7, -hz - 1.3, 2.4, 0.15, 1.1, hex("#ebe8de"));                                   // porch slab
  for (double dx : {-1.6, 1.6}) box(out, dx, 1.9, -hz - 1.6, 0.2, 1.8, 0.2, wh);                 // its piers
}

// buildings.ts:101 — heronBuilding
inline void heronBuilding(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 68; s.roof = hex("#6e6f70"); s.base = plinth(6, "#3b3d3f");
  Tier t1; t1.to = 0.8; t1.face = face(FaceKind::curtain, "#2a2d30", "#4d6270", 1.5, 0.45, 3.4, 0.25, "metal");
  Tier t2; t2.to = 1; t2.face = face(FaceKind::curtain, "#2a2d30", "#4d6270", 1.5, 0.45, 3.4, 0.25, "metal"); t2.inset = 3;
  s.tiers = {t1, t2};
  s.crown = parapet(1.2, "#2c2e30"); s.penthouse = 2;
  make(out, fit, s);
}

// buildings.ts:111 — woodUp
inline void woodUp(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 50; s.roof = hex("#7a6a58"); s.base = plinth(4, "#3f3b36");
  Tier t1; t1.to = 0.85; t1.face = face(FaceKind::fins, "#b98b58", "#5f7078", 1.2, 0.6, 3, 0.35, "metal");
  Tier t2; t2.to = 1; t2.face = face(FaceKind::fins, "#b98b58", "#5f7078", 1.2, 0.6, 3, 0.35, "metal"); t2.inset = 2.5;
  s.tiers = {t1, t2};
  s.crown = parapet(1.1, "#8e6b44"); s.penthouse = 1;
  make(out, fit, s);
}

// buildings.ts:121 — boisLePretre
inline void boisLePretre(MeshBuilder& out, const Fit& fit) {
  std::optional<Ring> ring;
  if (fit.ring && fit.ring->size() >= 3) ring = *fit.ring;
  Fit core = fit;
  if (ring) core.ring = insetRing(*ring, 1.6);
  TowerSpec s1;
  s1.height = 51; s1.roof = hex("#7d7e7c");
  Tier t1; t1.to = 1; t1.face = face(FaceKind::punched, "#d3d0c6", "#4a5459", 3.2, 0.7, 3.0, 0.3, "concrete"); s1.tiers = {t1};
  s1.crown = parapet(0.6, "#b4b2a8");
  tower(out, core, s1);
  TowerSpec s2;
  s2.height = 51; s2.roof = hex("#9aa4a8"); s2.base = plinth(3.2, "#555a5c");
  Tier t2; t2.to = 1; t2.face = face(FaceKind::bands, "#e7eaea", "#a9c3cf", 4, 0.2, 3.0, 0.5, "metal"); t2.face.continuous = false; s2.tiers = {t2};
  s2.crown = parapet(1, "#c9cfd1"); s2.crown->material = "metal";
  tower(out, fit, s2);
}

// buildings.ts:133 — vaugirardSlab (montsud)
inline void vaugirardSlab(MeshBuilder& out, const Fit& fit) { dubuissonSlab(out, fit, MONTSUD_VAUGIRARD); }

}  // namespace batch11_buildings

}  // namespace geo
