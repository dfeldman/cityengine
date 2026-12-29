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

}  // namespace profile
}  // namespace geo
