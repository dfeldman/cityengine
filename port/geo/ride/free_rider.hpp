#pragma once
// free_rider.hpp — THE FREE RIDER: a bike with a body of its own on the city's ground (free_world.hpp), in place of the ride along the graph
// (frame.hpp RiderFrame::step, still there as the rail: option free=0). Headless; made for GameLoop::freeStep (game/free_glue.hpp).
//  - Body: weight shifting to the front wheel as the brakes come on, tyres that share their grip between braking and turning, lean, wheels that each
//    fall and climb on their own (kerbs, drops, hops), walls that are glanced along or hit.
//  - The person: any steering, brake or hop is theirs at once, and for HANDS_OFF_S after it. Their speed comes from the watts as ever (ride_model.hpp).
//  - Hands off, the bike steers itself with the same bars: it chases a point ahead on the Navigator's own line, so the route, the turns, the weave round
//    cars, the red lights and the stall valve are the rail rider's. The Navigator is kept abeam of the bike (`track`), and set down again on the street the
//    bike is on after a person has ridden it (`seat`); off the streets a way back is looked for on the ground (`search`).
// Frame: x east, z north, y up, metres; heading 0 = +z, growing to +x (right); lean and curvature here are positive to the right.
#include <algorithm>
#include "tune.hpp"
#include <cmath>
#include <functional>
#include <optional>
#include <queue>
#include <vector>
#include "../sim/common.hpp"
#include "frame.hpp"
#include "free_world.hpp"
#include "navigate.hpp"
#include "ridebin.hpp"

