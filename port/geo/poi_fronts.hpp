// poi_fronts.hpp — which building each real place (pois.hpp) fronts, and so what a building's ground floor is: where a shop is known it has shop windows as
// wide as such a shop plausibly is; where the survey walked past and found nobody, a front that was only guessed to be shops is an ordinary one. Asked once a tile
// by buildingsStep (city_buildings.hpp, BuildingsEnv::poi) on the loading thread; the walls read it through FacadePlan::shops (shop_wish.hpp, facade.hpp planWall),
// and signs.hpp hangs the names over the same bays. No BuildingsEnv::poi (GP_NOPOI=1, no city file): every front as before.
#pragma once
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "facade.hpp"
#include "frontage.hpp"
#include "jsnum.hpp"
#include "package.hpp"
#include "poi_bays.hpp"
#include "pois.hpp"
#include "shop_wish.hpp"
#include "tile.hpp"

namespace geo {

// ---------------------------------------------------------------------------------------------------------------- the real places' bays
/** how a real place (pois.hpp) claims a street-front bay: all the numbers to tune, metres */
struct PoiClaim {
  double maxDist = 12, maxOsm = 14, maxLot = 20;  // place to street wall (OSM points are surveyed, and may sit deeper in; the San Francisco registers' points are the lot's)
  double wallSlack = 4;                  // further, to a bay on another wall of the same building
  double noShopCost = 4, virtualCost = 3;  // a building with no shopfronts / a stretch of wall with no drawn bay counts this much further
  double virtualBay = 4;                 // those stretches' length
  double boardMin = 1.8, boardMax = 3.2, boardInset = 0.1, maxSlide = 1.5;  // the board over a bay, and how far off it may slide
  double streetReach = 34, step = 1.5;  // a shop wall looks out on a street this far off with nothing built between (boulevard pavements are wide)
  double facingCos = 0.3;                // the wall must look towards the place's address street this much
  int perTile = 400;
  double max(int source) const { return source == 0 ? maxOsm : source == 6 || source == 7 ? maxLot : maxDist; }
};
inline const PoiClaim POI_CLAIM;
inline bool poiFaces(const pois::Poi& p, double nx, double nz) {
  if (p.facing == 255) return true;
  const double a = (double)p.facing / 255.0 * 2 * 3.141592653589793;
  return nx * std::cos(a) + nz * std::sin(a) >= POI_CLAIM.facingCos;
}
/** does the wall at (mx, mz), outward normal (nx, nz), look out on a street: marching out, a carriageway or a pavement comes before a building */
struct OpenFront {
  struct Box { std::vector<XZ> ring; double x0 = 1e18, z0 = 1e18, x1 = -1e18, z1 = -1e18; };
  const StreetIndex& streets;
  std::vector<Box> boxes;
  static constexpr double BIN = 25;
  std::unordered_map<long long, std::vector<int>> bins;  // boxes by BIN metre cell
  static long long binKey(double gx, double gz) { return (long long)gx * 1000003LL + (long long)gz; }
  OpenFront(const StreetIndex& s, const std::vector<const PackedBuilding*>& buildings) : streets(s) {
    for (const PackedBuilding* b : buildings) {
      if (b->minHeight && *b->minHeight > 1.5) continue;  // (a storey in the air shuts nothing)
      Box x; x.ring = unpackPoints(b->ring);
      for (const XZ& p : x.ring) { x.x0 = std::min(x.x0, p.x); x.x1 = std::max(x.x1, p.x); x.z0 = std::min(x.z0, p.z); x.z1 = std::max(x.z1, p.z); }
      for (double gx = std::floor(x.x0 / BIN); gx <= std::floor(x.x1 / BIN); gx++)
        for (double gz = std::floor(x.z0 / BIN); gz <= std::floor(x.z1 / BIN); gz++) bins[binKey(gx, gz)].push_back((int)boxes.size());
      boxes.push_back(std::move(x));
    }
  }
  bool built(double x, double z) const {
    const auto it = bins.find(binKey(std::floor(x / BIN), std::floor(z / BIN)));
    if (it == bins.end()) return false;
    for (const int i : it->second) {
      const Box& b = boxes[(size_t)i];
      if (x < b.x0 || x > b.x1 || z < b.z0 || z > b.z1) continue;
      bool in = false;
      for (size_t i = 0, j = b.ring.size() - 1; i < b.ring.size(); j = i++)
        if ((b.ring[i].z > z) != (b.ring[j].z > z) && x < (b.ring[j].x - b.ring[i].x) * (z - b.ring[i].z) / (b.ring[j].z - b.ring[i].z) + b.ring[i].x) in = !in;
      if (in) return true;
    }
    return false;
  }
  bool onStreet(double x, double z) const {
    const double gx = std::floor(x / FRONTAGE_CELL), gz = std::floor(z / FRONTAGE_CELL);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
      const auto* list = streets.get(frontageKey(gx + dx, gz + dz));
      if (!list) continue;
      for (const StreetSeg& s : *list) {
        const double sx = s.bx - s.ax, sz = s.bz - s.az, l2 = sx * sx + sz * sz;
        const double t = l2 > 0 ? std::max(0.0, std::min(1.0, ((x - s.ax) * sx + (z - s.az) * sz) / l2)) : 0;
        if (std::hypot(x - s.ax - sx * t, z - s.az - sz * t) <= s.reach) return true;
      }
    }
    return false;
  }
  bool operator()(double mx, double mz, double nx, double nz) const {
    for (double d = 0.6; d <= POI_CLAIM.streetReach; d += POI_CLAIM.step) {
      const double x = mx + nx * d, z = mz + nz * d;
      if (built(x, z)) return false;
      if (onStreet(x, z)) return true;
    }
    return false;
  }
};

