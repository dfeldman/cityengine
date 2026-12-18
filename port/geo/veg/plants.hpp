// geo::veg plants — src/render/plants.ts (shrubs and flowers in parks): plantTile, bedPlanting, the model pick and instance matrices of Plants.update, the shrub
// core mound; src/city/zone-planting.ts PlantZones (shrubs/allShrubs); src/render/infill.ts woodAt. Placement is decided at RUN time per tile (not baked), from
// tile.areas + tile.edges + the tile's unthickened plantings. addDeck/addPlants (landmark-driven) are ported as the same functions, tested by plants_test (golden/plants.ts) for the landmark-named half; plantTile/update by veg_test.
#pragma once
#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <unordered_map>
#include "trees.hpp"

namespace geo {
namespace veg {

struct Rect { double x0, z0, x1, z1; };
struct Planted {
  double x = 0, z = 0, s = 1, spin = 0; bool flower = false;
  std::optional<double> y; std::string species; std::optional<double> dy; bool raw = false;  // a deck / a landmark's named plant
};

// plants.ts:67 hash(x, z, salt) in [0, 1)
inline double plantsHash(double x, double z, double salt) {
  int32_t h = imul(toInt32(jsRound(x * 10)) ^ 0x27d4eb2d, 0x9e3779b1) ^ imul(toInt32(jsRound(z * 10)) + salt, 0x85ebca77);
  h ^= (int32_t)((uint32_t)h >> 15);
  h = imul(h, 0xc2b2ae3d);
  h ^= (int32_t)((uint32_t)h >> 13);
  return (double)(uint32_t)h / 4294967296.0;
}
// plants.ts:75
inline bool insideFlat(const std::vector<double>& r, double x, double z) {
  bool o = false;
  for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2)
    if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
  return o;
}
// plants.ts:83
inline double edgeDistance(const std::vector<double>& r, double x, double z) {
  double best = INFINITY;
  for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) {
    const double ax = r[j], az = r[j + 1], bx = r[i], bz = r[i + 1], dx = bx - ax, dz = bz - az;
    const double t = jsMax(0, jsMin(1, ((x - ax) * dx + (z - az) * dz) / jsOr1(dx * dx + dz * dz)));
    best = jsMin(best, jsHypot({ax + dx * t - x, az + dz * t - z}));
  }
  return best;
}
// infill.ts:71 woodAt
inline std::function<double(double, double)> woodAt(const std::vector<Planting>& ps) {
  auto grid = std::make_shared<std::unordered_map<int32_t, std::vector<std::pair<double, double>>>>();
  for (const Planting& p : ps) if (p.park) (*grid)[cellKey(p.x, p.z, INFILL_NEIGHBOUR)].push_back({p.x, p.z});
  if (grid->empty()) return [](double, double) { return 0.0; };
  return [grid](double x, double z) {
    int n = 0;
    for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) {
      auto it = grid->find(cellKey(x + dx * INFILL_NEIGHBOUR, z + dz * INFILL_NEIGHBOUR, INFILL_NEIGHBOUR));
      if (it == grid->end()) continue;
      for (auto& q : it->second) if (jsHypot({q.first - x, q.second - z}) < INFILL_NEIGHBOUR) n++;
    }
    return jsMin(1, n / 3.0);
  };
}

