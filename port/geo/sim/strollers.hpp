#pragma once
#include "../profile/people.hpp"
// strollers.hpp — the people on foot as bodies: each follows its walker of the crowd (sim/crowd.hpp decides where the streets and pavements are, who goes with whom, who gives way) the way a person would:
// at a pace of their own, turning in an arc, slowing before a stop, setting their feet down and leaving them there. Also what people do besides walking: look in a window or at a phone, wait at the kerb
// for a car, talk, look at each other, and stumble or jump aside for the rider. Nothing here draws. direct() steers the crowd only through a walker's speed and place across the pavement.
#include <functional>
#include <unordered_map>
#include "../cast.hpp"
#include "../cast_carry.hpp"
#include "tune.hpp"
#include "crowd.hpp"
namespace geo::sim {
namespace stroll {   // tunables
template <class T> struct Two { const T &lo, &hi; const T& operator[](int i) const { return i ? hi : lo; } };
TUNE(double, OWED_MOST, .1);   // s a far person may be behind (step() takes no more at once)
TUNE(float, WET_UNDER, .25f); TUNE(float, WET_BARE, 2.5f);   // in rain: how much less often somebody without a coat is chosen, under an umbrella and without one (alikes near by cost up to 1.6)
TUNE(double, OLD_SHARE, .13); TUNE(double, HURRY_SHARE, .22); TUNE(double, STROLL_SHARE, .27);      // of people alone; the rest walk at an ordinary pace
TUNE(double, PACE_OLD_LO, .72); TUNE(double, PACE_OLD_HI, .95); inline const Two<double> PACE_OLD{PACE_OLD_LO, PACE_OLD_HI}; TUNE(double, PACE_STROLL_LO, .88); TUNE(double, PACE_STROLL_HI, 1.12); inline const Two<double> PACE_STROLL{PACE_STROLL_LO, PACE_STROLL_HI}; TUNE(double, PACE_PLAIN_LO, 1.12); TUNE(double, PACE_PLAIN_HI, 1.42); inline const Two<double> PACE_PLAIN{PACE_PLAIN_LO, PACE_PLAIN_HI}; TUNE(double, PACE_HURRY_LO, 1.45); TUNE(double, PACE_HURRY_HI, 1.92); inline const Two<double> PACE_HURRY{PACE_HURRY_LO, PACE_HURRY_HI}; TUNE(double, PACE_GROUP_LO, .80); TUNE(double, PACE_GROUP_HI, 1.58); inline const Two<double> PACE_GROUP{PACE_GROUP_LO, PACE_GROUP_HI};      // m/s
TUNE(double, PAUSE_SHARE, .5); TUNE(double, PAUSE_EVERY_LO, 20); TUNE(double, PAUSE_EVERY_HI, 80); inline const Two<double> PAUSE_EVERY{PAUSE_EVERY_LO, PAUSE_EVERY_HI}; TUNE(double, PAUSE_FOR_LO, 5); TUNE(double, PAUSE_FOR_HI, 15); inline const Two<double> PAUSE_FOR{PAUSE_FOR_LO, PAUSE_FOR_HI};      // s: who stops now and then, how often, for how long
TUNE(double, KERB_FOR, 11); TUNE(double, KERB_AGAIN, 25); TUNE(double, KERB_SEES, 15); TUNE(double, KERB_CAR, 1.6);      // s at most for a car; s before the next; m; m/s
TUNE(float, LAG_HOLD, 2.4f); TUNE(float, LAG_FREE, 1.f); TUNE(float, BACK, 1.9f); TUNE(float, LOST, 12);      // m: the walker waits for a body this far behind it, until so near; further off it is put there
TUNE(float, ACC, 1.15f); TUNE(float, BRAKE, 1.6f); TUNE(float, TURN, 2.f); TUNE(float, TURN_ACC, 8.f); TUNE(float, AIM, 1.5f);      // m/s², rad/s, rad/s², m looked ahead
TUNE(float, STRETCH_LO, .62f); TUNE(float, STRETCH_HI, 1.2f); inline const Two<float> STRETCH{STRETCH_LO, STRETCH_HI}; TUNE(float, STEP_S, .33f); TUNE(float, STEP_OFF, .10f); TUNE(float, STEP_YAW, .42f); TUNE(float, LEASH, .21f); TUNE(float, SETTLE, .09f);      // how far a stride is drawn in or out; a step on the spot: s, m, rad; how far a planted foot may be from where the walk has it
TUNE(float, BIKE_LONG, .95f); TUNE(float, BIKE_WIDE, .30f); TUNE(float, BODY, .24f); TUNE(float, DODGE_S, .8f); TUNE(float, DODGE_MISS, .72f); TUNE(float, REACT_S, 3.f);
}
// families: how many groups of two and more have children with them (about one group in six, counting people alone), how many of those two; who holds a hand, by age; how far beside the grown-up; skipping; how far off a child gets out of the rider's way
namespace stroll {
TUNE(float, FAMILY_SHARE, .23f); TUNE(float, TWO_CHILDREN, .35f); TUNE(float, HAND_YOUNG, .85f); TUNE(float, HAND_OLD, .12f); TUNE(float, HAND_REACH, .95f); TUNE(float, BESIDE, .56f); TUNE(float, HALF_STEP, .16f); TUNE(float, FAMILY_PACE, 1.18f); TUNE(float, BAG_SHARE, .6f);
TUNE(float, SKIP_EVERY_LO, 10); TUNE(float, SKIP_EVERY_HI, 40); TUNE(float, SKIP_FOR, 2.2f); TUNE(float, SKIP_FASTER, .45f); TUNE(float, CHILD_DODGE_S, 1.7f); TUNE(float, CHILD_MISS, 1.25f); TUNE(float, CHILD_CLEAR, .75f);
}
/** of a group of n (its people numbered on from the leader): how many are children. Never all of them; from the leader's number alone, so it is the same wherever it is asked */
inline int childrenOf(int leader, int n) { if (n < 2 || cast::unit((uint32_t)leader, 201) >= stroll::FAMILY_SHARE) return 0; return n > 2 && cast::unit((uint32_t)leader, 202) < stroll::TWO_CHILDREN ? 2 : 1; }
// the gait: how high a swinging sole clears the ground at least (m); how much a steep street slows people (up, down: e^-k|grade|) and bends them (rad a metre a metre); how far out of time with a neighbour, of a stride, and how much quicker or slower a step may get for it; a chat lasts longer than a look in a window
namespace stroll { TUNE(float, CLEAR, .022f); TUNE(float, STAY_LOW, .010f); TUNE(float, HILL_UP, 2.3f); TUNE(float, HILL_DOWN, 1.3f); TUNE(float, HILL_LEAN, .55f); TUNE(float, OUT_OF_STEP, .13f); TUNE(float, STEP_NUDGE, .08f); TUNE(double, TALK_LONGER, 2.6); }
// running: seconds for two steps (.74: 162 steps a minute), the part of them a foot is on the ground, how far the hips go up and down (m either way) and how far below standing height they are; the pace the angles below were made for. Posts: how far ahead somebody sees one (s), the room he leaves (m), how fast he steps aside (m/s)
namespace stroll { TUNE(float, RUN_SECS, .74f); TUNE(float, RUN_STANCE, .35f); TUNE(float, RUN_BOB, .032f); TUNE(float, RUN_SINK, .030f); TUNE(float, RUN_PACE, 3.2f); TUNE(float, RUN_KNEE, .92f); TUNE(float, RUN_AT, .80f); TUNE(float, RUN_OUT, 11.f); TUNE(float, RUN_TWIST, .38f); TUNE(float, RUN_CLIP, .15f); TUNE(float, RUN_LEAN, 9.f); TUNE(float, TUCK_FROM, 14.f); TUNE(float, TUCK_KEEP, .3f); TUNE(float, POST_SEES, 1.5f); TUNE(float, POST_ROOM, .30f); TUNE(float, POST_ASIDE, 1.1f); }
// a runner's hands: how far they swing for the pace, the upper arm's middle and half its way (degrees, + ahead), the elbow, how far the forearm points in at the back and more in front; one runner's own share of these; steps a minute at a pace and from one to the next; how high the foot is once it has left the ground
namespace stroll { TUNE(float, RUN_MID, -19.f); TUNE(float, RUN_SWING, 42.f); TUNE(float, RUN_ELBOW, 91.f); TUNE(float, RUN_ELBOW_MORE, 13.f); TUNE(float, RUN_IN, 6.f); TUNE(float, RUN_IN_MORE, 8.f); TUNE(float, RUN_OWN, .16f); TUNE(float, RUN_QUICKER, .22f); TUNE(float, RUN_SECS_OWN, .20f); TUNE(float, RUN_LIFT, .012f); }
// loose arms: the plain walks were recorded with straight, still arms (elbow 7 degrees, hands never behind the hip). Degrees: swing added against the own leg, how far back its middle goes, the elbow's bend and what the forward swing adds. Arms bent already (pockets, a bag, hurried) stay as they are
namespace stroll { TUNE(float, LOOSE_SWING, 9.f); TUNE(float, LOOSE_BACK, 7.f); TUNE(float, LOOSE_ELBOW, 9.f); TUNE(float, LOOSE_ELBOW_MORE, 9.f); }
struct StrollPost { float x, z, r; };      // a bollard, a lamp post, a cafe table
struct StrollCar { double x, z, vx, vz; };
struct StrollRider { double x = 0, z = 0, heading = 0, speed = 0; bool on = true; };
/** someone met the rider: hit true = touched, false = got out of the way */
struct Shove { int id = 0; bool hit = false; double speed = 0; int side = 1; Point at; };

struct Stroller {
  int id = 0, person = 0, walkA = 0, walkB = 0, stand = 0; float mixW = 0, size = 1, head = 1; int carry = 0; bool child = false, runs = false, fresh = true; cast::Dress dress;
  double owed = 0, slidX = 0, slidZ = 0;   // PORT-ONLY glide(): s not stepped yet, and how far it was slid meanwhile
  double x = 0, z = 0, y = 0; float yaw = 0, v = 0, w = 0, phase = 0, idle = 0, cruise = 1.2f, simV = 0, lag = 0; Point last; bool moving = true;
  float lookYaw = 0, lookPitch = 0, phone = 0, talk = 0, lean = 0; int doing = 0; float face = 0;      // doing: 0 going, 1 window, 2 phone, 3 talk, 4 kerb
  struct Foot { bool down = false; int which = 0; double ax = 0, az = 0; bool air = false; double hx = 0, hz = 0; float ayaw = 0, ox = 0, oz = 0, oyaw = 0, step = -1, sx = 0, sz = 0, syaw = 0; } foot[2];
  int react = 0; float reactT = 0, pushX = 0, pushZ = 0, calm = 0; double fromX = 0, fromZ = 0; float nx = 0, nz = 0;      // react: 1 stumbles, 2 jumps aside
  cast::Pose pose; cast::Placed joints; int seen = 0;
  float grade = 0, nudge = 0, beat = 0;      // the street's rise ahead; +1 a little quicker of step, -1 slower
  float years = 0, skip = 0, hold = 0; double nextSkip = 0; int hand = 0;      // a child's age, how far into a skip; how much of a hand is held, and whose
  double soleAt[2][2][3] = {}; int soleDown[2] = {0, 0};      // where heel and ball are in the world, and which are down (what the slip is measured on)
};

class Strollers {
 public:
  std::function<void(const Shove&)> onShove; long shoves = 0, dodges = 0; double msStep = 0; bool schoolBags = false; profile::People folk;      // (a weekday in Paris)
  Strollers(const cast::Cast& cast, const RideGraph& graph) : C(cast), g(graph) {
    for (size_t i = 0; i < C.clips.size(); i++) { const auto& c = C.clips[i]; if (c.kind == cast::WALK) (c.name.rfind("old", 0) == 0 ? olds : c.name.rfind("slow", 0) == 0 ? slow : c.stride / c.secs > 1.15f ? fast : plain).push_back((int)i); if (c.kind == cast::STAND) stands.push_back((int)i); if (c.kind == cast::TALK) talkClip = (int)i; if (c.kind == cast::RUN) { if (c.name.rfind("run", 0) == 0) runs.push_back((int)i); else jog = (int)i; } }
    std::sort(fast.begin(), fast.end(), [&](int a, int b) { return C.clips[a].stride / C.clips[a].secs < C.clips[b].stride / C.clips[b].secs; });
  }
  bool ok() const { return !C.people.empty() && !plain.empty() && !fast.empty() && !stands.empty() && !slow.empty() && !olds.empty() && talkClip >= 0 && jog >= 0; }
  static bool takes(const Walker& w) { return (w.kind == WalkerKind::Walk || w.kind == WalkerKind::Run) && !w.chair && !w.pram && !w.skate; }
  const std::unordered_map<int, Stroller>& all() const { return live; }

