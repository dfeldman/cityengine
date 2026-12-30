// rim_rows — the seaward edge of the paving, row by row: bin/rim_rows LAT0 LAT1 STEP LONWEST LONEAST : z, lat, x of the westmost paving that goes on for 3 m, and the bare ground's height there and at -6 -3 -1 +1 +3 +6 m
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
  const std::string name = "san-francisco", root = std::getenv("ENGINE_REPO");
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["ty"].n, (int)t["tx"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  const double z0 = (atof(argv[1]) - lat0) * KZ, z1 = (atof(argv[2]) - lat0) * KZ, st = atof(argv[3]), x0 = (atof(argv[4]) - lon0) * KX, x1 = (atof(argv[5]) - lon0) * KX; std::printf("T %.0f KX %.2f KZ %.2f lat0 %.7f lon0 %.7f\n", T, KX, KZ, lat0, lon0);
  std::vector<std::pair<int, int>> need; for (int z = (int)std::floor(z0 / T) - 1; z <= std::floor(z1 / T) + 1; z++) for (int x = (int)std::floor(x0 / T) - 1; x <= std::floor(x1 / T) + 1; x++) if (avail.count({z, x})) need.push_back({x, z}); for (auto& lt : cd.readSome(need)) if (lt.present) city.ingest(lt.t);
  const int nz = (z1 - z0) / st + 1, nx = (x1 - x0) / .5 + 1; std::vector<char> g(nz * nx, 0);
  for (auto& [tx, tz] : need) { if ((tz + 1) * T < z0 || tz * T > z1 || (tx + 1) * T < x0 || tx * T > x1) continue; FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err); for (auto& m : tb.meshes) { const int c = m.mat.find("layer:corridor") != std::string::npos ? 1 : m.mat.find("layer:beach") != std::string::npos ? 2 : 0; if (!c) continue; const auto& P = m.b.positions; const auto& I = m.b.indices;
    for (size_t t = 0; t + 2 < I.size(); t += 3) { const double *a = &P[I[t] * 3], *b = &P[I[t + 1] * 3], *q = &P[I[t + 2] * 3]; const double ux = b[0] - a[0], uz = b[2] - a[2], vx = q[0] - a[0], vz = q[2] - a[2], D = ux * vz - uz * vx; if (std::fabs(D) < 1e-7) continue; const double zl = std::min({a[2], b[2], q[2]}), zh = std::max({a[2], b[2], q[2]}), xl = std::min({a[0], b[0], q[0]}), xh = std::max({a[0], b[0], q[0]});
      for (int i = std::max(0., std::ceil((zl - z0) / st)); i < nz && z0 + i * st <= zh; i++) for (int j = std::max(0., std::ceil((xl - x0) / .5)); j < nx && x0 + j * .5 <= xh; j++) { const double x = x0 + j * .5, z = z0 + i * st, s = ((x - a[0]) * vz - (z - a[2]) * vx) / D, r = (ux * (z - a[2]) - uz * (x - a[0])) / D; if (s >= 0 && r >= 0 && s + r <= 1) g[i * nx + j] |= c; } } } }
  for (int i = 0; i < nz; i++) { int e = -1, run = 0; for (int j = 0; j < nx; j++) { run = g[i * nx + j] & 1 ? run + 1 : 0; if (run == 6) { e = j - 5; break; } } const double z = z0 + i * st; if (e < 0) { std::printf("%.0f %.5f none\n", z, lat0 + z / KZ); continue; } const double x = x0 + e * .5; int sand = 0; for (int j = e; j < nx; j++) if (g[i * nx + j] & 2) sand = j; std::printf("%.0f %.5f x %.1f sand to %+.1f h", z, lat0 + z / KZ, x, sand ? (sand - e) * .5 : -99.); for (double d : {-12., -6., -3., -1., 1., 3., 6., 12.}) std::printf(" %.1f", city.terrain->heightAt(x + d, z)); std::printf("\n"); }
  return 0;
}
