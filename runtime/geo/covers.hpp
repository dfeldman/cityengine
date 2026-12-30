// covers.hpp — port of the landmark-cover half of src/render/city.ts (BUGS.md #136, #211, #238): a hand-built landmark that draws its own raised structure
// (skybridge, canopy, footbridge, pergola, bridge towers) publishes the FOOTPRINT + height band it occupies (landmarks.ts:1666 publishCover -> game.ts:1227
// onCover -> City.coverRaised); the city then does not draw the same thing a second time: raised edges (takeEdge -> coveredDecks), the bake's bridge outlines
// (coversOutline), building:part stacks (coversBuilding), the stretches of a covered way outside every footprint (outsideCovers), and the point/steps
// furniture inside (inCover). Line by line, `// city.ts:<line>`.
// Covers is a sidecar of City (city_state.hpp keeps coveredDecks / deckWalk, which coverRaised and decksNear fill): it adds coverAreas, coveredOutlines and
// the queries. `rebuild` (city.ts:3256, drop a built tile so update() builds it again) is the renderer's: a callback, called in the TS order with the stale keys.
// Not ported: the console.info lines.
#pragma once
#include <functional>
#include "city_state.hpp"
#include "jsnum.hpp"

namespace geo {
namespace covers {

// city.ts:2139
struct Area { std::vector<XZ> ring; double y0 = 0, y1 = 0, x0 = 0, x1 = 0, z0 = 0, z1 = 0; };

struct Covers {
  City* c = nullptr;
  std::vector<Area> coverAreas;      // city.ts:2139
  OSet<double> coveredOutlines;      // city.ts:2141
  std::function<bool(double, double)> modelDeck;   // city.ts:3187 modelDeck: BridgeDecks.drawn (game.ts), empty = null
  std::function<bool(const std::string&)> rebuild;   // city.ts:3256: true when a built tile (or its job) was dropped
  std::vector<std::string> lastStale;                // the stale keys of the last coverRaised, in Set order (probe)

  explicit Covers(City* city) : c(city) {}

  // city.ts:3084
  void coverRaised(const std::vector<XZ>& ring, double y0, double y1) {
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const XZ& q : ring) { x0 = jsMin(x0, q.x); x1 = jsMax(x1, q.x); z0 = jsMin(z0, q.z); z1 = jsMax(z1, q.z); }
    Area a; a.ring = ring; a.y0 = y0; a.y1 = y1; a.x0 = x0; a.x1 = x1; a.z0 = z0; a.z1 = z1;
    coverAreas.push_back(a);
    const Area& A = coverAreas.back();
    OSet<std::string> stale;
    for (auto& kv : c->edgesIn) for (const PackedEdge& e : kv.second) if (takeEdge(A, e)) stale.add(kv.first);
    // …and the OSM `building:part` stacks of the structure itself, which are buildings, not raised edges
    for (auto& kv : c->buildingsIn) for (const PackedBuilding& b : kv.second) if (coversBuilding(b)) { stale.add(kv.first); break; }
    // and the bake's own bridge polygon (city.ts:3098)
    for (auto& kv : c->outlines) {
      const double id = kv.first;
      if (coveredOutlines.has(id)) continue;
      const Outline& o = kv.second;
      double mx = 0, mz = 0;
      for (const XZ& q : o.ring) { mx += q.x; mz += q.z; }
      mx /= (double)o.ring.size();
      mz /= (double)o.ring.size();
      if (mx < A.x0 - 2 || mx > A.x1 + 2 || mz < A.z0 - 2 || mz > A.z1 + 2) continue;
      if (!inOutline(A.ring, mx, mz, 2)) continue;
      coveredOutlines.add(id);
      const auto t = City::tileOf(mx, mz);
      stale.add(City::key(t.first, t.second));
    }
    // …and the subway-entrance points it draws itself (the BART plazas)
    for (auto& kv : c->pointsIn) for (const PackedFurniture& f : kv.second) if (f.kind == "metro" && inCover(f.x, f.z)) { stale.add(kv.first); break; }
    for (auto& kv : c->edgesIn) for (const PackedEdge& e : kv.second) {
      if (e.kind != "steps") continue;
      const size_t m = (size_t)std::floor((double)e.points.size() / 4) * 2;   // Math.floor(e.points.length / 4) * 2
      if (m + 1 < e.points.size() && inCover(e.points[m], e.points[m + 1])) { stale.add(kv.first); break; }
    }
    lastStale = stale.items;
    if (rebuild) for (const std::string& k : stale) rebuild(k);
  }

  // city.ts:3127 coversOutline: against the footprints standing NOW (an outline ingested after its landmark was placed)
  bool coversOutline(double id) {
    if (coveredOutlines.has(id)) return true;
    const Outline* o = c->outlines.find(id);
    if (!o || coverAreas.empty()) return false;
    double mx = 0, mz = 0;
    for (const XZ& q : o->ring) { mx += q.x; mz += q.z; }
    mx /= (double)o->ring.size();
    mz /= (double)o->ring.size();
    for (const Area& a : coverAreas) {
      if (mx < a.x0 - 2 || mx > a.x1 + 2 || mz < a.z0 - 2 || mz > a.z1 + 2) continue;
      if (!inOutline(a.ring, mx, mz, 2)) continue;
      coveredOutlines.add(id);
      return true;
    }
    return false;
  }