namespace poi_fronts {
using Palettes = std::map<std::string, std::vector<Palette>>;
/** the style's own guess: does this building have shops */
inline bool guessShops(const PackedBuilding& b, const Palettes& palettes) {
  Osm osm; osm.levels = b.levels; osm.height = b.height; osm.minHeight = b.minHeight; osm.noShops = b.noShops; osm.tiny = tinyHouse(b);
  const auto pal = palettes.find(b.style);
  const FacadePlan pl = planFacade(b.style, b.id, osm, pal == palettes.end() ? nullptr : &pal->second);
  return pl.ground == "shopfront" && !(pl.dress && pl.dress->shops == "none");
}
struct Want { const pois::Poi* p; double x, z, nx, nz; };  // where it stands on the building's edge, and that edge's outward normal
struct Front { double id = 0; bool guess = false; std::vector<Want> wants, shut; };  // shut: the vacancy filings
using Tile = std::vector<Front>;                                                    // by id; only the buildings some place fronts

/** the streets a shop can look on: a named foot street, a pedestrian one, is one too */
template <class EdgePtrs> inline StreetIndex shopStreets(const EdgePtrs& edges) {
  std::vector<PackedEdge> surf;
  for (const PackedEdge* e : edges) if (onSurface(*e)) { surf.push_back(*e); if (e->foot && e->name && !e->name->empty()) surf.back().foot = false; }
  return streetIndex(surf);
}

/** each place to the nearest street-facing edge of a building, on the side its address street is. `own`: the buildings asked about; `buildings`, `edges`: the 3x3 tiles' */
inline Tile decide(const pois::Index& places, const std::vector<const PackedBuilding*>& buildings, const OpenFront& open, const Palettes& palettes,
                   const std::function<bool(const PackedBuilding&)>& own, const std::function<bool(double, double)>& taken = {}) {   // taken: inside a hand-made landmark, which has that shop itself (landmark_shops.hpp)
  struct Edge { XZ a, b; double nx, nz; };
  struct Side { const PackedBuilding* b; std::vector<Edge> edges; double x0, z0, x1, z1; };
  std::vector<const PackedBuilding*> sorted = buildings;
  std::stable_sort(sorted.begin(), sorted.end(), [](const PackedBuilding* p, const PackedBuilding* q) { return p->id < q->id; });
  const PoiClaim& K = POI_CLAIM;
  const double most = std::max(K.maxOsm, K.maxLot), reach = most + K.wallSlack;
  double ox0 = 1e18, oz0 = 1e18, ox1 = -1e18, oz1 = -1e18;  // round the buildings asked about: the places that can matter
  for (const PackedBuilding* b : sorted) if (own(*b)) for (size_t i = 0; i + 1 < b->ring.size(); i += 2) {
    ox0 = std::min(ox0, b->ring[i]); ox1 = std::max(ox1, b->ring[i]); oz0 = std::min(oz0, b->ring[i + 1]); oz1 = std::max(oz1, b->ring[i + 1]);
  }
  const std::vector<const pois::Poi*> around = places.within(ox0 - reach, oz0 - reach, ox1 + reach, oz1 + reach);
  Tile out; std::vector<Side> sides;
  for (const PackedBuilding* b : sorted) {
    if (b->noShops || (!out.empty() && out.back().id == b->id)) continue;
    Side f{b, {}, 1e18, 1e18, -1e18, -1e18};
    const std::vector<XZ> ring = unpackPoints(b->ring);
    for (const XZ& a : ring) { f.x0 = std::min(f.x0, a.x); f.x1 = std::max(f.x1, a.x); f.z0 = std::min(f.z0, a.z); f.z1 = std::max(f.z1, a.z); }
    bool wanted = false;  // (the street test marches: only for a building some place could front)
    for (const pois::Poi* p : around) if (p->x >= f.x0 - most && p->x <= f.x1 + most && p->z >= f.z0 - most && p->z <= f.z1 + most) { wanted = true; break; }
    if (!wanted) continue;
    for (size_t i = 0; i < ring.size(); i++) {
      const XZ a = ring[i], q = ring[(i + 1) % ring.size()];
      const double ex = q.x - a.x, ez = q.z - a.z, len = jsHypot({ex, ez});
      if (len < 2.4 || !open(a.x + ex / 2, a.z + ez / 2, ez / len, -ex / len)) continue;
      f.edges.push_back({a, q, ez / len, -ex / len});
    }
    if (f.edges.empty()) continue;
    Front t; t.id = b->id; t.guess = guessShops(*b, palettes);
    out.push_back(std::move(t)); sides.push_back(std::move(f));
  }
  for (const pois::Poi* p : around) {
    if (taken && taken(p->x, p->z)) continue;
    const double max = K.max(p->source);
    double best = 1e18; int at = -1; Want w{p, 0, 0, 0, 0};
    for (size_t i = 0; i < sides.size(); i++) {
      const Side& f = sides[i];
      if (p->x < f.x0 - max || p->x > f.x1 + max || p->z < f.z0 - max || p->z > f.z1 + max) continue;
      for (const Edge& e : f.edges) {
        if (!poiFaces(*p, e.nx, e.nz)) continue;
        const double ex = e.b.x - e.a.x, ez = e.b.z - e.a.z;
        const double t = std::max(0.0, std::min(1.0, ((p->x - e.a.x) * ex + (p->z - e.a.z) * ez) / (ex * ex + ez * ez))), fx = e.a.x + ex * t, fz = e.a.z + ez * t;
        const double d = jsHypot({p->x - fx, p->z - fz});
        if (d > max) continue;
        const double cost = d + (out[i].guess ? 0 : K.noShopCost);
        if (cost < best) { best = cost; at = (int)i; w = {p, fx, fz, e.nx, e.nz}; }
      }
    }
    if (at >= 0) (poi_bays::isClosed(*p) ? out[(size_t)at].shut : out[(size_t)at].wants).push_back(w);
  }
  Tile some; for (Front& f : out) if (!f.wants.empty() || !f.shut.empty()) some.push_back(std::move(f));
  return some;
}

// ---------------------------------------------------------------------------------------------------------------- the building's side
TUNE(double, HOME_GROUND, 1); TUNE(double, HOME_REACH, 38); TUNE(double, HOME_SHOPS, 2);   // San Francisco: a ground floor is a home's unless this many open shops stand within so many m (0: a front guessed to be shops stays one)
TUNE(double, KEEP_OFFICE, 0.5);     // share of the office blocks and towers whose glass ground floor stays though the survey found no shop there
TUNE(double, SURVEY_CELL, 100);     // m: the survey has been where one of its shops is in this cell or one beside it
TUNE(double, ROW_REACH, 30);        // m: a place one list alone knows (San Francisco) has a window only where another stands this near
TUNE(double, TWIN_REACH, 20);       // m: the very same room so near is to be avoided above all
TUNE(double, NEAR_KIND, 0.3);        // what a room of a near kind (shop_interiors.hpp nearKinds) costs, against 1 for the same room next door
TUNE(double, TURN_REACH, 45);       // m: two shops of one trade this near show two different rooms, where the trade has them
TUNE(double, PLOT_PARIS, 5.2); TUNE(double, PLOT_SF, 7.0); TUNE(double, PLOT_WIDE, 1.45);  // m: the front of a shop, and times this for a trade that needs room
inline double plotOf(const std::string& trade, bool paris) {
  static const std::unordered_set<std::string> wide{"restaurant", "bistrot", "cafe-zinc", "epicerie", "pharmacie", "asian", "diner", "corner", "pharmacy", "laundromat", "chinese", "bar", "hall-lobby"};
  return (paris ? (double)PLOT_PARIS : (double)PLOT_SF) * (wide.count(trade) ? (double)PLOT_WIDE : 1);
}

struct Decider {
  const pois::Index* places = nullptr;
  bool paris = false; words::WordsPtr words = words::none();
  Palettes palettes;
  std::function<bool(double, double)> taken;   // (decide)
  std::unordered_map<const pois::Poi*, uint16_t> turns;   // shop_interiors.hpp roomByTurn; from 128 on: the look (shop_wish.hpp Span)
  /** San Francisco: each place in turn takes the room its neighbours of any trade have least; where the same one still stands close by, its mirror image or walls of another colour */
  void unlike(const pois::Index& ix) {
    namespace si = shop_interiors; const auto R = si::Region::Sf; struct Had { int room, look; }; std::unordered_map<const pois::Poi*, Had> had;
    struct Opt { int room, turn; double cost; }; std::vector<Opt> o; std::vector<std::pair<double, Had>> near;
    for (const auto& kv : ix.tiles) for (const pois::Poi& p : kv.second) {
      if (poi_bays::isClosed(p)) continue; const int t = std::max(0, si::tradeNamed(R, p.trade, p.name)), q0 = si::roomFor(R, t, p.name, p.x, p.z, p.kind, 0); if (q0 < 0) continue;
      const std::string kind = si::kindOfRoom(R, q0); const uint32_t h = si::mix32((uint32_t)(int64_t)std::llround(p.x * 100) * 73856093u ^ (uint32_t)(int64_t)std::llround(p.z * 100) * 19349663u);
      near.clear(); for (const pois::Poi* q : ix.within(p.x - TURN_REACH, p.z - TURN_REACH, p.x + TURN_REACH, p.z + TURN_REACH)) if (const auto it = had.find(q); it != had.end()) near.push_back({std::hypot(q->x - p.x, q->z - p.z), it->second});
      const auto cost = [&](int room, int look) { double c = 0; for (const auto& n : near) if (n.second.room == room && (look < 0 || (n.second.look & 3) == (look & 3))) c += (n.first < TWIN_REACH ? 1.0 : 0.15) / (1 + 0.05 * n.first); return c; };
      o.clear(); const auto own = si::roomsOf((int)R, kind); for (int k = 0; k < std::min(own.second, 12); k++) { const int i = (int)((h + (uint32_t)k) % (uint32_t)std::min(own.second, 12)); o.push_back({own.first + i, i, 0}); }
      int a = 0; for (const std::string& n : si::nearKinds(kind)) { a++; const auto r = si::roomsOf((int)R, n); for (int k = 0; k < std::min(r.second, 12); k++) { const int i = (int)((h + (uint32_t)k) % (uint32_t)std::min(r.second, 12)); o.push_back({r.first + i, i + 12 * a, NEAR_KIND}); } }
      if (o.empty()) continue; if (own.second > 1 && si::roomFor(R, t, p.name, p.x, p.z, p.kind, 1) == q0) o.assign(1, {q0, 0, 0});   // (a room that no turn changes)
      const Opt* best = nullptr; double least = 1e9; for (const Opt& v : o) { const double c = v.cost + cost(v.room, -1); if (c < least - 1e-9) { least = c; best = &v; } }
      int look = (int)(h >> 9 & 3); if (cost(best->room, -1) > 0) for (int i = 0, from = look; i < 4; i++) if (cost(best->room, from ^ i) < cost(best->room, look) - 1e-9) look = from ^ i;
      had[&p] = {best->room, look}; turns[&p] = (uint16_t)(best->turn + 128 * (4 + look));
    }
  }
  void init(const pois::Index& ix, words::WordsPtr W, bool french, const Palettes& pal) {
    places = &ix; words = std::move(W); paris = french; palettes = pal; walked.clear();
    turns.clear();   // which of its kind's rooms each place has: none like a neighbour's of the same sort (12: whole for kinds of 2, 3 and 4 rooms)
    if (!french) unlike(ix); else for (const auto& kv : ix.tiles) for (const pois::Poi& p : kv.second) {
      if (poi_bays::isClosed(p)) continue;
      double cost[12] = {}; const uint32_t h = shop_interiors::mix32((uint32_t)(int64_t)std::llround(p.x * 100) * 73856093u ^ (uint32_t)(int64_t)std::llround(p.z * 100) * 19349663u);
      for (const pois::Poi* q : ix.within(p.x - TURN_REACH, p.z - TURN_REACH, p.x + TURN_REACH, p.z + TURN_REACH)) {
        if (q == &p || q->trade != p.trade) continue; const auto it = turns.find(q); if (it == turns.end()) continue;
        const double w = 1 / (4 + std::hypot(q->x - p.x, q->z - p.z)); for (int k = 0; k < 12; k++) for (int m : {2, 3, 4}) if (k % m == it->second % m) cost[k] += w;
      }
      int best = 0; for (int i = 1, at = (int)(h % 12); i <= 12; i++) { const int k = (at + i * 5) % 12; if (i == 1 || cost[k] < cost[best] - 1e-9) best = k; }
      turns[&p] = (uint8_t)best;
    }
    if (french) for (const auto& kv : ix.tiles) for (const pois::Poi& p : kv.second) if (p.source == 5) walked.insert(cellOf(p.x, p.z));
  }
  bool on() const { return places && !places->empty(); }
  bool surveyed(double x, double z) const {
    for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (walked.count(cellOf(x + i * SURVEY_CELL, z + j * SURVEY_CELL))) return true;
    return false;
  }
  /** one tile's, asked for by the buildings' step; kept a while for the signs, which come after it */
  std::shared_ptr<const Tile> make(const std::string& key, const std::vector<const PackedBuilding*>& near, const std::vector<PackedEdge>& edges, const std::function<bool(const PackedBuilding&)>& own) {
    std::vector<const PackedEdge*> ep; std::set<double> seen; for (const PackedEdge& e : edges) if (seen.insert(e.id).second) ep.push_back(&e);
    const StreetIndex streets = shopStreets(ep); const OpenFront open(streets, near);
    auto t = std::make_shared<const Tile>(decide(*places, near, open, palettes, own, taken));
    std::lock_guard<std::mutex> g(mu);
    if (!kept.count(key)) order.push_back(key);
    kept[key] = t;
    while (order.size() > 96) { kept.erase(order.front()); order.pop_front(); }
    return t;
  }
  std::shared_ptr<const Tile> get(const std::string& key) const { std::lock_guard<std::mutex> g(mu); const auto it = kept.find(key); return it == kept.end() ? nullptr : it->second; }

