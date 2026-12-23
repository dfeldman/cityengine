#pragma once
// cloth_poses.hpp: every way the people of the cast move, as finished poses. Used by tests/cloth_test.cpp (which measures torn clothes) and mend.hpp (which mends them).
#include <string>
#include <vector>
#include "sim/strollers.hpp"
#include "cast_riding.hpp"
namespace geo::cast {
struct Posed { std::string name; Pose p; Placed j; };
constexpr int CLOTH_K = CLOTH;
inline bool cloth(const Vertex& v) { return v.mat == CLOTH || (v.mat >= DYE_A && v.mat < DYE_A + SLOTS); }
inline int limbOf(int b) { return b >= 6 && b <= 8 ? 1 : b >= 10 && b <= 12 ? 2 : b >= 13 && b <= 16 ? 3 : b >= 17 ? 4 : b >= 3 && b <= 4 ? 5 : 0; }
inline std::vector<Posed> poses(const Cast& C, int k) {
  const Person& P = C.people[(size_t)k]; std::vector<Posed> o; auto add = [&](std::string n, Pose p) { o.push_back({n, p, Cast::place(P, p)}); }; auto fig = [&](std::string n, const Figure& f) { o.push_back({n, f.p, f.j}); };
  for (const char* n : {"plaina", "slowa", "pocketsa", "briska", "rusheda", "olda"}) if (const int c = C.clip(n); c >= 0) for (int f = 0; f < 6; f++) { Pose p = C.stand(P, c, f / 6.f); sim::Strollers::tuck(p, P); add(std::string(n) + std::to_string(f), p); }
  int run = -1; for (size_t c = 0; c < C.clips.size(); c++) if (C.clips[c].name.rfind("run", 0) == 0) { run = (int)c; break; } if (run >= 0 && (P.is('S') || P.is('C'))) for (int f = 0; f < 6; f++) add("run" + std::to_string(f), sim::Strollers::runner(C, P, run, f / 6.f, 3.1f));
  for (const char* n : {"standa", "wait", "talk"}) if (const int c = C.clip(n); c >= 0) for (int f = 0; f < 3; f++) add(std::string(n) + std::to_string(f), C.stand(P, c, f / 3.f));
  if (const int c = C.clip("standa"); c >= 0) { Pose p = C.stand(P, c, 0); Placed j = Cast::place(P, p); const float h = P.height / 1.75f, side = P.joint[UPPERARM_B].x > 0 ? 1.f : -1.f; const Vec pole{side * .5f, -1, -.1f}; Cast::reach(P, p, j, UPPERARM_B, j.p[CHEST] + turn(p.q[CHEST], {side * .05f, .06f * h, .33f * h}), &pole); add("phone", p); }
  if (k < C.town) { { Pose p = C.stand(P, 0, .3f); sim::Strollers::tuck(p, P); Placed j = Cast::place(P, p); float curl[2]; pushPram(P, p, j, 1, curl); o.push_back({"pram", p, j}); }
    if (canSit(P)) for (int t = 0; t < 2; t++) { Place s; s.table = t; s.tz = .55f; s.who = k; Placed j; const Pose p = sit(C, P, s, 7, 1.5, j); o.push_back({t ? "sittable" : "sit", p, j}); }
    if (canRide(P)) for (int c = 0; c < 4; c++) { Ride r; r.crank = c * 1.5708f; fig("cycle" + std::to_string(c), geo::cast::cycle(C, P, r, 7, 1)); }
    if (canRide(P)) { const Saddle M{1, .80f, -.25f, {.1645f, 1.195f, .147f}, {.11f, .30f, .12f}}; Ride r; fig("scooter", drive(C, P, M, r, 7, 1)); }
    if (canPush(P)) for (int c = 0; c < 2; c++) { Ride r; fig("wheelchair" + std::to_string(c), wheelchair(C, P, r, c * .4, 7, 1)); } }
  return o;
}
}  // namespace geo::cast
