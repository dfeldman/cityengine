// lane_before.hpp — PORT-ONLY: how far it is from a point on a wall to the nearest lane before it: a carriageway's edge, or the line people ride on a foot street, a path or a yard. A door standing open,
// steps and what else stands at the foot of a wall ask it, for in both cities some walls stand at the lane itself. city_buildings.hpp sets AT round a tile's houses; unset (the web game's tests): no lane.
#pragma once
#include <functional>
#include <vector>
#include "tune.hpp"
namespace geo { namespace lane_before {
TUNE(double, DOOR_CLEAR, 0);       // m of ground without a lane that a door needs to stand open; 0 in the code: the rule is off
TUNE(double, RIDDEN, 1.0);         // m either side of a foot way's middle that riders take
inline thread_local const std::function<double(double, double, double, double)>* AT = nullptr;   // (x, z on the wall, nx, nz out of it) -> m, below 0 in the lane itself
struct Leaf { double x, z, nx, nz; }; inline thread_local std::vector<Leaf>* OPEN = nullptr;     // tests: every door that stands open
inline double before(double x, double z, double nx, double nz) { return AT && DOOR_CLEAR > 0 ? (*AT)(x, z, nx, nz) : 1e9; }
/** may a door here stand open */
inline bool opens(double x, double z, double nx, double nz) { if (before(x, z, nx, nz) < DOOR_CLEAR) return false; if (OPEN) OPEN->push_back({x, z, nx, nz}); return true; }
} }
