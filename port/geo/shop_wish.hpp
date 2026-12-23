// shop_wish.hpp — the real shops on one building's walls, as the wall's plan needs them (facade.hpp planWall `role.wish`): who stands where, how wide a front
// it plausibly has, and what the bays nobody is known at become. Worked out by poi_fronts.hpp from the places (pois.hpp); no plan has one without them. Pure logic.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "tune.hpp"

namespace geo {
namespace shop_wish {

TUNE(double, VACANT_MAIN, 0.06);   // share of the fronts nobody was found at that stay shop windows (the survey's published file leaves empty shops out), on a main street
TUNE(double, VACANT_SIDE, 0.02);
TUNE(double, VACANT_W, 6.5);       // m: such a front takes bays up to this
TUNE(double, REACH_BAYS, 2.6);     // a place takes a bay at most so many bays from where it stands
TUNE(double, OFF_WALL, 2.6);       // m: a wall this far off the building's line still has its shops (a set-back ground floor)

struct Shop { double x = 0, z = 0, nx = 0, nz = 0, width = 5.5; const void* who = nullptr; };  // x, z: on the wall; n: the wall's outward normal; who: the pois::Poi
/** one building: its shops, the surest first; only: the survey has been here, so a bay no shop has is not one */
struct Front { std::vector<Shop> shops; bool only = false; uint32_t seed = 0; };

/** one wall of it */
struct WallWish {
  struct At { double t = 0, width = 0; const void* who = nullptr; };
  std::vector<At> shops; bool only = false, main = false; uint32_t seed = 0;
};
struct Span { double t0 = 0, t1 = 0; const void* who = nullptr; };  // who null: an empty shop
constexpr int NOBODY = -1, EMPTY = -2;

inline double chance(uint32_t a, uint32_t b) {
  uint32_t h = a * 73856093u ^ b * 19349663u ^ 83492791u;
  h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
  return (double)(h & 0xffffff) / 16777216.0;
}
/** the building's shops that stand on the wall from a, along (ux, uz), len long, outward (nx, nz) */
inline WallWish onWall(const Front& f, double ax, double az, double ux, double uz, double nx, double nz, double len, bool main) {
  WallWish w; w.only = f.only; w.main = main;
  w.seed = f.seed ^ (uint32_t)(int32_t)std::lround(ax * 7 + az * 13) * 2654435761u;
  for (const Shop& s : f.shops) {
    if (s.nx * nx + s.nz * nz < 0.995) continue;
    const double dx = s.x - ax, dz = s.z - az, t = dx * ux + dz * uz;
    if (std::fabs(dx * nx + dz * nz) > OFF_WALL || t < -0.01 || t > len + 0.01) continue;
    w.shops.push_back({t, s.width, s.who});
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
  if (w.only) for (int b = 0; b < bays && freeBays > hold; b++) {
    if (own[(size_t)b] != NOBODY || chance(w.seed, (uint32_t)b) >= (w.main ? (double)VACANT_MAIN : (double)VACANT_SIDE)) continue;
    for (int n = 0; b < bays && own[(size_t)b] == NOBODY && freeBays > hold && (n + 1) * bayW <= std::max((double)VACANT_W, bayW); n++, b++) { own[(size_t)b] = EMPTY; freeBays--; }
  }
  return own;
}
inline std::vector<Span> spansOf(const WallWish& w, const std::vector<int>& own, double margin, double bayW) {
  std::vector<Span> out;
  for (size_t b = 0; b < own.size();) {
    size_t e = b; while (e + 1 < own.size() && own[e + 1] == own[b]) e++;
    if (own[b] != NOBODY) out.push_back({margin + (double)b * bayW, margin + (double)(e + 1) * bayW, own[b] >= 0 ? w.shops[(size_t)own[b]].who : nullptr});
    b = e + 1;
  }
  return out;
}

}  // namespace shop_wish
}  // namespace geo
