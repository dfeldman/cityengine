// Port of the ride graph's types and queries: src/city/graph.ts (Edge/Node/exits/resolve/available/departureBearing/lengthOf),
// src/city/geo.ts (distance/bearing/angleDiff) and src/city/ridegraph.ts (rideExits, trunkName, againstFreeway, mapEdgeAt, project, locate).
// Namespace geo::ride (names as in the TS). Maps keep insertion order (vector + index) as JS Maps do.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <functional>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <memory>
#include <unordered_set>
#include <vector>
#include "tune.hpp"
#include "../word.hpp"
#include "../traffic/side.hpp"
#include "jsnum.hpp"
#include "projection.hpp"

namespace geo {
namespace ride {

using Id = int64_t;  // JS numbers holding integers (OSM ids stay under 2^53)
constexpr double DEG = JS_PI / 180;  // ridegraph.ts:2537

// geo.ts:55
inline double bearing(Point a, Point b) { return std::atan2(b.x - a.x, b.z - a.z); }
// geo.ts:60 wrapped into (−π, π]
inline double angleDiff(double from, double to) {
  double d = std::fmod(to - from, 2 * JS_PI);
  if (d > JS_PI) d -= 2 * JS_PI;
  if (d <= -JS_PI) d += 2 * JS_PI;
  return d;
}
// geo.ts:67
inline double distance(Point a, Point b) { return jsHypot({b.x - a.x, b.z - a.z}); }

enum class Turn { Left, Straight, Right };
inline const char* turnName(Turn t) { return t == Turn::Left ? "left" : t == Turn::Straight ? "straight" : "right"; }

struct OverEntry { double id = 0; bool reversed = false; double length = 0; };

// graph.ts Edge (the fields the ride code reads). NaN / empty / false = absent.
struct RideEdge {
  Id id = 0, a = 0, b = 0;
  std::vector<Point> points;
  double length = 0;
  Word surface, name, kind, service;  // empty = absent
  double width = NAN, walk = NAN;
  bool foot = false, oneway = false, onewayBack = false, tunnel = false, bore = false, raised = false, bridge = false, trail = false,
       crossing = false, passage = false, noBike = false, slip = false, authored = false, ridden = false, park = false, onModel = false;  // park, onModel: the map graph only (package.ts), never set by ridebin
  std::optional<double> lane;
  std::optional<double> layer;
  std::vector<double> ease;  // [reachA, shiftA, reachB, shiftB], empty = none
  bool hasHeights = false;
  std::vector<double> heights;
  std::vector<OverEntry> over;
};

struct Node { Id id = 0; Point at; std::vector<Id> edges; };

struct RideColumns {
  std::vector<float> px, pz;
  std::vector<uint32_t> pOff, oOff;
  std::vector<double> oId, ids;
  mutable std::shared_ptr<void> grid;   // route.hpp nearestOnGraph: its search grid, gone with the columns (never a static map by their address)
};

// edgeList / nodeList are deques: the map graph GROWS as tiles stream in (game.ts:866 addEdges) and the sims hold edge pointers, which a deque's
// push_back keeps valid (a pruned edge is a tombstone: out of edgeIdx, `id` 0, its arrays freed; see game/map_graph.hpp)
struct RideGraph {
  double side = 1;   // +1 traffic keeps right, -1 left (traffic/side.hpp; set by who loads the graph, from the profile)
  std::deque<RideEdge> edgeList;
  IdMap edgeIdx;
  std::deque<Node> nodeList;
  IdMap nodeIdx;
  RideColumns columns;
  // the streamed map graph: pruned slots are taken again by later edges / nodes (so a ride of hours does not pile up tombstones); `refilled` lists the edge
  // slots taken again since the crowd last looked (crowd.hpp roads()); `version` moves on every add / prune (deliveries.hpp ensure())
  std::vector<size_t> freeEdges, freeNodes;
  mutable std::vector<size_t> refilled;
  size_t version = 0;
  std::shared_ptr<const RideGraph> before;   // the junctions whose stair streets were closed to bikes (stairs.hpp), with their edges, as the map has them: the street signs' (asMapped)
  const RideEdge* findEdge(Id id) const { auto it = edgeIdx.find(id); return it == edgeIdx.end() ? nullptr : &edgeList[it->second]; }
  const RideEdge& edge(Id id) const { const auto it = edgeIdx.find(id); if (it == edgeIdx.end()) throw std::out_of_range("RideGraph::edge"); return edgeList[it->second]; }  // edges.get(id)!
  const Node* findNode(Id id) const { auto it = nodeIdx.find(id); return it == nodeIdx.end() ? nullptr : &nodeList[it->second]; }
};

// graph.ts:136
struct Exit { Id edgeId = 0, to = 0; Turn turn = Turn::Straight; double angle = 0; };

// graph.ts:117 The direction an edge leaves `nodeId` in — the bearing of its first few metres.
inline double departureBearing(const RideGraph& g, Id edgeId, Id nodeId) {
  const RideEdge& e = g.edge(edgeId);
  const size_t n = e.points.size();
  const bool fwd = e.a == nodeId;
  auto P = [&](size_t k) { return fwd ? e.points[k] : e.points[n - 1 - k]; };
  size_t i = 1;
  while (i < n - 1 && distance(P(0), P(i)) < 8) i++;
  return bearing(P(0), P(i));
}
// graph.ts:129
inline double arrivalBearing(const RideGraph& g, Id edgeId, Id nodeId) { return departureBearing(g, edgeId, nodeId) + JS_PI; }

// graph.ts:155 Everything the rider may do at this junction, straightest first.
inline std::vector<Exit> exits(const RideGraph& g, Id nodeId, std::optional<Id> arrivedOn) {
  const Node* node = g.findNode(nodeId);
  if (!node) return {};
  const double heading = !arrivedOn ? 0 : arrivalBearing(g, *arrivedOn, nodeId);
  std::vector<Exit> out;
  for (Id edgeId : node->edges) {
    if (arrivedOn && edgeId == *arrivedOn) continue;
    const RideEdge& e = g.edge(edgeId);
    const double angle = angleDiff(heading, departureBearing(g, edgeId, nodeId));
    out.push_back({edgeId, e.a == nodeId ? e.b : e.a, std::fabs(angle) < JS_PI / 4 ? Turn::Straight : angle < 0 ? Turn::Left : Turn::Right, angle});
  }
  std::stable_sort(out.begin(), out.end(), [](const Exit& p, const Exit& q) { return std::fabs(p.angle) - std::fabs(q.angle) < 0; });
  return out;
}

// graph.ts:183 Which exit a turn intent picks.
inline const Exit* resolve(const std::vector<Exit>& xs, Turn want) {
  if (xs.empty()) return nullptr;
  std::vector<const Exit*> matching;
  for (const Exit& e : xs) if (e.turn == want) matching.push_back(&e);
  if (!matching.empty()) {
    if (want == Turn::Straight) return matching[0];
    const Exit* best = matching[0];
    for (size_t i = 1; i < matching.size(); i++) {
      const Exit* e = matching[i];
      if (std::fabs(std::fabs(e->angle) - JS_PI / 2) < std::fabs(std::fabs(best->angle) - JS_PI / 2)) best = e;
    }
    return best;
  }
  return &xs[0];
}

// graph.ts:200 bit set of the turns on offer (bit 0 left, 1 straight, 2 right)
inline unsigned available(const std::vector<Exit>& xs) {
  unsigned m = 0;
  for (const Exit& e : xs) m |= 1u << (int)e.turn;
  return m;
}

// graph.ts:205
inline double lengthOf(const std::vector<Point>& pts) {
  double t = 0;
  for (size_t i = 1; i < pts.size(); i++) t += distance(pts[i - 1], pts[i]);
  return t;
}

// ridegraph.ts:2547 trunkName — A street's name without its type, so its carriageways and service lanes fold together.
// JS: `.length` counts UTF-16 units; `\s` / trim know Unicode spaces; toLowerCase is Unicode-aware. Here: ASCII + Latin-1 case folding
// and ASCII/NBSP whitespace (names are only ever compared for equality; Latin-1 covers French/Spanish; other scripts compare as-is).
inline size_t utf16Len(const std::string& s) {
  size_t n = 0;
  for (size_t i = 0; i < s.size();) {
    unsigned char c = (unsigned char)s[i];
    const size_t k = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    n += k == 4 ? 2 : 1;
    i += k;
  }
  return n;
}
inline std::string jsLower(const std::string& s) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    unsigned char c = (unsigned char)s[i];
    if (c >= 'A' && c <= 'Z') o += (char)(c + 32);
    else if (c == 0xC3 && i + 1 < s.size()) {  // U+00C0..U+00DE (not × U+00D7) → +0x20
      unsigned char d = (unsigned char)s[i + 1];
      if (d >= 0x80 && d <= 0x9E && d != 0x97) { o += (char)c; o += (char)(d + 0x20); } else { o += (char)c; o += (char)d; }
      i++;
    } else o += (char)c;
  }
  return o;
}
inline bool jsSpaceAt(const std::string& s, size_t i, size_t& w) {
  unsigned char c = (unsigned char)s[i];
  if (c == ' ' || (c >= 9 && c <= 13)) { w = 1; return true; }
  if (c == 0xC2 && i + 1 < s.size() && (unsigned char)s[i + 1] == 0xA0) { w = 2; return true; }
  return false;
}
inline std::string jsTrim(const std::string& s) {
  size_t b = 0, w;
  while (b < s.size() && jsSpaceAt(s, b, w)) b += w;
  size_t e = s.size();
  while (e > b) {
    if (s[e - 1] == ' ' || ((unsigned char)s[e - 1] >= 9 && (unsigned char)s[e - 1] <= 13)) { e--; continue; }
    if (e - 2 >= b && e >= 2 && (unsigned char)s[e - 2] == 0xC2 && (unsigned char)s[e - 1] == 0xA0) { e -= 2; continue; }
    break;
  }
  return s.substr(b, e - b);
}
inline std::optional<std::string> trunkName(const std::string& name) {
  if (name.empty()) return std::nullopt;
  static const char* TYPES[] = {"street", "st", "boulevard", "blvd", "avenue", "ave", "drive", "dr", "way", "place", "pl", "road", "rd",
                                "lane", "ln", "terrace", "court", "ct", "alley", "plaza", "promenade", "embarcadero"};
  // /\s+(street|st|…)$/i : strip a trailing type word that follows at least one space
  std::string base = name;
  size_t e = name.size();
  size_t ws = e;  // start of the last word
  while (ws > 0 && !((unsigned char)name[ws - 1] == ' ' || ((unsigned char)name[ws - 1] >= 9 && (unsigned char)name[ws - 1] <= 13) ||
                     (ws >= 2 && (unsigned char)name[ws - 2] == 0xC2 && (unsigned char)name[ws - 1] == 0xA0))) ws--;
  if (ws > 0 && ws < e) {
    const std::string last = jsLower(name.substr(ws));
    for (const char* t : TYPES) if (last == t) {
      size_t cut = ws;
      size_t w;
      for (;;) {  // all the whitespace before it
        if (cut >= 1 && (name[cut - 1] == ' ' || ((unsigned char)name[cut - 1] >= 9 && (unsigned char)name[cut - 1] <= 13))) { cut--; continue; }
        if (cut >= 2 && (unsigned char)name[cut - 2] == 0xC2 && (unsigned char)name[cut - 1] == 0xA0) { cut -= 2; continue; }
        break;
      }
      (void)w;
      base = name.substr(0, cut);
      break;
    }
  }
  const std::string low = jsLower(jsTrim(base));
  return utf16Len(low) >= 3 ? low : jsLower(name);
}
using Trunk = std::optional<std::string>;