// ---- zone-planting.ts PlantZones (the shrub side; the bake-time tree rules are not here)
struct ZoneShrubs { std::optional<double> density; std::vector<std::string> shrubs, flowers; };
struct PlantZone { std::vector<double> ring; double bbox[4]; double priority; std::optional<ZoneShrubs> shrubs; };
class PlantZones {
 public:
  std::vector<PlantZone> zones;  // planting zones, priority-descending (stable)
  // from the golden's compact dump: [{ring, bbox, priority, shrubs|null}]
  static PlantZones fromJson(const Json& arr) {
    PlantZones z;
    for (const Json& j : arr.a) {
      PlantZone p; for (const Json& v : j["ring"].a) p.ring.push_back(v.n);
      for (int i = 0; i < 4; i++) p.bbox[i] = j["bbox"][i].n;
      p.priority = j["priority"].n;
      if (j["shrubs"].type == Json::Obj) {
        ZoneShrubs s; if (j["shrubs"].has("density")) s.density = j["shrubs"]["density"].n;
        for (const Json& v : j["shrubs"]["shrubs"].a) s.shrubs.push_back(v.s);
        for (const Json& v : j["shrubs"]["flowers"].a) s.flowers.push_back(v.s);
        p.shrubs = s;
      }
      z.zones.push_back(p);
    }
    std::stable_sort(z.zones.begin(), z.zones.end(), [](const PlantZone& a, const PlantZone& b) { return b.priority < a.priority; });  // zone-planting.ts:25
    return z;
  }
  const ZoneShrubs* shrubs(double x, double z) const {  // zone-planting.ts:67 (cells are an index only: containment decides)
    for (const PlantZone& zn : zones) {
      if (x < zn.bbox[0] || x > zn.bbox[2] || z < zn.bbox[1] || z > zn.bbox[3] || !insideFlat(zn.ring, x, z)) continue;
      if (zn.shrubs) return &*zn.shrubs;
    }
    return nullptr;
  }
  // zone-planting.ts:69 allShrubs: the cells map's insertion order (CELL 250), each cell's list in priority order, a rule once
  std::vector<const ZoneShrubs*> allShrubs() const {
    constexpr double CELL = 250;
    std::vector<std::vector<const PlantZone*>> cells; std::map<std::pair<int, int>, int> at;
    for (const PlantZone& zn : zones)
      for (int i = (int)std::floor(zn.bbox[0] / CELL); i <= (int)std::floor(zn.bbox[2] / CELL); i++)
        for (int j = (int)std::floor(zn.bbox[1] / CELL); j <= (int)std::floor(zn.bbox[3] / CELL); j++) {
          auto it = at.find({i, j});
          if (it == at.end()) { at[{i, j}] = (int)cells.size(); cells.push_back({&zn}); } else cells[it->second].push_back(&zn);
        }
    std::vector<const ZoneShrubs*> out;
    for (auto& l : cells) for (const PlantZone* zn : l) if (zn->shrubs && std::find(out.begin(), out.end(), &*zn->shrubs) == out.end()) out.push_back(&*zn->shrubs);
    return out;
  }
};

// plants.ts:111 bedPlanting: a designed bed (a deck's gardens), a plant every 1.5 m in drifts
inline std::vector<Planted> bedPlanting(const std::vector<double>& ring, const Rect& rect) {
  std::vector<Planted> out; const double STEP = 1.5;
  for (double x = std::ceil(rect.x0 / STEP) * STEP; x < rect.x1; x += STEP) for (double z = std::ceil(rect.z0 / STEP) * STEP; z < rect.z1; z += STEP) {
    const double jx = x + (plantsHash(x, z, 21) - 0.5) * STEP * 0.7, jz = z + (plantsHash(x, z, 22) - 0.5) * STEP * 0.7;
    if (!insideFlat(ring, jx, jz) || edgeDistance(ring, jx, jz) < 0.35) continue;
    const double drift = std::sin(jx / 4.3 + 1.7) + std::sin(jz / 3.7) + std::sin((jx + jz) / 6.1);
    if (plantsHash(x, z, 23) < 0.12) continue;
    Planted p; p.x = jx; p.z = jz;
    if (drift > 0.6) { p.s = 0.9 + plantsHash(x, z, 24) * 0.4; p.spin = plantsHash(x, z, 25) * M_PI * 2; p.flower = true; }
    else { p.s = 0.6 + plantsHash(x, z, 26) * 0.6; p.spin = plantsHash(x, z, 27) * M_PI * 2; }
    out.push_back(p);
  }
  return out;
}

