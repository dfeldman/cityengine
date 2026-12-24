// Streets of the ride graph that are stairs on the map: the bake joined a public stair (kind "steps") to the street beside it and called it all by the street's name and width, so the bike
// was sent down stairs and under the wall at their top. Listed by tests/free_rider_test.cpp `stairs <city>` (1.5 m of stairs and more); make the list anew after a bake (an id whose middle is elsewhere is left alone).
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include "graph.hpp"

namespace geo::ride {
struct StairStreet { Id id; double x, z; };
inline const std::vector<StairStreet>& stairStreets(const std::string& city) {
  static const std::vector<StairStreet> sf = {{1002965, -5981, 6996}, {1002969, -6539, 6442}, {1003241, -372, 1210}, {1003244, -613, 1055}, {1004086, -3552, -1118}, {1005046, 1496, -4080}, {1005051, 1201, -3972}, {1005172, -1731, -3821}, {1005177, -1614, -3749}, {1005183, -1708, -3906}, {1005190, -1531, -3805}, {1005675, -6747, 7193}, {1005755, -7172, 7451}, {1005770, -6102, 6011}, {1009046, -251, 696}, {1020005, -2714, -4091}};
  static const std::vector<StairStreet> paris = {{1014427, 742, 3381}, {1014908, 6049, 2621}, {1015183, 701, 3168}, {1015211, 883, 2991}, {1015533, -5729, 3055}, {1015781, 4978, 2167}, {1016796, 4756, 817}, {1017523, -8692, 254}, {1017531, -8424, 328}, {1018224, -3832, -709}, {1020836, -5087, -3771}, {1021047, -7414, -3564}, {1021066, -8359, -3797}, {1028758, 6026, 2719}, {1029747, 1698, 2452} /* the way between the platforms of the Gare du Nord: a tour rode on the tracks (F4) */, {1038563, -7814, 1827}, {1039653, 4391, 113}, {1053483, -8113, -1973}, {1062983, -9298, -4429}, {1062984, -9239, -4393}, {1066721, -6296, -5102}, {1066748, -6089, -4816}};
  static const std::vector<StairStreet> none; return city == "san-francisco" ? sf : city == "paris-centre" ? paris : none;
}
/** no junction leads into them any more; returns how many */
inline int closeStairs(RideGraph& g, const std::string& city, const std::vector<StairStreet>& more = {}) {   // more: footbridges left out (foot_low.hpp goneRides)
  std::vector<StairStreet> all = stairStreets(city); all.insert(all.end(), more.begin(), more.end());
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
