// J6/J7 tile-section test: the whole `street:k` mesh (city_furniture.hpp S10/S11/S13 + city_clutter.hpp S12/S16/S17 + garden_plant.hpp) against the
// tile-section golden (golden/tiles-sections.mjs, configs only-furniture and all).
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/city_street_test.cpp -o port/build/city_street_test
//   [PREPARE=1] [GOLDEN=file] port/build/city_street_test cite-mini [fullfile.jsonl]      (repo root)
#include "tile_full.hpp"
#include "compare.hpp"
#include "prepare.hpp"
#include "tile_golden.hpp"

using namespace geo;

int main(int argc, char** argv) {
  tg::changed() = {{"street:", "furniture and planting of the port"}};
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = profile::load(".", city);
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, profile, dir);
  loadSquareBenches(Json::parse(readFile("port/data/cities/paris-centre/places/square-benches.json")));
  std::vector<Json> manifest;
  TilePreparer prep;
  const bool prepared = std::getenv("PREPARE") != nullptr;
  if (prepared) {
    loadStyles("src/city/styles.json"); loadSpecials(readFile("data/appearance/specials.json"));
    manifest = landmarkManifest("public/landmarks", city, index["region"].type == Json::Str ? index["region"].s : "");
    park::loadParkRoads(readFile("src/city/park-roads.json"));
    prep.init(manifest, index, *profile, index["tile"].n);
  }
  for (const Json& t : index["tiles"].a) {
    std::ifstream f(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json");
    if (!f) continue;
    TileData td = adaptTile(Json::parse(readFile(dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json")), idx);
    if (prepared) td = prep(td);
    c.ingest(td);
  }
  std::vector<tg::GKey> order;
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "port/golden/out/tiles-sections-" + city + ".jsonl";
  auto g = tg::loadGolden(gpath, {"all", "only-furniture"}, city, false, &order);
  // STREETS THAT DIFFER FROM THE TS ON PURPOSE (ecff3a07: garden_plant.hpp's round loose bushes for the TS's seven flat sides): their numbers stand in tests/ref beside the golden; RENEW=1 writes them anew.
  // (every other mesh is still held to the TS. TS=1: the numbers of the TS only. Compile it by its whole path: it finds tests/ref from there)
  std::string here = __FILE__; here = here.substr(0, here.rfind('/') + 1); const std::string refs = here + "ref/city-street-" + city + ".txt"; const bool renew = std::getenv("RENEW") != nullptr; int renewed = 0; std::ofstream ref; if (renew) ref.open(refs);
  if (!renew && !std::getenv("TS")) { std::ifstream f(refs); std::string cfg, tile, name; size_t nv, ni; uint32_t h[5]; while (f >> cfg >> tile >> name >> nv >> ni >> h[0] >> h[1] >> h[2] >> h[3] >> h[4]) for (tg::GRec& r : g[{tile, cfg}]) if (r.name == name) { r.nv = nv; r.ni = ni; for (int k = 0; k < 5; k++) r.h[k] = h[k]; renewed++; } }
  std::map<std::string, tg::GRec> fulls;
  if (argc > 2) for (auto& kv : tg::loadGolden(argv[2], {"all"}, city, true)) for (auto& r : kv.second) if (r.full.type == Json::Obj) fulls[r.name] = r;
  tg::Stat st, stAll;
  int shown = 0;
  const char* only = std::getenv("TILE");
  for (const tg::GKey& key : order) {
    const std::string& tile = key.first; const std::string& cfg = key.second;
    if (only && tile != only) continue;
    c.off = tg::offFor(cfg);
    FurnitureOut F;
    TileBuild T = buildTileFull(c, tile, F);
    if (renew) for (const TileMesh& m : T.meshes) for (const tg::GRec& r : g.at(key)) if (r.name == m.name && m.name.rfind("street:", 0) == 0) { const MeshHash h = hashMesh(m.b); if (h.nv != r.nv || h.hP != r.h[0] || h.hC != r.h[3]) ref << cfg << ' ' << tile << ' ' << m.name << ' ' << h.nv << ' ' << h.ni << ' ' << h.hP << ' ' << h.hN << ' ' << h.hU << ' ' << h.hC << ' ' << h.hI << '\n'; }
    tg::compareTile(tile, g.at(key), T.meshes, [](const std::string& n) { return n.rfind("street:", 0) == 0; }, cfg == "all" ? stAll : st, shown, cfg, &fulls);
  }
  tg::report("only-furniture", st);
  tg::report("all", stAll);
  if (renewed) std::printf("(%d of these meshes by the renewed numbers in %s)\n", renewed, refs.c_str());
  return st.tilesOk == st.tiles && stAll.tilesOk == stAll.tiles ? 0 : 1;
}
