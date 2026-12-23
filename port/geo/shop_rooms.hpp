// shop_rooms.hpp -- written by tools/shop-interiors/pack.py: the rooms in public/shop-interiors/<city>.webp, by kind. Do not edit.
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace geo {
namespace shop_interiors {
constexpr int ROOM_LAYERS = 3, ROOM_COLS = 12, ROOM_PX_W = 640, ROOM_PX_H = 432, AUX_COLS = 8, AUX_PX_W = 320, AUX_PX_H = 216;   // (a phone's sheets, -m, are half of each)
struct RoomRun { const char* kind; int first, count; };
/** city 0 Paris, 1 San Francisco */
inline const std::vector<RoomRun>& roomRuns(int city) {
  static const std::vector<RoomRun> paris{{"boulangerie", 0, 4}, {"patisserie", 4, 3}, {"cafe", 7, 4}, {"coffee", 11, 1}, {"bar", 12, 2}, {"restaurant", 14, 6}, {"asian", 20, 3}, {"grocer", 23, 3}, {"supermarket", 26, 2}, {"cheese", 28, 2}, {"wine", 30, 3}, {"butcher", 33, 1}, {"fish", 34, 1}, {"florist", 35, 3}, {"books", 38, 3}, {"clothes", 41, 4}, {"shoes", 45, 2}, {"jewels", 47, 2}, {"optician", 49, 2}, {"pharmacy", 51, 3}, {"hair", 54, 3}, {"agency", 57, 3}, {"tabac", 60, 1}, {"hardware", 61, 1}, {"phone", 62, 1}, {"gallery", 63, 3}, {"laundry", 66, 1}, {"gifts", 67, 3}, {"toys", 70, 1}, {"desks", 71, 1}, {"lobby", 72, 1}, {"mall", 73, 1}, {"kitchen", 74, 1}, {"living", 75, 2}, {"bedroom", 77, 1}};
  static const std::vector<RoomRun> sf{{"coffee", 0, 4}, {"boba", 4, 1}, {"bakery", 5, 2}, {"sweets", 7, 1}, {"diner", 8, 3}, {"restaurant", 11, 2}, {"taqueria", 13, 2}, {"asian", 15, 3}, {"pizza", 18, 2}, {"bar", 20, 3}, {"corner", 23, 2}, {"grocer", 25, 2}, {"supermarket", 27, 1}, {"wine", 28, 1}, {"florist", 29, 1}, {"books", 30, 2}, {"records", 32, 1}, {"clothes", 33, 3}, {"thrift", 36, 1}, {"shoes", 37, 1}, {"jewels", 38, 1}, {"optician", 39, 1}, {"pharmacy", 40, 1}, {"hair", 41, 2}, {"agency", 43, 2}, {"hardware", 45, 1}, {"phone", 46, 1}, {"gallery", 47, 2}, {"laundry", 49, 2}, {"gifts", 51, 2}, {"desks", 53, 1}, {"lobby", 54, 1}, {"mall", 55, 1}, {"kitchen", 56, 1}, {"living", 57, 2}, {"bedroom", 59, 1}};
  return city ? sf : paris;
}
inline int roomCount(int city) { const auto& r = roomRuns(city); return r.back().first + r.back().count; }
/** first room and count of a kind; count 0: the city has none */
inline std::pair<int, int> roomsOf(int city, const std::string& kind) { for (const RoomRun& r : roomRuns(city)) if (kind == r.kind) return {r.first, r.count}; return {0, 0}; }
}  // namespace shop_interiors
}  // namespace geo
