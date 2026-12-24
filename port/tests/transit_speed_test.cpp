// transit_speed_test — how fast a vehicle carries the rider from stop to stop against his bicycle at 150 W from the same place to the same place, with the game's traffic, people, lights and boarding.
//   tools/ml1.sh build transit_speed_test ; tools/ml1.sh run 'bin/transit_speed_test san-francisco streetcar 3'   (streetcar | cable | gondola, SPOT)   ; ... CITY wait SPOT: how long he stands at a stop until a car is there
// RIDE kind spot metres seconds stops stopS standS maxkmh climb bikeMetres bikeS bikeThere endWhy street ; all by build/live/ts/run.sh TAG
#define main free_main
#include "free_rider_test.cpp"
#undef main
#include "sim/track_run.hpp"
#include "game/transit_loop.hpp"
#include "game/transit_lights.hpp"
#include "game/park_gondola.hpp"
struct RailTile { std::vector<sim::TrainRailIn> rails; std::vector<Point> stops; };
// what the rider's car runs through: its own boxes (every car of the train) against vehicles, parked cars and people; an entry counts once until they are apart again
struct Hits { std::map<std::string, double> now; std::map<std::string, int> n; double foot = 0;
  void look(const sim::Trains& T, int id, const sim::Traffic& tr, const sim::Crowd& cr, double dt, bool log, double s) {
    std::vector<std::pair<sim::Box, double>> me; double tv = 0; const std::string pre = std::to_string(id) + ":"; for (auto& b : T.transitBodies) if (b.id.compare(0, pre.size(), pre) == 0) { sim::Box o = sim::boxOf(b.x, b.z, b.heading, {b.len, b.wid}); o.halfLen -= .05; o.halfWid -= .05; me.push_back({o, b.y}); tv = b.speed; }
    std::map<std::string, double> t; const auto chk = [&](const std::string& kind, int k, const sim::Box& o, std::optional<double> lv, double v, double h) { for (auto& m : me) { if (std::hypot(m.first.x - o.x, m.first.z - o.z) > 25 || (lv && std::fabs(*lv - m.second) > 2.5) || !sim::overlap(m.first, o)) continue; const std::string key = kind + std::to_string(k); const auto was = now.find(key); t[key] = (was == now.end() ? 0 : was->second) + dt; if (was == now.end()) { n[kind]++; if (log) { const auto wa = T.rideWay.at({o.x, o.z}, 8); const double f = (o.x - m.first.x) * std::sin(T.train(id)->heading) + (o.z - m.first.z) * std::cos(T.train(id)->heading); std::printf("HIT\t%s\t%d\tt %.1f\ttram v %.1f\tother v %.1f\tangle %.0f\talong %.1f of %.1f\tway %.1f %.1f of %.1f\tat %.0f,%.0f\n", kind.c_str(), k, s, tv, v, std::fabs(std::remainder(h - T.train(id)->heading, 2 * M_PI)) * 57.3, f, m.first.halfLen, wa ? wa->lat : 99, wa ? wa->ahead : 99, T.rideWay.half, o.x, o.z); } } return; } };
    for (auto& v : tr.all()) chk("car", v->id, sim::boxOf(v->at.x, v->at.z, v->heading, v->size ? *v->size : sim::Size{4.4, 1.9}), v->level ? v->level : v->y, v->speed, v->heading);
    int i = 0; for (auto* p : tr.parkedList()) chk("parked", i++, sim::boxOf(p->at.x, p->at.z, p->heading, p->size ? *p->size : sim::Size{4.4, 1.9}), p->y, 0, p->heading);
    for (auto& w : cr.all()) chk(w->kind == sim::WalkerKind::Cycle ? "cycle" : "foot", w->id, sim::Box{w->at.x, w->at.z, w->heading, .2, .2}, w->level ? w->level : w->y, w->speed, w->heading);
    now = t; } };
