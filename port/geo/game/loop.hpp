// loop.hpp — the game's per-frame loop with NO user input (src/game.ts frame(), 3508-4150), Godot-free. Names as in the TS; `// game.ts:N` tags.
// What runs each frame, in game.ts's order:
//   hold (tumbling | stillInWay | loading)            3763   -> RiderFrame::step (ride/frame.hpp: GPS, Ride.step, advance, wall undo, drawn point, camera) with the game's own call sites:
//   heldBy = carHeldBy + cyclistAhead + the cyclist valve 1520-1565 (lazily, inside ride.step's argument list)
//   the stall valve (stalled / STALL_LIMIT -> squeezeAround + cyclists within 10 m)  3790-3815, between ride.step and the advance
//   the wall: after the move, on the smoothed box, solidAt ?? cyclistInside, tested again after the sideways restore  3826-3862
//   the rider placed on the MAP graph street (onEdge), alongside / weave / fence / capHome  4009-4034
//   traffic.update, the collision (halt, tumble hold, 4 s grace, squeezeAround 12)  4065-4094; crowd.update(footprints), traffic.setCyclists(cycleBodies)  4105
//   the pedestrian collision  4107-4150: the walker, the dog where it is drawn (`dogWhere`, render/dog-walks.ts:103; else its crowd place) and the lead hand->dog (collide.ts segmentHits);
//   the tumble's side and roll (render/rider.ts tumble / tumbleRoll, `tumbleRoll()` below) and the banner's words (`bumpBanner`) for the HUD (`bumped`). sfx.bump, lastHit, the
//   __collisionLog are not ported (no sound in the port; the RIDE-BUMPS counters stand in for the log)
// Not here (input or render, listed): the transit/gondola/lift holds (game/transit_loop.hpp, through `heldFor` / `onBoard` below), jumpWait/menu/welcome/pause (nobody there), energy bar,
// delivery.update / TourGuide (the DRIVER: sets frame.destination / tour — see `Driver`), Crowd.setWater, tram obstacles,
// first-person, landmark cards, hud. `usualRoom` (city.clearBehind), `through` (trees.canopyAlong), `vaultH` stay neutral (World hooks).
#pragma once
#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <vector>
#include "../ride/frame.hpp"
#include "../sim/crowd.hpp"
#include "../sim/traffic.hpp"
#include "../parking.hpp"
#include "rider_ahead.hpp"

