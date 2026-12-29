// Port of src/sim/navigate.ts — where the rider is on the ride graph and how steering works (junction choice, corners, jogs, lanes).
// Line-by-line; `// navigate.ts:N` marks the TS line. Tunables keep the TS names. NAV_EASE env switch dropped (never set in the game).
#pragma once
#include <functional>
#include <map>
#include "terrain.hpp"
#include "graph.hpp"
#include "ride_model.hpp"

namespace geo {
namespace ride {

using ExitsOf = std::function<std::vector<Exit>(const RideGraph&, Id, std::optional<Id>)>;
inline std::vector<Exit> rideExitsOf(const RideGraph& g, Id n, std::optional<Id> a) { return rideExits(g, n, a); }
inline std::vector<Exit> plainExitsOf(const RideGraph& g, Id n, std::optional<Id> a) { return exits(g, n, a); }

constexpr double LOOK_PAST = 400;                       // navigate.ts:55
constexpr double PASS_THROUGH = (25 * JS_PI) / 180;      // :57
inline bool isPassThrough(const std::vector<Exit>& xs) { return xs.size() == 1 && std::fabs(xs[0].angle) < PASS_THROUGH; }

struct Position { Id edgeId = 0; double s = 0; bool reversed = false; };

struct Junction {
  Id nodeId = 0;
  double ahead = 0;
  unsigned turns = 0;
  std::vector<Exit> exits;
  std::string names[3];  // by Turn; empty = absent
  bool deadEnd = false, passThrough = false;
};

struct Arc { Id nodeId = 0, out = 0; Point p0, p1, p2; double t = 0, r = 0, sign = 0; };  // :86

constexpr double ARC_MIN = (12 * JS_PI) / 180;     // :111
constexpr double MAX_LEAN = (20 * JS_PI) / 180;    // :113
constexpr double COMMIT_SECONDS = 1.6;             // :116
constexpr double COMMIT_MIN_METRES = 6;            // :118
constexpr double FAST_COMMIT_SECONDS = 0.9;        // :120
constexpr double FAST_COMMIT_MIN = 4;              // :121
constexpr double FAST_COMMIT_MAX = 7;              // :123
constexpr double FAST_LATERAL = 3;                 // :125
constexpr double EDGE_SPEED = 0.6;                 // :127
constexpr double FAST_TAP_SECONDS = 0.6;           // :129
constexpr double COURSE_EDGE = 45;                 // :139
constexpr double COURSE_PULL = JS_PI / 3;          // :140
constexpr double COURSE_GAIN = JS_PI / 6;          // :141
constexpr double COURSE_STRAIGHT = 0.9;            // :143
constexpr double JOG_MAX_EDGE = 35;                // :149
constexpr double JOG_MAX_OFFSET = 16;              // :151
constexpr double JOG_MAX_HEADING_DIFF = (30 * JS_PI) / 180;  // :153
constexpr double JOG_MAX_TURN = (70 * JS_PI) / 180;          // :155
constexpr double JOG_RUNUP = 12, JOG_RUNOUT = 30, JOG_REACH = 40;  // :157-159
constexpr double JOG_LEAN_R = 40;                  // :161

struct Jog { Id aId = 0, eId = 0, cId = 0, u = 0, v = 0; double ta = 0, tc = 0, total = 0; Point pts[4]; double sign = 0; };  // :164

// navigate.ts:963 A point `s` metres along a polyline, clamped to its ends.
inline Point pointAlong(const std::vector<Point>& points, double s) {
  if (s <= 0) return points[0];
  double acc = 0;
  for (size_t i = 1; i < points.size(); i++) {
    const double d = distance(points[i - 1], points[i]);
    if (acc + d >= s) {
      const double t = d == 0 ? 0 : (s - acc) / d;
      return {points[i - 1].x + (points[i].x - points[i - 1].x) * t, points[i - 1].z + (points[i].z - points[i - 1].z) * t};
    }
    acc += d;
  }
  return points.back();
}

struct Smoothed { Point point; double heading = 0, lean = 0; };
struct Snapshot { Position pos; double offset = 0, offsetTarget = 0; std::optional<double> shown; double travelled = 0; };
struct Elevation { double y = 0, grade = 0; };

TUNE(double, GPS_WAY_KEPT, 1);   // the route's way is among a node's exits even where the rider is not offered it (0: as the TypeScript, for ride_run)
class Navigator {
 public:
  std::function<std::optional<Id>(Id)> routeAt;  // :176
  bool fast = false;                              // :200
  std::optional<Id> turnedAroundAt;               // :228
  double travelled = 0;                           // :230

