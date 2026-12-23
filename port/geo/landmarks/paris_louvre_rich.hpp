// landmarks/paris_louvre_rich.hpp — the Louvre with its carving (no TypeScript original: the plain palace is paris_louvre_palace.hpp, unchanged; its plan, wings and pavilions are taken from there).
// First the Cour Napoléon, after photographs (Wikimedia Commons, only looked at): Lefuel's portico of fluted columns with a worthy over each, the front standing back behind its terrace, pedimented windows,
// small arched ones over them, the modillion cornice, groups on the balustrade, a row of broad chimneys; the pavilions with their coupled columns, caryatids, great pediment and tall roofs. TUNE_paris_louvre_rich_RICH=0 (or `paris_louvre_rich.RICH = 0` in tune/*.conf): the old palace, stone and all.
// Every stone face is surface 1 with a kind in its uv (shaders/louvre-stone.gdshaderinc): the shader carves it. Frame of a front: x along it, -z out (rich1::Fr{0,0,0,-1}), as in louvre-palace.
#pragma once
#include "paris_louvre_palace.hpp"
#include "paris_rich_1.hpp"

namespace geo {
namespace louvre_rich {
namespace R = rich1; namespace P0 = louvre_palace_ts;
using MB = MeshBuilder; using R::C; using R::Fr; using P0::P; using P0::Gate;
TUNE(bool, RICH, true);
TUNE(double, BAY, 4.75);        // the portico's bays, m
TUNE(double, SET, 2.8);         // how far the front stands back behind the terrace, m
TUNE(double, GALLERY, 4.2);     // the portico's depth, m
TUNE(double, FLOOR, 1.15);      // its floor over the model's zero (the paving is near +1)
TUNE(double, PED, 1.55);        // the columns' pedestals, m
TUNE(double, CHIMNEYS, 7.1);    // from chimney to chimney, m
TUNE(double, MAN_H, 3.0);       // the worthies, m
constexpr double LOW = -5, T1 = 10.4, T2 = 20.6;   // the wall's foot, the terrace, the cornice's top
constexpr Rgb ST{.850, .770, .615}, TR{.875, .805, .665}, FIG{.83, .765, .635}, GL{.12, .205, .205}, IN{.62, .55, .43};
enum Kind { ASHLAR, RINCEAU, SWAG, COFFER, BOSS, CAPITAL, MOULD, FLUTE, BANDS, PLAIN };
constexpr double WIDE[10] = {1, 2, 2, 1, 1, .42, .8, 1, 1, 1};   // a module's width in its heights (tools/louvre-bake.py)
inline double TAG() { static const double t = surfaceTag("ashlar"); return t; }
inline V2 code(int k, double u, double v) { return {-(1000.0 + 64 * k) + u, v}; }
inline V3 unit(V3 n) { const double l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); return l > 1e-9 ? V3{n[0] / l, n[1] / l, n[2] / l} : V3{0, 1, 0}; }
/** a quad on a wall with the shader's code at each corner */
inline void put(MB& m, const Fr& f, C a, C b, C c, C e, C n, const Rgb& col, int k, V2 ua, V2 ub, V2 uc, V2 ue) { m.quad({{f.at(a.t, a.y, a.d), f.at(b.t, b.y, b.d), f.at(c.t, c.y, c.d), f.at(e.t, e.y, e.d)}}, unit(f.dir(n.t, n.y, n.d)), {{code(k, ua[0], ua[1]), code(k, ub[0], ub[1]), code(k, uc[0], uc[1]), code(k, ue[0], ue[1])}}, col, TAG()); }
/** plain wall: ashlar, or bossed or banded blocks; `under`: how high the ledge is that drips on it */
inline void wall(MB& m, const Fr& f, double t0, double t1, double y0, double y1, double d, int k = ASHLAR, double under = 99, const Rgb& c = ST) { if (t1 - t0 < 1e-3 || y1 - y0 < 1e-3) return; const double a = under - y0, b = under - y1; put(m, f, {t0, y0, d}, {t1, y0, d}, {t1, y1, d}, {t0, y1, d}, {0, 0, 1}, c, k, {0, a}, {0, a}, {0, b}, {0, b}); }
/** a carved band or panel: whole modules side by side; v0 v1 the part of the module's height it shows; n modules (0: as many as fit); flip: right to left */
inline void carved(MB& m, const Fr& f, double t0, double t1, double y0, double y1, double d, int k, double n = 0, double v0 = 0, double v1 = 1, const Rgb& c = TR) {
  const double H = (y1 - y0) / (v1 - v0); if (n == 0) n = std::max(.5, std::round(2 * (t1 - t0) / (H * WIDE[k])) / 2); put(m, f, {t0, y0, d}, {t1, y0, d}, {t1, y1, d}, {t0, y1, d}, {0, 0, 1}, c, k, {0, v0}, {n, v0}, {n, v1}, {0, v1});
}
/** what the tools of paris_rich_1 drew since vertex v0 becomes this stone: warm colours only (panes, lead and slate keep theirs) */
inline void dress(MB& m, size_t v0, int k = PLAIN, double under = 99, const Rgb* tone = nullptr) {
  for (size_t i = v0; i < m.vertexCount(); i++) { double* c = &m.colors[i * 4]; if (c[3] != 0 || c[2] > c[0]) continue; if (tone) for (int j = 0; j < 3; j++) c[j] = (*tone)[(size_t)j]; const V2 u = code(k, 0, std::max(0.0, under - m.positions[i * 3 + 1])); m.uvs[i * 2] = u[0]; m.uvs[i * 2 + 1] = u[1]; c[3] = TAG(); }
}
inline void slab(MB& m, const Fr& f, double t0, double t1, double y0, double y1, double d0, double d1, const Rgb& c = TR, int k = PLAIN, double under = 99) { const size_t v = m.vertexCount(); R::slab(m, f, t0, t1, y0, y1, d0, d1, c); dress(m, v, k, under); }
struct Pt { double y, d; int k = PLAIN; double v0 = 0, v1 = 1; };   // a moulding's outline from below; k v0 v1: what is carved on the piece from here to the next point
/** a moulding along a wall from t0 to t1 at height y, d further out; m0 m1: 1 where it returns round an outer corner (its return is drawn, back to `back`) */
inline void run(MB& m, const Fr& f, double t0, double t1, double y, double d, const std::vector<Pt>& p, double m0 = 0, double m1 = 0, double back = 0, const Rgb& c = TR) {
  for (size_t i = 0; i + 1 < p.size(); i++) {
    const double ya = y + p[i].y, yb = y + p[i + 1].y, da = d + p[i].d, db = d + p[i + 1].d, l = std::hypot(ya - yb, da - db); if (l < 1e-4) continue; const int k = p[i].k; const double H = l / (p[i].v1 - p[i].v0), v0 = p[i].v0, v1 = p[i].v1; auto N = [&](double L) { return std::max(.5, std::round(2 * L / (H * WIDE[k])) / 2); };
    const double n = k == PLAIN ? 0 : N(t1 - t0); auto uv = [&](double u, double v) { return k == PLAIN ? V2{0, 30} : V2{u, v}; };
    const double qa = std::max(0.0, p[i].d), qb = std::max(0.0, p[i + 1].d);   // how far past the corner
    put(m, f, {t0 - m0 * qa, ya, da}, {t1 + m1 * qa, ya, da}, {t1 + m1 * qb, yb, db}, {t0 - m0 * qb, yb, db}, {0, da - db, yb - ya}, c, k, uv(0, v0), uv(n, v0), uv(n, v1), uv(0, v1));
    for (int s = 0; s < 2; s++) if ((s ? m1 : m0) != 0 && std::fabs(yb - ya) > 1e-4 && std::max(da, db) > back + 1e-3) { const double q = s ? 1 : -1, t = s ? t1 : t0, nn = k == PLAIN ? 0 : N(std::max(.2, std::max(da, db) - back)); put(m, f, {t + q * qa, ya, da}, {t + q * qa, ya, back}, {t + q * qb, yb, back}, {t + q * qb, yb, db}, {q * (yb - ya), da - db, 0}, c, k, uv(0, v0), uv(nn, v0), uv(nn, v1), uv(0, v1)); }
  }
}
constexpr double EGG0 = .21, EGG1 = .60, LEAF0 = .61, LEAF1 = .99;
/** a fluted column, or the half of one that stands out of a wall: base, swelling shaft, a capital of leaves */
inline void column(MB& m, const Fr& f, double t, double d, double y0, double y1, double r, double half = 1.95, int n = 11, int flutes = 24) {
  const V3 o = f.at(t, 0, d); const double h0 = f.heading(), cap = r * 2.35, b = r * 1.0, yb = y0 + b, yc = y1 - cap, H = yc - yb;
  auto ring = [&](double r0, double ya, double r1, double yy, int k, double u, double v0, double v1) {
    const double sl = (r0 - r1) / std::max(.02, yy - ya); for (int i = 0; i < n; i++) { const double a0 = -half + 2 * half * i / n, a1 = -half + 2 * half * (i + 1) / n, w = u / (2 * M_PI); auto at = [&](double a, double q, double y) -> V3 { return {o[0] + std::sin(h0 + a) * q, y, o[2] + std::cos(h0 + a) * q}; }; const size_t v = m.normals.size();
      m.quad({{at(a0, r0, ya), at(a1, r0, ya), at(a1, r1, yy), at(a0, r1, yy)}}, unit({std::sin(h0 + (a0 + a1) / 2), sl, std::cos(h0 + (a0 + a1) / 2)}), {{code(k, a0 * w, v0), code(k, a1 * w, v0), code(k, a1 * w, v1), code(k, a0 * w, v1)}}, TR, TAG());
      for (int j = 0; j < 4; j++) { const double a = h0 + (j == 0 || j == 3 ? a0 : a1); const V3 q = unit({std::sin(a), sl, std::cos(a)}); for (int e = 0; e < 3; e++) m.normals[v + (size_t)(j * 3 + e)] = q[(size_t)e]; } } };
  slab(m, f, t - r * 1.42, t + r * 1.42, y0, y0 + b * .34, d - r * 1.42, d + r * 1.42);
  const double B[5][2] = {{1.38, .34}, {1.40, .50}, {1.15, .68}, {1.24, .84}, {1.02, 1.0}}; for (int i = 0; i < 4; i++) ring(r * B[i][0], y0 + b * B[i][1], r * B[i + 1][0], y0 + b * B[i + 1][1], PLAIN, 0, 30, 30);
  ring(r, yb, r * .985, yb + H * .36, FLUTE, flutes, H, H * .64); ring(r * .985, yb + H * .36, r * .86, yc, FLUTE, flutes, H * .64, 0);
  const double K[5][2] = {{.90, 0}, {.98, .34}, {1.06, .62}, {1.24, .84}, {1.40, .90}}; for (int i = 0; i < 4; i++) ring(r * K[i][0], yc + cap * K[i][1], r * K[i + 1][0], yc + cap * K[i + 1][1], CAPITAL, 8, K[i][1] / .9 * .99, K[i + 1][1] / .9 * .99);
  slab(m, f, t - r * 1.46, t + r * 1.46, y1 - cap * .11, y1, d - r * 1.46, d + r * 1.46);
  for (double s : {-1.0, 1.0}) { const Fr g = f.move(t + s * r * 1.20, d + r * 1.20); const V3 p = g.at(0, 0, 0); const size_t v = m.vertexCount(); R::turned(m, p[0], p[2], {{.02, y1 - cap * .42}, {r * .20, y1 - cap * .30}, {r * .22, y1 - cap * .19}, {r * .12, y1 - cap * .10}}, 6, TR); dress(m, v); }   // the horns
}
/** a small far-off figure: a trunk, a head, two arms; about 110 triangles, 1 m tall, facing +z */
inline MB putto(int kind) {
  MB m; const double s = kind ? .05 : -.04; R::limb(m, {{{0, 0, .02}, .13, .11}, {{s * .4, .24, .03}, .12, .10}, {{s, .48, .01}, .11, .09}, {{s * .6, .68, 0}, .13, .085}, {{0, .80, 0}, .05, .05}, {{0, .90, .01}, .07, .08}, {{0, 1, 0}, .02, .02}}, 6, FIG);
  for (double q : {-1.0, 1.0}) { const double up = (q > 0) == (kind > 0) ? .22 : -.14; R::limb(m, {{{q * .12, .70, 0}, .04, .04}, {{q * .24, .68 + up * .5, .06}, .035, .035}, {{q * .30, .68 + up * 1.4, .12}, .03, .03}}, 4, FIG); } return m;
}
struct Cast { MB man[3], small[2]; R::hdv::Kit kit; int next = 0; Cast() { for (int i = 0; i < 3; i++) man[i] = R::person(i, FIG); for (int i = 0; i < 2; i++) small[i] = putto(i); } };
inline void figure(MB& m, Cast& k, const Fr& f, double t, double y, double d, double h, bool tiny = false) { const V3 p = f.at(t, y, d); const int i = k.next++; const size_t v = m.vertexCount(); R::stamp(m, tiny ? k.small[(size_t)(i & 1)] : k.man[(size_t)(R::rnd(i, 3) * 2.999)], p[0], y, p[2], f.heading() + (R::rnd(i, 5) - .5) * .7, h * (.95 + .1 * R::rnd(i, 7))); dress(m, v); }
/** the balustrade up there: square balusters, nobody stands beside them */
inline void rail(MB& m, const Fr& f, double t0, double t1, double y, double h, double d, int piers) {
  slab(m, f, t0, t1, y, y + h * .2, d - .2, d + .16); slab(m, f, t0, t1, y + h * .84, y + h, d - .22, d + .18); const double s = (t1 - t0) / piers;
  for (int i = 0; i <= piers; i++) { const double t = t0 + s * i; slab(m, f, t - .34, t + .34, y, y + h * 1.06, d - .26, d + .24); if (i == piers) break; const int n = std::max(1, (int)std::lround((s - .7) / .40)); for (int j = 0; j < n; j++) { const double u = t + .34 + (s - .68) * (j + .5) / n; for (int q = 0; q < 3; q++) { const double a = q * 2 * M_PI / 3, b = a + 2 * M_PI / 3, r = .125; put(m, f, {u + std::sin(a) * r, y + h * .2, d + std::cos(a) * r}, {u + std::sin(b) * r, y + h * .2, d + std::cos(b) * r}, {u + std::sin(b) * r * .6, y + h * .84, d + std::cos(b) * r * .6}, {u + std::sin(a) * r * .6, y + h * .84, d + std::cos(a) * r * .6}, {std::sin((a + b) / 2), 0, std::cos((a + b) / 2)}, TR, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); } } }
}
/** a bay of wall with an opening in it (paris_rich_1's), its stone dressed */
inline void hole(MB& m, const Fr& f, double t0, double t1, double y0, double y1, const R::Op& o, double deep, bool glass, double under, int k = ASHLAR, int n = 10) { const size_t v = m.vertexCount(); R::bay(m, f, t0, t1, y0, y1, o, ST, glass ? &GL : nullptr, deep, 0, 0, n); dress(m, v, k, under); }
/** the moulded ring of an arch, eggs round it, a leafy keystone */
inline void archivolt(MB& m, const Fr& f, double t, double sp, double r0, double r1, double d, int n, bool eggs, bool key) {
  const double H = (r1 - r0) / (EGG1 - EGG0), per = std::max(1.0, std::round(2 * M_PI * (r0 + r1) / 2 / (H * .8))) / 1; const size_t v = m.vertexCount(); R::archi(m, f, t, sp, r0, r1, d, TR, false, n); dress(m, v);
  if (eggs) for (int i = 0; i < n; i++) { const double p = M_PI * i / n, q = M_PI * (i + 1) / n; put(m, f, {t - std::cos(p) * r0, sp + std::sin(p) * r0, d + .012}, {t - std::cos(q) * r0, sp + std::sin(q) * r0, d + .012}, {t - std::cos(q) * r1, sp + std::sin(q) * r1, d + .012}, {t - std::cos(p) * r1, sp + std::sin(p) * r1, d + .012}, {0, 0, 1}, TR, MOULD, {per * i / n, EGG0}, {per * (i + 1) / n, EGG0}, {per * (i + 1) / n, EGG1}, {per * i / n, EGG1}); }
  if (key) { const double w = r0 * .16, y0 = sp + r0 * .93, y1 = sp + r1 + .16; slab(m, f, t - w, t + w, y0, y1, 0, d + .16); put(m, f, {t - w * .92, y0, d + .165}, {t + w * .92, y0, d + .165}, {t + w * .92, y1, d + .24}, {t - w * .92, y1, d + .24}, {0, -.1, 1}, TR, CAPITAL, {-.45, .02}, {.45, .02}, {.45, .66}, {-.45, .66}); }
}
/** foliage in the corner between an arch and its column */
inline void spandrel(MB& m, const Fr& f, double t, double side, double w, double sp, double r, double top, double d) {
  const int n = 6; const double H = top - sp, W = 2 * H; auto lo = [&](double x) { return sp + (x < r ? std::sqrt(r * r - x * x) : 0) + .05; };
  for (int i = 0; i < n; i++) { const double a = .32 + (w - .32) * i / n, b = .32 + (w - .32) * (i + 1) / n, ya = std::min(lo(a), top - .02), yb = std::min(lo(b), top - .02); auto uv = [&](double x, double y) { return V2{(w - x) / W + .02, (y - sp) / H}; }; put(m, f, {t + side * a, ya, d}, {t + side * b, yb, d}, {t + side * b, top, d}, {t + side * a, top, d}, {0, 0, 1}, TR, RINCEAU, uv(a, ya), uv(b, yb), uv(b, top), uv(a, top)); }
}
/** architrave, carved frieze, cornice on its modillions, from y up: h high, `out` proud of d */
inline void entablature(MB& m, const Fr& f, double t0, double t1, double y, double h, double d, double out, double m0, double m1, double pitch, double back = 0) {
  const double a = h * .20, z = h * .56; run(m, f, t0, t1, y, d, {{0, back - d}, {0, 0}, {a * .42, 0}, {a * .42, .035}, {a * .80, .035}, {a * .80, .06, MOULD, LEAF0, LEAF1}, {a, .10}, {a, 0}}, m0, m1, back);
  run(m, f, t0, t1, y + a, d, {{0, 0, RINCEAU}, {z - a, 0}}, m0, m1, back);
  run(m, f, t0, t1, y + z, d, {{0, 0}, {0, .05, MOULD, EGG0, EGG1}, {h * .075, .15}, {h * .075, out * .22}, {h * .20, out * .22}, {h * .20, out * .82}, {h * .29, out * .84}, {h * .29, out * .84, MOULD, LEAF0, LEAF1}, {h * .39, out}, {h * .44, out}, {h * .44, back - d}}, m0, m1, back);
  const double T0 = t0 - m0 * out * .8, T1 = t1 + m1 * out * .8; const int n = std::max(1, (int)std::lround((T1 - T0) / pitch)); for (int i = 0; i < n; i++) { const double t = T0 + (T1 - T0) * (i + .5) / n, w = pitch * .19; slab(m, f, t - w, t + w, y + z + h * .10, y + z + h * .20, d + out * .2, d + out * .74); }
}
/** one bay of the front that stands back: the tall window with its pediment, the small arched one over it. y from the terrace up */
inline void upper(MB& m, const Fr& g, double t, double a, double b, bool round) {
  const R::Op w{t, 1.55, 11.75, 3.15, false}, s{t, 1.12, 17.35, 1.70, true}; const double yS = 16.45;
  hole(m, g, a, b, T1 - .1, yS, w, .46, true, yS); size_t v = m.vertexCount(); R::frame(m, g, w, .20, .10, TR, 0); dress(m, v);
  for (double q : {-1.0, 1.0}) { const double c = t + q * 1.18; slab(m, g, c - .13, c + .13, 13.75, 15.32, 0, .12); put(m, g, {c - .13, 13.75, .13}, {c + .13, 13.75, .13}, {c + .13, 15.32, .36}, {c - .13, 15.32, .36}, {0, -.15, 1}, TR, CAPITAL, {-.45, .02}, {.45, .02}, {.45, .66}, {-.45, .66}); for (double e : {-1.0, 1.0}) put(m, g, {c + e * .13, 13.75, .12}, {c + e * .13, 15.32, .12}, {c + e * .13, 15.32, .36}, {c + e * .13, 13.75, .13}, {e, 0, 0}, TR, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); }   // the brackets
  carved(m, g, t - 1.0, t + 1.0, 15.02, 15.32, .06, RINCEAU); run(m, g, t - 1.42, t + 1.42, 15.32, 0, {{0, .10, MOULD, EGG0, EGG1}, {.10, .30}, {.10, .42}, {.20, .46}, {.20, 0}}, 1, 1); v = m.vertexCount(); R::pedi(m, g, t - 1.80, t + 1.80, 15.54, .82, .46, TR, round, .14); dress(m, v);
  carved(m, g, t - .78, t + .78, 10.72, 11.52, .05, SWAG, 1);
  run(m, g, a, b, yS, 0, {{0, 0}, {0, .05, MOULD, EGG0, EGG1}, {.16, .16}, {.16, .24}, {.32, .26}, {.36, 0}});
  hole(m, g, a, b, yS + .36, 19.15, s, .40, true, 19.15); archivolt(m, g, t, 17.35 + 1.70 - .56, .56, .80, .08, 6, false, true); v = m.vertexCount(); R::slab(m, g, t - .82, t + .82, 17.17, 17.35, 0, .16, TR); dress(m, v);
}
/** what of a front is seen: spans of it, and the gates cut through it */
struct Front { std::vector<std::pair<double, double>> seen; };
/** Lefuel's front on the Cour Napoléon, t from 0 to L */
inline void napoleon(MB& m, Cast& k, double L, const std::vector<Gate>& gates, double D, const Front& w, bool statues) {
  const Fr f{0, 0, 0, -1}, g = f.move(0, -SET); double at = 0;
  auto hidden = [&](double a, double b) { if (b - a < .05) return; MB p; std::vector<Gate> gs; for (const Gate& q : gates) if (q.x > a - 3 && q.x < b + 3) gs.push_back({q.x - a, q.w, q.crown}); P0::ground(p, b - a, T1, gs, D, {}, ST); wall(p, f, 0, b - a, T1, T2, -SET); const size_t v = m.vertexCount(); P0::into(m, p, {a, 0}, 1, 0); dress(m, v); };   // behind a pavilion: the wall and the ways through it
  for (const auto& s : w.seen) {
    hidden(at, s.first); at = s.second; const double E = 1.35, a = s.first + E, b = s.second - E, r = .40, dc = .34, yA = 8.10; const int n = std::max(1, (int)std::lround((b - a) / BAY)); const double B = (b - a) / n, aw = std::min(3.0, B - 1.72), sp = 7.56 - aw / 2, back = -GALLERY;
    for (int e = 0; e < 2; e++) {   // the end piers: banded below, bossed and worm-eaten above
      const double t0 = e ? b : s.first, t1 = e ? s.second : a; wall(m, f, t0, t1, LOW, yA, .16, BANDS, yA); for (double q : {t0, t1}) put(m, f, {q, LOW, .16}, {q, yA, .16}, {q, yA, back}, {q, LOW, back}, {q == t0 ? -1.0 : 1.0, 0, 0}, ST, BANDS, {0, 13}, {0, 0}, {0, 0}, {0, 13}); wall(m, g, t0, t1, T1 - .1, 19.15, .12, BOSS, 19.15); for (double q : {t0, t1}) put(m, g, {q, T1, 0}, {q, 19.15, 0}, {q, 19.15, .12}, {q, T1, .12}, {q == t0 ? -1.0 : 1.0, 0, 0}, ST, PLAIN, {0, 9}, {0, 0}, {0, 0}, {0, 9});
      put(m, f, {e ? t1 : t0, yA, .16}, {e ? t1 : t0, T1, .16}, {e ? t1 : t0, T1, -SET}, {e ? t1 : t0, yA, -SET}, {e ? 1.0 : -1.0, 0, 0}, ST, ASHLAR, {0, 9}, {0, 9}, {0, 9}, {0, 9});
    }
    // the portico: arches, their coffered undersides, the floor, the ceiling, the wall behind with its windows
    for (int i = 0; i < n; i++) {
      const double t0 = a + B * i, t1 = t0 + B, t = (t0 + t1) / 2, h = aw / 2; wall(m, f, t0, t1, LOW, FLOOR, 0); hole(m, f, t0, t1, FLOOR, yA, {t, aw, FLOOR, 7.56 - FLOOR, true}, .95, false, yA);
      for (double q : {-1.0, 1.0}) { const double e = t + q * h; slab(m, f, std::min(e - q * .06, q < 0 ? t0 : t1), std::max(e - q * .06, q < 0 ? t0 : t1), sp - .34, sp - .20, -.97, .06); slab(m, f, std::min(e - q * .12, q < 0 ? t0 : t1), std::max(e - q * .12, q < 0 ? t0 : t1), sp - .20, sp, -.99, .12); spandrel(m, f, t, q, B / 2, sp, h + .42, yA - .06, .03); }
      const int N = 10; const double nc = std::round(M_PI * h / .86); for (int j = 0; j < N; j++) { const double p = M_PI * j / N, q = M_PI * (j + 1) / N, R1 = h - .015; put(m, f, {t - std::cos(p) * R1, sp + std::sin(p) * R1, -.90}, {t - std::cos(p) * R1, sp + std::sin(p) * R1, -.05}, {t - std::cos(q) * R1, sp + std::sin(q) * R1, -.05}, {t - std::cos(q) * R1, sp + std::sin(q) * R1, -.90}, {std::cos((p + q) / 2), -std::sin((p + q) / 2), 0}, TR, COFFER, {nc * j / N, 0}, {nc * j / N, 1}, {nc * (j + 1) / N, 1}, {nc * (j + 1) / N, 0}); }
      archivolt(m, f, t, sp, h, h + .36, .09, N, true, true);
      { const size_t v = m.vertexCount(); R::balus(m, f, t - h - .1, t + h + .1, FLOOR, .98, -.35, TR, 9, .42); dress(m, v); }
      const Fr in = f.move(0, back); hole(m, in, t0, t1, FLOOR, yA, {t, 1.7, FLOOR + .5, 4.4, true}, .3, true, yA); archivolt(m, in, t, FLOOR + 4.9 - .85, .85, 1.08, .07, 8, false, false);
    }
    put(m, f, {s.first, FLOOR, .3}, {s.second, FLOOR, .3}, {s.second, FLOOR, back}, {s.first, FLOOR, back}, {0, 1, 0}, IN, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); put(m, f, {s.first, yA - .06, 0}, {s.second, yA - .06, 0}, {s.second, yA - .06, back}, {s.first, yA - .06, back}, {0, -1, 0}, ST, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); wall(m, f, s.first, s.second, LOW, FLOOR, .3);
    // its order: a column on every pier, the entablature broken forward over it, a pedestal, a worthy
    const double H = T1 - yA, out = .52, bw = .56, dr = dc + r * 1.02; double from = s.first;
    for (int i = 0; i <= n; i++) {
      const double t = a + B * i; slab(m, f, t - .72, t + .72, LOW, FLOOR + PED, 0, dc + .72, TR, PLAIN); run(m, f, t - .72, t + .72, FLOOR + PED, dc + .72, {{0, 0}, {0, .05}, {.07, .05}, {.12, 0}, {.12, -1.06}}, 1, 1); column(m, f, t, dc, FLOOR + PED + .12, yA, r);
      entablature(m, f, from, t - bw, yA, H, .16, out, 0, 0, .56); entablature(m, f, t - bw, t + bw, yA, H, dr, out, 1, 1, .56, .1); from = t + bw;
      if (statues) { slab(m, f, t - .58, t + .58, T1 - .02, T1 + .14, dr - .66, dr + .50); slab(m, f, t - .50, t + .50, T1 + .14, T1 + .62, dr - .58, dr + .42); run(m, f, t - .50, t + .50, T1 + .62, dr + .42, {{0, 0}, {.03, .06}, {.10, .06}, {.10, -1.0}}, 1, 1, dr - .58); figure(m, k, f, t, T1 + .72, dr - .08, MAN_H); }
    }
    entablature(m, f, from, s.second, yA, H, .16, out, 0, 0, .56);
    put(m, f, {s.first, T1, .17}, {s.second, T1, .17}, {s.second, T1 + .06, -SET}, {s.first, T1 + .06, -SET}, {0, 1, 0}, ST, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30});
    // the front behind the terrace
    for (int i = 0; i < n; i++) upper(m, g, a + B * (i + .5), a + B * i, a + B * (i + 1), false);
    run(m, g, s.first, s.second, 16.45, .121, {{0, -.05}, {0, .05}, {.16, .10}, {.30, .12}, {.36, -.12}}); entablature(m, g, s.first, s.second, 19.15, T2 - 19.15, .02, .82, 0, 0, .62); rail(m, g, s.first, s.second, T2, 1.05, .34, n);
    if (statues) for (int i = 1; i < n; i += 2) for (double q : {-.42, .42}) figure(m, k, g, a + B * i + q, T2 + 1.1, .32, 1.55, true);
  }
  hidden(at, L);
}