  /** once a frame, before the bodies: paces, pauses, kerbs; reads where the bodies were a frame ago */
  void direct(Crowd& crowd, double dt, const std::vector<StrollCar>& cars) {
    now += dt; frame++; groups.clear(); for (auto& p : crowd.all()) if (p->kind == WalkerKind::Walk) groups[p->leader ? *p->leader : p->id].push_back(p.get());
    for (auto& kv : groups) {
      Walker* w = nullptr; for (Walker* m : kv.second) if (m->id == kv.first) w = m; if (!w || w->chair || w->pram) continue; const int n = (int)kv.second.size(); auto [it, isNew] = leads.try_emplace(w->id); Lead& L = it->second; L.seen = frame;
      if (isNew) { const uint32_t id = (uint32_t)w->id; const double r = cast::unit(id, 1), q = cast::unit(id, 2); L.old = n == 1 ? r < stroll::OLD_SHARE : r < stroll::OLD_SHARE * .7 && n == 2; const stroll::Two<double>& p = L.old ? stroll::PACE_OLD : n > 1 || w->dog ? stroll::PACE_GROUP : r < stroll::OLD_SHARE + stroll::HURRY_SHARE ? stroll::PACE_HURRY : r < stroll::OLD_SHARE + stroll::HURRY_SHARE + stroll::STROLL_SHARE ? stroll::PACE_STROLL : stroll::PACE_PLAIN; L.cruise = p[0] + (p[1] - p[0]) * q; L.across = w->across; L.pauses = cast::unit(id, 3) < stroll::PAUSE_SHARE && L.cruise < 1.4; L.next = now + 4 + cast::unit(id, 4) * stroll::PAUSE_EVERY[1]; L.kerbNext = 0; L.family = childrenOf(w->id, n); if (L.family) L.kidFrom = w->id + n - L.family, L.old = false, L.cruise = std::min(L.cruise, (double)stroll::FAMILY_PACE); }
      if (L.family) family(kv.second, L, *w);
      const bool was = L.until > now;
      if (!was && L.kind) { L.kind = 0; w->across = L.across; }
      if (!was && !L.kind && L.pauses && now > L.next && !w->yielding) { const uint32_t id = (uint32_t)w->id * 31u + (uint32_t)++L.count; const RideEdge* e = g.findEdge(w->edgeId); L.next = now + range(stroll::PAUSE_EVERY, cast::unit(id, 5)); if (e && w->s > 9 && w->s < e->length - 9 && e->kind != "steps") { L.until = now + range(stroll::PAUSE_FOR, cast::unit(id, 6)); const double r = cast::unit(id, 7); L.kind = n > 1 ? (r < .55 ? 3 : 1) : r < .5 ? 1 : 2; if (L.kind == 3) L.until = now + (L.until - now) * stroll::TALK_LONGER; if (n == 1 && !e->foot && !w->dog) w->across = L.across + w->side * w->dir * 1.6; } }      // (to the shops' side: the crowd keeps it on the pavement)
      if (!L.kind && now > L.kerbNext && !cars.empty()) { const RideEdge* e = g.findEdge(w->edgeId); if (e && !e->foot) { const double left = w->dir > 0 ? e->length - w->s : w->s, k = corner(w->dir > 0 ? e->b : e->a, e->id); if (k > 0 && left > k && left < k + 1.4 && carNear(*w, k, cars)) { L.kind = 4; L.until = now + stroll::KERB_FOR; L.kerbNext = now + stroll::KERB_AGAIN; L.kerb = k; } } }
      if (L.kind == 4 && L.until > now && !carNear(*w, L.kerb, cars)) L.until = std::min(L.until, now + .4);
      bool hold = L.until > now; for (Walker* m : kv.second) { auto b = live.find(m->id); if (b == live.end() || b->second.seen < frame - 2) continue; Stroller& s = b->second; if (s.react) hold = true; if (s.lag > (L.waits ? stroll::LAG_FREE : stroll::LAG_HOLD)) { L.waits = hold = true; goto done; } } L.waits = false; done:
      { auto me = live.find(w->id); const float up = me == live.end() ? 0 : me->second.grade; w->speed = hold ? 0 : L.cruise * std::exp(-(up > 0 ? stroll::HILL_UP : stroll::HILL_DOWN) * std::fabs(up)); }
      for (Walker* m : kv.second) { auto b = live.find(m->id); if (b == live.end()) continue; Stroller& s = b->second; s.cruise = (float)L.cruise; const int was2 = s.doing; s.doing = L.until > now ? L.kind : 0; if (s.doing == 1) s.face = w->nx ? (float)std::atan2(*w->nx * w->side, *w->nz * w->side) + (cast::unit((uint32_t)m->id, 9) - .5f) * .8f : (float)w->heading; else if (s.doing == 3) { double cx = 0, cz = 0; for (Walker* o : kv.second) cx += o->at.x / n, cz += o->at.z / n; const double dx = cx - s.x, dz = cz - s.z; if (was2 != 3) s.face = std::hypot(dx, dz) > .12 ? (float)std::atan2(dx, dz) : (float)w->heading; } else s.face = (float)w->heading; }
    }
    if (frame % 64 == 0) { for (auto it = leads.begin(); it != leads.end();) it = it->second.seen < frame - 60 ? leads.erase(it) : std::next(it); }
  }

