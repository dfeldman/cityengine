// paris/industrial/porcelainerie-clignancourt.ts — porcelaineriesClignancourt, line by line.
// `// porcelainerie-clignancourt.ts:N` tags on every block. File-local names live in geo::porcelaine_ts.
#pragma once
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "paris_monuments_common.hpp"

namespace geo {

namespace porcelaine_ts {  // the TS file-local names

// porcelainerie-clignancourt.ts:14 — the building's numbers
inline constexpr double STOREYS = 5, STOREY_H = 3.2, GROUND_H = 4.0;
inline constexpr double WIN_W = 1.1, WIN_H = 1.9, WIN_PITCH = 3.2;
inline constexpr double CORNICE_H = 0.5, PARAPET_H = 0.9;
inline constexpr double CHIMNEY_X = 3.5, CHIMNEY_Z = 3.0, CHIMNEY_R = 0.9, CHIMNEY_H = 14;
inline constexpr double MIN_WALL = 3;

// porcelainerie-clignancourt.ts:28
inline const Rgb BRICK{0.62, 0.34, 0.26}, STONE{0.74, 0.7, 0.62}, GLASS{0.2, 0.23, 0.27}, ROOF{0.3, 0.3, 0.32};

// porcelainerie-clignancourt.ts:33
inline const std::vector<double> RAW = {
    -13.7, -12.5, 8.1, -14.2, 9.3, -4.7, -2.2, -4.0, -1.0, 9.2, 1.9, 9.0, 1.5, 2.3, 3.5, 2.2, 3.1, -2.5, 7.8, -2.7, 8.0, 0.2,
    9.9, 0.1, 11.7, 14.7, 3.0, 15.1, -5.1, 15.5, -6.0, -1.5, -6.5, -1.4, -7.1, -6.4, -12.9, -6.1,
};
inline constexpr double BX0 = -13.7, BX1 = 11.7, BZ0 = -14.2, BZ1 = 15.5;
// porcelainerie-clignancourt.ts:38 — the design half-extents (outline's bounding box), the plan recentred on it
inline constexpr double HX = (BX1 - BX0) / 2;
inline constexpr double HZ = (BZ1 - BZ0) / 2;
inline Ring plan() {
  std::vector<double> v;
  for (size_t i = 0; i < RAW.size(); i++) v.push_back(i % 2 == 0 ? RAW[i] - (BX0 + BX1) / 2 : RAW[i] - (BZ0 + BZ1) / 2);
  return monuments::ring(v);
}

// porcelainerie-clignancourt.ts:44
inline constexpr double HEIGHT = GROUND_H + (STOREYS - 1) * STOREY_H;

// porcelainerie-clignancourt.ts:50
inline void draw(MeshBuilder& out) {
  using monuments::archesOn;
  using monuments::band;
  const Ring PLAN = plan();
  monuments::walls(out, PLAN, 0, HEIGHT, BRICK, &ROOF);
  band(out, PLAN, 0, 0.6, 0.15, STONE);                                  // plinth
  for (int s = 1; s < STOREYS; s++) band(out, PLAN, GROUND_H + (s - 1) * STOREY_H - 0.15, 0.3, 0.1, shade(STONE, 0.95));
  band(out, PLAN, HEIGHT - CORNICE_H, CORNICE_H, 0.35, STONE);           // cornice
  band(out, PLAN, HEIGHT, PARAPET_H, 0.0, shade(BRICK, 0.9));            // parapet
  archesOn(out, PLAN, 0.8, WIN_W + 0.4, GROUND_H - 1.4, WIN_PITCH, GLASS, MIN_WALL);
  for (int s = 1; s < STOREYS; s++) {
    archesOn(out, PLAN, GROUND_H + (s - 1) * STOREY_H + 0.7, WIN_W, WIN_H, WIN_PITCH, GLASS, MIN_WALL);
  }
  box(out, CHIMNEY_X, HEIGHT + CHIMNEY_H / 2, CHIMNEY_Z, CHIMNEY_R, CHIMNEY_H / 2, CHIMNEY_R, shade(BRICK, 0.85), FIXED);
  box(out, CHIMNEY_X, HEIGHT + CHIMNEY_H, CHIMNEY_Z, CHIMNEY_R + 0.2, 0.25, CHIMNEY_R + 0.2, STONE, FIXED);
}

}  // namespace porcelaine_ts

// porcelainerie-clignancourt.ts:46
inline void porcelaineriesClignancourt(MeshBuilder& out, const Fit& fit) {
  monuments::fitted(out, fit, porcelaine_ts::HX, porcelaine_ts::HZ, [](MeshBuilder& q) { porcelaine_ts::draw(q); });
}

}  // namespace geo
