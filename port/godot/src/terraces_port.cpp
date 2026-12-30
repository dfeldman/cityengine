// terraces_port.cpp — see terraces_port.h. Counterpart: render/terraces.ts terracesLayer.build (geo/terraces.hpp).
#include "../../geo/green_places.hpp"
#include "../../geo/pots.hpp"
#include "../../geo/pot_places.hpp"
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "terraces_port.h"
#include "quality.h"
#include "../../geo/terraces.hpp"

#include <cstdlib>
#include <set>

namespace gp {
using namespace godot;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
}

struct TerracesBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; bool on = true, diners = true, debug = false;
  std::atomic<long> nTiles{0}, nTerraces{0}, nSeats{0}, nTris{0};
  const geo::TileData* tileAt(const std::string& k) const { return cd->tileAt(k); }
};

TerracesBuilder::TerracesBuilder() {}
TerracesBuilder::~TerracesBuilder() {}
bool TerracesBuilder::wantsDiners() const { return I && I->on && I->diners; }
long TerracesBuilder::builtTerraces() const { return I ? I->nTerraces.load() : 0; }
long TerracesBuilder::builtSeats() const { return I ? I->nSeats.load() : 0; }

void TerracesBuilder::init(const geo::CityData& cd, geo::City& city) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.debug = envOn("GP_DEBUG");
  m.on = gq::cfg().terraces && !envOn("GP_NOTERRACES") && !envOn("GP_NOEXTRAS");
  if (!city.profile->furniture.terraces) m.on = false;
  m.diners = gq::cfg().cafeDiners && !envOn("GP_NODINERS");  // game.ts:1009 off 'diners'
}

void TerracesBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  std::vector<geo::greens::Balcony> rails; rails.swap(geo::greens::balconies());   // noted by this worker while it built the tile's houses
  if (!I) return;
  Impl& m = *I;
  const geo::TileData* own = m.tileAt(key);
  if (!own) return;
  if (furn::on() && !envOn("GP_NOGREENS")) {   // pots before shops, weeds at the walls: both cities
    std::vector<const geo::PackedEdge*> near; std::set<double> once; for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const geo::TileData* t = m.tileAt(geo::tileKeyStr(tx + dx, tz + dz))) for (const geo::PackedEdge& e : t->edges) if (once.insert(e.id).second) near.push_back(&e);
    geo::Terrain& te = *m.city->terrain; geo::greens::Places g = geo::greens::places(*own, near, [&te](double x, double z) { return te.heightAt(x, z); }); if (geo::greens::lib().ok) g.boxes = geo::greens::onBalconies(g.marks, rails); const int ours = envOn("GP_OLDPOTS") ? 0 : geo::pots::restyle(g.marks, m.city->profile->furnitureSet.plants == "classic"); if (ours) geo::pots::sweep(g.marks, [&te](double x, double z) { return te.heightAt(x, z); }, true); if (m.debug || envOn("GP_TERDEBUG")) std::fprintf(stderr, "[pots] %s: %d of ours\n", key.c_str(), ours); geo::pots::row(g.marks, [&te](double x, double z) { return te.heightAt(x, z); }, near.empty() ? 1e9 : near[0]->points[0], near.empty() ? 1e9 : near[0]->points[1]); g.marks.erase(std::remove_if(g.marks.begin(), g.marks.end(), [&](const geo::fine::Mark& q) { return m.city->rules.holes.open(q.x, q.z); }), g.marks.end()); if (!g.marks.empty()) addFurniture(out, "greens:" + key, g.marks);
    if (m.debug || envOn("GP_TERDEBUG")) std::fprintf(stderr, "[greens] %s: %d pots, %d weeds, %d boxes on %zu balconies\n", key.c_str(), g.pots, g.weeds, g.boxes, rails.size());
  }
  if (!m.on) return;   // (San Francisco has the greens only)
  bool food = false;
  for (const geo::PackedPoi& p : own->pois) if (p.kind == "food") { food = true; break; }
  if (!food) return;
  // tiles.ts:356 nearOf over the loaded tiles (a tile that was not loaded is just absent)
  std::vector<const geo::PackedBuilding*> buildings; std::vector<const geo::PackedEdge*> edges; std::set<double> seen;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const geo::TileData* t = m.tileAt(geo::tileKeyStr(tx + dx, tz + dz));
    if (!t) continue;
    for (const geo::PackedEdge& e : t->edges) if (!seen.count(e.id)) { seen.insert(e.id); edges.push_back(&e); }
    for (const geo::PackedBuilding& b : t->buildings) buildings.push_back(&b);
  }
  geo::Terrain& terrain = *m.city->terrain;
  const auto hAt = [&terrain](double x, double z) { return terrain.heightAt(x, z); };
  const auto ground = [&terrain](double x, double z) { return terrain.heightAt(x, z) + 0.15; };  // terraces.ts:276 the kerb height: the fallback of groundSampler
  geo::fine::Collect fineOnes(furn::on());
  geo::terraces::Result r = geo::terraces::buildTerraces(buildings, edges, own->pois, hAt, ground, m.diners);
  if (r.n == 0) return;
  for (size_t i = 0; i < r.fronts.size(); i++) { const auto& f = r.fronts[i]; out.terraceFronts.push_back({f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], (double)r.rows[i]}); }
  if (!envOn("GP_OLDPOTS")) { geo::pots::terrace(r.fine, true); geo::pots::sweep(r.fine, hAt, false); }
  r.fine.erase(std::remove_if(r.fine.begin(), r.fine.end(), [&](const geo::fine::Mark& q) { return m.city->rules.holes.open(q.x, q.z); }), r.fine.end());   // no table over a hole
  geo::holecut::drop(r.mesh, geo::holecut::cutsIn(m.city->rules.holes, tx * m.city->TILE, tz * m.city->TILE, (tx + 1) * m.city->TILE, (tz + 1) * m.city->TILE));
  addFurniture(out, "terraces:" + key, r.fine);
  if (!r.mesh.indices.empty()) {
  Part p; p.name = "terraces:" + key; p.mat = "cartoonStatic"; p.tag = "solid"; p.pri = 0;  // terraces.ts:290 renderingGroupId 3, cartoonMaterial 'cartoonTerrace' (the static, non-stone one)
  p.d = pack(r.mesh, true);
  out.parts.push_back(std::move(p)); }
  for (const auto& s : r.seats) if (!m.city->rules.holes.open(s.x, s.z, s.y)) out.seats.push_back({s.x, s.y, s.z, s.yaw, s.tx, s.ty, s.tz});   // people
  m.nTiles++; m.nTerraces += r.n; m.nSeats += (long)r.seats.size(); m.nTris += (long)r.mesh.indices.size() / 3;
  if (m.debug || envOn("GP_TERDEBUG"))
    std::fprintf(stderr, "[terraces] %s: %d terraces %zu seats %ld tris (total %ld terraces, %ld seats, %ld tiles)\n", key.c_str(), r.n, r.seats.size(), (long)r.mesh.indices.size() / 3, m.nTerraces.load(), m.nSeats.load(), m.nTiles.load());
}
}  // namespace gp