namespace geo {
namespace ride {

// ---- the bike
TUNE(double, DOWN_FROM, 0.06); TUNE(double, DOWN_FULL, 0.2); TUNE(double, DOWN_FAST, 99); TUNE(double, DOWN_SLOW, 99);   // off (99): a top speed downhill when hands-off, m/s, from the first grade to the second; 18 and 10 give 48 instead of 65 km/h on the steepest streets, and no fewer falls
TUNE(double, UNDER_S, 0.1); TUNE(double, UP_V, 12); TUNE(double, ROOF_LEAST, 3.6); TUNE(double, PEEK_LIFT, 1.5);   // under the open ground: how long before he is raised, how fast, and from what height it is a roof; the most the camera rises for what is still ahead
TUNE(double, BIKE_BASE, 1.02); TUNE(double, WHEEL_R, 0.342);   // metres between the axles; the wheel
TUNE(double, CG_BEHIND_FRONT, 0.70); TUNE(double, CG_HIGH, 0.80);   // the weight with the rider back and low under braking: goes over the bars at CG_BEHIND_FRONT / CG_HIGH = 0.87 g
TUNE(double, MU_DRY, 0.92); TUNE(double, WET_PART, 0.60);   // tyre grip; what rain leaves of it
TUNE(double, MU_COBBLES, 0.78); TUNE(double, MU_GRAVEL, 0.62); TUNE(double, MU_GRASS, 0.55); TUNE(double, MU_DIRT, 0.68); TUNE(double, MU_SAND, 0.45);   // parts of it on other ground
TUNE(double, BRAKE_BUILD_S, 0.25); TUNE(double, BRAKE_LET_GO_S, 0.12);   // seconds for the brakes to bite fully, and to let go
TUNE(double, BRAKE_FRONT, 0.75); TUNE(double, BRAKE_REAR, 0.35);   // g, both levers pulled right in
TUNE(double, FEATHER, 0.95); TUNE(double, SLIDE_PART, 0.8);   // the front is eased this near its grip; a locked tyre's share of its grip
constexpr double AIR_K = 0.5 * 1.225 * 0.36 / 84;   // drag over mass (ride_model.hpp RideConfig)
TUNE(double, LEAN_MOST, 0.66); TUNE(double, LEAN_K, 60); TUNE(double, LEAN_D, 14);   // radians; the lean's spring
TUNE(double, TIGHTEST, 0.588); TUNE(double, WALK_V, 1.4); TUNE(double, LEAN_V, 3.0);   // 1/m, bars right over; under WALK_V the bars steer, over LEAN_V the lean does
// rolling resistance by the ground under the wheels, as a share of the weight (tarmac 0.004, ride_model.hpp CRR). 150 W on the flat: tarmac 29 km/h, setts 24, earth 23, gravel 21, lawn 16, sand 6
TUNE(double, ROLL_COBBLES, 0.013); TUNE(double, ROLL_GRAVEL, 0.02); TUNE(double, ROLL_DIRT, 0.016); TUNE(double, ROLL_GRASS, 0.035); TUNE(double, ROLL_SAND, 0.1); TUNE(double, ROLL_WET, 0.35);   // the last: so much more of it in rain, on soft ground
TUNE(double, ROLL_EASE_S, 0.35);   // seconds from one ground's to the next's
TUNE(double, COBBLE_BUMP, 0.007);   // metres
TUNE(double, KERB_LOSS, 0.9); TUNE(double, STEP_MOST, 0.32); TUNE(double, SEAM, 0.16); TUNE(double, DROP_MOST, 1.5);   // speed lost per metre of kerb climbed; higher is a wall; (a street's own pieces do not always meet: STEP_STREET, taken as a slope from SEAM up); deeper has a rail or is not ridden off
TUNE(double, HOP_LEAST, 1.7); TUNE(double, HOP_MOST, 3.1); TUNE(double, HOP_CROUCH_S, 0.35);   // m/s upwards, by how long the hop was held back
TUNE(double, DIVE, 0.07); TUNE(double, DIVE_K, 90); TUNE(double, DIVE_D, 13); TUNE(double, BOB_K, 150); TUNE(double, BOB_D, 14);   // radians a g; the springs of the arms and legs
// ---- walls
TUNE(double, BODY_R, 0.28); TUNE(double, SWEEP, 0.12);   // three circles along the bike; the longest step between two looks
TUNE(double, HEAD_ON, 0.70); TUNE(double, REBOUND, 0.15); TUNE(double, SCRAPE, 0.35);   // sine of the angle from which a wall stops the bike; what comes back; the friction along it
TUNE(double, STEP_BACK, 0.03); TUNE(double, FALL_AT, 4.5); TUNE(double, SHOVE_AT, 2.5); TUNE(double, SHOVED_S, 3);   // m/s into a wall: over it goes
// ---- nothing may hold him (the owner, 24 December): he rides an exercise bike with his eyes elsewhere. Pedalling and not getting on: the bike turns itself to the nearest way it can ride, whoever's hands are on the bars
TUNE(double, HELP_M, 1.0); TUNE(double, HELP_WIDE_M, 3.0); TUNE(double, HELP_WIDE_S, 3);   // metres that count as getting on; rocking about in so wide a place counts too, after so many seconds more
TUNE(double, HELP_NOSE_S, 0.6); TUNE(double, HELP_S, 1.4); TUNE(double, HELP_WALK_S, 3); TUNE(double, HELP_SOFT_S, 6.5);   // seconds: nose to something, or for no reason to be seen: help; walked through; moved softly onto the street
TUNE(double, HELP_FREE_M, 3.5); TUNE(double, HELP_MOST_S, 14); TUNE(double, SOFT_V, 3); TUNE(double, SOFT_FAR, 25); TUNE(double, SOFT_MOST, 10); TUNE(double, TRAIL_V, 5); TUNE(double, SET_BACK, 3); TUNE(int, TRAIL_MOST, 200);   // his own again after so many metres; the soft move's speed at the least, and from how far it is a jump
TUNE(bool, LOW_SLIDE, true); TUNE(double, LOW_LEAST, 1.5); TUNE(double, LOW_TURN, 0.12);   // low walls along drops: he slides along them, at least this fast (m/s), turned this far a step
TUNE(bool, WALL_SLIDE, true); TUNE(double, SLIDE_TURN, 3); TUNE(double, SLIDE_KEEP, 0.8); TUNE(double, SLIDE_FLIP, 0.3); TUNE(double, SLIDE_TRY, 0.6); TUNE(double, SLIDE_LEAST, 0.3);   // the same at every wall, rise and drop that stands still, nobody falls there: rad/s he turns along it; s he keeps to the side he chose; s without a way on that side before he takes the other
TUNE(double, FALL_PERSON, 7);   // m/s into a wall with hands on the bars: only a hard hit throws him; slower ones stop or slide
TUNE(double, CAR_FROM_V, 4.5); TUNE(double, CAR_DEC, 1.8); TUNE(double, CAR_ROOM, 3); TUNE(double, CAR_SLOW, 2.5); TUNE(double, CAR_SIDE, 0.6); TUNE(double, CAR_FAR, 60); TUNE(double, CAR_TICK, 0.1);   // hands off: cars on its way are braked for from here on, this gently (m/s2), to this many metres, never under CAR_SLOW (the rest is `round`'s and the leader's)
// ---- the hands
TUNE(double, HANDS_OFF_S, 2.5); TUNE(double, HANDS_EASE_S, 0.8); TUNE(double, BARS_IN, 5); TUNE(double, BARS_BACK, 7);   // seconds to the bike's own steering, and into it; the bars' speed, 1/s
TUNE(double, BACKWARDS_V, 1.0); TUNE(double, BACK_FROM, 0.3);   // m/s walked backwards by hand; slower than this counts as standing
TUNE(double, BARS_DRAWN, 0.3); TUNE(double, PERSON_LEAN, 0.55); TUNE(double, PIVOT, 1.5);   // radians at full steering; rad/s, a foot down and the bike turned round it
// ---- steering itself
TUNE(double, LOOK_S, 0.95); TUNE(double, LOOK_LEAST, 3.2); TUNE(double, LOOK_MOST, 13); TUNE(double, LOOK_STEP, 1.5); TUNE(double, PILOT_SIDE, 2.6);   // the point chased: seconds and metres ahead; m/s2 sideways it takes
TUNE(double, FAR_OFF, 3.5); TUNE(double, NAV_WAIT, 9);   // metres from its line: look again where the streets are; behind the Navigator: set it down again
TUNE(double, STUCK_S, 1.6); TUNE(double, BACK_S, 1.3); TUNE(double, BACK_V, 0.9); TUNE(double, UNSTUCK_M, 8); TUNE(int, SEARCH_AFTER, 2); TUNE(int, WALK_AFTER, 5); TUNE(double, WALK_S, 5); TUNE(double, JOIN_V, 3.4); TUNE(double, JOIN_MOST_S, 40); TUNE(double, RESCUE_S, 45); TUNE(double, STEEPEST, 0.32); TUNE(double, SHAFT, 1); TUNE(double, SUNK, 1); TUNE(double, SUNK_S, 0.3); TUNE(double, TRAP_S, 0.5); TUNE(double, OFF_LEVEL, 1.3); TUNE(double, LIFT_V, 3); TUNE(double, CIRCLED, 9);
TUNE(double, SEARCH_CELL, 1.0); constexpr int SEARCH_NEAR = 40, SEARCH_FAR = 110;   // cells either way
TUNE(double, ROUND_R, 0.5); TUNE(double, ROUND_MOST, 5); TUNE(double, SEE_S, 1.5); TUNE(double, PASS_R, 0.75); TUNE(double, WAIT_S, 4); TUNE(double, STOP_G, 3.2);   // metres kept from what stands in the way, and how far aside it goes for it
TUNE(double, LEVEL_GAP, 2.2);   // metres: a street further over or under is another level

// ---- the camera: 0 the rider's eyes, 1 close behind, 2 far behind
struct CamRig { double back, up, ahead, aim; };
inline CamRig CAM_CLOSE{3.4, 1.95, 7, 1.45}, CAM_FAR{7.5, 3.5, 9, 1.9};
TUNE_AT(CAM_CLOSE, back); TUNE_AT(CAM_CLOSE, up); TUNE_AT(CAM_CLOSE, ahead); TUNE_AT(CAM_CLOSE, aim); TUNE_AT(CAM_FAR, back); TUNE_AT(CAM_FAR, up); TUNE_AT(CAM_FAR, ahead); TUNE_AT(CAM_FAR, aim);   // the close view and the far one: metres behind, up, how far ahead it looks and how high
TUNE(double, AIM_STEP, 2); TUNE(double, AIM_RISE, 0.5); TUNE(double, AIM_JUMP, 0.5);   // the ground ahead that the camera looks at is followed in steps this long: more than this rise over run and this much of a jump is another level (the water under a bridge, the street below a roof), not the way on
TUNE(double, CAM_FLOOR, 0.45); TUNE(double, MAP_WINS, 2.5);   // metres: the camera over the ground at least; the ride graph's height off the map's street by less than this is an error, by more a deck
TUNE(double, CAM_CLEAR_S, 2); TUNE(double, CAM_CLEAR_MOST_S, 30); TUNE(double, CAM_FORGET_S, 60); TUNE(double, CAM_EASE, 3.2); TUNE(double, CAM_BLOCK_S, 0.12); TUNE(double, CAM_PROBE, 0.35); TUNE(double, CAM_SKIN, 0.35); TUNE(double, CAM_HEAD, 1.5); TUNE(double, CAM_TIGHT, 1.1);

// the calm camera (24 December): it knows a second or two before what will hide him, and glides in, under or up; the rider's own eyes only when they are asked for
TUNE(double, CAM_CALM, 1); TUNE(double, ARM_LEAST, 1.7); TUNE(double, ARM_STEPS, 7); TUNE(double, ARM_UP, 0.12);   // 0: as before; metres behind him at the nearest, and how many places between there and the chosen view; metres higher for each metre nearer than the close view
TUNE(double, PEEK_S, 0.8); TUNE(double, ARM_IN_S, 0.45); TUNE(double, ARM_OUT_S, 1.6); TUNE(double, ARM_WAIT_S, 1.5); TUNE(double, EYE_LIFT_S, 0.5);   // two looks ahead, this many seconds apart; how long it takes in, out again, how long clear before that; up and down
TUNE(double, EYE_LOW, 2.05); TUNE(double, EYE_OVER, 1.1); TUNE(double, ROAD_AHEAD, 8); TUNE(double, LEAF_MOST, 0.4);   // metres: the eye at its lowest under leaves; over the ground behind him; the piece of road that must be seen; leaves that one sees through
TUNE(double, TURN_S, 0.42); TUNE(double, TURN_MOST, 1.1); TUNE(double, STEP_S, 0.3); TUNE(double, AIM_S, 0.45);   // how long it takes to swing round after him, rad/s at most; to follow the ground under him, and the ground ahead
TUNE(double, ARM_WALL, 0.8);   // metres behind him with a wall at his back
TUNE(double, SIDE_M, 0.9); TUNE(double, SIDE_S, 0.7);   // metres to the side of a trunk that stands in line, and how long that takes
TUNE(double, CAM_TICK, 0.1); TUNE(double, WALL_IN, 9);   // seconds between two looks round; m/s, the quickest way in when a wall does stand between

struct MovingBox { sim::Box box; double vx = 0, vz = 0; };
struct Passer { double x = 0, z = 0, vx = 0, vz = 0; };
struct FreeHit { double speed = 0; int side = 1; bool vehicle = false; };

/** the view that is fit to be seen: the chosen one or a closer one, back to it when it has been clear for a while */
class FreeCamera {
 public:
  int chosen = 2, view = 2; long switches = 0; double blockedS = 0, insideS = 0, headS = 0;   /* headS: his own head in the leaves: no view is better */ 
  double heading = 0, blend = 1, y = 0, side = 0, aimY = 0; bool set = false;
  Vec3 eye, target;
  std::function<void(const char*, double)> camNote;
  static bool open(FreeWorld& w, const Vec3& a, const Vec3& b, double* upTo = nullptr) {   // from a to b, the end with some air round it
    const double dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z, L = std::sqrt(dx * dx + dy * dy + dz * dz); const int n = std::max(1, (int)std::ceil((L + CAM_SKIN) / CAM_PROBE));
    for (int i = 1; i <= n; i++) { const double k = std::min(L + CAM_SKIN, i * CAM_PROBE) / std::max(L, 1e-6); if (w.blocks(a.x + dx * k, a.y + dy * k, a.z + dz * k)) { if (upTo) *upTo = std::max(0.0, ((i - 1) * CAM_PROBE - CAM_SKIN) / std::max(L, 1e-6)); return false; } }
    if (upTo) *upTo = 1; return true;
  }
  static double glide(double x, double to, double& v, double time, double dt) {   // a critically damped spring: no jump in place or speed
    const double w = 2 / std::max(1e-3, time), q = w * dt, e = 1 / (1 + q + 0.48 * q * q + 0.235 * q * q * q), d = x - to, t = (v + w * d) * dt; v = (v - w * t) * e; return to + (d + t) * e;
  }
  static CamRig rigOf(double back) { const double k = std::clamp((back - CAM_CLOSE.back) / (CAM_FAR.back - CAM_CLOSE.back), 0.0, 1.0), over = std::max(0.0, CAM_CLOSE.back - back); auto mix = [&](double a, double b) { return a + (b - a) * k; }; return {back, mix(CAM_CLOSE.up, CAM_FAR.up) + over * ARM_UP, mix(CAM_CLOSE.ahead, CAM_FAR.ahead), mix(CAM_CLOSE.aim, CAM_FAR.aim)}; }
  /** is he, and the road before him, to be seen from an eye this far behind and this high, when he is at p */
  /** the lowest the eye may be: the ground, but the floor he rides on when he is under the ground himself (a tunnel, a cut) */
  static double floorOf(FreeWorld& w, const Vec3& e, double hisY, bool under) { const double f = w.floorAt(e.x, e.y, e.z); return under ? std::min(f, std::max(hisY - 1, w.floorAt(e.x, hisY + 1.2, e.z))) : f; }
  static bool sees(FreeWorld& w, const Vec3& p, double fx, double fz, double back, double up, double aheadY, bool thin = false, bool under = false) {
    const Vec3 head{p.x, p.y + CAM_HEAD, p.z}; Vec3 e{p.x - fx * back, p.y + up, p.z - fz * back}; e.y = std::max(e.y, floorOf(w, e, p.y, under) + EYE_OVER); const double dx = e.x - head.x, dy = e.y - head.y, dz = e.z - head.z, L = std::sqrt(dx * dx + dy * dy + dz * dz); const int n = std::max(2, (int)std::ceil((L + CAM_SKIN) / CAM_PROBE)); double leaves = 0; if (thin && w.post(head.x, head.z, e.x, e.z, std::min(head.y, e.y))) return false;
    for (int i = 1; i <= n; i++) { const double k = std::min(L + CAM_SKIN, i * CAM_PROBE) / L, x = head.x + dx * k, y = head.y + dy * k, z = head.z + dz * k; if (w.hard(x, y, z)) return false; if (w.veil(x, y, z) && ((leaves += CAM_PROBE) > LEAF_MOST || i >= n - 1)) return false; }
    const Vec3 r{p.x + fx * ROAD_AHEAD, aheadY + 0.8, p.z + fz * ROAD_AHEAD}; const double M = back + ROAD_AHEAD; const int m = (int)std::ceil(M / 0.5); leaves = 0;
    for (int i = 1; i < m; i++) { const double k = (double)i / m; if (w.veil(e.x + (r.x - e.x) * k, e.y + (r.y - e.y) * k, e.z + (r.z - e.z) * k) && (leaves += 0.5) > LEAF_MOST) return false; }
    return true;
  }
  void calm(double dt, FreeWorld& w, Point at, double groundY, double bikeHeading, double aheadY, double speed) {
    const bool fresh = !set || std::hypot(at.x - lastAt.x, at.z - lastAt.z) > 12 || lastChosen != chosen; const bool put = !set || std::hypot(at.x - lastAt.x, at.z - lastAt.z) > 12; lastAt = at; if (put) { heading = bikeHeading; y = groundY; aimY = aheadY; headV = yV = aimV = 0; set = true; }
    { const double h = glide(0, wrap(bikeHeading - heading), headV, TURN_S, dt), H = TURN_MOST * dt; headV = std::clamp(headV, -TURN_MOST, +TURN_MOST); heading = wrap(heading + std::clamp(h, -H, H)); } y = glide(y, groundY, yV, STEP_S, dt); aimY = glide(aimY, aheadY, aimV, AIM_S, dt); if (std::fabs(groundY - y) > 3) y = groundY, yV = 0;
    slowFor = std::fabs(speed) < 1.5 ? slowFor + dt : 0; const bool thin = slowFor > 0.7;   // (standing, or nearly: then a trunk between them stays there)
    const double fx = std::sin(heading), fz = std::cos(heading), most = chosen >= 2 ? CAM_FAR.back : CAM_CLOSE.back, grade = std::clamp((aheadY - groundY) / 12, -0.5, 0.5); clock += dt; view = chosen; lastChosen = chosen; const bool under = w.floorAt(at.x, 1e6, at.z) > y + 1.5;
    if (fresh || clock - looked >= CAM_TICK) {   // the furthest place, at its own height or under the leaves, from which he is seen now and in a moment
      looked = clock; const int N = std::max(2, (int)ARM_STEPS); double b = ARM_LEAST, u = rigOf(ARM_LEAST).up; bool found = false;
      for (int i = 0; i < N && !found; i++) { const double B = most + (ARM_LEAST - most) * i / (N - 1), U = rigOf(B).up; for (int j = 0; j < 3 && !found; j++) { const double V = j == 0 ? U : j == 1 ? (U + EYE_LOW) / 2 : EYE_LOW; if (j && U - EYE_LOW < 0.25) break; bool ok = true;
        for (int t = 0; t < 3 && ok; t++) { const double d = std::max(0.0, speed) * PEEK_S * t; ok = sees(w, {at.x + fx * d, y + grade * d, at.z + fz * d}, fx, fz, B, V, (t ? y + grade * (d + ROAD_AHEAD) : aimY), thin && !t, under); } if (ok) { b = B; u = V; found = true; } } }
      auto stands = [&](double sd) { for (int t = 0; t < 3; t++) { const double d = std::max(0.0, speed) * PEEK_S * t, hx = at.x + fx * d, hz = at.z + fz * d; if (w.post(hx, hz, hx - fx * b + fz * sd, hz - fz * b - fx * sd, y + grade * d + CAM_HEAD)) return true; } return false; };   // a trunk on the line: half a pace to the side, slowly
      if (stands(sideTo)) { for (double sd : {0.0, SIDE_M, -SIDE_M}) if (sd != sideTo && !stands(sd) && !w.hard(at.x - fx * b + fz * sd, y + u, at.z - fz * b - fx * sd)) { sideTo = sd; break; } sideFor = 0; } else if ((sideFor += CAM_TICK) > ARM_WAIT_S && !stands(0)) sideTo = 0;
      const bool better = b > armTo + 0.05 || u > upTo_ + 0.05; if (!better || fresh) { armTo = b; upTo_ = u; clearFor = 0; bestB = most; bestU = 9; } else { clearFor += CAM_TICK; bestB = std::min(bestB, b); if (bestB == b) bestU = u; if (clearFor >= ARM_WAIT_S) { armTo = bestB; upTo_ = bestU; clearFor = 0; bestB = most; } }   // (nearer or lower at once, back out when it has been clear for a while, and only as far as it was all that time)
    }
    if (put) { arm = armTo; rise = upTo_; armV = riseV = liftV = lift = sideV = 0; side = sideTo; }
    arm = glide(arm, armTo, armV, armTo < arm ? ARM_IN_S : ARM_OUT_S, dt); rise = glide(rise, upTo_, riseV, upTo_ < rise ? ARM_IN_S : ARM_OUT_S, dt); arm = std::max(ARM_WALL, arm);
    const Vec3 head{at.x, y + CAM_HEAD, at.z}; auto eyeAt = [&](double b) { const double sd = side * std::min(1.0, b / ARM_LEAST); return Vec3{at.x - fx * b + fz * sd, y + rise, at.z - fz * b - fx * sd}; }; side = glide(side, sideTo, sideV, SIDE_S, dt); eye = eyeAt(arm);
    { const double L = std::hypot(arm, rise - CAM_HEAD); const int n = std::max(2, (int)std::ceil((L + 0.2) / 0.3)); double free = 1; for (int i = 1; i <= n; i++) { const double k = std::min(1.0 + 0.2 / L, i * 0.3 / L), hy = head.y + (eye.y - head.y) * k, hx = at.x + (eye.x - at.x) * k, hz = at.z + (eye.z - at.z) * k; if (w.hard(hx, hy, hz) && hy > floorOf(w, {hx, hy, hz}, y, under) + 0.1) { free = std::max(0.0, (i - 1) * 0.3 / L - 0.2 / L); break; } }   // a wall between all the same (a corner): in quickly, but not in one step
      const double to = std::max(ARM_WALL, arm * free); if (free < 1 && to < arm) { const double was = arm; arm = std::max(to, arm - WALL_IN * dt); armV = std::min(armV, (arm - was) / dt * 0.5); eye = eyeAt(arm); blockedS += dt; } }
    { double want = std::max(0.0, floorOf(w, eye, y, under) + EYE_OVER - eye.y); if (!under) for (int t = 1; t <= 2; t++) { const double d = std::clamp(speed * PEEK_S / 2, 0.0, 6.0) * t; const Vec3 e{eye.x + fx * d, eye.y + grade * d, eye.z + fz * d}; want = std::max(want, std::min(PEEK_LIFT, floorOf(w, e, y + grade * d, false) + EYE_OVER - e.y)); }   // (and where it will be in a moment: up in time, not by a jerk)
      lift = glide(lift, want, liftV, EYE_LIFT_S, dt); eye.y += std::max(0.0, lift); const double low = floorOf(w, eye, y, under) + CAM_FLOOR; if (eye.y < low) { eye.y = low; lifts++; } }
    if (w.hard(eye.x, eye.y, eye.z)) {   // the last guard: in a wall the glide has no say, along the line to his head until the eye is out, in this very frame
      const Vec3 far = eye; const double L = std::max(0.1, std::hypot(far.x - head.x, far.y - head.y, far.z - head.z)); for (double k = 1 - 0.1 / L;; k -= 0.1 / L) { k = std::max(0.0, k); eye = {head.x + (far.x - head.x) * k, head.y + (far.y - head.y) * k, head.z + (far.z - head.z) * k}; if (k <= 0 || !w.hard(eye.x, eye.y, eye.z)) { arm = std::max(+ARM_WALL, arm * k); armV = std::min(armV, 0.0); break; } }
    }
    const CamRig r = rigOf(arm); target = {at.x + fx * r.ahead, aimY + r.aim, at.z + fz * r.ahead}; k_ = blend = std::clamp((arm - CAM_CLOSE.back) / (CAM_FAR.back - CAM_CLOSE.back), 0.0, 1.0); tight = false; wasSeen = view; if (w.hard(eye.x, eye.y, eye.z)) { insideS += dt; if (camNote) camNote(w.hard(head.x, head.y, head.z) ? "head too" : "eye", arm); }
  }
  void step(double dt, FreeWorld& w, Point at, double groundY, double bikeHeading, double aheadY, double speed = 0) {
    if (CAM_CALM > 0.5 && chosen >= 1) { calm(dt, w, at, groundY, bikeHeading, aheadY, speed); return; }
    if (!set) { heading = bikeHeading; y = groundY; aimY = aheadY; view = chosen; blend = chosen == 2 ? 1 : 0; set = true; }
    heading += wrap(bikeHeading - heading) * std::min(1.0, dt * 4.5); y += (groundY - y) * std::min(1.0, dt * 6); aimY += (aheadY - aimY) * std::min(1.0, dt * 6); if (std::fabs(groundY - y) > 3) y = groundY;
    const double fx = std::sin(heading), fz = std::cos(heading); Vec3 head{at.x, y + CAM_HEAD, at.z}; for (int i = 0; i < 5 && w.blocks(head.x, head.y, head.z); i++) head.y += 0.4; const bool headIn = w.blocks(head.x, head.y, head.z); if (headIn) { head.y = y + CAM_HEAD; headS += dt; }   // (climbing out of a step in the ground)
    auto eyeOf = [&](const CamRig& r) { return Vec3{at.x - fx * r.back, y + r.up, at.z - fz * r.back}; };
    const bool farOk = chosen >= 2 && open(w, head, eyeOf(CAM_FAR)), closeOk = chosen >= 1 && (farOk || open(w, head, eyeOf(CAM_CLOSE)));
    const int fit = farOk ? 2 : closeOk ? 1 : 0, want = std::min(chosen, fit); clock += dt;
    picked = chosen != lastChosen; if (chosen != lastChosen) { lastChosen = chosen; if (view != want) view = want; clearFor = 0; shut = 0; need = CAM_CLEAR_S; }
    if (want < view) { shut += dt; clearFor = 0; if (shut > CAM_BLOCK_S) { need = clock - backAt < CAM_FORGET_S ? std::min(CAM_CLEAR_MOST_S, need * 2) : CAM_CLEAR_S; view = want; switches++; shut = 0; } }   // (soon shut again after it came back: it waits longer the next time)
    else { shut = 0; if (want > view) { clearFor += dt; low = clearFor <= dt ? want : std::min(low, want); if (clearFor > need) { view = low; switches++; clearFor = 0; backAt = clock; } } else clearFor = 0; }
    if (view < chosen) blockedS += dt;
    const double goal = view >= 2 ? 1 : 0; blend += (goal - blend) * std::min(1.0, dt * CAM_EASE); const double k = blend * blend * (3 - 2 * blend);
    auto mix = [&](double a, double b) { return a + (b - a) * k; }; const CamRig r{mix(CAM_CLOSE.back, CAM_FAR.back), mix(CAM_CLOSE.up, CAM_FAR.up), mix(CAM_CLOSE.ahead, CAM_FAR.ahead), mix(CAM_CLOSE.aim, CAM_FAR.aim)};
    eye = eyeOf(r); double upTo = 1; if (!open(w, head, eye, &upTo)) { pull = std::min(pull, upTo); } else pull += (1 - pull) * std::min(1.0, dt * CAM_EASE);   // while the view changes, and between two looks: along the line to the head, at once
    { const Vec3 far = eye; double p = std::min(pull, upTo); auto put = [&] { eye = {head.x + (far.x - head.x) * p, head.y + (far.y - head.y) * p, head.z + (far.z - head.z) * p}; }; put(); while (p > 0 && w.blocks(eye.x, eye.y, eye.z)) { p = p > 0.06 ? p - 0.05 : 0; pull = p; put(); } if (!headIn && w.blocks(eye.x, eye.y, eye.z)) insideS += dt;
      const double off = p * std::sqrt((far.x - head.x) * (far.x - head.x) + (far.y - head.y) * (far.y - head.y) + (far.z - head.z) * (far.z - head.z)); roomy = off > CAM_TIGHT * 1.6 ? roomy + dt : 0; if (off < CAM_TIGHT) tight = true; else if (roomy > CAM_CLEAR_S / 2) tight = false;
      const int now = seen(); if (now != wasSeen) { if (wasSeen >= 0 && !picked) changes++; wasSeen = now; } }   // (tight: so near the head that only the rider's own eyes will do)
    { const double low = w.floorAt(eye.x, eye.y, eye.z) + CAM_FLOOR; if (eye.y < low) { eye.y = low; lifts++; } }   // the last guard, whatever went wrong before: never under the ground
    target = {at.x + fx * r.ahead, aimY + r.aim, at.z + fz * r.ahead}; k_ = k;
  }
  bool tight = false, picked = false; int wasSeen = -1; double roomy = 0; long changes = 0, lifts = 0;   // changes: of what is drawn, but for those asked for
  int seen() const { return tight ? 0 : view; }   // what to draw
  double back() const { return CAM_CLOSE.back + (CAM_FAR.back - CAM_CLOSE.back) * k_; }
 private:
  Point lastAt; double sideTo = 0, sideV = 0, sideFor = 0, headV = 0, yV = 0, aimV = 0, slowFor = 0, looked = -1e9, armTo = 7.5, upTo_ = 3.5, arm = 7.5, rise = 3.5, armV = 0, riseV = 0, lift = 0, liftV = 0, bestB = 9, bestU = 9;
  int lastChosen = 2, low = 2; double clearFor = 0, shut = 0, need = CAM_CLEAR_S, clock = 0, backAt = -1e9, pull = 1, k_ = 1;
};

class FreeRider {
 public:
  Navigator& nav; const RideGraph& rides; RiderFrame& frame; FreeWorld& world; FreeCamera cam;
  // ---- the hands: held values; hop: true while the button is down
  double steer = 0, brake = 0; bool hop = false, back = false;   // back: brakes while it rolls on, then walks backwards, steering as ever; so do the brakes pressed anew at a standstill
  double wet = 0;   // 0..1
  std::function<void(double x, double z, double r, std::vector<MovingBox>& out)> bodies;   // what stands and moves near: vehicles
  std::function<void(double x, double z, double r, std::vector<Passer>& out)> people;       // who walks near: the bike's own steering goes round them, or waits
  std::function<void(const FreeHit&)> onHit;                                              // a wall or a vehicle met faster than FALL_AT
  std::function<double(double, double)> heightAt;
  std::function<void(const char*)> note;                                                  // (tests: what it did about being stuck)
  // ---- the body
  double x = 0, z = 0, y = 0, heading = 0, v = 0, lean = 0, leanV = 0, yaw = 0, bars = 0, press = 0, slip = 0, skid = 0, dive = 0, diveV = 0, bob = 0, bobV = 0, slope = 0;
  double yF = 0, yR = 0, vF = 0, vR = 0; bool air = false, seated = false; double airT = 0;
  enum Mode { Person, Follow, Join, Back, Walk } mode = Follow;
  struct Stats { long spared = 0, through = 0, hits = 0, falls = 0, seats = 0, searches = 0, notFound = 0, backs = 0, walks = 0, handovers = 0, reverts = 0, rescues = 0, raised = 0, helps = 0, softs = 0, trails = 0, across = 0; double stepMost = 0, stepX = 0, stepZ = 0; double personS = 0, joinS = 0, stuckMax = 0, airMax = 0; } stats;

