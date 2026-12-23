#pragma once
// roof_slabs.hpp — ground that no map tile knows: what a landmark's model lays out to be walked on high over the terrain (Salesforce Park on the Transit
// Center's roof), and the paved levels of regions.json modelWalks (the Trocadero's parvis). For CityFreeWorld::slabs / modelLevel: the whole surface carries, not only its paths.
#include "../landmarks/sf_lmt22_transbay.hpp"
#include "../game/park_gondola.hpp"
#include "free_world.hpp"
#include "model_walks.hpp"
namespace geo {
namespace ride {
inline std::vector<Slab> salesforcePark(const Projection& pr) {
  std::vector<lmt22::transbay_ts::RoofPiece> got; { MeshBuilder scratch; Fit fit; fit.hx = 219; fit.hz = 28; fit.height = 21; lmt22::transbay_ts::roofPieces = &got; lmt22::transbay_ts::park(scratch, fit); lmt22::transbay_ts::roofPieces = nullptr; }   // transbay.json "size"
  const auto c = pr.toLocal({game::TC_LAT, game::TC_LON}); const double r = game::TC_ROTATE * 3.14159265358979323846 / 180, co = std::cos(r), si = std::sin(r); std::vector<Slab> out;
  for (auto& p : got) { Slab s; for (auto& q : p.ring) { s.pts.push_back(c.x + q.x * co + q.z * si); s.pts.push_back(c.z - q.x * si + q.z * co); } s.y = game::TC_BASE_Y + p.y; s.wall = p.wall; s.foot = p.kind == 1 ? Footing::Grass : p.kind == 2 ? Footing::Gravel : Footing::Asphalt; out.push_back(std::move(s)); }
  return out;
}
template <class C> void roofSlabs(CityFreeWorld& w, const C& city) {
  if (!city.proj) return; if (city.regionId == "sf") w.slabs(salesforcePark(*city.proj)); w.modelLevel = modelLevelAt(modelWalkSpecs(regionField(city.regions, city.regionId, "modelWalks")), *city.proj);
}
}  // namespace ride
}  // namespace geo
