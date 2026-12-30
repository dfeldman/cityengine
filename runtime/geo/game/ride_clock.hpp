// ride_clock.hpp — how a drawn frame's time becomes steps of the sims. On the bicycle: whole steps of 1/60 s, the rest is kept for the next frame. Aboard a rail vehicle: all of the
// frame's time, cut into equal steps, and the vehicles move BEFORE the rider's steps (ride_port.cpp): car, rider and camera are then at one and the same moment in every picture.
#pragma once
#include <algorithm>
#include <cmath>
namespace geo { namespace game {
struct RideClock {
  static constexpr double STEP = 1.0 / 60, MOST = 8; double acc = 0, dt = STEP; int steps = 0; bool whole = false;
  void frame(double delta, bool aboard) {
    whole = aboard; if (!aboard) { acc = std::min(acc + delta, 0.25); dt = STEP; steps = 0; while (acc >= STEP && steps < MOST) { acc -= STEP; steps++; } return; }
    const double d = std::clamp(delta, 1e-4, STEP * MOST); acc = 0; steps = std::max(1, (int)std::ceil(d / STEP - 1e-6)); dt = d / steps;
  }
};
} }  // namespace geo::game
