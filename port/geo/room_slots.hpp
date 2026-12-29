// room_slots.hpp — which photographed room (tools/shop-interiors, geo/shop_rooms.hpp) stands behind which window that is not a shop's.
// A window's number (buildings.hpp WINDOW_CODE) is 1..FIRST-1 for one that is curtained or dark as ever, FIRST + slot for one with a room; slots() is the list, sent to the
// shader as shopSlots: room * 4 + SIDE. A room seen by two windows side by side has two slots, its left half and its right.
// The draw (Wall) goes flat by flat: the windows of one flat show one room, or rooms of one flat; about one window in six is open to see into (SHARE_HOMES).
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "building_use.hpp"
#include "shop_rooms.hpp"
#include "tune.hpp"

namespace geo {
namespace room_slots {
inline bool ROOMS_ON = true;   // false: no pictures of rooms (a phone), no window gets a room's number; set before any tile is built
constexpr int FIRST = 48, MOST = 80;   // (FIRST + MOST = 128 at most: the number shares a float with the wall's seed)
enum Side { Mid, Left, Right, Hall };  // along the wall as its cells run
TUNE(double, OPEN_HOMES, 0.27);        // flats one can see into (about two windows of three in them then show a room: one window in six)
TUNE(double, OPEN_OFFICE, 0.30);
TUNE(double, OPEN_SCHOOL, 0.45);
TUNE(double, OPEN_PUBLIC, 0.40);       // library, museum, gym
TUNE(double, OPEN_HOTEL, 0.20);
TUNE(double, STAIRS, 0.22);            // walls of flats with the stairs' windows over one another
TUNE(double, HALLS, 0.75);             // tall glass at the foot that is a lobby, a mall ...
constexpr double HALL_CELL = 4.5;      // m: glass this tall (shaders/shop-interiors.gdshaderinc SHOP_HALL_CELL)
TUNE(double, HALL_WALL, 8.0);          // m of wall a hall needs, and a mall's or a department store's
TUNE(double, STORE_WALL, 12.0);
TUNE(double, TOWER_STOREYS, 8.0);      // San Francisco: offices from so many storeys, and hotels, have their lobby at the street whatever ground floor the style drew
TUNE(double, HOTEL_STOREYS, 5.0);
TUNE(double, FOYER_WALL, 4.5);         // m of wall such a lobby needs
TUNE(double, STORE_AREA, 900.0);       // m2 of ground: less, and what the map calls a mall is a shop in one; a theatre
TUNE(double, THEATRE_AREA, 200.0);
/** San Francisco: a building that has a hall at its foot whatever ground floor its style drew */
inline bool foyer(uint8_t use, int storeys) { using namespace building_use; return (use == Office && storeys >= TOWER_STOREYS) || (use == Hotel && storeys >= HOTEL_STOREYS) || (use == Museum && storeys >= 2); }
/** a wall whose ground storey keeps its style's own tall glass between the real shops (facade.hpp planWall): a hall is behind it */
inline bool grand(uint8_t use, double wall, const std::string& ground, bool newWorld = false, int storeys = 0) {
  using namespace building_use; if (newWorld && wall >= FOYER_WALL && foyer(use, storeys)) return true;   // (a bank's tower, a hotel, a museum has its hall at the foot, not a guessed clothes shop; the real shops keep theirs)
  using namespace building_use; return use == Mall || use == Store ? wall >= STORE_WALL : use == Theatre ? wall >= HALL_WALL : use == Office && ground == "glazed" && wall >= HALL_WALL; }
/** the use, where the building is large enough for it */
inline uint8_t fitting(uint8_t use, double area) { using namespace building_use; return ((use == Mall || use == Store) && area < STORE_AREA) || (use == Theatre && area < THEATRE_AREA) ? (uint8_t)Unknown : use; }
TUNE(double, OPEN_BAY, 0.24);          // San Francisco's bay windows

TUNE(double, OPEN_GROUND, 0.16);       // San Francisco: ground floor windows of homes with a room to be seen
TUNE(double, HALL_CELL_USE, 2.4);      // ... and enough for a theatre, a mall, a store, a hotel, a church, a museum: the map says there is one
enum Lit { Home, Work, Closed, Public };   // after dark: one flat in three; one office in two; hardly any school; most halls
struct Slot { int room = 0, side = 0, lit = Home; float code() const { return (float)(room * 16 + lit * 4 + side); } };
struct Set {
  std::vector<Slot> slots; std::array<std::vector<int>, 14> halls;   // by use
  std::vector<int> living, small, office, school, library, museum, gym, bed, stairs, kitchen, back, tower;   // the first slot of each (a pair's: Left, Right follows)
};
inline const Set& setOf(int city) {
  static const std::array<Set, 2> both = [] {
    std::array<Set, 2> o;
    for (int c = 0; c < 2; c++) {
      Set& s = o[(size_t)c];
      const auto add = [&](const char* kind, bool pair, int lit, std::vector<int>* a, std::vector<int>* b = nullptr) { const auto [f, n] = shop_interiors::roomsOf(c, kind); for (int i = 0; i < n; i++) { const int at = (int)s.slots.size(); if (at + 2 > MOST) return; if (pair) { s.slots.push_back({f + i, Left, lit}); s.slots.push_back({f + i, Right, lit}); } else s.slots.push_back({f + i, Mid, lit}); if (a) a->push_back(at); if (b) b->push_back(at); } };
      const auto hall = [&](const char* kind, std::initializer_list<int> uses) { const auto [f, n] = shop_interiors::roomsOf(c, kind); for (int i = 0; i < n; i++) { if ((int)s.slots.size() >= MOST) return; for (int u : uses) s.halls[(size_t)u].push_back((int)s.slots.size()); s.slots.push_back({f + i, Hall, Public}); } };
      using namespace building_use;
      const auto has = [&](const char* k) { return shop_interiors::roomsOf(c, k).second > 0; };   // (a phone's sheet and Paris have none of the last three)
      if (has("musehall")) hall("lobby", {Office, Hospital}); else hall("lobby", {Office, Hospital, Museum}); hall("mall", {Mall}); hall("store", {Store}); hall("theatre", {Theatre}); hall("hotel", {Hotel}); hall("church", {Church});
      add("living", true, Home, &s.living); add("desks", true, Work, &s.office); add("classroom", true, Closed, &s.school); add("library", true, Closed, &s.library); add("museum", true, Closed, &s.museum); add("gym", true, Work, &s.gym);
      add("kitchen", false, Home, &s.kitchen, &s.small); add("bedroom", false, Home, &s.bed); add("study", false, Home, &s.small); add("dining", false, Home, &s.small); add("child", false, Home, nullptr); add("stairs", false, Public, &s.stairs); add("backkitchen", false, Public, &s.back);
      hall("tower", {}); { const auto [f, n] = shop_interiors::roomsOf(c, "tower"); for (int i = 0; i < (int)s.slots.size(); i++) if (n && s.slots[(size_t)i].room >= f && s.slots[(size_t)i].room < f + n) s.tower.push_back(i); }   // (an austere office lobby: high buildings only)
      hall("mhotel", {Hotel}); hall("musehall", {Museum});   // last: too many slots drop these, not the flats
    }
    return o;
  }();
  return both[city ? 1 : 0];
}
inline uint32_t mix(uint32_t h) { h ^= h >> 16; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; return h ^ (h >> 16); }
inline double unit(uint32_t h) { return (mix(h) >> 8) / 16777216.0; }

inline void (*hallSpy)(uint8_t use, int storeys, int slot, double x, double z, double nx, double nz, double wall) = nullptr;   // (tests/rooms_sf_count.cpp: what every tall glass at the street got)
/** one wall's draw: give it every window with rooms possible, storey by storey from the left; -1: curtained or dark */
struct Wall {
  const Set* s = nullptr; bool newWorld = false; uint8_t use = 0; uint32_t seed = 0; bool stairs = false, foot = false; uint32_t house = 0; int face = -1;   // (face: which quarter it looks to; walls round a corner get two different halls)
  int stairBay = 0;
  int storey = -1, left = 0, k = 0, flat = 0, style = 0; bool open = false; double lastX = -1e9; int pending = -1;
  Wall(int city, uint8_t use_, uint32_t seed_, int bays, int storeys, uint32_t house_ = 0, int face_ = -1) : s(&setOf(city)), newWorld(city == 1), use(use_), seed(mix(seed_ * 2654435761u + 77)) {
    foot = newWorld && foyer(use, storeys); house = mix(house_ + 91); face = face_;
    stairs = use == building_use::Homes && storeys >= 3 && bays >= 4 && !s->stairs.empty() && unit(seed ^ 0x51u) < STAIRS; stairBay = 1 + (int)(unit(seed ^ 0x52u) * std::max(1, bays - 2));
  }
  static int of(const std::vector<int>& v, uint32_t h) { return v.empty() ? -1 : v[mix(h) % v.size()]; }
  int hall(double wall) const { if (wall < (use == building_use::Mall || use == building_use::Store ? STORE_WALL : foot ? 0 : HALL_WALL)) return -1; const auto& v = foot && use == building_use::Office && !s->tower.empty() ? s->tower : s->halls[use < 14 ? use : 0]; return v.empty() || (!foot && use != building_use::Mall && use != building_use::Store && use != building_use::Theatre && unit(seed ^ 0x61u) > HALLS) ? -1 : newWorld && face >= 0 ? v[(house + (uint32_t)(face & 1)) % v.size()] : of(v, seed ^ 0x62u); }
  /** is glass this tall at the foot a hall's? */
  bool tall(double h) const { using namespace building_use; return h >= HALL_CELL || (h >= HALL_CELL_USE && (foot || use == Theatre || use == Mall || use == Store || use == Hotel || use == Church || use == Museum)); }
  /** a window from x0 to x1 on this storey, the b-th of it; ground: on the ground storey; shut: too near a corner */
  int window(int st, int b, double x0, double x1, bool ground, bool shut) {
    using namespace building_use;
    if (st != storey) { storey = st; left = 0; flat = 0; lastX = -1e9; pending = -1; }
    const bool gap = x0 - lastX > 1.6; lastX = x1;   // (a pier or a stair between: another flat)
    if (use == None || use == Church || use == Theatre || use == Mall || use == Store || use == Unknown) return -1;
    if (ground && use == Homes && (!newWorld || shut || unit(mix(seed ^ 0x71u) + (uint32_t)(int)(x0 * 4) * 31u) > OPEN_GROUND)) return -1;
    if (ground && use == Homes) { const uint32_t h = mix(seed ^ (uint32_t)(int)(x0 * 4)); const int l = of(s->living, h); return unit(h ^ 3) < .6 && l >= 0 ? l + (int)(h & 1) : of(s->small, h); }   // (a parlour, a kitchen, a study)
    if (stairs && b == stairBay && !ground) { left = 0; pending = -1; return shut ? -1 : of(s->stairs, seed); }
    if (left <= 0 || gap) {   // a new flat, or a new office
      flat++; k = 0; const uint32_t h = mix(seed + (uint32_t)st * 7919u + (uint32_t)flat * 104729u);
      left = use == Homes ? 2 + (int)(unit(h ^ 1) * 2.99) : use == Hotel ? 1 : use == School ? 4 : 2 + 2 * (int)(unit(h ^ 1) * 2.99); style = (int)(h >> 3 & 0xffff); pending = -1;
      open = unit(h ^ 2) < (use == Homes ? OPEN_HOMES : use == Office ? OPEN_OFFICE : use == School ? OPEN_SCHOOL : use == Hotel || use == Hospital ? OPEN_HOTEL : OPEN_PUBLIC);
    }
    left--; const int i = k++;
    if (!open) return -1;
    if (shut) { pending = -1; return -1; }
    if (pending >= 0) { const int p = pending; pending = -1; return p; }
    const uint32_t h = (uint32_t)style * 31u + (uint32_t)i * 17u;
    const auto pair = [&](const std::vector<int>& v, uint32_t q) { const int a = of(v, q); if (a < 0) return -1; if (left > 0) { pending = a + 1; return a; } return a + (int)(mix(q) >> 20 & 1); };   // (a lone window: either half)
    switch (use) {
      case Homes: if (i == 0 && style % 3) return pair(s->living, h); if (i == 0 || style % 5 == 0) return of(s->small, h); return i == 2 || unit(h ^ 5) < .3 ? of(s->small, h) : -1;
      case Office: return pair(s->office, (uint32_t)style);
      case School: return pair(style % 7 == 0 ? s->library : style % 7 == 1 ? s->office : s->school, (uint32_t)style);
      case Library: return pair(s->library, (uint32_t)style);
      case Museum: return pair(s->museum, (uint32_t)style);
      case Gym: return pair(s->gym, (uint32_t)style);
      case Hospital: return pair(s->office, (uint32_t)style);
      case Hotel: return of(ground ? s->back : s->bed, h);   // (at the street a hotel's kitchen)
      default: return -1;
    }
  }
  /** a bay window's front, on its storey */
  int bay(int st, int b) const {
    if (use != building_use::Homes) return -1;
    const uint32_t h = mix(seed + (uint32_t)st * 7919u + (uint32_t)b * 104729u); if (unit(h) > OPEN_BAY) return -1;
    const int l = of(s->living, h ^ 9); return unit(h ^ 3) < .6 && l >= 0 ? l + (int)(h & 1) : of(s->small, h ^ 9);
  }
};
}  // namespace room_slots
}  // namespace geo