  /** is this place's word enough for a shop window here (the American lists hold firms in flats and upstairs) */
  bool worthy(const pois::Poi& p, const PackedBuilding& b, bool guess) const {
    static const std::unordered_set<std::string> homes{"marinaHouse", "edwardianHouse", "rowhouse", "capeCod", "presidioStucco", "presidio", "presidioBrick", "church", "parishouse"};
    if (guess || poi_bays::isClosed(p) || (paris && p.source != 3 && p.source != 4)) return true;
    const bool home = b.archetype && homes.count(*b.archetype), office = p.trade == "office";
    if (p.source <= 1 && !office) return true;
    if (p.source == 2 && !office && !home) return true;
    int sure = 0, all = 0;
    for (const pois::Poi* q : places->within(p.x - ROW_REACH, p.z - ROW_REACH, p.x + ROW_REACH, p.z + ROW_REACH)) if (q != &p && !poi_bays::isClosed(*q) && std::hypot(q->x - p.x, q->z - p.z) < ROW_REACH) { all++; if (q->source <= 2) sure++; }
    return !(home && p.source > 2) && !(office && p.source > 1) && (sure >= 1 || all >= 3);
  }
  /** what the walls of one building are told; `ring`: as drawn (anticlockwise) */
  template <class RingT> std::shared_ptr<const shop_wish::Front> front(const PackedBuilding& b, const RingT& ring, const Tile& tile) const {
    auto f = std::make_shared<shop_wish::Front>();
    double cx = 0, cz = 0; for (const auto& p : ring) { cx += p.x; cz += p.z; } cx /= (double)ring.size(); cz /= (double)ring.size();
    f->seed = (uint32_t)(int64_t)b.id * 2654435761u; f->paris = paris; f->words = words;
    const bool office = b.archetype && (*b.archetype == "office" || *b.archetype == "tower");
    f->only = paris && surveyed(cx, cz) && !(office && shop_wish::chance(f->seed, 77) < KEEP_OFFICE);
    if (!paris && !office && HOME_GROUND > .5) {
      int shops = 0; for (const pois::Poi* q : places->within(cx - HOME_REACH, cz - HOME_REACH, cx + HOME_REACH, cz + HOME_REACH)) if (q->trade != "office" && q->source <= 2 && !poi_bays::isClosed(*q) && std::hypot(q->x - cx, q->z - cz) < HOME_REACH) shops++;
      f->only = shops < HOME_SHOPS;
    }
    const auto it = std::lower_bound(tile.begin(), tile.end(), b.id, [](const Front& a, double id) { return a.id < id; });
    if (it == tile.end() || it->id != b.id) return f;
    std::vector<const Want*> ws; for (const Want& w : it->wants) if (worthy(*w.p, b, it->guess)) ws.push_back(&w);
    std::stable_sort(ws.begin(), ws.end(), [](const Want* a, const Want* c) { return poi_bays::rankOf(a->p->source) < poi_bays::rankOf(c->p->source); });
    for (const Want& w : it->shut) ws.push_back(&w);
    for (const Want* w : ws) {
      double best = 1e18; shop_wish::Shop s;
      for (size_t i = 0; i < ring.size(); i++) {
        const auto& a = ring[i]; const auto& q = ring[(i + 1) % ring.size()];
        const double ex = q.x - a.x, ez = q.z - a.z, len = jsHypot({ex, ez}); if (len < 2.8) continue;
        const double ux = ex / len, uz = ez / len, dot = uz * w->nx - ux * w->nz; if (dot < 0.5) continue;
        const double t = std::max(0.6, std::min(len - 0.6, (w->x - a.x) * ux + (w->z - a.z) * uz)), d = jsHypot({a.x + ux * t - w->x, a.z + uz * t - w->z}) + (1 - dot) * 2;
        if (d < best) { best = d; s.x = a.x + ux * t; s.z = a.z + uz * t; s.nx = uz; s.nz = -ux; }
      }
      if (best > 6) continue;
      s.width = plotOf(w->p->trade, paris); s.who = w->p; s.trade = w->p->trade; s.kind = w->p->kind; s.shut = poi_bays::isClosed(*w->p);
      if (!s.shut) { const auto R = paris ? shop_interiors::Region::Paris : shop_interiors::Region::Sf; const int turn = turns.count(w->p) ? (int)turns.at(w->p) : -1; s.look = turn < 0 ? 0 : (uint8_t)(turn / 128); s.room = shop_interiors::roomByTurn(R, std::max(0, shop_interiors::tradeNamed(R, s.trade, w->p->name)), w->p->name, s.x, s.z, w->p->kind, turn < 0 ? -1 : turn % 128); }
      f->shops.push_back(s);
    }
    return f;
  }
 private:
  std::unordered_set<int64_t> walked; mutable std::mutex mu; std::map<std::string, std::shared_ptr<const Tile>> kept; std::deque<std::string> order;
  static int64_t cellOf(double x, double z) { return (int64_t)std::floor(x / SURVEY_CELL) * 1000003LL + (int64_t)std::floor(z / SURVEY_CELL); }
};
}  // namespace poi_fronts
}  // namespace geo
