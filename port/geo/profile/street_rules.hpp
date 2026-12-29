// profile/street_rules.hpp — single streets where cars may not go, or go slowly ("streetRules" in the city's profile folder).
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct StreetRule {
  std::string name, rule;                  // the street's name in the map; "noCars", "closed" (to all traffic) or "slow"
  std::vector<double> from, to;            // latitude, longitude: only between these; empty: the whole street
  double eastOf = -1e18;                   // m from the city's origin: only beyond it
};
using StreetRules = std::vector<StreetRule>;

inline void parse(StreetRules& out, const Json& j) {
  const auto place = [](const Json& p, std::vector<double>& to) { if (p.a.size() > 1) to = {p.a[0].n, p.a[1].n}; };
  for (const Json& o : j["streetRules"].a) {
    StreetRule r;
    take(o, "name", r.name); take(o, "rule", r.rule); take(o, "eastOf", r.eastOf);
    place(o["from"], r.from); place(o["to"], r.to);
    if (!r.name.empty()) out.push_back(std::move(r));
  }
}

}  // namespace profile
}  // namespace geo
