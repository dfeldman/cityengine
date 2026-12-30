// profile/profile.hpp — everything the game knows about the kind of place a city is, read once from
// public/cities/<city>/post/profile.json. That file is made by `runtime/tools/postbake.py CITY city_profile` from runtime/data
// (default <- region chain <- city). How to add a field: runtime/CITY-MODULES.md.
//
// Each subject has a small header with its struct, its defaults and its parse function. The defaults are those of
// runtime/data/regions/default.json, so a city without a file is drawn as the default region. Fields that no struct names are
// ignored: some are for the bake alone (deckZones, surveyPins, streetWidths, levelInference …).
#pragma once
#include <cstdio>
#include <exception>
#include <memory>
#include <mutex>
#include <string>
#include "datafs.hpp"
#include "post_files.hpp"
#include "stamp.hpp"
#include "air.hpp"
#include "buildings.hpp"
#include "flags.hpp"
#include "furniture.hpp"
#include "furniture_set.hpp"
#include "ground.hpp"
#include "light.hpp"
#include "locale.hpp"
#include "nature.hpp"
#include "park.hpp"
#include "people.hpp"
#include "roads.hpp"
#include "shops.hpp"
#include "signs.hpp"
#include "sound.hpp"
#include "street_rules.hpp"
#include "surface.hpp"
#include "traffic.hpp"
#include "traits.hpp"
#include "transit.hpp"
#include "water.hpp"
#include "../words/words.hpp"
#include "../places/places.hpp"
#include "../town.hpp"

namespace geo {

struct Profile {
  words::WordsPtr words = words::none();    // what is written and said there (words/words.hpp); never null
  std::string city;                        // the city whose files it was made from: a test map (…-mini) has its big city's
  std::string id = "default";              // the region
  LatLon origin;                           // where this map's local metres start (a test map has its own)
  profile::Traits traits;
  profile::Modules modules;
  profile::Locale locale;
  profile::Roads roads;
  profile::Signs signs;
  profile::Furniture furniture;
  profile::FurnitureSet furnitureSet;
  profile::Flags flags;
  profile::Water water;
  profile::Ground ground;
  profile::Buildings buildings;
  profile::Shops shops;
  profile::Light light;
  profile::People people;
  profile::Bike bike;
  profile::Traffic traffic;
  profile::StreetRules streetRules;
  profile::Transit transit;
  profile::Surface surface;
  profile::Nature nature;
  profile::Flora flora;
  profile::Sound sound;
  profile::Air air;
  ParkStyle park;

  std::shared_ptr<const places::Places> placeFiles = std::make_shared<const places::Places>();
  /** the city's list of one kind of place (geo/places): empty when it has none */
  template <class T> const T& places() const { return placeFiles->get<T>(); }
};

using ProfilePtr = std::shared_ptr<const Profile>;

namespace profile {

inline Profile parse(const Json& j) {
  Profile p;
  take(j, "city", p.city);
  take(j, "id", p.id);
  if (const Json* o = j.find("origin")) p.origin = {(*o)["lat"].n, (*o)["lon"].n};
  parse(p.traits, j);
  parse(p.modules, j);
  parse(p.locale, j);
  parse(p.roads, j);
  parse(p.signs, j);
  parse(p.furniture, j);
  parse(p.furnitureSet, j);
  parse(p.flags, j);
  parse(p.water, j);
  parse(p.ground, j);
  parse(p.buildings, j);
  parse(p.shops, j);
  parse(p.light, j);
  parse(p.people, j);
  parse(p.bike, j);
  parse(p.traffic, j);
  parse(p.streetRules, j);
  parse(p.transit, j);
  parse(p.surface, j);
  parse(p.nature, j);
  parse(p.flora, j);
  parse(p.sound, j);
  parse(p.air, j);
  parse(p.park, j);
  return p;
}

inline std::string pathOf(const std::string& root, const std::string& city) { return postfiles::path(root, city, "profile.json"); }

/** reads the file; without one (or with a broken one) the default region, and one line in the log */
inline Profile read(const std::string& root, const std::string& city) {
  const std::string path = pathOf(root, city);
  std::string text;
  if (!datafs::read(path, text)) {
    std::fprintf(stderr, "[profile] no %s: %s is drawn as the default region (make it with runtime/tools/postbake.py)\n", path.c_str(), city.c_str());
    return {};
  }
  try {
    const Json j = Json::parse(text);
    Profile p = parse(j);
    std::set<std::string> kinds;
    take(j, "places", kinds);
    p.placeFiles = std::make_shared<const places::Places>(postfiles::folder(root, city) + "/places", kinds);
    town::loadHeat(root, city);   // the city's heat table (town.hpp), read with its profile
    return p;
  }
  catch (const std::exception& e) {
    std::fprintf(stderr, "[profile] %s does not parse (%s): %s is drawn as the default region\n", path.c_str(), e.what(), city.c_str());
    return {};
  }
}

/** the city's profile, shared by all who hold it: the file is read again only when nobody has it any more */
inline ProfilePtr load(const std::string& root, const std::string& city) {
  static std::mutex lock;
  static std::string heldPath;
  static std::weak_ptr<const Profile> held;
  std::lock_guard<std::mutex> guard(lock);
  const std::string path = pathOf(root, city);
  if (path == heldPath) if (ProfilePtr p = held.lock()) return p;
  stamp::report(root, city);
  auto made = std::make_shared<Profile>(read(root, city));
  made->words = words::load(root, city);
  const ProfilePtr p = made;
  heldPath = path;
  held = p;
  return p;
}

/** the same for one who only knows a folder of the city, ".../public/cities/<city>/..." */
inline ProfilePtr none();
inline ProfilePtr loadFor(const std::string& folder) {
  const std::string mark = "/public/cities/";
  const size_t at = folder.find(mark);
  if (at == std::string::npos) return none();
  const size_t name = at + mark.size();
  return load(folder.substr(0, at), folder.substr(name, folder.find('/', name) - name));
}

/** the default region: what a city object holds before it is set up */
inline ProfilePtr none() {
  static const ProfilePtr p = std::make_shared<const Profile>();
  return p;
}

}  // namespace profile
}  // namespace geo
