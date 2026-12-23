// landmarks/paris_louvre_rich.hpp — the Louvre with its carving (no TypeScript original: the plain palace is paris_louvre_palace.hpp, unchanged; its plan, wings and pavilions are taken from there).
// First the Cour Napoléon, after photographs (Wikimedia Commons, only looked at): Lefuel's portico of fluted columns with a worthy over each, the front standing back behind its terrace, pedimented windows,
// small arched ones over them, the modillion cornice, groups on the balustrade, a row of broad chimneys; the pavilions with their coupled columns, caryatids, great pediment and tall roofs. TUNE_paris_louvre_rich_RICH=0 (or `paris_louvre_rich.RICH = 0` in tune/*.conf): the old palace, stone and all.
// Every stone face is surface 1 with a kind in its uv (shaders/louvre-stone.gdshaderinc): the shader carves it. Frame of a front: x along it, -z out (rich1::Fr{0,0,0,-1}), as in louvre-palace.
#pragma once
#include "../lm_level.hpp"
#include "louvre_figure_data.hpp"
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
TUNE(double, PIECE, 70.0);       // how long a piece of a wing is, m: each takes its own level (geo/lm_level.hpp)
inline thread_local double SPLIT = 0;   // the length of a piece while a wing's fronts are built
inline int lv() { return R::lv(); }   // 0 near by, 1 from about 150 m, 2 from about 450 m: every tool below leaves out what is too small then
constexpr double LOW = -5, T1 = 10.4, T2 = 20.6;   // the wall's foot, the terrace, the cornice's top
constexpr Rgb ST{.700, .575, .415}, TR{.765, .655, .500}, FIG{.780, .680, .535}, GL{.11, .215, .185}, IN{.60, .565, .49};
enum Kind { ASHLAR, RINCEAU, SWAG, COFFER, BOSS, CAPITAL, MOULD, FLUTE, BANDS, PLAIN };
constexpr double WIDE[10] = {1, 2, 2, 1, 1, .42, .8, 1, 1, 1};   // a module's width in its heights (tools/louvre-bake.py)
inline double TAG() { static const double t = surfaceTag("ashlar"); return t; }
inline V2 code(int k, double u, double v) { return {-(1000.0 + 64 * k) + u, v}; }
inline V3 unit(V3 n) { const double l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); return l > 1e-9 ? V3{n[0] / l, n[1] / l, n[2] / l} : V3{0, 1, 0}; }
/** a quad on a wall with the shader's code at each corner */
inline void put(MB& m, const Fr& f, C a, C b, C c, C e, C n, const Rgb& col, int k, V2 ua, V2 ub, V2 uc, V2 ue) {
  if (SPLIT > 0) if (const double lo = std::min(a.t, b.t), hi = std::max(a.t, b.t), g = (std::floor((lo + .4) / SPLIT) + 1) * SPLIT; g < hi - .4) {   // over the edge of a piece: cut there, or two pieces at different levels leave a gap
    auto X = [](const C& q, const C& w, double u) { return C{q.t + (w.t - q.t) * u, q.y + (w.y - q.y) * u, q.d + (w.d - q.d) * u}; }; auto U = [](const V2& q, const V2& w, double u) { return V2{q[0] + (w[0] - q[0]) * u, q[1] + (w[1] - q[1]) * u}; }; const double u = (g - a.t) / (b.t - a.t);
    put(m, f, a, X(a, b, u), X(e, c, u), e, n, col, k, ua, U(ua, ub, u), U(ue, uc, u), ue); put(m, f, X(a, b, u), b, c, X(e, c, u), n, col, k, U(ua, ub, u), ub, uc, U(ue, uc, u)); return;
  }
  m.quad({{f.at(a.t, a.y, a.d), f.at(b.t, b.y, b.d), f.at(c.t, c.y, c.d), f.at(e.t, e.y, e.d)}}, unit(f.dir(n.t, n.y, n.d)), {{code(k, ua[0], ua[1]), code(k, ub[0], ub[1]), code(k, uc[0], uc[1]), code(k, ue[0], ue[1])}}, col, TAG()); }
/** plain wall: ashlar, or bossed or banded blocks; `under`: how high the ledge is that drips on it */
inline void wall(MB& m, const Fr& f, double t0, double t1, double y0, double y1, double d, int k = ASHLAR, double under = 99, const Rgb& c = ST) { if (t1 - t0 < 1e-3 || y1 - y0 < 1e-3) return; const double a = under - y0, b = under - y1; put(m, f, {t0, y0, d}, {t1, y0, d}, {t1, y1, d}, {t0, y1, d}, {0, 0, 1}, c, k, {0, a}, {0, a}, {0, b}, {0, b}); }
/** a carved band or panel: whole modules side by side; v0 v1 the part of the module's height it shows; n modules (0: as many as fit); flip: right to left */
inline void carved(MB& m, const Fr& f, double t0, double t1, double y0, double y1, double d, int k, double n = 0, double v0 = 0, double v1 = 1, const Rgb& c = TR) {
  if (lv() && std::min(t1 - t0, y1 - y0) < (lv() == 1 ? .3 : 1.2)) return; const double H = (y1 - y0) / (v1 - v0); if (n == 0) n = std::max(.5, std::round(2 * (t1 - t0) / (H * WIDE[k])) / 2); put(m, f, {t0, y0, d}, {t1, y0, d}, {t1, y1, d}, {t0, y1, d}, {0, 0, 1}, c, k, {0, v0}, {n, v0}, {n, v1}, {0, v1});
}
/** what the tools of paris_rich_1 drew since vertex v0 becomes this stone: warm colours only (panes, lead and slate keep theirs) */
inline void dress(MB& m, size_t v0, int k = PLAIN, double under = 99, const Rgb* tone = nullptr) {
  for (size_t i = v0; i < m.vertexCount(); i++) { double* c = &m.colors[i * 4]; if (c[3] != 0 || c[2] > c[0]) continue; if (tone) for (int j = 0; j < 3; j++) c[j] = (*tone)[(size_t)j]; const V2 u = code(k, 0, std::max(0.0, under - m.positions[i * 3 + 1])); m.uvs[i * 2] = u[0]; m.uvs[i * 2 + 1] = u[1]; c[3] = TAG(); }
}
inline void slab(MB& m, const Fr& f, double t0, double t1, double y0, double y1, double d0, double d1, const Rgb& c = TR, int k = PLAIN, double under = 99) { const size_t v = m.vertexCount(); R::slab(m, f, t0, t1, y0, y1, d0, d1, c); dress(m, v, k, under); }
struct Pt { double y, d; int k = PLAIN; double v0 = 0, v1 = 1; };   // a moulding's outline from below; k v0 v1: what is carved on the piece from here to the next point
/** a moulding along a wall from t0 to t1 at height y, d further out; m0 m1: 1 where it returns round an outer corner (its return is drawn, back to `back`) */
inline void run_(MB& m, const Fr& f, double t0, double t1, double y, double d, const std::vector<Pt>& p, double m0 = 0, double m1 = 0, double back = 0, const Rgb& c = TR) {
  for (size_t i = 0; i + 1 < p.size(); i++) {
    const double ya = y + p[i].y, yb = y + p[i + 1].y, da = d + p[i].d, db = d + p[i + 1].d, l = std::hypot(ya - yb, da - db); if (l < 1e-4) continue; const int k = p[i].k; const double H = l / (p[i].v1 - p[i].v0), v0 = p[i].v0, v1 = p[i].v1; auto N = [&](double L) { return std::max(.5, std::round(2 * L / (H * WIDE[k])) / 2); };
    const double n = k == PLAIN ? 0 : N(t1 - t0); auto uv = [&](double u, double v) { return k == PLAIN ? V2{0, 30} : V2{u, v}; };
    const double qa = std::max(0.0, p[i].d), qb = std::max(0.0, p[i + 1].d);   // how far past the corner
    put(m, f, {t0 - m0 * qa, ya, da}, {t1 + m1 * qa, ya, da}, {t1 + m1 * qb, yb, db}, {t0 - m0 * qb, yb, db}, {0, da - db, yb - ya}, c, k, uv(0, v0), uv(n, v0), uv(n, v1), uv(0, v1));
    for (int s = 0; s < 2; s++) if ((s ? m1 : m0) != 0 && std::fabs(yb - ya) > 1e-4 && std::max(da, db) > back + 1e-3) { const double q = s ? 1 : -1, t = s ? t1 : t0, nn = k == PLAIN ? 0 : N(std::max(.2, std::max(da, db) - back)); put(m, f, {t + q * qa, ya, da}, {t + q * qa, ya, back}, {t + q * qb, yb, back}, {t + q * qb, yb, db}, {q * (yb - ya), da - db, 0}, c, k, uv(0, v0), uv(nn, v0), uv(nn, v1), uv(0, v1)); }
  }
}
inline void run(MB& m, const Fr& f, double t0, double t1, double y, double d, const std::vector<Pt>& p, double m0 = 0, double m1 = 0, double back = 0, const Rgb& c = TR) {
  if (!lv()) { run_(m, f, t0, t1, y, d, p, m0, m1, back, c); return; }
  double lo = p[0].y, hi = lo, o = 0; for (const Pt& q : p) { lo = std::min(lo, q.y); hi = std::max(hi, q.y); o = std::max(o, q.d); } if (std::max(hi - lo, o) < R::sees() || (t1 - t0 < 3 && hi - lo < R::sees() * 2)) return;
  run_(m, f, t0, t1, y, d, {{lo, 0}, {lo + (hi - lo) * .45, o}, {hi, o}, {hi, back - d}}, m0, m1, back, c);
}
constexpr double EGG0 = .21, EGG1 = .60, LEAF0 = .61, LEAF1 = .99;
/** a fluted column, or the half of one that stands out of a wall: base, swelling shaft, a capital of leaves */
inline void column(MB& m, const Fr& f, double t, double d, double y0, double y1, double r, double half = 1.95, int n = 11, int flutes = 24) {
  if (lv()) {   // three sides, a wider block for the capital
    if (r * 2 < R::sees()) return; const double c = y1 - r * 2, q = r * .75, D = d + r * .95; auto face = [&](double w, double a, double b, int k, double u, double e) { put(m, f, {t - w, a, D * e}, {t + w, a, D * e}, {t + w, b, D * e}, {t - w, b, D * e}, {0, 0, 1}, TR, k, {0, b - a}, {u, b - a}, {u, 0}, {0, 0}); };
    face(q, y0, c, FLUTE, 8, 1); if (lv() == 1) { for (double s : {-1.0, 1.0}) put(m, f, {t + s * q, y0, D}, {t + s * q, c, D}, {t + s * r, c, D - r * 1.6}, {t + s * r, y0, D - r * 1.6}, {s, 0, .4}, TR, FLUTE, {0, c - y0}, {0, 0}, {6, 0}, {6, c - y0}); slab(m, f, t - r * 1.2, t + r * 1.2, c, y1, D - r * 1.9, D + r * .25); } return;
  }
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
/** the palace's people: two of our own statues thinned (louvre_figure_data.hpp), in its stone. turn: about the upright; lean: in the wall's plane, toward +t; flat: how deep against how broad (a relief: under 1) */
struct Pose { double turn = 0, lean = 0, flat = .8; bool mirror = false; bool niche = false; };
inline void worthy(MB& m, const Fr& f, double t, double y, double d, double h, int id, const Pose& p) {
  if (lv() == 2) return; namespace L = louvre_figs; const bool man = R::rnd(id, 3) > .55, far = lv() == 1; const int16_t* V = far ? (man ? L::far::V1 : L::far::V0) : man ? L::V1 : L::V0; const uint16_t* T = far ? (man ? L::far::T1 : L::far::T0) : man ? L::T1 : L::T0; const int nv = far ? (man ? L::far::NV1 : L::far::NV0) : man ? L::NV1 : L::NV0, nt = far ? (man ? L::far::NT1 : L::far::NT0) : man ? L::NT1 : L::NT0;
  static const bool FLIP = [] { MB q; q.quad({{{0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}}}, {0, 0, 1}, UVQ, FIG, 0); auto P = [&](int i, int c) { return q.positions[q.indices[(size_t)i] * 3 + (size_t)c]; }; return (P(1, 0) - P(0, 0)) * (P(2, 1) - P(0, 1)) - (P(1, 1) - P(0, 1)) * (P(2, 0) - P(0, 0)) < 0; }();
  const double c = std::cos(p.turn), w = std::sin(p.turn), lc = std::cos(p.lean), lw = std::sin(p.lean), z = p.flat * (man ? .66 : 1), s = h / 20000, tone = .90 + .16 * R::rnd(id, 11), age = R::rnd(id, 13); std::vector<V3> P((size_t)nv), N((size_t)nv, V3{0, 0, 0});
  for (int i = 0; i < nv; i++) { const double x = V[i * 3] * (p.mirror ? 1 : -1) * s, u = V[i * 3 + 1] * s, q = V[i * 3 + 2] * s, a = x * c + q * w, b = (q * c - x * w) * z; P[(size_t)i] = f.at(t + a * lc + u * lw, y + u * lc - a * lw, d + b); }
  const uint32_t base = (uint32_t)m.vertexCount(); for (int i = 0; i < nt; i++) { const uint32_t a = T[i * 3], b = T[i * 3 + (p.mirror ? 2 : 1)], e = T[i * 3 + (p.mirror ? 1 : 2)]; const V3 A = P[a], B = P[b], E = P[e]; const double ux = B[0] - A[0], uy = B[1] - A[1], uz = B[2] - A[2], vx = E[0] - A[0], vy = E[1] - A[1], vz = E[2] - A[2]; const V3 n{uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx}; for (uint32_t j : {a, b, e}) for (int q = 0; q < 3; q++) N[j][(size_t)q] += n[(size_t)q]; m.indices.push_back(base + a); m.indices.push_back(base + (FLIP ? e : b)); m.indices.push_back(base + (FLIP ? b : e)); }
  for (int i = 0; i < nv; i++) { const V3 n = unit(N[(size_t)i]), &q = P[(size_t)i]; const double out = n[0] * f.nx + n[2] * f.nz, k = tone * (.80 + .20 * std::clamp(out, 0.0, 1.0)) * (n[1] > 0 ? 1 + .12 * n[1] : 1 + (.22 + .16 * age) * n[1]) * (p.niche ? .84 + .16 * std::clamp(out + .3, 0.0, 1.0) : 1); const V2 u = code(PLAIN, 0, 30); m.positions.insert(m.positions.end(), {q[0], q[1], q[2]}); m.normals.insert(m.normals.end(), {n[0], n[1], n[2]}); m.uvs.insert(m.uvs.end(), {u[0], u[1]}); m.colors.insert(m.colors.end(), {FIG[0] * k, FIG[1] * k, FIG[2] * (k - .03 * age), TAG()}); }
}
inline void figure(MB& m, Cast& k, const Fr& f, double t, double y, double d, double h, bool tiny = false) {
  const int i = k.next++; if (lv() && (tiny || lv() == 2)) return; const double turn = (R::rnd(i, 5) - .5) * .7, H = h * (.95 + .1 * R::rnd(i, 7)); if (!tiny) { Pose p; p.turn = turn; p.mirror = R::rnd(i, 9) > .5; worthy(m, f, t, y, d, H, i, p); return; }
  const V3 p = f.at(t, y, d); const size_t v = m.vertexCount(); R::stamp(m, k.small[(size_t)(i & 1)], p[0], y, p[2], f.heading() + turn, H); dress(m, v);
}
/** the balustrade up there: square balusters, nobody stands beside them */
inline void rail(MB& m, const Fr& f, double t0, double t1, double y, double h, double d, int piers) {
  if (lv()) { const size_t v = m.vertexCount(); R::balus(m, f, t0, t1, y, h, d, TR); dress(m, v); return; }
  slab(m, f, t0, t1, y, y + h * .2, d - .2, d + .16); slab(m, f, t0, t1, y + h * .84, y + h, d - .22, d + .18); const double s = (t1 - t0) / piers;
  for (int i = 0; i <= piers; i++) { const double t = t0 + s * i; slab(m, f, t - .34, t + .34, y, y + h * 1.06, d - .26, d + .24); if (i == piers) break; const int n = std::max(1, (int)std::lround((s - .7) / .40)); for (int j = 0; j < n; j++) { const double u = t + .34 + (s - .68) * (j + .5) / n; for (int q = 0; q < 3; q++) { const double a = q * 2 * M_PI / 3, b = a + 2 * M_PI / 3, r = .125; put(m, f, {u + std::sin(a) * r, y + h * .2, d + std::cos(a) * r}, {u + std::sin(b) * r, y + h * .2, d + std::cos(b) * r}, {u + std::sin(b) * r * .6, y + h * .84, d + std::cos(b) * r * .6}, {u + std::sin(a) * r * .6, y + h * .84, d + std::cos(a) * r * .6}, {std::sin((a + b) / 2), 0, std::cos((a + b) / 2)}, TR, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); } } }
}
inline thread_local double WANT = 0;   // how far apart a front's windows are (pitch()): far off a whole row of them is one strip
/** far off: n windows side by side, each `part` of its bay wide, drawn by the shader (kind 10) on one quad */
inline void row(MB& m, const Fr& f, double t0, double t1, double y0, double y1, int n, double part) { put(m, f, {t0, y0, .14}, {t1, y0, .14}, {t1, y1, .14}, {t0, y1, .14}, {0, 0, 1}, ST, 10, {0, part}, {(double)n, part}, {(double)n, part}, {0, part}); }
/** a bay of wall with an opening in it (paris_rich_1's), its stone dressed */
inline void hole(MB& m, const Fr& f, double t0, double t1, double y0, double y1, const R::Op& o, double deep, bool glass, double under, int k = ASHLAR, int n = 10, const Rgb& open = {.20, .175, .135}) {
  if (lv()) {   // the wall whole, a dark pane on it
    wall(m, f, t0, t1, y0, y1, 0, k, under); if (o.w < (lv() == 2 ? 1.2 : R::sees() * 1.3)) return;
    if (lv() == 2 && glass) { const int q = WANT > 0 && o.w < 3 ? std::max(1, (int)std::lround((t1 - t0) / WANT)) : 1; if (q > 1 || (WANT > 0 && o.w < 3)) { row(m, f, t0, t1, o.sill, o.sill + o.h * (o.arch ? .9 : 1), q, o.w * q / (t1 - t0)); return; } }
    const double r = lv() == 2 && t1 - t0 > o.w * 3 ? o.w * .95 : o.w / 2, top = o.sill + o.h, sp = o.arch ? top - r : top, d = lv() == 1 ? .06 : .14; const Rgb c = glass ? GL : open; const double tag = glass ? 0 : TAG(); const V2 u = code(PLAIN, 0, 30); const std::array<V2, 4> uv = glass ? std::array<V2, 4>{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}} : std::array<V2, 4>{{u, u, u, u}};
    auto pane = [&](double a, double b, double w0, double w1) { m.quad({{f.at(o.t - w0, a, d), f.at(o.t + w0, a, d), f.at(o.t + w1, b, d), f.at(o.t - w1, b, d)}}, f.dir(0, 0, 1), uv, c, tag); };
    if (o.arch && lv() == 1 && r > .5) { pane(o.sill, sp, r, r); pane(sp, top - r * .12, r, r * .55); } else pane(o.sill, o.arch ? sp + r * .7 : top, r, r); return;
  }
  const size_t v = m.vertexCount(); R::bay(m, f, t0, t1, y0, y1, o, ST, glass ? &GL : nullptr, deep, 0, 0, n); dress(m, v, k, under); }
