// transit_loop.hpp — game.ts's part of the transit: what the frame loop does about it (3532-3610, 3746-3772, 3911-3930), B and Escape (2684-2782), over geo/game/transit.hpp.
// Deterministic, no engine. `step` runs before the frame's hold is decided and returns why the rider is held ("" = not); `onBoard` is where the vehicle has them.
// PORT-ONLY, so that nobody is held for ever when nobody presses anything (the game runs without input for hours): AUTO_OFF_* puts a rider off a streetcar or a
// cable car; a wheel, balloon or gondola whose station has no street within MAX_DROP lets go through `abandon`; the wait for the gondola ends at GONDOLA_WAIT_MAX_S.
#pragma once
#include <map>
#include "../profile/transit.hpp"
#include "../ride/frame.hpp"
#include "../sim/trains.hpp"
#include "transit.hpp"

namespace geo {
namespace game {
inline const std::string GONDOLA_NAME = "Salesforce Park Gondola", LIFT_NAME = "Salesforce Park Lift";   // city/sf/bridges.ts:326, :359
constexpr double LIFT_SECONDS = 6;                                                                       // game.ts:103
constexpr double AUTO_OFF_S = 300, AUTO_OFF_MAX_S = 600, GONDOLA_WAIT_MAX_S = 240, STILL_OFF_S = 90, LINE_END_S = 2, END_NEAR_M = 80, STREET_NEAR_M = 25;                       // PORT-ONLY
TUNE(double, TR_SELF_S, 5);     // s the car that came for him stands within reach, then he gets on by himself (no hands); 0: only when asked
TUNE(double, TR_SELF_REST, 120); // s after getting off before that
constexpr double RAIL_GONDOLA_ID = -573719373;                                                           // game.ts:1713

class TransitLoop {
 public:
  Transit transit; Rides rides;
  bool on = true, touch = false; profile::Transit words;   // words: what runs here is called; on: the switch (off: nothing is offered, nothing held)
  std::string autoBoard;                              // test aid: board this kind ("1" = any) whenever one is offered, then hands off
  sim::Trains* trains = nullptr;
  std::function<double(double, double)> heightAt;
  std::function<void(const std::string&, const std::string&)> banner; std::function<void(const std::string&)> note;
  std::function<std::string()> placeName;             // game.ts:2387, for the banner on the way off
  std::function<void(bool aboard)> changed;           // boarded: the destination goes; off again: the caller may aim the delivery again
  struct Stats { long boards = 0, alights = 0, lifts = 0, abandoned = 0; std::map<std::string, double> aboardS; double longestS = 0; std::string longestKind; } stats;
  double aboardFor = 0, standsFor = 0;

  TransitLoop(ride::Navigator& n, const ride::RideGraph& g, ride::RiderFrame& f) : nav(n), graph(g), frame(f) {}
  bool aboard() const { return transit.aboard().has_value(); }
  std::string prompt() const {
    if (!on) return ""; std::string s = transit.prompt(), w = waits(); if (words.tram != "streetcar") for (size_t k; (k = s.find("streetcar")) != std::string::npos;) s.replace(k, 9, words.tram); const size_t i = w.empty() ? std::string::npos : s.find(" \u00b7 B to get off"); if (i != std::string::npos) s.insert(i, " \u00b7 " + w); return s;
  }
  /** aboard a car that stands: why, in a few words ("" = it runs) */
  std::string waits() const {
    if (!aboard() || !trains || transit.vehicleLost() || transit.aboard()->kind == TransitKind::wheel) return ""; const size_t i = (size_t)std::atoi(transit.aboard()->id.c_str()); if (i >= trains->trains.size()) return "";
    const auto& t = trains->trains[i]; if (t.wait > 0) return "leaves in " + std::to_string((int)std::ceil(t.wait)) + " s"; return t.v < 0.3 && t.held > 1.5 ? "waiting for the track to clear" : "";
  }

