// Rides every way of a name both ways, hands off (round 6): clang++ -std=c++17 -O2 -fno-access-control -w -DENGINE_REPO="\"<repo>/cache/acidcity1-shots\"" -Iruntime/base -Iruntime/geo -Iruntime/geo/ride -Iruntime/geo/sim -Iruntime/tests tools/acid/ride-names.cpp -lz -o <out>; <out> "Spirale,Lawn Ramp"
#define main other_main
#include "free_rider_test.cpp"
#undef main
int main(int, char** argv) { std::string r = ENGINE_REPO; tune::load(r + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream t; t << f.rdbuf(); o = t.str(); return true; });
  Town c("acidcity1", 0); std::stringstream in(argv[1]); std::string w;
  while (std::getline(in, w, ',')) { int n = 0, reached = 0; double off = 0, offS = 0, ox = 0, oz = 0, lo = 1e9, hi = -1e9; const long res = c.rider->stats.rescues; int falls = 0;
    for (auto& e : c.rides.edgeList) { if (e.name != w) continue; for (int b = 0; b < 2; b++) { n++; c.nav->placeAt({e.id, b ? e.length - 1 : 1.0, b == 1}); c.frame->clearRoute(); c.stream(c.nav->at()); c.rider->place(); bool out = false; double far = 0; bool down = false;
      for (int k = 0; k < 20 * 90; k++) { c.step(); const bool t = c.loop->tumbling(); falls += t && !down; down = t; if (c.nav->edge().id != e.id) { out = true; break; } const double h = c.nav->elevation().y, d = std::fabs(c.rider->y - h); if (k > 20) { lo = std::min(lo, c.rider->y); hi = std::max(hi, c.rider->y); if (d > 1) offS += .05; if (d > off) off = d, ox = c.rider->x, oz = c.rider->z; } }
      reached += out; } }
    std::printf("%-26s %d rides, %d left at an end; heights %.1f..%.1f over the sea; off its level %.1f s, most %.1f m at %.0f,%.0f; falls %d, put back %ld\n", w.c_str(), n, reached, lo + 5.29, hi + 5.29, offS, off, ox, oz, falls, c.rider->stats.rescues - res); std::fflush(stdout); } }
