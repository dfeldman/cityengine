// profile/signs.hpp — street name signs, traffic signs, and the plates on landmarks.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

/** the traffic signs: which catalogue (runtime/assets/roadsigns/<catalogue>.json; it may borrow another's pictures), and whether the streets have parking signs */
struct RoadSigns {
  std::string catalogue;
  bool parking = false;
};

struct Signs {
  std::string streets = "none";            // none, plaque (on walls), blade (on poles)
  std::optional<RoadSigns> road;           // none = the city has no traffic signs
  std::set<std::string> tradeMarks;        // signs a trade hangs out by custom or law: "carotte" (tobacco), "cross" (chemist)
  bool lettersRaised = true;               // letters: "raised" or "painted": a shop's name on its fascia
  bool boardsByName = false;               // boards: "by-name": each shop its own typeface and colours; "plain"
  std::string plateFill = "#3b2f27", plateText = "#e6d9b8";
};

inline void parse(Signs& s, const Json& j) {
  take(j, "streetSigns", s.streets);
  if (const Json& road = j["roadSigns"]; road.type == Json::Obj) {
    RoadSigns r;
    take(road, "catalogue", r.catalogue); take(road, "parking", r.parking);
    s.road = r;
  }
  const Json& shop = j["signs"];
  std::string letters, boards;
  take(shop, "tradeMarks", s.tradeMarks); take(shop, "letters", letters); take(shop, "boards", boards);
  if (!letters.empty()) s.lettersRaised = letters == "raised";
  if (!boards.empty()) s.boardsByName = boards == "by-name";
  take(j["landmarkPlate"], "fill", s.plateFill);
  take(j["landmarkPlate"], "text", s.plateText);
}

}  // namespace profile
}  // namespace geo