  // game.ts:2685 transitViews
  std::vector<VehicleView> views() {
    if (transit.aboard() && transit.aboard()->kind == TransitKind::wheel) return rides.views();
    std::vector<VehicleView> v; if (!trains) return transit.aboard() ? v : rides.views();
    if (transit.aboard()) { if (auto t = trains->train(std::atoi(transit.aboard()->id.c_str()))) v.push_back(view(*t)); return v; }
    for (size_t i = 0; i < trains->trains.size(); i++) { const int k = trains->rails[(size_t)trains->trains[i].rail].kind; if ((k != 2 && k != 3 && k != 5) || trains->endsWithin((int)i, END_NEAR_M)) continue; if (auto t = trains->train((int)i); t && !(std::hypot(t->x - riderAt.x, t->z - riderAt.z) < 60 && noStreetAhead((int)i))) { v.push_back(view(*t)); if ((int)i == trains->calledCar() && v.back().dwelling) v.back().near = +sim::TR_CALL_REACH; } }
    for (auto& r : rides.views()) v.push_back(r); return v;
  }
  /** PORT-ONLY: a tram of several parts with no street left to set him down on, at any stop ahead or at the end of its line (asked from the far end: one look as a rule) */
  bool noStreetAhead(int id) { const auto p = trains->aheadStops(id); for (size_t i = p.size(); i-- > 0;) { const auto q = place(p[i].x, p[i].z, 0); if (q && q->d <= MAX_DROP) return false; } return !p.empty(); }
  // game.ts:2704 placeOnGraph
  std::optional<Placed> place(double x, double z, double heading) const {
    const auto way = [](const ride::RideEdge& e) { return e.name == GONDOLA_NAME || e.name == LIFT_NAME; };
    auto got = ride::nearestOnGraph(graph, {x, z}, [&](const ride::RideEdge& e) { return way(e) || e.foot; }); if (!got || got->d > STREET_NEAR_M) got = ride::nearestOnGraph(graph, {x, z}, way);   // PORT-ONLY: a street rather than a foot way, if one is as near as this
    if (!got) return std::nullopt; const ride::RideEdge& e = graph.edge(got->edgeId);
    const Point a = ride::pointAlong(e.points, jsMax(0, got->s - 2)), b = ride::pointAlong(e.points, jsMin(e.length, got->s + 2)); double d = heading - std::atan2(b.x - a.x, b.z - a.z);
    while (d > JS_PI) d -= 2 * JS_PI; while (d < -JS_PI) d += 2 * JS_PI;
    return Placed{{got->edgeId, got->s, std::fabs(d) > JS_PI / 2}, got->d};
  }

  /** B, or a tap on the line (game.ts:2745) */
  void action() {
    if (!on) return;
    if (aboard()) {
      const bool wheel = transit.aboard()->kind == TransitKind::wheel;
      if (wheel && !rides.askOff()) { say(rides.current() && rides.current()->words() ? rides.current()->words()->wait : "off at the bottom, when the gondola comes round"); return; }
      const bool lost = transit.vehicleLost(); if (off()) { ban("Off you get", where()); return; }
      if (lost) { letGo(); ban("Off the transit", "put back on the nearest street"); } else say("no street to get off onto here"); return;
    }
    if (!transit.boardable()) return; const VehicleView v = *transit.boardable(); if (!board()) return;
    const std::string offAt = touch ? "tap to get off" : "B to get off";
    if (v.kind == TransitKind::wheel) {
      rides.boarded(v.id); const BoardRide* r = rides.current(); const RideWords* w = r ? r->words() : nullptr;
      ban("Aboard the " + (r ? r->rideName : std::string("wheel")), w ? w->sub + " \u00b7 " + w->wait : "once round, over the city \u00b7 " + offAt + " at the bottom");
    } else if (v.kind == TransitKind::gondola) {
      gondolaFrom = v.dwelling ? Point{v.x, v.z} : stationBy(riderAt).value_or(Point{v.x, v.z});   // (one on its way in: the station he waits at, else it would put him off there at once)
      const profile::Cabin& c = words.cabin; bool below = v.y - ground(v.x, v.z) <= 8;
      if (c.slope) { const auto top = gondolaTop(v.x, v.z); below = top && v.y < *top - 10; }
      ban("Aboard the " + c.name, below ? "up to " + c.upTo : "down to " + c.downTo);
    } else ban("Aboard the " + (!v.name.empty() ? v.name : v.kind == TransitKind::cable ? "cable car" : words.tram), offAt + " anywhere there is a street");
  }
  /** Escape while aboard: off, here, whatever it takes (game.ts:2730). False: not aboard */
  bool escape() { if (!aboard()) return false; letGo(); ban("Off the transit", "put back on the nearest street"); return true; }
  /** a jump (game.ts:4561): off whatever was carrying the rider, who is being placed elsewhere */
  void jumped() { if (aboard()) { ended(transit.aboard()->kind); transit.abandon([](double, double, double) { return std::optional<Placed>(); }); } gondolaFrom.reset(); liftTime = 0; liftUsed = -1; waited = 0; }

