// tunnel_fit_test: the tubes of the rideable tunnels and the ground round them.   tunnel_fit_test [CITY...]
// 1 the vault is never lower than the way needs, 2 further in than the mouth no roof stands in or over the ground that lies on it,
// 3 bore_cut takes no ground away that is a lid (as high over the floor as the way needs, further in than the mouth), and all that hangs lower.
#include <cstdio>
#include <set>
#include "bore_cut.hpp"
#include "city_data.hpp"
#include "ride/ridebin.hpp"
#include "ride/route.hpp"
using namespace geo;
static int bad = 0;
static void test(const std::string& repo, const std::string& city) {
  CityData cd; cd.setup(repo, city); cd.forgets = false; const ride::RideGraph g = ride::loadRide(repo + "/public/cities/" + city + "/v3");
  std::set<std::pair<int, int>> have, want; for (auto& t : cd.index["tiles"].a) have.insert({(int)t["tx"].n, (int)t["ty"].n});
  for (auto& e : g.edgeList) if (e.bore && !e.foot && !ride::carsOnly(e)) for (auto& p : e.points) { const auto [x, z] = cd.tileOf(p.x, p.z); for (int i = -1; i < 2; i++) for (int j = -1; j < 2; j++) if (have.count({x + i, z + j})) want.insert({x + i, z + j}); }
  std::vector<PackedEdge> edges; const auto tiles = cd.readSome({want.begin(), want.end()}, 4); cd.ingest(tiles); for (auto& t : tiles) for (auto& e : t.t.edges) if (e.bore && !e.foot) edges.push_back(e);
  tunnels::Tunnels T(cd.terrain.get(), portals::stylesOf(cd.profile->places<places::TunnelStyles>())); T.fit = true; T.add(edges); T.rebuild(); std::map<double, PackedEdge> seen; for (auto& e : edges) seen.emplace(e.id, e);
  int low = 0, out = 0, lidGone = 0, hangs = 0, n = 0; const auto bores = borecut::around(seen, 0, 0, 1e6, *cd.profile), left = borecut::around(seen, -1e6, -1e6, 1e6, *cd.profile);
  for (auto& t : T.tunnels) {
    double least = 1e9; for (auto& e : edges) if (t.edges.count(e.id)) least = std::min(least, tunnels::leastClear(e)); const double L = t.cum.back(); int low0 = low, out0 = out;
    for (double d = 0; d <= L; d += 1) { n++; const double k = tunnels::Tunnels::topAt(t.tops, d), top = t.section.crown * k; low += top < least - .01; const bool in = d > tunnels::MOUTH_LEN + 1 && d < L - tunnels::MOUTH_LEN - 1; if (!in) continue;
      const auto p = tunnels::along(t.line, t.cum, d); const double over = cd.heightAt(p.x, p.z) - tunnels::interp(t.cum, t.ys, d); out += over > least + .2 && top > over - .1; }
    std::printf("  %-34s %4.0f m crown %.1f least %.1f lowest %.1f, too low %d, out of its lid %d\n", t.name.c_str(), L, t.section.crown, least, t.section.crown * *std::min_element(t.tops.begin(), t.tops.end()), low - low0, out - out0); }
  for (auto* l : {&bores, &left}) for (auto& b : *l) { const double L = b.cum.back(); for (double d = tunnels::MOUTH_LEN + 1; d < L - tunnels::MOUTH_LEN - 1; d += 1) { const auto p = tunnels::along(b.line, b.cum, d); const double y = tunnels::interp(b.cum, b.ys, d);
      for (double h = .3; h < 7; h += .2) { const bool cut = borecut::inside(b, p.x, y + h, p.z, 0); lidGone += cut && h > b.least + .01; hangs += !cut && h < b.least - .2 && h < 2.6; } } }
  std::printf("%s: %zu tunnels, %d m: too low %d, roof out of its lid %d, lid taken %d, ground left hanging %d\n", city.c_str(), T.tunnels.size(), n, low, out, lidGone, hangs); bad += low + out + lidGone + hangs + T.tunnels.empty();
}
int main(int argc, char** argv) {
  const std::string repo = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "."; if (argc > 1) for (int i = 1; i < argc; i++) test(repo, argv[i]); else test(repo, "paris-centre"), test(repo, "san-francisco");
  std::printf("%s\n", bad ? "tunnel_fit_test FAILED" : "0 mismatches, ok"); return bad != 0;
}
