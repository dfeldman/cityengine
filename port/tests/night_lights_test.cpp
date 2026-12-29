// night_lights_test REPO [paris]: lights of a few places (geo/night_lights.hpp): no stand on a ridden line, a road, a path, in a house or water; no wire low over a way; the same lights twice; what a tile costs.
#include <chrono>
#include <cstdio>
#include <set>
#include "city_buildings.hpp"
#include "tile_full.hpp"
#include "ride/ridebin.hpp"
#include "night_lights.hpp"
#include "places/night_lights.hpp"
#include "terraces.hpp"
using namespace geo; namespace nl = geo::nightlights;
int main(int argc, char** argv) {
  const std::string root = argv[1], name = argc > 2 ? argv[2] : "san-francisco"; const bool paris = name[0] == 'p'; CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.index["tile"].n;
  std::set<std::pair<int, int>> avail, in; for (const Json& t : cd.index["tiles"].a) { const Json& ty = t["ty"]; avail.insert({(int)t["tx"].n, (int)(ty.type == Json::Null ? t["tz"].n : ty.n)}); }
  const ride::RideGraph g = ride::loadRide(root + "/public/cities/" + name + "/v3/");
  struct Place { const char* n; double lat, lon; }; const std::vector<Place> P = paris ? std::vector<Place>{{"pl. des Vosges", 48.8556, 2.3655}, {"r. de Buci", 48.8537, 2.3372}, {"r. Montorgueil", 48.8650, 2.3467}, {"Champs-Elysees", 48.8700, 2.3070}, {"Monceau", 48.8796, 2.3090}, {"Luxembourg", 48.8462, 2.3372}}
    : std::vector<Place>{{"Union Square", 37.7879, -122.4075}, {"Valencia St", 37.7600, -122.4214}, {"Hayes Valley", 37.7763, -122.4245}, {"Golden Gate Park", 37.7705, -122.4680}, {"Embarcadero", 37.7955, -122.3937}, {"Dolores Park", 37.7596, -122.4269}};
  std::vector<Place> Q = P; for (const auto& q : cd.profile->places<places::NightLights>().places) Q.push_back({q.name.c_str(), q.at.lat, q.at.lon});
  int bad = 0;
  for (const Place& p : Q) {
    const auto c = cd.proj->toLocal({p.lat, p.lon}); const int cx = (int)std::floor(c.x / T), cz = (int)std::floor(c.z / T); long bulbs = 0, tris = 0, moon = 0; int ter = 0, inside = 0; double slow = 0; int trees = 0, gar = 0, paths = 0, spots = 0, ridden = 0, road = 0, house = 0, low = 0, twice = 0, most = 0, draws = 0;
    for (int x = cx - 1; x <= cx + 1; x++) for (int z = cz - 1; z <= cz + 1; z++) {
      std::vector<std::pair<int, int>> need; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (avail.count({x + i, z + j}) && in.insert({x + i, z + j}).second) need.push_back({x + i, z + j}); if (!need.empty()) cd.ingest(cd.readSome(need, 6));
      const TileData* td = cd.tileAt(tileKeyStr(x, z)); if (!td) continue; nl::In I; I.ringLens = cd.profile->light.pathLight == "ring-lens"; I.pathWarmth = cd.profile->light.pathWarmth; I.x0 = x * T; I.z0 = z * T; I.T = T; I.trees = veg::unpackPlantings(td->plantings, td->plantingY ? &*td->plantingY : nullptr); I.areas = td->areas; std::vector<Flat> rings;
      for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const std::string k = tileKeyStr(x + i, z + j); if (auto it = cd.edgesIn.find(k); it != cd.edgesIn.end()) I.edges.insert(I.edges.end(), it->second.begin(), it->second.end()); if (const TileData* q = cd.tileAt(k)) { I.pois.insert(I.pois.end(), q->pois.begin(), q->pois.end()); for (const auto& b : q->buildings) if (b.minHeight.value_or(0) < 1.5) rings.push_back(b.ring); } }
      for (const auto& r : rings) for (size_t n = r.size() / 2, i = 0, j = n - 1; i < n; j = i++) I.walls.push_back({{r[2 * j], r[2 * j + 1]}, {r[2 * i], r[2 * i + 1]}});
      std::vector<fence::Way> rs; for (const auto& e : g.edgeList) { if (!onSurface(e)) continue; for (size_t i = 1; i < e.points.size(); i++) { const auto &a = e.points[i - 1], &b = e.points[i]; if (std::max(a.x, b.x) < I.x0 - 5 || std::min(a.x, b.x) > I.x0 + T + 5 || std::max(a.z, b.z) < I.z0 - 5 || std::min(a.z, b.z) > I.z0 + T + 5) continue; rs.push_back({{{a.x, a.z}, {b.x, b.z}}, std::max(.6, std::min(1.2, e.width / 2)), 0}); } }
      if (!std::getenv("NORIDE")) I.ridden = rs; I.ground = [&](double a, double b) { return cd.terrain->heightAt(a, b); }; const auto wet = [&](double a, double b) { for (const auto& w : I.areas) if (w.kind == "water" && nl::inRing(w.ring, a, b)) { bool hole = false; for (const auto& h : w.holes) hole |= nl::inRing(h, a, b); if (!hole) return true; } return false; }; const auto inHouse = [&](double a, double b) { for (const auto& r : rings) if (nl::inRing(r, a, b)) return true; return false; }; I.solid = [&](double a, double b) { return inHouse(a, b) || wet(a, b); };
      I.streets = cd.profile->places<places::NightLights>().streets; for (const auto& q : cd.profile->places<places::NightLights>().places) { const auto l = cd.proj->toLocal(q.at); I.always.push_back({l.x, l.z, q.radius}); }
if (paris) { std::vector<const PackedBuilding*> bs; std::vector<const PackedEdge*> es; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (const TileData* q = cd.tileAt(tileKeyStr(x + i, z + j))) for (const auto& b : q->buildings) bs.push_back(&b); for (const auto& e : I.edges) es.push_back(&e);
        const auto r = terraces::buildTerraces(bs, es, td->pois, I.ground, I.ground, false); for (size_t i = 0; i < r.fronts.size(); i++) { const auto& f = r.fronts[i]; I.fronts.push_back({f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], r.rows[i]}); } }
            const nl::Out o = nl::tile(I), o2 = nl::tile(I); twice += o.bulbs.positions != o2.bulbs.positions; std::vector<fence::Way> roads; for (const auto& e : I.edges) { fence::Way w; w.half = e.width / 2; w.walk = 0; for (size_t i = 0; i + 1 < e.points.size(); i += 2) w.p.push_back({e.points[i], e.points[i + 1]}); roads.push_back(w); }
      std::vector<fence::Way> driven; { size_t i = 0; for (const auto& e : I.edges) { if (!e.foot) driven.push_back(roads[i]); i++; } }   // (OSM draws the pavements as footways: tables and poles stand on them)
      for (const auto& s : o.stands) { ridden += nl::clearOf(rs, {s.x, s.z}) < .3; road += nl::clearOf(s.kind == nl::POLE ? driven : roads, {s.x, s.z}) < .3; house += I.solid(s.x, s.z); } if (std::getenv("NLWHY")) { int said = 0; for (const auto& s : o.stands) if (s.kind == nl::POLE && said < 4) for (const auto& e : I.edges) { fence::Way w; w.half = e.width / 2; for (size_t i = 0; i + 1 < e.points.size(); i += 2) w.p.push_back({e.points[i], e.points[i + 1]}); const double d = nl::clearOf({w}, {s.x, s.z}); if (d < .3) { std::printf("WHY %s kind %s foot %d park %d width %.1f walk %.1f tunnel %d clear %.2f\n", e.name ? e.name->c_str() : "-", e.kind.c_str(), (int)e.foot, (int)e.park, e.width, e.walk, (int)e.tunnel, d); said++; } } }
      if (o.garlands) for (const auto& w : o.wires) { const double mx = (w[0] + w[3]) / 2, mz = (w[2] + w[5]) / 2; bool tr = false; for (const auto& t : I.trees) tr |= std::hypot(t.x - mx, t.z - mz) < t.height * .4; low += !tr && std::min(nl::clearOf(driven, {mx, mz}), nl::clearOf(rs, {mx, mz})) < 0 && std::min(w[1], w[4]) - I.ground(mx, mz) < 4.2; }
      ter += o.terraces; moon += (long)o.moon.indices.size() / 3; for (const auto& L : o.lamps) inside += std::hypot(L.x - c.x, L.z - c.z) < 90; { const auto t0 = std::chrono::steady_clock::now(); nl::tile(I); slow = std::max(slow, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count()); }
      bulbs += o.nBulbs; const int t = (int)((o.bulbs.indices.size() + o.far.indices.size()) / 3); tris += t; most = std::max(most, t); draws += !o.bulbs.indices.empty() + !o.far.indices.empty(); trees += o.trees; gar += o.garlands; paths += o.paths; spots += o.spots;
    }
    std::printf("%-17s 9 tiles: trees %d garlands %d path lights %d uplights %d | bulbs %ld, triangles %ld (most in a tile %d), draws %d | terraces %d, moon tris %ld, lamps within 90 m %d, slowest tile %.1f ms | BAD ridden %d way %d house/water %d low wire %d unstable %d\n", p.n, trees, gar, paths, spots, bulbs, tris, most, draws, ter, moon, inside, slow, ridden, road, house, low, twice); bad += ridden + road + house + low + twice;
  }
  std::printf("%s\n", bad ? "FAIL" : "ok"); return bad != 0;
}
