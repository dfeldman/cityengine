// arcades_port.cpp — see arcades_port.h. Counterparts: render/arcades.ts arcadesLayer.build, city/arcade-fronts.ts (geo/arcades.hpp).
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "arcades_port.h"
#include "quality.h"
#include "../../geo/arcades.hpp"
#include "../../geo/landmarks/paris_gallery_rows.hpp"
#include "tune.hpp"

#include <cstdlib>
#include <set>

namespace gp {
using namespace godot;

namespace {
TUNE(double, GAL_LIGHT, 0.16);   // a lantern's light, of a street lamp's (lamp_port.h)
TUNE(double, GAL_CELL, 25);       // m: the fine parts of the walks (floor pattern, mouldings, balusters) in squares of this size, each drawn within quality.h galleryRange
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
  if (m.on && !cd.profile->traits.arcades) m.on = false;  // the strips are Paris-only (haussmann / marais / vosges / classical styles over a covered=arcade footway)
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
  geo::arcades::Result r = geo::arcades::buildArcades(buildings, edges, [&terrain](double x, double z) { return terrain.heightAt(x, z); }, *m.cd->profile, rect, gq::cfg().galleryRange > 0 ? std::function<bool(const geo::arcades::ArcadeFront&)>(geo::walks::onRow) : nullptr);
  // the walks of gallery_rows.hpp: a plain mesh for the tile, the fine parts in squares
  geo::MeshBuilder walks; std::map<std::pair<int, int>, geo::MeshBuilder> fine; std::vector<geo::walks::Light> lit;
  if (gq::cfg().galleryRange > 0) {
    const auto st = geo::walks::buildRows([&](double, double) { return &walks; }, [&](double x, double z) { return &fine[{(int)std::floor(x / GAL_CELL), (int)std::floor(z / GAL_CELL)}]; }, lit, edges, [&terrain](double x, double z) { return terrain.heightAt(x, z); }, rect);
    if (st.bays) {
      long ft = 0; Part p; p.name = "arcades:walk:" + key; p.mat = "cartoonLandmark"; p.pri = 0; p.d = pack(walks, true); out.parts.push_back(std::move(p));
      for (auto& c : fine) { if (c.second.indices.empty()) continue; ft += (long)c.second.indices.size() / 3; Part q; q.name = "arcades:fine:" + key + ":" + std::to_string(c.first.first) + "_" + std::to_string(c.first.second); q.mat = "cartoonLandmark"; q.pri = 0; q.d = pack(c.second, true); out.parts.push_back(std::move(q)); }
      if (m.debug || envOn("GP_ARCDEBUG")) std::fprintf(stderr, "[walks] %s: %d bays %d piers %d moved %zu tris near by %ld in %zu squares\n", key.c_str(), st.bays, st.piers, st.slid, walks.indices.size() / 3, ft, fine.size());
    }
  }
  for (const auto& q : lit) { geo::LampLight l; l.x = q.x; l.z = q.z; l.h = q.h; l.r = q.r; r.lights.push_back(l); }
  if (!r.lights.empty()) { std::vector<geo::LampAt> at; for (const auto& L : r.lights) at.push_back({(float)L.x, (float)(terrain.heightAt(L.x, L.z) + L.h), (float)L.z, 0, (float)GAL_LIGHT}); geo::LampBook& b = geo::lampBook(); std::lock_guard<std::mutex> g(b.mu); b.tiles["walks:" + key] = std::move(at); b.version++; }
  if (!r.drew && walks.indices.empty() && r.lights.empty()) return;
  if (r.drew) { Part p; p.name = "arcades:" + key; p.mat = "cartoonLandmark"; p.pri = 0;  // arcades.ts:158 renderingGroupId 3, cartoonMaterial 'cartoonLandmark'
  p.d = pack(r.mesh, true);
  out.parts.push_back(std::move(p)); }
  if (geo::glowWanted() && !r.lights.empty()) {  // arcades.ts:164 lampGlowMesh(`${name}:glow`, ...)
    geo::MeshBuilder g = geo::lampGlowMesh(r.lights, [&terrain](double x, double z) { return terrain.heightAt(x, z); });
    if (!g.indices.empty()) { Part gp_; gp_.name = "arcades:glow:" + key; gp_.mat = "lampGlow"; gp_.pri = 0; gp_.d = pack(g, false); out.parts.push_back(std::move(gp_)); }
  }
  m.nTiles++; m.nArcades += r.stats.arcades; m.nPiers += r.stats.piers; m.nLanterns += r.stats.lanterns; m.nTris += (long)r.mesh.indices.size() / 3;
  if (m.debug || envOn("GP_ARCDEBUG"))
    std::fprintf(stderr, "[arcades] %s: %d arcades %d piers %d lanterns %ld tris (total %ld arcades, %ld tiles)\n", key.c_str(), r.stats.arcades, r.stats.piers, r.stats.lanterns, (long)r.mesh.indices.size() / 3, m.nArcades.load(), m.nTiles.load());
}
/** a mesh of small things, in squares each drawn near by only: "arcades:fine:…" (ground_port.h makeNode, trace_grid.hpp partInfo) */
void ArcadesBuilder::nearParts(const geo::MeshBuilder& m, const std::string& name, TileGround& out) {
  std::map<std::pair<int, int>, geo::MeshBuilder> cells; std::map<std::pair<int, int>, std::vector<int64_t>> at; const size_t nv = m.vertexCount();
  for (size_t i = 0; i + 2 < m.indices.size(); i += 3) {
    const uint32_t a = m.indices[i]; const std::pair<int, int> c{(int)std::floor(m.positions[a * 3] / GAL_CELL), (int)std::floor(m.positions[a * 3 + 2] / GAL_CELL)}; geo::MeshBuilder& b = cells[c]; auto& to = at[c]; if (to.empty()) to.assign(nv, -1);
    for (int k = 0; k < 3; k++) { const uint32_t v = m.indices[i + (size_t)k]; if (to[v] < 0) { to[v] = (int64_t)b.vertexCount(); for (int j = 0; j < 3; j++) { b.positions.push_back(m.positions[v * 3 + (size_t)j]); b.normals.push_back(m.normals[v * 3 + (size_t)j]); } for (int j = 0; j < 2; j++) b.uvs.push_back(m.uvs[v * 2 + (size_t)j]); for (int j = 0; j < 4; j++) b.colors.push_back(m.colors[v * 4 + (size_t)j]); } b.indices.push_back((uint32_t)to[v]); }
  }
  for (auto& c : cells) { Part q; q.name = "arcades:fine:" + name + ":" + std::to_string(c.first.first) + "_" + std::to_string(c.first.second); q.mat = "cartoonLandmark"; q.pri = 0; q.d = pack(c.second, true); out.parts.push_back(std::move(q)); }
}
}  // namespace gp
