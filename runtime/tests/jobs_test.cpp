// jobs_test — deliveries and tours ridden by nobody: the game's traffic, people, lights and the free rider, headless. Built by build/live/dl/b.sh, run by build/live/dl/run.sh; what it found: build/live/notes/deliveries.md
//   jobs CITY SEED N WATTS   N deliveries one after another, taken by themselves.   JOB: seconds, target, share of it, stars, metres, ridden, climb, longest stop and where, seconds on motorways / against a one-way, falls
//   tours CITY K WATTS       tour K to its end, then the next order.                TOUR, CARD (each card: how far, at what angle, seconds of its 16 in view), WAY (seconds a kind of way), NEXT
#define main free_main
#include "free_rider_test.cpp"
#undef main
#include "game/deliveries.hpp"
#include "game/rating.hpp"
#include "game/tour.hpp"
#include "../geo/places/tours.hpp"
#include "test_profile.hpp"
static const double TRACE = std::getenv("TRACE") ? std::atof(std::getenv("TRACE")) : 0;
struct Watch {   // what is counted over a job or a tour
  double s = 0, m = 0, climb = 0, low = NAN, motor = 0, against = 0, still = 0, most = 0, stopped = 0, solid = 0; Point mark, mostAt; std::string mostWhy; long falls0 = 0, bumps0 = 0; std::map<std::string, double> kinds, againstOn; bool on = false;
};
struct Card { std::string what, name; Point at; double s = 0, most = 16, seen = 0, d0 = 0, a0 = 0, dMin = 1e9; bool clear0 = false; };
int main(int argc, char** argv) {
  const std::string mode = argv[1], city = argv[2]; const int k = std::atoi(argv[3]); const bool jobs = mode == "jobs"; const int N = jobs ? std::atoi(argv[4]) : 0; const double watts = std::atof(argv[jobs ? 5 : 4]), dt = .05;
  const auto& all = testProfile(city).places<geo::places::Tours>(); if (!jobs && k >= (int)all.tours.size()) return 0;
  sim::CROWD_some = sim::CROWD_busy; Town c(city, 3); c.watts = watts; const double SP = std::getenv("SPEEDUP") ? std::atof(std::getenv("SPEEDUP")) : 1; c.frame->ride.speedup = SP; const bool paris = c.cd.profile->people.density > 1;
  if (paris) { c.crowd->cycling = 1.6; c.crowd->density = 2; }
  const auto local = [&](double la, double lo) { const auto z = c.cd.proj->toLocal({la, lo}); return game::TourPt{z.x, z.z}; };
  game::DeliveryGlue glue(c.cd.tiles, c.map, c.rides, c.cd.index, [&](double x, double z) { return c.cd.heightAt(x, z); }); std::unique_ptr<game::DeliveryDriver> drv;
  Point at{0, 0}; Watch w; int tx = 1 << 30, tz = 0; std::vector<Card> cards; const auto hyp = [](Point a, Point b) { return std::hypot(a.x - b.x, a.z - b.z); };
  const auto ang = [&](Point q) { return std::fabs(std::remainder(std::atan2(q.x - at.x, q.z - at.z) - c.loop->out.camHeading, 2 * M_PI)) * 57.3; };
  const auto clear = [&](Point q) { const double d = hyp(at, q), y0 = c.loop->out.groundY + 1.7, y1 = c.cd.heightAt(q.x, q.z) + 12; for (double s = 3; s < d - 35; s += 3) if (c.world->solid(at.x + (q.x - at.x) * s / d, at.z + (q.z - at.z) * s / d, y0 + (y1 - y0) * s / d)) return false; return true; };
  const auto step = [&] {
    c.stream(at, 2); if (tx != c.cx || tz != c.cz) { tx = c.cx; tz = c.cz; glue.refresh(); } const auto& o = c.step(dt); w.m += hyp(o.at, at) < 5 ? hyp(o.at, at) : 0; at = o.at; w.s += dt;
    if (std::isnan(w.low)) w.low = o.groundY; if (o.groundY > w.low + 1) { w.climb += o.groundY - w.low; w.low = o.groundY; } else w.low = std::min(w.low, o.groundY);
    const auto& e = c.nav->edge(); if (ride::carsOnly(e)) w.motor += dt; if (e.oneway && !e.foot && c.nav->position().reversed != e.onewayBack) { w.against += dt; w.againstOn[e.name] += dt; } w.kinds[(e.foot ? "foot:" : "") + e.kind + (e.passage ? ":passage" : "") + (e.tunnel ? ":tunnel" : "")] += dt; if (c.world->solid(c.rider->x, c.rider->z, c.rider->y)) w.solid += dt;
    if (hyp(at, w.mark) > 2) { w.mark = at; w.still = 0; } else { w.still += dt; if (w.still > 3) w.stopped += w.still - dt > 3 ? dt : 3; if (w.still > w.most) { w.most = w.still; w.mostAt = at; w.mostWhy = c.loop->holdWhy + "/" + e.name; } }
    for (auto& q : cards) if (q.s < q.most) { q.s += dt; const double d = hyp(at, q.at); q.dMin = std::min(q.dMin, d); if (ang(q.at) < 50 && clear(q.at)) q.seen += dt; }
  };
  const auto fresh = [&] { const Point p = w.mark; w = Watch{}; w.mark = p; w.falls0 = c.tumbles; w.bumps0 = c.loop->stats.collisions; };
  const auto start = [&] { drv = std::make_unique<game::DeliveryDriver>(glue, game::DeliveryDriver::config(glue, c.cd.index, *c.cd.profile, c.root, true, 12.0, true), k + 1); drv->attach(*c.loop); drv->delivered = k % 5 * 3; drv->delivery.level = game::DeliveryDriver::levelFor(drv->delivered); };
  std::printf("# %s %s %d at %.0f W\n", mode.c_str(), city.c_str(), k, watts);
  if (jobs) {
    if (k) c.jump(k); at = c.nav->at(); start(); int done = 0, spoiled = 0; double waited = 0, acceptedAt = 0, now = 0; Point from = at;
    drv->onEvent = [&](const game::DeliveryEvent& e, std::optional<Point>) {
      if (e.kind == game::DeliveryEvent::accepted) { std::printf("NEXT order taken after %.0f s\n", now - acceptedAt); fresh(); from = at; }
      if (e.kind == game::DeliveryEvent::pickedUp) std::printf("PICK %.0f s %.0f m\n", w.s, w.m);
      if (e.kind == game::DeliveryEvent::spoiled || e.kind == game::DeliveryEvent::forfeit) { spoiled++; std::printf("LOST %d %.0f s\n", (int)e.kind, w.s); acceptedAt = now; }
      if (e.kind == game::DeliveryEvent::delivered) { done++; acceptedAt = now; const double x = game::expectedSeconds(e.job.metres, game::STEADY_PACE * SP, paris ? 1.8 : 1); const auto r = game::rate(e.job.metres, e.seconds, e.bumps, 1, game::STEADY_PACE * SP, .5, paris ? 1.8 : 1, c.cd.profile->words->shouts);
        std::printf("JOB\t%s\t%d\t%.0fW\t%.0f s\tof %.0f\t%.2f\t%d*\tcrow %.0f m\trode %.0f m\tclimb %.0f\tstood %.0f most %.0f at %.0f,%.0f %s\tmotor %.0f\tagainst %.0f %s\tfalls %ld bumps %d wall %.1f\n", city.c_str(), k, watts, e.seconds, x, e.seconds / x, r.stars, e.job.metres, w.m, w.climb, w.stopped, w.most, w.mostAt.x, w.mostAt.z, w.mostWhy.c_str(), w.motor, w.against, w.againstOn.empty() ? "" : w.againstOn.begin()->first.c_str(), c.tumbles - w.falls0, e.bumps, w.solid); std::fflush(stdout); } };
    for (; done + spoiled < N && now < N * 3600.0; now += dt) step(); if (done + spoiled < N) std::printf("JOB\t%s\t%d\tNEVER phase %d at %.0f,%.0f ridden %.0f m\n", city.c_str(), k, (int)drv->delivery.phase, at.x, at.z, w.m); (void)waited; return 0;
  }
  const game::Tour& T = all.tours[(size_t)k]; if (!c.goTo(T.stops[0].lat, T.stops[0].lon)) return 1; at = c.nav->at(); game::TourGuide g(T, local); game::Sights si(all, local);
  const auto aim = [&] { const auto* q = g.target(); c.frame->tourMode = c.frame->guided = q != nullptr; c.frame->deliveryRouted = false; if (!q) { c.frame->clearRoute(); return; } c.frame->destination = Point{q->x, q->z}; c.frame->tour.reset(); c.frame->replan(); };   // ride_port.cpp tour_route
  const auto card = [&](const char* what, const std::string& n, Point q) { Card d; d.what = what; d.name = n; d.at = q; d.d0 = hyp(at, q); d.a0 = ang(q); d.clear0 = clear(q); cards.push_back(d); };
  if (const char* f = std::getenv("FROM")) { g.next = std::atoi(f); const auto& b = T.stops[(size_t)g.next - 1]; c.goTo(b.lat, b.lon); at = c.nav->at(); }   // begins at an earlier stop
  aim(); double none = 0, nearest = 1e18, nearAt = 0, lastCard = -1e18, sightT = 0, legS = 0; int passed = 0; std::vector<game::TourPt> own; for (auto& s : g.stops) if (s.n) own.push_back({s.x, s.z});
  while (!g.done() && w.s < 6 * 3600) {   // engine/app/tours.cpp guideStep
    step(); legS += dt; auto& r = c.frame->route; const double left = r ? r->length : -1; none = r ? 0 : none + dt; if (r && left < nearest - 20) { nearest = left; nearAt = w.s; }
    if (TRACE && std::fmod(legS, TRACE) < dt) { const auto& e = c.nav->edge(); std::printf("T %.0f to %s left %.0f at %.0f,%.0f v %.1f e%lld %s %s one %d rev %d end %.0f,%.0f nodes %zu turn %d\n", legS, g.target()->name.c_str(), left, at.x, at.z, c.loop->out.state.speed, (long long)e.id, e.kind.c_str(), e.name.c_str(), (int)e.oneway, (int)c.nav->position().reversed, r ? r->target.at.x : 0, r ? r->target.at.z : 0, r ? r->nodes.size() : 0, r ? (int)r->turnRound : -1); }
    const auto* t = g.target(); if (!c.frame->destination || c.frame->destination->x != t->x) aim(); std::vector<game::GuideEvent> ev; if (none > 20 || w.s - nearAt > 900) { passed++; std::printf("PASSED OVER %s at %.0f,%.0f (no way %.0f s)\n", t->name.c_str(), at.x, at.z, none); if (auto e = g.skip()) ev.push_back(*e); }
    else ev = g.update({at.x, at.z}, r ? std::optional<double>(left) : std::nullopt, r ? std::optional<game::TourPt>(game::TourPt{r->target.at.x, r->target.at.z}) : std::nullopt);
    for (auto& e : ev) { if (e.kind == game::GuideEvent::approach) { lastCard = w.m; card("stop", e.stop.name, {e.stop.x, e.stop.z}); cards.back().most = 56; } else { if (!cards.empty() && cards.back().most > 16) cards.back().most = std::max(16., cards.back().s + 7); none = 0; nearest = 1e18; nearAt = w.s; legS = 0; if (!g.done()) aim(); } }
    if ((sightT -= dt) <= 0 && !g.done()) { sightT = .25; const bool on = !cards.empty() && cards.back().s < cards.back().most; if (auto q = si.update({at.x, at.z}, own, [&] { return !on && (left < 0 || left > 250) && w.m - lastCard > 250; }, true, c.loop->out.camHeading)) { lastCard = w.m; card("way", q->name, {q->x, q->z}); } }
  }
  const Watch tw = w; for (int i = 0; i < 320; i++) step();
  std::printf("TOUR\t%s\t%s\t%s\t%.0f min\t%.1f km of %.1f\tclimb %.0f\tpassed over %d\tstood %.0f most %.0f at %.0f,%.0f %s\tmotor %.0f\tagainst %.0f\tfalls %ld wall %.1f\n", city.c_str(), T.id.c_str(), g.done() ? "ends" : "NEVER ENDS", tw.s / 60, tw.m / 1000, T.stats.km, tw.climb, passed, tw.stopped, tw.most, tw.mostAt.x, tw.mostAt.z, tw.mostWhy.c_str(), tw.motor, tw.against, c.tumbles, tw.solid);
  std::printf("WAY\t%s", T.id.c_str()); for (auto& [n, s] : tw.kinds) std::printf("\t%s %.0f", n.c_str(), s); std::printf("\nAGAINST\t%s", T.id.c_str()); for (auto& [n, s] : tw.againstOn) if (s > 3) std::printf("\t%s %.0f", n.c_str(), s); std::printf("\n");
  for (auto& q : cards) std::printf("CARD\t%s\t%s\t%s\tat %.0f m\tangle %.0f\t%s\tseen %.0f of %.0f s\tnearest %.0f m\n", T.id.c_str(), q.what.c_str(), q.name.c_str(), q.d0, q.a0, q.clear0 ? "clear" : "hidden", q.seen, q.s, q.dMin);
  start(); double took = -1; drv->onEvent = [&](const game::DeliveryEvent& e, std::optional<Point>) { if (e.kind == game::DeliveryEvent::accepted && took < 0) took = w.s; }; fresh(); for (double q = 0; q < 180; q += dt) step(); std::printf("NEXT\t%s\torder taken after %.0f s, %.0f m ridden in 180 s\n", T.id.c_str(), took, w.m); return 0;
}