int main(int argc, char** argv) {
  const std::string city = argv[1], mode = argv[2]; const int spot = std::atoi(argv[3]); const bool waits = mode == "wait"; const bool sf = city[0] == 's', LOGT = std::getenv("TS_LOG") != nullptr;
  const int want = mode == "cable" ? 3 : mode == "gondola" ? 5 : 2;
  Town c(city, 2); c.watts = 150; std::map<std::pair<int, int>, RailTile> rt; std::vector<std::pair<int, int>> all(c.have.begin(), c.have.end()); std::vector<Point> posts; std::vector<std::vector<Point>> tracks, lifts;
  for (size_t i = 0; i < all.size(); i += 64) for (auto& lt : c.cd.readSome({all.begin() + i, all.begin() + std::min(all.size(), i + 64)}, 4)) { if (!lt.present) continue; RailTile& q = rt[{lt.x, lt.z}]; for (auto& f : lt.t.furniture) if (f.kind == "tramstop") { q.stops.push_back({f.x, f.z}); posts.push_back({f.x, f.z}); }
    for (auto& r : lt.t.rails) { sim::TrainRailIn x; x.id = r.id; x.kind = r.kind; x.cable = r.cable; x.light = r.light; x.funicular = r.funicular; x.disused = r.disused; x.points.assign(r.points.begin(), r.points.end()); x.heights = r.heights; q.rails.push_back(x);
      std::vector<Point> w; for (size_t k = 0; k + 1 < x.points.size(); k += 2) w.push_back({x.points[k], x.points[k + 1]}); if (r.funicular && r.heights) lifts.push_back(w); else if (r.kind == "tram" && !r.disused && !r.light && r.cable == (want == 3)) tracks.push_back(w); } }
  if (sf && c.cd.proj) { const auto g = game::parkGondola(*c.cd.proj); std::vector<Point> w; for (size_t k = 0; k + 1 < g.points.size(); k += 2) w.push_back({g.points[k], g.points[k + 1]}); lifts.push_back(w); }
  std::vector<Point> spots; if (want == 5) for (auto& w : lifts) spots.push_back(w[0]); else for (auto& p : posts) { bool on = false; for (auto& w : tracks) for (size_t k = 1; k < w.size() && !on; k++) { const double l = std::max(.01, std::hypot(w[k].x - w[k - 1].x, w[k].z - w[k - 1].z)); for (double s = 0; s <= l && !on; s += 4) on = std::hypot(w[k - 1].x + (w[k].x - w[k - 1].x) * s / l - p.x, w[k - 1].z + (w[k].z - w[k - 1].z) * s / l - p.z) < 10; } if (on) spots.push_back(p); }
  if (spots.empty() || (want == 5 && spot >= (int)spots.size())) return 1; const Point p = spots[(size_t)(spot * 37) % spots.size()];
  sim::Trains T(c.cd.regionId == "paris" ? sim::stockParis() : sim::stockSF()); T.heightAt = [&](double x, double z) { return c.cd.heightAt(x, z); };
  const auto near = [&c](double x, double z) { std::vector<const ride::RideEdge*> o; const auto [a, b] = c.cd.tileOf(x, z); for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { auto it = c.cd.edgesIn.find(tileKeyStr(a + dx, b + dz)); if (it != c.cd.edgesIn.end()) for (const PackedEdge& e : it->second) if (const ride::RideEdge* g = c.map.findEdge((ride::Id)e.id)) o.push_back(g); } return o; };
  T.trackDirection = [&](const std::vector<ProfPt>& q) { return sim::trackRun(q, near); };
  std::set<std::pair<int, int>> on; const auto feed = [&](Point q) { const auto [a, b] = c.cd.tileOf(q.x, q.z); for (int dz = -3; dz <= 3; dz++) for (int dx = -3; dx <= 3; dx++) { const std::pair<int, int> k{a + dx, b + dz}; auto it = rt.find(k); if (it == rt.end() || !on.insert(k).second) continue; T.addStops(it->second.stops); T.addRails(it->second.rails, tileKeyStr(k.first, k.second)); } for (auto it = on.begin(); it != on.end();) if (std::max(std::abs(it->first - a), std::abs(it->second - b)) > 4) { T.dropTile(tileKeyStr(it->first, it->second)); it = on.erase(it); } else ++it; };
  if (sf && c.cd.proj) T.addRails({game::parkGondola(*c.cd.proj)}, "park");
  game::TransitLoop tl(*c.nav, c.rides, *c.frame); tl.trains = &T; tl.paris = !sf; tl.heightAt = T.heightAt; std::string lastBan; tl.banner = [&](const std::string& a, const std::string&) { lastBan = a; }; game::TransitLights lights;
  Point at = p; double groundY = 0; bool stand = true; const double dt = .05; double now = 0;
  c.loop->beforeTraffic = [&] { c.traffic->setTransit(T.transitBodies); c.traffic->clearWay = T.wayAhead; c.traffic->tramWay = c.crowd->tramWay = T.rideWay; T.riderAboard = tl.aboard(); T.watch = c.loop->freeStep ? &c.traffic->watch : nullptr; };
  c.loop->heldFor = [&](double d) -> std::string { const auto& o = tl.transit.aboard(); lights.step(d, o && o->kind != game::TransitKind::wheel && o->kind != game::TransitKind::gondola ? std::atoi(o->id.c_str()) : -1, T, c.rides, *c.signals, c.traffic->clock()); const std::string w = tl.step(d, at, groundY); return !w.empty() ? w : stand ? "frozen" : ""; };
  c.loop->onBoard = [&] { return tl.onBoard(); };
  const auto put = [&](Point q) { const auto g = ride::nearestOnGraph(c.rides, q); if (!g) return; c.stream(q); c.nav->placeAt({g->edgeId, g->s, false}); c.rider->place(); at = {c.rider->x, c.rider->z}; };
  const auto step = [&] { c.stream(at); feed(at); const auto& o = c.loop->step(dt); at = o.at; groundY = o.groundY; std::vector<sim::Obst> vs, ws; for (auto& v : c.traffic->all()) vs.push_back({v->at.x, v->at.z, v->size ? v->size->len : 4.4, v->size ? v->size->wid : 1.9, v->speed, v->heading}); for (auto& v : c.crowd->all()) ws.push_back({v->at.x, v->at.z}); T.update(dt, vs, ws, at, at, 420); now += dt; };
  const auto nameAt = [&](Point q) { std::string n = "-"; double bd = 40; for (auto* e : near(q.x, q.z)) if (!e->foot && !e->name.empty()) for (auto& a : e->points) { const double d = std::hypot(a.x - q.x, a.z - q.z); if (d < bd) { bd = d; n = e->name; } } return n; };
  put(p); for (int i = 0; i < 20 * 25; i++) step();
  if (waits) {   // at one stop after another round here: until a car one may board is within reach and stands
    for (int n = 0; n < 6; n++) { const Point q = spots[(size_t)(spot * 37 + n * 5) % spots.size()]; put(q); double w = 0; bool got = false; for (; w < 300 && !got; w += dt) { step(); const auto& b = tl.transit.boardable(); got = b && b->dwelling && b->kind != game::TransitKind::gondola; } std::printf("WAIT\t%d\t%.0f\t%d\t%s\n", spot, w, (int)got, nameAt(q).c_str()); }
    return 0;
  }
  // aboard: a car of the kind that stands at a stop, the nearest
  int id = -1; for (int i = 0; i < 20 * 240 && !tl.aboard(); i++) {
    step(); double bd = 1e9; int b = -1; for (size_t k = 0; k < T.trains.size(); k++) { const auto q = T.train((int)k); if (!q || q->kind != want || q->wait < 1.5 || T.trains[k].spin.value_or(0) < 0) continue; if (want != 5) { double s = 99; for (auto& z : T.tramStops) s = std::min(s, std::hypot(z.x - q->x, z.z - q->z)); if (s > 25) continue; } const double d = std::hypot(q->x - at.x, q->z - at.z); if (d < bd) { bd = d; b = (int)k; } }
    if (b < 0 || bd > 500) continue; const auto q = *T.train(b); if (bd > 15) { put({q.x, q.z}); for (int j = 0; j < 8; j++) step(); } if (tl.transit.boardable() && !tl.aboard()) { tl.action(); if (tl.aboard()) id = std::atoi(tl.transit.aboard()->id.c_str()); }
  }
  if (id < 0) { std::printf("NOCAR\t%s\t%d\n", mode.c_str(), spot); return 0; }
  while (tl.aboard() && T.train(id) && T.train(id)->wait > 0) step();
  const Point from = at; const double y0 = c.cd.heightAt(at.x, at.z); double m = 0, s = 0, stopS = 0, standS = 0, top = 0, one = 0, longest = 0; int stops = 0; bool was = false; Hits hits; Point w = at; std::string why = "time"; std::map<std::string, double> hot;
  for (; s < 290; s += dt) {
    step(); if (!tl.aboard()) { why = "off:" + lastBan; break; } const auto q = T.train(id); if (!q) { why = "gone"; break; } hits.look(T, id, *c.traffic, *c.crowd, dt, LOGT, s); const double d = std::hypot(q->x - w.x, q->z - w.z); w = {q->x, q->z}; m += d; top = std::max(top, q->v); { const auto& t = T.trains[(size_t)id]; const std::string k = q->wait > 0 ? "wait" : (t.lim ? std::string(1, t.lim) : std::string("free")) + (q->v < .3 ? " still" : q->v < 6 ? " slow" : " fast"); hot[k] += dt; } if (q->wait > 0) stopS += dt; else if (q->v < .3) { standS += dt; one += dt; longest = std::max(longest, one); if (LOGT && std::fmod(one, 5) < dt) { std::printf("STAND %.0f s at %.0f,%.0f held %.1f", one, q->x, q->z, T.trains[(size_t)id].held); for (auto& v : c.traffic->all()) if (std::hypot(v->at.x - q->x, v->at.z - q->z) < 18) { const auto a = T.rideWay.at(v->at, 5); if (a && a->ahead > -2) std::printf(" | car %d lat %.1f ahead %.1f angle %.0f v %.1f out %.1f dev %.1f give %.1f why %s/%s", v->id, a->lat, a->ahead, std::acos(std::clamp(std::sin(v->heading) * a->ux + std::cos(v->heading) * a->uz, -1., 1.)) * 57.3, v->speed, v->out, v->dev, v->give, v->why.c_str(), v->refused.c_str()); } std::printf("\n"); } } else one = 0;
    if (q->wait > 0 && !was) { stops++; if (LOGT) std::printf("STOP %.0f s %.0f m\n", s, m); if (T.trains[(size_t)id].spin.value_or(0) < 0 || (want == 5 ? m > 20 : m > 1400)) { why = "there"; break; } } was = q->wait > 0; if (m > 3000) { why = "3 km"; break; }
  }
  if (LOGT) for (auto& h : hot) std::printf("LIM\t%s\t%.0f\n", h.first.c_str(), h.second);
  const Point to = w; const double climb = c.cd.heightAt(to.x, to.z) - y0; if (tl.aboard()) tl.escape(); stand = false; double bm = 0, bs = 0; bool there = false;
  if (want != 5 && std::hypot(to.x - from.x, to.z - from.z) > 250) { put(from); const auto goal = ride::nearestOnGraph(c.rides, to); Point g = to; if (goal) g = ride::pointAlong(c.rides.edge(goal->edgeId).points, goal->s); c.frame->clearRoute(); c.frame->destination = g; Point b = at; for (; bs < 1500 && !there; bs += dt) { step(); bm += std::hypot(at.x - b.x, at.z - b.z); b = at; there = std::hypot(at.x - g.x, at.z - g.z) < 30; if (!there && !c.frame->destination) c.frame->destination = g; } }
  std::printf("RIDE\t%s\t%d\t%.0f\t%.0f\t%d\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%d\t%s\t%s\t%.0f\t%.0f\t%d\t%d\t%d\t%d\t%d\n", mode.c_str(), spot, m, s, stops, stopS, standS, top * 3.6, climb, bm, bs, (int)there, why.c_str(), nameAt(from).c_str(), longest, std::hypot(to.x - from.x, to.z - from.z), hits.n["car"], hits.n["parked"], hits.n["foot"], hits.n["cycle"], T.forced);
}
