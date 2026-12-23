// Port of src/sim/signals.ts (junction control: lights / stop signs, cycle phases). Names as in the TS.
#pragma once
#include <memory>
#include "common.hpp"
#include "rider_favour.hpp"

namespace geo {
namespace sim {

enum class ControlKind { Lights, Stop4, Stop2, None };
enum class Aspect { None, Green, Amber, Red };  // None = null (not a light)
constexpr double GREEN = 15, AMBER = 3, ALL_RED = 2.5, PED_CLEAR = 9;  // signals.ts:23-30
constexpr double CYCLE = 2 * (GREEN + AMBER + ALL_RED);

struct Arm { Id edgeId = 0; double bearing = 0, width = 0; };
struct Control {
  Id nodeId = 0;
  ControlKind kind = ControlKind::None;
  std::vector<Arm> arms;
  std::unordered_map<Id, int> group;  // edgeId -> 0|1
  std::unordered_set<Id> major;
  double offset = 0, radius = 0;
  const Arm* arm(Id edgeId) const { for (const Arm& a : arms) if (a.edgeId == edgeId) return &a; return nullptr; }
};

// signals.ts:~48 a street cars drive
inline bool drives(const RideEdge& e) { return !e.foot && (e.width >= 4.2 || e.kind == "motorway_link") && e.kind != "cycleway"; }

inline double bearingFrom(const RideEdge& e, Id nodeId) {
  const auto& p = e.points;
  const Point a = e.a == nodeId ? p[0] : p[p.size() - 1];
  const Point b = e.a == nodeId ? p[std::min<size_t>(1, p.size() - 1)] : p[p.size() >= 2 ? p.size() - 2 : 0];
  return std::atan2(b.x - a.x, b.z - a.z);
}

inline double sigHash(double n) {  // signals.ts hash(): integer ops, mod 2^32
  uint32_t h = (uint32_t)imul((double)(toInt32(n) ^ (int32_t)0x9e3779b9u), (double)0x85ebca6b);
  h ^= h >> 13;
  h = (uint32_t)imul((double)(int32_t)h, (double)0xc2b2ae35u);
  return (double)(h ^ (h >> 16)) / 4294967296.0;
}

class Signals {
 public:
  using NodePred = std::function<bool(Id)>;
  Signals(const RideGraph& g, NodePred lit, NodePred decided = [](Id) { return true; }) : g_(g), lit_(std::move(lit)), decided_(std::move(decided)) {}

  std::shared_ptr<const Control> control(Id nodeId) {
    auto had = cache_.find(nodeId);
    if (had != cache_.end()) return had->second;
    const Node* node = g_.findNode(nodeId);
    auto c = std::make_shared<Control>();
    if (node) for (Id id : node->edges) {
      const RideEdge* e = g_.findEdge(id);
      if (e && drives(*e) && e->a != e->b) c->arms.push_back({id, bearingFrom(*e, nodeId), e->width});
    }
    double radius = 5;
    for (const Arm& a : c->arms) radius = jsMax(radius, a.width / 2 + 4);
    ControlKind kind = ControlKind::None;
    if (c->arms.size() >= 3 || (c->arms.size() == 2 && lit_(nodeId))) {
      if (lit_(nodeId)) kind = ControlKind::Lights;
      else {
        std::vector<double> ws; for (const Arm& a : c->arms) ws.push_back(a.width);
        std::stable_sort(ws.begin(), ws.end(), [](double p, double q) { return q - p < 0; });
        kind = ws.size() >= 3 && ws[1] >= ws[2] * 1.35 ? ControlKind::Stop2 : ControlKind::Stop4;
        if (kind == ControlKind::Stop2) for (const Arm& a : c->arms) if (a.width >= ws[1]) c->major.insert(a.edgeId);
      }
    }
    if (kind == ControlKind::Lights) {
      const double ref = c->arms[0].bearing;
      for (const Arm& a : c->arms) c->group[a.edgeId] = std::fabs(std::cos(a.bearing - ref)) >= std::sqrt(0.5) ? 0 : 1;  // Math.SQRT1_2
    }
    c->nodeId = nodeId; c->kind = kind; c->offset = sigHash((double)nodeId) * CYCLE; c->radius = radius;
    if (decided_(nodeId)) cache_[nodeId] = c;
    return c;
  }

