// rim_gaps — every way that crosses the promenade's seaward line (geo/sea_rim.hpp): bin/rim_gaps : z, lat, what it is, the ground 2 m inland of the line and 2 4 8 16 30 m seaward, and whether a gap of the wall is there. R: the ride graph, M: the map's streets
#include <cstdio>
#include <cstdlib>
#include <set>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "graph.hpp"
#include "ridebin.hpp"
#include "game/map_graph.hpp"
using namespace geo;
#include "ground_conform.hpp"
int main(int argc, char** argv) {
  const std::string name = "san-francisco", root = std::getenv("ENGINE_REPO");
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["ty"].n, (int)t["tx"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double KZ = M_PI / 180 * 6378137; const double z0 = searim::LINE[0][0], z1 = searim::LINE[searim::N - 1][0];
  std::vector<std::pair<int, int>> need; for (int z = (int)std::floor(z0 / T) - 1; z <= std::floor(z1 / T) + 1; z++) for (int x = (int)std::floor(-9050 / T); x <= std::floor(-8600 / T); x++) if (avail.count({z, x})) need.push_back({x, z}); for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.tiles.push_back(lt.t); }
  const auto show = [&](const char* tag, const ride::RideGraph& g) { for (auto& e : g.edgeList) for (size_t i = 0; i + 1 < e.points.size(); i++) { const double ax = e.points[i].x, az = e.points[i].z, bx = e.points[i + 1].x, bz = e.points[i + 1].z; if (!searim::along(az) || !searim::along(bz) || std::min(ax, bx) > -8650) continue;
    const double p = searim::inland(ax, az), q = searim::inland(bx, bz); if ((p < 0) == (q < 0)) continue; const double u = p / (p - q), x = ax + (bx - ax) * u, z = az + (bz - az) * u; const auto a = searim::at(z); bool gap = false; for (double s : searim::STAIRS) gap |= std::fabs(s - z) < 2; const bool op = searim::ridden(z);
    std::printf("%s z %.0f x %.0f lat %.5f %s/%s '%s' len %.0f w %.1f foot%d nobike%d%s | h", tag, z, x, cd.index["origin"]["lat"].n + z / KZ, e.kind.c_str(), e.surface.c_str(), e.name.c_str(), e.length, e.width, e.foot, e.noBike, op ? " OPEN" : gap ? " STAIR" : " SHUT"); for (double d : {-2., 2., 4., 8., 16., 30.}) std::printf(" %.1f", city.terrain->heightAt(x + a.nx * d, z + a.nz * d)); std::puts(""); } };
  show("R", ride::loadRide(root + "/public/cities/" + name + "/v3")); show("M", game::mapGraph(cd.tiles));
  { long tris = 0; int draws = 0; for (auto& [tx, tz] : need) { FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err); for (auto& m : tb.meshes) if (m.name.rfind("searim:", 0) == 0) { draws++; tris += (long)m.b.indices.size() / 3; std::printf("%s %zu\n", m.name.c_str(), m.b.indices.size() / 3); } } std::printf("WALL %ld triangles in %d draws\n", tris, draws); }
  std::puts("ground along the line, every 100 m: z, 2 in, 3 10 20 30 40 m out"); for (double z = z0 + 5; z < z1; z += 100) { const auto a = searim::at(z); std::printf("%.0f |", z); for (double d : {-2., 3., 10., 20., 30., 40.}) std::printf(" %.1f", city.terrain->heightAt(a.x + a.nx * d, z + a.nz * d)); std::puts(""); }
}
