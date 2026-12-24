// Port of src/sim/crowd.ts (pedestrians, runners, street cyclists, groups, dogs/chairs/prams/skaters flags; the sidestep rules; the rider-yield).
// Line-by-line, names as in the TS. Namespace geo::sim. setWater is ported (bridge/wet); not ported:
//  the Babylon-side look (avatar colours are kept as the hex `look`; the float rgb arrays are derivable).
#pragma once
#include <chrono>
#include "common.hpp"
#include "traffic.hpp"

namespace geo {
namespace sim {

enum class WalkerKind { Walk, Run, Cycle };
struct Look { std::string skin, hair, top, bottom; };
struct Dog { double seed = 0; int side = 1; double across = 0; };
struct Walker {
  int id = 0;
  Id edgeId = 0;
  double s = 0;
  int dir = 1, side = 1;
  double speed = 0, height = 0, phase = 0;
  Look look;
  Point at;
  double heading = 0;
  std::optional<double> y, level;
  bool park = false;
  WalkerKind kind = WalkerKind::Walk;
  std::optional<int> leader;
  double back = 0, across = 0, dodge = 0;
  std::optional<double> offNow, nx, nz;
  bool yielding = false;
  std::optional<double> yieldSide, verge, keepNow, formNow;
  std::optional<Dog> dog;
  Point dogAt;
  double dogLead = 0;
  bool chair = false, pram = false, skate = false;
  double owed = 0;         // PORT-ONLY (Crowd::lazyFrom): s not walked yet
  double aside = 0, asideX = 0, asideZ = 0;   // PORT-ONLY: m stepped off the track for the rider's tram, and which way
  bool small = false;      // PORT-ONLY, set by strollers.hpp: a child. A car never stops looking out for one
};

struct CrowdConfig { double perKm = 0, range = 0; };
inline CrowdConfig CROWD_none{0, 0}, CROWD_some{26, 150}, CROWD_busy{58, 165}, CROWD_crowded{95, 260};

constexpr double STEPS_SPEED = 0.4, SPAWN_BEYOND = 120;
TUNE(double, FILL_JUMP, 25);      // m in one step: the rider was put somewhere else (as rider_favour.hpp CALM_JUMP)
TUNE(double, FILL_S, 2.5);        // s from the first street known near him: so long the pavements near him may fill in view, later nobody appears within SPAWN_BEYOND
TUNE(double, FILL_WAIT, 40);      // s: that street is waited for so long at most
TUNE(double, DECK_LONG, 150);     // PORT-ONLY (longDecks): a walk over water longer than this (Golden Gate, Bay Bridge path) has its own people, topped up round the rider
TUNE(double, DECK_LANE, 0.6); TUNE(double, DECK_WHEEL, 0.4); TUNE(double, DECK_SWAY, 0.25);   // m from the middle of a walk 3.6 m wide between its rails
TUNE(double, DECK_FOLK, 4.6); TUNE(double, DECK_OTHER, 1.8); TUNE(double, DECK_CYCLE, 0.2); TUNE(double, DECK_WHEEL_V, 1.8); TUNE(double, DECK_RUN, 0.14); TUNE(double, DECK_EVERY, 1.5);   // times perKm; shares; s between looks
TUNE(double, FILL_CLEAR, 4);      // m round him that stay free even then
constexpr double STRAIGHT_ON = (35 * JS_PI) / 180, MAX_TURN = (150 * JS_PI) / 180;
constexpr double GROUPS_PER_PERSON = 0.36, DOG_GAP = 0.7, DOG_MIN_GAP = 0.45, DOG_FRONT = 0.9, CHAIR_SHARE = 0.004, SMALL_GROUPS_PER_PERSON = 0.25;
TUNE(double, RUN_SPREAD, 0.7);
TUNE(double, TW_FOOT_S, 4.5);     // s before the rider's tram: from then on people get off the track
TUNE(double, TW_FOOT_AIR, 0.9);   // m of air they leave beside the car
TUNE(double, TW_FOOT_PACE, 1.9);  // m/s sideways
TUNE(double, TW_CYCLE_S, 3);      // s before it: a cyclist close to the track waits beside it
constexpr double PRAM_SHARE = 0.01, PRAM_GROUPS_PER_PERSON = 0.32, SKATE_OF_RUNNERS = 0.08;
constexpr double CHAIR_PACE[2] = {0.9, 1.25}, SKATE_PACE[2] = {2.8, 4.2};
constexpr double CYCLE_KERB_GAP = 2.5, CYCLE_LANE_MIN = 0.4, CYCLE_KERB_DRIFT = 0.1, CYCLE_CAR_GAP = 1.2, CYCLE_CAR_LOOK = 12, CYCLE_CAR_SIDE = 0.4, CYCLE_CAR_EASE = 0.8;

inline const std::vector<std::string> SKIN = {"#ffe3d3", "#fdd3bb", "#f3c3a2", "#e9b08b", "#dc9c70", "#c98657", "#b06f43", "#935933", "#784528", "#5e341e", "#472616"};
inline const std::vector<std::string> HAIR = {"#16110e", "#2e1f17", "#4b3122", "#704628", "#94421f", "#d8a346", "#ecd394", "#8e8b88", "#e9e7e4"};
inline const std::vector<std::string> TOPS = {"#1c2541", "#101114", "#2b2d31", "#4a4e57", "#8a8f98", "#f2f0ea", "#e8e0cf", "#c8a97e", "#a47148",
  "#5b5f3a", "#6b2737", "#7a1f2b", "#3e5c76", "#6f8faf", "#b9c7d6", "#d9c3a5", "#3b3a36", "#556b2f", "#1f6bff", "#e03131", "#ffd42a", "#12a874", "#e5157f", "#f59e0b", "#22c7ee", "#7c3aed"};
inline const std::vector<std::string> BOTTOMS = {"#111111", "#1f2937", "#263066", "#0d1233", "#3b4a63", "#5a6f8f", "#6b7280", "#c8b596", "#8b5a2b", "#4b4f3a", "#2e2a26", "#d0d4e0"};
inline const std::vector<std::string> PARIS_TOPS = {"#1c2541", "#1c2541", "#101114", "#101114", "#2b2d31", "#4a4e57", "#8a8f98", "#f2f0ea", "#e8e0cf",
  "#c8a97e", "#c8a97e", "#a47148", "#d9c3a5", "#6b2737", "#7a1f2b", "#243b2f", "#3e5c76", "#3b3a36", "#e03131", "#1f6bff"};
inline const std::vector<std::string> PARIS_BOTTOMS = {"#111111", "#111111", "#1f2937", "#263066", "#0d1233", "#3b4a63", "#2e2a26", "#4a4e57", "#c8b596"};
inline const std::vector<std::string> SPORT_TOPS = {"#1f6bff", "#22c7ee", "#e03131", "#e5157f", "#ffd42a", "#12a874", "#ffffff", "#111111"};
inline const std::vector<std::string> SPORT_BOTTOMS = {"#111111", "#1f2937", "#263066"};

// the module-level state of crowd.ts (tops/bottoms/dogShare/…); crowdLook() sets it like the TS
struct CrowdGlobals {
  const std::vector<std::string>* tops = &TOPS;
  const std::vector<std::string>* bottoms = &BOTTOMS;
  double dogShare = 0.08, chairShare = CHAIR_SHARE, pramShare = PRAM_SHARE, skateShare = SKATE_OF_RUNNERS;
  double runSpread = RUN_SPREAD;      // PORT-ONLY: joggers differ more in pace than the old game's 2.6 to 3.5 m/s (0: as there)
  int nextWalkerId = 1;
};

// Edge.park: set on the MAP graph (game/map_graph.hpp), never on the ride graph (ridebin.ts), where it is false
inline bool parkOf(const RideEdge& e) { return e.park; }

inline bool bikeWay(const RideEdge& e) {  // crowd.ts:216
  if (e.crossing) return false;
  if (!e.foot) return e.width >= 2.8;
  return (e.kind == "path" || e.kind == "track" || e.kind == "cycleway" || e.kind == "bridleway") && e.width >= 2;
}

// crowd.ts:183 a little darker or lighter, per person
inline std::string jitter(Rng& r, const std::string& hex) {
  const double k = 0.84 + r() * 0.3;
  auto c = [&](int i) {
    const double v = jsMax(0, jsMin(255, jsRound((double)std::strtol(hex.substr(i, 2).c_str(), nullptr, 16) * k)));
    char b[8]; std::snprintf(b, sizeof b, "%02x", (int)v);
    return std::string(b);
  };
  return "#" + c(1) + c(3) + c(5);
}
inline const std::string& pick(Rng& r, const std::vector<std::string>& a) { return a[(size_t)std::floor(r() * (double)a.size())]; }

inline double distanceToLine(const std::vector<Point>& points, Point p) {  // crowd.ts:949
  double best = INFINITY;
  for (size_t i = 1; i < points.size(); i++) {
    const Point a = points[i - 1], q = points[i];
    const double dx = q.x - a.x, dz = q.z - a.z;
    const double l2 = jsOr1(dx * dx + dz * dz);
    const double t = jsMax(0, jsMin(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / l2));
    best = jsMin(best, jsHypot({p.x - a.x - dx * t, p.z - a.z - dz * t}));
  }
  return best;
}
struct Nearest { double d = INFINITY, ux = 1, uz = 0; };
inline Nearest nearest(const std::vector<Point>& points, Point p) {  // crowd.ts:978
  Nearest best;
  for (size_t i = 1; i < points.size(); i++) {
    const Point a = points[i - 1], q = points[i];
    const double dx = q.x - a.x, dz = q.z - a.z;
    const double l2 = jsOr1(dx * dx + dz * dz);
    const double t = jsMax(0, jsMin(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / l2));
    const double d = jsHypot({p.x - a.x - dx * t, p.z - a.z - dz * t});
    if (d < best.d) { const double l = std::sqrt(l2); best = {d, dx / l, dz / l}; }
  }
  return best;
}

class Crowd {
 public:
  double cycling = 1, density = 1;
  std::function<Point(Point)> deckMiddle;   // PORT-ONLY: a long bridge's walk as the model has it: the map's line runs up to a metre nearer the rail (people walked outside it)
  bool longDecks = false; std::unordered_map<Id, double> deckLook;   // PORT-ONLY: s until the next look at a long bridge's walk (DECK_LONG)
  bool longDeck(const RideEdge& e) const { return longDecks && e.bridge && (e.foot || e.kind == "cycleway") && e.length > DECK_LONG; }
  std::function<double(Point)> more = [](Point) { return 1.0; };   // PORT-ONLY: x the people on foot here (town.hpp)
  double lazyFrom = 0; unsigned lazyTurn = 0;   // PORT-ONLY: m from the rider beyond which people (too far to be drawn) walk every 4th frame only (0: all, every frame, as the TS)
  double profPop = 0, profNear = 0, profMove = 0; int profFresh = 0;  // GP_PROFILE: last update's spawn pass: ms, edges examined that were not populated
  CrowdGlobals G;
  bool fillNear = false;   // PORT-ONLY (the goldens and the TS: off): after a start or a jump the near pavements fill at once, not only those the first step knew

