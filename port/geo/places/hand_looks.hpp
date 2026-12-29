// places/hand_looks.hpp — hand-looks.json: buildings somebody looked at, by their number in OSM, and quarters with paints of their own;
// building-labels.json: the same read off photographs by a model (geo/hand_looks.hpp).
#pragma once
#include <optional>
#include "../palette.hpp"
#include "places.hpp"

namespace geo::places {
struct HandLooks {
  static constexpr const char* KIND = "hand-looks";
  struct Entry { std::string name, palette; std::optional<std::string> style; std::optional<Json> dress; std::vector<double> ids; };
  struct Area { std::string name; std::vector<LatLon> ring; std::vector<std::pair<std::string, std::vector<Palette>>> styles; };
  std::vector<std::pair<std::string, Json>> palettes;   // paints as an entry lays them over a building's own
  std::vector<Entry> entries;
  std::vector<Area> areas;
};
inline void parse(HandLooks& s, const Json& j) {
  forEach(j, "palettes", [&](const Json& e) {
    Json p = Json::object();
    for (const auto& kv : e.o) if (kv.first != "name") p.set(kv.first, kv.second);
    s.palettes.push_back({e["name"].s, p});
  });
  forEach(j, "entries", [&](const Json& e) {
    HandLooks::Entry r{e["name"].s, e["palette"].s, {}, {}, {}};
    if (const Json* v = e.find("style")) r.style = v->s;
    if (const Json* v = e.find("dress")) r.dress = *v;
    for (const Json& id : e["ids"].a) r.ids.push_back(id.n);
    s.entries.push_back(std::move(r));
  });
  forEach(j, "areas", [&](const Json& e) {
    HandLooks::Area a{e["name"].s, ring(e, "ring"), {}};
    for (const Json& st : e["styles"].a) {
      std::vector<Palette> all;
      for (const Json& p : st["palettes"].a) all.push_back(paletteFromJson(p));
      a.styles.push_back({st["style"].s, std::move(all)});
    }
    s.areas.push_back(std::move(a));
  });
}

struct BuildingLabels {
  static constexpr const char* KIND = "building-labels";
  Json labels;   // by OSM id
};
inline void parse(BuildingLabels& s, const Json& j) { s.labels = j; }
}  // namespace geo::places
