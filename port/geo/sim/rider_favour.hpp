#pragma once
// rider_favour.hpp — PORT-ONLY: what the traffic does so that a free rider (Traffic::updateFree) is never held up for long, and by how much. Traffic::favour = false switches all of it off.
// Only with updateFree: the rail rider and the goldens never see it.
#include <vector>
#include "common.hpp"
#define GEO_RIDER_FAVOUR 1
namespace geo {
namespace sim {
// 1) the green wave: a light on his way has its CLOCK slowed, stopped or hurried, never set: every light still goes green, amber, red, all red, and the lamps and the people on foot read the same clock
constexpr double GW_FAR = 90;                       // m before the light: from here on it is his
constexpr double GW_FAST = 3, GW_CLEAR = 1.5;       // how fast the other street's green runs while he comes: while people may set out across his street / while they finish crossing
constexpr double GW_HOLD = 20, GW_REST = 45;        // s: his green is held this long at most; then the light is left alone for so long (more than a whole round: the other street gets its turn)
constexpr double GW_KEEP = 8.5;                     // s into his green: held from here if he needs longer than what is left (before the people's countdown starts, where it can)
constexpr double GW_SLACK = 2;                      // s to spare when he comes through on what is left of a green
// 2) a calm start
constexpr double CALM_JUMP = 25;                    // m in one step: he was put somewhere else
constexpr double CALM_S = 20, CALM_R = 40, CALM_AHEAD = 90, CALM_SIDE = 7;   // s; m round him without a car; and so far on, this far to either side of his way
constexpr double CALM_FILL = 1.5;                   // s after a jump in which cars may appear in view (everything else does too)
// 3) room to filter past a queue
constexpr double FILTER_GAP = 1.5, FILTER_FAR = 80, FILTER_BACK = 15, FILTER_SIDE = 9, FILTER_MOST = 1.6, FILTER_LEFT = 0.1;   // m between a car and the kerb (or the parked cars); cars so far ahead of and behind him, so far to the side; the most a car moves over; what it leaves to the middle of the street
// 4) overtaking
constexpr double PASS_ACC = 1.5, PASS_LEAST = 2;    // times its own acceleration; m/s faster than he is
// 5) cars that are stuck: standing, with no red light at the head of their queue
constexpr double JAM_STAND = 0.6, JAM_MOVED = 8;    // m/s; m from where it began: not stuck any more
constexpr double JAM_TURN = 8, JAM_SORT = 20, JAM_GONE = 40;   // s: takes another street if the one it wants is full / turns round, squeezes by / is taken away where nobody looks
constexpr double JAM_FAR = 0.5, JAM_FEED = 10;      // of the range, in front of him: far enough not to be missed; s: no new cars into a street where one has stood so long

/** the rider's way ahead, as the Navigator will take it (game/rider_ahead.hpp) */
struct LightAhead { Id node = 0; double bearing = 0, dist = 0; };
struct RiderAhead { std::vector<Point> path; std::vector<LightAhead> lights; void clear() { path.clear(); lights.clear(); } };
}  // namespace sim
}  // namespace geo