  /** the ways on at a node; the GPS's own always among them. Some (a foot way through a park, a station's forecourt) are not offered to a rider, and where one other way was left the node was ridden straight through: the route's turn was missed, again and again (Bison Paddock, Gare du Nord) */
  std::vector<Exit> exitsAt(Id n, std::optional<Id> from) const {
    std::vector<Exit> xs = exitsOf(*g, n, from); const std::optional<Id> want = routeAt ? routeAt(n) : std::nullopt; if (!GPS_WAY_KEPT || !want || (from && *want == *from)) return xs;
    for (const Exit& x : xs) if (x.edgeId == *want) return xs;
    for (const Exit& x : exits(*g, n, from)) if (x.edgeId == *want) { xs.insert(std::upper_bound(xs.begin(), xs.end(), x, [](const Exit& p, const Exit& q) { return std::fabs(p.angle) < std::fabs(q.angle); }), x); break; }   // (by angle, as exits() sorts them)
    return xs;
  }
  Navigator(const RideGraph& graph, Position start, ExitsOf exitsOf_ = plainExitsOf) : g(&graph), pos(start), exitsOf(std::move(exitsOf_)) {}

  // :207 ask for this exit (an edge leaving the junction ahead)
  void requestEdge(std::optional<Id> edgeId) {
    if (edgeId && arcAhead && arcAhead->out != *edgeId) arcAhead.reset();
    wantEdge = edgeId;
  }
  std::optional<Id> requestedEdge() const { return wantEdge; }
  std::optional<Id> lastJunction() const { return lastNode; }

  // :246
  void placeAt(Position p) { pos = p; wantEdge.reset(); committed.reset(); jog.reset(); }
  // :254
  double mapEdgeId() const { return mapEdgeAt(edge(), pos.s); }

  const Position& position() const { return pos; }
  double sideOffset() const { return offset; }
  /** the mapped lane (a cycle track beside the street), metres to the right of the way he looks: baked for traffic that keeps right */
  double laneMiddle() const { return g->side * edge().lane.value_or(0); }

  // :287 Turn round, here, now.
  void turnAround() {
    course.reset();
    arcAhead.reset(); arcBehind.reset();
    pos.reversed = !pos.reversed;
    intent = Turn::Straight;
    committed.reset();
    tapped.reset();
    swap = 1;
  }

  // :311 EDGING ROUND A STOPPED CAR
  void sidestep(double dt) {
    if (dt <= 0) return;
    const bool steering = fast && held != 0;
    std::optional<double> target = steering ? std::optional<double>(offset + held) : weaveTarget;
    if (!target) return;
    double t = jsMax(-maxOffset(), jsMin(maxOffset(), *target));
    if (fenceLo) t = jsMax(t, jsMin(offset, *fenceLo));
    if (fenceHi) t = jsMin(t, jsMax(offset, *fenceHi));
    const double step = jsMax(-EDGE_SPEED * dt, jsMin(EDGE_SPEED * dt, t - offset));
    if (std::fabs(step) < 1e-5) return;
    offset += step;
    offsetTarget = offset;
    if (steering) manualUntil = clock + MANUAL_SECONDS;
    const double tl = lateral();
    if (shown) *shown += jsMax(-EDGE_SPEED * dt, jsMin(EDGE_SPEED * dt, tl - *shown));
  }

  Snapshot snapshot() const { return {pos, offset, offsetTarget, shown, travelled}; }  // :333
  void restore(const Snapshot& s) { pos = s.pos; offset = s.offset; offsetTarget = s.offsetTarget; shown = s.shown; travelled = s.travelled; }  // :337