  Crowd(const RideGraph& graph, CrowdConfig cfg, std::function<double(Point)> zoneFactor = [](Point) { return 1.0; }) : g(graph), cfg(cfg), zoneFactor(std::move(zoneFactor)) {}

  /** crowd.ts:251 Water, so a street that crosses it is known to be a bridge (an island is a hole in the river: land, where people walk) */
  void setWater(const std::vector<std::pair<std::vector<Point>, std::vector<std::vector<Point>>>>& rings) {
    for (const auto& it : rings) {
      WaterBox w; w.ring = it.first; w.holes = it.second;
      w.x0 = INFINITY; w.x1 = -INFINITY; w.z0 = INFINITY; w.z1 = -INFINITY;
      for (const Point& q : w.ring) { w.x0 = jsMin(w.x0, q.x); w.x1 = jsMax(w.x1, q.x); w.z0 = jsMin(w.z0, q.z); w.z1 = jsMax(w.z1, q.z); }
      water.push_back(std::move(w));
    }
    overWater.clear(); walkableCache.clear();
  }
  const std::vector<std::unique_ptr<Walker>>& all() const { return walkers; }
  TramWay tramWay;   // PORT-ONLY: the track before the tram the rider sits in (Trains::rideWay); empty: none
  /** off the track before the tram comes: whoever is on it steps to the side he is nearer to, whoever is about to cross waits, a cyclist waits beside it */
  void forTram(Walker& w) {
    const auto a = tramWay.at({w.at.x, w.at.z}, tramWay.half + 4); if (!a || a->ahead > TW_FOOT_S * tramWay.v + 6) return;
    const double need = tramWay.half + TW_FOOT_AIR + a->swing, off = std::fabs(a->lat), across = (std::sin(w.heading) * a->uz - std::cos(w.heading) * a->ux) * (a->lat > 0 ? -1 : 1);   // across: how straight he goes for the track
    const bool cycle = w.kind == WalkerKind::Cycle, waits = cycle ? off < need + 0.8 && a->ahead < TW_CYCLE_S * tramWay.v + 4 : (across > 0.4 && off < need + 1.2) || (std::fabs(across) > 0.4 && off < need && w.aside > 0);
    if (waits) goals[w.id] = {w.dodge, 0};
  }
  void stepAside(Walker& w, double dt) {
    double want = 0; const auto a = tramWay.at(w.at, tramWay.half + 3); const double need = tramWay.half + TW_FOOT_AIR + (a ? a->swing : 0);
    if (a && a->ahead < TW_FOOT_S * tramWay.v + 6 && std::fabs(a->lat) < need) {
      double nx = a->uz * (a->lat < 0 ? -1 : 1), nz = -a->ux * (a->lat < 0 ? -1 : 1); if (w.aside > 0.05 && nx * w.asideX + nz * w.asideZ < 0) { nx = -nx; nz = -nz; }   // (he stays on the side he chose)
      want = need - (a->lat * a->uz * nx - a->lat * a->ux * nz); w.asideX = nx; w.asideZ = nz;
    }
    const double r = (want > w.aside ? (a->ahead < 1 ? 3 : 1) * TW_FOOT_PACE : 0.9) * dt; w.aside += jsMax(-r, jsMin(r, want - w.aside)); w.at.x += w.asideX * w.aside; w.at.z += w.asideZ * w.aside; w.dogAt.x += w.asideX * w.aside; w.dogAt.z += w.asideZ * w.aside;
  }
  /** the map graph is about to tombstone these edges (game/map_graph.hpp MapGraphFiler::prune): the grid lets go of them first */
  void forgetEdges(const std::unordered_set<Id>& ids) {
    for (auto it = roadGrid.begin(); it != roadGrid.end();) {
      auto& l = it->second;
      l.erase(std::remove_if(l.begin(), l.end(), [&](const RideEdge* r) { return ids.count(r->id) > 0; }), l.end());
      if (l.empty()) it = roadGrid.erase(it); else ++it;
    }
    for (Id id : ids) { walkableCache.erase(id); medianCache.erase(id); profPts.erase(id); }
  }
  /** the streets a walker is on now, added to `out` (crowd.ts:238 edgesInUse) */
  void edgesInUse(std::unordered_set<Id>& out) const { for (const auto& w : walkers) out.insert(w->edgeId); }
  /** build the road grid now (a loader thread can) instead of inside the first update */
  void warm() { roads(); }