/** a broad chimney stack with a rounded cap, its middle t along and d out */
inline void stack(MB& m, const Fr& f, double t, double d, double w, double dep, double y0, double y1) {
  for (int k = 0; k < 4; k++) { const double hw = (k % 2 ? dep : w) / 2, hd = (k % 2 ? w : dep) / 2, h = f.heading() + k * M_PI / 2; const V3 o = f.at(t, 0, d); const Fr g = R::spoke(o[0], o[2], h, hd); wall(m, g, -hw, hw, y0, y1, 0, ASHLAR, y1); run(m, g, -hw, hw, y1 - .62, 0, {{0, 0}, {.06, .07}, {.12, .07}, {.18, 0}}, 1, 1); run(m, g, -hw, hw, y1 - .12, 0, {{0, .04, MOULD, EGG0, EGG1}, {.14, .16}, {.14, .24}, {.30, .28}, {.30, 0}}, 1, 1);
    if (k % 2 == 0) for (int i = 0; i < 6; i++) { const double p = M_PI * i / 6, q = M_PI * (i + 1) / 6, r = hw * .86, e = .42, y = y1 + .18; put(m, g, {-std::cos(p) * r, y, 0}, {-std::cos(q) * r, y, 0}, {-std::cos(q) * r, y + std::sin(q) * r * e, 0}, {-std::cos(p) * r, y + std::sin(p) * r * e, 0}, {0, 0, 1}, TR, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); if (k == 0) put(m, g, {-std::cos(p) * r, y + std::sin(p) * r * e, 0}, {-std::cos(q) * r, y + std::sin(q) * r * e, 0}, {-std::cos(q) * r, y + std::sin(q) * r * e, -dep}, {-std::cos(p) * r, y + std::sin(p) * r * e, -dep}, {-std::cos((p + q) / 2) * e, std::sin((p + q) / 2), 0}, TR, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); } }
}