namespace geo {
namespace game {

using ride::FrameIn;
using ride::FrameOut;
using ride::Id;
using ride::RideEdge;
using ride::RideGraph;
using sim::Box;
using sim::RiderNow;

// game.ts:1456 CYCLIST_VALVE, CYCLIST_PASSED; :1579 STALL_LIMIT (handsOff); rider.ts tumble FALL + DOWN + RISE; :4070 graceUntil = now + 4000
constexpr double CYCLIST_VALVE = 4, CYCLIST_PASSED = 15;
constexpr double STALL_LIMIT_HANDS_OFF = 3, STALL_LIMIT = 8;
constexpr double TUMBLE_SECONDS = 0.35 + 0.9 + 0.6;
constexpr double GRACE_MS = 4000;
constexpr double SQUEEZE_AFTER_HANDS_OFF = 2.5;   // game.ts:1443

// sim/traffic.ts:1868 onEdge: where on the (map) edge a point is, and which way the rider faces along it
struct OnEdge { double s = 0; int dir = 1; };
inline OnEdge onEdge(const RideEdge& e, Point p, double heading) {
  double best = INFINITY, bestS = 0, bestH = 0, acc = 0;
  for (size_t i = 1; i < e.points.size(); i++) {
    const Point a = e.points[i - 1], b = e.points[i];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double L = (jsHypot({dx, dz}) != 0 ? jsHypot({dx, dz}) : 1e-9);
    const double t = sim::clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / (L * L), 0, 1);
    const double d = jsHypot({a.x + dx * t - p.x, a.z + dz * t - p.z});
    if (d < best) { best = d; bestS = acc + t * L; bestH = std::atan2(dx, dz); }
    acc += L;
  }
  return {bestS * (e.length / (acc != 0 ? acc : 1)), std::cos(heading - bestH) >= 0 ? 1 : -1};
}

/** what the game reads from the rest of the world each frame */
struct World {
  std::function<std::vector<const RideEdge*>(double, double)> edgesNear;  // city.edgesNear(x, z) -> graph.edges.get(id): the map edges round the rider (game.ts:4000)
  std::function<double(double, double)> heightAt;                         // city.terrain.heightAt
  std::function<double(double, double, double, double, double)> clearBehind;   // city.clearBehind(x, z, dx, dz, want): the room behind before a wall; null = all of it
  std::function<bool()> loading;                                          // game.ts:3765 START_HOLD && loading !== null: nobody rides off onto tiles not drawn yet
  std::function<std::optional<double>()> power;                           // controls.measured().power (hands-off: a steady wattage, or none)
};

/** the destination source: game.ts's deliveries (delivery.update / routeTo), tours (TourGuide / aimGuide) — they set RiderFrame::destination / tour. Not ported (TS data). */
using Driver = std::function<void(ride::RiderFrame&, double now)>;

struct Options {
  bool handsOff = true;  // game.ts:1441: opts.platform || opts.input === 'slow'
  double stallLimit() const { return handsOff ? STALL_LIMIT_HANDS_OFF : STALL_LIMIT; }
};

// pedHits: every pedestrian bump (game.ts:4112-4148); of them dogHits the dog's box, leadHits its lead. carHits: the junction collisions (game.ts:4071)
struct Stats { long collisions = 0, walls = 0, squeezed = 0, cyclistsPassed = 0, hits = 0, pedHits = 0, dogHits = 0, leadHits = 0, carHits = 0; };

// rider.ts:463 the tumble's phases, seconds
constexpr double TUMBLE_FALL = 0.35, TUMBLE_DOWN = 0.9, TUMBLE_RISE = 0.6;
/** rider.ts:467 tumbleRoll: the roll at `t` seconds into a tumble towards `side`, radians; nullopt once up again (t is the time AFTER this frame's dt was added) */
inline std::optional<double> tumbleRollAt(double t, int side) {
  if (t < 0) return std::nullopt;
  const double over = 1.35 * side;
  double k;
  if (t < TUMBLE_FALL) k = std::pow(t / TUMBLE_FALL, 2);                                                       // gravity: slow, then all at once
  else if (t < TUMBLE_FALL + TUMBLE_DOWN) k = 1 - 0.04 * std::sin((t - TUMBLE_FALL) * 18) * std::exp(-(t - TUMBLE_FALL) * 6);  // a little bounce
  else if (t < TUMBLE_FALL + TUMBLE_DOWN + TUMBLE_RISE) { const double u = (t - TUMBLE_FALL - TUMBLE_DOWN) / TUMBLE_RISE; k = 1 - u * u * (3 - 2 * u); }
  else return std::nullopt;
  return over * k;
}

/** a bump, for the HUD's banner (game.ts:4083 / :4144 hud.banner(title, sub, 2600)) */
struct Bump { std::string what; bool car = false, junction = false; int side = 1; long collisions = 0; };
constexpr double BANNER_MS = 2600;
/** game.ts:4082-4083 (a car) and :4141-4144 (a walker, a dog, its lead; in French in Paris: PARIS_BUGS #265): the banner's title and line */
inline std::pair<std::string, std::string> bumpBanner(const Bump& b, bool paris) {
  if (b.car) {
    static const char* lines[] = {"Oops!", "Whoa there!", "Bonk!", "Oof!"};
    return {lines[b.collisions % 4], "bumped a " + b.what + (b.junction ? " in the junction" : "") + " \u00b7 " + std::to_string(b.collisions) + " this ride"};
  }
  static const char* dogP[] = {"Mon chien !", "Attention au chien !", "Oh l\u00e0 l\u00e0 !"}, *dogE[] = {"My dog!", "Watch the dog!", "Hey, easy!"};
  static const char* pedP[] = {"Pardon !", "Attention !", "Excusez-moi !"}, *pedE[] = {"Sorry!", "Watch it!", "Excuse me!"};
  const char** lines = b.what.rfind("dog", 0) == 0 ? (paris ? dogP : dogE) : (paris ? pedP : pedE);
  return {lines[b.collisions % 3], "clipped a " + b.what + " \u00b7 " + std::to_string(b.collisions) + " this ride"};
}

class GameLoop {
 public:
  const RideGraph& rides;
  const RideGraph& graph;  // the map graph (game/map_graph.hpp)
  ride::Navigator& nav;
  ride::RiderFrame& frame;
  sim::Traffic& traffic;
  sim::Crowd& crowd;
  World world;
  Options opt;
  Driver driver;
  /** game.ts:4041 `if (!hold && deliveries) onDelivery(delivery.update(dt, at))`: called after traffic.update with the frame's hold (game/deliveries.hpp DeliveryDriver::attach) */
  std::function<void(double dt, Point at, bool hold, double now)> deliver;
  /** city.parkedNear (render/city.ts:2260): the occupied stalls within r metres of (x, z); unset = no parked cars (game.ts:4164) */
  std::function<std::vector<Stall>(double, double, double)> parkedNear;
  double parkClock = 0;  // game.ts:1684
  static constexpr double PARKED_NEAR = 80;  // game.ts:1691
  static constexpr double DOOR_CLEAR = 0.6;  // game.ts:1693 metres of air between the rider and the parked cars they ride past: a door opening
  static double SIZE_bike_wid() { return sim::SIZE_bike.wid; }
  std::function<void()> beforeTraffic;  // game.ts:4037 `traffic.setTransit(life.transitBodies); life.riderAboard = ...`: the streetcars as obstacles, called just before traffic.update
  std::function<std::string(double dt)> heldFor;            // game.ts:3532-3610, :3763 what else holds the rider this frame (the transit, a lift, looking from a tower): "" = nothing. Runs first
  std::function<std::optional<ride::OnBoard>()> onBoard;     // game.ts:3911 where the vehicle they are aboard has them
  bool aboard = false;                                       // this frame's
  std::function<void()> collided;  // game.ts:4085, :4147 `onDelivery(delivery.collided())`
  /** game.ts:4083 / :4144 hud.banner: a bump happened (the caller shows bumpBanner) */
  std::function<void(const Bump&)> bumped;
  /** game.ts:4129 dogs?.where(w.id): walker id's dog as drawn, and the hand on its lead; false = not drawn (the crowd's dogAt and the walker's own place stand in) */
  std::function<bool(int id, double& x, double& z, double& heading, double hand[2])> dogWhere;
  bool leadTest = false;  // (test aid, GP_LEADTEST=1; port-only) the rider's box is tested as lying across the lead's midpoint, so a hand-to-dog lead crossing fires live (it is a rare geometry in an ordinary ride)
  Stats stats;
  double simT = 0;  // sim seconds; `now` below is in ms (performance.now())

