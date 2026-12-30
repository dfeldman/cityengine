// Whole-city ride-graph decode (paris-centre, san-francisco) against the TS: counts and checksums over every edge (golden: runtime/golden/ride.ts big=).
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/geo/ride -Iruntime/tests runtime/tests/ride_big_test.cpp -o runtime/build/ride_big_test && runtime/build/ride_big_test paris-centre
#include <chrono>
#include <cstdio>
#include "compare.hpp"
#include "ride/ridebin.hpp"
using namespace geo; using namespace geo::ride;
int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "paris-centre";
  const Json w = Json::parse(readFile("runtime/tests/golden/ride-summary-" + city + ".json"));
  const auto t0 = std::chrono::steady_clock::now();
  const std::string dir = "public/cities/" + city + "/v3";
  RideGraph g = decodeRide(readBytes(dir + "/ride-bike.bin"), readBytes(dir + "/ride-bike.side.json"));   // the packed file alone: loadRide() then sets footbridges to their height (foot_low.hpp, d177c519), which puts points into some edges
  const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  double L = 0, X = 0, H = 0, O = 0, N = 0, ease = 0, lane = 0;
  for (const RideEdge& e : g.edgeList) {
    L += e.length; for (const Point& p : e.points) X += p.x + 3 * p.z; for (double h : e.heights) H += h;
    for (const OverEntry& o : e.over) O += o.id * 1e-3 + o.length; if (!e.ease.empty()) ease++; if (e.lane) lane++;
  }
  for (const Node& n : g.nodeList) N += n.edges.size() + n.at.x;
  Json o = Json::object();
  o.set("city", city); o.set("edges", (double)g.edgeList.size()); o.set("nodes", (double)g.nodeList.size()); o.set("L", L); o.set("X", X); o.set("H", H); o.set("O", O); o.set("N", N); o.set("ease", ease); o.set("lane", lane);
  Json ww = w; ww.o.erase(std::remove_if(ww.o.begin(), ww.o.end(), [](auto& kv) { return kv.first == "mtimes"; }), ww.o.end());
  std::string d = jsonDiff(ww, o, 1e-9);
  // as the game loads it: the same edges and nodes, and points only ever put IN, on the line (every decoded point still there, in order, the length the same)
  RideGraph lo = loadRide(dir); size_t more = 0, bad = lo.edgeList.size() != g.edgeList.size() || lo.nodeList.size() != g.nodeList.size();
  for (size_t i = 0; !bad && i < g.edgeList.size(); i++) { const RideEdge &a = g.edgeList[i], &b = lo.edgeList[i]; size_t k = 0; for (const Point& q : b.points) if (k < a.points.size() && q.x == a.points[k].x && q.z == a.points[k].z) k++; more += b.points.size() - a.points.size(); if (a.id != b.id || k != a.points.size() || std::fabs(a.length - b.length) > 1e-6) { bad = 1; d += " loaded edge " + std::to_string((long long)a.id) + " lost points or length"; } }
  if (bad && d.empty()) d = "loaded graph has other edges"; std::printf("  loadRide put %zu points in\n", more);
  std::printf("ride_big %s: decode %.0f ms, %zu edges, %zu nodes: %s\n", city.c_str(), ms, g.edgeList.size(), g.nodeList.size(), d.empty() ? "PASS" : ("FAIL " + d).c_str());
  return d.empty() ? 0 : 1;
}
