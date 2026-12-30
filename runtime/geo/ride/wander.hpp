// wander.hpp — where the bike goes when nobody says where (free riding, no goal): it leads itself. The owner, 24 December: put down at Fort Point it went round in 50 m for minutes, and on
// the Great Highway it turned inland. It rode straight on at every crossing and knew nothing of where it had been.
//  - Memory: the ground ridden over, in squares of CELL (so the other carriageway or the path beside it counts as the same place), fading over FADE metres ridden. At most CELLS_MOST of them.
//  - Plan: the cheapest HORIZON metres from here over directed ways, a little every frame (STATES_A_STEP). Cost = length x dullness (water, paths, parks, sights cheap; big roads and yards dear) x how
//    often he was there, + turns, climbing, leaving the water, turning round at a dead end. Of all ends the one that also gets away. New plan when the old one runs short or he has left it.
//  - It only asks for the exit at the junction ahead, as the GPS does (frame.hpp guide): the rider's own choice there, a route, a tour, a delivery come first. No motorway: rideExits.
// Nothing is kept per way of the graph; charm_ is a small cache of what was looked at lately.
#pragma once
#include <queue>
#include "navigate.hpp"
#include "route.hpp"
namespace geo {
namespace ride {
TUNE(double, WANDER_ON, 1); TUNE(double, WANDER_HORIZON, 1500); TUNE(double, WANDER_FRESH, 500);   // m planned; left of it when the next is made
TUNE(double, WANDER_CELL, 32); TUNE(double, WANDER_FADE, 12000); TUNE(double, WANDER_AGAIN, 2.5);     // m; m ridden; dearer by this for each time there (at most 4)
TUNE(double, WANDER_CHARM, 1.1); TUNE(double, WANDER_AWAY, 0.35);                                     // how much charm counts; metres of cost a metre of net way is worth
TUNE(double, WANDER_TURN, 20); TUNE(double, WANDER_LEAVE_WATER, 200); TUNE(double, WANDER_ROUND, 250); TUNE(double, WANDER_DEAD, 600); TUNE(double, WANDER_CLIMB, 12);   // metres of cost: a turn, a street away from the water, turning round where he stands, at a dead end, a metre climbed
class Wander {
 public:
  explicit Wander(const RideGraph& g) : g_(g) {}
  std::function<bool(double, double)> wet;                 // water there?
  std::vector<Point> sights;                               // worth riding past
  struct { int plans = 0, lost = 0, rounds = 0; size_t states = 0; } stats;
  struct Leg { Id node, edge; };

  /** the way on at this node, if the plan passes it */
  std::optional<Id> at(Id node) const { for (size_t i = cur_; i < plan_.size() && i < cur_ + 24; i++) if (plan_[i].node == node) return plan_[i].edge; return std::nullopt; }
  void forget() { plan_.clear(); cur_ = 0; busy_ = false; }

