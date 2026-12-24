// Port of the train engine in src/render/life.ts (rails, trains, stops, the street cars as obstacles) + the region stocks'
// numbers (render/rolling-stock.ts, sf/trains.ts SF_STOCK, paris/trains.ts PARIS_STOCK). No Babylon: the pools are the renderer's
// (Godot: trams_port.cpp), the sim here only needs what a pool's `push` never changed. Line-by-line, `// life.ts:N` tags.
// Namespace geo::sim.
// PORT-ONLY (marked): `dropTile` / tombstoned rails, so tile streaming can forget a line (the TS rails are append-only).
#pragma once
#include <array>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#include "common.hpp"
#include "free_watch.hpp"
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../terrain.hpp"
#include "../tune.hpp"

namespace geo {
namespace sim {

using Rgb = std::array<double, 3>;

// PORT-ONLY: the car the rider sits in (TransitLoop says which), those before it on its track, and the one that comes for him when he stands at a stop. Every other car keeps the stock's speed.
TUNE(double, TR_TRAM, 13.6);         // m/s, streetcar and tram with the rider aboard
TUNE(double, TR_CABLE, 7);           // m/s, cable car, up as down
TUNE(double, TR_GONDOLA, 4.5);       // m/s, gondola and funicular, for everybody
TUNE(double, TR_START, 1.5);         // m/s2 away from a stop
TUNE(double, TR_BRAKE, 1.3);         // m/s2 to a stop, to a bend, behind a car
TUNE(double, TR_BRAKE_SOFT, 1.8);    // m/s2 at most for a stop or a bend, with the rider aboard
TUNE(double, TR_BRAKE_HARD, 5);      // m/s2, somebody steps before it
TUNE(double, TR_BEND, 1.8);          // m/s2 sideways in a bend, at most
TUNE(double, TR_STOP_S, 6);        // s at a stop
TUNE(double, TR_END_S, 5);           // s at the end of the line
TUNE(double, TR_SPIN_S, 6);          // s a single car takes to turn round at the end of its line, in sight
TUNE(double, TR_PAST_V, 1.2);        // m/s, no more, while a car pushes on past what will not go
TUNE(double, TR_PAST_S, 8);          // s it does so before it looks again
TUNE(double, TR_BOARD_S, 4);         // s at most that a car still stands once the rider has got on, whatever it stood for
TUNE(double, TR_SKIP, 0.8);         // share of stops where nobody gets on or off
TUNE(double, TR_SKIP_MOST, 900);     // m, further than this it does not go without a stop
TUNE(double, TR_WAY, 150);           // m of track before the rider's car that people and cars look at
TUNE(double, TR_CLEAR, 300);         // m: cars this far before it on its track run on without stopping, a little faster
TUNE(double, TR_CLEAR_MORE, 1.12);   // times its speed
TUNE(double, TR_PATIENCE, 4);        // s it stands behind something in the street, then it goes on past
TUNE(double, TR_PEOPLE_SEE, 24);     // m: people on the track further off than this are taken to be gone when it comes
TUNE(double, TR_PEOPLE_BESIDE, 0.45); // m closer than the others it goes past people beside the track
TUNE(double, TR_BRAKE_PEOPLE, 3.5);  // m/s2 it can count on when somebody is on the track
TUNE(double, TR_AIR, 0.1);           // m of air it wants between itself and a car
TUNE(double, TR_LAST, 10);           // s behind something that will not go: then on past it after all (counted: Trains::forced)
TUNE(double, TR_BESIDE, 0.6);        // m closer than the others it goes past a car that made way
TUNE(double, TR_AHEAD, 270);         // m of track looked up before it (braking, stops, lights)
TUNE(double, TR_JOIN_BLEND, 8);       // m before and after the join of two ways over which the step between them (up to JOIN_M) is taken up
TUNE(double, TR_CALL_AFTER, 3);      // s standing by a stop: from then on a car comes
TUNE(double, TR_CALL_NEAR, 40);      // m from the stop
TUNE(double, TR_CALL_REACH, 55);     // m: the car that came for him takes him on from this far (it stands up to 13 m from the stop)
TUNE(double, TR_CALL_MOST, 520);     // m: a car nearer than this along the track is sent; else one is set down out of the way
TUNE(double, TR_CALL_PUT, 330);      // m up the track where it is set down
TUNE(double, TR_CALL_S, 14);         // s it stands for him

// ---- the stock (rolling-stock.ts TrainKind / RegionStock) ----
enum class VariantFor { None, California, ParisMain };
struct TrainVariant {  // one model of a kind: the base is variants[0]; pitch/shadow/liveries already resolved (life.ts:199 `models`)
  double pitch = 0;
  std::array<double, 3> shadow{};
  std::vector<Rgb> liveries;  // empty: the kind's colour
  bool head = false, tail = false;
  int model = 0, livery = 0;  // renderer's body id (which mesh) and which PCC livery; see trams_port.cpp
};
struct TrainKind {
  int cars = 1;
  double pitch = 0, speed = 0;
  Rgb colour{1, 1, 1};
  std::array<double, 3> shadow{};
  int capacity = 0;
  std::optional<double> deck;
  bool stops = false;
  VariantFor variantFor = VariantFor::None;
  std::vector<TrainVariant> variants;  // base first
};
struct RegionStock {
  std::optional<TrainKind> rail, metro, tram, cable, light, gondola;  // stockPools order [rail, metro, tram, cable, light, gondola]
  double minLine = 60;
};

// ---- the region's variantFor (sf/trains.ts:336 californiaLine, paris/trains.ts:408 parisMainLine) ----
inline std::optional<int> variantForOf(VariantFor f, const std::vector<ProfPt>& points) {
  if (f == VariantFor::None) return std::nullopt;
  if (f == VariantFor::California) {  // sf/trains.ts:336
    if (points.size() < 2) return std::nullopt;
    int near = 0;
    for (const auto& p : points) if (std::fabs(p.z + 90) < 70) near++;
    const double dx = std::fabs(points.back().x - points[0].x), dz = std::fabs(points.back().z - points[0].z);
    return (double)near / (double)points.size() > 0.8 && dx > 2 * dz ? 1 : 0;
  }
  // paris/trains.ts:408
  if (points.size() < 2) return std::nullopt;
  double length = 0;
  for (size_t i = 1; i < points.size(); i++) length += jsHypot({points[i].x - points[i - 1].x, points[i].z - points[i - 1].z});
  const ProfPt a = points[0], b = points.back();
  const double h0 = std::fabs(std::floor(a.x * 0.37 + a.z * 0.61 + b.x * 0.23 + b.z * 0.89));
  const int h = (int)std::fmod(h0, 97.0);
  static const int V_z2n = 0, V_inoui = 1, V_ouigo = 2, V_francilien = 3, V_mi09 = 4, V_regiolis = 5;
  static const int longPick[8] = {V_inoui, V_francilien, V_inoui, V_z2n, V_ouigo, V_mi09, V_inoui, V_regiolis};
  static const int shortPick[6] = {V_z2n, V_francilien, V_mi09, V_francilien, V_regiolis, V_z2n};
  return length >= 1000 ? longPick[h % 8] : shortPick[h % 6];
}

// ---- the stocks ----
// model ids (the renderer's): 0 generic carriage, 1 PCC (liveries 0..5 via colour), 2 Peter Witt, 3 cable car (Powell), 4 California car, 5 Muni LRV, 6 Citadis
// (mid/head/tail by the variant's head/tail flags), 7 gondola cabin, 8 metro car, 9 Z2N, 10.. other main-line units.
inline TrainVariant mkVar(double pitch, std::array<double, 3> shadow, std::vector<Rgb> liv, int model, bool head = false, bool tail = false) {
  TrainVariant v; v.pitch = pitch; v.shadow = shadow; v.liveries = std::move(liv); v.model = model; v.head = head; v.tail = tail; return v;
}
// sf/trains.ts:704 SF_STOCK over rolling-stock.ts DEFAULT_STOCK (:73)
inline RegionStock stockSF() {
  RegionStock s;
  s.minLine = 60;
  {  // rail: Caltrain's kiss cars, a cab at each end
    TrainKind k; k.cars = 4; k.pitch = 26.3; k.speed = 18; k.colour = {1, 1, 1}; k.shadow = {26, 3.0, 4.3}; k.capacity = 80;
    k.variants.push_back(mkVar(26.3, {26, 3.0, 4.3}, {}, 0, true, true));
    s.rail = k;
  }
  s.metro = std::nullopt;
  {  // tram: the F-line, a PCC per livery then a Peter Witt (shadow 13.8, 2.5, 3.3)
    TrainKind k; k.cars = 1; k.pitch = 15; k.speed = 6.5; k.deck = 0.95; k.colour = {1, 1, 1}; k.shadow = {14.2, 2.7, 3.2}; k.capacity = 12; k.stops = true;
    k.variants.push_back(mkVar(15, {14.2, 2.7, 3.2}, {}, 1));
    for (int i = 1; i < 6; i++) { k.variants.push_back(mkVar(15, {14.2, 2.7, 3.2}, {}, 1)); k.variants.back().livery = i; }  // PCC_LIVERIES[1..5]
    k.variants.push_back(mkVar(15, {13.8, 2.5, 3.3}, {}, 2));
    s.tram = k;
  }
  {  // cable
    TrainKind k; k.cars = 1; k.pitch = 9.5; k.speed = 4.2; k.deck = 0.78; k.colour = {0.5, 0.12, 0.12}; k.shadow = {8.4, 2.5, 3.3}; k.capacity = 24; k.stops = true;
    k.variantFor = VariantFor::California;
    const std::vector<Rgb> liv = {{0.5, 0.12, 0.12}, {0.5, 0.12, 0.12}, {0.2, 0.3, 0.5}, {0.5, 0.12, 0.12}, {0.24, 0.38, 0.3}};
    k.variants.push_back(mkVar(9.5, {8.4, 2.5, 3.3}, liv, 3));
    k.variants.push_back(mkVar(10, {9.2, 2.5, 3.3}, {{0.48, 0.12, 0.12}}, 4));
    s.cable = k;
  }
  {  // gondola
    TrainKind k; k.cars = 1; k.pitch = 6; k.speed = 1.8; k.deck = 0.5; k.colour = {1, 1, 1}; k.shadow = {5.4, 4.2, 3.8}; k.capacity = 2; k.stops = true;
    k.variants.push_back(mkVar(6, {5.4, 4.2, 3.8}, {}, 7));
    s.gondola = k;
  }
  {  // light
    TrainKind k; k.cars = 2; k.pitch = 23.2; k.speed = 11; k.deck = 0.95; k.colour = {0.82, 0.83, 0.85}; k.shadow = {23, 2.7, 3.4}; k.capacity = 24; k.stops = true;
    k.variants.push_back(mkVar(23.2, {23, 2.7, 3.4}, {}, 5));
    s.light = k;
  }
  return s;
}
// paris/trains.ts:445 PARIS_STOCK (the rail kind has no street run: drawn from its variants' numbers, models later)
inline RegionStock stockParis() {
  RegionStock s;
  s.minLine = 400;
  {
    TrainKind k; k.cars = 5; k.pitch = 24.3; k.speed = 16; k.colour = {0.93, 0.93, 0.94}; k.shadow = {24, 3.4, 3.4}; k.capacity = 40; k.variantFor = VariantFor::ParisMain;
    k.variants.push_back(mkVar(24.3, {24, 3.4, 3.4}, {}, 9, true, true));
    k.variants.push_back(mkVar(37.4, {37.4, 3.3, 3.4}, {{0.88, 0.89, 0.91}}, 10, true, true));
    k.variants.push_back(mkVar(37.4, {37.4, 3.3, 3.4}, {{0.16, 0.6, 0.86}}, 11, true, true));
    k.variants.push_back(mkVar(22.4, {22.4, 3.5, 3.4}, {{0.76, 0.78, 0.8}, {0.72, 0.74, 0.77}}, 12, true, true));
    k.variants.push_back(mkVar(22.4, {22.4, 3.3, 3.4}, {{0.94, 0.94, 0.95}}, 13, true, true));
    k.variants.push_back(mkVar(22.4, {22.4, 3.4, 3.4}, {{0.7, 0.72, 0.74}}, 14, true, true));
    s.rail = k;
  }
  {
    TrainKind k; k.cars = 5; k.pitch = 15.2; k.speed = 11; k.colour = {0.94, 0.94, 0.95}; k.shadow = {15, 2.6, 2.6}; k.capacity = 40; k.stops = true;
    k.variants.push_back(mkVar(15.2, {15, 2.6, 2.6}, {}, 8, true, true));
    s.metro = k;
  }
  {
    TrainKind k; k.cars = 4; k.pitch = 8.3; k.speed = 7; k.colour = {0.93, 0.94, 0.95}; k.shadow = {8.3, 2.8, 2.8}; k.capacity = 48;
    k.variants.push_back(mkVar(8.3, {8.3, 2.8, 2.8}, {}, 6, true, true));
    s.tram = k;
  }
  {
    TrainKind k; k.cars = 1; k.pitch = 10; k.speed = 1.2; k.deck = 0.5; k.colour = {1, 1, 1}; k.shadow = {9, 2.6, 3.2}; k.capacity = 2; k.stops = true;
    k.variants.push_back(mkVar(10, {9, 2.6, 3.2}, {}, 7));
    s.gondola = k;
  }
  return s;
}

// ---- the trains ----
struct TrainRailIn {  // CityPackage['rails'] element, what addRails reads
  double id = 0;
  std::string kind;
  bool cable = false, light = false, funicular = false, gondola = false, disused = false;
  std::vector<double> points;                      // flat x,z
  std::optional<std::vector<double>> heights;
};
struct TransitBody { std::string id; double x = 0, z = 0, y = 0, heading = 0, speed = 0, len = 0, wid = 0; int kind = 0; double pitch = 0; int seed = 0; };
struct TrackDir { std::optional<int> dir; double d = 0, lane = 0; bool keep = false; };  // life.ts:168 trackDirection's answer (dir nullopt = null)
struct Obst { double x = 0, z = 0, len = 4.4, wid = 1.9, v = 0, heading = 0; };                              // a vehicle / walker as the trains look for them
struct TrainInfo { int id = 0, kind = 0; double x = 0, z = 0, y = 0, heading = 0, v = 0, wait = 0; int stops = 0; };

class Trains {
 public:
  struct Rail {
    std::vector<ProfPt> points; double length = 0; int kind = 0; std::optional<std::vector<double>> heights; std::vector<double> stops;
    bool dead = false;                  // PORT-ONLY: tombstoned (dropTile)
    std::set<std::string> tiles;        // PORT-ONLY: the tiles that brought a piece of it
    int fixed = 2; double askAt = -1e9;  // PORT-ONLY (network): the way it runs: 2 not known yet, 0 either
    std::vector<double> ids;            // PORT-ONLY: every OSM way joined into it
  };
  struct Train {  // life.ts:163
    int rail = 0; double s = 0; int dir = 1; double speed = 0, v = 0, wait = 0, last = 0; int variant = 0;
    double held = 0; double byX = 0, byZ = 0; bool byRider = false; double seenY = NAN; int fixed = 2;     // 2 = undefined (not asked yet), 0 = null, +1/-1
    double shift = 0; std::optional<double> spin;
    // PORT-ONLY (Trains::network): the way it came and the way it goes on, [behind, ahead]; metres since its last stop; its first line (the livery)
    struct Link { int rail = -1; int dir = 1; double enter = 0; };   // enter: where on that rail the join lies
    Link back; std::array<double, 3> rest{0, 0, 0}; /* with `shift`, after a line's end: what the track beside ends short, and its height */ double joinAt = 0; /* where on its own way the join to `back` lies */ std::vector<Link> path; double still = 0, stoodAt = -1e9; bool ended = false; double askedAt = -1e9; int role = 0; char lim = 0;   // lim: what its speed is held down by: s stop, b bend or the end, c car, w walker, t tram, r the rider, 0 nothing
      // path: the ways ahead; ended: no way beyond the last; role: Role
    double since = 1e9; int home = -1; double turnBy = M_PI /* how far it turns at a line's end: the track beside is not quite parallel */, cross = 0;   // cross: metres of a crossover still to run
    int stopsMade = 0;
  };

