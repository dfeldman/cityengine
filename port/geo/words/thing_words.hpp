// words/thing_words.hpp — words that belong to a thing's own model: the lightbox of a taxi, the door of a litter bin, the board of a tram
// (languages/<lang>/thing-words.json; what only one city writes: cities/<city>/words/thing-words.json).
// The models are built far from any profile, so these are read from the city loaded last: words::thing("bin.litter").
#pragma once
#include <atomic>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "../profile/read.hpp"
#include "room_names.hpp"

namespace geo {
namespace words {

struct ThingWords {
  std::map<std::string, std::vector<std::string>> of;    // one word, or a list
  RoomNames rooms;                                       // what a shop's name says it sells
};

/** a word by itself is a list of one; "_" is the file's own note */
inline void parse(ThingWords& t, const Json& j) {
  for (const auto& [key, v] : j.o) {
    if (key == "_") continue;
    std::vector<std::string>& list = t.of[key];
    if (v.type == Json::Str) list.push_back(v.s);
    else for (const Json& w : v.a) list.push_back(w.s);
  }
}

inline std::atomic<const ThingWords*>& spoken() {
  static const ThingWords none;
  static std::atomic<const ThingWords*> now{&none};
  return now;
}
/** from now on the models speak like this; kept for good, for a model holds on to its words */
inline void speak(ThingWords t) { spoken().store(new ThingWords(std::move(t))); }

/** the thing's k-th word; "" if the language has none: the thing stays blank */
inline const char* thing(const std::string& key, size_t k = 0) {
  const auto& all = spoken().load()->of;
  const auto it = all.find(key);
  return it == all.end() || it->second.empty() ? "" : it->second[k % it->second.size()].c_str();
}

}  // namespace words
}  // namespace geo
