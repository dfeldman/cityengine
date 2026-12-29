// profile/legacy.hpp — THIS FILE MUST DISAPPEAR. "Is this Paris?" and "is this San Francisco?" for the code that still asks. The answer
// comes from here alone, so that its users can be found (grep isParisLook, isSanFranciscoLook) and given a trait, a style key or a list
// of places instead, file by file (port/CITY-NAMES.md, Order of work). New code must not call these.
#pragma once
#include "profile.hpp"

namespace geo {
namespace profile {

inline bool isParisLook(const Profile& p) { return p.id == "paris"; }
inline bool isSanFranciscoLook(const Profile& p) { return p.id == "san-francisco"; }

}  // namespace profile
}  // namespace geo
