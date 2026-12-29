// profile/signs.hpp — street name signs, traffic signs, and the plates on landmarks.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

/** the traffic signs: which catalogue (port/assets/roadsigns/<catalogue>.json), and whether the streets have parking signs */
struct RoadSigns {
  std::string catalogue;
  bool parking = false;
};

struct Signs {
  std::string streets = "none";            // none, plaque (on walls), blade (on poles)
  std::optional<RoadSigns> road;           // none = the city has no traffic signs
  std::string plateFill = "#3b2f27", plateText = "#e6d9b8";
};

inline void parse(Signs& s, const Json& j) {
  take(j, "streetSigns", s.streets);
  if (const Json& road = j["roadSigns"]; road.type == Json::Obj) {
    RoadSigns r;
    take(road, "catalogue", r.catalogue); take(road, "parking", r.parking);
    s.road = r;
  }
  take(j["landmarkPlate"], "fill", s.plateFill);
  take(j["landmarkPlate"], "text", s.plateText);
}

}  // namespace profile
}  // namespace geo
