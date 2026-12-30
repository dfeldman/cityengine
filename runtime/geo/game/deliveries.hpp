// deliveries.hpp — what game.ts hangs around the Delivery class (src/game.ts:1995-2330): the city answers (named junctions, the street grid and streetPoint, buildingsNear over the
// prepared tiles, builtAt, nameAt, the kitchens and the Bay crossings), and `onDelivery` (accepted -> routeTo(pickup), pickedUp -> routeTo(dropoff), delivered -> routeTo(null), level up
// every three deliveries). `// game.ts:N` tags. The hands-off rider's whole route is this: mode 'trainer' (modes.ts, platform => autoAccept 12 s), auto routing (`?route=auto`).
// Not ported: cards, banners, the beacon, minimap pins, sfx, telemetry, the energy bar, `rate`, localStorage (delivered starts at 0), the pass (E: nobody presses it).
#pragma once
#include "places/delivery_crossings.hpp"
#include "profile/profile.hpp"
#include "datafs.hpp"
#include <cmath>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include "json.hpp"
#include "../projection.hpp"
#include "../ride/frame.hpp"
#include "../tile.hpp"
#include "delivery.hpp"

namespace geo {
namespace game {

// game.ts:2010 shorten: four non-global replaces, in order (`\bWord\b`, first match only; \w is ASCII)
inline bool isWordCh(unsigned char c) { return std::isalnum(c) || c == '_'; }
inline std::string replaceFirstWord(const std::string& s, const std::string& w, const std::string& by) {
  for (size_t p = s.find(w); p != std::string::npos; p = s.find(w, p + 1)) {
    const bool l = p == 0 || !isWordCh((unsigned char)s[p - 1]);
    const bool r = p + w.size() >= s.size() || !isWordCh((unsigned char)s[p + w.size()]);
    if (l && r) return s.substr(0, p) + by + s.substr(p + w.size());
  }
  return s;
}
inline std::string shorten(const std::string& n) {
  std::string s = n;
  s = replaceFirstWord(s, "Street", "St"); s = replaceFirstWord(s, "Avenue", "Ave"); s = replaceFirstWord(s, "Boulevard", "Blvd");
  s = replaceFirstWord(s, "Drive", "Dr"); s = replaceFirstWord(s, "Place", "Pl"); s = replaceFirstWord(s, "Terrace", "Ter");
  return s;
}

/** the city's crossings in local metres */
inline std::vector<Crossing> crossingsOf(const places::DeliveryCrossings& list, const Projection& pr) {
  std::vector<Crossing> out;
  for (const auto& c : list.crossings) {
    Crossing x; x.name = c.name; x.chance = c.chance;
    const Point f = pr.toLocal(c.at);
    x.from = {f.x, f.z, c.radius};
    for (const auto& g : c.goals) { const Point q = pr.toLocal(g.at); x.places.push_back({g.name, q.x, q.z}); }
    out.push_back(x);
  }
  return out;
}

// game.ts:2096 kitchens: the profile's delivery.kitchens, a file from the repo's root, lat/lon -> local metres
inline std::vector<Source> kitchensFor(const std::string& root, const std::string& file, const Projection& pr) {
  std::vector<Source> out;
  if (file.empty()) return out;
  std::string text;
  if (!geo::datafs::read(root + "/" + file, text)) return out;
  const Json j = Json::parse(text);
  for (const Json& k : j["restaurants"].a) {
    Source s;
    s.id = k["id"].s; s.name = k["name"].s; s.kind = k["kind"].s; s.blurb = k["blurb"].s;
    const Point p = pr.toLocal({k["lat"].n, k["lon"].n});
    s.x = p.x; s.z = p.z;
    for (const Json& it : k["items"].a) { Item m; m.name = it["name"].s; m.emoji = it["emoji"].s; m.blurb = it["blurb"].s; m.fragile = it["fragile"].type == Json::Bool && it["fragile"].b; s.items.push_back(m); }
    out.push_back(std::move(s));
  }
  return out;
}

/** game.ts:2000-2145: the delivery game's questions of the city, answered over the prepared tiles, the MAP graph and the ride graph */
class DeliveryGlue {
 public:
  const std::vector<TileData>& tiles;
  const ride::RideGraph& graph;  // the map graph (game.ts `graph`)
  const ride::RideGraph& rides;
  double TILE = 200;
  std::function<double(double, double)> heightAt;  // city.terrain.heightAt (a building's baseY when the map has none)

