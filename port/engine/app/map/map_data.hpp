#pragma once
// map_data.hpp — what the map knows of a city, read from the v3 bake on the map's worker thread. Base (streets, water, parks, names) is immutable once published.
#include <cstdint>
#include <list>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#include "projection.hpp"
#include "map_search.hpp"
namespace app::map {
// road classes, big first
enum Cls : uint8_t { MOTORWAY, PRIMARY, SECONDARY, TERTIARY, RESIDENTIAL, PEDESTRIAN, SERVICE, CYCLEWAY, FOOTWAY, NCLS };
enum : uint8_t { L_BRIDGE = 1, L_TUNNEL = 2 };
struct Line { uint32_t first; uint16_t n; uint8_t cls, flags; int32_t name; float x0, z0, x1, z1; };
struct Grid {   // cell -> line indices
  static constexpr float CELL = 500;
  std::unordered_map<uint32_t, std::vector<uint32_t>> cells;
  static uint32_t key(int cx, int cz) { return (uint32_t)(cx + 32768) << 16 | (uint32_t)(cz + 32768); }
  void add(uint32_t i, float x0, float z0, float x1, float z1);
  void find(float x0, float z0, float x1, float z1, std::vector<uint32_t>& out) const;   // sorted, unique
};
struct Area { uint8_t kind; std::vector<float> ring; std::vector<uint16_t> holeAt; std::vector<uint32_t> tri; float x0, z0, x1, z1; };
enum AreaKind : uint8_t { A_WATER, A_PARK, A_GRASS, A_WOOD, A_SAND, A_PITCH, A_PAVED, A_LOT, A_DIRT, A_BUILDING, A_DECK };
struct Chain { int32_t name; uint8_t cls; std::vector<float> pts; float len, x0, z0, x1, z1; };   // same-named edges joined, for labels along them
struct Base {
  std::string city, region, dir; geo::LatLon origin;
  std::vector<float> pts; std::vector<Line> lines; Grid grid[3];   // grids: major (..secondary), middle (tertiary, residential, cycleway), the rest
  std::vector<std::string> names; std::vector<Chain> chains;
  std::vector<Area> water, greens;   // greens: the far view's parks (zones + a short hand list), until tiles give the real ones
  std::vector<float> river; std::string riverName;
  std::set<std::pair<int, int>> tiles; double tileSize = 200, zFloor = 0;
  float x0 = 0, z0 = 0, x1 = 0, z1 = 0;   // street extent
  float bx0 = -1e7f, bz0 = -1e7f, bx1 = 1e7f, bz1 = 1e7f;   // the baked box: nothing is known beyond it
  size_t bytes() const;
};
struct Tile { std::vector<Area> areas; std::vector<std::vector<float>> rails, bikeLanes; size_t bytes = 0; };
/** tiles under the view, loaded one at a time, the oldest dropped past `LIMIT` */
struct TileCache {
  static constexpr size_t LIMIT = 28u << 20;
  struct E { std::unique_ptr<Tile> t; std::list<uint64_t>::iterator at; };
  std::unordered_map<uint64_t, E> map; std::list<uint64_t> lru; size_t bytes = 0;
  static uint64_t key(int x, int z) { return (uint64_t)(uint32_t)x << 32 | (uint32_t)z; }
  const Tile* get(int x, int z);
  void load(const Base& b, int x, int z);
  void trim(); void clear() { map.clear(); lru.clear(); bytes = 0; }
};
bool readOrigin(const std::string& root, const std::string& city, geo::LatLon& o);
std::shared_ptr<Base> loadBase(const std::string& root, const std::string& city, std::vector<Place>& places);
void loadLandmarks(const std::string& root, const Base& b, std::vector<Place>& places);   // the manifests: many small files, so after the map is up
void triangulate(Area& a);
}