  // crowd.ts:315
  bool walkable(const RideEdge& e) {
    roads();
    auto it = walkableCache.find(e.id);
    if (it != walkableCache.end()) return it->second;
    bool v = longDeck(e) || !e.crossing && !(e.foot && wet(e)) && (e.foot
      ? !(e.length < 15 && touchesRoad(e.a, e.id) && touchesRoad(e.b, e.id)) && !overRoad(e)
      : e.walk >= 1.2);
    walkableCache[e.id] = v;
    return v;
  }

  // crowd.ts:531
  std::vector<CycleBody> cycleBodies() {
    std::vector<CycleBody> out;
    for (auto& wp : walkers) {
      const Walker& w = *wp;
      if (w.kind != WalkerKind::Cycle) continue;
      const RideEdge* e = g.findEdge(w.edgeId);
      if (e) { auto gl = goals.find(w.id); out.push_back({w.edgeId, w.s, w.dir, gl != goals.end() ? gl->second.speed : w.speed, cycleLane(*e)}); }
    }
    return out;
  }

  // crowd.ts:546
  void update(double dt, Point rider, const std::vector<const RideEdge*>& edgesNear, const std::vector<CarFootprint>& vehicles = {}) {
    if (cfg.perKm == 0) return;
    const auto pt0 = std::chrono::steady_clock::now();
    profFresh = 0;
    if (fillNear) {
      fillClock += dt;
      if (distance(rider, fillAt) > FILL_JUMP) { walkers.clear(); populated.clear(); goals.clear(); fillUntil = -1; fillGiveUp = fillClock + FILL_WAIT; }   // a cut: who was here belongs to the old picture
      fillAt = rider;
      if (fillUntil < 0 && fillClock < fillGiveUp) for (const RideEdge* e : edgesNear) if (walkable(*e) && nearest(e->points, rider).d < 40) { fillUntil = fillClock + FILL_S; break; }
    }
    const bool filling = fillNear && (fillUntil < 0 ? fillClock < fillGiveUp : fillClock < fillUntil);
    for (const RideEdge* ep : edgesNear) {
      const RideEdge& e = *ep;
      const bool deck = longDeck(e); double win0 = 0, win1 = e.length, folk = DECK_FOLK, deckAt = 0, lackLo = 0, lackHi = 0; bool deckFill = false; int deckWheels = 0;
      if (deck) {   // the whole bridge is one edge of 2.8 km: only the stretch round the rider has people
        auto& left = deckLook[e.id]; if (populated.count(e.id) && (left -= dt) > 0) continue;
        left = DECK_EVERY; double d = INFINITY, at = 0, run = 0;
        for (size_t i = 1; i < e.points.size(); i++) { const Point p = e.points[i - 1], q = e.points[i]; const double dx = q.x - p.x, dz = q.z - p.z, l = std::sqrt(dx * dx + dz * dz), t = l > 0 ? jsMax(0, jsMin(1, ((rider.x - p.x) * dx + (rider.z - p.z) * dz) / (l * l))) : 0, dd = distance(rider, {p.x + dx * t, p.z + dz * t}); if (dd < d) d = dd, at = run + t * l; run += l; }
        if (d > cfg.range) { populated.erase(e.id); continue; } if (d > 8) folk = DECK_OTHER;
        deckAt = at; win0 = jsMax(0, at - cfg.range); win1 = jsMin(e.length, at + cfg.range); deckFill = !populated.count(e.id);
      } else
      if (populated.count(e.id)) continue;
      profFresh++;
      // (the range test first: an edge out of range ends as it began, neither populated nor counted, whether or not it is walkable, and walkable() is the costly
      //  part: a tile crossing used to run it on ~450 edges at once, a 55 ms frame)
      const Point mid = e.points[(size_t)std::floor((double)e.points.size() / 2)];
      if (!deck && distance(mid, rider) > cfg.range && !(e.foot && bridge(e))) continue;
      const bool onFoot = deck || walkable(e);
      if (!onFoot && !bikeWay(e)) continue;
      populated.insert(e.id);
      if (!deck && e.foot && bridge(e)) continue;

      Rng r((double)(toInt32((double)e.id) ^ (int32_t)0x51ed270b ^ imul((double)(++generation), (double)0x9e3779b9)), 0x2545f491u);
      double want = deck ? (win1 - win0) / 1000 * cfg.perKm * folk : (e.length / 1000) * cfg.perKm * zoneFactor(mid) * (parkOf(e) ? 1 : density * more(mid));
      if (deck && !deckFill) {   // each side of the rider for itself, or all of them end up behind him; wheels have their own number, or those that keep his pace fill the count
        const double k = cfg.perKm * folk / 1000; lackLo = (deckAt - win0) * k; lackHi = (win1 - deckAt) * k; for (auto& w : walkers) if (w->edgeId == e.id && !w->leader && distance(w->at, rider) < cfg.range) (w->s < deckAt ? lackLo : lackHi)--, deckWheels += w->kind == WalkerKind::Cycle;
        lackLo = jsMax(0, lackLo); lackHi = jsMax(0, lackHi); want = lackLo + lackHi;
      }
      int n = (int)std::floor(want);
      if (r() < want - n && !(deck && !deckFill)) n++;
      for (int i = 0; i < n; i++) {
        const int dir = r() < 0.5 ? 1 : -1;
        double lo = win0, hi = win1; if (deck && !deckFill) { if (r() * want < lackLo) hi = deckAt; else lo = deckAt; }
        double s0 = lo + r() * (hi - lo);
        if (filling || deckFill) { if (distance(pointAlong(e.points, s0), rider) < FILL_CLEAR) continue; }
        else if (!first || fillNear) {
          int tries = 0;
          while (tries < 8 && distance(pointAlong(e.points, s0), rider) < SPAWN_BEYOND) { s0 = lo + r() * (hi - lo); tries++; }
          if (tries == 8) continue;
        }
        int side = r() < 0.75 ? dir : -dir;
        const double roll = r();
        const bool road = !e.foot && e.width >= 2.8 && !e.crossing;
        const int med = median(e);
        if (med == 3 && roll >= 0.15) continue;
        if (med & (side > 0 ? 1 : 2)) side = -side;
        Walker base;
        base.edgeId = e.id; base.s = s0; base.dir = dir;
        const double cyc = (road ? (zoneFactor(mid) >= 3 ? 0.15 : 0.25) : deck ? (deckWheels >= DECK_CYCLE * (win1 - win0) / 1000 * cfg.perKm * folk && !deckFill ? 0 : (double)DECK_CYCLE) : bikeWay(e) ? 0.15 : 0) * cycling;
        if (roll < cyc) {
          auto w = std::make_unique<Walker>(base);
          w->id = G.nextWalkerId++; w->side = -dir; w->kind = WalkerKind::Cycle; w->speed = 4 + r() * 2.5 + (deck ? DECK_WHEEL_V : 0);
          w->height = 0.95 + r() * 0.15; w->phase = r() * JS_PI * 2; w->look = dressed(r, true);
          walkers.push_back(std::move(w)); deckWheels++;
          continue;
        }
        if (!onFoot) continue;
        const bool trail = e.foot || zoneFactor(mid) > 1.2;
        const bool festival = zoneFactor(mid) >= 3;
        if (roll < cyc + (deck ? DECK_RUN : festival ? 0.02 : trail ? 0.35 : 0.14)) {
          const double skateDraw = (double)(toUint32((double)imul((double)(G.nextWalkerId ^ 0x1b873593), (double)0xcc9e2d51)) % 100000) / 100000;
          const bool skate = e.kind != "steps" && skateDraw < G.skateShare;
          auto w = std::make_unique<Walker>(base);
          w->id = G.nextWalkerId++; w->side = side; w->kind = WalkerKind::Run; w->speed = trail ? 3.2 + r() * 1.4 : 2.6 + r() * 0.9; w->speed += (w->speed - (trail ? 3.7 : 3.05)) * G.runSpread;
          w->height = 0.95 + r() * 0.15; w->phase = r() * JS_PI * 2; w->look = dressed(r, !skate);
          if (skate) { w->skate = true; w->speed = SKATE_PACE[0] + std::fmod(skateDraw * 7919, 1.0) * (SKATE_PACE[1] - SKATE_PACE[0]); }
          walkers.push_back(std::move(w));
          continue;
        }
        const double gg = r();
        const int size = gg < 0.25 ? 1 : gg < 0.7 ? 2 : gg < 0.9 ? 3 : 4;
        double pace = 1.0 + r() * 0.4;
        const double chairDraw = (double)(toUint32((double)imul((double)(G.nextWalkerId ^ 0x27d4eb2f), (double)0x165667b1)) % 100000) / 100000;
        const bool chair = size <= 2 && e.kind != "steps" && chairDraw < jsMin(1, G.chairShare / SMALL_GROUPS_PER_PERSON);
        const double pramDraw = (double)(toUint32((double)imul((double)(G.nextWalkerId ^ 0x7feb352d), (double)0x846ca68b)) % 100000) / 100000;
        const bool pram = !chair && size <= 3 && e.kind != "steps" && pramDraw < jsMin(1, G.pramShare / PRAM_GROUPS_PER_PERSON);
        if (chair) pace = CHAIR_PACE[0] + std::fmod(chairDraw * 7919, 1.0) * (CHAIR_PACE[1] - CHAIR_PACE[0]);
        const bool abreast = deck ? true : e.foot ? e.width >= 2.2 : e.walk >= 2.2;
        const int leader = G.nextWalkerId;
        for (int k = 0; k < size; k++) {
          const bool child = size >= 3 && k == size - 1;
          auto w = std::make_unique<Walker>(base);
          w->id = G.nextWalkerId++; w->side = side; w->kind = WalkerKind::Walk; w->speed = pace;
          w->height = child ? 0.62 + r() * 0.1 : 0.9 + r() * 0.22;
          w->phase = r() * JS_PI * 2;
          w->look = dressed(r);
          if (k > 0) w->leader = leader;
          w->back = abreast ? (r() - 0.5) * 0.3 : k * (chair ? 1.3 : 0.9);
          w->across = abreast ? (k - (size - 1) / 2.0) * (chair ? 0.8 : 0.62) : 0;
          if (chair && k == 0) w->chair = true;
          if (pram && k == 0) w->pram = true;
          walkers.push_back(std::move(w));
        }
        if (!chair && !pram && r() < jsMin(1, G.dogShare / GROUPS_PER_PERSON)) {
          const double seed = std::floor(r() * 1e6);
          const int dside = abreast && size > 1 ? 1 : r() < 0.5 ? 1 : -1;
          Walker& lead = *walkers[walkers.size() - size];
          lead.dog = Dog{seed, dside, lead.across - dside * DOG_GAP};
        }
      }
    }

    const auto pt1 = std::chrono::steady_clock::now();
    profPop = std::chrono::duration<double, std::milli>(pt1 - pt0).count();
    // ---- who is near whom
    std::unordered_map<int, Walker*> byId;
    for (auto& w : walkers) byId[w->id] = w.get();
    auto follows = [&](const Walker& w) { return w.leader && byId.count(*w.leader); };
    std::unordered_map<int64_t, std::vector<Walker*>> lanes;
    for (auto& w : walkers) {
      if (follows(*w)) continue;
      lanes[w->edgeId * 3 + (w->kind == WalkerKind::Cycle ? 2 : w->side > 0 ? 1 : 0)].push_back(w.get());
    }
    std::unordered_map<int, double> width;
    for (auto& w : walkers) {
      const int lid = follows(*w) ? *w->leader : w->id;
      auto it = width.find(lid);
      const double prev = it == width.end() ? 0.3 : it->second;
      width[lid] = jsMax(jsMax(prev, std::fabs(w->across) + (w->chair || w->pram ? 0.4 : 0.3)), w->dog ? std::fabs(w->dog->across) + 0.35 : 0);
    }
    auto widthOf = [&](int id) { auto it = width.find(id); return it == width.end() ? 0.3 : it->second; };
    for (auto& kv : lanes) {
      auto& list = kv.second;
      if (list.size() < 2) { for (Walker* w : list) goals[w->id] = {0, w->speed}; continue; }
      for (Walker* w : list) {
        double dodge = 0, speed = w->speed;
        const double hw = widthOf(w->id);
        for (Walker* o : list) {
          if (o == w) continue;
          const double gap = (o->s - w->s) * w->dir;
          if (gap <= 0 || gap > 5) continue;
          const double room = hw + widthOf(o->id) + 0.25;
          const double across = std::fabs(o->dodge - w->dodge);
          if (o->dir != w->dir) dodge = -w->dir * room * 0.55;
          else if (w->speed > o->speed + 0.1) {
            if (gap < 2.5 && across < room) speed = jsMin(speed, o->speed);
            dodge = w->dir * room * 0.6;
          }
        }
        goals[w->id] = {dodge, speed};
      }
    }

    if (!vehicles.empty()) {
      std::unordered_map<Id, std::vector<const CarFootprint*>> byEdge;
      for (const CarFootprint& c : vehicles) byEdge[c.edgeId].push_back(&c);
      for (auto& wp : walkers) {
        Walker& w = *wp;
        if (w.kind != WalkerKind::Cycle || follows(w)) continue;
        auto cars = byEdge.find(w.edgeId);
        const RideEdge* e = g.findEdge(w.edgeId);
        if (cars == byEdge.end() || !e) continue;
        const double lat = cycleLane(*e);
        auto gi = goals.find(w.id);
        Goal goal = gi != goals.end() ? gi->second : Goal{0, w.speed};
        for (const CarFootprint* c : cars->second) {
          if (c->dir != w.dir || std::fabs(c->lane - lat) > c->halfWid + CYCLE_HALF_WID + CYCLE_CAR_SIDE) continue;
          const double centre = (c->s - w.s) * w.dir;
          const double clear = centre - c->halfLen - CYCLE_HALF_LEN;
          if (centre <= 0 || clear > CYCLE_CAR_LOOK) continue;
          goal.speed = clear <= CYCLE_CAR_GAP ? jsMin(goal.speed, clear < 0 ? 0 : jsMax(0, c->speed - 0.5))
            : jsMin(goal.speed, c->speed + (clear - CYCLE_CAR_GAP) * CYCLE_CAR_EASE);
        }
        goals[w.id] = goal;
      }
    }

    if (hasLastRider) {
      const double mx = rider.x - lastRider.x, mz = rider.z - lastRider.z;
      const double m = jsHypot({mx, mz});
      if (m > 0.02) { riderDir = Point{mx / m, mz / m}; hasRiderDir = true; }
    }
    lastRider = {rider.x, rider.z}; hasLastRider = true;
    for (auto& wp : walkers) {
      Walker& w = *wp;
      const bool was = w.yielding;
      w.yielding = false; if (!tramWay.empty()) { w.yieldSide.reset(); if (!follows(w)) forTram(w); continue; }
      if (!hasRiderDir || w.kind == WalkerKind::Cycle || !w.nx || follows(w)) { w.yieldSide.reset(); continue; }
      const Point u = riderDir;
      const double rx = w.at.x - rider.x, rz = w.at.z - rider.z;
      const double ahead = rx * u.x + rz * u.z;
      const double lat = rx * -u.z + rz * u.x;
      const bool enter = ahead >= -1.5 && ahead <= 14 && std::fabs(lat) <= 1.6;
      const bool stay = was && ahead >= -3 && ahead <= 16 && std::fabs(lat) <= 3.5;
      if (!enter && !stay) { w.yieldSide.reset(); continue; }
      const RideEdge* e = g.findEdge(w.edgeId);
      if (!e) continue;
      const double away = w.yieldSide ? *w.yieldSide : (rx * *w.nx + rz * *w.nz >= 0 ? 1 : -1);
      w.yieldSide = away;
      const double halfWalk = e->foot ? jsMax(0.3, e->width / 2 - 0.3) : jsMax(0.2, e->walk / 2 - 0.25);
      const double target = away * (halfWalk + 0.7);
      auto gi = goals.find(w.id);
      Goal goal = gi != goals.end() ? gi->second : Goal{0, w.speed};
      goal.dodge = target - w.across * w.dir;
      const bool clear = std::fabs(lat + away * std::fabs(target - (w.dodge + w.across * w.dir))) > 1.1;
      if (!clear && ahead < 6) goal.speed = 0;
      goals[w.id] = goal;
      w.yielding = true;
    }

    const auto pt2 = std::chrono::steady_clock::now();
    profNear = std::chrono::duration<double, std::milli>(pt2 - pt1).count();
    std::vector<Id> gone;  // Set of ids; insertion order irrelevant (only deletes)
    lazyTurn++; const double dtNow = dt;
    for (int i = (int)walkers.size() - 1; i >= 0; i--) {
      Walker& w = *walkers[i];
      const RideEdge* ep = g.findEdge(w.edgeId);
      if (!ep) { walkers.erase(walkers.begin() + i); continue; }
      if (lazyFrom > 0 && tramWay.empty() && (lazyTurn + (unsigned)(w.leader ? *w.leader : w.id)) % 4 && w.nx && distance(w.at, rider) > lazyFrom) { w.owed += dtNow; continue; }
      const double dt = dtNow + w.owed; w.owed = 0;
      const RideEdge& e = *ep;
      Walker* lead = nullptr;
      if (w.leader) { auto it = byId.find(*w.leader); if (it != byId.end()) lead = it->second; }
      if (lead) {
        const RideEdge* le = g.findEdge(lead->edgeId);
        if (!le) { walkers.erase(walkers.begin() + i); continue; }
        w.edgeId = lead->edgeId;
        w.dir = lead->dir;
        w.side = lead->side;
        w.s = jsMax(0, jsMin(le->length, lead->s - lead->dir * w.back));
        w.dodge = lead->dodge;
        w.yielding = lead->yielding;
        auto lg = goals.find(lead->id);
        w.phase += dt * (lg != goals.end() ? lg->second.speed : lead->speed) * 4.4;
      } else {
        auto gi = goals.find(w.id);
        const Goal goal = gi != goals.end() ? gi->second : Goal{0, w.speed};
        const double rate = w.yielding ? 2.2 : 0.8;
        w.dodge += jsMax(-dt * rate, jsMin(dt * rate, goal.dodge - w.dodge));
        const double onSteps = e.kind == "steps" ? STEPS_SPEED : 1;
        w.s += w.dir * goal.speed * onSteps * dt;
        w.phase += dt * goal.speed * (e.kind == "steps" ? STEPS_SPEED : 1) * (w.kind == WalkerKind::Run ? 3.2 : w.kind == WalkerKind::Cycle ? 1.6 : 4.4);
        if (w.s < 0 || w.s > e.length) carryOn(w, e);
      }
      const RideEdge& eNow = g.edge(w.edgeId);
      const Point p = pointAlong(eNow.points, w.s);
      const double s0 = jsMax(0, jsMin(eNow.length - 1.2, w.s - 0.6));
      const Point a = pointAlong(eNow.points, s0);
      const Point b = pointAlong(eNow.points, jsMin(eNow.length, s0 + 1.2));
      double dx = b.x - a.x, dz = b.z - a.z;
      const double len = jsOr1(jsHypot({dx, dz}));
      dx /= len; dz /= len;
      w.heading = w.dir > 0 ? std::atan2(dx, dz) : std::atan2(-dx, -dz);
      const bool deckNow = longDeck(eNow);   // PORT-ONLY: between the rails: people to the sides, wheels nearer the middle
      const double lane = deckNow ? (w.kind == WalkerKind::Cycle ? DECK_WHEEL : DECK_LANE) : w.kind == WalkerKind::Cycle ? cycleLane(eNow)
        : eNow.foot ? 0
        : bridge(eNow) ? jsMax(0.6, eNow.width / 2 - 0.5) : eNow.width / 2 + eNow.walk * 0.5;
      const double vergeGoal = w.yielding ? (longDeck(eNow) ? 0.3 : 0.7) : 0;
      const double v0 = w.verge ? *w.verge : 0;
      w.verge = v0 + jsMax(-dt * 1.2, jsMin(dt * 1.2, vergeGoal - v0));
      const double halfWalk = (w.kind == WalkerKind::Cycle ? 0.4 : deckNow ? DECK_SWAY : eNow.foot ? jsMax(0.3, eNow.width / 2 - 0.3) : jsMax(0.2, eNow.walk / 2 - 0.25)) + *w.verge;
      const double keepGoal = eNow.foot && w.kind != WalkerKind::Cycle && !w.yielding ? w.side * jsMax(0, eNow.width / 2 - 0.3) * 0.55 : 0;
      w.keepNow = !w.keepNow ? keepGoal : *w.keepNow + jsMax(-dt * 1.2, jsMin(dt * 1.2, keepGoal - *w.keepNow));
      const double keep = *w.keepNow;
      const double formGoal = w.across * w.dir;
      w.formNow = !w.formNow ? formGoal : *w.formNow + jsMax(-dt * 1.2, jsMin(dt * 1.2, formGoal - *w.formNow));
      double offGoal = jsMax(-halfWalk, jsMin(halfWalk, keep + w.dodge + *w.formNow));
      if (w.kind == WalkerKind::Cycle && !eNow.foot && !parkOf(eNow) && offGoal * w.side > CYCLE_KERB_DRIFT) offGoal = CYCLE_KERB_DRIFT * w.side;
      const double off = !w.offNow || dt <= 0 ? offGoal : *w.offNow + jsMax(-2.95 * dt, jsMin(2.95 * dt, offGoal - *w.offNow));
      w.offNow = off;
      const double l = lane * w.side + off;
      const Point pm = deckNow && deckMiddle ? deckMiddle(p) : p;   // PORT-ONLY
      w.at = {pm.x - dz * l, pm.z + dx * l};
      if (w.dog) {
        const double dogOff = jsMax(-halfWalk, jsMin(halfWalk, off + (w.dog->across - w.across) * w.dir));
        const double ld = lane * w.side + dogOff;
        const bool front = std::fabs(dogOff - off) < DOG_MIN_GAP;
        w.dogAt = front ? w.at : Point{pm.x - dz * ld, pm.z + dx * ld};
        w.dogLead = front ? DOG_FRONT : 0;
      }
      if (!tramWay.empty() || w.aside > 0) stepAside(w, dt);
      w.nx = -dz;
      w.nz = dx;
      w.y = eNow.raised || eNow.onModel ? std::optional<double>(profile(eNow, w.s).y + (eNow.foot ? 0.05 : 0.15)) : std::nullopt;
      w.level = eNow.hasHeights && !eNow.heights.empty() ? std::optional<double>(profile(eNow, w.s).y) : std::nullopt;
      w.park = parkOf(eNow);

      const Point mid = eNow.points[(size_t)std::floor((double)eNow.points.size() / 2)];
      if (longDeck(eNow)) { if (distance(w.at, rider) > cfg.range * 1.4) walkers.erase(walkers.begin() + i); continue; }
      if (distance(mid, rider) > cfg.range * 1.4) {
        walkers.erase(walkers.begin() + i);
        gone.push_back(eNow.id);
      }
    }
    for (Id id : gone) populated.erase(id);
    profMove = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - pt2).count();
    first = false;
  }

