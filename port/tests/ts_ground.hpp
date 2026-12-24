// ts_ground.hpp — for tests that compare with the TypeScript's ground: the port's own two rules for steep ground are switched off, everything else must still be equal to the bit.
// The rules came with commit 85f828d1 (24 December 2026, steep ground closed): two carriageways side by side run into one another (grade.hpp BLEND_*), and the bare ground over an open street is cut down to it (OPEN_CUTS).
// They are tested on their own, switched on as in the game, in open_ground_test.cpp. Call tsGround() first thing in main().
#pragma once
#include "grade.hpp"
inline void tsGround() { tune::apply({{"grade.BLEND_FROM", 1e9}, {"grade.OPEN_CUTS", 0}}); }