  // city.ts:3161 coversBuilding: a building:part stack / tall / paper-thin building inside a footprint
  bool coversBuilding(const PackedBuilding& b) const {
    if (coverAreas.empty()) return false;
    const bool tall = b.height.value_or(0) > 45;
    const bool thin = b.height.has_value() && *b.height < 0.5;
    if (b.minHeight.value_or(0) <= 0 && !tall && !thin) return false;
    const std::vector<XZ> r = unpackPoints(b.ring);
    double mx = 0, mz = 0;
    for (const XZ& q : r) { mx += q.x; mz += q.z; }
    mx /= (double)r.size();
    mz /= (double)r.size();
    for (const Area& a : coverAreas) {
      if (mx < a.x0 - 2 || mx > a.x1 + 2 || mz < a.z0 - 2 || mz > a.z1 + 2) continue;
      if (inOutline(a.ring, mx, mz, 2)) return true;
    }
    return false;
  }

  // city.ts:3190 outsideCovers: the stretches of a way outside every model's footprint, as ways of their own
  std::vector<PackedEdge> outsideCovers(const PackedEdge& e) const {
    std::vector<PackedEdge> out;
    if (!e.heights) return out;
    const size_t n = e.points.size() / 2;
    auto inside = [&](size_t i) {
      const double x = e.points[i * 2], z = e.points[i * 2 + 1];
      if (modelDeck && modelDeck(x, z)) return true;
      for (const Area& a : coverAreas) {
        if (!(x >= a.x0 - 2 && x <= a.x1 + 2 && z >= a.z0 - 2 && z <= a.z1 + 2)) continue;
        if (modelDeck && modelDeck((a.x0 + a.x1) / 2, (a.z0 + a.z1) / 2)) continue;
        if (inOutline(a.ring, x, z, 2)) return true;
      }
      return false;
    };
    long from = -1;
    for (size_t i = 0; i <= n; i++) {
      const bool outside = i < n && !inside(i);
      if (outside && from < 0) from = (long)i;
      if (!outside && from >= 0) {
        // (from the last point inside, so the stretch meets the model's deck; nothing for a scrap)
        const long a = std::max(0L, from - 1);
        if ((long)i - a >= 2) {
          PackedEdge p = e;
          p.points.assign(e.points.begin() + a * 2, e.points.begin() + (long)i * 2);
          p.heights = std::vector<double>(e.heights->begin() + a, e.heights->begin() + std::min((long)i, (long)e.heights->size()));
          out.push_back(std::move(p));
        }
        from = -1;
      }
    }
    return out;
  }

  // city.ts:3219 takeEdge: one raised edge against one declared footprint; true when it was taken
  bool takeEdge(const Area& a, const PackedEdge& e) {
    if (!c->raisedIds.has(e.id) || c->coveredDecks.has(e.id)) return false;
    if (e.walkStyle.compare(0, 13, "foot-tea-arch") == 0) return false;   // (port) the tea garden's mapped bridge: the garden model leaves it to the city (LONG_BRIDGE off)
    const size_t mid = (size_t)std::floor((double)e.points.size() / 4) * 2;
    if (mid + 1 >= e.points.size()) return false;   // (undefined coordinates compare false in the TS: no midpoint, no take)
    const double mx = e.points[mid], mz = e.points[mid + 1];
    if (mx < a.x0 - 2 || mx > a.x1 + 2 || mz < a.z0 - 2 || mz > a.z1 + 2) return false;
    if (!inOutline(a.ring, mx, mz, 2)) return false;
    // at a COMPARABLE height: a street-level way crossing under a skywalk is not the skywalk (3 m of slack)
    if (e.heights && mid / 2 < e.heights->size()) {
      const double my = (*e.heights)[mid / 2];
      if (my < a.y0 - 3 || my > a.y1 + 3) return false;
    }
    c->coveredDecks.add(e.id);
    return true;
  }

  // city.ts:3245 inCover
  bool inCover(double x, double z) const {
    for (const Area& a : coverAreas) if (x >= a.x0 - 1 && x <= a.x1 + 1 && z >= a.z0 - 1 && z <= a.z1 + 1 && inOutline(a.ring, x, z, 1)) return true;
    return false;
  }

  // city.ts:3250 coverEdges: every raised edge filed in this tile against the footprints declared so far (the landmark-first order)
  void coverEdges(const std::string& k) {
    if (coverAreas.empty()) return;
    const auto* l = c->edgesIn.find(k);
    if (!l) return;
    for (const PackedEdge& e : *l) for (const Area& a : coverAreas) if (takeEdge(a, e)) break;
  }
};

}  // namespace covers
}  // namespace geo
