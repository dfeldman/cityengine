#pragma once
// free_tents.hpp — the market stalls as the camera's obstacles (FreeTile::veils): where city_clutter.hpp layStalls puts them. For the eye only: nothing here stops a wheel.
#include "../city_state.hpp"
#include "../street_extras.hpp"
#include "free_world.hpp"
namespace geo {
namespace ride {
TUNE(double, TENT_R, 1.75); TUNE(double, TENT_LOW, 1.95); TUNE(double, TENT_HIGH, 3.1);   // metres: a stall's cloth, as a round thing
inline void openTents(FreeTile& f, City& c, const TileData& t, const std::string& key) {
  const auto row = [&](double cx, double cz, double h, double n) {
    const double ax = std::sin(h), az = std::cos(h);
    for (double i = 0; i < n; i++) for (double side : {0.0, 1.0}) {
      const double d = (i - (n - 1) / 2) * ms::ROW_PITCH, off = (side - 0.5) * ms::ROW_GAP, x = cx + ax * d + az * off, z = cz + az * d - ax * off; bool road = false;
      for (const auto& e : f.edges) { const double dx = e.bx - e.ax, dz = e.bz - e.az, L = dx * dx + dz * dz, u = L > 0 ? std::clamp(((x - e.ax) * dx + (z - e.az) * dz) / L, 0.0, 1.0) : 0; if (e.half > 2 && std::hypot(x - e.ax - dx * u, z - e.az - dz * u) < e.half) { road = true; break; } }
      if (!road) f.veils.push_back({(float)x, (float)z, (float)TENT_R, (float)TENT_LOW, (float)TENT_HIGH, NAN, true});
    }
  };
  if (c.proj) for (const auto& m : ms::handMarketsOf(c.regionId)) { const Point p = c.proj->toLocal({m.lat, m.lon}); if (City::keyAt(p.x, p.z) == key) row(p.x, p.z, m.bearing ? *m.bearing : c.streetBearing(p.x, p.z), m.n); }
  for (const PackedFurniture& q : t.furniture) if (q.kind == "market") row(q.x, q.z, c.streetBearing(q.x, q.z), 8 + std::fmod(std::fabs(std::round(q.x * 13 + q.z * 29)), 9));
}
}  // namespace ride
}  // namespace geo