  // :349 REVERSE: back `metres` along the street the rider is on, and on round the corner into the one behind.
  void backUp(double metres) {
    const RideEdge& e = edge();
    const double room = pos.reversed ? e.length - pos.s : pos.s;
    if (metres <= room) {
      pos.s = pos.reversed ? pos.s + metres : pos.s - metres;
    } else {
      const Id node = pos.reversed ? e.b : e.a;
      const std::vector<Exit> xs = exitsAt(node, e.id);
      const Exit* back = nullptr;
      for (const Exit& x : xs) if (x.turn == Turn::Straight) { back = &x; break; }
      if (!back && !xs.empty()) back = &xs[0];
      const RideEdge* ne = back ? g->findEdge(back->edgeId) : nullptr;
      if (!ne) {
        pos.s = pos.reversed ? e.length : 0;
      } else {
        const double d = jsMin(ne->length, metres - room);
        pos = ne->a == node ? Position{ne->id, d, true} : Position{ne->id, ne->length - d, false};
        arcAhead.reset(); arcBehind.reset();
        committed.reset();
      }
    }
    if (fast && held != 0) {
      double o = offset + held * metres * 0.8;
      if (fenceLo) o = jsMax(o, jsMin(offset, *fenceLo));
      if (fenceHi) o = jsMin(o, jsMax(offset, *fenceHi));
      offset = jsMax(-maxOffset(), jsMin(maxOffset(), o));
      offsetTarget = offset;
      manualUntil = clock + 1.5;
    }
    const double t = lateral();
    if (shown) *shown += jsMax(-metres, jsMin(metres, t - *shown));
  }
  const RideEdge& edge() const { return g->edge(pos.edgeId); }  // :400
  Turn requested() const { return committed ? *committed : choice(); }  // :402
  bool isCommitted() const { return committed.has_value(); }  // :481

  // :433 where the rider rests with no hand on the bars; :436 preferShift
  double preferShift() {
    if (clock < manualUntil || (fast && held != 0)) return 0;
    return restingTarget() - offset;
  }
  // :457
  void capHome(std::optional<double> at) { homeCap = at ? std::optional<double>(jsMax(0, *at)) : std::nullopt; }
  // :468
  void nudge(int dir) {
    if (dir == 0) { manualUntil = 0; offsetTarget = g->side * home(); return; }
    offsetTarget = jsMax(-maxOffset(), jsMin(maxOffset(), offsetTarget + 1.5 * dir));
    manualUntil = clock + MANUAL_SECONDS;
  }
  double nudged() const { return offset; }
  struct Room { double left, right; };
  Room room() const { return {-maxOffset() - offset, maxOffset() - offset}; }
  void fence(std::optional<double> lo, std::optional<double> hi) { fenceLo = lo; fenceHi = hi; }
  void weaveTo(std::optional<double> off) { weaveTarget = off ? std::optional<double>(jsMax(-maxOffset(), jsMin(maxOffset(), *off))) : std::nullopt; }

  // :540 Where the rider is, in local metres — on the centre line.
  Point at() const { return pointAlong(edge().points, pos.s); }

  // :552 height and grade from the street's own profile
  Elevation elevation() const {
    const RideEdge& e = edge();
    std::vector<ProfPt> pts; pts.reserve(e.points.size());
    for (const Point& p : e.points) pts.push_back({p.x, p.z});
    const ProfileOut p = profileAt(pts, e.hasHeights ? &e.heights : nullptr, pos.s);
    return {p.y, pos.reversed ? -p.grade : p.grade};
  }
  // :574 how high the ROAD is `ahead` metres along
  double elevationAhead(double ahead) const {
    const RideEdge& e = edge();
    const double s = pos.reversed ? pos.s - ahead : pos.s + ahead;
    std::vector<ProfPt> pts; pts.reserve(e.points.size());
    for (const Point& p : e.points) pts.push_back({p.x, p.z});
    return profileAt(pts, e.hasHeights ? &e.heights : nullptr, jsMax(0, jsMin(e.length, s))).y;
  }

  // :596 Where the rider actually is: their side of the road, which is the right one.
  Point ridePoint() const {
    const Point p = at();
    const double h = heading();
    const double t = swap * swap * (3 - 2 * swap);
    const double off = (shown ? *shown : lateral()) * (1 - 2 * t) + easeAt();
    return {p.x + std::cos(h) * off, p.z - std::sin(h) * off};
  }

  // :607 The direction of travel here, as a bearing.
  double heading() const {
    const RideEdge& e = edge();
    const double s0 = jsMax(0, pos.s - 2), s1 = jsMin(e.length, pos.s + 2);
    Point back = pointAlong(e.points, s0);
    Point fwd = pointAlong(e.points, s1);
    if (!e.ease.empty()) {
      const double dx = fwd.x - back.x, dz = fwd.z - back.z, L = jsOr1(jsHypot({dx, dz}));
      const double rx = dz / L, rz = -dx / L, cb = easeAB(s0), cf = easeAB(s1);
      back = {back.x + rx * cb, back.z + rz * cb};
      fwd = {fwd.x + rx * cf, fwd.z + rz * cf};
    }
    return pos.reversed ? std::atan2(back.x - fwd.x, back.z - fwd.z) : std::atan2(fwd.x - back.x, fwd.z - back.z);
  }