  // PORT-ONLY: the street lines are one net. A car runs on from way to way over the joins, stops at the stops, and at a line's end stands, then goes back on the track beside (or its own); it lies on its rails (no `shift`).
  // Off (the golden tests): life.ts as it is, a car to every way, which waits at a one-way way's end as long as somebody looks.
  bool network = true;
  static constexpr double JOIN_M = 2, JOIN_COS = 0.6, SPACE_M = 180, NET_MIN_M = 150, CROSS_M = 30, BESIDE_M = 16, END_WAIT = 12, STOP_GAP = 60, RAIL_Y = 0.195;
  RegionStock stock;
  std::vector<Rail> rails;
  std::vector<Train> trains;
  std::vector<TransitBody> transitBodies;
  bool riderAboard = false; int forced = 0;   // PORT-ONLY: times his car went on past something after all (the last way out: must stay 0)
  bool lineEnd = false;   // PORT-ONLY: his car (of more than one part) stands at the end of its line and will change ends: he gets off first (transit_loop.hpp)
  /** how far a car that turns round on the spot still stands off its way: body, rider and camera all by this */
  static double spun(const Train& t) { const double s = t.spin.value_or(0); if (s >= 0) return s; const double x = jsMin(1, -s / M_PI); return -t.turnBy * x * x * (3 - 2 * x); }
  double netHeading(const Train& t) const { const Point a = netAt(t, 0); const auto e0 = netTry(t, 2), b0 = netTry(t, -2); const Point e = e0 ? *e0 : a, b = b0 ? *b0 : a; return jsAtan2(e.x - b.x, e.z - b.z) + spun(t); }
  int riderCar = -1; bool askOff = false;   // PORT-ONLY: the car he sits in; he wants off: it stops at the next stop
  TramWay rideWay;                          // PORT-ONLY: the same from behind its tail, for people and cars to get out of its way
  std::vector<Point> wayAhead;              // PORT-ONLY: the track before his car, a point every 8 m: what drives there makes way (Traffic::clearWay)
  enum Role { Plain = 0, Mine = 1, Clear = 2, Called = 3 };
  const FreeWatch* watch = nullptr;  // PORT-ONLY: a free rider (free_watch.hpp): seen with his height and where he is going, and never waited for longer than TRAM_RELEASE
  std::function<std::optional<TrackDir>(const std::vector<ProfPt>&)> trackDirection;  // game.ts:1720; null function = none
  std::function<double(double, double)> heightAt;                                       // the terrain's, or empty (0)
  std::vector<Point> stations;                                                           // the métro viaduct's
  std::vector<Point> tramStops;

  explicit Trains(RegionStock s = stockSF(), std::vector<Point> stations_ = {}) : stock(std::move(s)), stations(std::move(stations_)) {}

  // life.ts:197 stockPools[kind]
  const TrainKind* kindOf(int k) const {
    const std::optional<TrainKind>* a[6] = {&stock.rail, &stock.metro, &stock.tram, &stock.cable, &stock.light, &stock.gondola};
    return k >= 0 && k < 6 && a[k]->has_value() ? &**a[k] : nullptr;
  }

