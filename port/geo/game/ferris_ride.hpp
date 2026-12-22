// ferris_ride.hpp — render/sf/ferris.ts FerrisWheel's boarding (bottom, view, views, boarded, askOff, dueOff, cameraAboard) over geo/ferris.hpp Wheel
#pragma once
#include "../ferris.hpp"
#include "transit.hpp"
namespace geo {
namespace game {
class FerrisRide : public BoardRide {
  struct Riding { int i = 0; double turned = 0; bool leave = false; }; std::optional<Riding> riding;
  double angleOf(int i) const { return std::fmod(w.angle + ((double)i / w.W.count) * M_PI * 2, M_PI * 2); }
 public:
  ferris::Wheel& w; bool ready = false;   // ready: standing in the city (the wheel is built only once the rider comes near)
  explicit FerrisRide(ferris::Wheel& wheel) : w(wheel) { rideId = w.W.id; rideName = w.W.name; offBanner = w.W.traditional ? "Back on the Concorde" : "Back on the Wharf"; }
  /** after the wheel's own update */
  void turned(double dt) { if (riding) riding->turned += (M_PI * 2) / w.W.turn * dt; }
  int bottom() const { int best = 0; double bd = INFINITY; for (int i = 0; i < w.W.count; i++) { const double d = std::fabs(angleOf(i) - M_PI * 1.5); if (d < bd) { bd = d; best = i; } } return best; }
  VehicleView view(int i, bool dwelling) const { const V3 p = w.pivot(i); VehicleView v; v.id = w.W.id + ":" + std::to_string(i); v.kind = TransitKind::wheel; v.x = p[0]; v.z = p[2]; v.y = p[1] - 3.1; v.heading = w.face(); v.dwelling = dwelling; v.name = w.W.name; return v; }
  std::vector<VehicleView> views() override {
    if (!ready) return {}; if (riding) return {view(riding->i, false)};
    VehicleView v = view(bottom(), true); const V3 d = w.toWorld(0, 0, -6); v.x = d[0]; v.z = d[2]; return {v};   // offered at the deck itself
  }
  void boarded(const std::string& id) override { riding = Riding{std::atoi(id.c_str() + id.find(':') + 1), 0, false}; }
  bool atBottom() const { return riding && std::fabs(angleOf(riding->i) - M_PI * 1.5) < 0.09; }
  bool askOff() override { if (!riding || atBottom()) return true; riding->leave = true; return false; }
  bool dueOff() override { return riding && atBottom() && (riding->turned > M_PI * 1.8 || (riding->leave && riding->turned > 0.3)); }
  void alighted() override { riding.reset(); }
  std::optional<RideCam> cameraAboard() override {
    if (!riding) return std::nullopt; const V3 p = w.pivot(riding->i); const double up = (p[1] - w.by) / (w.W.hub + ferris::pivotOf(w.W)), pan = std::sin(riding->turned * 0.9 - 0.6) * 0.95;
    const V3 a = w.toWorld(std::sin(pan) * 60, 0, std::cos(pan) * 60), o = w.toWorld(0, 0, 0); RideCam c;
    c.eye[0] = p[0]; c.eye[1] = p[1] - 1.55; c.eye[2] = p[2]; for (int k = 0; k < 3; k++) c.look[k] = c.eye[k] + a[(size_t)k] - o[(size_t)k]; c.look[1] += -6 - 18 * up; return c;
  }
};
}  // namespace game
}  // namespace geo