  /** one frame, before the hold: at, y, the rider as last drawn. Returns why they are held, "" when they ride */
  std::string step(double dt, Point at, double y) {
    riderAt = at; if (!on) { if (aboard()) letGo(); return ""; }
    if (aboard() || frames % 6 == 0) {   // game.ts:3532
      transit.update(at.x, at.z, views()); if (transit.vehicleLost()) { letGo(); ban("Off the transit", "the vehicle is no longer running"); }
    }
    if (trains) { const bool rail = aboard() && transit.aboard()->kind != TransitKind::wheel; trains->riderCar = rail ? std::atoi(transit.aboard()->id.c_str()) : -1; trains->askOff = rail && aboardFor > AUTO_OFF_S; }
    offFor += dt; if (!autoBoard.empty() && transit.boardable() && !aboard() && offFor > AUTOBOARD_AFTER_S && (autoBoard == "1" || autoBoard == kindName(transit.boardable()->kind) || transit.boardable()->id.rfind(autoBoard + ":", 0) == 0)) action();
    // PORT-ONLY: he stands at a stop, the car he waited for stands before him: aboard, without a key
    if (!aboard() && trains && TR_SELF_S > 0 && transit.boardable() && transit.boardable()->dwelling && trains->calledCar() >= 0 && transit.boardable()->id == std::to_string(trains->calledCar())) { if ((standsFor += dt) > TR_SELF_S && (stats.boards == 0 || offFor > TR_SELF_REST)) { standsFor = 0; action(); } } else standsFor = 0;
    // THE GONDOLA (game.ts:3547): a rider who reaches its way waits at the station and is put aboard the cabin when it is there
    const bool runs = trains && gondolaTop(at.x, at.z).has_value();   // (no cabin: the way is ridden, nobody waits for ever)
    if (!aboard() && runs && nav.edge().name == GONDOLA_NAME) {
      waited += dt; const auto cabin = transit.boardable();
      if (cabin && cabin->kind == TransitKind::gondola && cabin->dwelling && std::fabs(cabin->y - y) < 5 && board()) {
        gondolaFrom = Point{cabin->x, cabin->z}; ban("Aboard the gondola", y - ground(at.x, at.z) > 8 ? "down to Salesforce Plaza" : "up to Salesforce Park");
      } else if (waited > GONDOLA_WAIT_MAX_S) through();
      else if (frames % 120 == 0) say("waiting for the gondola");
    } else waited = 0;
    // THE LIFTS (game.ts:3564)
    if (!aboard() && nav.edge().name == LIFT_NAME && liftUsed != nav.position().edgeId) {
      const bool down = y - ground(at.x, at.z) > 8; if (liftTime == 0) say(down ? "the lift down\u2026" : "the lift up to the park\u2026"); liftTime += dt;
      if (liftTime >= LIFT_SECONDS) { liftUsed = nav.position().edgeId; liftTime = 0; through(); stats.lifts++; ban(down ? "Street level" : "Salesforce Park", ""); }
    } else if (nav.edge().name != LIFT_NAME) { liftUsed = -1; liftTime = 0; }
    // off the gondola at the other station (game.ts:3583)
    if (aboard() && transit.aboard()->kind == TransitKind::gondola && gondolaFrom && transit.aboard()->dwelling && jsHypot({transit.aboard()->x - gondolaFrom->x, transit.aboard()->z - gondolaFrom->z}) > 25) {
      const VehicleView c = *transit.aboard(); if (!off()) letGo(); gondolaFrom.reset(); const bool top = words.cabin.slope ? c.y > gondolaTop(c.x, c.z).value_or(0) - 10 : c.y - ground(c.x, c.z) > 8;
      ban(top ? words.cabin.top : words.cabin.bottom, touch ? "the transit line takes you off any transit; here it is automatic" : "B gets you off any transit; here it is automatic");
    }
    // off a wheel or a balloon (game.ts:3590)
    if (aboard() && transit.aboard()->kind == TransitKind::wheel && rides.dueOff()) { const std::string b = rides.current() && !rides.current()->offBanner.empty() ? rides.current()->offBanner : "Back on the ground"; if (!off()) letGo(); ban(b, where()); }
    if (aboard()) {
      aboardFor += dt; stats.aboardS[kindName(transit.aboard()->kind)] += dt; const auto k = transit.aboard()->kind;
      // one that stands (the end of its line while it is in sight, a jam) lets him go: he may never touch a key (the wheels turn slowly and end by themselves)
      if (k != TransitKind::wheel) { const VehicleView& a = *transit.aboard(); if (!stoodAt || jsHypot({a.x - stoodAt->x, a.z - stoodAt->z}) > 3) { stoodAt = Point{a.x, a.z}; stoodFor = 0; } else if ((stoodFor += dt) > STILL_OFF_S) { stoodFor = 0; if (off()) ban("Off you get", where()); else { letGo(); ban("Off the transit", "put back on the nearest street"); } } }
      if ((k == TransitKind::streetcar || k == TransitKind::cable) && aboardFor > AUTO_OFF_S && (transit.aboard()->dwelling || aboardFor > AUTO_OFF_S + 60) && off()) ban("Off you get", where());
      else if (aboardFor > AUTO_OFF_MAX_S) { letGo(); ban("Off the transit", "put back on the nearest street"); }
    }
    // PORT-ONLY: the last stop with a street: no street at any stop further on, nor at the end, so he is set down here
    if (aboard() && trains && transit.aboard()->kind == TransitKind::streetcar) { const bool stop = transit.aboard()->dwelling; if (stop && !wasDwell && aboardFor > 8 && noStreetAhead(std::atoi(transit.aboard()->id.c_str())) && off()) ban("End of the line", where()); wasDwell = stop; } else wasDwell = false;
    // PORT-ONLY: a tram of several parts changes ends at the end of its line: he is set down there, after it has stood a moment
    if (aboard() && trains && trains->lineEnd && transit.aboard()->kind != TransitKind::wheel) { if ((endFor += dt) > LINE_END_S) { endFor = 0; if (off()) { trains->lineEnd = false; ban("End of the line", where()); } } } else endFor = 0;
    if (!aboard()) { stoodAt.reset(); stoodFor = 0; }
    frames++;
    if (aboard()) return "riding"; if (runs && nav.edge().name == GONDOLA_NAME) return "gondola"; if (nav.edge().name == LIFT_NAME && liftUsed != nav.position().edgeId) return "lift"; return "";
  }

