#include <cstdio>
#include <cstdlib>
#include <set>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
using namespace geo;
// step_count CITY OUT.tsv — whole city (PART=i/n): places (4 m cells) where paving lies over a small step before bank_mend.hpp's ramp and after it, metres of clean wall, low wall pieces
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO");
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in, want;
  for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["ty"].n, (int)t["tx"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  if (argc > 3) for (int i = 3; i < argc; i++) { double la, lo, h; std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &h); const double X = (lo - lon0) * KX, Z = (la - lat0) * KZ; for (int z = (int)std::floor((Z - h) / T); z <= (int)std::floor((Z + h) / T); z++) for (int x = (int)std::floor((X - h) / T); x <= (int)std::floor((X + h) / T); x++) if (avail.count({z, x})) want.insert({z, x}); }
  else { int a = 0, n = 1; if (const char* p = std::getenv("PART")) std::sscanf(p, "%d/%d", &a, &n); size_t i = 0; for (auto& k : avail) { if (i * n / avail.size() == (size_t)a) want.insert(k); i++; } }
  FILE* o = std::fopen(argv[2], "w"); size_t done = 0;
  for (auto& [tz, tx] : want) {
    std::vector<std::pair<int, int>> need; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) if (avail.count({tz + z, tx + x}) && in.insert({tz + z, tx + x}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) city.ingest(lt.t);
    { Terrain& t = *city.terrain; bool steep = false; for (double z = -20; z < T + 20 && !steep; z += 2) for (double x = -20; x < T + 20; x += 2) if (std::fabs(t.heightAt(tx * T + x + 2, tz * T + z) - t.heightAt(tx * T + x, tz * T + z)) > .35 || std::fabs(t.heightAt(tx * T + x, tz * T + z + 2) - t.heightAt(tx * T + x, tz * T + z)) > .35) { steep = true; break; } if (!steep) continue; }
    bankmend::RAMPED = 0; bankmend::WALLED = 0; bankedge::DRAWN.clear(); FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err); const size_t was = bankmend::RAMPED; const double wall = bankmend::WALLED; size_t left = 0;
    for (auto& m : tb.meshes) if (m.name.rfind("corridor:", 0) == 0) { MeshBuilder b = m.b; bankmend::ramp(b, *city.terrain); left += bankmend::RAMPED; bankmend::RAMPED = 0; }
    static FILE* lw = std::getenv("LOW") ? std::fopen(std::getenv("LOW"), "w") : nullptr; if (lw) for (const auto& p : bankedge::PIECES) std::fprintf(lw, "%s %.3f %.3f %.3f %.3f %.3f %.3f\n", tb.k.c_str(), p[0], p[1], p[2], p[3], p[4], p[5]);
    std::fprintf(o, "%.6f,%.6f\t%zu\t%zu\t%.1f\t%zu", lat0 + (tz + .5) * T / KZ, lon0 + (tx + .5) * T / KX, was, left, wall, bankedge::DRAWN.size());
    // the first piece of its low walls: place, its bearing, the side the drop is on, the drop
    if (!bankedge::DRAWN.empty()) { const auto& d = bankedge::DRAWN[0]; std::fprintf(o, "\tll=%.6f,%.6f along %.0f drop %.1f", lat0 + d[1] / KZ, lon0 + d[0] / KX, std::atan2(d[2] - d[0], d[3] - d[1]) * 180 / M_PI, d[4]); } std::fprintf(o, "\n");
    if (++done % 40 == 0 && in.size() > 400) { /* the city object keeps what it read */ }
  }
  std::fclose(o); std::fflush(nullptr); return 0;
}