 private:
  struct Goal { double dodge = 0, speed = 0; };
  const RideGraph& g;
  CrowdConfig cfg;
  std::function<double(Point)> zoneFactor;
  std::vector<std::unique_ptr<Walker>> walkers;
  std::unordered_set<Id> populated;
  std::unordered_map<int, Goal> goals;
  Point lastRider, riderDir;
  bool hasLastRider = false, hasRiderDir = false;
  int generation = 0;
  bool first = true;
  Point fillAt{1e9, 1e9}; double fillClock = 0, fillUntil = -1, fillGiveUp = 0;
  std::unordered_map<Id, bool> walkableCache;
  std::unordered_map<Id, int> medianCache;
  std::unordered_map<int64_t, std::vector<const RideEdge*>> roadGrid;
  size_t gridded = 0;  // how many of the graph's edges `roadGrid` has seen (crowd.ts:372)
  static constexpr double REGRID_REACH = 2;  // crowd.ts:964
  std::unordered_map<Id, std::vector<ProfPt>> profPts;

  ProfileOut profile(const RideEdge& e, double s) {
    auto it = profPts.find(e.id);
    if (it == profPts.end()) { std::vector<ProfPt> p; for (const Point& q : e.points) p.push_back({q.x, q.z}); it = profPts.emplace(e.id, std::move(p)).first; }
    return profileAt(it->second, e.hasHeights ? &e.heights : nullptr, s);
  }
  static int64_t cell(double cx, double cz) { return ((int64_t)cx << 32) ^ ((int64_t)cz & 0xffffffffLL); }
  // crowd.ts:246 which edges cross water (setWater: the package's whole water, rings and islands)
  struct WaterBox { std::vector<Point> ring; std::vector<std::vector<Point>> holes; double x0, x1, z0, z1; };
  std::vector<WaterBox> water;
  mutable std::unordered_map<Id, bool> overWater;
  static bool insideRing(const std::vector<Point>& ring, double x, double z) {  // crowd.ts:993
    bool hit = false;
    for (size_t i = 0, j = ring.empty() ? 0 : ring.size() - 1; i < ring.size(); j = i++) {
      const Point& a = ring[i]; const Point& b = ring[j];
      if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit;
    }
    return hit;
  }
  bool onWater(double x, double z) const {  // the `.some(...)` of crowd.ts:267 / :302
    for (const WaterBox& w : water) {
      if (!(x >= w.x0 && x <= w.x1 && z >= w.z0 && z <= w.z1 && insideRing(w.ring, x, z))) continue;
      bool inHole = false;
      for (const auto& h : w.holes) if (insideRing(h, x, z)) { inHole = true; break; }
      if (!inHole) return true;
    }
    return false;
  }
  bool bridge(const RideEdge& e) const {  // crowd.ts:263
    auto it = overWater.find(e.id);
    if (it != overWater.end()) return it->second;
    const Point mid = pointAlong(e.points, e.length / 2);
    const bool v = onWater(mid.x, mid.z);
    overWater[e.id] = v;
    return v;
  }
  bool wet(const RideEdge& e) const {  // crowd.ts:295 mostly over water (a quayside footway on the river's outline)
    if (water.empty() || e.bridge) return false;
    int w = 0, n = 0;
    for (double s = 0; s <= e.length; s += jsMax(2, e.length / 12)) { const Point p = pointAlong(e.points, s); n++; if (onWater(p.x, p.z)) w++; }
    return n > 0 && (double)w / n > 0.4;
  }

