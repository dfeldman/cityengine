// near_test.hpp — a question "is x, z near one of these places?": a square first, then the circle. For short lists.
#pragma once
#include <cmath>
#include <functional>
#include <vector>
#include "projection.hpp"

namespace geo {
struct NearSpot { LatLon at; double r = 0; };   // r in m

/** no places: no function (the callers ask `if (test)`) */
inline std::function<bool(double, double)> nearTest(const Projection& proj, const std::vector<NearSpot>& spots) {
  if (spots.empty()) return nullptr;
  struct At { double x, z, r; };
  std::vector<At> at;
  for (const NearSpot& s : spots) { const auto p = proj.toLocal(s.at); at.push_back({p.x, p.z, s.r}); }
  return [at](double x, double z) {
    for (const At& p : at)
      if (std::fabs(p.x - x) < p.r && std::fabs(p.z - z) < p.r && std::hypot(p.x - x, p.z - z) < p.r) return true;
    return false;
  };
}
inline std::function<bool(double, double)> nearTest(const Projection& proj, const std::vector<LatLon>& places, double r) {
  std::vector<NearSpot> spots;
  for (const LatLon& p : places) spots.push_back({p, r});
  return nearTest(proj, spots);
}
}  // namespace geo
