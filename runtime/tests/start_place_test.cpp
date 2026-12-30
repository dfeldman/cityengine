// start_place_test: index.json `start` names a MAP edge; the ride must begin on the ride edge that was joined from it, at that place
// (30 Dec 2026: it was looked for among the ride edges' own ids, and both big cities began on the middle edge of the list).
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "json.hpp"
#include "ride/ridebin.hpp"
int main() {
  const char* r = std::getenv("ENGINE_REPO"); const std::string root = r ? r : "."; int fails = 0, n = 0;
  for (const char* city : {"paris-centre", "san-francisco", "cite-mini", "sf-mini"}) {
    const std::string dir = root + "/public/cities/" + city + "/v3"; std::ifstream f(dir + "/index.json"); if (!f) continue;
    std::stringstream b; b << f.rdbuf(); const geo::Json idx = geo::Json::parse(b.str()); const geo::Json& st = idx["start"];
    const geo::ride::RideGraph g = geo::ride::loadRide(dir); const auto on = geo::ride::locateAlong(g, (geo::ride::Id)st["edgeId"].n, st["s"].n); n++;
    if (!on) { std::printf("FAIL %s: map edge %.0f is on no ride edge\n", city, st["edgeId"].n); fails++; continue; }
    const auto& e = g.edge(on->edgeId); const auto p = geo::ride::pointAt(e.points, on->s); bool has = false; for (const auto& o : e.over) has |= o.id == st["edgeId"].n;
    if (!has || on->s < 0 || on->s > e.length) { std::printf("FAIL %s: edge %.0f s %.1f\n", city, (double)on->edgeId, on->s); fails++; }
    std::printf("%s: starts at %.1f,%.1f on %s\n", city, p.x, p.z, e.name.c_str());
  }
  std::printf("start_place: %d cities, %d failed\n", n, fails); return fails || !n;
}
