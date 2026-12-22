// balloon_ride.hpp — render/paris/balloons.ts Balloon's boarding (view, views, boarded, askOff, dueOff, cameraAboard). The cycle is the caller's (bln::Sim over
// geo/balloons.hpp Balloon): it is given as numbers after each update, so this file needs no landmark headers.
#pragma once
#include "transit.hpp"
namespace geo {
namespace game {
constexpr double BALLOON_NEAR = 60;   // balloons.ts:41
class BalloonRide : public BoardRide {
  struct Riding { bool up = false; double t = 0; }; std::optional<Riding> riding; RideWords w{"up on its cable and back", "off when it is moored again", "Ride the"};
 public:
  bool ready = false, mooredNow = false; double bx = 0, by = 0, bz = 0, moored = 0, top = 1, floor = 0, h = 0;
  /** after the balloon's own update by dt: its height over the moored place, and whether it is moored */
  void moved(double dt, double height, bool isMoored) { h = height; mooredNow = isMoored; if (riding) { riding->t += dt; if (!isMoored) riding->up = true; } }
  VehicleView view(bool dwelling) const { VehicleView v; v.id = rideId + ":0"; v.kind = TransitKind::wheel; v.x = bx; v.z = bz; v.y = by + moored + h + floor; v.dwelling = dwelling; v.name = rideName; v.near = BALLOON_NEAR; return v; }
  std::vector<VehicleView> views() override { if (!ready) return {}; if (riding) return {view(false)}; if (mooredNow) return {view(true)}; return {}; }
  void boarded(const std::string&) override { riding = Riding{}; }
  bool askOff() override { return !riding || mooredNow; }
  bool dueOff() override { return riding && riding->up && mooredNow; }
  void alighted() override { riding.reset(); }
  std::optional<RideCam> cameraAboard() override {
    if (!riding) return std::nullopt; RideCam c; c.eye[0] = bx + 2.2; c.eye[1] = by + moored + h + floor + 1.6; c.eye[2] = bz; const double pan = riding->t * 0.06, up = h / top;
    c.look[0] = c.eye[0] + std::cos(pan) * 60; c.look[1] = c.eye[1] - 5 - 25 * up; c.look[2] = c.eye[2] + std::sin(pan) * 60; return c;
  }
  const RideWords* words() const override { return &w; }
};
}  // namespace game
}  // namespace geo
