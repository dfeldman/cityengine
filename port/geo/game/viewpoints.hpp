// viewpoints.hpp — going up to look: game.ts:2985-3112 (OBSERVE, nearTop, goUp), game/observe-points.ts and ui/debug.ts OrbitLook (the camera there). No engine.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "../places/viewpoints.hpp"
#include "../projection.hpp"

namespace geo {
namespace game {
struct ObservePoint : places::Viewpoint { double x = 0, z = 0; };
constexpr double PITCH_MIN = 0.02, PITCH_MAX = 1.5, SKY_MIN = -1.5, SKY_MAX = -0.25, OBSCURA_TURN_S = 180;
/** the city's points, placed */
inline std::vector<ObservePoint> observePoints(const places::Viewpoints& list, const Projection& pr) {
  std::vector<ObservePoint> v;
  for (const auto& p : list.points) { const Point q = pr.toLocal(p.at); v.push_back({p, q.x, q.z}); }
  return v;
}
/** the nearest in reach (game.ts:3029), null = none */
inline const ObservePoint* nearTop(const std::vector<ObservePoint>& all, double x, double z) {
  const ObservePoint* b = nullptr; double bd = 0; for (auto& o : all) { const double d = std::hypot(o.x - x, o.z - z); if (d < o.reach && (!b || d < bd)) { b = &o; bd = d; } } return b;
}
/** what the pill offers (game.ts:3117) */
inline std::string offerText(const ObservePoint& o, bool touch) {
  std::string w = o.obscura ? "look in " + o.name : o.skyspace ? "sit in " + o.name : o.aloft ? "view from over " + o.name : "view from " + o.name;
  if (!touch) return "O \u00b7 " + w; w[0] = (char)std::toupper((unsigned char)w[0]); return w;
}
struct Banner { std::string title, sub; };
inline Banner upBanner(const ObservePoint& o, bool touch) {
  const std::string out = touch ? "tap here to come out" : "O to come out", down = touch ? "tap here to come down" : "O to come down";
  if (o.obscura) return {"Inside the Camera Obscura", "the lens turns slowly \u00b7 drag to look \u00b7 " + out};
  if (o.skyspace) return {"Inside Three Gems", "the sky through the oculus \u00b7 drag to look \u00b7 " + out};
  return {(o.aloft ? "Aloft in " : "The top of ") + o.name, "drag to look round \u00b7 " + down};
}
/** ui/debug.ts OrbitLook: the look (x, z, yaw, pitch, dist) at `lift` over the ground, the eye behind it */
struct OrbitLook {
  double x = 0, z = 0, yaw = 0, pitch = 0.12, dist = 3, lift = 0, lo = PITCH_MIN, hi = PITCH_MAX;
  void drag(double dx, double dy) { yaw -= dx * 0.005; pitch = std::max(lo, std::min(hi, pitch + dy * 0.005)); }
  void slide(double dx, double dy) { const double k = dist * 0.0022, rx = std::cos(yaw), rz = -std::sin(yaw), fx = -std::sin(yaw), fz = -std::cos(yaw); x += -dx * k * rx + dy * k * fx; z += -dx * k * rz + dy * k * fz; }
  void zoom(double k) { dist = std::max(2.0, std::min(600.0, dist * k)); }
  void fly(double dt, double ahead, double right, double up, bool fast) { const double v = (fast ? 4 : 1) * std::max(6.0, dist * 1.2) * dt, fx = -std::sin(yaw), fz = -std::cos(yaw); x += (fx * ahead + fz * right) * v; z += (fz * ahead - fx * right) * v; lift = std::max(-1.0, lift + up * v); }
  /** game.ts:4226: at[3] what is looked at, eye[3] never under the ground */
  void place(const std::function<double(double, double)>& ground, double at[3], double eye[3]) const {
    const double c = std::cos(pitch); at[0] = x; at[1] = ground(x, z) + 1.5 + lift; at[2] = z; eye[0] = x + dist * c * std::sin(yaw); eye[1] = at[1] + dist * std::sin(pitch); eye[2] = z + dist * c * std::cos(yaw); eye[1] = std::max(eye[1], ground(eye[0], eye[2]) + 0.6);
  }
};
struct PlacedModel { std::string name; double x = 0, y = 0, z = 0, height = 0, rotation = 0, scale = 1; };
/** goUp (game.ts:3052): where the look starts */
inline OrbitLook goUp(const ObservePoint& o, double camHeading, const std::vector<PlacedModel>& placed, const std::function<double(double, double)>& ground) {
  OrbitLook l; l.x = o.x; l.z = o.z; l.yaw = std::atan2(-std::sin(camHeading), -std::cos(camHeading)); double topY = ground(o.x, o.z) + o.top;
  for (auto& p : placed) {
    if (o.skyspace) { if (p.name == "Three Gems") { l.x = p.x; l.z = p.z; topY = ground(p.x, p.z) + o.top; } continue; }
    if (o.obscura) { if (p.name == "Camera Obscura") { l.x = p.x; l.z = p.z; topY = p.y + p.height + 0.6; } continue; }
    if (!o.exact && std::hypot(p.x - o.x, p.z - o.z) < 40) topY = std::max(topY, p.y + p.height + 2);
  }
  l.lift = topY - ground(o.x, o.z) - 1.5;
  if (o.obscura) { l.pitch = -0.22; l.dist = 0.5; l.lo = -1.5; l.lift = topY - ground(l.x, l.z); }   // (lo: PORT-ONLY, the first drag would have thrown the view up to PITCH_MIN)
  if (o.skyspace) { l.lo = SKY_MIN; l.hi = SKY_MAX; l.pitch = -1.2; l.dist = 2.4; l.lift = topY + l.dist * std::sin(-l.pitch) - ground(l.x, l.z) - 1.5; }
  return l;
}
}  // namespace game
}  // namespace geo
