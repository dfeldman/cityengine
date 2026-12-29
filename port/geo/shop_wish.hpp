// shop_wish.hpp — the real shops on one building's walls, as the wall's plan needs them (facade.hpp planWall `role.wish`): who stands where, how wide a front
// it plausibly has, and what the bays nobody is known at become. Worked out by poi_fronts.hpp from the places (pois.hpp); no plan has one without them. Pure logic.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include "words/words.hpp"
#include "tune.hpp"

namespace geo {
namespace shop_wish {

TUNE(double, VACANT_MAIN, 0.06);   // share of the fronts nobody was found at that stay shop windows (the survey's published file leaves empty shops out), on a main street
TUNE(double, VACANT_SIDE, 0.02);
TUNE(double, VACANT_W, 6.5);       // m: such a front takes bays up to this
TUNE(double, REACH_BAYS, 2.6);     // a place takes a bay at most so many bays from where it stands
TUNE(double, OFF_WALL, 2.6);       // m: a wall this far off the building's line still has its shops (a set-back ground floor)

struct Shop { double x = 0, z = 0, nx = 0, nz = 0, width = 5.5; const void* who = nullptr; std::string trade, kind; int room = -1; bool shut = false; uint8_t look = 0; };  // look: Span; x, z: on the wall; n: the wall's outward normal; who: the pois::Poi
/** one building: its shops, the surest first; only: the survey has been here, so a bay no shop has is not one */
struct Front { std::vector<Shop> shops; bool only = false, paris = false; std::shared_ptr<const words::Words> words = words::none(); uint32_t seed = 0; };

/** one wall of it */
struct WallWish {
  struct At { double t = 0, width = 0; const void* who = nullptr; const Shop* shop = nullptr; };
  std::vector<At> shops; bool only = false, main = false, paris = false; std::shared_ptr<const words::Words> words = words::none(); uint32_t seed = 0;
};
/** a shop's sign on its fascia: a flat thing d deep (0: letters alone on what is behind), its middle (t, y) along the wall and over the building's foot, half sizes */
struct Sign {
  enum Shape { None, Painted, Board, Round, Arch, Notch, Oval, Raised, Enamel, Glass, Lit, Brass, Neon, Wall, Cloth } shape = None;   // Wall: big letters painted on a blank wall
  double t = 0, y = 0, hw = 0, hh = 0, d = 0; std::array<double, 3> back{0.1, 0.1, 0.1}, rim{0.8, 0.7, 0.4}, ink{0.95, 0.93, 0.88}; int face = 7; bool glow = false, blade = false;
  double hood = 0, valance = 0, tall = 0, marquee = 0;   // Cloth: on the front of a deep awning that stands so far out (hood);   // the name on the awning's hanging edge, so high; a tall blade up the wall to here (over the building's foot); a theatre's lit canopy, so far out
};
struct Span {
  std::string han;  // a made-up name in Chinese characters (shop_names.hpp), written beside the Latin one by sign_scripts.hpp
  double t0 = 0, t1 = 0; const void* who = nullptr;   // who null: an empty shop, or one the style guessed
  int bays = 1; bool shut = false; int room = -1; std::string trade, kind; uint32_t seed = 0; uint8_t look = 0;   // shopfront.hpp: closed for good; the room behind the glass; look: 0 free, else 4 + 1 (its mirror image) + 2 (walls in another colour): the same room stands close by (poi_fronts.hpp)
  double head = 0, band = 0, top = 0, out = 0; Sign sign;       // over the building's foot: the glass ends, the ground storey ends; how far the fascia stands off the wall
  double g0 = 0, g1 = 0, d0 = 0, d1 = 0, sill = 0, lintel = 0, floor = 0, pave = 0; bool leaf = false;   // the glass from end to end, the door in it (d1 0: none), where the panes begin and what crosses them near the top; the door stands open; the pavement at the door and how deep it is
  std::vector<std::array<double, 4>> panes;   // (port) the windows left and right of the door as drawn, bay by bay: from, to, where the glass begins, 1 where it is plain wall (shop_steps.hpp)
  std::array<double, 2> awning{0, 0};                 // lowest edge, how far out; 0: none
};
constexpr int NOBODY = -1, EMPTY = -2;

inline double chance(uint32_t a, uint32_t b) {
  uint32_t h = a * 73856093u ^ b * 19349663u ^ 83492791u;
  h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
  return (double)(h & 0xffffff) / 16777216.0;
}
/** the building's shops that stand on the wall from a, along (ux, uz), len long, outward (nx, nz) */
inline WallWish onWall(const Front& f, double ax, double az, double ux, double uz, double nx, double nz, double len, bool main) {
  WallWish w; w.only = f.only; w.main = main; w.paris = f.paris; w.words = f.words;
  w.seed = f.seed ^ (uint32_t)(int32_t)std::lround(ax * 7 + az * 13) * 2654435761u;
  for (const Shop& s : f.shops) {
    if (s.nx * nx + s.nz * nz < 0.995) continue;
    const double dx = s.x - ax, dz = s.z - az, t = dx * ux + dz * uz;
    if (std::fabs(dx * nx + dz * nz) > OFF_WALL || t < -0.01 || t > len + 0.01) continue;
    w.shops.push_back({t, s.width, s.who, &s});
  }
  return w;
}
/** whose each bay is: an index into w.shops, EMPTY or NOBODY. One bay each first, the surest place choosing first; then they grow in turn to their width. */
inline std::vector<int> allot(const WallWish& w, int bays, double margin, double bayW) {
  std::vector<int> own((size_t)std::max(0, bays), NOBODY);
  if (bays <= 0) return own;
  struct Run { int b0, b1, who; };
  std::vector<Run> runs; int freeBays = bays;
  const auto mid = [&](int b) { return margin + (b + 0.5) * bayW; };
  for (size_t i = 0; i < w.shops.size(); i++) {
    int at = -1; double best = REACH_BAYS * bayW;
    for (int b = 0; b < bays; b++) if (own[(size_t)b] == NOBODY && std::fabs(mid(b) - w.shops[i].t) < best) { best = std::fabs(mid(b) - w.shops[i].t); at = b; }
    if (at < 0) continue;
    own[(size_t)at] = (int)i; runs.push_back({at, at, (int)i}); freeBays--;
  }
  const int hold = bays >= 3 ? 1 : 0;   // (one bay is left for the way up to the flats)
  for (bool grew = true; grew && freeBays > hold;) {
    grew = false;
    for (Run& r : runs) {
      if (freeBays <= hold || (r.b1 - r.b0 + 2) * bayW > w.shops[(size_t)r.who].width * 1.12) continue;
      const bool lf = r.b0 > 0 && own[(size_t)r.b0 - 1] == NOBODY, rf = r.b1 + 1 < bays && own[(size_t)r.b1 + 1] == NOBODY;
      if (!lf && !rf) continue;
      const bool right = rf && (!lf || w.shops[(size_t)r.who].t >= (mid(r.b0) + mid(r.b1)) / 2);
      if (right) own[(size_t)++r.b1] = r.who; else own[(size_t)--r.b0] = r.who;
      freeBays--; grew = true;
    }
  }
  if (w.only && w.paris) for (int b = 0; b < bays && freeBays > hold; b++) {   // (San Francisco: only is a street of homes, nothing stands empty there)
    if (own[(size_t)b] != NOBODY || chance(w.seed, (uint32_t)b) >= (w.main ? (double)VACANT_MAIN : (double)VACANT_SIDE)) continue;
    for (int n = 0; b < bays && own[(size_t)b] == NOBODY && freeBays > hold && (n + 1) * bayW <= std::max((double)VACANT_W, bayW); n++, b++) { own[(size_t)b] = EMPTY; freeBays--; }
  }
  return own;
}
/** the wall's shops: the bays each has; `guess` the bays the style would have as shops though nobody is known there */
inline std::vector<Span> spansOf(const WallWish& w, const std::vector<int>& own, const std::vector<char>& guess, double margin, double bayW) {
  std::vector<Span> out;
  const auto kind = [&](size_t b) { return own[b] != NOBODY ? own[b] : b < guess.size() && guess[b] ? EMPTY : NOBODY; };
  for (size_t b = 0; b < own.size();) {
    const int k = kind(b); size_t e = b;
    while (e + 1 < own.size() && kind(e + 1) == k && (k != EMPTY || (double)(e + 2 - b) * bayW <= std::max((double)VACANT_W, bayW))) e++;
    if (k != NOBODY) {
      Span s; s.t0 = margin + (double)b * bayW; s.t1 = margin + (double)(e + 1) * bayW; s.bays = (int)(e + 1 - b);
      s.seed = w.seed * 31u + (uint32_t)b * 2654435761u; s.seed ^= s.seed >> 15;
      if (k >= 0) { const WallWish::At& a = w.shops[(size_t)k]; s.who = a.who; if (a.shop) { s.trade = a.shop->trade; s.kind = a.shop->kind; s.room = a.shop->room; s.shut = a.shop->shut; s.look = a.shop->look; } }
      out.push_back(s);
    }
    b = e + 1;
  }
  return out;
}

}  // namespace shop_wish
}  // namespace geo