  /** every frame he rides with no goal. True: turn round here (standing, the way ahead is the worse one) */
  bool step(const Navigator& nav, double speed) {
    const Position p = nav.position(); const RideEdge* e = g_.findEdge(p.edgeId); if (!e || WANDER_ON < 0.5) return false;
    const Point at = pointAlong(e->points, p.s); walked(at);
    if (p.edgeId != on_ || p.reversed != rev_) {
      on_ = p.edgeId; rev_ = p.reversed; bool found = first_ == p.edgeId && cur_ == 0; for (size_t i = cur_; i < plan_.size() && i < cur_ + 24; i++) if (plan_[i].edge == p.edgeId) { cur_ = i + 1; found = true; break; }
      if (!found) { if (!plan_.empty()) stats.lost++; plan_.clear(); cur_ = 0; busy_ = false; }
    }
    if (!busy_) { double left = 0; for (size_t i = cur_; i < plan_.size() && left < WANDER_FRESH; i++) if (const RideEdge* q = g_.findEdge(plan_[i].edge)) left += q->length; if (left >= WANDER_FRESH || (!plan_.empty() && odo_ - made_ < 60)) return false; begin(p, *e, speed); }
    return search(p);
  }
  /** 0 dull … 1 lovely; the water's part of it apart */
  struct Charm { float q = 0, water = 0; };
  Charm charm(const RideEdge& e) {
    const auto it = charm_.find(e.id); if (it != charm_.end()) return it->second; if (charm_.size() > 20000) charm_.clear(); Charm c; double q = 0; const auto& k = e.kind;
    if (e.trail || k == "path" || k == "track" || k == "bridleway") q += .5; else if (k == "cycleway") q += .35; else if (k == "pedestrian" || k == "living_street") q += .2; else if (k == "footway") q -= .1; else if (k == "service") q -= .35;
    else if (k == "trunk" || k == "trunk_link") q -= .5; else if (k == "primary" || k == "primary_link" || k == "secondary_link") q -= .3; else if (k == "secondary") q -= .1; if (e.tunnel || e.bore || e.passage) q -= .5;
    const int n = std::clamp((int)(e.length / 120), 1, 4); double water = 0, sight = 0;
    for (int i = 0; i < n; i++) { const double s = e.length * (i + .5) / n; const Point a = pointAlong(e.points, std::max(0.0, s - 4)), b = pointAlong(e.points, std::min(e.length, s + 4)), m{(a.x + b.x) / 2, (a.z + b.z) / 2}; const double L = std::max(1e-6, std::hypot(b.x - a.x, b.z - a.z)), nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
      double w = 0; if (wet && !e.tunnel) for (const auto& [d, v] : {std::pair{0.0, .7}, {45.0, .7}, {100.0, .5}, {190.0, .3}}) if (wet(m.x + nx * d, m.z + nz * d) || wet(m.x - nx * d, m.z - nz * d)) { w = v; break; } water += w / n;
      for (const Point& t : sights) if (std::fabs(t.x - m.x) < 220 && std::fabs(t.z - m.z) < 220) { sight += .25 / n; break; } }
    c.water = (float)water; c.q = (float)std::clamp(q + water + sight, -1.0, 1.0); return charm_[e.id] = c;
  }
  double again(Point p) const { const auto it = cells_.find(key(p)); return it == cells_.end() ? 0 : std::min(4.0, (double)it->second.n) * std::exp(-(odo_ - it->second.at) / WANDER_FADE); }
  double odometer() const { return odo_; }

 private:
  static constexpr size_t CELLS_MOST = 6000, STATES_MOST = 9000, STATES_A_STEP = 120;
  struct Cell { double at = 0; int n = 0; }; struct State { Id edge, node; int from; double cost, len; bool done; };
  const RideGraph& g_; std::unordered_map<int64_t, Cell> cells_; std::unordered_map<Id, Charm> charm_; std::vector<Leg> plan_; size_t cur_ = 0; Id on_ = 0, first_ = 0; bool rev_ = false, busy_ = false, startRev_ = false; double odo_ = 0, made_ = 0; std::optional<Point> last_; int64_t in_ = INT64_MIN;
  std::vector<State> st_; std::unordered_map<int64_t, int> seen_; using QE = std::pair<double, int>; std::priority_queue<QE, std::vector<QE>, std::greater<QE>> heap_; int best_ = -1, ends_ = 0; double bestScore_ = 0; Point origin_;

