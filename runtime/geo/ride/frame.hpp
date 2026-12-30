// Port of runtime/golden/ride-loop.ts (RiderFrame) — which MIRRORs the rider's per-frame loop in src/game.ts: the GPS (replan, arrival, the route's exit
// request), corner radius, Ride.step, advance/backUp/sidestep, the wall undo, the drawn point (U-turn swing, jump ease), bikePose and the chase camera
// (position/target from rider state). Pure: dt and the sim clock come in, the game's world (traffic, trees, passages, terrain) comes in as FrameIn.
// Not ported: first-person camera, model levels, park raw ground, field of view.
#pragma once
#include <array>
#include <chrono>
#include "navigate.hpp"
#include "ride_model.hpp"
#include "route.hpp"
#include "wander.hpp"

namespace geo {
namespace ride {

/** game.ts:3911 aboard a streetcar, a cable car, the gondola, a wheel or a balloon: where the vehicle has the rider (game/transit_loop.hpp) */
struct OnBoard { double x = 0, z = 0, y = 0, heading = 0; bool cable = false, inside = false, cam = false; std::array<double, 3> eye{}, look{}; };   // inside: out of sight; cam: the ride's own camera
struct FrameIn {
  double dt = 0, now = 0;  // now: performance.now() in ms, sim-time driven
  std::optional<double> power;
  bool hold = false;
  std::optional<OnBoard> onBoard;  // the caller holds too
  std::optional<Leader> leader;
  bool wall = false, wallStill = false;  // a step that ended inside a car: [wall, still blocked after keeping the sideways move]
  double usualRoom = 7.5, through = 0;
  std::optional<double> vaultH;
  std::function<std::optional<std::string>(double)> surfaceOf;
  std::function<double(double, double)> heightAt;  // null = no terrain
  // --- game.ts's own call sites, for a caller that runs the real loop (game/loop.hpp). Unset = the golden driver's scripted inputs above. ---
  bool riderKnown = true;  // game.ts: `lastRider` — `before`, the sidestep and the wall test all need the previous frame's RiderNow
  std::function<bool()> creeping;  // game.ts:3817 lastRider && traffic.creeping(lastRider.box) -> ride.cap(1.5), after the move (and after the stall valve)
  std::function<std::optional<Leader>()> leaderFn;  // game.ts:3784 heldBy(lastRider): evaluated INSIDE ride.step's argument list, i.e. only when not held
  std::function<void()> afterRide;                  // game.ts:3790-3815: the stall valve, between ride.step and the advance
  std::function<bool()> blocked;                    // game.ts:3836 blocked(): solidAt(lastRider, box of nav.smoothed()) ?? cyclistInside — after the move, again after the restore
};

inline double wrap(double a) { return std::atan2(std::sin(a), std::cos(a)); }  // ride-loop.ts:wrap (game.ts:1597)

struct Vec3 { double x = 0, y = 0, z = 0; };
struct Pose { double heading = 0, lean = 0, steer = 0; };
struct FrameOut {
  std::vector<Id> crossed;
  bool walled = false;
  RideState state;
  std::string limit;
  Point at; double heading = 0, lean = 0, groundY = 0;
  Pose pose;
  Vec3 eye, target;
  double camHeading = 0, camBack = 0, camHeight = 0, tuck = 0;
  std::optional<double> radius;
  bool uTurning = false;
  // the free rider's body (free_rider.hpp; the rail rider leaves them 0): nose up +, metres, 0..1, and the view its camera is in (-1: the rail's chase camera)
  double pitch = 0, bob = 0, skid = 0; bool airborne = false; int view = -1; double bump = 0;
  bool riding = false, riderHidden = false, standing = false;  // game.ts:3922 aboard; out of sight inside; off the bike in a cable car's open section
};

TUNE(double, AGAIN_COST, 3);   // a street ridden onto too often (RiderFrame::tried) costs this many times more each further time (1: not at all, for ride_run)
class RiderFrame {
 public:
  Navigator& nav;
  const RideGraph& rides;
  Ride ride;
  std::optional<Point> destination;
  std::optional<Route> route;
  double routedAt = 0;
  std::optional<Id> ownChoiceAt;
  struct Tour { std::vector<Point> left; int of = 0; };
  std::optional<Tour> tour;
  bool tourMode = false;
  std::shared_ptr<Wander> wander;   // free riding with no goal: where to (wander.hpp; none: straight on)
  bool guided = false;          // a tour's guide is on: it says itself that a stop is reached
  bool deliveryRouted = false;  // game.ts:2192: the destination is a delivery stop; its arrival is the delivery's to announce (not the GPS's `route.length < 20`)
  double profNearestMs = 0, profPlanMs = 0;  // GP_PROFILE: the last replan
  int replans = 0, arrivals = 0, uTurns = 0, walls = 0;
  std::optional<RideState> lastState;
  struct Drawn { double x = 0, z = 0, heading = 0; };
  std::optional<Drawn> lastDrawn;
  struct UTurn { double x = 0, z = 0, heading = 0, t = 0, sign = 0; };
  std::optional<UTurn> uTurn;
  Point easeV;
  std::optional<Point> pAt;
  double pHeading = 0, pYaw = 0, pLean = 0, pSteer = 0;
  double camHeading, camHeight = 3.6, camBack = 7.5, camSide = 0, camCentre = 0, canopyScore = 0;
  bool tucked = false;
  double camTuck = 0, aimY, simSeconds = 0;

