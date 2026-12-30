// profile/people.hpp — who is in the street: how many, what they wear, carry and play, their dogs, and the player's bicycle.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct People {
  double density = 1, cycling = 1;         // times the usual number of people, of cyclists
  std::string wardrobe = "everyday";       // or "layers": coats, knitwear, suits (avatarkit/spec.hpp)
  double warmShare = -1;                   // of all, how many wear a coat, a jacket or knitwear; under 0: as the wardrobe has it
  std::vector<std::string> tops, bottoms;  // their colours; empty: the usual ones (sim/crowd.hpp)
  double helmets = 0.72;                   // the share of cyclists with one
  bool schoolBags = false;                 // children carry one on weekdays
  std::array<double, 11> carry = {0, 18, 7, 4, 6, 6, 1, 1, 0, 0, 0};   // of a hundred, who has what (cast_carry.hpp)
  std::vector<uint32_t> raincoats = {0xe3b322, 0x24406e, 0xb8322c, 0x4f6b3c, 0x2f8f94, 0x3a3f47, 0xd9692a, 0x5b88b5, 0x6c7178};
  std::map<std::string, double> dogs;      // weight per breed, "mutt" for the mixed ones; a breed that is not named has 1
  std::array<double, 3> buskers = {3, 3, 1.5};      // guitar, accordion, trumpet
  std::array<double, 6> acts = {3, 2, 1, 3, 0, 1};  // street_entertainers.hpp ACTS
};

struct Bike {
  uint32_t frame = 0xb8452c, guard = 0x2f3338, letters = 0xf3eee2, basket = 0x55585b;
  std::string name, number;
};

/** "#rrggbb" */
inline void take(const Json& j, const char* k, uint32_t& out) {
  const Json* v = j.find(k);
  if (v && v->type == Json::Str && v->s.size() == 7 && v->s[0] == '#') out = (uint32_t)std::stoul(v->s.substr(1), nullptr, 16);
}
/** a list of exactly so many numbers */
template <size_t N> void takeNumbers(const Json& j, const char* k, std::array<double, N>& out) {
  const Json* v = j.find(k);
  if (v && v->type == Json::Arr && v->a.size() == N) for (size_t i = 0; i < N; i++) out[i] = v->a[i].n;
}

inline void parse(People& p, const Json& j) {
  const Json& o = j["people"];
  take(o, "density", p.density); take(o, "cycling", p.cycling);
  take(o, "wardrobe", p.wardrobe); take(o, "warmShare", p.warmShare); take(o, "tops", p.tops); take(o, "bottoms", p.bottoms);
  take(o, "helmets", p.helmets); take(o, "schoolBags", p.schoolBags);
  takeNumbers(o, "carry", p.carry); takeNumbers(o, "buskers", p.buskers); takeNumbers(o, "acts", p.acts);
  std::vector<std::string> coats;
  take(o, "raincoats", coats);
  if (!coats.empty()) p.raincoats.clear();
  for (const std::string& c : coats) if (c.size() == 7) p.raincoats.push_back((uint32_t)std::stoul(c.substr(1), nullptr, 16));
  if (const Json& d = o["dogs"]; d.type == Json::Obj) for (const auto& kv : d.o) p.dogs[kv.first] = kv.second.n;
}

inline void parse(Bike& b, const Json& j) {
  const Json& o = j["bike"];
  take(o, "frame", b.frame); take(o, "guard", b.guard); take(o, "letters", b.letters); take(o, "basket", b.basket);
  take(o, "name", b.name); take(o, "number", b.number);
}

}  // namespace profile
}  // namespace geo
