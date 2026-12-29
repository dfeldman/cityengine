// words/street_words.hpp — what is written in the street apart from shop signs: windows, vehicles, street names; and what people say.
#pragma once
#include <array>
#include <string>
#include <utility>
#include <vector>
#include "../profile/read.hpp"

namespace geo {
namespace words {

/** the board on the pavement: a head line, then {dish, price} */
struct Chalk {
  using List = std::vector<std::array<std::string, 2>>;
  std::string today, deal, cellar;
  List meals, asian, cafe, wine;
};

struct WindowWords {
  Chalk chalk;
  std::string open;                        // the glowing word, the card on the door; empty: neither
  double openWidth = 0.3;                  // m: half the frame round it
  std::vector<std::string> prices;
  std::vector<std::array<std::string, 2>> notices;
};

struct VehicleWords {
  std::vector<std::string> trades;         // on the delivery vans, by kind
};

struct StreetWords {
  struct Short { std::string word, by; bool atEnd = false; };
  std::vector<std::string> kinds, links;   // a plaque's small first line: "RUE", " DE LA"
  std::vector<Short> shorts;               // on a blade: Street -> St
};

struct Shouts {
  std::array<std::vector<std::string>, 6> customers;   // by stars, 1 to 5
  std::vector<std::string> ate, walker, dog;
};

inline void parse(Chalk& c, const Json& j) {
  using profile::take;
  take(j, "today", c.today); take(j, "deal", c.deal); take(j, "cellar", c.cellar);
  const auto list = [&](const char* key, Chalk::List& to) { for (const Json& n : j[key].a) if (n.a.size() == 2) to.push_back({n.a[0].s, n.a[1].s}); };
  list("meals", c.meals); list("asian", c.asian); list("cafe", c.cafe); list("wine", c.wine);
}
inline void parse(WindowWords& w, const Json& j) {
  using profile::take;
  parse(w.chalk, j["chalk"]);
  take(j, "open", w.open); take(j, "openWidth", w.openWidth); take(j, "prices", w.prices);
  for (const Json& n : j["notices"].a) if (n.a.size() == 2) w.notices.push_back({n.a[0].s, n.a[1].s});
}
inline void parse(VehicleWords& w, const Json& j) { profile::take(j, "trades", w.trades); }
inline void parse(StreetWords& w, const Json& j) {
  profile::take(j, "kinds", w.kinds); profile::take(j, "links", w.links);
  for (const Json& s : j["short"].a) if (s.a.size() == 3) w.shorts.push_back({s.a[0].s, s.a[1].s, s.a[2].b});
}
inline void parse(Shouts& w, const Json& j) {
  using profile::take;
  const auto& c = j["customers"].a;
  for (size_t i = 0; i < c.size() && i < 5; i++) for (const Json& l : c[i].a) w.customers[i + 1].push_back(l.s);
  take(j, "ate", w.ate); take(j, "walker", w.walker); take(j, "dog", w.dog);
}

}  // namespace words
}  // namespace geo
