// Whole-city ride-graph decode (paris-centre, san-francisco) against the TS: counts and checksums over every edge (golden: port/golden/ride.ts big=).
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iport/geo -Iport/geo/ride -Iport/tests port/tests/ride_big_test.cpp -o port/build/ride_big_test && port/build/ride_big_test paris-centre
#include <chrono>
#include <cstdio>
#include "compare.hpp"
#include "ride/ridebin.hpp"
using namespace geo; using namespace geo::ride;
int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "paris-centre";
  const Json w = Json::parse(readFile("port/golden/out/ride-summary-" + city + ".json"));
  const auto t0 = std::chrono::steady_clock::now();
  RideGraph g = loadRide("public/cities/" + city + "/v3");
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
  const std::string d = jsonDiff(ww, o, 1e-9);
  std::printf("ride_big %s: decode %.0f ms, %zu edges, %zu nodes: %s\n", city.c_str(), ms, g.edgeList.size(), g.nodeList.size(), d.empty() ? "PASS" : ("FAIL " + d).c_str());
  return d.empty() ? 0 : 1;
}
