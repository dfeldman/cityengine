// profile/sound.hpp — the bank of samples a place is heard with.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

/** an open sea that no tile holds: west of the longitude `coast`, between two latitudes; all 0: none */
struct OpenSea {
  double coast = 0, south = 0, north = 0;
  bool operator==(const OpenSea& o) const { return coast == o.coast && south == o.south && north == o.north; }
};
struct Sound {
  std::string bank;                        // a folder name of the sound assets; "" = none chosen
  std::string water = "river";             // the zone beside inland water: "river" or "bay"
  OpenSea ocean;
};

inline void parse(Sound& s, const Json& j) {
  const Json& o = j["sound"];
  take(o, "bank", s.bank); take(o, "water", s.water); 
  const Json& sea = o["ocean"];
  take(sea, "coast", s.ocean.coast); take(sea, "south", s.ocean.south); take(sea, "north", s.ocean.north);
}

}  // namespace profile
}  // namespace geo