  DeliveryGlue(const std::vector<TileData>& t, const ride::RideGraph& map, const ride::RideGraph& ride, const Json& index, std::function<double(double, double)> h)
      : tiles(t), graph(map), rides(ride), TILE(index["tile"].n), heightAt(std::move(h)) {
    for (const Json& e : index["tiles"].a) if (e["buildings"].n > 0) built.insert({(int)e["tx"].n, (int)e["ty"].n});  // builtTiles (tileKey(t.tx, t.tz))
    buildJunctions();
    buildSegs();
    buildTileBoxes();
    gridVersion = graph.version;
  }
  /** streaming: the tiles or the map graph changed. game.ts:2004 / :2034 rebuild the junction and street grids, lazily, when the graph's size has changed;
   *  buildingsNear reads the tiles held now (game.ts:2118 prepared.tiles), so their boxes are redone. Marks only: the work waits for the next question. */
  void refresh() { tilesDirty = true; }
  void ensure() const {
    DeliveryGlue& m = const_cast<DeliveryGlue&>(*this);
    if (tilesDirty || tileBox.size() != tiles.size()) { m.buildTileBoxes(); m.tilesDirty = false; }
    if (graph.version != gridVersion) { m.junctionGrid.clear(); m.buildJunctions(); m.segs.clear(); m.segGrid.clear(); m.buildSegs(); m.gridVersion = graph.version; }
  }
  bool tilesDirty = false;
  size_t gridVersion = 0;  // the graph's version the junction / segment grids were built against
  // buildingsNear scanned every building of the city (28 ms on paris-centre, three times a job: an 85 ms frame at the first offer). A tile's box over its buildings'
  // first points lets it skip the tiles a circle cannot reach, with the same buildings in the same order.
  struct Box4 { double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY; };
  std::vector<Box4> tileBox;
  void buildTileBoxes() {
    tileBox.assign(tiles.size(), Box4());
    for (size_t i = 0; i < tiles.size(); i++) for (const PackedBuilding& b : tiles[i].buildings) {
      if (b.ring.size() < 2) continue;
      Box4& q = tileBox[i];
      q.x0 = jsMin(q.x0, b.ring[0]); q.x1 = jsMax(q.x1, b.ring[0]); q.z0 = jsMin(q.z0, b.ring[1]); q.z1 = jsMax(q.z1, b.ring[1]);
    }
  }

  // (port) Streets without names (most of Tokyo): where few streets about a place have one, two different STREETS make a junction, not two
  // names: one goes on through a node, and an edge left over is another.
  static constexpr double NAMED_SHARE = 0.2;       // of the street length about a place: under this, its streets count without names
  static constexpr const char* NOWHERE = "a doorstep across town";
  std::map<std::pair<int, int>, std::pair<double, double>> nameShare;   // cell -> named length, all length
  static bool street(const ride::RideEdge& e) { return !e.foot && e.kind != "service" && e.kind != "alley"; }
  void buildNameShare() {
    nameShare.clear();
    for (const ride::RideEdge& e : graph.edgeList) {
      if (!street(e) || e.points.empty()) continue;
      auto& q = nameShare[{(int)std::floor(e.points[0].x / 100), (int)std::floor(e.points[0].z / 100)}];
      if (!e.name.empty()) q.first += e.length;
      q.second += e.length;
    }
  }
  bool nameless(double x, double z) const {
    const int cx = (int)std::floor(x / 100), cz = (int)std::floor(z / 100); double named = 0, all = 0;
    for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (auto it = nameShare.find({cx + i, cz + j}); it != nameShare.end()) { named += it->second.first; all += it->second.second; }
    return all > 0 && named < NAMED_SHARE * all;
  }
  /** three streets or more meet: a street that goes on (two edges) and another */
  bool twoStreets(const ride::Node& n) const {
    int count = 0; for (ride::Id id : n.edges) { const ride::RideEdge* e = graph.findEdge(id); if (e && street(*e)) count++; }
    return count >= 3;
  }

