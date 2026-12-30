// test_profile.hpp — the profile of a city by its name, held until the end: for tests that need a city's lists. Run from the repo's root.
#pragma once
#include <map>
#include <string>
#include "../geo/profile/profile.hpp"

inline const geo::Profile& testProfile(const std::string& city) {
  static std::map<std::string, geo::ProfilePtr> held;
  geo::ProfilePtr& p = held[city];
  if (!p) p = geo::profile::load(".", city);
  return *p;
}
