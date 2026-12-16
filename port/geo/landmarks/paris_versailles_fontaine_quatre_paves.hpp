// landmarks/paris/versailles/minor/fontaines-saint-louis.ts — versaillesFontaineQuatrePaves (free-standing arched pavilion). `// fontaines-saint-louis.ts:N` tags.
#pragma once
#include "paris_versailles_fontaines_common.hpp"

namespace geo {

namespace fontaine_quatre_paves_ts {
// fontaines-saint-louis.ts:22 CFG.qp: footprint side, wall height, plinth, cornice, overhang, roof parapet
constexpr double QP_W = 8.6, QP_D = 8.5, QP_WALL = 6.1, QP_PLINTH = 0.55, QP_CORNICE = 0.55, QP_OUT = 0.2, QP_TOP = 0.35;
// fontaines-saint-louis.ts:24 the niche: half-width, springing height, crown height, recess depth
constexpr double QP_NICHE_HW = 1.45, QP_NICHE_SPRING = 2.5, QP_NICHE_CROWN = 3.95, QP_NICHE_DEPTH = 0.6;
// fontaines-saint-louis.ts:26 the frieze panels beside the niche: y0, y1, width
constexpr double QP_FRIEZE_Y0 = 3.35, QP_FRIEZE_Y1 = 4.05, QP_FRIEZE_W = 2.0;
// fontaines-saint-louis.ts:26 the windows: half-width, y0, y1, x offset from the middle
constexpr double QP_WIN_HW = 0.5, QP_WIN_Y0 = 4.35, QP_WIN_Y1 = 5.65, QP_WIN_DX = 2.9;
// fontaines-saint-louis.ts:27 string courses of the ashlar: spacing (bandIn is declared in CFG but never read)
constexpr double QP_BAND = 0.62;
}  // namespace fontaine_quatre_paves_ts

// fontaines-saint-louis.ts:84-113 Fontaine des Quatre Pavés
inline void versaillesFontaineQuatrePaves(MeshBuilder& out, const Fit& fit) {
  using namespace fontaine_quatre_paves_ts;
  using namespace fontaines_saint_louis_ts;
  const double y = fit.grade.value_or(0);
  const double hw = QP_W / 2, hd = QP_D / 2;
  // fontaines-saint-louis.ts:86-88 plinth, then the body wall; the front (-z) wall carries the niche
  ash(out, -hw - 0.1, hw + 0.1, -hd - 0.1, hd + 0.1, y - 0.3, y + QP_PLINTH, shade(STONE, 0.92));
  archedWall(out, -hw, hw, -hd, 0.9, y + QP_PLINTH, y + QP_WALL, {QP_NICHE_HW, y + QP_NICHE_SPRING, y + QP_NICHE_CROWN, QP_NICHE_DEPTH}, STONE, RECESS);
  ash(out, -hw, hw, -hd + 0.9, hd, y + QP_PLINTH, y + QP_WALL, STONE);
  // fontaines-saint-louis.ts:89-95 ashlar string courses on all four sides
  for (double by = y + QP_PLINTH + QP_BAND; by < y + QP_WALL - 0.2; by += QP_BAND) {
    block(out, -hw - 0.02, hw + 0.02, -hd - 0.02, -hd + 0.0, by - 0.025, by + 0.025, DARK);
    block(out, -hw - 0.02, hw + 0.02, hd, hd + 0.02, by - 0.025, by + 0.025, DARK);
    block(out, -hw - 0.02, -hw, -hd, hd, by - 0.025, by + 0.025, DARK);
    block(out, hw, hw + 0.02, -hd, hd, by - 0.025, by + 0.025, DARK);
  }
  // fontaines-saint-louis.ts:97-107 the frieze panels either side of the niche, and the windows front, back and sides
  for (const double sx : {-1.0, 1.0}) {
    const double c = sx * (QP_NICHE_HW + 0.35 + QP_FRIEZE_W / 2);
    block(out, c - QP_FRIEZE_W / 2, c + QP_FRIEZE_W / 2, -hd - 0.08, -hd, y + QP_FRIEZE_Y0, y + QP_FRIEZE_Y1, shade(DARK, 1.0));
    window(out, sx * QP_WIN_DX, -hd, y + QP_WIN_Y0, y + QP_WIN_Y1, QP_WIN_HW, false, -1);
    window(out, sx * QP_WIN_DX, hd, y + QP_WIN_Y0, y + QP_WIN_Y1, QP_WIN_HW, false, 1);
    window(out, sx * 1.6, -hw, y + QP_WIN_Y0, y + QP_WIN_Y1, QP_WIN_HW, true, -1);
    window(out, sx * 1.6, hw, y + QP_WIN_Y0, y + QP_WIN_Y1, QP_WIN_HW, true, 1);
  }
  // fontaines-saint-louis.ts:109-112 cornice, flat roof with a low parapet, a lead sheet inside
  const double cy = y + QP_WALL;
  ash(out, -hw - QP_OUT, hw + QP_OUT, -hd - QP_OUT, hd + QP_OUT, cy, cy + QP_CORNICE, shade(STONE, 1.04));
  ash(out, -hw - QP_OUT * 0.5, hw + QP_OUT * 0.5, -hd - QP_OUT * 0.5, hd + QP_OUT * 0.5, cy + QP_CORNICE, cy + QP_CORNICE + QP_TOP, STONE);
  block(out, -hw + 0.3, hw - 0.3, -hd + 0.3, hd - 0.3, cy + QP_CORNICE + QP_TOP - 0.01, cy + QP_CORNICE + QP_TOP + 0.04, LEAD);
}

}  // namespace geo
