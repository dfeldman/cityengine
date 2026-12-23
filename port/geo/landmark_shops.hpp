// landmark_shops.hpp — ours: hand-made landmarks and our own shops and signs, by rule for every landmark of a city.
// A landmark that stands in place of its mapped building carries its own lettering: no name plate, no board and no shop front of ours for that building
// (noSign), and a shop mapped inside it is not hung on the house next door (inLandmark).
#pragma once
#include "city_data.hpp"
#include "prepare.hpp"
#include "tile.hpp"
namespace geo {
namespace landmark_shops {
/** the buildings our signs leave alone: `sign: false` in the manifest (game.ts:1138), and everything a model replaces */
inline std::set<double> noSign(const std::vector<Json>& manifest, bool replaced = true) {
  std::set<double> s = replaced ? lm::replacedIds(manifest) : std::set<double>();
  for (const Json& e : manifest) if (const Json* q = e.find("sign")) if (q->type == Json::Bool && !q->b) for (const double id : lm::packedIds(e)) s.insert(id);
  return s;
}
/** whether a place lies inside a building that a landmark replaces */
inline bool inLandmark(const CityData& cd, double x, double z) {
  const int tx = (int)std::floor(x / cd.TILE), tz = (int)std::floor(z / cd.TILE);
  for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (const TileData* t = cd.tileAt(tileKeyStr(tx + i, tz + j)))
    for (const PackedBuilding& b : t->claimedBuildings) {
      const auto& r = b.ring; bool c = false; const size_t n = r.size() / 2;
      for (size_t k = 0, q = n - 1; k < n; q = k++) if ((r[k * 2 + 1] > z) != (r[q * 2 + 1] > z) && x < (r[q * 2] - r[k * 2]) * (z - r[k * 2 + 1]) / (r[q * 2 + 1] - r[k * 2 + 1]) + r[k * 2]) c = !c;
      if (c) return true;
    }
  return false;
}
}  // namespace landmark_shops
}  // namespace geo
