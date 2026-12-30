// words/shop_names.hpp — the words made-up shop names are put together from: languages/<lang>/shop-names.json and shop-invented.json,
// with the city's own words and its quarters. How a shop gets one of them is geo/shop_names.hpp.
#pragma once
#include <array>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include "../profile/read.hpp"

namespace geo {
namespace words {
using List = std::vector<std::string>;
using Pairs = std::vector<std::array<std::string, 2>>;   // {in its own script, in Latin letters}

/** a name of the simple kind: "Boulangerie %" with one of the names in it, and the kind of shop it is */
struct Invented {
  std::vector<std::pair<std::string, std::string>> trades;
  List names, romanised;                                 // romanised: used where the trade is in Latin letters
};

struct Trade { std::string key, noun; List patterns, wits; };   // patterns: % a person, @ a word of the city

/** what a trade's shops may be called: whole names, and things that take a tail ("Le Peigne" + "de Minuit") */
struct Pool { List puns, things; };

/** a quarter whose shops are called otherwise */
struct Quarter {
  bool twoCharacters = false;                            // a Chinese house name (first, second, third)
  List people, localWords;
  std::map<std::string, std::string> tradeWords;         // the quarter's own word for a trade: # in its patterns
  List patterns, localPatterns, spots;
  std::string insteadWord, insteadBy, tradeAfter;        // the word that takes another pattern; names that begin so get the trade behind
  size_t insteadAt = 0;
  Pairs first, second, third;
};
struct Circle { std::string quarter; double lat = 0, lon = 0, radius = 0; };

struct ShopNames {
  bool byPattern = false;                                // "patterns": a trade has patterns; "family": the trade's word with a family's name
  std::map<std::string, Trade> trades;
  std::map<std::string, std::string> sameTrade, tradeKeys;
  std::set<std::string> bare;                            // names that say no more than the trade
  List patterns, people, localWords, first{""}, adjectives{""}, kin{""}, lanes{""}, tails;
  std::map<std::string, List> puns, things;
  std::map<std::string, Pool> pools;                     // made from the lists above
  std::vector<Circle> circles;
  std::map<std::string, Quarter> quarters;
};

/** the plane whose 14 m squares deal the names out */
struct Grid { double lat = 0, lon = 0, metresPerLat = 110990, lonScale = 1; };

inline Pairs pairsOf(const Json& j) {
  Pairs out;
  for (const Json& e : j.a) if (e.a.size() >= 2) out.push_back({e.a[0].s, e.a[1].s});
  return out;
}
inline void take(const Json& j, const char* k, std::map<std::string, std::string>& out) {
  for (const auto& [key, v] : j[k].o) out[key] = v.s;
}
using profile::take;

inline void parse(Invented& v, const Json& j) {
  for (const auto& t : pairsOf(j["trades"])) v.trades.push_back({t[0], t[1]});
  take(j, "names", v.names);
  take(j, "romanised", v.romanised);
}

inline void parse(Quarter& q, const Json& j) {
  q.twoCharacters = j["scheme"].s == "twoCharacters";
  take(j, "people", q.people); take(j, "localWords", q.localWords);
  take(j, "tradeWords", q.tradeWords);
  take(j, "patterns", q.patterns); take(j, "localPatterns", q.localPatterns); take(j, "spots", q.spots);
  take(j, "tradeAfter", q.tradeAfter);
  if (!j["instead"].o.empty()) {
    const auto& [word, by] = j["instead"].o[0];
    q.insteadWord = word; q.insteadAt = (size_t)by.a[0].n; q.insteadBy = by.a[1].s;
  }
  q.first = pairsOf(j["first"]); q.second = pairsOf(j["second"]); q.third = pairsOf(j["third"]);
}

/** every name once, though two trades may have it: it would come twice in one street */
inline void fillPools(ShopNames& n) {
  std::set<std::string> seen;
  const auto add = [&seen](Pool& p, const List& names) { for (const auto& s : names) if (seen.insert(s).second) p.puns.push_back(s); };
  for (const auto& [key, t] : n.trades) add(n.pools[key], t.wits);
  for (const auto& [key, names] : n.puns) { Pool& p = n.pools[key]; add(p, names); p.things = n.things[key]; }
}

inline void parse(ShopNames& n, const Json& j, const Json& quarters) {
  n.byPattern = j["scheme"].s == "patterns";
  for (const auto& [key, t] : j["trades"].o) {
    Trade& to = n.trades[key];
    to.key = key;
    take(t, "noun", to.noun); take(t, "patterns", to.patterns); take(t, "wits", to.wits);
  }
  take(j, "sameTrade", n.sameTrade); take(j, "tradeKeys", n.tradeKeys); take(j, "bare", n.bare);
  take(j, "patterns", n.patterns); take(j, "people", n.people); take(j, "localWords", n.localWords);
  take(j, "first", n.first); take(j, "adjectives", n.adjectives); take(j, "kin", n.kin); take(j, "lanes", n.lanes); take(j, "tails", n.tails);
  for (const auto& [key, s] : j["stock"].o) { take(s, "puns", n.puns[key]); take(s, "things", n.things[key]); }
  for (const Json& c : quarters["circles"].a) n.circles.push_back({c.a[0].s, c.a[1].n, c.a[2].n, c.a[3].n});
  for (const auto& [key, q] : quarters["names"].o) parse(n.quarters[key], q);
  fillPools(n);
}

inline void parse(Grid& g, const Json& j) {
  take(j, "lat", g.lat); take(j, "lon", g.lon); take(j, "metresPerLat", g.metresPerLat); take(j, "lonScale", g.lonScale);
}

}  // namespace words
}  // namespace geo
