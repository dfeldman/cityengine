#pragma once
// sim/extra_games.hpp — the games of geo/extra_courts.hpp: boules, table tennis, skating, baseball. PORT-ONLY (sim/players.hpp CourtPlayers::spawn asks extraGame first).
#include "players.hpp"
namespace geo::sim::players {
/** boules: everybody stands about one end, throws in turn at the jack by the other, walks over, and back again */
struct Boules : Game {
  Frame f; Rng r; std::vector<std::unique_ptr<Player>> ps; std::vector<Ball> lie; Ball jack; int end = 1, turn = 0, thrown = 0; double wait = 2, L, W, since = 9, T = 0; UVY a, b; bool flying = false; int who = -1;
  static Ball ball(double d, std::array<double, 3> c) { Ball q; q.d = d; q.colour = c; return q; }
  Boules(const PackedCourt& c, Rng r0, int& nextId) : f{c}, r(r0) {
    L = jsMin(c.len / 2 - .8, 6.5); W = c.wid / 2 - .4; const int n = 3 + (int)std::floor(r() * 3); for (int i = 0; i < n; i++) { Walker w = makeWalker(nextId++, c, r); w.kind = WalkerKind::Run; ps.push_back(std::make_unique<Player>(std::move(w), f, 0, 0, r)); walkers.push_back(&ps.back()->w); } newEnd(); for (auto& p : ps) { p->u = p->goalU; p->v = p->goalV; }
  }
  UV stand(int i) const { const int n = (int)ps.size(); if (i == turn) return {-end * L, 0}; const double s = ((i * 2 + 1) - n) * .5; return {-end * (L + .15 + .45 * (i % 2)), jsMax(-W, jsMin(W, s * 1.05 + (s < 0 ? -.35 : .35)))}; }
  void newEnd() { end = -end; thrown = 0; lie.clear(); const double v = (r() - .5) * W; jack = ball(.045, {.85, .35, .05}); const Point p = f.world(end * L * .75, v); jack.x = p.x; jack.z = p.z; jack.y = .08; b = {end * L * .75, v, .1}; aim(); wait = 3; }
  void aim() { for (size_t i = 0; i < ps.size(); i++) { const UV g = stand((int)i); ps[i]->go(g.u, g.v, 1.15); ps[i]->face = UV{b.u, b.v}; } }
  void update(double dt) override {
    since += dt; for (auto& p : ps) p->update(dt); if (flying) { T += dt; if (T >= 1.05) { flying = false; Ball q = ball(.076, {.50, .51, .53}); const double u = land.u, v = land.v; const Point p = f.world(u, v); q.x = p.x; q.z = p.z; q.y = .095; lie.push_back(q); turn = (turn + 1) % (int)ps.size(); wait = 1.8 + r() * 2; aim(); } }
    else { wait -= dt; if (wait <= 0) { if (thrown >= (int)ps.size() * 2) newEnd(); else if (ps[(size_t)turn]->there()) { Player& p = *ps[(size_t)turn]; who = turn; a = {p.u + end * .45, p.v, .95}; const double w1 = (r() - .5) * 1.3, w2 = (r() - .5) * 1.1; land = {b.u - end * .1 + w1, jsMax(-W, jsMin(W, b.v + w2)), .1}; flying = true; T = 0; since = 0; thrown++; } } }
    balls.assign(1, jack);
  }
  UVY land;
  void view(double) override {
    acts.assign(walkers.size(), Do{}); shown.clear(); Ball m = ball(.076, {.50, .51, .53}); if (flying) { const double s = jsMin(1, T / .8), roll = T > .8 ? (T - .8) / .25 : 0; const double u = a.u + (land.u - end * .35 - a.u) * s + end * .35 * (1 - (1 - roll) * (1 - roll)) * (roll > 0), v = a.v + (land.v - a.v) * s; const Point p = f.world(u, v); m.x = p.x; m.z = p.z; m.y = .95 + (.095 - .95) * s + 4 * 1.0 * s * (1 - s); shown.push_back(m); }
    else if (wait < 1.6 && thrown < (int)ps.size() * 2) { Do& d = acts[(size_t)turn]; const Walker& w = *walkers[(size_t)turn]; const Point p = ahead(w, .25, .25); m.x = p.x; m.z = p.z; m.y = .85; shown.push_back(m); d.what = LOB; d.tau = jsMax(.02, wait); d.ballInHand = true; d.hx = .24; d.hz = wait < .5 ? .28 - wait * -.1 : .2; d.x = m.x; d.y = m.y; d.z = m.z; d.r = .04; }
    if (who >= 0 && since < .7) { Do& d = acts[(size_t)who]; d.what = LOB; d.tau = -since; d.r = .04; }
    if (shown.empty()) shown.push_back(jack); else shown.insert(shown.end(), jack); for (const Ball& q : lie) shown.push_back(q);
  }
};
/** table tennis: two at the table */
struct PingPong : Game {
  Frame f; Rng r; std::vector<std::unique_ptr<Player>> ps; double t = 0, T = .62; int by = 1; double v0 = 0, v1 = .2, rest = 1.5; int left = 6; bool play = false; static constexpr double FAR_ = 1.37 + .48;
  PingPong(const PackedCourt& c, Rng r0, int& nextId) : f{c}, r(r0) { for (const int s : {-1, 1}) { Walker w = makeWalker(nextId++, c, r); ps.push_back(std::make_unique<Player>(std::move(w), f, s * (FAR_ + .1), 0, r)); ps.back()->side = s; ps.back()->face = UV{0, 0}; walkers.push_back(&ps.back()->w); } }
  void update(double dt) override {
    for (auto& p : ps) { const double hit = p->side == by ? v0 : v1; p->go(p->side * (FAR_ + .1), jsMax(-.7, jsMin(.7, hit * .8 + p->side * -.42)), 1.6); p->face = UV{-p->side * .6, p->v * .4}; p->update(dt); }
    if (!play) { rest -= dt; if (rest <= 0) { play = true; t = 0; v0 = (r() - .5) * .4; v1 = (r() - .5) * .9; left = 3 + (int)std::floor(r() * 9); } }
    else { t += dt; if (t >= T) { t -= T; by = -by; v0 = v1; v1 = (r() - .5) * 1.1; T = .52 + r() * .18; if (--left < 0) { play = false; rest = 2 + r() * 2.5; } } }
    balls.assign(1, Ball{});
  }
  void view(double) override {
    acts.assign(walkers.size(), Do{}); shown.clear(); const double s = play ? jsMin(1, t / T) : 0, u0 = by * (1.37 + .12), u1 = -u0; double u = u0 + (u1 - u0) * s, v = v0 + (v1 - v0) * s, y; { const double q = .74, y0 = .98; y = s < q ? y0 + (.79 - y0) * (s / q) + 4 * .17 * (s / q) * (1 - s / q) : .79 + (y0 - .79) * ((s - q) / (1 - q)) + 4 * .03 * ((s - q) / (1 - q)) * (1 - (s - q) / (1 - q)); }
    if (!play) { const Player& p = *ps[by > 0 ? 1 : 0]; u = p.side * (1.37 + .28); v = p.v - p.side * -.1; y = 1.02; }
    Ball b; const Point w = f.world(u, v); b.x = w.x; b.z = w.z; b.y = y; b.d = .042; b.colour = {.95, .95, .92}; shown.push_back(b);
    for (size_t i = 0; i < ps.size(); i++) { Do& d = acts[i]; const Player& p = *ps[i]; d.what = RACKET; d.small = true; d.r = .02; const bool mine = p.side == by; d.tau = !play ? 9 : mine ? -t : T - t; const double hv = mine ? v0 : v1; const Point c = f.world(p.side * (1.37 + .12), hv); d.x = c.x; d.z = c.z; d.y = .98; d.back = (hv - p.v) * p.side < 0; d.swing = .34; }
  }
};
/** skaters round and over the middle: an oval between the ramps, up the ramp's foot and back */
struct Skating : Game {
  struct S { Walker w; double at, rate, lane, pause; }; std::vector<std::unique_ptr<S>> ps; Frame f;
  Skating(const PackedCourt& c, Rng r, int& nextId) : f{c} { const int n = 2 + (int)std::floor(r() * 3); for (int i = 0; i < n; i++) { Walker w = makeWalker(nextId++, c, r); w.skate = true; const double at = i * 6.283 / n + r() * .6, rate = 2.6 + r() * 1.0, lane = .75 + .2 * r(); ps.push_back(std::make_unique<S>(S{std::move(w), at, rate, lane, r() * 9})); walkers.push_back(&ps.back()->w); } update(.01); }
  void update(double dt) override {
    const double A = jsMax(2.0, f.c.len / 2 - 3.6), B = jsMax(1.2, f.c.wid / 2 * .55); for (auto& q : ps) { S& s = *q; const double du = -A * s.lane * jsSin(s.at), dv = B * jsCos(s.at), l = jsMax(.6, jsHypot({du, dv})), v = s.rate * (.75 + .25 * jsCos(s.at * 2 + s.pause)); s.at += v * dt / l; const Point p = f.world(A * s.lane * jsCos(s.at), B * jsSin(s.at)); s.w.heading = f.yaw(du, dv); s.w.at = p; s.w.speed = v; s.w.phase += dt * v; }
    balls.clear();
  }
  void view(double) override { acts.assign(walkers.size(), Do{}); shown.clear(); }
};
inline std::unique_ptr<Game> extraGame(const PackedCourt& c, Rng r, int& nextId) {
  if (c.sport == "boules") return c.len < 7 ? std::make_unique<Game>() : std::unique_ptr<Game>(new Boules(c, r, nextId)); if (c.sport == "table_tennis") { if (r() < .35) return std::make_unique<Game>(); return std::make_unique<PingPong>(c, r, nextId); }
  if (c.sport == "skate") return std::make_unique<Skating>(c, r, nextId); return nullptr;
}
inline const bool EXTRA_HOOKED = (EXTRA_GAME = &extraGame, true);
}  // namespace geo::sim::players
