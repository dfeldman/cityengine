#pragma once
// low_walls.hpp — PORT-ONLY: the low walls and rails of bank_edge.hpp as the free bike's world needs them. Tiles are drawn on workers; each lays its pieces here, and free_world.hpp takes what is new when it is next asked.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
namespace geo {
/** the flat carriageways (city_retaining.hpp `flatroad:`): the only streets that write depth, and so hide what stands lower. They lie OVER above the ground the wheels are on; how much, for what is drawn on them */
namespace flatways {
struct Piece { double ax, az, bx, bz, ya, yb, half; uint32_t tile; };   // its middle line, the street's height at both ends, half its width
constexpr double CELL = 24, END_M = 3, SIDE_M = 0.6, LEVEL = 0.6;       // the ease before its ends and beside it: no jolt at 15 m/s
inline std::mutex LOCK; inline std::unordered_map<int64_t, std::vector<Piece>> CELLS; inline std::unordered_map<std::string, std::pair<uint32_t, std::vector<int64_t>>> TILES;
inline int64_t key(double x, double z) { return ((int64_t)(int32_t)std::floor(x / CELL) << 32) ^ (uint32_t)(int32_t)std::floor(z / CELL); }
inline void lay(const std::string& tile, std::vector<Piece> v) {   // (a tile built again: in place of what it laid before)
  std::lock_guard<std::mutex> g(LOCK); auto it = TILES.find(tile); if (it == TILES.end()) { if (v.empty()) return; it = TILES.emplace(tile, std::make_pair((uint32_t)TILES.size(), std::vector<int64_t>())).first; }
  const uint32_t id = it->second.first; auto& in = it->second.second; for (int64_t k : in) { auto c = CELLS.find(k); if (c == CELLS.end()) continue; auto& w = c->second; w.erase(std::remove_if(w.begin(), w.end(), [&](const Piece& p) { return p.tile == id; }), w.end()); if (w.empty()) CELLS.erase(c); } in.clear();
  for (Piece& p : v) { p.tile = id; const double pad = p.half + END_M; for (double x = std::floor((std::min(p.ax, p.bx) - pad) / CELL) * CELL; x <= std::max(p.ax, p.bx) + pad; x += CELL) for (double z = std::floor((std::min(p.az, p.bz) - pad) / CELL) * CELL; z <= std::max(p.az, p.bz) + pad; z += CELL) { const int64_t k = key(x + 1, z + 1); CELLS[k].push_back(p); in.push_back(k); } }
}
/** 0 to 1: how far onto a flat carriageway at this height */
inline double on(double x, double z, double y) {
  std::lock_guard<std::mutex> g(LOCK); const auto c = CELLS.find(key(x, z)); if (c == CELLS.end()) return 0; double best = 0;
  for (const Piece& p : c->second) { const double dx = p.bx - p.ax, dz = p.bz - p.az, L = std::hypot(dx, dz), s = ((x - p.ax) * dx + (z - p.az) * dz) / L, lat = std::fabs((x - p.ax) * dz - (z - p.az) * dx) / L, u = std::clamp(s / L, 0.0, 1.0);
    if (std::fabs(p.ya + (p.yb - p.ya) * u - y) > LEVEL) continue; const double q = std::max(0.0, 1 - std::max({0.0, -s, s - L}) / END_M) * std::max(0.0, 1 - std::max(0.0, lat - p.half) / SIDE_M); best = std::max(best, q); }
  return best * best * (3 - 2 * best);
}
inline void clear() { std::lock_guard<std::mutex> g(LOCK); CELLS.clear(); TILES.clear(); }
}  // namespace flatways
namespace lowwalls {
struct Laid { std::string tile; std::vector<std::array<double, 6>> pieces; };   // a piece: its middle line ax, az, bx, bz; its foot and its top
inline std::mutex LOCK; inline std::vector<Laid> ALL; inline std::atomic<uint32_t> COUNT{0};
inline void lay(const std::string& tile, std::vector<std::array<double, 6>> pieces) { if (pieces.empty()) return; std::lock_guard<std::mutex> g(LOCK); ALL.push_back({tile, std::move(pieces)}); COUNT = (uint32_t)ALL.size(); }
inline void clear() { std::lock_guard<std::mutex> g(LOCK); ALL.clear(); COUNT = 0; flatways::clear(); }   // another city
}  // namespace lowwalls
}  // namespace geo