  // :626 The junction the rider is heading for.
  Junction next() const {
    const RideEdge& e = edge();
    Id nodeId = pos.reversed ? e.a : e.b;
    double ahead = pos.reversed ? pos.s : e.length - pos.s;
    Id edgeId = pos.edgeId;
    std::vector<Exit> xs = exitsAt(nodeId, edgeId);
    for (int guard = 0; guard < 50 && isPassThrough(xs) && ahead < LOOK_PAST; guard++) {
      const RideEdge& on = g->edge(xs[0].edgeId);
      ahead += on.length;
      edgeId = on.id;
      nodeId = xs[0].to;
      xs = exitsAt(nodeId, edgeId);
    }
    Junction j;
    for (const Exit& x : xs) {
      std::string& n = j.names[(int)x.turn];
      if (n.empty()) { const RideEdge* xe = g->findEdge(x.edgeId); if (xe) n = xe->name; }
    }
    j.nodeId = nodeId; j.ahead = ahead; j.turns = available(xs); j.exits = xs; j.deadEnd = xs.empty(); j.passThrough = isPassThrough(xs);
    return j;
  }

  // :651
  void request(Turn turn) { intent = turn; wantEdge.reset(); }
  // :657
  void cycle(int direction) {
    static const Turn order[3] = {Turn::Left, Turn::Straight, Turn::Right};
    int i = 0;
    for (int k = 0; k < 3; k++) if (order[k] == intent) i = k;
    intent = order[(int)jsMin(2, jsMax(0, i + direction))];
  }

  // :452 hold / :482 tap
  void hold(int dir) {
    if (dir == 0) {
      if (held != 0) { offsetTarget = offset; manualUntil = clock + MANUAL_SECONDS; }
      heldSpent = false;
    } else {
      wantEdge.reset();
    }
    held = dir;
  }
  void tap(int dir) { tapped = Tapped{dir, travelled}; wantEdge.reset(); }

  // :669 Advance by `metres`, crossing as many junctions as that takes. Returns the junctions crossed.
  std::vector<Id> advance(double metres, double speed_) {
    std::vector<Id> crossed = step(metres, speed_);
    speed = speed_;
    const bool steering = fast && held != 0;
    if (speed_ > 0.1) clock += metres / speed_;
    if (steering) offsetTarget = offset + held * 1.5;
    else if (weaveTarget) offsetTarget = *weaveTarget;
    else if (clock >= manualUntil) offsetTarget = restingTarget();
    offsetTarget = jsMax(-maxOffset(), jsMin(maxOffset(), offsetTarget));
    if (fenceLo) offsetTarget = jsMax(offsetTarget, jsMin(offset, *fenceLo));
    if (fenceHi) offsetTarget = jsMin(offsetTarget, jsMax(offset, *fenceHi));
    const double stepMax = speed_ > 0.1 ? (steering ? FAST_LATERAL : 1.5) * (metres / speed_) : 0;
    double stp = jsMax(-stepMax, jsMin(stepMax, offsetTarget - offset));
    const double dir = std::fabs(stp) < 1e-4 ? 0 : jsSign(stp);
    const double dt = speed_ > 0.1 ? metres / speed_ : 0;
    const bool byHand = steering || clock < manualUntil;
    if (!byHand && dir != 0 && lastSide != 0 && dir != lastSide) {
      reverseFor += dt;
      if (reverseFor < 0.25) stp = 0;
      else { lastSide = dir; reverseFor = 0; }
    } else {
      reverseFor = 0;
      if (dir != 0) lastSide = dir;
    }
    offset += stp;
    offset = jsMax(-maxOffset(), jsMin(maxOffset(), offset));
    const double target = lateral();
    if (!shown) shown = target;
    else *shown += jsMax(-0.6 * metres, jsMin(0.6 * metres, target - *shown));
    prepareArc(speed_);
    if (jog && !jogDistance()) {
      const RideEdge& e = edge();
      const Id nodeAhead = pos.reversed ? e.a : e.b;
      if (!(e.id == jog->aId && nodeAhead == jog->u)) jog.reset();
    }
    if (arcBehind) {
      const RideEdge& e = edge();
      const double from = pos.reversed ? e.length - pos.s : pos.s;
      if (pos.edgeId != arcBehind->out || from >= arcBehind->t) arcBehind.reset();
    }
    return crossed;
  }

