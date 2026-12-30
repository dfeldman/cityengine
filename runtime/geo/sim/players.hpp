// sim/players.hpp — src/sim/players.ts: the games on the sports courts near the rider (a tennis rally, a half-court pickup game, the small games' wander), as crowd walkers of kind Run and their
// balls. Same names and order of random draws as the TS (JS evaluates arguments left to right: every list with more than one draw is hoisted here). Golden: runtime/golden/players.ts.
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
struct Ball { double x = 0, z = 0, y = 0, d = 0; std::array<double, 3> colour{}; double along = 1, yaw = 0, tip = 0; };   // along: how much longer than thick (a football), lying along yaw, its nose tipped up
struct UV { double u = 0, v = 0; };
struct UVY { double u = 0, v = 0, y = 0; };

// :92 a court's own frame: u along its length from the centre, v across it
struct Frame {
  PackedCourt c;
  Point world(double u, double v) const { const double h = c.heading; return {c.x + jsCos(h) * u - jsSin(h) * v, c.z + jsSin(h) * u + jsCos(h) * v}; }
  double yaw(double du, double dv) const { const double h = c.heading; return jsAtan2(jsCos(h) * du - jsSin(h) * dv, jsSin(h) * du + jsCos(h) * dv); }
};
// :106 makeWalker; crowd.ts:943 dressed(r, true)
inline bool GUARDIANS = false;      // PORT-ONLY, set by the game: a grown-up at every playground (off, the players are those of the recording)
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

// ---- PORT-ONLY: what is seen of a game (geo/cast_sport.hpp moves arms, rackets and legs by it). Nothing here draws a random number or moves a player: the golden rows stay as they are.
enum What { NONE, RACKET, DRIBBLE, HOLD, CATCH, SHOT, THROW, SPIKE, GUARD, REACH, KICK, LOB };
/** tau: s until the ball is met, less than 0 since; back: a backhand, or a throw with both hands; over: a serve; high: where a ball is waited for, m */
struct Do { int what = NONE; double tau = 9, high = 1.3, r = 0.12; bool over = false, back = false, ballInHand = false; uint32_t kit = 0; double x = 0, y = 0, z = 0; bool small = false; double swing = 0; int ball = -1; double hx = 0, hz = 0; bool held() const { return ballInHand || what == DRIBBLE || what == HOLD; } };   // ball: which of the drawn balls; hx, hz: where it is held, to the right and ahead of the body
inline Point ahead(const Walker& w, double on, double right) { const double s = jsSin(w.heading), c = jsCos(w.heading); return {w.at.x + s * on + c * right, w.at.z + c * on - s * right}; }