  RiderFrame(const RideGraph& r, Navigator& n) : nav(n), rides(r), camHeading(n.heading()), aimY(n.elevationAhead(12)) {
    nav.routeAt = [this](Id id) -> std::optional<Id> {
      if (!route) return wander && !destination ? wander->at(id) : std::nullopt;
      auto it = route->leave.find(id);
      return it == route->leave.end() ? std::nullopt : std::optional<Id>(it->second);
    };
  }

  /** going round in circles: a street ridden onto for the third time on the way to one destination is dearer each time, until another way is taken (a foot bridge he is turned back from, a turn missed each time) */
  static constexpr int AGAIN_FREE = 2;   // the price: AGAIN_COST, above
  std::unordered_map<Id, int> tried; std::optional<Point> triedFor; Id triedLast = 0; bool worn = false;
  // game.ts:2370
  void replan() {
    if (!destination) { route.reset(); return; }
    if (!triedFor || triedFor->x != destination->x || triedFor->z != destination->z) { triedFor = destination; tried.clear(); triedLast = 0; worn = false; }
    if (const Id on = nav.position().edgeId; on != triedLast) { triedLast = on; worn |= ++tried[on] > AGAIN_FREE; }
    const auto p0 = std::chrono::steady_clock::now();
    const auto onGraph = nearestOnGraph(rides, *destination, tourMode ? tourSkips : bikeSkips);
    const auto p1 = std::chrono::steady_clock::now();
    const CostFn base = tourMode ? tourEdgeCost : bikeEdgeCost, cost = !worn ? base : CostFn([&](const RideEdge& e) { const auto it = tried.find(e.id); return base(e) * (it == tried.end() || it->second <= AGAIN_FREE ? 1.0 : std::pow(AGAIN_COST, std::min(it->second - AGAIN_FREE, 4))); });
    route = planRoute(rides, nav.position(), *destination, onGraph, cost, false, true);
    if (!route && tourMode) route = planRoute(rides, nav.position(), *destination, onGraph, cost, true, true);   // the one tour over the Bay Bridge says itself that nobody can ride there in real life
    const auto p2 = std::chrono::steady_clock::now();
    profNearestMs = std::chrono::duration<double, std::milli>(p1 - p0).count(); profPlanMs = std::chrono::duration<double, std::milli>(p2 - p1).count();  // GP_PROFILE
    replans++;
  }
  void clearRoute() { destination.reset(); tour.reset(); replan(); }
  bool nextWaypoint() {
    if (!tour || tour->left.empty()) return false;
    destination = tour->left.front();
    tour->left.erase(tour->left.begin());
    replan();
    return true;
  }