  // game.ts:2013 namedJunctions (rebuilt by refresh() when the streamed graph has grown)
  struct J { double x, z; std::string name; };
  void buildJunctions() {
    buildNameShare();
    for (const ride::Node& n : graph.nodeList) {
      struct Q { std::string name; double w; };
      std::vector<Q> named;
      for (ride::Id id : n.edges) {
        const ride::RideEdge* e = graph.findEdge(id);
        if (!e || e->foot || e->name.empty()) continue;
        const std::string nm = shorten(e->name);
        bool have = false;
        for (const Q& q : named) if (q.name == nm) { have = true; break; }
        if (!have) named.push_back({nm, e->width});
      }
      if (named.size() < 2) { if (twoStreets(n) && nameless(n.at.x, n.at.z)) junctionGrid[{(int)std::floor(n.at.x / 100), (int)std::floor(n.at.z / 100)}].push_back({n.at.x, n.at.z, named.empty() ? NOWHERE : named[0].name}); continue; }
      std::stable_sort(named.begin(), named.end(), [](const Q& a, const Q& b) { return (b.w - a.w) < 0; });
      junctionGrid[{(int)std::floor(n.at.x / 100), (int)std::floor(n.at.z / 100)}].push_back({n.at.x, n.at.z, named[0].name + " & " + named[1].name});
    }
  }
  // game.ts:2127 junctionNear
  std::optional<std::pair<std::string, double>> junctionNear(double x, double z, double reach) const {
    ensure();
    std::optional<std::pair<std::string, double>> best;
    const int cells = (int)std::ceil(reach / 100), cx = (int)std::floor(x / 100), cz = (int)std::floor(z / 100);
    for (int i = -cells; i <= cells; i++) for (int j = -cells; j <= cells; j++) {
      auto it = junctionGrid.find({cx + i, cz + j});
      if (it == junctionGrid.end()) continue;
      for (const J& q : it->second) {
        const double d = jsHypot({q.x - x, q.z - z});
        if (d <= reach && (!best || d < best->second)) best = {q.name, d};
      }
    }
    return best;
  }

  // game.ts:2030 the ridable segments, gridded
  static constexpr double STREET_CELL = 50, STREET_REACH = 40;
  struct Seg { double ax, az, bx, bz; };
  static int64_t segCell(int64_t cx, int64_t cz) { return (cx + 32768) * 65536 + (cz + 32768); }
  void buildSegs() {
    for (const ride::RideEdge& e : graph.edgeList) {
      if (e.raised || e.tunnel) continue;
      const auto& p = e.points;
      for (size_t k = 1; k < p.size(); k++) {
        const Seg g{p[k - 1].x, p[k - 1].z, p[k].x, p[k].z};
        const size_t gi = segs.size();
        segs.push_back(g);
        const int64_t x0 = (int64_t)std::floor((jsMin(g.ax, g.bx) - STREET_REACH) / STREET_CELL), x1 = (int64_t)std::floor((jsMax(g.ax, g.bx) + STREET_REACH) / STREET_CELL);
        const int64_t z0 = (int64_t)std::floor((jsMin(g.az, g.bz) - STREET_REACH) / STREET_CELL), z1 = (int64_t)std::floor((jsMax(g.az, g.bz) + STREET_REACH) / STREET_CELL);
        for (int64_t cx = x0; cx <= x1; cx++) for (int64_t cz = z0; cz <= z1; cz++) segGrid[segCell(cx, cz)].push_back(gi);
      }
    }
  }
  struct StreetPt { double d, x, z; };
  // game.ts:2063 streetPoint: the nearest point of a rideable street to any vertex of a footprint
  StreetPt streetPoint(const Flat& ring) const {
    ensure();
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (size_t i = 0; i < ring.size(); i += 2) { x0 = jsMin(x0, ring[i]); x1 = jsMax(x1, ring[i]); z0 = jsMin(z0, ring[i + 1]); z1 = jsMax(z1, ring[i + 1]); }
    StreetPt best{INFINITY, ring[0], ring[1]};
    std::set<size_t> seen;
    for (int64_t cx = (int64_t)std::floor(x0 / STREET_CELL); cx <= (int64_t)std::floor(x1 / STREET_CELL); cx++)
      for (int64_t cz = (int64_t)std::floor(z0 / STREET_CELL); cz <= (int64_t)std::floor(z1 / STREET_CELL); cz++) {
        auto it = segGrid.find(segCell(cx, cz));
        if (it == segGrid.end()) continue;
        for (size_t gi : it->second) {
          if (!seen.insert(gi).second) continue;
          const Seg& g = segs[gi];
          if (jsMin(g.ax, g.bx) > x1 + STREET_REACH || jsMax(g.ax, g.bx) < x0 - STREET_REACH || jsMin(g.az, g.bz) > z1 + STREET_REACH || jsMax(g.az, g.bz) < z0 - STREET_REACH) continue;
          const double dx = g.bx - g.ax, dz = g.bz - g.az;
          const double q = dx * dx + dz * dz, l2 = (q == 0 || std::isnan(q)) ? 1e-9 : q;
          for (size_t i = 0; i < ring.size(); i += 2) {
            const double t = jsMax(0, jsMin(1, ((ring[i] - g.ax) * dx + (ring[i + 1] - g.az) * dz) / l2));
            const double d = jsHypot({g.ax + dx * t - ring[i], g.az + dz * t - ring[i + 1]});
            if (d < best.d) { best.d = d; best.x = g.ax + dx * t; best.z = g.az + dz * t; }
          }
        }
      }
    return best;
  }

