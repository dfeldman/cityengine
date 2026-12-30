// tunnel_lid: how much ground lies over the vault of every street tunnel of a city, in stretches of 15 m (under 0: the vault stands out of the street above, and the cars up there show inside).   tunnel_lid CITY [NAME: its stretches one by one]
#include <cstdio>
#include <set>
#include "city_data.hpp"
#include "tile_full.hpp"
#include "ride/ridebin.hpp"
#include "tunnels.hpp"
#include "tunnel_portals.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string root = std::getenv("ENGINE_REPO");
  { const char* name = argc > 1 ? argv[1] : "paris-centre"; const std::string one = argc > 2 ? argv[2] : "";
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); cd.forgets = false; const ride::RideGraph g = ride::loadRide(root + "/public/cities/" + name + "/v3"); std::set<std::pair<int, int>> need;
  for (auto& e : g.edgeList) if (e.bore && !e.foot) for (auto& p : e.points) { const auto [x, z] = cd.tileOf(p.x, p.z); for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) need.insert({x + i, z + j}); }
  auto tiles = cd.readSome({need.begin(), need.end()}, 4); cd.ingest(tiles); std::vector<PackedEdge> edges; std::set<double> once; for (auto& lt : tiles) if (lt.present) for (auto& e : lt.t.edges) if (e.bore && !e.foot && once.insert(e.id).second) edges.push_back(e);
  tunnels::Tunnels T(cd.terrain.get(), portals::stylesOf(cd.profile->places<places::TunnelStyles>())); T.fit = true; T.add(edges); T.rebuild();
  for (auto& t : T.tunnels) { std::map<int, std::array<double, 3>> at; const auto& P = t.tube.positions; double L = t.cum.back(); for (size_t i = 0; i + 2 < P.size(); i += 3) { const auto n = tunnels::nearest(t.line, t.cum, {P[i], P[i + 2]}); auto& a = at.emplace((int)(n.along / 15), std::array<double, 3>{-1e9, 1e9, 0}).first->second; const double cover = cd.terrain->heightAt(P[i], P[i + 2]) - P[i + 1]; a[0] = std::max(a[0], P[i + 1]); if (n.off < t.section.half * .6 && cover < 4) a[1] = std::min(a[1], cover); }
    int bad = 0; double worst = 1e9; for (auto& [k, a] : at) if (k > 0 && (k + 1) * 15 < L && a[1] < .3) { bad++; worst = std::min(worst, a[1]); }
    std::printf("%s %s %.0f m: %d of %zu stretches with under 0.3 m over the vault, least %.2f\n", name, t.name.c_str(), L, bad, at.size(), bad ? worst : 0.);
    if (!one.empty() && t.name.find(one) != std::string::npos) for (auto& [k, a] : at) { const double d = k * 15 + 7; const auto q = tunnels::along(t.line, t.cum, d); std::printf("   %d m floor %.2f ground %.2f top %.2f cover %.2f k %.2f crown %.2f half %.2f\n", k * 15, tunnels::interp(t.cum, t.ys, d), cd.terrain->heightAt(q.x, q.z), a[0], a[1], tunnels::Tunnels::topAt(t.tops, d), t.section.crown, t.section.half); } } }
}