  // life.ts:242 addStops
  void addStops(const std::vector<Point>& points) {
    for (const Point& p : points) {
      bool have = false;
      for (const Point& q : tramStops) if (std::fabs(q.x - p.x) < 0.5 && std::fabs(q.z - p.z) < 0.5) { have = true; break; }
      if (have) continue;
      tramStops.push_back(p);
      for (Rail& r : rails) {
        if (r.dead || r.kind == 1 || r.kind == 0 || !kindOf(r.kind) || !stopsAt(r.kind)) continue;
        const auto s = stopAlong(r.points, p, 12);
        if (s) { r.stops.push_back(*s); std::sort(r.stops.begin(), r.stops.end()); }
      }
    }
  }

  // life.ts:304 addRails (`tile`: PORT-ONLY, which tile brought them, for dropTile)
  void addRails(const std::vector<TrainRailIn>& in, const std::string& tile = "") {
    const size_t from = rails.size();
    for (const TrainRailIn& r : in) {
      if ((r.kind == "subway" && !r.heights) || railIds.count(r.id)) {
        // PORT-ONLY: a rail already running that this tile files again keeps its tile held
        auto it = idRail.find(r.id);
        if (it != idRail.end() && !tile.empty()) rails[it->second].tiles.insert(tile);
        continue;
      }
      if (r.disused) continue;
      const int kind = r.gondola || (r.funicular && r.heights) ? 5 : r.kind == "tram" ? (r.cable && kindOf(3) ? 3 : r.light && kindOf(4) ? 4 : 2) : r.kind == "subway" ? 1 : 0;
      if (!kindOf(kind)) continue;
      railIds.insert(r.id);
      std::vector<ProfPt> points;
      for (size_t i = 0; i + 1 < r.points.size(); i += 2) points.push_back({r.points[i], r.points[i + 1]});
      double length = 0;
      for (size_t i = 1; i < points.size(); i++) length += jsHypot({points[i].x - points[i - 1].x, points[i].z - points[i - 1].z});
      const bool net = network && kind >= 2 && kind <= 4; if (net ? length < 0.5 : length < stock.minLine && kind != 5) continue;
      std::vector<double> stops;
      if (kind == 5) { stops.push_back(0.5); stops.push_back(length - 0.5); }
      else if (stopsAt(kind)) {
        if (kind == 1) { for (const Point& st : stations) { const auto s = stopAlong(points, st, 40); if (s) stops.push_back(*s); } }
        else { for (const Point& st : tramStops) { const auto s = stopAlong(points, st, 12); if (s) stops.push_back(*s); } }
        std::sort(stops.begin(), stops.end());
      }
      if (!net && !r.heights && kind >= 2 && kind <= 4 && joinRail(points, length, kind, r.id, tile)) continue;
      Rail rr; rr.points = std::move(points); rr.length = length; rr.kind = kind; rr.heights = r.heights; rr.stops = std::move(stops);
      rr.ids.push_back(r.id);
      if (!tile.empty()) rr.tiles.insert(tile);
      idRail[r.id] = (int)rails.size();
      rails.push_back(std::move(rr));
    }
    // life.ts:351 ONE TRAIN TO A BUNDLE OF TRACK
    struct Mid { double x, z, dx, dz; };
    auto mid = [](const Rail& r) {
      const ProfPt a = r.points[0], b = r.points.back(), m = r.points[(size_t)std::floor((double)r.points.size() / 2)];
      const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
      return Mid{m.x, m.z, (b.x - a.x) / L, (b.z - a.z) / L};
    };
    std::vector<Mid> trained;
    for (const Train& t : trains) { const Rail& r = rails[t.rail]; if (!r.dead && r.kind == 0) trained.push_back(mid(r)); }
    for (size_t i = from; i < rails.size(); i++) {
      Rail& r = rails[i];
      if (r.kind == 0) {
        const Mid m = mid(r);
        bool beside = false;
        for (const Mid& o : trained) if (jsHypot({o.x - m.x, o.z - m.z}) < 45 && std::fabs(o.dx * m.dx + o.dz * m.dz) > 0.9) { beside = true; break; }
        if (beside) continue;
        trained.push_back(m);
      }
      if (network && r.kind >= 2 && r.kind <= 4 && !roomFor((int)i)) continue;
      const TrainKind& k = *kindOf(r.kind);
      const double speed = r.kind == 0 ? k.speed * (0.8 + (double)(i % 3) * 0.2) : k.speed;
      const int n = (int)k.variants.size();
      const auto chosen = variantForOf(k.variantFor, r.points);
      const int variant = chosen ? (int)jsMax(0, jsMin(n - 1, *chosen)) : (int)(i % (size_t)n);
      Train t; t.rail = (int)i;
      t.s = std::fmod((double)i * 137.0, r.length);  // `(i * 137) % r.length` (JS % on doubles)
      t.dir = i % 2 ? 1 : -1; t.speed = speed; t.v = speed; t.wait = 0; t.last = -1; t.variant = variant; t.home = (int)i; if (network && r.kind >= 2 && r.kind <= 4) t.s = r.length / 2;
      trains.push_back(t);
    }
  }

  // PORT-ONLY: the tile `tile` is gone. A line with no tile left is tombstoned (and may come back as a new rail with its tiles).
  void dropTile(const std::string& tile) {
    for (size_t i = 0; i < rails.size(); i++) {
      Rail& r = rails[i];
      if (r.dead) continue;
      r.tiles.erase(tile);
      if (!r.tiles.empty()) continue;
      r.dead = true;
      for (double id : r.ids) { railIds.erase(id); idRail.erase(id); }
      r.points.clear(); r.points.shrink_to_fit(); r.stops.clear(); r.heights.reset(); r.length = 0;
    }
    // the stops a gone tile brought stay: they are tiny and a returning line matches them again
  }
  size_t liveRails() const { size_t n = 0; for (const Rail& r : rails) if (!r.dead) n++; return n; }

  // life.ts:399 trainInfo / :431 train
  std::optional<TrainInfo> train(int id) const {
    if (id < 0 || id >= (int)trains.size()) return std::nullopt;
    const Train& t = trains[id];
    const Rail& r = rails[t.rail];
    if (r.dead) return std::nullopt;
    Point p = along(r.points, t.s);
    const Point q = along(r.points, jsMax(0, jsMin(r.length, t.s - t.dir * 5)));
    if (t.shift != 0) { const double h = jsAtan2(p.x - q.x, p.z - q.z); p.x += jsCos(h) * t.shift; p.z -= jsSin(h) * t.shift; }
    const double s = jsMax(0, jsMin(r.length, t.s));
    const double y = r.heights ? profileAt(r.points, &*r.heights, s).y : (heightAt ? heightAt(p.x, p.z) : 0);
    const auto* kd = kindOf(r.kind);
    if (onNet(r)) { const Point a = netAt(t, 0); p = a; return TrainInfo{id, r.kind, a.x, a.z, netY(t, 0) + RAIL_Y + (kd && kd->deck ? *kd->deck : 0.9), netHeading(t), t.v, t.wait, (int)r.stops.size()}; }
    return TrainInfo{id, r.kind, p.x, p.z, y + 0.25 + (kd && kd->deck ? *kd->deck : 0.9), jsAtan2(p.x - q.x, p.z - q.z), t.v, t.wait, (int)r.stops.size()};
  }
  std::vector<TrainInfo> trainInfo() const {
    std::vector<TrainInfo> out;
    for (size_t i = 0; i < trains.size(); i++) { auto t = train((int)i); if (t) out.push_back(*t); }
    return out;
  }
  struct CarPoint { double x, z, y, heading; };
  // life.ts:411 carPoint: a point on a car's floor
  std::optional<CarPoint> carPoint(int id, double ahead, double side) const {
    if (id < 0 || id >= (int)trains.size()) return std::nullopt;
    const Train& t = trains[id];
    const Rail& r = rails[t.rail];
    const auto c = train(id);
    if (!c) return std::nullopt;
    const double h = c->heading;
    auto railY = [&](double q) {
      const double qq = jsMax(0, jsMin(r.length, q));
      if (r.heights) return profileAt(r.points, &*r.heights, qq).y;
      const Point a = along(r.points, qq);
      return heightAt ? heightAt(a.x, a.z) : 0.0;
    };
    const auto* kd = kindOf(r.kind);
    const double deck = kd && kd->deck ? *kd->deck : 0.9;
    if (onNet(r)) return CarPoint{c->x + jsSin(h) * ahead + jsCos(h) * side, c->z + jsCos(h) * ahead - jsSin(h) * side, netY(t, ahead * jsCos(spun(t))) + RAIL_Y + deck, h};
    return CarPoint{c->x + jsSin(h) * ahead + jsCos(h) * side, c->z + jsCos(h) * ahead - jsSin(h) * side,
                    railY(t.s + t.dir * ahead) + 0.25 + deck, h};
  }

