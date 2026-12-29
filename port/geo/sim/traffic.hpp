// Port of src/sim/traffic.ts (the car traffic sim: populate, IDM car-following, junction rules, the rider's leader / wall / weave inputs).
// Line-by-line, names as in the TS (`// traffic.ts:line` = the TS function it ports). Namespace geo::sim.
// setTransit (the streetcars and cable cars as obstacles, trams.size loops) and setParked / parkedLine (the kerb bays' and car parks' cars as standing
// vehicles the rider's planners see: traffic.ts:440) are ported; the loops over them are plannable() / withTrams() as in the TS.
#pragma once
#include <atomic>
#include <type_traits>
#include <deque>
#include <memory>
#include "common.hpp"
#include "free_watch.hpp"
#include "signals.hpp"
#include "terrain.hpp"

namespace geo {
namespace sim {


enum class VehicleKind { Car, Bus };
struct Next { Id edgeId = 0; int dir = 1; Turn turn = Turn::Straight; };
struct InBox { Id nodeId = 0, from = 0; Turn turn = Turn::Straight; };
struct Driver { double a = 0, b = 0, T = 0, s0 = 0; };

inline uint64_t nextUid() { static std::atomic<uint64_t> n{0}; return ++n; }
struct Vehicle {
  int id = 0;
  VehicleKind kind = VehicleKind::Car;
  Id edgeId = 0;
  double s = 0;
  int dir = 1;
  double speed = 0, cruise = 0, lane = 0;
  double colour[3] = {0, 0, 0};
  bool waiting = false;
  Point at;
  double heading = 0;
  std::optional<double> y, slope, level;
  std::optional<Size> size;
  TwoWheel ride = TwoWheel::None;
  std::optional<Next> next;
  std::optional<InBox> inBox, prevBox;
  std::optional<double> stoppedAt;
  bool bumped = false;
  std::string why, refused;  // "" = undefined
  std::optional<double> still;
  bool passed = false;
  std::optional<double> pass, lookOff;
  bool taxi = false; double owed = 0, due = 0;   // PORT-ONLY (Traffic::lazyFrom): s not driven yet; s to drive in this frame, 0: not its turn
  uint64_t uid = nextUid();  // object identity (the TS compares Vehicle objects: heldBy; ids are -1 for trams and parked cars)
  std::string transit;  // traffic.ts:79 a streetcar or cable car standing in for a vehicle (setTransit): what to call it; "" = undefined
  Driver driver;
  // PORT-ONLY, a free rider (updateFree): how far the car is off its lane's middle to go round somebody, where it wants to be, until when it looks past people on foot, how it stands to its street
  /* held: s behind the rider, creeping counts as standing (`still` starts again at every creep) */ double dev = 0, devWant = 0, give = 0, out = 0, outX = 0, outZ = 0, slot = 0, footOff = 0, tryAt = 0, yaw = 0, held = 0, seenAt = -9; bool rounding = false, roundFoot = false; Point roundAt{};   // (roundFoot: it goes round somebody on foot, at roundAt)
 
  /* rider_favour.hpp: how far it keeps off the kerb for him; s it has been stuck, since where; a red light at the head of its queue */ double keep = 0, jam = 0; Point jamAt; bool redAhead = false; double devWas = 0, byCycle = -1; int roomBy = -1;   // (roomBy: who fills the street it wants to turn into)
};

struct TrafficConfig { double density = 0, range = 0; };
inline TrafficConfig TRAFFIC_none{0, 0}, TRAFFIC_some{5, 190}, TRAFFIC_busy{11, 220}, TRAFFIC_dense{80, 230};  // traffic.ts:129

struct RiderNow {
  Point at;
  double heading = 0, speed = 0;
  Id edgeId = 0;
  double s = 0;
  int dir = 1;
  double grade = 0;
  Box box;
  std::optional<Turn> turn;
  std::optional<double> y;
};
struct Body { Box box; double speed = 0, heading = 0; };
struct Collision { const Vehicle* vehicle; int vehicleId; Id nodeId; Point at; };
struct Leader { double gap = 0, speed = 0; };
// crowd.ts CycleBody / CarFootprint: what the crowd's cyclists and the traffic's cars show each other
struct CycleBody { Id edgeId = 0; double s = 0; int dir = 1; double speed = 0, lane = 0; };
struct CarFootprint { Id edgeId = 0; double s = 0; int dir = 1; double speed = 0, lane = 0, halfLen = 0, halfWid = 0; };
constexpr double CYCLE_HALF_LEN = 0.9, CYCLE_HALF_WID = 0.3, CYCLE_LOOK = 40, CYCLE_LANE_SLACK = 0.5;  // traffic.ts:35-37

constexpr double LEVELS = 3.5, DESCENT = -0.04, LOOK_PATIENCE = 10, CRAWL = 6;
constexpr double PARKED_FORGET = 25;                                          // traffic.ts:222
constexpr double PARK_LINE_BACK = 10, PARK_LINE_AHEAD = 30, PARK_LINE_MIN = 0.8;  // traffic.ts:225-227
constexpr double PASS_SHIFT = 0.3, PASS_RATE = 0.4, PASS_AIR = 0.5, PASS_INTRUDE = 0.3, NEAR_CELL = 16;
constexpr double CAR_COLOURS[10][3] = {
  {0.78, 0.20, 0.18}, {0.16, 0.30, 0.58}, {0.92, 0.88, 0.84}, {0.14, 0.15, 0.17}, {0.35, 0.52, 0.34},
  {0.86, 0.66, 0.16}, {0.55, 0.57, 0.60}, {0.28, 0.52, 0.56}, {0.70, 0.36, 0.14}, {0.42, 0.28, 0.48}};
constexpr double BUMPER = 3, CHOOSE = 40, PATIENCE = 8, BUS_RUN = 1.6, BUS_SHARE = 0.11, BUS_SHARE_CARFREE = 0.42;
constexpr bool U_TURN_ONLY_AT_DEAD_END = true;
constexpr double SQRT1_2 = 0.7071067811865476;

inline bool allowed(const RideEdge& e, int dir) { return drives(e) && !(e.tunnel && !e.bore) && !(e.oneway && dir < 0); }  // :205
inline double laneOf(const RideEdge& e) { return jsMin(2.6, e.width * 0.24); }                                                // :207

// traffic.ts:1383
inline double turning(const Vehicle& o) { return ((o.inBox && o.inBox->turn != Turn::Straight) || (o.next && o.next->turn != Turn::Straight)) ? 2.5 : 0; }

// traffic.ts:1894
inline double segmentDistance(Point p0, Point p1, Point q0, Point q1) {
  auto cross = [](double ax, double az, double bx, double bz) { return ax * bz - az * bx; };
  const double ux = p1.x - p0.x, uz = p1.z - p0.z, vx = q1.x - q0.x, vz = q1.z - q0.z;
  const double d1 = cross(ux, uz, q0.x - p0.x, q0.z - p0.z), d2 = cross(ux, uz, q1.x - p0.x, q1.z - p0.z);
  const double d3 = cross(vx, vz, p0.x - q0.x, p0.z - q0.z), d4 = cross(vx, vz, p1.x - q0.x, p1.z - q0.z);
  if (((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) && ((d3 > 0 && d4 < 0) || (d3 < 0 && d4 > 0))) return 0;
  auto toSeg = [](Point p, Point a, Point b) {
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double l2 = dx * dx + dz * dz;
    const double t = l2 > 0 ? clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / l2, 0, 1) : 0;
    return jsHypot({p.x - (a.x + dx * t), p.z - (a.z + dz * t)});
  };
  return jsMin(jsMin(toSeg(p0, q0, q1), toSeg(p1, q0, q1)), jsMin(toSeg(q0, p0, p1), toSeg(q1, p0, p1)));
}

struct TrafficOptions {
  Signals* signals = nullptr;
  std::function<double(Point)> zoneFactor = [](Point) { return 1.0; };
  std::function<double(Point)> taxis = [](Point) { return 1.0; };             // PORT-ONLY: x the share of taxis here (town.hpp)
  std::function<double(const RideEdge&)> bayLeft = [](const RideEdge&) { return 0.0; };   // PORT-ONLY: m the cars parked at a one-way street's left kerb take
  bool lookAhead = true;
  std::function<bool(const RideEdge&)> carFree = [](const RideEdge&) { return false; };
  std::function<bool(const RideEdge&)> closed = [](const RideEdge&) { return false; };
  std::function<double(const RideEdge&)> edgeFactor = [](const RideEdge&) { return 1.0; };
  TwoWheelShares twoWheelers = SHARES_NONE;
  double density = 1;   // times the level's cars per km (profile traffic.density)
};

class Traffic {
  const double S;                    // traffic/side.hpp: lanes, dev, slot, pass and give are kerb coordinates
  const Turn ACROSS, NEAR;           // the turn across the oncoming lane, and the one round the near corner
 public:

  Traffic(const RideGraph& graph, TrafficConfig cfg, TrafficOptions opt = TrafficOptions()) : S(graph.side), ACROSS(side::acrossTurn<Turn>(S)), NEAR(side::nearTurn<Turn>(S)), g(graph), cfg(cfg), signals(opt.signals), zoneFactor(opt.zoneFactor), taxis(opt.taxis), bayLeft(opt.bayLeft),
    carFree(opt.carFree), closed(opt.closed), edgeFactor(opt.edgeFactor), lookAhead(opt.lookAhead), twoShares(opt.twoWheelers), r(0xc0ffee) { this->cfg.density *= opt.density; }

  /** laneOf, but at the far edge of a carriageway whose oncoming half lies at its kerb (side.hpp oncomingAtKerb): only where one keeps left, on a map drawn for the right */
  double laneOf(const RideEdge& e) const {
    const double l = sim::laneOf(e); if (S > 0 || !e.oneway) return l;
    if (halvesOf != g.version) { halvesOf = g.version; halves.clear(); }
    auto it = halves.find(e.id); if (it == halves.end()) it = halves.emplace(e.id, side::oncomingAtKerb(S, e, g.edgeList, [](const RideEdge& f) { return drives(f) && !f.tunnel; })).first;
    return it->second ? -jsMax(l, jsMin(2.6, e.width / 2 - side::HALF_EDGE)) : l;
  }
  mutable std::unordered_map<Id, bool> halves; mutable size_t halvesOf = (size_t)-1;   // laneOf's answers, until the map graph changes