  // :865 Where the rider is DRAWN
  Smoothed smoothed() const {
    const RideEdge& e = edge();
    const std::optional<double> jd = jogDistance();
    if (jd) {
      const Jog& j = *jog;
      const Point q0 = j.pts[0], q1 = j.pts[1], q2 = j.pts[2], q3 = j.pts[3];
      const double u = jsMax(0, jsMin(1, *jd / j.total)), w = 1 - u;
      const double b0 = w * w * w, b1 = 3 * w * w * u, b2 = 3 * w * u * u, b3 = u * u * u;
      const Point point{b0 * q0.x + b1 * q1.x + b2 * q2.x + b3 * q3.x, b0 * q0.z + b1 * q1.z + b2 * q2.z + b3 * q3.z};
      const double dx = 3 * w * w * (q1.x - q0.x) + 6 * w * u * (q2.x - q1.x) + 3 * u * u * (q3.x - q2.x);
      const double dz = 3 * w * w * (q1.z - q0.z) + 6 * w * u * (q2.z - q1.z) + 3 * u * u * (q3.z - q2.z);
      const double hd = std::atan2(dx, dz);
      const double lean = -j.sign * jsMin(MAX_LEAN, std::atan((speed * speed) / (JOG_LEAN_R * 9.81)));
      const double off = (shown ? *shown : (laneMiddle() + offset)) + easeAt();
      return {{point.x + std::cos(hd) * off, point.z - std::sin(hd) * off}, hd, lean};
    }
    const Arc* arc = nullptr;
    double d = 0;
    const double toEnd = pos.reversed ? pos.s : e.length - pos.s;
    const double from = pos.reversed ? e.length - pos.s : pos.s;
    if (arcAhead && toEnd < arcAhead->t) { arc = &*arcAhead; d = arc->t - toEnd; }
    else if (arcBehind && arcBehind->out == e.id && from < arcBehind->t) { arc = &*arcBehind; d = arc->t + from; }
    if (!arc) return {ridePoint(), heading(), 0};
    const double u = jsMax(0, jsMin(1, d / (2 * arc->t)));
    const Point p0 = arc->p0, p1 = arc->p1, p2 = arc->p2;
    const double a = (1 - u) * (1 - u), b = 2 * u * (1 - u), c = u * u;
    const Point point{a * p0.x + b * p1.x + c * p2.x, a * p0.z + b * p1.z + c * p2.z};
    const double dx = 2 * (1 - u) * (p1.x - p0.x) + 2 * u * (p2.x - p1.x);
    const double dz = 2 * (1 - u) * (p1.z - p0.z) + 2 * u * (p2.z - p1.z);
    const double lean = -arc->sign * jsMin(MAX_LEAN, std::atan((speed * speed) / (arc->r * 9.81)));
    const double hd = std::atan2(dx, dz);
    const double off = (shown ? *shown : (laneMiddle() + offset)) + easeAt();
    return {{point.x + std::cos(hd) * off, point.z - std::sin(hd) * off}, hd, lean};
  }

  // debugging view for the golden
  const std::optional<Arc>& arcAheadView() const { return arcAhead; }
  bool hasJog() const { return jog.has_value(); }

 private:
  struct Tapped { int dir; double at; };
  static constexpr double MANUAL_SECONDS = 2;  // :445
  const RideGraph* g;
  ExitsOf exitsOf;
  std::optional<Jog> jog;
  std::optional<double> course;  // :180
  Position pos;
  Turn intent = Turn::Straight;
  std::optional<Turn> committed;
  int held = 0;  // :186 −1 left, +1 right
  bool heldSpent = false;
  std::optional<Tapped> tapped;
  std::optional<Id> wantEdge;
  std::optional<Id> lastNode;
  double swap = 0, offset = 0, offsetTarget = 0;
  std::optional<double> shown;
  std::optional<Arc> arcAhead, arcBehind;
  double speed = 0;
  double clock = 0, manualUntil = 0;
  std::optional<double> homeCap;
  double lastSide = 0, reverseFor = 0;
  std::optional<double> fenceLo, fenceHi, weaveTarget;