  /** the rider among them: who is touched, who gets out of the way */
  void meet(const StrollRider& r) {
    rider = r; if (!r.on) return; const double fx = std::sin(r.heading), fz = std::cos(r.heading), vx = fx * r.speed, vz = fz * r.speed;
    for (auto& kv : live) { Stroller& s = kv.second; if (s.seen < frame - 2 || (s.calm > 0 && !s.child)) continue; const double dx = s.x - r.x, dz = s.z - r.z; if (dx * dx + dz * dz > 400) continue; const double al = dx * fx + dz * fz, ac = dx * fz - dz * fx, sx = std::sin(s.yaw) * s.v, sz = std::cos(s.yaw) * s.v, rx = vx - sx, rz = vz - sz, rs = std::hypot(rx, rz); const int side = ac >= 0 ? 1 : -1;
      if (s.child) { const double t = (dx * rx + dz * rz) / std::max(.01, rs * rs), miss = std::fabs(dx * rz - dz * rx) / std::max(.1, rs); const bool close = std::fabs(al) < stroll::BIKE_LONG + .6 && std::fabs(ac) < stroll::CHILD_CLEAR; if (r.speed > .5 && (close || (al > 0 && t > 0 && t < stroll::CHILD_DODGE_S && miss < stroll::CHILD_MISS))) shove(s, false, rs, side, fx, fz); if (close) { const double k = stroll::CHILD_CLEAR - std::fabs(ac); s.pushX = (float)(fz * side * std::max(2.5, k * 9)); s.pushZ = (float)(-fx * side * std::max(2.5, k * 9)); } continue; }      // (a child is never run into: out of the way early, and moved clear if the bike is on top of it)
      const bool touch = std::fabs(al) < stroll::BIKE_LONG + stroll::BODY && std::fabs(ac) < stroll::BIKE_WIDE + stroll::BODY; if (touch && rs > .7 && r.speed > .5) { shove(s, true, rs, side, fx, fz); continue; }
      if (r.speed < 2.5 || rs < 1) continue; const double t = (dx * rx + dz * rz) / (rs * rs), miss = std::fabs(dx * rz - dz * rx) / rs; if (t > .05 && t < stroll::DODGE_S && miss < stroll::DODGE_MISS && al > 0) shove(s, false, rs, side, fx, fz); }
  }