  // traffic.ts:327 `all`
  const std::vector<std::unique_ptr<Vehicle>>& all() const { return vehicles; }
  /** the streets a vehicle is on now, added to `out` (traffic.ts:286 edgesInUse: game.ts prunes the map graph's far edges, and never one in use) */
  /** the map graph is about to tombstone these edges (game/map_graph.hpp MapGraphFiler::prune): what is cached by their ids goes */
  void forgetEdges(const std::unordered_set<Id>& ids) {
    for (Id id : ids) profPts.erase(id);
    traps.clear();
    streets.erase(std::remove_if(streets.begin(), streets.end(), [&](const RideEdge* e) { return ids.count(e->id) > 0; }), streets.end());  // last frame's list: setTransit reads it before the next update (a jump far away crashed on it)
  }
  void edgesInUse(std::unordered_set<Id>& out) const { for (const auto& v : vehicles) { out.insert(v->edgeId); if (v->next) out.insert(v->next->edgeId); } }
  double time() const { return t; }
  // traffic.ts:334 the cars as the crowd's cyclists see them
  std::vector<CarFootprint> footprints() const {
    std::vector<CarFootprint> out;
    for (auto& v : vehicles) out.push_back({v->edgeId, v->s, v->dir, v->speed, v->lane, halfLen(*v), halfWid(*v)});
    return out;
  }
  // traffic.ts:340 the crowd's cyclists, by edge:dir
  void setCyclists(const std::vector<CycleBody>& list) {
    cyclists.clear();
    for (const CycleBody& c : list) cyclists[laneKey(c.edgeId, c.dir)].push_back(c);
  }
  double clock() const { return t; }   // (port) what the signals are asked with: the lamps show the same
  bool privateCarOn(const Vehicle& v, const RideEdge& e) const { return !mayUse(v, e); }   // (port) for the report: where it may not be
  // ---- PORT-ONLY: a FREE rider (free_watch.hpp). updateFree is update() for a rider who is only a pose: he is looked for along each vehicle's own path, followed, passed with
  // FREE_AIR where there is room, braked for when he swerves or comes the wrong way, and never waited for for ever. Without it nothing here changes (the goldens).
  FreeWatch watch;
  double lazyFrom = 0;    // PORT-ONLY: m from the rider beyond which a vehicle is driven every 2nd frame, from LAZY_FAR times that every 4th, and rolls straight on in between (0: all, every frame, as the TS)
  static constexpr double LAZY_FAR = 1.6, LAZY_MOST = 0.15; unsigned lazyTurn = 0;   // LAZY_MOST: s at most in one go
  void takeTurns(double dt, Point at) {
    lazyTurn++; for (auto& vp : vehicles) {
      Vehicle& v = *vp; const double d = lazyFrom > 0 ? distance(v.at, at) : 0; const unsigned k = lazyFrom <= 0 || d < lazyFrom ? 1 : d < lazyFrom * LAZY_FAR ? 2 : 4;
      if (k == 1 || (lazyTurn + (unsigned)v.id) % k == 0 || v.owed + 2 * dt > LAZY_MOST) { v.due = dt + v.owed; v.owed = 0; continue; }
      v.due = 0; v.owed += dt; v.at.x += std::sin(v.heading) * v.speed * dt; v.at.z += std::cos(v.heading) * v.speed * dt;
    }
  }
  /** a street's height there (what the vehicles' `level` is) */
  std::optional<double> levelAt(const RideEdge& e, double s) { return hasHeights(e) ? std::optional<double>(profile(e, s).y) : std::nullopt; }
  bool free = false, abreast = true;   // abreast: several lanes on wide one-way streets (slotsOf)
  struct FreeStats { long rounds = 0, releases = 0, stops = 0; } freeStats;
  /** `walkers`: the crowd (Crowd::all()), of whom those near the rider are looked for in the road; null = none */
  template <class W = std::vector<int>>
  std::vector<Collision> updateFree(double dt, const FreePose& pose, const std::vector<const RideEdge*>& edgesNear, const W* walkers = nullptr) {
    free = true; calmFree(pose); if (favour) wedgeFree(pose, dt);
    if (dt > 0) watch.set(pose, dt);
    watch.feet.clear();
    if constexpr (!std::is_same<W, std::vector<int>>::value) if (walkers) for (auto& wp : *walkers) {
      const auto& w = *wp;
      if (w.kind == std::decay_t<decltype(w.kind)>::Cycle || std::fabs(w.at.x - pose.at.x) > (w.small ? CHILD_SEE : FREE_SEE) || std::fabs(w.at.z - pose.at.z) > (w.small ? CHILD_SEE : FREE_SEE)) continue;
      const double v = w.speed;
      watch.feet.push_back({w.at.x, w.at.z, std::sin(w.heading) * v, std::cos(w.heading) * v, w.y ? w.y : w.level, w.small});
    }
    RiderNow r; r.at = pose.at; r.heading = pose.heading; r.speed = jsMax(0, jsMin(pose.speed, jsHypot({watch.vx, watch.vz}) * 1.1 + 0.2)); r.edgeId = -1; r.box = watch.box; r.y = pose.y;
    if (favour && signals && pose.on && dt > 0) for (const LightAhead& l : ahead.lights) { const double d = l.dist - aheadGone(), eta = jsMax(0, d) / jsMax(2, pose.speed); if (d > -8 && eta < GW_SOON) signals->favour(l.node, l.bearing, eta, t, dt); }
    auto hits = update(dt, pose.on ? &r : nullptr, pose.at, edgesNear); if (dt > 0) jamFree(dt); return hits;
  }
  /** taken off the road: kept until the next step has made its lists, for `near`, `toward`, `boxed` and the lanes of this one still point at it (it was freed at once: garbage read as a street's id, out_of_range) */
  std::vector<std::unique_ptr<Vehicle>> gone_;
  void bury(size_t i) { gone_.push_back(std::move(vehicles[i])); vehicles.erase(vehicles.begin() + i); }
  // ---- in the rider's favour (rider_favour.hpp)
  std::vector<Point> clearWay; static constexpr double CLEAR_STEP = 8; int trackMoved = 0; TramWay tramWay;   // tramWay: the same from behind its tail (Trains::rideWay)
  /** a car that stands across or on the track before the tram rolls out of its way: along its own nose or tail, or sideways, where there is room; back when the tram is by */
  void rollOut(Vehicle& v, double dt) {
    double want = 0; const auto a = tramWay.at(v.at, 10);
    if (a && a->ahead < TW_OUT_S * tramWay.v + 10 && (v.speed < 1.5 || v.out > 0.05)) {
      const double sh = std::sin(v.heading), ch = std::cos(v.heading), c = std::fabs(sh * a->ux + ch * a->uz), s = std::sqrt(jsMax(0, 1 - c * c)), need = tramWay.half + halfWid(v) * c + halfLen(v) * s + TW_GIVE_AIR + tramWay.more + a->swing;
      if (std::fabs(a->lat) < need) {
        const auto far = [&](double x, double z) { const double n = x * a->uz - z * a->ux; return std::fabs(n) < 0.2 ? 99.0 : (need - a->lat * (n > 0 ? 1 : -1)) / std::fabs(n); };
        if (v.out > 0.05) want = far(v.outX, v.outZ);
        else { double best = 1e9; const double dx = s > 0.5 ? sh : a->uz, dz = s > 0.5 ? ch : -a->ux; for (int k = -1; k <= 1; k += 2) { const double m = far(dx * k, dz * k); Box b = boxOf(v.at.x + dx * k * m, v.at.z + dz * k * m, v.heading, sizeOf(v)); double cost = m + (s > 0.5 && k < 0 ? 1.5 : 0); for (Vehicle* o : withTrams()) if (o != &v && std::fabs(o->at.x - b.x) < 14 && std::fabs(o->at.z - b.z) < 14 && overlap(b, boxOfV(*o))) { cost += 8; break; } if (cost < best) { best = cost; want = m; v.outX = dx * k; v.outZ = dz * k; } } if (want > 0.05) trackMoved++; }
        want = jsMin(want, 9);
      }
      if (v.out > 0.05) want = jsMax(want, v.out);   // (not back before it is by)
    }
    const double r = (want > v.out ? +TW_OUT : 0.8) * dt; v.out += clamp(want - v.out, -r, r); v.at.x += v.outX * v.out; v.at.z += v.outZ * v.out;
  }
  /** the last word: nobody drives into the side of the tram the rider sits in */
  bool intoTram(Vehicle& v, const RideEdge& e, double dt) {
    if (tramWay.empty() || v.speed <= 0) return false; for (Vehicle* o : tramList()) { if (std::fabs(o->at.x - v.at.x) > 14 || std::fabs(o->at.z - v.at.z) > 14) continue; double h = v.heading; const Point q = onWay(v, wayOf(v, e), v.speed * dt + 0.4, v.dev, h); Box b = boxOfV(*o); if (overlap(boxOfV(v), b)) continue; b.halfWid += 0.2; if (overlap(boxOf(q.x, q.z, h + S * v.yaw, sizeOf(v)), b) && jsHypot({b.x - q.x, b.z - q.z}) < jsHypot({b.x - v.at.x, b.z - v.at.z}) + 0.3) return true; }
    return false;
  }
  /** m to where its way goes over the track the tram is about to run over; none */
  std::optional<double> trackAhead(const Vehicle& v, const RideEdge& e) {
    if (!tramWay.at(v.at, 32)) return std::nullopt; const Way w = wayOf(v, e); const double hl = halfLen(v), hw = halfWid(v), most = hl + 4 + v.speed * v.speed / 5;
    for (double d = 0; d <= most; d += 1) { double h = v.heading; const Point q = onWay(v, w, d, v.dev, h); const auto a = tramWay.at(q, 6); if (!a) continue; const double c = std::fabs(std::sin(h) * a->ux + std::cos(h) * a->uz); if (std::fabs(a->lat) > tramWay.half + hw * c + 0.4 + a->swing) continue; if (d < hl || (c > 0.8 && a->ahead > 15)) return std::nullopt; return a->ahead < TW_CROSS_S * tramWay.v + 6 ? std::optional<double>(d - hl) : std::nullopt; }
    return std::nullopt;
  }
  /** how far a car goes aside for the tram, + to the kerb: just off the track, until the tram is by */
  double giveFor(const Vehicle& v) const {
    const auto a = tramWay.at(v.at, 7); if (!a || a->ahead > TW_GIVE_AT) return 0; const double sh = std::sin(v.heading), ch = std::cos(v.heading), c = std::fabs(sh * a->ux + ch * a->uz); if (c < 0.7) return 0;
    const double r = ch * a->uz + sh * a->ux, lat = a->lat - S * v.dev * r - v.out * (v.outX * a->uz - v.outZ * a->ux), need = tramWay.half + halfWid(v) * c + halfLen(v) * std::sqrt(jsMax(0, 1 - c * c)) * 0.7 + TW_GIVE_AIR + a->swing, right = S * lat * r;   // right: metres its lane lies to the kerb side of the track, as it looks
    if (std::fabs(right) >= need) return 0; return clamp(right > -0.5 ? need - right : -need - right, -TW_GIVE, TW_GIVE);
  }
     // the track before the tram the rider sits in, a point every CLEAR_STEP m (Trains::wayAhead); empty: none
  bool favour = true; RiderAhead ahead; double calmUntil = -1, fillUntil = -1; bool fillWaits = false; Point wasAt{1e9, 1e9}; struct FavourStats { long turned = 0, sorted = 0, gone = 0, wedged = 0; } favourStats;
  bool helps() const { return free && favour; }
  /** how far he has come since `ahead` was looked up */
  double aheadGone() const { return ahead.path.empty() ? 0 : distance(ahead.path[0], watch.rider.at); }
  /** started, or put somewhere else: the cars close to him go */
  void calmFree(const FreePose& pose) {
    const bool jumped = distance(pose.at, wasAt) > CALM_JUMP; wasAt = pose.at; if (!jumped || !favour) return; calmUntil = t + CALM_S; fillUntil = t + CALM_WAIT; fillWaits = true; ahead.clear();
    for (size_t i = vehicles.size(); i-- > 0;) if (calmAt(vehicles[i]->at, pose.at, pose.heading)) bury(i);
  }
  /** he pedals and gets nowhere: what stands round him lets him through */
  void wedgeFree(const FreePose& p, double dt) {
    if (!p.on || !p.asking || distance(p.at, wedgedAt) > WEDGE_M) { wedgedAt = p.at; wedged = 0; return; }
    if ((wedged += dt) < WEDGE_S) return; wedged = 0;
    for (Vehicle* v : withTrams()) if (!v->passed && v->speed < 2 && distance(v->at, p.at) < WEDGE_R + halfLen(*v)) { v->passed = true; favourStats.wedged++; }
  }
  Point wedgedAt; double wedged = 0;
  bool calmAt(Point p, Point at, double heading) const { const double dx = p.x - at.x, dz = p.z - at.z, f = dx * std::sin(heading) + dz * std::cos(heading), l = dx * std::cos(heading) - dz * std::sin(heading); if (dx * dx + dz * dz < CALM_R * CALM_R || (f > 0 && f < CALM_AHEAD && std::fabs(l) < CALM_SIDE)) return true; for (const Point& q : ahead.path) if (distance(p, q) < CALM_SIDE) return true; return false; }
  /** who is stuck, for how long: standing, and no red light at the head of the queue */
  void jamFree(double dt) {
    std::unordered_map<int, Vehicle*> by; for (auto& v : vehicles) by[v->id] = v.get();
    for (int i = (int)vehicles.size() - 1; i >= 0; i--) {
      Vehicle& v = *vehicles[i]; bool red = false;
      if (v.why == "may not enter") { red = v.refused.rfind("light", 0) == 0; if (v.refused == "no room beyond") { auto it = by.find(v.roomBy); red = it != by.end() && it->second->redAhead; } } else if (const size_t k = v.why.rfind("car "); k != std::string::npos && k + 4 < v.why.size() && std::isdigit((unsigned char)v.why[k + 4])) { auto it = by.find(std::atoi(v.why.c_str() + k + 4)); red = it != by.end() && it->second->redAhead; }
      v.redAhead = red; if (distance(v.at, v.jamAt) > JAM_MOVED) { v.jamAt = v.at; v.jam = 0; }
      if (v.speed < JAM_STAND && !red) v.jam += dt;
      if (favour && v.jam > (v.why == "dead end" ? JAM_TURN : JAM_GONE) && hidden(v.at, JAM_FAR)) { by.erase(v.id); bury((size_t)i); favourStats.gone++; }
    }
  }
  /** cars going his way keep off the kerb, so that he can ride past them when they queue */
  double keepFree(const Vehicle& v, const RideEdge& e) {
    const bool cycle = t < v.byCycle; if (!favour || ((!watch.rider.on || !watch.level(levelOf(const_cast<Vehicle&>(v)), LEVELS)) && !cycle) || (v.inBox && v.inBox->turn != Turn::Straight)) return 0;
    const double dx = v.at.x - watch.rider.at.x, dz = v.at.z - watch.rider.at.z, rs = std::sin(watch.rider.heading), rc = std::cos(watch.rider.heading), f = dx * rs + dz * rc, l = dx * rc - dz * rs, hw = halfWid(v);
    if (!cycle) if (f > FILTER_FAR || f < -FILTER_BACK || std::fabs(l) > FILTER_SIDE || std::cos(v.heading - watch.rider.heading) < 0.7) return 0;
    const double base = laneOf(e) + v.slot, right = base + hw; double edge = e.width / 2; const double hs = std::sin(v.heading), hc = std::cos(v.heading);
    for (Vehicle* p : parkedList()) { const double px = p->at.x - v.at.x, pz = p->at.z - v.at.z; if (px * px + pz * pz > 64) continue; const double lat = v.lane + S * px * hc - S * pz * hs - halfWid(*p); if (lat > base) edge = jsMin(edge, lat); }
    return clamp(right + FILTER_GAP - edge, 0, jsMax(0, jsMin(FILTER_MOST, slotsOf(e) > 0 ? jsMin(base + e.width / 2 - hw, SLOT_WIDE - hw - SIZE_car.wid / 2 - FILTER_ABREAST) : e.oneway ? base + e.width / 2 - hw + FILTER_OVER : base - hw - FILTER_LEFT)));
  }
  /** what a free rider can run into, within `reach` of p: cars, buses, two-wheelers, trams and parked cars; not those that let him through (`passed`, `bumped`) */
  void movingBoxes(Point p, double reach, std::vector<MovingBox>& out) {
    std::vector<Vehicle*> list = withTrams(); const size_t moving = list.size(); for (Vehicle* q : parkedList()) if (std::find(list.begin(), list.end(), q) == list.end()) list.push_back(q);
    for (size_t k = 0; k < list.size(); k++) {
      Vehicle& v = *list[k];
      if (v.passed || v.bumped || std::fabs(v.at.x - p.x) > reach + BOX_PAD || std::fabs(v.at.z - p.z) > reach + BOX_PAD) continue;   // (one he has just been knocked down by is gone through until he is clear of it)
      const Box b = boxOfV(v); MovingBox m; m.x = b.x; m.z = b.z; m.halfLen = b.halfLen; m.halfWid = b.halfWid; m.heading = b.heading; m.vx = std::sin(b.heading) * v.speed; m.vz = std::cos(b.heading) * v.speed;
      m.bottom = v.y ? v.y : v.level; m.kind = !v.transit.empty() ? 3 : k >= moving ? 4 : v.kind == VehicleKind::Bus ? 1 : v.ride != TwoWheel::None ? 2 : 0; m.height = BOX_HEIGHT[m.kind]; m.id = v.uid; out.push_back(m);
    }
  }
  bool squeeze = true;
  double squeezeAfter = 5, squeezeLate = 15;
  bool rechooseOn = false;

  // traffic.ts:465 update — one step. `who` null = only the rider's point is known.
  std::vector<Collision> update(double dt, const RiderNow* who, Point at, const std::vector<const RideEdge*>& edgesNear) {
    if (cfg.density == 0 || dt <= 0) return {};
    t += dt;
    lastDt = dt;
    haveView = true;
    view = who ? View{at, std::sin(who->heading), std::cos(who->heading)} : View{at, 0, 0};
    streets.clear();
    for (const RideEdge* e : edgesNear) if (drives(*e)) streets.push_back(e);
    populate(at, streets);
    auto lanes = makeLanes();
    laneCache = lanes;
    auto boxes = occupancy();
    boxed.clear(); boxedSet.clear();
    toward.clear();
    for (auto& vp : vehicles) {
      Vehicle* v = vp.get();
      if (v->inBox) boxedAdd(v);
      const RideEdge* ve = g.findEdge(v->edgeId);
      if (ve) towardAdd(endNode(*v, *ve), v);
    }
    near.clear();
    for (auto& vp : vehicles) near[cellKey(std::floor(vp->at.x / NEAR_CELL), std::floor(vp->at.z / NEAR_CELL))].push_back(vp.get());
    gone_.clear();
    takeTurns(dt, at);
    for (auto& vp : vehicles) if (vp->due > 0) drive(*vp, vp->due, lanes, boxes, who);

    std::vector<Collision> hits;
    for (int i = (int)vehicles.size() - 1; i >= 0; i--) {
      Vehicle* v = vehicles[i].get(); if (v->due <= 0) continue;
      const double dt = v->due; move(*v, dt);
      if (distance(v->at, at) > cfg.range * 1.4 && hidden(v->at, 1.4)) { bury((size_t)i); continue; }
      v->still = v->speed < 0.1 ? (v->still.value_or(0)) + dt : 0;
      if ((v->bumped || v->passed) && who && jsHypot({v->at.x - who->at.x, v->at.z - who->at.z}) > 40) { v->bumped = false; v->passed = false; }
      if (v->still.value_or(0) > 35 && hidden(v->at, 0.5)) { bury((size_t)i); continue; }
      if (who && !v->bumped && !v->passed && v->speed > 2 && !otherLevel(*who, *v) && overlap(who->box, boxOfV(*v))) {
        v->bumped = true;
        hits.push_back({v, v->id, v->inBox ? v->inBox->nodeId : -1, v->at});
      }
    }
    // …and a MOVING streetcar or cable car (traffic.ts:526)
    if (who) for (Vehicle* v : tramList()) {
      if (!v->bumped && !v->passed && v->speed > 1 && !otherLevel(*who, *v) && overlap(who->box, boxOfV(*v))) {
        v->bumped = true;
        hits.push_back({v, v->id, -1, v->at});
      }
    }
    return hits;
  }

