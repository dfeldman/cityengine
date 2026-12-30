// landmarks/paris/batch9/towers.ts — batch 9's towers, line-by-line. `// batch9/towers.ts:N` tags on every block.
// The 7 ready rows: pullmanMontparnasse, superChapelle, tourAlbert, tourMercuriales, tourItalie37, tourVandrezanne, tourSequana.
// File-local names live in geo::batch9_towers_ts. Side channels: none of these builders calls sign()/clocks/water.
#pragma once
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace batch9_towers_ts {  // towers.ts file-local names
// towers.ts:15 — face(kind, wall, glass, pitch, solid, floor, depth = 0.3, material = 'concrete')
inline TowerFace face(FaceKind kind, const std::string& wall, const std::string& glass, double pitch, double solid, double floor,
                      double depth = 0.3, const std::string& material = "concrete") {
  TowerFace f;
  f.kind = kind; f.wall = hex(wall); f.glass = hex(glass); f.pitch = pitch; f.solid = solid; f.floor = floor; f.depth = depth; f.material = material;
  return f;
}
// towers.ts:17 — cont(f) = { ...f, continuous: true }
inline TowerFace cont(TowerFace f) { f.continuous = true; return f; }
// towers.ts:18 — make(spec) = (out, fit) => tower(out, fit, spec)
inline void make(MeshBuilder& out, const Fit& fit, const TowerSpec& spec) { tower(out, fit, spec); }
// towers.ts:19 — plinth(h, c) = { height: h, face: blank concrete face of colour c }
inline BaseSpec plinth(double h, const std::string& c) {
  BaseSpec b; b.height = h; b.face.kind = FaceKind::blank; b.face.wall = hex(c); b.face.material = "concrete";
  return b;
}
// the parapet crown (kind 'parapet', height, colour; no material)
inline Crown parapet(double height, const std::string& colour) {
  Crown c; c.kind = "parapet"; c.height = height; c.colour = hex(colour);
  return c;
}
// a one-tier spec's tier list (tiers: [{ to: 1, face }])
inline std::vector<Tier> tier1(const TowerFace& f) {
  Tier t; t.to = 1; t.face = f;
  return {t};
}
}  // namespace batch9_towers_ts

