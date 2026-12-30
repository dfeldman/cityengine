// bank_block — do the low walls and rails of bank_edge.hpp stand in anybody's way? Each drawn piece (bankedge::DRAWN) is walked every .1 m and tried against ways, crosswalks, stairs and building faces (doors, shop fronts).
//   bin/bank_block CITY OUT.tsv [lat,lon,half …]    PART=i/n one strip.   BEFORE=1 without the gaps.
#include <cstdio>
#include <cstdlib>
#include <set>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO");
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in, want;
  for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["ty"].n, (int)t["tx"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  if (std::getenv("BEFORE")) const_cast<bool&>(bankedge::GAPS) = false;
  if (argc > 3) for (int i = 3; i < argc; i++) { double la, lo, h; std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &h); const double X = (lo - lon0) * KX, Z = (la - lat0) * KZ; for (int z = (int)std::floor((Z - h) / T); z <= (int)std::floor((Z + h) / T); z++) for (int x = (int)std::floor((X - h) / T); x <= (int)std::floor((X + h) / T); x++) if (avail.count({z, x})) want.insert({z, x}); }
  else { int a = 0, n = 1; if (const char* p = std::getenv("PART")) std::sscanf(p, "%d/%d", &a, &n); size_t i = 0; for (auto& k : avail) { if (i * n / avail.size() == (size_t)a) want.insert(k); i++; } }
  FILE* o = std::fopen(argv[2], "w"); size_t done = 0;
  for (auto& [tz, tx] : want) {
    std::vector<std::pair<int, int>> need; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) if (avail.count({tz + z, tx + x}) && in.insert({tz + z, tx + x}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) city.ingest(lt.t);
    { Terrain& t = *city.terrain; bool steep = false; for (double z = -20; z < T + 20 && !steep; z += 2) for (double x = -20; x < T + 20; x += 2) if (std::fabs(t.heightAt(tx * T + x + 2, tz * T + z) - t.heightAt(tx * T + x, tz * T + z)) > .6 || std::fabs(t.heightAt(tx * T + x, tz * T + z + 2) - t.heightAt(tx * T + x, tz * T + z)) > .6) { steep = true; break; } if (!steep) continue; }
    bankedge::DRAWN.clear(); FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err);
    double len = 0, rail = 0; for (auto& s : bankedge::DRAWN) { const double l = std::hypot(s[2] - s[0], s[3] - s[1]); len += l; if (s[4] >= bankedge::RAIL_DROP) rail += l;
      const int n = std::max(1, (int)std::ceil(l / .1)); double worst[6] = {0, 0, 0, 0, 0, 0}; double wx[6], wz[6];      // street, path, crosswalk, stairs, door/garage, shop: m inside
      const auto put = [&](int c, double in, double x, double z) { if (in > worst[c]) { worst[c] = in; wx[c] = x; wz[c] = z; } };
      for (int j = 0; j <= n; j++) { const double x = s[0] + (s[2] - s[0]) * j / n, z = s[1] + (s[3] - s[1]) * j / n;
        for (const PackedEdge* e : tb.aroundEdges) { if (e->tunnel || e->bridge || e->width <= 0) continue; const double half = e->width / 2; const auto p = pts2(e->points); if (bankedge::away(p, x, z) < half - .03) put(e->kind == "steps" ? 3 : e->crossing ? 2 : e->foot ? 1 : 0, half - bankedge::away(p, x, z), x, z); }
        for (int i = -1; i <= 1; i++) for (int k = -1; k <= 1; k++) if (const auto* l = city.buildingsIn.find(City::key(tx + i, tz + k))) for (const PackedBuilding& B : *l) for (size_t q = 0; q < B.ring.size(); q += 2) { const size_t m = (q + 2) % B.ring.size(); const double d = bankedge::between(x, z, x, z, B.ring[q], B.ring[q + 1], B.ring[m], B.ring[m + 1]); if (d < 1.2) put(4, 1.2 - d, x, z); } }
      for (int c = 0; c < 6; c++) if (worst[c] > 0) std::fprintf(o, "hit\t%d\t%.2f\t%.6f,%.6f\t%.1f\n", c, worst[c], lat0 + wz[c] / KZ, lon0 + wx[c] / KX, s[4]); }
    std::fprintf(o, "tile\t%s\t%.1f\t%.1f\t%zu\n", tb.k.c_str(), len, rail, bankedge::DRAWN.size());
    if (++done % 100 == 0) std::fprintf(stderr, "%zu/%zu\n", done, want.size()); }
  std::fclose(o); return 0;
}
