// carkit/car_ground.hpp — a car on a street: the pose of a moving one on its street's profile (street-fleet.ts:366-410), of one in a kerb bay (parking.ts Stall), shared by godot/src/cars_port.cpp and tests/hills_check.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include "../tune.hpp"
#include "../parking.hpp"
#include "pose.hpp"

namespace geo {
namespace carkit {

TUNE(double, ROLL, 0.4);    // metres a wheel may stand above or below the car's centreline (street-fleet.ts:87: 0.08; the drawn road follows heightAt closely since ground_conform.hpp, and streets do tilt)
TUNE(double, LIFT, 0.35);                  // street-fleet.ts:89
constexpr double PITCH_LIFT = 0.12;        // street-fleet.ts:90

/** the ground a car at (cx, cz) feels under a point: its street's profile (level, slope at its middle), lifted where the ground stands over it */
inline HeightFn carGround(double cx, double cz, double yaw, double length, std::optional<double> level, std::optional<double> slope, const HeightFn& groundAt) {
  const double fx = std::sin(yaw), fz = std::cos(yaw), half = length / 2;
  auto liftAt = [&](double along) -> double {
    if (!level) return 0;
    const double prof = *level + (slope ? *slope : 0) * along, c = groundAt(cx + fx * along, cz + fz * along);
    return c > prof && c - prof < 1.5 ? std::min(LIFT, c - prof) : 0;
  };
  const double lb = liftAt(-half), lf = liftAt(half), lm = std::max(std::max(lb, lf), liftAt(0));
  return [=, &groundAt](double x, double z) -> double {
    const double along = (x - cx) * fx + (z - cz) * fz, centre = groundAt(cx + fx * along, cz + fz * along), tt = std::max(0.0, std::min(1.0, along / (2 * half) + 0.5));
    const double lift = std::max(lm - PITCH_LIFT / 2, std::min(lm, lb + (lf - lb) * tt)), mid = level ? *level + (slope ? *slope : 0) * along + lift : centre, here = groundAt(x, z);
    if (std::fabs(here - mid) > 1.5) return mid;
    return mid + std::max(-ROLL, std::min(ROLL, here - mid));
  };
}
inline GroundPose carOnGround(const CarLayout& L, double x, double z, double yaw, double length, std::optional<double> level, std::optional<double> slope, const HeightFn& groundAt) { return groundPose(L, x, z, yaw, carGround(x, z, yaw, length, level, slope, groundAt)); }
inline GroundPose carInStall(const CarLayout& L, const Stall& s, const HeightFn& groundAt) {
  if (!s.y) return groundPose(L, s.x, s.z, s.heading, groundAt);
  return groundPose(L, s.x, s.z, s.heading, [&](double x, double z) { return *s.y + (s.grade ? *s.grade : 0) * ((x - s.x) * s.ux + (z - s.z) * s.uz); });   // a kerb bay's car on its street's profile (parking.ts Stall.y)
}
TUNE(double, POSE_TAU, 0.12);              // s: carkit pose.ts PoseSmoother tau
/** last eased towards g; `went`: metres driven along the nose since. What it has climbed on the way is taken at once and only the rest is eased (else, on 30 % at 40 km/h, it hung 0.4 m behind: in the road uphill, over it downhill) */
inline void easePose(Pose& last, const Pose& g, double dt, double went) {
  const double k = 1 - std::exp(-dt / POSE_TAU); last.y -= std::tan(last.pitch) * went;
  last.x = g.x; last.z = g.z; last.yaw = g.yaw; last.y += (g.y - last.y) * k; last.pitch += (g.pitch - last.pitch) * k; last.roll += (g.roll - last.roll) * k;
}
/** how far each tyre of the body so placed stands over the ground (minus: in it), before its spring gives */
inline std::vector<double> wheelsOff(const CarLayout& L, const Pose& p, const HeightFn& groundAt) { return wheelDrops(L, p, groundAt, 9); }
inline CarLayout plainLayout(double wheelbase, double track) {
  CarLayout L; L.wheelbase = wheelbase; L.track = track; L.frontAxleZ = wheelbase / 2; L.rearAxleZ = -wheelbase / 2;
  for (double z : {wheelbase / 2, -wheelbase / 2}) for (int s : {-1, 1}) { WheelSlot w{}; w.x = s * track / 2; w.z = z; w.side = s; L.wheels.push_back(w); }
  return L;
}

}  // namespace carkit
}  // namespace geo
