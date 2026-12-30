#pragma once
// roof_slabs.hpp — ground that no map tile knows: what a landmark's model lays out to be walked on high over the terrain (Salesforce Park on the Transit
// Center's roof), and the paved levels of the profile's modelWalks (the Trocadero's parvis). For CityFreeWorld::slabs: the whole surface carries, not only its paths.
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
/** the paved levels of the profile's models as decks: a rectangle each, turned as the model is, level or sloping one way. The ways on them take
 *  the same heights from modelLevelAt (model_walks.hpp) as they are read; where two levels overlap the highest within a step carries */
inline std::vector<surfaces::Surface> modelDecks(const std::vector<ModelWalkSpec>& specs, const Projection& pr) {
  std::vector<surfaces::Surface> out;
  for (const ModelWalkSpec& m : specs) {
    const Point at = pr.toLocal({m.lat, m.lon});
    const double r = m.rotateDeg * JS_PI / 180, co = jsCos(r), si = jsSin(r), lift = m.lift ? *m.lift : MODEL_WALK_LIFT;
    for (const ModelLevel& L : m.levels) {
      surfaces::Surface s; s.kind = surfaces::Kind::Deck; s.thick = DECK_THICK; s.x = at.x; s.z = at.z; s.tag = (int)Footing::Asphalt;
      const double from = L.alongX ? L.x0 : L.z0, run = jsOr1((L.alongX ? L.x1 : L.z1) - from), k = (L.yb - L.ya) / run;
      s.a = m.baseY + lift + L.ya - k * from; s.b = L.alongX ? k * co : k * si; s.c = L.alongX ? -k * si : k * co;
      s.rings.emplace_back();
      for (const auto& q : {Point{L.x0, L.z0}, Point{L.x1, L.z0}, Point{L.x1, L.z1}, Point{L.x0, L.z1}})
        s.rings[0].push_back((float)(q.x * co + q.z * si)), s.rings[0].push_back((float)(q.z * co - q.x * si));
      out.push_back(std::move(s));
    }
  }
  return out;
}
template <class C> void roofSlabs(CityFreeWorld& w, const C& city) {
  w.holes = city.rules.holes;
  w.decks(surfaces::open(city.root + "/public/cities/" + city.city + "/v3/"));
  if (!city.proj) return; if (city.profile->modules.has("salesforce-park")) w.slabs(salesforcePark(*city.proj)); w.slabs(modelDecks(city.profile->ground.modelWalks, *city.proj));
}
}  // namespace ride
}  // namespace geo