namespace batch9_towers {
using namespace batch9_towers_ts;

// towers.ts:22 — pullmanMontparnasse
inline void pullmanMontparnasse(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 116; s.roof = hex("#8d8d8a"); s.base = plinth(5, "#6f6e6a");
  s.tiers = tier1(cont(face(FaceKind::fins, "#fbfbf8", "#0f1215", 3.0, 0.68, 3.8, 0.3, "stucco")));
  Crown c; c.kind = "stepped"; c.steps = 2; c.height = 5; c.inset = 3.5; c.face = face(FaceKind::blank, "#dedcd6", "#444", 3, 0.5, 3);
  s.crown = c; s.penthouse = 1;
  make(out, fit, s);
}

// towers.ts:30 — superChapelle
inline void superChapelle(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 78; s.roof = hex("#85837d"); s.base = plinth(4, "#8f8b81");
  s.tiers = tier1(face(FaceKind::punched, "#d9d3c5", "#56606a", 3, 0.62, 2.8));
  s.crown = parapet(1.2, "#bdb8aa"); s.penthouse = 1;
  make(out, fit, s);
}

// towers.ts:37 — albertFace
inline TowerFace albertFace() { return face(FaceKind::punched, "#fbfaf6", "#7d929d", 3.4, 0.42, 3.0, 0.3, "stucco"); }
// towers.ts:38 — tourAlbert
inline void tourAlbert(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 66; s.roof = hex("#6e7072"); s.base = plinth(3.5, "#4a4c4e");
  Tier t1; t1.to = 22; t1.face = albertFace();
  Tier t2; t2.to = 27; t2.inset = 1.2; t2.face = face(FaceKind::xbrace, "#1f2224", "#16191b", 3, 0.5, 3.6, 0.3, "metal");
  Tier t3; t3.to = 1; t3.inset = -1.2; t3.face = albertFace();
  s.tiers = {t1, t2, t3};
  // towers.ts:44 — cornices at 6 + 3k (k<7) and 30 + 3k (k<13)
  for (int k = 0; k < 7; k++) { CornicePlace p; p.at = 6 + k * 3; p.depth = 0.3; p.height = 0.4; p.colour = hex("#2a2d30"); s.cornices.push_back(p); }
  for (int k = 0; k < 13; k++) { CornicePlace p; p.at = 30 + k * 3; p.depth = 0.3; p.height = 0.4; p.colour = hex("#2a2d30"); s.cornices.push_back(p); }
  Crown c; c.kind = "parapet"; c.height = 1.6; c.colour = hex("#3c3f42"); c.material = "metal";
  s.crown = c;
  make(out, fit, s);
}

// towers.ts:55 — MERC constants (Les Mercuriales)
namespace merc_ts {
inline constexpr double glassTop = 114, crownTop = 122, mullion = 1.5, solid = 0.12, floorH = 3.4;  // floor renamed floorH (clash with std::floor)
inline const std::string frame = "#1a2029", glass = "#14233a", crown = "#121417";
}
// towers.ts:55 — tourMercuriales
inline void tourMercuriales(MeshBuilder& out, const Fit& fit) {
  using namespace merc_ts;
  TowerSpec s;
  s.height = crownTop; s.roof = hex("#5e5249");
  Tier t1; t1.to = glassTop; t1.face = face(FaceKind::curtain, frame, glass, mullion, solid, floorH, 0.15, "metal");
  Tier t2; t2.to = crownTop; t2.face.kind = FaceKind::blank; t2.face.wall = hex(crown); t2.face.material = "metal";
  s.tiers = {t1, t2};
  Crown c; c.kind = "flat";
  s.crown = c;
  make(out, fit, s);
}

// towers.ts:66 — ITALIE37 constants
namespace italie37_ts {
inline constexpr double podium = 4;
inline constexpr double slabEvery = 4 * 2.8;
}
// towers.ts:66 — tourItalie37
inline void tourItalie37(MeshBuilder& out, const Fit& fit) {
  using namespace italie37_ts;
  TowerSpec s;
  s.height = 104; s.roof = hex("#7f7b72"); s.base = plinth(podium, "#9a978e");
  Tier t; t.to = 1; t.face.kind = FaceKind::bands; t.face.wall = hex("#dcd9ce"); t.face.glass = hex("#2f3437"); t.face.pitch = 3; t.face.solid = 0.5; t.face.floor = 2.8; t.face.depth = 0.2; t.face.material = "concrete";
  s.tiers = {t};
  // towers.ts:70 — cornices: Array.from({length: 8}) at podium + slabEvery*(k+1)
  for (int k = 0; k < 8; k++) { CornicePlace p; p.at = podium + slabEvery * (k + 1); p.depth = 0.35; p.height = 0.55; p.colour = hex("#e8e5dc"); s.cornices.push_back(p); }
  Crown c; c.kind = "parapet"; c.height = 1.0; c.colour = hex("#e8e5dc"); c.material = "concrete";
  s.crown = c; s.penthouse = 3;
  make(out, fit, s);
}

// towers.ts:74 — tourVandrezanne
inline void tourVandrezanne(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 92; s.roof = hex("#82807a"); s.base = plinth(4, "#908a7e");
  s.tiers = tier1(face(FaceKind::punched, "#fbfaf6", "#6a7278", 2.4, 0.55, 2.9));
  s.crown = parapet(1.1, "#cfcabd"); s.penthouse = 1;
  make(out, fit, s);
}

// towers.ts:81 — sequanaFace
inline TowerFace sequanaFace() { return face(FaceKind::bands, "#24425a", "#58b0e6", 1.5, 0.2, 4.2, 0.3, "metal"); }
// towers.ts:82 — tourSequana (outline thinned to 16 points: simplifyRing(ring, 7, 0.14))
inline void tourSequana(MeshBuilder& out, const Fit& fit) {
  std::optional<Ring> ring;
  if (fit.ring) ring = simplifyRing(*fit.ring, 7, 0.14);
  Fit f2 = fit;
  f2.ring = ring;
  TowerSpec s;
  s.height = 100; s.roof = hex("#5b6266");
  Tier t1; t1.to = 36; t1.face = sequanaFace();
  Tier t2; t2.to = 68; t2.inset = 0.9; t2.face = sequanaFace();
  Tier t3; t3.to = 1; t3.inset = 0.9; t3.face = sequanaFace();
  s.tiers = {t1, t2, t3};
  Crown c; c.kind = "parapet"; c.height = 1.2; c.colour = hex("#2a3a44"); c.material = "metal";
  s.crown = c; s.penthouse = 1;
  tower(out, f2, s);
}

}  // namespace batch9_towers

}  // namespace geo
