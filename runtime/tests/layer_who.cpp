// layer_who — which stair or bridge structure stands there (layers_port.cpp draws them; they are in no ground tile): bin/layer_who LAT,LON RADIUS : the pieces whose top is 1 m or more over the ground, and the steps ways near
#include <cstdio>
#include <cstdlib>
#include <set>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "stairs.hpp"
#include "bridge_structures.hpp"
using namespace geo;
#include "ground_conform.hpp"
int main(int argc, char** argv) {
  const std::string name = "san-francisco", root = std::getenv("ENGINE_REPO");
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["ty"].n, (int)t["tx"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); double la, lo; std::sscanf(argv[1], "%lf,%lf", &la, &lo); const auto p0 = cd.proj->toLocal({la, lo}); const double X = p0.x, Z = p0.z, R = atof(argv[2]); const int cx = std::floor(X / T), cz = std::floor(Z / T);
  std::vector<std::pair<int, int>> need; for (int z = cz - 2; z <= cz + 2; z++) for (int x = cx - 2; x <= cx + 2; x++) if (avail.count({z, x})) need.push_back({x, z}); std::map<std::pair<int, int>, TileData> D; for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); D[{(int)std::floor(keyTile(lt.t.key).first), (int)std::floor(keyTile(lt.t.key).second)}] = lt.t; }
  stairs::StairsLayer S; S.terrain = city.terrain.get(); S.worn = true; bridges::BridgeStructuresLayer B(*city.terrain, city.water, 0, geo::places::Bridges(), [](double) { return false; }); std::printf("at %.1f %.1f ground %.2f\n", X, Z, city.terrain->heightAt(X, Z));
  for (int tz = cz - 1; tz <= cz + 1; tz++) for (int tx = cx - 1; tx <= cx + 1; tx++) { if (!D.count({tx, tz})) continue; Near n; n.key = tileKeyStr(tx, tz); n.tile = &D[{tx, tz}]; std::set<double> E, BR; for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { auto it = D.find({tx + b, tz + a}); if (it == D.end()) continue; for (auto& e : it->second.edges) if (E.insert(e.id).second) n.edges.push_back(&e); for (auto& q : it->second.bridges) if (BR.insert(q.id).second) n.bridges.push_back(&q); }
    const Rect rect{tx * T, tz * T, (tx + 1) * T, (tz + 1) * T}; for (int k = 0; k < 2; k++) for (auto& m : k ? B.build(n, rect) : S.build(n, rect)) { const auto& P = m.b.positions; const auto& I = m.b.indices; for (size_t i = 0; i + 5 < I.size(); i += 6) { double x = 0, z = 0, y = -1e9, l = 1e9; for (int q = 0; q < 3; q++) { x += P[I[i + q] * 3] / 3; z += P[I[i + q] * 3 + 2] / 3; y = std::max(y, P[I[i + q] * 3 + 1]); l = std::min(l, P[I[i + q] * 3 + 1]); } const double g = city.terrain->heightAt(x, z); if (std::hypot(x - X, z - Z) < R && y - g > 1) std::printf("%s %.1f %.1f top %+.2f foot %+.2f over the ground\n", k ? "BRIDGE" : "STAIR", x, z, y - g, l - g); } } }
  std::set<double> done; for (auto& d : D) for (auto& e : d.second.edges) if ((e.kind == "steps" || e.bridge) && done.insert(e.id).second) { double m = 1e9; for (auto& p : unpackPoints(e.points)) m = std::min(m, std::hypot(p.x - X, p.z - Z)); if (m < R + 25) { std::printf("way %.0f %s '%s' w %.1f bridge%d %.0f m off:", e.id, e.kind.c_str(), e.name.value_or("").c_str(), e.width, (int)e.bridge, m); for (auto& p : unpackPoints(e.points)) std::printf(" (%.1f %.1f g%.2f)", p.x, p.z, city.terrain->heightAt(p.x, p.z)); std::puts(""); } }
}
