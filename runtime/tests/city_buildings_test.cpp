// city_buildings_test: runs geo::buildingsStep (runtime/geo/city_buildings.hpp, the building call site of render/city.ts) over every tile of a bake and
// compares the arguments it hands buildBuilding with the recorder log's `render/buildings.ts:buildBuilding` records (city-exact calls from the
// running game), matched by seed (= building id) and ring: ring, baseY, plan (after grading), roofSpec, roofscape, holes, each wall's StreetFacing
// (the recorded streetOf hook calls), each wall's arches (the anon hook calls) and whether arches were passed at all.
// Exactness is limited by City state the port rebuilds rather than replays (see the TODOs in city_data.hpp / city_buildings.hpp): the game's
// terrain/grade at the time of the call (tiles streamed in over time), the 3x3 edges (no coverEdges/decksNear), landmark claims.
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/city_buildings_test.cpp -o runtime/build/city_buildings_test
//   runtime/build/city_buildings_test [runtime/golden/out/rec-cite-mini.jsonl] [cite-mini]
#include <cstdio>
#include <map>
#include "callsite_conv.hpp"
#include "city_buildings.hpp"
#include "prepare.hpp"

using namespace geo;

struct Tally { int n = 0, f = 0; double maxAbs = 0; };
static bool lenient = false;  // pass 2: a restyled building's palette and roof colour (a manifest entry's paint) are not compared
static std::map<double, std::string> restyleTo;

static Json ringJson(const Ring& r) { Json a = Json::array(); for (const P2& p : r) { Json o = Json::object(); o.set("x", p.x); o.set("z", p.z); a.push(o); } return a; }
static Json v3Json(const V3& c) { Json a = Json::array(); for (double x : c) a.push(Json(x)); return a; }

