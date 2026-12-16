// layers.hpp — the TileLayer protocol of render/city.ts:102 (J10, the layers outside City.buildSteps): `Near` (city/tiles.ts:354 nearOf) and the
// meshes a layer returns. A layer builds one tile from `Near` + the tile's rect; its meshes come back as TileMesh (tile_build.hpp), a mesh's
// children (Babylon `parent`) following it directly, as the layer golden (golden/layers.mjs) records them.
#pragma once
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "tile_build.hpp"

namespace geo {

struct Rect { double x0 = 0, z0 = 0, x1 = 0, z1 = 0; };

// city/tiles.ts:354 Near: the tile and the edges/rails/bridges of the 3x3 tiles around it (each id once, tiles in dz, dx order)
struct Near {
  std::string key;
  const TileData* tile = nullptr;
  std::vector<const PackedEdge*> edges;
  std::vector<const PackedRail*> rails;
  std::vector<const PackedBridge*> bridges;
  std::vector<const PackedBuilding*> buildings;
};

using TileMap = std::map<std::string, TileData>;

// tiles.ts:356 nearOf (every missing neighbour is just absent: `exists` defaults to () => true in the golden's MemoryTiles… a missing tile returns null there)
inline bool nearOf(const TileMap& source, const std::string& key, Near& out, const std::function<bool(const std::string&)>& exists) {
  auto it = source.find(key);
  if (it == source.end()) return false;
  const auto [txd, tzd] = keyTile(key);
  const int tx = (int)txd, tz = (int)tzd;
  out = Near();
  out.key = key; out.tile = &it->second;
  std::set<double> edges, rails, bridgeIds;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const std::string k = tileKeyStr(tx + dx, tz + dz);
    auto t = source.find(k);
    if (t == source.end()) { if (exists(k)) return false; continue; }
    for (const PackedEdge& e : t->second.edges) if (!edges.count(e.id)) { edges.insert(e.id); out.edges.push_back(&e); }
    for (const PackedRail& r : t->second.rails) if (!rails.count(r.id)) { rails.insert(r.id); out.rails.push_back(&r); }
    for (const PackedBuilding& b : t->second.buildings) out.buildings.push_back(&b);
    for (const PackedBridge& b : t->second.bridges) if (!bridgeIds.count(b.id)) { bridgeIds.insert(b.id); out.bridges.push_back(&b); }
  }
  return true;
}

}  // namespace geo
