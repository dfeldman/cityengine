// lmT16: fourThirtyCalifornia (sf/districts/fidi-2.ts:46) and t4b136_135620233 (sf/downtown-t4.ts:2014). Names live in geo::lmt16::t4_ts.
#pragma once
#include <string>
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "sf_recipes.hpp"
#include "sf_lmt2_common.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lmt16 {
namespace t4_ts {

// fidi-2.ts:46
inline void fourThirtyCalifornia(MeshBuilder& out, const Fit& fit) {
  sf_recipes::RecipeOverrides o;
  o.height = 89; o.wall = Rgb{0.68, 0.6, 0.5}; o.glass = Rgb{0.24, 0.27, 0.3}; o.base = 7;
  Fit f = fit;
  f.ring = offsetRing(towerRing(fit), -1.2);
  sf_recipes::fromRecipe("chicago-block", o)(out, f);
}

// downtown-t4.ts:2014
inline void t4b136_135620233(MeshBuilder& out, const Fit& fit) {
  const Rgb BRICK{0.46, 0.23, 0.18}, STONE{0.84, 0.8, 0.7}, TILE{0.45, 0.25, 0.2};
  TowerSpec sp; sp.height = 23;
  { BaseSpec b; b.height = 4;
    b.face.kind = FaceKind::punched; b.face.wall = STONE; b.face.glass = Rgb{0.16, 0.18, 0.2}; b.face.pitch = 3.4; b.face.floor = 4; b.face.solid = 0.5; b.face.depth = 0.5; b.face.arched = true; b.face.material = "ashlar";
    sp.base = b; }
  { Tier t; t.to = 0.82;
    t.face.kind = FaceKind::punched; t.face.wall = BRICK; t.face.glass = Rgb{0.2, 0.22, 0.26}; t.face.pitch = 3; t.face.floor = 3.6; t.face.solid = 0.45; t.face.depth = 0.5; t.face.arched = true; t.face.material = "brick";
    TierCornice c; c.depth = 0.6; c.height = 0.5; c.colour = STONE; t.cornice = c;
    sp.tiers.push_back(t); }
  { Tier t; t.to = 1;
    t.face.kind = FaceKind::punched; t.face.wall = BRICK; t.face.glass = Rgb{0.2, 0.22, 0.26}; t.face.pitch = 3; t.face.floor = 3.4; t.face.solid = 0.6; t.face.depth = 0.4; t.face.material = "brick";
    sp.tiers.push_back(t); }
  { Crown c; c.kind = "hip"; c.height = 3; c.inset = -0.6; c.colour = TILE; c.material = "tile"; sp.crown = c; }
  tower(out, fit, sp);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 180));
  const double n = jsMax(4, jsRound(e.L / 2.6));
  ColonnadeOpts co; co.radius = 0.3; co.out = 0.5; co.colour = STONE; co.material = "concrete";
  colonnade(out, e.a, e.b, 18.9, 3.6, n, co);
}

}  // namespace t4_ts

inline bool hasT4(const std::string& k) { return k == "fourThirtyCalifornia" || k == "t4b136_135620233"; }
inline bool buildT4(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "fourThirtyCalifornia") t4_ts::fourThirtyCalifornia(out, fit);
  else if (k == "t4b136_135620233") t4_ts::t4b136_135620233(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
