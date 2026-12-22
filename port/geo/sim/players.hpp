// sim/players.hpp — src/sim/players.ts: the games on the sports courts near the rider (a tennis rally, a half-court pickup game, the small games' wander), as crowd walkers of kind Run and their
// balls. Same names and order of random draws as the TS (JS evaluates arguments left to right: every list with more than one draw is hoisted here). Golden: port/golden/players.ts.
#pragma once
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "../tile.hpp"
#include "crowd.hpp"

namespace geo {
namespace sim {
namespace players {

constexpr double RANGE = 140;       // players.ts:33
constexpr double IDLE_SPEED = 1.1;  // :39
struct Ball { double x = 0, z = 0, y = 0, d = 0; std::array<double, 3> colour{}; };
struct UV { double u = 0, v = 0; };
struct UVY { double u = 0, v = 0, y = 0; };

// :92 a court's own frame: u along its length from the centre, v across it
struct Frame {
  PackedCourt c;
  Point world(double u, double v) const { const double h = c.heading; return {c.x + jsCos(h) * u - jsSin(h) * v, c.z + jsSin(h) * u + jsCos(h) * v}; }
  double yaw(double du, double dv) const { const double h = c.heading; return jsAtan2(jsCos(h) * du - jsSin(h) * dv, jsSin(h) * du + jsCos(h) * dv); }
};
// :106 makeWalker; crowd.ts:943 dressed(r, true)
inline Walker makeWalker(int id, const PackedCourt& c, Rng& r, bool child = false) {
  Walker w; w.id = id; w.edgeId = -1; w.kind = WalkerKind::Run; w.height = child ? 0.62 + r() * 0.12 : 0.95 + r() * 0.15; w.phase = r() * JS_PI * 2; w.at = {c.x, c.z};
  w.look.skin = pick(r, SKIN); w.look.hair = pick(r, HAIR); w.look.top = jitter(r, pick(r, SPORT_TOPS)); w.look.bottom = jitter(r, pick(r, SPORT_BOTTOMS)); return w;
}
// :115 a player: where they are (court frame), where they are going, how fast they may get there
struct Player {
  Walker w; const Frame* f; double u, v, goalU, goalV, vmax = 2.5; std::optional<UV> face; double bob, t;
  int side = 0;                                                       // tennis
  int team = 0, spot = 0; Player* mark = nullptr; double cutT = 0;    // basketball
  Player(Walker w_, const Frame& f_, double u_, double v_, Rng& r) : w(std::move(w_)), f(&f_), u(u_), v(v_), goalU(u_), goalV(v_) { bob = r() * JS_PI * 2; t = r() * 10; w.at = f->world(u, v); }
  void go(double u_, double v_, double vm) { goalU = u_; goalV = v_; vmax = vm; }
  double dist(double u_, double v_) const { return jsHypot({u_ - u, v_ - v}); }
  bool there() const { return dist(goalU, goalV) < 0.15; }
  void update(double dt) {
    t += dt; const double du = goalU - u, dv = goalV - v, d = jsHypot({du, dv}), step = jsMin(d, vmax * dt); double moved = 0;
    if (d > 1e-4) { u += (du / d) * step; v += (dv / d) * step; moved = step / jsMax(dt, 1e-6); }
    double su = u, sv = v; if (d < 0.5) { const double b = jsSin(t * 5.5 + bob) * 0.08; su += b * 0.4; sv += b; }   // on the toes
    const Point p = f->world(su, sv);
    const double want = moved > 1.3 || !face ? (moved > 0.05 ? f->yaw(du, dv) : w.heading) : f->yaw(face->u - u, face->v - v);
    double diff = want - w.heading; diff = jsAtan2(jsSin(diff), jsCos(diff));
    w.heading += jsSign(diff) * jsMin(std::fabs(diff), 9 * dt); w.at = p; w.speed = jsMax(moved, IDLE_SPEED); w.phase += dt * w.speed * 3.2;
  }
};
// :175 a ball from a to b, `apex` above the line between them, over T seconds
struct Flight {
  UVY a, b; double T = 0, apex = 0, t = 0;
  bool done() const { return t >= T; }
  UVY at() const { const double s = jsMin(1, t / T); return {a.u + (b.u - a.u) * s, a.v + (b.v - a.v) * s, a.y + (b.y - a.y) * s + 4 * apex * s * (1 - s)}; }
};

struct Game {
  std::vector<Walker*> walkers; std::vector<Ball> balls;
  virtual void update(double) {}
  virtual ~Game() = default;
};

// :191 the small games: a Lissajous wander about a spot
struct Wander : Game {
  struct P { Walker w; double spot[2], amp[2], rate, t; };
  std::vector<std::unique_ptr<P>> ps; Frame f;
  Point at(const P& p) const { return f.world(p.spot[0] + jsSin(p.t * 0.7) * p.amp[0], p.spot[1] + jsSin(p.t * 1.3 + 1.1) * p.amp[1]); }
  Wander(const PackedCourt& c, Rng& r, int& nextId) : f{c} {
    const double L = c.len / 2, W = c.wid / 2; struct S { double s0, s1, a0, a1, rate; bool child; }; std::vector<S> spots;
    if (c.sport == "american_football") {
      const double n = 6 + std::floor(r() * 6);
      for (int k = 0; k < n; k++) { const int side = k % 2 ? 1 : -1; const double s0 = side * (2 + r() * 3), s1 = (r() - 0.5) * W * 1.1, rate = 0.5 + r() * 0.6; spots.push_back({s0, s1, k % 3 == 0 ? L * 0.35 : 1.5, k % 3 == 0 ? W * 0.3 : 1.5, rate, false}); }
    } else if (c.sport == "volleyball") {
      const double n = 2 + std::floor(r() * 3);
      for (const int side : {-1, 1}) for (int k = 0; k < n; k++) spots.push_back({side * L * (0.3 + 0.35 * (k % 2)), (k / jsMax(1, n - 1) - 0.5) * W * 1.2, 1, 1.2, 0.8 + r() * 0.6, false});
    } else if (c.sport == "four_square") {
      for (const int a : {-1, 1}) for (const int b : {-1, 1}) { const double rate = 1.2 + r() * 0.6; spots.push_back({a * L * 0.5, b * W * 0.5, 0.6, 0.6, rate, r() < 0.6}); }
    } else if (c.sport == "playground") {
      const double n = 2 + std::floor(r() * 2);
      for (int k = 0; k < n; k++) { const double s0 = (r() - 0.5) * L, s1 = (r() - 0.5) * W, rate = 0.5 + r() * 0.4; spots.push_back({s0, s1, L * 0.4, W * 0.4, rate, true}); }
    }
    for (const S& s : spots) { Walker w = makeWalker(nextId++, c, r, s.child); ps.push_back(std::make_unique<P>(P{std::move(w), {s.s0, s.s1}, {s.a0, s.a1}, s.rate, r() * 100})); P& p = *ps.back(); p.w.at = at(p); walkers.push_back(&p.w); }
  }
  void update(double dt) override {
    for (auto& q : ps) { P& p = *q; p.t += dt * p.rate; const Point a = at(p); const double dx = a.x - p.w.at.x, dz = a.z - p.w.at.z, step = jsHypot({dx, dz}), speed = dt > 0 ? step / dt : 0;
      if (step > 1e-3) p.w.heading = jsAtan2(dx, dz); p.w.at = a; p.w.speed = jsMax(speed, IDLE_SPEED); p.w.phase += dt * p.w.speed * 3.2; }
  }
};

// :265 tennis, pickleball, padel: a rally
struct TennisGame : Game {
  enum Phase { SERVE, TOSS, FLIGHT, BOUNCE, DEAD, RESET }; enum Kind { K_SERVE, K_GROUND, K_LOB, K_VOLLEY };
  Frame f; Rng r; double k, L, netH, S, svc, ballD, pace; bool doubles; std::vector<std::unique_ptr<Player>> players; UVY ball; std::optional<Flight> flight; Player* hitter = nullptr;
  Phase phase = SERVE; double timer = 0; int server, points = 0, shots = 0; bool volley = false;
  TennisGame(const PackedCourt& c, Rng r0, int& nextId) : f{c}, r(r0) {
    const bool ten = c.sport == "tennis", pad = c.sport == "padel", pick_ = c.sport == "pickleball";
    k = c.len / (ten ? 23.77 : pad ? 20 : 13.41); L = c.len / 2; doubles = pad || (c.wid > 9 && r() < 0.4) || (pick_ && r() < 0.5);
    S = ten ? (doubles ? 5.485 : 4.115) * k : c.wid / 2; netH = (ten ? 0.914 : pad ? 0.88 : 0.864) * k; svc = (ten ? 6.4 : pad ? 6.95 : 2.13) * k; ballD = ten ? 0.16 : 0.18;
    pace = ten ? 15 + r() * 4 : 9 + r() * 2; server = r() < 0.5 ? -1 : 1;
    for (const int side : {-1, 1}) { const int n = doubles ? 2 : 1; for (int i = 0; i < n; i++) { Walker w = makeWalker(nextId++, c, r); players.push_back(std::make_unique<Player>(std::move(w), f, side * (L + 0.6), n == 1 ? 0 : (i ? 0.5 : -0.5) * S, r)); players.back()->side = side; walkers.push_back(&players.back()->w); } }
    toServe(); timer = 1 + r() * 2;
  }
  double clampU(double u) const { return jsMax(-L - 1.5, jsMin(L + 1.5, u)); }
  int index(const Player* p) const { for (size_t i = 0; i < players.size(); i++) if (players[i].get() == p) return (int)i; return -1; }
  Player* mateOf(const Player* p) const { for (auto& q : players) if (q.get() != p && q->side == p->side) return q.get(); return nullptr; }
  void toServe() {
    const int deuce = points % 2 == 0 ? 1 : -1;
    for (auto& q : players) { Player& p = *q; const Player* mate = mateOf(&p); const bool first = !mate || index(&p) < index(mate);
      if (p.side == server) { if (first) p.go(p.side * (L + 0.7), deuce * p.side * 0.4, 1.5); else p.go(p.side * L * 0.35, -deuce * p.side * S * 0.5, 1.5); }
      else if (first) p.go(p.side * (L + 0.3), deuce * p.side * S * 0.6, 1.5); else p.go(p.side * svc * 1.0, -deuce * p.side * S * 0.5, 1.5);
      p.face = UV{-p.side * L, p.v}; }
    phase = RESET; timer = 0;
  }
  Player* taker(int side, double u, double v) const { Player* best = players[0].get(); double bd = INFINITY; for (auto& p : players) { if (p->side != side) continue; const double d = p->dist(u, v); if (d < bd) { bd = d; best = p.get(); } } return best; }
  void hit(int side, Kind kind) {   // :362
    const UVY from = ball; shots++; UV land;
    if (kind == K_SERVE) { const int deuce = points % 2 == 0 ? 1 : -1; land.u = side * svc * (0.6 + r() * 0.35); land.v = deuce * side * S * 0.6 * (0.2 + r() * 0.8); }
    else { land.u = side * L * (kind == K_LOB ? 0.8 + r() * 0.15 : 0.5 + r() * 0.45); land.v = (r() * 2 - 1) * S * 0.85; }
    const double err = r(), tired = jsMin(0.2, shots * 0.015); const bool netted = err < (kind == K_SERVE ? 0.05 : 0.05 + tired / 2), lng = !netted && err < (kind == K_SERVE ? 0.12 : kind == K_LOB ? 0.2 : 0.13 + tired);
    if (lng) land.u = side * (L + 0.8 + r() * 2);
    const double apexFor = kind == K_LOB ? 3.2 * jsMax(0.5, k) : kind == K_VOLLEY ? 0.3 : 0.9 + r() * 0.6;
    if (netted) { const double T = jsHypot({from.u, land.v * 0.5 - from.v}) / pace; flight = Flight{from, {0, (from.v + land.v) / 2, netH * 0.8}, jsMax(0.3, T), 0.2}; hitter = nullptr; phase = FLIGHT; volley = false; return; }
    const double dist = jsHypot({land.u - from.u, land.v - from.v}), T = jsMax(0.35, dist / (kind == K_SERVE ? pace * 1.5 : kind == K_LOB ? pace * 0.6 : pace));
    flight = Flight{from, {land.u, land.v, 0}, T, apexFor}; phase = FLIGHT; volley = false;
    const UV dir{land.u - from.u, land.v - from.v}; const double dl = jsOr1(jsHypot({dir.u, dir.v})), past = (kind == K_SERVE ? 3.5 : 1.6) * jsMin(1, k);
    UV strike{clampU(land.u + (dir.u / dl) * past), land.v + (dir.v / dl) * past}; Player* p = taker(side, strike.u, strike.v);
    if (lng) { hitter = nullptr; p->go(clampU(p->side * L * 1.02), strike.v * 0.7, 3); p->face = UV{-side * L, p->v}; return; }
    if (std::fabs(p->u) < L * 0.5 && kind != K_LOB && r() < 0.7) { volley = true; const double tv = p->v + (r() - 0.5) * 2; flight = Flight{from, {p->u, tv, 1.0}, jsMax(0.3, jsHypot({p->u - from.u, p->v - from.v}) / pace), 0.5}; strike = {flight->b.u, flight->b.v}; }
    hitter = p; const double need = p->dist(strike.u, strike.v) / (T + 0.35); p->go(strike.u, strike.v, jsMin(6.5, jsMax(2.5, need * 1.15))); p->face = UV{-side * L, p->v};
    for (auto& qq : players) { Player& q = *qq; if (&q == p || q.side == side) continue; const bool wasMe = kind != K_SERVE && q.dist(from.u, from.v) < 1.5;
      if (wasMe && std::fabs(land.u) < L * 0.7 && r() < 0.25) q.go(q.side * L * 0.3, q.v * 0.5, 3.5);
      else if (wasMe || q.dist(q.goalU, q.goalV) < 0.3) { const Player* mate = mateOf(&q); const double home = mate ? (std::fabs(q.u) < std::fabs(mate->u) ? q.side * L * 0.35 : q.side * (L + 0.5)) : q.side * (L + 0.5), homeV = mate ? (q.v < mate->v ? -0.5 : 0.5) * S : 0; if (std::fabs(q.u) >= L * 0.5 || !mate) q.go(home, homeV, 2.5); }
      q.face = UV{-q.side * L, q.v}; }
  }
  Player& serverBy(bool goal) const { for (auto& p : players) if (p->side == server && std::fabs(goal ? p->goalU : p->u) > L * 0.8) return *p; for (auto& p : players) if (p->side == server) return *p; return *players[0]; }   // (the TS throws where none is found)
  void update(double dt) override {
    timer -= dt;
    switch (phase) {
      case RESET: { bool all = true; for (auto& p : players) all = all && p->there(); if (all && timer <= 0) { phase = SERVE; timer = 1.2 + r() * 1.8; } break; }
      case SERVE: if (timer <= 0) { const Player& s = serverBy(false); ball = {s.u, s.v, 1.2}; flight = Flight{ball, {s.u + s.side * 0.2, s.v, 2.7}, 0.55, 0.0}; phase = TOSS; } break;
      case TOSS: flight->t += dt; if (flight->done()) { ball = {flight->b.u, flight->b.v, 2.6}; hit(-server, K_SERVE); } break;
      case FLIGHT: { flight->t += dt; if (!flight->done()) break; if (!hitter) { endPoint(); break; } if (volley) { strike(); break; }
        const UVY b = flight->b; flight = Flight{b, {hitter->goalU, hitter->goalV, 1.0}, 0.3 + 0.15 * jsMin(1, k), 0.25}; phase = BOUNCE; break; }
      case BOUNCE: flight->t += dt; if (flight->done()) { if (hitter->dist(flight->b.u, flight->b.v) < 1.3) strike(); else { const Flight fl = *flight; const double du = fl.b.u - fl.a.u, dv = fl.b.v - fl.a.v; flight = Flight{fl.b, {clampU(fl.b.u + du * 2.5), fl.b.v + dv * 2.5, 0}, 0.6, 0.1}; hitter = nullptr; phase = FLIGHT; } } break;
      case DEAD: if (timer <= 0) { points++; if (points % 4 == 0) server = -server; toServe(); } break;
    }
    if (flight && (phase == FLIGHT || phase == BOUNCE || phase == TOSS)) ball = flight->at(); else if (flight && phase == DEAD) { flight->t += dt; ball = flight->at(); }
    else if (phase == SERVE || phase == RESET) { const Player& s = serverBy(true); ball = {s.u + s.side * 0.15, s.v + 0.3, phase == SERVE ? std::fabs(jsSin(timer * 4.5)) * 0.9 : 0.9}; }
    for (auto& p : players) p->update(dt);
    const Point w = f.world(ball.u, ball.v); balls.assign(1, Ball{w.x, w.z, jsMax(0.07, ball.y) + ballD / 2, ballD, {0.85, 0.95, 0.25}});
  }
  void strike() { Player* p = hitter; ball = {p->u, p->v, 1.0}; bool net = false; for (auto& q : players) net = net || (q->side != p->side && std::fabs(q->u) < L * 0.5); const Kind kind = std::fabs(p->u) < L * 0.5 ? K_VOLLEY : net && r() < 0.35 ? K_LOB : K_GROUND; hit(-p->side, kind); }
  void endPoint() { phase = DEAD; timer = 1.5 + r() * 1.5; shots = 0; if (ball.y > 0.05) flight = Flight{ball, {ball.u, ball.v, 0}, 0.3, 0}; else flight.reset(); for (auto& p : players) { p->go(p->u, p->v, 1.5); p->face = UV{-p->side * L, p->v}; } }
};

// :537 a pickup game at one hoop
struct BasketballGame : Game {
  static constexpr double RIM_Y = 3.05; enum Phase { CHECK, PASS, DRIVE, SHOOT, MADE, MISS, LOOSE, BRINGUP, TRANSITION };
  Frame f; Rng r; double k, L, W; std::vector<std::unique_ptr<Player>> players; int end, offence = 0; Player* holder = nullptr; UVY ball; std::optional<Flight> flight; Phase phase = BRINGUP; double timer = 0; Player* target = nullptr; double dribbleT = 0; bool scored = false;
  BasketballGame(const PackedCourt& c, Rng r0, int& nextId) : f{c}, r(r0) {
    k = c.wid / 15; L = c.len / 2; W = c.wid / 2; end = c.half ? 1 : r() < 0.5 ? 1 : -1; const int perSide = c.wid >= 13 && c.len >= 24 ? 4 : c.wid < 8 ? 2 : 3;
    static const char* tops[6] = {"#1f6bff", "#e03131", "#ffd42a", "#12a874", "#ffffff", "#111111"}; const int a = (int)std::floor(r() * 6), b = (a + 1 + (int)std::floor(r() * 5)) % 6;
    for (const int team : {0, 1}) for (int i = 0; i < perSide; i++) { Walker w = makeWalker(nextId++, c, r); w.look.top = tops[team ? b : a]; players.push_back(std::make_unique<Player>(std::move(w), f, 0, 0, r)); Player& p = *players.back(); p.team = team; p.spot = i; p.cutT = 2 + r() * 4; walkers.push_back(&p.w); }
    for (auto& p : players) { const UV s = spotFor(*p); p->u = p->goalU = s.u; p->v = p->goalV = s.v; p->w.at = f.world(s.u, s.v); }
    holder = side(offence)[0]; ball = {holder->u, holder->v, 1}; marks(); bringUp();
  }
  std::vector<Player*> side(int team) const { std::vector<Player*> o; for (auto& p : players) if (p->team == team) o.push_back(p.get()); return o; }
  UV rim() const { return {end * (L - 0.3), 0}; }
  UV clamp(double u, double v) const { return {jsMax(-L + 0.4, jsMin(L - 0.4, u)), jsMax(-W + 0.3, jsMin(W - 0.3, v))}; }
  UV spotFor(const Player& p) const {   // :609
    const UV R = rim();
    if (p.team == offence) { const int n = (int)players.size() / 2; static const double homes[5][2] = {{7.2, 0}, {5.6, -4.6}, {5.6, 4.6}, {1.2, -6.4}, {1.2, 6.4}}; const double* h = homes[p.spot % std::max(n, 3)]; return clamp(R.u - end * h[0] * k, h[1] * k); }
    const Player* m = p.mark; if (!m) return clamp(R.u - end * 3 * k, 0);
    const double du = R.u - m->u, dv = R.v - m->v, d = jsOr1(jsHypot({du, dv})), back = m == holder ? 1.0 : jsMin(1.6, d * 0.35); return clamp(m->u + (du / d) * back, m->v + (dv / d) * back);
  }
  void marks() { const auto off = side(offence), def = side(1 - offence); for (size_t i = 0; i < def.size(); i++) def[i]->mark = off[i % off.size()]; for (Player* o : off) o->mark = nullptr; }
  void bringUp() { phase = BRINGUP; for (Player* p : side(offence)) { const UV s = spotFor(*p); p->go(s.u, s.v, p == holder ? 3.0 : 3.5); p->face = rim(); } timer = 0; }
  void flyBall(const UVY& to, double speed, double apex) { const double d = jsHypot({to.u - ball.u, to.v - ball.v, to.y - ball.y}); flight = Flight{ball, to, jsMax(0.25, d / speed), apex}; }
  void shoot() {
    Player* h = holder; const UV R = rim(); const double d = jsHypot({R.u - h->u, R.v - h->v}); const bool layup = d < 2.2 * k + 0.6, three = d > 6.75 * k;
    ball = {h->u, h->v, layup ? 2.3 : 2.1}; flyBall({R.u, R.v, RIM_Y}, layup ? 6 : 7.5, layup ? 0.7 : 1.4 + d * 0.08); const bool make = r() < (layup ? 0.62 : three ? 0.34 : 0.44);
    phase = SHOOT; target = nullptr; timer = make ? 1 : 0; holder = nullptr; h->go(h->u, h->v, 1.5); for (auto& p : players) p->face = R;
  }
  void rebound() {
    const UV R = rim(); const double ang = (r() - 0.5) * JS_PI * 1.2, dist = 1 + r() * 2.5 * jsMax(0.6, k); const UV to = clamp(R.u - end * jsCos(ang) * dist, R.v + jsSin(ang) * dist);
    ball = {R.u, R.v, RIM_Y}; flyBall({to.u, to.v, 0}, 5, 0.3); phase = MISS;
    for (auto& p : players) if (p->dist(to.u, to.v) < 7) { const double gu = to.u + (r() - 0.5) * 0.8, gv = to.v + (r() - 0.5) * 0.8, vm = 4.5 + r(); p->go(gu, gv, vm); p->face = to; }
  }
  void pickUp() {
    Player* p = nullptr; double bd = INFINITY; for (auto& q : players) { if (scored && q->team == offence) continue; const double d = q->dist(ball.u, ball.v); if (d < bd) { bd = d; p = q.get(); } }
    if (bd > 0.6) { p->go(ball.u, ball.v, scored ? 2.5 : 4); phase = LOOSE; return; }
    holder = p; ball = {p->u, p->v, 1}; scored = false; const UV R = rim();
    if (p->team != offence) turnover(); else if (p->dist(R.u, R.v) < 2.5 * k && r() < 0.5) shoot(); else { phase = DRIVE; driveOut(*p); }
  }
  void turnover() {
    offence = 1 - offence; for (auto& p : players) p->spot = (p->spot + 1) % 5; marks();
    if (!f.c.half && r() < 0.6) { end = -end; phase = TRANSITION; for (auto& p : players) { const UV s = spotFor(*p); p->go(s.u, s.v, p->team == offence ? (p.get() == holder ? 3.5 : 4) : 5); p->face = rim(); } return; }
    bringUp();
  }
  void driveOut(Player& p) {
    const UV R = rim();
    if (r() < 0.45) { const double sd = p.v == 0 ? (r() < 0.5 ? -1 : 1) : jsSign(p.v); const UV to = clamp(R.u - end * 1.1 * k, sd * 0.9 * k); p.go(to.u, to.v, 4.2 + r()); } else { const UV s = spotFor(p); p.go(s.u, s.v, 3); }
    p.face.reset(); phase = DRIVE;
  }
  void update(double dt) override {
    timer -= dt; const UV R = rim();
    switch (phase) {
      case BRINGUP: case TRANSITION: if (holder && holder->there()) { phase = CHECK; timer = 0.8 + r() * 1.5; } break;
      case CHECK: { Player& h = *holder; if (timer > 0) break; const double roll = r(), d = h.dist(R.u, R.v);
        if (roll < 0.45) {
          std::vector<Player*> mates; for (Player* p : side(offence)) if (p != &h) mates.push_back(p); Player* to = mates[(size_t)std::floor(r() * (double)mates.size())]; target = to; to->go(to->u, to->v, 2); to->face = UV{h.u, h.v};
          ball = {h.u, h.v, 1.3}; flyBall({to->u, to->v, 1.3}, 9, 0.15); phase = PASS; holder = nullptr;
          if (r() < 0.35) { const UV c = clamp(R.u - end * 1.5 * k, (r() - 0.5) * 3 * k); h.go(c.u, c.v, 4); h.cutT = 1.2; } else { h.spot = (h.spot + 2) % 5; const UV s = spotFor(h); h.go(s.u, s.v, 2.5); }
          h.face = R;
        } else if (roll < 0.8 || d > 8 * k) driveOut(h); else shoot();
        break; }
      case PASS: flight->t += dt; if (flight->done()) { Player* to = target; holder = to; ball = {to->u, to->v, 1.2}; to->go(to->u, to->v, 2); to->face = R; phase = CHECK; timer = 0.3 + r() * 1.2; if (to->dist(R.u, R.v) < 7.5 * k && r() < 0.25) shoot(); } break;
      case DRIVE: { Player& h = *holder; if (h.there()) { if (h.dist(R.u, R.v) < 2.6 * k + 0.5) shoot(); else { phase = CHECK; timer = 0.5 + r() * 1.2; h.face = R; } } break; }
      case SHOOT: flight->t += dt; if (flight->done()) { if (timer > 0) { ball = {R.u, R.v, RIM_Y}; const double tv = R.v + (r() - 0.5) * 0.6; flyBall({R.u - end * 0.3, tv, 0}, 5, 0); phase = MADE;
          for (auto& p : players) if (p->team != offence && p->dist(R.u, R.v) < 6) { p->go(R.u - end * 0.8, R.v + (r() - 0.5), 3); p->face = R; } } else rebound(); } break;
      case MADE: case MISS: flight->t += dt; if (flight->done()) { const UVY b = flight->b; ball = b; if (phase == MADE) { scored = true; flight.reset(); } else { const double cu = b.u + (r() - 0.5) * 0.6, cv = b.v + (r() - 0.5) * 0.6; flyBall({clamp(cu, cv).u, b.v, 0}, 3, 0.5); } phase = LOOSE; } break;
      case LOOSE: if (flight && !flight->done()) { flight->t += dt; if (flight->done()) flight.reset(); break; } pickUp(); break;
    }
    for (auto& q : players) { Player& p = *q;
      if (p.team != offence) { if (phase != MISS && phase != LOOSE && phase != TRANSITION && phase != MADE) { const UV s = spotFor(p); p.go(s.u, s.v, 4.5); p.face = p.mark ? UV{p.mark->u, p.mark->v} : R; } }
      else if (&p != holder && &p != target && (phase == CHECK || phase == PASS || phase == DRIVE)) {
        p.cutT -= dt;
        if (p.cutT <= 0) { if (r() < 0.4) { const UV c = clamp(R.u - end * 1.5 * k, (r() - 0.5) * 3 * k); p.go(c.u, c.v, 4); p.cutT = 1.0; } else { if (p.there()) p.spot = (p.spot + 1) % 5; const UV s = spotFor(p); p.go(s.u, s.v, 2.8); p.cutT = 3 + r() * 4; } }
        else if (p.there() && p.cutT < 2.5 && p.dist(R.u, R.v) < 3) { const UV s = spotFor(p); p.go(s.u, s.v, 3); }
        p.face = holder ? UV{holder->u, holder->v} : R;
      } }
    for (auto& p : players) p->update(dt);
    const std::array<double, 3> col = {0.80, 0.38, 0.14};
    if (flight && (phase == PASS || phase == SHOOT || phase == MADE || phase == MISS || phase == LOOSE)) ball = flight->at();
    else if (holder) { const Walker& h = holder->w; dribbleT += dt; const bool moving = !holder->there(); const double hx = jsCos(h.heading), hz = -jsSin(h.heading);
      const double wx = h.at.x + hx * 0.45 + jsSin(h.heading) * 0.15, wz = h.at.z + hz * 0.45 + jsCos(h.heading) * 0.15, bounce = phase == CHECK || moving ? std::fabs(jsSin(dribbleT * (moving ? 6 : 4.5))) * 0.9 : 1.1;
      balls.assign(1, Ball{wx, wz, bounce + 0.12, 0.24, col}); return; }
    const Point w = f.world(ball.u, ball.v); balls.assign(1, Ball{w.x, w.z, jsMax(0.07, ball.y) + 0.12, 0.24, col});
  }
};

// :42 the players for the courts within range, moved on by dt; courts out of range lose theirs
struct CourtPlayers {
  std::map<std::string, std::unique_ptr<Game>> byCourt; int nextId = 2000000000; std::vector<Ball> balls;
  std::vector<Walker*> update(double dt, const Point& rider, const std::vector<PackedCourt>& courts) {
    std::map<std::string, bool> seen; std::vector<Walker*> out; balls.clear(); const int steps = (int)jsMax(1, std::ceil(dt / 0.05));
    for (const PackedCourt& c : courts) {
      if (jsHypot({c.x - rider.x, c.z - rider.z}) > RANGE) continue;
      const std::string key = std::to_string((long)jsRound(c.x * 10)) + "," + std::to_string((long)jsRound(c.z * 10)); seen[key] = true; auto& g = byCourt[key]; if (!g) g = spawn(c);
      for (int i = 0; i < steps; i++) g->update(dt / steps);
      out.insert(out.end(), g->walkers.begin(), g->walkers.end()); balls.insert(balls.end(), g->balls.begin(), g->balls.end());
    }
    for (auto it = byCourt.begin(); it != byCourt.end();) { if (seen.count(it->first)) ++it; else it = byCourt.erase(it); }
    return out;
  }
  std::unique_ptr<Game> spawn(const PackedCourt& c) {
    Rng r((double)(toInt32(jsRound(c.x * 31)) ^ toInt32(imul(jsRound(c.z * 17), (double)0x9e3779b9u))), 0x2545f491u);
    if (r() < 0.25) return std::make_unique<Game>();
    if (c.sport == "tennis" || c.sport == "pickleball" || c.sport == "padel") return std::make_unique<TennisGame>(c, r, nextId);
    if (c.sport == "basketball") return std::make_unique<BasketballGame>(c, r, nextId);
    return std::make_unique<Wander>(c, r, nextId);
  }
};

}  // namespace players
}  // namespace sim
}  // namespace geo