  // life.ts:560 the trains block of Life.update. vehicles / walkers: what is on the street (at, size); `at`: the rider; focus: where is being looked at.
  // `nearOnly` (PORT-ONLY, 0 = off): trains further than this from the focus are not stepped for their obstacles (a mobile cap; parity runs use 0).
  void update(double dt, const std::vector<Obst>& vehicles, const std::vector<Obst>& walkers, Point at, Point focus, double drawRange = 420) {
    // the cars as they stood last frame (life.ts:565)
    const std::vector<TransitBody> others = transitBodies;
    transitBodies.clear(); clock += dt; if (network) roles(dt, at);
    for (size_t ti = 0; ti < trains.size(); ti++) {
      Train& t = trains[ti];
      Rail& rail = rails[t.rail];
      if (rail.dead) continue;
      const TrainKind& k = *kindOf(rail.kind);
      const TrainVariant& vp = k.variants[t.variant];
      const double trainLen = (k.cars - 1) * vp.pitch;
      const bool street = rail.kind >= 2 && rail.kind <= 4;
      const bool net = onNet(rail); if (net) plan(t);
      if (t.wait > 0) {
        t.wait -= dt; t.still += dt;   // (one clock for the stop and what stands before it afterwards)
      } else {
        const bool fast = net && t.role != Plain; const double cruise = cruiseOf(t, rail);
        double brake = INFINITY;
        if (net) brake = netStop(t, trainLen / 2); else
        for (double st : rail.stops) {
          const double atS = st + t.dir * (trainLen / 2);
          const double ahead = (atS - t.s) * t.dir;
          if (ahead >= -0.5 && ahead < brake && std::fabs(atS - t.last) > 1) brake = ahead;
        }
        const double A = net ? +TR_BRAKE : 0.9;
        double target = jsMin(cruise, std::sqrt(2 * A * jsMax(0, brake))); t.lim = target < cruise ? 's' : 0; if (fast) { const double b = bendsAndEnd(t, A); if (b < target) { target = b; t.lim = 'b'; } }
        const double patience = fast && riderAboard && t.role == Mine ? +TR_LAST : fast ? +TR_PATIENCE : watch && t.byRider ? TRAM_RELEASE : 20;
        if (fast && riderAboard && t.role == Mine) { t.still = t.v < 0.3 ? t.still + dt : 0; if (t.still > 3) t.stoodAt = clock; if (t.still > TR_LAST && t.held < patience) t.held = patience; }   // (standing for whatever reason, `held` begun anew or not: it goes)
        if (street && t.held < patience) {
          Point head0 = along(rail.points, t.s);
          const Point h0 = along(rail.points, jsMax(0, jsMin(rail.length, t.s + t.dir * 3)));
          const double fx = h0.x - head0.x, fz = h0.z - head0.z;
          const double fl = jsOr1(jsHypot({fx, fz}));
          const double ux = fx / fl, uz = fz / fl;
          if (t.shift != 0) { head0.x += uz * t.shift; head0.z -= ux * t.shift; }
          const double halfLen = vp.shadow[0] / 2;
          const double halfWid = vp.shadow[1] / 2;
          const double look = halfLen + 4 + (t.v * t.v) / (2 * A);
          char who = 0, by = 0, byFree = 0; double gap = INFINITY, free = INFINITY; const double wide = net ? jsMax(40, look + 8) : 40, wideT = net ? jsMax(60, look + 16) : 60;   // free: the speed that keeps clear of what goes the same way
          struct PP { double x, z, d; };
          std::vector<PP> path;
          for (double d = 0; d <= look + 6; d += net && d > 20 ? 2 : 1) {
            if (net) { const Point p = netAt(t, d); path.push_back({p.x, p.z, d}); continue; } const double sd = jsMax(0, jsMin(rail.length, t.s + t.dir * d));
            Point p = along(rail.points, sd);
            const Point q = along(rail.points, jsMax(0, jsMin(rail.length, sd + t.dir * 1)));
            const double qx = q.x - p.x, qz = q.z - p.z, ql = jsOr1(jsHypot({qx, qz}));
            if (t.shift != 0) { p.x += (qz / ql) * t.shift; p.z -= (qx / ql) * t.shift; }
            path.push_back({p.x, p.z, d});
          }
          // a vehicle as it stands, with its length and the way it points (a car across the track is as wide as it is long)
          const auto carBefore = [&](const Obst& v) {
            double sw = 0; if (t.role == Mine) if (const auto a = rideWay.at({v.x, v.z}, 9)) sw = a->swing * 0.8;   // (its ends stand out in a bend)
            for (size_t k = 1; k < path.size(); k++) {
              const PP &p = path[k - 1], &q = path[k]; if (q.d < halfLen * 0.5) continue; const double l = jsHypot({q.x - p.x, q.z - p.z}); if (l < 0.3) continue; const double px = (q.x - p.x) / l, pz = (q.z - p.z) / l, f = (v.x - p.x) * px + (v.z - p.z) * pz, lat = (v.x - p.x) * pz - (v.z - p.z) * px;
              const double c = std::fabs(jsSin(v.heading) * px + jsCos(v.heading) * pz), s = std::sqrt(jsMax(0, 1 - c * c)), el = v.len / 2 * c + v.wid / 2 * s, et = v.wid / 2 * c + v.len / 2 * s;
              if (std::fabs(lat) > halfWid + et + TR_AIR + sw || f < -el - 0.1 || f > l + el + 0.1) continue; const double g = p.d + f - halfLen - el; if (g < -el * 2) continue;
              const double lead = v.v * (jsSin(v.heading) * px + jsCos(v.heading) * pz); if (lead > 0.5) { const double w = std::sqrt(lead * lead + 2 * A * jsMax(0, g - 2)); if (w < free) { free = w; byFree = 'c'; } if (g > 2) return; } if (g < gap) { gap = g; by = 'c'; t.byX = v.x; t.byZ = v.z; } return;
            }
          };
          auto consider = [&](double x, double z, double hl, double hw, double lead = 0) {
            for (const PP& p : path) {
              if (p.d < halfLen * 0.5) continue;
              if (fast && who == 'w' && p.d > halfLen + TR_PEOPLE_SEE) return;
              if (jsHypot({x - p.x, z - p.z}) < halfWid + jsMin(hw, hl) + 0.3 - (fast ? who == 'c' ? +TR_BESIDE : who == 'w' ? +TR_PEOPLE_BESIDE : 0 : 0)) { const double g = p.d - halfLen - hl * 0.5; if (fast && who == 'w') { const double f = std::sqrt(2 * TR_BRAKE_PEOPLE * jsMax(0, g - 1.5)); if (f < free) { free = f; byFree = who; } if (g > 2) return; } else if (lead > 0.5) { const double f = std::sqrt(lead * lead + 2 * A * jsMax(0, g - 4)); if (f < free) { free = f; byFree = who; } if (g > 4) return; } if (g < gap) { gap = g; by = who; } return; }
            }
          };
          if (watch) {
            const FreeWatch& w = *watch; const Box& b = w.box; t.byRider = false;
            if (!riderAboard && w.rider.on && w.level(std::isfinite(t.seenY) ? std::optional<double>(t.seenY) : std::nullopt)) for (double s : FREE_LOOK_T) if (s == 0 || !w.standing()) consider(b.x + w.vx * s, b.z + w.vz * s, b.halfLen, b.halfWid + 0.15);
            t.byRider = gap < INFINITY;
          } else if (!riderAboard) consider(at.x, at.z, 0.9, 0.3);
          who = 'c'; for (const Obst& v : vehicles) if (std::fabs(v.x - head0.x) < wide && std::fabs(v.z - head0.z) < wide) if (fast) carBefore(v); else consider(v.x, v.z, v.len / 2, v.wid / 2, net ? v.v * (jsSin(v.heading) * ux + jsCos(v.heading) * uz) : 0);
          who = 'w'; for (const Obst& w : walkers) if (std::fabs(w.x - head0.x) < 30 && std::fabs(w.z - head0.z) < 30) consider(w.x, w.z, 0.3, 0.3);
          who = 't'; const std::string pre = std::to_string(ti) + ":";
          for (const TransitBody& o : others) {
            if (o.id.compare(0, pre.size(), pre) == 0 || std::fabs(o.x - head0.x) > wideT || std::fabs(o.z - head0.z) > wideT) continue;
            if (net) { if (jsCos(o.heading - jsAtan2(ux, uz)) < -0.5) continue; consider(o.x, o.z, o.len / 2, o.wid / 2 - 0.6, o.speed * jsCos(o.heading - jsAtan2(ux, uz))); continue; }   // (the one on the track beside passes)
            consider(o.x, o.z, o.len / 2, o.wid / 2);
          }
          if (gap < INFINITY) { const double g = std::sqrt(2 * A * jsMax(0, gap - 1.5)); if (g < target) { target = g; t.lim = by; } }
          if (free < target) { target = free; t.lim = byFree; }
          t.held = target < 0.2 && gap < INFINITY ? t.held + dt : 0;
        } else if (t.held >= patience) {
          if (fast && target > TR_PAST_V) { target = TR_PAST_V; t.lim = 'p'; }   // (it creeps past: whoever is there has time to step aside)
          if (fast && t.role == Mine && riderAboard && t.held < patience + dt * 1.5) forced++; t.held = t.held + dt;
          if (t.held > patience + (watch && t.byRider && !fast ? TRAM_PAST : fast ? +TR_PAST_S : 4)) t.held = 0;
        }
        t.v = t.v < target ? jsMin(target, t.v + (net ? +TR_START : A) * dt) : net ? jsMax(target, t.v - (t.role == Mine && (t.lim == 's' || t.lim == 'b' || !t.lim) ? +TR_BRAKE_SOFT : +TR_BRAKE_HARD) * dt) : target;
        if (brake < 0.4 && t.v < 0.5) {
          t.wait = network && rail.kind == 5 ? (t.role == Called ? 1.5 : +TR_STOP_S) : fast ? (t.role == Called ? +TR_CALL_S : +TR_STOP_S) : rail.kind == 1 ? 18 + (double)(t.rail % 4) * 3 : 8 + (double)(t.rail % 3) * 3;
          t.last = t.s + t.dir * brake;
          t.v = 0; t.since = 0; t.stopsMade++;
        }
        const double step = jsMax(t.v, brake < INFINITY && !(fast && t.held > 0 && t.held < patience) && !(watch && t.held > 0 && t.held < patience) ? 0.3 : 0) * dt;
        t.s += t.dir * step; t.since += step; t.cross = jsMax(0, t.cross - step);
      }
      // a street track runs one way
      if (street && !net && t.fixed == 2 && trackDirection) {
        const auto d = trackDirection(rail.points);
        if (d) {
          t.fixed = d->dir ? *d->dir : 0;
          if (d->dir) t.dir = *d->dir;
          const double off = jsMax(d->lane, vp.shadow[1] / 2 + 0.2);
          t.shift = d->keep ? 0 : off - d->d;
        }
      }
      if (net) { if (t.s < 0 || t.s > rail.length) netEnd(t, focus); }
      else if (t.s < 0 || t.s > rail.length) {
        if (t.fixed == 1 || t.fixed == -1) {
          const double start = t.fixed > 0 ? 0 : rail.length;
          const Point end = along(rail.points, jsMax(0, jsMin(rail.length, t.s)));
          const Point begin = along(rail.points, start);
          if (jsHypot({end.x - focus.x, end.z - focus.z}) > 160 && jsHypot({begin.x - focus.x, begin.z - focus.z}) > 160) { t.s = start; t.last = -1; t.spin = 0; }
          else {
            t.s = jsMax(0, jsMin(rail.length, t.s)); t.wait = 2;
            if (rail.kind == 3) t.spin = jsMin(M_PI, t.spin.value_or(0) + dt * M_PI / 8);
          }
        } else {
          t.dir = -t.dir; t.s = jsMax(0, jsMin(rail.length, t.s)); t.last = network && rail.kind == 5 && std::fabs(t.last - t.s) < 3 ? t.s : -1;   // (a gondola that has stood at this station does not stand there again)
         
          if (rail.kind == 3) { t.spin = -M_PI; t.wait = jsMax(t.wait, 9); }
        }
      }
      if (t.spin && *t.spin < 0) t.spin = jsMin(0, *t.spin + dt * M_PI / (net ? +TR_SPIN_S : 8));
      if (rails[t.rail].dead) continue;
      const Point head = along(rails[t.rail].points, t.s);
      if (jsHypot({head.x - focus.x, head.z - focus.z}) > drawRange) continue;
      for (int c = 0; c < k.cars; c++) {
        if (net) {
          const double d = -c * vp.pitch, half = vp.shadow[0] / 2; const auto f = netTry(t, d + 2), b = netTry(t, d - 2), m = netTry(t, d); if (!m) continue;
          const Point a = b ? *b : *m, e = f ? *f : *m; const double heading = jsAtan2(e.x - a.x, e.z - a.z) + spun(t), yF = netY(t, d + half), yB = netY(t, d - half), pitch = -jsAtan2(yF - yB, 2 * half); t.seenY = (yF + yB) / 2;
          transitBodies.push_back({std::to_string(ti) + ":" + std::to_string(c), m->x, m->z, (yF + yB) / 2, heading, t.wait > 0 ? 0 : t.v, vp.shadow[0], vp.shadow[1], rail.kind, pitch, (int)(ti * 31 + c)});
          if (drawn) drawn(ti, c, *m, heading, pitch, RAIL_Y + (yF + yB) / 2, rail.kind, t.variant, t.home);
          continue;
        }
        const double s = t.s - t.dir * c * vp.pitch;
        if (s < 0 || s > rail.length) continue;
        Point p = along(rail.points, s);
        const double s0 = jsMax(0, jsMin(rail.length - 4, s - 2));
        const Point a = along(rail.points, s0);
        const Point b = along(rail.points, s0 + 4);
        const double heading = (t.dir > 0 ? jsAtan2(b.x - a.x, b.z - a.z) : jsAtan2(a.x - b.x, a.z - b.z)) + t.spin.value_or(0);
        if (t.shift != 0) { p.x += jsCos(heading) * t.shift; p.z -= jsSin(heading) * t.shift; }
        auto railY = [&](double q) {
          const double qq = jsMax(0, jsMin(rail.length, q));
          if (rail.heights) return profileAt(rail.points, &*rail.heights, qq).y;
          const Point g = along(rail.points, qq);
          return heightAt ? heightAt(g.x, g.z) : 0.0;
        };
        const double half = vp.shadow[0] / 2;
        const double yF = railY(s + t.dir * half);
        const double yB = railY(s - t.dir * half);
        const double pitch = rail.kind == 5 ? 0 : -jsAtan2(yF - yB, 2 * half);
        if (street) t.seenY = (yF + yB) / 2;
        if (street) transitBodies.push_back({std::to_string(ti) + ":" + std::to_string(c), p.x, p.z, (yF + yB) / 2, heading, t.wait > 0 ? 0 : t.v, vp.shadow[0], vp.shadow[1], rail.kind, pitch, (int)(ti * 31 + c)});
        if (drawn) drawn(ti, c, p, heading, pitch, 0.25 + (yF + yB) / 2, rail.kind, t.variant, t.rail);
      }
    }
  }
  // the renderer's hook (Godot): one call per car in range. Left empty by the golden.
  std::function<void(size_t train, int car, Point p, double heading, double pitch, double y, int kind, int variant, int rail)> drawn;

