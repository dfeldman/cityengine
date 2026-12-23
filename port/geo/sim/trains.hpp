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

namespace geo {
namespace sim {

using Rgb = std::array<double, 3>;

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
struct Obst { double x = 0, z = 0, len = 4.4, wid = 1.9; };                              // a vehicle / walker as the trains look for them
struct TrainInfo { int id = 0, kind = 0; double x = 0, z = 0, y = 0, heading = 0, v = 0, wait = 0; int stops = 0; };

class Trains {
 public:
  struct Rail {
    std::vector<ProfPt> points; double length = 0; int kind = 0; std::optional<std::vector<double>> heights; std::vector<double> stops;
    bool dead = false;                  // PORT-ONLY: tombstoned (dropTile)
    std::set<std::string> tiles;        // PORT-ONLY: the tiles that brought a piece of it
    std::vector<double> ids;            // PORT-ONLY: every OSM way joined into it
  };
  struct Train {  // life.ts:163
    int rail = 0; double s = 0; int dir = 1; double speed = 0, v = 0, wait = 0, last = 0; int variant = 0;
    double held = 0; bool byRider = false; double seenY = NAN; int fixed = 2;     // 2 = undefined (not asked yet), 0 = null, +1/-1
    double shift = 0; std::optional<double> spin;
  };

  RegionStock stock;
  std::vector<Rail> rails;
  std::vector<Train> trains;
  std::vector<TransitBody> transitBodies;
  bool riderAboard = false;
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
        if (r.dead || r.kind == 1 || r.kind == 0 || !kindOf(r.kind) || !kindOf(r.kind)->stops) continue;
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
      if (length < stock.minLine && kind != 5) continue;
      std::vector<double> stops;
      if (kind == 5) { stops.push_back(0.5); stops.push_back(length - 0.5); }
      else if (kindOf(kind)->stops) {
        if (kind == 1) { for (const Point& st : stations) { const auto s = stopAlong(points, st, 40); if (s) stops.push_back(*s); } }
        else { for (const Point& st : tramStops) { const auto s = stopAlong(points, st, 12); if (s) stops.push_back(*s); } }
        std::sort(stops.begin(), stops.end());
      }
      if (!r.heights && kind >= 2 && kind <= 4 && joinRail(points, length, kind, r.id, tile)) continue;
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
      const TrainKind& k = *kindOf(r.kind);
      const double speed = r.kind == 0 ? k.speed * (0.8 + (double)(i % 3) * 0.2) : k.speed;
      const int n = (int)k.variants.size();
      const auto chosen = variantForOf(k.variantFor, r.points);
      const int variant = chosen ? (int)jsMax(0, jsMin(n - 1, *chosen)) : (int)(i % (size_t)n);
      Train t; t.rail = (int)i;
      t.s = std::fmod((double)i * 137.0, r.length);  // `(i * 137) % r.length` (JS % on doubles)
      t.dir = i % 2 ? 1 : -1; t.speed = speed; t.v = speed; t.wait = 0; t.last = -1; t.variant = variant;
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
    return CarPoint{c->x + jsSin(h) * ahead + jsCos(h) * side, c->z + jsCos(h) * ahead - jsSin(h) * side,
                    railY(t.s + t.dir * ahead) + 0.25 + deck, h};
  }

