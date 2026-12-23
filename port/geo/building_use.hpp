// building_use.hpp — what a building is used for: assets/poi/<city>-use.bin, written by tools/building-use.py from the map's tags (a school's grounds, a hotel, flats).
// room_slots.hpp picks the rooms behind its windows by it. No file, or a building the map says nothing of: guess() goes by the style it is drawn in.
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>

namespace geo {
namespace building_use {
enum Use : uint8_t { Unknown, Homes, Office, School, Library, Theatre, Hotel, Museum, Church, Mall, Store, Gym, Hospital, None };   // tools/building-use.py USES
struct Table {
  std::unordered_map<uint64_t, uint8_t> of;
  bool parse(const std::string& d) {
    of.clear(); uint32_t n = 0; if (d.size() < 8 || d.compare(0, 4, "USE1") != 0) return false;
    std::memcpy(&n, d.data() + 4, 4); if (d.size() != 8 + (size_t)n * 9) return false;
    of.reserve(n); for (uint32_t i = 0; i < n; i++) { uint64_t id; std::memcpy(&id, d.data() + 8 + (size_t)i * 9, 8); const uint8_t u = (uint8_t)d[16 + (size_t)i * 9]; if (u <= None) of[id] = u; }
    return true;
  }
  uint8_t at(double id) const { const auto it = of.find((uint64_t)(id < 0 ? -id : id)); return it == of.end() ? (uint8_t)Unknown : it->second; }
};
inline uint8_t guess(const std::string& style, bool tinted, bool institution) {
  if (style == "skyscraper" || style == "chicago" || style == "opera" || style == "operaGlass" || style == "brutalist") return Office;
  if (style == "bauhaus") return tinted ? Office : Homes;
  if (institution || style == "wharf" || style == "storefront") return None;
  return Homes;
}
}  // namespace building_use
}  // namespace geo
