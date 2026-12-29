// words/shop_labels.hpp — what stands over a shop nobody knows, over an empty one, and in the small second line of a sign
// (languages/<lang>/shop-labels.json, sign-words.json).
#pragma once
#include <string>
#include <vector>
#include "shop_names.hpp"

namespace geo {
namespace words {

struct Unknown { std::string trade; double share = 0; List labels; };   // share: how often, against the others

struct ShopLabels {
  std::string toLet;
  std::vector<Unknown> unknown;
};

struct SignWords {
  std::string since;                                     // before a year
  Pairs trades, kinds, offers;                           // {room or kind of shop, the line under its name}; offers: several for one trade
};

inline void parse(ShopLabels& s, const Json& j) {
  take(j, "toLet", s.toLet);
  for (const Json& e : j["unknown"].a) {
    Unknown u;
    take(e, "trade", u.trade); take(e, "share", u.share); take(e, "labels", u.labels);
    if (!u.labels.empty()) s.unknown.push_back(std::move(u));
  }
}

inline void parse(SignWords& s, const Json& j) {
  take(j, "since", s.since);
  s.trades = pairsOf(j["trades"]); s.kinds = pairsOf(j["kinds"]); s.offers = pairsOf(j["offers"]);
}

}  // namespace words
}  // namespace geo
