// profile/shops.hpp — quarters whose shops are of their own (Chinatown).
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct ShopDistrict {
  std::string name, language;              // the signs' second language
  std::vector<LatLon> ring;
};

struct Shops {
  std::vector<ShopDistrict> districts;
};

inline void parse(Shops& s, const Json& j) {
  for (const Json& d : j["shopDistricts"].a) {
    ShopDistrict q;
    take(d, "name", q.name); take(d, "lang", q.language); take(d, "ring", q.ring);
    s.districts.push_back(std::move(q));
  }
}

}  // namespace profile
}  // namespace geo