  Aspect aspect(Id nodeId, Id edgeId, double t) {
    auto c = control(nodeId);
    if (c->kind != ControlKind::Lights) return Aspect::None;
    auto it = c->group.find(edgeId);
    if (it == c->group.end()) return Aspect::None;
    const double half = GREEN + AMBER + ALL_RED;
    const double u = std::fmod(std::fmod(t + c->offset + (waves_.empty() ? 0.0 : shift(nodeId)), CYCLE) + CYCLE, CYCLE);
    const double w = it->second == 0 ? u : std::fmod(u + half, CYCLE);
    return w < GREEN ? Aspect::Green : w < GREEN + AMBER ? Aspect::Amber : Aspect::Red;
  }

  bool clearing(Id nodeId, Id edgeId, double t) {
    auto c = control(nodeId);
    auto it = c->group.find(edgeId);
    if (c->kind != ControlKind::Lights || it == c->group.end()) return false;
    const double u = std::fmod(std::fmod(t + c->offset + (waves_.empty() ? 0.0 : shift(nodeId)), CYCLE) + CYCLE, CYCLE);
    const double w = it->second == 0 ? u : std::fmod(u + GREEN + AMBER + ALL_RED, CYCLE);
    return w >= GREEN + AMBER && w < GREEN + AMBER + ALL_RED;
  }

  // walk(): the pedestrian signal for crossing `edgeId`'s street at `nodeId` (state 0 walk, 1 clear, 2 stop); false = no light
  struct Walk { int state = 2; double left = 0; };
  std::optional<Walk> walk(Id nodeId, Id edgeId, double t) {
    auto c = control(nodeId);
    auto it = c->group.find(edgeId);
    if (c->kind != ControlKind::Lights || it == c->group.end()) return std::nullopt;
    const double half = GREEN + AMBER + ALL_RED;
    const double u = std::fmod(std::fmod(t + c->offset + (waves_.empty() ? 0.0 : shift(nodeId)), CYCLE) + CYCLE, CYCLE);
    const double w = it->second == 1 ? u : std::fmod(u + half, CYCLE);
    const double clear = GREEN + AMBER;
    if (w < clear - PED_CLEAR) return Walk{0, clear - w};
    if (w < clear) return Walk{1, clear - w};
    return Walk{2, 0};
  }

  /** PORT-ONLY, the green wave (rider_favour.hpp): the rider reaches the light in `eta` s, riding along `bearing`; call it once a step. Slows or hurries the light's clock */
  void favour(Id nodeId, double bearing, double eta, double t, double dt) {
    auto c = control(nodeId); if (c->kind != ControlKind::Lights) return;
    const Arm* mine = nullptr; double best = 0.7; for (const Arm& a : c->arms) if (const double k = std::fabs(std::cos(a.bearing - bearing)); k > best) { best = k; mine = &a; }   // (he may be on a path beside the street)
    if (!mine) return;
    Wave& w = waves_[nodeId]; if (t < w.restUntil) return;
    const double half = GREEN + AMBER + ALL_RED, u = std::fmod(std::fmod(t + c->offset + w.shift, CYCLE) + CYCLE, CYCLE), g = c->group.at(mine->edgeId) == 0 ? u : std::fmod(u + half, CYCLE);
    if (g < GREEN) { if (g >= GW_KEEP && eta + GW_SLACK > GREEN - g) { w.shift -= dt; w.held += dt; if (w.held > GW_HOLD) { w.held = 0; w.restUntil = t + GW_REST; } } }
    else { w.held = 0; if (g >= half && g < half + GREEN) w.shift += dt * ((g - half < GREEN + AMBER - PED_CLEAR ? GW_FAST : GW_CLEAR) - 1); }
  }
  double shift(Id nodeId) const { auto it = waves_.find(nodeId); return it == waves_.end() ? 0 : it->second.shift; }

 private:
  struct Wave { double shift = 0, held = 0, restUntil = -1; };
  std::unordered_map<Id, Wave> waves_;
  const RideGraph& g_;
  NodePred lit_, decided_;
  std::unordered_map<Id, std::shared_ptr<const Control>> cache_;
};

}  // namespace sim
}  // namespace geo
