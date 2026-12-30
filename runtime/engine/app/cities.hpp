// app/cities.hpp — the cities one can choose (runtime/assets/cities.json, made by tools/postbake/city_list.py from runtime/data/cities).
#pragma once
#include <string>
#include <vector>
#include "datafs.hpp"
#include "json.hpp"

namespace cities {

struct City { std::string id, title; double lat = 0, lon = 0; };

inline const std::vector<City>& all() {
  static const std::vector<City> list = [] {
    std::vector<City> out; std::string text;
    if (geo::datafs::read(geo::datafs::root() + "/runtime/assets/cities.json", text))
      try { for (const geo::Json& c : geo::Json::parse(text).a) out.push_back({c["id"].s, c["title"].s, c["lat"].n, c["lon"].n}); }
      catch (const std::exception& e) { std::fprintf(stderr, "[cities] %s\n", e.what()); }
    return out;
  }();
  return list;
}
/** the entry of a city; none for a test map */
inline const City* find(const std::string& id) {
  for (const City& c : all()) if (c.id == id) return &c;
  return nullptr;
}
inline std::string title(const std::string& id) { const City* c = find(id); return c ? c->title : id; }

}  // namespace cities
