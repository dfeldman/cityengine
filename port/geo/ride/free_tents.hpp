#pragma once
// free_tents.hpp — the market stalls as the camera's obstacles (FreeTile::veils): where city_clutter.hpp layStalls puts them. For the eye only: nothing here stops a wheel.
#include "../city_state.hpp"
#include "../street_extras.hpp"
#include "free_world.hpp"
namespace geo {
namespace ride {
TUNE(double, TENT_R, 1.75); TUNE(double, TENT_LOW, 1.95); TUNE(double, TENT_HIGH, 3.1);   // metres: a stall's cloth, as a round thing
inline void openTents(FreeTile& f, const City& c, const TileData& t, const std::string& key) {
  const auto row = [&](double cx, double cz, double h, double n) {
    const double ax = std::sin(h), az = std::cos(h);
    for (double i = 0; i < n; i++) for (double side : {0.0, 1.0}) {
      const double d = (i - (n - 1) / 2) * ms::ROW_PITCH, off = (side - 0.5) * ms::ROW_GAP, x = cx + ax * d + az * off, z = cz + az * d - ax * off; bool road = false;
      road = !ms::stallClear(t.edges, x, z); for (const auto& e : f.edges) { const double dx = e.bx - e.ax, dz = e.bz - e.az, L = dx * dx + dz * dz, u = L > 0 ? std::clamp(((x - e.ax) * dx + (z - e.az) * dz) / L, 0.0, 1.0) : 0; if (e.half > 2 && std::hypot(x - e.ax - dx * u, z - e.az - dz * u) < e.half) { road = true; break; } }
      if (!road) f.veils.push_back({(float)x, (float)z, (float)TENT_R, (float)TENT_LOW, (float)TENT_HIGH, NAN, true});
    }
  };
  const auto bearing = [&](double x, double z) {   // city_state.hpp streetBearing, from this tile's own streets (the City's lists belong to another thread)
    double best = 1e18, h = 0; for (const PackedEdge& e : t.edges) if (!e.foot) for (size_t i = 2; i + 1 < e.points.size(); i += 2) { const double ax = e.points[i - 2], az = e.points[i - 1], dx = e.points[i] - ax, dz = e.points[i + 1] - az, u = std::clamp(((x - ax) * dx + (z - az) * dz) / std::max(1e-9, dx * dx + dz * dz), 0.0, 1.0), d = std::hypot(x - ax - dx * u, z - az - dz * u); if (d < best) { best = d; h = std::atan2(dx, dz); } }
    return h;
  };
  if (c.proj) for (const auto& m : c.profile->places<places::Markets>().markets) { const Point p = c.proj->toLocal(m.at); if (City::keyAt(p.x, p.z) == key) row(p.x, p.z, m.bearing ? *m.bearing : bearing(p.x, p.z), m.stalls); }
  for (const PackedFurniture& q : t.furniture) if (q.kind == "market") row(q.x, q.z, bearing(q.x, q.z), 8 + std::fmod(std::fabs(std::round(q.x * 13 + q.z * 29)), 9));
}
}  // namespace ride
}  // namespace geo
