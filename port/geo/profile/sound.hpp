// profile/sound.hpp — the bank of samples a place is heard with.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

struct Sound {
  std::string bank = "sf";                 // assets/sound: "paris" or "sf"
};

inline void parse(Sound& s, const Json& j) { take(j["sound"], "bank", s.bank); }

}  // namespace profile
}  // namespace geo
