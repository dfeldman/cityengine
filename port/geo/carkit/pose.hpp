// carkit/pose.hpp — assetkit/carkit/src/pose.ts: where a vehicle sits on the ground and how its front wheels point. Plain numbers.
// Not ported: PoseSmoother (exp; the sim smooths its own) and ackermann (Math.tan); add jsTan/jsExp if the Godot side wants them.
#pragma once
#include <functional>
#include <vector>

#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "body.hpp"

namespace geo {
namespace carkit {

struct Pose { double x = 0, y = 0, z = 0, yaw = 0, pitch = 0, roll = 0; };  // pose.ts:21
struct GroundPose : Pose { std::vector<double> drops; };                     // pose.ts:30
using HeightFn = std::function<double(double, double)>;                      // pose.ts:35

// pose.ts:38  World x, z of a point given in the vehicle frame (lx right, lz forward), turned by `yaw`.
inline std::pair<double, double> toWorld(double x, double z, double yaw, double lx, double lz) {
  double c = jsCos(yaw), s = jsSin(yaw);
  return {x + lx * c + lz * s, z - lx * s + lz * c};
}

// pose.ts:67  How far each wheel must hang below its rest position for its tyre to touch the ground, clamped to the suspension's travel.
inline std::vector<double> wheelDrops(const CarLayout& layout, const Pose& p, const HeightFn& height, double travel = 0.08) {
  double sp = jsSin(p.pitch), cp = jsCos(p.pitch), sr = jsSin(p.roll);
  std::vector<double> out;
  for (const WheelSlot& w : layout.wheels) {
    double cy = p.y + w.x * sr * cp - w.z * sp;
    auto wxz = toWorld(p.x, p.z, p.yaw, w.x, w.z * cp);
    out.push_back(jsMax(-travel, jsMin(travel, cy - height(wxz.first, wxz.second))));
  }
  return out;
}

// pose.ts:43  groundPose: pitch and roll from the heights under all four tyres; the body's origin at their mean.
inline GroundPose groundPose(const CarLayout& layout, double x, double z, double yaw, const HeightFn& height, double travel = 0.08) {
  std::vector<double> hs;
  for (const WheelSlot& w : layout.wheels) {
    auto wxz = toWorld(x, z, yaw, w.x, w.z);
    hs.push_back(height(wxz.first, wxz.second));
  }
  double front = 0, rear = 0, left = 0, right = 0;
  int nf = 0, nr = 0, nl = 0, nrt = 0;
  for (size_t i = 0; i < layout.wheels.size(); i++) {
    const WheelSlot& w = layout.wheels[i];
    if (w.z > 0) { front += hs[i]; nf++; } else { rear += hs[i]; nr++; }
    if (w.side < 0) { left += hs[i]; nl++; } else { right += hs[i]; nrt++; }
  }
  front /= nf; rear /= nr; left /= nl; right /= nrt;
  double y = (front + rear) / 2;
  double pitch = -jsAtan2(front - rear, layout.wheelbase);
  double roll = jsAtan2(right - left, layout.track);
  GroundPose g;
  g.x = x; g.y = y; g.z = z; g.yaw = yaw; g.pitch = pitch; g.roll = roll;
  g.drops = wheelDrops(layout, g, height, travel);
  return g;
}

// pose.ts:82  The pose on a surface whose grade is known (a bridge deck or ramp): grade = rise over run along the heading, bank across it.
inline Pose slopePose(double x, double y, double z, double yaw, double grade, double bank = 0) {
  Pose p;
  p.x = x; p.y = y; p.z = z; p.yaw = yaw; p.pitch = -jsAtan(grade); p.roll = jsAtan(bank);
  return p;
}

// pose.ts:119  The steer angle that follows a path of the given curvature (1/radius, positive turning right).
inline double steerForCurvature(const CarLayout& layout, double curvature) { return jsAtan(layout.wheelbase * curvature); }

}  // namespace carkit
}  // namespace geo
