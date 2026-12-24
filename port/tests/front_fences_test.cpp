// front_fences_test REPO : San Francisco by neighbourhood: which house fronts get a fence and what drops the rest; 0 in doors, garages, houses, ways, ride edges. (door_side.hpp, front_fences.hpp)
#include <cstdio>
#include <cstdlib>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "ride/ridebin.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string root = argv[1], name = "san-francisco"; CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); loadHandLooks(cityReadFile(root + "/src/city/paris-looks.json")); setHandOrigin({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n}); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in;
  for (const Json& t : cd.index["tiles"].a) { const Json& ty = t["ty"]; avail.insert({(int)t["tx"].n, (int)(ty.type == Json::Null ? t["tz"].n : ty.n)}); }
  const ride::RideGraph g = ride::loadRide(root + "/public/cities/" + name + "/v3/"); std::map<std::pair<int, int>, std::vector<fence::Way>> rs;
  for (const auto& e : g.edgeList) { if (!onSurface(e)) continue; for (size_t i = 1; i < e.points.size(); i++) { const auto &a = e.points[i - 1], &b = e.points[i]; const int x0 = (int)std::floor((std::min(a.x, b.x) - 3) / T), x1 = (int)std::floor((std::max(a.x, b.x) + 3) / T), z0 = (int)std::floor((std::min(a.z, b.z) - 3) / T), z1 = (int)std::floor((std::max(a.z, b.z) + 3) / T); for (int x = x0; x <= x1; x++) for (int z = z0; z <= z1; z++) rs[{x, z}].push_back({{{a.x, a.z}, {b.x, b.z}}, std::max(.6, std::min(1.2, e.width / 2)), 0}); } }
  struct Place { const char* n; double lat, lon; }; const Place P[] = {{"Alamo Square", 37.7763, -122.4346}, {"Noe Valley", 37.7502, -122.4315}, {"Pacific Heights", 37.7916, -122.4356}, {"Haight", 37.7699, -122.4469}, {"Sunset", 37.7550, -122.4900}}; long bad = 0;
  for (const Place& p : P) { const auto c = cd.proj->toLocal({p.lat, p.lon}); std::map<std::string, std::array<int, 13>> log; door_side::FRONT_LOG = &log; long fronts = 0, stands = 0, panels = 0, boards = 0, door = 0, garage = 0, house = 0, way = 0, ridden = 0; std::map<std::string, int> ex;
    const int cx = (int)std::floor(c.x / T), cz = (int)std::floor(c.z / T); for (int x = cx - 1; x <= cx + 1; x++) for (int z = cz - 1; z <= cz + 1; z++) {
      std::vector<std::pair<int, int>> need; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (avail.count({x + i, z + j}) && in.insert({x + i, z + j}).second) need.push_back({x + i, z + j}); if (!need.empty()) cd.ingest(cd.readSome(need, 8));
      BuildingsEnv env; env.city = &cd; env.galleries = true; std::map<std::string, MeshBuilder> by; door_side::Side S; S.paris = false; { door_side::Collect on(&S); buildingsStep(env, tileKeyStr(x, z), by); }
      for (const auto& f : S.fronts) { bool h = false; for (const auto& m : S.marks) if (fence::isPanel(m.kind) && m.kind != fine::FENCE + 10) { const double x = m.x - f.ax, z = m.z - f.az, u = x * f.ux + z * f.uz, v = x * f.nx + z * f.nz; h |= u > 0 && u < f.len && v > 0 && v < 1.6; } fronts++; stands += h; }
      const auto ways = fence::waysOf(env.nearEdges); std::vector<fence::Way> roads = ways; for (auto& w : roads) w.walk = 0; std::vector<std::vector<fence::Pt>> hs; for (const auto& b : cd.buildingsIn[tileKeyStr(x, z)]) { std::vector<fence::Pt> q; if (b.minHeight.value_or(0) > 2) continue; for (const auto& o : unpackPoints(b.ring)) q.push_back({o.x, o.z}); if (q.size() > 2) hs.push_back(q); }
      for (const auto& m : S.marks) if (fence::isPanel(m.kind)) { panels++; const bool bd = m.kind == fine::FENCE + 10; boards += bd; const auto e = fence::endsOf(m); way += fence::wayOff(m, roads) < .3; ridden += fence::wayOff(m, rs[{x, z}]) < 0;
        if (!bd) for (const auto& h : hs) if (fence::within(h, {m.x, m.z})) { house++; break; }
        if (m.kind != fine::FENCE + 7) for (const auto& d : S.marks) { const bool ga = d.kind >= fine::GARAGE_DOOR && d.kind < fine::GARAGE_DOOR + 8, dr = d.kind == fine::FRONT_DOOR || d.kind == fine::FRONT_DOOR_GLASS || d.kind == fine::DOOR_STEPS; if (!ga && !dr) continue; const double hw = ga ? .9 : .45, X = std::cos(d.yaw), Z = -std::sin(d.yaw), nx = std::sin(d.yaw), nz = std::cos(d.yaw); const fence::Pt a{d.x - X * hw, d.z - Z * hw}, b{d.x + X * hw, d.z + Z * hw}, a1{a.x + nx * 1.8, a.z + nz * 1.8}, b1{b.x + nx * 1.8, b.z + nz * 1.8}; if (fence::cross(e.first, e.second, a, a1) || fence::cross(e.first, e.second, b, b1) || fence::cross(e.first, e.second, {d.x, d.z}, {d.x + nx * 1.8, d.z + nz * 1.8})) (ga ? garage : door)++; }
        const std::string kind = bd ? "boards" : m.kind == fine::FENCE + 8 ? "picket" : m.tall < 1 ? "tight" : "garden iron"; if (++ex[kind] == 12 || ex[kind] == 60) { const auto l = cd.proj->toLatLon({m.x, m.z}); std::printf("   eg %s ll=%.6f,%.6f faces %.0f\n", kind.c_str(), l.lat, l.lon, std::fmod(m.yaw * 180 / M_PI + 360, 360)); } } }
    std::array<int, 13> s{}; for (auto& k : log) for (size_t i = 0; i < 13; i++) s[i] += k.second[i]; const int own = s[0] - s[1]; bad += door + garage + way + ridden + house;
    std::printf("%-16s walls %d, with a door %d: short %d, narrow %d, dice %d, no room %d, tight %d, garden %d = %.0f%%; pavement <1.8 %d <2.2 %d <2.6 %d <3.3 %d more %d | still fenced after the ways %ld of %ld = %.0f%%, panels %ld boards %ld | in door %ld garage %ld house %ld way %ld ridden %ld\n", p.n, s[0], own, s[2], s[3], s[4], s[5], s[6], s[7], 100. * (s[6] + s[7]) / std::max(1, own), s[8], s[9], s[10], s[11], s[12], stands, fronts, 100. * stands / std::max(1L, fronts), panels, boards, door, garage, house, way, ridden);
    if (argc > 2) for (auto& k : log) if (k.second[0] - k.second[1] > 8) std::printf("     %-28s door %d fenced %d\n", k.first.c_str(), k.second[0] - k.second[1], k.second[6] + k.second[7]); }
  std::printf("%s\n", bad ? "FAIL" : "ok"); return bad != 0;
}
