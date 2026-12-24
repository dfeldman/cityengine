// free_watch.hpp — PORT-ONLY (no TS twin): how the traffic, the trams and the crowd see a rider who is nowhere on the street graph. The rider comes in as one small struct (FreePose), with his
// place, height and way of moving; FreeWatch keeps his measured velocity, so a swerve is seen before it is over, and answers "what does a body this wide touch on this path?".
// Used by Traffic::updateFree (traffic.hpp), Trains::update (its `watch`) and tests/free_watch_test.cpp. The other way round, MovingBox is what the free rider collides with (Traffic::movingBoxes).
#pragma once
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>
#include "common.hpp"

namespace geo {
namespace sim {

// ---- tunables (m, s, m/s)
constexpr double FREE_SEE = 60;                                  // a vehicle further off than this does not look for the rider
constexpr double FREE_AIR = 1.5, FREE_AIR_TIGHT = 1.0, FREE_AIR_SLOW = 0.6, FREE_AIR_LAST = 0.3;   // left beside the rider: when there is room / a narrow street / after a wait / after a long one
constexpr double FREE_WAIT_SLOW = 2.5, FREE_WAIT_LAST = 9, FREE_WAIT_KERB = 14, FREE_WAIT_PUSH = 25, FREE_RELEASE = 45;   // s standing behind him: when each of those comes in; KERB: a wheel on the pavement; PUSH: standing cars in the other lane no longer count; RELEASE: he is let through (`passed`)
constexpr double FREE_KERB = 0.7, FREE_STAND_OFF = 2.6;          // that wheel; how much further back a car stops behind somebody standing, so that it can still pull out
constexpr double FREE_SLOPE = 0.22, FREE_SLOPE_SLOW = 0.5;       // m sideways per m driven, at speed / at walking pace
constexpr double FREE_PASS_MORE = 5, FREE_SLOW_SHARE = 0.75;     // passed at his speed plus this; only somebody slower than this share of the car's own speed is passed
constexpr double FREE_LOOK_T[4] = {0, 0.4, 0.8, 1.2};            // where he will be in these times counts as taken too
constexpr double FOOT_R = 0.28, FOOT_PATIENCE = 10, FOOT_OFF = 4, CHILD_SEE = 160, FOOT_ROUND = 2.5, FOOT_PASS = 3, FOOT_STAND_OFF = 2.5;   // people on foot: their size; how long a car waits for one who stands in the road, and how long it then looks past them; children are seen this far from the rider; s until a car goes round one who stands there, how fast, and the m it leaves to pull out
constexpr double SLOT_MIN_WIDTH = 8.5, SLOT_WIDE = 3.3, SLOT_KERB = 2.1, SLOT_AHEAD = 45;   // several abreast on one-way streets this wide: m between lanes, from the left kerb to the last one's middle, before a junction where the lane for the next street is taken
constexpr double CAR_CLAMP = 12, CAR_SKIN = 0.08;                 // s a car stands rather than touch another one; what of their boxes may overlap
constexpr double TRAM_RELEASE = 45, TRAM_PAST = 5;               // a tram held by the rider this long goes on through him for this long

/** the rider as the world sees him: all that the traffic takes from ride/free_rider.hpp */
struct FreePose { Point at; double heading = 0, speed = 0; std::optional<double> y; bool on = true; bool asking = false; };   // speed: along the heading (negative: rolling back); y: his ground's height; on = false: nobody rides (aboard a tram, a film)
/** a thing that moves, for the rider's own collisions */
struct MovingBox { double x = 0, z = 0, halfLen = 0, halfWid = 0, heading = 0, vx = 0, vz = 0; std::optional<double> bottom; double height = 0; int kind = 0; uint64_t id = 0; };   // bottom: nullopt = on the ground there; kind 0 car, 1 bus, 2 two-wheeler, 3 tram, 4 parked, 5 on foot
constexpr double BOX_PAD = 6;   // m, added to the reach: half a long vehicle
constexpr double BOX_HEIGHT[6] = {1.5, 3.1, 1.7, 3.4, 1.5, 1.75};

struct PathPoint { double x = 0, z = 0, d = 0; };                 // d: along the path
struct Sight { double gap = INFINITY, speed = 0, side = 0, half = 0; bool foot = false; bool any() const { return gap < INFINITY; } };   // gap: along the path, to the near side of what is there; side: its middle, right of the path

class FreeWatch {
 public:
  FreePose rider; double vx = 0, vz = 0; Box box;
  struct Foot { double x, z, vx, vz; std::optional<double> y; bool child = false; };
  std::vector<Foot> feet;
  void set(const FreePose& p, double dt) {
    const double px = std::sin(p.heading) * p.speed, pz = std::cos(p.heading) * p.speed;
    if (had && dt > 1e-4) {   // measured over about a fifth of a second; a jump (a tour's start) is no movement
      const double mx = (p.at.x - rider.at.x) / dt, mz = (p.at.z - rider.at.z) / dt, k = jsMin(1, dt * 5);
      if (jsHypot({mx, mz}) < 30) { vx += (mx - vx) * k; vz += (mz - vz) * k; } else { vx = px; vz = pz; }
    } else { vx = px; vz = pz; }
    rider = p; had = true; box = boxOf(p.at.x, p.at.z, p.heading, SIZE_bike);
  }
  bool standing() const { return jsHypot({vx, vz}) < 0.8; }
  bool level(const std::optional<double>& y, double apart = 3.5) const { return !y || !rider.y || std::fabs(*y - *rider.y) <= apart; }
  /** the first thing a body 2*half wide touches along the path: the rider (now and in a moment) and, with `people`, those on foot */
  Sight look(const PathPoint* p, int n, double half, bool withRider, bool people, bool onlyChildren = false) const {
    Sight best;
    if (n < 2) return best;
    auto touch = [&](double x, double z, double hl, double hw, double sn, double cs, double ux, double uz, bool foot, bool now) {
      for (int k = 0; k + 1 < n && p[k].d < best.gap; k++) {
        const double tx = p[k + 1].x - p[k].x, tz = p[k + 1].z - p[k].z, L = std::sqrt(tx * tx + tz * tz); if (L < 1e-6) continue;
        const double fx = tx / L, fz = tz / L, dx = x - p[k].x, dz = z - p[k].z, dl = dx * fx + dz * fz, dt = dx * fz - dz * fx;
        const double c = std::fabs(sn * fx + cs * fz), s = std::fabs(sn * fz - cs * fx), el = hl * c + hw * s, et = hl * s + hw * c;
        if (std::fabs(dt) > half + et || dl + el < 0 || dl - el > L) continue;
        const double gap = p[k].d + jsMax(0, dl - el);
        if (gap < best.gap) { best.gap = gap; best.speed = ux * fx + uz * fz; best.side = dt; best.half = et; best.foot = foot; if (!now && best.speed > 0) best.speed *= 0.5; }   // (one who is only about to be there may stop there)
        return;
      }
    };
    if (withRider && rider.on) { const double sn = std::sin(rider.heading), cs = std::cos(rider.heading); for (double t : FREE_LOOK_T) { if (t > 0 && standing()) break; touch(rider.at.x + vx * t, rider.at.z + vz * t, box.halfLen, box.halfWid, sn, cs, vx, vz, false, t == 0); } }
    if (people) for (const Foot& f : feet) if (!onlyChildren || f.child) for (double t : {0.0, 0.6, 1.2}) touch(f.x + f.vx * t, f.z + f.vz * t, FOOT_R, FOOT_R, 0, 1, f.vx, f.vz, true, t == 0);
    return best;
  }
 private:
  bool had = false;
};

}  // namespace sim
}  // namespace geo