  double maxOffset() const { return jsMax(0, edge().width / 2 - 0.8); }  // :421
  double home() const { return jsMax(0, jsMin(maxOffset(), edge().width / 2 - 1.2)); }  // :433
  double lateral() const { return offset + laneMiddle(); }  // :488
  double restingTarget() const {  // :441
    const Junction j = next();
    const double commit = commitDistance(speed);
    const bool turning = !j.passThrough && (fast ? isCommitted() : j.ahead < 2 * commit + 4);
    return turning && requested() == side::acrossTurn<Turn>(g->side) ? 0 : g->side * jsMin(home(), homeCap ? *homeCap : INFINITY);
  }
  double easeAB(double s) const {  // :579
    const RideEdge& e = edge();
    if (e.ease.empty()) return 0;
    auto fall = [](double d, double reach) { const double q = d / reach; return (reach <= 0 || d >= reach) ? 0 : ((1 - q) * (1 - q)) * (1 + 2 * q); };
    return -(e.ease[1] * fall(s, e.ease[0]) + e.ease[3] * fall(e.length - s, e.ease[2]));
  }
  double easeAt(double s) const { const double ab = easeAB(s); return pos.reversed ? -ab : ab; }
  double easeAt() const { return easeAt(pos.s); }

  // :418 pick
  std::optional<Exit> pick(const std::vector<Exit>& xs, Turn want, Id nodeId, Id arrivedOn) const {
    const Exit* r0 = resolve(xs, want);
    const RideEdge* on = g->findEdge(arrivedOn);
    if (!r0) return std::nullopt;
    const Exit r = *r0;
    if (want != Turn::Straight || !course || !on || (on->length >= COURSE_EDGE && distance(on->points[0], on->points.back()) >= on->length * COURSE_STRAIGHT)) return r;
    auto off = [&](const Exit& x) { return std::fabs(angleDiff(*course, departureBearing(*g, x.edgeId, nodeId))); };
    const Exit* best = &xs[0];
    for (size_t i = 1; i < xs.size(); i++) if (off(xs[i]) < off(*best)) best = &xs[i];
    return off(r) > COURSE_PULL && off(*best) < off(r) - COURSE_GAIN ? *best : r;
  }
  // :424
  Turn choice() const {
    if (!fast) return intent;
    if (held != 0 && !heldSpent) return held < 0 ? Turn::Left : Turn::Right;
    if (tapped && travelled - tapped->at <= jsMax(3, speed * FAST_TAP_SECONDS)) return tapped->dir < 0 ? Turn::Left : Turn::Right;
    return intent;
  }
  // :433
  double commitDistance(double sp) const {
    return fast ? jsMin(FAST_COMMIT_MAX, jsMax(FAST_COMMIT_MIN, sp * FAST_COMMIT_SECONDS)) : jsMax(COMMIT_MIN_METRES, sp * COMMIT_SECONDS);
  }

