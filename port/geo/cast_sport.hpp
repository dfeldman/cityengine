#pragma once
// cast_sport.hpp — arms and rackets of the people on the sports courts (geo/sim/players.hpp says who does what and where the ball is): put over the body the strollers' engine
// (geo/sim/strollers.hpp) has standing or running there. PORT-ONLY. Body frame: +z ahead, +x the right hand's side, y up, metres before the body's own size.
#include "cast_riding.hpp"
#include "sim/players.hpp"
namespace geo::cast {
TUNE(float, RACKET_LONG, .50f);      // m from the hand to the middle of the strings
TUNE(float, SWING_BACK, .50f); TUNE(float, SWING_ON, .32f); TUNE(float, SWING_HOME, .85f);      // s: the racket goes back so long before the ball, is through so long after it, is home again
TUNE(float, BALL_R, .12f); TUNE(float, HAND_EASE, .06f);      // m; s: how fast hands go where they are wanted
/** what the hands do, eased from frame to frame: one for each player */
struct Hands { Vec grip{.12f, .98f, .36f}, shaft{-.5f, .55f, .65f}, face{0, .5f, 1}, off{-.25f, .9f, .25f}; float offOn = 0, on = 0, twist = 0; bool born = false; };
struct Racket { bool on = false; Vec at, along, face; };
inline Vec lerpV(Vec a, Vec b, float u) { return a + (b - a) * u; }
inline Figure sport(const Person& P, const Pose& pose, const sim::players::Do& d, Vec ball, float dt, Hands& H, Racket& R) {
  using namespace sim::players; Figure f; f.p = pose; const int right = P.joint[UPPERARM_B].x > P.joint[UPPERARM_A].x ? 1 : 0; const float S = P.scale; R.on = false; if (!d.what) { H.on = 0; H.offOn = 0; f.j = Cast::place(P, f.p); return f; }
  const float e = H.born ? 1 - std::exp(-dt / HAND_EASE) : 1; H.born = true; float twist = 0, offOn = 0; const Vec up{0, 1, 0};
  auto turned = [&](float w) { H.twist += (w - H.twist) * e; auto put = [&](int k, float y) { f.p.q[k] = norm(yawQ(y) * f.p.q[k]); }; put(SPINE, H.twist * .5f); for (int k = CHEST; k < THIGH_A; k++) if (k != NECK && k != HEAD) put(k, H.twist); put(NECK, H.twist * .4f); f.j = Cast::place(P, f.p); };
  if (d.what == RACKET) {
    struct Key { float t; Vec grip, shaft, face; float twist; }; const float m = d.back ? -1.f : 1.f, T = (float)d.tau;
    const Key home{0, {.14f, .98f, .38f}, {-.55f, .55f, .62f}, {.2f, .3f, 1}, 0};
    const float RL = d.small ? .16f : RACKET_LONG;
    Key k[3]; if (d.over) { k[0] = {SWING_BACK, {.36f, 1.62f, -.12f}, {-.1f, .35f, -.9f}, {.3f, 1, .3f}, .7f}; k[1] = {0, ball - Vec{.02f, RL, -.06f}, {.04f, 1, .12f}, {0, -.12f, 1}, 0}; k[2] = {-SWING_ON, {-.22f, .85f, .42f}, {-.35f, -.6f, .3f}, {.4f, -.3f, .8f}, -.55f}; }
    else { const Vec along = norm(Vec{.92f * m, -.04f, .30f}); k[0] = {SWING_BACK, d.back ? Vec{-.30f, .98f, -.02f} : Vec{.52f, 1.02f, -.22f}, norm(Vec{.55f * m, .45f, -.75f}), Vec{.8f, 0, .6f}, d.back ? -.75f : .65f}; k[1] = {0, ball - along * RL, along, Vec{-.30f * m, 0, .95f} * m, d.back ? -.2f : .1f}; k[2] = {-SWING_ON, d.back ? Vec{.42f, 1.36f, .34f} : Vec{-.18f, 1.38f, .36f}, norm(Vec{-.45f * m, .75f, -.35f}), Vec{.3f, .2f, .9f} * m, d.back ? .45f : -.6f}; }
    Key a = home; auto between = [&](const Key& p, const Key& q, float u) { a = {0, lerpV(p.grip, q.grip, u), norm(lerpV(p.shaft, q.shaft, u)), lerpV(p.face, q.face, u), p.twist + (q.twist - p.twist) * u}; };
    if (T > SWING_BACK * 2 || T < -SWING_HOME) a = home; else if (T > SWING_BACK) between(home, k[0], smooth(SWING_BACK * 2, SWING_BACK, T) * 0 + smooth(0, 1, (SWING_BACK * 2 - T) / SWING_BACK)); else if (T > 0) { const float u = 1 - T / SWING_BACK; between(k[0], k[1], u * u * (1.6f - .6f * u)); } else if (T > -SWING_ON) { const float u = -T / SWING_ON; between(k[1], k[2], u * (2 - u)); } else between(k[2], home, smooth(0, 1, (-T - SWING_ON) / (SWING_HOME - SWING_ON)));
    const float q = std::fabs(T) < .12f ? 1.f : e; H.grip = lerpV(H.grip, a.grip, q); H.shaft = norm(lerpV(H.shaft, a.shaft, q)); H.face = norm(lerpV(H.face, a.face, q)); twist = a.twist; turned(twist);
    const Vec along = H.shaft, face = norm(H.face - along * dot(along, H.face)); const float sg = right ? 1.f : 1.f; hold(P, f, right, H.grip * S, cross(along, face) * sg, face, {.35f, -1, -.35f});
    // the other hand: at the racket's throat while waiting, up at the ball for a serve, else out for balance
    Vec off = H.grip + along * .2f - face * .03f; if (d.ballInHand) off = {ball.x, std::max(.80f, ball.y + .08f), ball.z}; else if (d.over && T > .1f) off = {-.12f, 1.75f, .35f}; else if (std::fabs(T) < SWING_BACK) off = {-.42f * m, 1.15f, .30f};
    H.off = lerpV(H.off, off, e); f.j = Cast::place(P, f.p); const Vec wr = H.off * S, pole{-.5f, -1, -.3f}; Cast::reach(P, f.p, f.j, right ? UPPERARM_A : UPPERARM_B, wr, &pole); f.p.q[(right ? HAND_A : HAND_B)] = norm(f.p.q[(right ? FOREARM_A : FOREARM_B)]); f.curl[1 - right] = .35f;
    f.j = Cast::place(P, f.p); R.on = true; const Q hq = f.p.q[right ? HAND_B : HAND_A]; const HandRest r = handRest(P, right); const float K = handSize(P); R.at = f.j.p[right ? HAND_B : HAND_A] + turn(hq, r.D * (HOLD_ALONG * K) + r.N * (HOLD_UNDER * K)); R.along = along; R.face = face; return f; }
  // ---- a ball in the hands: where each palm goes and which way it looks
  struct Palm { Vec at, down, over; bool on; } h[2] = {{{}, {}, {}, false}, {{}, {}, {}, false}}; const float r = (float)d.r; auto palm = [&](int s, Vec at, Vec down, Vec over) { h[s] = {at, norm(down), norm(over), true}; }; const int left = 1 - right; const float T = (float)d.tau;
  switch (d.what) {
    case DRIBBLE: { const float y = std::max(ball.y + r, .74f); palm(right, {ball.x, y, ball.z}, {0, -1, .15f}, {-.1f, -.1f, 1}); palm(left, {-.40f, 1.02f, .30f}, {-.2f, -.6f, .8f}, {.4f, .3f, .9f}); twist = .12f; break; }
    case HOLD: palm(right, ball + Vec{r, 0, 0}, {-1, 0, .1f}, {-.1f, .45f, 1}); palm(left, ball - Vec{r, 0, 0}, {1, 0, .1f}, {.1f, .45f, 1}); break;
    case CATCH: { const Vec to = len(ball - Vec{0, 1.25f, .2f}) < .75f ? ball : Vec{0, (float)d.high, .46f}; palm(right, to + Vec{r, 0, 0}, {-1, 0, .5f}, {-.1f, .8f, .5f}); palm(left, to - Vec{r, 0, 0}, {1, 0, .5f}, {.1f, .8f, .5f}); break; }
    case SHOT: palm(right, {.10f, 2.02f, .34f}, {0, -.2f, 1}, {0, T > -.12f ? 1.f : .2f, T > -.12f ? .1f : 1.f}); palm(left, {-.16f, 1.86f, .28f}, {.8f, 0, .4f}, {0, 1, .1f}); break;
    case THROW: { const float u = smooth(0, .22f, -T); if (d.back) { palm(right, {.12f, 1.32f, .3f + .22f * u}, {.2f, 0, 1}, {0, .4f, 1}); palm(left, {-.12f, 1.32f, .3f + .22f * u}, {-.2f, 0, 1}, {0, .4f, 1}); } else { palm(right, lerpV({.34f, 1.78f, -.05f}, {.02f, 1.35f, .56f}, u), {0, -.3f, 1}, lerpV({0, 1, 0}, {0, .1f, 1}, u)); twist = .5f - 1.0f * u; } break; }
    case LOB: { const float u = T > .5f ? 0 : T > 0 ? -std::sin((.5f - T) * 6.28f) * .6f : smooth(0, .22f, -T); const Vec rest{.27f, .84f, .22f}, back{.27f, .72f, -.30f}, up_{.16f, 1.12f, .52f}; palm(right, u < 0 ? lerpV(rest, back, -u) : lerpV(rest, up_, u), {0, -.9f, .3f}, {0, -.3f, 1}); break; }   // underarm, the back of the hand up: a boule
    case SPIKE: palm(right, {.13f, 2.0f, .22f}, {-.3f, .8f, .5f}, {-.4f, .6f, .3f}); palm(left, {-.13f, 2.0f, .22f}, {.3f, .8f, .5f}, {.4f, .6f, .3f}); break;
    case GUARD: palm(right, {.60f, 1.28f, .32f}, {0, -.2f, 1}, {.8f, .7f, .2f}); palm(left, {-.60f, 1.12f, .32f}, {0, -.2f, 1}, {-.9f, .2f, .3f}); break;
    case REACH: palm(right, {.16f, 2.02f, .20f}, {0, .1f, 1}, {0, 1, .1f}); palm(left, {-.16f, 1.96f, .20f}, {0, .1f, 1}, {0, 1, .1f}); break;
    default: break;
  }
  // a kick: the leg through the ball
  if (d.what == KICK) { const float u = std::clamp(1 - std::fabs(T) / .22f, 0.f, 1.f), back = T > 0 ? smooth(.22f, 0, T) : 1; const int fo = right ? FOOT_B : FOOT_A; f.j = Cast::place(P, f.p); const Vec was = f.j.p[fo], to = T > .08f ? was + Vec{0, .16f, -.32f} : Vec{was.x * .6f, was.y + .10f + .12f * (1 - back), .42f}; const Vec pole{0, .1f, 1}; Cast::reach(P, f.p, f.j, fo - 2, lerpV(was, to, u), &pole); f.j = Cast::place(P, f.p); return f; }
  turned(twist); bool any = false; for (auto& q : h) any = any || q.on; H.on += ((any ? 1.f : 0.f) - H.on) * e; (void)offOn; (void)up;
  if (!H.on) { H.grip = f.j.p[right ? HAND_B : HAND_A] * (1 / S); H.off = f.j.p[right ? HAND_A : HAND_B] * (1 / S); }
  for (int k = 0; k < 2; k++) { const int s = k ? left : right; Vec& g = k ? H.off : H.grip; if (!h[s].on) { g = lerpV(g, f.j.p[s ? HAND_B : HAND_A] * (1 / S), e); continue; } g = lerpV(g, h[s].at, d.what == DRIBBLE && !k ? std::max(e, .6f) : e); hold(P, f, s, g * S, h[s].over, h[s].down, {s == right ? .6f : -.6f, -1, -.25f}); f.curl[s] = .22f; f.j = Cast::place(P, f.p); }
  return f;
}
}  // namespace geo::cast
