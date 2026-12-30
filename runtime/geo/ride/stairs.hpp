// Streets of the ride graph that are stairs on the map: the bake joined a public stair (kind "steps") to the street beside it and called it all by the street's name and width, so the bike
// was sent down stairs and under the wall at their top. Listed by tests/free_rider_test.cpp `stairs <city>` (1.5 m of stairs and more); make the list anew after a bake (an id whose middle is elsewhere is left alone).
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include "graph.hpp"
#include "../places/stairs.hpp"
#include "../projection.hpp"

namespace geo::ride {
struct StairStreet { Id id; double x, z; };
/** the city's own list (places/stairs.hpp) in local metres */
inline std::vector<StairStreet> stairStreets(const places::Stairs& list, const Projection& proj) {
  std::vector<StairStreet> out;
  for (const auto& s : list.streets) { const Point p = proj.toLocal(s.at); out.push_back({(Id)s.id, p.x, p.z}); }
  return out;
}
/** no junction leads into them any more; returns how many */
inline int closeStairs(RideGraph& g, std::vector<StairStreet> all, const std::vector<StairStreet>& more = {}) {   // more: footbridges left out (foot_low.hpp goneRides)
  all.insert(all.end(), more.begin(), more.end());
  auto old = std::make_shared<RideGraph>(); const auto keep = [&](Id q) { const Node* w = g.findNode(q); if (!w || old->nodeIdx.count(q)) return; old->nodeIdx[q] = old->nodeList.size(); old->nodeList.push_back(*w); for (Id k : w->edges) if (const RideEdge* e = g.findEdge(k); e && !old->edgeIdx.count(k)) { old->edgeIdx[k] = old->edgeList.size(); old->edgeList.push_back(*e); } };
  const auto same = [&](const StairStreet& s) -> RideEdge* { auto it = g.edgeIdx.find(s.id); if (it == g.edgeIdx.end()) return nullptr; RideEdge& e = g.edgeList[it->second]; if (e.points.empty()) return nullptr; const Point m = e.points[e.points.size() / 2]; return std::hypot(m.x - s.x, m.z - s.z) > 3 ? nullptr : &e; };
  for (const StairStreet& s : all) if (const RideEdge* e = same(s)) { keep(e->a); keep(e->b); }
  int n = 0; for (const StairStreet& s : all) {
    RideEdge* at = same(s); if (!at) continue; RideEdge& e = *at;
    e.noBike = true; e.kind = "steps"; n++; for (Id q : {e.a, e.b}) { auto w = g.nodeIdx.find(q); if (w == g.nodeIdx.end()) continue; auto& v = g.nodeList[w->second].edges; if (v.size() > 1) v.erase(std::remove(v.begin(), v.end(), s.id), v.end()); } }
  if (n) g.before = old; return n;
}
/** the graph to ask about a junction's street signs: a corner where stairs meet a street is a corner, with its plates */
inline const RideGraph& asMapped(const RideGraph& g, Id node) { return g.before && g.before->nodeIdx.count(node) ? *g.before : g; }
}  // namespace geo::ride
