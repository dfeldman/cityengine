#include <cstdio>
#include <fstream>
#include <sstream>
#include "city_buildings.hpp"
using namespace geo;
static std::string rd(const std::string& p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
int main(int n, char** a) {
  loadStyles("runtime/data/buildings/styles.json"); loadHandLooks(rd("bakery/lib/city-model/buildings/paris-looks.json")); loadSpecials(rd("data/appearance/specials.json"));
  CityData city; city.load(".", a[1], atof(a[2]), atof(a[3]), 60); BuildingsEnv env; env.city = &city;
  auto t = std::make_shared<building_use::Table>(); t->parse(rd(std::string(a[4]))); env.uses = t; pois::Index ix; ix.parse(rd(std::string(a[4]).substr(0, std::string(a[4]).size() - 8) + ".bin")); poi_fronts::Decider dec; dec.init(ix, a[1][0] == 'p', city.region.palettes); env.poi = &dec; std::fprintf(stderr, "places %zu\n", ix.count);
  std::string at; for (auto& kv : city.buildingsIn) for (auto& b : kv.second) { const int u = t->at(b.id); const bool home = u == 1 && std::fmod(b.id, 400) < 1; if (!home && u != 2 && u != 3 && u != 4 && u != 5 && u != 6 && u != 7 && u != 9 && u != 10) continue; if (b.height.value_or(0) < 9) continue;
    if (at != kv.first) env.beginTile(at = kv.first); std::optional<BuildingCall> c; MeshBuilder o; try { c = planBuildingCall(env, kv.first, b); if (!c || c->special) continue; buildBuilding(o, c->ring, c->plan, city.atlas, b.id, c->baseY, c->roofSpec, &c->roofscape, c->streetOf, c->holes, c->arches); } catch (...) { continue; }
    struct W { double x = 0, z = 0, nx = 0, nz = 0; int n = 0, hall = 0, all = 0; }; std::map<std::pair<int, int>, W> walls;
    for (size_t q = 0; q * 2 + 7 < o.uvs2.size(); q += 4) { const int w = (int)std::floor(o.uvs2[q * 2 + 1]) / 256; if (!w || o.colors[q * 4] > 8.5) continue; const double y = o.positions[q * 3 + 1] - c->baseY, nx = o.normals[q * 3], nz = o.normals[q * 3 + 2]; if (y > 11) continue;
      const double off = o.positions[q * 3] * nx + o.positions[q * 3 + 2] * nz; W& g = walls[{(int)std::lround(std::atan2(nx, nz) * 60), (int)std::lround(off)}]; g.nx = nx; g.nz = nz; g.all++; if (w < 48) continue; g.n++; if (room_slots::setOf(c->plan.sf).slots[(size_t)w - 48].side == 3) g.hall++; g.x += (o.positions[q * 3] + o.positions[q * 3 + 3]) / 2; g.z += (o.positions[q * 3 + 2] + o.positions[q * 3 + 5]) / 2; }
    for (auto& g : walls) if (g.second.n >= 3 || g.second.hall) printf("W %.0f use %d %s rooms %d halls %d of %d at %.1f %.1f n %.2f %.2f\n", b.id, u, c->styleId.c_str(), g.second.n, g.second.hall, g.second.all, g.second.x / g.second.n, g.second.z / g.second.n, g.second.nx, g.second.nz); }
}
