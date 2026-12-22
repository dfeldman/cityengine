// energy.hpp — src/sim/energy.ts: couch mode's energy bar. Watts over a sustainable effort drain it, under it they refill it; run dry and the rider is capped until it is a quarter full again.
#pragma once
#include <algorithm>
namespace geo {
namespace sim {
struct EnergyConfig { double sustainable = 200, drainSeconds = 45, refillSeconds = 40, bonkCap = 0.75, recoverAt = 0.25; };
struct Energy {
  double level = 1;      // 0 empty .. 1 full
  bool bonked = false;   // run dry and not yet recovered
  EnergyConfig cfg;
  double allowed(double asked) const { return bonked ? std::min(asked, cfg.sustainable * cfg.bonkCap) : asked; }
  void spend(double watts, double dt) {
    const double t = cfg.sustainable, over = (watts - t) / t;
    level += over > 0 ? -(over / cfg.drainSeconds) * dt : (-over / cfg.refillSeconds) * dt;
    level = std::max(0.0, std::min(1.0, level));
    if (level <= 0) bonked = true; else if (bonked && level >= cfg.recoverAt) bonked = false;
  }
};
}  // namespace sim
}  // namespace geo