  /** the body of w a frame on. ground: height under a place; near: feet are set down exactly (nobody sees it far off) */
  /** somebody far off in a frame between two of his steps: the pose stays, the body slides on; step() makes up for it. nullptr: he must be stepped (new, or OWED_MOST s behind) */
  Stroller* glide(const Walker& w, double groundY, double dt) {
    auto it = live.find(w.id); if (it == live.end()) return nullptr; Stroller& s = it->second; if (s.seen < frame - 1 || s.react || s.owed + 2 * dt > stroll::OWED_MOST) return nullptr;
    const double a = std::sin(s.yaw) * s.v * dt, b = std::cos(s.yaw) * s.v * dt; s.x += a; s.z += b; s.slidX += a; s.slidZ += b; s.owed += dt; s.y = groundY; s.seen = frame; return &s;
  }
  template <class Ground> Stroller& step(const Walker& w, double groundY, double dtD, bool near, const Ground& ground) {
    using namespace cast; auto [it, isNew] = live.try_emplace(w.id); Stroller& s = it->second; const float dt = (float)std::clamp(dtD + s.owed, 0., .1); s.x -= s.slidX; s.z -= s.slidZ; s.owed = s.slidX = s.slidZ = 0; if (isNew || s.seen < frame - 90) born(s, w); s.seen = frame; s.calm = std::max(0.f, s.calm - dt);
    const Person& P = C.people[s.person]; double tx = w.at.x - s.x, tz = w.at.z - s.z; if (std::hypot(tx, tz) > stroll::LOST) { s.x = w.at.x; s.z = w.at.z; s.yaw = (float)w.heading; s.foot[0].down = s.foot[1].down = false; tx = tz = 0; s.last = w.at; }
    // ---- where to and how fast
    const double mvx = w.at.x - s.last.x, mvz = w.at.z - s.last.z, mv = std::hypot(mvx, mvz); s.last = w.at; if (dt > 0 && mv < .8) s.simV += ((float)std::min(6., mv / dt) - s.simV) * std::min(1.f, dt * 5);
    const float hx = (float)std::sin(w.heading), hz = (float)std::cos(w.heading), gone = (float)std::hypot(tx, tz); s.lag = gone; const float ahead = (float)(tx * std::sin(s.yaw) + tz * std::cos(s.yaw)); s.moving = !s.react && (s.simV > (s.moving ? .12f : .3f) || gone > stroll::BACK || (gone > (s.moving ? .28f : .7f) && ahead > .6f * gone));      // (nobody turns round for a step or two they went too far)
    if (w.edgeId < 0 && s.runs) s.face = (float)w.heading;   // somebody on a sports court faces the game
    float ask = 0, want = s.doing || s.simV < .12f ? s.face : (float)w.heading;
    if (s.react) want = (float)std::atan2(s.fromX - s.x, s.fromZ - s.z);
    else if (s.moving) { const float L = stroll::AIM * std::min(1.f, s.simV); const float ax = (float)tx + hx * L, az = (float)tz + hz * L; if (std::hypot(ax, az) > .15f) want = std::atan2(ax, az); const float err = std::fabs(std::remainder(want - s.yaw, 6.2831853f)), top = (s.runs ? (float)w.speed * 1.25f : std::max(s.cruise * 1.22f, .9f)) * (1 + stroll::SKIP_FASTER * s.skip), behind = (float)(tx * std::sin(s.yaw) + tz * std::cos(s.yaw)); ask = std::clamp(s.simV + 1.1f * behind, s.simV > .3f ? .35f * s.simV : 0.f, top); ask *= std::max(.25f, 1 - .85f * smooth(.5f, 1.9f, err)); ask *= 1 + stroll::SKIP_FASTER * s.skip; }
    if (s.child && !s.runs) { if (now > s.nextSkip + stroll::SKIP_FOR) s.nextSkip = now + stroll::SKIP_EVERY_LO + (stroll::SKIP_EVERY_HI - stroll::SKIP_EVERY_LO) * unit((uint32_t)w.id, 300u + (uint32_t)(now * 3)); const bool go = now > s.nextSkip && s.moving && !s.hand && !s.react && s.simV > .6f; s.skip += std::clamp((go ? 1.f : 0.f) - s.skip, -3.f * dt, 3.f * dt); }
    s.v += std::clamp(ask - s.v, -stroll::BRAKE * dt * (s.react ? 3 : 1), stroll::ACC * dt * (s.runs ? 2 : 1)); if (s.v < .02f && ask < .02f) s.v = 0;
    const float err = std::remainder(want - s.yaw, 6.2831853f), wt = std::clamp(err * (s.react ? 6 : 3.f), -stroll::TURN * (s.react ? 2.2f : 1), stroll::TURN * (s.react ? 2.2f : 1)); s.w += std::clamp((std::fabs(err) < .03f && s.v < .1f ? 0 : wt) - s.w, -stroll::TURN_ACC * dt * (s.react ? 3 : 1), stroll::TURN_ACC * dt * (s.react ? 3 : 1)); s.yaw += s.w * dt;
    s.x += (std::sin(s.yaw) * s.v + s.pushX + s.nx) * dt; s.z += (std::cos(s.yaw) * s.v + s.pushZ + s.nz) * dt; const float fade = std::exp(-dt / .22f); s.pushX *= fade; s.pushZ *= fade; s.y = groundY; if (w.edgeId >= 0 && s.v > .1f) goRound(s, dt);
    if (s.react) { s.reactT += dt; if (s.reactT > stroll::REACT_S) { s.react = 0; s.calm = 4; } }
    if (near || (frame + w.id) % 8 == 0) { const float g = std::clamp((float)((ground(s.x + std::sin(s.yaw) * .6, s.z + std::cos(s.yaw) * .6) - ground(s.x - std::sin(s.yaw) * .6, s.z - std::cos(s.yaw) * .6)) / 1.2), -.5f, .5f); s.grade += (g - s.grade) * std::min(1.f, dt * 2.5f * (near ? 1 : 8)); }
    // ---- the pose
    const float sc = P.scale * s.size; const Clip &A = C.clips[s.walkA], &B = C.clips[s.walkB]; const float stride = (A.stride + (B.stride - A.stride) * s.mixW) * sc, secs = A.secs + (B.secs - A.secs) * s.mixW, r = s.v / std::max(.1f, stride / secs), k = s.runs ? std::clamp(s.v * runSecs(s.v, unit((uint32_t)w.id, 73)) / stride, .4f, 4.f) : std::clamp(std::sqrt(r), stroll::STRETCH[0], stroll::STRETCH[1]) * (1 - stroll::STEP_NUDGE * s.nudge), m = s.runs ? smooth(.2f, 1.2f, s.v) : smooth(.06f, .48f, s.v);
    s.beat = s.v / (stride * k) * (1 - stroll::STEP_NUDGE * s.nudge); s.phase += dt * s.v / (stride * k); s.phase -= std::floor(s.phase); s.idle += dt / C.clips[s.stand].secs; s.idle -= std::floor(s.idle);
    s.talk += std::clamp((s.doing == 3 && !s.moving && std::fmod(now * .16 + unit((uint32_t)w.id, 61), 1.) < .5 ? 1.f : 0.f) - s.talk, -1.6f * dt, 1.6f * dt);
    Pose& p = s.pose; if (m < 1) { p = C.stand(P, s.stand, s.idle); if (s.talk > 0) Cast::blend(p, C.stand(P, talkClip, (float)std::fmod(now / C.clips[talkClip].secs + unit((uint32_t)w.id, 62), 1.)), smooth(0, 1, s.talk)); }
    if (m > 0) { Pose q = s.runs ? runner(C, P, s.walkA, s.phase, s.v * runSecs(s.v, unit((uint32_t)w.id, 73)) / stroll::RUN_SECS, unit((uint32_t)w.id, 74)) : C.stand(P, s.walkA, s.phase); if (s.mixW > .02f) Cast::blend(q, C.stand(P, s.walkB, s.phase), s.mixW); if (s.skip > .02f) Cast::blend(q, C.stand(P, jog, s.phase), smooth(0, 1, s.skip)); if (m < 1) Cast::blend(p, q, m); else p = q; tuck(p, P); if (!s.runs) loose(p, P, m * (1 - smooth(0, 1, s.skip)) * (still(A) * (1 - s.mixW) + still(B) * s.mixW)); }
    act(s, w, P, dt, m, near);
    s.joints = Cast::place(P, p);
    if (near || s.runs) legs(s, P, dt, m, s.runs ? 1 : k, ground); arms(s, P, dt); if (s.carry > cast::PACK && !s.react) { s.joints = Cast::place(P, p); cast::carryArm(P, p, s.joints, s.carry); } return s;
  }
  /** what stands on the pavement in a tile; an empty list clears it */
  void setPosts(long tile, const std::vector<StrollPost>& at) {
    for (auto it = posts.begin(); it != posts.end();) { auto& v = it->second; v.erase(std::remove_if(v.begin(), v.end(), [&](const auto& q) { return q.first == tile; }), v.end()); it = v.empty() ? posts.erase(it) : std::next(it); } for (const auto& q : at) posts[postKey((int)std::floor(q.x / POST_CELL), (int)std::floor(q.z / POST_CELL))].push_back({tile, q});
  }
  /** after the bodies: people do not stand in each other; who is gone is forgotten */
  void end() {
    std::vector<Stroller*> v; for (auto it = live.begin(); it != live.end();) { if (it->second.seen < frame - 120) it = live.erase(it); else { if (it->second.seen == frame) { it->second.nx = it->second.nz = 0; it->second.nudge = 0; v.push_back(&it->second); } ++it; } }
    for (size_t i = 0; i < v.size(); i++) for (size_t j = i + 1; j < v.size(); j++) { Stroller &a = *v[i], &b = *v[j]; const float dx = (float)(b.x - a.x), dz = (float)(b.z - a.z), d2 = dx * dx + dz * dz; if (d2 < 9 && !a.runs && !b.runs && a.v > .3f && b.v > .3f) { const float o = std::remainder(a.phase - b.phase, .5f), k = std::clamp((stroll::OUT_OF_STEP - std::fabs(o)) / .06f, 0.f, 1.f) * (a.beat < b.beat || (a.beat == b.beat && a.id > b.id) ? -1.f : 1.f);      // (the way they drift apart anyway)
      a.nudge = std::clamp(a.nudge + k, -1.f, 1.f); b.nudge = std::clamp(b.nudge - k, -1.f, 1.f); } if (d2 > .25f || d2 < 1e-6f) continue; const float d = std::sqrt(d2), f = std::min(.35f, (.5f - d) * 1.6f) / d; a.nx -= dx * f; a.nz -= dz * f; b.nx += dx * f; b.nz += dz * f; }
  }

 private:
  struct Lead { double cruise = 1.2, across = 0, until = 0, next = 0, kerbNext = 0, kerb = 0; int kind = 0, count = 0, family = 0, kidFrom = 0; long seen = 0; bool old = false, pauses = false, waits = false; };
  static constexpr float POST_CELL = 4; static int64_t postKey(int x, int z) { return (int64_t)x * 1000003 + z; } std::unordered_map<int64_t, std::vector<std::pair<long, StrollPost>>> posts; const cast::Cast& C; const RideGraph& g; std::unordered_map<int, Stroller> live; std::unordered_map<int, Lead> leads; std::unordered_map<int, std::vector<Walker*>> groups; std::unordered_map<Id, double> corners; std::vector<int> plain, slow, fast, olds, stands, runs; int talkClip = -1, jog = -1; double now = 0; long frame = 0; StrollRider rider;
  static double range(const stroll::Two<double>& r, double u) { return r[0] + (r[1] - r[0]) * u; }

  // how far before a junction's middle the kerb is: half the widest other street; 0 = nothing to cross
  double corner(Id node, Id from) { auto it = corners.find(node); if (it != corners.end()) return it->second; double k = 0; if (const Node* n = g.findNode(node)) if (n->edges.size() > 2) for (Id id : n->edges) if (id != from) if (const RideEdge* e = g.findEdge(id)) if (!e->foot && e->width >= 2.8) k = std::max(k, e->width / 2 + .7); return corners[node] = k; }
  static bool carNear(const Walker& w, double k, const std::vector<StrollCar>& cars) { const double hx = std::sin(w.heading), hz = std::cos(w.heading), cx = w.at.x + hx * k, cz = w.at.z + hz * k; for (auto& c : cars) { const double dx = cx - c.x, dz = cz - c.z, d = std::hypot(dx, dz), v = std::hypot(c.vx, c.vz); if (d > stroll::KERB_SEES || v < stroll::KERB_CAR) continue; if ((dx * c.vx + dz * c.vz) / (v * std::max(d, .1)) > .35 && std::fabs(c.vx * hz - c.vz * hx) / v > .5) return true; } return false; }