  FreeRider(Navigator& n, const RideGraph& g, RiderFrame& f, FreeWorld& w) : nav(n), rides(g), frame(f), world(w), grid(rideGrid(g.columns)) { w.open = [this](double px, double pz, double py, double shrink, double widest) { return onStreet(px, pz, py, shrink, widest); };
    w.covered = [this](double px, double pz, double py) { for (const Raised& r : raised) { if (!r.in) continue; const double dx = r.bx - r.ax, dz = r.bz - r.az, L2 = dx * dx + dz * dz, u = L2 > 0 ? std::clamp(((px - r.ax) * dx + (pz - r.az) * dz) / L2, 0.0, 1.0) : 0, q = r.ya + (r.yb - r.ya) * u; if (std::hypot(px - r.ax - dx * u, pz - r.az - dz * u) < r.half + 1 && py > q - 1 && py < q + 6) return true; } return false; };
    w.level = [this](double px, double pz, double most, double& y) { bool got = false; for (const Raised& r : raised) { const double dx = r.bx - r.ax, dz = r.bz - r.az, L2 = dx * dx + dz * dz, u = L2 > 0 ? std::clamp(((px - r.ax) * dx + (pz - r.az) * dz) / L2, 0.0, 1.0) : 0; if (std::hypot(px - r.ax - dx * u, pz - r.az - dz * u) > r.half) continue; const double q = r.ya + (r.yb - r.ya) * u + pastEnd(r.ax, r.az, r.bx, r.bz, r.ya, r.yb, px, pz); if (q <= most && (!got || q > y)) { y = q; got = true; } } return got; }; }
  bool person() const { return mode == Person; }
  bool spareHandsOff = true; bool insideBox = false;   // (hands-off nothing fells it; whether the bike's middle is inside a car now)
  /** the Navigator on a piece as good as upright (Salesforce Park's lift: 18 m up in 2) */
  bool shaft() const { const RideEdge& e = nav.edge(); return e.hasHeights && e.heights.size() > 1 && std::fabs(e.heights.back() - e.heights.front()) > SHAFT * std::max(0.5, e.length); }
  bool carried = false;
  void touch() { quiet = 0; }                    // (a hand on the bars with nothing to steer: pedalling harder does not count, it is what a trainer does all the time)

  /** the body set down where the Navigator is (the start, a jump, off a tram) */
  void place() {
    const Smoothed s = nav.smoothed(); x = s.point.x; z = s.point.z; heading = s.heading; raise(); shoved = 0; const double ey = nav.elevation().y; const Point in = level(nav, {x, z}); x = in.x; z = in.z;
    const FreeGround g = world.ground(x, z, (nav.edge().hasHeights ? ey : heightAt ? heightAt(x, z) : 0) + 0.3);
    y = yF = yR = g.ok ? g.y : ey; v = std::min(v, 0.0); lean = leanV = yaw = bars = press = slip = skid = dive = diveV = bob = bobV = vF = vR = 0; air = false; seated = true; mode = Follow; path.clear(); stuck = 0; tries = 0; softly = helping = false; helped = 0; slowT = wideT = 0; avoid.clear(); trail.clear(); goodX = x; goodZ = z; goodY = y; walledT = sunkT = trapT = 0; buried = false; wasX = x; wasZ = z; mine(); cam.set = false;
  }

