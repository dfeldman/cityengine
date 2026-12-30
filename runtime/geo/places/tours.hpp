// places/tours.hpp — tours.json: the guided tours of a city, the sights one rides by, and what is said about its landmarks (notes).
// A stop without a text only shapes the route.
#pragma once
#include "../game/tour.hpp"
#include "places.hpp"

namespace geo::places {
struct Tours : game::CityTours {
  static constexpr const char* KIND = "tours";
};

inline void parse(game::TourStop& s, const Json& j) {
  const LatLon p = at(j);
  s.lat = p.lat; s.lon = p.lon;
  take(j, "name", s.name); take(j, "text", s.text);
}
inline void parse(game::TourStats& s, const Json& j) {
  s.ok = true;
  take(j, "km", s.km); take(j, "climb", s.climb); take(j, "descent", s.descent); take(j, "steepest", s.steepest);
}
inline void parse(game::RideBySight& s, const Json& j) {
  const LatLon p = at(j);
  s.lat = p.lat; s.lon = p.lon;
  take(j, "name", s.name); take(j, "text", s.text); take(j, "meta", s.meta);
}
inline void parse(game::Tour& t, const Json& j) {
  take(j, "id", t.id); take(j, "name", t.name); take(j, "blurb", t.blurb);
  if (const Json* s = j.find("stats")) parse(t.stats, *s);
  forEach(j, "stops", [&](const Json& e) { t.stops.emplace_back(); parse(t.stops.back(), e); });
}
inline void parse(Tours& t, const Json& j) {
  forEach(j, "tours", [&](const Json& e) { t.tours.emplace_back(); parse(t.tours.back(), e); });
  forEach(j, "sights", [&](const Json& e) { t.sights.emplace_back(); parse(t.sights.back(), e); });
  forEach(j, "notes", [&](const Json& e) { t.notes.emplace_back(); parse(t.notes.back(), e); });
}
}  // namespace geo::places
