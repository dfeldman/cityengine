// cemeteries test: runtime/geo/cemeteries.hpp (render/cemeteries.ts STYLES, proto(), plot(), One.layout()) against golden/out/cemeteries-<city>.jsonl (golden/cemeteries.ts):
// the 9 part meshes (counts, weighted sums, full vertex streams), then per cemetery the clearance segments, the number of parts, per-proto counts, weighted sums of every Placed
// field, the first 40 Placed and (small ones, or full=1) all of them. Tiles load lazily from public/cities/<city>/v3 (adaptTile), as worldFor's rule needs them.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/cemeteries_test.cpp -o runtime/build/cemeteries_test
//   runtime/build/cemeteries_test montmartre-mini        (from the repo root; paris-centre, san-francisco too)
#include <cstdio>
#include <fstream>
#include <map>
#include "compare.hpp"
#include "golden.hpp"
#include "cemeteries.hpp"
#include "profile/profile.hpp"
#include "layers.hpp"

using namespace geo;
namespace cm = geo::cemeteries;

static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
static Json rowOf(const cm::Placed& p) {
  Json q = Json::array();
  for (double d : {(double)p.p, p.x, p.z, p.h, p.sx, p.sy, p.sz, p.c[0], p.c[1], p.c[2]}) q.push(Json(d));
  return q;
}

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "montmartre-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  const double TILE = index["tile"].n;
  const Projection proj(LatLon{index["origin"]["lat"].n, index["origin"]["lon"].n});
  std::map<std::string, TileData> cache; std::map<std::string, bool> tried;
  auto tileAt = [&](const std::string& key) -> const TileData* {
    if (!tried[key]) {
      tried[key] = true;
      const size_t c = key.find(',');
      const std::string f = dir + key.substr(0, c) + "_" + key.substr(c + 1) + ".json";
      if (std::ifstream(f)) cache[key] = adaptTile(Json::parse(readFile(f)), idx);
    }
    auto it = cache.find(key);
    return it == cache.end() ? nullptr : &it->second;
  };
  const std::string reg = index["region"].s;
  const Json manifest = Json::parse(readFile("public/landmarks/" + reg + "-cemeteries.json"));
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/cemeteries-" + city + ".jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, bad = 0, nCem = 0, nParts = 0;
  auto fail = [&](const std::string& what, const std::string& why, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", what.c_str(), why.c_str(), d.c_str()); };
  bool first = true;
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    if (first) {
      first = false;
      for (int p = 0; p < cm::N_PROTOS; p++) {
        const MeshBuilder m = cm::proto(p);
        const Json& gp = g["protos"][(size_t)p];
        const std::string nm = std::string("proto ") + cm::protoName(p);
        checks += 3;
        if (nm == "proto chapel") { if (m.vertexCount() < gp["nv"].n || m.indices.size() % 3) fail(nm, "counts", "fewer than the old game's"); continue; }   // (pilasters, lintel and step of the port on top)
        if (gp["nv"].n != (double)m.vertexCount() || gp["ni"].n != (double)m.indices.size()) { fail(nm, "counts", "nv/ni"); continue; }
        Json sm = Json::object();
        sm.set("P", wsum(m.positions)); sm.set("N", wsum(m.normals)); sm.set("U", wsum(m.uvs)); sm.set("C", wsum(m.colors)); sm.set("I", wsumI(m.indices));
        if (std::string d = jsonDiff(gp["sums"], sm, 1e-9); !d.empty()) fail(nm, "sums", d);
        Json mj = Json::object();
        mj.set("P", numArr(m.positions)); mj.set("N", numArr(m.normals)); mj.set("U", numArr(m.uvs)); mj.set("C", numArr(m.colors)); mj.set("I", idxArr(m.indices));
        if (std::string d = jsonDiff(gp["mesh"], mj); !d.empty()) fail(nm, "mesh", d);
      }
      continue;
    }
    const size_t si = (size_t)g["idx"].n;
    // the manifest entry at idx (readSpecs drops short rings, so index the raw array)
    Json one = Json::array(); one.push(manifest[si]);
    const std::vector<cm::Spec> sp = cm::readSpecs(one);
    if (sp.empty()) { fail(g["name"].s, "spec", "ring < 4"); continue; }
    const cm::Spec& spec = sp[0];
    const cm::World world = cm::worldFor(spec, proj, TILE, tileAt);
    const cm::Layout L = cm::layout(spec, proj, world, profile::load(".", "paris-centre")->places<places::Cemeteries>());
    nCem++; nParts += (long)L.placed.size();
    const std::string nm = g["name"].s + " " + g["osm"].s;
    checks += 6;
    if (g["nways"].n != (double)world.ways.size()) { fail(nm, "nways", "want " + jsNumberToString(g["nways"].n) + " got " + std::to_string(world.ways.size())); continue; }
    if (g["nsegs"].n != (double)L.segs.size()) { fail(nm, "nsegs", "want " + jsNumberToString(g["nsegs"].n) + " got " + std::to_string(L.segs.size())); continue; }
    double segSum = 0;
    for (const auto& s : L.segs) segSum += s[0] + s[1] * 2 + s[2] * 3 + s[3] * 4 + s[4] * 5 + s[5] * 6;
    if (std::string d = jsonDiff(Json(g["segSum"].n), Json(segSum), 1e-9); !d.empty()) fail(nm, "segSum", d);
    if (g["n"].n != (double)L.placed.size()) { fail(nm, "n", "want " + jsNumberToString(g["n"].n) + " got " + std::to_string(L.placed.size())); continue; }
    Json cj = Json::array(); std::vector<double> counts(cm::N_PROTOS, 0);
    Json sums = Json::object();
    double sx = 0, sz = 0, sh = 0, ssx = 0, ssy = 0, ssz = 0, sc = 0;
    for (size_t i = 0; i < L.placed.size(); i++) {
      const cm::Placed& p = L.placed[i]; const double w = (double)((i % 97) + 1);
      counts[p.p]++;
      sx += p.x * w; sz += p.z * w; sh += p.h * w; ssx += p.sx * w; ssy += p.sy * w; ssz += p.sz * w; sc += (p.c[0] + 2 * p.c[1] + 3 * p.c[2]) * w;
    }
    for (double c : counts) cj.push(Json(c));
    sums.set("x", sx); sums.set("z", sz); sums.set("h", sh); sums.set("sx", ssx); sums.set("sy", ssy); sums.set("sz", ssz); sums.set("c", sc);
    if (std::string d = jsonDiff(g["counts"], cj); !d.empty()) fail(nm, "counts", d);
    if (std::string d = jsonDiff(g["sums"], sums, 1e-9); !d.empty()) fail(nm, "sums", d);
    Json fj = Json::array();
    for (size_t i = 0; i < L.placed.size() && i < 40; i++) fj.push(rowOf(L.placed[i]));
    if (std::string d = jsonDiff(g["first"], fj); !d.empty()) fail(nm, "first", d);
    if (g.has("all")) {
      Json aj = Json::array();
      for (const auto& p : L.placed) aj.push(rowOf(p));
      checks++;
      if (std::string d = jsonDiff(g["all"], aj); !d.empty()) fail(nm, "all", d);
    }
  }
  std::printf("cemeteries %s: %ld cemeteries, %ld checks, %ld failed (%ld parts)\n", city.c_str(), nCem, checks, bad, nParts);
  return bad || checks == 0 ? 1 : 0;
}
