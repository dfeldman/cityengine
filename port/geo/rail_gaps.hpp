// render/paris/rail-gaps.ts: openings in the park railings the city draws, where a landmark gate stands in the enclosure but OSM maps no way through it.
#pragma once
#include <cmath>
#include <functional>
#include <vector>
#include "projection.hpp"

namespace geo {
struct RailGap { double lat, lon, r; };   // r = half-width (m): a railing piece whose middle falls within it is left out
inline const std::vector<RailGap> RAIL_GAPS = {
  {48.8690557, 2.2482867, 3.2},   // Bagatelle's east gate (landmarks/paris/bois-gates.json; photos 2026-12-12)
  // (port) the glass wall along the quai Branly: OSM's way 106451247 calls it bars, so an iron fence stood in the landmark's own glass wall, and the garden's fence behind both
  {48.860866, 2.296314, 16}, {48.861032, 2.296625, 16}, {48.861162, 2.296894, 16}, {48.861317, 2.297232, 16}, {48.861450, 2.297571, 16}, {48.861562, 2.297891, 16}, {48.861686, 2.298310, 16}, {48.861789, 2.298684, 16}, {48.861812, 2.298775, 16},
};
inline std::function<bool(double, double)> railGapTest(const Projection& proj, const std::vector<RailGap>& gaps = RAIL_GAPS) {
  if (gaps.empty()) return nullptr;
  struct At { double x, z, r; };
  std::vector<At> at;
  for (const RailGap& g : gaps) { const auto p = proj.toLocal({g.lat, g.lon}); at.push_back({p.x, p.z, g.r}); }
  return [at](double x, double z) {
    for (const At& p : at) if (std::fabs(p.x - x) < p.r && std::fabs(p.z - z) < p.r && std::hypot(p.x - x, p.z - z) < p.r) return true;
    return false;
  };
}
}  // namespace geo