// ---------------------------------------------------------------- the pavilions
constexpr double yB = T1 + 1.15, yC = 15.75, yD = 17.25, yE = 19.15, yF = 21.0;   // the second order: its foot, its entablature; the low storey over it; the great cornice
struct Lay { double hw = 0; std::vector<double> bays, pairs; double corner = 0, mid = 2.6, side = 2.2; };   // half width; the openings' middles, the coupled columns' (both signs); where the banded corner begins; arch widths
/** two storeys of coupled columns, a low storey, the great cornice. gates: arches that go `deep` through */
inline void order(MB& m, Cast& k, const Fr& f, const Lay& w, const std::vector<double>& gates, double deep) {
  std::vector<double> c = w.bays; for (double g : gates) { bool in = false; for (double& b : c) if (std::fabs(b - g) < 2.2) { b = g; in = true; } if (!in) c.push_back(g); } std::sort(c.begin(), c.end());
  const double r = .36, d0 = .30, D1 = d0 + r * 1.15, yA = 8.10, H = T1 - yA; auto gate = [&](double x) { for (double g : gates) if (std::fabs(g - x) < .1) return true; return false; };
  for (double s : {-1.0, 1.0}) {   // the banded corners
    const double a = std::min(s * w.corner, s * w.hw), b = std::max(s * w.corner, s * w.hw); wall(m, f, a, b, LOW, yA, .14, BANDS, yA); wall(m, f, a, b, T1, yC, .14, BANDS, yC); wall(m, f, a, b, yD, yE, .14, BANDS, yE); for (const auto& y : {std::array<double, 2>{LOW, yA}, {T1, yC}, {yD, yE}}) put(m, f, {s * w.corner, y[0], 0}, {s * w.corner, y[1], 0}, {s * w.corner, y[1], .14}, {s * w.corner, y[0], .14}, {-s, 0, 0}, ST, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30});
  }
  for (size_t i = 0; i < c.size(); i++) {
    const double t = c[i], a = i ? (c[i - 1] + t) / 2 : -w.hw, b = i + 1 < c.size() ? (t + c[i + 1]) / 2 : w.hw; const bool g = gate(t), mid = std::fabs(t) < 1; const double aw = g ? 4.4 : mid ? w.mid + .4 : w.side, sill = g || mid ? LOW : FLOOR + .3, sp = 7.62 - aw / 2; if (sill > LOW) wall(m, f, a, b, LOW, sill, 0, ASHLAR, yA);
    if (g || mid || w.side > 2.5) { hole(m, f, a, b, sill, yA, {t, aw, sill, 7.62 - sill, true}, g ? deep : .8, !g, yA); archivolt(m, f, t, sp, aw / 2, aw / 2 + .32, .10, 10, true, true); }
    else { hole(m, f, a, b, sill, 5.2, {t, 1.7, sill, 4.7 - sill, false}, .5, true, yA); wall(m, f, a, b, 5.2, yA, 0, ASHLAR, yA); size_t v = m.vertexCount(); R::frame(m, f, {t, 1.7, sill, 4.7 - sill, false}, .2, .1, TR, 1); dress(m, v); const Fr o = f; const V3 n = f.dir(0, 0, 1); v = m.vertexCount(); for (int j = 0; j < 12; j++) { const double p = j * M_PI / 6, q = p + M_PI / 6; auto P = [&](double e, double z, double x) { return o.at(t + std::cos(e) * z, 6.5 + std::sin(e) * z, x); }; m.quad({{P(p, .62, .12), P(q, .62, .12), P(q, .95, .12), P(p, .95, .12)}}, n, {{code(MOULD, j * .8, EGG0), code(MOULD, j * .8 + .8, EGG0), code(MOULD, j * .8 + .8, EGG1), code(MOULD, j * .8, EGG1)}}, TR, TAG()); m.quad({{P(p, .95, 0), P(q, .95, 0), P(q, .95, .12), P(p, .95, .12)}}, f.dir(std::cos(p + .26), std::sin(p + .26), 0), UVQ, TR, 0); } dress(m, v); if (true) for (int j = 0; j < 6; j++) { const double p = j * M_PI / 3; m.quad({{o.at(t, 6.5, .02), o.at(t + std::cos(p) * .63, 6.5 + std::sin(p) * .63, .02), o.at(t + std::cos(p + M_PI / 6) * .63, 6.5 + std::sin(p + M_PI / 6) * .63, .02), o.at(t + std::cos(p + M_PI / 3) * .63, 6.5 + std::sin(p + M_PI / 3) * .63, .02)}}, n, UVQ, Rgb{.05, .055, .065}, surfaceTag("metal")); } }
    // the first floor and the low storey
    if (mid) { hole(m, f, a, b, T1, yC, {t, 2.6, yB, 3.75, true}, .5, true, yC); archivolt(m, f, t, yB + 3.75 - 1.3, 1.3, 1.62, .1, 8, true, false); slab(m, f, t - 1.7, t + 1.7, yB - .2, yB, 0, .3); carved(m, f, t - 1.5, t + 1.5, T1 + .15, yB - .25, .05, SWAG, 1); }
    else { const R::Op o{t, 1.55, yB + .1, 3.0, false}; hole(m, f, a, b, T1, yC, o, .5, true, yC); const size_t v = m.vertexCount(); R::frame(m, f, o, .2, .1, TR, 0); R::pedi(m, f, t - 1.3, t + 1.3, yB + 3.5, .62, .36, TR, false, .12); dress(m, v); carved(m, f, t - .9, t + .9, T1 + .15, yB - .15, .05, SWAG, 1); }
    hole(m, f, a, b, yD, yE, {t, 1.25, yD + .25, 1.35, mid}, .4, true, yE); { const size_t v = m.vertexCount(); if (!mid) R::frame(m, f, {t, 1.25, yD + .25, 1.35, false}, .16, .08, TR, 0); dress(m, v); }
  }
  for (double p : w.pairs) carved(m, f, p - .72, p + .72, yD + .35, yE - .2, .06, SWAG, 1);
  // the orders: pedestals, columns in pairs, the entablatures broken forward over them, groups on top
  std::vector<double> ps = w.pairs; std::sort(ps.begin(), ps.end()); const double e = .45, half = 1.02; double x0 = -w.hw;
  auto belts = [&](double a, double b, double out, bool L, bool Rr) { entablature(m, f, a, b, yA, H, out, .5, L, Rr, .56, L && Rr && out > .5 ? .1 : 0); entablature(m, f, a, b, yC, yD - yC, out, .42, L, Rr, .50, L && Rr && out > .5 ? .1 : 0); };
  for (double p : ps) {
    belts(x0, p - half, .16, x0 < -w.hw + .01, false); belts(p - half, p + half, D1 + .12, true, true); x0 = p + half;
    slab(m, f, p - half, p + half, LOW, FLOOR + PED, 0, d0 + .62); run(m, f, p - half, p + half, FLOOR + PED, d0 + .62, {{0, 0}, {0, .05}, {.07, .05}, {.12, 0}, {.12, -.9}}, 1, 1); slab(m, f, p - half, p + half, T1, yB, 0, d0 + .62); run(m, f, p - half, p + half, yB - .1, d0 + .62, {{0, 0}, {0, .05}, {.06, .05}, {.10, 0}, {.10, -.9}}, 1, 1); put(m, f, {p - .8, T1 + .15, d0 + .63}, {p + .8, T1 + .15, d0 + .63}, {p + .8, yB - .2, d0 + .63}, {p - .8, yB - .2, d0 + .63}, {0, 0, 1}, TR, RINCEAU, {0, 0}, {1, 0}, {1, 1}, {0, 1});
    for (double q : {-e, e}) { column(m, f, p + q, d0, FLOOR + PED + .12, yA, r, 1.95, 9, 20); column(m, f, p + q, d0, yB, yC, r * .86, 1.95, 9, 20); }
    figure(m, k, f, p, yD, .62, 1.9); for (double q : {-.6, .6}) figure(m, k, f, p + q, yD, .55, 1.35, true);
  }
  belts(x0, w.hw, .16, false, true); entablature(m, f, -w.hw, w.hw, yE, yF - yE, .02, .95, 1, 1, .62);
}
/** a plain flank of a pavilion: ashlar between banded corners, a window on each storey now and then, the same belts */
inline void flank(MB& m, const Fr& f, double hw) {
  const int n = std::max(1, (int)std::lround((2 * hw - 3) / 5.4)); const double a = -hw + 1.5, B = (2 * hw - 3) / n; for (double s : {-1.0, 1.0}) wall(m, f, std::min(s * hw, s * (hw - 1.5)), std::max(s * hw, s * (hw - 1.5)), LOW, yE, .12, BANDS, yE);
  for (int i = 0; i < n; i++) { const double t0 = a + B * i, t1 = t0 + B, t = (t0 + t1) / 2; wall(m, f, t0, t1, LOW, FLOOR + .6, 0); hole(m, f, t0, t1, FLOOR + .6, 8.1, {t, 1.9, FLOOR + .6, 4.9, true}, .4, true, 8.1); archivolt(m, f, t, FLOOR + 5.5 - .95, .95, 1.2, .08, 6, false, true); hole(m, f, t0, t1, 8.1, yD, {t, 1.55, yB + .1, 3.0, false}, .4, true, yD); hole(m, f, t0, t1, yD, yE, {t, 1.25, yD + .25, 1.35, false}, .4, true, yE); const size_t v = m.vertexCount(); R::frame(m, f, {t, 1.55, yB + .1, 3.0, false}, .2, .1, TR, 0); R::pedi(m, f, t - 1.3, t + 1.3, yB + 3.5, .62, .36, TR, false, .12); dress(m, v); }
  entablature(m, f, -hw, hw, 8.1, T1 - 8.1, .14, .5, 1, 1, .56); run(m, f, -hw, hw, yD - .4, 0, {{0, 0}, {0, .05, MOULD, EGG0, EGG1}, {.16, .16}, {.16, .24}, {.32, .26}, {.36, 0}}, 1, 1); entablature(m, f, -hw, hw, yE, yF - yE, .02, .95, 1, 1, .62);
}
/** Sully, Richelieu, Denon: the orders, the storey of caryatids under the great pediment, the square dome between its chimneys */
inline void topStorey(MB& m, Cast& k, const Fr& f, double hw) {   // f: the face of the storey
  const double y0 = yF, y1 = 28.3, y2 = 30.0; const double X[3] = {-hw * .62, 0, hw * .62}; for (int i = 0; i < 3; i++) { const double a = i ? (X[i - 1] + X[i]) / 2 : -hw, b = i < 2 ? (X[i] + X[i + 1]) / 2 : hw; hole(m, f, a, b, y0 - .3, y1, {X[i], 2.1, y0 + 1.5, 4.9, true}, .5, true, y1); archivolt(m, f, X[i], y0 + 6.4 - 1.05, 1.05, 1.38, .10, 8, true, true); slab(m, f, X[i] - 1.4, X[i] + 1.4, y0 + 1.3, y0 + 1.5, 0, .3); carved(m, f, X[i] - 1.2, X[i] + 1.2, y0 + .3, y0 + 1.2, .05, SWAG, 1); }
  for (double p : {-hw + .95, X[0] / 2, X[2] / 2, hw - .95}) { slab(m, f, p - .95, p + .95, y0 - .2, y0 + 1.4, 0, .95); run(m, f, p - .95, p + .95, y0 + 1.4, .95, {{0, .02}, {.05, .08}, {.14, .08}, {.14, -.95}}, 1, 1); for (double q : {-.46, .46}) figure(m, k, f, p + q, y0 + 1.54, .52, 4.35); entablature(m, f, p - 1.0, p + 1.0, y1 - .75, .75, .85, .16, 1, 1, .5, .1); }
  entablature(m, f, -hw, hw, y1, y2 - y1, .55, .75, 1, 1, .62);
  const size_t v = m.vertexCount(); R::pedi(m, f, -hw - 1.1, hw + 1.1, y2 + .05, hw * .40, 1.25, TR, false, .45); dress(m, v); const double h = hw * .40 - .75; for (double s : {-1.0, 1.0}) put(m, f, {s * .1, y2 + .2, .47}, {s * (hw - .9), y2 + .2, .47}, {s * .1, y2 + .2 + h, .47}, {s * .1, y2 + .2 + h, .47}, {0, 0, 1}, TR, RINCEAU, {0, 0}, {1.2, 0}, {0, .95}, {0, .95});
  for (int i = -4; i <= 4; i++) { const double t = i * hw * .15, a = 1 - std::fabs(t) / hw; figure(m, k, f, t, y2 + .15, .70, std::max(.8, h * a * .92), i != 0); }   // the pediment's people
}
inline void grand(MB& out, Cast& k, const P& at, const P& dir, const P0::PavOpts& o) {
  MB q; const double hw = o.hw, d = o.d, T = 1.3, tw = 10.6; Lay w; w.hw = hw; w.mid = 3.4; w.side = 2.7; w.bays = {-6.75, 0, 6.75}; w.pairs = {-10.35, -3.25, 3.25, 10.35}; w.corner = 11.6; if (hw > 16) { w.bays.push_back(-13.5); w.bays.push_back(13.5); w.corner = 15.6; }
  auto front = [&](const std::vector<double>& gates) { const Fr f{0, 0, 0, -1}; order(q, k, f, w, gates, d / 2 + .05); topStorey(q, k, f.move(0, -T), tw); SignSpec ss; ss.type = "flat"; ss.text = o.name; ss.h = 0.34; ss.w = 4.0; ss.face = "roman"; ss.colour = Rgb{0.42, 0.34, 0.2}; ss.tracking = 0.2; ss.lit = "none"; sign(q, ss, signPoint(0, 15.98, -.21, SIGN_PI));
    if (o.clock) { ClockOpts co; co.dial = Rgb{0.1, 0.1, 0.11}; co.rim = Rgb{0.78, 0.62, 0.28}; co.marks = Rgb{0.85, 0.72, 0.4}; co.hands = Rgb{0.85, 0.72, 0.4}; clockFace(q, 0, yD + 1.05, -.24, 0, -1, .92, co); } };
  front(o.gates); { MB b; std::swap(b, q); if (o.both) { std::vector<double> g; for (double x : o.gates) g.push_back(-x); front(g); } else { const Fr f{0, 0, 0, -1}; std::vector<Gate> gs; for (double x : o.gates) gs.push_back({hw - x, 4.4, 7.62}); MB p; P0::ground(p, 2 * hw, yF, gs, d, {}, ST); P0::into(q, p, {-hw, 0}, 1, 0); const size_t v = 0; dress(q, v); (void)f; } std::swap(b, q); P0::into(q, b, {0, d}, -1, 0); }
  for (double s : {-1.0, 1.0}) { flank(q, Fr{s * hw, d / 2, s, 0}, d / 2); const Fr f{s * tw, d / 2, s, 0}; const double h = d / 2 - T; wall(q, f, -h, h, yF - .3, 28.3, 0, ASHLAR, 28.3); entablature(q, f, -h, h, 28.3, 1.7, .02, .8, 1, 1, .62); stack(q, f, 0, -1.6, 2.6, 1.6, 30, 30.6 + P0::DOME_H * .86); }
  block(q, -hw + .03, hw - .03, .03, d - .03, yF - .2, yF - .02, P0::LEAD); const double cz = d / 2, top = 30.6 + P0::DOME_H - .3; palaces::squareDome(q, 0, cz, 30.0, 9.8, P0::DOME_H + .5, P0::SLATE, 8, d / 2 - T - .3);
  for (const auto& g : {std::array<double, 4>{-3.2, -2.2, 3.2, -2.2}, {3.2, -2.2, 3.2, 2.2}, {3.2, 2.2, -3.2, 2.2}, {-3.2, 2.2, -3.2, -2.2}}) R::hdv::crest(q, k.kit, {g[0], top, cz + g[1]}, {g[2], top, cz + g[3]}, 1.1);
  if (o.flag) { const double y = 30.6 + P0::DOME_H; prism(q, 0, cz, y - .5, y + 7.5, .07, 4, P0::DARK, FIXED); const std::array<Rgb, 3> C3 = {hex("#1d3f8c"), hex("#eeeeee"), hex("#c8202f")}; for (int i = 0; i < 3; i++) for (double s : {-1.0, 1.0}) q.quad({{{.05 + i * .75, y + 5.2, cz}, {.8 + i * .75, y + 5.3, cz}, {.8 + i * .75, y + 7.1, cz}, {.05 + i * .75, y + 7.0, cz}}}, {0, 0, s}, UVQ, C3[(size_t)i], FIXED); }
  P0::placePav(out, q, at, dir);
}
/** the lesser ones on the court's corners: the orders, the great stone lucarne, the tall roof cut off under its crest */
inline void corner(MB& out, Cast& k, const P& at, const P& dir, const P0::RoofOpts& o) {
  MB q; const double hw = o.hw, d = o.d, top = yF + o.rise + 1.2; Lay w; w.hw = hw; w.mid = 3.2; w.side = 1.8; w.bays = {-5.75, 0, 5.75}; w.pairs = {-3.2, 3.2}; w.corner = hw - 1.7; const Fr f{0, 0, 0, -1}; order(q, k, f, w, {}, 1);
  flank(q, Fr{-hw, d / 2, -1, 0}, d / 2); flank(q, Fr{hw, d / 2, 1, 0}, d / 2); { const Fr b{0, d, 0, 1}; wall(q, b, -hw, hw, LOW, yE, 0, ASHLAR, yE); entablature(q, b, -hw, hw, yE, yF - yE, .02, .95, 1, 1, .62); }
  { const Fr g = f.move(0, -.5); const double y = yF; rail(q, g, -hw + .2, -3.7, y, 1.0, .2, 2); rail(q, g, 3.7, hw - .2, y, 1.0, .2, 2); hole(q, g, -3.1, 3.1, y - .1, y + 5.9, {0, 2.1, y + .7, 4.4, true}, .5, true, y + 5.9); archivolt(q, g, 0, y + 5.1 - 1.05, 1.05, 1.4, .1, 8, true, true); for (double s : {-1.0, 1.0}) { put(q, g, {s * 3.1, y - .1, 0}, {s * 3.1, y + 5.9, 0}, {s * 3.1, y + 5.9, -5}, {s * 3.1, y - .1, -5}, {s, 0, 0}, ST, ASHLAR, {0, 6}, {0, 0}, {0, 0}, {0, 6}); slab(q, g, s * 2.35 - .5, s * 2.35 + .5, y - .1, y + 1.2, 0, .75); figure(q, k, g, s * 2.35, y + 1.2, .42, 3.5); figure(q, k, g, s * (hw - .9), y + 1.1, .2, 2.1); figure(q, k, g, s * 2.3, y + 7.0, .3, 2.0); figure(q, k, g, s * 1.2, y + 7.5, .3, 2.1, true);
      for (int i = 0; i < 5; i++) { const double a = i / 5.0, b = (i + 1) / 5.0; put(q, g, {s * (3.1 + 2.2 * a), y, .02}, {s * (3.1 + 2.2 * b), y, .02}, {s * (3.1 + 2.2 * b), y + 3.0 * (1 - b) * (1 - b) + .3, .02}, {s * (3.1 + 2.2 * a), y + 3.0 * (1 - a) * (1 - a) + .3, .02}, {0, 0, 1}, TR, RINCEAU, {a, 0}, {b, 0}, {b, .9}, {a, .9}); } }
    entablature(q, g, -3.1, 3.1, y + 5.9, 1.1, .2, .5, 1, 1, .5); const size_t v = q.vertexCount(); R::pedi(q, g, -3.6, 3.6, y + 7.0, 1.5, .7, TR, true, .3); dress(q, v); figure(q, k, g, 0, y + 7.9, .3, 2.7); q.quad({{{-3.3, y + 7.0, .5}, {3.3, y + 7.0, .5}, {3.3, y + 7.0, 5.5}, {-3.3, y + 7.0, 5.5}}}, {0, 1, 0}, UVQ, P0::LEAD, k.kit.lead); }
  const double ix = hw * .42, iz = d / 2 * .42; R::slopes(q, -hw + .5, hw - .5, .7, d - .7, yF, top, ix, ix, iz, iz, P0::SLATE, k.kit.slate); const double a = -hw + .5 + ix, b = -a, p = .7 + iz, z = d - .7 - iz; for (const auto& g : {std::array<double, 4>{a, p, b, p}, {b, p, b, z}, {b, z, a, z}, {a, z, a, p}}) R::hdv::crest(q, k.kit, {g[0], top, g[1]}, {g[2], top, g[3]}, 1.0);
  P0::placePav(out, q, at, dir);
}

