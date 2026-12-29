// surfaces/plaza.hpp — plazas are the ground itself made even: inside its polygon the height field is the fitted plane. It runs out over a
// narrow rim outside, and yields to every carriageway at its kerb. Where the field lies far off the plane there is a wall or a terrace: the
// field stays. The one hook is Terrain::plaza, so whoever asks the terrain (drawn ground, rider, people, props, shadows) gets the same answer.
#pragma once
#include <functional>
#include "surfaces.hpp"

namespace geo {
namespace surfaces {
TUNE(bool, PLAZAS, false);
TUNE(double, RIM, 1.5);         // m outside in which the plane runs out
TUNE(double, SEAM, 1.5);        // m on either side of the line between two planes in which one becomes the other
TUNE(double, SEAM_MOST, 0.3);   // m: a plane further than this off the ground does not reach over its edge
TUNE(double, ROAD_FADE, 3.0);   // m from a kerb in which the road's level becomes the plane; more where they lie further apart:
TUNE(double, ROAD_RUN, 10);     // m for each metre between them,
TUNE(double, ROAD_FAR, 8.0);    // up to this (surf/plazas.py NEAR)
TUNE(double, PLAZA_MOST, 0.9);  // m: moved in full up to this,
TUNE(double, PLAZA_NEVER, 1.5); // from this on not at all

inline double soft(double u) { u = std::clamp(u, 0., 1.); return u * u * (3 - 2 * u); }

/** how much of a difference is still the same ground: 1 to 0 */
inline double same(double off, double most, double never) { return 1 - soft((std::fabs(off) - most) / (never - most)); }

/** the nearest carriageway of a plaza's: metres beyond its kerb, and its height there */
struct Kerb { double d = 1e9, y = 0; };
inline void kerb(const Surface& s, double x, double z, Kerb& k) {
  for (const Road& r : s.roads) {
    const auto [d2, t] = Surface::toLine(x - s.x, z - s.z, r.ax, r.az, r.bx, r.bz);
    if (const double d = std::sqrt(d2) - r.reach; d < k.d) k = {d, r.ya + (r.yb - r.ya) * t};
  }
}

/** the ground at a place, h: what it is without the plazas */
inline double plazaGround(const Surfaces& all, double x, double z, double h) {
  const double R = std::max((double)RIM, (double)SEAM); double sum = 0, weight = 0, most = 0; Kerb k;
  for (const auto& p : all.near(x, z)) {
    const Surface& s = *p; if (s.kind != Kind::Plaza || !s.near(x, z, R)) continue;
    const double d = s.outside(x, z, R), y = s.plane(x, z); if (d >= R) continue;
    const double mine = d > 0 ? same(y - h, SEAM_MOST, 2 * SEAM_MOST) : 1;      // a neighbour on another level is behind a wall
    const double w = soft(1 - d / SEAM) * mine;
    sum += w * y; weight += w; most = std::max(most, soft(1 - d / RIM) * mine); kerb(s, x, z, k);
  }
  if (weight < 1e-6 || most <= 0 || k.d <= 0) return h;
  double y = sum / weight;
  if (k.d < ROAD_FAR) {
    const double up = k.y - y, run = std::clamp(std::fabs(up) * ROAD_RUN, (double)ROAD_FADE, (double)ROAD_FAR);
    y += up * (1 - soft(k.d / run)) * same(up, PLAZA_MOST, PLAZA_NEVER);
  }
  return h + (y - h) * most * same(y - h, PLAZA_MOST, PLAZA_NEVER);
}

/** the hook for Terrain::plaza; empty when switched off or when the city has no list */
inline std::function<double(double, double, double)> plazas(const std::string& v3) {
  if (!PLAZAS) return nullptr;
  auto f = open(v3); if (f->empty()) return nullptr;
  auto s = std::make_shared<Surfaces>(std::move(f));
  return [s](double x, double z, double h) { return plazaGround(*s, x, z, h); };
}

}  // namespace surfaces
}  // namespace geo