  // a child keeps half a step beside a grown-up of its group, on the houses' side where there is not room for all abreast; the small ones hold a hand
  void family(std::vector<Walker*>& all, const Lead& L, const Walker& lead) {
    int taken = 0; for (Walker* m : all) if (auto q = live.find(m->id); q != live.end()) q->second.hand = 0;
    for (Walker* m : all) { m->small = m->id >= L.kidFrom; if (!m->small) continue; const int nth = m->id - L.kidFrom; const Walker* by = &lead; if (nth == 0) for (Walker* o : all) if (o->id < L.kidFrom && o->id > by->id) by = o;
      const bool file = std::fabs(m->across) < .01 && std::fabs(by->across) < .8; if (file || m->back > by->back + .5) { const double side = nth ? -1 : 1; m->across = by->across + side * by->side * by->dir * stroll::BESIDE; m->back = by->back + stroll::HALF_STEP; }
      auto a = live.find(m->id), b = live.find(by->id); if (a == live.end() || b == live.end() || !a->second.child || by->id == taken) continue; Stroller &c = a->second, &g = b->second; const float u = std::clamp((c.years - 4) / 6, 0.f, 1.f);
      if (cast::unit((uint32_t)m->id, 210) >= stroll::HAND_YOUNG + (stroll::HAND_OLD - stroll::HAND_YOUNG) * u || c.react || g.react || g.doing == 2) continue; const double d = std::hypot(c.x - g.x, c.z - g.z); if (d > stroll::HAND_REACH || d < .2) continue; c.hand = g.id; g.hand = c.id; taken = by->id; }
  }

