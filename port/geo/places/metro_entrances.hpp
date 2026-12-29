// places/metro_entrances.hpp — metro-entrances.json: which metro entrances have the historic ironwork (listed), which of them stand
// under an open glass canopy (canopies) and which in a closed pavilion (pavilions). All others are plain.
#pragma once
#include "places.hpp"

namespace geo::places {
struct MetroEntrances {
  static constexpr const char* KIND = "metro-entrances";
  std::vector<LatLon> listed, canopies, pavilions;
};
inline void parse(MetroEntrances& m, const Json& j) {
  take(j, "listed", m.listed); take(j, "canopies", m.canopies); take(j, "pavilions", m.pavilions);
}
}  // namespace geo::places
