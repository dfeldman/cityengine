// marin_test: the ordinary houses of a place by style, height, roof and the fall of their ground (OWNER-LIST C2), and cameras at their street fronts.
// ENGINE_REPO=... marin lat,lon,r   CAM=12: every 12th front
#include <cstdio>
#include <map>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "door_side.hpp"
#include "furniture_fine.hpp"
using namespace geo;
static int threw = 0;
int main(int argc, char** argv) {
  const std::string name = std::getenv("CITY") ? std::getenv("CITY") : "san-francisco", root = std::getenv("ENGINE_REPO"); const bool paris = name.find("san-") != 0; const double LONG = std::getenv("LONG") ? atof(std::getenv("LONG")) : 10; CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE;
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  loadStyles(root + "/runtime/data/buildings/styles.json"); loadHandLooks(*profile::load(root, "paris-centre")); loadSpecials(cityReadFile(root + "/data/appearance/specials.json")); setHandOrigin({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n});
  std::set<std::pair<int, int>> avail, in, want; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180); double la, lo, cr; std::sscanf(argv[1], "%lf,%lf,%lf", &la, &lo, &cr); const double cx = (lo - lon0) * KX, cz = (la - lat0) * KZ;
  for (auto& q : avail) if ((q.first + 1) * T > cx - cr && q.first * T < cx + cr && (q.second + 1) * T > cz - cr && q.second * T < cz + cr) want.insert(q);
  BuildingsEnv env; env.city = &cd; door_side::Side S; door_side::Collect col(&S); greens::lib(); struct K { int n = 0, steep = 0, flat = 0, skip = 0; double h = 0, a = 0; std::string pal; }; std::map<std::string, K> kinds; std::map<std::string, int> cols; int cams = 0; std::map<std::string, size_t> tris;
  for (auto& k : want) { std::vector<std::pair<int, int>> need; for (int z = -1; z <= 1; z++) for (int x = -1; x <= 1; x++) if (avail.count({k.first + x, k.second + z}) && in.insert({k.first + x, k.second + z}).second) need.push_back({k.first + x, k.second + z});
    for (auto& lt : cd.readSome(need)) if (lt.present) cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); std::map<std::string, MeshBuilder> by;
    buildingsStep(env, tileKeyStr(k.first, k.second), by, [&](const BuildingCall& c) { const P2 p = c.ring[0]; if (std::hypot(p.x - cx, p.z - cz) > cr) return; double lo = 1e9, hi = -1e9, ar = 0; for (size_t i = 0; i < c.ring.size(); i++) { const P2 &q = c.ring[i], &r = c.ring[(i + 1) % c.ring.size()]; const double h = env.heightAt(q.x, q.z); lo = std::min(lo, h); hi = std::max(hi, h); ar += (q.x * r.z - r.x * q.z) / 2; }
        K& q = kinds[c.plan.style + ":" + c.plan.ground]; q.n++; q.steep += hi - lo > 2; q.flat += c.b.roof.empty() || c.b.roof == "flat"; q.skip += !c.skyline; q.h += c.plan.height; q.a += std::fabs(ar); cols[c.plan.palette.wall]++;
        for (size_t i = 0; i < c.ring.size() && std::getenv("CAM"); i++) { const P2 &u = c.ring[i], &v = c.ring[(i + 1) % c.ring.size()]; const double l = std::hypot(v.x - u.x, v.z - u.z); if (l < 5) continue; const auto s = c.streetOf((int)i); if (!s) continue; if (cams++ % atoi(std::getenv("CAM"))) break; const double sg = ar > 0 ? 1 : -1, nx = (v.z - u.z) / l * sg, nz = -(v.x - u.x) / l * sg;
          std::printf("CAM %s h %.1f fall %.1f ll=%.6f,%.6f bearing=%.0f\n", c.plan.style.c_str(), c.plan.height, hi - lo, lat0 + (u.z + v.z) / 2 / KZ, lon0 + (u.x + v.x) / 2 / KX, std::fmod(std::atan2(nx, nz) * 57.29578 + 360, 360)); break; } },
      [](const BuildingCall&, const std::exception& e) { std::printf("FAIL %s\n", e.what()); threw++; }); for (auto& b : by) tris[b.first] += b.second.indices.size() / 3; }
  size_t gr = 0; for (auto& m : S.marks) gr += m.kind >= fine::GREEN && m.kind < fine::GREEN + 32; std::printf("shrubs %zu of %zu marks\n", gr, S.marks.size()); size_t all = 0; for (auto& t : tris) all += t.second; std::printf("wall triangles %zu, wall colours %zu\n", all, cols.size()); for (auto& k : kinds) std::printf("%-28s %4d  on a slope %d  map roof flat %d  no skyline %d  h %.1f  m2 %.0f\n", k.first.c_str(), k.second.n, k.second.steep, k.second.flat, k.second.skip, k.second.h / k.second.n, k.second.a / k.second.n);
  // the worst allowed: today's (29 Dec 2026) at the point of check.sh
  const int edwardian = kinds["edwardian:garage"].n, victorian = kinds["victorian:stoop"].n;
  if (edwardian < 267 || victorian < 218 || threw) { std::printf("FAIL edwardian:garage %d (at least 267), victorian:stoop %d (at least 218), %d threw\n", edwardian, victorian, threw); return 1; }
  return 0;
}
