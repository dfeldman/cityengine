// places/zoo_herds.hpp — zoo-herds.json: the animals of the zoos and parks, each herd in its paddock; the buildings and roads inside a paddock (tools/zoo-keepouts.py).
#pragma once
#include "places.hpp"
#include <array>
namespace geo::places {
struct ZooHerds {
  static constexpr const char* KIND = "zoo-herds";
  struct Herd {
    std::string name, species;                    // a species of geo/zoo_species.hpp
    int draw = 0;                                 // the number its random choices start from
    bool offMap = false;                          // beyond the edge of the baked map
    std::vector<std::array<double, 2>> paddock;   // lat, lon
    std::vector<double> sizes;                    // one animal each
    int fence = 0;                                // 1 post and rail, 2 steel mesh
    double sink = 0;
    std::string habitat;
    int rocks = 0, shrubs = 0;
    std::vector<std::string> rockKinds, shrubKinds;
  };
  struct KeepOut { std::string herd; double road = 0; std::vector<LatLon> pts; };   // road 0: a building's ring, else the half width of a road (m)
  std::vector<Herd> herds;
  std::vector<KeepOut> keepOuts;
};
inline void parse(ZooHerds& list, const Json& j) {
  forEach(j, "herds", [&](const Json& e) {
    ZooHerds::Herd h;
    double draw = 0, fence = 0, rocks = 0, shrubs = 0;
    take(e, "name", h.name); take(e, "species", h.species); take(e, "habitat", h.habitat);
    take(e, "draw", draw); take(e, "offMap", h.offMap); take(e, "fence", fence); take(e, "sink", h.sink);
    take(e, "rocks", rocks); take(e, "shrubs", shrubs);
    take(e, "rockKinds", h.rockKinds); take(e, "shrubKinds", h.shrubKinds);
    h.draw = (int)draw; h.fence = (int)fence; h.rocks = (int)rocks; h.shrubs = (int)shrubs;
    for (const Json& s : e["sizes"].a) h.sizes.push_back(s.n);
    for (const Json& p : e["ring"].a) h.paddock.push_back({p[0].n, p[1].n});
    list.herds.push_back(std::move(h));
  });
  forEach(j, "keepOut", [&](const Json& e) {
    ZooHerds::KeepOut k;
    take(e, "herd", k.herd); take(e, "road", k.road); take(e, "line", k.pts);
    list.keepOuts.push_back(std::move(k));
  });
}
}  // namespace geo::places
