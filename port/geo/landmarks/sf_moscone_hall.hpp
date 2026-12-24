// sf_moscone_hall.hpp — Moscone South and North as they stand since the enlargement of 2019 (port only; after the owner's own aerial captures, docs/MOSCONE-SOUTH.md): a long dark blue-green glass box
// held up over Howard Street, a set-back band of clear glass on it, a deep roof of pale louvres; under it a tall glass lobby behind round columns, a lit soffit, the name over the doors, banners of invented congresses;
// the ends clad in small pale metal shingles. sf_yerba_buena.hpp (the deck's half of the front), sf_lmt23_moscone.hpp (the corner of 3rd Street) and sf_ring_tower.hpp (West) call it.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "blank_wall.hpp"
#include "signage.hpp"
#include "../models.hpp"
#include "../tune.hpp"

namespace geo {
namespace moscone_hall {
using blank_wall::At;
TUNE(int, MOSCONE_2019, 1);            // 0: as the TypeScript draws it (so does BW_ON 0)
TUNE(double, MH_LOBBY_BACK, 4.6);      // the lobby's glass stands so far behind the box, m
TUNE(double, MH_COLUMN_EVERY, 9.0);
TUNE(double, MH_ROOF_REACH, 3.4);      // the louvres stand so far out over the street
TUNE(double, MH_FIN_EVERY, 3.0);
TUNE(double, MH_BANNER_EVERY, 27.0);
inline bool on() { return MOSCONE_2019 && blank_wall::BW_ON; }
inline double tagOf(const char* s) { return surfaceTag(s); }
inline const Rgb SEA{.075, .135, .145}, CLEAR{.13, .17, .18}, FRAME_DK{.16, .18, .19}, FRAME_LT{.60, .62, .63}, PALE{.62, .635, .64}, FASCIA{.20, .215, .225}, SOFFIT{.52, .52, .50}, COLUMN{.56, .56, .55};

// a glass wall as one quad: the shader draws its frames (tower.hpp glassCode)
inline void glass(MeshBuilder& out, const At& w, double u0, double u1, double y0, double y1, double o, const Rgb& c, const Rgb& frame, double pitch, double floor, bool lobby = false) {
  if (u1 - u0 < .3 || y1 - y0 < .3) return; const double bays = std::clamp(std::round((u1 - u0) / pitch), 1.0, 126.0), fl = std::clamp(std::round((y1 - y0) / floor), 1.0, 126.0); const V2 k = glassCode(frame, lobby);
  const auto P = [&](double u, double y) -> V3 { const P2 p = w(u, o); return {p.x, y, p.z}; };
  out.quad({{P(u0, y0), P(u1, y0), P(u1, y1), P(u0, y1)}}, {w.nx, 0, w.nz}, {{{k[0], k[1]}, {k[0] + bays, k[1]}, {k[0] + bays, k[1] + fl}, {k[0], k[1] + fl}}}, c, tagOf("glass"));
}
inline void flat(MeshBuilder& out, const At& w, double u0, double u1, double o0, double o1, double y, bool up, const Rgb& c, double tag) {   // a level sheet, seen from above or from below
  const auto P = [&](double u, double o) -> V3 { const P2 p = w(u, o); return {p.x, y, p.z}; };
  if (up) out.quad({{P(u0, o1), P(u1, o1), P(u1, o0), P(u0, o0)}}, {0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, tag); else out.quad({{P(u0, o0), P(u1, o0), P(u1, o1), P(u0, o1)}}, {0, -1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, tag);
}
inline At turned(const At& w, double u, double o0, double o1, int side) {   // the wall across the end at u, from o0 (front) to o1 (back), looking to `side` (+1: on along the front)
  const P2 f = w(u, o0), b = w(u, o1); return side > 0 ? blank_wall::along(f, b, w.tx, w.tz) : blank_wall::along(b, f, -w.tx, -w.tz);
}
inline void clad(MeshBuilder& out, const At& w, double y0, double y1, const Rgb& c, int kind, bool foot, bool coping = true) { blank_wall::wall(out, w(0, 0), w(w.L, 0), w.nx, w.nz, y0, y1, c, kind, foot, coping); }
inline void word(MeshBuilder& out, const At& w, const std::string& s, double u, double y, double o, double h, double wide, const Rgb& c, const char* lit) {
  SignSpec q; q.type = "flat"; q.text = s; q.h = h; q.face = "grotesque"; q.weight = "bold"; q.colour = c; q.tracking = .08; q.lit = lit; q.w = wide; q.standoff = .05; const P2 p = w(u, o); sign(out, q, signPoint(p.x, y, p.z, jsAtan2(w.nx, w.nz)));
}
// a hanging banner of a congress that does not exist
struct Congress { const char *a, *b, *c; Rgb field, ink; };
inline const std::vector<Congress>& congresses() {
  static const std::vector<Congress> C{{"WORLD FOG", "FORUM", "HALLS A-C", {.10, .22, .34}, {.86, .90, .92}}, {"SOURDOUGH", "SCIENCE DAYS", "ALL WELCOME", {.62, .36, .10}, {.95, .92, .82}}, {"BICYCLE BELL", "CONGRESS", "RING TWICE", {.50, .10, .12}, {.95, .90, .84}},
    {"KITE MAKERS", "ASSEMBLY", "LEVEL 2", {.08, .34, .30}, {.92, .94, .86}}, {"TIDE TABLE", "SYMPOSIUM", "WEST LOBBY", {.24, .16, .38}, {.92, .88, .95}}};
  return C;
}
inline void banner(MeshBuilder& out, const At& w, double u, double yTop, double o, int which, double wide = 1.5, double high = 4.4) {
  const bool more = blank_wall::more(); if (LM_LEVEL > 1) return; if (more) wide = std::max(wide, 2.7);
  const Congress& g = congresses()[(size_t)which % congresses().size()]; const double cloth = tagOf("stucco"), y = yTop - high / 2;
  blank_wall::block(out, w, u, yTop + .03, o - .03, wide / 2 + .08, .03, .04, FRAME_LT, tagOf("metal")); blank_wall::block(out, w, u, y, o, wide / 2, high / 2, .015, g.field, cloth);
  blank_wall::block(out, w, u, yTop - high * .80, o + .031, wide / 2, high * .035, .004, g.ink, cloth); blank_wall::block(out, w, u, yTop - high * .90, o + .031, wide / 2, high * .02, .004, g.ink, cloth);
  if (LM_LEVEL) return;
  if (more) {   // one word a line, to be read from the saddle
    std::vector<std::string> W; for (const std::string& s : {std::string(g.a), std::string(g.b)}) { size_t i = 0; while (i < s.size()) { const size_t j = std::min(s.find(' ', i), s.size()); W.push_back(s.substr(i, j - i)); i = j + 1; } }
    for (size_t i = 0; i < W.size(); i++) word(out, w, W[i], u, yTop - .62 - i * .6, o + .04, .38, wide * .9, g.ink, "none"); word(out, w, g.c, u, yTop - high * .66, o + .04, .24, wide * .85, g.ink, "none"); return;
  }
  word(out, w, g.a, u, yTop - high * .20, o + .04, .24, wide * .88, g.ink, "none"); word(out, w, g.b, u, yTop - high * .30, o + .04, .24, wide * .88, g.ink, "none"); word(out, w, g.c, u, yTop - high * .62, o + .04, .15, wide * .7, g.ink, "none");
}

struct Hall { double U = 8, T = 20, D = 20; bool nearEnd = true, farEnd = true, back = true; bool nearGlass = false; int seed = 0; std::vector<double> doors; std::string name; double portal = -1; };   // near: at u = 0
// the whole front from u = 0 to w.L; w runs along the box's glass
inline void hall(MeshBuilder& out, const At& w, const Hall& h) {
  if (!LM_LEVEL && blank_wall::more()) LM_LEVELS = 3; const int lv = LM_LEVEL;   // lm_level.hpp: 1 from some 150 m, 2 from 450 m
  using blank_wall::block; const double L = w.L, METAL = tagOf("metal"), PANEL = tagOf("panel"), CONC = tagOf("concrete"), B = MH_LOBBY_BACK, U = h.U, T = h.T, ledge = T - 5.0, eaves = T - 1.5, in = 2.2;
  // the street: glass two floors high, its sill, solid cores with service doors, columns, the soffit with its rows of lamps
  std::vector<std::array<double, 2>> cores; for (double u = 20; u < L - 14; u += 36) cores.push_back({u, u + 5.4}); double at = 0;
  const auto lobby = [&](double a, double b) { glass(out, w, a, b, .35, U - .9, -B, CLEAR, FRAME_LT, 2.4, 3.4, true); block(out, w, (a + b) / 2, .175, -B - .05, (b - a) / 2, .175, .09, FASCIA, CONC); };
  for (const auto& c : cores) { lobby(at, c[0]); const At k = blank_wall::along(w(c[0], -B + .25), w(c[1], -B + .25), w.nx, w.nz); clad(out, k, 0, U - .9, {.42, .43, .43}, blank_wall::PANELS, true, false); for (int s : {0, 1}) { const At r = turned(w, c[(size_t)s], -B + .25, -B - .1, s ? 1 : -1); clad(out, r, 0, U - .9, {.42, .43, .43}, blank_wall::PANELS, false, false); } at = c[1]; }
  lobby(at, L);
  flat(out, w, 0, L, -B - .1, 0, U - .9, false, SOFFIT, PANEL);
  if (lv < 2) for (double u = MH_COLUMN_EVERY / 2; u < L; u += MH_COLUMN_EVERY) { const P2 p = w(u, -1.0); prism(out, p.x, p.z, 0, U - .9, .36, 10, COLUMN, CONC, .36); prism(out, p.x, p.z, 0, .12, .46, 10, FASCIA, METAL, .46); }
  if (!lv) for (double u = 2.25; u < L; u += 4.5) flat(out, w, u - .55, u + .55, -B * .62 - .07, -B * .62 + .07, U - .915, false, {.80, .78, .70}, METAL);
  if (!lv) for (double u : h.doors) {   // a portal: a steel frame round three pairs of glass doors, the name over it
    block(out, w, u, 2.75, -B, 3.7, .16, .32, FASCIA, METAL); for (int k = -1; k <= 1; k++) for (double s : {-1.05, 1.05}) block(out, w, u + k * 2.35 + s, 1.3, -B, .06, 1.3, .2, FASCIA, METAL);
    for (int k = -1; k <= 1; k++) { block(out, w, u + k * 2.35, 1.3, -B, .03, 1.3, .12, FASCIA, METAL); for (double s : {-.12, .12}) block(out, w, u + k * 2.35 + s, 1.1, -B + .1, .018, .32, .05, FRAME_LT, METAL); }
    flat(out, w, u - 3.5, u + 3.5, -B, -B + 1.6, .012, true, {.10, .10, .105}, CONC);
    if (!h.name.empty()) word(out, w, h.name, u, U - .28, .17, .95, 13.0, {.92, .92, .90}, "front");
  }
  // the box: a dark fascia, the glass with its fine fins, a coping; the band of clear glass behind it; the roof
  block(out, w, L / 2, U - .3, 0, L / 2, .6, .06, FASCIA, METAL); glass(out, w, 0, L, U + .3, ledge, 0, SEA, FRAME_DK, 1.5, 4.0);
  if (!lv) for (double u = MH_FIN_EVERY / 2; u < L; u += MH_FIN_EVERY) if (h.portal < 0 || std::fabs(u - h.portal) > 3.6) block(out, w, u, (U + .3 + ledge) / 2, 0, .035, (ledge - U - .3) / 2, .11, FRAME_LT, METAL);
  block(out, w, L / 2, ledge, 0, L / 2, .16, .09, PALE, METAL); flat(out, w, 0, L, -in, .1, ledge + .16, true, {.40, .41, .41}, METAL);
  glass(out, w, 0, L, ledge + .16, eaves, -in, CLEAR, FRAME_LT, 3.0, 3.2);
  if (h.portal >= 0) { const double p = h.portal; for (int s : {-1, 1}) block(out, w, p + s * 3.25, (U + ledge) / 2, 0, .3, (ledge - U) / 2 + .1, .35, FASCIA, METAL); block(out, w, p, ledge - .25, 0, 3.55, .3, .35, FASCIA, METAL); block(out, w, p, (ledge + U + 4) / 2, 0, 2.95, (ledge - U - 4) / 2, .03, FASCIA, METAL); }
  const double R = MH_ROOF_REACH; block(out, w, L / 2, eaves + .30, R - .22, L / 2 + .4, .20, .11, PALE, METAL);   // the edge beam, the ribs, the louvres
  if (lv) { flat(out, w, 0, L, -in, R - .22, eaves + .40, true, PALE, METAL); flat(out, w, 0, L, .15, R - .22, eaves + .20, false, PALE, METAL); }
  if (!lv) for (double u = 0; u <= L + .01; u += MH_COLUMN_EVERY / 3) block(out, w, std::clamp(u, .1, L - .1), eaves + .30, -in, .06, .17, (R + in - .2) / 2, PALE, METAL);
  if (!lv) for (double o = .25; o < R - .4; o += .42) block(out, w, L / 2, eaves + .30, o, L / 2, .10, .03, PALE, METAL);
  flat(out, w, 0, L, -in, .15, eaves, false, SOFFIT, PANEL);
  { const At p = blank_wall::along(w(0, -in + .1), w(L, -in + .1), w.nx, w.nz); clad(out, p, eaves, T, PALE, blank_wall::PANELS, false); }
  flat(out, w, 0, L, -h.D, -in + .1, T - .4, true, {.50, .50, .49}, CONC);
  // the ends: shingles, a slot of glass under the roof; or glass from the pavement up (the corner of 3rd Street)
  for (int s : {-1, 1}) { if (!(s < 0 ? h.nearEnd : h.farEnd)) continue; const double u = s < 0 ? 0 : L; const At e = turned(w, u, 0, -h.D, s); const At q = turned(w, u, -B, -h.D, s);
    if (s < 0 && h.nearGlass) { glass(out, q, 0, q.L, .35, U - .3, 0, CLEAR, FRAME_LT, 2.4, 3.4, true); glass(out, e, 0, e.L, U + .3, eaves, 0, SEA, FRAME_DK, 1.5, 4.0); block(out, e, e.L / 2, U - .3, 0, e.L / 2, .6, .06, FASCIA, METAL); clad(out, e, eaves, T, PALE, blank_wall::PANELS, false); continue; }
    clad(out, q, 0, U - .9, {.40, .41, .41}, blank_wall::PRECAST, true, false); clad(out, e, U - .9, ledge + .1, PALE, blank_wall::SHINGLES, false, false); clad(out, e, eaves, T, PALE, blank_wall::PANELS, false);
    const At g = blank_wall::along(e(1.2, -.35), e(e.L - 1.2, -.35), e.nx, e.nz); glass(out, g, 0, g.L, ledge + .1, eaves, 0, CLEAR, FRAME_LT, 2.4, 3.2); for (double v : {.6, e.L - .6}) block(out, e, v, (ledge + eaves) / 2 + .05, -.4, .6, (eaves - ledge) / 2, .2, PALE, PANEL); flat(out, e, 0, e.L, -.4, 0, ledge + .1, true, PALE, METAL);
  }
  if (h.back) { const At b = blank_wall::along(w(L, -h.D), w(0, -h.D), -w.nx, -w.nz); clad(out, b, U, T, {.55, .56, .56}, blank_wall::PANELS, true); }
  int k = h.seed; for (double u = MH_COLUMN_EVERY; u < L - 3; u += MH_BANNER_EVERY, k++) banner(out, w, u, U - 1.35, -.9, k);
}
}  // namespace moscone_hall
}  // namespace geo
