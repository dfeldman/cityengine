// Shared by the J10 layer tests (quays_test, bridge_structures_test, stairs_test): the city (terrain, quay walls, water via City), every tile of the bake
// adapted into a TileMap, the layer golden of golden/layers.mjs and the per-tile comparison (meshes by name, hashes, groups, materials).
#pragma once
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include "city_state.hpp"
#include "layers.hpp"
#include "tile_golden.hpp"

namespace lt {
using namespace geo;

struct Bake {
  std::string city, dir;
  Json index, regions;
  std::unique_ptr<City> c;
  TileMap tiles;
  std::set<std::string> exists;
  std::vector<std::string> order;  // index order of the tiles whose file exists
  double TILE = 200;
  Bake(const std::string& city_) : city(city_) {
    dir = "public/cities/" + city + "/v3/";
    index = Json::parse(readFile(dir + "index.json"));
    regions = Json::parse(readFile("src/city/regions.json"));
    const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
    TILE = index["tile"].n;
    c.reset(new City(index, regions, dir));
    for (const Json& t : index["tiles"].a) exists.insert(tileKeyStr(t["tx"].n, t["ty"].n));
    for (const Json& t : index["tiles"].a) {
      const std::string f = dir + jsNumberToString(t["tx"].n) + "_" + jsNumberToString(t["ty"].n) + ".json";
      std::ifstream probe(f);
      if (!probe) continue;
      const Json j = Json::parse(readFile(f));
      { TileData td = adaptTile(j, idx); c->ingest(td); }
      const std::string k = tileKeyStr(t["tx"].n, t["ty"].n);
      tiles[k] = adaptTile(j, idx);
      order.push_back(k);
    }
  }
};

// golden fx lines: tile -> raw JSON of the line
inline std::map<std::string, Json> loadFx(const std::string& path, const std::string& cfg) {
  std::map<std::string, Json> out;
  std::ifstream f(path);
  std::string line;
  while (std::getline(f, line)) {
    if (line.compare(0, 14, "{\"sec\":\"fx\",\"t") != 0) continue;
    Json j = Json::parse(line);
    if (j["cfg"].s == cfg) out[j["tile"].s] = std::move(j);
  }
  return out;
}

// runs `layer(near, rect, tile) -> meshes` over every tile of the bake and compares it with the golden's meshes for `cfg`; returns 0 when every tile matches
inline int run(int argc, char** argv, const std::string& cfg, const std::function<std::vector<TileMesh>(Bake&, const Near&, const Rect&, const std::string&)>& layer,
               const std::function<void(const std::string&, const Json*, int&)>& extra = nullptr) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  Bake B(city);
  const std::string gpath = std::getenv("GOLDEN") ? std::getenv("GOLDEN") : "port/golden/out/layers-" + cfg + "-" + city + ".jsonl";
  std::vector<tg::GKey> order;
  const auto g = tg::loadGolden(gpath, {cfg}, city, argc > 2, &order);
  const auto fx = loadFx(gpath, cfg);
  tg::Stat st;
  int shown = 0, extraBad = 0;
  std::map<std::string, std::string> onlyTile;
  const char* only = std::getenv("TILE");
  for (const std::string& k : B.order) {
    if (only && k != only) continue;
    auto f = fx.find(k);
    if (f == fx.end()) { std::printf("  no golden for tile %s\n", k.c_str()); continue; }
    Near near;
    const bool ok = nearOf(B.tiles, k, near, [&](const std::string& kk) { return B.exists.count(kk) > 0; });
    if ((*f).second["nMeshes"].n < 0 || !ok) { if ((*f).second["nMeshes"].n >= 0 || ok) { std::printf("  near mismatch %s\n", k.c_str()); st.tiles++; } continue; }
    const auto [tx, tz] = keyTile(k);
    const Rect rect{tx * B.TILE, tz * B.TILE, (tx + 1) * B.TILE, (tz + 1) * B.TILE};
    std::vector<TileMesh> got = layer(B, near, rect, k);
    auto w = g.find({k, cfg});
    static const std::vector<tg::GRec> none;
    std::map<std::string, tg::GRec> fulls;
    if (argc > 2) for (auto& kv : tg::loadGolden(argv[2], {cfg}, city, true)) for (auto& r : kv.second) if (r.full.type == Json::Obj) fulls[r.name] = r;
    tg::compareTile(k, w == g.end() ? none : w->second, got, [](const std::string&) { return true; }, st, shown, cfg, argc > 2 ? &fulls : nullptr);
    if (extra) extra(k, &f->second, extraBad);
  }
  tg::report(cfg.c_str(), st);
  if (extraBad) std::printf("  side-output mismatches: %d\n", extraBad);
  return st.tilesOk == st.tiles && !extraBad ? 0 : 1;
}

}  // namespace lt
