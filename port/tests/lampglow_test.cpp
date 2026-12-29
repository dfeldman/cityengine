// render/lamp-glow.ts (geo/lamp_glow.hpp) + the lamp lights city.ts collects (LAMP_SINK, placeModel, the cobra heads of city_clutter.hpp) against golden/out/lampglow-<city>.jsonl:
// per tile at night (furniture section) the `street:k` and `lampglow:k` meshes (every stream hashed, eps 0), by day no glow mesh at all; plus lampGlowMesh on synthetic lights
// (explicit radius, warm, clamps, a 5000-lamp mesh) and its day/none behaviour.   node port/golden/lampglow.mjs city=<c>  (port/golden/lampglow.mjs: plain :5200 server)
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iport/base -Iport/geo -Iport/tests port/tests/lampglow_test.cpp -o port/build/lampglow_test && port/build/lampglow_test cite-mini
#include "tile_full.hpp"
#include "compare.hpp"
#include "prepare.hpp"
#include "tile_golden.hpp"
#include "ts_ground.hpp"

using namespace geo;


using namespace geo;

static uint32_t hexv(const std::string& s) { return (uint32_t)std::strtoul(s.c_str(), nullptr, 16); }

int main(int argc, char** argv) { tsGround();
  tg::changed() = {{"street:", "furniture and planting of the port"}};
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  const std::string dir = "public/cities/" + city + "/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const ProfilePtr profile = profile::load(".", city);
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  City c(index, profile, dir);
  loadSquareBenches(Json::parse(readFile("port/data/cities/paris-centre/places/square-benches.json")));
  for (const Json& t : index["tiles"].a) {
    const std::string f = dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json";
    if (!std::ifstream(f)) continue;
    TileData td = adaptTile(Json::parse(readFile(f)), idx);
    c.ingest(td);
  }
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "port/golden/out/lampglow-" + city + ".jsonl";
  std::vector<tg::GKey> order;
  const auto g = tg::loadGolden(gpath, {"night", "day"}, city, false, &order);
  std::vector<Json> synth;
  { std::ifstream f(gpath); std::string line; while (std::getline(f, line)) if (line.compare(0, 18, "{\"sec\":\"synth\",\"se") == 0) synth.push_back(Json::parse(line)); }
  if (g.empty()) { std::printf("no golden %s\n", gpath.c_str()); return 2; }
  tg::Stat stN, stD;
  int shown = 0, glowTiles = 0, glowLamps = 0;
  const char* only = std::getenv("TILE");
  for (const tg::GKey& key : order) {
    const std::string& tile = key.first; const std::string& cfg = key.second;
    if (only && tile != only) continue;
    c.off = tg::offFor("only-furniture");
    LAMP_NIGHT = cfg == "night" ? 1 : 0;  // facade-material setTimeOfDay('night') -> NIGHT = 1
    FurnitureOut F;
    TileBuild T = buildTileFull(c, tile, F);
    for (const TileMesh& m : T.meshes) if (cfg == "night" && m.name.rfind("lampglow:", 0) == 0) { glowTiles++; glowLamps += (int)(m.b.positions.size() / 3 / (1 + 2 * lampglow::POOL_SIDES + 4)); }
    tg::compareTile(tile, g.at(key), T.meshes, [](const std::string& n) { return n.rfind("street:", 0) == 0 || n.rfind("lampglow:", 0) == 0; }, cfg == "night" ? stN : stD, shown, cfg, nullptr);
  }
  LAMP_NIGHT = 0;
  tg::report("night", stN);
  tg::report("day", stD);
  std::printf("glow meshes %d  lamps %d\n", glowTiles, glowLamps);
  // synthetic lamps
  const auto H = [](double x, double z) { return 0.03 * x - 0.02 * z + 1.5 + 0.4 * jsSin(x * 0.7) * jsCos(z * 0.5); };
  auto lightsOf = [](const std::string& name) {
    std::vector<LampLight> L;
    if (name == "basic") L = {{10, -20, 4.3, std::nullopt, std::nullopt}, {-3.25, 7.5, 9.5, 6.5, std::nullopt}, {1e3 + 0.123, -2e3, 3, std::nullopt, 0.5}, {0, 0, 12.5, 11.0, 1.0}, {5, 5, 1, std::nullopt, 0.0}, {6, 6, 20, std::nullopt, std::nullopt}};
    else if (name == "big") for (int i = 0; i < 5000; i++) {
      LampLight l; l.x = (double)((i * 37) % 997) - 400.5; l.z = (double)((i * 91) % 883) - 300.25; l.h = 3 + (i % 11) * 0.9;
      if (i % 7 == 0) l.r = 4 + (i % 5);
      if (i % 3 == 0) l.warm = (double)(i % 10) / 10;
      L.push_back(l);
    }
    return L;
  };
  int synOk = 0, synBad = 0;
  for (const Json& r : synth) {
    const std::string name = r["set"].s;
    bool ok;
    if (name == "day") { LAMP_NIGHT = 0; ok = lampGlowMesh(lightsOf("basic"), H).indices.empty() == (r["null"].type == Json::Bool ? r["null"].b : true); }
    else {
      LAMP_NIGHT = 1;
      const MeshBuilder m = lampGlowMesh(lightsOf(name), H);
      if (r.has("null") && r["null"].b) ok = m.indices.empty();
      else {
        const MeshHash h = hashMesh(m);
        ok = h.nv == (size_t)r["nv"].n && h.ni == (size_t)r["ni"].n && h.hP == hexv(r["hP"].s) && h.hN == hexv(r["hN"].s) && h.hU == hexv(r["hU"].s) && h.hC == hexv(r["hC"].s) && h.hI == hexv(r["hI"].s);
        if (!ok) std::printf("  SYNTH %s: nv %zu/%.0f ni %zu/%.0f P%d N%d U%d C%d I%d\n", name.c_str(), h.nv, r["nv"].n, h.ni, r["ni"].n, h.hP == hexv(r["hP"].s), h.hN == hexv(r["hN"].s), h.hU == hexv(r["hU"].s), h.hC == hexv(r["hC"].s), h.hI == hexv(r["hI"].s));
      }
    }
    (ok ? synOk : synBad)++;
  }
  LAMP_NIGHT = 0;
  std::printf("synthetic %d/%d\n", synOk, synOk + synBad);
  const bool ok = stN.tilesOk == stN.tiles && stD.tilesOk == stD.tiles && synBad == 0 && glowTiles > 0;
  return ok ? 0 : 1;
}