  FrameOut step(const FrameIn& f) {
    const double dt = f.dt; hits_ = 0; bump_ = 0;
    if (!seated || moved()) place();
    if (f.onBoard) { FrameOut o = frame.step(f); seated = false; o.view = -1; return o; }   // aboard: the rail's own frame and camera; the body is set down where they get off
    if (shaft() && quiet >= HANDS_OFF_S && mode != Person) { FrameOut o = frame.step(f); v = o.state.speed; o.view = -1; carried = true; if (!shaft()) { place(); carried = false; } return o; }   // a lift: carried like aboard, no wheel climbs it
    if (carried) { place(); carried = false; }
    const Junction junction = nav.next(); frame.guide(f.now, junction);
    Ride& ride = frame.ride; if (v > 0.01 && ride.speed() == 0) v = 0; else if (v > ride.speed() * ride.speedup + 0.02) v = ride.speed() * ride.speedup;   // (halted by a collision; capped beside a car let through)

    // whose hands
    if (brake > 0 && !braked) backing = std::fabs(v) < BACK_FROM; if (brake <= 0) backing = false; braked = brake > 0; const bool reverse = !f.hold && (backing || (back && v < BACK_FROM));   // (a level hand: standing before the press, not after it)
    const bool input = steer != 0 || brake > 0 || hop || back; quiet = input ? 0 : quiet + dt;
    if (helping) { helpT += dt; if (f.hold || brake > 0 || back || hop || helpT > HELP_MOST_S || (std::hypot(x - helpAt.x, z - helpAt.z) > HELP_FREE_M && mode != Walk)) { helping = false; if (input && mode != Follow) path.clear(); } else quiet = std::max(quiet, HANDS_OFF_S); }
    if (f.hold) quiet = std::max(quiet, 0.0);
    if (quiet < HANDS_OFF_S) { if (mode != Person) { mode = Person; path.clear(); ease = 0; } stats.personS += dt; }
    else if (mode == Person) { mode = Follow; ease = 0; stuck = 0; tries = 0; stats.handovers++; takeOver(); }
    const bool own = mode != Person; ease = std::min(1.0, ease + dt / HANDS_EASE_S);

    // the watts, through the rail's own model of them: corners and leaders only when the bike rides itself
    const RideEdge& edge = nav.edge(); const std::optional<std::string> sf = f.surfaceOf ? f.surfaceOf(nav.mapEdgeId()) : std::nullopt; const std::string surface = sf ? *sf : edge.surface;
    double radius = INFINITY; if (own && mode == Follow) { const Exit* chosen = resolve(junction.exits, nav.requested()); radius = junction.deadEnd ? 2.2 : chosen ? cornerRadius(chosen->angle) : INFINITY; }
    Measured measured; measured.power = f.power; RideState state; double push = 0, wantBrake = std::max(brake, back ? 1.0 : 0.0);
    std::optional<Leader> lead; if (own && !f.hold && mode != Walk) lead = f.leaderFn ? f.leaderFn() : f.leader;
    const double grade = own && edge.hasHeights ? nav.elevation().grade : std::clamp(std::tan(slope), -STEEPEST, STEEPEST), v0 = std::max(0.0, v);
    if (f.hold && frame.lastState) { state = *frame.lastState; state.speed = 0; v = 0; }
    else {
      ride.set(v0); state = ride.step(dt, measured, false, surface, grade, radius, junction.ahead, lead, edge.foot && own);
      const double a = (state.speed - v0) / dt, roll = -G * std::sin(slope) - (CRR(surface) * G + AIR_K * v0 * v0) * (v0 > 0.05);
      if (a < roll - 0.4 && v0 > 0.05) { wantBrake = std::max(wantBrake, -(a - roll) / (G * (BRAKE_FRONT + BRAKE_REAR))); push = roll; } else push = a;
      if (wantBrake > 0) push = std::min(push, roll);
      // the ground really under the wheels, over what the model took for the nearest street; pedalling still gets the bike along at a walk
      const FreeGround on = world.ground(x, z, y); const double own_ = CRR(surface), want = on.ok ? std::max(0.0, rollOf(on.footing, own_) - own_) : 0; soft += (want - soft) * std::min(1.0, dt / ROLL_EASE_S);
      if (v0 > 0.05) { const double floor = asking_(f) ? PUSH_SPEED : 0; push = std::max(push - soft * G, std::min(push, (floor - v0) / dt)); }
    }
    if (own && f.afterRide) f.afterRide();
    if (f.creeping && f.creeping()) ride.cap(1.5);

    // the bars
    double k = 0; bool pivot = false; const bool asking = !f.power || *f.power > 10 || *f.power < 0;
    if (!f.hold) {
      if (own) { double most = INFINITY; k = pilot(dt, most, pivot, asking, lead.has_value() && ride.limit == "leader"); if (grade < -DOWN_FROM) most = std::min(most, DOWN_FAST + (DOWN_SLOW - DOWN_FAST) * std::min(1.0, (-grade - DOWN_FROM) / (DOWN_FULL - DOWN_FROM))); if (v > most + 0.1) { push = std::min(push, 0.0); wantBrake = std::max(wantBrake, std::min(1.0, (v - most) / 2.5)); } else if (v > most) push = std::min(push, 0.0); bars = 0; }
      else { bars += std::clamp(steer - bars, -(steer == 0 ? BARS_BACK : BARS_IN) * dt, (steer == 0 ? BARS_BACK : BARS_IN) * dt); k = bars * std::min(TIGHTEST, G * std::tan(PERSON_LEAN) / std::max(0.5, v * v)); pivot = (against > 0.2 || nosed > 0) && std::fabs(v) < 0.8 && steer != 0 && !reverse; }
      if (mode == Back) { push = (-BACK_V - v) * 3; wantBrake = 0; if (v <= -BACK_V) push = 0; }
      if (state.reverse > 0 && !own) { push = (-state.reverse - v) * 3; wantBrake = 0; }
      if (reverse) { push = std::clamp((-BACKWARDS_V - v) * 4, -3.0, 3.0); wantBrake = 0; }
      const double v1 = v; if (softly) soften(dt); else sweep(dt, push, k, std::min(1.0, wantBrake), pivot); (void)v1;
    } else { v = 0; press = 0; k = 0; settle(dt); }
    gone += (std::hypot(x - goneX, z - goneZ) / dt - gone) * std::min(1.0, dt * 4); goneX = x; goneZ = z;   // how fast it really gets on
    against = hits_ ? against + dt : std::max(0.0, against - dt * 2); nosed = std::max(0.0, nosed - dt);

    // the Navigator, kept abeam
    std::vector<Id> crossed;
    if (!f.hold) { const Id was = nav.position().edgeId; if (softly) {} else if (mode == Person || mode == Join || mode == Walk) { if ((look -= dt) <= 0) { look = 0.15; seat(mode == Person ? 25 : 40, false); } } else crossed = track(dt); if (crossed.empty() && nav.position().edgeId != was) crossed.push_back(0); if (!crossed.empty() && crossed[0] == 0) crossed.clear(); frame.simSeconds += dt; if (v < 0.3 && mode == Follow) nav.sidestep(dt); }
    if (!f.hold) held(dt, asking_(f) && brake <= 0 && !back && !reverse && !hop, own && lead.has_value() && ride.limit == "leader");
    // whatever went wrong: a bike that has not got back to its line by itself in all this time is put on it
    { const Smoothed s = nav.smoothed(); if (!own || f.hold || (mode == Follow && std::hypot(s.point.x - x, s.point.z - z) < 4 && world.ground(x, z, y).ok)) awayT = 0; else awayT += dt; if (awayT > RESCUE_S || buried) { buried = false; awayT = 0; if (note) note("put back"); stats.rescues++; if (!softly) softStart(); } }
    mine();

    { const double m = std::hypot(x - wasX, z - wasZ); if (wasX < 1e17 && m > stats.stepMost) { stats.stepMost = m; stats.stepX = x; stats.stepZ = z; } wasX = x; wasZ = z; }   // (the furthest he was ever moved between two frames)
    ride.set(std::max(0.0, v)); state.speed = std::max(0.0, v); state.reverse = v < 0 ? -v : 0; state.braking = press > 0.05 && v > 0.1; if (state.braking) state.coasting = false; frame.lastState = state;
    FrameOut o; o.crossed = std::move(crossed); o.state = state; o.limit = ride.limit; o.at = {x, z}; o.heading = heading; o.lean = -lean; o.groundY = y; o.pose = {wrap(heading + slip), -lean, std::clamp(2.0 * std::atan(BIKE_BASE * (std::fabs(v) > 0.3 ? yaw / std::max(std::fabs(v), 1.5) : k)), -BARS_DRAWN, +BARS_DRAWN)};
    o.pitch = slope + dive; o.bob = bob; o.skid = skid; o.airborne = air; o.bump = bump_; o.walled = hits_ > 0; if (std::isfinite(radius)) o.radius = radius;
    const double fx = std::sin(cam.heading), fz = std::cos(cam.heading); cam.step(dt, world, {x, z}, y, heading, wayOn(fx, fz, 12), v);
    o.eye = cam.eye; o.target = cam.target; o.camHeading = cam.heading; o.camBack = cam.back(); o.camHeight = cam.eye.y; o.tuck = 0; o.view = cam.seen();
    frame.camHeading = cam.heading; frame.camHeight = cam.eye.y; frame.lastDrawn = RiderFrame::Drawn{x, z, heading}; frame.uTurn.reset();
    return o;
  }

 private:
  bool braked = false, backing = false;
  /** the height of the way on, d metres ahead: the ground followed step by step; where it breaks off (a parapet, a quay, a wall) as if the last of it went on */
  double wayOn(double fx, double fz, double d) {
    double h = y, grade = std::clamp(std::tan(slope), -STEEPEST, STEEPEST); if (air) grade = 0;
    for (double s = AIM_STEP; s <= d + 1e-6; s += AIM_STEP) { const FreeGround g = world.ground(x + fx * s, z + fz * s, h + 0.3); if (!g.ok || std::fabs(g.y - h) > AIM_RISE * AIM_STEP + AIM_JUMP) return h + grade * (d - s + AIM_STEP); grade = std::clamp((g.y - y) / s, -STEEPEST, STEEPEST); h = g.y; }
    return h;
  }
  double quiet = 1e9, ease = 1, look = 0, against = 0, stuck = 0, backT = 0, walkT = 0, joinT = 0, crouch = 0, axNow = 0, wobble = 0, bump_ = 0; int hits_ = 0, tries = 0; bool wasHop = false; Point stuckAt; size_t pathI = 0; std::vector<Point> path; std::vector<MovingBox> near;
  RideGrid grid; std::optional<Position> left_; bool leftRev = false;
  void mine() { left_ = nav.position(); }
  /** somebody else has put the Navigator elsewhere (a jump, a tram's stop, a saved place) */
  bool moved() const { if (!left_) return true; const Position& p = nav.position(); return p.edgeId != left_->edgeId || std::fabs(p.s - left_->s) > 0.5; }

  // ---- nothing holds him --------------------------------------------------------------------------------------------------------------------------
  bool helping = false, softly = false; double helpT = 0, slowT = 0, wideT = 0, softT = 0, waitT = 0; int helped = 0; Point helpAt, slowAt{1e18, 0}, wideAt{1e18, 0}; std::vector<Point> avoid;
  void held(double dt, bool asking, bool leader) {
    if (std::hypot(x - slowAt.x, z - slowAt.z) > HELP_M) { slowAt = {x, z}; slowT = waitT = 0; } if (std::hypot(x - wideAt.x, z - wideAt.z) > HELP_WIDE_M) { wideAt = {x, z}; wideT = 0; helped = 0; }
    if (avoid.size() && std::hypot(x - avoid[0].x, z - avoid[0].z) > 15) avoid.clear();
    if (!asking || leader || softly || (air && std::fabs(v) > 1)) return; const bool wait = mode != Person && waiting && waited < WAIT_S && waitT < WAIT_S; if (wait) { waitT += dt; return; }   // (behind a car, for somebody who walks past: that is no being stuck)
    slowT += dt; wideT += dt; const double t = std::max(slowT, wideT - HELP_WIDE_S); const bool nose = against > 0.2 || nosed > 0;
    if (helped == 0 && t > (nose ? HELP_NOSE_S : HELP_S)) help(1); else if (helped == 1 && t > HELP_WALK_S) help(2); else if (helped == 2 && t > HELP_SOFT_S) help(3);
  }
  void help(int stage) {
    stats.helps++; helped = stage; if (!helping) { helping = true; helpT = 0; helpAt = {x, z}; } if (note) note(stage == 1 ? "helped" : stage == 2 ? "helped through" : "moved softly"); const bool person = mode == Person;
    if (person) { mode = Follow; ease = 0; stuck = 0; tries = 0; stats.handovers++; quiet = HANDS_OFF_S; wayKept = false; } if (person || stage > 1) { seat(60, true); onward(); }
    if (stage == 1) { avoid.push_back({x + std::sin(heading) * 0.9, z + std::cos(heading) * 0.9}); if (!search()) { mode = Walk; walkT = WALK_S; } }
    else if (stage == 2) { const Smoothed s = nav.smoothed(); if (through(s.point) && search()) return; mode = Walk; walkT = WALK_S; path.clear(); stats.walks++; }
    else { softStart(); stats.softs++; }
  }
  /** does the straight way there go through a building */
  bool through(Point b) { return through(b, y); }
  bool through(Point b, double yb) { const double L = std::hypot(b.x - x, b.z - z); for (double d = 0.4; d < L; d += 0.4) if (world.solid(x + (b.x - x) * d / L, z + (b.z - z) * d / L, y + (yb - y) * d / L)) return true; return false; }
  /** his own last good places, a metre apart: the way back that is known to be free */
  struct Crumb { double x, z, y; }; std::vector<Crumb> trail; bool aimed = false; double lookT = 0, wasX = 1e18, wasZ = 0;
  void crumb() {
    if (trail.size()) { const double d = std::hypot(x - trail.back().x, z - trail.back().z); if (d < 1) return; if (d > SET_BACK) trail.clear(); }
    if ((int)trail.size() >= TRAIL_MOST) trail.erase(trail.begin(), trail.begin() + TRAIL_MOST / 4); trail.push_back({x, z, y});
  }
  /** the nearest street with no house between him and it; the Navigator is set down there */
  bool openStreet(double R) {
    struct Way { double score; Position p; Point at; double y; }; std::vector<Way> ways; const RideColumns& c = rides.columns;
    segments(x, z, R, [&](size_t i, double ax, double az, double bx, double bz) {
      const double dx = bx - ax, dz = bz - az, L2 = dx * dx + dz * dz; if (L2 <= 0) return; const double u = std::clamp(((x - ax) * dx + (z - az) * dz) / L2, 0.0, 1.0), qx = ax + dx * u, qz = az + dz * u, d = std::hypot(x - qx, z - qz); if (d > R) return;
      const size_t ei = edgeOfPoint(c, i); const RideEdge* e = rides.findEdge((Id)c.ids[ei]); if (!e || e->noBike || e->tunnel || e->kind == "steps") return; const size_t j = i - c.pOff[ei]; if (j >= e->points.size()) return;
      const double hy = e->hasHeights && j < e->heights.size() ? e->heights[j - 1] + (e->heights[j] - e->heights[j - 1]) * u : heightAt ? heightAt(qx, qz) : y; if (std::fabs(hy - y) > 1.5 + 0.35 * d) return;
      const double al = std::sin(heading) * dx + std::cos(heading) * dz; double s = 0; for (size_t k = 1; k < j; k++) s += distance(e->points[k - 1], e->points[k]);
      ways.push_back({d + std::fabs(hy - y) + (e->foot ? 4 : 0), {e->id, s + std::sqrt(L2) * u, e->oneway ? e->onewayBack : al < 0}, {qx, qz}, hy});
    });
    std::sort(ways.begin(), ways.end(), [](const Way& a, const Way& b) { return a.score < b.score; }); int tried = 0;
    for (const Way& w : ways) { if (tried++ > 30) break; if (through(w.at, w.y)) continue; nav.placeAt(w.p); mine(); if (through(level(nav, nav.smoothed().point), w.y)) continue; stats.seats++; return true; }
    return false;
  }
  void softStart() { softly = true; aimed = false; softT = lookT = 0; path.clear(); mode = Walk; walkT = WALK_S; if (trail.size() && std::hypot(trail.back().x - x, trail.back().z - z) > 8) trail.clear(); }
  /** the last resort: the bike glides onto a street's line, turning as it goes; with houses between, first back the way it came until a street lies open */
  void soften(double dt) {
    mode = Walk; walkT = WALK_S; awayT = 0; softT += dt; lean *= 1 - std::min(1.0, dt * 4); leanV = yaw = 0; vF = vR = 0; air = false;
    if (!aimed && softT >= lookT) { lookT = softT + 0.3; const bool in = world.solid(x, z, y); if ((!in || trail.empty()) && openStreet(SOFT_FAR)) aimed = true; else if (trail.empty()) { if (!openStreet(60)) { seat(60, true); stats.across++; if (note) note("glides across"); } aimed = true; } else if (softT <= dt * 1.5) { stats.trails++; if (note) note("back on his trail"); } }
    if (!aimed) {   // back along the trail
      double go = TRAIL_V * dt; while (go > 0 && trail.size()) { const Crumb& c = trail.back(); const double d = std::hypot(c.x - x, c.z - z); if (d <= go) { x = c.x; z = c.z; y = c.y; go -= d; trail.pop_back(); } else { x += (c.x - x) / d * go; z += (c.z - z) / d * go; y += (c.y - y) * go / d; go = 0; } }
      yF = yR = y; v = 0; goodX = x; goodZ = z; goodY = y; return;
    }
    const Smoothed s = nav.smoothed(); const Point to = level(nav, s.point); const double dx = to.x - x, dz = to.z - z, d = std::hypot(dx, dz), go = std::clamp(d / 1.5, +SOFT_V, +SOFT_MOST) * dt;
    if (d <= go + 0.05) { const double w = heading, wx = wasX, wz = wasZ; const bool set = cam.set; softly = false; helping = false; place(); cam.set = set; wasX = wx; wasZ = wz; if (std::fabs(wrap(w - heading)) > 0.5) heading = w; v = 2; onward(); return; }
    x += dx / d * go; z += dz / d * go; const double ey = nav.edge().hasHeights ? nav.elevation().y : heightAt ? heightAt(x, z) : y; y += (ey - y) * std::min(1.0, go / d); yF = yR = y; v = 2;
    heading = wrap(heading + std::clamp(wrap(s.heading - heading), -PIVOT * 1.5 * dt, PIVOT * 1.5 * dt)); goodX = x; goodZ = z; goodY = y;
  }
  // ---- the cars ahead
  double carMost = INFINITY, carT = 0; std::vector<MovingBox> cars;
  /** the speed at which every car on the bike's own way ahead can still be braked for: where the bike will be and where the car will be, second by second */
  double forCars(double dt) {
    if (v < CAR_FROM_V || !bodies) { carT = 0; return carMost = INFINITY; } if ((carT -= dt) > 0) return carMost; carT = CAR_TICK; carMost = INFINITY;
    const double R = std::min(CAR_FAR, 6 + v * 0.6 + v * v / (2 * CAR_DEC)); cars.clear(); bodies(x + std::sin(heading) * R / 2, z + std::cos(heading) * R / 2, R / 2 + 12, cars); if (cars.empty()) return carMost;
    Navigator p = nav; const Smoothed s0 = nav.smoothed(); const double off = (x - s0.point.x) * std::cos(s0.heading) - (z - s0.point.z) * std::sin(s0.heading);
    for (double d = 1.5; d <= R; d += 1.5) { const auto cr = p.advance(1.5, std::max(2.0, v)); if (!cr.empty() && (frame.route || frame.wander)) { const auto j = p.next(); if (const auto w = p.routeAt ? p.routeAt(j.nodeId) : std::nullopt) p.requestEdge(*w); }
      const Smoothed s = p.smoothed(); const double o = off * std::max(0.0, 1 - d / 10), fx = std::sin(s.heading), fz = std::cos(s.heading), px = s.point.x + fz * o, pz = s.point.z - fx * o, t = d / v;
      for (const MovingBox& m : cars) { const double bs = std::sin(m.box.heading), bc = std::cos(m.box.heading), dx = px - m.box.x - m.vx * t, dz = pz - m.box.z - m.vz * t; if (std::hypot(std::max(0.0, std::fabs(dx * bs + dz * bc) - m.box.halfLen), std::max(0.0, std::fabs(dx * bc - dz * bs) - m.box.halfWid)) > CAR_SIDE) continue;
        const double vl = std::max(0.0, m.vx * fx + m.vz * fz); if (vl >= v) continue; const double gap = d * (1 - vl / v); carMost = std::min(carMost, std::max(CAR_SLOW, vl + std::sqrt(2 * CAR_DEC * std::max(0.0, gap - CAR_ROOM)))); }
      if (carMost < INFINITY) break; }
    return carMost;
  }