// ridegraph.ts:251 Would a rider entering `e` from junction `from` be going the wrong way up a one-way FREEWAY?
inline bool againstFreeway(const RideEdge& e, Id from) {
  if (!e.oneway || !(e.kind == "motorway" || e.kind == "motorway_link")) return false;
  return e.onewayBack ? e.a == from : e.b == from;
}

TUNE(bool, NO_MOTORWAY, true);   // port only: routes, tours, deliveries and the hands-off rider keep off motorways (false: as the TypeScript)
/** a street no bicycle may use: motorways, their slip roads and the ring road's (`slip`, set by markSlips when the ride graph is read). Whoever steers onto one himself may ride it (CHECKLIST.md) */
inline bool carsOnly(const RideEdge& e) { return e.slip || e.kind == "motorway" || e.kind == "motorway_link"; }
TUNE(double, TURN_LANE, 80);     // m: a shorter trunk_link without a name is a turning lane at a crossing (19th Avenue), unless it joins a slip road
/** trunk in OSM is a street with a name (Van Ness, Lombard, boulevard de la Defense) or, without one or with one like "Voie AD/15", the ring road and its slips */
inline void markSlips(RideGraph& g) {
  const auto plain = [](const RideEdge& e) { return !e.foot && !e.trail && (e.kind == "trunk" || e.kind == "trunk_link") && (e.name.empty() || e.name.rfind("Boulevard P\xc3\xa9riph\xc3\xa9rique", 0) == 0 || (e.name.rfind("Voie ", 0) == 0 && e.name.find('/') != std::string::npos)); };
  std::unordered_set<Id> at; const auto mark = [&](RideEdge& e) { e.slip = true; at.insert(e.a); at.insert(e.b); };
  for (RideEdge& e : g.edgeList) if (plain(e) && (e.length > TURN_LANE || !e.name.empty())) mark(e); else if (e.kind == "motorway" || e.kind == "motorway_link") at.insert(e.a), at.insert(e.b);
  for (bool more = true; more;) { more = false; for (RideEdge& e : g.edgeList) if (!e.slip && plain(e) && (at.count(e.a) || at.count(e.b))) mark(e), more = true; }
}

