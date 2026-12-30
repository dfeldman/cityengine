// paving.hpp — where the map has paving of its own, a square's or a yard's: asked by square_smooth.hpp for every height.
// A tile's rings are worked out once (GroundRules::paved, as the tile is read) and shared, read only, by all the terrains.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>
#include "tile.hpp"
namespace geo {

/** one tile's paved rings, filed by a grid of N x N bins */
struct PavedTile {
  static constexpr int N = 10;
  struct Ring { Flat pts; std::vector<Flat> holes; double x0, z0, x1, z1; };
  std::vector<Ring> rings; std::vector<uint16_t> bins[N * N]; double ox = 0, oz = 0, bin = 20;

  PavedTile(double tx, double tz, double tile) : ox(tx * tile), oz(tz * tile), bin(tile / N) {}
  int col(double v, double o) const { return std::clamp((int)std::floor((v - o) / bin), 0, N - 1); }
  void add(const TileArea& a) {
    if (a.ring.size() < 6 || rings.size() > 65000) return;
    Ring r{a.ring, a.holes, 1e18, 1e18, -1e18, -1e18};
    for (size_t i = 0; i + 1 < a.ring.size(); i += 2) {
      r.x0 = std::min(r.x0, a.ring[i]); r.x1 = std::max(r.x1, a.ring[i]);
      r.z0 = std::min(r.z0, a.ring[i + 1]); r.z1 = std::max(r.z1, a.ring[i + 1]);
    }
    for (int j = col(r.z0, oz); j <= col(r.z1, oz); j++) for (int i = col(r.x0, ox); i <= col(r.x1, ox); i++) bins[j * N + i].push_back((uint16_t)rings.size());
    rings.push_back(std::move(r));
  }
  static bool in(const Flat& r, double x, double z) {
    bool o = false; if (r.size() < 6) return o;
    for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2)
      if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
    return o;
  }
  bool at(double x, double z) const {
    for (const uint16_t k : bins[col(z, oz) * N + col(x, ox)]) {
      const Ring& r = rings[k]; if (x < r.x0 || x > r.x1 || z < r.z0 || z > r.z1 || !in(r.pts, x, z)) continue;
      bool hole = false; for (const Flat& h : r.holes) if (in(h, x, z)) { hole = true; break; }
      if (!hole) return true;
    }
    return false;
  }
  /** may a ring reach into this box */
  bool meets(double x0, double z0, double x1, double z1) const {
    for (const Ring& r : rings) if (r.x0 <= x1 && r.x1 >= x0 && r.z0 <= z1 && r.z1 >= z0) return true;
    return false;
  }
};

/** the paving of the tiles held */
class Paving {
 public:
  double tile = 200;
  void set(double tx, double tz, std::shared_ptr<const PavedTile> t) { if (t && !t->rings.empty()) tiles[key(tx, tz)] = std::move(t); else tiles.erase(key(tx, tz)); }
  bool drop(double tx, double tz) { return tiles.erase(key(tx, tz)) > 0; }
  void clear() { tiles.clear(); }
  bool at(double x, double z) const { const PavedTile* t = of(std::floor(x / tile), std::floor(z / tile)); return t && t->at(x, z); }
  bool meets(double x0, double z0, double x1, double z1) const {
    for (double tz = std::floor(z0 / tile); tz <= std::floor(z1 / tile); tz++) for (double tx = std::floor(x0 / tile); tx <= std::floor(x1 / tile); tx++)
      if (const PavedTile* t = of(tx, tz); t && t->meets(x0, z0, x1, z1)) return true;
    return false;
  }
 private:
  std::unordered_map<int64_t, std::shared_ptr<const PavedTile>> tiles;
  static int64_t key(double tx, double tz) { return ((int64_t)tx << 32) ^ (uint32_t)(int32_t)tz; }
  const PavedTile* of(double tx, double tz) const { const auto i = tiles.find(key(tx, tz)); return i == tiles.end() ? nullptr : i->second.get(); }
};

}  // namespace geo