  // life.ts:456 along
  static Point along(const std::vector<ProfPt>& points, double s) {
    if (s <= 0) return {points[0].x, points[0].z};
    double acc = 0;
    for (size_t i = 1; i < points.size(); i++) {
      const double dx = points[i].x - points[i - 1].x, dz = points[i].z - points[i - 1].z;
      const double d = jsHypot({dx, dz});
      if (acc + d >= s) {
        const double t = d == 0 ? 0 : (s - acc) / d;
        return {points[i - 1].x + dx * t, points[i - 1].z + dz * t};
      }
      acc += d;
    }
    return {points.back().x, points.back().z};
  }
  // life.ts:753 stopAlong
  static std::optional<double> stopAlong(const std::vector<ProfPt>& points, Point st, double within) {
    double bd = within, bs = -1, acc = 0;
    for (size_t i = 1; i < points.size(); i++) {
      const ProfPt a = points[i - 1], b = points[i];
      const double l = jsHypot({b.x - a.x, b.z - a.z});
      const double t = l > 0 ? jsMax(0, jsMin(1, ((st.x - a.x) * (b.x - a.x) + (st.z - a.z) * (b.z - a.z)) / (l * l))) : 0;
      const double d = jsHypot({a.x + (b.x - a.x) * t - st.x, a.z + (b.z - a.z) * t - st.z});
      if (d < bd) { bd = d; bs = acc + t * l; }
      acc += l;
    }
    if (bs >= 0) return bs;
    return std::nullopt;
  }

  /** PORT-ONLY: a point of its way d metres before it, over the joins; none where no track is known */
  /** a car of several parts that comes to the end of its line within m: it is not offered until it has changed ends (he would be set down again at once) */
  // PORT-ONLY: the stops still ahead of a car of several parts, over the joins, and where its line ends (nothing for one car, which goes on for ever)
  std::vector<Point> aheadStops(int id) {
    std::vector<Point> out; if (id < 0 || id >= (int)trains.size()) return out; const Train& t = trains[id]; const Rail& r0 = rails[t.rail]; if (r0.dead || !onNet(r0) || !kindOf(r0.kind) || kindOf(r0.kind)->cars < 2) return out;
    int rail = t.rail, dir = t.dir; double s = t.s;
    for (int n = 0; n < 60; n++) { const Rail& r = rails[rail]; for (double q : r.stops) if ((q - s) * dir > 5) out.push_back(along(r.points, q)); const auto next = follow(rail, dir, (unsigned)(t.home * 7 + t.stopsMade)); if (next.rail < 0 || rails[next.rail].dead) { out.push_back(along(r.points, dir > 0 ? r.length : 0)); break; } rail = next.rail; dir = next.dir; s = next.enter; }
    return out;
  }
  /** the car that is on its way to the rider who stands at a stop (-1: none) */
  int calledCar() const { return called; }
  /** test aid (GP_SEATLOG): why no car comes */
  std::string callLog(Point at) const {
    double ds = 1e9, dc = 1e9; int near = -1; for (const Point& q : tramStops) ds = jsMin(ds, jsHypot({q.x - at.x, q.z - at.z})); size_t live = 0; for (const Rail& r : rails) live += !r.dead && (r.kind == 2 || r.kind == 3);
    double dr = 1e9; int rk = -1; for (const Rail& r : rails) if (!r.dead && (r.kind == 2 || r.kind == 3)) if (const auto s = stopAlong(r.points, at, jsMin(dr, 200))) { const Point p = along(r.points, *s); dr = jsHypot({p.x - at.x, p.z - at.z}); rk = r.kind; }
    for (size_t i = 0; i < trains.size(); i++) { const Rail& r = rails[trains[i].rail]; if (r.dead || (r.kind != 2 && r.kind != 3)) continue; const Point p = netAt(trains[i], 0); const double d = jsHypot({p.x - at.x, p.z - at.z}); if (d < dc) { dc = d; near = (int)i; } }
    const Train* c = called >= 0 ? &trains[called] : near >= 0 ? &trains[near] : nullptr; char b[260]; std::snprintf(b, sizeof b, "at %.1f,%.1f stood %.0f stops %zu nearest %.0f m, line %.0f m kind %d, lines %zu cars %zu nearest %.0f m, called %d to go %.0f m: v %.1f wait %.0f held %.0f by %c", at.x, at.z, stood, tramStops.size(), ds, dr, rk, live, trains.size(), dc, called, c && called >= 0 ? toCall(*c) : -1.0, c ? c->v : 0, c ? c->wait : 0, c ? c->held : 0, c && c->lim ? c->lim : '-'); return b;
  }
  bool endsWithin(int id, double m) const { if (id < 0 || id >= (int)trains.size()) return false; const Train& t = trains[id]; const Rail& r = rails[t.rail]; return !r.dead && onNet(r) && kindOf(r.kind) && kindOf(r.kind)->cars > 1 && t.ended && left(t) < m; }
  std::optional<Point> ahead(int id, double d) const { if (id < 0 || id >= (int)trains.size() || rails[trains[id].rail].dead || !onNet(rails[trains[id].rail])) return std::nullopt; return d > left(trains[id]) ? std::nullopt : netTry(trains[id], d); }