  std::vector<Id> step(double metres, double speed_) {  // :727
    std::vector<Id> crossed;
    swap = jsMax(0, swap - metres / 10);
    double remaining = metres;
    travelled += metres;
    for (int guard = 0; guard < 64 && remaining > 0; guard++) {
      const RideEdge& e = edge();
      const double toEnd = pos.reversed ? pos.s : e.length - pos.s;
      latch(speed_);
      if (remaining < toEnd) {
        pos.s += pos.reversed ? -remaining : remaining;
        latch(speed_);
        return crossed;
      }
      remaining -= toEnd;
      const Id nodeId = pos.reversed ? e.a : e.b;
      const std::vector<Exit> xs = exitsAt(nodeId, pos.edgeId);
      if (e.length >= COURSE_EDGE && distance(e.points[0], e.points.back()) >= e.length * COURSE_STRAIGHT) course = arrivalBearing(*g, e.id, nodeId);
      if (isPassThrough(xs)) {
        handOver(nodeId, xs[0].edgeId);
        const RideEdge& ne = g->edge(xs[0].edgeId);
        const bool rev = ne.b == nodeId;
        enter({ne.id, rev ? ne.length : 0, rev});
        continue;
      }
      std::optional<Exit> byEdge;
      if (wantEdge) {
        for (const Exit& x : xs) if (x.edgeId == *wantEdge) { byEdge = x; break; }
        if (!byEdge) for (const Exit& x : exits(*g, nodeId, pos.edgeId)) if (x.edgeId == *wantEdge) { byEdge = x; break; }
      }
      const Turn want = committed ? *committed : choice();
      const std::optional<Exit> chosen = byEdge ? byEdge : pick(xs, want, nodeId, e.id);
      if (chosen && (byEdge || want != Turn::Straight)) course = departureBearing(*g, chosen->edgeId, nodeId);
      if (fast && (committed ? *committed : choice()) != Turn::Straight) {
        if (held != 0) heldSpent = true;
        tapped.reset();
      }
      wantEdge.reset();
      crossed.push_back(nodeId);
      lastNode = nodeId;
      const bool late = !fast && committed && intent != *committed;
      committed.reset();
      intent = late ? intent : Turn::Straight;
      if (!chosen) {
        pos = {pos.edgeId, pos.reversed ? 0 : e.length, !pos.reversed};
        turnedAroundAt = nodeId;
        arcAhead.reset(); arcBehind.reset();
        return crossed;
      }
      handOver(nodeId, chosen->edgeId);
      const RideEdge& ne = g->edge(chosen->edgeId);
      const bool reversed = ne.b == nodeId;
      enter({chosen->edgeId, reversed ? ne.length : 0, reversed});
    }
    return crossed;
  }
  // :786
  void enter(Position p) {
    const double before = easeAt();
    pos = p;
    const double after = easeAt();
    if (shown && before != after) *shown += before - after;
  }
  // :796
  void latch(double sp) {
    if (committed) return;
    const double commit = commitDistance(sp);
    const RideEdge& e = edge();
    const double toEnd = pos.reversed ? pos.s : e.length - pos.s;
    if (toEnd > commit) return;
    const Junction j = next();
    if (!j.passThrough && j.ahead <= commit) committed = choice();
  }
  // :808
  void handOver(Id nodeId, Id out) {
    const std::optional<Arc> a = arcAhead;
    arcBehind = a && a->nodeId == nodeId && a->out == out ? a : std::nullopt;
    arcAhead.reset();
  }
  // :820
  void prepareArc(double sp) {
    const RideEdge& e = edge();
    const Id nodeId = pos.reversed ? e.a : e.b;
    const double toEnd = pos.reversed ? pos.s : e.length - pos.s;
    if (arcAhead && arcAhead->nodeId == nodeId) return;
    arcAhead.reset();
    const double commit = commitDistance(sp);
    if (toEnd > commit) return;
    const std::vector<Exit> xs = exitsAt(nodeId, e.id);
    if (xs.empty()) return;
    std::optional<Exit> byEdge;
    if (wantEdge) {
      for (const Exit& x : xs) if (x.edgeId == *wantEdge) { byEdge = x; break; }
      if (!byEdge) for (const Exit& x : exits(*g, nodeId, e.id)) if (x.edgeId == *wantEdge) { byEdge = x; break; }
    }
    std::optional<Exit> chosen = isPassThrough(xs) ? std::optional<Exit>(xs[0]) : byEdge ? byEdge : pick(xs, committed ? *committed : choice(), nodeId, e.id);
    if (!chosen) return;
    const double theta = std::fabs(chosen->angle);
    if (theta < ARC_MIN || theta > JS_PI - 0.05) return;
    const RideEdge& out = g->edge(chosen->edgeId);
    if (jog && jog->aId == e.id && jog->u == nodeId) return;
    const std::optional<Jog> nj = makeJog(e, nodeId, *chosen, out, commit);
    if (nj) { jog = nj; return; }
    const double half = std::tan(theta / 2);
    double t = cornerRadius(theta) * half;
    t = jsMin(jsMin(t, 0.45 * jsMin(e.length, out.length)), commit);
    if (t < 0.5) return;
    const double back = pos.reversed ? t : e.length - t;
    const double outS = out.a == nodeId ? t : out.length - t;
    const Point p1 = pos.reversed ? e.points[0] : e.points.back();
    arcAhead = Arc{nodeId, out.id, pointAlong(e.points, back), p1, pointAlong(out.points, outS), t, t / half, jsSign(chosen->angle)};
  }
  // :855
  std::optional<Jog> makeJog(const RideEdge& a, Id u, const Exit& chosen, const RideEdge& link, double commit) const {
    if (link.length > JOG_MAX_EDGE || std::fabs(chosen.angle) > JOG_MAX_TURN) return std::nullopt;
    const Id v = link.a == u ? link.b : link.a;
    if (v == u) return std::nullopt;
    const std::vector<Exit> xs2 = exitsAt(v, link.id);
    std::optional<Exit> x2;
    const std::optional<Id> want = routeAt ? routeAt(v) : std::nullopt;
    if (want) {
      for (const Exit& x : xs2) if (x.edgeId == *want) { x2 = x; break; }
      if (!x2) for (const Exit& x : exits(*g, v, link.id)) if (x.edgeId == *want) { x2 = x; break; }
    } else x2 = pick(xs2, Turn::Straight, v, link.id);
    if (!x2 || std::fabs(x2->angle) < ARC_MIN || std::fabs(x2->angle) > JOG_MAX_TURN || jsSign(x2->angle) == jsSign(chosen.angle)) return std::nullopt;
    const RideEdge& c = g->edge(x2->edgeId);
    if (c.id == link.id || c.id == a.id) return std::nullopt;
    const double la = jsMin(JOG_REACH, a.length), lc = jsMin(JOG_REACH, c.length);
    const bool aEnd = a.b == u;
    const Point aFar = pointAlong(a.points, aEnd ? a.length - la : la);
    const Point un = aEnd ? a.points.back() : a.points[0];
    const Point vn = c.a == v ? c.points[0] : c.points.back();
    const Point cFar = pointAlong(c.points, c.a == v ? lc : c.length - lc);
    const double hA = std::atan2(un.x - aFar.x, un.z - aFar.z);
    const double hC = std::atan2(cFar.x - vn.x, cFar.z - vn.z);
    if (std::fabs(angleDiff(hA, hC)) > JOG_MAX_HEADING_DIFF) return std::nullopt;
    const Point vp = link.a == v ? link.points[0] : link.points.back();
    const double off = std::fabs((vp.x - un.x) * std::cos(hA) - (vp.z - un.z) * std::sin(hA));
    if (off > JOG_MAX_OFFSET) return std::nullopt;
    const double ta = jsMin(jsMin(JOG_RUNUP, 0.45 * a.length), commit), tc = jsMin(JOG_RUNOUT, 0.45 * c.length);
    if (ta < 3 || tc < 3) return std::nullopt;
    const Point p0 = pointAlong(a.points, aEnd ? a.length - ta : ta);
    const Point p3 = pointAlong(c.points, c.a == v ? tc : c.length - tc);
    const Point pb = pointAlong(a.points, aEnd ? a.length - ta - 3 : ta + 3);
    const Point pc = pointAlong(c.points, c.a == v ? tc + 3 : c.length - tc - 3);
    const double h0 = std::atan2(p0.x - pb.x, p0.z - pb.z), h3 = std::atan2(pc.x - p3.x, pc.z - p3.z);
    const double k = distance(p0, p3) / 3;
    const Point p1{p0.x + std::sin(h0) * k, p0.z + std::cos(h0) * k};
    const Point p2{p3.x - std::sin(h3) * k, p3.z - std::cos(h3) * k};
    Jog j;
    j.aId = a.id; j.eId = link.id; j.cId = c.id; j.u = u; j.v = v; j.ta = ta; j.tc = tc; j.total = ta + link.length + tc;
    j.pts[0] = p0; j.pts[1] = p1; j.pts[2] = p2; j.pts[3] = p3; j.sign = jsSign(chosen.angle);
    return j;
  }
  // :902
  std::optional<double> jogDistance() const {
    if (!jog) return std::nullopt;
    const Jog& j = *jog;
    const RideEdge& e = edge();
    const Id nodeAhead = pos.reversed ? e.a : e.b;
    const Id nodeBehind = pos.reversed ? e.b : e.a;
    const double from = pos.reversed ? e.length - pos.s : pos.s;
    const double toEnd = e.length - from;
    if (e.id == j.aId && nodeAhead == j.u && toEnd < j.ta) return j.ta - toEnd;
    if (e.id == j.eId && nodeBehind == j.u) return j.ta + from;
    if (e.id == j.cId && nodeBehind == j.v && from < j.tc) return j.ta + g->edge(j.eId).length + from;
    return std::nullopt;
  }
};

}  // namespace ride
}  // namespace geo
