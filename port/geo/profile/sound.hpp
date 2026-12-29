// profile/sound.hpp — the bank of samples a place is heard with.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct Sound {
  std::string bank;                        // a folder name of the sound assets; "" = none chosen
  std::string water = "river";             // the zone beside inland water: "river" or "bay"
  std::array<double, 3> ocean{0, 0, 0};    // an open sea that no tile holds, west of x (m), from z to z; all 0: none
};

inline void parse(Sound& s, const Json& j) {
  const Json& o = j["sound"];
  take(o, "bank", s.bank); take(o, "water", s.water); take(o, "ocean", s.ocean);
}

}  // namespace profile
}  // namespace geo
