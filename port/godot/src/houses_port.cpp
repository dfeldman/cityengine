// houses_port.cpp — see houses_port.h. Counterpart: render/paris-houses.ts parisHousesLayer.build (geo/paris_houses.hpp).
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "houses_port.h"
#include "quality.h"
#include "../../geo/paris_houses.hpp"

#include <cstdlib>
#include <set>

namespace gp {
using namespace godot;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
}

struct HousesBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; bool on = true, debug = false;
  std::atomic<long> nTiles{0}, nHouses{0}, nTris{0};
};

HousesBuilder::HousesBuilder() {}
HousesBuilder::~HousesBuilder() {}
bool HousesBuilder::on() const { return I && I->on; }
long HousesBuilder::tiles() const { return I ? I->nTiles.load() : 0; }
long HousesBuilder::houses() const { return I ? I->nHouses.load() : 0; }
long HousesBuilder::tris() const { return I ? I->nTris.load() : 0; }

void HousesBuilder::init(const geo::CityData& cd, geo::City& city) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.debug = envOn("GP_DEBUG");
  // game.ts:1046 the layer is added for the Paris region only
  m.on = gq::cfg().parisHouses && !envOn("GP_NOHOUSES") && geo::profile::isParisLook(*cd.profile);
}

void HousesBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->on) return;
  Impl& m = *I;
  const geo::TileData* own = m.cd->tileAt(key);
  if (!own) return;
  std::vector<const geo::PackedBuilding*> mine;
  for (const geo::PackedBuilding& b : own->buildings) if (geo::houses::isParisHouse(b)) mine.push_back(&b);
  if (mine.empty()) return;
  // tiles.ts:356 nearOf over the loaded tiles (a tile that was not loaded is just absent)
  std::vector<const geo::PackedBuilding*> buildings; std::vector<const geo::PackedEdge*> edges; std::set<double> seen;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const geo::TileData* t = m.cd->tileAt(geo::tileKeyStr(tx + dx, tz + dz));
    if (!t) continue;
    for (const geo::PackedEdge& e : t->edges) if (!seen.count(e.id)) { seen.insert(e.id); edges.push_back(&e); }
    for (const geo::PackedBuilding& b : t->buildings) buildings.push_back(&b);
  }
  geo::Terrain& terrain = *m.city->terrain;
  geo::houses::TileResult r = geo::houses::buildTile(mine, buildings, edges, [&terrain](double x, double z) { return terrain.heightAt(x, z); });
  if (r.mesh.indices.empty()) return;  // paris-houses.ts:190
  Part p; p.name = "parisHouses:" + key; p.mat = "cartoonLandmark"; p.pri = 0;  // paris-houses.ts:191-195 cartoonMaterial 'cartoonLandmark', renderingGroupId 3
  p.d = pack(r.mesh, true);
  out.parts.push_back(std::move(p));
  m.nTiles++; m.nHouses += r.houses; m.nTris += (long)r.mesh.indices.size() / 3;
  if (m.debug) std::fprintf(stderr, "[houses] %s: %d houses %ld tris\n", key.c_str(), r.houses, (long)r.mesh.indices.size() / 3);
}
}  // namespace gp
