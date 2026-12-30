// ts_ground.hpp — for tests that compare with the TypeScript's ground: the port's own rules for the ground are switched off, everything else must still be equal to the bit.
// The rules came with commit 85f828d1 (24 December 2026, steep ground closed): two carriageways side by side run into one another (grade.hpp BLEND_*), and the bare ground over an open street is cut down to it (OPEN_CUTS).
// And commit 1df5e11d (24 December, 09:12): the paving of a square lies smooth (square_smooth.hpp ON).
// They are tested on their own, switched on as in the game, in open_ground_test.cpp. Call tsGround() first thing in main().
#pragma once
#include <algorithm>
#include "grade.hpp"
#include "profile/profile.hpp"
inline void tsGround() { tune::apply({{"grade.BLEND_FROM", 1e9}, {"grade.OPEN_CUTS", 0}, {"square_smooth.ON", 0}}); }
// One terrain tweak came after the TypeScript's goldens (commit 7a5f7fe5, 23 December 2026: the bed before the Hotel de Ville level with the square): the goldens are asked without it.
inline geo::ProfilePtr tsProfile(const std::string& city) {
  auto p = std::make_shared<geo::Profile>(*geo::profile::load(".", city));
  auto& t = p->ground.tweaks;
  t.erase(std::remove_if(t.begin(), t.end(), [](const geo::TerrainTweakSpec& q) { return q.name.find("the bed before the middle of the main front") != std::string::npos; }), t.end());
  return p;
}
