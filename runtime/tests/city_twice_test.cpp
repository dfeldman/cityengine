// city_twice_test: one city after another at the same address, as when the player changes the city: the second must not get what was remembered
// of the first (30 Dec 2026: lamp rules, metro entrances, gardens, the shore were kept in static maps by the city's address; a crash or the wrong lamps).
#include <cstdio>
#include <cstdlib>
#include <new>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
using namespace geo;
int main() {
  const std::string root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "."; int fails = 0, asked = 0; alignas(City) static unsigned char place[sizeof(City)];
  for (const char* name : {"paris-centre", "san-francisco", "paris-centre"}) {
    CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); City* c = new (place) City(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); if (!c->proj && cd.proj) c->proj = *cd.proj;
    int n = 0; struct Mark { int v = 0; }; if (c->kept<Mark>().v++) { std::printf("FAIL %s: the last city's mark is still there\n", name); fails++; }
    for (const auto& r : c->profile->places<places::StreetLamps>().rules) if (lampNamed(r.lamp)) for (const auto& street : r.streets) {
      const Point a = c->proj->toLocal(r.box[0]), b = c->proj->toLocal(r.box[1]); PackedEdge e; e.name = street; n++;
      const LampRule* got = lampRuleFor(*c, e, {{(a.x + b.x) / 2, (a.z + b.z) / 2}}); if (!got) { std::printf("FAIL %s: no lamps for %s\n", name, street.c_str()); fails++; }
    }
    std::printf("%s: %d streets with lamps of their own\n", name, n); asked += n; c->~City();
  }
  std::printf("city_twice: %d asked, %d failed\n", asked, fails); return fails || !asked;
}