 private:
  // ---- PORT-ONLY: the net
  double clock = 0;
  bool stopsAt(int kind) const { return kindOf(kind)->stops || (network && kind == 2); }   // (Paris's trams stop too)
  bool onNet(const Rail& r) const { return network && r.kind >= 2 && r.kind <= 4; }
  /** which way a line runs; asked again while its street is not there yet */
  int runs(int i) { Rail& r = rails[i]; if (r.fixed == 2 && trackDirection && clock - r.askAt > 4) { r.askAt = clock; if (const auto d = trackDirection(r.points)) r.fixed = d->dir ? *d->dir : 0; } return r.fixed == 2 ? 0 : r.fixed; }
  static Point dirAt(const Rail& r, double s, int dir) { const Point a = along(r.points, jsMax(0, s - 1.5)), b = along(r.points, jsMin(r.length, s + 1.5)); const double l = jsOr1(jsHypot({b.x - a.x, b.z - a.z})); return {dir * (b.x - a.x) / l, dir * (b.z - a.z) / l}; }
  /** the line that goes on where this one ends (going dir), or none; the allowed ways first, then one by chance where the track forks */
  Train::Link follow(int i, int dir, unsigned luck) {
    const Rail& r = rails[i]; const double e = dir > 0 ? r.length : 0; const Point p = along(r.points, e), u = dirAt(r, e, dir); std::vector<std::pair<double, Train::Link>> c;
    for (size_t j = 0; j < rails.size(); j++) {
      const Rail& q = rails[j]; if ((int)j == i || q.dead || q.kind != r.kind) continue; const ProfPt a = q.points[0]; if (std::fabs(a.x - p.x) > q.length + JOIN_M || std::fabs(a.z - p.z) > q.length + JOIN_M) continue;
      const auto s = stopAlong(q.points, p, JOIN_M); if (!s) continue;
      for (int d : {1, -1}) { if ((d > 0 ? q.length - *s : *s) < 1) continue; const Point v = dirAt(q, *s, d); const double k = u.x * v.x + u.z * v.z; if (k < JOIN_COS) continue; const int f = runs((int)j); c.push_back({k + (f == -d ? -2 : 0), {(int)j, d, *s}}); }
    }
    if (c.empty()) return {}; double best = -9; for (auto& q : c) best = jsMax(best, q.first); std::vector<Train::Link> o; for (auto& q : c) if (q.first > best - 0.25) o.push_back(q.second); return o[luck % o.size()];
  }
  void plan(Train& t) {
    if (t.fixed == 2) { const int f = runs(t.rail); if (f) t.dir = f; t.fixed = 0; }
    const Rail& r = rails[t.rail]; if (t.back.rail >= 0 && rails[t.back.rail].dead) t.back = {};
    for (size_t i = 0; i < t.path.size(); i++) if (rails[t.path[i].rail].dead) { t.path.resize(i); t.ended = false; break; }
    double got = left(t); const double want = t.role == Mine ? +TR_AHEAD : t.role == Called ? TR_CALL_MOST + 60 : 110;
    if (t.ended && clock - t.askedAt > 1) t.ended = false;   // (its street may have come in since)
    while (got < want && !t.ended && t.path.size() < 40) { const Train::Link f = t.path.empty() ? Train::Link{t.rail, t.dir, 0} : t.path.back(); const Train::Link n = follow(f.rail, f.dir, (unsigned)(t.home * 7 + t.stopsMade + (int)t.path.size())); t.askedAt = clock; if (n.rail < 0) { t.ended = true; break; } t.path.push_back(n); got += room(n); }
  }
  double room(const Train::Link& l) const { const Rail& q = rails[l.rail]; return l.dir > 0 ? q.length - l.enter : l.enter; }
  /** metres of track known before it */
  double left(const Train& t) const { const Rail& r = rails[t.rail]; double d = t.dir > 0 ? r.length - t.s : t.s; for (auto& l : t.path) { if (rails[l.rail].dead) break; d += room(l); } return d; }
  /** which way `over` metres past the end of its own lies on, and where; false: past what is known (the last known place) */
  bool beyond(const Train& t, double over, int& rail, double& z) const {
    rail = -1; for (auto& l : t.path) { if (rails[l.rail].dead) break; rail = l.rail; const double m = room(l); if (over <= m) { z = l.enter + l.dir * over; return true; } over -= m; z = l.enter + l.dir * m; } return false;
  }
  double cruiseOf(const Train& t, const Rail& r) const {
    if (!network) return t.speed; if (r.kind == 5) return TR_GONDOLA * (t.role == Called ? 2 : 1); if (t.role == Plain || r.kind < 2 || r.kind > 4) return t.speed;
    return jsMax(t.speed, r.kind == 3 ? +TR_CABLE : +TR_TRAM) * (t.role == Clear ? +TR_CLEAR_MORE : 1);
  }
  /** the speed from which it can still slow down for the bends before it and for the end of the track */
  double bendsAndEnd(const Train& t, double A) const {
    double v = INFINITY; const double L = 10, far = 20 + t.v * t.v / (2 * A), end = left(t); if (t.ended && end < far + 20) v = jsMax(0.6, std::sqrt(2 * A * jsMax(0, end - 1)));
    Point a = netAt(t, -L), b = netAt(t, 0); for (double d = 0; d <= far; d += L) { const Point c = netAt(t, d + L); const double ux = b.x - a.x, uz = b.z - a.z, wx = c.x - b.x, wz = c.z - b.z; if (jsHypot({ux, uz}) > 1 && jsHypot({wx, wz}) > 1) { const double turn = std::fabs(jsAtan2(ux * wz - uz * wx, ux * wx + uz * wz)); if (turn > 0.06 && turn < 1.5) { const double w = jsMax(3.5, std::sqrt(TR_BEND * L / turn)); v = jsMin(v, std::sqrt(w * w + 2 * A * jsMax(0, d - L / 2))); } } a = b; b = c; }
    return v;
  }
  /** who runs fast: the rider's car, those before it on its track; and when he stands at a stop, one that comes for him */
  Point stoodAt{1e9, 1e9}, callAt{1e9, 1e9}; double stood = 0, putAt = -1e9; int called = -1;
  int boarded = -1;   // the car he got into
  void roles(double dt, Point at) {
    if (!riderAboard) boarded = -1;
    for (Train& t : trains) t.role = Plain; wayAhead.clear(); rideWay.p.clear();
    if (riderAboard && riderCar >= 0 && riderCar < (int)trains.size() && !rails[trains[riderCar].rail].dead) {
      stood = 0; called = -1; Train& me = trains[riderCar]; me.role = Mine; if (riderCar != boarded) { boarded = riderCar; lineEnd = false; me.wait = jsMin(me.wait, jsMax(+TR_BOARD_S, -me.spin.value_or(0) / M_PI * TR_SPIN_S)); me.held = me.still = 0; me.stoodAt = -1e9; } if (!onNet(rails[me.rail])) return; const int kind = rails[me.rail].kind;
      layWay(me); std::vector<Point>& way = wayAhead; if (way.size() < 2) return;
      for (size_t i = 0; i < trains.size(); i++) { Train& t = trains[i]; if ((int)i == riderCar || rails[t.rail].dead || rails[t.rail].kind != kind) continue; const Point p = along(rails[t.rail].points, t.s); if (jsHypot({p.x - way[0].x, p.z - way[0].z}) > TR_CLEAR + 10) continue; const Point u = dirAt(rails[t.rail], t.s, t.dir);
        for (size_t k = 1; k < way.size(); k++) if (jsHypot({p.x - way[k].x, p.z - way[k].z}) < 5 && u.x * (way[k].x - way[k - 1].x) + u.z * (way[k].z - way[k - 1].z) > 2) { t.role = Clear; t.wait = jsMin(t.wait, 1.5); break; } }
      return;
    }
    if (riderAboard) return;
    if (jsHypot({at.x - stoodAt.x, at.z - stoodAt.z}) > 3) { stoodAt = at; stood = 0; called = -1; } else stood += dt; if (stood < TR_CALL_AFTER) return;
    for (Train& t : trains) { const Rail& r = rails[t.rail]; if (!r.dead && r.kind == 5) for (int e = 0; e < 2; e++) { const ProfPt& p = e ? r.points.back() : r.points[0]; if (jsHypot({p.x - at.x, p.z - at.z}) < 35 && std::fabs(t.s - (e ? r.length : 0)) > 3) t.role = Called; } }
    double bd = TR_CALL_NEAR; bool have = false; for (const Point& q : tramStops) { const double d = jsHypot({q.x - at.x, q.z - at.z}); if (d < bd) { bd = d; callAt = q; have = true; } } if (!have) return;
    if (called >= 0) { Train& t = trains[called]; if (rails[t.rail].dead || (t.wait <= 0 && toCall(t) == INFINITY)) called = -1; else { t.role = Called; if (onNet(rails[t.rail]) && t.wait <= 0) layWay(t); return; } }   // (gone by without him: the next one)
    if (clock - putAt < 2) return; putAt = clock;
    double best = TR_CALL_MOST; for (size_t i = 0; i < trains.size(); i++) { Train& t = trains[i]; const Rail& r = rails[t.rail]; if (r.dead || (r.kind != 2 && r.kind != 3)) continue; const Point p = along(r.points, t.s); if (jsHypot({p.x - callAt.x, p.z - callAt.z}) > TR_CALL_MOST) continue; t.role = Called; plan(t); const double d = toCall(t); t.role = Plain; if (d < best) { best = d; called = (int)i; } }
    if (called < 0) called = setDown(); if (called >= 0) trains[called].role = Called;
  }
  /** the track before the rider's car, or the one that comes for him: people and cars get out of its way */
  void layWay(const Train& me) {
    { const TrainKind& k = *kindOf(rails[me.rail].kind); const TrainVariant& vp = k.variants[me.variant]; const double h = vp.shadow[0] / 2, tail = (k.cars - 1) * vp.pitch + h + 1; rideWay.nose = tail + h; rideWay.half = vp.shadow[1] / 2; rideWay.more = jsMin(4, jsMax(0, me.held - 0.8) * 1.2); rideWay.v = me.wait > 1.5 ? 0 : jsMax(me.v, 3); for (double d = -tail; d <= TR_WAY; d += TramWay::STEP) { const auto p = netTry(me, d); rideWay.p.push_back(p ? *p : Point{NAN, NAN}); if (!p && d > h + 8) break; } rideWay.fill(); rideWay.bends(h); }
    for (double d = 0; d <= TR_CLEAR; d += 8) { const auto p = netTry(me, d); if (!p) break; wayAhead.push_back(*p); }
  }
  /** metres along its way to the stop where he stands */
  double toCall(const Train& t) const { double best = INFINITY; eachStop(t, [&](double d, const Rail& r, double st) { if (d < 0 || d >= best) return; const Point p = along(r.points, st); if (jsHypot({p.x - callAt.x, p.z - callAt.z}) < 13) best = d; }); return best; }
  /** the ways up the track from metre s of way i, against dir: every way that ends where this one begins, as deep as it takes to come `go` metres back. The first found that far, else the longest. path: the links from there to the stop's way */
  struct Up { int rail = -1; double s = 0; int dir = 1; double back = 0; std::vector<Train::Link> path; };
  void upFrom(int i, double s, int dir, double go, double got, std::vector<Train::Link>& links, Up& best, int& looks) {
    const Rail& r = rails[i]; const double room = dir > 0 ? s : r.length - s;
    if (got + room >= go) { best = {i, s - dir * (go - got), dir, go, {links.rbegin(), links.rend()}}; return; }
    if (got + room > best.back + 1) best = {i, dir > 0 ? 0 : r.length, dir, got + room, {links.rbegin(), links.rend()}};
    if (links.size() >= 30) return; const double e = dir > 0 ? 0 : r.length; const Point p = along(r.points, e), u = dirAt(r, e, dir);
    for (size_t j = 0; j < rails.size() && best.back < go && --looks > 0; j++) {
      const Rail& q = rails[j]; if ((int)j == i || q.dead || q.kind != r.kind || q.length < 1) continue; bool been = false; for (auto& l : links) been |= l.rail == (int)j; if (been) continue;
      for (int d : {1, -1}) { const double z = d > 0 ? q.length : 0; const Point a = along(q.points, z); if (jsHypot({a.x - p.x, a.z - p.z}) > JOIN_M) continue; const Point v = dirAt(q, z, d); if (u.x * v.x + u.z * v.z < JOIN_COS || runs((int)j) == -d) continue;
        links.push_back({i, dir, e}); upFrom((int)j, z, d, go, got + room, links, best, looks); links.pop_back(); if (best.back >= go) return; }
    }
  }
  /** a car that nobody sees is set on the track that leads to the stop, a good way up it; its way down to the stop is given to it, so that it takes no other where the track forks */
  int setDown() {
    for (double put : {+TR_CALL_PUT, TR_CALL_PUT * 0.8, TR_CALL_PUT * 1.25}) for (double least : {put * 0.5, put * 0.3}) for (size_t i = 0; i < rails.size(); i++) {
      const Rail& r = rails[i]; if (r.dead || (r.kind != 2 && r.kind != 3)) continue; const auto s0 = stopAlong(r.points, callAt, 12); if (!s0) continue; const int f = runs((int)i);
      for (int dir : {1, -1}) {
        if (f == -dir) continue; Up up; std::vector<Train::Link> links; int looks = 4000; upFrom((int)i, *s0, dir, put, 0, links, up, looks); if (up.rail < 0 || up.back < least) continue;
        const int j = up.rail; const Point p = along(rails[j].points, up.s); bool taken = false; int use = -1;
        for (size_t k = 0; k < trains.size(); k++) { const Rail& q = rails[trains[k].rail]; if (q.dead) { if (use < 0 || !rails[trains[use].rail].dead) use = (int)k; continue; } const Point z = along(q.points, trains[k].s); if (jsHypot({z.x - p.x, z.z - p.z}) < 30) taken = true; if (use < 0 && q.kind == rails[j].kind && jsHypot({z.x - callAt.x, z.z - callAt.z}) > 600) use = (int)k; }
        if (taken) continue; Train t; t.rail = j; t.s = up.s; t.dir = up.dir; t.path = up.path; t.fixed = 0; t.speed = kindOf(rails[j].kind)->speed; t.last = -1; t.home = j; t.role = Called; t.variant = (int)((size_t)j % kindOf(rails[j].kind)->variants.size()); plan(t); if (toCall(t) == INFINITY) continue;
        if (use < 0) { use = (int)trains.size(); trains.push_back(t); } else trains[use] = t; return use;
      }
    }
    return -1;
  }
  static double crossed(const Train& t, double d) { const double k = jsMax(0, jsMin(1, (t.cross - d) / CROSS_M)); return t.cross > 0 ? k * k * (3 - 2 * k) : 0; }
  /** the ends of two ways that meet lie up to JOIN_M apart: both are bent towards the middle over TR_JOIN_BLEND metres, so that a car, its seat and its height run through. What to add d metres before it: x, height, z */
  std::array<double, 3> joinShift(const Train& t, double d) const {
    std::array<double, 3> o{0, 0, 0}; const auto yOf = [&](const Rail& q, double z, const Point& p) { return q.heights ? profileAt(q.points, &*q.heights, z).y : heightAt ? heightAt(p.x, p.z) : 0.0; };
    const auto add = [&](const Rail& a, double sa, const Rail& b, double sb, double w) {   // w: metres past the join
      const double L = jsMin(+TR_JOIN_BLEND, jsMin(a.length, b.length) / 2); if (!(w > -L && w < L)) return; const Point p = along(a.points, sa), q = along(b.points, sb); const double k = (w + L) / (2 * L), f = k * k * (3 - 2 * k) - (w >= 0 ? 1 : 0);
      o[0] += (q.x - p.x) * f; o[1] += (yOf(b, sb, q) - yOf(a, sa, p)) * f; o[2] += (q.z - p.z) * f;
    };
    const Rail& r = rails[t.rail]; if (t.back.rail >= 0 && !rails[t.back.rail].dead) add(rails[t.back.rail], t.back.enter, r, t.joinAt, (t.s - t.joinAt) * t.dir + d);
    double D = t.dir > 0 ? r.length - t.s : t.s; const Rail* a = &r; double sa = t.dir > 0 ? r.length : 0;
    for (auto& l : t.path) { const Rail& b = rails[l.rail]; if (b.dead || D - d > TR_JOIN_BLEND) break; add(*a, sa, b, l.enter, d - D); D += room(l); a = &b; sa = l.dir > 0 ? b.length : 0; }
    return o;
  }
  /** metres behind the join to the way it came from (0 or less: on its own way or before it) */
  double behindJoin(const Train& t, double d) const { return t.back.rail >= 0 && !rails[t.back.rail].dead ? -((t.s - t.joinAt) * t.dir + d) : -1; }
  /** the point d metres before (behind: negative) the middle of the first car, over the joins; none where there is no track */
  std::optional<Point> netTry(const Train& t, double d) const {
    const Rail& r = rails[t.rail]; const double s = t.s + t.dir * d; std::optional<Point> p; const double bj = behindJoin(t, d);
    if (bj <= 0 && s >= 0 && s <= r.length) p = along(r.points, s);
    else if (bj <= 0 && d > 0) { const double over = s < 0 ? -s : s - r.length; int j; double z = 0; const bool in = beyond(t, over, j, z); if (j >= 0 && (in || over < 60)) p = along(rails[j].points, z); else if (j < 0 && over < 0.5) p = along(r.points, s); }
    else { const bool on = false; const Train::Link& l = t.back; const double over = bj > 0 ? bj : s < 0 ? -s : s - r.length; if (l.rail >= 0 && !rails[l.rail].dead) { const Rail& q = rails[l.rail]; const double z = l.enter + (on ? l.dir : -l.dir) * over; if (z >= 0 && z <= q.length) p = along(q.points, z); else if (over < 60) p = along(q.points, z); } else if (over < 0.5) p = along(r.points, s); }
    if (p) { const auto o = joinShift(t, d); p->x += o[0]; p->z += o[2]; }
    if (p && t.cross > 0 && t.shift != 0) { const Point u = dirAt(r, jsMax(0, jsMin(r.length, s)), t.dir); const double k = jsMax(0, jsMin(1, (t.cross - d) / CROSS_M)), o = t.shift * k * k * (3 - 2 * k); p->x += u.z * o; p->z -= u.x * o; }
    if (p && t.cross > 0) { const double k = crossed(t, d); p->x += t.rest[0] * k; p->z += t.rest[2] * k; }
    return p;
  }
  Point netAt(const Train& t, double d) const { if (const auto p = netTry(t, d)) return *p; const Rail& r = rails[t.rail]; return along(r.points, jsMax(0, jsMin(r.length, t.s + t.dir * d))); }
  double netY(const Train& t, double d) const {
    const Rail& r = rails[t.rail]; const double s = t.s + t.dir * d; const Rail* q = &r; double z = jsMax(0, jsMin(r.length, s)); const double bj = behindJoin(t, d), dy = joinShift(t, d)[1] + t.rest[1] * crossed(t, d);
    if (bj > 0 || s < 0 || s > r.length) if (bj <= 0 && d > 0) { int j; double w = z; beyond(t, s < 0 ? -s : s - r.length, j, w); if (j >= 0) { q = &rails[j]; z = jsMax(0, jsMin(q->length, w)); } } else { const Train::Link& l = t.back; if (l.rail >= 0 && !rails[l.rail].dead) { q = &rails[l.rail]; z = jsMax(0, jsMin(q->length, l.enter - l.dir * (bj > 0 ? bj : s < 0 ? -s : s - r.length))); } }
    if (q->heights) return profileAt(q->points, &*q->heights, z).y + dy; const Point p = along(q->points, z); return heightAt ? heightAt(p.x, p.z) + dy : 0;
  }
  /** every stop on its way: metres from it (behind: negative), the way it lies on and where */
  template <class F> void eachStop(const Train& t, F&& see) const {
    const Rail& r = rails[t.rail]; for (double st : r.stops) see((st - t.s) * t.dir, r, st);
    double e = t.dir > 0 ? r.length - t.s : t.s; for (auto& l : t.path) { const Rail& q = rails[l.rail]; if (q.dead) break; for (double st : q.stops) if ((st - l.enter) * l.dir >= 0) see(e + (st - l.enter) * l.dir, q, st); e += room(l); }
    if (t.back.rail >= 0 && !rails[t.back.rail].dead) { e = t.dir > 0 ? t.s : r.length - t.s; for (double st : rails[t.back.rail].stops) if ((t.back.enter - st) * t.back.dir >= 0) see(-e - (t.back.enter - st) * t.back.dir, rails[t.back.rail], st); }
  }
  /** metres to the next stop, the middle of the train at the post; those within STOP_GAP of the last are the same stop. The rider's car leaves out those where nobody gets on or off */
  double netStop(const Train& t, double mid) const {
    double best = INFINITY; if (t.role == Clear) return best; const double need = t.role == Plain ? 0 : 0.8 * t.v * t.v / (2 * TR_BRAKE);
    eachStop(t, [&](double d, const Rail& r, double st) {
      d += mid; if (d < -0.5 || t.since + d <= STOP_GAP || d >= best || d < need - 0.5) return;
      if (t.role == Called) { const Point p = along(r.points, st); if (jsHypot({p.x - callAt.x, p.z - callAt.z}) > 13) return; }
      if (t.role == Mine && !askOff && t.since + d < TR_SKIP_MOST) { const Point p = along(r.points, st); const double h = std::sin(std::floor(p.x) * 12.9898 + std::floor(p.z) * 78.233 + t.stopsMade * 37.7) * 43758.5453; if (h - std::floor(h) < TR_SKIP) return; }
      best = jsMax(0, d);
    });
    return best;
  }
  /** past the end of a way: on over the join, or it is the line's end: it stands, then back on the track beside, or on its own */
  void netEnd(Train& t, Point focus) {
    const Rail& r = rails[t.rail]; const double e = t.s < 0 ? 0 : r.length, over = t.s < 0 ? -t.s : t.s - r.length;
    if (t.path.empty()) { const auto n = follow(t.rail, t.dir, (unsigned)(t.home * 7 + t.stopsMade)); if (n.rail >= 0) t.path.push_back(n); }
    if (!t.path.empty() && !rails[t.path[0].rail].dead) { const Train::Link n = t.path[0]; t.path.erase(t.path.begin()); t.back = {t.rail, t.dir, e}; t.joinAt = n.enter; t.rail = n.rail; t.dir = n.dir; t.s = jsMax(0, jsMin(rails[n.rail].length, n.enter + n.dir * over)); return; }
    const int cars = kindOf(r.kind) ? kindOf(r.kind)->cars : 1; if (t.role == Mine && riderAboard && cars > 1 && !lineEnd) { lineEnd = true; t.s = e; t.v = 0; t.since = 0; t.wait = 4; return; }   // (it changes ends when he is off, or after 4 s if he cannot get off)
    const Point p = along(r.points, e), u = dirAt(r, e, t.dir); int bi = -1, bd = 1; double bs = 0, off = 0, best = BESIDE_M;
    for (size_t j = 0; j < rails.size(); j++) {
      const Rail& q = rails[j]; if ((int)j == t.rail || q.dead || q.kind != r.kind || q.length < 20) continue; const auto s = stopAlong(q.points, p, best); if (!s) continue; const int f = runs((int)j);
      for (int d : {1, -1}) { const Point v = dirAt(q, *s, d), z = along(q.points, *s); if (f == -d || u.x * v.x + u.z * v.z > -0.8 || (d > 0 ? q.length - *s : *s) < 20) continue; best = jsHypot({z.x - p.x, z.z - p.z}); bi = (int)j; bd = d; bs = *s; off = (p.x - z.x) * v.z - (p.z - z.z) * v.x; }
    }
    t.s = e; const double was = netHeading(t), wasY = netY(t, 0); const Point from = netAt(t, 0); t.rest = {0, 0, 0}; if (bi >= 0) { t.rail = bi; t.dir = bd; t.s = bs; t.shift = off; t.cross = CROSS_M; } else { t.dir = -t.dir; t.s = e; t.shift = 0; t.cross = 0; }
    t.back = {}; t.path.clear(); if (bi >= 0) { const Point now = netAt(t, 0); const double nowY = netY(t, 0); t.rest = {from.x - now.x, wasY - nowY, from.z - now.z}; } t.ended = false; const bool stood = t.since < 60; t.v = 0; t.since = 0; const bool seen = jsHypot({p.x - focus.x, p.z - focus.z}) < 420; t.wait = !seen ? 1 : t.role == Mine ? (stood || clock - t.stoodAt < 20 ? 1.5 : +TR_END_S) : t.role == Plain ? END_WAIT : 2; if (cars == 1 && seen) { t.spin = 0; t.turnBy = std::remainder(netHeading(t) - was, 2 * M_PI); if (t.turnBy <= 0) t.turnBy += 2 * M_PI; t.spin = -M_PI; t.wait = jsMax(t.wait, +TR_SPIN_S); }
    if (t.role == Mine) lineEnd = false;
  }
  /** a car to about SPACE_M of track, and none on a stub that leads nowhere */
  bool roomFor(int i) {
    const Rail& r = rails[i]; if (r.length < 12) return false; const Point p = along(r.points, r.length / 2);
    for (const Train& t : trains) { const Rail& q = rails[t.rail]; if (q.dead || q.kind != r.kind) continue; const Point a = along(q.points, t.s); if (jsHypot({a.x - p.x, a.z - p.z}) < SPACE_M) return false; }
    double got = r.length; for (int d : {1, -1}) { int j = i, k = d; for (int n = 0; n < 12 && got < NET_MIN_M; n++) { const auto l = follow(j, k, 0); if (l.rail < 0) break; got += l.dir > 0 ? rails[l.rail].length - l.enter : l.enter; j = l.rail; k = l.dir; } } return got >= NET_MIN_M;
  }

