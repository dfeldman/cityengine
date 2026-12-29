// furniture_catalog.hpp — the models behind the keys of profile/furniture_set.hpp, for things that are one model each. A new entry is one
// line here; a region then picks it by its key. What needs more than a model (a kiosk's posters, Guimard's canopy) is in city_clutter.hpp.
#pragma once
#include <cstdio>
#include <map>
#include <string>
#include "models.hpp"
#include "boulevard_furniture.hpp"
#include "street_extras.hpp"
#include "us_furniture.hpp"

namespace geo {
namespace furniture_catalog {

using Shelf = std::map<std::string, const Model*>;

/** the entries of one kind of thing (as the profile's fields are called) */
inline const Shelf& shelf(const std::string& kind) {
  static const std::map<std::string, Shelf> ALL = {
      {"metro",
       {{"plain", &genericEntranceM},
        {"guimard", &guimardEntranceM},
        {"sunken-stair", &bartEntranceM},
        {"globe-lamps", &nycSubwayEntranceM},
        {"station-house", &ctaEntranceM}}},
      {"busStop", {{"plain-pole", &plainStopM}, {"banded-pole", &muniStopM}}},   // (glass-shelter has its own seed: city_clutter.hpp)
      {"tramStop", {{"glass-shelter", &boulevardTramShelterM}, {"ad-shelter", &downtownTramShelterM}}},
      {"kiosk", {{"plain", &kioskM}, {"green-dome", &boulevardNewsstandM}, {"green-round", &kioskM}}},
      {"postbox", {{"blue-legs", &uspsBoxM}, {"yellow-post", &laPosteBoxM}}},
      {"callBox", {{"gamewell-box", &downtownFireAlarmBoxM}, {"torch-post", &nycFireAlarmBoxM}}},
      {"bench", {{"slats", &benchM}, {"twin-seat", &boulevardBenchM}}},
      {"wallLamp", {{"lantern", &wallLampM}, {"swan-neck", &boulevardWallLampM}}},
      {"cornerBarrier", {{"cross-rail", &boulevardBarrierM}}},
  };
  static const Shelf none;
  const auto it = ALL.find(kind);
  return it == ALL.end() ? none : it->second;
}

/** the model of an entry; none for "" and, said once in the log by the first who asks, for a key this version does not have */
inline const Model* find(const std::string& kind, const std::string& key) {
  if (key.empty()) return nullptr;
  const Shelf& s = shelf(kind);
  const auto it = s.find(key);
  if (it != s.end()) return it->second;
  static const bool told = (std::fprintf(stderr, "[furniture] no %s is called \"%s\"\n", kind.c_str(), key.c_str()), true);
  (void)told;
  return nullptr;
}

}  // namespace furniture_catalog
}  // namespace geo