  static int64_t key(Point p) { return ((int64_t)std::floor(p.x / WANDER_CELL) << 32) ^ (uint32_t)(int32_t)std::floor(p.z / WANDER_CELL); }
  void walked(Point at) {
    if (last_) { const double d = std::hypot(at.x - last_->x, at.z - last_->z); if (d > 60) { in_ = INT64_MIN; forget(); } else odo_ += d; } last_ = at; const int64_t k = key(at); if (k == in_) return; in_ = k; Cell& c = cells_[k];
    if (c.n && odo_ - c.at > WANDER_FADE) c.n = 0; if (!c.n || odo_ - c.at > 2.5 * WANDER_CELL) c.n++; c.at = odo_;
    if (cells_.size() > CELLS_MOST) for (auto it = cells_.begin(); it != cells_.end();) if (odo_ - it->second.at > WANDER_FADE) it = cells_.erase(it); else ++it;
    if (cells_.size() > CELLS_MOST) cells_.clear();
  }
  Point nodeAt(const RideEdge& e, Id n) const { return n == e.b ? e.points.back() : e.points.front(); }
  /** the cost of riding e, entered at `from` */
  double cost(const RideEdge& e, Id from) {
    const Charm c = charm(e); double r = 0; const int n = std::clamp((int)(e.length / WANDER_CELL) + 1, 1, 12); for (int i = 0; i < n; i++) r += again(pointAlong(e.points, e.length * (i + .5) / n)) / n;
    double k = e.length * std::exp(-WANDER_CHARM * c.q) * (1 + WANDER_AGAIN * r) * bikeEdgeCost(e) * againstCost(e, from);
    if (e.hasHeights && e.heights.size() > 1) { const double up = (e.heights.back() - e.heights.front()) * (from == e.a ? 1 : -1), gr = up / std::max(5.0, e.length); if (up > 0) k += WANDER_CLIMB * up * (gr > .1 ? 2 : 1); else if (gr < -.12) k += WANDER_CLIMB * -up; }
    return k;
  }
  void push(Id edge, Id node, int from, double c, double len) {
    const int64_t k = (int64_t)edge * 2 + (g_.edge(edge).b == node); const auto it = seen_.find(k); if (it != seen_.end()) { State& s = st_[it->second]; if (s.done || s.cost <= c) return; s.cost = c; s.from = from; s.len = len; heap_.push({c, it->second}); return; }
    seen_[k] = (int)st_.size(); st_.push_back({edge, node, from, c, len, false}); heap_.push({c, (int)st_.size() - 1});
  }
  void begin(const Position& p, const RideEdge& e, double speed) {
    st_.clear(); seen_.clear(); heap_ = {}; best_ = -1; ends_ = 0; bestScore_ = 1e18; origin_ = pointAlong(e.points, p.s); busy_ = true; startRev_ = p.reversed;
    push(e.id, p.reversed ? e.a : e.b, -1, 0, 0); if (std::fabs(speed) < 3 && !e.oneway && !e.tunnel) push(e.id, p.reversed ? e.b : e.a, -1, WANDER_ROUND, 0);
  }
  bool search(const Position& p) {
    for (size_t k = 0; k < STATES_A_STEP; k++) {
      if (heap_.empty() || st_.size() > STATES_MOST || ends_ > 80) return finish(p);
      const auto [c, i] = heap_.top(); heap_.pop(); if (st_[i].done || c > st_[i].cost) continue; st_[i].done = true; stats.states++; const State s = st_[i]; const RideEdge& e = g_.edge(s.edge); const Point at = nodeAt(e, s.node);
      const double crow = std::hypot(at.x - origin_.x, at.z - origin_.z), score = s.cost * WANDER_HORIZON / std::max(60.0, std::min(s.len, WANDER_HORIZON)) + (s.len < WANDER_HORIZON ? 3000 * (1 - s.len / WANDER_HORIZON) : 0) - WANDER_AWAY * std::min(crow, WANDER_HORIZON) + 200 * again(at);
      if (s.from >= 0 && score < bestScore_) { bestScore_ = score; best_ = i; } if (s.len >= WANDER_HORIZON) { ends_++; continue; }
      std::vector<Exit> xs = rideExits(g_, s.node, s.edge); for (const Exit& x : exits(g_, s.node, s.edge)) { bool in = false; for (const Exit& y : xs) in |= y.edgeId == x.edgeId; const RideEdge& q = g_.edge(x.edgeId); if (!in && !carsOnly(q) && !q.noBike && q.kind != "steps" && !againstFreeway(q, s.node) && std::fabs(x.angle) < 2.6 && (q.trail || q.length >= 40)) xs.push_back(x); }
      const Charm here = charm(e);
      for (const Exit& x : xs) { const RideEdge& q = g_.edge(x.edgeId); if (q.kind == "steps" && xs.size() > 1) continue; const double a = std::fabs(x.angle); double k = cost(q, s.node); if (a > .6 && xs.size() > 1) k += WANDER_TURN * (a > 1.8 ? 2.5 : 1); if (here.water >= .3 && charm(q).water < .1) k += WANDER_LEAVE_WATER; push(x.edgeId, x.to, i, s.cost + k, s.len + q.length); }
      if (xs.empty()) push(s.edge, s.node == e.b ? e.a : e.b, i, s.cost + WANDER_DEAD + cost(e, s.node) * (1 + WANDER_AGAIN), s.len + e.length);   // a dead end: round, and back
    }
    return false;
  }
  bool finish(const Position& p) {
    busy_ = false; made_ = odo_; stats.plans++; plan_.clear(); cur_ = 0; first_ = p.edgeId; if (best_ < 0) return false; int root = best_;
    for (int i = best_; st_[i].from >= 0; i = st_[i].from) { root = st_[i].from; plan_.push_back({st_[st_[i].from].node, st_[i].edge}); } std::reverse(plan_.begin(), plan_.end()); const bool round = root == 1; st_.clear(); seen_.clear(); heap_ = {};
    for (size_t i = 0; i < plan_.size() && i < 24; i++) if (plan_[i].edge == p.edgeId && i > 0) { cur_ = i; break; }   // (he rode on meanwhile)
    if (round && p.reversed == startRev_) { stats.rounds++; rev_ = !p.reversed; return true; } return false;
  }
};
}  // namespace ride
}  // namespace geo