  // game.ts:2118 buildingsNear over the prepared tiles
  std::vector<BuildingRef> buildingsNear(double x, double z, double r) const {
    ensure();
    std::vector<BuildingRef> out;
    for (size_t ti = 0; ti < tiles.size(); ti++) {
      const Box4& q = tileBox[ti];
      if (x < q.x0 - (r + 60) || x > q.x1 + (r + 60) || z < q.z0 - (r + 60) || z > q.z1 + (r + 60)) continue;  // no first point in the tile is within r + 60 (an empty box is skipped too)
      for (const PackedBuilding& b : tiles[ti].buildings) {
      if ((b.minHeight ? *b.minHeight : 0) > 1 || b.ring.size() < 6) continue;
      if (jsHypot({b.ring[0] - x, b.ring[1] - z}) > r + 60) continue;
      BuildingRef o;
      o.id = b.id; o.ring = &b.ring;
      o.height = b.height ? *b.height : ((b.levels && *b.levels != 0) ? *b.levels * 3.2 : 10);
      o.baseY = b.baseY ? *b.baseY : heightAt(b.ring[0], b.ring[1]);
      out.push_back(o);
      }
    }
    return out;
  }
  // game.ts:2107 nameAt: the nearest named street on the ride graph (by the edges' first points, f32 as the columns hold them)
  std::optional<std::string> nameAt(double x, double z) const {
    const ride::RideEdge* bestE = nullptr; double bd = 0;
    for (const ride::RideEdge& e : rides.edgeList) {
      const double d = jsHypot({(double)(float)e.points[0].x - x, (double)(float)e.points[0].z - z});
      if (d >= 250 || (bestE && d >= bd)) continue;
      if (!e.name.empty()) { bestE = &e; bd = d; }
    }
    return bestE ? std::optional<std::string>(bestE->name) : std::nullopt;
  }
  size_t junctionCells() const { return junctionGrid.size(); }
  size_t junctionCount() const { size_t n = 0; for (const auto& c : junctionGrid) n += c.second.size(); return n; }
  bool builtAt(double x, double z) const { return built.count({(int)std::floor(x / TILE), (int)std::floor(z / TILE)}) > 0; }  // game.ts:2106

  DeliveryWorld world() const {
    DeliveryWorld w;
    w.buildingsNear = [this](double x, double z, double r) { return buildingsNear(x, z, r); };
    w.junctionNear = [this](double x, double z, double r) { return junctionNear(x, z, r); };
    w.streetDistance = [this](const Flat& ring) { return streetPoint(ring).d; };
    w.builtAt = [this](double x, double z) { return builtAt(x, z); };
    w.nameAt = [this](double x, double z) { return nameAt(x, z); };
    return w;
  }

 private:
  std::map<std::pair<int, int>, std::vector<J>> junctionGrid;
  std::vector<Seg> segs;
  std::unordered_map<int64_t, std::vector<size_t>> segGrid;
  std::set<std::pair<int, int>> built;
};

/** The delivery game as the hands-off driver (game.ts:2111 `new Delivery`, :2193 routeTo, :2240 onDelivery, :4041 update). `setRoute` is the game's routeTo: a point = destination, none = clearRoute. */
class DeliveryDriver {
 public:
  Delivery delivery;
  DeliveryGlue& glue;
  std::function<void(std::optional<Point>)> setRoute;
  std::function<void(const DeliveryEvent&, std::optional<Point>)> onEvent;  // observer (tests, logs)
  int delivered = 0;
  struct Stats { long offers = 0, accepted = 0, pickups = 0, deliveries = 0, spoiled = 0, moved = 0, routes = 0; } stats;