  std::optional<RiderNow> lastRider;
  std::optional<double> weaveShift = 0;  // `number | null`: the weave's strip (game.ts:1451 starts at 0)
  std::optional<double> weaveAt;
  std::optional<ride::Leader> lastLead;
  double graceUntil = 0, tumbleT = -1, stalled = 0;
  int tumbleSide = 1;  // rider.ts tumbleSide: +1 or -1, which way to fall (away from what was hit)
  std::optional<Point> stallFrom;
  // the car that hit the rider (game.ts hitBy / hitUntil): a snapshot refreshed from the live vehicle while it is in the traffic
  struct Hit { int id = 0; Point at; double heading = 0, speed = 0; sim::VehicleKind kind = sim::VehicleKind::Car; };
  std::optional<Hit> hitBy;
  double hitUntil = 0;
  std::map<int, double> passedCyclists;
  struct Held { int id = 0; double since = 0; };
  std::optional<Held> cyclistHeld;
  std::string holdWhy;
  double aheadT = 0;
  std::function<FrameOut(const FrameIn&)> freeStep;  // the free rider (ride/free_rider.hpp) in place of the ride along the graph; unset: the rail
  FrameOut out;

  GameLoop(const RideGraph& r, const RideGraph& map, ride::Navigator& n, ride::RiderFrame& f, sim::Traffic& t, sim::Crowd& c, World w, Options o = {})
      : rides(r), graph(map), nav(n), frame(f), traffic(t), crowd(c), world(std::move(w)), opt(o) {
    traffic.squeeze = opt.handsOff;                                 // game.ts:1442
    if (opt.handsOff) traffic.squeezeAfter = SQUEEZE_AFTER_HANDS_OFF;  // :1443
    traffic.rechooseOn = true;                                      // :1444
  }