constexpr double STUB = 40;   // m: a nameless way shorter than this that ends in nothing is no exit of a busy junction
/** (port) nameless, short, and nothing goes on from it (followed through the nodes where one way only continues) */
inline bool STUBS_ONLY = true;   // (false: every short nameless way is left out, as before; tests/nameless_test.cpp counts the difference)
inline bool stubToNowhere(const RideGraph& g, const Exit& x) {
  const RideEdge* e = &g.edge(x.edgeId); if (!e->name.empty()) return false;
  Id node = x.to; double length = e->length;
  while (length < STUB) {
    const Node* n = g.findNode(node); const RideEdge* next = nullptr; int on = 0;
    if (n) for (Id id : n->edges) if (id != e->id) if (const RideEdge* f = g.findEdge(id)) { next = f; on++; }
    if (on == 0) return true;
    if (on > 1 || !next->name.empty()) return false;
    e = next; length += e->length; node = e->a == node ? e->b : e->a;
  }
  return false;
}
// ridegraph.ts:2553 What the rider may do at a ride-graph node.
inline std::vector<Exit> rideExits(const RideGraph& g, Id nodeId, std::optional<Id> arrivedOn) {
  const std::vector<Exit> every = exits(g, nodeId, arrivedOn);
  std::vector<Exit> legal;
  for (const Exit& x : every) if (!againstFreeway(g.edge(x.edgeId), nodeId)) legal.push_back(x);
  if (NO_MOTORWAY) {   // off a motorway whenever there is a way; onto one never: where nothing else goes on, the street ends for him and he turns round
    const RideEdge* from = arrivedOn ? g.findEdge(*arrivedOn) : nullptr; std::vector<Exit> open; for (const Exit& x : legal) if (!carsOnly(g.edge(x.edgeId))) open.push_back(x);
    if (!open.empty()) legal = open; else if (!from || !carsOnly(*from)) return {};
  }
  const std::vector<Exit>& all = !legal.empty() ? legal : every;
  std::vector<Exit> keep;
  for (const Exit& x : all) if (std::fabs(x.angle) <= 150 * DEG) keep.push_back(x);
  if (keep.empty() && !all.empty()) keep = {all[0]};
  const Trunk onTrunk = !arrivedOn ? Trunk() : (g.findEdge(*arrivedOn) ? trunkName(g.findEdge(*arrivedOn)->name) : Trunk());
  std::vector<Exit> pref = keep;
  std::stable_sort(pref.begin(), pref.end(), [&](const Exit& p, const Exit& q) {
    const RideEdge& ep = g.edge(p.edgeId);
    const RideEdge& eq = g.edge(q.edgeId);
    if (onTrunk) {
      const bool sp = trunkName(ep.name) == onTrunk, sq = trunkName(eq.name) == onTrunk;
      if (sp != sq) return sp;  // -1 when sp
    }
    if (ep.name.empty() != eq.name.empty()) return !ep.name.empty();
    return eq.length - ep.length < 0;
  });
  std::vector<Exit> real;
  for (const Exit& x : pref) { const RideEdge& e = g.edge(x.edgeId); if (!e.name.empty() || e.length >= 40) real.push_back(x); }
  std::vector<Exit> there; if (real.size() >= 3) for (const Exit& x : pref) if (STUBS_ONLY ? !stubToNowhere(g, x) : (!g.edge(x.edgeId).name.empty() || g.edge(x.edgeId).length >= STUB)) there.push_back(x);   // (port) only a stub to nowhere is left out, not every short nameless way
  const std::vector<Exit>& offered = real.size() >= 3 ? there : pref;
  std::vector<Exit> chosen;
  for (const Exit& x : offered) {
    const RideEdge& e = g.edge(x.edgeId);
    const double b = departureBearing(g, x.edgeId, nodeId);
    const Trunk base = trunkName(e.name);
    const bool lane = e.kind == "service" || e.kind == "alley";
    bool dup = false;
    for (const Exit& c : chosen) {
      const RideEdge& ce = g.edge(c.edgeId);
      const double d = std::fabs(angleDiff(departureBearing(g, c.edgeId, nodeId), b));
      if (d < 20 * DEG) { dup = true; break; }
      if (base && trunkName(ce.name) == base) {
        if (d < 50 * DEG) { dup = true; break; }
        if (d < 100 * DEG && jsMin(e.length, ce.length) < 30 && !e.authored && !ce.authored) { dup = true; break; }
      }
      if ((lane || ce.kind == "service" || ce.kind == "alley") && d < 35 * DEG && (!ce.name.empty() || !e.name.empty())) { dup = true; break; }
    }
    if (dup) continue;
    chosen.push_back(x);
  }
  std::stable_sort(chosen.begin(), chosen.end(), [](const Exit& p, const Exit& q) { return std::fabs(p.angle) - std::fabs(q.angle) < 0; });
  const RideEdge* arrived = !arrivedOn ? nullptr : g.findEdge(*arrivedOn);
  const Trunk trunk = arrived ? trunkName(arrived->name) : Trunk();
  if (trunk) {
    auto out30 = [&](Id edgeId) {
      const RideEdge& e = g.edge(edgeId);
      const size_t n = e.points.size();
      const bool fwd = e.a == nodeId;
      auto P = [&](size_t k) { return fwd ? e.points[k] : e.points[n - 1 - k]; };
      size_t i = 1;
      double run = 0;
      while (i < n - 1 && (run += jsHypot({P(i).x - P(i - 1).x, P(i).z - P(i - 1).z})) < 30) i++;
      return bearing(P(0), P(i));
    };
    const double heading = out30(*arrivedOn) + JS_PI;
    auto far = [&](Id edgeId) { return std::fabs(angleDiff(heading, out30(edgeId))); };
    std::vector<size_t> same;
    for (size_t k = 0; k < chosen.size(); k++)
      if (trunkName(g.edge(chosen[k].edgeId).name) == trunk && far(chosen[k].edgeId) < 70 * DEG) same.push_back(k);
    if (same.size() == 1 && chosen[same[0]].turn != Turn::Straight) {
      const size_t on = same[0];
      for (size_t k = 0; k < chosen.size(); k++)
        if (k != on && chosen[k].turn == Turn::Straight) chosen[k].turn = chosen[k].angle < 0 ? Turn::Left : Turn::Right;
      chosen[on].turn = Turn::Straight;
      chosen[on].angle = angleDiff(heading, out30(chosen[on].edgeId));
      Exit e = chosen[on];
      chosen.erase(chosen.begin() + on);
      chosen.insert(chosen.begin(), e);
    }
  }
  return chosen;
}