/** the moulded ring of an arch, eggs round it, a leafy keystone */
inline void archivolt(MB& m, const Fr& f, double t, double sp, double r0, double r1, double d, int n, bool eggs, bool key) {
  if (lv()) return;
  const double H = (r1 - r0) / (EGG1 - EGG0), per = std::max(1.0, std::round(2 * M_PI * (r0 + r1) / 2 / (H * .8))) / 1; const size_t v = m.vertexCount(); R::archi(m, f, t, sp, r0, r1, d, TR, false, n); dress(m, v);
  if (eggs) for (int i = 0; i < n; i++) { const double p = M_PI * i / n, q = M_PI * (i + 1) / n; put(m, f, {t - std::cos(p) * r0, sp + std::sin(p) * r0, d + .012}, {t - std::cos(q) * r0, sp + std::sin(q) * r0, d + .012}, {t - std::cos(q) * r1, sp + std::sin(q) * r1, d + .012}, {t - std::cos(p) * r1, sp + std::sin(p) * r1, d + .012}, {0, 0, 1}, TR, MOULD, {per * i / n, EGG0}, {per * (i + 1) / n, EGG0}, {per * (i + 1) / n, EGG1}, {per * i / n, EGG1}); }
  if (key) { const double w = r0 * .16, y0 = sp + r0 * .93, y1 = sp + r1 + .16; slab(m, f, t - w, t + w, y0, y1, 0, d + .16); put(m, f, {t - w * .92, y0, d + .165}, {t + w * .92, y0, d + .165}, {t + w * .92, y1, d + .24}, {t - w * .92, y1, d + .24}, {0, -.1, 1}, TR, CAPITAL, {-.45, .02}, {.45, .02}, {.45, .66}, {-.45, .66}); }
}
/** foliage in the corner between an arch and its column */
inline void spandrel(MB& m, const Fr& f, double t, double side, double w, double sp, double r, double top, double d) {
  if (lv()) return;
  const int n = 6; const double H = top - sp, W = 2 * H; auto lo = [&](double x) { return sp + (x < r ? std::sqrt(r * r - x * x) : 0) + .05; };
  for (int i = 0; i < n; i++) { const double a = .32 + (w - .32) * i / n, b = .32 + (w - .32) * (i + 1) / n, ya = std::min(lo(a), top - .02), yb = std::min(lo(b), top - .02); auto uv = [&](double x, double y) { return V2{(w - x) / W + .02, (y - sp) / H}; }; put(m, f, {t + side * a, ya, d}, {t + side * b, yb, d}, {t + side * b, top, d}, {t + side * a, top, d}, {0, 0, 1}, TR, RINCEAU, uv(a, ya), uv(b, yb), uv(b, top), uv(a, top)); }
}
/** architrave, carved frieze, cornice on its modillions, from y up: h high, `out` proud of d */
inline void entablature(MB& m, const Fr& f, double t0, double t1, double y, double h, double d, double out, double m0, double m1, double pitch, double back = 0) {
  if (lv()) { if (t1 - t0 < 3 || h < (lv() == 2 ? 1.45 : R::sees())) return; run_(m, f, t0, t1, y, d, {{0, 0, lv() == 1 ? RINCEAU : PLAIN}, {h * .55, 0}, {h * .66, out * .8}, {h, out}, {h, back - d}}, m0, m1, back, TR); return; }
  const double a = h * .20, z = h * .56; run(m, f, t0, t1, y, d, {{0, back - d}, {0, 0}, {a * .42, 0}, {a * .42, .035}, {a * .80, .035}, {a * .80, .06, MOULD, LEAF0, LEAF1}, {a, .10}, {a, 0}}, m0, m1, back);
  run(m, f, t0, t1, y + a, d, {{0, 0, RINCEAU}, {z - a, 0}}, m0, m1, back);
  run(m, f, t0, t1, y + z, d, {{0, 0}, {0, .05, MOULD, EGG0, EGG1}, {h * .075, .15}, {h * .075, out * .22}, {h * .20, out * .22}, {h * .20, out * .82}, {h * .29, out * .84}, {h * .29, out * .84, MOULD, LEAF0, LEAF1}, {h * .39, out}, {h * .44, out}, {h * .44, back - d}}, m0, m1, back);
  if (pitch > .72 || h < 1.45) return; const double T0 = t0 - m0 * out * .8, T1 = t1 + m1 * out * .8; const int n = std::max(1, (int)std::lround((T1 - T0) / pitch)); for (int i = 0; i < n; i++) { const double t = T0 + (T1 - T0) * (i + .5) / n, w = pitch * .19; slab(m, f, t - w, t + w, y + z + h * .10, y + z + h * .20, d + out * .2, d + out * .74); }
}
/** one bay of the front that stands back: the tall window with its pediment, the small arched one over it. y from the terrace up */
inline void upper(MB& m, const Fr& g, double t, double a, double b, bool round) {
  const R::Op w{t, 1.55, 11.75, 3.15, false}, s{t, 1.12, 17.35, 1.70, true}; const double yS = 16.45;
  hole(m, g, a, b, T1 - .1, yS, w, .46, true, yS); size_t v = m.vertexCount(); R::frame(m, g, w, .20, .10, TR, 0); dress(m, v);
  if (!lv()) for (double q : {-1.0, 1.0}) { const double c = t + q * 1.18; slab(m, g, c - .13, c + .13, 13.75, 15.32, 0, .12); put(m, g, {c - .13, 13.75, .13}, {c + .13, 13.75, .13}, {c + .13, 15.32, .36}, {c - .13, 15.32, .36}, {0, -.15, 1}, TR, CAPITAL, {-.45, .02}, {.45, .02}, {.45, .66}, {-.45, .66}); for (double e : {-1.0, 1.0}) put(m, g, {c + e * .13, 13.75, .12}, {c + e * .13, 15.32, .12}, {c + e * .13, 15.32, .36}, {c + e * .13, 13.75, .13}, {e, 0, 0}, TR, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); }   // the brackets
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
    hidden(at, s.first); at = s.second; const double E = 1.35, a = s.first + E, b = s.second - E, r = .40, dc = .34, yA = 8.10; const int n = std::max(1, (int)std::lround((b - a) / BAY / (lv() == 2 ? 2 : 1))); const double B = (b - a) / n, aw = std::min(3.0, B - 1.72), sp = 7.56 - aw / 2, back = -GALLERY;
    for (int e = 0; e < 2; e++) {   // the end piers: banded below, bossed and worm-eaten above
      const double t0 = e ? b : s.first, t1 = e ? s.second : a; wall(m, f, t0, t1, LOW, yA, .16, BANDS, yA); for (double q : {t0, t1}) put(m, f, {q, LOW, .16}, {q, yA, .16}, {q, yA, back}, {q, LOW, back}, {q == t0 ? -1.0 : 1.0, 0, 0}, ST, BANDS, {0, 13}, {0, 0}, {0, 0}, {0, 13}); wall(m, g, t0, t1, T1 - .1, 19.15, .12, BOSS, 19.15); for (double q : {t0, t1}) put(m, g, {q, T1, 0}, {q, 19.15, 0}, {q, 19.15, .12}, {q, T1, .12}, {q == t0 ? -1.0 : 1.0, 0, 0}, ST, PLAIN, {0, 9}, {0, 0}, {0, 0}, {0, 9});
      put(m, f, {e ? t1 : t0, yA, .16}, {e ? t1 : t0, T1, .16}, {e ? t1 : t0, T1, -SET}, {e ? t1 : t0, yA, -SET}, {e ? 1.0 : -1.0, 0, 0}, ST, ASHLAR, {0, 9}, {0, 9}, {0, 9}, {0, 9});
    }
    // the portico: arches, their coffered undersides, the floor, the ceiling, the wall behind with its windows
    for (int i = 0; i < n; i++) {
      const double t0 = a + B * i, t1 = t0 + B, t = (t0 + t1) / 2, h = aw / 2; wall(m, f, t0, t1, LOW, FLOOR, 0); hole(m, f, t0, t1, FLOOR, yA, {t, aw, FLOOR, 7.56 - FLOOR, true}, .95, false, yA); if (lv()) continue;
      for (double q : {-1.0, 1.0}) { const double e = t + q * h; slab(m, f, std::min(e - q * .06, q < 0 ? t0 : t1), std::max(e - q * .06, q < 0 ? t0 : t1), sp - .34, sp - .20, -.97, .06); slab(m, f, std::min(e - q * .12, q < 0 ? t0 : t1), std::max(e - q * .12, q < 0 ? t0 : t1), sp - .20, sp, -.99, .12); spandrel(m, f, t, q, B / 2, sp, h + .42, yA - .06, .03); }
      const int N = 10; const double nc = std::round(M_PI * h / .86); for (int j = 0; j < N; j++) { const double p = M_PI * j / N, q = M_PI * (j + 1) / N, R1 = h - .015; put(m, f, {t - std::cos(p) * R1, sp + std::sin(p) * R1, -.90}, {t - std::cos(p) * R1, sp + std::sin(p) * R1, -.05}, {t - std::cos(q) * R1, sp + std::sin(q) * R1, -.05}, {t - std::cos(q) * R1, sp + std::sin(q) * R1, -.90}, {std::cos((p + q) / 2), -std::sin((p + q) / 2), 0}, TR, COFFER, {nc * j / N, 0}, {nc * j / N, 1}, {nc * (j + 1) / N, 1}, {nc * (j + 1) / N, 0}); }
      archivolt(m, f, t, sp, h, h + .36, .09, N, true, true);
      { const size_t v = m.vertexCount(); R::balus(m, f, t - h - .1, t + h + .1, FLOOR, .98, -.35, TR, 9, .42); dress(m, v); }
      const Fr in = f.move(0, back); hole(m, in, t0, t1, FLOOR, yA, {t, 1.7, FLOOR + .5, 4.4, true}, .3, true, yA); archivolt(m, in, t, FLOOR + 4.9 - .85, .85, 1.08, .07, 8, false, false);
    }
    if (!lv()) put(m, f, {s.first, FLOOR, .3}, {s.second, FLOOR, .3}, {s.second, FLOOR, back}, {s.first, FLOOR, back}, {0, 1, 0}, IN, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); if (!lv()) put(m, f, {s.first, yA - .06, 0}, {s.second, yA - .06, 0}, {s.second, yA - .06, back}, {s.first, yA - .06, back}, {0, -1, 0}, ST, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); wall(m, f, s.first, s.second, LOW, FLOOR, .3);
    // its order: a column on every pier, the entablature broken forward over it, a pedestal, a worthy
    const double H = T1 - yA, out = .52, bw = .56, dr = dc + r * 1.02; double from = s.first;
    for (int i = 0; i <= n; i++) {
      const double t = a + B * i; slab(m, f, t - .72, t + .72, LOW, FLOOR + PED, 0, dc + .72, TR, PLAIN); run(m, f, t - .72, t + .72, FLOOR + PED, dc + .72, {{0, 0}, {0, .05}, {.07, .05}, {.12, 0}, {.12, -1.06}}, 1, 1); column(m, f, t, dc, FLOOR + PED + .12, yA, r);
      if (!lv()) entablature(m, f, from, t - bw, yA, H, .16, out, 0, 0, .56); entablature(m, f, t - bw, t + bw, yA, H, dr, out, 1, 1, .56, .1); from = t + bw;
      if (statues) { slab(m, f, t - .58, t + .58, T1 - .02, T1 + .14, dr - .66, dr + .50); slab(m, f, t - .50, t + .50, T1 + .14, T1 + .62, dr - .58, dr + .42); run(m, f, t - .50, t + .50, T1 + .62, dr + .42, {{0, 0}, {.03, .06}, {.10, .06}, {.10, -1.0}}, 1, 1, dr - .58); figure(m, k, f, t, T1 + .72, dr - .08, MAN_H); }
    }
    if (lv()) from = s.first; entablature(m, f, from, s.second, yA, H, .16, out, 0, 0, .56);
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
  if (lv()) { const size_t v = m.vertexCount(); const V3 a = f.at(t, 0, d); (void)a; const auto q = [&](double p, double e) { return C{t + p * w / 2, 0, d + e * dep / 2}; }; for (int k = 0; k < 4; k++) { const double x0 = k == 1 ? 1 : k == 3 ? -1 : k ? 1 : -1, x1 = k == 1 ? 1 : k == 3 ? -1 : -x0, z0 = k == 0 ? 1 : k == 2 ? -1 : k == 1 ? 1 : -1, z1 = k == 0 ? 1 : k == 2 ? -1 : -z0; C A = q(x0, z0), B = q(x1, z1); put(m, f, {A.t, y0, A.d}, {B.t, y0, B.d}, {B.t, y1 + .5, B.d}, {A.t, y1 + .5, A.d}, {k == 1 ? 1.0 : k == 3 ? -1.0 : 0, 0, k == 0 ? 1.0 : k == 2 ? -1.0 : 0}, ST, PLAIN, {0, 3}, {0, 3}, {0, 0}, {0, 0}); } put(m, f, {t - w / 2, y1 + .5, d + dep / 2}, {t + w / 2, y1 + .5, d + dep / 2}, {t + w / 2, y1 + .5, d - dep / 2}, {t - w / 2, y1 + .5, d - dep / 2}, {0, 1, 0}, ST, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); (void)v; return; }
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
    else { hole(m, f, a, b, sill, 5.2, {t, 1.7, sill, 4.7 - sill, false}, .5, true, yA); wall(m, f, a, b, 5.2, yA, 0, ASHLAR, yA); size_t v = m.vertexCount(); R::frame(m, f, {t, 1.7, sill, 4.7 - sill, false}, .2, .1, TR, 1); dress(m, v); const Fr o = f; const V3 n = f.dir(0, 0, 1); v = m.vertexCount(); if (!lv()) for (int j = 0; j < 12; j++) { const double p = j * M_PI / 6, q = p + M_PI / 6; auto P = [&](double e, double z, double x) { return o.at(t + std::cos(e) * z, 6.5 + std::sin(e) * z, x); }; m.quad({{P(p, .62, .12), P(q, .62, .12), P(q, .95, .12), P(p, .95, .12)}}, n, {{code(MOULD, j * .8, EGG0), code(MOULD, j * .8 + .8, EGG0), code(MOULD, j * .8 + .8, EGG1), code(MOULD, j * .8, EGG1)}}, TR, TAG()); m.quad({{P(p, .95, 0), P(q, .95, 0), P(q, .95, .12), P(p, .95, .12)}}, f.dir(std::cos(p + .26), std::sin(p + .26), 0), UVQ, TR, 0); } dress(m, v); if (lv() < 2) for (int j = 0; j < 6; j++) { const double p = j * M_PI / 3; m.quad({{o.at(t, 6.5, .02), o.at(t + std::cos(p) * .63, 6.5 + std::sin(p) * .63, .02), o.at(t + std::cos(p + M_PI / 6) * .63, 6.5 + std::sin(p + M_PI / 6) * .63, .02), o.at(t + std::cos(p + M_PI / 3) * .63, 6.5 + std::sin(p + M_PI / 3) * .63, .02)}}, n, UVQ, Rgb{.05, .055, .065}, surfaceTag("metal")); } }
    // the first floor and the low storey
    if (mid) { hole(m, f, a, b, T1, yC, {t, 2.6, yB, 3.75, true}, .5, true, yC); archivolt(m, f, t, yB + 3.75 - 1.3, 1.3, 1.62, .1, 8, true, false); slab(m, f, t - 1.7, t + 1.7, yB - .2, yB, 0, .3); carved(m, f, t - 1.5, t + 1.5, T1 + .15, yB - .25, .05, SWAG, 1); }
    else { const R::Op o{t, 1.55, yB + .1, 3.0, false}; hole(m, f, a, b, T1, yC, o, .5, true, yC); const size_t v = m.vertexCount(); R::frame(m, f, o, .2, .1, TR, 0); R::pedi(m, f, t - 1.3, t + 1.3, yB + 3.5, .62, .36, TR, false, .12); dress(m, v); carved(m, f, t - .9, t + .9, T1 + .15, yB - .15, .05, SWAG, 1); }
    hole(m, f, a, b, yD, yE, {t, 1.25, yD + .25, 1.35, mid}, .4, true, yE); { const size_t v = m.vertexCount(); if (!mid) R::frame(m, f, {t, 1.25, yD + .25, 1.35, false}, .16, .08, TR, 0); dress(m, v); }
  }
  for (double p : w.pairs) carved(m, f, p - .72, p + .72, yD + .35, yE - .2, .06, SWAG, 1);
  // the orders: pedestals, columns in pairs, the entablatures broken forward over them, groups on top
  std::vector<double> ps = w.pairs; std::sort(ps.begin(), ps.end()); const double e = .45, half = 1.02; double x0 = -w.hw;
  auto belts = [&](double a, double b, double out, bool L, bool Rr) { if (lv()) { if (b != w.hw) return; a = -w.hw; out = .16; L = true; } entablature(m, f, a, b, yA, H, out, .5, L, Rr, .56, L && Rr && out > .5 ? .1 : 0); entablature(m, f, a, b, yC, yD - yC, out, .42, L, Rr, .50, L && Rr && out > .5 ? .1 : 0); };
  for (double p : ps) {
    belts(x0, p - half, .16, x0 < -w.hw + .01, false); belts(p - half, p + half, D1 + .12, true, true); x0 = p + half;
    if (lv() == 2) continue; slab(m, f, p - half, p + half, LOW, FLOOR + PED, 0, d0 + .62); run(m, f, p - half, p + half, FLOOR + PED, d0 + .62, {{0, 0}, {0, .05}, {.07, .05}, {.12, 0}, {.12, -.9}}, 1, 1); slab(m, f, p - half, p + half, T1, yB, 0, d0 + .62); run(m, f, p - half, p + half, yB - .1, d0 + .62, {{0, 0}, {0, .05}, {.06, .05}, {.10, 0}, {.10, -.9}}, 1, 1); if (!lv()) put(m, f, {p - .8, T1 + .15, d0 + .63}, {p + .8, T1 + .15, d0 + .63}, {p + .8, yB - .2, d0 + .63}, {p - .8, yB - .2, d0 + .63}, {0, 0, 1}, TR, RINCEAU, {0, 0}, {1, 0}, {1, 1}, {0, 1});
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
inline void medal(MB& m, const Fr& f, double t, double y, double r, bool glass);
/** Sully, Richelieu, Denon: the orders, the storey of caryatids under the great pediment, the square dome between its chimneys */
inline void topStorey(MB& m, Cast& k, const Fr& f, double hw, double y0 = yF, bool nested = false) {   // f: the face of the storey
  const double y1 = y0 + 7.3, y2 = y0 + 9; const double X[3] = {-hw * .62, 0, hw * .62}; for (int i = 0; i < 3; i++) { const double a = i ? (X[i - 1] + X[i]) / 2 : -hw, b = i < 2 ? (X[i] + X[i + 1]) / 2 : hw; hole(m, f, a, b, y0 - .3, y1, {X[i], 2.1, y0 + 1.5, 4.9, true}, .5, true, y1); archivolt(m, f, X[i], y0 + 6.4 - 1.05, 1.05, 1.38, .10, 8, true, true); slab(m, f, X[i] - 1.4, X[i] + 1.4, y0 + 1.3, y0 + 1.5, 0, .3); carved(m, f, X[i] - 1.2, X[i] + 1.2, y0 + .3, y0 + 1.2, .05, SWAG, 1); }
  for (double p : {-hw + .95, X[0] / 2, X[2] / 2, hw - .95}) { slab(m, f, p - .95, p + .95, y0 - .2, y0 + 1.4, 0, .95); run(m, f, p - .95, p + .95, y0 + 1.4, .95, {{0, .02}, {.05, .08}, {.14, .08}, {.14, -.95}}, 1, 1); for (double q : {-.46, .46}) figure(m, k, f, p + q, y0 + 1.54, .52, 4.35); entablature(m, f, p - 1.0, p + 1.0, y1 - .75, .75, .85, .16, 1, 1, .5, .1); }
  entablature(m, f, -hw, hw, y1, y2 - y1, .55, .75, 1, 1, .62);
  const size_t v = m.vertexCount(); R::pedi(m, f, -hw - 1.1, hw + 1.1, y2 + .05, hw * .40, 1.25, TR, false, .45); dress(m, v); const double h = hw * .40 - .75; for (double s : {-1.0, 1.0}) put(m, f, {s * .1, y2 + .2, .47}, {s * (hw - .9), y2 + .2, .47}, {s * .1, y2 + .2 + h, .47}, {s * .1, y2 + .2 + h, .47}, {0, 0, 1}, TR, RINCEAU, {0, 0}, {1.2, 0}, {0, .95}, {0, .95});
  if (nested && lv() < 2) {   // the clock's pavilion: a round pediment and a small pointed one inside the great one
    const size_t w = m.vertexCount(); R::pedi(m, f, -hw * .66, hw * .66, y2 + .1, hw * .27, 1.12, TR, true, .55); R::pedi(m, f, -hw * .36, hw * .36, y2 + .12, hw * .15, 1.02, TR, false, .66); dress(m, w); medal(m, f.move(0, .66), 0, y2 + .62, .30, false); for (double s : {-1.0, 1.0}) { Pose p; p.flat = .5; p.lean = -s * .85; p.mirror = s > 0; worthy(m, f, s * hw * .54, y2 + .2, .62, 2.3, k.next++, p); p.lean = -s * 1.05; worthy(m, f, s * hw * .20, y2 + hw * .15 + .1, .62, 1.5, k.next++, p); } return;
  }
  for (int i = -4; i <= 4; i++) { const double t = i * hw * .15, a = 1 - std::fabs(t) / hw; figure(m, k, f, t, y2 + .15, .70, std::max(.8, h * a * .92), i != 0); }   // the pediment's people
}
/** far off: a body of plain walls under a broad band, dark panes on its front (and back) */
inline void body(MB& m, double x0, double x1, double z0, double z1, double y0, double y1, double band, bool back, const std::vector<R::Op>& panes) {
  const double cx = (x0 + x1) / 2, cz = (z0 + z1) / 2, hx = (x1 - x0) / 2, hz = (z1 - z0) / 2; const V2 o{0, 30}, u = code(PLAIN, 0, 30);
  for (int i = 0; i < 4; i++) { const Fr f = i == 0 ? Fr{cx, z0, 0, -1} : i == 1 ? Fr{cx, z1, 0, 1} : i == 2 ? Fr{x0, cz, -1, 0} : Fr{x1, cz, 1, 0}; const double h = i < 2 ? hx : hz; wall(m, f, -h, h, y0, y1 - band, 0, PLAIN); put(m, f, {-h, y1 - band, 0}, {h, y1 - band, 0}, {h + .8, y1, .8}, {-h - .8, y1, .8}, {0, -.4, 1}, TR, PLAIN, o, o, o, o); if (i == 0 || (i == 1 && back)) for (const R::Op& p : panes) m.quad({{f.at(p.t - p.w / 2, p.sill, .14), f.at(p.t + p.w / 2, p.sill, .14), f.at(p.t + p.w / 2, p.sill + p.h, .14), f.at(p.t - p.w / 2, p.sill + p.h, .14)}}, f.dir(0, 0, 1), p.arch ? std::array<V2, 4>{{u, u, u, u}} : P0::UV, p.arch ? Rgb{.15, .13, .10} : GL, p.arch ? TAG() : 0); }
}
TUNE(double, COURT_Y, 1.7);     // the Cour Carrée's paving in the model's heights, m
struct Storeys { double y, y1, y2, y3, y4, y5, y6; };   // the paving; the ground order's entablature; the first floor's; the attic's cornice
inline Storeys storeys() { const double y = COURT_Y; return {y, y + 6.3, y + 7.3, y + 13.4, y + 14.8, y + 18.9, y + 20.4}; }
inline void horloge(MB& m, Cast& k, const Fr& f, double hw, double tw, double deep);
inline Fr u_(const Fr& f, double T) { return f.move(0, -T); }
inline void grand(MB& out, Cast& k, const P& at, const P& dir, const P0::PavOpts& o) {
  const double J = o.both ? storeys().y6 - yF : 0;   // the clock's pavilion stands over the court's higher cornice
  if (lv() == 2) {
    MB q; const double tw = 10.6, T = 1.3, cz = o.d / 2; body(q, -o.hw, o.hw, 0, o.d, LOW, yF, 1.8, o.both, {{-6.75, 3, LOW, 12, true}, {0, 3.4, LOW, 12, true}, {6.75, 3, LOW, 12, true}, {-6.75, 1.6, yB, 3.2, false}, {0, 2.4, yB, 3.4, false}, {6.75, 1.6, yB, 3.2, false}}); body(q, -tw, tw, T, o.d - T, yF - .1, 30 + J, 1.6, o.both, {{-6.6, 2, yF + J + 1.4, 4.6, false}, {0, 2, yF + J + 1.4, 4.6, false}, {6.6, 2, yF + J + 1.4, 4.6, false}}); if (J > 0) body(q, -o.hw, o.hw, o.d - 5, o.d + .1, yF - .1, yF + J, 1.2, false, {});
    q.quad({{{-o.hw, yF, 0}, {o.hw, yF, 0}, {o.hw, yF, o.d}, {-o.hw, yF, o.d}}}, {0, 1, 0}, P0::UV, P0::LEAD, FIXED); for (int s = 0; s < (o.both ? 2 : 1); s++) { const double z = s ? o.d - T + .7 : T - .7, n = s ? 1 : -1; const V2 u = code(PLAIN, 0, 30); q.quad({{{-tw - 1.4, 30 + J, z}, {tw + 1.4, 30 + J, z}, {0, 34.3 + J, z}, {0, 34.3 + J, z}}}, {0, 0, n}, {{u, u, u, u}}, TR, TAG()); }
    palaces::squareDome(q, 0, cz, 30.0 + J, 9.8, P0::DOME_H + .5, P0::SLATE, 2, cz - T - .3); for (double s : {-1.0, 1.0}) stack(q, Fr{s * tw, cz, s, 0}, 0, -1.6, 2.6, 1.6, 30 + J, 30.6 + J + P0::DOME_H * .86); P0::placePav(out, q, at, dir); return;
  }
  MB q; const double hw = o.hw, d = o.d, T = 1.3, tw = 10.6; Lay w; w.hw = hw; w.mid = 3.4; w.side = 2.7; w.bays = {-6.75, 0, 6.75}; w.pairs = {-10.35, -3.25, 3.25, 10.35}; w.corner = 11.6; if (hw > 16) { w.bays.push_back(-13.5); w.bays.push_back(13.5); w.corner = 15.6; }
  auto front = [&](const std::vector<double>& gates) { const Fr f{0, 0, 0, -1}; order(q, k, f, w, gates, d / 2 + .05); if (J > 0) { const Fr u = f.move(0, -T); wall(q, u, -tw, tw, yF - .3, yF + J - .28, 0, ASHLAR, yF + J); for (double x : {-7.0, 0.0, 7.0}) carved(q, u, x - 2.4, x + 2.4, yF + .5, yF + J - .7, .05, SWAG); run(q, u, -tw, tw, yF + J - .5, 0, {{0, 0}, {0, .05, MOULD, EGG0, EGG1}, {.16, .16}, {.16, .3}, {.3, .34}, {.34, 0}}, 1, 1); } topStorey(q, k, u_(f, T), tw, yF + J, J > 0); if (lv()) return; SignSpec ss; ss.type = "flat"; ss.text = o.name; ss.h = 0.34; ss.w = 4.0; ss.face = "roman"; ss.colour = Rgb{0.42, 0.34, 0.2}; ss.tracking = 0.2; ss.lit = "none"; sign(q, ss, signPoint(0, 15.98, -.21, SIGN_PI));
    if (o.clock) { ClockOpts co; co.dial = Rgb{0.1, 0.1, 0.11}; co.rim = Rgb{0.78, 0.62, 0.28}; co.marks = Rgb{0.85, 0.72, 0.4}; co.hands = Rgb{0.85, 0.72, 0.4}; clockFace(q, 0, yD + 1.05, -.24, 0, -1, .92, co); } };
  front(o.gates); { MB b; std::swap(b, q); if (o.both) { const Fr f{0, 0, 0, -1}; const double y6 = storeys().y6; horloge(q, k, f, hw, tw, d / 2 + .05); topStorey(q, k, u_(f, T), tw, yF + J, true); for (double s : {-1.0, 1.0}) wall(q, Fr{s * hw, 2.5, s, 0}, -2.5, 2.5, yF - .2, y6, -.01, ASHLAR, y6); put(q, f, {-hw, y6, 0}, {hw, y6, 0}, {hw, y6, -5}, {-hw, y6, -5}, {0, 1, 0}, P0::LEAD, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); put(q, Fr{0, 5, 0, 1}, {-hw, yF - .1, 0}, {hw, yF - .1, 0}, {hw, y6, 0}, {-hw, y6, 0}, {0, 0, 1}, ST, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); if (!lv()) { ClockOpts co; co.dial = Rgb{.1, .1, .11}; co.rim = Rgb{.78, .62, .28}; co.marks = Rgb{.85, .72, .4}; co.hands = Rgb{.85, .72, .4}; clockFace(q, 0, storeys().y4 + 2.1, -.78, 0, -1, .92, co); } } else { const Fr f{0, 0, 0, -1}; std::vector<Gate> gs; for (double x : o.gates) gs.push_back({hw - x, 4.4, 7.62}); MB p; P0::ground(p, 2 * hw, yF, gs, d, {}, ST); P0::into(q, p, {-hw, 0}, 1, 0); const size_t v = 0; dress(q, v); (void)f; } std::swap(b, q); P0::into(q, b, {0, d}, -1, 0); }
  for (double s : {-1.0, 1.0}) { flank(q, Fr{s * hw, d / 2, s, 0}, d / 2); const Fr f{s * tw, d / 2, s, 0}; const double h = d / 2 - T; wall(q, f, -h, h, yF - .3, 28.3 + J, 0, ASHLAR, 28.3 + J); entablature(q, f, -h, h, 28.3 + J, 1.7, .02, .8, 1, 1, .62); stack(q, f, 0, -1.6, 2.6, 1.6, 30 + J, 30.6 + J + P0::DOME_H * .86); }
  block(q, -hw + .03, hw - .03, .03, d - .03, yF - .2, yF - .02, P0::LEAD); const double cz = d / 2, top = 30.6 + J + P0::DOME_H - .3; palaces::squareDome(q, 0, cz, 30.0 + J, 9.8, P0::DOME_H + .5, P0::SLATE, lv() == 0 ? 8 : lv() == 1 ? 4 : 2, d / 2 - T - .3);
  for (const auto& g : {std::array<double, 4>{-3.2, -2.2, 3.2, -2.2}, {3.2, -2.2, 3.2, 2.2}, {3.2, 2.2, -3.2, 2.2}, {-3.2, 2.2, -3.2, -2.2}}) R::hdv::crest(q, k.kit, {g[0], top, cz + g[1]}, {g[2], top, cz + g[3]}, 1.1);
  if (o.flag && lv() < 2) { const double y = 30.6 + J + P0::DOME_H; prism(q, 0, cz, y - .5, y + 7.5, .07, 4, P0::DARK, FIXED); const std::array<Rgb, 3> C3 = {hex("#1d3f8c"), hex("#eeeeee"), hex("#c8202f")}; for (int i = 0; i < 3; i++) for (double s : {-1.0, 1.0}) q.quad({{{.05 + i * .75, y + 5.2, cz}, {.8 + i * .75, y + 5.3, cz}, {.8 + i * .75, y + 7.1, cz}, {.05 + i * .75, y + 7.0, cz}}}, {0, 0, s}, UVQ, C3[(size_t)i], FIXED); }
  P0::placePav(out, q, at, dir);
}
/** the lesser ones on the court's corners: the orders, the great stone lucarne, the tall roof cut off under its crest */
inline void corner(MB& out, Cast& k, const P& at, const P& dir, const P0::RoofOpts& o) {
  const double up = o.eaves > 23 ? o.eaves - 22 : 0;   // Flore and Marsan have a storey more
  if (lv() == 2) {
    MB q; const double hw = o.hw, d = o.d, e = yF + up, top = e + o.rise + 1.2, ix = hw * .42, iz = d / 2 * .42; body(q, -hw, hw, 0, d, LOW, e, 1.8, false, {{0, 3.2, LOW, 12, true}, {-5.75, 1.6, yB, 3.2, false}, {0, 2.4, yB, 3.4, false}, {5.75, 1.6, yB, 3.2, false}}); R::slopes(q, -hw + .5, hw - .5, .7, d - .7, e, top, ix, ix, iz, iz, P0::SLATE, k.kit.slate); body(q, -3.1, 3.1, .5, 5, e - .1, e + 7.8, .8, false, {{0, 2.1, e + .7, 4.4, false}}); P0::placePav(out, q, at, dir); return;
  }
  MB q; const double hw = o.hw, d = o.d, yF = louvre_rich::yF + up, top = yF + o.rise + 1.2; Lay w; w.hw = hw; w.mid = 3.2; w.side = 1.8; w.bays = {-5.75, 0, 5.75}; w.pairs = {-3.2, 3.2}; w.corner = hw - 1.7; const Fr f{0, 0, 0, -1}; order(q, k, f, w, {}, 1);
  flank(q, Fr{-hw, d / 2, -1, 0}, d / 2); flank(q, Fr{hw, d / 2, 1, 0}, d / 2); if (up > 0) { const double y = louvre_rich::yF; for (int i = 0; i < 4; i++) { const Fr g = i == 0 ? Fr{0, 0, 0, -1} : i == 1 ? Fr{0, d, 0, 1} : i == 2 ? Fr{-hw, d / 2, -1, 0} : Fr{hw, d / 2, 1, 0}; const double h = i < 2 ? hw : d / 2; const int n = std::max(1, (int)std::lround(2 * h / 5.4)); for (int j = 0; j < n; j++) hole(q, g, -h + 2 * h * j / n, -h + 2 * h * (j + 1) / n, y - .1, yF - 1.6, {-h + 2 * h * (j + .5) / n, 1.7, y + 1, up - 3.4, false}, .4, true, yF - 1.6); entablature(q, g, -h, h, yF - 1.7, 1.7, .02, .9, 1, 1, .62); } }
  { const Fr b{0, d, 0, 1}; wall(q, b, -hw, hw, LOW, yE, 0, ASHLAR, yE); entablature(q, b, -hw, hw, yE, louvre_rich::yF - yE, .02, .95, 1, 1, .62); }
  { const Fr g = f.move(0, -.5); const double y = yF; rail(q, g, -hw + .2, -3.7, y, 1.0, .2, 2); rail(q, g, 3.7, hw - .2, y, 1.0, .2, 2); hole(q, g, -3.1, 3.1, y - .1, y + 5.9, {0, 2.1, y + .7, 4.4, true}, .5, true, y + 5.9); archivolt(q, g, 0, y + 5.1 - 1.05, 1.05, 1.4, .1, 8, true, true); for (double s : {-1.0, 1.0}) { put(q, g, {s * 3.1, y - .1, 0}, {s * 3.1, y + 5.9, 0}, {s * 3.1, y + 5.9, -5}, {s * 3.1, y - .1, -5}, {s, 0, 0}, ST, ASHLAR, {0, 6}, {0, 0}, {0, 0}, {0, 6}); slab(q, g, s * 2.35 - .5, s * 2.35 + .5, y - .1, y + 1.2, 0, .75); figure(q, k, g, s * 2.35, y + 1.2, .42, 3.5); figure(q, k, g, s * (hw - .9), y + 1.1, .2, 2.1); figure(q, k, g, s * 2.3, y + 7.0, .3, 2.0); figure(q, k, g, s * 1.2, y + 7.5, .3, 2.1, true);
      if (!lv()) for (int i = 0; i < 5; i++) { const double a = i / 5.0, b = (i + 1) / 5.0; put(q, g, {s * (3.1 + 2.2 * a), y, .02}, {s * (3.1 + 2.2 * b), y, .02}, {s * (3.1 + 2.2 * b), y + 3.0 * (1 - b) * (1 - b) + .3, .02}, {s * (3.1 + 2.2 * a), y + 3.0 * (1 - a) * (1 - a) + .3, .02}, {0, 0, 1}, TR, RINCEAU, {a, 0}, {b, 0}, {b, .9}, {a, .9}); } }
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
// ---------------------------------------------------------------- the other fronts: flat bays, their carving left to the shader; only what throws a shadow one sees is modelled
/** a pilaster: fluted shaft, a capital that leans out, a plain foot; k BANDS or BOSS: a rough one without a capital */
inline void pilaster(MB& m, const Fr& f, double t, double w, double y0, double y1, double d, int k = FLUTE) {
  if (lv() == 2) return; const double h = k == FLUTE ? w * 1.2 : 0, c = y1 - h, a = t - w / 2, b = t + w / 2, n = std::max(3.0, std::round(w / .11)); const V2 o{0, 30};
  put(m, f, {a, y0, d}, {b, y0, d}, {b, c, d}, {a, c, d}, {0, 0, 1}, TR, k, k == FLUTE ? V2{.5, c - y0} : V2{0, y1 - y0}, k == FLUTE ? V2{n + .5, c - y0} : V2{w, y1 - y0}, k == FLUTE ? V2{n + .5, 0} : V2{w, 0}, k == FLUTE ? V2{.5, 0} : V2{0, 0});
  for (double s : {-1.0, 1.0}) put(m, f, {t + s * w / 2, y0, 0}, {t + s * w / 2, y0, d}, {t + s * w / 2, c, d}, {t + s * w / 2, c, 0}, {s, 0, 0}, TR, PLAIN, o, o, o, o);
  if (h > 0) { put(m, f, {a, c, d + .01}, {b, c, d + .01}, {b + .10, y1, d + .13}, {a - .10, y1, d + .13}, {0, -.1, 1}, TR, CAPITAL, {-1, .01}, {1, .01}, {1, .99}, {-1, .99}); for (double s : {-1.0, 1.0}) put(m, f, {t + s * w / 2, c, 0}, {t + s * w / 2, c, d}, {t + s * (w / 2 + .1), y1, d + .13}, {t + s * (w / 2 + .1), y1, 0}, {s, -.1, 0}, TR, PLAIN, o, o, o, o); if (!lv()) slab(m, f, a - .07, b + .07, y0, y0 + w * .5, 0, d + .07); }
}
/** a window's flat stone frame and its sill; hood 1 triangular, 2 round, on two scrolls */
inline void trim(MB& m, const Fr& f, const R::Op& o, int hood = 0, double w = .2) {
  const double a = o.t - o.w / 2, b = o.t + o.w / 2, top = o.arch ? o.sill + o.h - o.w / 2 : o.sill + o.h, d = .07; const V2 p{0, 30}; auto q = [&](double x0, double x1, double y0, double y1) { put(m, f, {x0, y0, d}, {x1, y0, d}, {x1, y1, d}, {x0, y1, d}, {0, 0, 1}, TR, PLAIN, p, p, p, p); };
  if (!lv()) { q(a - w, a, o.sill, top); q(b, b + w, o.sill, top); if (!o.arch) q(a - w, b + w, top, top + w); slab(m, f, a - w * 1.5, b + w * 1.5, o.sill - .18, o.sill, 0, .2); }
  if (hood && lv() < 2) { const double y = o.sill + o.h + w; if (!lv()) { for (double s : {-1.0, 1.0}) { const double c = o.t + s * (o.w / 2 + w + .14); put(m, f, {c - .13, y - .75, .08}, {c + .13, y - .75, .08}, {c + .13, y + .18, .34}, {c - .13, y + .18, .34}, {0, -.2, 1}, TR, CAPITAL, {-.45, .02}, {.45, .02}, {.45, .66}, {-.45, .66}); } carved(m, f, a - w, b + w, y, y + .24, .08, RINCEAU); } const size_t v = m.vertexCount(); R::pedi(m, f, a - w - .42, b + w + .42, y + .24, o.w * (hood == 2 ? .30 : .36), .42, TR, hood == 2, .12); dress(m, v); }
}
/** a niche with somebody in it */
inline void niche(MB& m, Cast& k, const Fr& f, double t0, double t1, double y0, double y1, const R::Op& o, double under) {
  hole(m, f, t0, t1, y0, y1, o, .5, false, under, ASHLAR, 8, {.42, .34, .235}); if (lv() == 2) return; const Rgb in{.52, .425, .30}; if (lv() == 1) { Pose p; worthy(m, f, o.t, o.sill + .2, .12, o.h * .76, k.next++, p); return; } wall(m, f, o.t - o.w / 2 - .02, o.t + o.w / 2 + .02, o.sill - .02, o.sill + o.h + .02, -.5, PLAIN, 99, in); slab(m, f, o.t - .34, o.t + .34, o.sill, o.sill + .25, -.45, .06); { const int i = k.next++; Pose p; p.niche = true; p.flat = .72; p.turn = (R::rnd(i, 5) - .5) * .5; p.mirror = R::rnd(i, 9) > .5; worthy(m, f, o.t, o.sill + .25, -.16, o.h * .76, i, p); }
}
/** spans of [a, b] that no gate cuts; each gate gets its arch through the building and plain wall up to `top` */
inline std::vector<std::pair<double, double>> gated(MB& m, const Fr& f, double a, double b, double L, double top, const std::vector<Gate>& gates, double D, int kind) {
  std::vector<std::pair<double, double>> z, out; for (const Gate& g : gates) if (g.x > a && g.x < b) z.push_back({std::max(a, g.x - g.w / 2 - .9), std::min(b, g.x + g.w / 2 + .9)}); std::sort(z.begin(), z.end()); std::vector<std::pair<double, double>> j; for (const auto& q : z) { if (!j.empty() && q.first < j.back().second + 2.2) j.back().second = std::max(j.back().second, q.second); else j.push_back(q); }
  double at = a; (void)L; for (const auto& q : j) {
    if (q.first - at > .05) out.push_back({at, q.first}); at = q.second; std::vector<Gate> gs; for (const Gate& g : gates) if (g.x > q.first && g.x < q.second) gs.push_back({g.x - q.first, g.w, g.crown});
    if (lv() == 2) { wall(m, f, q.first, q.second, LOW, top, 0, PLAIN); for (const Gate& g : gs) { const V2 u = code(PLAIN, 0, 30); m.quad({{f.at(q.first + g.x - g.w / 2, LOW, .14), f.at(q.first + g.x + g.w / 2, LOW, .14), f.at(q.first + g.x + g.w / 2, g.crown - .8, .14), f.at(q.first + g.x - g.w / 2, g.crown - .8, .14)}}, f.dir(0, 0, 1), {{u, u, u, u}}, Rgb{.13, .115, .09}, TAG()); } continue; }
    MB p, w; P0::ground(p, q.second - q.first, top, gs, D, {}, ST); P0::into(w, p, {q.first, 0}, 1, 0); dress(w, 0, kind, top); P0::into(m, w, {f.ox, f.oz}, f.tx(), f.tz()); for (const Gate& g : gs) archivolt(m, f, q.first + g.x, g.crown - g.w / 2, g.w / 2, g.w / 2 + .5, .12, 12, true, true);
  }
  if (b - at > .05) out.push_back({at, b}); return out;
}
inline double pitch(double len, double want, int& n) { WANT = want; if (lv() == 2) want *= 4; n = std::max(1, (int)std::lround(len / want)); return len / n; }
using FrontFn = std::function<void(MB&, Cast&, const Fr&, double, double, double, const std::vector<Gate>&, double)>;   // from, to, the whole length, the gates, the building's depth

/** the Grande Galerie to the Seine (and, after it, the fronts on the Carrousel): a banded foot with small windows, a mezzanine, tall windows and niches between coupled pilasters, broad pediments by turns pointed and round */
inline void river(MB& m, Cast& k, const Fr& f, double a, double b, double L, const std::vector<Gate>& gates, double D) {
  const double y1 = 7.9, y2 = 8.7, y3 = 11.9, y4 = 12.5, y5 = 18.2, y6 = 19.9; auto near = [&](double x, double w) { return P0::nearGate(gates, x, w); };
  int n; const double B = pitch(b - a, 7.6, n);
  for (const auto& s : gated(m, f, a, b, L, y3, gates, D, BANDS)) {
    int h; const double c = pitch(s.second - s.first, lv() == 2 ? 3.8 : B / 2, h); for (int i = 0; i < h; i++) {
      const double t0 = s.first + c * i, t1 = t0 + c, t = (t0 + t1) / 2; if (c < 2.2) { wall(m, f, t0, t1, LOW, y1, 0, BANDS, y1); wall(m, f, t0, t1, y1, y3, 0, ASHLAR, y3); continue; }
      const R::Op lo{t, 1.35, 4.3, 2.0, false}, me{t, 1.3, 9.15, 2.2, false}; wall(m, f, t0, t1, LOW, 3.6, 0, BANDS, y1); hole(m, f, t0, t1, 3.6, y1, lo, .45, true, y1, BANDS); hole(m, f, t0, t1, y1, y3, me, .35, true, y3); trim(m, f, lo); trim(m, f, me);
      for (double q : {-.52, .52}) if (i > 0 || q > 0) { pilaster(m, f, t0 + q, .62, LOW, y1, .16, (i & 1) ? BOSS : BANDS); pilaster(m, f, t0 + q, .5, y2, y3, .10, PLAIN); }
    }
    carved(m, f, s.first, s.second, y1 - .02, y1 + .5, .05, RINCEAU); run(m, f, s.first, s.second, y1 + .48, 0, {{0, .05}, {0, .08, MOULD, EGG0, EGG1}, {.12, .2}, {.12, .34}, {.26, .36}, {.32, 0}}); entablature(m, f, s.first, s.second, y3 - .75, .75, .10, .28, 0, 0, .9);
  }
  run(m, f, a, b, y3, 0, {{0, .1}, {0, .22}, {.18, .40}, {.38, .42}, {.44, .12}, {y4 - y3, .08}, {y4 - y3, 0}});
  if (lv() == 2) {
    const int q = std::max(1, (int)std::lround((b - a) / 7.6)); const double w = (b - a) / q; const V2 o{0, 30}; wall(m, f, a, b, y3, y5, 0, ASHLAR, y5); for (int i = 0; i < q; i += 24) { const int e = std::min(q, i + 24); row(m, f, a + w * i, a + w * e, y4 + .5, y4 + 5.05, e - i, 2.15 / w); }
    for (int i = 0; i < q; i++) { const double x = a + w * (i + .5), h = w * .355, e = i & 1 ? .55 : .08; put(m, f, {x - h, y6, .5}, {x + h, y6, .5}, {x + h * e, y6 + 1.75, .5}, {x - h * e, y6 + 1.75, .5}, {0, 0, 1}, TR, PLAIN, o, o, o, o); } n = 0;
  }
  for (int i = 0; i < n; i++) {
    const double x = a + B * (i + .5), t0 = x - B / 4, t1 = x + B / 4; bool tall = false; for (const Gate& g : gates) if (g.crown > y3 - .8 && std::fabs(g.x - x) < g.w / 2 + 1.2) tall = true; (void)tall;
    const R::Op w{x, 2.15, y4 + .5, 4.55, false}; hole(m, f, t0, t1, y3, y5, w, .45, true, y5); trim(m, f, w, 0, .26);
    for (int s = 0; s < 2; s++) { const double e0 = s ? t1 : x - B / 2, e1 = s ? x + B / 2 : t0, c = s ? x + B / 2 : x - B / 2; if (s && i + 1 < n) continue; if (!s && i > 0) { niche(m, k, f, c - B / 4, c + B / 4, y3, y5, {c, 1.25, y4 + 1.1, 2.9, true}, y5); if (!lv()) { carved(m, f, c - .75, c + .75, y4 + .25, y4 + .85, .05, SWAG, 1); const size_t v = m.vertexCount(); R::pedi(m, f, c - 1.15, c + 1.15, y4 + 4.35, .5, .34, TR, true, .10); dress(m, v); } } else wall(m, f, e0, e1, y3, y5, 0, ASHLAR, y5); }
    for (double q : {-1.0, 1.0}) for (double e : {-.42, .42}) pilaster(m, f, x + q * B / 4 + e, .5, y4, y5, .2);
    if (!lv()) for (double q : {-1.0, 1.0}) put(m, f, {x + q * B / 4 - .15, y4 + .6, .03}, {x + q * B / 4 + .15, y4 + .6, .03}, {x + q * B / 4 + .15, y5 - 1, .03}, {x + q * B / 4 - .15, y5 - 1, .03}, {0, 0, 1}, TR, RINCEAU, {0, .1}, {0, .9}, {5, .9}, {5, .1});
    const bool round = i & 1; const double hw = B * .355; const size_t v = m.vertexCount(); if (lv() == 2) { if (!(i & 1)) continue; } R::pedi(m, f, x - hw, x + hw, y6, round ? 1.7 : 1.9, .75, TR, round, .22); dress(m, v); if (!lv()) { carved(m, f, x - 1.45, x + 1.45, y6 + .28, y6 + 1.22, .26, SWAG, 1); const V2 o{0, 30}; put(m, f, {x - hw, y6 + .02, .7}, {x + hw, y6 + .02, .7}, {x + hw, y6 + .02, -1}, {x - hw, y6 + .02, -1}, {0, 1, 0}, TR, PLAIN, o, o, o, o); }
  }
  entablature(m, f, a, b, y5, y6 - y5, .2, .72, 0, 0, .6);
}
/** the Rue de Rivoli: deep bands round tall arches, windows between carved panels, stone dormers, chimneys */
inline void rivoli(MB& m, Cast& k, const Fr& f, double a, double b, double L, const std::vector<Gate>& gates, double D) {
  const double y1 = 9.5, y2 = 10.2, y3 = 17.7, y4 = 20.0; (void)k;
  for (const auto& s : gated(m, f, a, b, L, y1, gates, D, BANDS)) { int n; const double B = pitch(s.second - s.first, 4.9, n); for (int i = 0; i < n; i++) { const double t0 = s.first + B * i, t1 = t0 + B, t = (t0 + t1) / 2; if (B < 3.4) { wall(m, f, t0, t1, LOW, y1, 0, BANDS, y1); continue; } const R::Op w{t, 2.4, 2.4, 5.7, true}; wall(m, f, t0, t1, LOW, 1.2, 0, ASHLAR, y1); hole(m, f, t0, t1, 1.2, y1, w, .7, true, y1, BANDS, 8); archivolt(m, f, t, w.sill + w.h - 1.2, 1.2, 1.55, .08, 8, false, true); if (!lv()) slab(m, f, t - 1.45, t + 1.45, 2.2, 2.4, 0, .22); if (i) pilaster(m, f, t0, 1.05, LOW, y1, .18, i % 3 ? BANDS : BOSS); } }
  run(m, f, a, b, y1, 0, {{0, .05}, {0, .14, MOULD, EGG0, EGG1}, {.2, .3}, {.2, .5}, {.38, .52}, {.46, .12}, {y2 - y1, .1}, {y2 - y1, 0}});
  int n; const double B = pitch(b - a, 4.9, n); for (int i = 0; i < n; i++) {
    const double t0 = a + B * i, t1 = t0 + B, t = (t0 + t1) / 2; const R::Op w{t, 2.05, y2 + .9, 4.6, false}; hole(m, f, t0, t1, y2 - .02, y3, w, .45, true, y3); trim(m, f, w, i & 1 ? 1 : 2, .22);
    if (i) { if (i % 3 == 0) pilaster(m, f, t0, 1.05, y2, y3, .2, BANDS); else { carved(m, f, t0 - .62, t0 + .62, y3 - 1.75, y3 - 1.0, .06, SWAG, 1); if (!lv()) { const V2 o{0, 30}; put(m, f, {t0 - .55, y2 + 1, .06}, {t0 + .55, y2 + 1, .06}, {t0 + .55, y3 - 2.3, .06}, {t0 - .55, y3 - 2.3, .06}, {0, 0, 1}, TR, PLAIN, o, o, o, o); put(m, f, {t0 - .24, y2 + 1.3, .075}, {t0 + .24, y2 + 1.3, .075}, {t0 + .24, y3 - 2.6, .075}, {t0 - .24, y3 - 2.6, .075}, {0, 0, 1}, TR, RINCEAU, {0, .05}, {0, .95}, {4, .95}, {4, .05}); } } }
    // the stone dormer over each window, a chimney every third
    if (lv() < 2) { const Fr g = f.move(0, -.55); const V2 o{0, 30}; const double y = y4, h = 2.9; if (!lv()) { hole(m, g, t - 1.05, t + 1.05, y, y + h, {t, 1.15, y + .55, 1.95, true}, .3, true, y + h, PLAIN, 6); slab(m, g, t - 1.2, t + 1.2, y + h - .28, y + h, -.2, .22); } else hole(m, g, t - 1.05, t + 1.05, y, y + h, {t, 1.15, y + .55, 1.95, false}, .3, true, y + h, PLAIN); const size_t v = m.vertexCount(); R::pedi(m, g, t - 1.25, t + 1.25, y + h, .62, .2, TR, true, .06); dress(m, v); for (double s : {-1.0, 1.0}) put(m, g, {t + s * 1.05, y, 0}, {t + s * 1.05, y + h, 0}, {t + s * 1.05, y + h, -2.4}, {t + s * 1.05, y, -2.4}, {s, 0, 0}, ST, PLAIN, o, o, o, o); put(m, g, {t - 1.2, y + h, .1}, {t + 1.2, y + h, .1}, {t + 1.2, y + h + .5, -2.6}, {t - 1.2, y + h + .5, -2.6}, {0, 1, .15}, P0::LEAD, PLAIN, o, o, o, o); }
    if (i % 3 == 1 && i + 1 < n) stack(m, f, t1, -3.2, 1.9, 1.0, y4 + 2, y4 + 6.4);
  }
  entablature(m, f, a, b, y3, y4 - y3, .12, .85, 0, 0, .62);
}
/** eight great columns in pairs before the middle of a front, a tall arch behind them, the pediment with its people. y0 to y1 the order, hw half its breadth, d how far its wall stands out */
inline void frontispiece(MB& m, Cast& k, const Fr& f, double c, double hw, double y0, double y1, double top, double d, double r, const std::vector<double>& at, double ped) {
  const Fr g = f.move(0, d); const double e = hw * .52, dc = r * 1.35; hole(m, g, c - hw * .3, c + hw * .3, y0, y1, {c, hw * .3, y0 + .9, (y1 - y0) * .72, true}, .7, true, y1, ASHLAR, 12); archivolt(m, g, c, y0 + .9 + (y1 - y0) * .72 - hw * .15, hw * .15, hw * .15 + .5, .14, 12, true, true); carved(m, g, c - hw * .13, c + hw * .13, y1 - 1.9, y1 - .5, .08, SWAG, 1);
  for (double s : {-1.0, 1.0}) { const double a = c + (s > 0 ? hw * .3 : -hw), b = c + (s > 0 ? hw : -hw * .3); const R::Op w{c + s * e, 2.1, y0 + 1.5, std::min(5.6, (y1 - y0) * .42), false}; hole(m, g, a, b, y0, y1, w, .5, true, y1); trim(m, g, w, 1, .24); carved(m, g, c + s * e - .85, c + s * e + .85, w.sill + w.h + 2.0, w.sill + w.h + 3.7, .10, COFFER, 1); const V2 o{0, 30}; put(m, f, {c + s * hw, y0, 0}, {c + s * hw, y0, d}, {c + s * hw, y1, d}, {c + s * hw, y1, 0}, {s, 0, 0}, ST, ASHLAR, {0, 9}, {0, 9}, {0, 0}, {0, 0}); put(m, f, {c - hw, y0 - .01, 0}, {c + hw, y0 - .01, 0}, {c + hw, y0 - .01, d}, {c - hw, y0 - .01, d}, {0, -1, 0}, ST, PLAIN, o, o, o, o); }
  for (double t : at) for (double s : {-1.0, 1.0}) { if (lv() == 2) { put(m, g, {c + s * t - r, y0, dc + r}, {c + s * t + r, y0, dc + r}, {c + s * t + r, y1, dc + r}, {c + s * t - r, y1, dc + r}, {0, 0, 1}, TR, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); continue; } column(m, g, c + s * t, dc, y0, y1, r, 1.95, 13); }
  const double D = d + dc + r; entablature(m, f, c - hw - .5, c + hw + .5, y1, top - y1, D, .9, 1, 1, .62, 0); const size_t v = m.vertexCount(); R::pedi(m, f, c - hw - 1.4, c + hw + 1.4, top, ped, D + .9, TR, false, .8); dress(m, v);
  const V2 o{0, 30}; put(m, f, {c - hw, top + .05, D}, {c + hw, top + .05, D}, {c + hw, top + .05, -1}, {c - hw, top + .05, -1}, {0, 1, 0}, P0::LEAD, PLAIN, o, o, o, o);
  if (lv() < 2) for (double s : {-1.0, 1.0}) put(m, f, {c, top + ped, D + .8}, {c + s * (hw + 1.4), top, D + .8}, {c + s * (hw + 1.4), top, -3}, {c, top + ped, -3}, {s * ped, hw, 0}, P0::LEAD, PLAIN, o, o, o, o);
  if (!lv()) { const double h = ped - .9; for (double s : {-1.0, 1.0}) put(m, f, {c + s * .1, top + .15, D + .12}, {c + s * (hw - 1.2), top + .15, D + .12}, {c + s * .1, top + .15 + h, D + .12}, {c + s * .1, top + .15 + h, D + .12}, {0, 0, 1}, TR, RINCEAU, {0, 0}, {1.6, 0}, {0, .95}, {0, .95}); for (int i = -3; i <= 3; i++) figure(m, k, f, c + i * hw * .17, top + .1, D + .35, std::max(.9, h * (1 - std::fabs(i * .17) * 1.05) * .95), i != 0); }
}
/** the outside of the Cour Carrée to the river and to the Rivoli: a plain foot with low arched windows, a giant order in pairs, a rosette or a small window over each tall one */
inline void perrault(MB& m, Cast& k, const Fr& f, double a, double b, double L, const std::vector<Gate>& gates, double D) {
  const double y0 = 9.2, y1 = 10.7, y2 = 23.7, y3 = 26.2, M = L / 2, FW = 14; const bool mid = a < M - FW - 3 && b > M + FW + 3;
  for (const auto& s : gated(m, f, a, b, L, y0, gates, D, ASHLAR)) { int n; const double B = pitch(s.second - s.first, 7.4, n); for (int i = 0; i < n; i++) { const double t0 = s.first + B * i, t1 = t0 + B; if (B < 3) { wall(m, f, t0, t1, LOW, y0, 0, ASHLAR, y0); continue; } const R::Op w{(t0 + t1) / 2, 1.95, 2.5, 4.6, true}; wall(m, f, t0, t1, LOW, 1.6, 0, ASHLAR, y0); hole(m, f, t0, t1, 1.6, y0, w, .5, true, y0, ASHLAR, 6); trim(m, f, w, 0, .24); archivolt(m, f, w.t, w.sill + w.h - .975, .975, 1.25, .08, 6, false, true); } }
  run(m, f, a, b, y0, 0, {{0, .05}, {0, .16, MOULD, EGG0, EGG1}, {.2, .32}, {.2, .55}, {.45, .58}, {.55, .22}, {y1 - y0, .18}, {y1 - y0, 0}});
  auto bays = [&](double p, double q) {
    int n; const double B = pitch(q - p, 7.4, n); for (int i = 0; i < n; i++) { const double t0 = p + B * i, t1 = t0 + B, t = (t0 + t1) / 2; const R::Op w{t, 2.2, y1 + 1.3, 5.5, false}, u{t, 1.5, 20.6, 1.8, false}; const bool rose = i & 1; hole(m, f, t0, t1, y1 - .02, 20.0, w, .5, true, y2); trim(m, f, w, rose ? 1 : 2, .26); if (rose) { wall(m, f, t0, t1, 20.0, y2, 0, ASHLAR, y2); carved(m, f, t - 1.0, t + 1.0, 20.5, 22.5, .12, COFFER, 1); } else { hole(m, f, t0, t1, 20.0, y2, u, .4, true, y2); trim(m, f, u); } }
    for (int i = 0; i <= n; i++) for (double e : {-.62, .62}) if ((i || e > 0) && (i < n || e < 0)) pilaster(m, f, p + B * i + e, .78, y1, y2, .32);
  };
  if (mid) { bays(a, M - FW); bays(M + FW, b); frontispiece(m, k, f, M, FW, y1, y2, y3, 1.0, .56, {2.4, 4.0, 11.2, 12.8}, 4.6); entablature(m, f, a, M - FW - .5, y2, y3 - y2, .34, .95, 0, 0, .7); entablature(m, f, M + FW + .5, b, y2, y3 - y2, .34, .95, 0, 0, .7); rail(m, f, a, M - FW - 1.5, y3, 1.15, .3, std::max(1, (int)((M - FW - a) / 7.4))); rail(m, f, M + FW + 1.5, b, y3, 1.15, .3, std::max(1, (int)((b - M - FW) / 7.4))); }
  else { bays(a, b); entablature(m, f, a, b, y2, y3 - y2, .34, .95, 0, 0, .7); rail(m, f, a, b, y3, 1.15, .3, std::max(1, (int)((b - a) / 7.4))); }
}
/** Perrault's Colonnade: a plain foot, columns in pairs before a wall that stands well back, solid ends, the middle with its pediment */
inline void colonnade(MB& m, Cast& k, const Fr& f, double a, double b, double L, const std::vector<Gate>& gates, double D) {
  const double y0 = 9.3, y1 = 10.4, y2 = 24.6, y3 = 27.6, M = L / 2, FW = 13.5, END = 24, back = -4.2, r = .57; const V2 o{0, 30}; (void)a; (void)b;
  for (const auto& s : gated(m, f, 0, L, L, y0, gates, D, ASHLAR)) { int n; const double B = pitch(s.second - s.first, 7.2, n); for (int i = 0; i < n; i++) { const double t0 = s.first + B * i, t1 = t0 + B; const R::Op w{(t0 + t1) / 2, 2.0, 2.6, 4.4, true}; if (B < 3) { wall(m, f, t0, t1, LOW, y0, 0, ASHLAR, y0); continue; } wall(m, f, t0, t1, LOW, 1.6, 0, ASHLAR, y0); hole(m, f, t0, t1, 1.6, y0, w, .55, true, y0, ASHLAR, 6); trim(m, f, w, 0, .26); archivolt(m, f, w.t, w.sill + w.h - 1, 1, 1.3, .09, 6, false, true); } }
  run(m, f, 0, L, y0, 0, {{0, .05}, {0, .2, MOULD, EGG0, EGG1}, {.24, .4}, {.24, .75}, {.6, .8}, {.75, .5}, {y1 - y0, .45}, {y1 - y0, 0}});
  for (int s = 0; s < 2; s++) {
    const double p = s ? M + FW : END, q = s ? L - END : M - FW; int n; const double B = pitch(q - p, 6.9, n); const Fr g = f.move(0, back);
    for (int i = 0; i < n; i++) { const double t0 = p + B * i, t1 = t0 + B, t = (t0 + t1) / 2; const R::Op w{t, 2.1, y1 + 1.2, 6.2, false}; hole(m, g, t0, t1, y1, y2, w, .5, true, y2); trim(m, g, w, 1 + (i & 1), .26); carved(m, g, t - 1.05, t + 1.05, y1 + 9.9, y1 + 12.0, .14, COFFER, 1); }
    put(m, f, {p, y1, .45}, {q, y1, .45}, {q, y1, back}, {p, y1, back}, {0, 1, 0}, IN, PLAIN, o, o, o, o); put(m, f, {p, y2 + .02, .3}, {q, y2 + .02, .3}, {q, y2 + .02, back}, {p, y2 + .02, back}, {0, -1, 0}, TR, COFFER, {0, 0}, {std::round((q - p) / 1.6), 0}, {std::round((q - p) / 1.6), 3}, {0, 3});
    for (int i = 0; i <= n; i++) for (double e : {-.82, .82}) { const double t = p + B * i + e; if (t < p || t > q) continue; if (lv() == 2) { put(m, f, {t - r, y1, -.1}, {t + r, y1, -.1}, {t + r, y2, -.1}, {t - r, y2, -.1}, {0, 0, 1}, TR, PLAIN, o, o, o, o); continue; } column(m, f, t, -.68, y1, y2, r, M_PI, 14); }
    entablature(m, f, p, q, y2, y3 - y2, 0, .95, 0, 0, .7); rail(m, f, p, q, y3, 1.2, -.05, n);
    const double e0 = s ? L - END : 0, c = e0 + END / 2; const Fr h = f.move(0, .3);   // the end: an arch between pilasters in pairs
    hole(m, h, e0, e0 + END, y1, y2, {c, 4.2, y1 + 1.2, 9.6, true}, .8, true, y2, ASHLAR, 12); archivolt(m, h, c, y1 + 1.2 + 9.6 - 2.1, 2.1, 2.65, .16, 12, true, true); for (double q2 : {-1.0, 1.0}) { for (double e : {5.6, 7.1, 9.6, 11.1}) pilaster(m, h, c + q2 * e, .95, y1, y2, .36); carved(m, h, c + q2 * 8.35 - .7, c + q2 * 8.35 + .7, y1 + 8, y1 + 9.4, .1, COFFER, 1); const double x = c + q2 * END / 2; put(m, f, {x, y1, back}, {x, y1, .3}, {x, y2, .3}, {x, y2, back}, {q2, 0, 0}, ST, ASHLAR, {0, 14}, {0, 14}, {0, 0}, {0, 0}); }
    entablature(m, h, e0, e0 + END, y2, y3 - y2, .38, .95, 1, 1, .7); rail(m, h, e0 + .3, e0 + END - .3, y3, 1.2, .3, 3);
  }
  frontispiece(m, k, f, M, FW, y1, y2, y3, .5, r, {2.6, 4.3, 10.7, 12.4}, 5.4); for (double s : {-1.0, 1.0}) put(m, f, {M + s * FW, y1, back}, {M + s * FW, y1, .5}, {M + s * FW, y2, .5}, {M + s * FW, y2, back}, {s, 0, 0}, ST, ASHLAR, {0, 14}, {0, 14}, {0, 0}, {0, 0});
}
// ---------------------------------------------------------------- the Cour Carrée after Lescot (the owner's photograph): an order to each storey, corps that step forward with paired columns, niches and medallions, an attic of figures, curved pediments, a crest on the eaves
TUNE(double, CORPS, 7.2);       // a forward corps' breadth, m
TUNE(double, STEP, .90);        // how far it stands forward, m
TUNE(double, COURT_BAY, 4.2);   // the bays between, about, m
/** a tablet of black marble in a stone frame */
inline void tablet(MB& m, const Fr& f, double t, double y, double w, double h) { if (lv() == 2) return; slab(m, f, t - w / 2 - .12, t + w / 2 + .12, y - .12, y + h + .12, 0, .07); R::q4(m, f, {t - w / 2, y, .08}, {t + w / 2, y, .08}, {t + w / 2, y + h, .08}, {t - w / 2, y + h, .08}, {0, 0, 1}, {.13, .125, .13}); }
constexpr Rgb EYE{.10, .105, .115};   // a round window's dark
/** the browned ground a relief stands before */
inline void ground_(MB& m, const Fr& f, double a, double b, double y0, double y1) { if (lv() == 2 || b - a < .2) return; const V2 o{0, 30}; put(m, f, {a, y0, .03}, {b, y0, .03}, {b, y1, .03}, {a, y1, .03}, {0, 0, 1}, Rgb{.47, .355, .235}, PLAIN, o, o, o, o); }
/** a round one: a moulded ring about a boss of carving, or about glass */
inline void medal(MB& m, const Fr& f, double t, double y, double r, bool glass) {
  if (lv()) { if (lv() == 1 && glass) R::q4(m, f, {t - r * .7, y - r * .7, .06}, {t + r * .7, y - r * .7, .06}, {t + r * .7, y + r * .7, .06}, {t - r * .7, y + r * .7, .06}, {0, 0, 1}, EYE); return; }
  const int n = 14; const double R1 = r * 1.42; for (int j = 0; j < n; j++) { const double p = j * 2 * M_PI / n, q = p + 2 * M_PI / n; auto P = [&](double e, double z, double x) { return C{t + std::cos(e) * z, y + std::sin(e) * z, x}; };
    put(m, f, P(p, r, .13), P(q, r, .13), P(q, R1, .13), P(p, R1, .13), {0, 0, 1}, TR, MOULD, {j * .8, EGG0}, {j * .8 + .8, EGG0}, {j * .8 + .8, EGG1}, {j * .8, EGG1}); put(m, f, P(p, R1, 0), P(q, R1, 0), P(q, R1, .13), P(p, R1, .13), {std::cos(p + .22), std::sin(p + .22), 0}, TR, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30}); put(m, f, P(p, r, .02), P(q, r, .02), P(q, r, .13), P(p, r, .13), {-std::cos(p + .22), -std::sin(p + .22), 0}, TR, PLAIN, {0, 30}, {0, 30}, {0, 30}, {0, 30});
    if (glass) R::q4(m, f, {t, y, .03}, P(p, r, .03), P(q, r, .03), {t, y, .03}, {0, 0, 1}, EYE); else { auto u = [&](double e) { return V2{.55 * std::cos(e), .5 + .48 * std::sin(e)}; }; put(m, f, {t, y, .17}, P(p, r, .04), P(q, r, .04), {t, y, .17}, {0, 0, 1}, TR, CAPITAL, {0, .5}, u(p), u(q), {0, .5}); } }
}
/** carved crests side by side along the eaves */
inline void crestStone(MB& m, const Fr& f, double t0, double t1, double y, double d) {
  if (lv() == 2 || t1 - t0 < .5) return; slab(m, f, t0, t1, y, y + (lv() ? .45 : .16), d - .16, d + .02); if (lv()) return; const V2 o{0, 30}; const int n = std::max(1, (int)std::lround((t1 - t0) / .62)); const double B = (t1 - t0) / n;
  for (int i = 0; i < n; i++) { const double t = t0 + B * (i + .5), h = i & 1 ? .74 : .50; put(m, f, {t - .08, y + .15, d - .06}, {t + .08, y + .15, d - .06}, {t + .27, y + h * .70, d - .02}, {t - .27, y + h * .70, d - .02}, {0, 0, 1}, TR, CAPITAL, {-.4, .1}, {.4, .1}, {.9, .7}, {-.9, .7}); put(m, f, {t - .27, y + h * .70, d - .02}, {t + .27, y + h * .70, d - .02}, {t + .03, y + h + .12, d - .08}, {t - .03, y + h + .12, d - .08}, {0, .1, 1}, TR, PLAIN, o, o, o, o); }
}
/** two people lying along the slopes of a pediment, a medallion between them. h: how high it is in the middle */
inline void gableFolk(MB& m, Cast& k, const Fr& f, double t, double y, double hw, double h, double d) {
  if (lv() == 2) return; medal(m, f.move(0, d), t, y + h * .52, h * .20, false); for (double s : {-1.0, 1.0}) { Pose p; p.lean = -s * .95; p.flat = .42; p.mirror = s > 0; worthy(m, f, t + s * hw * .80, y + .12, d + .06, std::min(h * .86, hw * .75), k.next++, p); Pose q; q.lean = -s * .30; q.flat = .42; q.mirror = s < 0; worthy(m, f, t + s * hw * .40, y + .04, d + .06, h * .60, k.next++, q); }
}
/** a bay between the corps. attic: Lescot's low one of figures; without it a third order as the other three sides have */
inline void courtBay(MB& m, Cast& k, const Fr& f, double t0, double t1, int i, bool attic) {
  const Storeys s = storeys(); const double B = t1 - t0, t = (t0 + t1) / 2, aw = std::min(2.45, B - 1.35), sill = s.y + .35, h = 4.95, sp = sill + h - aw / 2;
  wall(m, f, t0, t1, LOW, sill, 0, ASHLAR, s.y1); hole(m, f, t0, t1, sill, s.y1, {t, aw, sill, h, true}, .85, true, s.y1, ASHLAR, 10); archivolt(m, f, t, sp, aw / 2, aw / 2 + .30, .09, 10, false, true); if (!lv()) slab(m, f, t - aw / 2 - .1, t + aw / 2 + .1, sill - .2, sill, 0, .14);
  const R::Op w{t, std::min(1.8, B - 1.9), s.y2 + .95, 3.75, false}; hole(m, f, t0, t1, s.y2 - .02, s.y3, w, .5, true, s.y3); trim(m, f, w, 1 + (i & 1), .2); if (!lv()) carved(m, f, t - w.w / 2 - .2, t + w.w / 2 + .2, s.y2 + .1, s.y2 + .72, .05, SWAG, 1);
  if (attic) { const R::Op u{t, 1.25, s.y4 + 1.0, 2.1, false}; hole(m, f, t0, t1, s.y3, s.y5, u, .4, true, s.y5); trim(m, f, u, 0, .16); carved(m, f, t - .8, t + .8, s.y4 + .06, s.y4 + .78, .05, SWAG, 1); for (double q : {-1.0, 1.0}) { Pose p; p.lean = q * (.05 + .16 * R::rnd(i, 21)); p.flat = .60; p.mirror = (i & 1) != (q > 0); p.turn = q * .5; const double x0 = u.w / 2 + .24, x1 = B / 2 - .06; ground_(m, f, q > 0 ? t + x0 : t - x1, q > 0 ? t + x1 : t - x0, s.y4 + .1, s.y5 - .12); worthy(m, f, t + q * (x0 + x1) / 2, s.y4 + .15, .10, 3.6, k.next++, p); } }
  else { const R::Op u{t, std::min(1.6, B - 1.9), s.y4 + .85, 2.35, false}; hole(m, f, t0, t1, s.y3, s.y5, u, .4, true, s.y5); trim(m, f, u, 2 - (i & 1), .17); carved(m, f, t - .8, t + .8, s.y4 + .06, s.y4 + .60, .05, SWAG, 1); }
}
inline void courtPier(MB& m, const Fr& f, double t, bool attic) { const Storeys s = storeys(); if (!lv()) slab(m, f, t - .42, t + .42, LOW, s.y + .85, 0, .32); pilaster(m, f, t, .60, s.y + .85, s.y1, .22); pilaster(m, f, t, .54, s.y2 + .1, s.y3, .20); if (!attic) pilaster(m, f, t, .48, s.y4 + .05, s.y5, .16); }
/** a corps that steps forward: a door under a round window, a tall window under a black tablet; each side a figure in its niche between two columns, a medallion over it; the attic's figures and the curved pediment */
inline void corps(MB& m, Cast& k, const Fr& f, double c, double hw, bool attic, double step, int i) {
  const Storeys s = storeys(); const Fr g = f.move(c, step); const double in = 1.55, out = hw - .42, mid = (in + out) / 2, e = in - .20, nw = std::min(1.05, out - in - .62), r = .27, dc = .17; const V2 o{0, 30};
  for (double q : {-1.0, 1.0}) for (const auto& h : {std::array<double, 2>{LOW, s.y2}, {s.y2, s.y5}}) put(m, f, {c + q * hw, h[0], -.02}, {c + q * hw, h[0], step}, {c + q * hw, h[1], step}, {c + q * hw, h[1], -.02}, {q, 0, 0}, ST, ASHLAR, {0, h[1] - h[0]}, {step, h[1] - h[0]}, {step, 0}, {0, 0});
  // the door and its round window
  const R::Op door{0, 1.75, s.y + .12, 3.15, false}; wall(m, g, -e, e, LOW, door.sill, 0, ASHLAR, s.y1); hole(m, g, -e, e, door.sill, s.y1, door, .5, false, s.y1, ASHLAR, 10, {.25, .17, .10}); trim(m, g, door, 0, .22);
  if (!lv()) { const Rgb W{.36, .235, .135}, W2{.28, .18, .10}; R::q4(m, g, {-.9, door.sill, -.36}, {.9, door.sill, -.36}, {.9, door.sill + door.h + .02, -.36}, {-.9, door.sill + door.h + .02, -.36}, {0, 0, 1}, W); for (double q : {-.44, .44}) for (const auto& h : {std::array<double, 2>{.2, .95}, {1.1, 2.0}, {2.15, 2.95}}) R::slab(m, g, q - .30, q + .30, door.sill + h[0], door.sill + h[1], -.36, -.31, W2); }
  medal(m, g, 0, s.y + 4.62, .56, true);
  const R::Op w{0, 1.85, s.y2 + .95, 3.75, false}; hole(m, g, -e, e, s.y2 - .02, s.y3, w, .5, true, s.y3); trim(m, g, w, 0, .22); tablet(m, g, 0, s.y2 + 5.16, 1.9, .62); carved(m, g, -1.1, 1.1, s.y2 + .1, s.y2 + .72, .05, SWAG, 1);
  for (double q : {-1.0, 1.0}) {   // the niches
    const double a = q > 0 ? e : -hw, b = q > 0 ? hw : -e; wall(m, g, a, b, LOW, s.y + 1.0, 0, ASHLAR, s.y1); niche(m, k, g, a, b, s.y + 1.0, s.y1, {q * mid, nw, s.y + 1.25, 2.75, true}, s.y1); medal(m, g, q * mid, s.y + 4.85, .36, false); niche(m, k, g, a, b, s.y2 - .02, s.y3, {q * mid, nw, s.y2 + 1.25, 2.95, true}, s.y3); carved(m, g, q * mid - .5, q * mid + .5, s.y2 + 5.0, s.y2 + 5.5, .07, SWAG, 1);
    slab(m, g, q * mid - (hw - e) / 2 + .02, q * mid + (hw - e) / 2 - .02, LOW, s.y + .92, 0, .52); if (!lv()) { const double x0 = q * mid - (hw - e) / 2, x1 = q * mid + (hw - e) / 2; for (const auto& c : {std::array<double, 3>{.80, .93, .60}, {.0, .20, .58}}) slab(m, g, x0 - .04, x1 + .04, s.y + c[0], s.y + c[1], 0, c[2]); } slab(m, g, q * mid - (hw - e) / 2 + .02, q * mid + (hw - e) / 2 - .02, s.y2, s.y2 + .86, 0, .52); if (lv() < 2) for (double p : {in, out}) { column(m, g, q * p, dc, s.y + .92, s.y1, r, 1.95, 9, 20); column(m, g, q * p, dc, s.y2 + .86, s.y3, r * .92, 1.95, 9, 20); }
  }
  entablature(m, f, c - hw, c + hw, s.y1, s.y2 - s.y1, step + .46, .38, 1, 1, .8, .1); entablature(m, f, c - hw, c + hw, s.y3, s.y4 - s.y3, step + .46, .42, 1, 1, .7, .1);
  const V2 u0{0, 30}; for (double y : {s.y2, s.y4}) put(m, f, {c - hw, y - .02, step + .8}, {c + hw, y - .02, step + .8}, {c + hw, y + .03, step - .02}, {c - hw, y + .03, step - .02}, {0, 1, 0}, TR, PLAIN, u0, u0, u0, u0);
  const R::Op a{0, 1.35, s.y4 + .95, attic ? 2.1 : 2.6, false}; hole(m, g, -hw, hw, s.y3, s.y5, a, .4, true, s.y5); trim(m, g, a, attic ? 0 : 1, .17); carved(m, g, -.8, .8, s.y4 + .06, s.y4 + .74, .05, SWAG, 1);
  for (double q : {-1.0, 1.0}) { if (attic) { ground_(m, g, q > 0 ? .92 : -hw + .1, q > 0 ? hw - .1 : -.92, s.y4 + .1, s.y5 - .2); Pose p; p.flat = .62; p.mirror = q > 0; p.lean = q * .10; worthy(m, g, q * 1.6, s.y4 + .12, .10, 3.6, k.next++, p); p.mirror = q < 0; p.lean = -q * .16; worthy(m, g, q * (hw - .80), s.y4 + .12, .10, 3.3, k.next++, p); } else { for (double p : {in, out}) pilaster(m, g, q * p, .46, s.y4 + .05, s.y5, .16); carved(m, g, q * mid - .5, q * mid + .5, s.y4 + 1.0, s.y4 + 3.4, .06, COFFER, .5); } }
  if (!attic) return; const double h = 2.95, y = s.y5 - .12; const size_t v = m.vertexCount(); R::pedi(m, g, -hw - .35, hw + .35, y, h, .75, TR, (i & 1) == 0 || true, .10); dress(m, v); run(m, g, -hw - .3, hw + .3, y - .3, 0, {{0, .02}, {.05, .12, MOULD, EGG0, EGG1}, {.18, .30}, {.18, .70}, {.30, .74}, {.30, 0}}, 1, 1, -.02);
  put(m, g, {-hw * .7, y + .3, .115}, {hw * .7, y + .3, .115}, {hw * .55, y + h * .62, .115}, {-hw * .55, y + h * .62, .115}, {0, 0, 1}, Rgb{.58, .455, .315}, RINCEAU, {0, 0}, {2, 0}, {1.8, 1}, {.2, 1}); gableFolk(m, k, g, 0, y + .28, hw, h - .7, .13);
}
/** a stretch of front from p to q: corps at its ends and between groups of bays */
inline void courtRun(MB& m, Cast& k, const Fr& f, double p, double q, bool attic) {
  const Storeys s = storeys(); const double len = q - p; if (len < .3) return;
  if (lv() == 2) { int n; pitch(len, COURT_BAY + .8, n); n = std::max(1, (int)std::lround(len / (COURT_BAY + .8))); wall(m, f, p, q, LOW, s.y6, 0, ASHLAR, s.y6); if (len > 3) { row(m, f, p, q, s.y + .5, s.y + 5, n, .42); row(m, f, p, q, s.y2 + .95, s.y2 + 4.7, n, .34); row(m, f, p, q, s.y4 + 1, s.y4 + 3, n, .24); } for (const auto& y : {std::array<double, 3>{s.y1, s.y2, .38}, {s.y3, s.y4, .5}, {s.y5, s.y6, .8}}) run_(m, f, p, q, y[0], .1, {{0, 0}, {(y[1] - y[0]) * .6, 0}, {y[1] - y[0], y[2]}, {y[1] - y[0], -.1}}); return; }
  auto belts = [&](double a, double b) { entablature(m, f, a, b, s.y1, s.y2 - s.y1, .22, .38, 0, 0, .8); entablature(m, f, a, b, s.y3, s.y4 - s.y3, .20, .42, 0, 0, .7); };
  auto bays = [&](double a, double b, int& i) { const int n = std::max(1, (int)std::lround((b - a) / COURT_BAY)); const double B = (b - a) / n; if (B < 3) { wall(m, f, a, b, LOW, s.y5, 0, ASHLAR, s.y5); belts(a, b); return; } for (int j = 0; j < n; j++, i++) { courtBay(m, k, f, a + B * j, a + B * (j + 1), i, attic); if (j) courtPier(m, f, a + B * j, attic); } belts(a, b); };
  int i = 0; if (len < CORPS * 2 + 3) bays(p, q, i); else {
    const int g = std::max(1, (int)std::lround((len - CORPS) / (CORPS + (attic ? 2.4 : 4) * COURT_BAY))); const double B = (len - CORPS * (g + 1)) / g; for (int j = 0; j <= g; j++) { const double c = p + CORPS / 2 + (CORPS + B) * j; corps(m, k, f, c, CORPS / 2, attic, STEP, j); if (j < g) bays(c + CORPS / 2, c + CORPS / 2 + B, i); }
  }
  entablature(m, f, p, q, s.y5, s.y6 - s.y5, .16, .7, 0, 0, .6); if (attic) crestStone(m, f, p, q, s.y6, .78); else rail(m, f, p, q, s.y6, 1.0, .2, std::max(1, (int)std::lround(len / 5)));
}
/** the four fronts on the court; `front`: the three with a pediment in the middle; else Lescot's, beside the clock's pavilion */
inline void courCarree(MB& m, Cast& k, const Fr& f, double a, double b, double L, const std::vector<Gate>& gates, double D, bool front) {
  const Storeys s = storeys(); const double M = L / 2, FW = 9.6; if (!(front && a < M - FW - 3 && b > M + FW + 3)) { courtRun(m, k, f, a, b, !front); return; }
  courtRun(m, k, f, a, M - FW, false); courtRun(m, k, f, M + FW, b, false);
  for (const auto& g : gated(m, f, M - FW, M + FW, L, s.y1, gates, D, ASHLAR)) { int n; const double B = pitch(g.second - g.first, 4.9, n); for (int i = 0; i < n; i++) { const double t0 = g.first + B * i, t1 = t0 + B, t = (t0 + t1) / 2; if (B < 3) { wall(m, f, t0, t1, LOW, s.y1, 0, ASHLAR, s.y1); continue; } const R::Op w{t, 2.3, s.y + .35, 5.0, true}; wall(m, f, t0, t1, LOW, w.sill, 0, ASHLAR, s.y1); hole(m, f, t0, t1, w.sill, s.y1, w, .7, true, s.y1, ASHLAR, 8); archivolt(m, f, t, w.sill + w.h - 1.15, 1.15, 1.45, .08, 8, false, true); } }
  WANT = 0; entablature(m, f, M - FW, M + FW, s.y1, s.y2 - s.y1, .2, .38, 0, 0, .8); frontispiece(m, k, f, M, FW, s.y2, s.y5, s.y6, .9, .46, {2.4, 3.7, 7.6, 8.9}, 4.2);
}
/** the clock's pavilion to the Cour Carrée: three arches between coupled columns, the court's storeys, a corps with a curved pediment each side */
inline void horloge(MB& m, Cast& k, const Fr& f, double hw, double tw, double deep) {
  const Storeys s = storeys(); if (lv() == 2) return; const double c = (hw + tw) / 2, side = (hw - tw) / 2, out = .55; const Fr g = f.move(0, out); const double X[3] = {-6.6, 0, 6.6}, e = tw / 3; const V2 o{0, 30};
  for (double q : {-1.0, 1.0}) { corps(m, k, f, q * c, side, true, .35, q > 0 ? 0 : 1); entablature(m, f, q > 0 ? tw : -hw, q > 0 ? hw : -tw, s.y5, s.y6 - s.y5, .16, .7, q < 0, q > 0, .6, -.5); crestStone(m, f, q > 0 ? tw : -hw, q > 0 ? hw : -tw, s.y6, .78); put(m, f, {q * tw, LOW, 0}, {q * tw, LOW, out}, {q * tw, s.y6, out}, {q * tw, s.y6, 0}, {q, 0, 0}, ST, ASHLAR, {0, 9}, {out, 9}, {out, 0}, {0, 0}); }
  for (int i = 0; i < 3; i++) {
    const double t = X[i], a = -tw + 2 * e * i, b = a + 2 * e, aw = i == 1 ? 4.4 : 2.9, top = 7.62; if (i == 1) hole(m, g, a, b, LOW, s.y1, {t, aw, LOW, top - LOW, true}, deep + out, false, s.y1); else hole(m, g, a, b, LOW, s.y1, {t, aw, LOW, top - LOW, true}, 2.6, false, s.y1, ASHLAR, 10, {.16, .13, .10});
    if (i != 1) R::q4(m, g, {t - aw / 2, LOW, -2.55}, {t + aw / 2, LOW, -2.55}, {t + aw / 2, top, -2.55}, {t - aw / 2, top, -2.55}, {0, 0, 1}, {.13, .12, .11}); archivolt(m, g, t, top - aw / 2, aw / 2, aw / 2 + .34, .10, 12, i == 1, true);
    if (i == 1) { const R::Op w{t, 2.5, s.y2 + .8, 4.6, true}; hole(m, g, a, b, s.y2 - .02, s.y3, w, .5, true, s.y3, ASHLAR, 10); archivolt(m, g, t, w.sill + w.h - 1.25, 1.25, 1.6, .1, 10, true, true); } else { const R::Op w{t, 1.8, s.y2 + .95, 3.75, false}; hole(m, g, a, b, s.y2 - .02, s.y3, w, .5, true, s.y3); trim(m, g, w, 0, .22); tablet(m, g, t, s.y2 + 5.16, 1.9, .62); }
    carved(m, g, t - 1.1, t + 1.1, s.y2 + .1, s.y2 + .72, .05, SWAG, 1);
    if (i == 1) { wall(m, g, a, b, s.y3, s.y5, 0, ASHLAR, s.y5); medal(m, g, t, s.y4 + 2.1, 1.0, false); for (double q : {-1.0, 1.0}) { ground_(m, g, q > 0 ? t + 1.5 : t - e + .95, q > 0 ? t + e - .95 : t - 1.5, s.y4 + .1, s.y5 - .12); Pose p; p.flat = .62; p.lean = -q * .35; p.mirror = q > 0; worthy(m, g, t + q * 2.45, s.y4 + .12, .04, 3.6, k.next++, p); } }
    else { const R::Op w{t, 1.3, s.y4 + 1.0, 2.1, false}; hole(m, g, a, b, s.y3, s.y5, w, .4, true, s.y5); trim(m, g, w, 0, .16); carved(m, g, t - .8, t + .8, s.y4 + .06, s.y4 + .78, .05, SWAG, 1); for (double q : {-1.0, 1.0}) medal(m, g, t + q * 1.75, s.y4 + 2.1, .42, false); }
  }
  for (double t : {-tw + .95, -e, e, tw - .95}) { slab(m, g, t - .92, t + .92, LOW, s.y + .92, 0, .66); slab(m, g, t - .92, t + .92, s.y2, s.y2 + .86, 0, .66); for (double q : {-.48, .48}) { column(m, g, t + q, .26, s.y + .92, s.y1, .32, 1.95, 9, 20); column(m, g, t + q, .26, s.y2 + .86, s.y3, .29, 1.95, 9, 20); pilaster(m, g, t + q, .5, s.y4 + .05, s.y5, .2); } }
  entablature(m, g, -tw, tw, s.y1, s.y2 - s.y1, .60, .42, 1, 1, .8, -.1); entablature(m, g, -tw, tw, s.y3, s.y4 - s.y3, .56, .46, 1, 1, .7, -.1); entablature(m, g, -tw, tw, s.y5, s.y6 - s.y5, .22, .85, 1, 1, .6, -.6);
  for (double y : {s.y2, s.y4, s.y6}) put(m, g, {-tw, y - .02, .9}, {tw, y - .02, .9}, {tw, y + .02, y > s.y5 ? -2.2 : -.02}, {-tw, y + .02, y > s.y5 ? -2.2 : -.02}, {0, 1, 0}, TR, PLAIN, o, o, o, o);
}
/** a wall in the palace's own light wells, seen from above or across a roof */
inline void plainFront(MB& m, Cast&, const Fr& f, double a, double b, double L, const std::vector<Gate>& gates, double D) {
  for (const auto& s : gated(m, f, a, b, L, 9.8, gates, D, ASHLAR)) { int n; const double B = pitch(s.second - s.first, 7, n); for (int i = 0; i < n; i++) { const double t0 = s.first + B * i, t1 = t0 + B; if (B < 3 || lv() == 2) wall(m, f, t0, t1, LOW, 9.8, 0, ASHLAR, 19); else hole(m, f, t0, t1, LOW, 9.8, {(t0 + t1) / 2, 2.2, 3, 5, false}, .3, true, 19); } }
  int n; const double B = pitch(b - a, 7, n); for (int i = 0; i < n; i++) hole(m, f, a + B * i, a + B * (i + 1), 9.8, 18.6, {a + B * (i + .5), 2.2, 11, 5.5, false}, .3, true, 18.6); entablature(m, f, a, b, 18.6, 1.4, .02, .5, 0, 0, .9);
}

/** a wing of the palace: its two fronts, each drawn where it can be seen, its ends, its roof; then cut into pieces along its length */
struct Side { FrontFn draw; double top = 20; bool rich = false; };   // rich: the Cour Napoléon's own front, standing back behind its terrace
struct Roof { double eaves = 20, rise = 0, set = 3.6, gap = 0, out = 0; bool ends = false; };   // rise 0: flat leads behind a balustrade; gap: from chimney to chimney
inline void wing(MB& out, Cast& k, const std::vector<Box>& all, const P& A, const P& B, double D, const Side& right, const Side& left, const Roof& o, const std::vector<Gate>& gates) {
  const double L = std::hypot(B[0] - A[0], B[1] - A[1]), ex = (B[0] - A[0]) / L, ez = (B[1] - A[1]) / L, rx = ez, rz = -ex, h = D / 2, e = o.eaves; MB q; const double z0 = -h + (right.rich ? SET : 0), z1 = h - (left.rich ? SET : 0); double low[2] = {0, 0};
  const int cut = std::max(1, (int)std::lround(L / PIECE)); SPLIT = L / cut;
  for (int s = 0; s < 2; s++) {
    const Side& S = s ? left : right; const P a = s ? P{B[0] - rx * h, B[1] - rz * h} : P{A[0] + rx * h, A[1] + rz * h}, b = s ? P{A[0] - rx * h, A[1] - rz * h} : P{B[0] + rx * h, B[1] + rz * h}; std::vector<Gate> g = gates; if (s) for (Gate& x : g) x.x = L - x.x; const Front w = seen(a, b, all); MB m; const Fr f{0, 0, 0, -1};
    if (S.rich) napoleon(m, k, L, g, D, w, true);
    else { double at = 0; auto blind = [&](double p, double t) { if (t - p < .05) return; for (const auto& c : gated(m, f, p, t, L, std::min(11.9, S.top), g, D, ASHLAR)) wall(m, f, c.first, c.second, LOW, std::min(11.9, S.top), 0, ASHLAR, S.top); wall(m, f, p, t, 11.9, S.top, 0, ASHLAR, S.top); }; for (const auto& c : w.seen) { blind(at, c.first); at = c.second; S.draw(m, k, f, c.first, c.second, L, g, D); WANT = 0; } blind(at, L); }
    if (o.rise <= 0 && S.top < e - 1) { const V2 u{0, 30}; low[s] = 7; put(m, f, {0, S.top + .1, -.1}, {L, S.top + .1, -.1}, {L, e, -7}, {0, e, -7}, {0, 7, e - S.top}, P0::LEAD, PLAIN, u, u, u, u); }   // leads sloping up behind the balustrade
    else if (S.top < e - .02) wall(m, f, 0, L, S.top, e, -.05 - (S.rich ? SET : 0), ASHLAR, e);
    if (s) P0::into(q, m, {L, h}, -1, 0); else P0::into(q, m, {0, -h}, 1, 0);
    if (S.rich) for (const auto& c : w.seen) { const int n = std::max(1, (int)std::lround((c.second - c.first) / CHIMNEYS)); const Fr r = s ? Fr{L, z1, 0, 1} : Fr{0, z0, 0, -1}; for (int i = 0; i < n; i++) stack(q, r, c.first + (c.second - c.first) * (i + .5) / n, -2.2, 2.3, 1.1, e, e + 5.0); }
  }
  SPLIT = 0; const double up = o.rise > 0 && right.top > e + 1 ? right.top - e + .4 : 0;   // the court's front is the higher: the slates begin at its eaves
  if (o.ends) for (double s : {-1.0, 1.0}) { const Fr f{s < 0 ? 0 : L, 0, s, 0}; wall(q, f, -h, h, LOW, e, -.02, ASHLAR, e); }
  for (int i = 0; i < cut; i++) {
    const double x0 = L * i / cut, x1 = L * (i + 1) / cut; if (o.rise <= 0) { q.quad({{{x0, e - .1, -h + low[0]}, {x1, e - .1, -h + low[0]}, {x1, e - .1, h - low[1]}, {x0, e - .1, h - low[1]}}}, {0, 1, 0}, P0::UV, P0::LEAD, FIXED); if (lv() < 2) roof(q, x0 + (i ? 0 : 1), x1 - (i + 1 < cut ? 0 : 1), -h + 2.5 + low[0], h - 2.5 - low[1], e - .12, 1.2, .01, h - 2.6 - (low[0] + low[1]) / 2, P0::LEAD); continue; }
    const double rise = o.rise + up; if (up > 0) { const double a = right.top - .1, b = e + rise; q.quad({{{x0, a, z0 - .1}, {x1, a, z0 - .1}, {x1, b, z0 + o.set}, {x0, b, z0 + o.set}}}, unit(V3{0, o.set, -(b - a)}), P0::UV, P0::SLATE, FIXED); q.quad({{{x0, e, z1 + .1}, {x1, e, z1 + .1}, {x1, b, z1 - o.set}, {x0, b, z1 - o.set}}}, unit(V3{0, o.set, b - e}), P0::UV, P0::SLATE, FIXED); } else
    roof(q, x0, x1, z0 - .1, z1 + .1, e, o.rise, .01, o.set + .1, P0::SLATE); q.quad({{{x0, e + rise + .03, z0 + o.set}, {x1, e + rise + .03, z0 + o.set}, {x1, e + rise + .03, z1 - o.set}, {x0, e + rise + .03, z1 - o.set}}}, {0, 1, 0}, P0::UV, shade(P0::LEAD, .9), FIXED); if (lv() < 2) R::hdv::crest(q, k.kit, {x0, e + rise, z0 + o.set}, {x1, e + rise, z0 + o.set}, .6);
  }
  if (o.gap > 0) { const double m = std::round(L / o.gap); for (double i = 1; i < m; i++) stack(q, Fr{0, 0, 0, -1}, i * L / m, -(z0 + o.set + .9), 1.9, 1.1, e + o.rise - 1.5, e + o.rise + 1.9); }
  // the pieces: each quad goes where its first corner lies
  std::vector<MB> part((size_t)cut); std::vector<int> bin(q.vertexCount(), -1); std::vector<uint32_t> to(q.vertexCount(), 0);
  for (size_t i = 0; i + 2 < q.indices.size(); i += 3) {
    int b = -1; for (int j = 0; j < 3 && b < 0; j++) b = bin[q.indices[i + (size_t)j]]; if (b < 0) { double x = 0; for (int j = 0; j < 3; j++) x += q.positions[q.indices[i + (size_t)j] * 3] / 3; b = std::clamp((int)(x / L * cut), 0, cut - 1); } MB& p = part[(size_t)b];
    for (int j = 0; j < 3; j++) { const uint32_t v = q.indices[i + (size_t)j]; if (bin[v] != b) { bin[v] = b; to[v] = (uint32_t)p.vertexCount(); for (int c = 0; c < 3; c++) { p.positions.push_back(q.positions[v * 3 + (size_t)c]); p.normals.push_back(q.normals[v * 3 + (size_t)c]); } for (int c = 0; c < 2; c++) p.uvs.push_back(q.uvs[v * 2 + (size_t)c]); for (int c = 0; c < 4; c++) p.colors.push_back(q.colors[v * 4 + (size_t)c]); } p.indices.push_back(to[v]); }
  }
  for (const MB& p : part) { lmPiece(out); P0::into(out, p, A, ex, ez); }
}

/** the whole palace: paris_louvre_palace.hpp's plan, the Cour Napoléon's fronts in their stone. (The plan's numbers are its own: louvre-palace.ts:970.) */
inline void louvrePalace(MB& out) {
  if (!RICH) { P0::louvrePalace(out); return; }
  if (!lv()) LM_LEVELS = 3; using namespace louvre_palace_ts; const size_t v0 = out.vertexCount(), i0 = out.indices.size(); Cast k;
  auto court = [](bool front) { return FrontFn([front](MB& m, Cast& c, const Fr& f, double a, double b, double L, const std::vector<Gate>& g, double D) { louvre_rich::courCarree(m, c, f, a, b, L, g, D, front); }); }; const double ct = storeys().y6;
  const Side sNap{nullptr, 20.6, true}, sRiver{louvre_rich::river, 19.9}, sRivoli{louvre_rich::rivoli, 20}, sPer{louvre_rich::perrault, 26.2}, sCol{louvre_rich::colonnade, 27.6}, sCour{court(true), ct}, sLescot{court(false), ct}, sIn{plainFront, 20}; const std::vector<Gate> none;
  const P toS{-0.369, -0.929}, toN{0.369, 0.929}; struct Rp { P at, f; RoofOpts o; };
  const std::vector<Rp> pavs = {{{64, 22}, toS, {9.5, 18, 21, 9}}, {{31, -96}, toN, {9.5, 18, 21, 9}}, {{-92, 90}, toS, {9, 18, 21, 9}}, {{-134, -35}, toN, {9, 18, 21, 9}}, {{-3, 135}, {0.439, 0.899}, {9, 18, 22, 9}}, {{-52, 150}, {-0.439, -0.899}, {8, 18, 22, 8}}, {{-254, -66}, {-0.336, -0.942}, {10, 16, 22, 8}}, {{-330, -35}, {-0.336, -0.942}, {10, 16, 22, 8}}, {{-434, -16.5}, {-0.447, -0.894}, {12.5, 29, 28, 15}}, {{-311.5, 269.5}, {-0.9, 0.433}, {15, 28, 28, 15}}};
  PavOpts sully; sully.hw = 18; sully.d = 24; sully.name = "PAVILLON SULLY"; sully.gates = {0}; sully.clock = true; sully.flag = true; sully.both = true;
  PavOpts richelieu; richelieu.hw = 14.5; richelieu.d = 20; richelieu.name = "PAVILLON RICHELIEU"; richelieu.gates = {-7.2, 0, 6.3}; const P RICH_AT{-16 - .9295 * 2.4, 54 + .3688 * 2.4};   // (2.4 m along its front, so that its middle arch is the passage's)
 
  PavOpts denon; denon.hw = 14.5; denon.d = 20; denon.name = "PAVILLON DENON"; const P toW{-0.948, 0.318};
  std::vector<Box> all; for (const Rp& p : pavs) all.push_back(pavBox(p.at, p.f, p.o.hw, p.o.d)); all.push_back(pavBox({78.5, -47}, toW, 18, 24)); all.push_back(pavBox(RICH_AT, toS, 14.5, 20)); all.push_back(pavBox({-61, -63.5}, toN, 14.5, 20));
  for (const auto& w : {std::array<double, 5>{73.5, -103, 108.5, 1.5, 19}, {-95.7, 96.4, 60.3, 34.4, 18}, {55.7, -115.4, -142.3, -40.4, 18}, {-87, 92, -70, 150, 16}, {-160, -93, -140, -39, 16}, {-70, -70, -84, -122, 24}, {18, -93, -2, -160, 48}, {62, 25, 84, 88, 10}, {107, 15, 255, -36, 25}, {57.7, -113.5, 213.7, -167.5, 33}, {194.8, -178.4, 251.8, -13.4, 28}, {-310, 272, -67.3, 153.5, 24}, {-67.3, 153.5, 108, 68, 24}, {-187.2, -88.5, 15.8, -164.5, 16}, {-413.8, -6.1, -186.8, -87.1, 19}, {101, 83, 83, 32, 24}}) all.push_back(wingBox({w[0], w[1]}, {w[2], w[3]}, w[4]));

  auto W = [&](const P& a, const P& b, double D, const Side& right, const Side& left, const Roof& o, const std::vector<Gate>& g) { std::vector<Box> others; const Box me = wingBox(a, b, D); for (const Box& q : all) if (!(q.at == me.at && std::fabs(q.half - me.half) < 1e-6 && std::fabs(q.l1 - me.l1) < 1e-6)) others.push_back(q); louvre_rich::wing(out, k, others, a, b, D, right, left, o, g); };
  // ---- the Cour Carrée: W, N, S and E
  W({73.5, -103}, {108.5, 1.5}, 19, sLescot, sNap, {20.6, 5.4, 4.4}, {Gate{56.5, 5, 8.6}});
  W({107, 15}, {255, -36}, 25, sCour, sPer, {27, 0, 3.6, 0, 0, true}, {Gate{76.2, 5, 8.6}});
  W({57.7, -113.5}, {213.7, -167.5}, 33, sPer, sCour, {27, 0, 3.6, 0, 0, true}, {Gate{82.2, 5, 8.6}});
  W({194.8, -178.4}, {251.8, -13.4}, 28, sCol, sCour, {28, 0, 3.6, 0, 0, true}, {Gate{87, 5, 8}});
  lmPiece(out); endWall(out, {107, 15}, {-148, 51}, 12.5, 27); lmPiece(out); endWall(out, {57.7, -113.5}, {-156, 54}, 16.5, 27);
  // ---- the Cour Napoléon: the Richelieu and Denon ranges, their flanks
  W({-95.7, 96.4}, {60.3, 34.4}, 18, sNap, sIn, {20.6, 5.4, 4.4}, {Gate{79.9, 4.4, 8.8}, Gate{RICHELIEU_PASSAGE_S, 4.4, 8.8}, Gate{92.9, 4.4, 8.8}});
  W({55.7, -115.4}, {-142.3, -40.4}, 18, sNap, sIn, {20.6, 5.4, 4.4}, none);
  W({-87, 92}, {-70, 150}, 16, sIn, sNap, {20.6, 5.4, 4.4}, none);
  W({-160, -93}, {-140, -39}, 16, sIn, sNap, {20.6, 5.4, 4.4}, none);
  // ---- the Rue de Rivoli's range, the Rohan guichets, Marsan
  W({-310, 272}, {-67.3, 153.5}, 24, sRiver, sRivoli, {20, 7.5, 3.8}, {Gate{102.9, 3.4, 6.5}, Gate{218, 3.4, 6.5}, Gate{226.4, 6.3, 9}, Gate{234.7, 6.3, 9}, Gate{242.9, 6.3, 9}, Gate{251.5, 6.3, 9}, Gate{259.6, 3.4, 6.5}});
  W({-67.3, 153.5}, {108, 68}, 24, sIn, sRivoli, {20, 7.5, 3.8}, {Gate{82, 5, 7.5}});
  // ---- the Grande Galerie
  W({-187.2, -88.5}, {15.8, -164.5}, 16, sRiver, sIn, {19.9, 6.5, 4.2, 15.2}, none);
  W({-413.8, -6.1}, {-186.8, -87.1}, 19, sRiver, sRiver, {19.9, 6.5, 4.2, 15.2}, {Gate{76.3, 3.6, 6.5}, Gate{186.8, 3.6, 7}, Gate{201.1, 7.4, 11}, Gate{210.7, 7.4, 11}, Gate{221.1, 7.4, 11}, Gate{234.5, 3.6, 7}});
  W({-316, -30}, {-256, -52}, 22, sIn, sRiver, {20.5, 0}, none);
  // ---- between the courts
  W({-70, -70}, {-84, -122}, 24, sIn, sIn, {19, 6, 3}, none);
  W({18, -93}, {-2, -160}, 48, sIn, sIn, {20, 0}, none);
  lmPiece(out); { MB pass; block(pass, 0, 64, -9, 9, 10.5, 12, shade(STONE, 0.8)); for (double s : {-1.0, 1.0}) block(pass, 0, 64, s * 4.4 - 0.05, s * 4.4 + 0.05, 0, 10.5, Rgb{0.34, 0.42, 0.44}); roof(pass, 0, 64, -9, 9, 12, 5, 0.01, 8.8, SLATE); const double L = std::hypot(24, 63); into(out, pass, {-14, 66}, 24 / L, 63 / L); }
  glazed(out, {{-74, 100}, {-58, 139}, {-8, 114}, {-21, 80}}, 14, 9); glazed(out, {{1, 72}, {8, 93}, {14, 104}, {62, 81}, {52, 52}}, 14, 9); glazed(out, {{65, 47}, {76, 74}, {93, 66}, {84, 40}}, 14, 7);
  W({62, 25}, {84, 88}, 10, sIn, sIn, {20, 5, 3}, none); W({101, 83}, {83, 32}, 24, sIn, sRivoli, {20, 0}, none);
  // ---- the pavilions
  lmPiece(out); louvre_rich::grand(out, k, {78.5, -47}, toW, sully); lmPiece(out); louvre_rich::grand(out, k, RICH_AT, toS, richelieu); lmPiece(out); louvre_rich::grand(out, k, {-61, -63.5}, toN, denon); for (const Rp& p : pavs) { lmPiece(out); corner(out, k, p.at, p.f, p.o); }
  stonework(out, v0, i0);
}
}  // namespace louvre_rich
}  // namespace geo
