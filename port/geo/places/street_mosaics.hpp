// places/street_mosaics.hpp — small tile pictures stuck on house corners: the designs of the city, and where some are.
#pragma once
#include "places.hpp"

namespace geo::places {
struct StreetMosaics {
  static constexpr const char* KIND = "street-mosaics";
  Json data;   // {designs: [name], rows: [[lat, lon, design, height, ...]]} (geo/street_mosaics.hpp givenOf)
};
inline void parse(StreetMosaics& s, const Json& j) { s.data = j; }
}  // namespace geo::places