  // traffic.ts:358 setTransit — the streetcars and cable cars as stand-in vehicles (kept by id). `B`: .id .x .z .y .heading .speed .len .wid .kind
  template <class B>
  void setTransit(const std::vector<B>& bodies) {
    std::unordered_set<std::string> seen;
    for (const B& b : bodies) {
      seen.insert(b.id);
      auto it = trams.find(b.id);
      if (it == trams.end()) {
        auto nv = std::make_unique<Vehicle>();
        nv->id = -1; nv->kind = VehicleKind::Bus; nv->edgeId = -1; nv->s = 0; nv->dir = 1; nv->speed = 0; nv->cruise = 0; nv->lane = 0;
        nv->colour[0] = nv->colour[1] = nv->colour[2] = 1; nv->waiting = false;
        nv->at = {b.x, b.z}; nv->heading = 0; nv->driver = Driver{1, 2, 1, 2};
        nv->transit = b.kind == 3 ? "cable car" : "streetcar";
        it = trams.emplace(b.id, std::move(nv)).first;
        tramOrder.push_back(b.id);
      }
      Vehicle& v = *it->second;
      v.at = {b.x, b.z};
      v.y = b.y;
      v.heading = b.heading;
      v.speed = b.speed;
      v.size = Size{b.len, b.wid};
      const RideEdge* bestE = nullptr; double bestS = 0, bestD = 0; int bestDir = 1;
      for (const RideEdge* e : streets) {
        for (size_t i = 1; i < e->points.size(); i++) {
          const Point a = e->points[i - 1], c = e->points[i];
          const double dx = c.x - a.x, dz = c.z - a.z;
          const double l2 = dx * dx + dz * dz == 0 ? 1e-9 : dx * dx + dz * dz;
          const double t = jsMax(0, jsMin(1, ((b.x - a.x) * dx + (b.z - a.z) * dz) / l2));
          const double d = jsHypot({a.x + dx * t - b.x, a.z + dz * t - b.z});
          if (d > 4.5 || (bestE && d >= bestD)) continue;
          const double cos = (dx * jsSin(b.heading) + dz * jsCos(b.heading)) / std::sqrt(l2);
          if (std::fabs(cos) < 0.85) continue;
          double alongS = 0;
          for (size_t k = 1; k < i; k++) alongS += jsHypot({e->points[k].x - e->points[k - 1].x, e->points[k].z - e->points[k - 1].z});
          bestE = e; bestS = alongS + t * std::sqrt(l2); bestDir = cos > 0 ? 1 : -1; bestD = d;
        }
      }
      if (bestE) { v.edgeId = bestE->id; v.s = bestS; v.dir = bestDir; v.lane = laneOf(*bestE); }
      else v.edgeId = -1;
      v.inBox.reset();
      if (bestE) {
        const double toA = bestS, toB = bestE->length - bestS;
        const Id node = toA < toB ? bestE->a : bestE->b;
        const double r = signals ? signals->control(node)->radius : 6;
        if (jsMin(toA, toB) < r + b.len / 2) v.inBox = InBox{node, bestE->id, Turn::Straight};
      } else {
        bool have = false; Id nNode = 0, nFrom = 0; double nd = 0;
        for (const RideEdge* e : streets) {
          for (int end = 0; end < 2; end++) {
            const Id node = end == 0 ? e->a : e->b;
            const Point p = end == 0 ? e->points[0] : e->points.back();
            const double d = jsHypot({p.x - b.x, p.z - b.z});
            const double r = signals ? signals->control(node)->radius : 6;
            if (d < r + b.len / 2 && (!have || d < nd)) { have = true; nNode = node; nFrom = e->id; nd = d; }
          }
        }
        if (have) v.inBox = InBox{nNode, nFrom, Turn::Straight};
      }
      if ((v.bumped || v.passed) && jsHypot({v.at.x - view.at.x, v.at.z - view.at.z}) > 40) { v.bumped = false; v.passed = false; }
    }
    for (size_t i = tramOrder.size(); i-- > 0;) if (!seen.count(tramOrder[i])) { trams.erase(tramOrder[i]); tramOrder.erase(tramOrder.begin() + i); }
  }
  // traffic.ts:428 tramViews
  std::vector<Vehicle*> tramList() const { std::vector<Vehicle*> out; for (const auto& id : tramOrder) out.push_back(trams.at(id).get()); return out; }
  // traffic.ts:440 setParked — the kerb bays' and car parks' cars near the rider as standing vehicles (kept by the stall's id, in the order first seen: a JS Map).
  // `S`: .x .z .heading .id (double) .y (optional<double>) .kerb
  template <class S>
  void setParked(const std::vector<S>& stalls) {
    std::unordered_set<double> seen;
    for (const S& s : stalls) {
      seen.insert((double)s.id);
      auto it = parked.find((double)s.id);
      if (it == parked.end()) {
        auto nv = std::make_unique<Vehicle>();
        nv->id = -1; nv->kind = VehicleKind::Car; nv->edgeId = -1; nv->s = 0; nv->dir = 1; nv->speed = 0; nv->cruise = 0; nv->lane = 0;
        nv->colour[0] = nv->colour[1] = nv->colour[2] = 1; nv->waiting = false;
        nv->at = {s.x, s.z}; nv->heading = s.heading; nv->driver = Driver{1, 2, 1, 2}; nv->why = "parked";
        it = parked.emplace((double)s.id, std::move(nv)).first;
        parkedOrder.push_back((double)s.id);
      }
      Vehicle& v = *it->second;
      v.at = {s.x, s.z};
      v.heading = s.heading;
      v.y = s.y;
      v.why = s.kerb ? "parked kerb" : "parked";
      if (v.passed && haveView && jsHypot({v.at.x - view.at.x, v.at.z - view.at.z}) > PARKED_FORGET) v.passed = false;
    }
    for (size_t i = parkedOrder.size(); i-- > 0;) if (!seen.count(parkedOrder[i])) { parked.erase(parkedOrder[i]); parkedOrder.erase(parkedOrder.begin() + i); }
  }
  std::vector<Vehicle*> parkedList() const { std::vector<Vehicle*> out; for (double id : parkedOrder) out.push_back(parked.at(id).get()); return out; }
  /** false (`?without=parkplan`): the parked cars are solid and the valves open them, but the planners do not see them — the old way, to compare */
  bool parkedPlan = true;
  // traffic.ts:461 plannable / :463 withTrams: the traffic, the trams and (plannable: if parkedPlan) the parked cars; withTrams: all three
  std::vector<Vehicle*> plannable() const { std::vector<Vehicle*> out; for (auto& v : vehicles) out.push_back(v.get()); for (Vehicle* t : tramList()) out.push_back(t); if (parkedPlan) for (Vehicle* p : parkedList()) out.push_back(p); return out; }
  std::vector<Vehicle*> withTrams() const { std::vector<Vehicle*> out; for (auto& v : vehicles) out.push_back(v.get()); for (Vehicle* t : tramList()) out.push_back(t); for (Vehicle* p : parkedList()) out.push_back(p); return out; }

  // traffic.ts:607 THE PARKING LINE: how far to the kerb side of the rider the nearest inner side of the cars parked there is (nullopt: none); `nudged` in kerb coordinates
  std::optional<double> parkedLine(const RiderNow& rider, double nudged) {
    const double fx = std::sin(rider.heading), fz = std::cos(rider.heading), rx = std::cos(rider.heading), rz = -std::sin(rider.heading);
    std::optional<double> best;
    for (Vehicle* vp : parkedList()) {
      Vehicle& v = *vp;
      if (v.why != "parked kerb") continue;
      const double dx = v.at.x - rider.at.x, dz = v.at.z - rider.at.z;
      const double f = dx * fx + dz * fz, l = S * (dx * rx + dz * rz);
      if (f < -PARK_LINE_BACK || f > PARK_LINE_AHEAD || l + nudged <= PARK_LINE_MIN || otherLevel(rider, v)) continue;
      const double inner = l - std::fabs(std::cos(v.heading - rider.heading)) * SIZE_car.wid / 2 - std::fabs(std::sin(v.heading - rider.heading)) * SIZE_car.len / 2;
      if (!best || inner < *best) best = inner;
    }
    return best;
  }

  // traffic.ts:569 the vehicle standing where `box` would be (the rider's step ended inside a car)
  const Vehicle* solidAt(const RiderNow& rider, const Box& box) {
    for (Vehicle* vp : withTrams()) {
      Vehicle& v = *vp;
      if (v.bumped || v.passed || v.speed > 2 || jsHypot({v.at.x - box.x, v.at.z - box.z}) > 20 || otherLevel(rider, v)) continue;
      const Box b = boxOfV(v);
      if (overlap(box, b) && !overlap(rider.box, b)) return &v;
    }
    return nullptr;
  }
  // :584
  int squeezeAround(const RiderNow& rider, double rr = 10) {
    int n = 0;
    for (Vehicle* vp : withTrams()) {
      Vehicle& v = *vp;
      if (v.passed || v.speed > 2 || jsHypot({v.at.x - rider.at.x, v.at.z - rider.at.z}) > rr || otherLevel(rider, v)) continue;
      v.passed = true; n++;
    }
    return n;
  }
  // :595
  bool creeping(const Box& box) {
    for (Vehicle* vp : withTrams()) { Vehicle& v = *vp; if (v.passed && jsHypot({v.at.x - box.x, v.at.z - box.z}) < 20 && overlap(box, boxOfV(v))) return true; }
    return false;
  }

  // :625 how far the street's cars leave the rider room to either side (left <= 0 <= right)
  struct Side { double left, right; };
  Side alongside(const RiderNow& rider) {
    const double fx = std::sin(rider.heading), fz = std::cos(rider.heading), rx = std::cos(rider.heading), rz = -std::sin(rider.heading);
    const double margin = SIZE_bike.wid / 2 + 0.15, reach = SIZE_bike.len / 2 + 0.3;
    double left = -INFINITY, right = INFINITY;
    for (Vehicle* vp : plannable()) {
      Vehicle& v = *vp;
      if (v.passed || jsHypot({v.at.x - rider.at.x, v.at.z - rider.at.z}) > 16 || otherLevel(rider, v)) continue;
      const Box b = boxOfV(v);
      double f0, f1, l0, l1;
      corners(b, rider, fx, fz, rx, rz, f0, f1, l0, l1);
      if (f1 < -reach || f0 > reach) continue;
      if (l1 < 0) left = jsMax(left, l1 + margin);
      else if (l0 > 0) right = jsMin(right, l0 - margin);
    }
    return {jsMin(0, left), jsMax(0, right)};
  }

  // :654
  std::optional<double> weave(const RiderNow& rider, double left, double right, double prefer = 0, std::optional<double> prev = std::nullopt, const std::vector<Body>& others = {}) {
    const double look = jsMax(10, rider.speed * 3);
    const double fx = std::sin(rider.heading), fz = std::cos(rider.heading), rx = std::cos(rider.heading), rz = -std::sin(rider.heading);
    const double margin = SIZE_bike.wid / 2 + 0.2;
    std::vector<std::pair<double, double>> blocked;
    for (Vehicle* vp : plannable()) {
      Vehicle& v = *vp;
      if (jsHypot({v.at.x - rider.at.x, v.at.z - rider.at.z}) > look + 14 || otherLevel(rider, v)) continue;
      if (v.speed > 2 && (v.speed > CRAWL || std::cos(v.heading - rider.heading) < 0.5)) continue;
      const Box b = boxOfV(v);
      double f0, f1, l0, l1;
      corners(b, rider, fx, fz, rx, rz, f0, f1, l0, l1);
      if (f1 < -SIZE_bike.len / 2 || f0 > look) continue;
      blocked.push_back({l0 - margin, l1 + margin});
    }
    for (const Body& o : others) {
      const double ox = o.box.x - rider.at.x, oz = o.box.z - rider.at.z;
      const double f = ox * fx + oz * fz, l = ox * rx + oz * rz;
      if (f < -SIZE_bike.len / 2 || f > look || std::fabs(l) > 6) continue;
      if (o.speed > 1 && std::cos(o.heading - rider.heading) > -0.5) continue;
      const double half = std::fabs(o.box.halfWid * std::cos(o.heading - rider.heading)) + std::fabs(o.box.halfLen * std::sin(o.heading - rider.heading));
      blocked.push_back({l - half - margin, l + half + margin});
    }
    auto free_ = [&](double l) { for (auto& ab : blocked) if (!(l < ab.first || l > ab.second)) return false; return true; };
    const double want = jsMax(left, jsMin(right, prefer));
    if (free_(want) && free_(0) && std::fabs(want) < 0.05) return 0.0;
    std::optional<double> best;
    double cost = INFINITY;
    std::vector<double> cands{0, want};
    if (prev) cands.push_back(*prev);
    for (auto& ab : blocked) { cands.push_back(ab.first - 0.01); cands.push_back(ab.second + 0.01); }
    for (double l : cands) {
      if (l < left - 1e-9 || l > right + 1e-9 || !free_(l)) continue;
      const double c = std::fabs(l - want) + 0.3 * std::fabs(l) - (prev && std::fabs(l - *prev) < 0.15 ? 0.5 : 0);
      if (c < cost) { cost = c; best = l; }
    }
    return best;
  }

  // :726 the car the rider follows (the ride model's `leader`)
  std::optional<Leader> leaderFor(RiderNow rider, double shift = 0, bool probe = false) {
    if (shift != 0) {
      const double rx = std::cos(rider.heading), rz = -std::sin(rider.heading);
      rider.at = {rider.at.x + rx * shift, rider.at.z + rz * shift};
      rider.box.x += rx * shift; rider.box.z += rz * shift;
    }
    const bool descent = rider.grade < DESCENT;
    const RideEdge* e = g.findEdge(rider.edgeId);
    if (!e) return std::nullopt;
    const double lat = lateral(*e, rider.s, rider.at);
    std::optional<Leader> best;
    Vehicle* bestV = nullptr;
    if (!descent) for (auto& vp : vehicles) {
      Vehicle& v = *vp;
      if (v.edgeId != e->id || v.dir != rider.dir || v.bumped || v.passed || v.why == "rider in lane") continue;
      const double gap = (v.s - rider.s) * rider.dir;
      if (gap <= 0) continue;
      if (std::fabs(S * v.lane * v.dir - lat) > halfWid(v) + SIZE_bike.wid / 2 + 0.15) continue;
      const double clear = gap - halfLen(v) - SIZE_bike.len / 2;
      if (!best || clear < best->gap) { best = Leader{clear, v.speed}; bestV = &v; }
    }
    const double fx = std::sin(rider.heading), fz = std::cos(rider.heading);
    for (Vehicle* vp : plannable()) {
      Vehicle& v = *vp;
      if (v.bumped || v.passed || jsHypot({v.at.x - rider.at.x, v.at.z - rider.at.z}) > 32 || otherLevel(rider, v)) continue;
      if (v.speed > 1.5 && std::cos(v.heading - rider.heading) < 0.5) continue;
      if (descent && v.speed > 1.5) continue;
      const Box box = boxOfV(v);
      if ((v.at.x - rider.at.x) * fx + (v.at.z - rider.at.z) * fz < 0 || overlap(rider.box, box)) continue;
      for (double d = 0.5; d <= 25; d += 0.75) {
        if (best && d > best->gap) break;
        Box rb = rider.box; rb.x = rider.at.x + fx * d; rb.z = rider.at.z + fz * d;
        if (overlap(rb, box)) {
          const double gap = jsMax(0, d - 0.75);
          if (!best || gap < best->gap) { best = Leader{gap, v.speed}; bestV = &v; }
          break;
        }
      }
    }
    if (probe) return best;
    const Vehicle* holder = best ? bestV : nullptr;
    if (holder && holder->uid == heldBy) {
      heldFor += lastDt;
      if (heldFor > (holder->speed < 2 ? (squeeze ? squeezeAfter : squeezeLate) : 20)) { bestV->passed = true; heldBy = 0; heldFor = 0; return std::nullopt; }
    } else { heldBy = holder ? holder->uid : 0; heldFor = 0; }
    return best;
  }

  void forget(Id edgeId) { target.erase(edgeId); }

  Box boxOfV(const Vehicle& v) const { return boxOf(v.at.x, v.at.z, v.heading, sizeOf(v)); }