  bool tumbling() const { return tumbleT >= 0; }
  /** the rider's roll now while tumbling (rider.ts tumbleRoll, read by the draw in place of the cornering lean), nullopt when not */
  std::optional<double> tumbleRoll() const { return tumbleRollAt(tumbleT, tumbleSide); }
  // rider.ts:454 tumble(side): a tumble under way is not restarted
  std::function<bool()> handsOff;   // the bike is riding itself (free_glue.hpp): then nothing fells it, it slows and slides past (the owner's rule)
  long slidPast = 0;                 // what would have felled it
  bool spared() { if (!handsOff || !handsOff()) return false; slidPast++; return true; }
  void tumble(int side) { if (tumbleT >= 0) return; tumbleT = 0; tumbleSide = side; }

  // game.ts:1632 stillInWay: the car that hit the rider is still in their way (a step of up to 3 m ahead overlaps it)
  bool stillInWay(const std::optional<RiderNow>& r, double now) {
    if (!hitBy || !r || now > hitUntil || hitBy->speed < 1) { hitBy.reset(); return false; }
    const Box hb = sim::boxOf(hitBy->at.x, hitBy->at.z, hitBy->heading, hitBy->kind == sim::VehicleKind::Bus ? sim::SIZE_bus : sim::SIZE_car);
    const double fx = std::sin(r->heading), fz = std::cos(r->heading);
    for (double d = 0; d <= 3; d += 0.5) { Box b = r->box; b.x += fx * d; b.z += fz * d; if (sim::overlap(b, hb)) return true; }
    hitBy.reset();
    return false;
  }

