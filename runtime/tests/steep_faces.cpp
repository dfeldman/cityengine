// steep_faces REGION LAT,LON R — the upright faces round a spot by mesh name: how many, how high their tops, where (steep ground, 24 December)
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "furniture_fine.hpp"
#include "ground_conform.hpp"
#include "tile_full.hpp"
#include <cstdio>
#include <cstdlib>
#include <set>
using namespace geo;
#include "ground_conform.hpp"
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO");
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in, want;
  for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["ty"].n, (int)t["tx"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  double la, lo; std::sscanf(argv[2], "%lf,%lf", &la, &lo); const double X = (lo - lon0) * KX, Z = (la - lat0) * KZ, R = std::atof(argv[3]); const int tz = (int)std::floor(Z / T), tx = (int)std::floor(X / T);
  std::vector<std::pair<int, int>> need; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) if (avail.count({tz + z, tx + x})) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) city.ingest(lt.t);
  std::map<std::string, std::array<double, 6>> S; const char* only = std::getenv("MESH");
  for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) { if (!avail.count({tz + i, tx + j})) continue; FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx + j, tz + i), F, &err); conform::tile(tb, city);
    for (auto& m : tb.meshes) { if (m.mat == "occluder") continue; const auto& P = m.b.positions; const auto& I = m.b.indices; const auto& C = m.b.colors;
      for (size_t t = 0; t + 2 < I.size(); t += 3) { const double *a = &P[I[t] * 3], *b = &P[I[t + 1] * 3], *c = &P[I[t + 2] * 3]; const double mx = (a[0] + b[0] + c[0]) / 3 - X, mz = (a[2] + b[2] + c[2]) / 3 - Z; if (std::hypot(mx, mz) > R) continue;
        const double ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2], nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx, A = std::sqrt(nx * nx + ny * ny + nz * nz); if (A < 1e-6 || std::fabs(ny) / A > .5) continue; const double hi = std::max({a[1], b[1], c[1]}), lo = std::min({a[1], b[1], c[1]});
        auto& s = S[m.name + " " + m.mat]; s[0]++; s[1] += A / 2; s[2] = std::max(s[2], hi - lo); s[3] += mx; s[4] += mz; if (only && m.name.find(only) == 0) std::printf("F %.2f %.2f  y %.2f..%.2f  n %.2f %.2f  col %.2f %.2f %.2f\n", mx, mz, lo - city.terrain->heightAt(X, Z), hi - city.terrain->heightAt(X, Z), nx / A, nz / A, C.size() ? C[I[t] * 4] : 0, C.size() ? C[I[t] * 4 + 1] : 0, C.size() ? C[I[t] * 4 + 2] : 0); } } }
  for (auto& [k, s] : S) std::printf("%5.0f  %.1f m2  tallest %.1f  dx %.1f dz %.1f  %s\n", s[0], s[1], s[2], s[3] / s[0], s[4] / s[0], k.c_str());
  return 0;
}