/** the blind end of one of the old wings, seen from the court: a flank's windows and belts, plain above; at: the end's middle, dir: outward */
inline void endWall(MB& m, const P& at, const P& dir, double hw, double top) {
  const double l = std::hypot(dir[0], dir[1]), x = dir[0] / l, z = dir[1] / l; const Fr f{at[0] + x * .5, at[1] + z * .5, x, z}; flank(m, f, hw); wall(m, f, -hw, hw, yF - .1, top, -.1, ASHLAR, top - .6); run(m, f, -hw, hw, top - .6, -.1, {{0, 0}, {0, .06, MOULD, EGG0, EGG1}, {.2, .2}, {.2, .45}, {.45, .5}, {.6, .5}, {.6, 0}}, 1, 1, -.5);
  for (double s : {-1.0, 1.0}) put(m, f, {s * hw, LOW, -.5}, {s * hw, top, -.5}, {s * hw, top, .12}, {s * hw, LOW, .12}, {s, 0, 0}, ST, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30});
}

/** the ground plans of what stands about, to know which part of a front another part hides */
struct Box { P at, along; double l0, l1, half; };   // a point, a way, how far along it, half its breadth
inline Box wingBox(const P& A, const P& B, double D) { const double L = std::hypot(B[0] - A[0], B[1] - A[1]); return {A, {(B[0] - A[0]) / L, (B[1] - A[1]) / L}, 0, L, D / 2}; }
inline Box pavBox(const P& c, const P& f, double hw, double d) { const double l = std::hypot(f[0], f[1]); return {c, {f[0] / l, f[1] / l}, -d, 0, hw}; }
inline bool inside(const Box& b, double x, double z) { const double u = x - b.at[0], w = z - b.at[1], s = u * b.along[0] + w * b.along[1], c = w * b.along[0] - u * b.along[1]; return s > b.l0 && s < b.l1 && std::fabs(c) < b.half; }
inline Front seen(const P& A, const P& B, const std::vector<Box>& all, double out = .9) {   // A to B with the outside on the right
  Front w; const double L = std::hypot(B[0] - A[0], B[1] - A[1]), ex = (B[0] - A[0]) / L, ez = (B[1] - A[1]) / L; double from = -1; const int n = (int)(L / .1);
  for (int i = 0; i <= n + 1; i++) { const double t = L * i / n; bool open = i <= n; for (const Box& b : all) if (open && inside(b, A[0] + ex * t + ez * out, A[1] + ez * t - ex * out)) open = false; if (open && from < 0) from = t; if (!open && from >= 0) { if (t - from > 6.5) w.seen.push_back({from, std::min(t, L)}); from = -1; } } return w;
}
/** a wing of the palace with a rich front on its right and / or left: that side's front stands back, so its roof does too */
struct Side { bool rich = false; P0::FaceFn plain; bool statues = true; };
inline void wing(MB& out, Cast& k, const std::vector<Box>& all, const P& A, const P& B, double D, const Side& right, const Side& left, double eaves, double rise, double set, const std::vector<Gate>& gates) {
  const double L = std::hypot(B[0] - A[0], B[1] - A[1]), ex = (B[0] - A[0]) / L, ez = (B[1] - A[1]) / L, rx = ez, rz = -ex, h = D / 2; MB q; const double z0 = -h + (right.rich ? SET : 0), z1 = h - (left.rich ? SET : 0); std::vector<std::pair<double, double>> show[2];
  for (int s = 0; s < 2; s++) {
    const Side& o = s ? left : right; const P a = s ? P{B[0] - rx * h, B[1] - rz * h} : P{A[0] + rx * h, A[1] + rz * h}, b = s ? P{A[0] - rx * h, A[1] - rz * h} : P{B[0] + rx * h, B[1] + rz * h}; std::vector<Gate> g = gates; if (s) for (Gate& x : g) x.x = L - x.x; double top = INFINITY;
    P0::along(out, a, b, [&](MB& m, double) { if (o.rich) { const Front w = seen(a, b, all); show[s] = w.seen; napoleon(m, k, L, g, D, w, o.statues); } else { o.plain(m, L, g, D); top = P0::topOf(m); } });
    if (!o.rich && top < eaves - .02) { const double z = s ? h - .05 : -h + .05; q.quad({{{0, top, z}, {L, top, z}, {L, eaves, z}, {0, eaves, z}}}, {0, 0, s ? 1.0 : -1.0}, P0::UV, P0::STONE, FIXED); }
  }
  roof(q, 0, L, z0 - .1, z1 + .1, eaves, rise, .01, set + .1, P0::SLATE); q.quad({{{0, eaves + rise + .03, z0 + set}, {L, eaves + rise + .03, z0 + set}, {L, eaves + rise + .03, z1 - set}, {0, eaves + rise + .03, z1 - set}}}, {0, 1, 0}, P0::UV, shade(P0::LEAD, .9), FIXED);
  R::hdv::crest(q, k.kit, {0, eaves + rise, z0 + set}, {L, eaves + rise, z0 + set}, .7);
  for (int s = 0; s < 2; s++) if (const Side& o = s ? left : right; o.rich) for (const auto& w : show[s]) { const int n = std::max(1, (int)std::lround((w.second - w.first) / CHIMNEYS)); const Fr f = s ? Fr{L, z1, 0, 1} : Fr{0, z0, 0, -1}; for (int i = 0; i < n; i++) stack(q, f, w.first + (w.second - w.first) * (i + .5) / n, -2.2, 2.3, 1.1, eaves, eaves + 5.0); }
  P0::into(out, q, A, ex, ez);
}

