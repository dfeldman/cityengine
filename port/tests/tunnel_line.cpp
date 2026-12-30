// tunnel_line: the middle line of a city's tubes near a place: along, x, z, floor, the turn there.   tunnel_line CITY X Z R
#include <cstdio>
#include <set>
#include "city_data.hpp"
#include "tile_full.hpp"
#include "tunnels.hpp"
#include "tunnel_portals.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string root = std::getenv("ENGINE_REPO"), name = argv[1]; const double X = atof(argv[2]), Z = atof(argv[3]), R = atof(argv[4]);
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); std::set<std::pair<int, int>> want; for (auto& t : cd.index["tiles"].a) { const int x = (int)t["tx"].n, z = (int)t["ty"].n; const auto [a, b] = cd.tileOf(X, Z); if (std::abs(x - a) < 8 && std::abs(z - b) < 8) want.insert({x, z}); }
  std::vector<PackedEdge> edges; std::set<double> once; for (auto& lt : cd.readSome({want.begin(), want.end()}, 4)) if (lt.present) for (auto& e : lt.t.edges) if (e.bore && !e.foot && once.insert(e.id).second) edges.push_back(e);
  tunnels::Tunnels T(cd.terrain.get(), portals::stylesOf(cd.profile->places<places::TunnelStyles>())); T.add(edges); T.rebuild();
  for (auto& t : T.tunnels) { bool any = false; for (size_t i = 0; i < t.line.size(); i++) { const auto& p = t.line[i]; if (std::hypot(p.x - X, p.z - Z) > R) continue; if (!any) std::printf("%s: %.0f m, half %.1f, %zu edges\n", t.name.c_str(), t.cum.back(), t.section.half, t.edges.size()); any = true; double turn = 0; if (i && i + 1 < t.line.size()) { const auto &a = t.line[i - 1], &b = t.line[i + 1]; turn = std::atan2((p.x - a.x) * (b.z - p.z) - (p.z - a.z) * (b.x - p.x), (p.x - a.x) * (b.x - p.x) + (p.z - a.z) * (b.z - p.z)) * 180 / M_PI; } std::printf("  %.1f: %.1f,%.1f floor %.2f turn %.0f\n", t.cum[i], p.x, p.z, t.ys[i], turn); } }
}
