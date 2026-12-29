// road signs test: port/geo/road_signs.hpp (render/road-signs.ts RoadSigns.build) against golden/out/road-signs-<city>.jsonl (golden/road-signs.ts): for every tile with its
// 3x3 neighbourhood, the build's counters, the posts [x, z, why, face], the mesh's weighted sums and (the first two tiles, or all with full=1) its vertex streams.
// Stand-ins shared with the golden: terrain = the analytic HEIGHT, a junction is lit when its id % 6 == 0 (all decided), no park. The graph is built the way the game
// builds a tile's: from the whole city in key order, as the golden's (RS_R=n: from the tile's neighbourhood only, as the game's worker does).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/road_signs_test.cpp -o port/build/road_signs_test
//   port/build/road_signs_test cite-mini        (from the repo root; sf-mini and paris-centre too)
#include <cstdio>
#include <fstream>
#include "compare.hpp"
#include "road_signs.hpp"
#include "game/map_graph.hpp"
#include "layers.hpp"

using namespace geo;

static const int GRAPH_R = std::getenv("RS_R") ? std::atoi(std::getenv("RS_R")) : -1;  // RS_R=n: the graph from the tile's (2n+1)^2 neighbourhood, as road_signs_port.cpp builds it (n=2 there; 14 of 12774 paris-centre tiles differ) instead of the golden's whole city

static double HEIGHT(double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2.0) - 1); }
static double wsum(const std::vector<double>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += a[i] * (double)((i % 97) + 1); return s; }
static double wsumI(const std::vector<uint32_t>& a) { double s = 0; for (size_t i = 0; i < a.size(); i++) s += (double)a[i] * (double)((i % 97) + 1); return s; }
static Json numArr(const std::vector<double>& v) { Json j = Json::array(); for (double d : v) j.push(Json(d)); return j; }
static Json idxArr(const std::vector<uint32_t>& v) { Json j = Json::array(); for (uint32_t d : v) j.push(Json((double)d)); return j; }