 private:
  const RideGraph& g;
  TrafficConfig cfg;
  Signals* signals;
  std::function<double(Point)> zoneFactor, taxis; std::function<double(const RideEdge&)> bayLeft;
  std::function<bool(const RideEdge&)> carFree, closed;
  std::function<double(const RideEdge&)> edgeFactor;
  bool lookAhead;
  TwoWheelShares twoShares;
  std::vector<std::unique_ptr<Vehicle>> vehicles;
  std::unordered_map<int64_t, double> busRuns;
  std::unordered_map<Id, int> target;
  double t = 0, lastDt = 0;
  uint64_t heldBy = 0;  // vehicle uid, 0 = none (the TS holds the Vehicle: identity, not id; a pointer could dangle once the vehicle retires)
  double heldFor = 0;
  struct Cell { int64_t k; bool operator==(const Cell& o) const { return k == o.k; } };
  static int64_t cellKey(double cx, double cz) { return ((int64_t)cx << 32) ^ ((int64_t)cz & 0xffffffffLL); }
  std::unordered_map<int64_t, std::vector<Vehicle*>> near;
  using Lanes = std::unordered_map<int64_t, std::vector<Vehicle*>>;
  Lanes laneCache;
  std::vector<Vehicle*> boxed;  // insertion-ordered Set
  std::unordered_set<Vehicle*> boxedSet;
  void boxedAdd(Vehicle* v) { if (boxedSet.insert(v).second) boxed.push_back(v); }
  std::unordered_map<Id, std::vector<Vehicle*>> toward;
  void towardAdd(Id node, Vehicle* v) { toward[node].push_back(v); }
  struct View { Point at; double fx = 0, fz = 0; } view;
  bool haveView = false;  // (the TS `this.view` is null until the first update)
  int nextId = 1;
  double refillAt = 0;
  Rng r;
  std::vector<const RideEdge*> streets;
  std::unordered_map<double, std::unique_ptr<Vehicle>> parked;  // traffic.ts:458 (a Map: parkedOrder is its insertion order)
  std::vector<double> parkedOrder;
  std::unordered_map<std::string, std::unique_ptr<Vehicle>> trams;  // traffic.ts:426 (a Map: tramOrder is its insertion order)
  std::vector<std::string> tramOrder;
  std::unordered_map<Id, std::vector<Point>> dummy_;
  std::unordered_map<Id, std::vector<ProfPt>> profPts;
  std::unordered_map<int64_t, std::vector<CycleBody>> cyclists;
  std::unordered_map<Id, Id> clusters;

  bool mayUse(const Vehicle& v, const RideEdge& e) const { return !closed(e) && (v.kind == VehicleKind::Bus || v.taxi || !carFree(e)); }  // :290
  const std::vector<ProfPt>& profPtsOf(const RideEdge& e) {
    auto it = profPts.find(e.id);
    if (it != profPts.end()) return it->second;
    std::vector<ProfPt> p; p.reserve(e.points.size());
    for (const Point& q : e.points) p.push_back({q.x, q.z});
    return profPts.emplace(e.id, std::move(p)).first->second;
  }
  ProfileOut profile(const RideEdge& e, double s) { return profileAt(profPtsOf(e), e.hasHeights ? &e.heights : nullptr, s); }
  bool hasHeights(const RideEdge& e) const { return e.hasHeights && !e.heights.empty(); }  // `e.heights?.length`

  Size sizeOf(const Vehicle& v) const { return v.size ? *v.size : (v.kind == VehicleKind::Bus ? SIZE_bus : SIZE_car); }  // :925
  double halfLen(const Vehicle& v) const { return sizeOf(v).len / 2; }
  double halfWid(const Vehicle& v) const { return sizeOf(v).wid / 2; }

