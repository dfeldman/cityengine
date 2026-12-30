// profile/water.hpp — the river, its lower quays, and islands reached by ferry.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct Water {
  double riverDrop = 0;                    // metres the river's surface lies under what the ground data says
  double wetBelow = -85;                   // m, the raw ground under this is water: a bike that rides itself stays out
  std::set<std::string> lowerQuays;        // streets on the bank below the upper quay
  std::vector<Spot> ferryIslands;          // ridden though no street leads there
};

inline void parse(Water& w, const Json& j) {
  take(j, "riverDrop", w.riverDrop);
  take(j, "wetBelow", w.wetBelow);
  take(j, "lowerQuays", w.lowerQuays);
  take(j, "ferryIslands", w.ferryIslands);
}

}  // namespace profile
}  // namespace geo