  // game.ts:1598
  Pose bikePose(double dt, Point p, double path, double speed) {
    const double step = pAt ? jsHypot({p.x - pAt->x, p.z - pAt->z}) : INFINITY;
    if (!pAt || dt <= 0 || step > speed * dt * 3 + 2) {
      pAt = p; pHeading = path; pYaw = 0; pLean = 0; pSteer = 0;
      return {path, 0, 0};
    }
    double target = path;
    if (speed > 0.5 && step > 0.004) target = path + jsMax(-0.3, jsMin(0.3, wrap(std::atan2(p.x - pAt->x, p.z - pAt->z) - path)));
    pAt = p;
    const double before = pHeading;
    pHeading = wrap(pHeading + wrap(target - pHeading) * jsMin(1, dt * 6));
    const double yaw = wrap(pHeading - before) / dt;
    pYaw += (yaw - pYaw) * jsMin(1, dt * 5);
    const double lean = -jsMax(-0.35, jsMin(0.35, std::atan((speed * pYaw) / 9.81)));
    pLean += (lean - pLean) * jsMin(1, dt * 5);
    const double steer = speed > 0.3 ? jsMax(-0.5, jsMin(0.5, 2.5 * std::atan((1.0 * pYaw) / jsMax(speed, 1.5)))) : pSteer * 0.9;
    pSteer += (steer - pSteer) * jsMin(1, dt * 6);
    return {pHeading, pLean, pSteer};
  }

  /** the GPS: replan once a second, the arrival, and the route's exit asked for at the junction ahead (the rail rider's frame and the free rider's both) */
  void guide(double now, const Junction& junction) {
    if (destination && now - routedAt > 1000) {
      routedAt = now;
      replan();
      if (route && route->length < 20 && !deliveryRouted && !guided) {  // game.ts:3670
        if (tour && nextWaypoint()) { arrivals++; } else { arrivals++; clearRoute(); }
      }
    }
    if (route && !junction.passThrough && ownChoiceAt != std::optional<Id>(junction.nodeId)) {
      const auto wi = route->leave.find(junction.nodeId);
      std::optional<Exit> exit;
      if (wi != route->leave.end()) {
        for (const Exit& x : junction.exits) if (x.edgeId == wi->second) { exit = x; break; }
        if (!exit) for (const Exit& x : exits(rides, junction.nodeId, nav.edge().id)) if (x.edgeId == wi->second) { exit = x; break; }
      }
      if (exit && nav.requestedEdge() != std::optional<Id>(exit->edgeId)) { if (!nav.isCommitted()) nav.request(exit->turn); nav.requestEdge(exit->edgeId); }
    }
    if (!route && !destination && wander) {
      if (wander->step(nav, lastState ? lastState->speed : 0)) nav.turnAround();
      else if (ownChoiceAt != std::optional<Id>(junction.nodeId)) if (const auto w = wander->at(junction.nodeId); w && nav.requestedEdge() != w) for (const Exit& x : junction.exits) if (x.edgeId == *w) { if (!nav.isCommitted()) nav.request(x.turn); nav.requestEdge(*w); break; }
    }
  }