// plants.ts:129 plantTile: where the plants of one tile go (parks and gardens only, a lattice thinned by hash)
inline std::vector<Planted> plantTile(const std::vector<TileArea>& areas, const Rect& rect, const std::vector<PackedEdge>* edges, const std::vector<Planting>* trees,
                                      const PlantZones* zones, bool woodWalls) {
  auto thick = [&](double x, double z) { if (!zones) return 1.0; const ZoneShrubs* s = zones->shrubs(x, z); return s && s->density ? *s->density : 1.0; };
  std::vector<Planted> out; const double STEP = 4.5;
  std::function<double(double, double)> wood;
  if (trees && !trees->empty()) wood = woodAt(*trees);
  std::optional<Carriageways> paved;
  if (edges && !edges->empty()) paved.emplace(*edges, true);
  std::vector<const Flat*> pavedAreas, lawns; std::vector<const TileArea*> parks;
  for (const TileArea& a : areas) {
    if (a.kind == "paved" || a.kind == "lot" || a.kind == "sand" || a.kind == "water" || a.kind == "pitch") pavedAreas.push_back(&a.ring);
    if (a.kind == "park") parks.push_back(&a);
    if (a.kind == "grass") lawns.push_back(&a.ring);
  }
  auto built = [&](double x, double z) {
    if (paved && paved->onPaving(x, z)) return true;
    for (const Flat* r : pavedAreas) if (insideFlat(*r, x, z)) return true;
    return false;
  };
  auto onLawn = [&](double x, double z) { for (const Flat* r : lawns) if (insideFlat(*r, x, z)) return true; return false; };
  auto onPav = [&](double x, double z, double m) { return paved ? paved->onPaving(x, z, m) : true; };  // `(paved?.onPaving(x,z,m) ?? true)`
  auto inPark = [&](const TileArea& a) {
    double x = 0, z = 0;
    for (size_t i = 0; i < a.ring.size(); i += 2) { x += a.ring[i]; z += a.ring[i + 1]; }
    x /= a.ring.size() / 2.0; z /= a.ring.size() / 2.0;
    for (const TileArea* p : parks) if (insideFlat(p->ring, x, z)) return true;
    return false;
  };
  std::vector<const TileArea*> bedParks;
  for (const TileArea* p : parks) if (p->beds) bedParks.push_back(p);
  auto inBeds = [&](const TileArea& a) { if (bedParks.empty()) return false; for (const TileArea* p : bedParks) if (insideFlat(p->ring, a.ring[0], a.ring[1])) return true; return false; };
  auto shrub = [&](double x, double z, double s, double spin) { Planted p; p.x = x; p.z = z; p.s = s; p.spin = spin; out.push_back(p); };
  auto flower = [&](double x, double z, double s, double spin) { Planted p; p.x = x; p.z = z; p.s = s; p.spin = spin; p.flower = true; out.push_back(p); };
  for (const TileArea& a : areas) {
    if (a.kind != "park" && !(a.kind == "grass" && inPark(a) && !inBeds(a))) continue;
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (size_t i = 0; i < a.ring.size(); i += 2) { x0 = jsMin(x0, a.ring[i]); x1 = jsMax(x1, a.ring[i]); z0 = jsMin(z0, a.ring[i + 1]); z1 = jsMax(z1, a.ring[i + 1]); }
    const bool garden = (x1 - x0) * (z1 - z0) < 40000 && !((x1 - x0) > 120 && (z1 - z0) > 120) && !(a.kind == "grass" && (x1 - x0) * (z1 - z0) > 6000);
    for (double x = std::ceil(jsMax(x0, rect.x0) / STEP) * STEP; x < jsMin(x1, rect.x1); x += STEP) {
      for (double z = std::ceil(jsMax(z0, rect.z0) / STEP) * STEP; z < jsMin(z1, rect.z1); z += STEP) {
        const double jx = x + (plantsHash(x, z, 1) - 0.5) * STEP * 0.8, jz = z + (plantsHash(x, z, 2) - 0.5) * STEP * 0.8;
        if (!insideFlat(a.ring, jx, jz)) continue;
        bool inHole = false; for (const Flat& h : a.holes) if (insideFlat(h, jx, jz)) { inHole = true; break; }
        if (inHole) continue;
        if (built(jx, jz)) continue;
        const double edge = edgeDistance(a.ring, jx, jz);
        if (a.kind == "park" && a.beds) {
          if (onLawn(jx, jz)) continue;
          const bool lush = thick(jx, jz) >= 2;
          const double k = lush ? 1.45 : 1;
          const double rb = plantsHash(x, z, 3);
          if (rb < (lush ? 0.8 : 0.62)) shrub(jx, jz, (0.9 + plantsHash(x, z, 13) * 0.8) * k, plantsHash(x, z, 14) * M_PI * 2);
          else if (rb < (lush ? 0.9 : 0.7)) flower(jx, jz, 0.8 + plantsHash(x, z, 7) * 0.4, plantsHash(x, z, 6) * M_PI * 2);
          const double kx = jx + STEP * 0.5, kz = jz + (plantsHash(x, z, 15) - 0.5) * STEP * 0.6;
          if (plantsHash(x, z, 16) < 0.65 && insideFlat(a.ring, kx, kz) && !onLawn(kx, kz) && !built(kx, kz))
            shrub(kx, kz, (0.7 + plantsHash(x, z, 17) * 0.6) * k, plantsHash(x, z, 18) * M_PI * 2);
          const double lx = jx + (plantsHash(x, z, 19) - 0.5) * STEP * 0.6, lz = jz + STEP * 0.5;
          if (lush && plantsHash(x, z, 20) < 0.7 && insideFlat(a.ring, lx, lz) && !onLawn(lx, lz) && !built(lx, lz))
            shrub(lx, lz, (0.8 + plantsHash(x, z, 21) * 0.7) * k, plantsHash(x, z, 22) * M_PI * 2);
          continue;
        }
        const double r = plantsHash(x, z, 3) / jsMax(1e-6, thick(jx, jz));
        const double w = wood ? wood(jx, jz) : 0;
        if (woodWalls && w >= 0.4 && paved && paved->onPaving(jx, jz, 5) && !paved->onPaving(jx, jz, 0.9) && !onLawn(jx, jz)) {
          if (plantsHash(x, z, 23) < 0.92) shrub(jx, jz, 1.3 + plantsHash(x, z, 24) * 1.1, plantsHash(x, z, 25) * M_PI * 2);
          const double kx = jx + (plantsHash(x, z, 26) - 0.5) * STEP * 0.7, kz = jz + (plantsHash(x, z, 27) - 0.5) * STEP * 0.7;
          if (plantsHash(x, z, 28) < 0.8 && paved->onPaving(kx, kz, 5) && !paved->onPaving(kx, kz, 0.9) && !built(kx, kz))
            shrub(kx, kz, 1.0 + plantsHash(x, z, 29) * 1.0, plantsHash(x, z, 30) * M_PI * 2);
          continue;
        }
        if (w >= 0.6 && edge > 3.2 && r < 0.75 * (w - 0.4) && !onLawn(jx, jz)) {
          shrub(jx, jz, 0.5 + plantsHash(x, z, 13) * 0.75, plantsHash(x, z, 14) * M_PI * 2);
        } else if (edge > 0.9 && edge < 3.2 && r < (a.kind == "grass" ? 0.12 : 0.7) && onPav(jx, jz, 4)) {
          shrub(jx, jz, 0.8 + plantsHash(x, z, 4) * 0.6, plantsHash(x, z, 5) * M_PI * 2);
        } else if (garden && edge >= 8 && r < 0.02 && onPav(jx, jz, 12)) {
          for (int k = 0; k < 12; k++) {
            const double t = ((double)k / 12) * M_PI * 2, rr = 0.4 + plantsHash(x + k, z, 6) * 1.6;
            const double fx = jx + std::cos(t) * rr, fz = jz + std::sin(t) * rr;
            if (built(fx, fz)) continue;
            flower(fx, fz, 0.9 + plantsHash(x, z + k, 7) * 0.4, t);
          }
        } else if (garden && edge >= 5 && r < 0.03 && onPav(jx, jz, 12)) {
          shrub(jx, jz, 1 + plantsHash(x, z, 8) * 0.8, plantsHash(x, z, 9) * M_PI * 2);
        }
      }
    }
  }
  return out;
}

