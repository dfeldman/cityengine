// viewpoints.hpp — going up to look: game.ts:2985-3112 (OBSERVE, nearTop, goUp), game/observe-points.ts and ui/debug.ts OrbitLook (the camera there). No engine.
#pragma once
#include "../tune.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "../projection.hpp"

namespace geo {
namespace game {
struct ObservePoint { std::string name; double lat = 0, lon = 0, top = 0, reach = 150; bool exact = false, aloft = false, obscura = false, skyspace = false; double x = 0, z = 0; };
constexpr double THREE_GEMS_EYE = 1.3;                         // de-young-garden.ts:139
constexpr double PITCH_MIN = 0.02, PITCH_MAX = 1.5, SKY_MIN = -1.5, SKY_MAX = -0.25, OBSCURA_TURN_S = 180;
/** the region's points, placed */
inline std::vector<ObservePoint> observePoints(const std::string& region, const Projection& pr) {
  std::vector<ObservePoint> v;
  auto add = [&](const char* n, double lat, double lon, double top, double reach = 150, bool exact = false, bool aloft = false, bool obscura = false, bool sky = false) { ObservePoint o; o.name = n; o.lat = lat; o.lon = lon; o.top = top; o.reach = reach; o.exact = exact; o.aloft = aloft; o.obscura = obscura; o.skyspace = sky; const auto p = pr.toLocal({lat, lon}); o.x = p.x; o.z = p.z; v.push_back(o); };
  if (region == "san-francisco") {
    add("Sutro Tower", 37.75523, -122.45277, 235); add("Salesforce Tower", 37.78977, -122.39687, 300); add("Coit Tower", 37.80239, -122.40582, 62);
    add("the de Young's Hamon Tower", 37.772015, -122.468316, 53); add("the Transamerica Pyramid", 37.79519, -122.40279, 230);
    add("the Camera Obscura", 37.778257, -122.514234, 6, 45, false, false, true); add("Three Gems", 37.7710835, -122.4695866, THREE_GEMS_EYE, 100, false, false, false, true);
  } else if (region == "paris") {
    add("the Eiffel Tower", 48.85826, 2.2945, 333, 220, true); add("Tour Montparnasse", 48.842112, 2.321979, 210); add("the Arc de Triomphe", 48.873792, 2.295028, 50, 160);
    add("Sacré-Cœur", 48.886796, 2.343018, 84); add("the Panthéon", 48.846202, 2.346083, 83); add("Tour Triangle", 48.831732, 2.286038, 180); add("Le Grand Rocher", 48.833805, 2.419719, 65);
    add("the Tours Duo", 48.824952, 2.382775, 180); add("the Tribunal de Paris", 48.894848, 2.309563, 163); add("the Grande Arche", 48.892564, 2.235875, 110); add("Tour First", 48.888815, 2.251592, 231);
    add("The Link", 48.887268, 2.2479, 242); add("Hekla", 48.889033, 2.235087, 221); add("Tour Majunga", 48.888878, 2.243601, 195);
    add("the Ballon de Paris", 48.841365, 2.273985, 150, 150, true, true); add("the Vasque", 48.862889, 2.3292925, 60, 150, true, true);
  }
  return v;
}
constexpr double PAGODA_LAT = 37.7701108, PAGODA_LON = -122.4704;   // OSM way 34221099
TUNE(double, GEMS_REACH, 16); TUNE(double, PAGODA_REACH, 22);
/** PORT-ONLY (the owner, D5): what the game offers. Three Gems only at its own door, not over in the Japanese garden; there the pagoda instead */
inline std::vector<ObservePoint> gamePoints(const std::string& region, const Projection& pr) {
  auto v = observePoints(region, pr); for (auto& o : v) if (o.skyspace) o.reach = GEMS_REACH;
  if (region == "san-francisco") { ObservePoint o; o.name = "the Tea Garden's pagoda"; o.lat = PAGODA_LAT; o.lon = PAGODA_LON; o.top = 22; o.reach = PAGODA_REACH; const auto p = pr.toLocal({o.lat, o.lon}); o.x = p.x; o.z = p.z; v.push_back(o); }
  return v;
}
/** the nearest in reach (game.ts:3029), null = none */
inline const ObservePoint* nearTop(const std::vector<ObservePoint>& all, double x, double z) {
  const ObservePoint* b = nullptr; double bd = 0; for (auto& o : all) { const double d = std::hypot(o.x - x, o.z - z); if (d < o.reach && (!b || d < bd)) { b = &o; bd = d; } } return b;
}
/** what the pill offers (game.ts:3117) */
inline std::string offerText(const ObservePoint& o, bool touch) {
  std::string w = o.obscura ? "look in " + o.name : o.skyspace ? "sit in " + o.name : o.aloft ? "observe from " + o.name + ", aloft" : "observe from the top of " + o.name;
  if (!touch) return "Press O to " + w; w[0] = (char)std::toupper((unsigned char)w[0]); return w;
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