  // life.ts:560 the trains block of Life.update. vehicles / walkers: what is on the street (at, size); `at`: the rider; focus: where is being looked at.
  // `nearOnly` (PORT-ONLY, 0 = off): trains further than this from the focus are not stepped for their obstacles (a mobile cap; parity runs use 0).
  void update(double dt, const std::vector<Obst>& vehicles, const std::vector<Obst>& walkers, Point at, Point focus, double drawRange = 420) {
    // the cars as they stood last frame (life.ts:565)
    const std::vector<TransitBody> others = transitBodies;
    transitBodies.clear();
    for (size_t ti = 0; ti < trains.size(); ti++) {
      Train& t = trains[ti];
      Rail& rail = rails[t.rail];
      if (rail.dead) continue;
      const TrainKind& k = *kindOf(rail.kind);
      const TrainVariant& vp = k.variants[t.variant];
      const double trainLen = (k.cars - 1) * vp.pitch;
      const bool street = rail.kind >= 2 && rail.kind <= 4;
      if (t.wait > 0) {
        t.wait -= dt;
      } else {
        double brake = INFINITY;
        for (double st : rail.stops) {
          const double atS = st + t.dir * (trainLen / 2);
          const double ahead = (atS - t.s) * t.dir;
          if (ahead >= -0.5 && ahead < brake && std::fabs(atS - t.last) > 1) brake = ahead;
        }
        const double A = 0.9;
        double target = jsMin(t.speed, std::sqrt(2 * A * jsMax(0, brake)));
        const double patience = watch && t.byRider ? TRAM_RELEASE : 20;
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
          double gap = INFINITY;
          struct PP { double x, z, d; };
          std::vector<PP> path;
          for (double d = 0; d <= look + 6; d += 1) {
            const double sd = jsMax(0, jsMin(rail.length, t.s + t.dir * d));
            Point p = along(rail.points, sd);
            const Point q = along(rail.points, jsMax(0, jsMin(rail.length, sd + t.dir * 1)));
            const double qx = q.x - p.x, qz = q.z - p.z, ql = jsOr1(jsHypot({qx, qz}));
            if (t.shift != 0) { p.x += (qz / ql) * t.shift; p.z -= (qx / ql) * t.shift; }
            path.push_back({p.x, p.z, d});
          }
          auto consider = [&](double x, double z, double hl, double hw) {
            for (const PP& p : path) {
              if (p.d < halfLen * 0.5) continue;
              if (jsHypot({x - p.x, z - p.z}) < halfWid + jsMin(hw, hl) + 0.3) { gap = jsMin(gap, p.d - halfLen - hl * 0.5); return; }
            }
          };
          if (watch) {
            const FreeWatch& w = *watch; const Box& b = w.box; t.byRider = false;
            if (!riderAboard && w.rider.on && w.level(std::isfinite(t.seenY) ? std::optional<double>(t.seenY) : std::nullopt)) for (double s : FREE_LOOK_T) if (s == 0 || !w.standing()) consider(b.x + w.vx * s, b.z + w.vz * s, b.halfLen, b.halfWid + 0.15);
            t.byRider = gap < INFINITY;
          } else if (!riderAboard) consider(at.x, at.z, 0.9, 0.3);
          for (const Obst& v : vehicles) if (std::fabs(v.x - head0.x) < 40 && std::fabs(v.z - head0.z) < 40) consider(v.x, v.z, v.len / 2, v.wid / 2);
          for (const Obst& w : walkers) if (std::fabs(w.x - head0.x) < 30 && std::fabs(w.z - head0.z) < 30) consider(w.x, w.z, 0.3, 0.3);
          const std::string pre = std::to_string(ti) + ":";
          for (const TransitBody& o : others) {
            if (o.id.compare(0, pre.size(), pre) == 0 || std::fabs(o.x - head0.x) > 60 || std::fabs(o.z - head0.z) > 60) continue;
            consider(o.x, o.z, o.len / 2, o.wid / 2);
          }
          if (gap < INFINITY) target = jsMin(target, std::sqrt(2 * A * jsMax(0, gap - 1.5)));
          t.held = target < 0.2 && gap < INFINITY ? t.held + dt : 0;
        } else if (t.held >= patience) {
          t.held = t.held + dt;
          if (t.held > patience + (watch && t.byRider ? TRAM_PAST : 4)) t.held = 0;
        }
        t.v = t.v < target ? jsMin(target, t.v + A * dt) : target;
        if (brake < 0.4 && t.v < 0.5) {
          t.wait = rail.kind == 1 ? 18 + (double)(t.rail % 4) * 3 : 8 + (double)(t.rail % 3) * 3;
          t.last = t.s + t.dir * brake;
          t.v = 0;
        }
        t.s += t.dir * jsMax(t.v, brake < INFINITY && !(watch && t.held > 0 && t.held < patience) ? 0.3 : 0) * dt;
      }
      // a street track runs one way
      if (street && t.fixed == 2 && trackDirection) {
        const auto d = trackDirection(rail.points);
        if (d) {
          t.fixed = d->dir ? *d->dir : 0;
          if (d->dir) t.dir = *d->dir;
          const double off = jsMax(d->lane, vp.shadow[1] / 2 + 0.2);
          t.shift = d->keep ? 0 : off - d->d;
        }
      }
      if (t.s < 0 || t.s > rail.length) {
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
          t.dir = -t.dir; t.s = jsMax(0, jsMin(rail.length, t.s)); t.last = -1;
          if (rail.kind == 3) { t.spin = -M_PI; t.wait = jsMax(t.wait, 9); }
        }
      }
      if (t.spin && *t.spin < 0) t.spin = jsMin(0, *t.spin + dt * M_PI / 8);
      const Point head = along(rail.points, t.s);
      if (jsHypot({head.x - focus.x, head.z - focus.z}) > drawRange) continue;
      for (int c = 0; c < k.cars; c++) {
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

 private:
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