  // ---- the body -----------------------------------------------------------------------------------------------------------------------------------
  double soft = 0;   // rolling resistance above the street's
  static bool asking_(const FrameIn& f) { return !f.power || *f.power > 10; }
  double rollOf(Footing f, double street) const { const double more = 1 + ROLL_WET * std::clamp(wet, 0.0, 1.0);
    switch (f) { case Footing::Cobbles: return ROLL_COBBLES; case Footing::Gravel: return ROLL_GRAVEL * more; case Footing::Dirt: return ROLL_DIRT * more; case Footing::Grass: return ROLL_GRASS * more; case Footing::Sand: return ROLL_SAND; default: return street; } }
  double grip(Footing f) const { const double part = f == Footing::Cobbles ? MU_COBBLES : f == Footing::Gravel ? MU_GRAVEL : f == Footing::Grass ? MU_GRASS : f == Footing::Dirt ? MU_DIRT : f == Footing::Sand ? MU_SAND : 1; return MU_DRY * part * (1 - (1 - WET_PART) * std::clamp(wet, 0.0, 1.0)); }
  bool stands(double px, double pz, double at, bool* deck = nullptr) { const FreeGround g = world.ground(px, pz, at); if (deck) *deck = g.deck; return g.ok && g.y < at + (g.street ? STEP_STREET : STEP_MOST) && g.y > at - DROP_MOST; }
  bool steepAt(double px, double pz, double at) { const FreeGround g = world.ground(px, pz, at); return g.ok && !g.deck && world.steep(px, pz, g.y); }
  /** either wheel on ground too steep for anything but a wall */
  bool onSteep(double px, double pz, double h, double at) { const double fx = std::sin(h) * BIKE_BASE / 2, fz = std::cos(h) * BIKE_BASE / 2; return steepAt(px + fx, pz + fz, at) || steepAt(px - fx, pz - fz, std::max(at, yF)); }
  /** can the bike be here: ground under both ends, no wall round its middle; off a deck only onto what continues it */
  bool fits(double px, double pz, double h, double at) {
    const double fx = std::sin(h) * BIKE_BASE / 2, fz = std::cos(h) * BIKE_BASE / 2; bool d1 = false, d0 = false; if (!stands(px + fx, pz + fz, at, &d1) || !stands(px - fx, pz - fz, std::max(at, yF), &d0)) return false;   // (the back follows where the front has climbed)
    if (deckNow && (!d1 || !d0)) { const FreeGround n = world.ground(px + fx, pz + fz, at); if (!n.street && n.y < at - 0.6) return false; }
    return !world.solid(px, pz, at) && !world.solid(px + fx, pz + fz, at);
  }
  /** a wheel over a fall deeper than anybody rides down: refused even to a bike that stands badly where it is (one that could not `fit` was let go anywhere, over a roof's edge too) */
  bool overDrop(double px, double pz, double h, double at) { const double fx = std::sin(h) * BIKE_BASE / 2, fz = std::cos(h) * BIKE_BASE / 2; for (int s = -1; s <= 1; s++) { const FreeGround g = world.ground(px + fx * s, pz + fz * s, at); if (g.ok && g.y < at - DROP_MOST) return true; } return false; }
  bool deckNow = false;
  void settle(double dt) { const FreeGround g = world.ground(x, z, y + 0.1); if (g.ok) { y += (g.y - y) * std::min(1.0, dt * 8); yF = yR = y; } vF = vR = 0; air = false; lean += (0 - lean) * std::min(1.0, dt * 5); leanV = 0; dive *= 1 - std::min(1.0, dt * 6); bob *= 1 - std::min(1.0, dt * 6); skid = 0; yaw = 0; axNow = 0; slip *= 0.8; }

  void sweep(double dt, double push, double k, double wantBrake, bool pivot) {
    raise(); near.clear(); shoved = std::max(0.0, shoved - dt); if (bodies && shoved <= 0) bodies(x, z, 6 + std::fabs(v) * dt, near);
    const int n = std::max((int)std::ceil(dt * 120 - 1e-9), (int)std::ceil(std::fabs(v) * dt / SWEEP)); const double h = dt / n; if (hop && !air) crouch = std::min(HOP_CROUCH_S, crouch + dt);
    const bool jump = !hop && wasHop && !air; wasHop = hop; if (jump) { const double up = HOP_LEAST + (HOP_MOST - HOP_LEAST) * crouch / HOP_CROUCH_S; vF = vR = up; yF += 0.03; yR += 0.03; air = true; crouch = 0; bobV += 0.5; }
    for (int i = 0; i < n; i++) sub(h, push, k, wantBrake, pivot, (i + 1) * h);
  }

