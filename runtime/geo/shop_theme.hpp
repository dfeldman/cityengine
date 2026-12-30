// shop_theme.hpp — a shop's own colours on its photographed room, and where that room's lamps hang: what shopfront.hpp needs to make the inside belong to the front.
//   RoomTheme t; t.wall = nearest(WALLS, r, g, b); t.seat = nearest(SEATS, ...); t.floor = 1; t.base = t.clear = true;   then themedWide(wide, t) in place of `wide` in the pane's uv.x.
// The palettes are also in shaders/shop-interiors.gdshaderinc (SHOP_WALLS ...): change both. What a room has of each: roomLook() (shop_room_look.hpp).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "shop_room_look.hpp"

namespace geo {
namespace shop_interiors {
constexpr std::array<int, 15> WALLS{0xefe2c8, 0xd8a83a, 0xc06a48, 0x9c2a22, 0x5a1a24, 0xdca8a0, 0x9fb09a, 0x24463a, 0xa8d0bc, 0xa8c8d8, 0x2f6672, 0x24365a, 0xb8b6b0, 0x34363a, 0xeceae4};    // cream, ochre, terracotta, brick red, burgundy, rose, sage, bottle green, mint, sky, petrol, navy, grey, charcoal, white
constexpr std::array<int, 7> FLOORS{0xc09464, 0x6d4429, 0xa85a3c, 0x9a9a98, 0xe0d8c8, 0x6a8a78, 0x4a5058};     // light oak, walnut, terracotta, grey, cream, green, slate (the black tiles of a chequer stay black)
constexpr std::array<int, 15> SEATS{0xb01c1c, 0x5a1418, 0xd8702a, 0xd8982a, 0xe8c030, 0x6a6a30, 0x2a5a40, 0x8ac0a8, 0x1f6a70, 0x2a5a9a, 0x1e2c50, 0xd890a0, 0xe8e4dc, 0xa87848, 0x1c1c1e};    // red, burgundy, orange, mustard, yellow, olive, green, mint, teal, blue, navy, pink, white, tan, black
/** 0: as photographed, else an entry of its palette + 1. base: the panelling goes with the seats, darker. clear: without the photographed window display, so the strip behind the glass (RoomLook::clear metres) is free */
struct RoomTheme { int wall = 0, floor = 0, seat = 0; bool base = false, clear = false; };
/** the entry (+ 1) nearest to a colour in linear light */
template <size_t N> inline int nearest(const std::array<int, N>& pal, double r, double g, double b) {
  const auto root = [](double c) { return std::cbrt(std::max(c, 0.0)); };
  const auto lin = [](int c) { const double x = c / 255.0; return x < 0.04045 ? x / 12.92 : std::pow((x + 0.055) / 1.055, 2.4); };
  int at = 0; double best = 1e9;
  for (size_t i = 0; i < N; i++) {
    const double dr = root(lin(pal[i] >> 16)) - root(r), dg = root(lin(pal[i] >> 8 & 255)) - root(g), db = root(lin(pal[i] & 255)) - root(b), d = dr * dr + dg * dg + db * db;
    if (d < best) { best = d; at = (int)i + 1; }
  }
  return at;
}
/** a pane's uv.x: how wide its shop is (m, under 32) and the colours of the room behind it */
inline double themedWide(double wide, const RoomTheme& t) { return std::min(std::max(wide, 0.5), 31.5) + 32.0 * (t.wall + 16 * t.floor + 128 * t.seat + (t.base ? 2048 : 0) + (t.clear ? 4096 : 0)); }
/** the room's lamps as this shop shows them: x along the front from the shop's middle, y into the room, z over its floor, the strongest first; as shopTold draws it (split, never narrower than KEEP, mirrored by its number;
 *  a lobby at its true size). In a building less than 6 m deep the room is squashed, and y with it */
inline std::vector<std::array<double, 3>> lampsAt(int city, int room, double wide, double rid) {
  constexpr double SPLIT = 6.6, KEEP = 4.2;   // SHOP_W_SPLIT, SHOP_W_KEEP
  std::vector<std::array<double, 3>> out; const RoomLook& q = roomLook(city, room); const double f = rid * 29.7 - std::floor(rid * 29.7) < 0.5 ? -1 : 1;
  const auto lob = roomsOf(city, "lobby"); const bool hall = room >= lob.first && room < lob.first + lob.second;
  const bool two = !hall && wide > SPLIT; const double w = std::max(two ? wide / 2 : wide, KEEP);
  for (int i = 0; i < q.lamps; i++) {
    const auto& l = q.lamp[(size_t)i]; const double x = hall ? l[0] * f : l[0] * f / 2.5 * (w / 2);
    if (two) for (const double s : {-1.0, 1.0}) out.push_back({s * (wide / 4 + x), l[1], l[2]});
    else if (std::fabs(x) < wide / 2) out.push_back({x, l[1], l[2]});
  }
  return out;
}
}  // namespace shop_interiors
}  // namespace geo
