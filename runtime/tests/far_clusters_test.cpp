// far_clusters test: runtime/geo/far_clusters.hpp (render/landmarks/sf/far-clusters.ts) against golden/out/far_clusters.jsonl (golden/far_clusters.ts): the five builders' counts,
// weighted sums and full vertex streams, and the FAR_SKYLINE entries.
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/far_clusters_test.cpp -o runtime/build/far_clusters_test
//   runtime/build/far_clusters_test        (from the repo root)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "far_clusters.hpp"

using namespace geo;
namespace fc = geo::farclusters;

static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }

int main(int argc, char** argv) {
  const std::string gpath = argc > 1 ? argv[1] : "runtime/tests/golden/far_clusters.jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  const char* names[5] = {"oakland", "emeryville", "berkeley", "burlingame", "port-cranes"};
  Json data[5];
  const Json towns = Json::parse(readFile("runtime/data/cities/san-francisco/places/far-towns.json"));
  for (int i = 0; i < 5; i++) data[i] = towns[names[i]];
  std::string line;
  long checks = 0, bad = 0, models = 0, verts = 0;
  auto fail = [&](const std::string& where, const std::string& d) { bad++; if (bad <= 10) std::printf("  FAIL %s: %s\n", where.c_str(), d.c_str()); };
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const std::string kind = g["kind"].s;
    if (kind == "model") {
      const std::string nm = g["name"].s; MeshBuilder m;
      if (nm == "oaklandDowntown") fc::cluster(m, data[0], towns); else if (nm == "emeryvilleTowers") fc::cluster(m, data[1], towns); else if (nm == "berkeleyDowntown") fc::cluster(m, data[2], towns);
      else if (nm == "burlingameShore") fc::cluster(m, data[3], towns); else if (nm == "portOfOaklandCranes") fc::portOfOaklandCranes(m, data[4]);
      else { fail(nm, "unknown model"); continue; }
      models++; checks += 3; verts += (long)m.vertexCount();
      if (g["nv"].n != (double)m.vertexCount() || g["ni"].n != (double)m.indices.size()) { fail(nm, "counts " + std::to_string(m.vertexCount()) + "/" + std::to_string(m.indices.size())); continue; }
      Json sm = Json::object(); sm.set("P", wsum(m.positions)); sm.set("N", wsum(m.normals)); sm.set("U", wsum(m.uvs)); sm.set("C", wsum(m.colors)); sm.set("I", wsumI(m.indices));
      if (std::string d = jsonDiff(g["sums"], sm, 1e-9); !d.empty()) fail(nm + " sums", d);
      Json mj = Json::object(); mj.set("P", numArr(m.positions)); mj.set("N", numArr(m.normals)); mj.set("C", numArr(m.colors)); mj.set("I", idxArr(m.indices));
      if (std::string d = jsonDiff(g["mesh"], mj); !d.empty()) fail(nm + " mesh", d);
    } else if (kind == "entries") {
      const auto es = fc::farSkyline(data[0], data[1], data[2], data[3], data[4]);
      const Json& w = g["entries"];
      checks++;
      if (w.a.size() != es.size()) { fail("entries", "count"); continue; }
      for (size_t i = 0; i < es.size(); i++) {
        const Json& e = w.a[i]; checks += 8;
        if (e["name"].s != es[i].name || e["procedural"].s != es[i].procedural) fail("entries", "name " + es[i].name);
        const double want[6] = {e["lat"].n, e["lon"].n, e["ground"].n, e["heightM"].n, e["boost"].n, e["hazeMax"].n};
        const double got[6] = {es[i].lat, es[i].lon, es[i].ground, es[i].heightM, es[i].boost, es[i].hazeMax};
        for (int k = 0; k < 6; k++) if (std::fabs(want[k] - got[k]) > 1e-9) fail("entries " + es[i].name, "field " + std::to_string(k));
      }
    }
  }
  std::printf("far_clusters: %ld models, %ld vertices, %ld checks, %ld bad\n", models, verts, checks, bad);
  if (models != 5 || checks == 0) { std::printf("FAIL compared nothing\n"); return 1; }
  std::printf(bad ? "FAIL\n" : "ok\n");
  return bad ? 1 : 0;
}