// ---- plants.ts models and update()
inline const std::vector<std::string>& SHRUBS() { static const std::vector<std::string> v = {"bush_green", "bush_flowering", "rhododendron", "hazel"}; return v; }  // :46
inline const std::vector<std::string>& FLOWERS() { static const std::vector<std::string> v = {"tulip", "daisy", "wildflower", "lupine", "poppy"}; return v; }       // :47
inline const std::set<std::string>& OWN_SIZE() {  // :54
  static const std::set<std::string> s = {"agave", "aloe", "aeonium", "echeveria", "ice_plant", "nz_flax", "deer_grass", "artemisia", "lavender", "strelitzia", "agapanthus",
    "calla_lily", "san_pedro", "golden_barrel", "prickly_pear", "barrel_cactus", "yucca", "bamboo", "japanese_iris", "niwaki", "black_pine_grand", "tamazukuri_juniper",
    "red_japanese_maple", "weeping_cherry", "karikomi", "mondo_grass"};
  return s;
}
struct PlantModel { bool flower = false; std::string species; double top = 1; std::optional<double> own; std::string part; double bytes = 0; bool named = false; };  // :282 models[]; `named` = loaded by addPlants/loadNamed
// plants.ts:62 NAMED_OWN: OWN_SIZE plus the straps and blades a landmark may place by name
inline const std::set<std::string>& NAMED_OWN() { static const std::set<std::string> s = [] { std::set<std::string> t = OWN_SIZE(); for (const char* n : {"reeds", "cattail", "fern", "bracken"}) t.insert(n); return t; }(); return s; }

