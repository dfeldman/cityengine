// dry_ground.hpp — where the grass is summer gold, not green: the package's dry zones (game.ts:624) and San Francisco's unwatered hills (the TS game had only the first). The ground's colours
// (city_ground.hpp "DRY GROUND"), the blades near the eye (grass_mask.hpp type 5) and shaders/lawn.gdshaderinc (LW_GOLD) follow from it.
#pragma once
#include <cmath>
#include "city_state.hpp"
#include "city_helpers.hpp"
#include "projection.hpp"
#include "tune.hpp"
#include "places/dry_hills.hpp"
namespace geo {
TUNE(double, DRY_HILLS, 1);   // the hills' size; 0: none
inline void loadDryGround(City& c, const Json& index) {
  c.dryZones.clear(); const auto add = [&](std::vector<double> r) { City::DryZone d; d.bbox[0] = d.bbox[1] = INFINITY; d.bbox[2] = d.bbox[3] = -INFINITY; for (size_t i = 0; i + 1 < r.size(); i += 2) { d.bbox[0] = std::min(d.bbox[0], r[i]); d.bbox[2] = std::max(d.bbox[2], r[i]); d.bbox[1] = std::min(d.bbox[1], r[i + 1]); d.bbox[3] = std::max(d.bbox[3], r[i + 1]); } d.ring = std::move(r); c.dryZones.push_back(std::move(d)); };
  if (index.has("zones")) for (const Json& z : index["zones"].a) if (z["props"].has("dry") && z["props"]["dry"].b) { std::vector<double> r; for (const Json& v : z["ring"].a) r.push_back(v.n / 100); if (r.size() >= 6) add(std::move(r)); }
  if (DRY_HILLS <= 0) return; const double la = index["origin"]["lat"].n, lo = index["origin"]["lon"].n; const Projection pr(LatLon{la, lo});
  for (const auto& h : c.profile->places<places::DryHills>().hills) { const auto o = pr.toLocal(h.at); std::vector<double> r; for (int i = 0; i < 24; i++) { const double a = i * 6.283185307 / 24, q = h.radius * DRY_HILLS * (0.86 + 0.14 * std::sin(a * 3 + h.radius)); r.push_back(o.x + std::cos(a) * q); r.push_back(o.z + std::sin(a) * q); } add(std::move(r)); }
}
inline bool dryGroundAt(const City& c, double x, double z) { for (const auto& d : c.dryZones) if (x >= d.bbox[0] && x <= d.bbox[2] && z >= d.bbox[1] && z <= d.bbox[3] && pointInFlatRing(d.ring, x, z)) return true; return false; }
}
