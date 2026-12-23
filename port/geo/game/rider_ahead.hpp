#pragma once
// rider_ahead.hpp — where the rider goes next, for the traffic (sim/rider_favour.hpp): the points of his way and the junctions on it, from a copy of the Navigator sent on along the route
#include "../ride/frame.hpp"
#include "../sim/traffic.hpp"
namespace geo {
namespace game {
constexpr double AHEAD_EVERY = 0.25, AHEAD_STEP = 3;   // s, m
inline void lookOn(const ride::Navigator& nav, bool route, const ride::RideGraph& map, double speed, sim::RiderAhead& out) {
  out.clear(); ride::Navigator p = nav; Point at = p.at(); out.path.push_back(at); ride::Id on = (ride::Id)p.mapEdgeId();
  const double far = std::clamp(speed * sim::GW_SOON, +sim::GW_LEAST, +sim::GW_FAR);
  for (double d = AHEAD_STEP; d <= far; d += AHEAD_STEP) {
    const auto over = p.advance(AHEAD_STEP, std::max(2.0, speed)); if (!over.empty() && route) { const auto j = p.next(); if (const auto w = p.routeAt ? p.routeAt(j.nodeId) : std::nullopt) p.requestEdge(*w); }
    const Point q = p.at(); const ride::Id e = (ride::Id)p.mapEdgeId();
    if (e != on) if (const ride::RideEdge *a = map.findEdge(on), *b = map.findEdge(e); a && b) {
      const bool sa = a->a == b->a || a->a == b->b, sb = a->b == b->a || a->b == b->b; ride::Id n = sb ? a->b : a->a;
      if (sa == sb) { const Point pa = a->points.front(), pb = a->points.back(); n = std::hypot(pa.x - q.x, pa.z - q.z) < std::hypot(pb.x - q.x, pb.z - q.z) ? a->a : a->b; }
      out.lights.push_back({n, std::atan2(q.x - at.x, q.z - at.z), d}); if (out.path.size() > 1) { const Point u = out.path[out.path.size() - 2]; out.lights.back().bearing = std::atan2(at.x - u.x, at.z - u.z); }
    }
    on = e; if (std::hypot(q.x - at.x, q.z - at.z) > 0.5) { out.path.push_back(q); at = q; }
  }
}
}  // namespace game
}  // namespace geo
