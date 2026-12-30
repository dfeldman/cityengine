// profile/traits.hpp — bundles of behaviour a region has or has not ("traits": ["quays", …] in runtime/data/regions, added up along the
// chain), and the names of modules that only one city needs ("modules": ["golf"] in its city.json). Port/CITY-NAMES.md says what each switches.
#pragma once
#include <cstdio>
#include <set>
#include <string>
#include "read.hpp"

namespace geo {
namespace profile {

struct Traits {
  bool haussmann = false;     // dressed fronts, attics, court walls, houses of the inner suburbs
  bool woodHouses = false;    // two flats up, a seat on slopes, things on flat roofs
  bool hillHouses = false;    // houses on wooded hills and their trees (Marin)
  bool downtownGrid = false;  // bays, lane marks, worn paint, paved lots, crowds
  bool quays = false;         // a river between walls: outlines of bridges and quays, decks under the rails, river steps, parapets
  bool seaWall = false;       // a rim along the sea (Embarcadero)
  bool gardenWalks = false;   // walks and ground of planted squares
  bool frontGardens = false;  // fences of front gardens
  bool arcades = false;       // arcaded streets
};

inline void parse(Traits& t, const Json& j) {
  const std::pair<const char*, bool Traits::*> NAMES[] = {
      {"haussmann", &Traits::haussmann},       {"woodHouses", &Traits::woodHouses},   {"hillHouses", &Traits::hillHouses},
      {"downtownGrid", &Traits::downtownGrid}, {"quays", &Traits::quays},             {"seaWall", &Traits::seaWall},
      {"gardenWalks", &Traits::gardenWalks},   {"frontGardens", &Traits::frontGardens}, {"arcades", &Traits::arcades}};
  std::set<std::string> asked;
  take(j, "traits", asked);
  for (const std::string& name : asked) {
    bool known = false;
    for (const auto& [word, field] : NAMES) if (name == word) t.*field = known = true;
    if (!known) std::fprintf(stderr, "[profile] trait \"%s\" is not known to this version\n", name.c_str());
  }
}

struct Modules {
  std::set<std::string> names;
  bool has(const std::string& name) const { return names.count(name) > 0; }
};
inline void parse(Modules& m, const Json& j) { take(j, "modules", m.names); }

}  // namespace profile
}  // namespace geo
