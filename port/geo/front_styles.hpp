// front_styles.hpp — (port only) which style a Paris house gets, decided again as its tile loads. The bake's style is one draw per dating period,
// blind to the street: nearly every front of the old centre is the plain shuttered `marais`. Here the street's class, the quarter and the building's
// own size weigh in, so avenues and Haussmann's quarters carry his fronts and the old centre stays mixed. Runs in TilePrep, before anything reads
// b.style (walls, signs, shop bays, arcades, fringe all plan from it). FRONTS (facade.hpp) off (GP_FRONTS=0, every golden test): nothing changes.
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <unordered_map>
#include "facade.hpp"
#include "places/front_quarters.hpp"
#include "tile.hpp"
#include "tune.hpp"

namespace geo::front_styles {
// the share of re-dressable houses that get a Haussmann front: on avenues and boulevards, in his quarters, in the faubourgs, in the old centre
TUNE(double, GRAND_SHARE, 0.80); TUNE(double, QUARTER_SHARE, 0.72); TUNE(double, FAUBOURG_SHARE, 0.50); TUNE(double, OLD_SHARE, 0.34);
TUNE(double, BRICK_SHARE, 0.09);      // the outer arrondissements' streets: apartment houses of 1900-1930 in brick (the year itself is not in a tile)
TUNE(double, OUTER_M, 3400); TUNE(double, INSIDE_M, 5600);   // from the Ile de la Cite: outer arrondissements begin / Paris ends
TUNE(double, GRAND_W, 13);            // metres of roadway that make a street grand whatever its name
TUNE(double, REACH, 7);               // metres past the pavement at which a wall still stands on that street
TUNE(double, MIN_H, 13.5); TUNE(double, MIN_LEVELS, 4); TUNE(double, MAX_LEVELS, 9);   // what can be such a house at all
TUNE(double, ROOF_H, 3.0);            // the mansard a newly dressed house gets, inside its known height

inline double hash01(double id, uint32_t salt) { Rng r = rng(jsXor(id, (double)salt)); r(); return r(); }
inline bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
inline bool grandName(const std::string& n) {
  static const char* P[] = {"Boulevard", "Avenue", "Place", "Quai", "Cours", "Rue de Rivoli", "Rue La Fayette", "Rue Royale", "Rue de Rennes", "Rue Réaumur", "Rue du Quatre-Septembre",
                            "Rue Auber", "Rue Halévy", "Rue de Châteaudun", "Rue Étienne Marcel", "Rue des Écoles", "Rue Monge", "Rue de Turbigo", "Rue Beaubourg", "Rue Gay-Lussac", "Rue Soufflot"};
  for (const char* p : P) if (starts(n, p)) return true;
  return false;
}
enum class Quarter { Haussmann, Old, Faubourg };
inline Quarter quarterOf(const places::FrontQuarters& list, double la, double lo) {
  for (const auto& b : list.boxes)
    if (la > b.south && la < b.north && lo > b.west && lo < b.east) return b.old ? Quarter::Old : Quarter::Haussmann;
  return Quarter::Faubourg;
}
inline double segDist(double px, double pz, double ax, double az, double bx, double bz) {
  const double dx = bx - ax, dz = bz - az, l = dx * dx + dz * dz, t = l > 0 ? std::max(0.0, std::min(1.0, ((px - ax) * dx + (pz - az) * dz) / l)) : 0;
  return std::hypot(px - ax - dx * t, pz - az - dz * t);
}
inline bool onGrandStreet(const TileData& t, const Flat& ring) {
  for (const PackedEdge& e : t.edges) {
    if (e.foot || e.tunnel || e.bore || e.points.size() < 4) continue;
    if (!(e.width >= GRAND_W || (e.name && grandName(*e.name)))) continue;
    const double far = e.width / 2 + e.walk + REACH;
    for (size_t i = 0; i + 1 < ring.size(); i += 2) {
      const size_t j = (i + 2) % ring.size(); const double mx = (ring[i] + ring[j]) / 2, mz = (ring[i + 1] + ring[j + 1]) / 2;   // a wall's middle, or its corner
      for (size_t k = 0; k + 3 < e.points.size(); k += 2)
        if (segDist(mx, mz, e.points[k], e.points[k + 1], e.points[k + 2], e.points[k + 3]) < far) return true;
    }
  }
  return false;
}

/** the tile's Paris houses, their styles drawn again. `latLon(x, z)` -> {lat, lon}; `cityX/Z`: the point the city grew from in local metres. Returns how many changed. */
template <class LL> inline int restyle(TileData& t, const places::FrontQuarters& quarters, const LL& latLon, double cityX, double cityZ) {
  if (!FRONTS) return 0;
  struct House { double h = 0, lv = 0; bool grand = false; const PackedBuilding* b = nullptr; };
  std::unordered_map<long long, House> houses;   // a house of several parts is decided once
  const auto key = [](const PackedBuilding& b) { return (long long)b.partOf.value_or(b.id); };
  const auto may = [](const PackedBuilding& b) {
    if (b.noShops || b.vault || !b.form.isNull() || (b.archetype && (*b.archetype == "parishouse" || *b.archetype == "civic" || *b.archetype == "hospital"))) return false;
    return b.style == "marais" || b.style == "classical" || b.style == "haussmann";
  };
  for (const PackedBuilding& b : t.buildings) {
    if (!may(b) || b.ring.size() < 6) continue;
    House& h = houses[key(b)]; h.h = std::max(h.h, b.height.value_or(0)); h.lv = std::max(h.lv, b.levels.value_or(0)); if (!h.b) h.b = &b;
    if (!h.grand) h.grand = onGrandStreet(t, b.ring);
  }
  std::unordered_map<long long, std::string> to;
  for (auto& [id, h] : houses) {
    if (h.lv > MAX_LEVELS || (h.lv > 0 ? h.lv < MIN_LEVELS : true && h.h < MIN_H) || (h.h > 0 && h.h < MIN_H)) continue;   // too low or too tall for a tenement
    const double x = h.b->ring[0], z = h.b->ring[1], d = std::hypot(x - cityX, z - cityZ); if (d > INSIDE_M) continue;
    const auto ll = latLon(x, z); const Quarter q = quarterOf(quarters, ll.first, ll.second);
    if (!h.grand && d > OUTER_M && q != Quarter::Haussmann && hash01((double)id, 0xb41c) < BRICK_SHARE) { to[id] = "brick"; continue; }
    if (h.b->style == "haussmann") continue;
    const double share = h.grand ? GRAND_SHARE : q == Quarter::Haussmann ? QUARTER_SHARE : q == Quarter::Old ? OLD_SHARE : FAUBOURG_SHARE;
    if (hash01((double)id, 0x4a55) < share) to[id] = "haussmann";
  }
  int n = 0;
  for (PackedBuilding& b : t.buildings) {
    if (!may(b)) continue; auto it = to.find(key(b)); if (it == to.end() || it->second == b.style) continue;
    b.style = it->second; b.palette = Json(); n++;   // (a palette baked for the old style goes with it)
    if (b.style == "haussmann" && b.roof != "mansard" && b.minHeight.value_or(0) < 1 && b.height.value_or(0) > MIN_H && b.holes.empty()) { b.roof = "mansard"; b.roofHeight = std::max(b.roofHeight, (double)ROOF_H); }
  }
  return n;
}
}  // namespace geo::front_styles