int main(int argc, char** argv) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const Json regions = Json::parse(readFile("src/city/regions.json"));
  const roadsigns::RegionSigns rs = roadsigns::regionSigns(regions, index["region"].type == Json::Str ? index["region"].s : "");
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "port/golden/out/road-signs-" + city + ".jsonl";
  std::ifstream gf(gpath);
  if (!gf) { std::printf("FAIL no golden %s\n", gpath.c_str()); return 1; }
  if (!rs.on) { std::printf("road signs %s: region has none (0 checks, ok)\n", city.c_str()); return 0; }
  const roadsigns::Catalogue cat = roadsigns::loadCatalogue(Json::parse(readFile("port/assets/roadsigns/" + rs.catalogue + ".json")));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  const double T = index["tile"].n;
  TileMap tiles;
  for (const Json& t : index["tiles"].a) {
    const std::string f = dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json";
    if (!std::ifstream(f)) continue;
    tiles[tileKeyStr(t["tx"].n, t["ty"].n)] = adaptTile(Json::parse(readFile(f)), idx);
  }
  std::unique_ptr<ride::RideGraph> global;  // the golden's graph, every tile in key order
  if (GRAPH_R < 0) { global.reset(new ride::RideGraph()); for (const auto& kv : tiles) game::addTileEdges(*global, kv.second); }
  std::string line;
  long checks = 0, tilesN = 0, bad = 0, tris = 0, nposts = 0;
  auto fail = [&](const std::string& tile, const char* what, const std::string& d) { bad++; if (bad <= 8) std::printf("  FAIL %s %s: %s\n", tile.c_str(), what, d.c_str()); };
  while (std::getline(gf, line)) {
    if (line.empty()) continue;
    const Json g = Json::parse(line);
    const std::string k = g["tile"].s;
    const auto [txd, tzd] = keyTile(k);
    const int tx = (int)txd, tz = (int)tzd;
    // the 3x3 neighbourhood (nearOf), tiles in key order for the graph (the golden adds every tile's edges in key order)
    std::vector<std::string> ks;
    std::vector<const PackedEdge*> edges; std::vector<const PackedFurniture*> furn; std::set<double> seen;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {  // (nearOf order: dz, dx)
      const std::string kk = tileKeyStr(tx + dx, tz + dz);
      auto it = tiles.find(kk);
      if (it == tiles.end()) continue;
      ks.push_back(kk);
      for (const PackedEdge& e : it->second.edges) if (seen.insert(e.id).second) edges.push_back(&e);
      for (const PackedFurniture& f : it->second.furniture) furn.push_back(&f);
    }
    // (RS_R) the graph's tiles: GRAPH_R rings round (a street is filed in every tile it crosses, and the far end of a long one has its own streets two or three tiles off)
    ks.clear();
    for (int dz = -GRAPH_R; dz <= GRAPH_R; dz++) for (int dx = -GRAPH_R; dx <= GRAPH_R; dx++) { const std::string kk = tileKeyStr(tx + dx, tz + dz); if (tiles.count(kk)) ks.push_back(kk); }
    std::sort(ks.begin(), ks.end());
    ride::RideGraph local;
    if (!global) for (const std::string& kk : ks) game::addTileEdges(local, tiles.at(kk));
    const ride::RideGraph& graph = global ? *global : local;
    sim::Signals signals(graph, [](ride::Id id) { return id % 6 == 0; });
    const roadsigns::ControlFn control = [&](ride::Id id) { return signals.control(id); };
    const roadsigns::Rect rect{tx * T, tz * T, (tx + 1) * T, (tz + 1) * T};
    const roadsigns::Result res = roadsigns::build(cat, rs.parking, tiles.at(k), edges, furn, graph, control, HEIGHT, [](double, double) { return false; }, rect);
    tilesN++;
    Json cj = Json::object(); for (const auto& kv : res.count) cj.set(kv.first, kv.second);
    checks++;
    if (std::string d = jsonDiff(g["count"], cj); !d.empty()) fail(k, "count", d);
    Json pj = Json::array();
    for (const roadsigns::Post& p : res.posts) { Json q = Json::array(); q.push(Json(p.x)); q.push(Json(p.z)); q.push(Json(p.why)); q.push(Json(p.face)); pj.push(q); }
    checks++;
    if (std::string d = jsonDiff(g["posts"], pj); !d.empty()) fail(k, "posts", d);
    nposts += (long)res.posts.size();
    checks++;
    if (g.has("nv") != !res.mesh.indices.empty()) { fail(k, "mesh", "presence"); continue; }
    if (res.mesh.indices.empty()) continue;
    tris += (long)res.mesh.indices.size() / 3;
    Json sm = Json::object();
    sm.set("P", wsum(res.mesh.positions)); sm.set("N", wsum(res.mesh.normals)); sm.set("U", wsum(res.mesh.uvs)); sm.set("C", wsum(res.mesh.colors)); sm.set("I", wsumI(res.mesh.indices));
    checks += 3;
    if (g["nv"].n != (double)res.mesh.vertexCount() || g["ni"].n != (double)res.mesh.indices.size()) fail(k, "counts", "nv/ni");
    if (std::string d = jsonDiff(g["sums"], sm, 1e-9); !d.empty()) fail(k, "sums", d);
    if (g.has("mesh")) {
      Json mj = Json::object();
      mj.set("P", numArr(res.mesh.positions)); mj.set("N", numArr(res.mesh.normals)); mj.set("U", numArr(res.mesh.uvs)); mj.set("C", numArr(res.mesh.colors)); mj.set("I", idxArr(res.mesh.indices));
      checks++;
      if (std::string d = jsonDiff(g["mesh"], mj); !d.empty()) fail(k, "mesh", d);
    }
  }
  std::printf("road signs %s: %ld tiles, %ld checks, %ld failed (%ld posts, %ld triangles)\n", city.c_str(), tilesN, checks, bad, nposts, tris);
  return bad || checks == 0 ? 1 : 0;
}