  std::optional<double> gondolaLook;   // which way he faces in it
  /** where the vehicle has the rider (game.ts:3911-3930) */
  std::optional<ride::OnBoard> onBoard() {
    if (!aboard()) return std::nullopt; const VehicleView& v = *transit.aboard(); ride::OnBoard b; b.x = v.x; b.z = v.z; b.y = v.y; b.heading = v.heading; b.cable = v.kind == TransitKind::cable; b.inside = v.kind == TransitKind::streetcar || v.kind == TransitKind::wheel;
    if (b.cable && trains) {   // in the open grip section, off the bike (sf/trains.ts:283 PLAYER_SPOT)
      const int id = std::atoi(v.id.c_str()); double len = 8.4; for (auto& t : trains->transitBodies) if (t.id == v.id + ":0") len = t.len;
      if (const auto p = trains->carPoint(id, len > 8.8 ? 3.15 : 2.35, 0.92)) { b.x = p->x; b.z = p->z; b.heading = p->heading; b.y = p->y; }
    }
    if (v.kind == TransitKind::gondola && !words.cabin.slope) {   // PORT-ONLY: Salesforce Park's cabin (park_cabin.hpp, parkCabinInside): he stands at its rear and looks ahead through the panes, slowly from side to side; the bicycle is out of sight
      constexpr double EYE = .54 + 1.62, REAR = 1.15; if (!gondolaLook) gondolaLook = v.heading; double turn = std::remainder(v.heading - *gondolaLook, 2 * M_PI); if (std::fabs(turn) > M_PI / 2) turn = std::remainder(turn - M_PI, 2 * M_PI);   // (one that sets off backwards does not spin him round)
      *gondolaLook += turn * .1; const double h = *gondolaLook, look = h + .55 * std::sin(aboardFor * .22); b.inside = b.cam = true; b.eye = {v.x - std::sin(h) * REAR, v.y + EYE, v.z - std::cos(h) * REAR}; b.look = {b.eye[0] + std::sin(look) * 10, b.eye[1] - 1.4, b.eye[2] + std::cos(look) * 10};
    } else gondolaLook.reset();
    if (v.kind == TransitKind::wheel) if (const auto c = rides.cameraAboard()) { b.cam = true; b.eye = {c->eye[0], c->eye[1], c->eye[2]}; b.look = {c->look[0], c->look[1], c->look[2]}; }
    return b;
  }
  static const char* kindName(TransitKind k) { return k == TransitKind::cable ? "cable" : k == TransitKind::streetcar ? "streetcar" : k == TransitKind::gondola ? "gondola" : "wheel"; }
  // life.ts:294 gondolaTop
  std::optional<double> gondolaTop(double x, double z) const {
    std::optional<double> best; double bd = INFINITY; if (!trains) return best;
    for (auto& r : trains->rails) { if (r.dead || r.kind != 5 || !r.heights) continue; double d = INFINITY; for (auto& p : r.points) d = jsMin(d, jsHypot({p.x - x, p.z - z})); if (d < bd) { bd = d; double h = -INFINITY; for (double q : *r.heights) h = jsMax(h, q); best = h; } }
    return best;
  }