// ridegraph.ts:2646 The map edge under a point `s` metres along a ride edge.
inline double mapEdgeAt(const RideEdge& e, double s) {
  if (e.over.empty()) return (double)e.id;
  double total = 0;
  for (const OverEntry& o : e.over) total += o.length;
  double target = (jsMax(0, jsMin(e.length, s)) / jsMax(1e-9, e.length)) * total;
  for (const OverEntry& o : e.over) {
    if (target <= o.length) return o.id;
    target -= o.length;
  }
  return e.over.back().id;
}

// ridegraph.ts:907 Nearest point on a polyline: distance to it, and how far along the polyline it is.
struct Projected { double d = INFINITY, s = 0, t = 0; };
inline Projected project(const std::vector<Point>& points, Point p) {
  Projected best;
  double acc = 0;
  const double total = lengthOf(points);
  for (size_t i = 1; i < points.size(); i++) {
    const Point a = points[i - 1], b = points[i];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double len2 = dx * dx + dz * dz;
    const double len = std::sqrt(len2);
    const double u = len2 == 0 ? 0 : jsMax(0, jsMin(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / len2));
    const double d = jsHypot({p.x - (a.x + dx * u), p.z - (a.z + dz * u)});
    if (d < best.d) best = {d, acc + u * len, 0};
    acc += len;
  }
  best.t = total == 0 ? 0 : best.s / total;
  return best;
}