  static DeliveryConfig config(const DeliveryGlue& g, const Json& index, const Profile& profile, const std::string& root, bool kitchens, std::optional<double> autoAccept,
                               bool onlyBuilt = false) {  // onlyBuilt: drop kitchens outside the baked tiles (a mini bake: unreachable, the rider would circle at the graph's edge)
    DeliveryConfig c;
    const Projection pr(LatLon{index["origin"]["lat"].n, index["origin"]["lon"].n});
    if (!ride::NO_MOTORWAY) c.crossings = crossingsOf(profile.places<places::DeliveryCrossings>(), pr);   // (over the Bay Bridge, a motorway)
    c.autoAccept = autoAccept;
    if (kitchens) c.sources = kitchensFor(root, profile.traffic.kitchens, pr);
    if (onlyBuilt) c.sources.erase(std::remove_if(c.sources.begin(), c.sources.end(), [&](const Source& k) { return !g.builtAt(k.x, k.z); }), c.sources.end());
    return c;
  }
  DeliveryDriver(DeliveryGlue& g, DeliveryConfig c, double seed) : delivery(g.world(), std::move(c), seed), glue(g) { delivery.level = levelFor(0); }

  static int levelFor(int n) { return std::min(5, 1 + n / 3); }  // game.ts:2150 (5 = DELIVERY_DEFAULTS.levels.length)

  // game.ts:2193 routeTo
  void routeTo(const Stop* s) {
    std::optional<Point> dest;
    if (s) { const auto p = glue.streetPoint(s->ring); dest = Point{p.x, p.z}; stats.routes++; }
    if (setRoute) setRoute(dest);
    lastDest = dest;
  }
  std::optional<Point> lastDest;

  // game.ts:2240 onDelivery
  void onDelivery(const std::vector<DeliveryEvent>& evs) {
    for (const DeliveryEvent& ev : evs) {
      switch (ev.kind) {
        case DeliveryEvent::offer: stats.offers++; lastDest.reset(); break;
        case DeliveryEvent::accepted: stats.accepted++; routeTo(&ev.job.pickup); break;
        case DeliveryEvent::pickedUp: stats.pickups++; routeTo(&ev.job.dropoff); break;
        case DeliveryEvent::stopMoved:
          if (ev.dropoffStop || delivery.phase == Phase::toPickup) { stats.moved++; routeTo(ev.dropoffStop ? &ev.job.dropoff : &ev.job.pickup); }
          else lastDest.reset();
          break;
        case DeliveryEvent::forfeit: case DeliveryEvent::spoiled: case DeliveryEvent::eaten:
          if (ev.kind == DeliveryEvent::spoiled) stats.spoiled++;
          routeTo(nullptr); break;
        case DeliveryEvent::delivered:
          routeTo(nullptr);
          delivered++; stats.deliveries++;
          delivery.level = levelFor(delivered);
          break;
        default: lastDest.reset(); break;
      }
      if (onEvent) onEvent(ev, lastDest);
    }
  }
  // game.ts:4041
  void update(double dt, Point at, bool hold) { if (!hold) onDelivery(delivery.update(dt, at)); }
  void collided() { onDelivery(delivery.collided()); }  // :4085, :4147

  /** wire to a RiderFrame (game.ts routeTo: destination, tour = null, deliveryRouted, replan / clearRoute) and a GameLoop (`deliver`, `collided` hooks) */
  void attach(ride::RiderFrame& frame) {
    setRoute = [&frame](std::optional<Point> p) {
      if (!p) { frame.deliveryRouted = false; frame.clearRoute(); return; }
      frame.destination = *p; frame.tour.reset(); frame.deliveryRouted = true; frame.replan();
    };
  }
  template <class Loop> void attach(Loop& loop) {
    attach(loop.frame);
    loop.deliver = [this](double dt, Point at, bool hold, double) { update(dt, at, hold); };
    loop.collided = [this]() { collided(); };
  }
};

}  // namespace game
}  // namespace geo
