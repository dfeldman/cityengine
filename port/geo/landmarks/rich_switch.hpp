// rich_switch.hpp — what the rich landmark builders (paris_rich_1.hpp) and the statues (godot/src/statues_port.cpp) both have to know, on its own so that the statues need no builder.
#pragma once
#include <algorithm>
#include <atomic>
#include "../tune.hpp"
namespace geo {
namespace rich1 {
TUNE(bool, SC_LIFT, true);               // the Sacré-Cœur raised to the parvis's level
constexpr double SC_LIFT_AT = -58.1;     // the parvis before its porch, model z
/** how far the church is raised where the ground there lies `ground` over the model's foot: its two attached riders as much */
inline double scLift(double ground) { return SC_LIFT ? std::clamp(ground, 0.0, 7.0) : 0; }
inline std::atomic<bool> PHOTO_RIDERS{false};   // the photo-made riders can be drawn: the church's own stay away near by
}  // namespace rich1
}  // namespace geo
