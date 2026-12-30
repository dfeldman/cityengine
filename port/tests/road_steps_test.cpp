// road_steps_test — geo/road_steps.hpp: a street with a step is laid no steeper than it must be, its ends stay, a street without one is not touched; the ride graph's edge gets what its streets get.
#include <cstdio>
#include "ride/graph.hpp"
#include "road_steps.hpp"
using namespace geo;
int main() {
  int fails = 0;
  const auto want = [&](bool ok, const char* what) { if (!ok) { fails++; std::printf("FAIL %s\n", what); } };
  const std::vector<double> at{0, 3.6, 8, 13, 40}, gentle{0, 1, 2, 3, 9};
  std::vector<double> h{-20.85, -24.26, -25.69, -26.76, -27.5}, g = gentle;   // Richardson Way's drive
  const std::vector<double> was = h;
  want(roadsteps::relay(at, h), "the step is found");
  want(h.front() == was.front() && h.back() == was.back(), "the ends stay");
  for (size_t i = 1; i < h.size(); i++) want(std::fabs(h[i] - h[i - 1]) <= 0.25 * (at[i] - at[i - 1]) + 1e-9, "no piece is steeper than LAID");
  want(!roadsteps::relay(at, g) && g == gentle, "a street without a step is left alone");
  std::vector<double> steep{0, 5};
  want(!roadsteps::relay({0, 5}, steep), "a street of one piece is left alone");
  tune::apply({{"road_steps.ON", 1.0}});
  // two streets in one ride edge: each is laid by itself
  ride::RideGraph graph;
  ride::RideEdge e;
  for (double x : {0., 10., 20.}) { e.points.push_back({x, 0}); e.heights.push_back(x / 10); }
  for (size_t i = 1; i < at.size(); i++) { e.points.push_back({20 + at[i], 0}); e.heights.push_back(2 + was[i] - was[0]); }
  e.hasHeights = true;
  e.over = {{1, false, 20}, {2, false, 40}};
  graph.edgeList.push_back(e);
  want(roadsteps::levelRide(graph) == 1, "one of the two streets is laid anew");
  const auto& q = graph.edgeList[0].heights;
  for (size_t i = 0; i < 3; i++) want(q[i] == i, "the first street stays");
  for (size_t i = 0; i < h.size(); i++) want(std::fabs(q[i + 2] - (2 + h[i] - was[0])) < 1e-9, "the second is laid as in its tile");
  std::printf("%s road_steps: %d wrong\n", fails ? "FAIL" : "ok  ", fails);
  return fails > 0;
}