/** the whole palace: paris_louvre_palace.hpp's plan, the Cour Napoléon's fronts in their stone. (The plan's numbers are its own: louvre-palace.ts:970.) */
inline void louvrePalace(MB& out) {
  if (!RICH) { P0::louvrePalace(out); return; }
  using namespace louvre_palace_ts; const size_t v0 = out.vertexCount(), i0 = out.indices.size(); Cast k;
  const FaceFn car = P0::napoleon(false), cc = courCarree(3.4), inn = P0::inner;
  const FaceFn ccW = between(cc, CC_CORNERS[0][0], CC_CORNERS[0][1]), ccN = between(cc, CC_CORNERS[1][0], CC_CORNERS[1][1]), ccS = between(cc, CC_CORNERS[2][0], CC_CORNERS[2][1]), ccE = between(cc, CC_CORNERS[3][0], CC_CORNERS[3][1]);
  const P toS{-0.369, -0.929}, toN{0.369, 0.929}; struct Rp { P at, f; RoofOpts o; };
  const std::vector<Rp> pavs = {{{64, 22}, toS, {9.5, 18, 21, 9}}, {{31, -96}, toN, {9.5, 18, 21, 9}}, {{-92, 90}, toS, {9, 18, 21, 9}}, {{-134, -35}, toN, {9, 18, 21, 9}}, {{-3, 135}, {0.439, 0.899}, {9, 18, 22, 9}}, {{-52, 150}, {-0.439, -0.899}, {8, 18, 22, 8}}, {{-254, -66}, {-0.336, -0.942}, {10, 16, 22, 8}}, {{-330, -35}, {-0.336, -0.942}, {10, 16, 22, 8}}, {{-434, -16.5}, {-0.447, -0.894}, {12.5, 29, 28, 15}}, {{-311.5, 269.5}, {-0.9, 0.433}, {15, 28, 28, 15}}};
  PavOpts sully; sully.hw = 18; sully.d = 27; sully.name = "PAVILLON SULLY"; sully.gates = {0}; sully.clock = true; sully.flag = true; sully.both = true;
  PavOpts richelieu; richelieu.hw = 14.5; richelieu.d = 20; richelieu.name = "PAVILLON RICHELIEU"; richelieu.gates = {-7.2, 0, 6.3}; const P RICH_AT{-16 - .9295 * 2.4, 54 + .3688 * 2.4};   // (2.4 m along its front, so that its middle arch is the passage's)
 
  PavOpts denon; denon.hw = 14.5; denon.d = 20; denon.name = "PAVILLON DENON"; const P toW{-0.948, 0.318};
  std::vector<Box> all; for (const Rp& p : pavs) all.push_back(pavBox(p.at, p.f, p.o.hw, p.o.d)); all.push_back(pavBox({78.5, -47}, toW, 18, 27)); all.push_back(pavBox(RICH_AT, toS, 14.5, 20)); all.push_back(pavBox({-61, -63.5}, toN, 14.5, 20));
  for (const auto& w : {std::array<double, 5>{73.5, -103, 108.5, 1.5, 19}, {-95.7, 96.4, 60.3, 34.4, 18}, {55.7, -115.4, -142.3, -40.4, 18}, {-87, 92, -70, 150, 16}, {-160, -93, -140, -39, 16}, {-70, -70, -84, -122, 24}, {18, -93, -2, -160, 48}, {62, 25, 84, 88, 10}}) all.push_back(wingBox({w[0], w[1]}, {w[2], w[3]}, w[4]));

  // ---- the Cour Carrée: W, N, S and E
  louvre_rich::wing(out, k, all, {73.5, -103}, {108.5, 1.5}, 19, {false, ccW}, {true}, 20.6, 5.4, 4.4, {Gate{56.5, 5, 8.6}});
  P0::wing(out, {107, 15}, {255, -36}, 25, mkWing(ccN, perrault, 27, 7, 3.6, 0, {Gate{76.2, 5, 8.6}}, true, 27, true));
  P0::wing(out, {57.7, -113.5}, {213.7, -167.5}, 33, mkWing(perrault, ccS, 27, 7, 3.6, 0, {Gate{82.2, 5, 8.6}}, true, 27, true));
  P0::wing(out, {194.8, -178.4}, {251.8, -13.4}, 28, mkWing(P0::colonnade, ccE, 28, 7, 3.6, 0, {Gate{87, 5, 8}}, true, 28, true, 0.25));
  endWall(out, {107, 15}, {-148, 51}, 12.5, 27); endWall(out, {57.7, -113.5}, {-156, 54}, 16.5, 27);
  // ---- the Cour Napoléon: the Richelieu and Denon ranges, their flanks
  louvre_rich::wing(out, k, all, {-95.7, 96.4}, {60.3, 34.4}, 18, {true}, {false, inn}, 20.6, 5.4, 4.4, {Gate{79.9, 4.4, 8.8}, Gate{RICHELIEU_PASSAGE_S, 4.4, 8.8}, Gate{92.9, 4.4, 8.8}});
  louvre_rich::wing(out, k, all, {55.7, -115.4}, {-142.3, -40.4}, 18, {true}, {false, inn}, 20.6, 5.4, 4.4, {});
  P0::wing(out, {-87, 92}, {-70, 150}, 16, mkWing(inn, car, 20.5, 8, 3.4, 13.6));
  P0::wing(out, {-160, -93}, {-140, -39}, 16, mkWing(inn, car, 20.5, 8, 3.4, 13.6));
  // ---- the Rue de Rivoli's range, the Rohan guichets, Marsan
  P0::wing(out, {-310, 272}, {-67.3, 153.5}, 24, mkWing(car, rivoli, 20, 7.5, 3.8, 11, {Gate{102.9, 3.4, 6.5}, Gate{218, 3.4, 6.5}, Gate{226.4, 6.3, 9}, Gate{234.7, 6.3, 9}, Gate{242.9, 6.3, 9}, Gate{251.5, 6.3, 9}, Gate{259.6, 3.4, 6.5}}));
  P0::wing(out, {-67.3, 153.5}, {108, 68}, 24, mkWing(inn, rivoli, 20, 7.5, 3.8, 11, {Gate{82, 5, 7.5}}));
  // ---- the Grande Galerie
  P0::wing(out, {-187.2, -88.5}, {15.8, -164.5}, 16, mkWing(seine, inn, 19.9, 8, 3.6, 15.2));
  P0::wing(out, {-413.8, -6.1}, {-186.8, -87.1}, 19, mkWing(seine, car, 19.9, 8, 3.6, 15.2, {Gate{76.3, 3.6, 6.5}, Gate{186.8, 3.6, 7}, Gate{201.1, 7.4, 11}, Gate{210.7, 7.4, 11}, Gate{221.1, 7.4, 11}, Gate{234.5, 3.6, 7}}));
  P0::wing(out, {-316, -30}, {-256, -52}, 22, mkWing(inn, car, 20.5, 7, 3.4, 0, {}, false, std::nullopt, true));
  // ---- between the courts
  P0::wing(out, {-70, -70}, {-84, -122}, 24, mkWing(inn, inn, 19, 6, 3));
  P0::wing(out, {18, -93}, {-2, -160}, 48, mkWing(inn, inn, 20, 10, 6, 0, {}, false, std::nullopt, true));
  { MB pass; block(pass, 0, 64, -9, 9, 10.5, 12, shade(STONE, 0.8)); for (double s : {-1.0, 1.0}) block(pass, 0, 64, s * 4.4 - 0.05, s * 4.4 + 0.05, 0, 10.5, Rgb{0.34, 0.42, 0.44}); roof(pass, 0, 64, -9, 9, 12, 5, 0.01, 8.8, SLATE); const double L = std::hypot(24, 63); into(out, pass, {-14, 66}, 24 / L, 63 / L); }
  P0::wing(out, {62, 25}, {84, 88}, 10, mkWing(inn, inn, 20, 5, 3)); P0::wing(out, {101, 83}, {83, 32}, 24, mkWing(inn, rivoli, 20, 7.5, 3.8, 0, {}, false, std::nullopt, true));
  glazed(out, {{-74, 100}, {-58, 139}, {-8, 114}, {-21, 80}}, 14, 9); glazed(out, {{1, 72}, {8, 93}, {14, 104}, {62, 81}, {52, 52}}, 14, 9); glazed(out, {{65, 47}, {76, 74}, {93, 66}, {84, 40}}, 14, 7);
  // ---- the pavilions
  louvre_rich::grand(out, k, {78.5, -47}, toW, sully); louvre_rich::grand(out, k, RICH_AT, toS, richelieu); louvre_rich::grand(out, k, {-61, -63.5}, toN, denon); for (size_t i = 0; i < pavs.size(); i++) if (i < 4) corner(out, k, pavs[i].at, pavs[i].f, pavs[i].o); else roofPav(out, pavs[i].at, pavs[i].f, pavs[i].o);
  stonework(out, v0, i0);
}
}  // namespace louvre_rich
}  // namespace geo
