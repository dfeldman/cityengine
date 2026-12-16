// landmarks/paris/palaces/drouot.ts — drouot (L'Hôtel Drouot, the auction house on the Rue Drouot: dark metal bays with ribbed
// faces, red banners in the recesses, the lobby glass at the foot). Line-by-line; `// drouot.ts:N`.
#pragma once
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_wall.hpp"

namespace geo {
namespace drouot_ts {

// drouot.ts:7-10 — constants
constexpr double HX = 35;
constexpr double HZ = 28.8;
constexpr double EAVES = 22.5;

// drouot.ts:13 — the relation's outer ring in the model's frame, its smallest jogs left out
inline const Ring PLAN = palaces::pts({
    -22.8, 28.8, -27.9, 24.5, -35, -23, -29.2, -28.8, 21.9, -28.8, 21.9, -12.4, 35, -12.2, 34.5, 25.3, 33.5, 27.1, 9.6, 26, 9.6, 28.3,
});

// drouot.ts:17 Tones
struct Tones { Rgb metal, rib, stone, glass, red, white; };

// drouot.ts:43 front
inline void front(MeshBuilder& out, const palaces::Wall& w, const Tones& t) {
  (void)out;
  const palaces::Bays bays = palaces::baysOf(w.L, 8.4, 0.6);
  // the lobby's glass along the foot, under its beam
  w.rect(0, w.L, 0, 3.7, t.glass, 0.1);
  for (double u = 0.6; u < w.L; u += 2.1) w.rect(u - 0.05, u + 0.05, 0, 3.7, t.metal, 0.13);
  w.slab(0, w.L, 3.7, 4.5, 0.35, shade(t.metal, 0.8), 0);
  // the pale wall the bays stand in front of
  w.rect(0, w.L, 4.5, EAVES, t.stone, 0.1);
  for (size_t i = 0; i < bays.mids.size(); i++) {
    const double m = bays.mids[i];
    const double hw = bays.step * 0.33;
    w.slab(m - hw, m + hw, 4.5, EAVES - 0.2, 1.1, t.metal, 0);
    // the ribs, close, in pairs, standing out from the bay
    for (double u = -hw + 0.32; u < hw - 0.1; u += 0.62) w.slab(m + u - 0.1, m + u + 0.1, 4.8, EAVES - 3.2, 1.28, t.rib, 0);
    // the slot of glass down its middle
    w.rect(m - 0.5, m + 0.5, 5, EAVES - 3.4, t.glass, 1.3);
    // the row of upright ovals across its head
    for (int k = -2; k <= 2; k++) w.arch(m + k * 0.92, EAVES - 2.75, 0.56, 1.5, t.glass, 1.12);
    // the banners in the recess beside it
    if (i + 1 < bays.mids.size() && i % 2 == 0) {
      const double u = m + bays.step / 2;
      w.slab(u - 0.56, u + 0.56, 6.2, 18.6, 0.7, t.red, 0);
      w.disc(u, 15.6, 0.46, t.white, 0.72);
    }
  }
  w.slab(-0.1, w.L + 0.1, EAVES - 0.3, EAVES, 0.5, shade(t.metal, 0.75), 0);
}

// drouot.ts:30 draw
inline void draw(MeshBuilder& out) {
  const palaces::Pal p = palaces::palette("#cfc6b2", "#4a4d4f");
  const Tones t{hex("#46494b"), hex("#6d7174"), p.stone, {0.19, 0.22, 0.24}, hex("#a5262c"), hex("#e6e1d4")};
  palaces::ExtrudeOpts eo;
  eo.eaves = EAVES;
  eo.storeys = {palaces::Storey{4, 2}, palaces::Storey{8, 2}, palaces::Storey{12, 2}, palaces::Storey{16, 2}};
  eo.bay = 3.6;
  eo.win = 1.5;
  eo.rise = 1.8;
  eo.inset = 2.2;
  eo.dormers = false;
  palaces::extrude(out, {PLAN}, p, eo);
  // ---- the two metal fronts, in ring order
  front(out, palaces::wallOn(out, P2{-29.2, -28.8}, P2{21.9, -28.8}), t);
  front(out, palaces::wallOn(out, P2{-27.9, 24.5}, P2{-35, -23}), t);
  // ---- the cut corner: the door under the canopy
  const palaces::Wall c = palaces::wallOn(out, P2{-35, -23}, P2{-29.2, -28.8});
  c.rect(0, c.L, 0, EAVES, shade(t.metal, 0.9), 0.08);
  c.rect(0.5, c.L - 0.5, 0.1, 3.7, t.glass, 0.12);
  c.slab(-1.4, c.L + 1.4, 3.7, 4.5, 2.6, t.red, 0);
  c.slab(-1.2, c.L + 1.2, 4.5, 5, 2, shade(t.red, 0.8), 0);
  for (const double y : {7.0, 10.5, 14.0, 17.5}) c.rect(1, c.L - 1, y, y + 2.2, t.glass, 0.12);
}

}  // namespace drouot_ts

// drouot.ts:21 drouot
inline void drouot(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, drouot_ts::HX, drouot_ts::HZ, [](MeshBuilder& q) { drouot_ts::draw(q); });
}

}  // namespace geo
