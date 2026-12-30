// transit.hpp — src/sim/transit.ts (the boarding state machine), src/game/stations.ts (ferries and the Metro) and the face every ride with a bottom to get off at
// has (render/paris/balloons.ts Ride, Rides). Line by line, TS names kept, no engine. Golden: runtime/golden/transit.ts, tests/transit_test.cpp.
#pragma once
#include "../places/stations.hpp"
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "../jsnum.hpp"

namespace geo {
namespace game {

// ---- sim/transit.ts ----
enum class TransitKind { cable, streetcar, gondola, wheel };
struct VehicleView {
  std::string id; TransitKind kind = TransitKind::streetcar;
  double x = 0, z = 0, y = 0, heading = 0, speed = 0; bool dwelling = false;
  std::string name;               // empty = absent
  std::optional<double> near;     // its own boarding reach
};
struct GraphPosition { long long edgeId = 0; double s = 0; bool reversed = false; };
struct Placed { GraphPosition pos; double d = 0; };
using Placer = std::function<std::optional<Placed>(double x, double z, double heading)>;
constexpr double BOARD_NEAR = 20, SEE_NEAR = 70, GONDOLA_NEAR = 35, MAX_DROP = 30;
inline const char* transitName(TransitKind k) { return k == TransitKind::cable ? "cable car" : k == TransitKind::streetcar ? "streetcar" : k == TransitKind::gondola ? "gondola" : "ferris wheel"; }

class Transit {
  std::optional<VehicleView> on, candidate, seen; std::optional<GraphPosition> from; bool lost = false; double seenAt = 0;
 public:
  const std::optional<VehicleView>& aboard() const { return on; }
  const std::optional<VehicleView>& boardable() const { return candidate; }
  bool vehicleLost() const { return lost; }
  // transit.ts:113
  void update(double rx, double rz, const std::vector<VehicleView>& vehicles) {
    if (on) {
      const VehicleView* still = nullptr; for (auto& v : vehicles) if (v.id == on->id) { still = &v; break; }
      if (still) { on = VehicleView(*still); lost = false; } else lost = true;
      candidate.reset(); seen.reset(); return;
    }
    const VehicleView *best = nullptr, *near = nullptr; double bd = 0, nd = 0;
    for (auto& v : vehicles) {
      const double d = jsHypot({v.x - rx, v.z - rz});
      if (d > SEE_NEAR) continue;
      if (!near || d < nd) { near = &v; nd = d; }
      if (d > (v.near ? *v.near : v.kind == TransitKind::gondola || v.kind == TransitKind::wheel ? GONDOLA_NEAR : BOARD_NEAR)) continue;
      if (!best || d < bd) { best = &v; bd = d; }
    }
    candidate = best ? std::optional<VehicleView>(*best) : std::nullopt; seen = near ? std::optional<VehicleView>(*near) : std::nullopt; seenAt = near ? nd : 0;
  }
  // transit.ts:157, empty = null
  std::string prompt() const {
    auto nm = [](const VehicleView& v) { return v.name.empty() ? std::string(transitName(v.kind)) : v.name; };
    if (on) { if (lost) return std::string("aboard the ") + transitName(on->kind) + " \u00b7 Esc to get off"; return nm(*on) + " \u00b7 B to get off"; }
    if (candidate) return "B \u00b7 board the " + nm(*candidate);
    if (seen) return nm(*seen) + (seen->dwelling ? " at the stop" : "") + " \u00b7 " + std::to_string((long)std::floor(seenAt + 0.5)) + " m";
    return "";
  }
  bool board(const GraphPosition& at) { if (!candidate) return false; on = candidate; from = at; candidate.reset(); seen.reset(); lost = false; return true; }
  /** nullopt: no street within MAX_DROP, the rider stays aboard */
  std::optional<GraphPosition> alight(const Placer& place) {
    if (!on) return std::nullopt; const auto got = place(on->x, on->z, on->heading); if (!got || got->d > MAX_DROP) return std::nullopt;
    on.reset(); from.reset(); lost = false; return got->pos;
  }
  std::optional<GraphPosition> abandon(const Placer& place) {
    if (!on) return std::nullopt; const auto got = place(on->x, on->z, on->heading); const std::optional<GraphPosition> pos = got ? std::optional<GraphPosition>(got->pos) : from;
    on.reset(); from.reset(); lost = false; return pos;
  }
};

// ---- balloons.ts:62 Ride: a wheel or a balloon ----
struct RideCam { double eye[3] = {0, 0, 0}, look[3] = {0, 0, 0}; };
struct RideWords { std::string sub, wait, menu; };
class BoardRide {
 public:
  virtual ~BoardRide() {}
  virtual std::vector<VehicleView> views() = 0;
  virtual void boarded(const std::string& id) = 0;
  virtual bool askOff() = 0;
  virtual bool dueOff() = 0;
  virtual void alighted() = 0;
  virtual std::optional<RideCam> cameraAboard() = 0;
  virtual const RideWords* words() const { return nullptr; }
  std::string rideId, rideName, offBanner;
};
/** balloons.ts:190 Rides: several as one. Each call goes to the ride the rider is on, or that is offered. (Their update is the drawing layer's: it moves them.) */
class Rides {
  BoardRide* on = nullptr;
 public:
  std::vector<BoardRide*> all;
  std::vector<VehicleView> views() { if (on) return on->views(); std::vector<VehicleView> v; for (auto* r : all) for (auto& x : r->views()) v.push_back(x); return v; }
  BoardRide* of(const std::string& id) { for (auto* r : all) for (auto& v : r->views()) if (v.id == id) return r; for (auto* r : all) if (id.rfind(r->rideId + ":", 0) == 0) return r; return nullptr; }
  void boarded(const std::string& id) { on = of(id); if (on) on->boarded(id); }
  bool askOff() { return on ? on->askOff() : true; }
  bool dueOff() { return on && on->dueOff(); }
  void alighted() { if (on) on->alighted(); on = nullptr; }
  std::optional<RideCam> cameraAboard() { return on ? on->cameraAboard() : std::nullopt; }
  BoardRide* current() const { return on; }
};

// ---- game/stations.ts ----
using places::Station;   // the list: places/stations.hpp
inline double fareFrom(const Station&) { return 0; }   // stations.ts FARES: all travel is free
inline std::vector<const Station*> destinations(const Station& from, const std::vector<Station>& all) {
  std::vector<const Station*> v;
  for (auto& s : all) { if (&s == &from || s.ferry != from.ferry) continue; if (!from.ferry) { v.push_back(&s); continue; } for (auto& n : from.to) if (n == s.name) v.push_back(&s); }
  return v;
}
constexpr double FERRY_REACH = 140, METRO_REACH = 70;   // game.ts:3986
}  // namespace game
}  // namespace geo