  bool cyclistPassed(int id) {  // game.ts:1469
    auto it = passedCyclists.find(id);
    if (it == passedCyclists.end()) return false;
    if (it->second > traffic.time()) return true;
    passedCyclists.erase(it);
    return false;
  }
  struct Ahead { double gap = 0, speed = 0; int id = 0; };
  std::optional<Ahead> cyclistAhead(const RiderNow& r, double shift) {  // game.ts:1477
    const double fx = std::sin(r.heading), fz = std::cos(r.heading), rx = std::cos(r.heading), rz = -std::sin(r.heading);
    std::optional<Ahead> best;
    for (auto& wp : crowd.all()) {
      const sim::Walker& w = *wp;
      if (w.kind != sim::WalkerKind::Cycle || cyclistPassed(w.id)) continue;
      const double dx = w.at.x - r.at.x, dz = w.at.z - r.at.z;
      const double along = dx * fx + dz * fz;
      if (along <= 0 || along > 25 || std::fabs(dx * rx + dz * rz - shift) > 0.9) continue;
      if (w.y && r.y && std::fabs(*w.y - *r.y) > 3.5) continue;
      const double gap = jsMax(0, along - 1.9);
      if (!best || gap < best->gap) best = Ahead{gap, jsMax(0, w.speed * std::cos(w.heading - r.heading)), w.id};
    }
    return best;
  }
  std::vector<sim::Body> cyclistBodies(const RiderNow& r) {  // game.ts:1494
    std::vector<sim::Body> out;
    for (auto& wp : crowd.all()) {
      const sim::Walker& w = *wp;
      if (w.kind != sim::WalkerKind::Cycle || std::fabs(w.at.x - r.at.x) > 30 || std::fabs(w.at.z - r.at.z) > 30 || cyclistPassed(w.id)) continue;
      if (w.y && r.y && std::fabs(*w.y - *r.y) > 3.5) continue;
      out.push_back({sim::boxOf(w.at.x, w.at.z, w.heading, sim::SIZE_bike), w.speed, w.heading});
    }
    return out;
  }
  bool cyclistInside(const Box& box, const Box& was) {  // game.ts:1505
    for (auto& wp : crowd.all()) {
      const sim::Walker& w = *wp;
      if (w.kind != sim::WalkerKind::Cycle || std::fabs(w.at.x - box.x) > 4 || std::fabs(w.at.z - box.z) > 4 || cyclistPassed(w.id)) continue;
      const Box b = sim::boxOf(w.at.x, w.at.z, w.heading, sim::SIZE_bike);
      if (sim::overlap(box, b) && !sim::overlap(was, b)) return true;
    }
    return false;
  }
  std::optional<ride::Leader> carHeldBy(const RiderNow& r) {  // game.ts:1544
    const double shift = weaveShift ? *weaveShift : 0;
    auto conv = [](const std::optional<sim::Leader>& l) -> std::optional<ride::Leader> { if (!l) return std::nullopt; ride::Leader o; o.gap = l->gap; o.speed = l->speed; return o; };
    const auto lead = conv(traffic.leaderFor(r, shift));
    if (shift == 0 || std::fabs(shift) < 0.2) return lead;
    const auto inWay = conv(traffic.leaderFor(r, 0, true));
    if (!inWay) return lead;
    const double cap = jsMax(0.12, (1.5 * jsMax(0, inWay->gap - 0.4)) / std::fabs(shift));
    if (!lead || cap < lead->speed) { ride::Leader sw; sw.gap = 0; sw.speed = cap; return sw; }
    return lead;
  }
  std::optional<ride::Leader> heldBy(const RiderNow& r) {  // game.ts:1520
    const auto car = carHeldBy(r);
    const auto bike = cyclistAhead(r, weaveShift ? *weaveShift : 0);
    const bool bikeHolds = bike && (!car || bike->gap < car->gap);
    std::optional<ride::Leader> holder = car;
    if (bikeHolds) { ride::Leader l; l.gap = bike->gap; l.speed = bike->speed; holder = l; }
    if (bike && bikeHolds && bike->speed < 1 && bike->gap < 3) {
      if (!cyclistHeld || cyclistHeld->id != bike->id) cyclistHeld = Held{bike->id, traffic.time()};
      if (traffic.time() - cyclistHeld->since > CYCLIST_VALVE) { passedCyclists[bike->id] = traffic.time() + CYCLIST_PASSED; cyclistHeld.reset(); stats.cyclistsPassed++; return car; }
    } else cyclistHeld.reset();
    return holder;
  }

