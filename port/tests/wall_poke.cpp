// wall_poke — does the ground stick out of the face of the walls that should hold it?  Metres of quay and retaining wall whose ground stands over .5 m up the face and falls off again within 2.5 m.
//   tools/ml1.sh build wall_poke ; tools/ml1.sh run 'ENGINE_REPO=/scratch/ce bin/wall_poke CITY [lat,lon,radius …]'     (EVERY=k PART=i as in level_check; DUMP=1)
#include <cstdio>
#include <cstdlib>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "bridge_structures.hpp"
#include "quays.hpp"
#include "ground_conform.hpp"
#include "ride/ridebin.hpp"
#include "ride/stairs.hpp"
using namespace geo;
struct Tris { static constexpr double C = 4; std::unordered_map<int64_t, std::vector<uint32_t>> at; std::vector<std::array<float, 9>> tri; static int64_t key(int a, int c) { return ((int64_t)a << 32) ^ (uint32_t)c; }
  void add(const MeshBuilder& m, bool tops) { for (size_t i = 0; i + 2 < m.indices.size(); i += 3) { if (tops && m.normals[m.indices[i] * 3 + 1] < .05) continue; std::array<float, 9> t; for (int k = 0; k < 3; k++) for (int q = 0; q < 3; q++) t[k * 3 + q] = (float)m.positions[m.indices[i + k] * 3 + q]; const uint32_t id = (uint32_t)tri.size(); tri.push_back(t);
      const float x0 = std::min({t[0], t[3], t[6]}), x1 = std::max({t[0], t[3], t[6]}), z0 = std::min({t[2], t[5], t[8]}), z1 = std::max({t[2], t[5], t[8]}); if ((x1 - x0) * (z1 - z0) > 1e6) continue; for (int a = (int)std::floor(x0 / C); a <= (int)std::floor(x1 / C); a++) for (int c = (int)std::floor(z0 / C); c <= (int)std::floor(z1 / C); c++) at[key(a, c)].push_back(id); } }
  /** the surface nearest to height h; NAN: none */
  double near(double x, double z, double h) const { auto it = at.find(key((int)std::floor(x / C), (int)std::floor(z / C))); double best = NAN; if (it == at.end()) return best; for (uint32_t i : it->second) { const auto& t = tri[i]; const double d = (double)(t[3] - t[0]) * (t[8] - t[2]) - (double)(t[5] - t[2]) * (t[6] - t[0]); if (std::fabs(d) < 1e-6) continue; const double u = ((x - t[0]) * (t[8] - t[2]) - (z - t[2]) * (t[6] - t[0])) / d, v = ((double)(t[3] - t[0]) * (z - t[2]) - (t[5] - t[2]) * (x - t[0])) / d; if (u < -1e-3 || v < -1e-3 || u + v > 1.001) continue; const double q = t[1] + u * (t[4] - t[1]) + v * (t[7] - t[1]); if (!(std::fabs(q - h) >= std::fabs(best - h))) best = q; } return best; } };