  static void corners(const Box& b, const RiderNow& rider, double fx, double fz, double rx, double rz, double& f0, double& f1, double& l0, double& l1) {
    const double bf0 = std::sin(b.heading), bf1 = std::cos(b.heading), br0 = std::cos(b.heading), br1 = -std::sin(b.heading);
    f0 = INFINITY; f1 = -INFINITY; l0 = INFINITY; l1 = -INFINITY;
    const int ac[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    for (auto& q : ac) {
      const double x = b.x + bf0 * b.halfLen * q[0] + br0 * b.halfWid * q[1] - rider.at.x;
      const double z = b.z + bf1 * b.halfLen * q[0] + br1 * b.halfWid * q[1] - rider.at.z;
      const double f = x * fx + z * fz, l = x * rx + z * rz;
      f0 = jsMin(f0, f); f1 = jsMax(f1, f); l0 = jsMin(l0, l); l1 = jsMax(l1, l);
    }
  }

  // :879 hidden: out of the rider's sight
  bool hidden(Point p, double far = 0.95) const {
    const double dx = p.x - view.at.x, dz = p.z - view.at.z;
    const double d = jsHypot({dx, dz});
    if (d > cfg.range * far) return true;
    if (view.fx == 0 && view.fz == 0) return false;
    return dx * view.fx + dz * view.fz < -20 && d > 35;
  }

  // :930 cluster: the junction a node belongs to (nodes joined by edges < 12 m, at most 12 of them), named by its lowest node
  Id cluster(Id node) {
    auto hit = clusters.find(node);
    if (hit != clusters.end()) return hit->second;
    std::unordered_set<Id> seen{node};
    std::vector<Id> todo{node};
    while (!todo.empty()) {
      const Id n = todo.back(); todo.pop_back();
      const Node* nd = g.findNode(n);
      if (!nd) continue;
      for (Id id : nd->edges) {
        const RideEdge* e = g.findEdge(id);
        if (!e || e->length >= 12) continue;
        for (Id m : {e->a, e->b}) if (!seen.count(m) && seen.size() < 12) { seen.insert(m); todo.push_back(m); }
      }
    }
    Id name = *seen.begin();
    for (Id n : seen) name = std::min(name, n);
    for (Id n : seen) clusters[n] = name;
    return name;
  }

  std::optional<double> levelOf(Vehicle& v) {  // :955
    if (v.y) return v.y;
    const RideEdge* e = g.findEdge(v.edgeId);
    if (e && hasHeights(*e)) return profile(*e, v.s).y;
    return std::nullopt;
  }
  bool otherLevel(const RiderNow& rider, const Vehicle& vc) {  // :961
    if (!rider.y) return false;
    Vehicle& v = const_cast<Vehicle&>(vc);
    const auto y = levelOf(v);
    return y && std::fabs(*y - *rider.y) > LEVELS;
  }

  double sweep(const Vehicle& v, const Box& box, double reach, const Box& other) const {  // :966
    const double fx = std::sin(v.heading), fz = std::cos(v.heading);
    for (double d = 0.25; d <= reach; d += 0.75) { Box b = box; b.x = box.x + fx * d; b.z = box.z + fz * d; if (overlap(b, other)) return d; }
    return -1;
  }

  double lateral(const RideEdge& e, double s, Point p) const {  // :1007
    const Point c = pointAlong(e.points, clamp(s, 0, e.length));
    const Point q = pointAlong(e.points, clamp(s + 1, 0, e.length));
    const bool back = s + 1 > e.length;
    const double h = back ? std::atan2(c.x - q.x, c.z - q.z) + JS_PI : std::atan2(q.x - c.x, q.z - c.z);
    const double nx = std::cos(h), nz = -std::sin(h);
    return (p.x - c.x) * nx + (p.z - c.z) * nz;
  }

  // :980 the rider's extent across the street in the vehicle's frame
  void riderSpan(const RideEdge& e, const RiderNow& rider, int dir, double& lo, double& hi) const {
    const Box& b = rider.box;
    const double fx = std::sin(b.heading), fz = std::cos(b.heading), rx = std::cos(b.heading), rz = -std::sin(b.heading);
    lo = INFINITY; hi = -INFINITY;
    const int ac[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    for (auto& q : ac) {
      const double l = lateral(e, rider.s, {b.x + fx * b.halfLen * q[0] + rx * b.halfWid * q[1], b.z + fz * b.halfLen * q[0] + rz * b.halfWid * q[1]}) * dir * S;
      lo = jsMin(lo, l); hi = jsMax(hi, l);
    }
  }

  // :992 the lateral offset to pass a rider stopped in the lane, or none
  std::optional<double> passLane(const Vehicle& v, const RideEdge& e, double r0, double r1, const RiderNow& rider, const Lanes& lanes) {
    const double hw = halfWid(v);
    const double home = laneOf(e);
    double farSide = -(e.width / 2) + 0.2;
    if (!e.oneway) {
      double wide = SIZE_car.wid / 2;
      bool coming = false;
      auto it = lanes.find(laneKey(e.id, -v.dir));
      if (it != lanes.end()) for (Vehicle* o : it->second) { wide = jsMax(wide, halfWid(*o)); if (std::fabs(o->s - rider.s) < 50) coming = true; }
      farSide = jsMax(farSide, -(home - wide) + 0.2 - (coming ? 0 : PASS_INTRUDE));
    }
    const double left = r0 - PASS_AIR - hw, right = r1 + PASS_AIR + hw;
    const bool canLeft = left - hw >= farSide;
    const bool canRight = right + hw <= e.width / 2 - 0.2;
    if (canLeft && canRight) return std::fabs(right - home) + 0.5 < std::fabs(left - home) ? right : left;
    return canLeft ? std::optional<double>(left) : canRight ? std::optional<double>(right) : std::nullopt;
  }

  Id endNode(const Vehicle& v, const RideEdge& e) const { return v.dir > 0 ? e.b : e.a; }
  double toGo(const Vehicle& v, const RideEdge& e) const { return v.dir > 0 ? e.length - v.s : v.s; }

  // :1030 populate
  std::unordered_set<Id> jammed;   // streets where somebody is stuck
  void populate(Point at, const std::vector<const RideEdge*>& edgesNear) {
    std::unordered_map<Id, int> count;
    for (auto& v : vehicles) count[v->edgeId]++;
    if (helps()) { jammed.clear(); for (auto& v : vehicles) if (v->jam > JAM_FEED) jammed.insert(v->edgeId); }
    bool refill = t >= refillAt;
    if (refill) refillAt = t + 1;
    double wanted = 0;
    std::vector<const RideEdge*> nearE;
    for (const RideEdge* e : edgesNear) {
      if (!drives(*e) || e->length < 12) continue;
      const Point mid = pointAlong(e->points, e->length / 2);
      if (fillWaits && distance(mid, at) < CALM_SEEN) { fillWaits = false; fillUntil = t + CALM_FILL; }   // (the map round him came late: the seconds in which cars may appear count from here)
      if (distance(mid, at) > cfg.range) continue;
      nearE.push_back(e);
      auto it = target.find(e->id);
      wanted += it == target.end() ? 0 : it->second;
    }
    if (refill && (double)vehicles.size() >= wanted) refill = false;
    for (const RideEdge* ep : nearE) {
      const RideEdge& e = *ep;
      if (!drives(e) || e.length < 12 || blindAlley(e, 1) || blindAlley(e, -1)) continue;
      if (closed(e)) continue;
      const Point mid = pointAlong(e.points, e.length / 2);
      if (distance(mid, at) > cfg.range) continue;
      auto known = target.find(e.id);
      const bool first = known == target.end();
      int want;
      if (first) {
        const double w = (e.length / 1000) * cfg.density * zoneFactor(mid) * (carFree(e) ? 0.4 : 1) * edgeFactor(e);
        Rng r0((double)e.id);
        want = (int)(std::floor(w) + (r0() < w - std::floor(w) ? 1 : 0));
        target[e.id] = want;
      } else want = known->second;
      auto ch = count.find(e.id);
      const int have = ch == count.end() ? 0 : ch->second;
      if (have >= want || (!first && !refill)) continue;
      if (helps() && !first && jammed.count(e.id)) continue;
      Rng rr((double)(toInt32((double)e.id) ^ imul(std::floor(t), (double)0x9e3779b1)));
      for (int k = have, tries = 0; k < want && tries < want * 3; tries++) {
        const int dir = e.oneway ? 1 : rr() < 0.5 ? 1 : -1;
        if (!allowed(e, dir)) continue;
        const double s = 3 + rr() * jsMax(0, e.length - 6);
        const Point p = pointAlong(e.points, s);
        if (helps() && t < calmUntil && calmAt(p, at, watch.rider.heading)) continue;
        if (t > 1.5 && !(helps() && t < fillUntil) ? !hidden(p) : distance(p, at) < 25) continue;
        const bool free_ = carFree(e);
        const bool bus = (free_ ? rr() < BUS_SHARE_CARFREE : (rr() < BUS_SHARE && e.width >= 8)) && busRun(e, dir) >= cfg.range * BUS_RUN;
        const bool taxi = !bus && (free_ || (toUint32((double)nextId * 2654435761.0) % 100) < 8 * taxis(mid));
        const TwoWheel ride = bus || taxi ? TwoWheel::None : twoWheelOf(nextId, twoShares);
        const double half = (ride != TwoWheel::None ? TWO_SIZE[(int)ride] : bus ? SIZE_bus : SIZE_car).len / 2;
        bool crowded = false;
        for (auto& o : vehicles) if (o->edgeId == e.id && o->dir == dir && std::fabs(o->s - s) < half + halfLen(*o) + BUMPER + 12) { crowded = true; break; }
        if (helps()) for (auto& o : vehicles) if (const Point a = pointAlong(e.points, clamp(s + dir * 1.5, 0, e.length)); distance(o->at, Point{p.x + S * laneOf(e) * (a.z - p.z) / 1.5, p.z - S * laneOf(e) * (a.x - p.x) / 1.5}) < half + halfLen(*o) + 1) { crowded = true; break; }   // (nor on the next piece of the street)
        if (crowded) continue;
        const Point q = pointAlong(e.points, clamp(s + dir * 1.5, 0, e.length));
        const double heading = std::atan2(q.x - p.x, q.z - p.z);
        auto v = std::make_unique<Vehicle>();
        v->id = nextId++;
        v->kind = bus ? VehicleKind::Bus : VehicleKind::Car;
        v->edgeId = e.id; v->s = s; v->dir = dir;
        v->cruise = ride != TwoWheel::None ? TWO_CRUISE[(int)ride][0] + rr() * TWO_CRUISE[(int)ride][1] : (bus ? 4.5 : 5) + rr() * 2.5;
        v->speed = 2 + rr() * 2;
        v->lane = laneOf(e);
        if (ride != TwoWheel::None) { v->ride = ride; v->size = TWO_SIZE[(int)ride]; }
        double c[3] = {0, 0, 0};
        if (!bus) { const int ci = (int)std::floor(rr() * 10); for (int j = 0; j < 3; j++) c[j] = CAR_COLOURS[ci][j]; }
        if (bus) { c[0] = 0.85; c[1] = 0.35; c[2] = 0.18; } else if (taxi) { c[0] = 0.95; c[1] = 0.78; c[2] = 0.12; }
        for (int j = 0; j < 3; j++) v->colour[j] = c[j];
        v->taxi = taxi;
        v->at = p; v->heading = heading;
        v->driver = bus ? Driver{0.9, 1.8, 1.7, 2.5} : [&] { Driver d; d.a = 1.2 + rr() * 0.9; d.b = 1.8 + rr() * 0.9; d.T = 1.0 + rr() * 0.7; d.s0 = 1.8 + rr() * 0.9; return d; }();
        vehicles.push_back(std::move(v));
        k++;
      }
    }
  }

  bool blindAlley(const RideEdge& n, int dir) {  // :1097
    if (free) return trapFree(n, dir);
    if (n.kind != "service") return false;
    const Node* far = g.findNode(dir > 0 ? n.b : n.a);
    if (!far) return false;
    for (Id id : far->edges) {
      if (id == n.id) continue;
      const RideEdge* o = g.findEdge(id);
      if (o && (allowed(*o, 1) || allowed(*o, -1))) return false;
    }
    return true;
  }

  Lanes makeLanes() {  // :1111 lanes
    Lanes m;
    for (auto& v : vehicles) m[laneKey(v->edgeId, v->dir)].push_back(v.get());
    for (Vehicle* t : tramList()) if (t->edgeId >= 0) m[laneKey(t->edgeId, t->dir)].push_back(t);  // (the trams that run along a street too: setTransit)
    for (auto& kv : m) std::stable_sort(kv.second.begin(), kv.second.end(), [](Vehicle* p, Vehicle* q) { return q->s * q->dir - p->s * p->dir < 0; });
    return m;
  }
  std::unordered_map<Id, std::vector<Vehicle*>> occupancy() {  // :1124
    std::unordered_map<Id, std::vector<Vehicle*>> m;
    for (auto& v : vehicles) if (v->inBox) m[v->inBox->nodeId].push_back(v.get());
    for (Vehicle* t : tramList()) if (t->inBox) m[t->inBox->nodeId].push_back(t);  // (and the trams in a junction: setTransit)
    return m;
  }

  int arms(Id node) {  // :1166
    const Node* n = g.findNode(node);
    int c = 0;
    if (n) for (Id id : n->edges) { const RideEdge* o = g.findEdge(id); if (o && drives(*o)) c++; }
    return c;
  }

  struct Onward { Id edgeId; int dir; Turn turn; };
  struct XE { Exit x; int dir; const RideEdge* n; };
  std::vector<XE> exitsOf(Id node, Id from) {
    std::vector<XE> xs;
    for (const Exit& x : ride::exits(g, node, from)) { const RideEdge* n = &g.edge(x.edgeId); xs.push_back({x, n->a == node ? 1 : -1, n}); }
    return xs;
  }

  std::optional<Onward> busOnward(Id node, Id from) {  // :1153
    std::vector<XE> xs;
    for (auto& e : exitsOf(node, from)) if (allowed(*e.n, e.dir) && !closed(*e.n) && !blindAlley(*e.n, e.dir)) xs.push_back(e);
    const XE* k = nullptr;
    if (xs.size() == 1 && arms(node) <= 2) k = &xs[0];
    else for (auto& e : xs) if (e.x.turn == Turn::Straight) { k = &e; break; }
    if (!k) return std::nullopt;
    return Onward{k->x.edgeId, k->dir, k->x.turn};
  }

  double busRun(const RideEdge& e, int dir) {  // :1172
    const int64_t key = laneKey(e.id, dir);
    auto hit = busRuns.find(key);
    if (hit != busRuns.end()) return hit->second;
    const double cap = cfg.range * BUS_RUN;
    std::unordered_set<Id> seen{e.id};
    Id node = dir > 0 ? e.b : e.a, from = e.id;
    double total = 0;
    while (total < cap) {
      const auto on = busOnward(node, from);
      if (!on) break;
      const RideEdge* n = g.findEdge(on->edgeId);
      if (!n || seen.count(n->id)) break;
      seen.insert(n->id);
      total += n->length;
      node = on->dir > 0 ? n->b : n->a;
      from = n->id;
    }
    if (total >= cap) busRuns[key] = total;
    return total;
  }

  void choose(Vehicle& v, const RideEdge& e, Id node) {  // :1198
    std::vector<XE> xs;
    for (auto& x : exitsOf(node, e.id)) if (allowed(*x.n, x.dir)) xs.push_back(x);
    if (xs.empty() && free) for (auto& x : exitsOf(node, e.id)) if (narrowFree(*x.n, x.dir)) xs.push_back(x);
    if (xs.empty()) return;
    if (v.kind == VehicleKind::Bus) { auto o = busOnward(node, e.id); v.next = o ? std::optional<Next>(Next{o->edgeId, o->dir, o->turn}) : std::nullopt; return; }
    bool open = false, legal = false;
    for (auto& x : xs) { if (!blindAlley(*x.n, x.dir)) open = true; if (mayUse(v, *x.n)) legal = true; }
    std::vector<double> w;
    for (auto& x : xs) w.push_back(open && blindAlley(*x.n, x.dir) ? 0 : legal && !mayUse(v, *x.n) ? 0 : x.x.turn == Turn::Straight ? 6 : 2);
    if (helps()) for (size_t i = 0; i < xs.size(); i++) if (xs[i].n->kind == "service") w[i] *= LANE_TURN;
    double sum = 0; for (double q : w) sum = sum + q;  // reduce((p,q) => p+q, 0)
    double u = r() * sum;
    size_t k = 0;
    for (; k + 1 < xs.size(); k++) { u -= w[k]; if (u <= 0) break; }
    v.next = Next{xs[k].x.edgeId, xs[k].dir, xs[k].x.turn};
  }

  double radiusAt(Id node) { return signals ? signals->control(node)->radius : 6; }  // `signals?.control(node).radius ?? 6`

  void rechoose(Vehicle& v, const RideEdge& e, Id node) {  // :1230
    if (!v.next) return;
    const Next was = *v.next;
    const double rad = radiusAt(node);
    const double need = rad + 2 * halfLen(v) + v.driver.s0 + 2;
    std::vector<XE> xs;
    for (auto& x : exitsOf(node, e.id)) {
      if (v.kind == VehicleKind::Bus && x.x.turn != Turn::Straight) continue;
      if (!(x.x.edgeId != was.edgeId && allowed(*x.n, x.dir) && !blindAlley(*x.n, x.dir) && mayUse(v, *x.n))) continue;
      auto q = laneCache.find(laneKey(x.n->id, x.dir));
      Vehicle* last = q != laneCache.end() && !q->second.empty() ? q->second.back() : nullptr;
      const double room = last ? (last->dir > 0 ? last->s : x.n->length - last->s) - halfLen(*last) : roomThrough(*x.n, x.dir, 0);
      if (room >= need) xs.push_back(x);
    }
    if (xs.empty()) return;
    const size_t k = (size_t)std::floor(r() * (double)xs.size());
    v.next = Next{xs[k].x.edgeId, xs[k].dir, xs[k].x.turn};
    v.refused.clear();
  }

  bool conflicts(Id aFrom, Turn aTurn, Id bFrom, Turn bTurn, Id node) {  // :1262
    if (aFrom == bFrom) return false;
    std::shared_ptr<const Control> c = signals ? signals->control(node) : nullptr;
    const Arm* aa = c ? c->arm(aFrom) : nullptr;
    const Arm* bb = c ? c->arm(bFrom) : nullptr;
    const bool opposite = aa && bb && std::fabs(std::cos(aa->bearing - bb->bearing)) > SQRT1_2 && std::cos(aa->bearing - bb->bearing) < 0;
    return !(opposite && aTurn != ACROSS && bTurn != ACROSS);
  }

  bool tailIn(const Vehicle& o, Id node) {  // :1280
    const double len = 2 * halfLen(o);
    if (len < 7) return false;
    const Node* nd = g.findNode(node);
    if (!nd) return false;
    const double rad = radiusAt(node);
    const double bx = o.at.x - std::sin(o.heading) * len / 2, bz = o.at.z - std::cos(o.heading) * len / 2;
    return jsHypot({bx - nd->at.x, bz - nd->at.z}) < rad;
  }

  int roomWho = -1;   // (who it was that left no room)
  double roomThrough(const RideEdge& e, int dir, int depth, const Vehicle* me = nullptr) {   // (me, in the rider's favour only: cars abreast of its own lane take no room)  // :1292
    if (e.length >= 40 || depth >= 2) return INFINITY;
    const Id node = dir > 0 ? e.b : e.a;
    const double rad = radiusAt(node);
    auto xs = ride::exits(g, node, e.id);
    const Exit* on = nullptr;
    for (auto& x : xs) if (x.turn == Turn::Straight) { on = &x; break; }
    std::vector<Exit> sorted;
    if (!on && !xs.empty()) { sorted = xs; std::stable_sort(sorted.begin(), sorted.end(), [](const Exit& p, const Exit& q) { return std::fabs(p.angle) - std::fabs(q.angle) < 0; }); on = &sorted[0]; }
    const RideEdge* n = on ? g.findEdge(on->edgeId) : nullptr;
    if (!n) return e.length;
    const int nd = n->a == node ? 1 : -1;
    for (Vehicle* o : boxed) if (o->inBox && o->inBox->nodeId == node && o->speed < 0.5 && !(o->next && o->next->edgeId == e.id) && !(o->edgeId == e.id && o->dir != dir) && !(me && o->inBox->turn == Turn::Straight && (o->edgeId == e.id || o->edgeId == n->id) && !sameTrack(*me, *o))) { roomWho = o->id; return e.length; }
    auto q = laneCache.find(laneKey(n->id, nd));
    Vehicle* last = q != laneCache.end() && !q->second.empty() ? q->second.back() : nullptr;
    if (me && last) { last = nullptr; for (size_t k = q->second.size(); k-- > 0;) if (sameTrack(*me, *q->second[k])) { last = q->second[k]; break; } }
    if (last) roomWho = last->id;
    const double beyond = last ? (last->dir > 0 ? last->s : n->length - last->s) - halfLen(*last) : roomThrough(*n, nd, depth + 1, me);
    return e.length + 2 * rad + beyond;
  }

  bool impatient(const Vehicle& v) const { return v.stoppedAt && t - *v.stoppedAt > PATIENCE; }  // :1325

  bool leftWaiting(const Vehicle& v, const RideEdge& e, Id node) {  // :1334
    auto c = signals ? signals->control(node) : nullptr;
    const Arm* mine = c ? c->arm(e.id) : nullptr;
    if (!mine) return false;
    auto it = toward.find(node);
    if (it == toward.end()) return false;
    for (Vehicle* o : it->second) {
      if (o == &v || o->inBox || !(o->next && o->next->turn == ACROSS) || !impatient(*o)) continue;
      const RideEdge& oe = g.edge(o->edgeId);
      if (oe.id == e.id || endNode(*o, oe) != node) continue;
      const Arm* theirs = c->arm(oe.id);
      if (theirs && std::cos(theirs->bearing - mine->bearing) < -SQRT1_2) return true;
    }
    return false;
  }

  bool mayEnter(Vehicle& v, const RideEdge& e, Id node, double stopDist, std::unordered_map<Id, std::vector<Vehicle*>>& boxes, const RiderNow* rider) {  // :1347
    const Id meFrom = e.id;
    const Turn meTurn = v.next ? v.next->turn : Turn::Straight;
    if (v.next && !(helps() && minorFree(e, node))) {
      const RideEdge* out = g.findEdge(v.next->edgeId);
      const double rad = radiusAt(node);
      auto q = laneCache.find(laneKey(v.next->edgeId, v.next->dir));
      Vehicle* last = q != laneCache.end() && !q->second.empty() ? q->second.back() : nullptr;
      if (free && last) { last = nullptr; for (size_t k = q->second.size(); k-- > 0;) if (sameTrack(v, *q->second[k])) { last = q->second[k]; break; } }
      double taken = 0;
      for (Vehicle* o : boxed) {
        if (o == &v || !o->inBox || o->edgeId == v.next->edgeId || !o->next || o->next->edgeId != v.next->edgeId || o->next->dir != v.next->dir || (free && !sameTrack(v, *o))) continue;
        taken += 2 * halfLen(*o) + o->driver.s0;
      }
      if (out) {
        roomWho = -1;
        const double room = last ? (last->dir > 0 ? last->s : out->length - last->s) - halfLen(*last) : roomThrough(*out, v.next->dir, 0, helps() ? &v : nullptr);
        if (room - taken < rad + 2 * halfLen(v) + v.driver.s0 + 2 && v.still.value_or(0) < 20 && !(helps() && v.jam > JAM_SORT)) { v.refused = "no room beyond"; v.roomBy = last ? last->id : roomWho; return false; }
      }
    }
    if (rider && v.next && !(free && (v.passed || v.still.value_or(0) > (watch.standing() ? FREE_WAIT_SLOW : FREE_WAIT_KERB))) && !otherLevel(*rider, v) && !(rider->edgeId == e.id && rider->dir == v.dir)) {
      const Node* nd = g.findNode(node);
      const double cr = radiusAt(node);
      const RideEdge* out = g.findEdge(v.next->edgeId);
      const double toNode = nd ? distance(rider->at, nd->at) : INFINITY;
      const double clearIn = (jsMax(0, stopDist) + 2 * cr + 2 * halfLen(v)) / jsMax(v.speed, 2.5) + 1;
      const double reach = jsMin(rider->speed * clearIn, toNode + cr);
      if (nd && out && toNode < cr + 1.5 + reach && !(helps() && followsFree(v, *rider)) && crossesRider(v, e, *out, node, *rider, reach)) { v.refused = toNode < cr + 1.5 ? "rider in junction" : "rider arriving"; return false; }
    }
    if (free && signals && v.next && linkLight(v, node) < radiusAt(node) + 2 * halfLen(v) + 1 && v.still.value_or(0) < 60) { v.refused = "light beyond"; return false; }
    bool clear = true;
    {
      auto bi = boxes.find(node);
      if (bi != boxes.end()) for (Vehicle* o : bi->second) if (o != &v && o->inBox && !(helps() && v.jam > JAM_TURN && jsMax(o->jam, o->still.value_or(0)) > JAM_TURN) && conflicts(meFrom, meTurn, o->inBox->from, o->inBox->turn, node)) { clear = false; break; }
    }
    auto c = signals ? signals->control(node) : nullptr;
    auto oncoming = [&]() -> bool {
      const Arm* mine = c ? c->arm(e.id) : nullptr;
      if (!mine) return false;
      auto it = toward.find(node);
      if (it == toward.end()) return false;
      for (Vehicle* o : it->second) {
        if (o == &v || o->inBox || (o->next ? o->next->turn : Turn::Straight) == ACROSS) continue;
        const RideEdge& oe = g.edge(o->edgeId);
        if (oe.id == e.id || endNode(*o, oe) != node || toGo(*o, oe) > 30) continue;
        const Arm* theirs = c->arm(oe.id);
        if (theirs && std::cos(theirs->bearing - mine->bearing) < -SQRT1_2) return true;
      }
      return false;
    };
    if (!c || c->kind == ControlKind::None) return clear;
    if (c->kind == ControlKind::Lights) {
      const Aspect a = signals->aspect(node, e.id, t);
      if (a == Aspect::Green) {
        if (!clear) { v.refused = "junction busy"; return false; }
        if (meTurn == ACROSS) { if (!oncoming() || impatient(v)) return true; if (free) v.refused = "turning left"; return false; }
        if (stopDist > (v.speed * v.speed) / (2 * 3.5) && leftWaiting(v, e, node)) { if (free) v.refused = "lets one turn left"; return false; }
        return true;
      }
      if (a == Aspect::Amber) return clear && (stopDist < (v.speed * v.speed) / (2 * 3.5) || (meTurn == ACROSS && stopDist < 1.5 && v.speed < 0.5));
      if (meTurn == ACROSS && stopDist < 1.5 && v.speed < 0.5 && signals->clearing(node, e.id, t)) return clear;
      v.refused = std::string("light ") + (a == Aspect::Red ? "red" : a == Aspect::None ? "null" : "green");
      return false;
    }
    if (c->kind == ControlKind::Stop2 && c->major.count(e.id)) return clear;
    if (!v.stoppedAt) { if (free) v.refused = "stop sign"; return false; }
    if (!clear) { if (free) v.refused = "junction busy"; return false; }
    if (c->kind == ControlKind::Stop2) {
      auto it = toward.find(node);
      if (it != toward.end()) for (Vehicle* o : it->second) {
        if (o == &v || !c->major.count(o->edgeId)) continue;
        const RideEdge& oe = g.edge(o->edgeId);
        if (endNode(*o, oe) == node && toGo(*o, oe) < (helps() && v.jam > JAM_TURN ? 12 : 30)) { if (free) v.refused = "main road"; return false; }
      }
      return true;
    }
    if (helps() && v.jam > JAM_TURN) return true;   // (whoever was first is held up himself)
    auto it = toward.find(node);
    if (it != toward.end()) for (Vehicle* o : it->second) {
      if (o == &v || !o->stoppedAt || *o->stoppedAt >= *v.stoppedAt || o->inBox) continue;
      const RideEdge& oe = g.edge(o->edgeId);
      if (endNode(*o, oe) != node) continue;
      if (conflicts(meFrom, meTurn, o->edgeId, o->next ? o->next->turn : Turn::Straight, node)) { if (free) v.refused = "not its turn"; return false; }
    }
    return true;
  }

  static bool boxHere_(const Vehicle& v, Id node) { return v.inBox && v.inBox->nodeId == node && v.inBox->from == v.edgeId; }
  // :1470 drive: one vehicle's IDM step
  void drive(Vehicle& v, double dt, Lanes& lanes, std::unordered_map<Id, std::vector<Vehicle*>>& boxes, const RiderNow* rider) {
    const RideEdge& e = g.edge(v.edgeId);
    const double toGo_ = toGo(v, e);
    const Id node = endNode(v, e);
    const Driver& d = v.driver;
    double v0 = v.cruise; v.give = 0;
    for (size_t k = 1; k < clearWay.size(); k++) { const Point a = clearWay[k - 1], b = clearWay[k]; if (std::fabs(b.x - v.at.x) > 5 || std::fabs(b.z - v.at.z) > 5 || (b.x - a.x) * std::sin(v.heading) + (b.z - a.z) * std::cos(v.heading) < 0.7 * CLEAR_STEP) continue; v0 = jsMax(v0, TW_HURRY); break; }
    if (!tramWay.empty()) v.give = giveFor(v);
    std::vector<std::pair<double, double>> obstacles;
    std::vector<std::string> whys;
    static const std::vector<Vehicle*> none;
    auto laneOfKey = [&](Id id, int dir) -> const std::vector<Vehicle*>& { auto it = lanes.find(laneKey(id, dir)); return it == lanes.end() ? none : it->second; };

    const std::vector<Vehicle*>& lane = laneOfKey(v.edgeId, v.dir);
    int i = -1;
    for (size_t k = 0; k < lane.size(); k++) if (lane[k] == &v) { i = (int)k; break; }
    if (free) slotFree(v, e, toGo_);
    int li = i - 1; if (free) while (li >= 0 && !sameTrack(v, *lane[li])) li--;
    if (li >= 0) { Vehicle* a = lane[li]; obstacles.push_back({(a->s - v.s) * v.dir - halfLen(v) - halfLen(*a) - turning(*a), a->speed}); whys.push_back("car " + std::to_string(a->id)); }
    else if (v.next && toGo_ < CHOOSE) {
      const auto& nl = laneOfKey(v.next->edgeId, v.next->dir);
      Vehicle* last = nl.empty() ? nullptr : nl.back();
      if (free) { last = nullptr; for (size_t k = nl.size(); k-- > 0;) if (sameTrack(v, *nl[k])) { last = nl[k]; break; } }
      if (last) {
        const RideEdge& n = g.edge(v.next->edgeId);
        obstacles.push_back({toGo_ + (last->dir > 0 ? last->s : n.length - last->s) - halfLen(v) - halfLen(*last), last->speed});
        whys.push_back("next-street car " + std::to_string(last->id));
      }
    }
    if (toGo_ < CHOOSE) {
      auto bi = boxes.find(node);
      if (bi != boxes.end()) for (Vehicle* o : bi->second) {
        if (o == &v || !o->inBox || o->inBox->from != e.id || o->edgeId == e.id) continue;
        const RideEdge* oe = g.findEdge(o->edgeId);
        if (!oe) continue;
        obstacles.push_back({toGo_ + (o->dir > 0 ? o->s : oe->length - o->s) - halfLen(v) - halfLen(*o) - turning(*o), o->speed});
        whys.push_back("box car " + std::to_string(o->id));
      }
    }
    // a streetcar or cable car in the way — swept straight ahead from here (traffic.ts:1411)
    if (!trams.empty() && t >= v.lookOff.value_or(0)) {
      const Box box = boxOfV(v);
      const double reach = jsMin(30, 6 + v.speed * 2);
      for (Vehicle* o : tramList()) {
        if (o->edgeId == v.edgeId && o->dir == v.dir) continue;
        if (std::fabs(o->at.x - v.at.x) > reach + 15 || std::fabs(o->at.z - v.at.z) > reach + 15) continue;
        const auto lv = levelOf(v);
        if (std::fabs(o->y.value_or(0) - lv.value_or(o->y.value_or(0))) > LEVELS) continue;
        const double d = sweep(v, box, reach, boxOfV(*o));
        if (d < 0) continue;
        obstacles.push_back({jsMax(0, d - 0.75), std::cos(o->heading - v.heading) > 0.5 ? o->speed : 0});
        whys.push_back(o->transit.empty() ? "tram" : o->transit);
      }
    }
    if (!tramWay.empty()) if (const auto d = trackAhead(v, e); d && *d > v.speed * v.speed / 14) { obstacles.push_back({*d - 0.3, 0}); whys.push_back("the tram's track"); }
    if (free) { heldFree(v, dt); lookFree(v, e, node, obstacles, whys, v0); }
    else if (rider && rider->edgeId == v.edgeId && !v.bumped && !v.passed) {
      const double ahead = (rider->s - v.s) * v.dir;
      const double tail = halfLen(v) + SIZE_bike.len / 2;
      double r0, r1;
      riderSpan(e, *rider, v.dir, r0, r1);
      const bool inWay = ahead > 0 && v.lane + halfWid(v) + 0.4 > r0 && v.lane - halfWid(v) - 0.4 < r1;
      if (v.pass && (ahead < -(tail + 1) || (rider->speed > 3 && ahead > tail + 3))) v.pass.reset();
      Vehicle* lead = i > 0 ? lane[i - 1] : nullptr;
      const bool head = !lead || lead->pass || (lead->s - rider->s) * v.dir > 0;
      if (inWay && head && !v.pass && rider->speed < 1.5 && ahead < 40 && toGo_ - ahead > radiusAt(node) + 12) v.pass = passLane(v, e, r0, r1, *rider, lanes);
      if (inWay) {
        const double clear = ahead - tail;
        if (!v.pass) { obstacles.push_back({clear, rider->dir == v.dir ? rider->speed : 0}); whys.push_back("rider in lane"); }
        else {
          const double remaining = std::fabs(*v.pass - v.lane);
          if (remaining > 0.05) { obstacles.push_back({clear - remaining / PASS_SHIFT, 0}); whys.push_back("passing rider"); }
        }
      }
      const double behind = (v.s - rider->s) * rider->dir;
      if (rider->dir == v.dir && rider->grade < DESCENT && behind > 0 && behind < 60) v0 = jsMax(v0, rider->speed + 1.5);
    } else v.pass.reset();
    {  // crowd cyclists in this lane ahead: followed like a car (the nearest one in the way)
      auto cs = cyclists.find(laneKey(v.edgeId, v.dir));
      if (cs != cyclists.end()) {
        const CycleBody* best = nullptr;
        double bestClear = INFINITY;
        for (const CycleBody& c : cs->second) {
          const double gg = (c.s - v.s) * v.dir;
          if (gg <= 0 || std::fabs(c.lane - v.lane) > halfWid(v) + CYCLE_HALF_WID + CYCLE_LANE_SLACK) continue;
          const double clear = gg - halfLen(v) - CYCLE_HALF_LEN;
          if (clear < bestClear) { bestClear = clear; best = &c; }
        }
        if (helps() && best && best->speed < 1.5 && bestClear < CYCLE_PASS) v.byCycle = t + 3;
        if (best && bestClear < CYCLE_LOOK && !(helps() && v.jam > JAM_SORT)) { obstacles.push_back({jsMax(0, bestClear), best->speed}); whys.push_back("crowd cyclist"); }
      }
    }
    if (free) shiftFree(v, e, dt);
    else {
      const double want = v.pass ? *v.pass : laneOf(e);
      const double step = jsMax(PASS_RATE, PASS_SHIFT * v.speed) * dt;
      v.lane += clamp(want - v.lane, -step, step);
    }
    const bool hasBoxNode = v.inBox || toGo_ < 8;
    const Id boxNode = v.inBox ? v.inBox->nodeId : node;
    if (v.still.value_or(0) > LOOK_PATIENCE || (helps() && v.jam > JAM_SORT)) v.lookOff = t + 4;
    const bool contactOnly = t < v.lookOff.value_or(0);
    if (lookAhead && hasBoxNode) {
      const Box box = boxOfV(v);
      const double reach = contactOnly ? 1.2 : jsMin(8, 3 + v.speed);
      const double cx = std::floor(v.at.x / NEAR_CELL), cz = std::floor(v.at.z / NEAR_CELL);
      bool have = false; double bestHit = 0, bestSpeed = 0; Vehicle* bestO = nullptr;
      for (int ii = -1; ii <= 1; ii++) for (int jj = -1; jj <= 1; jj++) {
        auto nit = near.find(cellKey(cx + ii, cz + jj));
        if (nit == near.end()) continue;
        for (Vehicle* o : nit->second) {
          if (o == &v || (o->edgeId == v.edgeId && o->dir == v.dir)) continue;
          const bool inThis = o->inBox ? cluster(o->inBox->nodeId) == cluster(boxNode) : tailIn(*o, boxNode);
          if (!inThis) continue;
          const Box ob = boxOfV(*o);
          if (o->speed < 0.5 && sweep(v, box, jsMin(reach, 4), ob) < 0) continue;
          const std::string vid = std::to_string(v.id);
          if (o->why == "car " + vid || o->why == "next-street car " + vid || o->why == "box car " + vid) continue;
          if (std::fabs(o->at.x - v.at.x) > reach + 10 || std::fabs(o->at.z - v.at.z) > reach + 10) continue;
          const double hit = sweep(v, box, reach, ob);
          if (hit < 0 || (have && hit >= bestHit)) continue;
          if (v.id < o->id && sweep(*o, ob, jsMin(8, 3 + o->speed), box) >= 0) continue;
          have = true; bestHit = hit; bestSpeed = jsMax(0, o->speed * std::cos(o->heading - v.heading)); bestO = o;
        }
      }
      if (have) { obstacles.push_back({jsMax(0, bestHit - 0.75), bestSpeed}); whys.push_back("car " + std::to_string(bestO->id)); }
    }
    if (!free && rider && !v.bumped && !v.passed && (rider->speed < 1.5 || v.speed < 3) && jsHypot({rider->at.x - v.at.x, rider->at.z - v.at.z}) < 26 && !otherLevel(*rider, v)) {
      Box box = boxOfV(v);
      if (v.pass) { const double d0 = S * (*v.pass - v.lane); box.x += std::cos(v.heading) * d0; box.z -= std::sin(v.heading) * d0; }
      const double fx = std::sin(v.heading), fz = std::cos(v.heading);
      for (double dd = 0.5; dd <= 20; dd += 0.75) {
        Box b = box; b.x = box.x + fx * dd; b.z = box.z + fz * dd;
        if (overlap(b, rider->box)) { obstacles.push_back({jsMax(0, dd - 1.5), 0}); whys.push_back("rider in lane"); break; }
      }
    }

    bool refusedNow = false;
    if (free && signals && v.next && toGo_ < CHOOSE) if (const double left = linkLight(v, node); left < 20) { obstacles.push_back({jsMax(0.05, toGo_ + left - halfLen(v) - 1.3 + d.s0), 0}); whys.push_back("may not enter"); v.refused = "light beyond"; }
    if (free && boxHere_(v, node) && signals) {   // let in on green, then held short of the line until it is red: wait for the next one
      const double line = toGo_ - halfLen(v) - radiusAt(node); if (line > 0.3 && line > v.speed * v.speed / 8 && signals->aspect(node, e.id, t) == Aspect::Red) { v.inBox.reset(); auto& b = boxes[node]; b.erase(std::remove(b.begin(), b.end(), &v), b.end()); }
    }
    const bool boxHere = boxHere_(v, node);
    if (toGo_ < CHOOSE && !v.next && !boxHere) choose(v, e, node);
    auto c = signals ? signals->control(node) : nullptr;
    const double radius = c ? c->radius : 6;
    const double stopDist = toGo_ - halfLen(v) - radius - 1;
    auto atLine = [&](const char* why) { obstacles.push_back({stopDist - 0.3 + d.s0, 0}); whys.push_back(why); };
    const bool stopSign = c && (c->kind == ControlKind::Stop4 || (c->kind == ControlKind::Stop2 && !c->major.count(e.id)));
    if (!boxHere && toGo_ < CHOOSE) {
      if (!v.next) {
        obstacles.push_back({toGo_ - halfLen(v) - 1 + d.s0, 0}); whys.push_back("dead end");
        const int back = -v.dir;
        bool room = true;
        for (Vehicle* o : laneOfKey(e.id, back)) if (std::fabs(o->s - v.s) < halfLen(v) + halfLen(*o) + BUMPER + 6) { room = false; break; }
        bool trueDeadEnd = true;
        if (U_TURN_ONLY_AT_DEAD_END) { const Node* nd = g.findNode(node); bool other = false; if (nd) for (Id id : nd->edges) if (id != e.id) { other = true; break; } trueDeadEnd = !other; }
        if (v.kind != VehicleKind::Bus && (trueDeadEnd || (helps() && v.jam > JAM_SORT)) && toGo_ - halfLen(v) < 2.5 && v.speed < 0.3 && room && allowed(e, back)) {
          v.dir = back;
          towardAdd(endNode(v, e), &v);
          v.next.reset();
          v.stoppedAt.reset();
        }
      } else if (!mayEnter(v, e, node, stopDist, boxes, rider)) {
        atLine("may not enter");
        refusedNow = true;
        if (v.refused == "no room beyond" && v.still.value_or(0) > 8 && rechooseOn) rechoose(v, e, node);
        else if (helps() && v.jam > JAM_TURN && !v.inBox && v.refused == "no room beyond") { rechoose(v, e, node); if (v.refused.empty()) favourStats.turned++; }
      } else if (stopSign && !v.stoppedAt) {
        atLine("stop sign");
      } else if (stopDist < (v.speed * v.speed) / (2 * d.b) + 1.5) {
        if (v.inBox && v.inBox->nodeId != node) v.prevBox = v.inBox;
        v.inBox = InBox{node, e.id, v.next->turn};
        boxedAdd(&v);
        boxes[node].push_back(&v);
      }
      if (stopDist < 1.5 && v.speed < 0.3 && !v.stoppedAt && c && c->kind != ControlKind::None) v.stoppedAt = t;
    }

    if (v.next && v.next->turn != Turn::Straight && toGo_ < CHOOSE) v0 = jsMin(v0, 4 + jsMax(0, toGo_ - radius) * 0.25);
    if (v.inBox && !boxHere && v.inBox->turn != Turn::Straight && v.edgeId != v.inBox->from) v0 = jsMin(v0, 4.5);

    const double vv = v.speed;
    double acc = d.a * (1 - std::pow(vv / jsMax(0.5, v0), 4));
    v.why.clear();
    for (size_t k = 0; k < obstacles.size(); k++) {
      const double gap = obstacles[k].first, vl = obstacles[k].second;
      const double sStar = d.s0 + jsMax(0, vv * d.T + (vv * (vv - vl)) / (2 * std::sqrt(d.a * d.b)));
      const double sGap = jsMax(0.05, gap);
      const double q = sStar / sGap;
      const double a = d.a * (1 - std::pow(vv / jsMax(0.5, v0), 4) - std::pow(q, 2));
      if (a < acc) { acc = a; v.why = whys[k]; }
    }
    if (helps() && v.rounding && acc > 0) acc *= PASS_ACC;
    acc = jsMax(-9, acc);
    v.speed = jsMax(0, vv + acc * dt);
    v.waiting = acc < -1.2 || v.speed < 0.3;

    if (refusedNow && !boxHere && toGo_ - halfLen(v) < radius) v.speed = 0;
    if (!refusedNow && !boxHere && toGo_ - halfLen(v) < radius && v.next) {
      if (v.inBox && v.inBox->nodeId != node) v.prevBox = v.inBox;
      v.inBox = InBox{node, e.id, v.next->turn};
      boxedAdd(&v);
      boxes[node].push_back(&v);
    }
  }

  // :1664
  bool crossesRider(const Vehicle& v, const RideEdge& e, const RideEdge& out, Id node, const RiderNow& rider, double reach) {
    Curve k;
    if (!curveThrough(node, e, out, k)) return true;
    std::vector<Point> path{{v.at.x, v.at.z}, k.E};
    for (int i = 1; i <= 8; i++) {
      const double w = (double)i / 8;
      const double a = (1 - w) * (1 - w), b = 2 * w * (1 - w), c = w * w;
      path.push_back({a * k.E.x + b * k.C.x + c * k.X.x, a * k.E.z + b * k.C.z + c * k.X.z});
    }
    const Point r0 = rider.at;
    const double fx = std::sin(rider.heading), fz = std::cos(rider.heading);
    std::vector<Point> riderPath{r0};
    const Node* nd = g.findNode(node);
    const Turn turn = rider.turn ? *rider.turn : Turn::Straight;
    const double abeam = nd ? clamp((nd->at.x - r0.x) * fx + (nd->at.z - r0.z) * fz, 0, reach) : reach;
    if (turn != Turn::Straight && nd && abeam < reach) {
      const Point bend{r0.x + fx * abeam, r0.z + fz * abeam};
      const double h = rider.heading + (turn == Turn::Left ? -JS_PI / 2 : JS_PI / 2);
      riderPath.push_back(bend);
      riderPath.push_back({bend.x + std::sin(h) * (reach - abeam), bend.z + std::cos(h) * (reach - abeam)});
    } else riderPath.push_back({r0.x + fx * reach, r0.z + fz * reach});
    if (helps() && ahead.path.size() > 1) { riderPath = {r0}; double left = reach; const double gone = aheadGone(); double done = 0; for (size_t i = 1; i < ahead.path.size() && left > 0; i++) { done += distance(ahead.path[i - 1], ahead.path[i]); if (done <= gone) continue; Point q = ahead.path[i]; const double d = distance(riderPath.back(), q); if (d > left) { const Point a = riderPath.back(); q = {a.x + (q.x - a.x) * left / d, a.z + (q.z - a.z) * left / d}; } riderPath.push_back(q); left -= d; } if (riderPath.size() < 2) riderPath.push_back({r0.x + fx * 0.1, r0.z + fz * 0.1}); }
    const double nearD = halfWid(v) + SIZE_bike.wid / 2 + 1;
    for (size_t i = 1; i < path.size(); i++) for (size_t j = 1; j < riderPath.size(); j++)
      if (segmentDistance(path[i - 1], path[i], riderPath[j - 1], riderPath[j]) < nearD) return true;
    return false;
  }

  /** a lane or a drive between other small ones, cut in pieces of a few metres: nobody keeps such a crossing clear, they follow each other through */
  bool minorFree(const RideEdge& e, Id node) { if (e.width > MINOR_WIDTH) return false; auto c = signals ? signals->control(node) : nullptr; if (!c || c->kind == ControlKind::Lights) return false; for (const Arm& a : c->arms) if (a.width > MINOR_WIDTH) return false; return true; }
  /** he comes from behind, and the vehicle does not turn across him: he follows, it need not wait for him */
  bool followsFree(const Vehicle& v, const RiderNow& r) const {
    const double dx = r.at.x - v.at.x, dz = r.at.z - v.at.z, fx = std::sin(v.heading), fz = std::cos(v.heading), f = dx * fx + dz * fz, l = dx * fz - dz * fx; if (f > 0 || std::cos(r.heading - v.heading) < 0.7) return false;
    const Turn k = v.next->turn; return std::fabs(l) < halfWid(v) + 0.3 || k == Turn::Straight || (k == Turn::Right ? l < 0 : l > 0);
  }
  struct Curve { Point E, C, X; };
  double curveRadius(Id n, const RideEdge* along) { return jsMin(radiusAt(n), along ? along->length / 2 : INFINITY); }

  // :1702
  bool curveThrough(Id node, const RideEdge& inE, const RideEdge& outE, Curve& out) {
    const Node* nd = g.findNode(node);
    if (!nd) return false;
    const double ri = curveRadius(node, &inE), ro = curveRadius(node, &outE);
    const double rr = jsMax(ri, ro);
    auto away = [&](const RideEdge& edge, double dd, Point& p, double& h) {
      const bool fromA = edge.a == node;
      const double s0 = clamp(fromA ? dd : edge.length - dd, 0, edge.length);
      const double s1 = clamp(fromA ? dd + 1.5 : edge.length - dd - 1.5, 0, edge.length);
      p = pointAlong(edge.points, s0);
      const Point q = pointAlong(edge.points, s1);
      h = std::fabs(q.x - p.x) + std::fabs(q.z - p.z) > 1e-6 ? std::atan2(q.x - p.x, q.z - p.z) : bearingFrom(edge, node);
    };
    Point aip, aop; double aih, aoh;
    away(inE, ri, aip, aih);
    away(outE, ro, aop, aoh);
    const double bi = aih + JS_PI, bo = aoh;
    const Point di{std::sin(bi), std::cos(bi)}, dO{std::sin(bo), std::cos(bo)};
    const double li = S * laneOf(inE), lo = S * laneOf(outE);
    const Point E{aip.x + std::cos(bi) * li, aip.z - std::sin(bi) * li};
    const Point X{aop.x + std::cos(bo) * lo, aop.z - std::sin(bo) * lo};
    const double den = di.x * -dO.z - di.z * -dO.x;
    Point C{(E.x + X.x) / 2, (E.z + X.z) / 2};
    if (std::fabs(den) > 0.2) {
      const double tt = ((X.x - E.x) * -dO.z - (X.z - E.z) * -dO.x) / den;
      if (tt > 0 && tt < 3 * rr) C = {E.x + di.x * tt, E.z + di.z * tt};
    }
    out = {E, C, X};
    return true;
  }

  // :1752
  bool arc(Vehicle& v, const RideEdge& e, Point& at, double& heading) {
    const RideEdge* inE = nullptr;
    const RideEdge* outE = nullptr;
    Id node;
    double u;
    if (v.next && toGo(v, e) < curveRadius(endNode(v, e), &e)) {
      node = endNode(v, e);
      const double rr = curveRadius(node, &e);
      inE = &e;
      outE = g.findEdge(v.next->edgeId);
      u = (rr - toGo(v, e)) / (2 * rr);
    } else if (v.prevBox && (v.prevBox->from == e.id || v.prevBox->nodeId != (v.dir > 0 ? e.a : e.b)) && (v.prevBox.reset(), false)) {
      return false;
    } else if ((v.inBox && v.inBox->from != e.id) || (v.prevBox && v.prevBox->from != e.id)) {
      const bool useIn = v.inBox && v.inBox->from != e.id;
      const InBox box = useIn ? *v.inBox : *v.prevBox;
      node = box.nodeId;
      const double rr = curveRadius(node, &e);
      const double gone = v.dir > 0 ? v.s : e.length - v.s;
      if (gone >= rr) { if (!useIn) v.prevBox.reset(); return false; }
      inE = g.findEdge(box.from);
      outE = &e;
      u = 0.5 + gone / (2 * rr);
    } else return false;
    if (!inE || !outE) return false;
    Curve k;
    if (!curveThrough(node, *inE, *outE, k)) return false;
    const double w = clamp(u, 0, 1);
    const double a = (1 - w) * (1 - w), b = 2 * w * (1 - w), c = w * w;
    at = {a * k.E.x + b * k.C.x + c * k.X.x, a * k.E.z + b * k.C.z + c * k.X.z};
    const double tx = 2 * (1 - w) * (k.C.x - k.E.x) + 2 * w * (k.X.x - k.C.x);
    const double tz = 2 * (1 - w) * (k.C.z - k.E.z) + 2 * w * (k.X.z - k.C.z);
    heading = std::fabs(tx) + std::fabs(tz) > 1e-9 ? std::atan2(tx, tz) : v.heading;
    return true;
  }

  // ---- PORT-ONLY: the free rider (updateFree)
  /** a one-way lane too narrow for the port's rule (signals.hpp drives()) but wide enough for a car: used where there is no other way on (Paris has many, 3.4 m wide) */
  static bool narrowFree(const RideEdge& e, int dir) { return !e.foot && e.kind != "cycleway" && e.kind != "service" && e.kind != "track" && e.width >= 2.8 && !(e.tunnel && !e.bore) && !(e.oneway && dir < 0) && (e.oneway || e.width >= 4.2); }
  /** a street with no way on at its end: nobody turns into it (blindAlley, for every kind of street) */
  bool trapFree(const RideEdge& n, int dir) {
    if (n.oneway && dir < 0) return false;
    const auto hit = traps.find(laneKey(n.id, dir)); if (hit != traps.end()) return hit->second;
    const Node* far = g.findNode(dir > 0 ? n.b : n.a); if (!far) return false; bool trap = true; int roads = 0;
    for (Id id : far->edges) { if (id == n.id) continue; const RideEdge* o = g.findEdge(id); if (!o) continue; roads++; const int d = o->a == far->id ? 1 : -1; if ((allowed(*o, d) || narrowFree(*o, d)) && !(o->kind == "service" && n.kind != "service")) trap = false; }
    if (roads > 0) traps[laneKey(n.id, dir)] = trap;   // (no other street: its tile may not be in yet)
    return trap;
  }
  std::unordered_map<int64_t, bool> traps;
  /** wide one-way streets (the ring of the Etoile, SF's Fell or Mission) are driven several abreast: slot 0 is the port's lane, the others lie to its left. How many there are: */
  int slotsOf(const RideEdge& e) { return abreast && e.oneway && e.width >= SLOT_MIN_WIDTH ? (int)jsMax(0, std::floor((laneOf(e) + e.width / 2 - SLOT_KERB - bayLeft(e)) / SLOT_WIDE)) : 0; }
  bool sameTrack(const Vehicle& v, const Vehicle& o) { const double a = jsMin(v.dev, v.slot), b = jsMax(v.dev, v.slot), hw = halfWid(v) + halfWid(o) + 0.15; return o.dev > a - hw && o.dev < b + hw; }
  void slotFree(Vehicle& v, const RideEdge& e, double toGo_) {
    v.keep = keepFree(v, e);
    if (v.inBox && v.inBox->from == e.id && v.inBox->turn != Turn::Straight) { v.slot = 0; return; }   // turning: into the lane of the street it turns into
    int n = slotsOf(e); double want = 0;
    if (v.next && toGo_ < SLOT_AHEAD) { const Turn turn = v.next->turn; const RideEdge* o = g.findEdge(v.next->edgeId); if (turn == NEAR) n = 0; else if (turn == ACROSS) want = -SLOT_WIDE * n; else if (o) n = std::min(n, slotsOf(*o)); }
    if (n > 0 && want == 0 && v.kind != VehicleKind::Bus) want = -SLOT_WIDE * (double)(v.uid * 2654435761u % 1000003 % (uint64_t)(n + 1));
    if (want == v.slot) return;
    if (std::fabs(want) < std::fabs(v.slot) && v.slot < -SLOT_WIDE * n - 0.1) { v.slot = want; return; }   // (its lane ends: whoever is ahead goes first)
    if (std::fabs(v.dev - v.slot + v.keep) < 0.1 + v.keep && stripFree(v, want - v.dev, 5, 2)) v.slot = want;
  }
  /** the next street is a short link to a light that is not green: how far into it the stop line is (else INFINITY) */
  double linkLight(const Vehicle& v, Id node) {
    const RideEdge* n = g.findEdge(v.next->edgeId); if (!n || n->length > 45) return INFINITY; const Id far = n->a == node ? n->b : n->a; auto c = signals->control(far);
    if (!c || c->kind != ControlKind::Lights) return INFINITY; const Aspect a = signals->aspect(far, n->id, t); return a == Aspect::Red || a == Aspect::Amber ? n->length - c->radius : INFINITY;
  }
  /** where the vehicle's middle will be `ahead` metres on, on its own path (street, junction curve, next street), `dev` off the lane's middle */
  struct Way { const RideEdge *e = nullptr, *n = nullptr; bool out = false, in = false; Curve kOut, kIn; double rOut = 0, rNext = 0, rIn = 0; };
  Way wayOf(const Vehicle& v, const RideEdge& e) {
    Way w; w.e = &e;
    if (v.next) { w.n = g.findEdge(v.next->edgeId); const Id node = endNode(v, e); if (w.n) { w.rOut = curveRadius(node, &e); w.rNext = curveRadius(node, w.n); w.out = curveThrough(node, e, *w.n, w.kOut); } }
    const std::optional<InBox>& b = v.inBox && v.inBox->from != e.id ? v.inBox : v.prevBox;
    if (b && b->from != e.id && b->nodeId == (v.dir > 0 ? e.a : e.b)) if (const RideEdge* f = g.findEdge(b->from)) { w.rIn = curveRadius(b->nodeId, &e); w.in = curveThrough(b->nodeId, *f, e, w.kIn); }
    return w;
  }
  Point onWay(const Vehicle& v, const Way& w, double ahead, double kerb, double& h) {
    const double dev = S * kerb;
    auto curve = [&](const Curve& k, double u) { u = clamp(u, 0, 1); const double a = (1 - u) * (1 - u), b = 2 * u * (1 - u), c = u * u, tx = 2 * (1 - u) * (k.C.x - k.E.x) + 2 * u * (k.X.x - k.C.x), tz = 2 * (1 - u) * (k.C.z - k.E.z) + 2 * u * (k.X.z - k.C.z); if (std::fabs(tx) + std::fabs(tz) > 1e-9) h = std::atan2(tx, tz); return Point{a * k.E.x + b * k.C.x + c * k.X.x + std::cos(h) * dev, a * k.E.z + b * k.C.z + c * k.X.z - std::sin(h) * dev}; };
    auto straight = [&](const RideEdge& e, int dir, double s) { s = clamp(s, 0, e.length); const Point p = pointAlong(e.points, s), q = pointAlong(e.points, clamp(s + dir * 1.5, 0, e.length)); if (std::fabs(q.x - p.x) + std::fabs(q.z - p.z) > 1e-6) h = std::atan2(q.x - p.x, q.z - p.z); const double l = S * laneOf(e) + dev; return Point{p.x + std::cos(h) * l, p.z - std::sin(h) * l}; };
    const RideEdge& e = *w.e; const double left = (v.dir > 0 ? e.length - v.s : v.s) - ahead, gone = e.length - left;
    if (w.out && left < w.rOut) { if (left >= 0) return curve(w.kOut, (w.rOut - left) / (2 * w.rOut)); if (-left < w.rNext) return curve(w.kOut, 0.5 - left / (2 * w.rNext)); return straight(*w.n, v.next->dir, v.next->dir > 0 ? -left : w.n->length + left); }
    if (w.in && gone < w.rIn) return curve(w.kIn, 0.5 + gone / (2 * w.rIn));
    return straight(e, v.dir, v.s + v.dir * ahead);
  }
  double devAt(const Vehicle& v, double ahead) const { const double m = ahead * (v.speed < 3 ? FREE_SLOPE_SLOW : FREE_SLOPE); return v.dev + clamp(v.devWant - v.dev, -m, m); }
  /** nobody comes, nobody is there: may the vehicle use the strip `shift` to its kerb side (< 0: towards the oncoming lane) for the next `far` metres, `T` seconds? */
  bool stripFree(const Vehicle& v, double shift, double far, double T) {
    const double fx = std::sin(v.heading), fz = std::cos(v.heading), hw = halfWid(v), hl = halfLen(v); const bool push = jsMax(v.held, v.still.value_or(0)) > FREE_WAIT_PUSH;
    for (Vehicle* o : withTrams()) {
      if (o == &v || o->passed) continue; const double dx = o->at.x - v.at.x, dz = o->at.z - v.at.z; if (dx * dx + dz * dz > 90 * 90) continue; const double f = dx * fx + dz * fz, l = S * (dx * fz - dz * fx), along = std::cos(o->heading - v.heading), c = std::fabs(along), s = std::sqrt(jsMax(0, 1 - c * c)), el = halfLen(*o) * c + halfWid(*o) * s, et = halfWid(*o) * c + halfLen(*o) * s;
      if (std::fabs(l - shift) > hw + et + 0.25 || std::fabs(l) < hw + et - 0.3) continue;   // (one in the vehicle's own strip is what it follows anyway)
      if (std::optional<double> a = levelOf(*o), b = levelOf(const_cast<Vehicle&>(v)); a && b && std::fabs(*a - *b) > LEVELS) continue;
      if (push && o->speed < 0.3 && f > hl + el + 1) continue;
      if (along < -0.3) { if (f > -hl - el && f - el - o->speed * T < far + hl + 4) return false; } else if (f < 0) { if (-f - el - hl < 1 + jsMax(0, o->speed - v.speed) * 2.2) return false; } else if (f - el - hl < far && o->speed < v.speed + 1.5) return false;
    }
    return true;
  }
  /** a child within the way it looks along: seen however far the rider is */
  bool childNear(const Vehicle& v) const { for (const auto& f : watch.feet) if (f.child && std::fabs(f.x - v.at.x) < 56 && std::fabs(f.z - v.at.z) < 56) return true; return false; }
  /** once a step: how long the rider has held it up */
  void heldFree(Vehicle& v, double dt) { if (t - v.seenAt > 3 || v.speed > 2.5) v.held = 0; else if (v.speed < 0.6) v.held += dt; }
  void lookFree(Vehicle& v, const RideEdge& e, Id node, std::vector<std::pair<double, double>>& obstacles, std::vector<std::string>& whys, double& v0) {
    const double dx = watch.rider.at.x - v.at.x, dz = watch.rider.at.z - v.at.z, off = jsHypot({dx, dz}), hl = halfLen(v), hw = halfWid(v), still = jsMax(v.held, v.still.value_or(0)); (void)node;
    const bool kids = childNear(v);
    if (off > FREE_SEE + 20 && !kids) { v.rounding = false; v.devWant = v.slot - v.keep + v.give; return; }
    const auto lv = levelOf(v); const bool rider = watch.rider.on && !v.passed && !v.bumped && watch.level(lv, LEVELS), people = kids || (!watch.feet.empty() && off < FREE_SEE);
    if (!v.rounding) v.roundFoot = false;
    if (v.rounding && v.roundFoot) {   // past the one on foot by now?
      const double fx = v.roundAt.x - v.at.x, fz = v.roundAt.z - v.at.z; if (fx * std::sin(v.heading) + fz * std::cos(v.heading) < -(hl + 1.5) || jsHypot({fx, fz}) > 40) { v.rounding = v.roundFoot = false; v.devWant = v.slot - v.keep + v.give; }
    } else if (v.rounding) {   // past him by now?
      const double f = dx * std::sin(v.heading) + dz * std::cos(v.heading); if (f < -(hl + 2) || off > 40 || !rider) { v.rounding = false; v.devWant = v.slot - v.keep + v.give; }
    }
    if (!rider && !people) { if (!v.rounding) v.devWant = v.slot - v.keep + v.give; return; }
    const double reach = jsMin(45, hl + 8 + v.speed * 1.5 + v.speed * v.speed / 4); const Way w = wayOf(v, e); PathPoint p[24]; int n = 0; double h = v.heading; const double from = hl * 0.6, step = jsMax(1.2, (reach - from) / 22);
    for (double d = from; d <= reach && n < 24; d += step) { const Point q = onWay(v, w, d, devAt(v, d - from), h); p[n++] = {q.x, q.z, d}; }
    if (v.rounding && v.roundFoot) v0 = jsMin(v0, FOOT_PASS); else if (v.rounding && rider && favour) v0 = jsMax(v0, watch.rider.speed + PASS_LEAST);
    if (v.rounding && rider && !v.roundFoot) v0 = jsMin(v0, jsMax(3.5, jsMax(0, watch.rider.speed) + FREE_PASS_MORE));
    if (!v.rounding) v.devWant = v.slot - v.keep + v.give;
    const Sight a = watch.look(p, n, hw + (still > FREE_WAIT_LAST ? 0.1 : 0.3), rider, false);
    if (a.any()) {
      if (a.gap - hl < 12) v.seenAt = t;
      const double gap = a.gap - hl; const bool slow = std::fabs(a.speed) < 0.8, coming = a.speed < -0.8;
      if (t >= v.tryAt && gap < 32 && (slow || coming || a.speed < v.cruise * FREE_SLOW_SHARE)) { v.tryAt = t + 0.25; roundFree(v, e, w, a, gap, slow, coming); }
      const bool clearing = v.rounding && gap > 0.6 && slow;   // pulling out: at walking pace, as far as the nose is clear
      obstacles.push_back({clearing ? gap + 1.2 : gap - (slow && still < FREE_WAIT_LAST ? FREE_STAND_OFF : 0.3), clearing ? 1.0 : jsMax(coming ? -6 : 0, a.speed)}); whys.push_back("rider in lane");
      if (still > FREE_RELEASE && gap < 12) { v.passed = true; v.rounding = false; v.devWant = v.slot - v.keep + v.give; freeStats.releases++; }
    }
    if (people) {
      const Sight f = watch.look(p, n, hw + 0.15, false, true, t < v.footOff || off >= FREE_SEE);      // (out of patience it looks past grown-ups, never past a child)
      if (f.any() && still > FOOT_ROUND && std::fabs(f.speed) < 0.3 && f.gap - hl < 12 && t >= v.tryAt && (!v.rounding || v.roundFoot)) {   // he stays there: round him, if street and traffic leave room
        v.tryAt = t + 0.25; int k = 0; while (k + 1 < n - 1 && p[k + 1].d < f.gap) k++;
        const bool was = v.rounding; roundFree(v, e, w, f, f.gap - hl, true, false); if (v.rounding && !was) { v.roundFoot = true; const double u = p[k + 1].d > p[k].d ? (f.gap - p[k].d) / (p[k + 1].d - p[k].d) : 0; v.roundAt = {p[k].x + (p[k + 1].x - p[k].x) * u, p[k].z + (p[k + 1].z - p[k].z) * u}; }
      }
      if (f.any()) { const bool clearing = v.roundFoot && f.gap - hl > 0.6; obstacles.push_back({clearing ? f.gap - hl + 1.2 : f.gap - hl - 0.2 - (std::fabs(f.speed) < 0.3 && still < FOOT_ROUND ? FOOT_STAND_OFF : 0), clearing ? 1.0 : jsMax(0, f.speed)}); whys.push_back("on foot"); if (still > FOOT_PATIENCE && f.gap - hl < 4) v.footOff = t + FOOT_OFF; }
    }
  }
  /** go round him: the widest berth the street and the other traffic allow */
  void roundFree(Vehicle& v, const RideEdge& e, const Way& w, const Sight& a, double gap, bool slow, bool coming) {
    const double hw = halfWid(v), hl = halfLen(v), still = jsMax(v.held, v.still.value_or(0)), planned = devAt(v, a.gap), left = v.dir > 0 ? e.length - v.s : v.s;
    const bool turning_ = (w.out && left - a.gap < w.rOut) || (w.in && e.length - left + a.gap < w.rIn);
    const double base = laneOf(e), kerb = still > FREE_WAIT_KERB ? FREE_KERB : 0; double hi = e.width / 2 - 0.15 - hw - base + kerb, own = e.oneway ? -(e.width / 2) + 0.15 + hw - base - kerb : hw - base, lo = -(e.width / 2) + 0.15 + hw - base - kerb; if (turning_) { hi = jsMax(hi, 3.0); own = jsMin(own, -3.5); lo = jsMin(lo, -3.5); }
    const double vp = jsMax(3.5, jsMin(v.cruise, jsMax(0, a.speed) + FREE_PASS_MORE)), T = coming ? gap / jsMax(1, v.speed - a.speed) + 1 : (jsMax(0, gap) + 2 * a.half + 2 * hl + 6) / jsMax(1.5, vp - jsMax(0, a.speed)), far = coming ? gap + 4 : vp * T;
    if (!slow && !coming && !turning_ && left - hl - (w.out ? w.rOut : 6) < far && v.next && v.next->turn != Turn::Straight) return;   // (about to turn: stay behind him)
    const double airs[4] = {FREE_AIR, FREE_AIR_TIGHT, FREE_AIR_SLOW, FREE_AIR_LAST}; const int na = still > FREE_WAIT_LAST ? 4 : still > FREE_WAIT_SLOW || coming ? 3 : 2;
    for (int k = 0; k < na; k++) for (int side = -1; side <= 1; side += 2) {
      const double aside = S * a.side, dev = planned + aside + side * (a.half + airs[k] + hw);
      if (side > 0 ? dev > hi : dev < (coming ? own : lo)) continue;
      if (side > 0 && !slow && !coming && aside > -0.4) continue;   // on the kerb side only of one who stands, comes, or rides far out
      const bool over = side < 0 && dev < own - 1e-6; if (over && (T > 16 || (!slow && left - hl < far))) continue;
      if (std::fabs(dev - v.dev) > 0.15 && !stripFree(v, dev - v.dev, far, T)) continue;
      if (!v.rounding) freeStats.rounds++;
      v.rounding = true; v.devWant = dev; return;
    }
  }
  void shiftFree(Vehicle& v, const RideEdge& e, double dt) {
    const double slope = v.speed < 3 ? FREE_SLOPE_SLOW : v.inBox && v.inBox->turn != Turn::Straight ? 0.4 : FREE_SLOPE, creep = v.give != 0 && !v.rounding ? +TW_CREEP : v.rounding && jsMax(v.held, v.still.value_or(0)) > FREE_WAIT_LAST ? 0.25 : v.keep > 0 && !v.rounding && distance(v.at, watch.rider.at) > FILTER_UNSEEN ? FILTER_CREEP : 0, step = jsMax(slope * v.speed, creep) * dt, d = clamp(v.devWant - v.dev, -step, step);
    v.devWas = v.dev; v.dev += d; v.lane = laneOf(e) + v.dev; const double yaw = v.speed > 0.2 ? std::atan2(d, v.speed * dt) : v.yaw; v.yaw += clamp(yaw - v.yaw, -1.2 * dt, 1.2 * dt);
  }
  /** the last word: a vehicle never drives into the rider or somebody on foot */
  bool blockedFree(Vehicle& v, const RideEdge& e, double dt) {
    const double off = jsHypot({watch.rider.at.x - v.at.x, watch.rider.at.z - v.at.z}); const double reach = halfLen(v) + 3; const bool rider = watch.rider.on && !v.passed && off < reach && watch.level(levelOf(v), LEVELS); bool foot = false;
    for (const auto& f : watch.feet) if ((off < FREE_SEE + 10 || f.child) && (t >= v.footOff || f.child) && std::fabs(f.x - v.at.x) < reach && std::fabs(f.z - v.at.z) < reach) { foot = true; break; }
    const bool cars = helps() ? v.jam < (off > JAM_LOOK ? CAR_CLAMP : JAM_SORT) && v.still.value_or(0) < JAM_STILL : v.still.value_or(0) < CAR_CLAMP; if (!rider && !foot && !cars) return false;
    double h = v.heading; const Point q = onWay(v, wayOf(v, e), v.speed * dt, v.dev, h); const Box now = boxOfV(v), then = boxOf(q.x, q.z, h + S * v.yaw, sizeOf(v));
    auto runs = [&](Box o, double grow) { if (overlap(then, o) && !overlap(now, o)) return true; o.halfLen += grow; o.halfWid += grow; if (!overlap(then, o)) return false; return !overlap(now, o) || jsHypot({o.x - q.x, o.z - q.z}) <= jsHypot({o.x - v.at.x, o.z - v.at.z}); };
    if (cars) {   // nor into another vehicle (two arms of a tight crossing overlap); after CAR_CLAMP standing it squeezes by
      const double cx = std::floor(v.at.x / NEAR_CELL), cz = std::floor(v.at.z / NEAR_CELL); Box a = then, b = now; for (Box* k : {&a, &b}) { k->halfLen -= CAR_SKIN; k->halfWid -= CAR_SKIN; }
      for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) { auto it = near.find(cellKey(cx + i, cz + j)); if (it != near.end()) for (Vehicle* o : it->second) {
        if (o == &v || std::fabs(o->at.x - v.at.x) > 13 || std::fabs(o->at.z - v.at.z) > 13) continue; if (const RideEdge* oe = g.findEdge(o->edgeId)) { const std::optional<double> p = levelOf(*o), q2 = levelOf(v); if ((p && q2) ? std::fabs(*p - *q2) > LEVELS : oe->bore != e.bore) continue; } else continue;   // (its street is not loaded)
        Box c = boxOfV(*o); c.halfLen -= CAR_SKIN; c.halfWid -= CAR_SKIN; if (overlap(a, c) && (!overlap(b, c) || (favour && CLAMP_CLOSER > 0 && distance(o->at, q) < distance(o->at, v.at) - 1e-4))) { if (favour) v.why = "touching car " + std::to_string(o->id); return true; } } }
    }
    if (rider && runs(watch.box, 0.2)) return true;
    if (foot) for (const auto& f : watch.feet) if ((t >= v.footOff || f.child) && std::fabs(f.x - v.at.x) < reach && std::fabs(f.z - v.at.z) < reach && runs(Box{f.x, f.z, 0, FOOT_R, FOOT_R}, 0.02)) return true;
    return false;
  }

  // :1807
  bool move(Vehicle& v, double dt) {
    const RideEdge* ep = g.findEdge(v.edgeId);
    if (!ep) return false;
    const RideEdge* e = ep;
    if (free && (v.speed > 0 || (favour && v.dev != v.devWas)) && blockedFree(v, *e, dt)) { if (favour) { v.lane += v.devWas - v.dev; v.dev = v.devWas; } v.speed = 0; v.waiting = true; freeStats.stops++; }
    if (intoTram(v, *e, dt)) { v.speed = 0; v.waiting = true; }
    v.s += v.dir * v.speed * dt;
    const double over = v.dir > 0 ? v.s - e->length : -v.s;
    if (over > 0) {
      if (!v.next) { v.s = v.dir > 0 ? e->length : 0; v.speed = 0; return true; }
      const RideEdge* n = g.findEdge(v.next->edgeId);
      if (!n) return false;
      v.edgeId = n->id;
      v.dir = v.next->dir;
      v.s = v.dir > 0 ? over : n->length - over;
      v.lane = laneOf(*n) + v.dev;
      v.pass.reset();
      v.next.reset();
      v.stoppedAt.reset();
      e = n;
    }
    if (v.inBox && v.edgeId != v.inBox->from) {
      const double rad = radiusAt(v.inBox->nodeId);
      const double gone = (v.dir > 0 ? v.s : e->length - v.s) - halfLen(v);
      if (gone > rad) v.inBox.reset();
    }
    Point aat; double ah;
    if (arc(v, *e, aat, ah)) { v.at = side::towardsKerb(S, aat, std::cos(ah), std::sin(ah), v.dev); v.heading = ah; }
    else {
      const double s = clamp(v.s, 0, e->length);
      const Point p = pointAlong(e->points, s);
      const Point q = pointAlong(e->points, clamp(s + v.dir * 1.5, 0, e->length));
      double h = std::atan2(q.x - p.x, q.z - p.z);
      if (!(std::fabs(q.x - p.x) + std::fabs(q.z - p.z) > 1e-6)) h = v.heading;
      v.at = side::towardsKerb(S, p, std::cos(h), std::sin(h), v.lane);
      v.heading = h;
    }
    if (free) v.heading += S * v.yaw;
    if (!tramWay.empty() || v.out > 0) rollOut(v, dt);
    v.y = e->raised ? std::optional<double>(profile(*e, v.s).y) : std::nullopt;
    v.level = hasHeights(*e) ? std::optional<double>(profile(*e, v.s).y) : std::nullopt;
    v.slope = hasHeights(*e) ? std::optional<double>((profile(*e, clamp(v.s + v.dir * 1.5, 0, e->length)).y - profile(*e, clamp(v.s - v.dir * 1.5, 0, e->length)).y) / 3) : std::nullopt;
    return true;
  }
};

}  // namespace sim
}  // namespace geo
