// Port of src/sim/ride.ts — the rider's physics (power → speed on a grade, the corner and leader caps) and cornerRadius.
// Tunables keep the TS names. `Measured` (controls.ts) is reduced to what step() reads: power and speed (null → nullopt).
#pragma once
#include <cmath>
#include <optional>
#include <string>
#include "jsnum.hpp"
#include "graph.hpp"

namespace geo {
namespace ride {

constexpr double PUSH_SPEED = 1.2;   // ride.ts:5
constexpr double G = 9.81;           // ride.ts:6
// ride.ts: rolling resistance by surface; unknown → asphalt
inline double CRR(const std::string& s) {
  if (s == "asphalt") return 0.004; if (s == "concrete") return 0.005; if (s == "wood") return 0.006; if (s == "cobblestone") return 0.011;
  if (s == "gravel") return 0.008; if (s == "dirt") return 0.012; if (s == "brick") return 0.007;
  return 0.004;
}
// ride.ts: top-speed share by surface; unknown → 1
inline double SURFACE_TOP(const std::string& s) {
  if (s == "cobblestone") return 0.6; if (s == "dirt") return 0.65; if (s == "gravel") return 0.7; if (s == "brick") return 0.75; if (s == "wood") return 0.8;
  return 1;
}
constexpr double FOOT_TOP = 0.6;

inline double& riderKg() { static double kg = 75; return kg; }   // a trainer's rider: their own weight, set before the ride starts
struct RideConfig {
  double riderMassKg = riderKg(), bikeMassKg = 9, cdA = 0.36, drivetrain = 0.97, cornerAccel = 2.6, brakeDecel = 2.4;
  double topSpeed = 15.6, topBand = 4.5;  // 35 mph, fully on by 45
};
struct Measured { std::optional<double> speed, power; };
struct RideState {
  double speed = 0, grade = 0;
  std::optional<double> power;
  bool working = false, coasting = false, braking = false;
  double crank = 0;
  double reverse = 0;
};
struct Leader { double speed = 0, gap = 0; };

constexpr double REVERSE_WATTS = -45, REVERSE_SPEED = 1.1;
constexpr double ZERO_POWER = 10, BRAKE_DELAY = 0.6, BRAKE_RAMP = 0.5, BRAKE_HARD = 3;

// ride.ts cornerRadius(angle): 90° → about 7 m, 45° → about 16 m, 180° → about 3 m
inline double cornerRadius(double angle) {
  const double a = std::fabs(angle);
  if (a < 0.2) return INFINITY;
  return jsMax(3, 14 / std::tan(jsMin(a, JS_PI - 0.3) / 2));
}

class Ride {
 public:
  double speedup = 1;
  std::string limit;
  explicit Ride(RideConfig cfg = RideConfig()) : cfg(cfg) {}
  double speed() const { return v; }
  void cap(double world) { v = jsMin(v, world / speedup); }
  void halt() { v = 0; back = 0; }
  void set(double world) { v = jsMax(0, world / speedup); }   // (the free rider: its body's own speed)

  // ride.ts:step (bike branch and the treadmill belt)
  RideState step(double dt, const Measured& m, bool treadmill, const std::string& surface, double grade, double cornerRadius_ = INFINITY,
                 double distanceToCorner = INFINITY, std::optional<Leader> leader = std::nullopt, bool foot = false) {
    if (treadmill) {
      const double belt = m.speed.value_or(0);
      v += (belt - v) * jsMin(1, dt * 6);
      crank += v * dt * 1.8;
      RideState s; s.speed = v; s.grade = grade; s.power = m.power; s.working = belt > 0.2; s.crank = crank;
      return s;
    }
    const double k = speedup;
    limit = "";
    if (k != 1) {
      cornerRadius_ /= k * k;
      distanceToCorner /= k;
      if (leader) leader = Leader{leader->speed / k, leader->gap / k};
    }
    const double mass = cfg.riderMassKg + cfg.bikeMassKg;
    const double power = m.power.value_or(0);
    const double crr = CRR(surface);
    const double th = std::atan(grade);
    const double drive = v > 0.8 ? (power * cfg.drivetrain) / v : power * cfg.drivetrain / 0.8;
    const double gravity = mass * G * std::sin(th);
    const double rolling = crr * mass * G * std::cos(th) * (v > 0.05 ? 1 : 0);
    const double drag = 0.5 * 1.225 * cfg.cdA * v * v;
    v += ((drive - gravity - rolling - drag) / mass) * dt;
    if (v < 0) v = 0;
    if (power > 30 && grade > 0 && v < PUSH_SPEED) v = jsMin(PUSH_SPEED, v + 2 * dt);
    idle = power <= ZERO_POWER ? idle + dt : 0;
    const double squeeze = jsMin(1, jsMax(0, (idle - BRAKE_DELAY) / BRAKE_RAMP));
    if (squeeze > 0 && v > 0) v = jsMax(0, v - BRAKE_HARD * squeeze * dt);
    braking = squeeze > 0 && v > 0.1;
    if (std::isfinite(cornerRadius_) && cornerRadius_ > 0) {
      const double vMax = std::sqrt(cfg.cornerAccel * cornerRadius_);
      if (v > vMax) {
        const double needed = (v * v - vMax * vMax) / (2 * cfg.brakeDecel);
        if (distanceToCorner <= needed + 3) {
          v = jsMax(vMax, v - cfg.brakeDecel * dt);
          limit = "corner";
          braking = true;
        }
      }
    }
    if (leader && v > leader->speed) {
      const double needed = (v * v - leader->speed * leader->speed) / (2 * cfg.brakeDecel);
      if (leader->gap <= needed + 2) {
        v = jsMax(leader->speed, v - cfg.brakeDecel * 2 * dt);
        if (leader->gap < 0.5) v = jsMin(v, leader->speed);
        braking = true;
        limit = "leader";
      }
    }
    const double share = SURFACE_TOP(surface) * (foot ? FOOT_TOP : 1);
    const double top = (cfg.topSpeed * share) / k;
    if (v > top) {
      const double over = jsMin(1, (v - top) / ((cfg.topBand * share) / k));
      v = jsMax(top, v - cfg.brakeDecel * over * dt);
      limit = share < 1 ? "surface" : "top";
      if (over > 0.25) braking = true;
    }
    const double backWanted = power < 0 && v < 0.05 ? REVERSE_SPEED * jsMin(1, power / REVERSE_WATTS) : 0;
    back += (backWanted - back) * jsMin(1, dt * (backWanted > back ? 2 : 6));
    if (back < 0.02 && backWanted == 0) back = 0;
    crank += (power > 10 ? (v > 0.5 ? v * 0.9 : 1.2) : 0) * dt;
    RideState s;
    s.speed = v * k; s.grade = grade; s.power = m.power; s.working = power > 10;
    s.coasting = power <= ZERO_POWER && v > 0.3 && !braking; s.braking = braking; s.crank = crank; s.reverse = back;
    return s;
  }

 private:
  double v = 0, crank = 0, idle = 0, back = 0;
  bool braking = false;
  RideConfig cfg;
};

}  // namespace ride
}  // namespace geo
