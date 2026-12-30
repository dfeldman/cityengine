// terraces test: runtime/geo/terraces.hpp (render/terraces.ts buildTerraces) against golden/out/terraces-<city>.jsonl (golden/terraces.ts): for every tile with a food POI, the number of
// terraces, the seats (the chairs somebody sits in), the vertex/index counts, the mesh's weighted sums and (the first two tiles with a terrace, or all with full=1) its vertex streams.
// The terrain is the golden's analytic HEIGHT and the ground is heightAt + 0.15 (the TS's answer when no ground mesh is there).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/terraces_test.cpp -o runtime/build/terraces_test
//   runtime/build/terraces_test cite-mini        (from the repo root; paris-centre too)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "golden.hpp"
#include "terraces.hpp"
#include "layers.hpp"

using namespace geo;

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
static double GROUND(double x, double z) { return HEIGHT(x, z) + 0.15; }
static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  TileMap tiles;
  for (const Json& t : index["tiles"].a) {
    const std::string f = dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json";
    if (!std::ifstream(f)) continue;
    tiles[tileKeyStr(t["tx"].n, t["ty"].n)] = adaptTile(Json::parse(readFile(f)), idx);
  }
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "runtime/tests/golden/terraces-" + city + ".jsonl";
  golden::Lines gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  std::string line;
  long checks = 0, tilesN = 0, bad = 0, terr = 0, seatsN = 0, tris = 0;
  auto fail = [&](const std::string& tile, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", tile.c_str(), what, d.c_str()); };
  while (gf.next(line)) {
    if (line.empty()) continue;
    const Json& g = gf.rec(line);
    const std::string k = g["tile"].s;
    Near near;
    if (!nearOf(tiles, k, near, [&](const std::string& kk) { return tiles.count(kk) > 0; })) { fail(k, "near", "nearOf failed"); continue; }
    tilesN++;
    const terraces::Result r = terraces::buildTerraces(near.buildings, near.edges, near.tile->pois, HEIGHT, GROUND, true);
    terr += r.n; seatsN += (long)r.seats.size(); tris += (long)r.mesh.indices.size() / 3;
    checks++;
    if (g["n"].n != (double)r.n) { fail(k, "n", "want " + jsNumberToString(g["n"].n) + " got " + std::to_string(r.n)); continue; }
    Json sj = Json::array();
    for (const auto& s : r.seats) { Json q = Json::array(); q.push(Json(s.x)); q.push(Json(s.y)); q.push(Json(s.z)); q.push(Json(s.yaw)); sj.push(q); }
    checks++;
    if (std::string d = jsonDiff(g["seats"], sj); !d.empty()) fail(k, "seats", d);
    checks++;
    if (g["nv"].n != (double)r.mesh.vertexCount() || g["ni"].n != (double)r.mesh.indices.size()) { fail(k, "counts", "nv/ni"); continue; }
    Json sm = Json::object();
    sm.set("P", wsum(r.mesh.positions)); sm.set("N", wsum(r.mesh.normals)); sm.set("U", wsum(r.mesh.uvs)); sm.set("C", wsum(r.mesh.colors)); sm.set("I", wsumI(r.mesh.indices));
    checks += 5;
    if (std::string d = jsonDiff(g["sums"], sm, 1e-9); !d.empty()) fail(k, "sums", d);
    if (g.has("mesh")) {
      Json mj = Json::object();
      mj.set("P", numArr(r.mesh.positions)); mj.set("N", numArr(r.mesh.normals)); mj.set("U", numArr(r.mesh.uvs)); mj.set("C", numArr(r.mesh.colors)); mj.set("I", idxArr(r.mesh.indices));
      checks++;
      if (std::string d = jsonDiff(g["mesh"], mj); !d.empty()) fail(k, "mesh", d);
    }
  }
  std::printf("terraces %s: %ld tiles, %ld checks, %ld failed (%ld terraces, %ld seats, %ld triangles)\n", city.c_str(), tilesN, checks, bad, terr, seatsN, tris);
  return bad || checks == 0 ? 1 : 0;
}
