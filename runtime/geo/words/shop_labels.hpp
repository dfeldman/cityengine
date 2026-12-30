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
  std::vector<Unknown> unknown{{"boutique", 1, {""}}};   // never empty: a language without the list has shops without a word
};

struct SignWords {
  std::string since;                                     // before a year
  Pairs trades, kinds, offers;                           // {room or kind of shop, the line under its name}; offers: several for one trade
};

inline void parse(ShopLabels& s, const Json& j) {
  take(j, "toLet", s.toLet);
  std::vector<Unknown> given;
  for (const Json& e : j["unknown"].a) {
    Unknown u;
    take(e, "trade", u.trade); take(e, "share", u.share); take(e, "labels", u.labels);
    if (!u.labels.empty()) given.push_back(std::move(u));
  }
  if (!given.empty()) s.unknown = std::move(given);
}

inline void parse(SignWords& s, const Json& j) {
  take(j, "since", s.since);
  s.trades = pairsOf(j["trades"]); s.kinds = pairsOf(j["kinds"]); s.offers = pairsOf(j["offers"]);
}

}  // namespace words
}  // namespace geo
