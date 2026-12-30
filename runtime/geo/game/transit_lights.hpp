#pragma once
// transit_lights.hpp — PORT-ONLY: the lights on the way of the tram, cable car or light rail the rider sits in turn green for it, as they do for his bicycle (sim/rider_favour.hpp: the clock is hurried or held, never set)
#include "../ride/route.hpp"
#include "../sim/traffic.hpp"
#include "../sim/trains.hpp"
namespace geo {
namespace game {
TUNE(double, TL_EVERY, 0.5); TUNE(double, TL_STEP, 7); TUNE(double, TL_NEAR, 15); TUNE(double, TL_SPEED, 3);   // s between looks at the track ahead; m along it; a junction this near the track is on it; m/s, counted on at least
struct TransitLights {
  std::vector<sim::LightAhead> lights; double wait = 0; int of = -1; long favoured = 0;
  void clear() { lights.clear(); of = -1; wait = 0; }
  void step(double dt, int train, const sim::Trains& T, const ride::RideGraph& map, sim::Signals& signals, double clock) {
    if (dt <= 0 || train < 0 || (size_t)train >= T.trains.size()) return clear();
    const auto& t = T.trains[(size_t)train]; const auto& rail = T.rails[(size_t)t.rail]; if (rail.kind < 2 || rail.kind > 4 || rail.dead) return clear();
    const double eta0 = std::max(0.0, t.wait), v = std::max(+TL_SPEED, t.v);
    if (of != train || (wait -= dt) <= 0) {
      of = train; wait = TL_EVERY; lights.clear(); const double far = std::clamp(v * sim::GW_SOON, +sim::GW_LEAST, +sim::GW_FAR); auto was = T.ahead(train, 0).value_or(sim::Trains::along(rail.points, t.s));
      for (double d = TL_STEP; d <= far; d += TL_STEP) {
        const auto on_ = T.ahead(train, d); if (!on_) break; const auto q = *on_;   // (on over the joins)
        const double bearing = std::atan2(q.x - was.x, q.z - was.z); was = q;
        const auto on = ride::nearestOnGraph(map, {q.x, q.z}); if (!on || on->d > TL_NEAR) continue; const ride::RideEdge* e = map.findEdge(on->edgeId); if (!e || e->points.empty()) continue;
        for (int k = 0; k < 2; k++) { const Point p = k ? e->points.back() : e->points.front(); const auto n = k ? e->b : e->a; if (std::hypot(p.x - q.x, p.z - q.z) > TL_NEAR || std::any_of(lights.begin(), lights.end(), [&](const sim::LightAhead& l) { return l.node == n; })) continue; lights.push_back({n, bearing, d}); }
      }
    }
    for (auto& l : lights) { l.dist -= t.wait > 0 ? 0 : t.v * dt; const double eta = eta0 + std::max(0.0, l.dist) / v; if (l.dist > -8 && eta < sim::GW_SOON) { signals.favour(l.node, l.bearing, eta, clock, dt); favoured++; } }
  }
};
}  // namespace game
}  // namespace geo
