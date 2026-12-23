// dry_ground.hpp — where the grass is summer gold, not green: the package's dry zones (game.ts:624) and San Francisco's unwatered hills (the TS game had only the first). The ground's colours
// (city_ground.hpp "DRY GROUND"), the blades near the eye (grass_mask.hpp type 5) and shaders/lawn.gdshaderinc (LW_GOLD) follow from it.
#pragma once
#include <cmath>
#include "city_state.hpp"
#include "city_helpers.hpp"
#include "projection.hpp"
#include "tune.hpp"
namespace geo {
TUNE(double, DRY_HILLS, 1);   // the hills' size; 0: none
struct DryHill { double lat, lon, r; };   // r: m
inline const std::vector<DryHill>& dryHills() {
  static const std::vector<DryHill> H = {{37.7529, -122.4474, 520} /*Twin Peaks*/, {37.7430, -122.4142, 330} /*Bernal Heights*/, {37.7652, -122.4387, 170} /*Corona Heights*/, {37.7397, -122.4330, 420} /*Glen Canyon*/,
    {37.7190, -122.4190, 520} /*McLaren Park*/, {37.7587, -122.4720, 110} /*Grandview*/, {37.7105, -122.3900, 300} /*Bayview Hill*/, {37.7550, -122.4517, 260} /*Tank Hill side*/};
  return H;
}
inline void loadDryGround(City& c, const Json& index, const std::string& cityId) {
  c.dryZones.clear(); const auto add = [&](std::vector<double> r) { City::DryZone d; d.bbox[0] = d.bbox[1] = INFINITY; d.bbox[2] = d.bbox[3] = -INFINITY; for (size_t i = 0; i + 1 < r.size(); i += 2) { d.bbox[0] = std::min(d.bbox[0], r[i]); d.bbox[2] = std::max(d.bbox[2], r[i]); d.bbox[1] = std::min(d.bbox[1], r[i + 1]); d.bbox[3] = std::max(d.bbox[3], r[i + 1]); } d.ring = std::move(r); c.dryZones.push_back(std::move(d)); };
  if (index.has("zones")) for (const Json& z : index["zones"].a) if (z["props"].has("dry") && z["props"]["dry"].b) { std::vector<double> r; for (const Json& v : z["ring"].a) r.push_back(v.n / 100); if (r.size() >= 6) add(std::move(r)); }
  if (cityId.rfind("san-francisco", 0) != 0 || DRY_HILLS <= 0) return; const double la = index["origin"]["lat"].n, lo = index["origin"]["lon"].n; const Projection pr(LatLon{la, lo});
  for (const DryHill& h : dryHills()) { const auto o = pr.toLocal(LatLon{h.lat, h.lon}); std::vector<double> r; for (int i = 0; i < 24; i++) { const double a = i * 6.283185307 / 24, q = h.r * DRY_HILLS * (0.86 + 0.14 * std::sin(a * 3 + h.r)); r.push_back(o.x + std::cos(a) * q); r.push_back(o.z + std::sin(a) * q); } add(std::move(r)); }
}
inline bool dryGroundAt(const City& c, double x, double z) { for (const auto& d : c.dryZones) if (x >= d.bbox[0] && x <= d.bbox[2] && z >= d.bbox[1] && z <= d.bbox[3] && pointInFlatRing(d.ring, x, z)) return true; return false; }
}
