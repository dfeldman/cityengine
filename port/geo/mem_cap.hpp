#pragma once
// geo/mem_cap.hpp — what the memory cap asks of everybody (engine/app/memcap.cpp decides, once a second). 0: nothing; 1: no margins of data kept; 2: a tile's build and its meshes one after
// the other, meshes nobody has drawn for a while packed; 3: large pictures and statues fewer; 4: the system warned. The tiles round the rider are never let go.
#include <algorithm>
#include <atomic>
namespace geo::memcap {
inline std::atomic<int> level{0}, trim{0};   // trim: MB of free heap to hand back to the system, by the tile thread; -1: all of it
inline std::atomic<bool> warned{false};      // set by the system's own low memory warning (platform_apple.mm)
inline std::atomic<bool> phone{false};      // the cap is at work: long unseen meshes are packed also at level 0
inline double keep(double rings) { return level >= 1 ? 0 : rings; }
inline int fewer(int n) { return level >= 3 && n > 1 ? std::max(1, n / 2) : n; }
}  // namespace geo::memcap
