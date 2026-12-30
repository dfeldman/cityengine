// golf_fence_test: no hedge, hoop or fence of the rule (fences.hpp) on a golf course (golf.hpp).   golf_fence_test [CITY...]
// Builds every tile a course touches twice, without the courses and with them, and counts what stands on them. Without must be more than 0, or nothing was looked at.
#include <cstdio>
#include <set>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
using namespace geo;
static int test(const std::string& root, const std::string& name) {
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); cd.forgets = false; City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const golf::Courses at = city.golfAt;
  std::set<std::pair<int, int>> have, want, need; for (auto& t : cd.index["tiles"].a) have.insert({(int)t["tx"].n, (int)t["ty"].n});
  for (auto& c : at.all) { const auto a = cd.tileOf(c.x0, c.z0), b = cd.tileOf(c.x1, c.z1); for (int x = a.first; x <= b.first; x++) for (int z = a.second; z <= b.second; z++) if (have.count({x, z})) want.insert({x, z}); }
  for (auto [x, z] : want) for (int i = -2; i <= 2; i++) for (int j = -2; j <= 2; j++) if (have.count({x + i, z + j})) need.insert({x + i, z + j});
  auto tiles = cd.readSome({need.begin(), need.end()}, 4); cd.ingest(tiles); for (auto& lt : tiles) if (lt.present) city.ingest(lt.t);
  long n[2] = {0, 0}, off[2] = {0, 0};
  for (int with = 0; with < 2; with++) { city.golfAt = with ? at : golf::Courses{};
    for (auto [x, z] : want) { fine::Collect on(true); FurnitureOut F; std::string err; buildTileFull(city, tileKeyStr(x, z), F, &err); for (const auto& m : fine::take(F.furniture)) if (m.kind >= fine::FENCE && m.kind < fine::FENCE + fence::PARTS) (at.contains(m.x, m.z) ? n : off)[with]++; } }
  std::printf("%s: %zu courses, %zu tiles: %ld pieces of fence on them without the rule, %ld with it; beside them %ld and %ld\n", name.c_str(), at.all.size(), want.size(), n[0], n[1], off[0], off[1]); return n[1] || !n[0];
}
int main(int argc, char** argv) {
  const std::string root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "."; int bad = 0; if (argc > 1) for (int i = 1; i < argc; i++) bad += test(root, argv[i]); else bad = test(root, "san-francisco");
  std::printf("%s\n", bad ? "golf_fence_test FAILED" : "0 mismatches, ok"); return bad != 0;
}
