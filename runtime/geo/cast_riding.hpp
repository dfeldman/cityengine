#pragma once
// cast_riding.hpp — people of cast.hpp on or behind a machine: bicycle, kick scooter, motor scooter, motorcycle, wheelchair, skateboard, pram. Each pose is worked out from the machine's own points
// (saddle, pedals, bars, footplate, push rims, handle) and the person's own limbs, as cast_sitting.hpp does for chairs. No drawing: godot/src/cast_riders.cpp draws, and keeps the few numbers that change (Ride).
// Frame: the machine's own, x to the right, y up from the ground, z ahead; metres. Side 0 is the left (bones ..._A), side 1 the right (..._B).
#include "cast.hpp"
#include "cast_sitting.hpp"
#include "tune.hpp"
namespace geo::cast {
TUNE(float, HOLD_ALONG, .078f); TUNE(float, HOLD_UNDER, .030f);      // m on a 1.75 m body: from the wrist to where a bar crosses the palm; how far under the palm its middle lies
TUNE(float, HOLD_CURL, 1.15f); TUNE(float, HOLD_CURL2, 1.25f);       // rad: the fingers round a bar, at the knuckles and in the middle
TUNE(float, HOLD_TWIST, .55f);                                       // how much of the hand's turn the forearm takes
TUNE(float, KNUCKLE, .082f); TUNE(float, KNUCKLE2, .118f);           // m from the wrist on a 1.75 m body: where the fingers begin, and bend again
TUNE(float, REACH_ARM, .93f);                                        // how straight the arms are on the bars
inline float handSize(const Person& P) { return (len(P.joint[FOREARM_A] - P.joint[UPPERARM_A]) + len(P.joint[HAND_A] - P.joint[FOREARM_A])) / .515f; }
/** how a hand lies on the body at rest: D along the palm, N out of the palm, T toward the thumb */
struct HandRest { Vec D, N, T; };
inline HandRest handRest(const Person& P, int side) { const int h = side ? HAND_B : HAND_A; HandRest r; const Vec X = norm(P.joint[h] - P.joint[h - 1]); const Vec T = norm(Vec{0, 0, 1} - X * X.z); const Vec N = cross(T, X) * (side ? -1.f : 1.f); r.D = norm(X * .98f + N * .19f); r.N = norm(N * .98f - X * .19f); r.T = T; return r; }
/** the turn that takes the frame (a, b) to (A, B); b and B are squared to a and A */
inline Q frameQ(Vec a, Vec b, Vec A, Vec B) { a = norm(a); A = norm(A); const Q q = arc(a, A); const Vec u = norm(turn(q, norm(b - a * dot(a, b)))), v = norm(B - A * dot(A, B)); return norm(axis(A, std::atan2(dot(cross(u, v), A), dot(u, v))) * q); }
struct Figure { Pose p; Placed j; float curl[2] = {0, 0}; float miss = 0; };      // curl: how far each hand's fingers are bent, 0..1; miss: how far (m) a hand or foot fell short of where it belongs
inline Vec wristFor(const Person& P, int side, const Q& hand, Vec grip) { const float k = handSize(P); const HandRest r = handRest(P, side); return grip - turn(hand, r.D * (HOLD_ALONG * k) + r.N * (HOLD_UNDER * k)); }
/** an arm to a wrist, the hand turned as asked, the forearm sharing the turn */
inline void armTo(const Person& P, Figure& f, int side, Vec wrist, const Q& hand, Vec pole) {
  const int up = side ? UPPERARM_B : UPPERARM_A; Cast::reach(P, f.p, f.j, up, wrist, &pole); f.miss = std::max(f.miss, len(f.j.p[up + 2] - wrist)); const Vec d = norm(f.j.p[up + 2] - f.j.p[up + 1]); const HandRest r = handRest(P, side); auto flat = [&](Vec v) { return norm(v - d * dot(d, v)); };
  const Vec a = flat(turn(f.p.q[up + 1], r.T)), b = flat(turn(hand, r.T)); const float w = std::atan2(dot(cross(a, b), d), dot(a, b)); f.p.q[up + 1] = norm(axis(d, w * HOLD_TWIST) * f.p.q[up + 1]); f.p.q[up] = norm(axis(norm(f.j.p[up + 1] - f.j.p[up]), w * HOLD_TWIST * .3f) * f.p.q[up]); f.p.q[up + 2] = hand;
}
/** a hand round a bar at `grip` (its middle line), fingers going `over`, the palm turned to `down` */
inline void hold(const Person& P, Figure& f, int side, Vec grip, Vec over, Vec down, Vec pole, const Person* own = nullptr) { const HandRest r = handRest(P, side); const Q q = frameQ(r.D, r.N, over, down); armTo(P, f, side, wristFor(own ? *own : P, side, q, grip), q, pole); f.curl[side] = 1; }      // (own: whose hand it is, where P has been given longer arms: a hand is sized by the arm, handSize)
inline Vec ballOf(const Person& P, int side) { const int a = side ? FOOT_B : FOOT_A; return {P.joint[a + 1].x - P.joint[a].x, P.sole - P.joint[a].y, P.joint[a + 1].z - P.joint[a].z}; }
/** a leg to an ankle, the foot turned as asked */
inline void legTo(const Person& P, Figure& f, int side, Vec ankle, const Q& foot, Vec pole) { const int th = side ? THIGH_B : THIGH_A; Cast::reach(P, f.p, f.j, th, ankle, &pole); f.miss = std::max(f.miss, len(f.j.p[th + 2] - ankle)); f.p.q[th + 2] = f.p.q[th + 3] = foot; }
inline float ankleUp(const Person& P) { return P.joint[FOOT_A].y - P.sole; }
inline float legLong(const Person& P) { return len(P.joint[SHIN_A] - P.joint[THIGH_A]) + len(P.joint[FOOT_A] - P.joint[SHIN_A]); }

/** the trunk over a seat: hip = the middle of the hip joints; the pelvis and the chest pitched forward; the head keeps looking ahead */
struct Trunk { Vec hip; float pelvis = 0, chest = 0, roll = 0, twist = 0, look = 0, nod = 0; };
inline Figure trunk(const Cast& C, const Person& P, const Trunk& t, uint32_t id, double now) {
  static const std::string base = "standa"; const int st = std::max(0, C.clip(base)); const Vec X{1, 0, 0}; Figure f; f.p = C.stand(P, st, (float)std::fmod(now / C.clips[(size_t)st].secs + unit(id, 70), 1.));
  auto put = [&](int k, float pitch, float r, float y) { f.p.q[k] = norm(yawQ(y) * axis({0, 0, 1}, r) * axis(X, pitch) * f.p.q[k]); }; put(HIPS, t.pelvis, t.roll, t.twist * .3f); put(SPINE, t.pelvis + (t.chest - t.pelvis) * .55f, t.roll * .5f, t.twist * .6f); for (int k = CHEST; k < THIGH_A; k++) if (k != NECK && k != HEAD) put(k, t.chest, 0, t.twist);
  put(NECK, t.chest * .55f + t.nod * .4f, 0, t.look * .45f); f.p.q[HEAD] = norm(yawQ(t.look) * axis(X, t.chest * .06f + t.nod) * f.p.q[HEAD]); f.p.root = t.hip - turn(f.p.q[HIPS], (P.joint[THIGH_A] + P.joint[THIGH_B]) * .5f - P.joint[HIPS]); f.j = Cast::place(P, f.p); return f;
}
/** how far P leans so that the arms, not quite straight, reach both grips (rad) */
inline float leanFor(const Cast& C, const Person& P, Vec hip, Vec grip, float pelvisShare, float least, float most) {
  const float L = (len(P.joint[FOREARM_B] - P.joint[UPPERARM_B]) + len(P.joint[HAND_B] - P.joint[FOREARM_B])) * REACH_ARM; float lo = least, hi = most; const Vec wrist = grip + Vec{0, .05f, -.06f} * handSize(P);
  for (int i = 0; i < 9; i++) { const float a = (lo + hi) * .5f; Trunk t; t.hip = hip; t.pelvis = a * pelvisShare; t.chest = a; const Figure f = trunk(C, P, t, 0, 0); (len(wrist - f.j.p[UPPERARM_B]) > L ? lo : hi) = a; } return hi;
}

// ---- who rides ---------------------------------------------------------------------------------------------------------------------------
inline bool longCoat(const Person& P) { return P.name == "winter coat" || P.name == "grandmother in a coat"; }
inline bool flared(const Person& P) { return P.name == "wide-leg trousers" || P.name == "navy_blue_casual_suit_"; }      // trousers that would hang into the wheels
inline bool looseCuffs(const Person& P) { return P.name == "sweatshirt_and_jacket_" || P.name == "long-sleeved_jacket_pa"; }      // a cuff that stays behind when the arms come forward
inline bool canRide(const Person& P) { return canSit(P) && !longCoat(P) && !flared(P) && !looseCuffs(P) && P.age < .85f && legLong(P) > .742f && legLong(P) < .965f; }
inline bool canDrive(const Person& P) { return canSit(P) && !longCoat(P) && !flared(P) && !looseCuffs(P) && P.age < .85f && legLong(P) > .815f && legLong(P) < .945f && !P.is('F'); }      // a motorcycle's seat is one height for all
inline bool canPush(const Person& P) { return canSit(P) && !longCoat(P) && !looseCuffs(P) && legLong(P) > .76f && legLong(P) < .95f && handSize(P) > .95f; }      // arms long enough for the rims of a wheelchair

// ---- bicycle -----------------------------------------------------------------------------------------------------------------------------
/** a town bicycle for somebody with 0.87 m legs; others get it larger or smaller (bikeSize) */
struct Bicycle { Vec bb{0, .29f, 0}, saddle{0, .905f, -.235f}, grip{.262f, 1.035f, .315f}, head{0, .99f, .20f}, steerAxis{0, .951f, -.309f}; float crank = .17f, pedalX = .128f, wheel = .34f, rear = -.41f, front = .60f, pedalTop = .012f; };
inline const Vec CITY_HEAD{0, .908f, .347f}, CITY_AXIS{0, .9407f, -.3393f};      // where the player's own bicycle steers (geo/city_bike.hpp)
inline const Bicycle& bicycle() { static const Bicycle b; return b; }
inline float bikeSize(const Person& P) { return std::clamp(legLong(P) / .87f, .82f, 1.10f); }
/** sleeves close to the arm: loose ones hang like wings from raised arms */
inline bool closeSleeves(const Person& P) { for (const char* n : {"black_simple", "black_jacket_coat", "a_deep_grey-green", "black_loose", "cowboy", "khaki_woven", "distressed denim", "knitted hat", "t-shirt and jeans", "fisherman", "big man", "jacket and jeans"}) if (P.name.rfind(n, 0) == 0) return true; return false; }
inline bool hooded(const Person& P) { return P.name == "knitted hoodie" || P.name.rfind("color_block", 0) == 0 || P.name.rfind("green_and_white", 0) == 0; }      // no helmet over a hood
/** what changes about somebody riding, kept by whoever draws */
struct Ride { float crank = 0, down = 0, up = 0, signal = 0, steer = 0, roll = 0, look = 0, nod = 0, effort = .3f, lean = -1; bool arms = false, city = false, aimed = false; Vec eye, view[3]; float hole[2] = {0, 0}; };      // down: a foot on the ground (0..1); up: standing on the pedals; signal: an arm out, + right; city: on the player's own bicycle; roll: + leans left; lean: the trunk (settled once: leanFor)
TUNE(float, RIDE_PAD, .084f); TUNE(float, RIDE_ROCK, .022f); TUNE(float, RIDE_UP, .135f); TUNE(float, RIDE_UP_FWD, .20f);      // hip joints above the saddle; the pelvis' rocking; how far he rises on the pedals, and forward
TUNE(float, FPV_DROP, .62f); TUNE(float, FPV_FWD, .28f); TUNE(float, FPV_BARS, .65f);      // m: first person: the shoulders lower and further ahead, the bars further ahead (crowd_port.cpp moves the bike by as much)
TUNE(float, FPV_ARM, 1.75f);      // first person: the upper arms this much longer, so that they reach those bars from below the picture
/** how far down the upper arm (0 the shoulder, 1 the elbow) the arm as first person draws it has holes: many a sleeve ends at a seam below the shoulder, and the rest goes with the trunk, which is not drawn */
inline float armHole(const Person& P, const Mesh& m, int side) {
  constexpr int ROWS = 24, ROUND = 12; bool on[ROWS][ROUND] = {}; const int up = side ? UPPERARM_B : UPPERARM_A; const Vec a = P.joint[up], D = P.joint[up + 1] - a; const float l = len(D); const Vec d = D * (1 / l), u = norm(cross(d, Vec{0, 0, 1})), w = cross(d, u);
  auto share = [&](const Vertex& v) { const float k[3] = {v.w[0] / 255.f, v.w[1] / 255.f, std::max(0.f, 1 - (v.w[0] + v.w[1]) / 255.f)}; float s = 0; for (int e = 0; e < 3; e++) if ((v.bone[e] >= up && v.bone[e] <= up + 2) || v.bone[e] >= BONES) s += k[e]; return s; };
  for (size_t t = 0; t + 2 < m.i.size(); t += 3) { Vec p[3]; bool arm = true; for (int e = 0; e < 3; e++) { const Vertex& v = m.v[m.i[t + e]]; arm = arm && share(v) >= .6f; p[e] = Vec{v.p[0], v.p[1], v.p[2]} - a; } if (!arm) continue; const int N = 2 + (int)(std::max({len(p[1] - p[0]), len(p[2] - p[0]), len(p[2] - p[1])}) / .008f); for (int i = 0; i <= N; i++) for (int k = 0; i + k <= N; k++) { const Vec q = p[0] + (p[1] - p[0]) * ((float)i / N) + (p[2] - p[0]) * ((float)k / N); const int r = (int)std::floor(dot(q, d) / l * ROWS), c = (int)((std::atan2(dot(q, w), dot(q, u)) / 6.2832f + .5f) * ROUND) % ROUND; if (r >= 0 && r < ROWS) on[r][c] = true; } }
  for (int r = ROWS - 1; r >= 0; r--) { int n = 0; for (bool b : on[r]) n += b; if (n < ROUND) return (r + 1.f) / ROWS; } return 0;
}
TUNE(float, HOLE_MOST, .47f);      // the player only wears what is whole from here down
inline float holeOf(const Person& P, int side) { return P.hole[side] >= 0 ? P.hole[side] : armHole(P, P.lod[0], side); }      // (P.hole: measured before the corners go to the card and are forgotten, cast_port.cpp)
inline bool wholeArms(const Person& P) { return holeOf(P, 0) < HOLE_MOST && holeOf(P, 1) < HOLE_MOST; }
/** P with longer upper arms: solve with it, draw P, and stretch the upper arms' matrices (stretchArms) */
TUNE(float, AIM_DOWN, 1.2f); TUNE(float, AIM_FWD, .3f); TUNE(float, AIM_PITCH, .45f); TUNE(float, AIM_LONG, 12.f); TUNE(float, AIM_REACH, .985f);      // first person, where the camera is known (Ride::aimed): the shoulders keep to the camera, m below its axis and ahead of the eye (whatever the bike does, the cut ends of the arms are never in the picture); how far it looks down as a rule; the most an upper arm is lengthened; how straight
inline Person longArms(const Person& P, float ka = FPV_ARM, float kb = FPV_ARM) { Person L; L.name = P.name; L.height = P.height; L.joint = P.joint; L.sole = P.sole; L.tags = P.tags; L.scale = P.scale; L.fit = P.fit; L.low = P.low; L.age = P.age; L.male = P.male; for (int up : {(int)UPPERARM_A, (int)UPPERARM_B}) { const Vec d = (P.joint[up + 1] - P.joint[up]) * ((up == UPPERARM_A ? ka : kb) - 1); L.joint[up + 1] = L.joint[up + 1] + d; L.joint[up + 2] = L.joint[up + 2] + d; } return L; }
inline void stretchArms(const Person& P, const Placed& j, float* o) { for (int up : {(int)UPPERARM_A, (int)UPPERARM_B}) { float* m = o + up * 12; const Vec bone = P.joint[up + 1] - P.joint[up], a = norm(bone);  const float grow = len(j.p[up + 1] - j.p[up]) / len(bone) - 1; const Vec c = P.joint[up], t = j.p[up]; const float T[3] = {t.x, t.y, t.z}; for (int r = 0; r < 3; r++, m += 4) { const float k = (m[0] * a.x + m[1] * a.y + m[2] * a.z) * grow; m[0] += k * a.x; m[1] += k * a.y; m[2] += k * a.z; m[3] = T[r] - (m[0] * c.x + m[1] * c.y + m[2] * c.z); } } }
inline Figure cycle(const Cast& C, const Person& P, Ride& r, uint32_t id, double now) {
  const Bicycle& B = bicycle(); const float k = bikeSize(P), S = P.height / 1.75f, cr = r.crank, dn = smooth(0, 1, r.down), up = smooth(0, 1, r.up) * (1 - dn); const Vec X{1, 0, 0}, sad = B.saddle * k; const float L = legLong(P), an = ankleUp(P);
  auto bar = [&](int s) { const Vec g = Vec{(s ? 1.f : -1.f) * B.grip.x, B.grip.y, B.grip.z} * k, h = (r.city ? CITY_HEAD : B.head) * k; return h + turn(axis(norm(r.city ? CITY_AXIS : B.steerAxis), r.steer), g - h); };
  Trunk t; const float gx = -.21f * S, gy = -gx * std::sin(r.roll), foot = .985f * L; const Vec seat = sad + Vec{0, RIDE_PAD * S, .015f}, astride{-.03f * S, gy + an + std::sqrt(std::max(.1f, foot * foot - .1f * .1f)) - .01f, sad.z + .245f * k}, high = seat + Vec{0, RIDE_UP * k, RIDE_UP_FWD * k};
  if (r.lean < 0) r.lean = leanFor(C, P, seat, bar(1), .45f, .10f, 1.0f); const float rock = RIDE_ROCK * (.6f + r.effort) * (1 + 1.6f * up) * (1 - dn), breath = .009f * (float)std::sin(now * (1.7 + r.effort) + unit(id, 75) * 6.28f);
  t.hip = seat + (high - seat) * up + (astride - seat) * dn; t.hip.y += .004f * std::cos(2 * cr) * (1 - dn); t.hip.x += .028f * up * std::sin(cr); t.pelvis = r.lean * (.45f + .15f * up) * (1 - .6f * dn); t.chest = std::max(.05f, r.lean * (1 - .45f * dn) + .10f * up + .03f * r.effort) + breath; t.roll = -rock * std::sin(cr); t.twist = -.02f * std::sin(cr) * (1 - dn); t.look = r.look; t.nod = r.nod + .02f;
  Figure f = trunk(C, P, t, id, now);
  for (int s = 0; s < 2; s++) {
    const float a = cr + (s ? 0 : 3.14159265f), pitch = .16f - .16f * std::cos(a) + .10f * std::sin(a), sg = s ? 1.f : -1.f; const Q q = yawQ(sg * .05f) * axis(X, pitch); const Vec pedal = B.bb * k + Vec{sg * B.pedalX, B.crank * std::cos(a), B.crank * std::sin(a)} * k + turn(axis(X, pitch), {0, B.pedalTop * k, 0}); Vec ank = pedal - turn(q, ballOf(P, s)); Q qf = q; Vec pole{sg * .12f, .35f, 1};
    if (!s && dn > 0) { const Vec g{gx, gy + an, astride.z + .02f}; const Q flat = axis({0, 0, 1}, -r.roll) * yawQ(-.22f); ank = ank + (g - ank) * dn + Vec{-.10f * S * std::sin(3.14159f * dn), .03f * std::sin(3.14159f * dn), 0}; qf = mix(q, flat, dn); }
    legTo(P, f, s, ank, qf, pole);
  }
  for (int s = 0; s < 2; s++) {
    const float sg = s ? 1.f : -1.f, out = smooth(0, 1, std::clamp(r.signal * sg, 0.f, 1.f)); const Vec sh = f.j.p[s ? UPPERARM_B : UPPERARM_A], g = bar(s), d = norm(g - sh); const Vec over = norm(Vec{-sg * .10f, -.18f, .9f} + Vec{0, d.y * .45f, d.z * .3f}), down{0, -1, -.35f}; const HandRest h = handRest(P, s); Q q = frameQ(h.D, h.N, over, down); Vec w = wristFor(P, s, q, g), pole{sg * .55f, -1, -.35f}; f.curl[s] = 1;
    if (out > 0) { const float al = len(P.joint[FOREARM_B] - P.joint[UPPERARM_B]) + len(P.joint[HAND_B] - P.joint[FOREARM_B]); const Vec w2 = sh + Vec{sg * .97f, -.02f, .14f} * al; w = w + (w2 - w) * out; q = mix(q, frameQ(h.D, h.N, {sg, -.03f, .10f}, {0, -.55f, .85f}), out); pole = {sg * .3f, -1, -.3f}; f.curl[s] = 1 - .9f * out; }
    armTo(P, f, s, w, q, pole);
  }
  if (r.arms && r.aimed) {      // first person: the trunk hangs on the camera (leaning, wobbling, falling with it, not with the bicycle), the hands stay on the bars; each upper arm as long as that takes
    const Vec &U = r.view[1], &F = r.view[2]; const float c = std::cos(AIM_PITCH), n = std::sin(AIM_PITCH); const Q turnTo = frameQ({0, 0, 1}, {0, 1, 0}, F * c + U * n, U * c - F * n); f.p.root = turn(turnTo, f.p.root); for (auto& q : f.p.q) q = norm(turnTo * q); f.j = Cast::place(P, f.p);
    f.p.root = f.p.root + r.eye - U * AIM_DOWN + F * AIM_FWD - (f.j.p[UPPERARM_A] + f.j.p[UPPERARM_B]) * .5f; f.j = Cast::place(P, f.p); float k[2]; Vec g[2], from[2]; const float l1 = len(P.joint[FOREARM_B] - P.joint[UPPERARM_B]), l2 = len(P.joint[HAND_B] - P.joint[FOREARM_B]);
    for (int s = 0; s < 2; s++) { g[s] = bar(s) + Vec{0, 0, FPV_BARS}; const Vec S = f.j.p[s ? UPPERARM_B : UPPERARM_A], elbow = g[s] + norm(S - g[s]) * l2; const float h = std::min(r.hole[s], .75f); from[s] = (S - elbow * h) * (1 / (1 - h)); /* (what is whole of the arm begins at S) */ k[s] = std::clamp((len(g[s] - from[s]) / AIM_REACH + .04f - l2) / l1, 1.f, AIM_LONG); } const Person L = longArms(P, k[0], k[1]); f.j = Cast::place(L, f.p); for (int s = 0; s < 2; s++) { const int up = s ? UPPERARM_B : UPPERARM_A; const Vec by = from[s] - f.j.p[up]; for (int e = 0; e < 3; e++) f.j.p[up + e] = f.j.p[up + e] + by; }
    for (int s = 0; s < 2; s++) { const float sg = s ? 1.f : -1.f; hold(L, f, s, g[s], {-sg * .10f, -.05f, .95f}, {0, -1, -.25f}, {sg, -.8f, 0}, &P); } return f; }
  if (r.arms) {      // first person: only the arms are drawn, on bars held further out, from shoulders below the picture
    const float al = (len(P.joint[FOREARM_B] - P.joint[UPPERARM_B]) + len(P.joint[HAND_B] - P.joint[FOREARM_B])) * REACH_ARM; float fwd = FPV_FWD;
    for (int s = 0; s < 2; s++) { const Vec d = bar(s) + Vec{0, 0, FPV_BARS - .07f} - (f.j.p[s ? UPPERARM_B : UPPERARM_A] + Vec{0, -FPV_DROP, 0}); fwd = std::max(fwd, d.z - std::sqrt(std::max(.02f, al * al - d.x * d.x - d.y * d.y))); }      // as far ahead as the arms need
    f.p.root = f.p.root + Vec{0, -FPV_DROP, fwd}; f.j = Cast::place(P, f.p); for (int s = 0; s < 2; s++) { const float sg = s ? 1.f : -1.f; const Vec g = bar(s) + Vec{0, 0, FPV_BARS}; hold(P, f, s, g, {-sg * .10f, -.05f, .95f}, {0, -1, -.25f}, {sg, -.8f, 0}); } }
  f.j = Cast::place(P, f.p); return f;
}

// ---- kick scooter, motor scooter, motorcycle, cruiser -------------------------------------------------------------------------------------
/** where a machine of two_wheelers.hpp is touched. kind: 0 kick scooter, 1 motor scooter, 2 motorcycle, 3 cruiser */
struct Saddle { int kind = 1; float seat = .8f, seatZ = -.25f; Vec grip, foot; };      // foot: the right foot's ball stands on it
inline Figure drive(const Cast& C, const Person& P, const Saddle& m, Ride& r, uint32_t id, double now) {
  const float S = P.height / 1.75f, L = legLong(P), an = ankleUp(P), dn = smooth(0, 1, r.down), breath = .008f * (float)std::sin(now * 1.6 + unit(id, 75) * 6.28f); Trunk t; t.look = r.look; t.nod = r.nod; const bool kick = m.kind == 0; const Vec g = m.grip;
  auto hands = [&](Figure& f) { for (int s = 0; s < 2; s++) { const float sg = s ? 1.f : -1.f; hold(P, f, s, {sg * g.x, g.y, g.z}, {-sg * .12f, -.22f, .95f}, {0, -1, -.3f}, {sg * .7f, -1, -.2f}); } };
  if (kick) {      // one foot before the other on the deck; the other is set beside it when it stops
    const float deck = m.foot.y; t.hip = {0, deck + an + L * .972f, g.z - .53f * S}; t.hip.y += (an + .965f * L - .01f - t.hip.y) * dn; t.hip.x += .06f * dn; t.pelvis = .04f; if (r.lean < 0) r.lean = leanFor(C, P, t.hip, {g.x, g.y, g.z}, .3f, .03f, .5f); t.chest = r.lean + breath; t.twist = .10f; Figure f = trunk(C, P, t, id, now); const float bump = .006f * (float)std::sin(now * 7 + id);
    const float zf = g.z - .30f; for (int s = 0; s < 2; s++) { Q q = yawQ(s ? .42f : .06f); Vec ball = s ? Vec{.02f, deck, zf - .24f} : Vec{-.012f, deck, zf}, ank = ball - turn(q, ballOf(P, s)); if (s && dn > 0) { const Vec to{.21f, an, zf - .25f}; ank = ank + (to - ank) * dn + Vec{.05f, .06f, 0} * std::sin(3.14159f * dn); } (void)bump; legTo(P, f, s, ank, q, {s ? .35f : -.05f, .1f, 1}); }
    hands(f); f.j = Cast::place(P, f.p); return f; }
  t.hip = {0, m.seat + RIDE_PAD * S, m.seatZ - (m.kind == 3 ? .06f : 0)}; t.pelvis = m.kind == 2 ? .12f : -.10f; if (r.lean < 0) r.lean = leanFor(C, P, t.hip, {g.x, g.y, g.z}, .3f, m.kind == 2 ? .16f : .04f, .9f); t.chest = r.lean + breath; t.pelvis += r.lean * .25f; Figure f = trunk(C, P, t, id, now);
  for (int s = 0; s < 2; s++) { const float sg = s ? 1.f : -1.f; const Q q = yawQ(sg * (m.kind == 2 ? .10f : .16f)) * axis({1, 0, 0}, m.kind == 2 ? .22f : m.kind == 3 ? -.12f : 0); Vec ank = Vec{sg * m.foot.x, m.foot.y, m.foot.z} - turn(q, ballOf(P, s)); Q qf = q; Vec pole{sg * (m.kind == 2 ? .22f : .35f), 1, .5f};
    if (!s && dn > 0) { const float gx = -.27f * S; const Vec to{gx, -gx * std::sin(r.roll) + an, m.seatZ + .20f}; ank = ank + (to - ank) * dn + Vec{-.10f, .05f, 0} * std::sin(3.14159f * dn); qf = mix(q, axis({0, 0, 1}, -r.roll) * yawQ(-.15f), dn); pole = {-.35f - .15f * dn, 1 - dn * .5f, .5f + dn * .5f}; } legTo(P, f, s, ank, qf, pole); }
  hands(f); f.j = Cast::place(P, f.p); return f;
}

// ---- wheelchair --------------------------------------------------------------------------------------------------------------------------
/** the kit's wheelchair with the seat's middle over the origin (avatarkit/props.hpp CH_*) */
struct Chair { float seat = .50f, back = -.215f, plateY = .0985f, plateZ = .43f, wheel = .30f, rim = .26f, rimX = .32f, axleZ = -.06f; };
TUNE(float, PUSH_FROM, .05f); TUNE(float, PUSH_TO, .85f); TUNE(float, PUSH_EVERY, .92f);      // rad on the rim from the top, ahead +: where the hands take it and let go; metres rolled from one push to the next
/** rolled: metres since it was first seen; the hands go with the rim while they push and come back while it rolls on */
inline Figure wheelchair(const Cast& C, const Person& P, const Ride& r, double rolled, uint32_t id, double now) {
  const Chair ch; const float S = P.height / 1.75f, breath = .009f * (float)std::sin(now * 1.7 + unit(id, 75) * 6.28f), u = (float)(rolled / PUSH_EVERY - std::floor(rolled / PUSH_EVERY)), share = (PUSH_TO - PUSH_FROM) * ch.wheel / PUSH_EVERY; const bool on = u < share; const float w = on ? 0 : (u - share) / (1 - share), th = on ? PUSH_FROM + u * PUSH_EVERY / ch.wheel : PUSH_TO + (PUSH_FROM - PUSH_TO) * smooth(0, 1, w);
  // (coming back the hands start and end at the rim's own pace: they slow down and pick up smoothly)
  const float work = on ? smooth(0, share, u) : 1 - smooth(0, .8f, w); Trunk t; t.hip = {0, ch.seat + SIT_PAD * S, ch.back + SIT_BACK_GAP * S}; const float R0 = ch.rim + .015f; float need = 0; for (float a : {PUSH_FROM, PUSH_TO}) need = std::max(need, leanFor(C, P, t.hip, {ch.rimX, ch.wheel + R0 * std::cos(a), ch.axleZ + R0 * std::sin(a)}, .25f, .06f, .5f)); t.pelvis = need * .25f; t.chest = need + .05f * work + breath; t.look = r.look; t.nod = r.nod; Figure f = trunk(C, P, t, id, now);
  for (int s = 0; s < 2; s++) { const float sg = s ? 1.f : -1.f; const Q q = yawQ(sg * .06f); const Vec ank = Vec{sg * .085f, ch.plateY, ch.plateZ + .02f} - turn(q, ballOf(P, s)); legTo(P, f, s, ank, q, {sg * .12f, 1, .6f});
    const float lift = on ? 0 : std::sin(3.14159f * w), R = ch.rim + .015f; const Vec g{sg * (ch.rimX + .055f * lift), ch.wheel + R * std::cos(th) + .03f * lift, ch.axleZ + R * std::sin(th)}; const Vec over = norm(Vec{sg * .12f, -.55f - .5f * std::sin(th), .80f * std::cos(th * .5f)}), in = norm(Vec{-sg * .80f, -std::cos(th) * .6f, -std::sin(th) * .6f}); hold(P, f, s, g, over, in, {sg * .55f, -.1f, -1}); f.curl[s] = .75f - .35f * lift; }
  f.j = Cast::place(P, f.p); return f;
}

// ---- skateboard --------------------------------------------------------------------------------------------------------------------------
TUNE(float, SKATE_TOP, .097f); TUNE(float, SKATE_STANCE, .23f); TUNE(float, SKATE_BEND, .075f);      // m: the deck over the ground; half the feet's distance; how much the knees are bent
/** the body stands across the board: in the figure's own frame the board runs along x, the way it rolls is -x. Draw the figure turned by +90 degrees from the way it rolls */
inline Figure skate(const Cast& C, const Person& P, const Ride& r, uint32_t id, double now) {
  const float S = P.height / 1.75f, an = ankleUp(P), L = legLong(P), sway = (float)std::sin(now * 1.3 + unit(id, 75) * 6.28f), h = std::sqrt(std::max(.2f, L * L * .985f - .12f * .12f)); Trunk t; t.hip = {.02f * sway, SKATE_TOP + an + h - SKATE_BEND * S * (1.1f + .3f * sway), -.035f}; t.pelvis = .10f; t.chest = .20f + .03f * sway; t.twist = -.35f; t.look = -1.15f + r.look * .4f; t.nod = .06f; Figure f = trunk(C, P, t, id, now);
  for (int s = 0; s < 2; s++) { const float sg = s ? 1.f : -1.f; const Q q = yawQ(s ? .12f : -.42f); const Vec b = turn(q, ballOf(P, s)), ank{sg * SKATE_STANCE, SKATE_TOP + an, -b.z * .5f - .01f}; legTo(P, f, s, ank, q, {sg * .55f, .1f, 1}); const Vec sh = f.j.p[s ? UPPERARM_B : UPPERARM_A]; const HandRest hr = handRest(P, s); const Vec to = sh + Vec{sg * .34f, -.24f + .03f * sway * sg, .15f} * handSize(P); armTo(P, f, s, to, frameQ(hr.D, hr.N, {sg * .8f, -.45f, .35f}, {0, -1, .1f}), {sg * .5f, -1, -.5f}); f.curl[s] = .25f; }
  f.j = Cast::place(P, f.p); return f;
}

// ---- pram ------------------------------------------------------------------------------------------------------------------------------
TUNE(float, PRAM_Y, .97f); TUNE(float, PRAM_Z, .40f); TUNE(float, PRAM_X, .17f);      // the handle over the ground and ahead of the body's middle; half the hands' distance
/** somebody walking gets both hands on a pram's handle; size: how large he is drawn */
inline void pushPram(const Person& P, Pose& p, Placed& j, float size, float curl[2]) {
  Figure f; f.p = p; f.j = j; const Q back = axis({1, 0, 0}, .07f); for (int k = SPINE; k < THIGH_A; k++) if (k != HEAD) f.p.q[k] = norm(back * f.p.q[k]); f.j = Cast::place(P, f.p);
  for (int s = 0; s < 2; s++) { const float sg = s ? 1.f : -1.f; hold(P, f, s, Vec{sg * PRAM_X, PRAM_Y, PRAM_Z} * (1 / size), {-sg * .06f, -.10f, .97f}, {0, -1, -.15f}, {sg * .6f, -1, -.5f}); curl[s] = f.curl[s]; } p = f.p; j = Cast::place(P, f.p);
}

// ---- the fingers -----------------------------------------------------------------------------------------------------------------------
constexpr int FINGER_BONES = 4;      // two joints a hand: A at the knuckles, A in the middle, B, B; numbered BONES.. in a mesh made ready by fingers()
/** gives the fingers of a body their own bones (the bake has one for the whole hand). Thumbs stay with the palm */
inline void fingers(const Person& P, Mesh& m) {
  const float k = handSize(P); for (int s = 0; s < 2; s++) { const int h = s ? HAND_B : HAND_A; const HandRest r = handRest(P, s); for (Vertex& v : m.v) { int at = -1; for (int i = 0; i < 3; i++) if (v.bone[i] == h && (i == 0 ? v.w[0] : i == 1 ? v.w[1] : 255 - v.w[0] - v.w[1]) > 200) at = i; if (at < 0) continue; const Vec q = Vec{v.p[0], v.p[1], v.p[2]} - P.joint[h]; const float a = dot(q, r.D), t = dot(q, r.T); if (t > (.034f + std::max(0.f, .1f * k - a) * .6f) * k && a < .118f * k) continue;
    const float u1 = smooth(KNUCKLE * k - .012f * k, KNUCKLE * k + .012f * k, a), u2 = smooth(KNUCKLE2 * k - .010f * k, KNUCKLE2 * k + .010f * k, a); if (u1 <= 0) continue; const int b1 = BONES + s * 2; if (u2 > 0) { v.bone[0] = (uint8_t)(b1 + 1); v.bone[1] = v.bone[2] = (uint8_t)b1; v.w[0] = (uint8_t)std::lround(u2 * 255); v.w[1] = (uint8_t)(255 - v.w[0]); } else { v.bone[0] = (uint8_t)b1; v.bone[1] = v.bone[2] = (uint8_t)h; v.w[0] = (uint8_t)std::lround(u1 * 255); v.w[1] = (uint8_t)(255 - v.w[0]); } } }
}
/** the fingers' matrices, twelve numbers each, as Cast::matrices writes the others */
inline void fingerMatrices(const Person& P, const Pose& p, const Placed& j, const float curl[2], float* o) {
  const float k = handSize(P); for (int s = 0; s < 2; s++) { const int h = s ? HAND_B : HAND_A; const HandRest r = handRest(P, s); const Vec ax = norm(cross(r.D, r.N)); Q q = p.q[h]; Vec c = P.joint[h] , at = j.p[h]; for (int i = 0; i < 2; i++) { const Vec knuckle = P.joint[h] + r.D * ((i ? KNUCKLE2 : KNUCKLE) * k) + r.N * (.004f * k); at = at + turn(q, knuckle - c); c = knuckle; q = norm(q * axis(ax, curl[s] * (i ? HOLD_CURL2 : HOLD_CURL)));
    const float x = q.x, y = q.y, z = q.z, w = q.w, m[9] = {1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), 2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), 2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)}, T[3] = {at.x, at.y, at.z}; for (int a = 0; a < 3; a++, o += 4) { o[0] = m[a * 3]; o[1] = m[a * 3 + 1]; o[2] = m[a * 3 + 2]; o[3] = T[a] - (m[a * 3] * c.x + m[a * 3 + 1] * c.y + m[a * 3 + 2] * c.z); } } }
}
}  // namespace geo::cast
