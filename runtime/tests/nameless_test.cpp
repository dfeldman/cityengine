// Streets without names: every name is taken from a map in memory and the two are compared — the exits offered, the turns announced, where
// deliveries can go. With the names it also counts what the stub rule of ride/graph.hpp offers that the old rule left out.
//   runtime/build/nameless_test [city ...]
#include <cstdio>
#include <set>
#include "city_data.hpp"
#include "game/deliveries.hpp"
#include "game/map_graph.hpp"
#include "ride/next_turn.hpp"
#include "ride/ridebin.hpp"

using namespace geo;
using namespace geo::ride;

static std::set<Id> ids(const std::vector<Exit>& xs) { std::set<Id> o; for (const Exit& x : xs) o.insert(x.edgeId); return o; }
static void strip(RideGraph& g) { for (RideEdge& e : g.edgeList) e.name = Word{}; }

static int run(const std::string& city) {
  const std::string dir = "public/cities/" + city + "/v3";
  const RideGraph g = loadRide(dir); RideGraph bare = loadRide(dir); strip(bare);
  long asked = 0, more = 0, moreAt = 0, differ = 0, lost = 0, gained = 0, ways = 0, said = 0, saidBare = 0, saidOnly = 0, bareOnly = 0;
  for (const Node& n : g.nodeList) for (Id arr : n.edges) {
    const std::vector<Exit> xs = rideExits(g, n.id, arr), ys = rideExits(bare, n.id, arr);
    STUBS_ONLY = false; const std::set<Id> old = ids(rideExits(g, n.id, arr)); STUBS_ONLY = true;
    const std::set<Id> a = ids(xs), b = ids(ys);
    long m = 0; for (Id e : a) m += !old.count(e);
    asked++; more += m; moreAt += m > 0; differ += a != b;
    for (Id e : a) lost += !b.count(e);
    for (Id e : b) gained += !a.count(e);
    for (const Exit& x : xs) for (const Exit& y : ys) if (x.edgeId == y.edgeId) {
      const bool p = turnSaid(xs, x, g.edge(arr), g.edge(x.edgeId)), q = turnSaid(ys, y, bare.edge(arr), bare.edge(y.edgeId));
      ways++; said += p; saidBare += q; saidOnly += p && !q; bareOnly += q && !p;
    }
  }
  std::printf("%s exits: %ld arrivals, stub rule offers %ld more at %ld; without names %ld differ (%ld exits lost, %ld gained)\n", city.c_str(), asked, more, moreAt, differ, lost, gained);
  std::printf("%s turns: %ld ways on; announced %ld with names, %ld without (%ld only with, %ld only without)\n", city.c_str(), ways, said, saidBare, saidOnly, bareOnly);

  CityData cd; cd.load(".", city, 0, 0, 60);
  RideGraph map = game::mapGraph(cd.tiles), blank = game::mapGraph(cd.tiles); strip(blank);
  const Json idx = Json::parse(cityReadFile(dir + "/index.json"));
  game::DeliveryGlue named(cd.tiles, map, g, idx, [](double, double) { return 0.0; }), none(cd.tiles, blank, bare, idx, [](double, double) { return 0.0; });
  long buildings = 0, inNamed = 0, inBare = 0;
  for (const TileData& t : cd.tiles) for (const PackedBuilding& b : t.buildings) {
    if (b.ring.size() < 6) continue;
    buildings++; inNamed += named.junctionNear(b.ring[0], b.ring[1], 70).has_value(); inBare += none.junctionNear(b.ring[0], b.ring[1], 70).has_value();
  }
  std::printf("%s deliveries: junctions %zu with names, %zu without; of %ld buildings %ld and %ld lie within 70 m of one\n", city.c_str(), named.junctionCount(), none.junctionCount(), buildings, inNamed, inBare);
  if (inBare * 2 < inNamed) { std::printf("FAIL %s: without names deliveries have less than half the places\n", city.c_str()); return 1; }
  if (lost * 20 > ways) { std::printf("FAIL %s: without names more than one exit in twenty is lost\n", city.c_str()); return 1; }
  return 0;
}

int main(int argc, char** argv) {
  int bad = 0;
  if (argc < 2) bad = run("cite-mini");
  for (int i = 1; i < argc; i++) bad |= run(argv[i]);
  std::printf("%s nameless_test\n", bad ? "FAIL" : "ok");
  return bad;
}
