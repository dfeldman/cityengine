// road_signs_port.cpp — see road_signs_port.h. Counterparts: render/road-signs.ts RoadSigns.build (geo/road_signs.hpp), game.ts:1302 its wiring.
#include "tune.hpp"
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "road_signs_port.h"
#include "quality.h"
#include "../../geo/road_signs.hpp"
#include "../../geo/game/map_graph.hpp"
#include "../../geo/prepare.hpp"

#include <cstdlib>
#include <mutex>
#include <set>

namespace gp {
using namespace godot;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
/** how many rings of tiles round the built one the street graph is made from: a street is filed in every tile it crosses, and the far end of a long one has its own
 *  streets (the junction counts that decide dead ends and one-way entries) two tiles off. The game's graph holds every full tile; this is what one tile's build needs. */
TUNE(int, GRAPH_R, 2);
}

struct RoadSignsBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; bool on = false, debug = false;
  geo::roadsigns::Catalogue cat; bool parking = false; std::string catId;
  geo::ParkStyle parkStyle;
  std::mutex parkMu; std::map<std::string, geo::park::Mask> parkMasks;
  std::atomic<long> nTiles{0}, nPosts{0}, nTris{0};
  const geo::TileData* tileAt(const std::string& k) const { return cd->tileAt(k); }
  /** game.ts:1303 parkMap.contains(x, z, TILE): the park mask of the tile the point is in (park-area.ts parkMask over its areas; built once per tile) */
  bool inPark(double x, double z) {
    const std::string k = geo::tileKeyStr(std::floor(x / TILE), std::floor(z / TILE));
    geo::park::Mask m;
    { std::lock_guard<std::mutex> g(parkMu);
      auto it = parkMasks.find(k);
      if (it == parkMasks.end()) {
        const geo::TileData* t = tileAt(k);
        it = parkMasks.emplace(k, t ? geo::park::parkMask(t->areas, parkStyle.minPieceM2, t->buildings.size()) : geo::park::Mask()).first;
      }
      m = it->second; }
    return m ? m(x, z) : false;
  }
};

RoadSignsBuilder::RoadSignsBuilder() {}
RoadSignsBuilder::~RoadSignsBuilder() {}

void RoadSignsBuilder::init(const geo::CityData& cd, geo::City& city) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.debug = envOn("GP_DEBUG");
  if (!gq::cfg().roadSigns || envOn("GP_NOROADSIGNS")) return;
  const auto& rs = cd.profile->signs.road;
  if (!rs) return;
  const auto file = [&](const std::string& id) { return geo::Json::parse(geo::cityReadFile(cd.root + "/runtime/assets/roadsigns/" + id + ".json")); };
  const geo::Json own = file(rs->catalogue);
  const std::string lender = geo::roadsigns::borrowedFrom(own);
  m.cat = geo::roadsigns::loadCatalogue(lender.empty() ? own : file(lender));
  geo::roadsigns::leaveOut(m.cat, own);
  m.parking = rs->parking; m.catId = lender.empty() ? rs->catalogue : lender;   // (catId names the picture)
  m.parkStyle = cd.profile->park;
  m.on = true;
}

std::string RoadSignsBuilder::atlasPath() const { return I && I->on ? "/runtime/assets/roadsigns/" + I->catId + ".png" : ""; }
std::string RoadSignsBuilder::atlasKey() const { return I && I->on ? "roadSign:" + I->catId : ""; }

void RoadSignsBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->on) return;
  Impl& m = *I;
  const geo::TileData* own = m.tileAt(key);
  if (!own) return;
  // tiles.ts:356 nearOf over the loaded tiles (a tile that was not loaded is just absent): the edges (each id once) and the furniture of the 3x3
  std::vector<const geo::PackedEdge*> edges; std::vector<const geo::PackedFurniture*> furn; std::set<double> seen;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const geo::TileData* t = m.tileAt(geo::tileKeyStr(tx + dx, tz + dz));
    if (!t) continue;
    for (const geo::PackedEdge& e : t->edges) if (seen.insert(e.id).second) edges.push_back(&e);
    for (const geo::PackedFurniture& f : t->furniture) furn.push_back(&f);
  }
  // the street graph (game.ts:681): GRAPH_R rings of loaded tiles, in key order (a street's end node lists its streets in the order the tiles were added)
  std::vector<std::pair<std::string, const geo::TileData*>> ring;
  for (int dz = -GRAPH_R; dz <= GRAPH_R; dz++) for (int dx = -GRAPH_R; dx <= GRAPH_R; dx++) {
    const std::string k = geo::tileKeyStr(tx + dx, tz + dz);
    if (const geo::TileData* t = m.tileAt(k)) ring.push_back({k, t});
  }
  std::sort(ring.begin(), ring.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
  geo::ride::RideGraph graph;
  for (const auto& kt : ring) geo::game::addTileEdges(graph, *kt.second);
  // game.ts:1301 signals over city.lit (city.litDecided: asked only once the junction's tile has decided its lights)
  geo::City* city = m.city;
  geo::sim::Signals signals(graph, [city](geo::ride::Id id) { return city->lit.has((double)id); }, [city](geo::ride::Id id) { return city->litDecided((double)id); });
  const geo::roadsigns::ControlFn control = [&](geo::ride::Id id) -> std::shared_ptr<const geo::sim::Control> { return city->litDecided((double)id) ? signals.control(id) : nullptr; };
  geo::Terrain& terrain = *city->terrain;
  const geo::roadsigns::Rect rect{tx * m.TILE, tz * m.TILE, (tx + 1) * m.TILE, (tz + 1) * m.TILE};
  geo::roadsigns::Result r = geo::roadsigns::build(m.cat, m.parking, *own, edges, furn, graph, control, [&terrain](double x, double z) { return terrain.heightAt(x, z); },
                                                   [&m](double x, double z) { return m.inPark(x, z); }, rect);
  if (envOn("GP_RSDEBUG") && r.mesh.indices.empty()) { std::string c; for (const auto& kv : r.count) c += " " + kv.first + "=" + std::to_string((int)kv.second); std::fprintf(stderr, "[roadsigns] %s: none (%d edges, graph %d edges)%s\n", key.c_str(), (int)own->edges.size(), (int)graph.edgeIdx.size(), c.c_str()); }
  if (r.mesh.indices.empty()) return;
  Part p; p.name = "roadsigns:" + key; p.mat = "roadSign:" + m.catId; p.pri = 0;  // road-signs.ts renderingGroupId 3
  p.d = pack(r.mesh, false);
  out.parts.push_back(std::move(p));
  m.nTiles++; m.nPosts += (long)r.posts.size(); m.nTris += (long)r.mesh.indices.size() / 3;
  if (m.debug || envOn("GP_RSDEBUG"))
    std::fprintf(stderr, "[roadsigns] %s: %d posts %ld tris (total %ld posts, %ld tiles)\n", key.c_str(), (int)r.posts.size(), (long)r.mesh.indices.size() / 3, m.nPosts.load(), m.nTiles.load());
}
}  // namespace gp