// ridegraph.ts:2677 pointAt (a point `s` metres along a polyline)
inline Point pointAt(const std::vector<Point>& points, double s) {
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

struct Located { Id edgeId = 0; double s = 0; bool reversed = false; };
// ridegraph.ts:2664 Where a place named by a MAP edge id is on the ride graph (`mapPoints`: the map graph's edge shape, null if absent).
inline std::optional<Located> locate(const RideGraph& ride, const std::function<const std::vector<Point>*(Id)>& mapPoints, Id mapEdgeId, double s) {
  const std::vector<Point>* me = mapPoints(mapEdgeId);
  if (!me) return std::nullopt;
  const RideEdge* host = nullptr;
  const OverEntry* entry = nullptr;
  for (const RideEdge& e : ride.edgeList) {
    for (const OverEntry& o : e.over) if (o.id == (double)mapEdgeId) { host = &e; entry = &o; break; }
    if (host) break;
  }
  if (!host || !entry) return std::nullopt;
  const Point p = pointAt(*me, s);
  return Located{host->id, project(host->points, p).s, entry->reversed};
}
/** the same by the lengths of the map edges a ride edge was joined from, without the map graph (index.json `start` names a MAP edge) */
inline std::optional<Located> locateAlong(const RideGraph& ride, Id mapEdgeId, double s) {
  for (const RideEdge& e : ride.edgeList) {
    double before = 0;
    for (const OverEntry& o : e.over) { if (o.id == (double)mapEdgeId) return Located{e.id, std::clamp(before + (o.reversed ? o.length - s : s), 0.0, e.length), o.reversed}; before += o.length; }
  }
  return std::nullopt;
}

}  // namespace ride
}  // namespace geo
