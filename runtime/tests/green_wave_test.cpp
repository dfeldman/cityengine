// The green wave (geo/sim/signals.hpp favour(), rider_favour.hpp) on one crossing: a stream of riders at every moment of the round, 4 speeds. Lights only ever go green, amber, red;
// never both streets at once; the other street always gets its turn; and how many riders find it green, with and without.
//   clang++ -std=c++17 -O2 -Ibase -Igeo -Igeo/ride -Igeo/sim tests/green_wave_test.cpp -o build/traffic/wave && build/traffic/wave          (in runtime/)
#include <cstdio>
#include "../geo/sim/signals.hpp"
using namespace geo; using namespace geo::sim;
int main() {
  RideGraph g; auto node = [&](Id id, Point at, std::vector<Id> e) { g.nodeIdx[id] = g.nodeList.size(); ride::Node n; n.id = id; n.at = at; n.edges = e; g.nodeList.push_back(n); };
  node(0, {0, 0}, {1, 2, 3, 4}); const Point far[4] = {{0, 200}, {200, 0}, {0, -200}, {-200, 0}};
  for (int i = 0; i < 4; i++) { node(10 + i, far[i], {(Id)(i + 1)}); RideEdge e; e.id = i + 1; e.a = 0; e.b = 10 + i; e.points = {{0, 0}, far[i]}; e.length = 200; e.width = 9; e.kind = "primary"; g.edgeIdx[e.id] = g.edgeList.size(); g.edgeList.push_back(e); }
  int bad = 0; long rides = 0, plain = 0, green = 0; const double dt = 0.05; double leastCross = 1e9, longestWait = 0;
  for (double v : {3.0, 5.0, 7.0, 11.0}) for (double gap : {1e9, 30.0, 12.0}) { const long r0 = rides, g0 = green, p0 = plain;   // alone; one every 30 s, every 12 s (more than the light can serve: the other street must still get its turn)
    for (int start = 0; start < (gap > 1e6 ? 41 : 1); start++) {
      Signals s(g, [](Id n) { return n == 0; }), p(g, [](Id n) { return n == 0; }); std::vector<double> left; double t = start, next = t, crossGreen = 0, waited = 0; Aspect was[2] = {s.aspect(0, 1, t), s.aspect(0, 2, t)};
      for (const double end = t + (gap > 1e6 ? 120 : 1200); t < end; t += dt) {
        if (t >= next) { left.push_back(220); next = t + gap; }
        double near = 1e9; for (double& d : left) { const double b = d; d -= v * dt; if (b > 0 && d <= 0) { rides++; green += s.aspect(0, 1, t) == Aspect::Green; plain += p.aspect(0, 1, t) == Aspect::Green; } if (d > 0) near = std::min(near, d); }
        if (near / v <= GW_SOON) s.favour(0, 3.14159, near / v, t, dt);
        const Aspect now[2] = {s.aspect(0, 1, t), s.aspect(0, 2, t)};
        for (int i = 0; i < 2; i++) if (now[i] != was[i] && !((was[i] == Aspect::Green && now[i] == Aspect::Amber) || (was[i] == Aspect::Amber && now[i] == Aspect::Red) || (was[i] == Aspect::Red && now[i] == Aspect::Green))) bad++;
        if (now[0] != Aspect::Red && now[1] != Aspect::Red) bad++;
        if (now[1] == Aspect::Green) { crossGreen += dt; waited = 0; } else { if (was[1] == Aspect::Green && t > start + 20) leastCross = std::min(leastCross, crossGreen); crossGreen = 0; waited += dt; longestWait = std::max(longestWait, waited); }
        was[0] = now[0]; was[1] = now[1];
      }
    }
    std::printf("  %4.0f km/h, %s: green for %.0f%%, without %.0f%%\n", v * 3.6, gap > 1e6 ? "alone" : gap > 20 ? "one every 30 s" : "one every 12 s", 100.0 * (green - g0) / (rides - r0), 100.0 * (plain - p0) / (rides - r0));
  }
  std::printf("%s: %ld riders, green for %.0f%% (%.0f%% without) | wrong changes %d | the other street: shortest green %.1f s, longest wait %.0f s\n", bad == 0 && leastCross >= 5 && longestWait < 90 ? "PASS" : "FAIL", rides, 100.0 * green / rides, 100.0 * plain / rides, bad, leastCross, longestWait);
  return bad != 0;
}