struct Game {
  std::vector<Walker*> walkers; std::vector<Ball> balls;
  std::vector<Do> acts; std::vector<Ball> shown; double was[3] = {}, carry[3] = {}; bool had = false;
  virtual void view(double) { acts.assign(walkers.size(), Do{}); shown = balls; }
  /** a ball that would jump from one place to another in a frame gets there in a moment instead; top: m/s it may really go */
  void eased(double dt, double top) {
    if (shown.empty()) { had = false; return; } Ball& b = shown[0]; const double now[3] = {b.x, b.y, b.z}; const double j = jsHypot({now[0] - was[0], now[1] - was[1], now[2] - was[2]});
    for (int k = 0; k < 3; k++) { if (had && j > 0.25 + top * dt && j < 5) carry[k] += was[k] - now[k]; was[k] = now[k]; carry[k] *= std::exp(-dt / 0.07); } had = true; b.x += carry[0]; b.y += carry[1]; b.z += carry[2]; for (Do& d : acts) { d.x = b.x; d.y = b.y; d.z = b.z; }
  }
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
    } else if (c.sport == "soccer" || c.sport == "rugby" || c.sport == "handball") {   // PORT-ONLY (the TS leaves these empty)
      const int n = c.sport == "handball" ? 8 : 10; for (int k = 0; k < n; k++) { const int side = k % 2 ? 1 : -1; const double s0 = side * L * (0.12 + 0.62 * r()), s1 = (r() - 0.5) * W * 1.3, rate = 0.35 + r() * 0.35; spots.push_back({s0, s1, L * 0.10, W * 0.16, rate, false}); }
    } else if (c.sport == "baseball") {   // PORT-ONLY: pitcher, catcher, the bases, short stop, the outfield (extra_courts.hpp Diamond)
      const double h = -L + 1.5, b = c.wid, d = b * 0.7071; const double at[9][2] = {{h + b * 0.672, 0}, {h - 1.6, 0}, {h + d + 1, d - 1}, {h + 2 * d + 1.5, -2.5}, {h + d + 1, -d + 1}, {h + 1.55 * d, -0.62 * d}, {h + jsMin(c.len * 0.8, 2.6 * d), 1.2 * d}, {h + jsMin(c.len * 0.92, 3.2 * d), 0.5}, {h + jsMin(c.len * 0.8, 2.6 * d), -1.2 * d}};
      for (int k = 0; k < 9; k++) { const double rate = 0.3 + r() * 0.3; spots.push_back({at[k][0], at[k][1], k < 2 ? 0.05 : 0.7, k < 2 ? 0.05 : 0.7, rate, false}); }
    } else if (c.sport == "playground") {
      const double n = 2 + std::floor(r() * 2);
      for (int k = 0; k < n; k++) { const double s0 = (r() - 0.5) * L, s1 = (r() - 0.5) * W, rate = 0.5 + r() * 0.4; if (k == 0 && GUARDIANS) spots.push_back({s0 * 0.8, W * 0.45, 0.5, 0.3, rate * 0.4, false}); else spots.push_back({s0, s1, L * 0.4, W * 0.4, rate, true}); }      // PORT: the first is a grown-up who stays at the edge: no child is there alone
    }
    for (const S& s : spots) { Walker w = makeWalker(nextId++, c, r, s.child); ps.push_back(std::make_unique<P>(P{std::move(w), {s.s0, s.s1}, {s.a0, s.a1}, s.rate, r() * 100})); P& p = *ps.back(); p.w.at = at(p); walkers.push_back(&p.w); }
  }
  void update(double dt) override {
    for (auto& q : ps) { P& p = *q; p.t += dt * p.rate; const Point a = at(p); const double dx = a.x - p.w.at.x, dz = a.z - p.w.at.z, step = jsHypot({dx, dz}), speed = dt > 0 ? step / dt : 0;
      if (step > 1e-3) p.w.heading = jsAtan2(dx, dz); p.w.at = a; p.w.speed = jsMax(speed, IDLE_SPEED); p.w.phase += dt * p.w.speed * 3.2; }
  }
};

