// profile/nature.hpp — which animals live here and which boats lie at the quays.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct Nature {
  std::string wildlife = "bay-town";       // the mix of birds, waterfowl and small mammals: "bay-town" or "river-town"
  std::string boats;                       // the fleet at the moorings: "seine", "bay"; "" = none
};

inline void parse(Nature& n, const Json& j) {
  take(j, "wildlife", n.wildlife);
  take(j["boats"], "moored", n.boats);
}

/** the trees: which species stand in streets and parks (geo/veg/trees.hpp) */
struct Flora {
  std::string set = "mild-coast";          // or "boulevard": planes, beeches, elms
  std::string districts;                   // a file with the quarters where palms stand, from the repo's root; "" = nowhere
  bool woodWalls = false;                  // dense dark shrubs, a wall of green where a wood meets paving
  bool ownStones = true;                   // round field stones, not the kit's cut blocks
};
inline void parse(Flora& f, const Json& j) {
  const Json& o = j["flora"];
  take(o, "set", f.set); take(o, "districts", f.districts); take(o, "woodWalls", f.woodWalls); take(o, "ownStones", f.ownStones);
}

}  // namespace profile
}  // namespace geo
