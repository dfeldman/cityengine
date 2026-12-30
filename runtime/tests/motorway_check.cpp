// motorway_check — no tour, delivery or hands-off ride on a motorway or its slip roads. Lists what the ride graph has of them, then plans routes over it (tours, deliveries) and lets the navigator wander, from many starts.
//   tools/ml1.sh build motorway_check ; tools/ml1.sh run 'ENGINE_REPO=/scratch/ce bin/motorway_check CITY [seeds]'
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <sstream>
#include "ride/navigate.hpp"
#include "ride/ridebin.hpp"
#include "ride/route.hpp"
#include "../geo/places/tours.hpp"
#include "test_profile.hpp"
using namespace geo;
static int failed = 0;
static void check(bool ok, const char* what) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }
int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "paris-centre", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/Users/dfeldman/cityengine"; const int seeds = argc > 2 ? std::atoi(argv[2]) : 400;
  ride::RideGraph g = ride::loadRide(root + "/public/cities/" + city + "/v3"); std::map<std::string, double> kinds; double all = 0, no = 0; int edges = 0; const double lat0 = city == "paris-centre" ? 48.86 : 37.79; (void)lat0;
  for (auto& e : g.edgeList) { all += e.length; if (e.name.empty() && ((e.kind == "trunk" && e.length > 150) || (city != "paris-centre" && ride::carsOnly(e) && e.kind != "motorway"))) std::printf("  unnamed %s %.0f m at %.0f,%.0f oneway %d authored %d ridden %d raised %d bridge %d width %.1f\n", e.kind.c_str(), e.length, e.points[0].x, e.points[0].z, e.oneway, e.authored, e.ridden, e.raised, e.bridge, e.width); if (e.kind.rfind("motorway", 0) != 0 && e.kind.rfind("trunk", 0) != 0) continue; kinds[e.kind + (ride::carsOnly(e) ? " CARS ONLY " : " ") + (e.bridge ? "bridge " : "") + (e.tunnel ? "tunnel " : "") + (e.name.empty() ? "-" : e.name)] += e.length; if (ride::carsOnly(e)) no += e.length, edges++; }
  std::vector<std::pair<double, std::string>> ks; for (auto& k : kinds) ks.push_back({k.second, k.first}); std::sort(ks.rbegin(), ks.rend()); for (size_t i = 0; i < std::min<size_t>(ks.size(), 40); i++) std::printf("KIND %7.0f m %s\n", ks[i].first, ks[i].second.c_str());
  std::printf("%s: %.0f km of streets, %.1f km for cars only (%d edges)\n", city.c_str(), all / 1000, no / 1000, edges);
  if (const char* w = std::getenv("BRIDGES")) {   // a|b|c: where these bridges are, as cameras for tools/ml1-live.py: from the saddle, and from the water or street beside
    std::stringstream in(w); std::string n; while (std::getline(in, n, '|')) { const ride::RideEdge* b = nullptr; for (auto& e : g.edgeList) if ((e.bridge || e.raised) && !e.foot + (n[0] == '*') && e.name.find(n[0] == '*' ? n.substr(1) : n) != std::string::npos && (!b || e.length > b->length)) b = &e; if (!b) { std::printf("%s: none\n", n.c_str()); continue; }
      const Point p = ride::pointAlong(b->points, b->length * .45), q = ride::pointAlong(b->points, b->length * .55); double y = 0; for (double h : b->heights) y += h / b->heights.size(); const double a = std::atan2(p.x - q.x, p.z - q.z) * 180 / M_PI; std::printf("CAM %s | x=%.0f z=%.0f y=%.1f bearing=%.0f | %s %.0f m\n", n.c_str(), (p.x + q.x) / 2, (p.z + q.z) / 2, y, std::fmod(a + 360, 360), b->kind.c_str(), b->length); }
    return 0; }
  std::mt19937 r(7); const auto start = [&]() -> ride::Position { for (;;) { const auto& e = g.edgeList[r() % g.edgeList.size()]; if (!e.foot && e.length > 40 && !ride::carsOnly(e) && !e.noBike) return {e.id, e.length / 2, false}; } };
  double planned = 0, bad = 0, len = 0; int none = 0; for (int i = 0; i < seeds; i++) for (int tour = 0; tour < 2; tour++) { const auto from = start(); const auto to = start(); const Point p = ride::pointAlong(g.edge(to.edgeId).points, to.s); const auto on = ride::nearestOnGraph(g, p, tour ? ride::SkipFn(ride::tourSkips) : ride::SkipFn(ride::carsOnly)); auto R = ride::planRoute(g, from, p, on, tour ? ride::CostFn(ride::tourEdgeCost) : ride::CostFn(ride::bikeEdgeCost)); if (!R) { none++; if (none < 6) std::printf("  no way: from %.0f,%.0f to %.0f,%.0f\n", g.edge(from.edgeId).points[0].x, g.edge(from.edgeId).points[0].z, p.x, p.z); continue; } planned++; len += R->length; double b = 0; for (auto& kv : R->leave) if (ride::carsOnly(g.edge(kv.second))) b += g.edge(kv.second).length; if (b > 0) { bad++; if (bad < 8) std::printf("  route %d: %.0f m for cars only, from edge %.0f to %.0f\n", i, b, (double)from.edgeId, (double)to.edgeId); } }
  std::printf("%.0f routes, %.1f km on average, %d without a way, %.0f over streets for cars only\n", planned, len / planned / 1000, none, bad); check(bad == 0, "no route on a motorway");
  double km = 0, on = 0; int turned = 0; std::map<std::string, double> where; for (int i = 0; i < seeds; i++) { ride::Navigator n(g, start(), ride::rideExitsOf); const double before = 0; (void)before; for (double m = 0; m < 6000; m += 5) { n.advance(5, 6); if (n.next().deadEnd && n.next().ahead < 6) { n.turnAround(); turned++; } km += .005; if (ride::carsOnly(n.edge())) { on += 5; where[n.edge().kind + " " + n.edge().name] += 5; } } }
  std::printf("wandering %.0f km: %.0f m for cars only, turned round %d times\n", km, on, turned); for (auto& w : where) std::printf("  %6.0f m %s\n", w.second, w.first.c_str()); check(on == 0, "hands-off never on a motorway");
  return failed != 0;
}
