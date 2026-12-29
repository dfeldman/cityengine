#pragma once
// roof_slabs.hpp — ground that no map tile knows: what a landmark's model lays out to be walked on high over the terrain (Salesforce Park on the Transit
// Center's roof), and the paved levels of the profile's modelWalks (the Trocadero's parvis). For CityFreeWorld::slabs / modelLevel: the whole surface carries, not only its paths.
#include "../landmarks/sf_lmt22_transbay.hpp"
#include "../landmarks/sf_park_gondola.hpp"
#include "free_world.hpp"
#include "model_walks.hpp"
namespace geo {
namespace ride {
inline std::vector<surfaces::Surface> salesforcePark(const Projection& pr) {
  std::vector<lmt22::transbay_ts::RoofPiece> got; { MeshBuilder scratch; Fit fit; fit.hx = 219; fit.hz = 28; fit.height = 21; lmt22::transbay_ts::roofPieces = &got; lmt22::transbay_ts::park(scratch, fit); lmt22::transbay_ts::roofPieces = nullptr; }   // transbay.json "size"
  const auto c = pr.toLocal({game::TC_LAT, game::TC_LON}); const double r = game::TC_ROTATE * 3.14159265358979323846 / 180, co = std::cos(r), si = std::sin(r); std::vector<surfaces::Surface> out;
  for (auto& p : got) {
    surfaces::Surface s; s.kind = surfaces::Kind::Deck; s.wall = p.wall; s.thick = p.wall ? SLAB_HOUSE : DECK_THICK; s.x = c.x; s.z = c.z; s.a = game::TC_BASE_Y + p.y;
    s.tag = (int)(p.kind == 1 ? Footing::Grass : p.kind == 2 ? Footing::Gravel : Footing::Asphalt); s.rings.emplace_back();
    for (auto& q : p.ring) { s.rings[0].push_back((float)(q.x * co + q.z * si)); s.rings[0].push_back((float)(q.z * co - q.x * si)); }
    out.push_back(std::move(s));
  }
  return out;
}
template <class C> void roofSlabs(CityFreeWorld& w, const C& city) {
  w.holes = city.rules.holes;
  if (!city.proj) return; if (city.profile->modules.has("salesforce-park")) w.slabs(salesforcePark(*city.proj)); w.modelLevel = modelLevelAt(city.profile->ground.modelWalks, *city.proj);
}
}  // namespace ride
}  // namespace geo