  void born(Stroller& s, const Walker& w) {
    s = Stroller(); s.id = w.id; const uint32_t id = (uint32_t)w.id; s.child = false; s.runs = w.kind == WalkerKind::Run; auto L = leads.find(w.leader ? *w.leader : w.id); const bool old = L != leads.end() && L->second.old && !s.child; s.cruise = L != leads.end() ? (float)L->second.cruise : (float)std::max(.5, w.speed);
    s.child = w.leader || w.kind != WalkerKind::Run ? L != leads.end() && L->second.family && w.id >= L->second.kidFrom : w.height < .8; if (C.kids >= C.sport) s.child = false;      // (at a playground the game says who is small)
    if (s.child) { const float u = cast::unit(id, 211); s.years = 4 + 9 * u; s.nextSkip = now + 3 + stroll::SKIP_EVERY_HI * cast::unit(id, 212); }
    // who: nobody like the people round about
    const bool wet = cast::rainy && !s.runs && !s.child, under = wet && w.edgeId >= 0 && cast::isOpen(cast::carries(id, folk.carry, false, w.dog || (L != leads.end() && L->second.family)));
    int best = 0; float bs = 1e9f; const bool bag = s.child && schoolBags && !s.runs && s.years > 5.5f && cast::unit(id, 213) < stroll::BAG_SHARE; const bool kit = s.runs && !s.child && C.sport < (int)C.people.size(); for (int k = s.child ? C.kids : kit ? C.sport : 0; k < (s.child ? C.sport : kit ? (int)C.people.size() : C.town); k++) { const auto& P = C.people[k]; float c = cast::unit(id, 100 + (uint32_t)k); if (cast::leftOut(P, k)) c += 50; if (wet && !cast::coated(P)) c += under ? stroll::WET_UNDER : stroll::WET_BARE; if (s.child) c += (P.is('R') != bag ? 9.f : 0.f) + (P.is('U') ? 9.f : 0.f); else if (old) c += P.age > .65f ? 0 : 6; else if (P.age > .65f) c += .7f; if (s.runs && !s.child && !kit) c += (P.is('S') && P.name != "black_simple_outfit" && P.name.rfind("short-sleeved", 0) != 0 && P.name.rfind("navy_blue_casual", 0) != 0 && P.name.rfind("distressed", 0) != 0 /* (their sleeves hang torn, or the trousers are wide) */ ? 0 : 9) + ((int)P.wear[0].type == cast::W_COAT ? 6 : 0) + ((int)P.wear[1].type == cast::W_DENIM ? .3f : 0); if (s.cruise > 1.4f && !s.runs && !s.child) c += P.is('F') || P.is('C') ? 0 : .3f;
      for (auto& kv : live) { const Stroller& o = kv.second; if (o.person != k || &o == &s || o.seen < frame - 60) continue; const double d = std::hypot(o.x - w.at.x, o.z - w.at.z); if (d < 45) c += 1.6f * (float)(1 - d / 60); } if (c < bs) bs = c, best = k; }
    s.person = best; const auto& P = C.people[best]; s.dress = cast::dress(P, id); if (cast::rainy) cast::raincoat(s.dress, P, id, folk.raincoats); if (s.runs) cast::sporty(s.dress, P, id); s.size = .965f + .075f * cast::unit(id, 71); s.head = 1; if (s.child) cast::childShape(P, s.years, (cast::unit(id, 71) - .5f) * .06f, s.size, s.head); s.stand = stands[(size_t)(cast::unit(id, 72) * stands.size())]; s.idle = cast::unit(id, 73); s.phase = cast::unit(id, 74); s.lean = (cast::unit(id, 75) - .5f) * .07f;
    if (s.runs) { s.walkA = s.walkB = runs.empty() ? jog : runs[(size_t)(cast::unit(id, 81) * runs.size())]; } else { auto one = [&](const std::vector<int>& v, uint32_t salt) { return v[(size_t)(cast::unit(id, salt) * v.size())]; }; auto pace = [&](int c) { return C.clips[c].stride / C.clips[c].secs * P.scale * s.size; }; const float v = s.cruise / 1.08f;
      if (old) { s.walkA = one(slow, 81); s.walkB = one(olds, 82); s.mixW = .22f + .22f * cast::unit(id, 83); } else { s.walkA = v < pace(plain[0]) * .82f ? one(slow, 81) : one(plain, 81); int b = fast[0]; for (int c : fast) if (pace(c) < v * 1.35f) b = c; if (v < pace(s.walkA)) { s.walkB = one(plain, 82); s.mixW = .6f * cast::unit(id, 83); } else { s.walkB = b; s.mixW = std::clamp((v - pace(s.walkA)) / std::max(.05f, pace(b) - pace(s.walkA)), 0.f, 1.f); } } }
    if (!s.child && !s.runs && w.edgeId >= 0) s.carry = cast::carries(id, folk.carry, P.male > .5f, w.dog || (L != leads.end() && L->second.family));
    s.x = w.at.x; s.z = w.at.z; s.yaw = s.face = (float)w.heading; s.v = (float)w.speed; s.simV = s.v; s.last = w.at;
  }
  void shove(Stroller& s, bool hit, double speed, int side, double fx, double fz) {
    if (s.react == 1 || (s.react == 2 && !hit)) return; s.react = hit ? 1 : 2; s.reactT = 0; s.fromX = rider.x; s.fromZ = rider.z; const double k = hit ? std::min(2.6, .9 + .3 * speed) : 2.5, a = hit ? .55 : .1; s.pushX = (float)((fz * side * (1 - a) + fx * a) * k); s.pushZ = (float)((-fx * side * (1 - a) + fz * a) * k); (hit ? shoves : dodges)++; if (onShove) onShove({s.id, hit, speed, side, {s.x, s.z}});
  }
  // the head and the back: who is looked at, a phone, a stumble
  void act(Stroller& s, const Walker& w, const cast::Person&, float dt, float m, bool near) {
    using namespace cast; if (!near && !s.react) return; const uint32_t id = (uint32_t)w.id; float ty = 0, tp = 0; auto at = [&](double x, double z) { return std::remainder((float)std::atan2(x - s.x, z - s.z) - s.yaw, 6.2831853f); };
    const int beat = (int)(now / 2.6 + unit(id, 91) * 9); const float b = unit(id, 1000u + (uint32_t)beat); auto G = groups.find(w.leader ? *w.leader : w.id); const Stroller* mate = nullptr; if (G != groups.end() && G->second.size() > 1) { double bd = 2.2; for (Walker* o : G->second) if (o->id != w.id) { auto q = live.find(o->id); if (q == live.end()) continue; const double d = std::hypot(q->second.x - s.x, q->second.z - s.z); if (d < bd) bd = d, mate = &q->second; } }
    if (s.react) { ty = at(rider.x, rider.z); } else if (s.doing == 2 && !s.moving) { tp = .42f; ty = .05f; } else if (mate && b < (s.doing == 3 ? .92f : s.child ? .38f : .55f)) { ty = at(mate->x, mate->z); tp = (mate->size - s.size) * -.6f; }
    else if (rider.on && std::hypot(rider.x - s.x, rider.z - s.z) < 7 && unit(id, 92) < .6f && std::fabs(at(rider.x, rider.z)) < 1.5f) ty = at(rider.x, rider.z); else if (s.doing == 4) ty = b < .5f ? -.9f : .9f; else if (s.child) { ty = b < .72f ? (b - .55f) * 6.f : 0; tp = b > .85f ? .2f : b > .75f ? -.2f : 0; } else { ty = b < .3f ? (b - .15f) * 4 : 0; tp = b > .8f ? .16f : 0; }
    ty = std::clamp(ty, -1.15f, 1.15f); const float e = std::min(1.f, dt * (s.react ? 9 : 3.4f)); s.lookYaw += (ty - s.lookYaw) * e; s.lookPitch += (tp - s.lookPitch) * e; s.phone += std::clamp((s.doing == 2 && !s.moving ? 1.f : 0.f) - s.phone, -1.7f * dt, 1.7f * dt);
    Pose& p = s.pose; const Vec X{1, 0, 0}, Z{0, 0, 1}; auto from = [&](int b0, Q q) { for (int k = b0; k < THIGH_A; k++) p.q[k] = norm(q * p.q[k]); };      // (the back and all that hangs on it)
    from(CHEST, yawQ(s.lookYaw * .16f) * axis(X, s.lean + s.phone * .05f + m * stroll::HILL_LEAN * (s.grade > 0 ? s.grade : s.grade * .35f))); from(SPINE, axis(Z, -std::clamp(s.v * s.w / 9.8f * .8f, -.12f, .12f)));
    if (s.react) { const float t = s.reactT, f = std::exp(-t / .35f) * smooth(0, .12f, t) * (s.react == 1 ? .75f : .4f), px = s.pushX, pz = s.pushZ, n = std::hypot(s.fromX - s.x, s.fromZ - s.z) + .01f, bx = (float)(s.x - s.fromX) / n, bz = (float)(s.z - s.fromZ) / n; (void)px; (void)pz; const float c = std::cos(s.yaw), q = std::sin(s.yaw), lx = bx * c - bz * q, lz = bx * q + bz * c; from(SPINE, axis(norm(Vec{lz, 0, -lx}), f)); }
    const Q ny = yawQ(s.lookYaw * .34f), hy = yawQ(s.lookYaw * .5f); p.q[NECK] = norm(ny * axis(X, s.lookPitch * .4f) * p.q[NECK]); p.q[HEAD] = norm(ny * hy * p.q[HEAD]); if (std::fabs(s.lookPitch) > .01f) { const Vec side = turn(yawQ(s.lookYaw * .84f), X); p.q[HEAD] = norm(axis(side, s.lookPitch * .7f) * p.q[HEAD]); } (void)m;
  }
 public:
  /** where a leg is in its two steps: 0 the foot comes down, RUN_STANCE it leaves the ground */
  static float cycle(float phase, int leg) { const float c = phase - stroll::RUN_AT + (leg ? .5f : 0) + 2; return c - std::floor(c); }
  static float keys(const float (*k)[2], int n, float t) { int i = 0; while (i < n - 2 && t >= k[i + 1][0]) i++; auto at = [&](int j) { return k[j < 0 ? n - 2 : j >= n ? 1 : j][1]; }; auto when = [&](int j) { return j < 0 ? k[n - 2][0] - 1 : j >= n ? k[1][0] + 1 : k[j][0]; }; const float h = when(i + 1) - when(i), u = (t - when(i)) / h, a = (at(i + 1) - at(i - 1)) / (when(i + 1) - when(i - 1)) * h, b = (at(i + 2) - at(i)) / (when(i + 2) - when(i)) * h, u2 = u * u, u3 = u2 * u; return at(i) * (2 * u3 - 3 * u2 + 1) + a * (u3 - 2 * u2 + u) + at(i + 1) * (3 * u2 - 2 * u3) + b * (u3 - u2); }
  /** seconds for two steps at a pace: who is quicker steps a little quicker too, and everybody has his own (own 0 to 1) */
  static float runSecs(float v, float own) { return stroll::RUN_SECS * std::pow(std::clamp(v / stroll::RUN_PACE, .6f, 1.6f), -stroll::RUN_QUICKER) * (1 + stroll::RUN_SECS_OWN * (own - .5f)); }
  /** a runner: back and arms of a recorded jogger (clips run*, in time with the legs), legs for the pace he really has */
  static cast::Pose runner(const cast::Cast& C, const cast::Person& P, int clip, float phase, float v, float own = .5f) {
    const cast::Clip& c = C.clips[(size_t)clip]; const bool rec = c.name.rfind("run", 0) == 0; float u = phase; if (rec) { int at = 0; for (int f = 0; f < c.frames; f++) if (c.foot[(size_t)f * 2] && !c.foot[(size_t)((f + c.frames - 1) % c.frames) * 2]) { at = f; break; } u = phase - stroll::RUN_AT + (float)at / c.frames + 2; u -= std::floor(u); }
    cast::Pose p = C.stand(P, clip, u); running(p, P, phase, v, rec, own); return p;
  }
  /** an easy run: the recorded runner's back and arms on legs made from the joint angles of recreational runners (degrees, thigh ahead of the vertical; knee bent; toes below the heel), because his own were a sprinter's leap */
  static void running(cast::Pose& p, const cast::Person& P, float phase, float v, bool recorded = false, float own = .5f) {
    using namespace cast; static const float THIGH[][2] = {{0, 27}, {.1f, 23}, {.2f, 8}, {.29f, -9}, {.36f, -21}, {.45f, -16}, {.55f, 4}, {.65f, 24}, {.75f, 36}, {.85f, 38}, {.93f, 33}, {1, 27}}, KNEE[][2] = {{0, 14}, {.07f, 28}, {.15f, 37}, {.25f, 31}, {.37f, 17}, {.45f, 42}, {.55f, 78}, {.63f, 92}, {.7f, 88}, {.8f, 58}, {.9f, 24}, {.95f, 14}, {1, 14}}, SOLE[][2] = {{0, -6}, {.06f, 0}, {.18f, 2}, {.27f, 16}, {.37f, 48}, {.48f, 74}, {.6f, 62}, {.72f, 30}, {.85f, 2}, {.94f, -8}, {1, -6}};
    const float R = .01745329f, amp = std::clamp(v / stroll::RUN_PACE, .7f, 1.2f), bend = stroll::RUN_KNEE * (.55f + .45f * amp); const Vec X{1, 0, 0};
    for (int f = 0; f < 2; f++) { const float c = cycle(phase, f), th = keys(THIGH, 12, c) * amp * R, kn = keys(KNEE, 13, c) * bend * R, so = keys(SOLE, 11, c) * (.4f + .6f * amp) * R; const int t = f ? THIGH_B : THIGH_A; p.q[t] = axis(X, -th); p.q[t + 1] = axis(X, kn - th); p.q[t + 2] = axis(X, so); p.q[t + 3] = axis(X, c < stroll::RUN_STANCE ? std::min(so, .06f) : so * .7f); }
    const Placed j = Cast::place(P, p); const float H = P.joint[HIPS].y; p.root.y += H - (stroll::RUN_SINK - stroll::RUN_BOB * std::cos(4 * 3.14159265f * (cycle(phase, 0) - (stroll::RUN_STANCE + .5f) / 2))) * H / .95f - j.p[HIPS].y;
    // the trunk: the recorded one turns and stoops like a sprinter's; an easy runner's shoulders turn against his hips by some 10 degrees a side and he leans a little
    if (!recorded) { const Vec z = turn(p.q[CHEST], {0, 0, 1}), y = turn(p.q[CHEST], {0, 1, 0}); const float yaw = std::atan2(z.x, z.z), lean = std::atan2(y.z, y.y), by = yaw * (1 - stroll::RUN_TWIST), bl = std::max(0.f, lean - stroll::RUN_LEAN * R); auto un = [&](int k, float u) { p.q[k] = norm(axis(X, -bl * u) * yawQ(-by * u) * p.q[k]); }; un(SPINE, .5f); un(CHEST, 1); un(SHOULDER_A, 1); un(SHOULDER_B, 1); un(NECK, .5f); }
    // the arms, set by their angles to the trunk: upper arms close to the ribs, elbows at about a right angle, the hand from beside the hip to the breast, against the leg of its side (tests/arms_test.cpp holds the limits)
    if (recorded) { const Vec y = turn(p.q[CHEST], {0, 1, 0}); const float roll = std::atan2(y.x, y.y); for (const int k : {SPINE, CHEST, NECK, HEAD, SHOULDER_A, UPPERARM_A, FOREARM_A, HAND_A, SHOULDER_B, UPPERARM_B, FOREARM_B, HAND_B}) p.q[k] = norm(axis({0, 0, 1}, roll * (k == SPINE ? .5f : 1)) * p.q[k]); }      // (he ran in curves: upright again)
    const Pose was = p;
    Placed h = Cast::place(P, p); for (int a = 0; a < 2; a++) { const int up = a ? UPPERARM_B : UPPERARM_A; const float out = P.joint[up].x > 0 ? 1.f : -1.f, w = -std::cos(6.2831853f * (cycle(phase, a) - .87f)) * (.5f + .5f * amp) * (1 + stroll::RUN_OWN * (2 * own - 1)), sw = (stroll::RUN_MID + stroll::RUN_SWING * w) * R, bend = (stroll::RUN_ELBOW + stroll::RUN_ELBOW_MORE * w + 60 * stroll::RUN_OWN * (std::fmod(own * 7, 1.f) - .5f)) * R, side = stroll::RUN_OUT * R, in = (stroll::RUN_IN + stroll::RUN_IN_MORE * w) * R;
      const Vec u = turn(p.q[CHEST], {out * std::sin(side), -std::cos(sw) * std::cos(side), std::sin(sw) * std::cos(side)}), f = turn(p.q[CHEST], {-out * std::sin(in), -std::cos(sw + bend) * std::cos(in), std::sin(sw + bend) * std::cos(in)}); const Vec to = h.p[up] + u * len(P.joint[up + 1] - P.joint[up]) + f * len(P.joint[up + 2] - P.joint[up + 1]); Cast::reach(P, p, h, up, to, &u); p.q[up + 2] = p.q[up + 1]; if (recorded) for (int k = up; k < up + 3; k++) p.q[k] = mix(p.q[k], was.q[k], stroll::RUN_CLIP); }      // (100STYLE's jogger went at half our pace and hardly moved his arms: he gives the back and the unevenness, the swing is made for the pace)
  }
  /** arms that stand out from the body (the hurried walks have elbows out to 37 degrees) come in: beyond TUCK_FROM degrees only a part of it is left */
  static void tuck(cast::Pose& p, const cast::Person& P) {
    using namespace cast; for (const int up : {UPPERARM_A, UPPERARM_B}) { const float out = P.joint[up].x > 0 ? 1.f : -1.f; const Vec d = turn(p.q[up], norm(P.joint[up + 1] - P.joint[up])); const float a = std::asin(std::clamp(dot(d, turn(p.q[CHEST], {out, 0, 0})), -1.f, 1.f)), from = stroll::TUCK_FROM * .01745329f; if (a <= from) continue; const Q q = axis(turn(p.q[CHEST], {0, 0, 1}), -out * (a - from) * (1 - stroll::TUCK_KEEP)); for (int k = up; k < up + 3; k++) p.q[k] = norm(q * p.q[k]); }
  }
  static float still(const cast::Clip& c) { return c.name.rfind("plain", 0) == 0 || c.name.rfind("slow", 0) == 0 ? 1.f : 0.f; }
  /** straight, still arms of the plain walks: a little bent, swinging from behind the hip, against the leg of their side */
  static void loose(cast::Pose& p, const cast::Person& P, float much = 1) {
    using namespace cast; const float R = .01745329f; const Vec X = turn(p.q[CHEST], {1, 0, 0}); for (int a = 0; a < 2; a++) { const int up = a ? UPPERARM_B : UPPERARM_A, th = a ? THIGH_B : THIGH_A; const Vec u = turn(p.q[up], norm(P.joint[up + 1] - P.joint[up])), f = turn(p.q[up + 1], norm(P.joint[up + 2] - P.joint[up + 1])), t = turn(p.q[th], norm(P.joint[th + 1] - P.joint[th]));
      const float bent = std::acos(std::clamp(dot(u, f), -1.f, 1.f)) / R, k = much * (1 - smooth(14, 30, bent)); if (k <= .01f) continue; const float w = std::clamp(-(t.z + .02f) / .32f, -1.2f, 1.2f), sw = (stroll::LOOSE_SWING * w - stroll::LOOSE_BACK) * R * k, el = (stroll::LOOSE_ELBOW + stroll::LOOSE_ELBOW_MORE * std::max(0.f, w)) * R * k; const Q q = axis(X, -sw), e = axis(X, -sw - el); p.q[up] = norm(q * p.q[up]); p.q[up + 1] = norm(e * p.q[up + 1]); p.q[up + 2] = norm(e * p.q[up + 2]); }
  }
 private:
  /** round the bollards, posts and tables in the way */
  void goRound(Stroller& s, float dt) {
    if (posts.empty()) return; const float fx = std::sin(s.yaw), fz = std::cos(s.yaw), see = std::max(.7f, s.v * stroll::POST_SEES); const int cx = (int)std::floor(s.x / POST_CELL), cz = (int)std::floor(s.z / POST_CELL);
    for (int i = -1; i < 2; i++) for (int k = -1; k < 2; k++) { const auto it = posts.find(postKey(cx + i, cz + k)); if (it == posts.end()) continue; for (const auto& q : it->second) { const float dx = (float)(q.second.x - s.x), dz = (float)(q.second.z - s.z), al = dx * fx + dz * fz, ac = dx * fz - dz * fx, need = q.second.r + stroll::POST_ROOM; if (al < -.35f || al > see + q.second.r || std::fabs(ac) >= need) continue;
      const float side = std::fabs(ac) < .03f ? (s.id & 1 ? 1.f : -1.f) : ac > 0 ? -1.f : 1.f, t = std::max(.12f, (al - q.second.r) / std::max(.4f, s.v)), go = std::min(stroll::POST_ASIDE * std::max(1.f, s.v / 1.4f), (need - std::fabs(ac)) / t + .15f) * dt; s.x += fz * side * go; s.z += -fx * side * go;
      const float d = std::hypot(dx, dz), hard = q.second.r + .17f; if (d < hard && d > 1e-3f) { s.x -= dx / d * (hard - d) * std::min(1.f, dt * 40); s.z -= dz / d * (hard - d) * std::min(1.f, dt * 40); } } }
  }
  template <class Ground> void legs(Stroller& s, const cast::Person& P, float dt, float m, float k, const Ground& ground) {
    using namespace cast; Pose& p = s.pose; Placed& j = s.joints; const float cy = std::cos(s.yaw), sy = std::sin(s.yaw), S = s.size; auto world = [&](Vec a, double& X, double& Z) { X = s.x + (a.x * cy + a.z * sy) * S; Z = s.z + (-a.x * sy + a.z * cy) * S; }; const bool going = m > .5f; Vec to[2]; int down[2]; float drop = 0; const Clip& A = C.clips[s.mixW > .5f ? s.walkB : s.walkA]; const int fr = std::min(A.frames - 1, (int)(s.phase * A.frames));
    const float rise = (float)((ground(s.x + sy * .5, s.z + cy * .5) - ground(s.x - sy * .5, s.z - cy * .5))), slope = std::clamp(rise, -.4f, .4f), tilt = std::clamp((float)(ground(s.x + cy * .3, s.z - sy * .3) - ground(s.x - cy * .3, s.z + sy * .3)) / .6f, -.4f, .4f);      // metres up per metre ahead, and to its side +x
    for (int f = 0; f < 2; f++) {
      Stroller::Foot& F = s.foot[f]; const int a = f ? FOOT_B : FOOT_A, th = f ? THIGH_B : THIGH_A; Vec an = j.p[a]; const float hz = j.p[th].z; an.z += (an.z - hz) * (k - 1) * m; int on = going ? A.foot[(size_t)fr * 2 + f] : 3; if (s.react && !going) on = 3; if (s.skip > .1f) on = 0; if (s.runs && going) on = cycle(s.phase, f) < stroll::RUN_STANCE ? 2 : 0; if (F.step >= 0) on = 0;
      // heel or ball: the one the foot really stands on in this pose. And a foot the motion's own marks let go too soon stays down while it is still low and has not begun to travel
      const float heelY = (an + turn(p.q[a], {0, P.sole - P.joint[a].y, -.05f})).y, ballY = (an + turn(p.q[a], P.joint[a + 1] - P.joint[a]) + turn(p.q[a + 1], {0, P.sole - P.joint[a + 1].y, .02f})).y; if (!on && going && F.down && !s.runs && s.skip <= .1f && std::min(heelY - (an.z - .05f) * slope, ballY - (an.z + .1f) * slope) - an.x * tilt < stroll::STAY_LOW) on = 2;
      const int which = s.runs && going ? 1 : heelY <= ballY + (F.down && F.which == 0 ? .008f : -.004f) ? 0 : 1;
      // the foot turned by what it has been left behind, then its pivot
      if (on) { if (!F.down) F.ayaw = s.yaw + F.oyaw; F.oyaw = std::remainder(F.ayaw - s.yaw, 6.2831853f); } else if (F.step < 0) F.oyaw *= std::exp(-dt / stroll::SETTLE); auto swing = [&](Vec v) { return turn(yawQ(F.oyaw), v); }; const Vec rel = which ? turn(p.q[a], P.joint[a + 1] - P.joint[a]) + turn(p.q[a + 1], {0, P.sole - P.joint[a + 1].y, .02f}) : turn(p.q[a], {0, P.sole - P.joint[a].y, -.05f}); double wx, wz; world(an + swing(rel), wx, wz);
      if (on) { if (!F.down || F.which != which) { F.ax = wx + F.ox; F.az = wz + F.oz; F.which = which; F.down = true; } F.ox = (float)(F.ax - wx); F.oz = (float)(F.az - wz);
        const float off = std::hypot(F.ox, F.oz); if (going ? off > (s.runs ? stroll::LEASH * 1.6f : stroll::LEASH) || std::fabs(F.oyaw) > .8f : false) F.down = false, on = 0; else if (!going && (s.foot[1 - f].step < 0 || (off > .2f && s.foot[1 - f].step > .55f)) && (off > (s.react ? .07f : stroll::STEP_OFF) || std::fabs(F.oyaw) > stroll::STEP_YAW)) { F.step = 0; F.down = false; F.sx = F.ox; F.sz = F.oz; F.syaw = F.oyaw; on = 0; } }
      else { F.down = false; if (F.step < 0) { const float e = std::exp(-dt / stroll::SETTLE); F.ox *= e; F.oz *= e; } }
      float lift = 0; if (F.step >= 0) { if (going) F.step = -1; else { F.step += dt / (s.react || std::hypot(F.sx, F.sz) > .22f ? .22f : stroll::STEP_S); const float u = smooth(0, 1, F.step); F.ox = F.sx * (1 - u); F.oz = F.sz * (1 - u); F.oyaw = F.syaw * (1 - u); lift = .055f * std::sin(3.14159f * std::min(1.f, F.step)); if (F.step >= 1) F.step = -1; } }
      an.x += (F.ox * cy - F.oz * sy) / S; an.z += (F.ox * sy + F.oz * cy) / S; const Q tq = yawQ(F.oyaw); p.q[a] = norm(tq * p.q[a]); p.q[a + 1] = norm(tq * p.q[a + 1]); if (std::fabs(slope) > .01f || std::fabs(tilt) > .01f) { const Q t = axis({1, 0, 0}, -std::atan(slope)) * axis({0, 0, 1}, std::atan(tilt)); p.q[a] = norm(t * p.q[a]); p.q[a + 1] = norm(t * p.q[a + 1]); if (on) { const Vec was = swing(rel), is = which ? turn(p.q[a], P.joint[a + 1] - P.joint[a]) + turn(p.q[a + 1], {0, P.sole - P.joint[a + 1].y, .02f}) : turn(p.q[a], {0, P.sole - P.joint[a].y, -.05f}); an.x += was.x - is.x; an.z += was.z - is.z; } }      // (tilted about the point it stands on)
      const Vec heel = an + turn(p.q[a], {0, P.sole - P.joint[a].y, -.05f}), ball = an + turn(p.q[a], P.joint[a + 1] - P.joint[a]) + turn(p.q[a + 1], {0, P.sole - P.joint[a + 1].y, .02f}); const float g0 = heel.z * slope + heel.x * tilt, g1 = ball.z * slope + ball.x * tilt, low = std::min(heel.y - g0, ball.y - g1); float clear = 0; if (!on && going && F.step < 0) { double hx, hz2; world(heel, hx, hz2); const float quick = dt > 0 && F.air ? (float)std::hypot(hx - F.hx, hz2 - F.hz) / dt / std::max(.3f, s.v) : 0; F.hx = hx; F.hz = hz2; F.air = true; clear = stroll::CLEAR * smooth(.35f, 1.6f, quick) * std::min(1.f, s.v / .8f); if (s.runs) { const float c = cycle(s.phase, f); clear = std::max(clear, stroll::RUN_LIFT * smooth(0, .03f, 1 - c)); } if (low < clear) an.y += clear - std::max(low, -.25f); } else F.air = false;      // (a foot that swings does not drag along the ground)
      if (on || (low < 0 && !F.air)) an.y -= std::clamp(low, -.25f, .06f); an.y += lift; if (!on) an.y += std::max(0.f, slope * .1f); to[f] = an; down[f] = on;
      const float reachL = (len(P.joint[th + 1] - P.joint[th]) + len(P.joint[th + 2] - P.joint[th + 1])) * .997f; if (on) { const Vec d = an - j.p[th]; const float h2 = reachL * reachL - d.x * d.x - d.z * d.z; if (h2 > 0) drop = std::max(drop, -d.y - std::sqrt(h2)); } }
    if (drop > 0) { drop = std::min(drop, .09f); p.root.y -= drop; for (auto& q : j.p) q.y -= drop; }
    for (int f = 0; f < 2; f++) { const int th = f ? THIGH_B : THIGH_A; Cast::reach(P, p, j, th, to[f]); for (int h = 0; h < 2; h++) { const Vec q = Cast::sole(P, p, j, f, h); double X, Z; world(q, X, Z); s.soleAt[f][h][0] = X; s.soleAt[f][h][1] = q.y * S; s.soleAt[f][h][2] = Z; } s.soleDown[f] = down[f]; }
  }
  void arms(Stroller& s, const cast::Person& P, float dt) {
    using namespace cast; (void)dt; auto hand = [&](int up, Vec to, float u, Vec pole) { if (u <= .01f) return; Pose q = s.pose; Placed j = s.joints; Cast::reach(P, q, j, up, to, &pole); q.q[up + 2] = norm(q.q[up + 1]); for (int k : {up, up + 1, up + 2}) s.pose.q[k] = mix(s.pose.q[k], q.q[k], u); }; const Vec c = s.joints.p[CHEST]; const float h = P.scale; const float side = P.joint[UPPERARM_A].x > 0 ? 1.f : -1.f;
    if (s.phone > 0) hand(UPPERARM_B, c + turn(s.pose.q[CHEST], {-side * .05f, .02f * h, .33f * h}), smooth(0, 1, s.phone), {-side * .5f, -1, -.1f});
    if (s.react) { const float t = s.reactT, up = s.react == 1 ? smooth(0, .15f, t) * (1 - smooth(.6f, 1.f, t)) : smooth(0, .12f, t) * (1 - smooth(.7f, 1.2f, t)), wave = smooth(1.f, 1.3f, t) * (1 - smooth(2.3f, 2.8f, t)); const float k = std::max(up, wave); hand(UPPERARM_A, c + Vec{side * .34f, (.16f + .2f * wave) * h, .36f * h}, k, {side, -1, -.2f}); hand(UPPERARM_B, c + Vec{-side * .36f, .1f * h, .34f * h}, up, {-side, -1, -.2f}); }
    // hand in hand: both hands go to one place between the two
    if (auto M = live.find(s.hand); s.hand && M != live.end() && M->second.seen >= frame - 1) { const Stroller& o = M->second; s.hold = std::min(1.f, s.hold + 1.6f * dt); const float late = o.seen == frame ? 0.f : dt; const double ox = o.x + std::sin(o.yaw) * o.v * late, oz = o.z + std::cos(o.yaw) * o.v * late, cy = std::cos(s.yaw), sy = std::sin(s.yaw);
      const Stroller &kid = s.child ? s : o, &big = s.child ? o : s; const Person &K = C.people[(size_t)kid.person], &G = C.people[(size_t)big.person]; const float arm = (len(G.joint[FOREARM_A] - G.joint[UPPERARM_A]) + len(G.joint[HAND_A] - G.joint[FOREARM_A])) * big.size, up = std::clamp(G.joint[UPPERARM_A].y * big.size - arm * .93f, K.joint[UPPERARM_A].y * kid.size * .70f, K.joint[UPPERARM_A].y * kid.size * 1.12f);
      const double hx = (s.x + ox) / 2 - s.x + sy * .05, hz = (s.z + oz) / 2 - s.z + cy * .05; const Vec at{(float)(hx * cy - hz * sy) / s.size, (float)(up + (kid.y + big.y) / 2 - s.y) / s.size, (float)(hx * sy + hz * cy) / s.size}; const int a = at.x * P.joint[UPPERARM_A].x > 0 ? UPPERARM_A : UPPERARM_B; hand(a, at - norm(Vec{at.x, 0, 0}) * .035f, smooth(0, 1, s.hold), {0, -.2f, -1}); s.joints = Cast::place(P, s.pose); }
    else s.hold = 0;
    if (s.phone > .01f || s.react) s.joints = Cast::place(P, s.pose);
  }
};
}  // namespace geo::sim
