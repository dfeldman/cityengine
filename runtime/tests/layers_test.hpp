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
  Json index;
  std::unique_ptr<City> c;
  TileMap tiles;
  std::set<std::string> exists;
  std::vector<std::string> order;  // index order of the tiles whose file exists
  double TILE = 200;
  Bake(const std::string& city_) : city(city_) {
    dir = "public/cities/" + city + "/v3/";
    index = Json::parse(readFile(dir + "index.json"));
    const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
    TILE = index["tile"].n;
    c.reset(new City(index, profile::load(".", city), dir));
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

// runs `layer(near, rect, tile) -> meshes` over every tile of the bake whose neighbours are known and compares it with the records of `cfg`; 0 when all agree
inline int run(int argc, char** argv, const std::string& cfg, const std::function<std::vector<TileMesh>(Bake&, const Near&, const Rect&, const std::string&)>& layer,
               const std::function<void(const std::string&, tg::Tiles&)>& extra = nullptr) {
  const std::string city = argc > 1 ? argv[1] : "cite-mini";
  Bake B(city);
  tg::Tiles g("runtime/tests/golden/layers-" + cfg + "-" + city + ".jsonl");
  tg::Stat st;
  const char* only = std::getenv("TILE");
  for (const std::string& k : B.order) {
    if (only && k != only) continue;
    Near near;
    if (!nearOf(B.tiles, k, near, [&](const std::string& kk) { return B.exists.count(kk) > 0; })) continue;
    const auto [tx, tz] = keyTile(k);
    const Rect rect{tx * B.TILE, tz * B.TILE, (tx + 1) * B.TILE, (tz + 1) * B.TILE};
    g.compare(k, cfg, layer(B, near, rect, k), [](const std::string&) { return true; }, st);
    if (extra) extra(k, g);
  }
  tg::report(cfg.c_str(), st);
  return g.close();
}

}  // namespace lt
