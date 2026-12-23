// deck_stack — every surface of the tile's streets, markings and ground that lies over one place, by height: what flickers against what on a deck.
//   tools/ml1.sh build deck_stack ; tools/ml1.sh run 'ENGINE_REPO=/scratch/ce bin/deck_stack CITY lat,lon …'
#include <cstdio>
#include <cstdlib>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "bridge_structures.hpp"
#include "ground_conform.hpp"
#include "landmarks/sf_bridges.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "san-francisco", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/Users/dfeldman/cityengine";
  tune::load(root + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in; std::vector<std::pair<int, int>> want; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  City city(cd.index, cd.regions, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  const auto read = [&](int tx, int tz, int R) { std::vector<std::pair<int, int>> need; for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) if (avail.count({tx + x, tz + z}) && in.insert({tx + x, tz + z}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } };
  const int R = std::getenv("TILES") ? std::atoi(std::getenv("TILES")) : 1;   // tiles round the place that are built: a long deck is drawn by the tile of its first point
  for (int i = 2; i < argc; i++) { double la, lo; std::sscanf(argv[i], "%lf,%lf", &la, &lo); const double px = (lo - lon0) * KX, pz = (la - lat0) * KZ; const int tx = (int)std::floor(px / T), tz = (int)std::floor(pz / T); std::printf("AT %s x %.1f z %.1f tile %d,%d\n", argv[i], px, pz, tx, tz); std::multimap<double, std::string> hit;
    for (int a = -(R + 2) / 3; a <= (R + 2) / 3; a++) for (int b = -R; b <= R; b++) { if (!avail.count({tx + a, tz + b})) continue; read(tx + a, tz + b, 1); FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx + a, tz + b), F, &err); conform::tile(tb, city);
      for (auto& m : tb.meshes) for (size_t q = 0; q + 2 < m.b.indices.size(); q += 3) { const auto P = [&](int k, int d) { return (double)m.b.positions[m.b.indices[q + k] * 3 + d]; }; const double d = (P(1, 2) - P(2, 2)) * (P(0, 0) - P(2, 0)) + (P(2, 0) - P(1, 0)) * (P(0, 2) - P(2, 2)); if (std::fabs(d) < 1e-9) continue;
        const double u = ((P(1, 2) - P(2, 2)) * (px - P(2, 0)) + (P(2, 0) - P(1, 0)) * (pz - P(2, 2))) / d, v = ((P(2, 2) - P(0, 2)) * (px - P(2, 0)) + (P(0, 0) - P(2, 0)) * (pz - P(2, 2))) / d; if (u < 0 || v < 0 || u + v > 1) continue; hit.emplace(u * P(0, 1) + v * P(1, 1) + (1 - u - v) * P(2, 1), tileKeyStr(tx + a, tz + b) + " " + m.name + " [" + m.mat + "]"); } }
    for (auto& h : hit) std::printf("  %8.3f  %s\n", h.first, h.second.c_str()); }
}