class Plants {
 public:
  bool woodWalls = false; const PlantZones* zones = nullptr; Terrain heightAt, rawHeightAt;
  std::vector<PlantModel> models;
  std::vector<std::pair<std::string, std::vector<Planted>>> byTile;
  // plants.ts:467 load(): which species are modelled — the defaults plus every one a zone names — each by its FIRST library entry
  void load(const Json& index) {
    struct E { std::string species, file; double height, bytes; };
    std::vector<E> es;
    for (const Json& t : index["trees"].a) es.push_back({t["species"].s, t["file"].s, t["height"].num(0), t["bytes"].num(0)});
    std::vector<std::string> wantS = SHRUBS(), wantF = FLOWERS();
    if (zones) for (const ZoneShrubs* s : zones->allShrubs()) {
      for (auto& n : s->shrubs) if (std::find(wantS.begin(), wantS.end(), n) == wantS.end()) wantS.push_back(n);
      for (auto& n : s->flowers) if (std::find(wantF.begin(), wantF.end(), n) == wantF.end()) wantF.push_back(n);
    }
    models.clear();
    for (int kind = 0; kind < 2; kind++) for (const std::string& species : kind == 0 ? wantS : wantF) {
      const E* e = nullptr; for (const E& x : es) if (x.species == species) { e = &x; break; }
      if (!e) continue;
      PlantModel m; m.flower = kind == 1; m.species = species; m.top = e->height != 0 ? e->height : 1; m.part = treePart(e->file, 0); m.bytes = e->bytes;
      if (OWN_SIZE().count(species)) {
        std::vector<double> hs; for (const E& x : es) if (x.species == species) hs.push_back(x.height);
        std::sort(hs.begin(), hs.end());
        if (!hs.empty()) m.own = hs[hs.size() >> 1];
      }
      models.push_back(m);
    }
  }
  // plants.ts:449 loadNamed (+ loadRock :413, loadTree :434): the models a landmark's named plant `species` needs, once per species. `libs` = the three indexes
  // (plants/index.json "trees", rocks/index.json "rocks", trees/index.json "trees"); `exists(file, dirKind)` is the importModel that finds nothing for a missing GLB.
  struct Libs { const Json* plants = nullptr; const Json* rocks = nullptr; const Json* trees = nullptr; std::function<bool(const std::string&, char)> exists; };
  std::set<std::string> namedDone;
  void loadNamed(const std::string& species, const Libs& L) {
    if (!namedDone.insert(species).second) return;  // plants.ts:399 `this.named.has(sp)`
    auto ok = [&](const std::string& f, char k) { return !L.exists || L.exists(f, k); };
    if (species.rfind("rock:", 0) == 0) {  // :413 loadRock
      std::string sp = species.substr(5); bool group = false;
      if (sp.size() > 6 && sp.compare(sp.size() - 6, 6, "-group") == 0) { group = true; sp.resize(sp.size() - 6); }
      bool alpha = !sp.empty(); for (char c : sp) if (c < 'a' || c > 'z') alpha = false;
      if (!L.rocks || !alpha) return;
      struct R { std::string file; double top; }; std::vector<R> files;
      for (const Json& r : (*L.rocks)["rocks"].a) if (r["species"].s == sp && (r.has("form") ? r["form"].s : std::string("single")) == (group ? "group" : "single")) files.push_back({r["file"].s, r["bounds"]["top"].num(0)});
      if (files.empty()) return;
      std::vector<double> hs; for (const R& r : files) hs.push_back(r.top);
      std::sort(hs.begin(), hs.end());
      for (const R& r : files) if (ok(r.file, 'r')) { PlantModel m; m.species = species; m.top = r.top != 0 ? r.top : 1; m.named = true; m.own = hs[hs.size() >> 1]; m.part = treePart(r.file, 0); models.push_back(m); }
      return;
    }
    if (species.rfind("tree:", 0) == 0) {  // :434 loadTree
      const std::string sp = species.substr(5);
      if (!L.trees) return;
      struct T { std::string file; double h; }; std::vector<T> files;
      for (const Json& t : (*L.trees)["trees"].a) if (t["species"].s == sp && (t.has("season") ? t["season"].s : std::string()) != "winter") files.push_back({t["file"].s, t["height"].num(0)});
      if (files.empty()) return;
      std::vector<double> hs; for (const T& t : files) hs.push_back(t.h);
      std::sort(hs.begin(), hs.end());
      for (const T& t : files) if (ok(t.file, 't')) { PlantModel m; m.species = species; m.top = t.h != 0 ? t.h : 1; m.named = true; m.own = hs[hs.size() >> 1]; m.part = treePart(t.file, 0); models.push_back(m); }
      return;
    }
    if (!L.plants) return;
    struct E { std::string file; double h; }; std::vector<E> files;
    for (const Json& t : (*L.plants)["trees"].a) if (t["species"].s == species) files.push_back({t["file"].s, t["height"].num(0)});
    if (files.empty()) return;
    std::vector<double> hs;
    if (NAMED_OWN().count(species)) { for (const E& e : files) hs.push_back(e.h); std::sort(hs.begin(), hs.end()); }
    for (const E& e : files) if (ok(e.file, 'p')) { PlantModel m; m.species = species; m.top = e.h != 0 ? e.h : 1; m.named = true; if (!hs.empty()) m.own = hs[hs.size() >> 1]; m.part = treePart(e.file, 0); models.push_back(m); }
  }
  // plants.ts:343 layer().build
  void build(const std::string& key, const TileData& tile, const Rect& rect) {
    const std::vector<Planting> trees = unpackPlantings(tile.plantings);
    std::vector<Planted> ps = plantTile(tile.areas, rect, &tile.edges, &trees, zones, woodWalls);
    for (auto& kv : byTile) if (kv.first == key) { kv.second = ps; return; }
    byTile.push_back({key, ps});
  }
  struct Out { std::vector<std::string> order; std::map<std::string, std::vector<float>> buckets; std::map<std::string, std::vector<uint8_t>> named; };  // `named`: per instance, a landmark's own plant (exempt from the distance thinning, :556)
  // plants.ts:538 update(eye): `eye` thins by distance in a woodWalls city; `core` collects the shrub mound's matrices ("plants:core")
  Out update(const std::optional<P2>& eye) const {
    Out out; const bool thinned = woodWalls && eye;
    bool curNamed = false;
    auto push = [&](const std::string& id, const float* m) {
      auto it = out.buckets.find(id);
      if (it == out.buckets.end()) { out.order.push_back(id); it = out.buckets.emplace(id, std::vector<float>()).first; }
      it->second.insert(it->second.end(), m, m + 16);
      out.named[id].push_back(curNamed);
    };
    auto isIn = [](const std::vector<std::string>& l, const std::string& s) { return std::find(l.begin(), l.end(), s) != l.end(); };
    for (auto& kv : byTile) for (const Planted& p : kv.second) {
      if (thinned && p.species.empty()) {
        const double d = jsHypot({p.x - eye->x, p.z - eye->z});
        if (d > 180 || (d > 90 && plantsHash(p.x, p.z, 41) > 0.34)) continue;
      }
      curNamed = !p.species.empty();
      const ZoneShrubs* z = zones ? zones->shrubs(p.x, p.z) : nullptr;
      const std::vector<std::string>* names = z ? (p.flower ? &z->flowers : &z->shrubs) : nullptr;
      std::vector<const PlantModel*> pool;
      if (!p.species.empty()) { for (auto& m : models) if (m.species == p.species) pool.push_back(&m); }
      else if (names && !names->empty()) { for (const std::string& n : *names) for (auto& m : models) if (m.flower == p.flower && m.species == n) pool.push_back(&m); }
      if (!p.species.empty() && pool.empty()) continue;
      if (pool.empty()) for (auto& m : models) if (!m.named && m.flower == p.flower && isIn(p.flower ? FLOWERS() : SHRUBS(), m.species)) pool.push_back(&m);
      if (pool.empty()) continue;
      const double key = p.flower ? plantsHash(jsRound(p.x / 4) * 4, jsRound(p.z / 4) * 4, 11) : plantsHash(p.x, p.z, 12);
      const PlantModel& model = *pool[(size_t)std::floor(key * pool.size()) % pool.size()];
      const double want = !p.species.empty() ? p.s : model.own ? *model.own * (0.55 + 0.4 * jsMin(p.s, 2)) : !p.flower ? 1.7 * p.s : 0.5 * p.s;
      const double k = jsMax(0.2, jsMin(3, want / model.top));
      const double gy = p.y ? *p.y : (p.raw ? rawHeightAt(p.x, p.z) : heightAt(p.x, p.z));
      float m[16];
      composeY(k, k, k, p.spin, p.x, gy + (p.dy ? *p.dy : 0) + 0.02, p.z, m);
      push(model.part, m);
      if (!p.flower && !model.own) {  // the core mound, on shrubs without an own size
        const double h = want * 1.0; float c[16];
        composeY(h * 1.35, h, h * 1.35, p.spin, p.x, gy + (p.dy ? *p.dy : 0), p.z, c);
        push("plants:core", c);
      }
    }
    return out;
  }
};

