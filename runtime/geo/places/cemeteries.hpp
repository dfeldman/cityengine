// places/cemeteries.hpp — cemeteries.json: places inside a cemetery that must stay free of graves (circles, m).
#pragma once
#include "places.hpp"

namespace geo::places {
struct Cemeteries {
  static constexpr const char* KIND = "cemeteries";
  std::vector<profile::Spot> keepOff;
};
inline void parse(Cemeteries& list, const Json& j) {
  forEach(j, "keepOff", [&](const Json& e) { list.keepOff.push_back({"", at(e), e["radius"].n}); });
}
}  // namespace geo::places