  void sub(double h, double push, double k, double wantBrake, bool pivot, double t) {
    const double fx0 = std::sin(heading), fz0 = std::cos(heading), h0 = heading; const FreeGround under = world.ground(x, z, y); if (under.ok) deckNow = under.deck; const double mu = grip(under.footing);
    press += std::clamp(wantBrake - press, -h / BRAKE_LET_GO_S, h / BRAKE_BUILD_S); double lock = 0;
    if (!air) {
      // the weight on each wheel, as shares of the whole: forward as the bike slows
      const double fwd = std::clamp(-axNow / G * CG_HIGH / BIKE_BASE, -0.3, 1.0), nF = std::clamp((BIKE_BASE - CG_BEHIND_FRONT) / BIKE_BASE + fwd, 0.0, 1.0), nR = 1 - nF;
      double aF = std::min(press * BRAKE_FRONT, FEATHER * mu * nF), aR = press * BRAKE_REAR; if (aR > mu * nR) { lock = std::min(1.0, (aR - mu * nR) / 0.12); aR = SLIDE_PART * mu * nR; }
      const double slow = (aF + aR) * G * h; double a = push; double nv = v + a * h; if (press > 0) nv = nv > 0 ? std::max(0.0, nv - slow) : std::min(0.0, nv + slow);
      axNow += ((nv - v) / h - axNow) * std::min(1.0, h * 25); v = nv;
      // turning: what braking has left of the grip
      const double used = std::min(1.0, std::fabs(aF + aR) / mu), side = std::max(0.12, FEATHER * std::sqrt(std::max(0.0, 1 - used * used))) * mu * G, ask = v * v * k; const double got = std::clamp(ask, -std::min(side, G * std::tan(LEAN_MOST)), std::min(side, G * std::tan(LEAN_MOST)));
      if (std::fabs(ask) > side * 1.02 && v > 2) lock = std::max(lock, std::min(1.0, std::fabs(ask) / side - 1));
      const double tgt = std::atan(got / G); leanV += ((tgt - lean) * LEAN_K - leanV * LEAN_D) * h; lean += leanV * h;
      const double w = std::clamp((std::fabs(v) - WALK_V) / (LEAN_V - WALK_V), 0.0, 1.0); yaw = w * (v > 0.5 ? G * std::tan(lean) / v : 0) + (1 - w) * v * std::clamp(k, -TIGHTEST, TIGHTEST);
      if (pivot && std::fabs(v) < 0.9) yaw += (k > 0 ? 1 : -1) * PIVOT;
      heading = wrap(heading + yaw * h);
    } else { axNow *= 1 - std::min(1.0, h * 8); leanV *= 1 - std::min(1.0, h * 6); lean += leanV * h; heading = wrap(heading + yaw * 0.5 * h); v -= AIR_K * v * std::fabs(v) * h; }
    skid += (std::max(0.0, std::min(1.0, lock)) * (std::fabs(v) > 0.8) - skid) * std::min(1.0, h * 12); wobble += h; slip += (skid * 0.16 * std::sin(wobble * 5.5) * (lean < 0 ? -1 : 1) - slip) * std::min(1.0, h * 7);   // the back stepping out

    // along, then out of whatever that ran into
    slideT = std::max(0.0, slideT - h); if (slideT > 0 && WALL_SLIDE && (slideFor += h) > SLIDE_TRY) { if (std::hypot(x - slideAt.x, z - slideAt.z) < SLIDE_LEAST) slideSide = -slideSide; slideFor = 0; slideAt = {x, z}; }   // (a corner: the other way)
    if (!air) liftY = y; const double at = air && y > liftY && y < liftY + 0.9 ? liftY : y;   // (a hop does not make a drop or a rise less of one)
    const double ox = x, oz = z, oh = h0, turnedTo = heading; const bool could = fits(ox, oz, oh, at); double fx = std::sin(heading), fz = std::cos(heading); x += (fx + fx0) / 2 * v * h; z += (fz + fz0) / 2 * v * h;
    if (mode != Walk) {
      for (int pass = 0; pass < 2; pass++) for (int c = 1; c >= -1; c--) {
        const double o = c * (BIKE_BASE / 2 + 0.05), px = x + fx * o, pz = z + fz * o; FreeContact q; if (world.contact(px, pz, y, BODY_R, q)) meet(q.nx, q.nz, q.depth, 0, 0, c, false, q.low);
        for (size_t ni = 0; ni < near.size(); ni++) { const MovingBox b = near[ni]; const double bx = b.box.x + b.vx * t, bz = b.box.z + b.vz * t, s = std::sin(b.box.heading), cc = std::cos(b.box.heading), dx = px - bx, dz = pz - bz, lf = dx * s + dz * cc, lr = dx * cc - dz * s, cf = std::clamp(lf, -b.box.halfLen, b.box.halfLen), cr = std::clamp(lr, -b.box.halfWid, b.box.halfWid); double ef = lf - cf, er = lr - cr, d = std::hypot(ef, er), depth;
          if (d > BODY_R) continue; if (d > 1e-6) { depth = BODY_R - d; ef /= d; er /= d; } else { const double pf = b.box.halfLen - std::fabs(lf), pr = b.box.halfWid - std::fabs(lr); if (pf < pr) { ef = lf < 0 ? -1 : 1; er = 0; depth = pf + BODY_R; } else { er = lr < 0 ? -1 : 1; ef = 0; depth = pr + BODY_R; } }
          meet(ef * s + er * cc, ef * cc - er * s, std::min(depth, 0.25), b.vx, b.vz, c, true); }
      }
      int was = -1; const auto good = [&](double px, double pz, double hd) { if (could ? !fits(px, pz, hd, at) : overDrop(px, pz, hd, at) && !overDrop(ox, oz, oh, at)) return false; if (!onSteep(px, pz, hd, at)) return true; if (was < 0) was = onSteep(ox, oz, oh, at); return was > 0 && (!WALL_SLIDE || world.ground(px, pz, at).y < world.ground(ox, oz, at).y + 0.002); };   // (steep ground may be left, level or downwards, by who is on it already, never entered nor climbed: nobody is stuck there)
      if (!good(x, z, heading)) {   // a wall no line is drawn for: a rise, a drop, a deck's edge, the inside of a building
        const bool turned = std::fabs(wrap(heading - oh)) > 1e-9 && !good(ox, oz, heading); if (turned) heading = oh; const double bx = x, bz = z; x = ox; z = oz; double nx = 0, nz = 0; stats.reverts++; nosed = 0.5;
        for (int a = 0; a < 12; a++) { const double sx = std::sin(a * JS_PI / 6), sz = std::cos(a * JS_PI / 6), px = bx + sx * 0.7, pz = bz + sz * 0.7; if (stands(px, pz, y) && !world.solid(px, pz, y) && !steepAt(px, pz, y) && (!deckNow || world.ground(px, pz, y).y > y - 0.6)) { nx += sx; nz += sz; } }
        const double L = std::hypot(nx, nz); if (L > 0.5) { nx /= L; nz /= L; } else { nx = -std::sin(heading) * (v < 0 ? -1 : 1); nz = -std::cos(heading) * (v < 0 ? -1 : 1); }
        const double kx = x, kz = z; meet(nx, nz, 0.01, 0, 0, 2, false); if (!good(x, z, heading)) { x = kx; z = kz; if (!good(x, z, heading)) heading = oh; }
        if (WALL_SLIDE && v > 0.05 && press < 0.1) slideBy(nx, nz, h, k, good);
        if (turned && std::fabs(v) < 1 && std::fabs(wrap(heading - oh)) < 1e-9) {   // (nose to the wall and the bars turned: the foot down, a little back, or to whatever side has room, until it comes round)
          const double bx1 = x, bz1 = z, n0 = std::atan2(nx, nz); bool come = false; for (double s : {1.0, 3.0}) for (int a = 0; a < 8 && !come; a++) { const double b = n0 + (a % 2 ? 1 : -1) * ((a + 1) / 2) * JS_PI / 4, px = bx1 + std::sin(b) * STEP_BACK * s, pz = bz1 + std::cos(b) * STEP_BACK * s; if (good(px, pz, turnedTo)) { x = px; z = pz; heading = turnedTo; come = true; } }
          for (int a = 0; a < 5 && !come; a++) { const double b = a == 1 ? oh + JS_PI : n0 + (a > 2 ? 1 : a > 1 ? -1 : 0) * JS_PI / 4 * (a > 3 ? 2 : 1), px = bx1 + std::sin(b) * STEP_BACK, pz = bz1 + std::cos(b) * STEP_BACK; if (good(px, pz, oh)) { x = px; z = pz; come = true; } } }
      }
    }
    // never inside anything: whatever pushed it there, back out; and out of what has come to stand round it
    const FreeGround here = world.ground(x, z, y + 0.05);
    if (mode != Walk && !air && deckNow && here.ok && here.y < y - DROP_MOST && goodY > here.y + DROP_MOST && std::hypot(goodX - x, goodZ - z) < 3 && world.ground(goodX, goodZ, goodY).ok) { x = goodX; z = goodZ; y = yF = yR = goodY; vF = vR = 0; v *= 0.5; }   // (pushed off a deck by whatever: back onto it)
    else if (!world.solid(x, z, y) && here.ok) { if (here.y > y - DROP_MOST) { goodX = x; goodZ = z; goodY = std::min(y, here.y + 0.02); crumb(); } walledT = 0; }   // (a place to stand, not one in the air over a drop)
    else if (mode != Walk) {
      if (std::hypot(goodX - x, goodZ - z) < 3 && !world.solid(goodX, goodZ, goodY) && world.ground(goodX, goodZ, goodY).ok) { x = goodX; z = goodZ; y = yF = yR = goodY; vF = vR = 0; air = false; walledT = 0; v *= 0.5; }
      else if ((walledT += h) > 0.4) { walledT = 0; path.clear(); if (note) note("walled in"); buried = true; }
    } else if (world.solid(x, z, y)) { if (std::hypot(goodX - x, goodZ - z) < SET_BACK) { x = goodX; z = goodZ; y = yF = yR = goodY; } buried = true; }   // (on foot into a wall: back, and round by where he came from)
    if (heightAt && !world.ground(x, z, y + 0.05).ok && heightAt(x, z) > y + SUNK) { if ((sunkT += h) > SUNK_S || mode == Walk) { sunkT = 0; path.clear(); if (mode != Walk && goodX < 1e17 && std::hypot(goodX - x, goodZ - z) < SET_BACK && !world.solid(goodX, goodZ, goodY)) { x = goodX; z = goodZ; y = yF = yR = goodY; vF = vR = 0; air = false; v = 0; if (note) note("up again"); } else buried = true; } } else sunkT = 0;   // off a quay's edge, with nothing under him and the terrain over him
    wheels(h);
    { bool in = false; for (const MovingBox& b : near) { const double dx = x - b.box.x - b.vx * t, dz = z - b.box.z - b.vz * t, s = std::sin(b.box.heading), c = std::cos(b.box.heading); if (std::fabs(dx * s + dz * c) < b.box.halfLen - 0.25 && std::fabs(dx * c - dz * s) < b.box.halfWid - 0.25) { in = true; break; } } if (in && !insideBox && shoved <= 0) { stats.through++; if (note) note("THROUGH a vehicle"); } insideBox = in; }
    { const bool sunk = heightAt && !world.ground(x, z, y + 0.05).ok && heightAt(x, z) > y + SUNK; trapT = world.solid(x, z, y) || sunk ? trapT + h : std::max(0.0, trapT - h / 2); if (trapT > TRAP_S) { trapT = 0; path.clear(); if (note) note("trapped"); buried = true; } }   // set back again and again to a place it cannot stay in
  }
  double nosed = 0;   // seconds left of having stood nose to a wall: the bars turn the bike on the spot
  double underT = 0; double gone = 0, goneX = 0, goneZ = 0; bool buried = false; double liftY = 0, awayT = 0; double goodX = 1e18, goodZ = 0, goodY = 0, walledT = 0, sunkT = 0, trapT = 0;

  double slideT = 0, slideNo = 0, slideFor = 0; int slideSide = 1; Point slideAt;
  void side(double nx, double nz, double k) {   // which way along: chosen at the first touch, then kept
    const double along = std::cos(heading) * nx - std::sin(heading) * nz; if (slideT <= 0) { slideSide = std::fabs(along) < 0.8 && std::fabs(k) > 0.02 ? (k > 0 ? -1 : 1) : along < 0 ? -1 : 1; slideNo = slideFor = 0; slideAt = {x, z}; } slideT = SLIDE_KEEP;
  }
  /** stopped by a wall no line is drawn for: a little along it, turning that way, to the side he looks or steers; in a corner to the other one */
  template <class Good> void slideBy(double nx, double nz, double h, double k, Good good) {
    side(nx, nz, k);
    const double n0 = std::atan2(nx, nz), way = n0 - slideSide * (JS_PI / 2), off = wrap(way + slideSide * 0.15 - heading), hd = wrap(heading + std::clamp(off, -SLIDE_TURN * h, SLIDE_TURN * h)), step = std::max(v, std::min(LOW_LEAST, v + 1)) * h;
    for (double b : {0.0, 0.5, 1.0, JS_PI / 2, 2.2}) for (double to : {hd, heading}) { const double a = way + slideSide * b, px = x + std::sin(a) * step, pz = z + std::cos(a) * step; if (good(px, pz, to)) { x = px; z = pz; heading = to; slideNo = 0; return; } }
    if ((slideNo += h) > SLIDE_FLIP) { slideNo = 0; slideSide = -slideSide; }
  }
  /** the bike against something: pushed out, its speed into it gone; a slanting wall turns it along, a square one stops it. c: which circle, 1 the front */
  void meet(double nx, double nz, double depth, double wx, double wz, int c, bool vehicle, bool low = false) {
    x += nx * depth; z += nz * depth; hits_++; const double fx = std::sin(heading), fz = std::cos(heading), rel = (fx * v - wx) * nx + (fz * v - wz) * nz; if (rel >= 0) return;
    const double in = -(fx * nx + fz * nz) * (v < 0 ? -1 : 1), hitV = -rel; bump_ = std::max(bump_, hitV); if (hitV > 0.8) { stats.hits++; bobV -= std::min(1.0, hitV * 0.12); diveV -= std::min(1.2, hitV * 0.15); }
    if (vehicle && hitV > SHOVE_AT && wx * wx + wz * wz > 1) { shoved = SHOVED_S; near.clear(); }   // (run into by a moving one: it and what follows it go by, or they would push the bike down the street)
    if ((low ? LOW_SLIDE : WALL_SLIDE && !vehicle) && v >= 0) {   // a low wall or rail: never over it, never stopped by it; he runs on along it, slower the squarer he met it
      v = std::max(std::min(v, LOW_LEAST), v * std::sqrt(std::max(0.0, 1 - in * in))); if (c >= 0) { double tx = -nz, tz = nx; if (WALL_SLIDE) { side(nx, nz, 0); tx *= slideSide; tz *= slideSide; } else if (tx * fx + tz * fz < 0) { tx = -tx; tz = -tz; } const double off = wrap(std::atan2(tx + nx * 0.06, tz + nz * 0.06) - heading); heading = wrap(heading + std::clamp(off, -LOW_TURN, LOW_TURN)); leanV += std::clamp(off, -0.4, 0.4) * 1.5; } return;
    }
    if (hitV > FALL_AT && mode != Person && spareHandsOff) { stats.spared++; if (note) note(vehicle ? "slid off a vehicle" : c > 1 ? "slid off a rise" : "slid off a wall"); }
    else if (hitV > (vehicle ? FALL_AT : FALL_PERSON)) { stats.falls++; if (note) note(vehicle ? "into a vehicle" : c > 1 ? "into a rise" : "into a wall"); if (onHit) onHit({hitV, fx * nz - fz * nx > 0 ? -1 : 1, vehicle}); }
    if (in > HEAD_ON || v < 0) { v = v < 0 ? 0 : std::max(-1.0, -REBOUND * hitV); press = 0; axNow = 0; return; }
    v = std::max(0.0, v * std::sqrt(std::max(0.0, 1 - in * in)) - SCRAPE * hitV * 0.5);
    if (c >= 0) { double tx = -nz, tz = nx; if (tx * fx + tz * fz < 0) { tx = -tx; tz = -tz; } const double off = wrap(std::atan2(tx + nx * 0.06, tz + nz * 0.06) - heading); heading = wrap(heading + std::clamp(off, -0.12, 0.12)); leanV += std::clamp(off, -0.4, 0.4) * 1.5; }
  }

