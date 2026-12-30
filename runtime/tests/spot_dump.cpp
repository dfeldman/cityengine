// spot_dump (from bank_block) — do the low walls and rails of bank_edge.hpp stand in anybody's way? Each drawn piece (bankedge::DRAWN) is walked every .1 m and tried against ways, crosswalks, stairs and building faces (doors, shop fronts).
//   bin/bank_block CITY OUT.tsv [lat,lon,half …]    PART=i/n one strip.   BEFORE=1 without the gaps.
#include <cstdio>
#include <cstdlib>
#include <set>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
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
  struct S { float y, ny; std::string m; }; std::map<std::pair<int, int>, std::vector<S>> g; const double STEP = .25;
  for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) { if (!avail.count({tz + i, tx + j})) continue; FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx + j, tz + i), F, &err); conform::tile(tb, city);
    for (auto& m : tb.meshes) { if (m.mat == "occluder") continue; const auto& P = m.b.positions; const auto& I = m.b.indices; const std::string id = m.name + " " + m.mat;
      for (size_t t = 0; t + 2 < I.size(); t += 3) { const double *a = &P[I[t] * 3], *b = &P[I[t + 1] * 3], *c = &P[I[t + 2] * 3]; const double x0 = std::min({a[0], b[0], c[0]}), x1 = std::max({a[0], b[0], c[0]}), z0 = std::min({a[2], b[2], c[2]}), z1 = std::max({a[2], b[2], c[2]}); if (x1 < X - R || x0 > X + R || z1 < Z - R || z0 > Z + R) continue;
        const double ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2], D = ux * vz - uz * vx; if (std::fabs(D) < 1e-7) continue; const double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
        for (int q = (int)std::ceil((std::max(z0, Z - R) - Z) / STEP); Z + q * STEP <= std::min(z1, Z + R); q++) for (int p = (int)std::ceil((std::max(x0, X - R) - X) / STEP); X + p * STEP <= std::min(x1, X + R); p++) { const double x = X + p * STEP, z = Z + q * STEP, s = ((x - a[0]) * vz - (z - a[2]) * vx) / D, r = (ux * (z - a[2]) - uz * (x - a[0])) / D; if (s < 0 || r < 0 || s + r > 1) continue; if (std::getenv("TRI") && ((p == 2 && q == 19) || (p == 1 && q == 28)) && std::fabs(ny) / std::sqrt(nx * nx + ny * ny + nz * nz) < .8) std::printf("TRI %s (%.2f %.2f %.2f) (%.2f %.2f %.2f) (%.2f %.2f %.2f) terr %.2f %.2f %.2f\n", id.c_str(), a[0] - X, a[1] - city.terrain->heightAt(X, Z), a[2] - Z, b[0] - X, b[1] - city.terrain->heightAt(X, Z), b[2] - Z, c[0] - X, c[1] - city.terrain->heightAt(X, Z), c[2] - Z, city.terrain->heightAt(a[0], a[2]) - city.terrain->heightAt(X, Z), city.terrain->heightAt(b[0], b[2]) - city.terrain->heightAt(X, Z), city.terrain->heightAt(c[0], c[2]) - city.terrain->heightAt(X, Z)); g[{p, q}].push_back({(float)(a[1] + s * uy + r * vy), (float)(ny / std::sqrt(nx * nx + ny * ny + nz * nz)), id}); } } } }
  // the highest surface at each point, and what lies within 3 cm under it
  std::map<std::string, std::pair<int, std::array<double, 4>>> seen;
  for (auto& [k, v] : g) { std::sort(v.begin(), v.end(), [](const S& a, const S& b) { return a.y > b.y; }); const double h = city.terrain->heightAt(X + k.first * STEP, Z + k.second * STEP); size_t a = 0; while (a < v.size() && v[a].y > h + 1.2) a++; if (a == v.size()) { seen["NOTHING"].first++; continue; }
    char sl[32]; std::snprintf(sl, 32, " ny%+d", (int)std::lround(v[a].ny * 4)); std::string key = v[a].m + sl; for (size_t b = a + 1; b < v.size() && v[a].y - v[b].y < .03; b++) if (v[b].m != v[a].m) { key += "  UNDER<3cm " + v[b].m; break; }
    auto& e = seen[key]; e.first++; e.second[0] += k.first * STEP; e.second[1] += k.second * STEP; e.second[2] += v[a].y - h; }
  for (auto& [k, e] : seen) if (e.first > 4) std::printf("%5d  dx %.1f dz %.1f  over %.2f  %s\n", e.first, e.second[0] / e.first, e.second[1] / e.first, e.second[2] / e.first, k.c_str());
  for (auto& [k, v] : g) if (!v.empty() && v[0].m.find("road:grass") != std::string::npos && std::fabs(v[0].ny) < .8) for (size_t b = 1; b < v.size(); b++) if (v[b].m.find("corridor") != std::string::npos) { std::printf("poke dx %.2f dz %.2f up %.2f ny %.2f gap %.2f\n", k.first * STEP, k.second * STEP, v[0].y - city.terrain->heightAt(X + k.first * STEP, Z + k.second * STEP), v[0].ny, v[0].y - v[b].y); break; }
  if (std::getenv("PROF")) { const double h0 = city.terrain->heightAt(X, Z); for (double dz = 10; dz >= 3; dz -= .5) { std::printf("PROF %4.1f:", dz); for (double dx = -3; dx <= 3; dx += .5) std::printf(" %5.2f", city.terrain->heightAt(X + dx, Z + dz) - h0); std::printf("\n"); } }
  return 0;
}
