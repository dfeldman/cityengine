// The rest of San Francisco's Palace of Fine Arts, behind its rotunda (sf_rich_1.hpp): the curved peristyle with its boxes and the weeping women at their corners, and the long curved hall.
// Plan from OSM (ways 288371306, 288371310, 288371313/4 the peristyle; 288371302 with its parts the hall), which lies mirrored about the rotunda's axis, 9 degrees north of east, to 0.7 m: one half is
// kept here, as (u, v): u out to the lagoon, v to the side. Model frame: -z = u, x = v (north). Placed at the rotunda's middle (the hall 48 m behind it), front 81. Shapes from photographs (Wikimedia Commons); no picture is in
// the game. With coarser levels from the start (lm_level.hpp). Nothing of it is in the TypeScript game.
#pragma once
#include "sf_rich_1.hpp"

namespace geo {
namespace sfrich2 {
using namespace rich1; using rich1::turned; using sfrich1::fluted; using sfrich1::Columns; using sfrich1::disc; using sfrich1::urn; using sfrich1::relief;
using sfrich1::pf::ST; using sfrich1::pf::TR; using sfrich1::pf::CP;

TUNE(double, COL_R, 0.76);        // a peristyle column's radius at the foot, m
TUNE(double, COL_TOP, 12.9);      // its head over the paving
TUNE(double, BEAM_TOP, 15.9);     // the top of the beam it carries
TUNE(double, BOX_TOP, 20.7);      // the top of the boxes over the piers (OSM 19 to 21, with the women's heads)
TUNE(double, WEEPER, 0.80);       // how much of a woman's height the box's edge comes to: she bows over it
TUNE(double, HALL_EAVE, 12.2);    // the hall's wall (OSM 15 less a 3 m roof)
constexpr double FOOT = 1.3;      // the columns' pedestals
constexpr Rgb KEY{.60, .49, .355}, VOID{.13, .125, .115}, DOOR{.17, .235, .20}, ROOF{.685, .645, .58}, GLASS{.36, .40, .41};

/** a woman bowed over the edge of a box, 1 m tall, facing +z: only her back is seen */
inline MB weeper(const Rgb& c) {
  if (lv()) return person(0, c); MB m;
  limb(m, {{{0, 0, 0}, .001, .001}, {{0, 0, 0}, .165, .13}, {{0, .1, 0}, .15, .12}, {{.02, .3, .01}, .125, .105}, {{.03, .46, .01}, .135, .11}, {{.015, .58, .02}, .088, .072}, {{0, .68, .045}, .11, .08}, {{0, .775, .085}, .135, .075}, {{0, .835, .125}, .09, .06}}, 14, c, 0, .20, 6);
  limb(m, {{{0, .82, .115}, .05, .05}, {{0, .865, .165}, .04, .042}, {{0, .895, .195}, .052, .058}, {{0, .915, .245}, .052, .06}, {{0, .91, .29}, .03, .03}, {{0, .91, .295}, .001, .001}}, 8, c); limb(m, {{{0, .915, .165}, .004, .004}, {{0, .93, .185}, .036, .034}, {{0, .95, .215}, .036, .032}, {{0, .955, .24}, .004, .004}}, 7, c);   // her neck, bowed head and hair
  for (double s : {-1.0, 1.0}) limb(m, {{{s * .12, .80, .09}, .036, .038}, {{s * .185, .74, .20}, .033, .035}, {{s * .10, .82, .30}, .026, .026}, {{s * .06, .84, .33}, .004, .004}}, 6, c, 0);
  return m;
}
/** the running key along a frieze */
inline void key(MB& m, const Fr& f, double t0, double t1, double y, double h, double d) {
  if (lv()) { if (lv() == 1) flat(m, f, t0, t1, y + h * .15, y + h * .85, d + .02, shade(ST, .88)); return; }
  const int n = std::max(1, (int)std::lround((t1 - t0) / (h * 1.35))); const double s = (t1 - t0) / n, w = h * .13;
  for (int i = 0; i < n; i++) { const double a = t0 + s * i; auto R = [&](double x0, double x1, double y0, double y1) { flat(m, f, a + s * x0, a + s * x1, y + h * y0, y + h * y1, d + .02, KEY); }; const double v = w / s; R(.04, .04 + v, .1, .9); R(.04, .86, .9 - .13, .9); R(.86 - v, .86, .3, .9); R(.4, .86, .3, .43); R(.4, .4 + v, .3, .6); R(.04, 1.04, .1, .1 + .13); }
}
/** blocks under a cornice */
inline void modillions(MB& m, const Fr& f, double t0, double t1, double y, double pitch, double d) { if (lv()) return; const int n = std::max(1, (int)std::lround((t1 - t0) / pitch)); for (int i = 0; i < n; i++) { const double t = t0 + (t1 - t0) * (i + .5) / n; slab(m, f, t - .17, t + .17, y, y + .3, 0, d, TR); } }
/** one face of what the columns carry: architrave, key, blocks, cornice */
inline void beamFace(MB& m, const Fr& f, double w, double G, double mitre) {
  const double a = G + COL_TOP, b = G + BEAM_TOP; flat(m, f, -w, w, a, b, 0, ST); if (lv() != 2) course(m, f, -w, w, a, {{0, 0}, {0, .05}, {.45, .05}, {.45, .11}, {.95, .11}, {1.05, .2}, {1.05, 0}}, TR, mitre, mitre);
  key(m, f, -w, w, a + 1.1, .7, 0); modillions(m, f, -w, w, b - 1.12, 1.1, .5); course(m, f, -w, w, b - .82, {{0, 0}, {0, .55}, {.3, .6}, {.38, .74}, {.82, .82}, {.82, 0}}, TR, mitre, mitre);
}
struct Pier { double u, v, half, deg; };   // deg: which way its front looks, from the axis
struct Kit { Columns out; MB lady; };

/** four columns under a box, a weeping woman at each of its corners */
inline void pier(MB& m, const Kit& k, const Fr& f, double h, double G) {
  const double b = G + BEAM_TOP, top = G + BOX_TOP + (h > 2.6 ? .7 : 0), e = h + .5, c = h - COL_R * 1.1;
  for (int i = 0; i < 4; i++) {
    const Fr s = spoke(f.ox, f.oz, f.heading() + i * M_PI / 2, e), g = spoke(f.ox, f.oz, f.heading() + i * M_PI / 2, h);
    flat(m, s, -e, e, G - 2, G + FOOT, 0, ST); if (lv() != 2) { course(m, s, -e, e, G, {{0, 0}, {0, .22}, {.4, .22}, {.55, 0}}, ST, 1, 1); course(m, s, -e, e, G + FOOT - .3, string_(.3, .16), TR, 1, 1); }
    beamFace(m, g, h, G, 1);
    // the box: its foot with the key, the framed panel, the crown
    const double q = h - .55; const Fr x = spoke(f.ox, f.oz, f.heading() + i * M_PI / 2, q); flat(m, x, -q, q, b, top, 0, ST); if (lv() != 2) course(m, x, -q, q, b, {{0, 0}, {0, .5}, {.85, .5}, {.95, .3}, {.95, 0}}, TR, 1, 1); key(m, x.move(0, .5), -q, q, b + .08, .7, 0);
    if (!lv()) { const double w = q * .62, y0 = b + 1.35, y1 = top - .75; frame(m, x, {0, w * 2, y0, y1 - y0, false}, .16, .1, TR); frame(m, x, {0, w * 1.3, y0 + .45, y1 - y0 - .9, false}, .1, .07, TR); } else if (lv() == 1) flat(m, x, -q * .5, q * .5, b + 1.6, top - 1.1, .05, shade(ST, .93));
    course(m, x, -q, q, top - .55, cornice(.55, .24), TR, 1, 1);
    { const V3 p = f.at((i % 2 ? 1 : -1) * c, 0, (i < 2 ? 1 : -1) * c); stamp(m, k.out.part, p[0], G + FOOT, p[2], f.heading()); }
    { const double a = f.heading() + M_PI / 4 + i * M_PI / 2, r = q * std::sqrt(2.0) + .48; stamp(m, k.lady, f.ox + std::sin(a) * r, b + (lv() == 2 ? 0 : .95), f.oz + std::cos(a) * r, a + M_PI, (top - b - .95) / WEEPER); }
  }
  auto lid = [&](double r, double y, double ny, const Rgb& col) { V3 p[4]; for (int i = 0; i < 4; i++) p[i] = f.at((i == 1 || i == 2) ? r : -r, y, i < 2 ? -r : r); m.quad({{p[0], p[1], p[2], p[3]}}, {0, ny, 0}, UVQ, col, 0); };
  lid(e, G + FOOT, 1, ST); lid(h, G + COL_TOP, -1, CP); lid(h + .8, b, 1, ST); lid(h - .2, top, 1, ST);
}
/** the beam from a to b, its columns under it (`n` of them, the ends left free) */
inline void run(MB& m, const Kit& k, const std::vector<P2>& line, double from, double to, int n, double G) {
  double L = 0; std::vector<double> at{0}; for (size_t i = 1; i < line.size(); i++) at.push_back(L += std::hypot(line[i].x - line[i - 1].x, line[i].z - line[i - 1].z)); const double w = 1.05;
  for (size_t i = 0; i + 1 < line.size(); i++) {
    const double l = at[i + 1] - at[i], a = i ? -.14 : from, b = i + 2 < line.size() ? l + .14 : l - to; const double dx = (line[i + 1].x - line[i].x) / l, dz = (line[i + 1].z - line[i].z) / l, mid = (a + b) / 2, hw = (b - a) / 2; const Fr c{line[i].x + dx * mid, line[i].z + dz * mid, -dz, dx};
    for (double s : {-1.0, 1.0}) beamFace(m, Fr{c.ox + c.nx * s * w, c.oz + c.nz * s * w, c.nx * s, c.nz * s}, hw, G, 0);
    q4(m, c, {-hw, G + COL_TOP, w}, {hw, G + COL_TOP, w}, {hw, G + COL_TOP, -w}, {-hw, G + COL_TOP, -w}, {0, -1, 0}, CP); q4(m, c, {-hw, G + BEAM_TOP, w + .8}, {hw, G + BEAM_TOP, w + .8}, {hw, G + BEAM_TOP, -w - .8}, {-hw, G + BEAM_TOP, -w - .8}, {0, 1, 0}, ST);
    for (int j = 0; j < n; j++) { const double t = from + (L - from - to) * (j + 1) / (n + 1); if (t < at[i] || t >= at[i + 1]) continue; const Fr p = c.move(t - at[i] - mid, 0);
      for (int e = 0; e < 4; e++) { const Fr s = spoke(p.ox, p.oz, p.heading() + e * M_PI / 2, 1.15); flat(m, s, -1.15, 1.15, G - 2, G + FOOT, 0, ST); if (!lv()) course(m, s, -1.15, 1.15, G + FOOT - .3, string_(.3, .14), TR, 1, 1); }
      if (lv() != 2) q4(m, p, {-1.15, G + FOOT, -1.15}, {1.15, G + FOOT, -1.15}, {1.15, G + FOOT, 1.15}, {-1.15, G + FOOT, 1.15}, {0, 1, 0}, ST); stamp(m, k.out.part, p.ox, G + FOOT, p.oz, p.heading()); }
  }
}
inline void peristyle(MB& m, const std::function<double(double, double)>& ground) {
  static const Pier P[7] = {{-29.4, 30.6, 2.45, 27}, {-19.7, 51.2, 2.45, 35}, {-6.2, 68.2, 2.45, 47}, {14.4, 78.4, 2.75, 90}, {29.9, 78.1, 2.75, 90}, {30.3, 106.4, 2.75, 0}, {13.5, 104.9, 2.75, 0}}; static const P2 MID[3] = {{-25.9, 39.8}, {-13.2, 60.9}, {2.0, 74.4}}; static const int N[5] = {3, 3, 3, 2, 5};
  std::vector<double> gs; for (const Pier& p : P) for (double s : {-1.0, 1.0}) gs.push_back(ground(s * p.v, -p.u)); std::sort(gs.begin(), gs.end()); const double G = gs[gs.size() / 2];
  Kit k{Columns(COL_TOP - FOOT, COL_R, ST, TR, true, 14), weeper(shade(ST, .97))};
  for (double s : {-1.0, 1.0}) {
    auto at = [&](double u, double v) { return P2{s * v, -u}; }; auto fr = [&](const Pier& p) { const double a = p.deg * M_PI / 180; const P2 c = at(p.u, p.v); return Fr{c.x, c.z, -s * std::sin(a), -std::cos(a)}; };
    for (const Pier& p : P) pier(m, k, fr(p), p.half, G);
    for (int i = 0; i < 5; i++) { std::vector<P2> l{at(P[i].u, P[i].v)}; if (i < 3) l.push_back(at(MID[i].x, MID[i].z)); l.push_back(at(P[i + 1].u, P[i + 1].v)); run(m, k, l, P[i].half - .02, P[i + 1].half - .02, N[i], G); }
    // the round seat-high planter at the end by the rotunda, roundels on it; blocks with urns beside the big piers
    { const P2 c = at(-30.2, 26.4); turned(m, c.x, c.z, {{3.3, G - 2}, {3.3, G + .5}, {3.05, G + .65}, {3.05, G + 2.3}, {3.35, G + 2.6}, {3.35, G + 2.9}, {2.7, G + 2.9}, {0, G + 2.7}}, 24, ST); if (!lv()) for (int j = 0; j < 12; j++) disc(m, spoke(c.x, c.z, 2 * M_PI * j / 12, 3.05), 0, G + 1.5, 0, .36, TR, 8, .08); }
    for (const P2& q : {P2{14.4, 83.6}, P2{28.3, 111.6}, P2{35.6, 104.7}, P2{15.6, 110.2}, P2{8.3, 104.8}}) { const P2 c = at(q.x, q.z); for (int e = 0; e < 4; e++) { const Fr f = spoke(c.x, c.z, e * M_PI / 2, 1.5); flat(m, f, -1.5, 1.5, G - 2, G + 2.9, 0, ST); course(m, f, -1.5, 1.5, G + 2.5, cornice(.4, .2), TR, 1, 1); } m.quad({{{c.x - 1.5, G + 2.9, c.z - 1.5}, {c.x + 1.5, G + 2.9, c.z - 1.5}, {c.x + 1.5, G + 2.9, c.z + 1.5}, {c.x - 1.5, G + 2.9, c.z + 1.5}}}, {0, 1, 0}, UVQ, ST, 0); urn(m, c.x, c.z, G + 2.9, 2.7, .85, TR, 14); }
  }
}

/** the hall, its frame 48 m behind the rotunda's middle: an arc about (u 62.9, v 0), 115.6 to 158.2 m out, 55 degrees to either side of the axis; a portal block at each end */
inline void hall(MB& m, const std::function<double(double, double)>& ground) {
  constexpr double CU = 62.9 + 48, RI = 115.6, RO = 158.2, R1 = 133.6, R2 = 141.0, A = 55.2 * M_PI / 180; const double conc = surfaceTag("concrete");
  // angle a from the axis (positive to +x): the point r out from the middle, away from the lagoon (+z)
  auto pt = [&](double a, double r) { return P2{std::sin(a) * r, -CU + std::cos(a) * r}; }; auto fr = [&](double a, double r, double in) { const P2 p = pt(a, r); return Fr{p.x, p.z, in * std::sin(a), in * std::cos(a)}; };
  std::vector<double> gs; for (int i = -4; i <= 4; i++) { const P2 p = pt(A * i / 4.2, (RI + RO) / 2); gs.push_back(ground(p.x, p.z)); } std::sort(gs.begin(), gs.end()); const double G = gs[4], E = G + HALL_EAVE;
  const int n = lv() == 2 ? 14 : 36; const double w = 2 * A / n;
  auto roof = [&](double a, double b, double ra, double ya, double rb, double yb, double ny, double nr, const Rgb& c, double tag) { const P2 p = pt(a, ra), q = pt(b, ra), s = pt(b, rb), t = pt(a, rb); const double mid = (a + b) / 2; m.quad({{{p.x, ya, p.z}, {q.x, ya, q.z}, {s.x, yb, s.z}, {t.x, yb, t.z}}}, {std::sin(mid) * nr, ny, std::cos(mid) * nr}, UVQ, c, tag); };
  for (int i = 0; i < n; i++) {
    const double a = -A + w * i, b = a + w, mid = a + w / 2, cs = std::cos(w / 2), hi = RI * std::sin(w / 2), ho = RO * std::sin(w / 2); const Fr f = fr(mid, RI * cs, -1), o = fr(mid, RO * cs, 1);
    roof(a, b, RI - .7, E, R1, G + 15, 17.3, -2.8, ROOF, conc); roof(a, b, R1, G + 15, R1, G + 16.6, 0, -1, GLASS, surfaceTag("glass")); roof(a, b, R1 - .3, G + 16.6, R2 + .3, G + 16.6, 1, 0, ROOF, conc); roof(a, b, R2, G + 15, R2, G + 16.6, 0, 1, GLASS, surfaceTag("glass")); roof(a, b, R2, G + 15, RO + .5, E, 17.2, 2.8, ROOF, conc);
    if (lv() == 2) { flat(m, f, -hi, hi, G - 2, E, 0, ST); flat(m, o, -ho, ho, G - 2, E, 0, ST); flat(m, f, -hi, hi, E - 1.3, E, .5, TR); continue; }
    const bool door = i % 6 == 3; const Fr g = f.move(0, -.32); flat(m, g, -hi + .4, hi - .4, G + 1.4, E - 2.4, 0, shade(ST, .95)); flat(m, f, -hi, hi, G - 2, G + 1.4, 0, ST); flat(m, f, -hi, hi, E - 2.4, E, 0, ST); q4(m, f, {-hi, G + 1.4, 0}, {hi, G + 1.4, 0}, {hi, G + 1.4, -.4}, {-hi, G + 1.4, -.4}, {0, 1, 0}, ST); q4(m, f, {-hi, E - 2.4, 0}, {hi, E - 2.4, 0}, {hi, E - 2.4, -.4}, {-hi, E - 2.4, -.4}, {0, -1, 0}, ST);
    course(m, f, -hi, hi, G, {{0, 0}, {0, .3}, {1.0, .3}, {1.25, 0}}, ST, 0, 0); key(m, f, -hi, hi, E - 2.1, .7, 0); modillions(m, f, -hi, hi, E - 1.15, 1.1, .4); course(m, f, -hi, hi, E - .85, cornice(.85, .7), TR, 0, 0);
    { const Fr p = fr(a, RI, -1); for (double s : {-1.0, 1.0}) { q4(m, p, {s * .95, G + 1.3, .28}, {s * .95, E - 2.4, .28}, {s * .95, E - 2.4, -.4}, {s * .95, G + 1.3, -.4}, {s, 0, 0}, ST); } pilaster(m, p, 0, G + 1.0, E - 2.3, 1.9, .28, TR); if (!lv()) disc(m, p, 0, E - 3.6, .28, .42, TR, 10, .1); }
    if (door) { slab(m, g, -1.7, 1.7, G - .2, G + 5.4, 0, .10, DOOR, 0, false); if (!lv()) for (double t : {-.85, .85}) for (double y : {.5, 2.9}) slab(m, g, t - .6, t + .6, G + y, G + y + 2, .1, .16, shade(DOOR, 1.25)); frame(m, g, {0, 3.4, G, 5.4, false}, .35, .5, TR, 0); course(m, g, -2.4, 2.4, G + 5.75, cornice(.7, .7), TR); pedi(m, g, -2.4, 2.4, G + 6.6, 1.1, .6, TR); }
    else if (!lv()) frame(m, g, {0, hi * 1.25, G + 2.3, E - G - 5.6, false}, .2, .09, TR);
    flat(m, o, -ho, ho, G - 2, E, 0, shade(ST, .97)); course(m, o, -ho, ho, E - .6, cornice(.6, .5), TR, 0, 0); const Fr c = fr(a, RO, 1); slab(m, c, -.55, .55, G - 2, E - .6, -.3, .6, ST); if (i % 4 == 1) { slab(m, o, -1.9, 1.9, G - .2, G + 4.2, 0, .12, DOOR, 0, false); frame(m, o, {0, 3.8, G, 4.2, false}, .3, .3, TR, 1); } else if (!lv()) flat(m, o, -ho * .55, ho * .55, G + 7, G + 9.6, .02, VOID);
  }
  // the ends: a portal between two square towers
  for (double s : {-1.0, 1.0}) {
    const double a0 = s * A, y1 = G + 17; const Fr in = fr(a0, (RI + RO) / 2, 1); const V3 t = in.dir(s, 0, 0); const double hw = (RO - RI) / 2 + 1.5, D = 9.5; const Fr out{in.ox + t[0] * D, in.oz + t[2] * D, t[0], t[2]};   // looks away along the arc
    flat(m, Fr{in.ox, in.oz, -t[0], -t[2]}, -hw, hw, E - 1, y1 - 1.6, 0, ST);
    for (double q : {-1.0, 1.0}) { const double c = q * (hw - 5.5); for (int e = 0; e < 4; e++) { const Fr o = e == 0 ? out : out; (void)o; const double hx = 5.5, hz = D / 2 + .6; const V3 mid = out.at(c, 0, -D / 2); const double h = out.heading() + e * M_PI / 2; const Fr g = spoke(mid[0], mid[2], h, e % 2 ? hx : hz); const double W = e % 2 ? hz : hx;
        flat(m, g, -W, W, G - 2, y1, 0, ST); course(m, g, -W, W, G, {{0, 0}, {0, .35}, {1.2, .35}, {1.5, 0}}, ST, 1, 1); course(m, g, -W, W, y1 - 1.1, cornice(1.1, .8), TR, 1, 1); key(m, g, -W, W, y1 - 2.1, .7, 0); if (lv() != 2) { for (double z : {-1.0, 1.0}) pilaster(m, g, z * (W - .9), G + 1.4, y1 - 2.4, 1.3, .25, TR); } if (!lv()) frame(m, g, {0, W * 1.1, G + 3, 9, false}, .22, .1, TR); }
      const V3 mid = out.at(c, 0, -D / 2); const double hx = 5.5, hz = D / 2 + .6; const Fr g{mid[0], mid[2], out.nx, out.nz}; q4(m, g, {-hx, y1, -hz}, {hx, y1, -hz}, {hx, y1, hz}, {-hx, y1, hz}, {0, 1, 0}, ROOF, conc); }
    const double w2 = hw - 11, top = y1 - 1.6; bay(m, out, -w2, w2, G - 2, top, {0, 9.5, G, 11.5, true}, ST, &VOID, 1.4, 0, 0, 14); archi(m, out, 0, G + 11.5 - 4.75, 4.75, 5.5, .3, TR, true, 14); course(m, out, -w2, w2, top - 1.1, cornice(1.1, .8), TR); if (!lv()) for (double x : {-3.1, 0.0, 3.1}) slab(m, out, x - 1.3, x + 1.3, G, G + 4.6, -1.38, -1.25, DOOR);
    for (double q : {-1.0, 1.0}) { const V3 p = out.at(q * (w2 - 1.4), 0, .9); fluted(m, p[0], p[2], out.heading(), G - .2, top - 1.3, .85, ST, TR, true, 14); }
    q4(m, out, {-w2, top, .3}, {w2, top, .3}, {w2, top, -D}, {-w2, top, -D}, {0, 1, 0}, ROOF, conc);
  }
}
}  // namespace sfrich2
inline void palacePeristyle(MeshBuilder& out, const Fit& fit) { if (!LM_LEVEL) LM_LEVELS = 3; sfrich2::peristyle(out, [&](double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : .5; }); floodlights(out, sfrich1::palaceBeam); }
inline void palaceHall(MeshBuilder& out, const Fit& fit) { if (!LM_LEVEL) LM_LEVELS = 3; sfrich2::hall(out, [&](double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : .5; }); floodlights(out, [](const V3&, const V3&, const Rgb& c) { return Beam{c[0] > .5 ? .30 : 0.0, .15}; }); }
}  // namespace geo