  std::set<double> railIds;
  std::unordered_map<double, int> idRail;  // PORT-ONLY

  // life.ts:258
  bool joinRail(const std::vector<ProfPt>& points, double length, int kind, double id, const std::string& tile) {
    auto near = [](ProfPt a, ProfPt b) { return jsHypot({a.x - b.x, a.z - b.z}) < 1; };
    const ProfPt a0 = points[0], a1 = points.back();
    struct Hit { int i; bool atEnd; bool mineEnd; };
    std::vector<Hit> hits;
    for (size_t i = 0; i < rails.size(); i++) {
      const Rail& r = rails[i];
      if (r.dead || r.kind != kind || r.heights) continue;
      const ProfPt r0 = r.points[0], r1 = r.points.back();
      for (int m = 0; m < 2; m++) {
        const ProfPt p = m == 0 ? a0 : a1;
        if (near(p, r0)) hits.push_back({(int)i, false, m == 1});
        if (near(p, r1)) hits.push_back({(int)i, true, m == 1});
      }
    }
    if (hits.size() != 1) return false;
    const Hit h = hits[0];
    Rail& rail = rails[h.i];
    std::vector<ProfPt> rev(points.rbegin(), points.rend());
    const std::vector<ProfPt>& piece = h.atEnd ? (!h.mineEnd ? points : rev) : (h.mineEnd ? points : rev);
    if (h.atEnd) {
      for (size_t i = 1; i < piece.size(); i++) rail.points.push_back(piece[i]);
    } else {
      std::vector<ProfPt> np(piece.begin(), piece.end() - 1);
      np.insert(np.end(), rail.points.begin(), rail.points.end());
      rail.points = std::move(np);
      for (double& st : rail.stops) st += length;
      for (Train& t : trains) if (t.rail == h.i) { t.s += length; if (t.last >= 0) t.last += length; }
    }
    rail.length += length;
    if (kindOf(rail.kind) && kindOf(rail.kind)->stops) {
      rail.stops.clear();
      for (const Point& st : tramStops) { const auto sa = stopAlong(rail.points, st, 12); if (sa) rail.stops.push_back(*sa); }
      std::sort(rail.stops.begin(), rail.stops.end());
    }
    rail.ids.push_back(id);
    idRail[id] = h.i;
    if (!tile.empty()) rail.tiles.insert(tile);
    return true;
  }
};

}  // namespace sim
}  // namespace geo