  void wheels(double h) {
    const double fx = std::sin(heading) * BIKE_BASE / 2, fz = std::cos(heading) * BIKE_BASE / 2; bool down = false;
    const FreeGround mid = world.ground(x, z, y); const double under0 = mid.ok ? mid.y : y;
    auto one = [&](double px, double pz, double& wy, double& vy) {
      const FreeGround g = world.ground(px, pz, std::max(wy, y) + 0.05); double gy = g.ok ? g.y : under0; if (g.footing == Footing::Cobbles) gy += COBBLE_BUMP * (std::sin(px * 47 + pz * 13) * std::sin(pz * 43 - px * 11));
      vy -= G * h; double ny = wy + vy * h;
      if (ny <= gy) { const double rise = gy - wy; const bool seam = g.street && rise > SEAM; const double most = (seam ? std::max(0.8, std::fabs(v) * 0.5) : std::max(1.2, std::fabs(v) * 1.6)) * h; const double before = vy; ny = rise > most ? wy + most : gy; const double steep = (ny - wy) / std::max(1e-4, std::fabs(v) * h); if (steep > 0.45 && !seam && ny - wy > 1e-4) v -= v * std::min(0.5, (ny - wy) * KERB_LOSS); vy = steep > 0.45 ? 0 : std::clamp((ny - wy) / h, -4.0, 4.0); const double kick = (ny - wy) / h - before; if (kick > 0.25 && !seam) { bobV -= std::min(0.7, kick * 0.12); bump_ = std::max(bump_, kick * 0.5); } down = true; }
      wy = ny;
    };
    // the open ground over him, less than a roof's height: a street that is baked below its own terrain (a junction beside a bank). He comes up through it at once instead of riding on inside the hill
    if (heightAt && !nav.edge().tunnel && !nav.edge().bore) { const double T = heightAt(x, z); if (T > y + BURIED && T < y + ROOF_LEAST && world.buried(x, z, y)) { if ((underT += h) > UNDER_S && world.ground(x, z, T).ok) { const double up = std::min(UP_V * h, T - y); yF += up; yR += up; y += up; vF = std::max(vF, 0.0); vR = std::max(vR, 0.0); if (underT - h <= UNDER_S) { stats.raised++; if (note) note("up through the ground"); } } } else underT = 0; }
    one(x + fx, z + fz, yF, vF); one(x - fx, z - fz, yR, vR); if (std::fabs(yF - yR) > 0.7) { if (yF > yR) { yR = yF - 0.7; vR = std::max(vR, vF); } else { yF = yR - 0.7; vF = std::max(vF, vR); } }
    if (!down) { airT += h; air = airT > 0.05; stats.airMax = std::max(stats.airMax, airT); } else { air = false; airT = 0; }
    y = (yF + yR) / 2; const double s = std::atan2(yF - yR, BIKE_BASE); slope += (s - slope) * std::min(1.0, h * 22);
    diveV += ((std::clamp(axNow / G, -1.0, 0.5) * DIVE - dive) * DIVE_K - diveV * DIVE_D) * h; dive += diveV * h; bobV += ((-crouch * 0.35 - bob) * BOB_K - bobV * BOB_D) * h; bob = std::clamp(bob + bobV * h, -0.22, 0.12);
  }

  // ---- where the streets are ---------------------------------------------------------------------------------------------------------------------
  double shoved = 0;
  struct Near { const RideEdge* edge = nullptr; double s = 0, d = INFINITY, across = 0, score = INFINITY; bool reversed = false; };
  template <class F> void segments(double px, double pz, double R, F fn) const {   // the ride graph's pieces near: (edge, metres along to its start, piece, height at both ends)
    const RideColumns& c = rides.columns; const long x0 = (long)std::floor((px - R - grid.x0) / RIDE_GRID), x1 = (long)std::floor((px + R - grid.x0) / RIDE_GRID), z0 = (long)std::floor((pz - R - grid.z0) / RIDE_GRID), z1 = (long)std::floor((pz + R - grid.z0) / RIDE_GRID);
    for (long a = std::max(0L, x0); a <= std::min(grid.nx - 1, x1); a++) for (long b = std::max(0L, z0); b <= std::min(grid.nz - 1, z1); b++) { const long cell = b * grid.nx + a; for (uint32_t q = grid.start[cell]; q < grid.start[cell + 1]; q++) {
      const size_t i = grid.seg[q]; const double ax = c.px[i - 1], az = c.pz[i - 1], bx = c.px[i], bz = c.pz[i]; if (std::min(ax, bx) > px + R || std::max(ax, bx) < px - R || std::min(az, bz) > pz + R || std::max(az, bz) < pz - R) continue; fn(i, ax, az, bx, bz); } }
  }
  struct Raised { double ax, az, bx, bz, ya, yb, half; bool in; }; std::vector<Raised> raised; double raisedX = 1e18, raisedZ = 0;
  void raise() {   // the decks and tunnels near, once every few metres
    if (std::hypot(x - raisedX, z - raisedZ) < 8) return; raisedX = x; raisedZ = z; raised.clear(); const RideColumns& c = rides.columns;
    segments(x, z, 45, [&](size_t i, double ax, double az, double bx, double bz) { const size_t ei = edgeOfPoint(c, i); const RideEdge* e = rides.findEdge((Id)c.ids[ei]); if (!e || !e->hasHeights) return; const size_t j = i - c.pOff[ei]; if (j >= e->heights.size()) return; auto off = [&](double px, double pz, double h) { if (!heightAt) return true; const double T = heightAt(px, pz); if (std::fabs(T - h) <= 0.8) return false;
        if (std::fabs(T - h) < MAP_WINS) { const FreeGround g = world.ground(px, pz, T + 0.2); if (g.ok && g.street && !g.deck && std::fabs(g.y - T) < 0.3) return false; }   // the map has a street on the ground just here: the ride graph's own height is off (Taylor Street, 1.5 m at a joint)
        return true; };
      if (isShaft(e->heights[j - 1], e->heights[j], std::hypot(bx - ax, bz - az))) return;
      if (e->bridge || e->tunnel || e->passage || off(ax, az, e->heights[j - 1]) || off(bx, bz, e->heights[j]) || off((ax + bx) / 2, (az + bz) / 2, (e->heights[j - 1] + e->heights[j]) / 2)) raised.push_back({ax, az, bx, bz, e->heights[j - 1], e->heights[j], std::max(1.0, (std::isfinite(e->width) ? e->width : 2) / 2 + 0.3), e->tunnel || e->passage}); });
  }
  bool onStreet(double px, double pz, double py, double shrink, double widest) const {
    const RideColumns& c = rides.columns; bool yes = false; segments(px, pz, 8, [&](size_t i, double ax, double az, double bx, double bz) {
      if (yes) return; const double dx = bx - ax, dz = bz - az, L2 = dx * dx + dz * dz; if (L2 <= 0) return; const double u = std::clamp(((px - ax) * dx + (pz - az) * dz) / L2, 0.0, 1.0), d = std::hypot(px - ax - dx * u, pz - az - dz * u); if (d > 8) return;
      const size_t ei = edgeOfPoint(c, i); const RideEdge* e = rides.findEdge((Id)c.ids[ei]); if (!e) return; const double half = std::max(0.6, (std::isfinite(e->width) ? e->width : 2) / 2); if (half > widest || d > half - shrink) return; const size_t j = i - c.pOff[ei];
      yes = !e->hasHeights || j >= e->heights.size() || std::fabs(e->heights[j - 1] + (e->heights[j] - e->heights[j - 1]) * u - py) < 2; }); return yes;
  }
  /** the street the bike is on, or nearest: this level's, lying its way, the present one if there is little in it */
  Near nearest(double R) const {
    const RideColumns& c = rides.columns; Near best; const Id now = nav.position().edgeId;
    segments(x, z, R, [&](size_t i, double ax, double az, double bx, double bz) {
      const double dx = bx - ax, dz = bz - az, L2 = dx * dx + dz * dz; if (L2 <= 0) return; const double u = std::clamp(((x - ax) * dx + (z - az) * dz) / L2, 0.0, 1.0), qx = ax + dx * u, qz = az + dz * u, d = std::hypot(x - qx, z - qz); if (d > R || d > best.score + 3) return;
      const size_t ei = edgeOfPoint(c, i); const RideEdge* e = rides.findEdge((Id)c.ids[ei]); if (!e || e->points.size() < 2) return; const size_t j = i - c.pOff[ei]; if (j >= e->points.size()) return;
      if (e->hasHeights && std::fabs(e->heights[j - 1] + (e->heights[j] - e->heights[j - 1]) * u - y) > LEVEL_GAP) return;
      const double L = std::sqrt(L2), al = (std::sin(heading) * dx + std::cos(heading) * dz) / L, half = std::isfinite(e->width) ? e->width / 2 : 1; double score = std::max(0.0, d - half) + 0.25 * d + 3 * (1 - std::fabs(al)) + (e->foot ? 1 : 0) + (e->noBike ? 4 : 0) + (e->oneway && (al < 0) != e->onewayBack ? 1 : 0) - (e->id == now ? 1.5 : 0);
      if (e->kind == "steps") score += 6;
      if (score < best.score) { best.score = score; best.edge = e; best.d = d; double s = 0; for (size_t k = 1; k < j; k++) s += distance(e->points[k - 1], e->points[k]); best.s = s + L * u; best.reversed = al < 0; best.across = ((x - qx) * dz - (z - qz) * dx) / L * (al < 0 ? -1 : 1); }
    });
    return best;
  }
  /** the Navigator set down on the street the bike is on, facing the bike's way */
  bool seat(double R, bool force) {
    const Near n = nearest(R); if (!n.edge) return false; const bool same = n.edge->id == nav.position().edgeId; const Position p{n.edge->id, n.s, same && wayKept ? nav.position().reversed : n.reversed};   // (a bike that only got round something goes on the way it went)
    if (!same) { nav.placeAt(p); stats.seats++; }
    Snapshot q = nav.snapshot(); q.pos = p; const double lane = nav.laneMiddle(), most = std::max(0.0, (std::isfinite(n.edge->width) ? n.edge->width : 2) / 2 - 0.8); q.offset = q.offsetTarget = std::clamp(n.across - lane, -most, most); q.shown = std::clamp(n.across, -most - std::fabs(lane), most + std::fabs(lane)); nav.restore(q); if (!same || force) nav.advance(0, 0); mine(); return true;
  }
  bool clear(Point b, double step = 0.5) { const double L = std::hypot(b.x - x, b.z - z); double h = y; bool was = steepAt(x, z, y); for (double d = step; d < L; d += step) { const double px = x + (b.x - x) * d / L, pz = z + (b.z - z) * d / L; const FreeGround g = world.ground(px, pz, h); FreeContact c; if (!g.ok || g.y > h + (g.street ? STEP_STREET : STEP_MOST) || g.y < h - DROP_MOST || world.solid(px, pz, h) || world.contact(px, pz, g.y, 0.4, c)) return false; const bool st = !g.deck && world.steep(px, pz, g.y); if (st && !was) return false; was = st; h = g.y; } return true; }
  /** the hands are off: which street, which way, and is there a straight way to it */
  bool wayKept = false;
  void onward() { if (!frame.destination) return; frame.replan(); if (frame.route && frame.route->turnRound && !nav.edge().oneway && std::fabs(v) < 3) { nav.turnAround(); frame.replan(); } }
  void takeOver() {
    wayKept = false; seat(60, true);
    onward();
    const Smoothed s = nav.smoothed(); if (std::hypot(s.point.x - x, s.point.z - z) > 1.5 && !clear(s.point)) search();
  }
  std::vector<Id> track(double dt) {
    const Smoothed s = nav.smoothed(); const double dx = x - s.point.x, dz = z - s.point.z, e = dx * std::sin(s.heading) + dz * std::cos(s.heading), side = dx * std::cos(s.heading) - dz * std::sin(s.heading);
    std::vector<Id> crossed; if (e > 0.01) crossed = nav.advance(std::min(e, std::fabs(v) * dt * 2.5 + 0.25), std::max(0.2, std::fabs(v)));
    if (std::fabs(side) > FAR_OFF || e < -NAV_WAIT || e > NAV_WAIT) { off += dt; if (off > 1) { off = 0; seat(40, true); const Smoothed q = nav.smoothed(); if (std::hypot(q.point.x - x, q.point.z - z) > FAR_OFF && !clear(q.point)) search(); } } else off = 0;
    return crossed;
  }
  double off = 0;

