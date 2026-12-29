// post_files.hpp — where the small files of the post-bake lie: <root>/public/cities/<city>/post/<name>.
// A developer can look at a map dressed as another city (its region, language and habits). The map and its lists
// of places stay; its landmarks do not, because their files go by the region. First `tools/postbake.py MAP --as CITY`, then
// the game with --as=CITY, or any program with CITY_AS=CITY in its environment.
// A map without such a folder keeps its own files.
#pragma once
#include <cstdlib>
#include <string>
#include "datafs.hpp"

namespace geo {
namespace postfiles {

/** the city whose dress is worn; "" = each map its own. Set before the first city is opened. */
inline std::string& dress() {
  static std::string id = std::getenv("CITY_AS") ? std::getenv("CITY_AS") : "";
  return id;
}

inline std::string folder(const std::string& root, const std::string& city) { return root + "/public/cities/" + city + "/post"; }

inline std::string path(const std::string& root, const std::string& city, const std::string& name) {
  const std::string own = folder(root, city);
  if (dress().empty()) return own + "/" + name;
  const std::string worn = own + "/as/" + dress() + "/" + name;
  return datafs::exists(worn) ? worn : own + "/" + name;
}

}  // namespace postfiles
}  // namespace geo
