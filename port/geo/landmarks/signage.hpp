// landmarks/signage.ts — sign(): the TS `sign(out, spec, where)` pushes a PlacedSign onto `out.signs` and draws NOTHING into the mesh (the
// renderer realises it as its own distance-gated texture mesh). There is no such channel in geo::MeshBuilder, so `sign()` is a documented
// no-op here, as the Ferry Building's was: a `word` on a civic entry changes no geometry. The types are the TS shapes a caller fills in.
// Model of the TS arithmetic (`place()`, signage.ts) is not ported: nothing here reads a PlacedSign.
#pragma once
#include <optional>
#include <string>
#include "models.hpp"

namespace geo {

// signage.ts:~120 — SignSpec (only the fields a builder sets)
struct SignSpec {
  std::string type, text, face, lit;  // type 'flat' | 'extruded'; lit 'none' | 'front' | 'back' | 'self'
  double h = 0;
  std::optional<Rgb> colour, panel, halo;
  std::optional<double> standoff, w, tracking;
};
// signage.ts: SignPlace — on edge `edge` of `ring`, centre y; or at a point
struct SignPlace { std::vector<P2> ring; int edge = 0; double y = 0; std::optional<double> along; };

// signage.ts:~190 — records a sign on `out.signs`: no geometry, so nothing to do here.
inline void sign(MeshBuilder& /*out*/, const SignSpec& /*spec*/, const SignPlace& /*where*/) {}

}  // namespace geo
