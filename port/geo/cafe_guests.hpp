// cafe_guests.hpp — PORT-ONLY. San Francisco's pavement tables (us_furniture.hpp cafeSet, furniture_marks.hpp cafe) stood empty in the TypeScript. Of the furniture a tile has noted,
// every metal chair drawn up to a table may have a guest: listed as terraces.hpp lists the taken chairs of Paris, and something stands on the table before him.
#pragma once
#include <cmath>
#include "furniture_marks.hpp"
#include "tune.hpp"
namespace geo {
TUNE(double, CAFE_TABLE_TAKEN, .55); TUNE(double, CAFE_CHAIR_TAKEN, .8); TUNE(double, CAFE_DISH_IN, .15);      // how many tables have guests; how many chairs of those; the dish from the table's middle, m
/** how thick a piece of furniture is for somebody walking past it; 0: he need not mind it */
inline float postRadius(int k) {
  using namespace fine; switch (k) { case POTELET: case STEEL_BOLLARD: return .07f; case CABINET_DOUBLE: case CABINET_SINGLE: return .45f; case METER: return .12f; case HYDRANT: return .20f; case BISTRO_TABLE: return .31f; case BISTRO_CHAIR: case METAL_CHAIR: return .26f; case CHAIR: case ARMCHAIR: case RECLINER: return .32f; case CAGE_BIN: case HOOP_BIN: case DOWNTOWN_BIN: case BIG_BELLY: case POSTE_BOX: case USPS_BOX: case HORODATEUR: return .32f; default: return k >= PLANTER && k < CAGE_BIN ? .45f : 0; }
}
/** seat(x, y, z, yaw, table x, y, z) for each guest; the dishes join the marks */
template <class Seat> inline int cafeGuests(std::vector<fine::Mark>& marks, const Seat& seat) {
  const size_t n = marks.size(); int seated = 0; const auto dice = [](double a, double b) { const double q = std::sin(a * 12.9898 + b * 78.233) * 43758.5453; return q - std::floor(q); };
  for (size_t t = 0; t < n; t++) { const fine::Mark T = marks[t]; if (T.kind != fine::BISTRO_TABLE || dice(T.x, T.z) >= CAFE_TABLE_TAKEN) continue;
    for (size_t k = 0; k < n; k++) { const fine::Mark c = marks[k]; if (c.kind != fine::METAL_CHAIR) continue; const double dx = c.x - T.x, dz = c.z - T.z, d = std::hypot(dx, dz); if (d > .85 || d < .3 || std::fabs(c.y - T.y) > .3 || -(dx * std::sin(c.yaw) + dz * std::cos(c.yaw)) < d * .7) continue;      // (it must look at the table)
      const double u = dice(c.x * 7.1, c.z * 3.7); if (u >= CAFE_CHAIR_TAKEN) continue; seat(c.x, c.y, c.z, c.yaw, T.x, T.y, T.z); seated++;
      fine::Mark q; q.kind = fine::DISH + (int)(dice(c.z, c.x) * 4.999); q.x = T.x + dx / d * CAFE_DISH_IN; q.y = T.y; q.z = T.z + dz / d * CAFE_DISH_IN; q.yaw = c.yaw; marks.push_back(q); } }
  return seated;
}
}  // namespace geo
