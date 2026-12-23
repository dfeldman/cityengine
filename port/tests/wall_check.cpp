// wall_check — ground drawn as a slope where a wall should stand: steep triangles of the base ground and of the pavement layer, by place, with what lies there.
//   tools/ml1.sh build wall_check ; tools/ml1.sh run 'ENGINE_REPO=/scratch/ce bin/wall_check paris-centre x,z,radius …'     (metres of the city)     x0,z0,x1,z1: a box, the worst places in it
#include <cstdio>
#include <set>
#include "city_buildings.hpp"
#include "tile_full.hpp"
#include "ground_conform.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO"); CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in;
  for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n}); City city(cd.index, cd.regions, root + "/public/cities/" + name + "/v3/"); const double la0 = cd.index["origin"]["lat"].n, lo0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(la0 * M_PI / 180);
  const auto read = [&](int tx, int tz) { std::vector<std::pair<int, int>> need; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) if (avail.count({tx + x, tz + z}) && in.insert({tx + x, tz + z}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } };
  struct Hit { double area = 0, drop = 0, x = 0, z = 0; std::map<std::string, double> by; };
  for (int i = 2; i < argc; i++) {
    double a, b, c, d; const int n = std::sscanf(argv[i], "%lf,%lf,%lf,%lf", &a, &b, &c, &d); const bool box = n == 4; const double x0 = box ? a : a - c, z0 = box ? b : b - c, x1 = box ? c : a + c, z1 = box ? d : b + c; std::map<std::pair<int, int>, Hit> cells;
    for (int tx = (int)std::floor(x0 / T); tx <= (int)std::floor(x1 / T); tx++) for (int tz = (int)std::floor(z0 / T); tz <= (int)std::floor(z1 / T); tz++) { if (!avail.count({tx, tz})) continue; read(tx, tz); FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err); if (std::getenv("CONFORM")) conform::tile(tb, city);
      for (const TileMesh& m : tb.meshes) { if (m.mat == "occluder" || (!conform::lies(m) && !std::getenv("ANY"))) continue; const auto& P = m.b.positions;
        for (size_t q = 0; q + 2 < m.b.indices.size(); q += 3) { const double *A = &P[m.b.indices[q] * 3], *B = &P[m.b.indices[q + 1] * 3], *C = &P[m.b.indices[q + 2] * 3]; const double ux = B[0] - A[0], uy = B[1] - A[1], uz = B[2] - A[2], vx = C[0] - A[0], vy = C[1] - A[1], vz = C[2] - A[2], nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx, L = std::sqrt(nx * nx + ny * ny + nz * nz);
          const double drop = std::max({A[1], B[1], C[1]}) - std::min({A[1], B[1], C[1]}), mx = (A[0] + B[0] + C[0]) / 3, mz = (A[2] + B[2] + C[2]) / 3; if (L < 1e-9 || mx < x0 || mx > x1 || mz < z0 || mz > z1 || std::fabs(ny) / L > .82 || drop < .8) continue;   // steeper than 35 degrees
          static const double farOff = std::getenv("FAR_OFF") ? std::atof(std::getenv("FAR_OFF")) : 0; if (farOff > 0 && city.nearQuayWall(mx, mz, farOff)) continue;   // (only where no quay wall stands)
          const double cs = box ? 25 : 10; Hit& h = cells[{(int)std::floor(mx / cs), (int)std::floor(mz / cs)}]; h.area += L / 2; if (drop > h.drop) { h.drop = drop; h.x = mx; h.z = mz; } h.by[m.name.substr(0, m.name.find(':')) + "|" + m.mat] += L / 2; } } }
    std::vector<Hit> v; for (auto& q : cells) v.push_back(q.second); std::sort(v.begin(), v.end(), [](const Hit& p, const Hit& q) { return p.area > q.area; }); std::printf("%s: %zu steep places\n", argv[i], v.size());
    for (size_t k = 0; k < std::min<size_t>(v.size(), std::getenv("N") ? std::atoi(std::getenv("N")) : 25); k++) { const Hit& h = v[k]; std::string near = "-"; double best = 1e9; for (const QuayWall& w : city.quayWalls) { const double dx = w.bx - w.ax, dz = w.bz - w.az, t = std::clamp(((h.x - w.ax) * dx + (h.z - w.az) * dz) / std::max(1e-9, dx * dx + dz * dz), 0., 1.); const double q = std::hypot(w.ax + dx * t - h.x, w.az + dz * t - h.z); if (q < best) { best = q; near = "quay wall " + std::to_string((int)q) + " m off, top " + std::to_string(w.top).substr(0, 4) + " low " + std::to_string(w.low).substr(0, 4); } }
      std::printf(" %5.0f m2 drop %.1f  %.0f,%.0f  %.5f,%.5f  raw %.1f ground %.1f step %.1f  %s ", h.area, h.drop, h.x, h.z, la0 + h.z / KZ, lo0 + h.x / KX, city.terrain->rawHeightAt(h.x, h.z), city.terrain->heightAt(h.x, h.z), city.terrain->stepAt(h.x, h.z), near.c_str()); for (auto& q : h.by) std::printf(" %s %.0f", q.first.c_str(), q.second); std::printf("\n"); }
  }
}
