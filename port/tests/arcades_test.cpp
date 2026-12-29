// arcades test: port/geo/arcades.hpp (render/arcades.ts buildArcades + city/arcade-fronts.ts findArcades) against golden/out/arcades-<city>.jsonl (golden/arcades.ts):
// for every tile with an arcaded strip in its 3x3 neighbourhood, the found strips and walls, the build's counters, lantern lights, the mesh's weighted sums and (the first
// two tiles, or all with full=1) its vertex streams. The terrain is the golden's analytic HEIGHT.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/arcades_test.cpp -o port/build/arcades_test
//   port/build/arcades_test louvre-mini        (from the repo root; paris-centre too)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "arcades.hpp"
#include "layers.hpp"

using namespace geo;

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }
static Json pair2(double a, double b) { Json j = Json::array(); j.push(Json(a)); j.push(Json(b)); return j; }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "louvre-mini";
  loadStyles("src/city/styles.json");
  loadHandLooks(readFile("src/city/paris-looks.json"));
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const Json regions = Json::parse(readFile("src/city/regions.json"));
  if (index["origin"].type == Json::Obj) setHandOrigin({index["origin"]["lat"].n, index["origin"]["lon"].n});
  const RegionLite region = regionLite(regions, index["region"].type == Json::Str ? index["region"].s : "");
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  const double T = index["tile"].n;
  TileMap tiles;
  for (const Json& t : index["tiles"].a) {
    const std::string f = dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json";
    if (!std::ifstream(f)) continue;
    tiles[tileKeyStr(t["tx"].n, t["ty"].n)] = adaptTile(Json::parse(readFile(f)), idx);
  }
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "port/golden/out/arcades-" + city + ".jsonl";
  std::ifstream gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, tilesN = 0, bad = 0, tris = 0, lanterns = 0, piers = 0, arcs = 0;
  auto fail = [&](const std::string& tile, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", tile.c_str(), what, d.c_str()); };
  while (std::getline(gf, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    const std::string k = g["tile"].s;
    Near near;
    if (!nearOf(tiles, k, near, [&](const std::string& kk) { return tiles.count(kk) > 0; })) { fail(k, "near", "nearOf failed"); continue; }
    tilesN++;
    // findArcades
    const auto found = arcades::findArcades(near.buildings, near.edges);
    Json fj = Json::array();
    for (const auto& a : found) {
      Json o = Json::object(); o.set("id", a.id); o.set("under", a.under);
      Json fr = Json::array();
      for (const auto& f : a.fronts) {
        Json q = Json::object(); q.set("a", pair2(f.a.x, f.a.z)); q.set("b", pair2(f.b.x, f.b.z)); q.set("n", pair2(f.n.x, f.n.z));
        q.set("raise", f.raise); q.set("depth", f.depth); q.set("footAt", f.footAt); q.set("end", Json(f.end));
        fr.push(q);
      }
      o.set("fronts", fr); fj.push(o);
    }
    checks++;
    if (std::string d = jsonDiff(g["fronts"], fj); !d.empty()) fail(k, "fronts", d);
    // buildArcades
    const auto [txd, tzd] = keyTile(k);
    const arcades::Rect4 rect{txd * T, tzd * T, (txd + 1) * T, (tzd + 1) * T};
    const arcades::Result res = arcades::buildArcades(near.buildings, near.edges, HEIGHT, region, rect);
    Json st = Json::object();
    st.set("arcades", res.stats.arcades); st.set("piers", res.stats.piers); st.set("dropped", res.stats.dropped); st.set("slid", res.stats.slid);
    st.set("lanterns", res.stats.lanterns); st.set("minClear", res.stats.minClear);
    checks++;
    if (std::string d = jsonDiff(g["stats"], st); !d.empty()) fail(k, "stats", d);
    checks++;
    if (g["drew"].b != res.drew) { fail(k, "drew", "want " + std::string(g["drew"].b ? "true" : "false")); continue; }
    if (!res.drew) continue;
    arcs += res.stats.arcades; piers += res.stats.piers; lanterns += res.stats.lanterns; tris += (long)res.mesh.indices.size() / 3;
    Json lj = Json::array();
    for (const LampLight& l : res.lights) { Json q = Json::array(); q.push(Json(l.x)); q.push(Json(l.z)); q.push(Json(l.h)); q.push(Json(*l.r)); lj.push(q); }
    checks++;
    if (std::string d = jsonDiff(g["lights"], lj); !d.empty()) fail(k, "lights", d);
    Json sm = Json::object();
    sm.set("P", wsum(res.mesh.positions)); sm.set("N", wsum(res.mesh.normals)); sm.set("U", wsum(res.mesh.uvs)); sm.set("C", wsum(res.mesh.colors)); sm.set("I", wsumI(res.mesh.indices));
    checks += 3;
    if ((double)g["nv"].n != (double)res.mesh.vertexCount() || g["ni"].n != (double)res.mesh.indices.size()) fail(k, "counts", "nv/ni");
    if (std::string d = jsonDiff(g["sums"], sm, 1e-9); !d.empty()) fail(k, "sums", d);
    if (g.has("mesh")) {
      Json mj = Json::object();
      mj.set("P", numArr(res.mesh.positions)); mj.set("N", numArr(res.mesh.normals)); mj.set("U", numArr(res.mesh.uvs)); mj.set("C", numArr(res.mesh.colors)); mj.set("I", idxArr(res.mesh.indices));
      checks++;
      if (std::string d = jsonDiff(g["mesh"], mj); !d.empty()) fail(k, "mesh", d);
    }
  }
  std::printf("arcades %s: %ld tiles, %ld checks, %ld failed (%ld arcades, %ld piers, %ld lanterns, %ld triangles)\n", city.c_str(), tilesN, checks, bad, arcs, piers, lanterns, tris);
  return bad || checks == 0 ? 1 : 0;
}
