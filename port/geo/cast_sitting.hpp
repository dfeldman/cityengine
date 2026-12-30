#pragma once
// cast_sitting.hpp — people of cast.hpp on a chair at a cafe table or on a bench: hips on the seat, thighs level, feet flat in front, the back at its rest, hands on the table, the lap or the knees.
// The pose is worked out from the seat's own height and depth and the person's own legs; a slow breath, a glance and now and then a gesture keep it alive.
#include "cast.hpp"
#include "tune.hpp"
namespace geo::cast {
TUNE(float, SIT_PAD, .088f); TUNE(float, SIT_BACK_GAP, .150f); TUNE(float, SIT_FRONT_GAP, .30f);      // m on a 1.75 m body: hip joint above the seat; hip joint in front of the backrest; ... behind the front edge where there is no back
TUNE(float, SIT_TILT, .24f); TUNE(float, SIT_RECLINE, .13f); TUNE(float, SIT_FORWARD, .20f);           // rad: the pelvis rolled back; the trunk against the backrest; the trunk over the table
TUNE(float, SIT_KNEES, 1.25f); TUNE(float, SIT_KNEES_CLOSE, .80f);                                     // feet apart, times the hips' own width; for skirts
TUNE(float, SIT_TABLE_SHARE, .72f); TUNE(float, SIT_CROSS_SHARE, .22f); TUNE(float, SIT_FOREARM, .05f); TUNE(float, SIT_RIM, .29f); TUNE(float, SIT_BESIDE, .185f); // who has a hand on the table; who crosses the ankles; the wrist above a table top
TUNE(float, SIT_GESTURE_EVERY, 9.f); TUNE(float, SIT_GLANCE_EVERY, 3.4f);                              // s
/** a place to sit: x, y (the ground), z, facing yaw; seat: its top above the ground; front, back: where the seat ends and the backrest stands, ahead of the middle (back = 0: none); a table's middle and top */
struct Place { double x = 0, y = 0, z = 0, yaw = 0; float seat = .45f, front = .2f, back = 0; bool table = false; double tx = 0, tz = 0; float ty = .735f; bool onGround = false; int who = -1; mutable int hands = -1; };      // onGround: y is to be looked up where it stands; who: the person (seatAll); hands: which of them lie on the table (bits; settled the first time)

/** whose clothes bend well enough to sit in: no long skirts */
inline bool canSit(const Person& P) {
  static const char* STAND[] = {"brown_jacket_coat", "black_business_suit_se", "white_suit_set", "long-sleeved_jacket_pa", "sweatshirt_and_jacket_", "navy_blue_casual_suit_", "outwear-_look-3", "brown_outwear", "khaki_woven_symmetrica"};      // short skirts and shorts that a jacket hides once she sits; loose coats that tear open at the shoulders when the arms come forward
  if (P.is('D') || P.is('B') || P.is('K') || retired(P)) return false; for (const char* n : STAND) if (P.name == n) return false; return true;
}

/** how far P's thighs slope down to flat feet on a seat so high (rad): 0 level */
TUNE(float, SIT_SLOPE_MOST, .42f); TUNE(float, SIT_SLOPE_FLAT, .24f); TUNE(float, SIT_HEEL_UP, .075f);      // steepest anyone may sit; beyond the second the heels come up, by the third (m) at most
inline float slopeOn(const Person& P, float seat) { const float l1 = len(P.joint[SHIN_A] - P.joint[THIGH_A]), rise = seat + SIT_PAD * P.height / 1.75f - (P.joint[FOOT_A].y - P.sole) - len(P.joint[FOOT_A] - P.joint[SHIN_A]); return std::asin(std::clamp(rise / l1, -1.f, 1.f)); }
inline uint32_t seatId(const Place& s) { return (uint32_t)(long)std::floor(s.x * 10) * 73856093u ^ (uint32_t)(long)std::floor(s.z * 10) * 19349663u; }
/** who sits where, for good: somebody whose legs suit the seat, and nobody twice within a few metres */
inline void seatAll(const Cast& C, std::vector<Place>& at) {
  std::vector<int> all; for (size_t k = 0; k < C.people.size(); k++) if (canSit(C.people[k])) all.push_back((int)k); if (all.empty()) return;
  for (size_t i = 0; i < at.size(); i++) { Place& s = at[i]; const size_t from = (size_t)(unit(seatId(s), 1) * all.size() * .9999f); float best = 1e9f; for (size_t n = 0; n < all.size(); n++) { const int k = all[(from + n * 17) % all.size()]; float bad = std::max(0.f, slopeOn(C.people[(size_t)k], s.seat) - SIT_SLOPE_MOST) + std::max(0.f, -slopeOn(C.people[(size_t)k], s.seat) - .12f); for (size_t b = i > 24 ? i - 24 : 0; b < i; b++) if (at[b].who == k && std::hypot(at[b].x - s.x, at[b].z - s.z) < 8) bad += 1; if (bad < best) { best = bad; s.who = k; if (bad <= 0) break; } } }
}

/** P on `s` at time `now` (s): the pose in the seat's own frame (origin on the ground under the seat's middle, +z ahead), at size 1 */
inline Pose sit(const Cast& C, const Person& P, const Place& s, uint32_t id, double now, Placed& j) {
  static const std::string base = "standa"; const int st = std::max(0, C.clip(base)); const float S = P.height / 1.75f; auto wave = [&](double every, uint32_t n) { return (float)std::sin(now * 6.2831853 / every + 6.2831853 * unit(id, n)); }; const Vec X{1, 0, 0};
  Pose p = C.stand(P, st, (float)std::fmod(now / C.clips[(size_t)st].secs + unit(id, 70), 1.)); const bool skirt = P.is('D'); const float side = P.joint[UPPERARM_A].x > 0 ? 1.f : -1.f;
  // the table, seen from the seat
  const float cy = (float)std::cos(s.yaw), sy = (float)std::sin(s.yaw), dx = (float)(s.tx - s.x), dz = (float)(s.tz - s.z); const Vec T{dx * cy - dz * sy, s.ty, dx * sy + dz * cy}; const bool atTable = s.table && unit(id, 71) < SIT_TABLE_SHARE, both = atTable && unit(id, 72) < .35f; const float over = both ? SIT_FORWARD : atTable ? .03f : 0;
  const float lean = (both ? over : (s.back != 0 ? -SIT_RECLINE : .10f) + over) + .012f * wave(17, 73), breath = .010f * wave(4.1 + unit(id, 74), 75);
  // hips
  Vec hip{0, s.seat + SIT_PAD * S, s.back != 0 ? s.back + SIT_BACK_GAP * S + (both ? .04f : 0) : s.front - SIT_FRONT_GAP * S}; p.q[HIPS] = norm(axis(X, -SIT_TILT + .4f * lean) * p.q[HIPS]); const Vec mid = (P.joint[THIGH_A] + P.joint[THIGH_B]) * .5f; p.root = hip - turn(p.q[HIPS], mid - P.joint[HIPS]);
  for (int k = SPINE; k < THIGH_A; k++) p.q[k] = norm(axis(X, k == SPINE ? lean * .7f : k <= CHEST || k >= SHOULDER_A ? lean + breath : lean * .3f) * p.q[k]);
  // glances: at the others at the table, along the street, down
  { const double t = now / SIT_GLANCE_EVERY + unit(id, 76) * 9; const uint32_t b = (uint32_t)(long)std::floor(t); const float u = smooth(0, .28f, (float)(t - std::floor(t))); auto look = [&](uint32_t n) { const float r = unit(id, 2000u + n); Vec o{0, 0, 0}; if (s.table && r < .45f) { o.x = std::clamp((float)std::atan2(T.x, T.z), -.9f, .9f); o.y = r < .16f ? .38f : .06f; } else if (r > .8f) o.y = .30f; else o.x = (unit(id, 3000u + n) - .5f) * 1.7f; return o; }; const Vec a = look(b - 1), c = look(b), g = a + (c - a) * u; const Q n = axis(Vec{0, 1, 0}, g.x * .4f), h = axis(Vec{0, 1, 0}, g.x), d = axis(turn(h, X), g.y); p.q[NECK] = norm(n * p.q[NECK]); p.q[HEAD] = norm(d * h * p.q[HEAD]); }
  j = Cast::place(P, p);
  // legs: the shins stand up from flat feet, the thighs run level to them
  const bool cross = !skirt && unit(id, 77) < SIT_CROSS_SHARE; const float open = skirt ? SIT_KNEES_CLOSE : SIT_KNEES, step = (unit(id, 78) - .5f) * .16f * S;
  for (int f = 0; f < 2; f++) { const int th = f ? THIGH_B : THIGH_A, a = f ? FOOT_B : FOOT_A; const float l1 = len(P.joint[th + 1] - P.joint[th]), l2 = len(P.joint[a] - P.joint[th + 1]), ank = P.joint[a].y - P.sole; const Vec h = j.p[th]; const float lift = cross ? 0 : std::clamp(h.y - (ank + l2) - l1 * SIT_SLOPE_FLAT, 0.f, SIT_HEEL_UP * S), fall = std::clamp(h.y - (ank + lift + l2), -.10f * S, l1 * .8f), out = std::sqrt(l1 * l1 - fall * fall); const float x0 = h.x - hip.x, sgn = x0 >= 0 ? 1.f : -1.f;
    Vec to{hip.x + x0 * open, ank + lift, h.z + out + (f ? step : -step) * (cross ? 0 : 1) + (fall < -.04f * S ? .10f * S : .02f * S)}; if (cross) { to.x = hip.x + sgn * (f ? -.045f : .03f) * S; to.z += (f ? .21f : .12f) * S; } to.x += .006f * wave(23, 79 + (uint32_t)f); const Vec pole{sgn * (skirt ? .02f : .16f), 1, .55f}; Cast::reach(P, p, j, th, to, &pole);
    const Q yaw = yawQ(cross ? -sgn * .12f : sgn * (skirt ? .03f : .14f)); p.q[a] = p.q[a + 1] = yaw; if (lift > 0) p.q[a] = norm(axis(X, std::asin(std::min(.6f, lift / std::max(.05f, len(P.joint[a + 1] - P.joint[a]))))) * p.q[a]); if (cross) { const Q up = axis(X, -.30f); p.q[a] = norm(up * p.q[a]); p.q[a + 1] = norm(up * p.q[a + 1]); } j.p[a + 1] = j.p[a] + turn(p.q[a], P.joint[a + 1] - P.joint[a]); }
  // arms: near the cup, or on the thigh; now and then a hand is raised to say something
  const double gt = now / SIT_GESTURE_EVERY + unit(id, 80) * 5; const float g = (float)(gt - std::floor(gt)), says = unit(id, 4000u + (uint32_t)(long)std::floor(gt)) < .5f ? smooth(0, .12f, g) * (1 - smooth(.26f, .40f, g)) : 0; const int near = T.x * side >= 0 ? 0 : 1; const bool settle = s.hands < 0; if (settle) s.hands = 0;
  for (int f = 0; f < 2; f++) { const int up = f ? UPPERARM_B : UPPERARM_A, th = f ? THIGH_B : THIGH_A; const float sg = f ? -side : side; const Vec sh = j.p[up]; const float reachL = len(P.joint[up + 1] - P.joint[up]) + len(P.joint[up + 2] - P.joint[up + 1]); const Vec knee = j.p[th + 1], thigh = knee - j.p[th];
    Vec to = j.p[th] + thigh * (.60f + .12f * unit(id, 81 + (uint32_t)f)) + Vec{-sg * .035f * S, .088f * S, 0}, pole{sg * .8f, -.5f, -.7f}; bool flat = false;
    if (atTable && (both || f == near)) { const Vec e{T.x, 0, T.z}; const float d = len(e); Vec q = e * (std::max(0.f, d - SIT_RIM) / (d + 1e-4f)) + Vec{sg * SIT_BESIDE, s.ty + SIT_FOREARM * S, 0}; const Vec w = q - sh; if (settle && len(w) < reachL * .95f && q.z > hip.z + .16f * S) s.hands |= 1 << f; if (s.hands >> f & 1) { to = q; flat = true; pole = {sg * .9f, -.6f, -.3f}; } }
    if (says > 0 && f == (near ^ 1)) { const Vec raised = sh + Vec{sg * .10f, -.20f + .03f * (float)std::sin(now * 5.1), .34f} * S; to = to + (raised - to) * says; }
    to = to + Vec{0, breath * .3f, 0}; Cast::reach(P, p, j, up, to, &pole); const Vec down = norm(flat ? Vec{(T.x - to.x) * .16f, -.02f, std::max(.15f, T.z - to.z)} : norm(thigh) + Vec{-sg * .25f, -.10f, 0}); const Vec hand = turn(p.q[up + 1], P.joint[up + 2] - P.joint[up + 1]); p.q[up + 2] = norm(arc(hand, norm(hand) * .35f + down * .65f) * p.q[up + 1]); }
  j = Cast::place(P, p); return p;
}

/** benches, by the name of their model: seat top, where the seat ends, where the backrest is, half the length one may sit along */
struct BenchKind { const char* model; float seat, front, back, half; };
inline const BenchKind* benchKind(const std::string& model) { static const BenchKind K[] = {{"boulevardBench", .470f, .245f, -.165f, .62f}, {"bench", .450f, .25f, -.215f, .62f}, {"stoneBench", .475f, .22f, 0, 1.7f}, {"plankBench", .460f, .24f, 0, .7f}, {"steelBench", .452f, .214f, 0, .65f}}; for (auto& k : K) if (model == k.model) return &k; return nullptr; }
TUNE(double, BENCH_TAKEN, .38); TUNE(double, BENCH_PAIR, .4);      // how many benches have somebody on them; how many of those have two
/** who sits on a bench at x, z */
inline void sitOn(const std::string& model, double x, double z, double heading, std::vector<Place>& out) {
  const BenchKind* k = benchKind(model); if (!k) return; const uint32_t id = (uint32_t)(long)std::floor(x * 8) * 73856093u ^ (uint32_t)(long)std::floor(z * 8) * 19349663u; if (unit(id, 1) >= BENCH_TAKEN) return; const int n = unit(id, 2) < BENCH_PAIR ? 2 : 1; const double c = std::cos(heading), s = std::sin(heading), mid = (unit(id, 3) - .5) * 2 * (k->half - (n > 1 ? .33 : 0));
  for (int i = 0; i < n; i++) { const double a = mid + (n > 1 ? (i ? .33 : -.33) : 0); Place p; p.x = x + a * c; p.z = z - a * s; p.yaw = heading + (n > 1 ? (i ? -.12 : .12) : 0) * (unit(id, 5) < .7f ? 1 : -.3); p.seat = k->seat; p.front = k->front; p.back = k->back; p.onGround = true; out.push_back(p); }
}
}  // namespace geo::cast
