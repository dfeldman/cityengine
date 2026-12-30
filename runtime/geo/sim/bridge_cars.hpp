// bridge_cars.hpp — cars on the Golden Gate's six lanes. The ride graph has no US 101 there (only the two walks), so the traffic never came. PORT-ONLY, drawn only: each lane is an even train at one speed,
// so nobody overtakes or brakes and nothing has to be simulated; a guard rail keeps the riders off (whoever steers onto the road is not seen by them).
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "../lamp_glow.hpp"
#include "../landmarks/sf_golden_gate.hpp"
#include "tune.hpp"
#include "traffic.hpp"
namespace geo {
namespace sim {
namespace bridgecars {
TUNE(double, SPACING, 72);   // metres from car to car in a lane, about
TUNE(double, SEE, 300);      // drawn this far from the camera
TUNE(double, SPEED, 19.5);   // m/s in the lane next to the walk; each lane further in is LANE_FASTER faster
TUNE(double, LANE_FASTER, 1.3);
TUNE(double, LAMP_WARM, 0.8);
constexpr double CX = -5855.1, CZ = 2978.4, AX = -0.09166, AZ = 0.99579, BASE = -84.51;   // the axis: a point of it, its direction to Marin (public/landmarks/san-francisco/bridges.json)
constexpr double LANES[3] = {1.76, 4.58, 7.62}; constexpr int FIRST_ID = 910000;
struct Cars {
  double keep = 1;   // traffic/side.hpp: 1 they keep right, -1 left
  double t = 0; std::vector<std::unique_ptr<Vehicle>> all;
  static double r(int i) { const double q = std::sin(i * 127.1 + 3.7) * 43758.5453; return q - std::floor(q); }
  /** the bridge's own lamp standards (sf_golden_gate.hpp deck(): every 4th panel) shine on road and walks: kept in the lamp book, which forgets what is far */
  static void lampsOn() {
    LampBook& B = lampBook(); std::lock_guard<std::mutex> g(B.mu); auto& v = B.tiles["bridge:gg"]; if (!v.empty()) return; constexpr double P = 15.24;
    const auto run = [&](double z0, double z1) { for (double z = z0; z < z1; z += P) { if (std::fmod(jsRound(z / P), 4) != 0) continue; const double m = (z + std::min(z1, z + P)) / 2; if (std::fabs(std::fabs(m) - goldengate::MAIN / 2) < 9) continue;
      for (int s : {-1, 1}) { const double a = s * (goldengate::GUARD_X - 1.75); v.push_back({(float)(CX + AX * m + AZ * a), (float)(BASE + goldengate::goldenGateDeckY(m) + 8.4), (float)(CZ + AZ * m - AX * a), (float)LAMP_WARM}); } } };
    const double e = goldengate::MAIN / 2 + goldengate::SIDE; run(-e, e); run(e, goldengate::GG_NORTH_END); B.version++;
  }
  /** calls draw(vehicle) for each car near x, z */
  template <class F> void each(double dt, double x, double z, const F& draw) {
    t += dt; const double z0 = sf_bridges::GG_SOUTH_END + 8, L = sf_bridges::GG_NORTH_END - 8 - z0; const double s0 = (x - CX) * AX + (z - CZ) * AZ, off = (x - CX) * AZ - (z - CZ) * AX; if (std::fabs(off) > SEE || s0 < z0 - SEE || s0 > z0 + L + SEE) return; lampsOn();
    const int n = std::max(1, (int)(L / SPACING)); if (all.size() != (size_t)n * 6) { all.clear(); for (int i = 0; i < n * 6; i++) { auto v = std::make_unique<Vehicle>(); v->id = FIRST_ID + i; v->edgeId = -1; const double g = 0.25 + 0.6 * r(i + 500); v->colour[0] = v->colour[1] = v->colour[2] = g; v->why = "bridge"; all.push_back(std::move(v)); } }
    for (int i = 0; i < n * 6; i++) { const int lane = i % 6, k = lane % 3, side = lane < 3 ? 1 : -1; const double speed = SPEED + LANE_FASTER * (2 - k); double q = std::fmod(((double)(i / 6) + 0.6 * r(i)) * L / n + r(lane + 90) * L + speed * t, L); const double s = side > 0 ? z0 + q : z0 + L - q; if (std::fabs(s - s0) > SEE) continue;
      Vehicle& v = *all[i]; const double a = keep * side * LANES[k]; v.at.x = CX + AX * s + AZ * a; v.at.z = CZ + AZ * s - AX * a; v.heading = std::atan2(AX * side, AZ * side); v.speed = v.cruise = speed; v.y = BASE + goldengate::roadY(s); v.slope = side * (goldengate::roadY(s + 1) - goldengate::roadY(s - 1)) / 2; draw(v); }
  }
};
}  // namespace bridgecars
}  // namespace sim
}  // namespace geo