  Look dressed(Rng& r, bool sport = false) {  // crowd.ts:943
    Look l;
    l.skin = pick(r, SKIN);
    l.hair = pick(r, HAIR);
    l.top = jitter(r, pick(r, sport ? SPORT_TOPS : *G.tops));
    l.bottom = jitter(r, pick(r, sport ? SPORT_BOTTOMS : *G.bottoms));
    return l;
  }

  double cycleLane(const RideEdge& e) const {  // crowd.ts:542
    return e.foot || parkOf(e) ? jsMax(0.7, e.width / 2 - 0.9) : jsMax(CYCLE_LANE_MIN, e.width / 2 - CYCLE_KERB_GAP);
  }

  // crowd.ts:382 roads(): the road grid brought up to date with the graph, which GROWS tile by tile (game.ts addEdges). Edges are only ever appended
  // (graph.hpp: a deque; a pruned one is a tombstone left in place), so the new ones are the last; and what was worked out against the old grid is worked out
  // again, but only near the cells new roads went into (crowd.ts:406 REGRID_REACH)
  void roads() {
    if (g.edgeList.size() == gridded && g.refilled.empty()) return;
    std::unordered_set<int64_t> fresh;
    std::vector<size_t> todo(g.refilled.begin(), g.refilled.end());  // pruned slots a new edge took (map_graph.hpp), then the appended ones
    g.refilled.clear();
    for (size_t i = gridded; i < g.edgeList.size(); i++) todo.push_back(i);
    for (size_t i : todo) {
      const RideEdge& r = g.edgeList[i];
      if (r.points.empty()) continue;  // a tombstone
      // a new footway's own ends may meet an old road (`touchesRoad`), so its cells count too
      for (const Point& p : r.points) fresh.insert(cell(std::floor(p.x / 50), std::floor(p.z / 50)));
      if (r.foot) continue;
      std::unordered_set<int64_t> seen;
      for (double s = 0; s <= r.length; s += 25) {
        const Point p = pointAlong(r.points, s);
        const int64_t k = cell(std::floor(p.x / 50), std::floor(p.z / 50));
        fresh.insert(k);
        if (!seen.insert(k).second) continue;
        roadGrid[k].push_back(&r);
      }
    }
    gridded = g.edgeList.size();
    auto nearCells = [&](const std::vector<Point>& pts) {  // crowd.ts:968
      double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
      for (const Point& p : pts) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); }
      const double cx0 = std::floor(x0 / 50) - REGRID_REACH, cx1 = std::floor(x1 / 50) + REGRID_REACH, cz0 = std::floor(z0 / 50) - REGRID_REACH, cz1 = std::floor(z1 / 50) + REGRID_REACH;
      for (double cx = cx0; cx <= cx1; cx++) for (double cz = cz0; cz <= cz1; cz++) if (fresh.count(cell(cx, cz))) return true;
      return false;
    };
    for (auto it = walkableCache.begin(); it != walkableCache.end();) { const RideEdge* e = g.findEdge(it->first); if (!e || nearCells(e->points)) it = walkableCache.erase(it); else ++it; }
    for (auto it = medianCache.begin(); it != medianCache.end();) { const RideEdge* e = g.findEdge(it->first); if (!e || nearCells(e->points)) it = medianCache.erase(it); else ++it; }
  }
  const std::vector<const RideEdge*>& gridAt(double cx, double cz) const {
    static const std::vector<const RideEdge*> none;
    auto it = roadGrid.find(cell(cx, cz));
    return it == roadGrid.end() ? none : it->second;
  }

  int median(const RideEdge& e) {  // crowd.ts:336
    roads();
    auto it = medianCache.find(e.id);
    if (it != medianCache.end()) return it->second;
    int v = 0;
    if (!e.foot) {
      const auto& p = e.points;
      const Point a = pointAlong(p, jsMax(0, e.length / 2 - 2)), b = pointAlong(p, jsMin(e.length, e.length / 2 + 2));
      const double dx = b.x - a.x, dz = b.z - a.z, l = jsOr1(jsHypot({dx, dz}));
      const double ux = dx / l, uz = dz / l, nx = -uz, nz = ux;
      const Point m = pointAlong(p, e.length / 2);
      for (int side : {1, -1}) {
        const double reach = e.width / 2 + e.walk + 2.5;
        const Point q{m.x + nx * side * reach, m.z + nz * side * reach};
        const double cx = std::floor(q.x / 50), cz = std::floor(q.z / 50);
        bool hit = false;
        for (int ox = -1; ox <= 1 && !hit; ox++) for (int oz = -1; oz <= 1 && !hit; oz++) {
          for (const RideEdge* r : gridAt(cx + ox, cz + oz)) {
            if (r->id == e.id || r->width < 2.8) continue;
            const Nearest n = nearest(r->points, q);
            if (std::fabs(n.ux * ux + n.uz * uz) < 0.85) continue;
            if (n.d < r->width / 2 + 3) { hit = true; break; }
          }
        }
        if (hit) v |= side > 0 ? 1 : 2;
      }
    }
    medianCache[e.id] = v;
    return v;
  }

  bool overRoad(const RideEdge& e) {  // crowd.ts:428
    const double step = jsMax(1, e.length / 8);
    for (double s = 0; s <= e.length; s += step) {
      const Point p = pointAlong(e.points, s);
      const double cx = std::floor(p.x / 50), cz = std::floor(p.z / 50);
      for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++)
        for (const RideEdge* r : gridAt(cx + dx, cz + dz)) if (distanceToLine(r->points, p) < r->width / 2 - 0.3) return true;
    }
    double run = 0;
    for (double s = 0; s <= e.length; s += 2) {
      const Point p = pointAlong(e.points, s);
      const Point p0 = pointAlong(e.points, jsMax(0, s - 1)), p1 = pointAlong(e.points, jsMin(e.length, s + 1));
      const double fx = p1.x - p0.x, fz = p1.z - p0.z, fl = jsOr1(jsHypot({fx, fz}));
      const double cx = std::floor(p.x / 50), cz = std::floor(p.z / 50);
      bool along = false;
      for (int dx = -1; dx <= 1 && !along; dx++) for (int dz = -1; dz <= 1 && !along; dz++) {
        for (const RideEdge* r : gridAt(cx + dx, cz + dz)) {
          if (r->width < 2.8) continue;
          const Nearest n = nearest(r->points, p);
          if (n.d < r->width / 2 + e.width / 2 && std::fabs(fx * n.ux + fz * n.uz) / fl > 0.87) { along = true; break; }
        }
      }
      run = along ? run + 2 : 0;
      if (run >= 12) return true;
    }
    return false;
  }

  bool touchesRoad(Id nodeId, Id except) const {  // crowd.ts:466
    const Node* n = g.findNode(nodeId);
    if (!n) return false;
    for (Id id : n->edges) if (id != except && !g.edge(id).foot) return true;
    return false;
  }

  void carryOn(Walker& w, const RideEdge& e) {  // crowd.ts:478
    const bool atB = w.s > e.length;
    const double over = atB ? w.s - e.length : -w.s;
    const Id node = atB ? e.b : e.a;
    std::vector<Exit> xs;
    for (const Exit& x : ride::exits(g, node, e.id)) {
      const RideEdge& ne = g.edge(x.edgeId);
      if (w.kind == WalkerKind::Cycle) { if (bikeWay(ne)) xs.push_back(x); continue; }
      if (!walkable(ne)) continue;
      if ((w.chair || w.pram || w.skate) && ne.kind == "steps") continue;
      const int side = w.side * w.dir * (ne.a == node ? 1 : -1);
      if (median(ne) & (side > 0 ? 1 : 2)) continue;
      xs.push_back(x);
    }
    const Exit* next = !xs.empty() && std::fabs(xs[0].angle) < STRAIGHT_ON ? &xs[0] : nullptr;
    if (!next) {
      std::vector<const Exit*> turns;
      for (const Exit& x : xs) if (std::fabs(x.angle) < MAX_TURN) turns.push_back(&x);
      if (!turns.empty()) {
        const bool left = ((imul((double)w.id, (double)0x9e3779b1) ^ toInt32((double)node)) & 1) == 0;
        for (const Exit* x : turns) if ((x->angle < 0) == left) { next = x; break; }
        if (!next) next = turns[0];
      }
    }
    if (!next) {
      w.dir = -w.dir;
      w.s = jsMax(0, jsMin(e.length, w.s));
      return;
    }
    const RideEdge& ne = g.edge(next->edgeId);
    const int dir = ne.a == node ? 1 : -1;
    w.side = w.side * w.dir * dir;
    w.dir = dir;
    w.edgeId = ne.id;
    w.s = dir > 0 ? jsMin(ne.length, over) : jsMax(0, ne.length - over);
    populated.insert(ne.id);
  }
};

}  // namespace sim
}  // namespace geo
