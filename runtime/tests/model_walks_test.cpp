// geo/ride/model_walks.hpp vs runtime/golden/model-walks.ts (city/model-walks.ts + game.ts:474-487 + map/store.ts liftPackedWalks), eps 0.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/model_walks_test.cpp -o runtime/build/model_walks_test
//   runtime/build/model_walks_test bir-hakeim-mini      (also: paris-centre)
#include <cstdio>
#include <set>
#include "compare.hpp"
#include "golden.hpp"
#include "profile/profile.hpp"
#include "ride/ridebin.hpp"
#include "ride/model_walks.hpp"
#include "terrain_tweaks.hpp"

using namespace geo;
using namespace geo::ride;

static Json arr(const std::vector<double>& v) { Json a = Json::array(); for (double x : v) a.push(x); return a; }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "bir-hakeim-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  golden::Lines gf("runtime/tests/golden/model-walks-" + city + ".jsonl");
  if (!gf) { std::printf("no golden for %s\n", city.c_str()); return 2; }
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = profile::load(".", city);
  const std::vector<ModelWalkSpec>& specs = profile->ground.modelWalks;
  const Projection proj({index["origin"]["lat"].n, index["origin"]["lon"].n});
  const LevelAt levelAt = modelLevelAt(specs, proj);
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  RideGraph g = loadRide(dir.substr(0, dir.size() - 1));
  // the ride graph before the lift, for the golden's `before` check
  std::map<Id, std::vector<double>> before;
  for (const RideEdge& e : g.edgeList) if (e.foot && e.hasHeights) before[e.id] = e.heights;
  const int lifted = liftRideWalks(g, specs, proj);

  int bad = 0, probes = 0, probesOn = 0, rides = 0, tiles = 0, tileLifted = 0, tileEdges = 0;
  std::set<Id> goldRide;
  auto fail = [&](const std::string& what, const std::string& d) { if (bad++ < 6) std::printf("FAIL %s: %s\n", what.c_str(), d.c_str()); };
  std::string line;
  while (gf.next(line)) {
    const Json& w = gf.rec(line);
    const std::string k = w["k"].s;
    if (k == "meta") {
      const std::vector<ModelCircle> cs = modelWalkCircles(specs, proj);
      Json got = Json::array();
      for (const ModelCircle& c : cs) { Json o = Json::object(); o.set("x", c.x); o.set("z", c.z); o.set("r", c.r); got.push(o); }
      const std::string d = jsonDiff(w["circles"], got, 0);
      if (!d.empty()) fail("circles", d);
      if ((size_t)w["specs"].n != specs.size()) fail("specs", "count");
    } else if (k == "probe") {
      const std::optional<double> y = levelAt(w["x"].n, w["z"].n);
      probes++;
      if (y) probesOn++;
      const Json got = y ? Json(*y) : Json();
      const std::string d = jsonDiff(w["y"], got, 0);
      if (!d.empty()) fail("probe " + std::to_string(probes), d);
    } else if (k == "ride") {
      const Id id = (Id)w["id"].n;
      goldRide.insert(id);
      rides++;
      const RideEdge* e = g.findEdge(id);
      if (!e) { fail("ride", "missing edge " + std::to_string(id)); continue; }
      std::string d = jsonDiff(w["before"], arr(before[id]), 0);
      if (d.empty()) d = jsonDiff(w["heights"], arr(e->heights), 0);
      if (d.empty() && !e->onModel) d = "onModel not set";
      if (!d.empty()) fail("ride " + std::to_string(id), d);
    } else if (k == "rideTotal") {
      int on = 0;
  if (std::getenv("ROWS")) for (const RideEdge& e : g.edgeList) if (e.onModel) { Json o = Json::object(); o.set("k", std::string("ride")); o.set("id", (double)e.id); o.set("before", arr(before[e.id])); o.set("heights", arr(e.heights)); std::printf("ROW %s\n", o.dump().c_str()); }   // (a new bake numbers its edges anew: these rows take the place of the golden's)
      for (const RideEdge& e : g.edgeList) if (e.onModel) { on++; if (!goldRide.count(e.id)) fail("ride", "extra lifted edge " + std::to_string(e.id)); }
      if (on != (int)goldRide.size() || on != lifted) fail("rideTotal", "lifted " + std::to_string(lifted) + " onModel " + std::to_string(on) + " want " + std::to_string(goldRide.size()));
      if ((size_t)w["edges"].n != g.edgeList.size()) fail("rideTotal", "edge count");
    } else if (k == "tile") {
      TileData t = adaptTile(Json::parse(readFile(dir + w["file"].s)), idx);
      std::map<double, std::vector<double>> pre;
      for (const PackedEdge& e : t.edges) if (e.heights) pre[e.id] = *e.heights;
      const int n = liftPackedWalks(levelAt, t.edges);
      tiles++; tileEdges += (int)t.edges.size();
      if ((size_t)w["edges"].n != t.edges.size()) fail("tile " + w["file"].s, "edge count");
      std::vector<const PackedEdge*> got;
      for (const PackedEdge& e : t.edges) if (e.onModel) got.push_back(&e);
      const Json& want = w["changed"];
      if (want.a.size() != got.size() || (int)got.size() != n) { fail("tile " + w["file"].s, "changed " + std::to_string(got.size()) + " want " + std::to_string(want.a.size())); continue; }
      for (size_t i = 0; i < got.size(); i++) {
        tileLifted++;
        const Json& c = want.a[i];
        std::string d = got[i]->id == c["id"].n ? "" : "id";
        if (d.empty()) d = jsonDiff(c["before"], arr(pre[got[i]->id]), 0);
        if (d.empty()) d = jsonDiff(c["heights"], arr(*got[i]->heights), 0);
        if (!d.empty()) fail("tile " + w["file"].s + " edge " + std::to_string((long long)got[i]->id), d);
      }
    }
  }
  std::printf("model_walks %s: %d probes (%d on a level), %d ride edges lifted, %d tiles (%d edges, %d packed edges lifted)\n", city.c_str(), probes, probesOn, rides, tiles, tileEdges, tileLifted);
  if (!probes || !probesOn || !rides || !tiles) { std::printf("FAIL 0/0 coverage\n"); return 1; }
  std::printf("%s (%d mismatches)\n", bad ? "FAIL" : "PASS", bad);
  return bad ? 1 : 0;
}