int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "san-francisco", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/Users/dfeldman/cityengine"; const bool dump = std::getenv("DUMP") != nullptr;
  tune::load(root + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in; std::vector<std::pair<int, int>> want; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  City city(cd.index, cd.regions, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  struct Spot { double x, z, r; }; std::vector<Spot> spots; for (int i = 2; i < argc; i++) { double la, lo, r = 120; std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &r); spots.push_back({(lo - lon0) * KX, (la - lat0) * KZ, r}); }
  const auto read = [&](int tx, int tz, int R) { std::vector<std::pair<int, int>> need; for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) if (avail.count({tx + x, tz + z}) && in.insert({tx + x, tz + z}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } };
  if (spots.empty()) { const int k = std::getenv("EVERY") ? std::atoi(std::getenv("EVERY")) : 1, p = std::getenv("PART") ? std::atoi(std::getenv("PART")) : 0; int i = 0; for (auto& q : avail) if (i++ % k == p) want.push_back(q); }
  else for (auto& s : spots) for (int a = (int)std::floor((s.x - s.r) / T); a <= (int)std::floor((s.x + s.r) / T); a++) for (int b = (int)std::floor((s.z - s.r) / T); b <= (int)std::floor((s.z + s.r) / T); b++) if (avail.count({a, b})) want.push_back({a, b});
  std::map<std::string, std::array<double, 3>> sum; struct P { double m, x, z, up; std::string what; }; std::map<std::string, P> worst;
  for (auto& k : want) { read(k.first, k.second, 2); FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(k.first, k.second), F, &err); if (!std::getenv("RAW")) conform::tile(tb, city);
    Tris ground; for (auto& m : tb.meshes) if (m.mat.rfind("ground", 0) == 0 || m.mat.rfind("road:", 0) == 0 || m.mat.rfind("Ground", 0) != std::string::npos || m.name.rfind("ground", 0) == 0) if (m.mat != "occluder" && m.name.find("retaining") == std::string::npos) ground.add(m.b, true);
    if (dump) for (auto& m : tb.meshes) std::printf("mesh %-34s %-26s %zu\n", m.name.c_str(), m.mat.c_str(), m.b.indices.size() / 3);
    { static std::unique_ptr<quays::QuaysLayer> ql; if (!ql) ql = std::make_unique<quays::QuaysLayer>(*city.terrain, city.water, city.region["riverDrop"].num(0), city.region["lowerQuays"], city.quayWalls);
      Near n; n.key = tileKeyStr(k.first, k.second); n.tile = cd.tileAt(n.key); std::set<double> ed, ra, br; if (n.tile) { for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) if (const TileData* t = cd.tileAt(tileKeyStr(k.first + a, k.second + b))) { for (const PackedEdge& e : t->edges) if (ed.insert(e.id).second) n.edges.push_back(&e); for (const PackedRail& r : t->rails) if (ra.insert(r.id).second) n.rails.push_back(&r); for (const PackedBuilding& q : t->buildings) n.buildings.push_back(&q); for (const PackedBridge& q : t->bridges) if (br.insert(q.id).second) n.bridges.push_back(&q); }
        std::vector<quays::Planting> pl; for (auto& m : ql->build(n, Rect{k.first * T, k.second * T, (k.first + 1) * T, (k.second + 1) * T}, pl)) if (m.mat == "cartoonQuay") tb.meshes.push_back(std::move(m)); } }
    for (auto& m : tb.meshes) { if (m.mat == "occluder" || m.b.uvs.empty()) continue; const MeshBuilder& b = m.b;
      for (size_t i = 0; i + 2 < b.indices.size(); i += 3) { const uint32_t a = b.indices[i], c = b.indices[i + 1], d = b.indices[i + 2]; const double u = b.uvs[a * 2]; if (u < 150 || u > 300 || std::fabs(b.normals[a * 3 + 1]) > .3) continue; const double nx = b.normals[a * 3], nz = b.normals[a * 3 + 2];
        // the triangle's lower edge: the two lowest corners
        std::array<uint32_t, 3> v = {a, c, d}; std::sort(v.begin(), v.end(), [&](uint32_t p, uint32_t q) { return b.positions[p * 3 + 1] < b.positions[q * 3 + 1]; }); const double x0 = b.positions[v[0] * 3], z0 = b.positions[v[0] * 3 + 2], x1 = b.positions[v[1] * 3], z1 = b.positions[v[1] * 3 + 2], L = std::hypot(x1 - x0, z1 - z0), y0 = b.positions[v[0] * 3 + 1], top = b.positions[v[2] * 3 + 1]; if (L < .3 || std::fabs(b.positions[v[1] * 3 + 1] - y0) > .6 * std::fabs(top - y0)) continue;
        for (double s = std::min(.5, L / 2); s < L; s += 1) { const double x = x0 + (x1 - x0) * s / L, z = z0 + (z1 - z0) * s / L; if (!spots.empty()) { bool h = false; for (auto& q : spots) h |= std::hypot(x - q.x, z - q.z) < q.r; if (!h) continue; } const std::string key = m.name.substr(0, m.name.find_first_of("0123456789:"));
          auto& S = sum[key + (u > 230 ? " wet" : " dry")]; S[0] += 1; const double g = ground.near(x + nx * .15, z + nz * .15, 1e4), f = ground.near(x + nx * 2.5, z + nz * 2.5, y0); if (std::isnan(g) || std::isnan(f)) continue; const bool bad = g > f + .7 && g > y0 + .5 && g < top + .3; if (dump && s < 1) std::printf("%-22s %8.1f %8.1f n %5.2f %5.2f foot %6.2f top %6.2f ground .15 %6.2f 1 %6.2f 2.5 %6.2f%s\n", m.name.c_str(), x, z, nx, nz, y0, top, g, ground.near(x + nx, z + nz, 1e4), f, bad ? "  POKE" : "");
          if (!bad) continue; S[1] += 1; S[2] = std::max(S[2], g - f); P& w = worst[key + std::to_string((int)(x / 100)) + "|" + std::to_string((int)(z / 100))]; w.m += 1; if (g - f > w.up) { w.up = g - f; w.x = x; w.z = z; w.what = m.name; } } } } }
  for (auto& q : sum) std::printf("WALL %-24s %7.0f m, ground through the face %5.0f m, worst %.1f m\n", q.first.c_str(), q.second[0], q.second[1], q.second[2]);
  std::vector<P> v; for (auto& q : worst) v.push_back(q.second); std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.m > b.m; }); for (size_t i = 0; i < std::min<size_t>(v.size(), 12); i++) std::printf("POKE %4.0f m, %.1f m high  %.6f,%.6f (%.0f, %.0f)  %s\n", v[i].m, v[i].up, lat0 + v[i].z / KZ, lon0 + v[i].x / KX, v[i].x, v[i].z, v[i].what.c_str());
}
