// landmarks/paris/batch10/towers.ts — batch 10's towers, line-by-line. `// batch10/towers.ts:N` tags on every block.
// The 5 ready rows: tourVandrezanne2, tourQuaiSeine, tourBlanqui, tourBred, tourBoisLePretre, marriottRiveGauche (6 builders
// in the file; the Boulogne-free tourFetes lives in fetes.ts). File-local names live in geo::batch10_towers_ts.
// Side channels: none of these builders calls sign()/clocks/water, so there are no no-ops here.
#pragma once
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace batch10_towers_ts {  // towers.ts file-local names
// towers.ts:17 — face(kind, wall, glass, pitch, solid, floor, depth = 0.3, material = 'concrete')
inline TowerFace face(FaceKind kind, const std::string& wall, const std::string& glass, double pitch, double solid, double floor,
                      double depth = 0.3, const std::string& material = "concrete") {
  TowerFace f;
  f.kind = kind; f.wall = hex(wall); f.glass = hex(glass); f.pitch = pitch; f.solid = solid; f.floor = floor; f.depth = depth; f.material = material;
  return f;
}
// towers.ts:19 — make(spec) = (out, fit) => tower(out, fit, spec)
inline void make(MeshBuilder& out, const Fit& fit, const TowerSpec& spec) { tower(out, fit, spec); }
// a one-tier spec's tier list (tiers: [{ to: 1, face }])
inline std::vector<Tier> tier1(const TowerFace& f) {
  Tier t; t.to = 1; t.face = f;
  return {t};
}
// the parapet crown (kind 'parapet', height, colour)
inline Crown parapet(double height, const std::string& colour) {
  Crown c; c.kind = "parapet"; c.height = height; c.colour = hex(colour);
  return c;
}
}  // namespace batch10_towers_ts

namespace batch10_towers {
using namespace batch10_towers_ts;

// towers.ts:22 — tourVandrezanne2
inline void tourVandrezanne2(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 91; s.roof = hex("#8a8985");
  BaseSpec b; b.height = 7; b.face = face(FaceKind::curtain, "#3d4348", "#4d6270", 2.2, 0.3, 3.5, 0.2, "metal");
  s.base = b;
  s.tiers = tier1(face(FaceKind::punched, "#fbfaf6", "#2f353a", 3.2, 0.48, 3, 0.4, "stucco"));
  s.crown = parapet(1.1, "#e8e6df"); s.penthouse = 1;
  make(out, fit, s);
}

// towers.ts:30 — tourQuaiSeine
inline void tourQuaiSeine(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 93; s.roof = hex("#8a8985");
  s.tiers = tier1(face(FaceKind::punched, "#fbfaf6", "#4f5a63", 2.8, 0.55, 3, 0.3, "stucco"));
  Crown c; c.kind = "stepped"; c.steps = 2; c.height = 5; c.inset = 2.5; c.face = face(FaceKind::blank, "#ebe9e2", "#444", 3, 0.5, 3);
  s.crown = c; s.penthouse = 1;
  make(out, fit, s);
}

// towers.ts:37 — tourBlanqui
inline void tourBlanqui(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 66; s.roof = hex("#85817a");
  BaseSpec b; b.height = 4; b.face.kind = FaceKind::blank; b.face.wall = hex("#b3a78f"); b.face.material = "concrete";
  s.base = b;
  s.tiers = tier1(face(FaceKind::punched, "#eadcbc", "#59626a", 2.6, 0.55, 3, 0.3, "stucco"));
  s.crown = parapet(1.1, "#d6c8a6"); s.penthouse = 1;
  make(out, fit, s);
}

// towers.ts:44 — tourBred
inline void tourBred(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 63; s.roof = hex("#8a8985");
  BaseSpec b; b.height = 8; b.face.kind = FaceKind::blank; b.face.wall = hex("#bdb29c"); b.face.material = "concrete";
  s.base = b;
  s.tiers = tier1(face(FaceKind::punched, "#fbfaf6", "#3f484f", 1.5, 0.5, 3.9, 0.2, "stucco"));
  s.crown = parapet(1.2, "#e4e2da"); s.penthouse = 1;
  make(out, fit, s);
}

// towers.ts:51 — tourBoisLePretre
inline void tourBoisLePretre(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 51; s.roof = hex("#9a9a96");
  s.tiers = tier1(face(FaceKind::curtain, "#e6e8e6", "#9fb2b8", 2.4, 0.4, 3, 0.2, "metal"));
  s.crown = parapet(1.0, "#cfd2d0");
  make(out, fit, s);
}

// towers.ts:58 — marriottRiveGauche
inline void marriottRiveGauche(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 54; s.roof = hex("#85837d");
  s.tiers = tier1(face(FaceKind::bands, "#d8d2c4", "#4d5a63", 3, 0.5, 3));
  s.crown = parapet(1.1, "#bdb8aa"); s.penthouse = 1;
  make(out, fit, s);
}

}  // namespace batch10_towers

}  // namespace geo
