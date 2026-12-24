// Port of src/sim/route.ts — the GPS: nearest point on the ride graph (grid path, the one a decoded graph takes) and planRoute (Dijkstra
// from the rider, never the wrong way up a freeway). The binary heap is ported verbatim: tie order decides which equal-cost route wins.
#pragma once
#include <unordered_set>
#include "graph.hpp"
#include "ridebin.hpp"
#include "navigate.hpp"

namespace geo {
namespace ride {

constexpr double TURN_ROUND_COST = 250;  // route.ts:44
constexpr double TWIN_LOOP = 150;        // :46
constexpr double TOUR_TUNNEL_COST = 8;   // :213

struct OnGraph { Id edgeId = 0; double s = 0; Point at; double d = 0; };

struct Route {
  OnGraph target;
  bool turnRound = false;
  std::unordered_map<Id, Id> leave;
  std::vector<Id> nodes;
  std::vector<Point> line;
  double length = 0;
};

// route.ts:48 (its own pointAlong: no clamp at s <= 0)
inline Point routePointAlong(const std::vector<Point>& points, double s) {
  double run = 0;
  for (size_t i = 1; i < points.size(); i++) {
    const Point a = points[i - 1], b = points[i];
    const double l = jsHypot({b.x - a.x, b.z - a.z});
    if (run + l >= s) {
      const double t = l > 0 ? (s - run) / l : 0;
      return {a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t};
    }
    run += l;
  }
  return points.back();
}

using SkipFn = std::function<bool(const RideEdge&)>;

// route.ts:68 nearestOnGraph (the RideColumns path; a graph with columns is what decodeRide returns)
inline std::optional<OnGraph> nearestOnGraph(const RideGraph& g, Point p, const SkipFn& skip = nullptr) {
  const RideColumns& c = g.columns;
  static std::map<const RideColumns*, RideGrid> gridCache;  // GRIDS WeakMap (route.ts → ridebin.ts rideGrid)
  auto gi = gridCache.find(&c);
  if (gi == gridCache.end()) gi = gridCache.emplace(&c, rideGrid(c)).first;
  const RideGrid& G = gi->second;
  const double C = RIDE_GRID;
  const long cx = (long)std::floor((p.x - G.x0) / C), cz = (long)std::floor((p.z - G.z0) / C);
  long bp = -1; double bd = INFINITY, bt = 0;
  std::unordered_set<size_t> seen;
  std::unordered_map<size_t, bool> skipped;
  const long maxR = std::max(G.nx, G.nz) + std::labs(cx) + std::labs(cz);
  for (long r = 0; r <= maxR; r++) {
    if (bp >= 0 && (r - 1) * C > bd) break;
    for (long gx = cx - r; gx <= cx + r; gx++) for (long gz = cz - r; gz <= cz + r; gz++) {
      if (std::max(std::labs(gx - cx), std::labs(gz - cz)) != r || gx < 0 || gz < 0 || gx >= G.nx || gz >= G.nz) continue;
      const long cell = gz * G.nx + gx;
      for (uint32_t k = G.start[cell]; k < G.start[cell + 1]; k++) {
        const size_t i = G.seg[k];
        if (seen.count(i)) continue;
        seen.insert(i);
        if (skip) {
          const size_t ei = edgeOfPoint(c, i);
          auto it = skipped.find(ei);
          bool no;
          if (it == skipped.end()) { const RideEdge* e = g.findEdge((Id)c.ids[ei]); no = !e || skip(*e); skipped[ei] = no; } else no = it->second;
          if (no) continue;
        }
        const double ax = c.px[i - 1], az = c.pz[i - 1], dx = (double)c.px[i] - ax, dz = (double)c.pz[i] - az;
        const double hl0 = jsHypot({dx, dz}), len = hl0 == 0 ? 1e-6 : hl0;
        const double t = jsMax(0, jsMin(1, ((p.x - ax) * dx + (p.z - az) * dz) / (len * len)));
        const double d = jsHypot({ax + dx * t - p.x, az + dz * t - p.z});
        if (d < bd || (d == bd && (long)i < bp)) { bd = d; bp = (long)i; bt = t; }
      }
    }
  }
  if (bp < 0) return std::nullopt;
  const size_t ei = edgeOfPoint(c, (size_t)bp);
  double run = 0;
  for (size_t i = c.pOff[ei] + 1; i < (size_t)bp; i++) { const double l = jsHypot({(double)c.px[i] - c.px[i - 1], (double)c.pz[i] - c.pz[i - 1]}); run += l == 0 ? 1e-6 : l; }
  const double ax = c.px[bp - 1], az = c.pz[bp - 1], dx = (double)c.px[bp] - ax, dz = (double)c.pz[bp] - az;
  const double hl = jsHypot({dx, dz});
  return OnGraph{(Id)c.ids[ei], run + (hl == 0 ? 1e-6 : hl) * bt, {ax + dx * bt, az + dz * bt}, bd};
}

// route.ts:113 binary min-heap of [priority, node]
class Heap {
 public:
  size_t size() const { return a.size(); }
  void push(std::pair<double, Id> v) {
    a.push_back(v);
    size_t i = a.size() - 1;
    while (i > 0) {
      const size_t p = (i - 1) >> 1;
      if (a[p].first <= a[i].first) break;
      std::swap(a[p], a[i]);
      i = p;
    }
  }
  std::pair<double, Id> pop() {
    const auto top = a[0];
    const auto last = a.back(); a.pop_back();
    if (!a.empty()) {
      a[0] = last;
      size_t i = 0;
      for (;;) {
        const size_t l = 2 * i + 1, r = l + 1;
        size_t m = i;
        if (l < a.size() && a[l].first < a[m].first) m = l;
        if (r < a.size() && a[r].first < a[m].first) m = r;
        if (m == i) break;
        std::swap(a[m], a[i]);
        i = m;
      }
    }
    return top;
  }
 private:
  std::vector<std::pair<double, Id>> a;
};

// route.ts:215 tunnels: a tour keeps out of them
inline bool isTunnel(const RideEdge& e) {
  if (e.tunnel || e.bore) return true;
  // /^(Tunnel|Souterrain)\b/
  for (const char* w : {"Tunnel", "Souterrain"}) {
    const size_t n = std::strlen(w);
    if (e.name.compare(0, n, w) == 0 && (e.name.size() == n || !(std::isalnum((unsigned char)e.name[n]) || e.name[n] == '_' || (unsigned char)e.name[n] >= 0x80))) return true;
  }
  return false;
}
TUNE(double, MOTORWAY_COST, 1000);   // for someone who stands on one: to its next way off
TUNE(double, CLOSED_COST, 20);       // a way closed to bicycles (steps, platforms): only out of one, or where nothing else leads on
inline double bikeEdgeCost(const RideEdge& e) { return NO_MOTORWAY && carsOnly(e) ? MOTORWAY_COST : e.noBike ? CLOSED_COST : 1; }
inline bool bikeSkips(const RideEdge& e) { return e.noBike || (NO_MOTORWAY && carsOnly(e)); }   // no destination on one either
inline double tourEdgeCost(const RideEdge& e) { return NO_MOTORWAY && carsOnly(e) ? MOTORWAY_COST : e.noBike ? CLOSED_COST : isTunnel(e) ? TOUR_TUNNEL_COST : 1; }
inline bool tourSkips(const RideEdge& e) { return isTunnel(e) || bikeSkips(e); }
using CostFn = std::function<double(const RideEdge&)>;
TUNE(double, AGAINST_BIG, 3);      // a guided ride against a one-way street: worth this many times its length round about, on a street with much traffic
TUNE(double, AGAINST_SMALL, 1.7);   // and on a small one (in Paris most are open to bicycles both ways)
inline double againstCost(const RideEdge& e, Id from) {   // from: the end it is entered by
  if (!e.oneway || e.foot || (e.onewayBack ? e.b : e.a) == from) return 1;
  for (const char* k : {"primary", "secondary", "tertiary", "trunk"}) if (e.kind.compare(0, std::strlen(k), k) == 0) return AGAINST_BIG;
  return AGAINST_SMALL;
}

// route.ts:226 planRoute
// the graph's adjacency, by node: built once per graph (the same per-edge order as the TS loop, so the heap sees the same ties). The TS rebuilds it on every
// planRoute call; on paris-centre (59,750 edges) that was 12-40 ms per GPS replan, once a second.
struct Adjacency {   // (port) one flat list: a node's edges are ids[from[k] .. from[k + 1]]
  struct Run { const Id *b = nullptr, *e = nullptr; const Id* begin() const { return b; } const Id* end() const { return e; } };
  std::vector<Id> nodes, ids; std::vector<uint32_t> from;
  Run of(Id n) const { const auto it = std::lower_bound(nodes.begin(), nodes.end(), n); if (it == nodes.end() || *it != n) return {}; const size_t k = (size_t)(it - nodes.begin()); return {ids.data() + from[k], ids.data() + from[k + 1]}; }
};
inline const Adjacency& adjacencyOf(const RideGraph& g) {
  struct AdjKey { const RideGraph* data; size_t n; bool operator<(const AdjKey& o) const { return data != o.data ? data < o.data : n < o.n; } };
  static std::map<AdjKey, Adjacency> adjCache;
  auto ac = adjCache.find({&g, g.edgeList.size()});
  if (ac == adjCache.end()) {
    std::vector<std::pair<Id, Id>> all; all.reserve(g.edgeList.size() * 2); for (const RideEdge& e : g.edgeList) for (Id n : {e.a, e.b}) all.push_back({n, e.id});
    std::stable_sort(all.begin(), all.end(), [](const auto& p, const auto& q) { return p.first < q.first; });
    Adjacency A; A.ids.reserve(all.size()); for (const auto& p : all) { if (A.nodes.empty() || A.nodes.back() != p.first) { A.nodes.push_back(p.first); A.from.push_back((uint32_t)A.ids.size()); } A.ids.push_back(p.second); } A.from.push_back((uint32_t)A.ids.size()); A.nodes.shrink_to_fit(); A.from.shrink_to_fit();
    ac = adjCache.emplace(AdjKey{&g, g.edgeList.size()}, std::move(A)).first;
  }
  return ac->second;
}
/** build the route caches (adjacency, nearest-point grid) now, on a loader thread, instead of inside the first GPS replan */
inline void warmRoute(const RideGraph& g) {
  adjacencyOf(g);
  if (!g.edgeList.empty() && !g.edgeList[0].points.empty()) nearestOnGraph(g, g.edgeList[0].points[0]);
}

inline std::optional<Route> planRoute(const RideGraph& g, Position from, Point target, std::optional<OnGraph> onGraph, const CostFn& cost = nullptr, bool anyRoad = false, bool oneWays = false) {
  const RideEdge* herep = g.findEdge(from.edgeId);
  if (!herep || !onGraph) return std::nullopt;
  const RideEdge& here = *herep;
  const bool keepOff = NO_MOTORWAY && !anyRoad && !carsOnly(here);   // (where only a motorway leads there is no way: Treasure Island)
  const RideEdge& goal = g.edge(onGraph->edgeId);
  (void)target;
  if (goal.id == here.id) {
    const bool ahead = from.reversed ? onGraph->s <= from.s : onGraph->s >= from.s;
    if (ahead) {
      const double s0 = jsMin(from.s, onGraph->s), s1 = jsMax(from.s, onGraph->s);
      Route r; r.target = *onGraph;
      for (double s = s0; s <= s1; s += 5) r.line.push_back(routePointAlong(here.points, s));
      r.line.push_back(routePointAlong(here.points, s1));
      if (from.reversed) std::reverse(r.line.begin(), r.line.end());
      r.length = std::fabs(onGraph->s - from.s);
      return r;
    }
  }
  const Id aheadNode = from.reversed ? here.a : here.b;
  const Id behindNode = from.reversed ? here.b : here.a;
  const double toAhead = from.reversed ? from.s : here.length - from.s;
  const double toBehind = here.length - toAhead;
  const Adjacency& adj = adjacencyOf(g);
  std::unordered_map<Id, double> dist, surcharge;
  std::unordered_map<Id, std::pair<Id, Id>> via;  // node → (edge, prev)
  std::unordered_map<Id, bool> first;               // true = 'ahead'
  Heap heap;
  auto distOf = [&](Id n) { auto it = dist.find(n); return it == dist.end() ? (double)INFINITY : it->second; };
  auto seed = [&](Id n, double d, bool ahead) {
    if (d < distOf(n)) { dist[n] = d; first[n] = ahead; heap.push({d, n}); }
  };
  seed(aheadNode, toAhead, true);
  seed(behindNode, toBehind + TURN_ROUND_COST, false);
  auto goalCost = [&](Id n) {
    const double c = againstFreeway(goal, n) ? (double)INFINITY : n == goal.a ? onGraph->s : n == goal.b ? goal.length - onGraph->s : (double)INFINITY;
    return goal.id == here.id && n == aheadNode ? c + TURN_ROUND_COST : c;
  };
  std::optional<Id> bestEnd;
  double bestCost = INFINITY;
  while (heap.size()) {
    const auto top = heap.pop();
    const double d = top.first; const Id n = top.second;
    if (d > distOf(n)) continue;
    if (d >= bestCost) break;
    const double gc = goalCost(n);
    if (d + gc < bestCost) { bestCost = d + gc; bestEnd = n; }
    const auto ai = adj.of(n);
    if (ai.b == ai.e) continue;
    for (Id eid : ai) {
      if (eid == here.id) continue;
      const RideEdge& e = g.edge(eid);
      if (againstFreeway(e, n) || (keepOff && carsOnly(e))) continue;
      const Id m = e.a == n ? e.b : e.a;
      const bool twin = n == aheadNode && m == behindNode && e.length < TWIN_LOOP;
      const double extra = cost ? e.length * (cost(e) * (oneWays ? againstCost(e, n) : 1) - 1) : 0;
      const double nd = d + e.length + (twin ? TURN_ROUND_COST : 0) + extra;
      if (nd < distOf(m)) {
        dist[m] = nd;
        if (cost) { auto si = surcharge.find(n); surcharge[m] = (si == surcharge.end() ? 0 : si->second) + extra; }
        via[m] = {eid, n};
        first[m] = first[n];
        heap.push({nd, m});
      }
    }
  }
  if (goal.id == here.id) {
    const double direct = std::fabs(onGraph->s - from.s) + TURN_ROUND_COST;
    if (direct <= bestCost) {
      const double s0 = jsMin(from.s, onGraph->s), s1 = jsMax(from.s, onGraph->s);
      Route r; r.target = *onGraph; r.turnRound = true;
      for (double q = s0; q <= s1; q += 5) r.line.push_back(routePointAlong(here.points, q));
      r.line.push_back(routePointAlong(here.points, s1));
      if (onGraph->s < from.s) std::reverse(r.line.begin(), r.line.end());
      r.length = direct;
      return r;
    }
  }
  if (!bestEnd) return std::nullopt;
  const Id end = *bestEnd;
  Route r; r.target = *onGraph;
  r.nodes.push_back(end);
  for (Id n = end; via.count(n);) {
    const auto v = via[n];
    r.leave[v.second] = v.first;
    r.nodes.insert(r.nodes.begin(), v.second);
    n = v.second;
  }
  r.leave[end] = goal.id;
  const bool startTurn = !first[end];
  auto addEdge = [&](Id eid, Id fromNode, std::optional<double> sEnd) {
    const RideEdge& e = g.edge(eid);
    const bool forward = e.a == fromNode;
    std::vector<Point> pts = e.points;
    if (!forward) std::reverse(pts.begin(), pts.end());
    if (!sEnd) { r.line.insert(r.line.end(), pts.begin(), pts.end()); return; }
    const double lim = forward ? *sEnd : e.length - *sEnd;
    double run = 0;
    r.line.push_back(pts[0]);
    for (size_t i = 1; i < pts.size(); i++) {
      const double l = jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
      if (run + l >= lim) { r.line.push_back(routePointAlong(pts, lim)); return; }
      r.line.push_back(pts[i]);
      run += l;
    }
  };
  {
    const double endS = (startTurn ? !from.reversed : from.reversed) ? 0 : here.length;
    const double stp = endS > from.s ? 5 : -5;
    for (double s = from.s; stp > 0 ? s < endS : s > endS; s += stp) r.line.push_back(routePointAlong(here.points, s));
    r.line.push_back(routePointAlong(here.points, endS));
  }
  for (size_t i = 0; i + 1 < r.nodes.size(); i++) addEdge(r.leave[r.nodes[i]], r.nodes[i], std::nullopt);
  addEdge(goal.id, end, onGraph->s);
  const auto sc = surcharge.find(end);
  r.turnRound = startTurn;
  r.length = bestCost - (sc == surcharge.end() ? 0 : sc->second);
  return r;
}
inline std::optional<Route> planRoute(const RideGraph& g, Position from, Point target, const CostFn& cost = nullptr) {
  return planRoute(g, from, target, nearestOnGraph(g, target), cost);
}

/** where a jump on the map may not set him down: ways on foot, motorways, tunnels, bits of a crossing (nearestOnGraph's skip) */
inline bool landSkip(const RideEdge& e) { return e.foot || e.noBike || e.tunnel || e.bore || e.passage || e.crossing || e.length < 10 || carsOnly(e); }
inline bool landSkipSome(const RideEdge& e) { return e.tunnel || e.bore || e.passage || e.length < 5 || carsOnly(e); }   // far from every street (a park): its paths too
TUNE(double, LAND_STREET, 60);   // metres: a street this near is taken before a path (below 0: whatever is nearest, as before)
inline std::optional<OnGraph> landOn(const RideGraph& g, Point p) {
  const auto far = [&](const std::optional<OnGraph>& o) { const Point q = pointAlong(g.edge(o->edgeId).points, o->s); return std::hypot(q.x - p.x, q.z - p.z); };
  if (LAND_STREET < 0) return nearestOnGraph(g, p); const auto a = nearestOnGraph(g, p, landSkip); if (a && far(a) <= LAND_STREET) return a; const auto b = nearestOnGraph(g, p, landSkipSome); return b && (!a || far(b) < far(a) * 0.6) ? b : a ? a : nearestOnGraph(g, p);
}
}  // namespace ride
}  // namespace geo
