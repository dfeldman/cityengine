// next_turn.hpp — the next turn on the rider's way, for the display: how far, which way, onto which street.
// The way is what the navigator will ride: the route's exits (or the wander's, riding with no goal), and at the junction just ahead the one asked for.
// A bend of the only street is no turn, nor is a slight one that stays on the same street.
#pragma once
#include <optional>
#include <string>
#include "navigate.hpp"

namespace geo {
namespace ride {

constexpr double TURN_SLIGHT = 30 * JS_PI / 180;   // less than this is straight on
constexpr double TURN_SAME = 50 * JS_PI / 180;     // the same street's name goes on: less than this is its bend
constexpr double TURN_CLEAR = 15 * JS_PI / 180;    // no names: the straightest way on by this much is the street going on

struct NextTurn {
  bool ok = false, round = false;   // round: back the way he came
  double ahead = 0, angle = 0;      // metres; from straight ahead, right positive, radians
  Id node = 0; std::string street;
};

/** is this way out of a junction announced? */
inline bool turnSaid(const std::vector<Exit>& xs, const Exit& go, const RideEdge& on, const RideEdge& to) {
  const double a = std::fabs(go.angle); bool same = !to.name.empty() && std::string(to.name) == std::string(on.name);
  if (to.name.empty() && on.name.empty()) { same = true; for (const Exit& x : xs) if (x.edgeId != go.edgeId && std::fabs(x.angle) < a + TURN_CLEAR) same = false; }
  return xs.size() > 1 && a >= (same ? TURN_SAME : TURN_SLIGHT);
}

/** `within`: metres looked ahead. `last`: the edge the route ends on (nothing is said of what lies behind the goal) */
inline NextTurn nextTurn(const Navigator& nav, const RideGraph& g, double within, std::optional<Id> last = std::nullopt) {
  NextTurn t; const Position& p = nav.position(); const RideEdge* on = &nav.edge();
  Id node = p.reversed ? on->a : on->b; double ahead = p.reversed ? p.s : on->length - p.s; bool first = true;
  for (int guard = 0; guard < 100 && ahead < within; guard++) {
    if (last && on->id == *last) return t;
    const std::vector<Exit> xs = nav.exitsAt(node, on->id);
    if (xs.empty()) { t.ok = t.round = true; t.ahead = ahead; t.angle = JS_PI; t.node = node; t.street = on->name; return t; }
    const Exit* go = nullptr;
    if (isPassThrough(xs)) go = &xs[0];
    else {
      std::optional<Id> want = nav.routeAt ? nav.routeAt(node) : std::nullopt; if (first && nav.requestedEdge()) want = nav.requestedEdge();
      if (want) for (const Exit& x : xs) if (x.edgeId == *want) go = &x;
      if (!go && first) go = resolve(xs, nav.requested());
      if (!go && xs.size() == 1) go = &xs[0];
      if (!go) return t;   // nobody has said where he goes from there
      first = false;
    }
    const RideEdge* to = g.findEdge(go->edgeId); if (!to) return t;
    if (turnSaid(xs, *go, *on, *to)) { t.ok = true; t.ahead = ahead; t.angle = go->angle; t.node = node; t.street = to->name; return t; }
    ahead += to->length; node = go->to; on = to;
  }
  return t;
}

}  // namespace ride
}  // namespace geo
