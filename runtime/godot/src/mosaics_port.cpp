// mosaics_port.cpp — see mosaics_port.h. Counterpart: render/street-mosaics.ts StreetMosaics.build (geo/street_mosaics.hpp).
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "mosaics_port.h"
#include "quality.h"
#include "../../geo/street_mosaics.hpp"
#include "places/street_mosaics.hpp"

#include <cstdlib>
#include <fstream>
#include <set>

namespace gp {
using namespace godot;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
}

struct MosaicsBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; bool on = true, debug = false; double mult = 1;
  std::vector<geo::mosaics::Given> given; std::map<std::string, geo::mosaics::UV> uv;
  std::atomic<long> nTiles{0}, nPieces{0}, nHalls{0}, nSquares{0}, nTris{0};
};

MosaicsBuilder::MosaicsBuilder() {}
MosaicsBuilder::~MosaicsBuilder() {}
long MosaicsBuilder::pieces() const { return I ? I->nPieces.load() : 0; }
long MosaicsBuilder::tiles() const { return I ? I->nTiles.load() : 0; }
long MosaicsBuilder::halls() const { return I ? I->nHalls.load() : 0; }
long MosaicsBuilder::squares() const { return I ? I->nSquares.load() : 0; }

void MosaicsBuilder::init(const geo::CityData& cd, geo::City& city) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.debug = envOn("GP_DEBUG");
  const gq::Cfg& q = gq::cfg();
  m.on = q.mosaics && !envOn("GP_NOMOSAICS") && !envOn("GP_NOEXTRAS") && cd.profile->modules.has("mosaics");  // game.ts:1306 roadSigns.catalogue === 'fr'
  m.mult = q.mosaicSquare; geo::mosaics::MOSAICS.lift = q.mosaicLift;
  if (!m.on) return;
  try {
    const geo::Projection pr({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n});  // game.ts:1306 new StreetMosaics(scene, terrain, pkg.origin)
    m.given = geo::mosaics::givenOf(cd.profile->places<geo::places::StreetMosaics>().data, pr);
    const geo::Json a = geo::Json::parse(geo::cityReadFile(cd.root + "/runtime/assets/mosaics/atlas.json"));
    for (const auto& kv : a["uv"].o) m.uv[kv.first] = {kv.second["u0"].n, kv.second["v0"].n, kv.second["u1"].n, kv.second["v1"].n, kv.second["aspect"].n};
  } catch (const std::exception& e) { UtilityFunctions::printerr(String("mosaics: ") + e.what()); m.on = false; }
}

void MosaicsBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->on) return;
  Impl& m = *I;
  if (!m.cd->tileAt(key)) return;
  // tiles.ts:356 nearOf over the loaded tiles: edges (each id once), buildings + claimed, areas of the 3x3 (a tile not loaded is just absent)
  std::vector<const geo::PackedEdge*> edges; std::vector<const geo::PackedBuilding*> blds; std::vector<const geo::TileArea*> areas; std::set<double> seen;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const geo::TileData* t = m.cd->tileAt(geo::tileKeyStr(tx + dx, tz + dz));
    if (!t) continue;
    for (const geo::PackedEdge& e : t->edges) if (!seen.count(e.id)) { seen.insert(e.id); edges.push_back(&e); }
    for (const geo::PackedBuilding& b : t->buildings) blds.push_back(&b);
    for (const geo::TileArea& a : t->areas) areas.push_back(&a);
  }
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const geo::TileData* t = m.cd->tileAt(geo::tileKeyStr(tx + dx, tz + dz));
    if (t) for (const geo::PackedBuilding& b : t->claimedBuildings) blds.push_back(&b);
  }
  geo::Terrain& terrain = *m.city->terrain;
  const geo::mosaics::Rect rect{tx * m.TILE, tz * m.TILE, (tx + 1) * m.TILE, (tz + 1) * m.TILE};
  geo::mosaics::Result r = geo::mosaics::build(m.given, m.uv, edges, blds, areas, [&terrain](double x, double z) { return terrain.heightAt(x, z); }, rect, m.mult);
  if (r.mesh.indices.empty()) return;
  Part p; p.name = "mosaics:" + key; p.mat = "mosaics"; p.pri = 0;  // street-mosaics.ts:252 group 3, depth LEQUAL, zOffset -3
  p.d = pack(r.mesh, false);
  out.parts.push_back(std::move(p));
  m.nTiles++; m.nPieces += (long)r.spots.size(); m.nHalls += r.halls; m.nSquares += r.squares; m.nTris += (long)r.mesh.indices.size() / 3;
  if (m.debug || envOn("GP_MOSAICDEBUG"))
    std::fprintf(stderr, "[mosaics] %s first piece at (%.1f, %.2f, %.1f) ", key.c_str(), r.mesh.positions[0], r.mesh.positions[1], r.mesh.positions[2]),
    std::fprintf(stderr, "[mosaics] %s: %zu pieces (%d halls, %d mapped, %d squares) (total %ld pieces, %ld tiles)\n", key.c_str(), r.spots.size(), r.halls, r.osm, r.squares, m.nPieces.load(), m.nTiles.load());
}
}  // namespace gp
