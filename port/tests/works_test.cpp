// works_test REPO CITY : road works (geo/works.hpp) over 9 tiles at several places: how many a km, what stands in a ridden lane, on another street, a crossing, a door or a house; triangles of the pieces
#include <cstdio>
#include <set>
#include "city_buildings.hpp"
#include "city_roads.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "ride/ridebin.hpp"
#include "pot_places.hpp"
#include "works.hpp"
using namespace geo;
int main(int argc, char** argv) {
  for (int k = 0; k < fine::works::N; k++) { const auto a = fine::build(fine::WORKS + k, true), b = fine::build(fine::WORKS + k, false); std::printf("%s %zu/%zu; ", fine::works::NAME[k] + 6, a.i.size() / 3, b.i.size() / 3); if (a.i.size() > 4500 || b.i.size() > 600) { std::printf("TOO MANY "); } } std::puts("");
  const std::string root = argv[1], name = argv[2]; const bool paris = name != "san-francisco"; CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; City ct(cd.index, cd.regions, root + "/public/cities/" + name + "/v3/"); std::set<std::string> put; std::set<std::pair<int, int>> avail, in;
  for (const Json& t : cd.index["tiles"].a) { const Json& ty = t["ty"]; avail.insert({(int)t["tx"].n, (int)(ty.type == Json::Null ? t["tz"].n : ty.n)}); }
  const ride::RideGraph g = ride::loadRide(root + "/public/cities/" + name + "/v3/");
  struct Place { const char* n; double lat, lon; }; const std::vector<Place> P = paris ? std::vector<Place>{{"Martyrs", 48.8785, 2.3398}, {"Mouffetard", 48.8424, 2.3497}, {"St-Germain", 48.8520, 2.3400}, {"Convention", 48.8380, 2.2960}} : std::vector<Place>{{"Valencia", 37.7605, -122.4213}, {"Haight", 37.7700, -122.4460}, {"Columbus", 37.7990, -122.4080}, {"Sunset", 37.7600, -122.4800}};
  long bad = 0; int shown = 0; for (const Place& p : P) { const auto c = cd.proj->toLocal({p.lat, p.lon}); const int cx = (int)std::floor(c.x / T), cz = (int)std::floor(c.z / T); int sets = 0, small = 0, bays = 0, n = 0, lane = 0, way = 0, door = 0, house = 0, cross = 0; double km = 0;
    for (int x = cx - 1; x <= cx + 1; x++) for (int z = cz - 1; z <= cz + 1; z++) { std::vector<std::pair<int, int>> need; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (avail.count({x + i, z + j}) && in.insert({x + i, z + j}).second) need.push_back({x + i, z + j}); if (!need.empty()) cd.ingest(cd.readSome(need, 8));
      const std::string key = tileKeyStr(x, z); const TileData* td = cd.tileAt(key); if (!td) continue; BuildingsEnv env; env.city = &cd; std::map<std::string, MeshBuilder> by; door_side::Side S; S.paris = paris; { door_side::Collect on(&S); buildingsStep(env, key, by); } pots::ready(cd, key, env.nearEdges, S);
      for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const std::string q = tileKeyStr(x + i, z + j); if (const TileData* t = cd.tileAt(q)) if (put.insert(q).second) { TileData own = *t; ct.ingest(own); } } auto st = stallsIn(ct, key); for (auto& s : st) bays += s.kerb; works::claim(st); std::vector<fine::Mark> ms; works::lay(ms, st, paris, [&](double a, double b) { return env.heightAt(a, b); });
      for (const auto& e : env.nearEdges) if (!e.foot) for (size_t i = 3; i < e.points.size(); i += 2) { const double mx = (e.points[i - 3] + e.points[i - 1]) / 2, mz = (e.points[i - 2] + e.points[i]) / 2; if (std::floor(mx / T) == x && std::floor(mz / T) == z) km += std::hypot(e.points[i - 1] - e.points[i - 3], e.points[i] - e.points[i - 2]) / 1000; }
      for (const auto& s : st) { sets += s.works == 1; small += s.works == 3; if ((s.works == 1 || s.works == 3) && shown < 14) { shown++; const auto l = cd.proj->toLatLon({s.x, s.z}); std::printf("  %s %s ll=%.6f,%.6f along %.0f\n", p.n, s.works == 1 ? "SET" : "small", l.lat, l.lon, std::fmod(std::atan2(s.ux, -s.uz) * 180 / M_PI + 360, 360)); } }
      std::vector<const PackedFurniture*> cr; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (const TileData* t = cd.tileAt(tileKeyStr(x + i, z + j))) for (const auto& f : t->furniture) if (f.kind == "crossing") cr.push_back(&f);
      for (const auto& m : ms) { n++; const double r = .25; double d = 1e9; for (const auto& e : g.edgeList) { if (!onSurface(e)) continue; for (size_t i = 1; i < e.points.size(); i++) { const auto &a = e.points[i - 1], &b = e.points[i]; if (std::fabs(a.x - m.x) > 250 || std::fabs(a.z - m.z) > 250) continue; const double X = b.x - a.x, Z = b.z - a.z, t = std::max(0., std::min(1., ((m.x - a.x) * X + (m.z - a.z) * Z) / std::max(1e-6, X * X + Z * Z))); d = std::min(d, std::hypot(a.x + X * t - m.x, a.z + Z * t - m.z) - (e.foot ? .6 : 1.0)); } }   // the ridden line and a metre to each side
        lane += d < r; for (const auto& q : pots::keep().gates) if (pots::inGate(q, m.x, m.z, r)) { door++; break; } for (const auto& h : pots::keep().houses) if (fence::within(h, {m.x, m.z})) { house++; break; } for (const auto* f : cr) if (std::hypot(f->x - m.x, f->z - m.z) < 3) { cross++; break; }
        for (const auto& e : env.nearEdges) if (e.foot && e.crossing) { for (size_t i = 3; i < e.points.size(); i += 2) { const double ax = e.points[i - 3], az = e.points[i - 2], X = e.points[i - 1] - ax, Z = e.points[i] - az, t = std::max(0., std::min(1., ((m.x - ax) * X + (m.z - az) * Z) / std::max(1e-6, X * X + Z * Z))); if (std::hypot(ax + X * t - m.x, az + Z * t - m.z) < 1.2) { way++; break; } } } } }
    std::printf("%-11s %.1f km %d bays: %d sets %d small, %d pieces | ridden %d crossing %d+%d door %d house %d\n", p.n, km, bays, sets, small, n, lane, cross, way, door, house); bad += lane + cross + way + door + house; }
  std::printf("%s %ld\n", bad ? "FAIL" : "ok", bad); return bad != 0; }