// plants.ts:480 the shrub core: a low lumpy mound of foliage (R=8, S=14); LEAF is Paris's dark green with woodWalls
inline MeshBuilder makeCoreMesh(bool woodWalls) {
  MeshBuilder mb; const double LEAF[3] = {woodWalls ? 0.1 : 0.3, woodWalls ? 0.19 : 0.44, woodWalls ? 0.075 : 0.2};
  const int R = 8, S = 14;
  auto at = [&](int i, int j) {
    const double t = ((double)i / R) * (M_PI / 2), a = ((double)j / S) * M_PI * 2;
    const double bump = 1 + 0.09 * std::sin(a * 3 + i * 0.9) + 0.06 * std::cos(a * 5 - i * 0.7);
    return V3{std::cos(t) * std::cos(a) * 0.45 * bump, -0.05 + std::sin(t) * 0.66 * bump, std::cos(t) * std::sin(a) * 0.45 * bump};
  };
  for (int i = 0; i <= R; i++) for (int j = 0; j <= S; j++) {
    const V3 p = at(i, j); const double x = p[0], y = p[1], z = p[2];
    const double L = jsOr1(jsHypot({x / 0.45, (y + 0.05) / 0.66, z / 0.45}));
    mb.positions.insert(mb.positions.end(), {x, y, z});
    mb.normals.insert(mb.normals.end(), {x / 0.45 / L, (y + 0.05) / 0.66 / L, z / 0.45 / L});
    mb.uvs.insert(mb.uvs.end(), {((double)j / S) * 4, ((double)i / R) * 2});
    mb.colors.insert(mb.colors.end(), {LEAF[0], LEAF[1], LEAF[2], 0});
  }
  for (int i = 0; i < R; i++) for (int j = 0; j < S; j++) {
    const uint32_t a = i * (S + 1) + j, b = a + 1, c = a + S + 1, d = c + 1;
    mb.indices.insert(mb.indices.end(), {a, b, d, a, d, c});
  }
  return mb;
}

}  // namespace veg
}  // namespace geo