  /** a way over the ground to the nearest street that can be reached: A* over metre cells, each at the height it was come to at */
  bool search() {
    stats.searches++; path.clear(); pathI = 0; joinT = 0;
    for (int half : {SEARCH_NEAR, SEARCH_FAR}) {
      const int N = 2 * half + 1; const double x0 = x - half * SEARCH_CELL, z0 = z - half * SEARCH_CELL; std::vector<float> goal((size_t)N * N, NAN), cost((size_t)N * N, 1e9f), lvl((size_t)N * N, NAN); std::vector<int32_t> from((size_t)N * N, -1); std::vector<int8_t> steepCell((size_t)N * N, 0); steepCell[(size_t)half * N + half] = steepAt(x, z, y);
      const RideColumns& c = rides.columns;
      segments(x, z, half * SEARCH_CELL, [&](size_t i, double ax, double az, double bx, double bz) { const size_t ei = edgeOfPoint(c, i); const RideEdge* e = rides.findEdge((Id)c.ids[ei]); if (!e || e->noBike || e->kind == "steps") return; const size_t j = i - c.pOff[ei]; const double L = std::hypot(bx - ax, bz - az); for (double d = 0; d <= L; d += SEARCH_CELL * 0.7) { const double u = L > 0 ? d / L : 0, px = ax + (bx - ax) * u, pz = az + (bz - az) * u; const int gx = (int)std::lround((px - x0) / SEARCH_CELL), gz = (int)std::lround((pz - z0) / SEARCH_CELL); if (gx < 0 || gz < 0 || gx >= N || gz >= N) continue; float& g = goal[(size_t)gz * N + gx]; const double hy = e->hasHeights && j < e->heights.size() ? e->heights[j - 1] + (e->heights[j] - e->heights[j - 1]) * u : world.ground(px, pz, y).y; if (!std::isfinite(g) || std::fabs(hy - y) < std::fabs(g - y)) g = (float)hy; } });
      std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>, std::greater<>> open; const int s0 = half * N + half; cost[s0] = 0; lvl[s0] = (float)y; open.push({0, s0}); int end = -1;
      while (!open.empty()) {
        const auto [cst, i] = open.top(); open.pop(); if (cst > cost[i]) continue; if (i != s0 && std::isfinite(goal[i]) && std::fabs(goal[i] - lvl[i]) < 1.2) { end = i; break; }
        const int gx = i % N, gz = i / N; for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { if (!a && !b) continue; const int nx = gx + a, nz = gz + b; if (nx < 0 || nz < 0 || nx >= N || nz >= N) continue; const int k = nz * N + nx; const double px = x0 + nx * SEARCH_CELL, pz = z0 + nz * SEARCH_CELL; float add = a && b ? 1.414f : 1; if (cost[k] <= cst + add) continue;
          const FreeGround g = world.ground(px, pz, lvl[i]); if (!g.ok || g.y > lvl[i] + (g.street ? STEP_STREET : STEP_MOST) || g.y < lvl[i] - 1 || world.solid(px, pz, lvl[i])) continue; FreeContact q; if (world.contact(px, pz, g.y, 0.75, q)) { if (q.depth > 0.3) continue; add += 1.5f; } for (const Point& w : avoid) if (std::hypot(px - w.x, pz - w.z) < 1.1) add += 8; if (cost[k] <= cst + add) continue; const bool st = !g.deck && world.steep(px, pz, g.y); if ((st && !steepCell[i]) || world.barred(x0 + gx * SEARCH_CELL, z0 + gz * SEARCH_CELL, px, pz, g.y)) continue; steepCell[k] = st; cost[k] = cst + add; lvl[k] = (float)g.y; from[k] = i; open.push({cost[k], k}); }
      }
      if (end < 0) continue; for (int i = end; i >= 0; i = from[i]) path.push_back({x0 + (i % N) * SEARCH_CELL, z0 + (i / N) * SEARCH_CELL}); std::reverse(path.begin(), path.end()); mode = Join; if (note) note("way"); return true;
    }
    stats.notFound++; if (note) note("no way"); return false;
  }

  bool lifting = false; double offLevel = 0;
  bool lift(double dt, double within) { if (!nav.edge().hasHeights) return false; const double e = nav.elevation().y - y; if (std::fabs(e) <= within) return false; const double d = std::clamp(e, -LIFT_V * dt, LIFT_V * dt); y += d; yF += d; yR += d; vF = vR = 0; return true; }
  /** a Navigator's point drawn in to the middle of its street where its own side hangs over a bank or a lower street */
  Point level(const Navigator& n, Point p) {
    if (!n.edge().hasHeights) return p; const double ey = n.elevation().y; const Point mid = pointAlong(n.edge().points, n.position().s), from = p;
    const bool open = !n.edge().tunnel && !n.edge().bore && !world.buried(mid.x, mid.z, ey);      // (a street open to the sky: he keeps to the part of it that is)
    for (int i = 1; i <= 4; i++) { const FreeGround q = world.ground(p.x, p.z, ey + 0.3); if (q.ok && std::fabs(q.y - ey) < 1.2 && !world.solid(p.x, p.z, ey) && !(open && world.buried(p.x, p.z, q.y))) break; p = {from.x + (mid.x - from.x) * i / 4, from.z + (mid.z - from.z) * i / 4}; }
    return p;
  }
  /** the point beside T that is ridden to with nothing standing or walking in the way (a post, a trunk, a wall's corner, a person); no way past: slowly, or not at all */
  Point round(Point T, double& most) {
    const double L = std::hypot(T.x - x, T.z - z); if (L < 1) return T; const double fx = (T.x - x) / L, fz = (T.z - z) / L, rx = fz, rz = -fx, far = std::max(L, v * SEE_S); walkers.clear(); stood.clear(); if (bodies) { bodies(x + fx * far / 2, z + fz * far / 2, far / 2 + 2, near); for (const MovingBox& b : near) if (b.vx * b.vx + b.vz * b.vz < 1) stood.push_back(b.box); near.clear(); } if (people) people(x + fx * far / 2, z + fz * far / 2, far / 2 + 3, walkers);
    double hit = far; int hereSteep = -1; auto free = [&](double o, bool straight = false) {
      const double fx = straight ? std::sin(heading) : (T.x - x) / L, fz = straight ? std::cos(heading) : (T.z - z) / L, rx = fz, rz = -fx, clearR = straight ? BODY_R + 0.07 : ROUND_R;
      FreeContact c; double hy = y; bool was = false, first = true; for (double d = 0.6; d <= far; d += 0.7) { const double k = std::min(1.0, d / std::max(1.8, L * 0.7)), px = x + fx * d + rx * o * k, pz = z + fz * d + rz * o * k; if (world.contact(px, pz, hy, clearR, c)) { hit = d; return false; }
        const FreeGround g = world.ground(px, pz, hy); if (!g.ok || g.y > hy + (g.street ? STEP_STREET : STEP_MOST) || g.y < hy - DROP_MOST || (d < 4 && world.solid(px, pz, hy)) || (o != 0 && world.buried(px, pz, g.y) && !world.buried(x, z, y))) { hit = d; return false; } hy = g.y; { const bool st = !g.deck && world.steep(px, pz, g.y); if (st && first) { if (hereSteep < 0) hereSteep = steepAt(x, z, y); was = hereSteep > 0; } if (st && !was) { hit = d; return false; } was = st; first = false; }
        for (const sim::Box& b : stood) { const double bs = std::sin(b.heading), bc = std::cos(b.heading), dx = px - b.x, dz = pz - b.z; if (std::hypot(std::max(0.0, std::fabs(dx * bs + dz * bc) - b.halfLen), std::max(0.0, std::fabs(dx * bc - dz * bs) - b.halfWid)) < clearR) { hit = d; return false; } } }
      if (!straight) for (const Passer& w : walkers) { const double al = (w.x - x) * fx + (w.z - z) * fz, wv = w.vx * fx + w.vz * fz, t = std::clamp((al - 1) / std::max(0.6, v - wv), 0.0, SEE_S), wx = w.x + w.vx * t - x, wz = w.z + w.vz * t - z, d = wx * fx + wz * fz; if (al < 0.3 || d > far || d < 0) continue; const double k = std::min(1.0, d / std::max(1.8, L * 0.7)); if (std::fabs(wx * rx + wz * rz - o * k) < PASS_R) { hit = std::min(far, al); return false; } }
      return true; };
    // whatever is right in front of the wheel, wherever the bars are being turned to: no faster than it can be stopped for
    { const double hx = std::sin(heading), hz = std::cos(heading); for (const Passer& w : walkers) { const double al = (w.x - x) * hx + (w.z - z) * hz, la = (w.x - x) * hz - (w.z - z) * hx, wv = std::max(0.0, w.vx * hx + w.vz * hz); if (al > 0.2 && std::fabs(la + (w.vx * hz - w.vz * hx) * 0.6) < PASS_R) { const double m = wv + std::max(0.0, al - 1.8) * 0.9; if (m < most) { most = std::max(m, waited > WAIT_S ? 1.2 : 0.0); waiting = true; } } } }
    if (!free(0, true)) most = std::min(most, 0.6 + std::sqrt(2 * STOP_G * std::max(0.0, hit - 1.3)));
    if (free(0)) { aside *= 0.92; if (std::fabs(aside) > 0.05 && free(aside)) return {T.x + rx * aside, T.z + rz * aside}; return T; }
    const double first = aside < 0 ? -1 : 1, h0 = hit; for (double o = 0.5; o <= ROUND_MOST; o += 0.5) for (double s : {first, -first}) if (free(o * s)) { aside = o * s; return {T.x + rx * aside, T.z + rz * aside}; }
    most = std::min(most, std::max(0.6, std::sqrt(std::max(0.0, 2 * 2.0 * (h0 - 1.2))))); return T;
  }
  std::vector<Passer> walkers; std::vector<sim::Box> stood; bool waiting = false; double waited = 0;   // (waited: no person is waited for longer than WAIT_S)
  double aside = 0, wasAt = 0, turned = 0;

  // ---- the bike's own hands: the curvature it wants; most: the speed it wants at most ----------------------------------------------------------------
  double pilot(double dt, double& most, bool& pivot, bool asking, bool held) {
    if (std::hypot(x - stuckAt.x, z - stuckAt.z) > UNSTUCK_M) { stuckAt = {x, z}; tries = 0; }
    if (mode == Back) { if ((backT -= dt) <= 0) { mode = path.empty() ? Follow : Join; if (tries >= SEARCH_AFTER && mode == Follow) search(); } }
    if (mode == Walk && (walkT -= dt) <= 0) { mode = Follow; tries = 0; }
    Point T; double ahead = std::clamp(v * LOOK_S, LOOK_LEAST, LOOK_MOST);
    if (mode == Join) {
      stats.joinS += dt; joinT += dt; most = JOIN_V; ahead = std::max(1.8, v * 0.8); while (pathI + 1 < path.size() && std::hypot(path[pathI].x - x, path[pathI].z - z) < ahead) pathI++;
      T = path[pathI]; const bool there = pathI + 1 >= path.size() && std::hypot(T.x - x, T.z - z) < 2; if (there || joinT > JOIN_MOST_S) { path.clear(); mode = Follow; seat(40, true); onward(); }
    }
    if (mode != Join) {   // the point ahead on the Navigator's line, from a copy sent on
      Navigator p = nav; double left = ahead; while (left > 0) { const double q = std::min(left, LOOK_STEP); const auto cr = p.advance(q, std::max(2.0, v)); if (!cr.empty() && (frame.route || frame.wander)) { const auto j = p.next(); if (const auto w = p.routeAt ? p.routeAt(j.nodeId) : std::nullopt) p.requestEdge(*w); } left -= q; }
      T = level(p, p.smoothed().point);
    }
    // its street climbs away from the ground it is on (two levels drawn side by side): up, or down, with the street
    { const Smoothed q = nav.smoothed(); offLevel = mode == Follow && nav.edge().hasHeights && std::hypot(q.point.x - x, q.point.z - z) < 3 && std::fabs(nav.elevation().y - y) > OFF_LEVEL ? offLevel + dt : 0; if (offLevel > 0) lifting = true; if (lifting && !lift(dt, 0.5)) lifting = false; if (mode != Follow) lifting = false; }
    waiting = false; if (mode == Follow) { T = round(T, most); most = std::min(most, forCars(dt)); } waited = waiting && std::fabs(v) < 0.5 ? waited + dt : std::max(0.0, waited - dt * 0.5);
    const double dx = T.x - x, dz = T.z - z, d = std::max(0.8, std::hypot(dx, dz)), a = wrap(std::atan2(dx, dz) - heading); double k = std::fabs(a) > JS_PI / 2 ? (a > 0 ? TIGHTEST : -TIGHTEST) : std::clamp(2 * std::sin(a) / d, -TIGHTEST, TIGHTEST);
    most = std::min(most, std::max(1.3, std::sqrt(PILOT_SIDE / std::max(1e-3, std::fabs(k))) * 1.15)); if (mode == Back) return -k;
    if (mode == Walk) { lift(dt, 0.6); most = 1.5; k = std::clamp(a * 2, -TIGHTEST, TIGHTEST); pivot = std::fabs(a) > 0.3; if (v < 1.2) v = 1.2; return k; }
    // held up by nothing it can name: back a little, then look for a way, and at last walk the bike through
    if (asking && !held && !(waiting && waited < WAIT_S) && std::min(std::fabs(v), gone) < 0.35) { stuck += dt; stats.stuckMax = std::max(stats.stuckMax, stuck); } else stuck = std::max(0.0, stuck - dt * 2);
    // a point inside its turning circle would be ridden round for ever: the foot down and the bike turned to it; and whatever else keeps it circling ends too
    if (std::fabs(a) > 0.9 && d < 2 * std::fabs(std::sin(a)) / TIGHTEST + 0.3) { most = std::min(most, 0.7); if (v < 0.9) pivot = true; }
    if (nav.travelled != wasAt || mode == Join) { wasAt = nav.travelled; turned = 0; } else turned += std::fabs(yaw) * dt; if (turned > CIRCLED) { turned = 0; mode = Walk; walkT = WALK_S; stats.walks++; if (note) note("circling"); }
    if (std::fabs(a) > 1.2 && (against > 0.2 || stuck > 0.5) && v < 0.9) pivot = true;
    if (helping && std::fabs(a) > 0.5 && v < 0.9 && mode != Back) { pivot = true; most = std::min(most, 0.5); }
    if (stuck > STUCK_S && helped < 1) { stuck = 0; tries++; if (mode == Follow) wayKept = true; if (tries >= WALK_AFTER) { mode = Walk; walkT = WALK_S; path.clear(); stats.walks++; if (note) note("walk"); } else { mode = Back; backT = BACK_S; stats.backs++; if (note) note("back"); } }
    return k * ease + (1 - ease) * bars;
  }
};

}  // namespace ride
}  // namespace geo