 private:
  Point riderAt{0, 0};
  std::optional<Point> stationBy(Point p) const {
    std::optional<Point> o; double bd = INFINITY; if (trains) for (auto& r : trains->rails) if (!r.dead && r.kind == 5 && !r.points.empty()) for (auto* e : {&r.points[0], &r.points.back()}) { const double d = jsHypot({e->x - p.x, e->z - p.z}); if (d < bd) { bd = d; o = Point{e->x, e->z}; } } return o;
  }
  static constexpr double AUTOBOARD_AFTER_S = 20;
  ride::Navigator& nav; const ride::RideGraph& graph; ride::RiderFrame& frame;
  std::optional<Point> gondolaFrom, stoodAt; double stoodFor = 0, endFor = 0; bool wasDwell = false; double liftTime = 0, waited = 0, offFor = AUTOBOARD_AFTER_S; ride::Id liftUsed = -1; long frames = 0;
  std::string where() const { return placeName ? placeName() : nav.edge().name; }
  void ban(const std::string& a, const std::string& b) { if (banner) banner(a, b); }
  void say(const std::string& s) { if (note) note(s); }
  double ground(double x, double z) const { return heightAt ? heightAt(x, z) : 0; }
  static VehicleView view(const sim::TrainInfo& t) { VehicleView v; v.id = std::to_string(t.id); v.kind = t.kind == 3 ? TransitKind::cable : t.kind == 5 ? TransitKind::gondola : TransitKind::streetcar; v.x = t.x; v.z = t.z; v.y = t.y; v.heading = t.heading; v.speed = t.v; v.dwelling = t.wait > 0; return v; }
  Placer placer() const { return [this](double x, double z, double h) { return place(x, z, h); }; }
  void ended(TransitKind k) { if (k == TransitKind::wheel) rides.alighted(); if (aboardFor > stats.longestS) { stats.longestS = aboardFor; stats.longestKind = kindName(k); } stats.alights++; aboardFor = 0; offFor = 0; }
  bool board() { const auto& p = nav.position(); if (!transit.board({p.edgeId, p.s, p.reversed})) return false; stats.boards++; aboardFor = 0; if (changed) changed(true); return true; }
  void back(const GraphPosition& p) { nav.placeAt({p.edgeId, p.s, p.reversed}); frame.camHeading = nav.heading(); if (changed) changed(false); }   // game.ts:2719 backOnStreet
  bool off() { const auto k = transit.aboard()->kind; const auto pos = transit.alight(placer()); if (!pos) return false; ended(k); back(*pos); return true; }
  void letGo() { const auto k = transit.aboard()->kind; const auto pos = transit.abandon(placer()); ended(k); stats.abandoned++; if (pos) back(*pos); }
  /** out at the other end, onto the way beyond (game.ts:3571) */
  void through() {
    const auto pos = nav.position(); const ride::RideEdge& e = nav.edge(); const std::string name = e.name; const ride::Id far = pos.reversed ? e.a : e.b; const double len = e.length;
    const ride::RideEdge* next = nullptr; if (const ride::Node* n = graph.findNode(far)) for (ride::Id id : n->edges) { const ride::RideEdge* q = graph.findEdge(id); if (q && q->id != pos.edgeId && q->name != name) { next = q; break; } }
    if (next) { const bool out = next->a == far; back({next->id, out ? jsMin(0.5, next->length / 2) : jsMax(next->length / 2, next->length - 0.5), !out}); }
    else { liftUsed = pos.edgeId; back({pos.edgeId, pos.reversed ? 0.05 : len - 0.05, pos.reversed}); }
  }
};
}  // namespace game
}  // namespace geo