int main(int argc, char** argv) {
  const std::string file = argc > 1 ? argv[1] : "runtime/golden/out/rec-cite-mini.jsonl";
  const std::string cityId = argc > 2 ? argv[2] : "cite-mini";
  loadStyles("runtime/data/buildings/styles.json");
  loadHandLooks(*profile::load(".", "paris-centre"));
  loadSpecials(readFile("data/appearance/specials.json"));
  for (const Json& r : recLoad(file, "city/hand-looks.ts:setHandOrigin")) setHandOrigin({recNum(r["args"][(size_t)0]["lat"]), recNum(r["args"][(size_t)0]["lon"])});

  // render/prepare.ts tilePreparer, as game.ts:465 builds it: the city's manifest (else its region's), the park rules, the photographed road fixes
  const Json idxJ = Json::parse(readFile("public/cities/" + cityId + "/v3/index.json"));
  const ProfilePtr profile = profile::load(".", cityId);
  const std::vector<Json> manifest = landmarkManifest("public/landmarks", cityId, idxJ["region"].type == Json::Str ? idxJ["region"].s : "");
  park::loadParkRoads(readFile("runtime/data/roads/park-roads.json"));
  TilePreparer prep; prep.init(manifest, idxJ, *profile, idxJ["tile"].n);
  std::printf("manifest: %zu entries\n", manifest.size());
  CityData city;
  if (!std::getenv("NOPREPARE")) city.prepare = [&](const TileData& t) { return prep(t); };
  city.load(".", cityId, 0, 0, 60);
  BuildingsEnv env; env.city = &city;
  long nb = 0;
  for (auto& kv : city.buildingsIn) nb += (long)kv.second.size();
  std::printf("loaded %s: %zu tiles, %ld buildings, region %s\n", cityId.c_str(), city.tiles.size(), nb, city.profile->id.c_str());

  // the recorded calls, by seed
  std::vector<Json> recs;
  recEach(file, {"render/buildings.ts:buildBuilding"}, [&](const std::string&, const Json& r) { recs.push_back(r); });
  std::vector<char> done(recs.size(), 0);

  const char* cats[] = {"ring", "baseY", "plan", "roofSpec", "roofscape", "holes", "streetOf", "arches", "archesPassed"};
  std::map<std::string, Tally> tally;
  int matched = 0, differing = 0;
  std::vector<std::string> firstDiffs;
  std::map<std::string, int> shown;

  auto observe = [&](const BuildingCall& c) {
    const double seed = c.b.id;
    const Json ringJ = ringJson(c.ring);
    for (size_t ri = 0; ri < recs.size(); ri++) {
      if (done[ri]) continue;
      const Json& rec = recs[ri];
      const Json& a = rec["args"];
      if (a[(size_t)4].num() != seed) continue;
      if (!jsonDiff(a[(size_t)1], ringJ, 0).empty()) continue;  // (same id, another ring: another call)
      done[ri] = 1;
      std::map<std::string, std::string> diff;
      // ring matched by the search above
      {  // baseY
        const double want = recNum(a[(size_t)5]);
        Tally& t = tally["baseY"]; t.maxAbs = std::max(t.maxAbs, std::fabs(want - c.baseY));
        if (want != c.baseY) diff["baseY"] = "want " + jsNumberToString(want) + " got " + jsNumberToString(c.baseY);
      }
      {  // plan after grading
        Json want = recStrip(a[(size_t)2]), got = toJson(c.plan);
        if (lenient && restyleTo.count(seed)) { Json w2 = Json::object(), g2 = Json::object(); for (auto& kv : want.o) if (kv.first != "palette") w2.set(kv.first, kv.second); for (auto& kv : got.o) if (kv.first != "palette") g2.set(kv.first, kv.second); want = w2; got = g2; }
        std::string d = jsonDiff(want, got, 0);
        if (!d.empty()) diff["plan"] = d;
      }
      {  // roofSpec
        Json o = Json::object();
        const RoofIn& r = *c.roofSpec;
        if (r.shape) o.set("shape", Json(*r.shape));
        if (r.height) o.set("height", Json(*r.height));
        if (r.direction) o.set("direction", Json(*r.direction));
        if (r.colour) o.set("colour", v3Json(*r.colour));
        if (r.walled) o.set("walled", Json(*r.walled));
        Json want = recStrip(a[(size_t)6]);
        if (lenient && restyleTo.count(seed)) { Json w2 = Json::object(), g2 = Json::object(); for (auto& kv : want.o) if (kv.first != "colour") w2.set(kv.first, kv.second); for (auto& kv : o.o) if (kv.first != "colour") g2.set(kv.first, kv.second); want = w2; o = g2; }
        std::string d = jsonDiff(want, o, 0);
        if (!d.empty()) diff["roofSpec"] = d;
      }
      {  // roofscape (missing key = false / undefined)
        const Json& j = a[(size_t)7];
        std::string d;
        if (j.type != Json::Obj || recUndef(j)) d = "recorded undefined";
        else {
          if (optBool(j, "chimneys").value_or(false) != c.roofscape.chimneys) d += " chimneys";
          if (optBool(j, "dormers").value_or(false) != c.roofscape.dormers) d += " dormers";
          if (optBool(j, "waterTanks").value_or(false) != c.roofscape.waterTanks) d += " waterTanks";
          if (optStr(j, "pots") != c.roofscape.pots) d += " pots";
        }
        if (!d.empty()) diff["roofscape"] = d;
      }
      {  // holes
        Json hs = Json::array(); for (const Ring& h : c.holes) hs.push(ringJson(h));
        std::string d = jsonDiff(a[(size_t)9], hs, 0);
        if (!d.empty()) diff["holes"] = d;
      }
      {  // streetOf, each recorded call
        std::string d;
        for (auto [ha, hr] : recHooks(rec, "render/buildings.ts:buildBuilding#8:streetOf")) {
          const int i = (int)(*ha)[(size_t)0].num();
          const std::optional<StreetFacing> got = c.streetOf(i);
          const bool wantNone = !(hr->type == Json::Obj && !recUndef(*hr));
          if (wantNone != !got) { d = "wall " + std::to_string(i) + ": " + (wantNone ? "want none, got a street" : "want a street, got none"); break; }
          if (wantNone) continue;
          const Json& w = *hr;
          auto cmp = [&](const char* f, const std::optional<double>& g, double tol = 0) {
            const Json& x = w[f];
            const bool wn = x.type != Json::Num;
            if (wn != !g || (!wn && !(std::fabs(x.n - *g) <= tol))) d = "wall " + std::to_string(i) + "." + f + ": want " + (wn ? std::string("none") : jsNumberToString(x.n)) + " got " + (g ? jsNumberToString(*g) : std::string("none"));
          };
          // rise: 5 cm, the record knows no smoothed squares (square_smooth.hpp), which all three terrains share since 29 Dec 2026 (most seen: 2.6 cm)
          cmp("rate", got->rate); cmp("rise", got->rise, .05); cmp("pavement", got->pavement);
          if (w["main"].b != got->main) d = "wall " + std::to_string(i) + ".main";
          if ((w["alley"].type == Json::Bool && w["alley"].b) != got->alley) d = "wall " + std::to_string(i) + ".alley";
          if (!d.empty()) break;
        }
        if (!d.empty()) diff["streetOf"] = d;
      }
      {  // arches
        const bool wantFn = !recUndef(a[(size_t)10]);
        if (wantFn != (bool)c.arches) diff["archesPassed"] = wantFn ? "want a function, got undefined" : "want undefined, got a function";
        std::string d;
        if (c.arches) for (auto [ha, hr] : recHooks(rec, "render/buildings.ts:buildBuilding#10:anon")) {
          const int i = (int)(*ha)[(size_t)0].num();
          const std::vector<Arch> got = c.arches(i);
          if (hr->a.size() != got.size()) { d = "wall " + std::to_string(i) + ": " + std::to_string(hr->a.size()) + " arches wanted, " + std::to_string(got.size()) + " got"; break; }
          for (size_t q = 0; q < got.size(); q++) if ((*hr)[q]["t"].num() != got[q].t || (*hr)[q]["half"].num() != got[q].half || (*hr)[q]["top"].num() != got[q].top) { d = "wall " + std::to_string(i) + " arch " + std::to_string(q); break; }
          if (!d.empty()) break;
        }
        if (!d.empty()) diff["arches"] = d;
      }
      for (const char* cname : cats) { tally[cname].n++; if (diff.count(cname)) tally[cname].f++; }
      if (diff.empty()) matched++;
      else {
        differing++;
        for (auto& kv : diff) if (shown[kv.first]++ < 3) std::printf("seed %.0f (record n=%d) %s: %s\n", seed, (int)rec["n"].num(), kv.first.c_str(), kv.second.c_str());
      }
    }
  };

  auto run = [&](const char* title) {
    std::fill(done.begin(), done.end(), 0);
    tally.clear(); shown.clear(); matched = 0; differing = 0;
    std::map<std::string, MeshBuilder> byStyle;
    for (auto& kv : city.buildingsIn) { byStyle.clear(); buildingsStep(env, kv.first, byStyle, observe); }
    int missing = 0;
    for (size_t ri = 0; ri < recs.size(); ri++) if (!done[ri]) { missing++; if (missing <= 5) std::printf("record n=%d seed %.0f: no call with that id and ring\n", (int)recs[ri]["n"].num(), recs[ri]["args"][(size_t)4].num()); }
    std::printf("%s\n", title);
    for (const char* cname : cats) { const Tally& t = tally[cname]; std::printf("  %-13s %d compared, %d differ%s\n", cname, t.n, t.f, std::string(cname) == "baseY" ? (" (max |diff| " + jsNumberToString(t.maxAbs) + " m)").c_str() : ""); }
    std::printf("city_buildings: %zu records: %d matched, %d differing, %d without a call here\n", recs.size(), matched, differing, missing);
    return (differing || missing) ? 1 : 0;
  };
  int rc = run("pass 1: tiles as render/prepare.ts tilePreparer gives them (NOPREPARE=1: as adaptTile gives them)");
  // pass 2: patch what tilePreparer would have changed on the buildings whose plan style differs (restyle by landmark kind / manifest entry:
  // style = the record's, roofColour = the new style's first palette roof), and run again, to see the rest of the call site is exact
  for (size_t ri = 0; ri < recs.size(); ri++) {
    const Json& a = recs[ri]["args"];
    for (auto& kv : city.buildingsIn) for (PackedBuilding& b : kv.second) if (b.id == a[(size_t)4].num() && a[(size_t)2]["style"].s != b.style) {
      const std::string ps = a[(size_t)2]["style"].s;
      b.style = ps;
      const std::string h = style(ps).palettes[0].roof;
      b.roofColour = {std::stoi(h.substr(1, 2), nullptr, 16) / 255.0, std::stoi(h.substr(3, 2), nullptr, 16) / 255.0, std::stoi(h.substr(5, 2), nullptr, 16) / 255.0};
      restyleTo[b.id] = ps;
    }
  }
  if (!restyleTo.empty()) { std::printf("\n"); lenient = true; rc |= run(("pass 2: " + std::to_string(restyleTo.size()) + " buildings restyled from the record (style set; their palette and roof colour, a manifest entry's paint, not compared)").c_str()); }
  return rc;
}
