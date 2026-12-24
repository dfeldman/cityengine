// blank_wall.hpp — a big wall without windows, so that it looks built (port only, not in the TypeScript): its cladding by the shader (shaders/blank-wall.gdshaderinc, asked for by the uv),
// and what such walls carry: coping with a drip edge, service doors with a lamp, louvred vents, downpipes, cameras. wall() draws all of it; tower.hpp's FaceKind::blank uses it by rule.
#pragma once
#include "../lm_level.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include "models.hpp"
#include "../tune.hpp"

namespace geo {
namespace blank_wall {
enum BwKind : int { PRECAST = 0, TILES = 1, PANELS = 2, RIBS = 3, PERFORATED = 4, RENDER = 5, SHINGLES = 6 };
TUNE(int, BW_ON, 1);            // 0: as the TypeScript draws it (the golden tests)
TUNE(int, BW_MORE, 1);          // Moscone West and North, the Metreon, larger banners, ivy on the deck (24 December); 0: without
inline bool more() { return BW_ON && BW_MORE; }
TUNE(double, BW_LONG, 10.0);    // by rule: walls this long and high, m
TUNE(double, BW_HIGH, 5.0);
TUNE(double, BW_PIPES, 16.0);   // one downpipe in so many metres; a service door; a vent
TUNE(double, BW_DOORS, 26.0);
TUNE(double, BW_VENTS, 13.0);
inline std::atomic<int> COUNT{0};   // walls so treated
inline std::array<V2, 4> uv(int kind) { const double u = 40 + 2 * kind; return {{{u, 0}, {u + 1, 0}, {u + 1, 1}, {u, 1}}}; }

// a, b: the wall's ends; n: outwards; y0, y1: its foot and top; foot: it stands on the ground (doors, pipes)
struct At { P2 a; double tx, tz, nx, nz, L; P2 operator()(double u, double o) const { return {a.x + tx * u + nx * o, a.z + tz * u + nz * o}; } };
inline At along(const P2& a, const P2& b, double nx, double nz) { const double L = std::max(1e-6, std::hypot(b.x - a.x, b.z - a.z)); return {a, (b.x - a.x) / L, (b.z - a.z) / L, nx, nz, L}; }
inline At facing(const P2& a, const P2& b, double nx, double nz) { return (b.z - a.z) * nx - (b.x - a.x) * nz >= 0 ? along(a, b, nx, nz) : along(b, a, nx, nz); }   // from whichever end makes its quads look towards n
inline void block(MeshBuilder& out, const At& w, double u, double y, double o, double hu, double hy, double ho, const Rgb& c, double tag) {   // middle u, y; its back on the plane o
  const auto P = [&](double du, double dy, double f) -> V3 { const P2 p = w(u + du, o + f * 2 * ho); return {p.x, y + dy, p.z}; }; const std::array<V2, 4> q{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};   // (its back is on the wall: five sides)
  out.quad({{P(-hu, -hy, 1), P(hu, -hy, 1), P(hu, hy, 1), P(-hu, hy, 1)}}, {w.nx, 0, w.nz}, q, c, tag);
  out.quad({{P(hu, -hy, 1), P(hu, -hy, 0), P(hu, hy, 0), P(hu, hy, 1)}}, {w.tx, 0, w.tz}, q, c, tag); out.quad({{P(-hu, -hy, 0), P(-hu, -hy, 1), P(-hu, hy, 1), P(-hu, hy, 0)}}, {-w.tx, 0, -w.tz}, q, c, tag);
  out.quad({{P(-hu, hy, 1), P(hu, hy, 1), P(hu, hy, 0), P(-hu, hy, 0)}}, {0, 1, 0}, q, c, tag); if (hy < .4) out.quad({{P(-hu, -hy, 0), P(hu, -hy, 0), P(hu, -hy, 1), P(-hu, -hy, 1)}}, {0, -1, 0}, q, c, tag);
}
inline std::vector<double> doorPlaces(const At& w) {   // where things() puts its doors
  const uint32_t seed = (uint32_t)(int64_t)std::llround((w.a.x * 13 + w.a.z * 7 + w.L * 31) * 4) * 2654435761u; const auto rnd = [&](int i) { uint32_t h = seed ^ (uint32_t)(i * 374761393); h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 1023) / 1023.0; };
  const int doors = std::max(1, (int)(w.L / BW_DOORS)); std::vector<double> at; for (int i = 0; i < doors; i++) { const double u = w.L * (i + .3 + .4 * rnd(i)) / doors; if (u >= 2 && u <= w.L - 2) at.push_back(u); } return at;
}
inline void things(MeshBuilder& out, const At& w, double y0, double y1, const Rgb& c, bool foot, bool coping = true, double kind = -1) {   // kind: an ordinary building's mesh wants its own (KIND_WALL)
  const double METAL = kind < 0 ? surfaceTag("metal") : kind, CONC = kind < 0 ? surfaceTag("concrete") : kind; const Rgb pale{std::min(.8, c[0] * .92), std::min(.8, c[1] * .92), std::min(.8, c[2] * .93)}, grey{.36, .37, .38}, dark{.10, .10, .11};
  if (coping) { block(out, w, w.L / 2, y1 - .14, 0, w.L / 2 + .06, .16, .07, pale, METAL); block(out, w, w.L / 2, y1 - .335, 0, w.L / 2, .035, .025, dark, METAL); }   // the coping, the shadow gap under it
  if (!foot || y1 - y0 < 4 || LM_LEVEL > 0) return;
  const uint32_t seed = (uint32_t)(int64_t)std::llround((w.a.x * 13 + w.a.z * 7 + w.L * 31) * 4) * 2654435761u; const auto rnd = [&](int i) { uint32_t h = seed ^ (uint32_t)(i * 374761393); h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 1023) / 1023.0; };
  const int doors = std::max(1, (int)(w.L / BW_DOORS)), pipes = (int)(w.L / BW_PIPES), vents = (int)(w.L / BW_VENTS); std::vector<double> taken;
  for (int i = 0; i < doors; i++) {   // a steel double door in its frame, a bulkhead lamp over it, a camera beside
    const double u = w.L * (i + .3 + .4 * rnd(i)) / doors, hw = rnd(i + 40) < .6 ? .95 : .55, h = 2.25; if (u < 2 || u > w.L - 2) continue; taken.push_back(u);
    const Rgb leaf = rnd(i + 50) < .5 ? Rgb{.30, .32, .34} : Rgb{c[0] * .72, c[1] * .72, c[2] * .74};
    block(out, w, u, y0 + h + .05, 0, hw + .09, .05, .06, grey, METAL); for (int s : {-1, 1}) block(out, w, u + s * (hw + .045), y0 + h / 2, 0, .045, h / 2, .06, grey, METAL);
    if (hw > .8) for (int s : {-1, 1}) block(out, w, u + s * hw / 2, y0 + h / 2, 0, hw / 2 - .008, h / 2, .02, leaf, METAL); else block(out, w, u, y0 + h / 2, 0, hw, h / 2, .02, leaf, METAL);
    for (int s : {-1, 1}) if (hw > .8 || s > 0) block(out, w, u + s * .12, y0 + 1.05, .04, .018, .16, .03, {.6, .61, .62}, METAL);
    block(out, w, u, y0 + .012, 0, hw + .2, .012, .5, grey, CONC); block(out, w, u, y0 + h + .42, 0, .13, .08, .09, {.85, .84, .78}, METAL);
    block(out, w, u + hw + .7, y0 + 3.4, 0, .05, .05, .16, {.8, .8, .8}, METAL);
  }
  const auto free = [&](double u, double r) { for (double t : taken) if (std::fabs(t - u) < r) return false; return u > .8 && u < w.L - .8; };
  for (int i = 0; i < vents; i++) {   // a louvred vent: frame and blades
    const double u = w.L * (i + .2 + .6 * rnd(i + 80)) / vents, hw = .45 + .5 * rnd(i + 90), y = y0 + (rnd(i + 70) < .4 ? .95 : 3.1), hy = .32; if (!free(u, 2.1)) continue; taken.push_back(u);
    block(out, w, u, y, 0, hw, hy, .02, dark, METAL); for (int k = 0; k < 5; k++) block(out, w, u, y - hy + .07 + k * .125, .02, hw - .03, .022, .02, grey, METAL);
  }
  for (int i = 0; i < pipes; i++) {   // a downpipe with its shoe and brackets
    const double u = w.L * (i + .5 + .3 * (rnd(i + 60) - .5)) / pipes; if (!free(u, 1.6)) continue; const double top = y1 - .37;
    block(out, w, u, (y0 + .15 + top) / 2, .04, .055, (top - y0 - .15) / 2, .055, pale, METAL); block(out, w, u, y0 + .09, .02, .07, .08, .12, dark, METAL);
    for (double y = y0 + 2; y < top - 1; y += 3) block(out, w, u, y, 0, .085, .025, .08, grey, METAL); block(out, w, u, top - .1, 0, .16, .13, .11, pale, METAL);
  }
}
inline void wall(MeshBuilder& out, const P2& a, const P2& b, double nx, double nz, double y0, double y1, const Rgb& c, int kind, bool foot, bool coping = true) {
  static const double T[7] = {surfaceTag("concrete"), surfaceTag("panel"), surfaceTag("panel"), surfaceTag("panel"), surfaceTag("panel"), surfaceTag("stucco"), surfaceTag("panel")};
  out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, {nx, 0, nz}, uv(kind), c, T[std::clamp(kind, 0, 6)]);
  things(out, along(a, b, nx, nz), y0, y1, c, foot, coping); COUNT++;
}
// the rule for a builder's plain face: its kind, or -1 (short, low, or of a stuff with its own look: brick, cut stone, glass)
inline int byRule(double L, double y0, double y1, double tag) {
  if (!BW_ON || L < BW_LONG || y1 - y0 < BW_HIGH) return -1;
  const int s = (int)std::lround(tag * 64); return s == 5 ? PRECAST : s == 7 || s == 15 ? PANELS : s == 8 ? RENDER : -1;
}
}  // namespace blank_wall
}  // namespace geo
