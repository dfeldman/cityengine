// places/street_lamps.hpp — street-lamps.json: streets with lamps of their own (geo/city_furniture.hpp lampRuleFor).
#pragma once
#include <optional>
#include "places.hpp"

namespace geo::places {
struct StreetLamps {
  static constexpr const char* KIND = "street-lamps";
  struct Rule {
    std::string name, lamp;             // lamp: city_furniture.hpp lampNamed
    std::vector<std::string> streets;
    std::vector<LatLon> box;            // two corners
    double pitch = 30;                  // m from lamp to lamp
    std::string stand;                  // "walk", "kerb"
    std::optional<double> inset;
    bool paired = false, noPoles = false;
  };
  std::vector<Rule> rules;
};
inline void parse(StreetLamps& s, const Json& j) {
  forEach(j, "rules", [&](const Json& e) {
    StreetLamps::Rule r{e["name"].s, e["lamp"].s, {}, ring(e, "ring"), e["pitch"].n, e["stand"].s, {}, e["paired"].b, e["noPoles"].b};
    for (const Json& k : e["streets"].a) r.streets.push_back(k.s);
    if (const Json* n = e.find("inset")) r.inset = n->n;
    if (r.box.size() == 2) s.rules.push_back(std::move(r));
  });
}
}  // namespace geo::places