  /** one frame with dt seconds of sim. The caller's `World` supplies what the loop reads. */
  double profDeliverMs = 0;  // GP_PROFILE: last step's delivery.update
  double profMs[4] = {0, 0, 0, 0};  // GP_PROFILE: last step's ms in frame.step, traffic.update, crowd.update, the rest
  static double profNow() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
  const FrameOut& step(double dt) {
    const double ps0 = profNow();
    const double now = simT * 1000;
    if (tumbleT >= 0) { tumbleT += dt; if (tumbleT >= TUMBLE_SECONDS) tumbleT = -1; }  // render/rider.ts tumbleRoll: advanced by the drawn frames
    if (driver) driver(frame, now);
    const std::string why = heldFor ? heldFor(dt) : ""; const std::optional<ride::OnBoard> board = onBoard ? onBoard() : std::nullopt; aboard = board.has_value();
    const bool hold = !why.empty() || (world.loading && world.loading()) || tumbling() || stillInWay(lastRider, now);  // game.ts:3763
    holdWhy = hold ? (!why.empty() ? why : (world.loading && world.loading()) ? "loading" : tumbling() ? "tumbling" : "in the way") : "";
    const std::optional<double> power = world.power ? world.power() : std::nullopt;
    const bool asking = power && (*power > 10 || *power < 0);  // game.ts:3797

    FrameIn f;
    f.dt = dt; f.now = now; f.power = power; f.hold = hold; f.onBoard = board;
    f.riderKnown = lastRider.has_value();
    f.heightAt = world.heightAt;
    if (world.clearBehind && lastRider && !board) f.usualRoom = world.clearBehind(lastRider->at.x, lastRider->at.z, -std::sin(lastRider->heading), -std::cos(lastRider->heading), 7.5);
    f.surfaceOf = [this](double mapId) -> std::optional<std::string> {  // game.ts:3731 graph.edges.get(nav.mapEdgeId())?.surface ?? edge.surface
      const RideEdge* e = graph.findEdge((Id)mapId);
      if (!e || e->surface.empty()) return std::nullopt;
      return e->surface;
    };
    f.leaderFn = [this]() -> std::optional<ride::Leader> { lastLead = lastRider ? heldBy(*lastRider) : std::nullopt; return lastLead; };
    f.afterRide = [this, hold, asking, dt]() {  // game.ts:3797-3815: stalled for STALL_LIMIT s asking to go -> the standing vehicles round the rider let them through
      const double along = lastRider && stallFrom
        ? std::fabs((lastRider->at.x - stallFrom->x) * std::sin(lastRider->heading) + (lastRider->at.z - stallFrom->z) * std::cos(lastRider->heading)) : INFINITY;
      if (hold || !lastRider || !asking || !stallFrom || along > 1) { stalled = 0; stallFrom = lastRider ? std::optional<Point>(lastRider->at) : std::nullopt; }
      else stalled += dt;
      if (stalled > opt.stallLimit() && lastRider) {
        int n = traffic.squeezeAround(*lastRider);
        for (auto& wp : crowd.all()) {
          const sim::Walker& w = *wp;
          if (w.kind == sim::WalkerKind::Cycle && jsHypot({w.at.x - lastRider->at.x, w.at.z - lastRider->at.z}) < 10) { passedCyclists[w.id] = traffic.time() + CYCLIST_PASSED; n++; stats.cyclistsPassed++; }
        }
        if (n > 0) stats.squeezed++;
        stalled = 0;
      }
    };
    f.creeping = [this]() { return lastRider && traffic.creeping(lastRider->box); };
    f.blocked = [this]() -> bool {  // game.ts:3836 blocked(): the PARKED cars too (not ported: setParked), solid cars, and crowd cyclists
      const auto p = nav.smoothed();
      const Box b = sim::boxOf(p.point.x, p.point.z, p.heading, sim::SIZE_bike);
      return traffic.solidAt(*lastRider, b) != nullptr || cyclistInside(b, lastRider->box);
    };
    const double ps1 = profNow();
    out = freeStep ? freeStep(f) : frame.step(f);
    const double ps2 = profNow();
    if (out.walled) stats.walls++;

    // ---- everything alive (game.ts:4000-4150) ----
    const Point at = out.at; const double heading = out.heading;
    const std::vector<const RideEdge*> near = world.edgesNear ? world.edgesNear(at.x, at.z) : std::vector<const RideEdge*>{};
    const double mapId = nav.mapEdgeId();
    const RideEdge* street = graph.findEdge((Id)mapId);
    std::optional<RiderNow> riderNow;
    if (street) {
      const OnEdge on = onEdge(*street, at, heading);
      RiderNow r;
      const ride::Elevation el = nav.elevation();
      r.at = at; r.heading = heading; r.speed = frame.lastState ? frame.lastState->speed : 0; r.edgeId = (Id)mapId; r.s = on.s; r.dir = on.dir;
      r.grade = el.grade; r.y = el.y; r.turn = nav.requested(); r.box = sim::boxOf(at.x, at.z, heading, sim::SIZE_bike);
      riderNow = r;
    }
    lastRider = riderNow;
    if (riderNow) {
      const auto room = nav.room();
      const sim::Traffic::Side side = traffic.alongside(*riderNow);
      const double reachL = jsMax(room.left, side.left), reachR = jsMin(room.right, side.right);
      // (resting door-clear of the parked cars on his side, not in their row: Navigator `capHome`) game.ts:4024
      const std::optional<double> parkLine = traffic.parkedLine(*riderNow, graph.side * nav.nudged());
      nav.capHome(parkLine ? std::optional<double>(graph.side * nav.nudged() + *parkLine - SIZE_bike_wid() / 2 - DOOR_CLEAR) : std::nullopt);
      const std::optional<double> prev = weaveAt ? std::optional<double>(*weaveAt - nav.nudged()) : std::nullopt;
      weaveShift = traffic.weave(*riderNow, reachL, reachR, nav.preferShift(), prev, cyclistBodies(*riderNow));
      weaveAt = (!weaveShift || std::fabs(*weaveShift) < 0.05) ? std::nullopt : std::optional<double>(nav.nudged() + *weaveShift);
      nav.weaveTo(weaveAt);
      nav.fence(std::isfinite(side.left) ? std::optional<double>(nav.nudged() + side.left) : std::nullopt,
                std::isfinite(side.right) ? std::optional<double>(nav.nudged() + side.right) : std::nullopt);
    } else nav.capHome(std::nullopt);
    const double ps3 = profNow();
    if (beforeTraffic) beforeTraffic();
    if (freeStep && traffic.favour && (aheadT -= dt) <= 0) { aheadT = AHEAD_EVERY; lookOn(nav, frame.route.has_value() || frame.wander, graph, frame.lastState ? frame.lastState->speed : 0, traffic.ahead); }   // where he goes next: the green wave, who yields
    // (the free rider: the traffic sees a pose, not a place on the graph: sim/free_watch.hpp)
    const auto hits = freeStep ? traffic.updateFree(dt, sim::FreePose{at, heading, out.state.speed, out.groundY, !aboard, asking && !hold}, near, &crowd.all()) : traffic.update(dt, riderNow ? &*riderNow : nullptr, at, near);
    const double ps4 = profNow();
    const double pd0 = profNow();
    if (deliver) deliver(dt, at, hold, now);  // game.ts:4041
    profDeliverMs = profNow() - pd0;
    if (!hits.empty() && now >= graceUntil && !aboard) {  // game.ts:4079
      graceUntil = now + GRACE_MS;
      if (spared()) {} else {   // hands off: the body's own contact slides it past (free_rider.hpp meet)
      stats.collisions++; stats.carHits++;
      frame.ride.halt();
      const sim::Vehicle& hv = *hits[0].vehicle;
      hitBy = Hit{hv.id, hv.at, hv.heading, hv.speed, hv.kind}; hitUntil = now + GRACE_MS;
      // topple away from the car: onto the side it is not on  game.ts:4079
      const int side = std::sin(heading) * (hv.at.z - at.z) - std::cos(heading) * (hv.at.x - at.x) > 0 ? 1 : -1;
      tumble(side);
      if (bumped) bumped(Bump{!hv.transit.empty() ? hv.transit : hv.kind == sim::VehicleKind::Bus ? "bus" : "car", true, hits[0].nodeId >= 0, side, stats.collisions});
      if (collided) collided();
      }
      if (riderNow) traffic.squeezeAround(*riderNow, 12);
    }
    if (hitBy) for (auto& v : traffic.all()) if (v->id == hitBy->id) { hitBy->at = v->at; hitBy->heading = v->heading; hitBy->speed = v->speed; break; }
    crowd.update(dt, at, near, traffic.footprints());  // :4105
    const double ps5 = profNow();
    traffic.setCyclists(crowd.cycleBodies());
    // game.ts:4163 the car parks' and kerb bays' parked cars, refreshed once a second round the rider (hands-off: the focus is the rider): the traffic owns them (setParked)
    parkClock -= dt;
    if (parkClock <= 0) {
      parkClock = 1;
      if (parkedNear) { std::vector<Stall> st = parkedNear(at.x, at.z, 260); std::vector<Stall> near80; for (const Stall& p : st) if (jsHypot({p.x - at.x, p.z - at.z}) < PARKED_NEAR) near80.push_back(p); traffic.setParked(near80); }
    }
    if (riderNow && !hold && frame.ride.speed() > 2 && now >= graceUntil) {  // game.ts:4111 the pedestrian
      for (auto& wp : crowd.all()) {
        const sim::Walker& w = *wp;
        const double reach = w.dog ? 4 : 2.5;
        if (w.kind == sim::WalkerKind::Cycle || std::fabs(w.at.x - at.x) > reach || std::fabs(w.at.z - at.z) > reach) continue;
        // (a walker on another level — the street over a tunnel — is not in the way)  game.ts:4120, terrain.ts:462 nearLevel
        double wy;
        if (w.y) wy = *w.y;
        else { const double ground = world.heightAt ? world.heightAt(w.at.x, w.at.z) : 0; wy = w.level && std::fabs(ground - *w.level) > 1.5 ? *w.level : ground; }
        if (std::fabs(wy - nav.elevation().y) > 3.5) continue;
        // game.ts:4126 the walker, or the DOG they walk (where it is drawn, else its place in the crowd), or its LEAD as the straight line from hand to dog
        std::optional<Point> hit;
        if (sim::overlap(riderNow->box, sim::boxOf(w.at.x, w.at.z, w.heading, sim::SIZE_runner))) hit = w.at;
        std::string what = w.kind == sim::WalkerKind::Run ? "runner" : "pedestrian";
        if (!hit && w.dog) {
          double dx = w.dogAt.x, dz = w.dogAt.z, dh = w.heading, hand[2] = {w.at.x, w.at.z};
          if (dogWhere && !dogWhere(w.id, dx, dz, dh, hand)) { dx = w.dogAt.x; dz = w.dogAt.z; dh = w.heading; hand[0] = w.at.x; hand[1] = w.at.z; }
          sim::Box rb = riderNow->box;
          if (leadTest) {  // slide the box along the lead to the first spot clear of the dog's own box (a free gap, if the lead has one)
            const double lx = dx - hand[0], lz = dz - hand[1], L = std::hypot(lx, lz); const sim::Box db = sim::boxOf(dx, dz, dh, sim::SIZE_dog);
            for (double t = 0.02; t < L; t += 0.01) { const sim::Box c = sim::boxOf(hand[0] + lx * t / L, hand[1] + lz * t / L, std::atan2(-lz, lx), sim::Size{1.8, 0.02}); if (!sim::overlap(c, db)) { rb = c; break; } }
          }
          if (sim::overlap(rb, sim::boxOf(dx, dz, dh, sim::SIZE_dog))) { hit = Point{dx, dz}; what = "dog"; stats.dogHits++; }
          else if (sim::segmentHits(rb, hand[0], hand[1], dx, dz)) { hit = Point{(hand[0] + dx) / 2, (hand[1] + dz) / 2}; what = "dog's lead"; stats.leadHits++; }
        }
        if (!hit) continue;
        graceUntil = now + GRACE_MS; if (spared()) { frame.ride.set(std::min(frame.ride.speed(), 1.5)); break; }   // a small bump: slows and goes on
        stats.collisions++; stats.pedHits++;
        frame.ride.halt();
        const int side = std::sin(heading) * (hit->z - at.z) - std::cos(heading) * (hit->x - at.x) > 0 ? 1 : -1;  // game.ts:4139
        tumble(side);
        if (bumped) bumped(Bump{what, false, false, side, stats.collisions});
        if (collided) collided();
        break;
      }
    }
    simT += dt;
    { const double pe = profNow(); profMs[0] = ps2 - ps1; profMs[1] = ps4 - ps3; profMs[2] = ps5 - ps4; profMs[3] = (pe - ps0) - profMs[0] - profMs[1] - profMs[2]; }
    return out;
  }
};

}  // namespace game
}  // namespace geo
