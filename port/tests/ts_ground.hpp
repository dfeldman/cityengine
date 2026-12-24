// ts_ground.hpp — for tests that compare with the TypeScript's ground: the port's own rules for the ground are switched off, everything else must still be equal to the bit.
// The rules came with commit 85f828d1 (24 December 2026, steep ground closed): two carriageways side by side run into one another (grade.hpp BLEND_*), and the bare ground over an open street is cut down to it (OPEN_CUTS).
// And commit 1df5e11d (24 December, 09:12): the paving of a square lies smooth (square_smooth.hpp ON).
// They are tested on their own, switched on as in the game, in open_ground_test.cpp. Call tsGround() first thing in main().
#pragma once
#include "grade.hpp"
inline void tsGround() { tune::apply({{"grade.BLEND_FROM", 1e9}, {"grade.OPEN_CUTS", 0}, {"square_smooth.ON", 0}}); }
// One terrain tweak came after the TypeScript's goldens (commit 7a5f7fe5, 23 December 2026: the bed before the Hotel de Ville level with the square): the goldens are asked without it.
template <class J> inline J tsRegions(J regions) {
  auto& t = regions.o; for (auto& kv : t) if (kv.first == "paris") for (auto& q : kv.second.o) if (q.first == "terrainTweaks") for (size_t i = q.second.a.size(); i-- > 0;) if (q.second.a[i]["name"].s.find("the bed before the middle of the main front") != std::string::npos) q.second.a.erase(q.second.a.begin() + (long)i);
  return regions;
}
