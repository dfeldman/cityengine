#pragma once
// low_walls.hpp — PORT-ONLY: the low walls and rails of bank_edge.hpp as the free bike's world needs them. Tiles are drawn on workers; each lays its pieces here, and free_world.hpp takes what is new when it is next asked.
#include <array>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>
namespace geo {
namespace lowwalls {
struct Laid { std::string tile; std::vector<std::array<double, 6>> pieces; };   // a piece: its middle line ax, az, bx, bz; its foot and its top
inline std::mutex LOCK; inline std::vector<Laid> ALL; inline std::atomic<uint32_t> COUNT{0};
inline void lay(const std::string& tile, std::vector<std::array<double, 6>> pieces) { if (pieces.empty()) return; std::lock_guard<std::mutex> g(LOCK); ALL.push_back({tile, std::move(pieces)}); COUNT = (uint32_t)ALL.size(); }
inline void clear() { std::lock_guard<std::mutex> g(LOCK); ALL.clear(); COUNT = 0; }   // another city
}  // namespace lowwalls
}  // namespace geo
