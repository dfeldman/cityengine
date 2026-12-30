// child_traffic_test — somebody stands in the lane in front of a car for a minute and a half: past a grown-up a car creeps on in the end (FOOT_PATIENCE), past a child never.
//   cd <repo> && clang++ -std=c++17 -O2 -ffp-contract=off -w -Iruntime/base -Iruntime/geo -Iruntime/geo/ride -Iruntime/geo/sim -Iruntime/tests -Iruntime/engine/third_party/stb runtime/tests/child_traffic_test.cpp -lz -o runtime/build/child_traffic_test && runtime/build/child_traffic_test
#include <cstdio>
#include "city_data.hpp"
#include "tile_full.hpp"
#include "game/map_graph.hpp"
#include "sim/crowd.hpp"
#include "sim/traffic.hpp"
using namespace geo; using namespace geo::sim;
int main() {
  CityData cd; TilePrep tp; tp.install(cd, ".", "cite-mini"); cd.load(".", "cite-mini", 0, 0, 60); ride::RideGraph map = game::mapGraph(cd.tiles); std::vector<const RideEdge*> near; for (auto& e : map.edgeList) near.push_back(&e); int fails = 0, met[2] = {}, through[2] = {};
  for (int child = 0; child < 2; child++) for (int trial = 0; trial < 12; trial++) {
    Traffic traffic(map, TRAFFIC_dense, {}); std::vector<std::unique_ptr<Walker>> on; const double DT = 1 / 30.; const RideEdge* best = nullptr; int k = 0; for (auto& e : map.edgeList) if (!e.foot && e.width >= 5 && e.length > 60 && k++ % 12 == trial) { best = &e; break; } if (!best) continue; FreePose p; p.at = best->points[best->points.size() / 2]; p.on = false; bool stood = false, hit = false; uint64_t who = 0;
    for (int f = 0; f < 150 * 30; f++) { traffic.updateFree(DT, p, near, &on); if (!stood && f > 30 * 30) for (auto& v : traffic.all()) if (v->speed > 3 && !v->inBox && distance(v->at, p.at) < 60) { const RideEdge& e = map.edge(v->edgeId); const double left = v->dir > 0 ? e.length - v->s : v->s; if (left < 34) continue; auto w = std::make_unique<Walker>(); w->id = 1; w->at = {v->at.x + std::sin(v->heading) * 20, v->at.z + std::cos(v->heading) * 20}; w->small = child; w->level = v->y ? v->y : v->level; bool taken = false; for (auto& o : traffic.all()) taken = taken || (distance(o->at, w->at) < 12 && overlap(traffic.boxOfV(*o), sim::Box{w->at.x, w->at.z, 0, 1, 1})); if (taken) continue;   /* (not into a car that stands there: that is the test's fault, not the driver's) */ on.push_back(std::move(w)); stood = true; who = v->uid; met[child]++; break; }
      if (stood) for (auto& v : traffic.all()) if (distance(v->at, on[0]->at) < 12 && overlap(traffic.boxOfV(*v), sim::Box{on[0]->at.x, on[0]->at.z, 0, .22, .22})) hit = true; }
    through[child] += hit; }
  std::printf("in the lane for up to two minutes: a grown-up met %d times, driven through %d; a child met %d, driven through %d\n", met[0], through[0], met[1], through[1]); if (met[1] < 6 || through[1]) fails++, std::printf("FAIL\n"); else std::printf("children ok\n"); return fails;
}