// PORT-ONLY: the small games' ball, from one to another
struct Passing : Wander {
  struct Kind { double y0, y1, speed, least, apex, keep, r, d; int give, take; std::array<double, 3> colour; } K; int from = 0, to = 1, n = 0; double t = 0, T = 1, keep = 1, since = 9; int gave = -1; bool flying = false;
  static Kind kindOf(const std::string& s) {
    if (s == "volleyball") return {2.12, 2.12, 7, 1.0, 1.6, 0, 0.105, 0.21, SPIKE, SPIKE, {0.93, 0.91, 0.80}};
    if (s == "four_square") return {0.85, 0.95, 5, 0.75, 0, 0.12, 0.11, 0.22, THROW, CATCH, {0.72, 0.12, 0.10}};
    if (s == "american_football") return {1.75, 1.35, 15, 0.6, 1.2, 1.8, 0.09, 0.19, THROW, CATCH, {0.36, 0.17, 0.08}};
    if (s == "rugby") return {1.1, 1.2, 10, 0.5, 0.3, 1.0, 0.10, 0.22, THROW, CATCH, {0.90, 0.89, 0.84}};
    if (s == "baseball") return {1.7, 1.35, 24, 0.5, 0.5, 2.2, 0.05, 0.074, THROW, CATCH, {0.93, 0.92, 0.89}};
    if (s == "handball") return {1.75, 1.35, 12, 0.4, 0.3, 0.8, 0.09, 0.18, THROW, CATCH, {0.85, 0.55, 0.12}};
    return {0.11, 0.11, 9, 0.6, 0, 0.35, 0.11, 0.22, KICK, KICK, {0.93, 0.93, 0.92}};
  }
  Passing(const PackedCourt& c, Rng& r, int& nextId) : Wander(c, r, nextId), K(kindOf(c.sport)) { keep = 0.5; to = next(); }
  int next() { const int m = (int)ps.size(); if (m < 2) return 0; n++; if (f.c.sport == "baseball") { if (from != 1 && n % 5) return from == 0 ? 1 : 0; return from == 1 ? (n % 4 ? 0 : 2 + n % 7) : 1; } if (f.c.sport == "volleyball") for (int k = 1; k < m; k++) { const int q = (from + k + n) % m; if (q != from && (n % 3 == 0) == (ps[(size_t)q]->spot[0] * ps[(size_t)from]->spot[0] < 0)) return q; } return (from + 1 + (int)((unsigned)(n * 2654435761u) >> 8) % (m - 1)) % m; }
  Point hand(int i) const { return ahead(ps[(size_t)i]->w, K.give == KICK ? 0.42 : K.give == SPIKE ? 0.2 : 0.4, 0); }
  void view(double dt) override {
    acts.assign(walkers.size(), Do{}); shown.clear(); if (ps.size() < 2) return; since += dt; static const uint32_t KIT[6] = {0x1f6bff, 0xe03131, 0xffd42a, 0x12a874, 0xf4f4f4, 0x7a1f2b}; const int ka = std::abs((int)jsRound(f.c.x)) % 6, kb = (ka + 1 + std::abs((int)jsRound(f.c.z)) % 5) % 6;
    for (size_t i = 0; i < acts.size(); i++) { acts[i].r = K.r; if (f.c.sport == "baseball") acts[i].kit = KIT[ka]; else if (f.c.sport != "four_square") acts[i].kit = KIT[ps[i]->spot[0] > 0 ? ka : kb]; }
    if (!flying) { keep -= dt; if (keep <= 0) { const Point a = hand(from), b = hand(to); t = 0; T = jsMax(K.least, jsHypot({a.x - b.x, a.z - b.z}) / K.speed); flying = true; gave = from; since = 0; } } else if ((t += dt) >= T) { flying = false; from = to; to = next(); keep = K.keep; }
    Ball b; b.d = K.d; b.colour = K.colour;
    if (flying) { const double s = jsMin(1, t / T); const Point a = hand(gave), e = hand(to); b.x = a.x + (e.x - a.x) * s; b.z = a.z + (e.z - a.z) * s; const double y0 = K.y0, y1 = K.y1; if (f.c.sport == "four_square") { const double q = s < 0.55 ? s / 0.55 : (s - 0.55) / 0.45; b.y = s < 0.55 ? y0 * (1 - q * q) + K.r : K.r + (y1 - K.r) * (1 - (1 - q) * (1 - q)); } else b.y = y0 + (y1 - y0) * s + 4 * K.apex * jsMin(1, jsHypot({a.x - e.x, a.z - e.z}) / 12 + 0.4) * s * (1 - s);
      Do& d = acts[(size_t)to]; if (T - t < 0.6) { d.what = K.take; d.tau = T - t; d.high = y1; } }
    else { const Point a = hand(from); b.x = a.x; b.z = a.z; b.y = K.give == KICK ? K.y0 : K.give == SPIKE ? K.y0 : 1.12; Do& d = acts[(size_t)from]; d.what = K.give == KICK ? (keep < 0.22 ? KICK : NONE) : K.give == SPIKE ? SPIKE : HOLD; d.tau = keep; d.hz = 0.4; }
    if (gave >= 0 && since < 0.45 && (gave != to || !flying)) { Do& d = acts[(size_t)gave]; if (gave != from || flying) { d.what = K.give; d.tau = -since; } }
    if (f.c.sport == "american_football" || f.c.sport == "rugby") { b.along = f.c.sport == "rugby" ? 1.5 : 1.65; if (flying) { const Point a = hand(gave), e = hand(to); const double q = jsMin(1, t / T); b.yaw = jsAtan2(e.x - a.x, e.z - a.z); b.tip = std::atan2(4 * K.apex * (1 - 2 * q), jsHypot({e.x - a.x, e.z - a.z})); } else b.yaw = ps[(size_t)from]->w.heading + 0.9; }
    shown.push_back(b); eased(dt, K.speed * 2.5);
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
  // PORT-ONLY: the ball is met beside the body, by the racket, where the rally has it pass through the middle of the player
  Player* struck = nullptr; double since = 9; bool struckOver = false, struckBack = false; static constexpr double BESIDE = 0.86, BEFORE = 0.42;
  bool backhand(const Player* p) const { return (shots * 5 + index(p) * 3 + points) % 5 < 2; }
  UV beside(const Player* p, bool over, bool back) const { return over ? UV{-p->side * 0.25, p->side * 0.15} : UV{-p->side * BEFORE, p->side * (back ? -BESIDE * 0.85 : BESIDE)}; }
  void view(double dt) override {
    acts.assign(walkers.size(), Do{}); shown.clear(); since += dt; double du = 0, dv = 0; const Player* sv = &serverBy(true);
    for (size_t i = 0; i < players.size(); i++) { Do& d = acts[i]; const Player* p = players[i].get(); d.what = RACKET; d.r = 0.035; if (p == struck && since < 1.2) { d.tau = -since; d.over = struckOver; d.back = struckBack; }
      if (flight && phase == TOSS && p == &serverBy(false)) { d.tau = flight->T - flight->t; d.over = true; d.back = false; }
      else if (flight && p == hitter && (phase == BOUNCE || phase == FLIGHT)) { const double left = flight->T - flight->t + (phase == FLIGHT && !volley ? 0.3 + 0.15 * jsMin(1, k) : 0); if (left < 1.0 && !(p == struck && since < 0.4)) { d.tau = left; d.over = false; d.back = backhand(p); } }
      if ((phase == SERVE || phase == RESET) && p == sv) { d.ballInHand = true; d.hx = -0.24; d.hz = 0.40; } }
    if (flight && (phase == FLIGHT || phase == BOUNCE)) { const double s = jsMin(1, flight->t / flight->T); if (phase == FLIGHT && struck && std::fabs(since - flight->t) < 0.1) { const UV o = beside(struck, struckOver, struckBack); du += o.u * (1 - s); dv += o.v * (1 - s); }
      if (hitter && (phase == BOUNCE || volley)) { const UV o = beside(hitter, false, backhand(hitter)); du += (hitter->u + o.u - flight->b.u) * s; dv += (hitter->v + o.v - flight->b.v) * s; } }
    else if (phase == TOSS) { const UV o = beside(sv, true, false); du = o.u; dv = o.v; } else if (phase == SERVE || phase == RESET) { du = -sv->side * 0.55; dv = -sv->side * 0.24 - 0.3; }
    if (balls.empty()) return; Ball b = balls[0]; const Point w = f.world(ball.u + du, ball.v + dv); b.x = w.x; b.z = w.z; b.d = jsMin(ballD, 0.10); shown.push_back(b); eased(dt, pace * 1.9);
    for (size_t i = 0; i < players.size(); i++) { Do& d = acts[i]; if (d.ballInHand) continue; const Player* p = players[i].get(); const UV o = beside(p, d.over, d.back); const Point c = f.world(p->u + o.u, p->v + o.v); d.x = c.x; d.z = c.z; d.y = d.over ? 2.68 : 1.05; }   // (where the racket meets it)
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
      case TOSS: flight->t += dt; if (flight->done()) { ball = {flight->b.u, flight->b.v, 2.6}; struck = &serverBy(false); since = 0; struckOver = true; struckBack = false; hit(-server, K_SERVE); } break;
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
  void strike() { Player* p = hitter; struck = p; since = 0; struckOver = false; struckBack = backhand(p); ball = {p->u, p->v, 1.0}; bool net = false; for (auto& q : players) net = net || (q->side != p->side && std::fabs(q->u) < L * 0.5); const Kind kind = std::fabs(p->u) < L * 0.5 ? K_VOLLEY : net && r() < 0.35 ? K_LOB : K_GROUND; hit(-p->side, kind); }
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
  // PORT-ONLY: hands
  Player* gone = nullptr; double since = 9; bool shot = false;
  void view(double dt) override {
    acts.assign(walkers.size(), Do{}); shown = balls; since += dt; const bool flies = flight && holder == nullptr; const UV R = rim();
    for (size_t i = 0; i < players.size(); i++) { Do& d = acts[i]; const Player* p = players[i].get(); d.r = 0.12;
      if (p == holder) d.what = phase == CHECK || !p->there() ? DRIBBLE : HOLD; else if (p == gone && since < (shot ? 0.7 : 0.35)) { d.what = shot ? SHOT : THROW; d.back = true; d.tau = -since; }
      else if (p == target && phase == PASS) { d.what = CATCH; d.high = 1.3; d.tau = flight ? flight->T - flight->t : 0; } else if (flies && (phase == MISS || phase == SHOOT) && ball.y > 1.7 && p->dist(R.u, R.v) < 2.2 && (phase == MISS || p->team != offence)) d.what = REACH;
      else if (p->team != offence && holder && p->mark == holder && p->dist(holder->u, holder->v) < 2.6) d.what = GUARD; }
    if (holder && !shown.empty()) { const bool dr = phase == CHECK || !holder->there(); for (Do& d : acts) if (d.held()) { d.hx = dr ? 0.36 : 0; d.hz = dr ? 0.34 : 0.38; } const Point q = ahead(holder->w, dr ? 0.34 : 0.38, dr ? 0.36 : 0); shown[0].x = q.x; shown[0].z = q.z; }
    eased(dt, 10);
  }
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
    phase = SHOOT; gone = h; since = 0; shot = true; target = nullptr; timer = make ? 1 : 0; holder = nullptr; h->go(h->u, h->v, 1.5); for (auto& p : players) p->face = R;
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
          ball = {h.u, h.v, 1.3}; flyBall({to->u, to->v, 1.3}, 9, 0.15); phase = PASS; gone = &h; since = 0; shot = false; holder = nullptr;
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

inline std::unique_ptr<Game> (*EXTRA_GAME)(const PackedCourt&, Rng, int&) = nullptr;   // PORT-ONLY: sim/extra_games.hpp
// :42 the players for the courts within range, moved on by dt; courts out of range lose theirs
struct CourtPlayers {
  std::map<std::string, std::unique_ptr<Game>> byCourt; int nextId = 2000000000; std::vector<Ball> balls, shown; std::vector<Do> acts;   // acts: one for each walker given back; shown: the balls where they are drawn
  std::vector<Walker*> update(double dt, const Point& rider, const std::vector<PackedCourt>& courts) {
    std::map<std::string, bool> seen; std::vector<Walker*> out; balls.clear(); shown.clear(); acts.clear(); const int steps = (int)jsMax(1, std::ceil(dt / 0.05));
    for (const PackedCourt& c : courts) {
      if (jsHypot({c.x - rider.x, c.z - rider.z}) > RANGE) continue;
      const std::string key = std::to_string((long)jsRound(c.x * 10)) + "," + std::to_string((long)jsRound(c.z * 10)); seen[key] = true; auto& g = byCourt[key]; if (!g) g = spawn(c);
      for (int i = 0; i < steps; i++) g->update(dt / steps);
      out.insert(out.end(), g->walkers.begin(), g->walkers.end()); balls.insert(balls.end(), g->balls.begin(), g->balls.end());
      g->view(dt); g->acts.resize(g->walkers.size()); if (!g->shown.empty()) for (Do& d : g->acts) d.ball = (int)shown.size(); acts.insert(acts.end(), g->acts.begin(), g->acts.end()); shown.insert(shown.end(), g->shown.begin(), g->shown.end());
    }
    for (auto it = byCourt.begin(); it != byCourt.end();) { if (seen.count(it->first)) ++it; else it = byCourt.erase(it); }
    return out;
  }
  std::unique_ptr<Game> spawn(const PackedCourt& c) {
    Rng r((double)(toInt32(jsRound(c.x * 31)) ^ toInt32(imul(jsRound(c.z * 17), (double)0x9e3779b9u))), 0x2545f491u);
    if (r() < 0.25) return std::make_unique<Game>(); if (EXTRA_GAME) if (auto g = EXTRA_GAME(c, r, nextId)) return g;
    if (c.sport == "tennis" || c.sport == "pickleball" || c.sport == "padel") return std::make_unique<TennisGame>(c, r, nextId);
    if (c.sport == "basketball") return std::make_unique<BasketballGame>(c, r, nextId);
    if (c.sport == "playground") return std::make_unique<Wander>(c, r, nextId);
    return std::make_unique<Passing>(c, r, nextId);
  }
};

}  // namespace players
}  // namespace sim
}  // namespace geo
