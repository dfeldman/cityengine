#pragma once
// cast_follow.hpp — a baked motion of one of the kit's bodies (jugglers, buskers, sunbathers, cable-car passengers: godot/src/crowd_bake.cpp) taken over by a person of cast.hpp: the same turns of the same 21 joints,
// put on his own limbs, and then the hands and feet brought to where the baked ones were, for those that hold or stand on something. Side 0 is the left, as in cast_riding.hpp.
#include "cast_riding.hpp"
namespace geo::cast {
struct Track { int frames = 0; double fps = 1; std::array<Vec, BONES> rest; std::vector<Q> q; std::vector<Vec> at; std::array<Vec, BONES> dir; bool ok() const { return frames > 0; } };      // q, at: per frame, how each joint is turned from rest and where it is; dir: each limb's direction at rest
inline Q quatOf(const float* m) {      // of a row-vector matrix (Babylon's): m[r * 4 + c], a point times it
  const float a = m[0], b = m[4], c = m[8], d = m[1], e = m[5], f = m[9], g = m[2], h = m[6], i = m[10], t = a + e + i; Q q; if (t > 0) { const float s = std::sqrt(t + 1) * 2; q = {(h - f) / s, (c - g) / s, (d - b) / s, s / 4}; } else if (a > e && a > i) { const float s = std::sqrt(1 + a - e - i) * 2; q = {s / 4, (b + d) / s, (c + g) / s, (h - f) / s}; } else if (e > i) { const float s = std::sqrt(1 + e - a - i) * 2; q = {(b + d) / s, s / 4, (f + h) / s, (c - g) / s}; } else { const float s = std::sqrt(1 + i - a - e) * 2; q = {(c + g) / s, (f + h) / s, s / 4, (d - b) / s}; } return norm(q);
}
constexpr int LIMB_TIP[BONES] = {-1, -1, -1, -1, -1, 6, 7, 8, -1, 10, 11, 12, -1, 14, 15, 16, -1, 18, 19, 20, -1};
/** bake: (frames + 1) times 22 matrices of 16; rest: the 21 joints */
inline Track track(const std::vector<float>& bake, const std::array<float, BONES * 3>& rest, double fps) {
  constexpr size_t row = 22 * 16; const int frames = (int)(bake.size() / row) - 1; Track t; if (frames < 1) return t; t.frames = frames; t.fps = fps; for (int k = 0; k < BONES; k++) t.rest[(size_t)k] = {rest[(size_t)k * 3], rest[(size_t)k * 3 + 1], rest[(size_t)k * 3 + 2]};
  for (int k = 0; k < BONES; k++) t.dir[(size_t)k] = LIMB_TIP[k] >= 0 ? norm(t.rest[(size_t)LIMB_TIP[k]] - t.rest[(size_t)k]) : k > HEAD ? t.dir[(size_t)k - 1] : Vec{0, 1, 0};
  for (int f = 0; f <= frames; f++) for (int k = 0; k < BONES; k++) { const float* m = &bake[(size_t)f * row + (size_t)k * 16]; const Vec p = t.rest[(size_t)k]; t.q.push_back(quatOf(m)); t.at.push_back({p.x * m[0] + p.y * m[4] + p.z * m[8] + m[12], p.x * m[1] + p.y * m[5] + p.z * m[9] + m[13], p.x * m[2] + p.y * m[6] + p.z * m[10] + m[14]}); }
  return t;
}
enum Holds { HANDS = 1, FEET = 2, HIPS_AT = 4, LOOKS = 8, HAND_L = 16, HAND_R = 32 };      // what stays exactly where the baked body had it; LOOKS: a glance now and then on top
/** how large somebody of the baked body's build would be drawn, over P */
inline float trackScale(const Track& t, const Person& P) { return legLong(P) / (len(t.rest[SHIN_A] - t.rest[THIGH_A]) + len(t.rest[FOOT_A] - t.rest[SHIN_A])); }
/** phase 0..1. In the baked body's own frame, its lift not added; ground: where the soles stand there when FEET is not asked for */
inline Figure follow(const Person& P, const Track& t, double phase, int holds, float ground, uint32_t id, double now) {
  const double x = (phase - std::floor(phase)) * t.frames; const int a = std::min((int)x, t.frames - 1); const float u = (float)(x - a); auto Qat = [&](int k) { return mix(t.q[(size_t)(a * BONES + k)], t.q[(size_t)((a + 1) * BONES + k)], u); }; auto at = [&](int k) { const Vec &p = t.at[(size_t)(a * BONES + k)], &q = t.at[(size_t)((a + 1) * BONES + k)]; return p + (q - p) * u; };
  Figure f; for (int k = 0; k < BONES; k++) { const Vec mine = LIMB_TIP[k] >= 0 ? P.joint[(size_t)LIMB_TIP[k]] - P.joint[(size_t)k] : k > HEAD ? P.joint[(size_t)k] - P.joint[(size_t)PARENT[k]] : Vec{0, 1, 0}; f.p.q[(size_t)k] = k > HEAD ? norm(Qat(k) * arc(mine, t.dir[(size_t)k])) : Qat(k); }
  if (holds & LOOKS) { const double b = now / 3.7 + unit(id, 76) * 9; const uint32_t n = (uint32_t)(long)std::floor(b); auto look = [&](uint32_t i) { return unit(id, 2000u + i) < .5f ? (unit(id, 3000u + i) - .5f) * 1.1f : 0.f; }; const float w = look(n - 1) + (look(n) - look(n - 1)) * smooth(0, .3f, (float)(b - std::floor(b))); const Q y = yawQ(w); f.p.q[NECK] = norm(yawQ(w * .4f) * f.p.q[NECK]); f.p.q[HEAD] = norm(y * f.p.q[HEAD]); }
  const float breath = .008f * (float)std::sin(now * 1.6 + unit(id, 75) * 6.28f); for (int k = CHEST; k < THIGH_A; k++) f.p.q[(size_t)k] = norm(axis(turn(f.p.q[HIPS], {1, 0, 0}), breath) * f.p.q[(size_t)k]);
  // the hips: where the baked ones were (as high as his own legs make them, when he stands)
  const Vec ha = at(THIGH_A), hb = at(THIGH_B), mid = (ha + hb) * .5f, own = turn(f.p.q[HIPS], (P.joint[THIGH_A] + P.joint[THIGH_B]) * .5f - P.joint[HIPS]); const float k = trackScale(t, P); f.p.root = mid - own; f.j = Cast::place(P, f.p);
  if (!(holds & HIPS_AT)) { if (holds & FEET) { const float drop = (1 - k) * (mid.y - std::min(at(FOOT_A).y, at(FOOT_B).y)); f.p.root.y -= std::max(0.f, drop); } else { const float low = std::min(Cast::lowest(P, f.p, f.j, 0), Cast::lowest(P, f.p, f.j, 1)); f.p.root.y += ground - low; } f.j = Cast::place(P, f.p); }
  if (holds & FEET) for (int s = 0; s < 2; s++) { const int fo = s ? FOOT_B : FOOT_A, th = s ? THIGH_B : THIGH_A; const Vec b = t.rest[(size_t)fo], to = at(fo) + turn(f.p.q[(size_t)fo], {0, (P.joint[(size_t)fo].y - P.sole) - b.y, 0}); Cast::reach(P, f.p, f.j, th, to); f.miss = std::max(f.miss, len(f.j.p[(size_t)fo] - to)); }
  for (int s = 0; s < 2; s++) if (holds & (HANDS | (s ? HAND_R : HAND_L))) { const int h = s ? HAND_B : HAND_A; const Vec to = at(h), pole = at(h - 1) - at(h - 2); const Q q = f.p.q[(size_t)h]; Cast::reach(P, f.p, f.j, h - 2, to, &pole); f.miss = std::max(f.miss, len(f.j.p[(size_t)h] - to)); f.p.q[(size_t)h] = q; }
  f.j = Cast::place(P, f.p); return f;
}
}  // namespace geo::cast
