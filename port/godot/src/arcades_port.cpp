// arcades_port.cpp — see arcades_port.h. Counterparts: render/arcades.ts arcadesLayer.build, city/arcade-fronts.ts (geo/arcades.hpp).
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "arcades_port.h"
#include "quality.h"
#include "../../geo/arcades.hpp"

#include <cstdlib>
#include <set>

namespace gp {
using namespace godot;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
}

struct ArcadesBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; bool on = true, debug = false;
  std::atomic<long> nTiles{0}, nArcades{0}, nPiers{0}, nLanterns{0}, nTris{0};
  const geo::TileData* tileAt(const std::string& k) const { return cd->tileAt(k); }
};

ArcadesBuilder::ArcadesBuilder() {}
ArcadesBuilder::~ArcadesBuilder() {}

void ArcadesBuilder::init(const geo::CityData& cd, geo::City& city) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.debug = envOn("GP_DEBUG");
  m.on = gq::cfg().arcades && !envOn("GP_NOARCADES") && !envOn("GP_NOEXTRAS");
  if (m.on && cd.regionId != "paris") m.on = false;  // the strips are Paris-only (haussmann / marais / vosges / classical styles over a covered=arcade footway)
}

void ArcadesBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->on) return;
  Impl& m = *I;
  const geo::TileData* own = m.tileAt(key);
  if (!own) return;
  // tiles.ts:356 nearOf over the loaded tiles (a tile that was not loaded is just absent)
  std::vector<const geo::PackedBuilding*> buildings; std::vector<const geo::PackedEdge*> edges; std::set<double> seen;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const geo::TileData* t = m.tileAt(geo::tileKeyStr(tx + dx, tz + dz));
    if (!t) continue;
    for (const geo::PackedEdge& e : t->edges) if (!seen.count(e.id)) { seen.insert(e.id); edges.push_back(&e); }
    for (const geo::PackedBuilding& b : t->buildings) buildings.push_back(&b);
  }
  geo::Terrain& terrain = *m.city->terrain;
  const geo::arcades::Rect4 rect{tx * m.TILE, tz * m.TILE, (tx + 1) * m.TILE, (tz + 1) * m.TILE};
  geo::arcades::Result r = geo::arcades::buildArcades(buildings, edges, [&terrain](double x, double z) { return terrain.heightAt(x, z); }, m.cd->region, rect);
  if (!r.drew) return;
  Part p; p.name = "arcades:" + key; p.mat = "cartoonLandmark"; p.pri = 0;  // arcades.ts:158 renderingGroupId 3, cartoonMaterial 'cartoonLandmark'
  p.d = pack(r.mesh, true);
  out.parts.push_back(std::move(p));
  if (geo::glowWanted() && !r.lights.empty()) {  // arcades.ts:164 lampGlowMesh(`${name}:glow`, ...)
    geo::MeshBuilder g = geo::lampGlowMesh(r.lights, [&terrain](double x, double z) { return terrain.heightAt(x, z); });
    if (!g.indices.empty()) { Part gp_; gp_.name = "arcades:glow:" + key; gp_.mat = "lampGlow"; gp_.pri = 0; gp_.d = pack(g, false); out.parts.push_back(std::move(gp_)); }
  }
  m.nTiles++; m.nArcades += r.stats.arcades; m.nPiers += r.stats.piers; m.nLanterns += r.stats.lanterns; m.nTris += (long)r.mesh.indices.size() / 3;
  if (m.debug || envOn("GP_ARCDEBUG"))
    std::fprintf(stderr, "[arcades] %s: %d arcades %d piers %d lanterns %ld tris (total %ld arcades, %ld tiles)\n", key.c_str(), r.stats.arcades, r.stats.piers, r.stats.lanterns, (long)r.mesh.indices.size() / 3, m.nArcades.load(), m.nTiles.load());
}
}  // namespace gp