  FrameOut step(const FrameIn& f) {
    const double dt = f.dt, now = f.now;
    const Junction junction = nav.next();
    guide(now, junction);
    const RideEdge& edge = nav.edge();
    double radius = INFINITY;
    {
      const Exit* chosen = resolve(junction.exits, nav.requested());
      radius = junction.deadEnd ? 2.2 : chosen ? cornerRadius(chosen->angle) : INFINITY;
    }
    const Elevation ground = nav.elevation();
    const std::optional<std::string> sf = f.surfaceOf ? f.surfaceOf(nav.mapEdgeId()) : std::nullopt;
    const std::string surface = sf ? *sf : edge.surface;
    const bool hold = f.hold;
    Measured measured; measured.power = f.power;
    RideState state;
    if (hold && lastState) { state = *lastState; state.speed = 0; if (f.onBoard) { state.power = 0; state.grade = 0; } }
    else state = ride.step(dt, measured, false, surface, ground.grade, radius, junction.ahead, (f.leaderFn && !hold) ? f.leaderFn() : f.leader, edge.foot);
    lastState = state;
    if (f.afterRide) f.afterRide();
    std::optional<Snapshot> before;
    if (!hold && f.riderKnown) before = nav.snapshot();
    std::vector<Id> crossed;
    if (!hold) { crossed = nav.advance(state.speed * dt, state.speed); simSeconds += dt; }
    if (!hold && state.reverse != 0) nav.backUp(state.reverse * dt);
    if (!hold && f.riderKnown && state.speed < 0.3) nav.sidestep(dt);
    if (f.creeping && f.creeping()) ride.cap(1.5);
    bool walled = false;
    if (before && crossed.empty()) {
      if (f.blocked ? f.blocked() : f.wall) {
        const Snapshot moved = nav.snapshot();
        Snapshot b2 = *before; b2.offset = moved.offset; b2.offsetTarget = moved.offsetTarget; b2.shown = moved.shown;
        nav.restore(b2);
        if (f.blocked ? f.blocked() : f.wallStill) nav.restore(*before);
        ride.halt();
        lastState = state; lastState->speed = 0; lastState->reverse = 0;
        walled = true;
        walls++;
      }
    }
    const Smoothed sm = nav.smoothed();
    const Point centre = nav.at();
    Point at = sm.point;
    double heading = sm.heading;
    const auto& H = f.heightAt;
    double groundY = sm.lean == 0 || !H ? ground.y : ground.y + H(at.x, at.z) - H(centre.x, centre.z);
    if (H) {
      const double g = H(at.x, at.z);
      if (g > groundY && g - groundY < 1.5) groundY = g;
    }
    if (f.onBoard) { at = {f.onBoard->x, f.onBoard->z}; heading = f.onBoard->heading; groundY = f.onBoard->y; uTurn.reset(); }  // game.ts:3911
    const std::optional<Drawn> ld = lastDrawn;
    if (!f.onBoard && !uTurn && ld && std::fabs(wrap(heading - ld->heading)) > 2.4 && jsHypot({at.x - ld->x, at.z - ld->z}) < 8) {
      const double side = (at.x - ld->x) * std::cos(ld->heading) - (at.z - ld->z) * std::sin(ld->heading);
      uTurn = UTurn{ld->x, ld->z, ld->heading, 0, side >= 0 ? 1.0 : -1.0};
      uTurns++;
    }
    if (uTurn) {
      UTurn& u = *uTurn;
      u.t += dt / 1.6;
      const double k = jsMin(1, u.t), e = k * k * (3 - 2 * k);
      const double cx = (u.x + at.x) / 2, cz = (u.z + at.z) / 2;
      const double rx = u.x - cx, rz = u.z - cz;
      const double a = -u.sign * JS_PI * e, ca = std::cos(a), sa = std::sin(a);
      if (k < 1) {
        at = {cx + rx * ca - rz * sa, cz + rx * sa + rz * ca};
        heading = wrap(u.heading + u.sign * JS_PI * e);
      } else uTurn.reset();
    }
    if (!f.onBoard && !uTurn && ld) {
      const double sp = lastState ? lastState->speed : 0;
      const double ex = ld->x + std::sin(ld->heading) * sp * dt, ez = ld->z + std::cos(ld->heading) * sp * dt;
      const double jx = at.x + easeV.x - ex, jz = at.z + easeV.z - ez, j = jsHypot({jx, jz});
      if (j > 0.5 && j < 8) { easeV.x -= jx; easeV.z -= jz; }
    }
    if (f.onBoard || uTurn) { easeV.x = 0; easeV.z = 0; }
    const double decay = std::exp(-dt * 2.5);
    easeV.x *= decay; easeV.z *= decay;
    if (jsHypot({easeV.x, easeV.z}) > 0.01) at = {at.x + easeV.x, at.z + easeV.z};
    lastDrawn = Drawn{at.x, at.z, heading};

    // the chase camera (game.ts:4204), ground camera only
    double d = heading - camHeading;
    while (d > JS_PI) d -= 2 * JS_PI;
    while (d < -JS_PI) d += 2 * JS_PI;
    camHeading += d * jsMin(1, dt * 4.5);
    const double fx = std::sin(camHeading), fz = std::cos(camHeading);
    const bool high = false, riding = f.onBoard.has_value(), onCable = riding && f.onBoard->cable;
    constexpr double CABLE_SIDE = 1.9;   // PORT-ONLY (was 4.2: over the pavement, through its trees and lamp posts)
    camSide += ((onCable && !high ? CABLE_SIDE : 0) - camSide) * jsMin(1, dt * 3);
    const double centring = -0.85 * nav.sideOffset();
    camCentre += ((riding || high ? 0 : !nav.fast ? centring : tucked ? jsMax(-1.2, jsMin(1.2, centring)) : 0) - camCentre) * jsMin(1, dt * 1.5);
    const double through = f.through;
    if (riding) { canopyScore = 0; tucked = false; }  // game.ts:4268 (not the ground camera)
    else {
    canopyScore += (jsMin(1, through * 4) - canopyScore) * jsMin(1, dt / 2.5);
    tucked = tucked ? canopyScore > 0.05 || through > 0 : canopyScore > 0.35;
    }
    camTuck = jsMax(0, jsMin(1, camTuck + (tucked ? 0.6 : -0.33) * dt));
    const double tuck = camTuck * camTuck * (3 - 2 * camTuck);
    const double want = onCable ? 6.5 : riding ? 22 : 7.5 + (4.6 - 7.5) * tuck;
    const double room = riding ? want : jsMin(f.usualRoom, want);
    camBack += (room - camBack) * jsMin(1, dt * (room < camBack ? 12 : 3));
    const bool onProfile = !riding && nav.edge().hasHeights;
    const double terrainAhead = H ? H(at.x + fx * 12, at.z + fz * 12) : 0;
    aimY += ((onProfile ? nav.elevationAhead(12) : terrainAhead) - aimY) * jsMin(1, dt * 6);
    const double aheadY = aimY;
    const std::optional<double>& vaultH = f.vaultH;
    const double lift = onCable ? 2.6 : riding ? 6.5 : jsMin(3.5 + (2.1 - 3.5) * tuck, !vaultH ? 3.5 : jsMax(1.9, jsMin(3.5, *vaultH - 1.0)));
    camHeight += (lift + groundY - camHeight) * jsMin(1, dt * (!vaultH ? 4 : 8));
    FrameOut o;
    o.pose = bikePose(dt, at, heading, state.speed);
    o.eye = {at.x - fx * camBack + fz * (camSide + camCentre), camHeight, at.z - fz * camBack - fx * (camSide + camCentre)};
    const double ahead = 9 - 2 * tuck;
    o.target = {at.x + fx * ahead, (1.9 - 0.4 * tuck) + aheadY, at.z + fz * ahead};
    if (riding) { o.riding = true; o.riderHidden = f.onBoard->inside; o.standing = onCable; if (f.onBoard->cam) { const auto &e = f.onBoard->eye, &l = f.onBoard->look; o.eye = {e[0], e[1], e[2]}; o.target = {l[0], l[1], l[2]}; } }  // game.ts:4336 up on the wheel
    o.crossed = crossed; o.walled = walled; o.state = state; o.limit = ride.limit;
    o.at = at; o.heading = heading; o.lean = sm.lean; o.groundY = groundY;
    o.camHeading = camHeading; o.camBack = camBack; o.camHeight = camHeight; o.tuck = tuck;
    if (std::isfinite(radius)) o.radius = radius;
    o.uTurning = uTurn.has_value();
    return o;
  }
};

}  // namespace ride
}  // namespace geo
