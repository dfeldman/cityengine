#pragma once
// rider_favour.hpp — PORT-ONLY: what the traffic does so that a free rider (Traffic::updateFree) is never held up for long, and by how much. Traffic::favour = false switches all of it off.
// Only with updateFree: the rail rider and the goldens never see it.
#include <vector>
#include "../tune.hpp"
#include "common.hpp"
#define GEO_RIDER_FAVOUR 1
namespace geo {
namespace sim {
// 1) the green wave: a light on his way has its CLOCK slowed, stopped or hurried, never set: every light still goes green, amber, red, all red, and the lamps and the people on foot read the same clock
TUNE(double, GW_SOON, 18); TUNE(double, GW_LEAST, 50); TUNE(double, GW_FAR, 200);   // s before he reaches the light: from then on it is his; how far his way is looked up: at least, at most (m)
TUNE(double, GW_FAST, 3); TUNE(double, GW_CLEAR, 1.5);       // how fast the other street's green runs while he comes: while people may set out across his street / while they finish crossing
TUNE(double, GW_HOLD, 20); TUNE(double, GW_REST, 45);        // s: his green is held this long at most; then the light is left alone for so long (more than a whole round: the other street gets its turn)
TUNE(double, GW_KEEP, 8.5);                     // s into his green: held from here if he needs longer than what is left (before the people's countdown starts, where it can)
TUNE(double, GW_SLACK, 2);                      // s to spare when he comes through on what is left of a green
// 2) a calm start
TUNE(double, CALM_JUMP, 25);                    // m in one step: he was put somewhere else
TUNE(double, CALM_S, 45); TUNE(double, CALM_R, 28); TUNE(double, CALM_AHEAD, 120); TUNE(double, CALM_SIDE, 7);   // s; m round him without a car; and so far on, this far to either side of his way
TUNE(double, CALM_FILL, 2.5); TUNE(double, CALM_WAIT, 40); TUNE(double, CALM_SEEN, 80);   // s after a jump in which cars may appear in view (everything else does too), counted from the first street known within CALM_SEEN m; that is waited for so long at most
// 3) room to filter past a queue
TUNE(double, FILTER_GAP, 2); TUNE(double, FILTER_FAR, 80); TUNE(double, FILTER_BACK, 15); TUNE(double, FILTER_SIDE, 9); TUNE(double, FILTER_MOST, 1.6); TUNE(double, FILTER_LEFT, 0.1); TUNE(double, FILTER_OVER, 0.2); TUNE(double, FILTER_ABREAST, 0.4); TUNE(double, FILTER_CREEP, 0.2); TUNE(double, FILTER_UNSEEN, 20);   // m between a car and the kerb (or the parked cars); cars so far ahead of and behind him, so far to the side; the most a car moves over; what it leaves to the middle of the street; how far over the left kerb of a one-way lane; what stays between cars side by side; m/s sideways for one that stands, if he is so many m away
TUNE(double, CYCLE_PASS, 15);                   // m: a cyclist of the crowd who stands so near ahead is gone round the same way
// 4) overtaking
TUNE(double, PASS_ACC, 1.5); TUNE(double, PASS_LEAST, 2);    // times its own acceleration; m/s faster than he is
// 5) cars that are stuck: standing, with no red light at the head of their queue
TUNE(double, JAM_STAND, 0.6); TUNE(double, JAM_MOVED, 8);    // m/s; m from where it began: not stuck any more
TUNE(double, JAM_TURN, 8); TUNE(double, JAM_SORT, 20); TUNE(double, JAM_GONE, 40);   // s: takes another street if the one it wants is full, its turn at a stop sign / turns round, squeezes by / is taken away where nobody looks
TUNE(double, JAM_LOOK, 70); TUNE(double, JAM_FAR, 0.5); TUNE(double, JAM_FEED, 10);      // m from him: beyond, tangled cars squeeze by sooner (CAR_CLAMP); of the range, in front of him: far enough not to be missed; s: no new cars into a street where one has stood so long
TUNE(double, JAM_STILL, 25);     // s: longer than any red: two that touch squeeze by, whatever their queues wait for
TUNE(double, CLAMP_CLOSER, 1);   // 1: two that touch already may not drive further into each other
TUNE(double, LANE_TURN, 0.1); TUNE(double, MINOR_WIDTH, 6);     // how much less likely a car is to turn into a service lane or a car park; m: streets no wider than this do not keep their crossings clear
TUNE(double, WEDGE_S, 5); TUNE(double, WEDGE_M, 2.5); TUNE(double, WEDGE_R, 4);   // he pedals and has come no further than so many m in so many s: the standing vehicles this near let him through (as the rail rider's stall valve, which a bike pushing to and fro never set off)

/** the rider's way ahead, as the Navigator will take it (game/rider_ahead.hpp) */
TUNE(double, TW_GIVE, 3);        // m sideways at most: cars before the tram the rider sits in give way, as far as it needs
TUNE(double, TW_GIVE_AIR, 0.35); // m of air they leave beside it
TUNE(double, TW_GIVE_AT, 130);   // m before the tram: from there on they do
TUNE(double, TW_HURRY, 14.5);    // m/s: what drives before it on its track drives at least as fast as this
TUNE(double, TW_OUT, 2);         // m/s: a car that stands in the tram's way rolls out of it (on over the junction, back, or to the side)
TUNE(double, TW_OUT_S, 3.5);     // s before the tram: from then on it does
TUNE(double, TW_CROSS_S, 5);     // s before the tram: from then on nobody drives over its track
TUNE(double, TW_CREEP, 1.1);     // m/s sideways of a car that stands
struct LightAhead { Id node = 0; double bearing = 0, dist = 0; };
struct RiderAhead { std::vector<Point> path; std::vector<LightAhead> lights; void clear() { path.clear(); lights.clear(); } };
}  // namespace sim
}  // namespace geo
