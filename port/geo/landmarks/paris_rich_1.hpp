// landmarks/paris_rich_1.hpp — the Hôtel de Ville and the Sacré-Cœur with their ornament (no TypeScript original: the plain ones are paris_hotel_de_ville.hpp and paris_sacre_coeur.hpp, unchanged and
// under the golden tests). landmarks_port.cpp takes these in their place; TUNE_paris_rich_1_RICH=0 (or `paris_rich_1.RICH = 0` in tune/*.conf) goes back.
// Openings are holes with a thickness of wall, not panes stuck on: that is what the traced sun draws with. Plans: OSM; heights: IGN's surface model (tools/cache/ign-mns-grid), both in the model's frame, -z the front.
// Stone keeps surface 0 (the shader floodlights only that at night); slate, lead and bronze are tagged here. Finish rows (finish.hpp) are matched by colour: the stones below are off them on purpose.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include "../lm_level.hpp"
#include "rich_switch.hpp"
#include "../tune.hpp"
#include "kit.hpp"
#include "paris_hotel_de_ville.hpp"
#include "paris_monuments_common.hpp"
#include "paris_palaces_common.hpp"
#include "paris_sacre_coeur.hpp"

namespace geo {
namespace rich1 {

TUNE(bool, RICH, true);
TUNE(double, REVEAL, 0.42);        // how deep a window sits in its wall, m
TUNE(double, SC_PORCH_OUT, 4.6);   // the Sacré-Cœur's front stands this much further out than in the TS model (surface model: gable wall at z -47, porch to -52), m
TUNE(double, SC_SCALE_PROUD, 0.10);   // how far the foot of a dome's scale stands off, m
TUNE(double, SC_SCALE_TONE, 0.055); // a scale's own tone, ±half

using MB = MeshBuilder;
// Coarser models of the same building (lm_level.hpp): the tools below leave out what is under LV_SEES at the middle level (from about 150 m), LV_FAR_SEES at the far one (from about 450 m), and take
// fewer sides for round things. What makes the outline (roofs, domes, balustrades, big orders) stays, with its height and its colour.
TUNE(double, LV_SEES, 0.25);
TUNE(double, LV_FAR_SEES, 0.8);
TUNE(double, LV_PANE, 1.45);   // an opening narrower than this is a dark pane on the wall already at the middle level
struct Farther { int was = LM_LEVEL; Farther(bool on) { if (on && was == 1) LM_LEVEL = 2; } ~Farther() { LM_LEVEL = was; } };   // what no street sees goes one level down
inline int lv() { return LM_LEVEL; }
inline double sees() { return LM_LEVEL == 0 ? 0 : LM_LEVEL == 1 ? LV_SEES : LV_FAR_SEES; }
/** how many sides a round thing of radius r needs, of the n it has near by */
inline int sides(double r, int n) { if (!lv()) return n; const double e = lv() == 1 ? .12 : .28; return std::clamp((int)std::ceil(M_PI / std::acos(std::max(0.0, 1 - e / std::max(r, .01)))), lv() == 1 ? 4 : 3, n); }
inline double rnd(int a, int b = 0) { const double s = std::sin(a * 127.1 + b * 311.7 + 7.3) * 43758.5453; return s - std::floor(s); }

/** a place on a wall: t along it, y up, d out of it */
struct Fr {
  double ox = 0, oz = 0, nx = 0, nz = -1;
  double tx() const { return -nz; } double tz() const { return nx; }
  V3 at(double t, double y, double d) const { return {ox + tx() * t + nx * d, y, oz + tz() * t + nz * d}; }
  V3 dir(double t, double y, double d) const { return {tx() * t + nx * d, y, tz() * t + nz * d}; }
  Fr move(double t, double d) const { const V3 p = at(t, 0, d); return {p[0], p[2], nx, nz}; }
  double heading() const { return std::atan2(nx, nz); }
};
inline Fr face(Face f, double plane) { return f == Face::mz ? Fr{0, plane, 0, -1} : f == Face::pz ? Fr{0, plane, 0, 1} : f == Face::mx ? Fr{plane, 0, -1, 0} : Fr{plane, 0, 1, 0}; }
/** the wall from (x0,z0) to (x1,z1), t from its middle, facing the side given */
inline Fr wallFr(P2 a, P2 b, double nx, double nz) { return {(a.x + b.x) / 2, (a.z + b.z) / 2, nx, nz}; }

struct C { double t, y, d; };
inline void q4(MB& m, const Fr& f, C a, C b, C c, C e, C n, const Rgb& col, double tag = 0) { m.quad({{f.at(a.t, a.y, a.d), f.at(b.t, b.y, b.d), f.at(c.t, c.y, c.d), f.at(e.t, e.y, e.d)}}, f.dir(n.t, n.y, n.d), UVQ, col, tag); }
inline void flat(MB& m, const Fr& f, double t0, double t1, double y0, double y1, double d, const Rgb& c, double tag = 0) { if (lv() && (std::fabs(t1 - t0) < .02 || std::fabs(y1 - y0) < .02)) return; if (t1 - t0 > 1e-3 && y1 - y0 > 1e-3) q4(m, f, {t0, y0, d}, {t1, y0, d}, {t1, y1, d}, {t0, y1, d}, {0, 0, 1}, c, tag); }
/** a block on a wall, from d0 out to d1 (no back) */
inline void slab(MB& m, const Fr& f, double t0, double t1, double y0, double y1, double d0, double d1, const Rgb& c, double tag = 0, bool under = true) {
  if (lv()) { if (std::min(t1 - t0, y1 - y0) < sees()) { if (std::max(t1 - t0, y1 - y0) < sees() * 4 || d1 - d0 < sees()) return; } if (d1 - d0 < sees()) { flat(m, f, t0, t1, y0, y1, d1, c, tag); return; } if (lv() == 2 || d1 - d0 < .6) under = false; if (d1 - d0 < sees() * 2) { flat(m, f, t0, t1, y0, y1, d1, c, tag); if (y1 < 12) q4(m, f, {t0, y1, d0}, {t1, y1, d0}, {t1, y1, d1}, {t0, y1, d1}, {0, 1, 0}, c, tag); return; } }
  flat(m, f, t0, t1, y0, y1, d1, c, tag);
  q4(m, f, {t0, y0, d0}, {t0, y0, d1}, {t0, y1, d1}, {t0, y1, d0}, {-1, 0, 0}, c, tag); q4(m, f, {t1, y0, d0}, {t1, y0, d1}, {t1, y1, d1}, {t1, y1, d0}, {1, 0, 0}, c, tag);
  q4(m, f, {t0, y1, d0}, {t1, y1, d0}, {t1, y1, d1}, {t0, y1, d1}, {0, 1, 0}, c, tag); if (under) q4(m, f, {t0, y0, d0}, {t1, y0, d0}, {t1, y0, d1}, {t0, y0, d1}, {0, -1, 0}, c, tag);
}
using Prof = std::vector<std::pair<double, double>>;   // (y, d) from the bottom up
/** a moulding drawn along a wall; m0, m1: 1 where it turns an outer corner, -1 an inner one, 0 it just ends */
inline void course(MB& m, const Fr& f, double t0, double t1, double y, const Prof& p, const Rgb& c, double m0 = 0, double m1 = 0, double tag = 0) {
  if (lv()) {
    double lo = p[0].first, hi = lo, out = 0; for (const auto& q : p) { lo = std::min(lo, q.first); hi = std::max(hi, q.first); out = std::max(out, q.second); } const double k = t1 - t0 < 3 ? 2.1 : 1; if (hi - lo < sees() * k && out < sees() * k) return;
    if (p.size() > 5 || (lv() == 2 && p.size() > 4)) { const double d = p[0].second, h = hi - lo; course(m, f, t0, t1, y, Prof{{lo, d}, {lo + h * .45, out}, {hi, out}, {hi, 0}}, c, m0, m1, tag); return; }
  }
  for (size_t i = 0; i + 1 < p.size(); i++) {
    const double ya = y + p[i].first, yb = y + p[i + 1].first, da = p[i].second, db = p[i + 1].second; if (std::fabs(ya - yb) + std::fabs(da - db) < 1e-4) continue;
    q4(m, f, {t0 - m0 * da, ya, da}, {t1 + m1 * da, ya, da}, {t1 + m1 * db, yb, db}, {t0 - m0 * db, yb, db}, {0, da - db, yb - ya}, c, tag);
    if (m0 == 0 && yb > ya && !(lv() && std::max(da, db) < sees() * 2)) q4(m, f, {t0, ya, 0}, {t0, ya, da}, {t0, yb, db}, {t0, yb, 0}, {-1, 0, 0}, c, tag);
    if (m1 == 0 && yb > ya && !(lv() && std::max(da, db) < sees() * 2)) q4(m, f, {t1, ya, 0}, {t1, ya, da}, {t1, yb, db}, {t1, yb, 0}, {1, 0, 0}, c, tag);
  }
}
inline Prof cornice(double h, double out) { return {{0, 0}, {0, out * .14}, {h * .18, out * .14}, {h * .18, out * .28}, {h * .42, out * .34}, {h * .5, out * .62}, {h * .5, out * .92}, {h * .74, out * .92}, {h * .8, out}, {h, out}, {h, 0}}; }
inline Prof string_(double h, double out) { return {{0, 0}, {0, out * .5}, {h * .35, out * .6}, {h * .45, out}, {h, out}, {h, 0}}; }
inline void dentils(MB& m, const Fr& f, double t0, double t1, double y, double h, double d, double pitch, const Rgb& c) {
  if (lv()) return;
  const int n = std::max(1, (int)std::floor((t1 - t0) / pitch)); const double s = (t1 - t0) / n; for (int i = 0; i < n; i++) slab(m, f, t0 + s * (i + .25), t0 + s * (i + .75), y, y + h, 0, d, c);
}

constexpr Rgb LV_VOID{.17, .18, .19};   // an opening seen from afar
struct Op { double t, w, sill, h; bool arch = true; };   // an opening: its middle, width, sill, height
/** a piece of wall t0..t1, y0..y1 with one opening through it: the wall round it, its thickness, and at the back `back` (null: open) */
inline void bay(MB& m, const Fr& f, double t0, double t1, double y0, double y1, const Op& o, const Rgb& c, const Rgb* back, double deep = -1, double tag = 0, double backTag = 0, int n = 8) {
  if (deep < 0) deep = REVEAL; if (lv()) n = lv() == 1 ? (o.w > 3 ? 8 : 4) : o.w > 5 ? 6 : 4;
  if (lv() && ((lv() == 2 && (back || o.w < 2.6)) || o.w < LV_PANE)) {   // far: the wall whole, the opening a dark pane on it
    flat(m, f, t0, t1, y0, y1, 0, c, tag); const double w = o.w / 2, y = o.sill, z = o.sill + o.h - (o.arch ? o.w * .11 : 0); if (o.w < sees() * .8) return; flat(m, f, o.t - w, o.t + w, y, z, .1, back ? *back : LV_VOID, backTag); return;
  }
  const double a = o.t - o.w / 2, b = o.t + o.w / 2, r = o.w / 2, top = o.sill + o.h, sp = o.arch ? top - r : top;
  flat(m, f, t0, a, y0, y1, 0, c, tag); flat(m, f, b, t1, y0, y1, 0, c, tag); flat(m, f, a, b, y0, o.sill, 0, c, tag);
  if (!lv() && o.sill > y0 + 1e-3) q4(m, f, {a, o.sill, 0}, {b, o.sill, 0}, {b, o.sill, -deep}, {a, o.sill, -deep}, {0, 1, 0}, c, tag);
  q4(m, f, {a, o.sill, 0}, {a, sp, 0}, {a, sp, -deep}, {a, o.sill, -deep}, {1, 0, 0}, c, tag); q4(m, f, {b, o.sill, 0}, {b, sp, 0}, {b, sp, -deep}, {b, o.sill, -deep}, {-1, 0, 0}, c, tag);
  if (!o.arch) { flat(m, f, a, b, top, y1, 0, c, tag); q4(m, f, {a, top, 0}, {b, top, 0}, {b, top, -deep}, {a, top, -deep}, {0, -1, 0}, c, tag); }
  else for (int i = 0; i < n; i++) {
    const double p = M_PI * i / n, q = M_PI * (i + 1) / n, xa = o.t - std::cos(p) * r, xb = o.t - std::cos(q) * r, ya = sp + std::sin(p) * r, yb = sp + std::sin(q) * r;
    q4(m, f, {xa, ya, 0}, {xb, yb, 0}, {xb, y1, 0}, {xa, y1, 0}, {0, 0, 1}, c, tag); if (lv() && deep < .6) continue; q4(m, f, {xa, ya, 0}, {xb, yb, 0}, {xb, yb, -deep}, {xa, ya, -deep}, {std::cos((p + q) / 2), -std::sin((p + q) / 2), 0}, c, tag);
  }
  if (back) { const double e = lv() ? std::min(deep, .55) : 0; flat(m, f, a - .04 - e * .5, b + .04 + e * .5, std::max(o.sill - .02 - e, std::min(o.sill, y0) - .02), top + .04 + e, -deep, *back, backTag); }   // (coarser: no sill, no soffit; the pane runs on behind the wall)
}
/** the moulded ring round an arch (n pieces), from radius r0 to r1, standing d off; with its keystone */
inline void archi(MB& m, const Fr& f, double t, double sp, double r0, double r1, double d, const Rgb& c, bool key = true, int n = 8) {
  if (lv()) { if (std::fabs(r1 - r0) < sees()) return; n = std::min(n, std::fabs(r1) > 2 ? 8 : 4); if (lv() == 2) key = false; }
  for (int i = 0; i < n; i++) {
    const double p = M_PI * i / n, q = M_PI * (i + 1) / n, cp = -std::cos(p), cq = -std::cos(q), s = std::sin(p), u = std::sin(q), cm = -std::cos((p + q) / 2), sm = std::sin((p + q) / 2);
    q4(m, f, {t + cp * r0, sp + s * r0, d}, {t + cq * r0, sp + u * r0, d}, {t + cq * r1, sp + u * r1, d}, {t + cp * r1, sp + s * r1, d}, {0, 0, 1}, c); if (d < sees()) continue;
    q4(m, f, {t + cp * r1, sp + s * r1, 0}, {t + cq * r1, sp + u * r1, 0}, {t + cq * r1, sp + u * r1, d}, {t + cp * r1, sp + s * r1, d}, {cm, sm, 0}, c); if (d < sees()) continue;
    q4(m, f, {t + cp * r0, sp + s * r0, 0}, {t + cq * r0, sp + u * r0, 0}, {t + cq * r0, sp + u * r0, d}, {t + cp * r0, sp + s * r0, d}, {-cm, -sm, 0}, c);
  }
  if (key) slab(m, f, t - r0 * .13, t + r0 * .13, sp + r0 * .94, sp + r1 * 1.1, 0, d * 1.9, c);
}
/** a frame round a square-headed opening, with its hood */
inline void frame(MB& m, const Fr& f, const Op& o, double w, double d, const Rgb& c, int hood = 0) {
  const double a = o.t - o.w / 2, b = o.t + o.w / 2, top = o.sill + o.h; slab(m, f, a - w, a, o.sill, top, 0, d, c); slab(m, f, b, b + w, o.sill, top, 0, d, c); slab(m, f, a - w, b + w, top, top + w, 0, d, c); slab(m, f, a - w * 1.4, b + w * 1.4, o.sill - .16, o.sill, 0, d * 2, c);
  if (hood) course(m, f, a - w * 1.6, b + w * 1.6, top + w, cornice(.26, d * 3.2), c);
}
/** a triangular (or round) pediment on a wall */
inline void pedi(MB& m, const Fr& f, double t0, double t1, double y, double h, double d, const Rgb& c, bool round = false, double deep = .12) {
  if (h < sees()) return; if (lv() == 2 || (lv() && h < 1)) { const double q = round ? .45 : .02; q4(m, f, {t0, y, d}, {t1, y, d}, {(t0 + t1) / 2 + (t1 - t0) / 2 * q, y + h, d}, {(t0 + t1) / 2 - (t1 - t0) / 2 * q, y + h, d}, {0, 0, 1}, c); return; }
  const int n = round ? (lv() ? 4 : 8) : 2; const double tm = (t0 + t1) / 2, hw = (t1 - t0) / 2, e = std::min(.28, h * .3); auto P = [&](int i, double k) { const double u = -1 + 2.0 * i / n; return std::pair<double, double>{tm + u * (hw - k * 1.5), y + (h - k) * (round ? std::sqrt(std::max(0.0, 1 - u * u)) : 1 - std::fabs(u))}; };
  for (int i = 0; i < n; i++) {
    const auto a = P(i, 0), b = P(i + 1, 0), a1 = P(i, e), b1 = P(i + 1, e); const double nt = -(b.second - a.second), ny = b.first - a.first;
    q4(m, f, {a.first, y, deep}, {b.first, y, deep}, {b1.first, b1.second, deep}, {a1.first, a1.second, deep}, {0, 0, 1}, c);
    q4(m, f, {a1.first, a1.second, d}, {b1.first, b1.second, d}, {b.first, b.second, d}, {a.first, a.second, d}, {0, 0, 1}, c);
    q4(m, f, {a.first, a.second, -.02}, {b.first, b.second, -.02}, {b.first, b.second, d}, {a.first, a.second, d}, {nt, ny, 0}, c); q4(m, f, {a1.first, a1.second, deep}, {b1.first, b1.second, deep}, {b1.first, b1.second, d}, {a1.first, a1.second, d}, {-nt, -ny, 0}, c);
  }
  slab(m, f, t0, t1, y - .14, y, -.02, d, c);
}

/** rows of points joined into a smooth skin, each row a closed loop round its middle */
inline void skin(MB& m, const std::vector<V3>& g, int rows, int cols, const Rgb& c, double tag = 0) {
  std::vector<V3> mid((size_t)rows, V3{0, 0, 0}), nn(g.size()); for (int r = 0; r < rows; r++) for (int k = 0; k < cols; k++) for (int a = 0; a < 3; a++) mid[(size_t)r][(size_t)a] += g[(size_t)(r * cols + k)][(size_t)a] / cols;
  auto G = [&](int r, int k) -> const V3& { return g[(size_t)(std::clamp(r, 0, rows - 1) * cols + (k + cols) % cols)]; };
  for (int r = 0; r < rows; r++) for (int k = 0; k < cols; k++) {
    const V3 &a = G(r - 1, k), &b = G(r + 1, k), &e = G(r, k - 1), &h = G(r, k + 1), &p = G(r, k); const double u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v[3] = {h[0] - e[0], h[1] - e[1], h[2] - e[2]};
    V3 n{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]}; const V3& o = mid[(size_t)r]; if (n[0] * (p[0] - o[0]) + n[1] * (p[1] - o[1]) + n[2] * (p[2] - o[2]) < 0) for (double& w : n) w = -w;
    const double l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); if (l > 1e-9) for (double& w : n) w /= l; else n = {0, 1, 0}; nn[(size_t)(r * cols + k)] = n;
  }
  for (int r = 0; r + 1 < rows; r++) for (int k = 0; k < cols; k++) {
    const int k1 = (k + 1) % cols, id[4] = {r * cols + k, r * cols + k1, (r + 1) * cols + k1, (r + 1) * cols + k}; V3 n{0, 0, 0}; for (int i : id) for (int a = 0; a < 3; a++) n[(size_t)a] += nn[(size_t)i][(size_t)a];
    const size_t b = m.normals.size(); m.quad({{g[(size_t)id[0]], g[(size_t)id[1]], g[(size_t)id[2]], g[(size_t)id[3]]}}, n, UVQ, c, tag); for (int i = 0; i < 4; i++) for (int a = 0; a < 3; a++) m.normals[b + (size_t)(i * 3 + a)] = nn[(size_t)id[i]][(size_t)a];
  }
}
struct Ringlet { V3 p; double rx, ry; };   // a limb's section: its middle, half width across, half height
/** a limb through its sections, closed at both ends. up: which way ry points where the limb runs level */
inline void limb_(MB& m, const std::vector<Ringlet>& s, int cols, const Rgb& c, double tag, double fold, int folds) {
  std::vector<V3> g; const int n = (int)s.size();
  for (int r = 0; r < n; r++) {
    const V3 &a = s[(size_t)std::max(0, r - 1)].p, &b = s[(size_t)std::min(n - 1, r + 1)].p; double t[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}; const double l = std::max(1e-9, std::sqrt(t[0] * t[0] + t[1] * t[1] + t[2] * t[2])); for (double& w : t) w /= l;
    double u[3] = {1, 0, 0}; const double k = u[0] * t[0]; for (int i = 0; i < 3; i++) u[i] -= k * t[i]; const double ul = std::max(1e-6, std::sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2])); for (double& w : u) w /= ul;
    const double v[3] = {t[1] * u[2] - t[2] * u[1], t[2] * u[0] - t[0] * u[2], t[0] * u[1] - t[1] * u[0]};
    for (int i = 0; i < cols; i++) { const double q = 2 * M_PI * i / cols, z = 1 + fold * std::cos(folds * q + r * .35) * (1 - (double)r / n), cu = std::cos(q) * s[(size_t)r].rx * z, cv = std::sin(q) * s[(size_t)r].ry * z; const V3& p = s[(size_t)r].p; g.push_back({p[0] + u[0] * cu + v[0] * cv, p[1] + u[1] * cu + v[1] * cv, p[2] + u[2] * cu + v[2] * cv}); }
  }
  skin(m, g, n, cols, c, tag);
}
inline thread_local double LV_SIZE = 1;   // how much bigger than drawn a figure will stand
inline void limb(MB& m, const std::vector<Ringlet>& s, int cols, const Rgb& c, double tag = 0, double fold = 0, int folds = 5) {
  if (lv()) {   // fewer rings, fewer sides, no folds; gone when it is too thin to see
    double big = 0; size_t bi = 0; for (size_t i = 0; i < s.size(); i++) if (const double r = std::max(s[i].rx, s[i].ry); r > big) { big = r; bi = i; } const size_t n = s.size(); if (n < 2) return;
    double len = 0; for (size_t i = 1; i < n; i++) len += std::hypot(std::hypot(s[i].p[0] - s[i - 1].p[0], s[i].p[1] - s[i - 1].p[1]), s[i].p[2] - s[i - 1].p[2]); if (big * 2 * LV_SIZE < sees() * .5 || len * LV_SIZE < sees()) return;
    std::vector<Ringlet> k; if (n > 5 || lv() == 2) { const size_t step = lv() == 1 ? 3 : n; for (size_t i = 0; i < n; i++) if (i == 0 || i == n - 1 || i == bi || i % step == 1) k.push_back(s[i]); } else k = s;
    limb_(m, k, lv() == 1 ? std::min(cols, 5) : 3, c, tag, 0, folds); return;
  }
  limb_(m, s, cols, c, tag, fold, folds);
}
/** `part` turned (its +z to `heading`), sized and put at (x, y, z) */
inline void stamp(MB& out, const MB& part, double x, double y, double z, double heading, double s = 1) {
  const double c = std::cos(heading), w = std::sin(heading); const uint32_t b = (uint32_t)out.vertexCount();
  for (size_t i = 0; i < part.positions.size(); i += 3) {
    const double px = part.positions[i] * s, pz = part.positions[i + 2] * s, nx = part.normals[i], nz = part.normals[i + 2];
    out.positions.insert(out.positions.end(), {x + px * c + pz * w, y + part.positions[i + 1] * s, z - px * w + pz * c}); out.normals.insert(out.normals.end(), {nx * c + nz * w, part.normals[i + 1], -nx * w + nz * c});
  }
  out.uvs.insert(out.uvs.end(), part.uvs.begin(), part.uvs.end()); out.colors.insert(out.colors.end(), part.colors.begin(), part.colors.end()); for (uint32_t i : part.indices) out.indices.push_back(b + i);
}
/** a standing figure 1 m tall facing +z. kind 0 a robe, 1 a coat, one arm across, 2 an arm raised, 3 both arms out (Christ blessing) */
inline MB person(int kind, const Rgb& c, double tag = 0, bool lance = false) {
  if (lv()) { MB o; limb_(o, lv() == 1 ? std::vector<Ringlet>{{{0, 0, 0}, .13, .10}, {{0, .4, 0}, .12, .09}, {{0, .75, 0}, .15, .08}, {{0, .86, 0}, .05, .05}, {{0, .93, 0}, .06, .06}, {{0, 1, 0}, .02, .02}} : std::vector<Ringlet>{{{0, 0, 0}, .13, .10}, {{0, .78, 0}, .14, .08}, {{0, 1, 0}, .02, .02}}, lv() == 1 ? 4 : 3, c, tag, 0, 5); return o; }
  MB m; const double s = kind == 1 ? -.02 : .018;
  limb(m, {{{0, .0, 0}, .001, .001}, {{0, .0, 0}, .125, .10}, {{0, .08, 0}, .118, .095}, {{s * .6, .2, .004}, .108, .088}, {{s, .33, .008}, .108, .086}, {{s * 1.2, .47, .004}, .112, .084}, {{s, .57, 0}, .092, .072}, {{0, .66, 0}, .112, .08}, {{0, .75, -.004}, .128, .076},
           {{0, .81, -.004}, .098, .058}, {{0, .84, 0}, .04, .038}, {{0, .87, .004}, .042, .046}, {{0, .915, .006}, .054, .062}, {{0, .96, .002}, .05, .056}, {{0, .99, 0}, .028, .03}, {{0, .995, 0}, .001, .001}}, 9, c, tag, kind == 1 ? .06 : .11);
  auto arm = [&](double x, V3 el, V3 ha) { limb(m, {{{x, .785, -.005}, .034, .036}, {el, .032, .034}, {ha, .02, .022}, {{ha[0] * 1.02, ha[1] + .02, ha[2] + .02}, .004, .004}}, 6, c, tag); };
  if (kind == 0) { arm(-.115, {-.155, .62, .01}, {-.075, .56, .10}); arm(.115, {.15, .61, -.01}, {.14, .46, .04}); }
  else if (kind == 1) { arm(-.115, {-.16, .63, 0}, {-.02, .67, .10}); arm(.115, {.165, .62, .01}, {.09, .52, .09}); }
  else if (kind == 2) { arm(-.115, {-.19, .80, .05}, {-.18, .99, .08}); arm(.115, {.155, .61, 0}, {.12, .47, .05}); }
  else { arm(-.115, {-.23, .70, .05}, {-.33, .75, .13}); arm(.115, {.23, .70, .05}, {.33, .75, .13}); }
  if (lance) limb(m, {{{-.185, 0, .09}, .008, .008}, {{-.185, 1.32, .09}, .008, .008}, {{-.185, 1.36, .09}, .02, .006}, {{-.185, 1.46, .09}, .001, .001}}, 4, c, tag);
  return m;
}
/** a rider on a walking horse facing +z, its feet at 0, about 3.1 m to the crown. sword: 0 raised (Joan), 1 held up as a cross (Saint Louis) */
inline MB rider(int sword, const Rgb& c, double tag) {
  MB m; struct Big { Big() { LV_SIZE = 1.5; } ~Big() { LV_SIZE = 1; } } big;
  if (lv() == 2) { limb_(m, {{{0, 1.3, -1.1}, .28, .3}, {{0, 1.45, .8}, .24, .34}, {{0, 2.2, 1.3}, .08, .14}}, 3, c, tag, 0, 5); limb_(m, {{{0, 0, -.8}, .22, .3}, {{0, 1.4, -.1}, .3, .7}, {{0, 2.9, 0}, .10, .10}}, 3, c, tag, 0, 5); return m; }
  limb(m, {{{0, 1.42, -1.02}, .02, .02}, {{0, 1.46, -.98}, .19, .20}, {{0, 1.44, -.78}, .29, .31}, {{0, 1.40, -.45}, .30, .32}, {{0, 1.34, -.05}, .30, .33}, {{0, 1.37, .35}, .29, .33}, {{0, 1.43, .66}, .25, .32}, {{0, 1.48, .84}, .16, .22}, {{0, 1.48, .92}, .02, .02}}, 10, c, tag);   // the barrel
  limb(m, {{{0, 1.48, .58}, .15, .26}, {{0, 1.72, .80}, .115, .24}, {{0, 1.96, .97}, .095, .19}, {{0, 2.16, 1.08}, .085, .15}, {{0, 2.26, 1.20}, .08, .125}, {{0, 2.18, 1.36}, .066, .10}, {{0, 2.05, 1.53}, .052, .072}, {{0, 1.98, 1.61}, .046, .055}, {{0, 1.97, 1.64}, .004, .004}}, 9, c, tag);   // neck and head
  for (double s : {-1.0, 1.0}) limb(m, {{{s * .05, 2.32, 1.12}, .025, .03}, {{s * .055, 2.45, 1.14}, .002, .002}}, 5, c, tag);
  limb(m, {{{0, 1.62, .52}, .03, .06}, {{0, 1.95, .74}, .035, .09}, {{0, 2.27, .98}, .03, .07}, {{0, 2.34, 1.10}, .004, .004}}, 6, c, tag);   // the mane
  auto leg = [&](double x, double z, double kz, double fz, double lift, bool hind) { limb(m, {{{x, 1.30, z}, .13, hind ? .21 : .15}, {{x, 1.02, z + (hind ? -.02 : .02)}, .10, hind ? .15 : .10}, {{x, .68 + lift, kz}, .06, .07}, {{x, .62 + lift, kz}, .055, .06}, {{x, .20 + lift * .8, fz - .02}, .042, .046}, {{x, .10 + lift * .8, fz + .02}, .062, .07}, {{x, lift * .8, fz + .05}, .075, .085}, {{x, lift * .8, fz + .05}, .002, .002}}, 7, c, tag); };
  leg(-.17, .66, .72, .66, 0, false); leg(.17, .68, 1.04, .86, .20, false); leg(-.18, -.74, -.94, -.80, 0, true); leg(.18, -.72, -.80, -1.08, 0, true);
  limb(m, {{{0, 1.56, -.98}, .05, .05}, {{0, 1.44, -1.18}, .08, .07}, {{0, 1.05, -1.27}, .09, .08}, {{0, .66, -1.22}, .05, .05}, {{0, .55, -1.2}, .004, .004}}, 6, c, tag);
  slab(m, Fr{0, 0, 0, 1}, -.34, .34, 1.30, 1.70, -.42, .28, c, tag);   // the saddle cloth
  limb(m, {{{0, 1.62, -.06}, .21, .20}, {{0, 1.86, -.06}, .18, .14}, {{0, 2.06, -.04}, .19, .14}, {{0, 2.30, -.03}, .23, .14}, {{0, 2.42, -.03}, .17, .10}, {{0, 2.48, -.02}, .07, .07}, {{0, 2.54, -.01}, .075, .085}, {{0, 2.64, 0}, .10, .115}, {{0, 2.74, 0}, .10, .11}, {{0, 2.81, -.01}, .06, .06}, {{0, 2.82, -.01}, .003, .003}}, 9, c, tag);   // the rider
  for (double s : {-1.0, 1.0}) limb(m, {{{s * .14, 1.72, 0}, .13, .13}, {{s * .36, 1.52, .26}, .10, .11}, {{s * .38, 1.16, .20}, .075, .08}, {{s * .38, .98, .22}, .06, .07}, {{s * .38, .95, .38}, .05, .04}, {{s * .38, .95, .42}, .004, .004}}, 7, c, tag);
  limb(m, {{{-.21, 2.36, -.03}, .075, .08}, {{-.32, 2.10, .06}, .06, .065}, {{-.12, 1.98, .34}, .045, .045}, {{-.10, 1.98, .38}, .004, .004}}, 6, c, tag);
  if (sword == 0) { limb(m, {{{.21, 2.36, -.03}, .075, .08}, {{.40, 2.52, .02}, .06, .065}, {{.44, 2.82, .10}, .045, .045}, {{.44, 2.88, .11}, .004, .004}}, 6, c, tag); limb(m, {{{.44, 2.74, .02}, .02, .03}, {{.45, 2.92, .20}, .02, .035}, {{.47, 3.72, .72}, .004, .008}}, 4, c, tag); }
  else { limb(m, {{{.21, 2.36, -.03}, .075, .08}, {{.42, 2.46, .06}, .06, .065}, {{.46, 2.78, .16}, .045, .045}, {{.46, 2.84, .17}, .004, .004}}, 6, c, tag); limb(m, {{{.46, 2.10, .19}, .004, .008}, {{.46, 2.74, .19}, .02, .035}, {{.46, 3.05, .19}, .022, .03}}, 4, c, tag); limb(m, {{{.30, 2.88, .19}, .02, .02}, {{.62, 2.88, .19}, .02, .02}}, 4, c, tag);   // the sword by its blade, hilt up
    { std::vector<Ringlet> o; for (int i = 0; i <= 8; i++) { const double a = 2 * M_PI * i / 8; o.push_back({{-.30 + std::cos(a) * .13, 2.10 + std::sin(a) * .13, .40}, .022, .022}); } limb(m, o, 5, c, tag); }   // the crown of thorns
   
    limb(m, {{{0, 1.74, -.24}, .24, .10}, {{0, 1.9, -.36}, .30, .10}, {{0, 1.62, -.62}, .36, .07}, {{0, 1.40, -.96}, .34, .05}, {{0, 1.38, -1.0}, .01, .01}}, 8, c, tag); }   // the king's cloak
  return m;
}

inline void turned(MB& m, double x, double z, const Prof& p, int n, const Rgb& c, double tag = 0, double phase = 0, bool smooth = true);
/** a column (or, `half`, one let into the wall): plinth, base, swelling shaft, a leafy capital */
inline void col(MB& m, const Fr& f, double t, double d, double y0, double y1, double r, const Rgb& c, bool half = true, int n = 10) {
  if (lv()) { if (r * 2 < sees()) return; if (half) { const double D = d + r; flat(m, f, t - r * .7, t + r * .7, y0, y1, D, c); if (lv() == 1) for (double s : {-1.0, 1.0}) q4(m, f, {t + s * r * .7, y0, D}, {t + s * r * .7, y1, D}, {t + s * r, y1, 0}, {t + s * r, y0, 0}, {s, 0, .5}, c); return; } const V3 o = f.at(t, 0, d); turned(m, o[0], o[2], Prof{{r, y0}, {r * .95, y1}}, lv() == 1 ? 5 : 3, c, 0, f.heading()); return; }
  const double H = y1 - y0, cap = std::min(H * .13, r * 2.3), b = std::min(H * .06, r * .8); const V3 o = f.at(t, 0, d);
  slab(m, f, t - r * 1.35, t + r * 1.35, y0, y0 + b * .5, d - r * 1.35, d + r * 1.35, c, 0, false); slab(m, f, t - r * 1.45, t + r * 1.45, y1 - cap * .18, y1, d - r * 1.45, d + r * 1.45, c);
  const double P[7][2] = {{r * 1.25, y0 + b * .5}, {r * 1.25, y0 + b * .8}, {r, y0 + b}, {r * .98, y0 + H * .4}, {r * .84, y1 - cap}, {r * .95, y1 - cap * .75}, {r * 1.4, y1 - cap * .18}}; const double h0 = f.heading();
  for (int k = 0; k < 6; k++) for (int i = 0; i < n; i++) {
    const double a = h0 + 2 * M_PI * (i + .5) / n; if (half && std::cos(a - h0) < -.32) continue; const double a0 = a - M_PI / n, a1 = a + M_PI / n, sl = (P[k][0] - P[k + 1][0]) / std::max(.01, P[k + 1][1] - P[k][1]); const size_t at = m.normals.size();
    m.quad({{{o[0] + std::sin(a0) * P[k][0], P[k][1], o[2] + std::cos(a0) * P[k][0]}, {o[0] + std::sin(a1) * P[k][0], P[k][1], o[2] + std::cos(a1) * P[k][0]}, {o[0] + std::sin(a1) * P[k + 1][0], P[k + 1][1], o[2] + std::cos(a1) * P[k + 1][0]}, {o[0] + std::sin(a0) * P[k + 1][0], P[k + 1][1], o[2] + std::cos(a0) * P[k + 1][0]}}}, {std::sin(a), sl, std::cos(a)}, UVQ, k == 5 && i % 2 ? shade(c, .9) : c, 0);
    const double l = std::sqrt(1 + sl * sl); for (int j = 0; j < 4; j++) { const double q = j == 0 || j == 3 ? a0 : a1; m.normals[at + (size_t)j * 3] = std::sin(q) / l; m.normals[at + (size_t)j * 3 + 1] = sl / l; m.normals[at + (size_t)j * 3 + 2] = std::cos(q) / l; }
  }
}
inline void pilaster(MB& m, const Fr& f, double t, double y0, double y1, double w, double d, const Rgb& c) {
  if (lv()) { if (w >= sees()) flat(m, f, t - w / 2, t + w / 2, y0, y1, d, c); return; }
  slab(m, f, t - w * .62, t + w * .62, y0, y0 + w * .6, 0, d * 1.5, c, 0, false); slab(m, f, t - w / 2, t + w / 2, y0 + w * .6, y1 - w * .9, 0, d, c, 0, false); course(m, f, t - w / 2, t + w / 2, y1 - w * .9, {{0, 0}, {0, d}, {w * .6, d * 1.9}, {w * .6, d * 2.3}, {w * .9, d * 2.3}, {w * .9, 0}}, c);
}
/** a stone balustrade standing at depth d, with a pier every few metres */
inline void balus(MB& m, const Fr& f, double t0, double t1, double y, double h, double d, const Rgb& c, double every = 3.6, double pitch = .36) {
  if (lv()) { const Rgb g = shade(c, .82); flat(m, f, t0, t1, y, y + h * .84, d, g); q4(m, f, {t0, y, d - .1}, {t1, y, d - .1}, {t1, y + h, d - .1}, {t0, y + h, d - .1}, {0, 0, -1}, g); if (lv() == 1) { flat(m, f, t0, t1, y + h * .84, y + h, d + .15, c); q4(m, f, {t0, y + h, d - .15}, {t1, y + h, d - .15}, {t1, y + h, d + .15}, {t0, y + h, d + .15}, {0, 1, 0}, c); } else flat(m, f, t0, t1, y + h * .84, y + h, d, c); return; }
  const double w = .15; slab(m, f, t0, t1, y, y + h * .16, d - w, d + w, c, 0, false); slab(m, f, t0, t1, y + h * .84, y + h, d - w * 1.15, d + w * 1.15, c); const int np = std::max(1, (int)std::lround((t1 - t0) / every)); const double s = (t1 - t0) / np;
  q4(m, f, {t0, y, d - w}, {t1, y, d - w}, {t1, y + h * .16, d - w}, {t0, y + h * .16, d - w}, {0, 0, -1}, c); q4(m, f, {t0, y + h * .84, d - w * 1.15}, {t1, y + h * .84, d - w * 1.15}, {t1, y + h, d - w * 1.15}, {t0, y + h, d - w * 1.15}, {0, 0, -1}, c);
  for (int i = 0; i <= np; i++) { const double t = t0 + s * i; slab(m, f, t - .26, t + .26, y, y + h * 1.03, d - .24, d + .24, c, 0, false); q4(m, f, {t - .26, y, d - .24}, {t + .26, y, d - .24}, {t + .26, y + h * 1.03, d - .24}, {t - .26, y + h * 1.03, d - .24}, {0, 0, -1}, c); if (i == np) break;
    const int n = std::max(1, (int)std::floor((s - .6) / pitch)); const double g = (s - .52) / n;
    for (int k = 0; k < n; k++) { const double u = t + .26 + g * (k + .5), R[4] = {.055, .105, .05, .085}, Y[4] = {.16, .36, .70, .84};
      for (int j = 0; j < 3; j++) for (int e = 0; e < 4; e++) { const double a = M_PI / 2 * e, b = a + M_PI / 2; q4(m, f, {u + std::cos(a) * R[j], y + h * Y[j], d + std::sin(a) * R[j]}, {u + std::cos(b) * R[j], y + h * Y[j], d + std::sin(b) * R[j]}, {u + std::cos(b) * R[j + 1], y + h * Y[j + 1], d + std::sin(b) * R[j + 1]}, {u + std::cos(a) * R[j + 1], y + h * Y[j + 1], d + std::sin(a) * R[j + 1]}, {std::cos((a + b) / 2), 0, std::sin((a + b) / 2)}, c); } }
  }
}
/** a turned thing: (radius, y) from the bottom up, smooth round, creased along */
inline void turned_(MB& m, double x, double z, const Prof& p, int n, const Rgb& c, double tag, double phase, bool smooth) {
  for (size_t k = 0; k + 1 < p.size(); k++) {
    const double r0 = p[k].first, y0 = p[k].second, r1 = p[k + 1].first, y1 = p[k + 1].second; double nr = y1 - y0, ny = r0 - r1; const double l = std::max(1e-9, std::hypot(nr, ny)); nr /= l; ny /= l; if (l < 1e-6) continue;
    for (int i = 0; i < n; i++) { const double a0 = 2 * M_PI * i / n + phase, a1 = 2 * M_PI * (i + 1) / n + phase, am = (a0 + a1) / 2; const size_t at = m.normals.size();
      m.quad({{{x + std::sin(a0) * r0, y0, z + std::cos(a0) * r0}, {x + std::sin(a1) * r0, y0, z + std::cos(a1) * r0}, {x + std::sin(a1) * r1, y1, z + std::cos(a1) * r1}, {x + std::sin(a0) * r1, y1, z + std::cos(a0) * r1}}}, {std::sin(am) * nr, ny, std::cos(am) * nr}, UVQ, c, tag);
      if (smooth) for (int j = 0; j < 4; j++) { const double q = j == 0 || j == 3 ? a0 : a1; m.normals[at + (size_t)j * 3] = std::sin(q) * nr; m.normals[at + (size_t)j * 3 + 2] = std::cos(q) * nr; } }
  }
}
inline void turned(MB& m, double x, double z, const Prof& p, int n, const Rgb& c, double tag, double phase, bool smooth) {
  if (lv()) {
    double R = 0, H = 0; for (const auto& q : p) { R = std::max(R, q.first); H = std::max(H, std::fabs(q.second - p[0].second)); } if (lv() == 2 && R < 1.2 && H < 4.5) { if (R < .75 && H < 2.9) return; const double y0 = p[0].second, y1 = p.back().second; turned_(m, x, z, {{R * .8, y0}, {R, y0 + (y1 - y0) * .55}, {R * .1, y1}}, 3, c, tag, phase, smooth); return; } if (R * 2 < sees() || (H < sees() * .5 && p.size() > 3)) return;
    if (lv() == 1 && R < .7 && H < 3) { const double y0 = p[0].second, y1 = p.back().second; turned_(m, x, z, {{R * .8, y0}, {R, y0 + (y1 - y0) * .5}, {R * .15, y1}}, R < .45 ? 3 : 4, c, tag, phase, smooth); return; } Prof k{p[0]}; for (size_t i = 1; i + 1 < p.size(); i++) if (std::hypot(p[i].first - k.back().first, p[i].second - k.back().second) >= sees() * (lv() == 1 ? 1 : R > 9 ? 2.6 : 2) && std::hypot(p[i].first - p.back().first, p[i].second - p.back().second) >= sees() * .7) k.push_back(p[i]); k.push_back(p.back());
    if (smooth) n = sides(R, n);
    turned_(m, x, z, k, n, c, tag, phase, smooth); return;
  }
  turned_(m, x, z, p, n, c, tag, phase, smooth);
}
inline Fr spoke(double x, double z, double a, double r) { return {x + std::sin(a) * r, z + std::cos(a) * r, std::sin(a), std::cos(a)}; }
/** a tall panelled chimney stack */
inline void chimney(MB& m, double x, double z, double y0, double y1, double wx, double wz, const Rgb& c, const Rgb& pot) {
  if (lv() == 2) { for (int k = 0; k < 4; k++) { const double w = k % 2 ? wz : wx; flat(m, spoke(x, z, k * M_PI / 2, k % 2 ? wx : wz), -w, w, y0, y1 + .3, 0, c); } m.quad({{{x - wx, y1 + .3, z - wz}, {x + wx, y1 + .3, z - wz}, {x + wx, y1 + .3, z + wz}, {x - wx, y1 + .3, z + wz}}}, {0, 1, 0}, UVQ, pot, 0); return; }
  for (int k = 0; k < 4; k++) { const Fr f = spoke(x, z, k * M_PI / 2, k % 2 ? wx : wz); const double w = k % 2 ? wz : wx, h = y1 - y0; flat(m, f, -w, w, y0, y1 - .9, 0, c); course(m, f, -w, w, y1 - 1.1, cornice(.8, .34), c, 1, 1); flat(m, f, -w, w, y1 - .3, y1 + .15, .02, c); if (!lv()) course(m, f, -w, w, y0 + h * .55, string_(.28, .14), c, 1, 1); if (w > 1) slab(m, f, -w * .5, w * .5, y0 + h * .6, y1 - 1.5, 0, .1, c); }
  m.quad({{{x - wx, y1 + .15, z - wz}, {x + wx, y1 + .15, z - wz}, {x + wx, y1 + .15, z + wz}, {x - wx, y1 + .15, z + wz}}}, {0, 1, 0}, UVQ, c, 0); const bool ax = wx > wz; const int n = std::max(2, (int)std::lround(std::max(wx, wz) * 2 / .7));
  if (lv()) return; for (int i = 0; i < n; i++) { const double u = -std::max(wx, wz) + 2 * std::max(wx, wz) * (i + .5) / n; turned(m, x + (ax ? u : 0), z + (ax ? 0 : u), {{.17, y1 + .15}, {.13, y1 + .75}, {.05, y1 + .75}}, 7, pot, surfaceTag("terracotta")); }
}
/** a roof: four slopes from the eaves rectangle to the top one, and its lid */
inline void slopes(MB& m, double x0, double x1, double z0, double z1, double y0, double y1, double ix0, double ix1, double iz0, double iz1, const Rgb& c, double tag, double lid = 1) {
  const double a = x0 + ix0, b = x1 - ix1, p = z0 + iz0, q = z1 - iz1, h = y1 - y0;
  if (iz0 >= 0) m.quad({{{x0, y0, z0}, {x1, y0, z0}, {b, y1, p}, {a, y1, p}}}, {0, iz0, -h}, UVQ, c, tag); m.quad({{{x0, y0, z1}, {x1, y0, z1}, {b, y1, q}, {a, y1, q}}}, {0, iz1, h}, UVQ, c, tag);
  m.quad({{{x0, y0, z0}, {x0, y0, z1}, {a, y1, q}, {a, y1, p}}}, {-h, ix0, 0}, UVQ, c, tag); m.quad({{{x1, y0, z0}, {x1, y0, z1}, {b, y1, q}, {b, y1, p}}}, {h, ix1, 0}, UVQ, c, tag);
  if (lid > 0 && b - a > .05 && q - p > .05) m.quad({{{a, y1, p}, {b, y1, p}, {b, y1, q}, {a, y1, q}}}, {0, 1, 0}, UVQ, c, tag);
}

// ---------------------------------------------------------------- the Hôtel de Ville
namespace hdv {
constexpr double HX = 72, HZ = 44.5;   // the design footprint: relation 284089's box turned to its front
constexpr double C1 = 9.4, C2 = 18.6, C3 = 26.4;   // the tops of the three cornices
constexpr Rgb ST{.84, .79, .69}, TR{.87, .82, .72}, DK{.70, .655, .57}, GL{.17, .19, .215}, SL{.32, .33, .345}, LD{.27, .275, .285}, BZ{.30, .40, .34}, SOOT{.475, .455, .42}, DOOR{.13, .115, .10}, POT{.62, .36, .25};
struct Kit { MB man[4], knight; double slate = surfaceTag("tile"), lead = surfaceTag("metal"); int next = 0; };

inline void statue(MB& m, Kit& k, const Fr& f, double t, double y, double d, double h) { const V3 p = f.at(t, y, d); const int i = k.next++; stamp(m, k.man[(size_t)(rnd(i, 3) * 3)], p[0], y, p[2], f.heading() + (rnd(i, 5) - .5) * .5, h); }
/** a niche with its worthy, on a bracket, under a little hood */
inline void niche(MB& m, Kit& k, const Fr& f, double t0, double t1, double y0, double y1, double sill, double h, double w) {
  const double t = (t0 + t1) / 2; bay(m, f, t0, t1, y0, y1, {t, w, sill, h, true}, ST, &DK, .5, 0, 0, 6); archi(m, f, t, sill + h - w / 2, w / 2, w / 2 + .14, .09, TR, false, 6);
  course(m, f, t - w * .62, t + w * .62, sill - .5, {{0, 0}, {.3, .38}, {.36, .46}, {.5, .46}, {.5, 0}}, TR); course(m, f, t - w * .72, t + w * .72, sill + h + .2, cornice(.24, .24), TR); statue(m, k, f, t, sill, .02, h * .86);
}
inline void window_(MB& m, const Fr& f, double t0, double t1, double y0, double y1, const Op& o, bool rich = true) {
  bay(m, f, t0, t1, y0, y1, o, ST, &GL); if (!rich) return;
  if (o.arch) { const double r = o.w / 2, sp = o.sill + o.h - r; archi(m, f, o.t, sp, r, r + .24, .12, TR); for (double s : {-1.0, 1.0}) slab(m, f, o.t + s * (r + .12) - .13, o.t + s * (r + .12) + .13, o.sill, sp, 0, .08, TR); slab(m, f, o.t - r - .3, o.t + r + .3, o.sill - .18, o.sill, 0, .22, TR); if (o.w > 2) for (double y : {sp - .08}) slab(m, f, o.t - r, o.t + r, y, y + .16, -REVEAL, -REVEAL + .1, DK); }
  else frame(m, f, o, .2, .1, TR, 1);
}
/** the belt of mouldings over a storey, broken forward over its columns */
inline void belt(MB& m, const Fr& f, double t0, double t1, double top, double h, double out, double m0, double m1, bool dent = true) { course(m, f, t0, t1, top - h, cornice(h, out), TR, m0, m1); if (dent) dentils(m, f, t0, t1, top - h * .57, h * .2, out * .82, .62, TR); slab(m, f, t0, t1, top - h * 1.5, top - h * 1.38, 0, .07, TR); }

/** a range's front of two storeys, n bays: arches below, tall windows above, an order on each. kind 0 the wings, 1 the front's middle with its worthies between the windows, 2 a plain court wall */
inline void range(MB& m, Kit& k, const Fr& f, double t0, double t1, int n, int kind, double m0, double m1, double top = C2) {
  const double s = (t1 - t0) / n; const bool rich = kind != 2; const Farther court(!rich);
  if (lv() == 2) {
    flat(m, f, t0, t1, 0, top, 0, shade(ST, .96)); if (!rich) return; for (int i = 0; i < n; i++) { const double t = t0 + s * (i + .5), w = std::min(1.9, s * .5) / 2; flat(m, f, t - w, t + w, 2.5, 7.4, .1, GL); if (kind == 1) flat(m, f, t - s / 2 + 1.1, t + s / 2 - 1.1, 10.7, 16.8, .1, GL); else flat(m, f, t - w, t + w, 10.7, 17.0, .1, GL); }
    { belt(m, f, t0, t1, C1, .9, .55, m0, m1, false); belt(m, f, t0, t1, C2, 1.15, .85, m0, m1); if (kind == 1) for (int i = 0; i <= n; i++) statue(m, k, f, std::clamp(t0 + s * i, t0 + .34, t1 - .34), 11.1, .22, 2.6); } return;
  }
  for (int i = 0; i < n; i++) {
    const double a = t0 + s * i, b = a + s, t = (a + b) / 2, w = std::min(1.9, s * .5);
    flat(m, f, a, b, 0, 1.5, .1, ST); if (rich) slab(m, f, t - w * .4, t + w * .4, .55, 1.2, .1, .11, DOOR); window_(m, f, a, b, 1.5, C1 - 1, {t, w, 2.5, 5.1, true}, rich); flat(m, f, a, b, C1 - 1, C1, 0, ST);
    if (kind == 1) { flat(m, f, a, a + .75, C1, C2 - 1, 0, ST); flat(m, f, b - .75, b, C1, C2 - 1, 0, ST); const Op o{t, s - 2.15, 10.7, 6.1, false}; bay(m, f, a + .75, b - .75, C1, C2 - 1, o, ST, &GL); frame(m, f, o, .16, .12, TR, 0); slab(m, f, t - .1, t + .1, 10.7, 16.8, -REVEAL, -.12, TR); for (double y : {13.0, 15.0}) slab(m, f, a + 1.08, b - 1.08, y, y + .16, -REVEAL, -.14, TR); }
    else if (rich) { window_(m, f, a, b, C1, 15.3, {t, w, 10.7, 4.0, false}); window_(m, f, a, b, 15.3, C2 - 1, {t, w * .92, 15.75, 1.5, false}, false); }
    else { window_(m, f, a, b, C1, top - 1, {t, w, 10.7, 4.4, true}, false); }
    flat(m, f, a, b, top - 1, top, 0, ST);
  }
  if (!rich) { course(m, f, t0, t1, C1 - .4, string_(.4, .25), TR, m0, m1); course(m, f, t0, t1, top - .6, cornice(.6, .5), TR, m0, m1); return; }
  slab(m, f, t0, t1, 1.35, 1.6, 0, .2, TR); belt(m, f, t0, t1, C1, .9, .55, m0, m1, false); belt(m, f, t0, t1, C2, 1.15, .85, m0, m1);
  for (int i = 0; i <= n; i++) {
    const double t = std::clamp(t0 + s * i, t0 + .34, t1 - .34); col(m, f, t, .12, 1.6, C1 - .9, .30, TR);
    if (kind == 1) { slab(m, f, t - .55, t + .55, 9.5, 11.1, 0, .5, TR); statue(m, k, f, t, 11.1, .22, 2.6); for (double q : {-.52, .52}) slab(m, f, t + q - .1, t + q + .1, 11.1, 14.7, 0, .3, TR); course(m, f, t - .68, t + .68, 14.7, cornice(.35, .6), TR); pedi(m, f, t - .6, t + .6, 15.12, .5, .45, TR, true); }
    else { slab(m, f, t - .42, t + .42, C1, C1 + 1.1, 0, .42, TR); col(m, f, t, .12, C1 + 1.1, C2 - 1.15, .27, TR); }
  }
}
/** a stone dormer on the roof behind a wall's head: window, piers, pediment; `back` metres of cheek behind it */
inline void dormer(MB& m, Kit& k, const Fr& f, double t, double y, double w, double h, bool round, double back, bool urns = true) {
  const double a = t - w / 2, b = t + w / 2, op = w * .46, e = y + h * .78;
  if (lv() == 2) { const double r = e + h * .09; flat(m, f, a, b, y, r, 0, ST); q4(m, f, {a, r, 0}, {b, r, 0}, {t, r + h * .17, 0}, {t, r + h * .17, 0}, {0, 0, 1}, TR); flat(m, f, t - op / 2, t + op / 2, y + h * .16, y + h * .66, .1, GL); for (double s : {-1.0, 1.0}) { if (urns) q4(m, f, {t + s * w / 2, y, 0}, {t + s * w / 2, r, 0}, {t + s * w / 2, r, -back}, {t + s * w / 2, y, -back}, {s, 0, 0}, ST); if (urns) q4(m, f, {t + s * w / 2, r, .1}, {t + s * w / 2, r, -back}, {t, r + h * .17, -back}, {t, r + h * .17, .1}, {s * h * .17, w / 2, 0}, LD, k.lead); } return; }
  bay(m, f, a, b, y, e, {t, op, y + h * .16, h * .52, true}, ST, &GL, .35, 0, 0, 6);
  for (double s : {-1.0, 1.0}) { pilaster(m, f, t + s * (w / 2 - w * .1), y, e, w * .17, .12, TR); q4(m, f, {t + s * w / 2, y, 0}, {t + s * w / 2, e, 0}, {t + s * w / 2, e, -back}, {t + s * w / 2, y, -back}, {s, 0, 0}, ST); if (urns) { const V3 p = f.at(t + s * (w / 2 - .1), 0, -.1); turned(m, p[0], p[2], {{.13, e + .2}, {.13, e + .4}, {.06, e + .5}, {.17, e + .75}, {.09, e + .95}, {.02, e + 1.2}}, 7, TR); } }
  archi(m, f, t, y + h * .68 - op / 2, op / 2, op / 2 + .16, .08, TR, true, 6); course(m, f, a, b, e, cornice(h * .09, .3), TR, 1, 1); pedi(m, f, a + .05, b - .05, e + h * .09 + .14, h * .17, .26, TR, round);
  const double r = e + h * .09; q4(m, f, {a - .1, r, .1}, {a - .1, r, -back}, {t, r + h * .17, -back}, {t, r + h * .17, .1}, {-h * .17, w / 2, 0}, LD, k.lead); q4(m, f, {b + .1, r, .1}, {b + .1, r, -back}, {t, r + h * .17, -back}, {t, r + h * .17, .1}, {h * .17, w / 2, 0}, LD, k.lead);
}
/** cresting along a ridge: a rail, spikes, and here and there a finial */
inline void crest(MB& m, Kit& k, V3 a, V3 b, double h = .8) {
  const double L = std::hypot(b[0] - a[0], b[2] - a[2]); int n = std::max(1, (int)std::lround(L / .7)); const double dx = (b[0] - a[0]) / L, dz = (b[2] - a[2]) / L; const Fr f{(a[0] + b[0]) / 2, (a[2] + b[2]) / 2, dz, -dx}; const double y = a[1];
  if (lv()) { for (double s : {-1.0, 1.0}) q4(m, f, {-L / 2, y, s * .05}, {L / 2, y, s * .05}, {L / 2, y + h * .6, s * .05}, {-L / 2, y + h * .6, s * .05}, {0, 0, s}, LD, k.lead); return; }
  for (double q : {0.0, h * .62}) { slab(m, f, -L / 2, L / 2, y + q, y + q + (q ? .09 : .2), -.09, .09, LD, k.lead); q4(m, f, {-L / 2, y + q, -.09}, {L / 2, y + q, -.09}, {L / 2, y + q + .15, -.09}, {-L / 2, y + q + .15, -.09}, {0, 0, -1}, LD, k.lead); }
  for (int i = 0; i <= n; i++) { const double t = -L / 2 + L * i / n, w = i % 4 ? .055 : .09, H = i % 4 ? h : h * 1.6; for (double s : {-1.0, 1.0}) { q4(m, f, {t - w, y, s * .03}, {t + w, y, s * .03}, {t + w, y + H * .8, s * .03}, {t - w, y + H * .8, s * .03}, {0, 0, s}, LD, k.lead); q4(m, f, {t - w * 1.7, y + H * .8, s * .03}, {t + w * 1.7, y + H * .8, s * .03}, {t, y + H, s * .03}, {t, y + H, s * .03}, {0, 0, s}, LD, k.lead); } }
}
/** a pavilion's face: a great arch between pairs of columns with a worthy in the niche between, on each of three storeys. gate: the bottom arch goes through */
inline void pavFace(MB& m, Kit& k, const Fr& f, double w, bool gate, bool twin) {
  const double h = w / 2, c = std::min(5.4, w * .36), g = (h - c / 2);   // half width, the middle bay, a side
  const double Y[3][2] = {{0, C1}, {C1, C2}, {C2, C3}};
  if (lv() == 2) { flat(m, f, -h, h, 0, C3, 0, shade(ST, .97)); for (int s = 0; s < 3; s++) { const double y0 = Y[s][0], y1 = Y[s][1], w2 = std::min(c * .66, 3.0) / 2; if (s == 0 && gate) flat(m, f, -c * .42, c * .42, 0, 7.4, .1, DOOR); else flat(m, f, -w2, w2, y0 + (s ? 1.4 : 2.4), y1 - 1.9, .1, GL); if (s < 2) flat(m, f, -h, h, y1 - .9, y1, .5, TR); else belt(m, f, -h, h, y1, 1.1, 1.0, 1, 1, false); for (double q : {-1.0, 1.0}) { const double t = q * (c / 2 + h) / 2; flat(m, f, t - .5, t + .5, y0 + 2.6, y1 - 2, .1, DK); } } (void)g; return; }
  for (int s = 0; s < 3; s++) {
    const double y0 = Y[s][0], y1 = Y[s][1], hd = s == 0 ? .9 : s == 1 ? 1.15 : 1.05, base = y0 + (s ? 1.05 : 1.6), top = y1 - hd; const double aw = std::min(c * .66, 3.0);
    if (s == 0) { slab(m, f, -h - .1, -c / 2, 0, 1.6, 0, .1, ST, 0, false); slab(m, f, c / 2, h + .1, 0, 1.6, 0, .1, ST, 0, false); slab(m, f, -h, -c / 2, 1.4, 1.62, 0, .2, TR); slab(m, f, c / 2, h, 1.4, 1.62, 0, .2, TR); }
    if (s == 0 && gate) { const double gw = c * .84; bay(m, f, -c / 2, c / 2, 0, top, {0, gw, 0, 7.7, true}, ST, &DOOR, 1.0, 0, 0, 12); archi(m, f, 0, 7.7 - gw / 2, gw / 2, gw / 2 + .4, .2, TR, true, 12); const double d = -.9; for (double q : {-1.0, 1.0}) for (double y : {.5, 2.6}) slab(m, f, q * gw * .25 - gw * .17, q * gw * .25 + gw * .17, y, y + 1.7, d - .1, d, shade(DOOR, 1.5)); slab(m, f, -gw / 2, gw / 2, 4.75, 5.0, -1, -.75, DK); }
    else if (twin && s > 0) for (double q : {-1.0, 1.0}) { const double tc = q * c * .25; window_(m, f, tc - c / 4, tc + c / 4, y0, top, {tc, c * .32, base + .3, top - base - .9, s == 2}); }
    else if (s == 0) { flat(m, f, -c / 2, c / 2, 0, 1.5, .1, ST); window_(m, f, -c / 2, c / 2, 1.5, top, {0, aw, 2.4, 5.4, true}); }
    else window_(m, f, -c / 2, c / 2, y0, top, {0, aw, base + .3, top - base - .75, true});
    for (double q : {-1.0, 1.0}) {
      const double in = c / 2, outer = h, mid = (in + outer) / 2; niche(m, k, f, std::min(q * in, q * outer), std::max(q * in, q * outer), s ? y0 : 1.6, top, base + .9, std::min(3.3, top - base - 1.5), std::min(1.15, g * .3));
      for (double t : {in + g * .13, outer - .42}) { if (s) slab(m, f, q * t - .44, q * t + .44, y0, base, 0, .46, TR); col(m, f, q * t, .14, base, top, s == 2 ? .26 : .30, TR); slab(m, f, q * t - .45, q * t + .45, top, y1 - hd * .5, 0, .42, TR); }
      (void)mid;
    }
    flat(m, f, -h, h, top, y1, 0, ST); belt(m, f, -h, h, y1, hd, s == 2 ? 1.0 : .75, 1, 1, s > 0);
    if (s == 2 && !lv()) { const int n = std::max(3, (int)(w / 1.1)); for (int i = 0; i < n; i++) { const double t = -h + w * (i + .5) / n; course(m, f, t - .13, t + .13, top - .75, {{0, 0}, {.25, .3}, {.7, .5}, {.7, 0}}, TR); } }
  }
}
/** a pavilion x0..x1, z0..z1, 26 m to its cornice, under a tall roof cut off at y1. faces: -z, +z, -x, +x; what a face without a front needs is its bare wall above the ranges */
inline void pavilion(MB& m, Kit& k, double x0, double x1, double z0, double z1, double y1, const std::array<bool, 4>& fine, bool gate, bool twin, bool stacks) {
  const double cx = (x0 + x1) / 2, cz = (z0 + z1) / 2, w[4] = {x1 - x0, x1 - x0, z1 - z0, z1 - z0}; const Fr F[4] = {{cx, z0, 0, -1}, {cx, z1, 0, 1}, {x0, cz, -1, 0}, {x1, cz, 1, 0}};
  const double e = C3 + .05, top = y1, ix = (x1 - x0) * .27, iz = (z1 - z0) * .27;
  for (int i = 0; i < 4; i++) {
    if (fine[(size_t)i]) pavFace(m, k, F[i], w[i], gate && i < 2, twin && i < 2); else { flat(m, F[i], -w[i] / 2, w[i] / 2, 0, C3, 0, ST); belt(m, F[i], -w[i] / 2, w[i] / 2, C3, 1.05, 1.0, 1, 1); if (lv() != 2) course(m, F[i], -w[i] / 2, w[i] / 2, C2 - .9, cornice(.9, .6), TR, 1, 1); }
    const double run = i < 2 ? iz : ix, H = (stacks && i >= 2) ? 0 : 5.4; if (H > 0) { dormer(m, k, F[i].move(0, -.35), 0, e, 3.4, H, i % 2 == 0, run * H / (top - e) + .2); for (double q : {-1.0, 1.0}) if (w[i] > 10) { const V3 p = F[i].at(q * (w[i] / 2 - .5), 0, -.5); turned(m, p[0], p[2], {{.42, e}, {.42, e + .5}, {.2, e + .62}, {.5, e + 1.1}, {.44, e + 1.45}, {.16, e + 1.75}, {.2, e + 1.95}, {.02, e + 2.3}}, 9, TR); slab(m, F[i], q * (w[i] / 2 - 2.6) - 1.0, q * (w[i] / 2 - 2.6) + 1.0, e, e + .8, -.7, -.15, TR); } }
  }
  slopes(m, x0 + .1, x1 - .1, z0 + .1, z1 - .1, e, e + (top - e) * .10, .8, .8, .8, .8, SL, k.slate, 0); slopes(m, x0 + .9, x1 - .9, z0 + .9, z1 - .9, e + (top - e) * .10, top, ix - .8, ix - .8, iz - .8, iz - .8, SL, k.slate);
  const double a = x0 + ix, b = x1 - ix, p = z0 + iz, q = z1 - iz; if (lv() != 2) for (const auto& g : {std::array<double, 4>{a, p, b, p}, {b, p, b, q}, {b, q, a, q}, {a, q, a, p}}) { crest(m, k, {g[0], top, g[1]}, {g[2], top, g[3]}, .9); turned(m, g[0], g[1], {{.22, top}, {.22, top + 1.1}, {.12, top + 1.3}, {.3, top + 1.6}, {.1, top + 1.95}, {.02, top + 2.7}}, 7, LD, k.lead); }
  if (stacks) for (double s : {-1.0, 1.0}) { chimney(m, s < 0 ? x0 + 1.5 : x1 - 1.5, cz, C3 - .2, 43.4, 1.15, 2.2, ST, POT); }
  else for (double s : {-1.0, 1.0}) chimney(m, cx + s * (x1 - x0) * .30, cz + s * 1.5, e + 3, top + 1.6, .6, 1.5, ST, POT);
}
/** a long roof behind its balustrade, with stone dormers along the fronts given */
inline void rangeRoof(MB& m, Kit& k, double x0, double x1, double z0, double z1, double y0, double y1, double steep, const std::array<int, 4>& dorm, bool hips = false) {
  const bool ax = x1 - x0 > z1 - z0; const double s = steep, e = hips ? s : 0; if (ax) slopes(m, x0, x1, z0, z1, y0, y1, e, e, s, s, SL, k.slate); else slopes(m, x0, x1, z0, z1, y0, y1, s, s, e, e, SL, k.slate);
  if (ax) { crest(m, k, {x0 + e, y1, z0 + s}, {x1 - e, y1, z0 + s}); crest(m, k, {x0 + e, y1, z1 - s}, {x1 - e, y1, z1 - s}); } else { crest(m, k, {x0 + s, y1, z0 + e}, {x0 + s, y1, z1 - e}); crest(m, k, {x1 - s, y1, z0 + e}, {x1 - s, y1, z1 - e}); }
  const Fr F[4] = {{(x0 + x1) / 2, z0, 0, -1}, {(x0 + x1) / 2, z1, 0, 1}, {x0, (z0 + z1) / 2, -1, 0}, {x1, (z0 + z1) / 2, 1, 0}};
  for (int i = 0; i < 4; i++) { const int n = dorm[(size_t)i]; const double L = i < 2 ? x1 - x0 : z1 - z0, H = 4.2; for (int j = 0; j < n; j++) dormer(m, k, F[i].move(0, .1), -L / 2 + L * (j + .5) / n, y0, 2.3, H, j % 2 == 0, s * H / (y1 - y0) + .2, false); }
}

inline void campanile(MB& m, Kit& k, double cz) {
  auto stage = [&](double y0, double y1, double R, int n, double w, double cr) {   // an open octagon: piers, arches, a column on each corner
    for (int i = 0; i < n; i++) { const double a = 2 * M_PI * i / n, ap = R * std::cos(M_PI / n), hw = R * std::sin(M_PI / n); const Fr f = spoke(0, cz, a, ap); const double top = y1 - .7; bay(m, f, -hw, hw, y0, top, {0, w, y0 + .8, (top - y0) * .82, true}, SOOT, nullptr, .55, 0, 0, 6); archi(m, f, 0, y0 + .8 + (top - y0) * .82 - w / 2, w / 2, w / 2 + .14, .08, SOOT, true, 6);
      const Fr b{f.at(0, 0, -.55)[0], f.at(0, 0, -.55)[2], -f.nx, -f.nz}; if (lv() != 2) bay(m, b, -hw + .22, hw - .22, y0, top, {0, w, y0 + .8, (top - y0) * .82, true}, shade(SOOT, .8), nullptr, .02, 0, 0, 6); flat(m, f, -hw, hw, top, y1, 0, SOOT); course(m, f, -hw, hw, y1 - .7, cornice(.7, .5), SOOT, .41, .41); balus(m, f, -hw, hw, y1, .8, .3, SOOT, 9, .4);
      const double c = a + M_PI / n; const Fr g = spoke(0, cz, c, R + .1); col(m, g, 0, 0, y0, y1 - .6, cr, SOOT, false, 8); const V3 p = g.at(0, 0, .1); turned(m, p[0], p[2], {{.16, y1}, {.16, y1 + .8}, {.24, y1 + 1.0}, {.08, y1 + 1.3}, {.02, y1 + 1.8}}, 6, SOOT); }
    turned(m, 0, cz, {{R + .4, y1}, {.1, y1 + .25}}, n, LD, k.lead, M_PI / n, false); };
  for (int i = 0; i < 4; i++) {   // the slated foot riding the ridge, and a stone storey
    const Fr f = spoke(0, cz, i * M_PI / 2, 3.7); flat(m, f, -3.7, 3.7, 26, 33.6, 0, SL, k.slate); course(m, f, -3.7, 3.7, 33.2, cornice(.8, .55), SOOT, 1, 1); flat(m, f, -3.7, 3.7, 34, 36, .02, SOOT); for (double s : {-1.0, 1.0}) slab(m, f, s * 2.3 - .8, s * 2.3 + .8, 34.4, 35.6, 0, .12, SOOT); archi(m, f, 0, 34.5, .55, .85, .2, SOOT); course(m, f, -3.7, 3.7, 35.7, cornice(.5, .4), SOOT, 1, 1); balus(m, f, -3.7, 3.7, 36.2, .9, .1, SOOT, 3.7, .4);
    const V3 p = f.at(3.6, 0, 0); turned(m, p[0], p[2], {{.3, 36.2}, {.3, 37.4}, {.14, 37.6}, {.36, 38}, {.1, 38.5}, {.02, 39.4}}, 7, SOOT);
  }
  m.quad({{{-3.7, 36.2, cz - 3.7}, {3.7, 36.2, cz - 3.7}, {3.7, 36.2, cz + 3.7}, {-3.7, 36.2, cz + 3.7}}}, {0, 1, 0}, UVQ, LD, k.lead);
  stage(36.2, 42.6, 2.9, 8, 1.15, .2); turned(m, 0, cz, {{2.4, 42.6}, {2.1, 43.6}, {1.9, 43.7}}, 8, SOOT, 0, M_PI / 8, false); stage(43.6, 48.4, 2.0, 8, .8, .15);
  turned(m, 0, cz, {{1.95, 48.5}, {1.95, 49.0}, {1.85, 49.6}, {1.5, 50.3}, {.95, 50.9}, {.62, 51.2}, {.62, 52.5}, {.85, 52.6}, {.8, 52.9}, {.5, 53.5}, {.16, 53.9}, {.09, 55.6}, {.02, 57.2}}, 12, LD, k.lead); box(m, .55, 56.4, cz, .5, .22, .02, Rgb{.8, .62, .28}, k.lead); turned(m, 0, cz, {{.02, 54.7}, {.2, 54.95}, {.02, 55.2}}, 8, Rgb{.8, .62, .28}, k.lead);
}
/** the clock over the middle of the front: its case between reclining figures, a shrine with the City seated in it above */
inline void clock(MB& m, Kit& k, const Fr& f) {
  const double y = C2 + .1; slab(m, f, -4.2, 4.2, y, y + 1.5, -2, .15, ST); course(m, f, -4.2, 4.2, y + 1.3, cornice(.4, .3), TR); slab(m, f, -2.0, 2.0, y + 1.5, y + 5.6, -4, .0, ST); for (double s : {-1.0, 1.0}) { pilaster(m, f, s * 1.72, y + 1.6, y + 5.3, .44, .2, TR); statue(m, k, f, s * 2.55, y + 1.6, .05, 2.7);
    const V3 a = f.at(s * 4.1, y + 1.9, 0), b = f.at(s * 3.4, y + 2.15, .05), c = f.at(s * 2.9, y + 2.7, .05), d = f.at(s * 2.75, y + 3.2, .05), e = f.at(s * 2.7, y + 3.5, .05); limb(m, {{a, .14, .10}, {b, .24, .24}, {c, .28, .24}, {d, .12, .12}, {e, .17, .18}, {{e[0], e[1] + .2, e[2]}, .01, .01}}, 8, TR); }
  course(m, f, -2.1, 2.1, y + 5.4, cornice(.6, .5), TR); archi(m, f, 0, y + 3.5, 1.42, 1.75, .28, TR, true, 12); for (int i = 0; i < 12; i++) { const double p = M_PI + M_PI * i / 12, q = p + M_PI / 12; q4(m, f, {std::cos(p) * 1.42, y + 3.5 + std::sin(p) * 1.42, .28}, {std::cos(q) * 1.42, y + 3.5 + std::sin(q) * 1.42, .28}, {std::cos(q) * 1.75, y + 3.5 + std::sin(q) * 1.75, .28}, {std::cos(p) * 1.75, y + 3.5 + std::sin(p) * 1.75, .28}, {0, 0, 1}, TR); }
  { const V3 p = f.at(0, 0, .06); ClockOpts o; o.dial = Rgb{.88, .87, .80}; o.rim = Rgb{.22, .24, .26}; o.hands = Rgb{.10, .10, .12}; if (!lv()) clockFace(m, p[0], y + 3.5, p[2], f.nx, f.nz, 1.3, o); else for (int i = 0; i < 8; i += 2) { auto P = [&](int j) { const double a = M_PI * (j + .5) / 4; return C{std::cos(a) * 1.4, y + 3.5 + std::sin(a) * 1.4, .1}; }; q4(m, f, {0, y + 3.5, .1}, P(i), P(i + 1), P(i + 2), {0, 0, 1}, Rgb{.88, .87, .80}); } }
  bay(m, f, -1.55, 1.55, y + 6, y + 10, {0, 1.7, y + 6.5, 3.1, true}, ST, &DK, .8); for (double s : {-1.0, 1.0}) { pilaster(m, f, s * 1.3, y + 6, y + 9.9, .4, .2, TR); q4(m, f, {s * 1.55, y + 6, 0}, {s * 1.55, y + 10, 0}, {s * 1.55, y + 10, -6.6}, {s * 1.55, y + 6, -6.6}, {s, 0, 0}, ST); const V3 p = f.at(s * 1.9, 0, -.2); turned(m, p[0], p[2], {{.3, y + 6}, {.3, y + 6.5}, {.12, y + 6.7}, {.34, y + 7.2}, {.1, y + 7.7}, {.02, y + 8.2}}, 7, TR); }
  { const V3 p = f.at(0, 0, -.2); stamp(m, k.man[0], p[0], y + 6.5, p[2], f.heading(), 2.7); } course(m, f, -1.55, 1.55, y + 10, cornice(.5, .4), TR, 1, 1); pedi(m, f, -1.8, 1.8, y + 10.65, 1.0, .4, TR, true); for (double s : {-1.0, 1.0}) q4(m, f, {s * 1.7, y + 10.5, .3}, {s * 1.7, y + 10.5, -6.6}, {0, y + 11.6, -6.6}, {0, y + 11.6, .3}, {s * 1.1, 1.7, 0}, LD, k.lead);
  const V3 p = f.at(0, 0, .1); turned(m, p[0], p[2], {{.5, y + 11.4}, {.35, y + 11.9}, {.62, y + 12.3}, {.55, y + 12.9}, {.2, y + 13.3}, {.02, y + 13.7}}, 9, TR);
}

inline void draw(MB& m) {
  Kit k; for (int i = 0; i < 4; i++) k.man[i] = person(i, TR); k.knight = person(2, BZ, surfaceTag("copper"), true);
  const double y = C2, B = 1.1; auto cap = [&](double x0, double x1, double z0, double z1, double h) { m.quad({{{x0, h, z0}, {x1, h, z0}, {x1, h, z1}, {x0, h, z1}}}, {0, 1, 0}, UVQ, LD, k.lead); };
  // the front: its middle with the worthies, the two gate pavilions, the wings, the corner pavilions
  const Fr A{0, -43.6, 0, -1}; range(m, k, A, -16.5, 16.5, 7, 1, 0, 0); balus(m, A, -16.4, -4.3, y, B, .35, TR); balus(m, A, 4.3, 16.4, y, B, .35, TR); clock(m, k, A);
  cap(-16.5, 16.5, -43.6, -41.6, y); slopes(m, -16.5, 16.5, -42.0, -31.0, y, 32, 0, 0, 5.6, 4.6, SL, k.slate); cap(-16.5, 16.5, -31, -23.5, 25.5); crest(m, k, {-16, 32, -36}, {-3.8, 32, -36}); crest(m, k, {3.8, 32, -36}, {16, 32, -36});
  for (double s : {-1.0, 1.0}) { dormer(m, k, Fr{0, -42.4, 0, -1}, s * 7.4, y, 3.0, 6.6, true, 3.2); dormer(m, k, Fr{0, -42.4, 0, -1}, s * 12.9, y, 2.4, 4.8, false, 2.4); }
  for (double x : {-13.6, -11.0, -8.4, -5.8, 5.8, 8.4, 11.0, 13.6}) { box(m, x, 32.4, -36, .25, .45, .25, LD, k.lead); stamp(m, k.knight, x, 32.85, -36, M_PI, 2.6); }
  campanile(m, k, -36);
  for (double s : {-1.0, 1.0}) { pavilion(m, k, s < 0 ? -30.7 : 16.5, s < 0 ? -16.5 : 30.7, -44.3, -31.5, 38, {true, false, s < 0, s > 0}, true, true, true); for (double q : {-2.2, 2.2}) stamp(m, k.knight, s * 23.6 + q, 38.1, -37.9, M_PI, 2.9);
    const Fr w{s * 44.1, -38.6, 0, -1}; range(m, k, w, -13.4, 13.4, 7, 0, 0, 0); balus(m, w, -13.4, 13.4, y, B, .35, TR); cap(s < 0 ? -57.5 : 30.7, s < 0 ? -30.7 : 57.5, -38.6, -37.4, y); }
  rangeRoof(m, k, -57.5, -30.7, -37.4, -23.5, y, 27.6, 3.6, {7, 0, 0, 0}); rangeRoof(m, k, 30.7, 57.5, -37.4, -23.5, y, 27.6, 3.6, {7, 0, 0, 0}); cap(-30.7, 30.7, -31.6, -23.5, 25.5);
  pavilion(m, k, -71.2, -57.4, -41.3, -23.2, 37.6, {true, true, true, false}, false, false, false); pavilion(m, k, 57.4, 71.2, -41.3, -23.2, 37.6, {true, false, false, true}, false, false, false);
  // the south side (+x) and the north, whose ground storey runs out under a terrace
  { const Fr f{70.6, -.55, 1, 0}; range(m, k, f, -22.65, 22.65, 12, 0, 0, 0); balus(m, f, -22.6, 22.6, y, B, .35, TR); cap(69.3, 70.6, -23.2, 22.1, y); rangeRoof(m, k, 43, 69.3, -23.3, 22.2, y, 27.8, 4.4, {0, 0, 0, 12}); }
  { const Fr g{-65.6, -.3, -1, 0}; for (int i = 0; i < 12; i++) { const double s = 45.8 / 12, a = -22.9 + s * i; flat(m, g, a, a + s, 0, 1.5, .1, ST); window_(m, g, a, a + s, 1.5, 12.4, {a + s / 2, 2.0, 2.5, 6.4, true}); col(m, g, a + (i ? 0 : .4), .12, 1.6, 10.9, .3, TR); } belt(m, g, -22.9, 22.9, 12.4, 1.1, .8, 0, 0); balus(m, g, -22.9, 22.9, 12.4, B, .35, TR); cap(-65.6, -57.5, -23.2, 22.6, 12.4);
    const Fr f{-57.5, -.3, -1, 0}; for (int i = 0; i < 12; i++) { const double s = 45.8 / 12, a = -22.9 + s * i; window_(m, f, a, a + s, 12.4, C2 - 1, {a + s / 2, 1.7, 13.2, 3.6, false}); flat(m, f, a, a + s, C2 - 1, C2, 0, ST); pilaster(m, f, a + (i ? 0 : .4), 12.4, C2 - 1.1, .5, .16, TR); } belt(m, f, -22.9, 22.9, C2, 1.1, .8, 0, 0); balus(m, f, -22.9, 22.9, y, B, .35, TR); rangeRoof(m, k, -56.6, -42.5, -23.5, 22.8, y, 27.8, 3.8, {0, 0, 12, 0}); cap(-57.5, -56.6, -23.2, 22.6, y); }
  // the back: corner pavilions, wings, and the great middle with an attic under its high roof
  pavilion(m, k, -71.2, -57.6, 22.6, 41.0, 37.8, {true, true, true, false}, false, false, false); pavilion(m, k, 57.4, 71.2, 22.1, 41.0, 37.8, {false, true, false, true}, false, false, false);
  for (double s : {-1.0, 1.0}) { const double a = 39.5, b = 57.5; const Fr w{s * (a + b) / 2, 40.3, 0, 1}; range(m, k, w, -9, 9, 5, 0, 0, 0); balus(m, w, -9, 9, y, B, .35, TR); cap(s < 0 ? -b : a, s < 0 ? -a : b, 39.2, 40.3, y); rangeRoof(m, k, s < 0 ? -b : a, s < 0 ? -a : b, 23, 39.2, y, 27.8, 4, {0, 5, 0, 0});
    pavilion(m, k, s < 0 ? -39.6 : 27.4, s < 0 ? -27.4 : 39.6, 24, 44.2, 38.4, {false, true, s < 0, s > 0}, true, false, false); }
  { const Fr f{0, 43.5, 0, 1}; const int n = 14; const double W = 27.4, s = 2 * W / n; range(m, k, f, -W, W, n, 0, 0, 0);
    for (int i = 0; i < n; i++) { const double a = -W + s * i, t = a + s / 2; if (i % 2 == 0) { bay(m, f, a, a + s, C2, 23.2, {t, 1.3, 20.0, 1.3, true}, ST, &GL, .35); archi(m, f, t, 20.65, .65, .95, .14, TR, false); archi(m, f, t, 20.6, -.65, -.95, .14, TR, false); } else { flat(m, f, a, a + s, C2, 23.2, 0, ST); slab(m, f, t - .9, t + .9, 19.7, 22.2, 0, .12, TR); limb(m, {{f.at(t, 20, .2), .1, .1}, {f.at(t, 20.5, .25), .55, .2}, {f.at(t, 21.3, .25), .62, .2}, {f.at(t, 21.8, .2), .3, .15}, {f.at(t, 22, .15), .02, .02}}, 8, TR); }
      statue(m, k, f, a, C2 + .75, .45, 2.5); slab(m, f, a - .4, a + .4, C2, C2 + .75, 0, .8, TR); pilaster(m, f, a, C2 + .7, 23.1, .6, .16, TR); if (i % 4 == 2) pedi(m, f, a - .3, a + s + .3, 24.3, 1.5, .5, TR, true); }
    belt(m, f, -W, W, 24.2, 1.0, .8, 0, 0); slopes(m, -W, W, 23, 43.4, 24.2, 36, 0, 0, 6.4, 6.4, SL, k.slate); crest(m, k, {-W, 36, 37}, {W, 36, 37}); crest(m, k, {-W, 36, 29.4}, {W, 36, 29.4}); for (int i = 1; i < n; i += 2) dormer(m, k, Fr{0, 41.4, 0, 1}, -W + s * (i + .5), 27.6, 1.8, 3.0, false, 1.8, false); for (double x : {-14.0, 14.0}) chimney(m, x, 33.2, 34, 40.5, .8, 2.2, ST, POT); }
  // the three courts, the range across and the glass over the middle one
  range(m, k, Fr{0, 8.5, 0, -1}, -43, 43, 20, 2, 0, 0); rangeRoof(m, k, -43, 43, 8.5, 23, y, 26.6, 4, {0, 0, 0, 0}); range(m, k, Fr{0, -23.5, 0, 1}, -43, 43, 20, 2, 0, 0, C2); flat(m, Fr{0, -23.5, 0, 1}, -30.7, 30.7, C2, 25.5, 0, ST);
  range(m, k, Fr{-42.5, -7.5, 1, 0}, -16, 16, 8, 2, 0, 0); range(m, k, Fr{43, -7.5, -1, 0}, -16, 16, 8, 2, 0, 0);
  for (double s : {-1.0, 1.0}) { range(m, k, Fr{s * 19, -7.5, s, 0}, -16, 16, 8, 2, 0, 0); range(m, k, Fr{s * 12.5, -7.5, -s, 0}, -16, 16, 8, 2, 0, 0); rangeRoof(m, k, s < 0 ? -19 : 12.5, s < 0 ? -12.5 : 19, -23.5, 8.5, y, 24.6, 2, {0, 0, 0, 0}); }
  { const double gt = surfaceTag("glass"); const Rgb g{.42, .48, .50}; if (lv()) for (double s : {-1.0, 1.0}) m.quad({{{s * 12.5, 13, -23.5}, {s * 12.5, 13, 8.5}, {0, 16, 8.5}, {0, 16, -23.5}}}, {s * 3, 12.5, 0}, UVQ, g, gt); else for (int i = 0; i < 16; i++) { const double a = -23.5 + 2 * i; for (double s : {-1.0, 1.0}) { m.quad({{{s * 12.5, 13, a}, {s * 12.5, 13, a + 1.9}, {0, 16, a + 1.9}, {0, 16, a}}}, {s * 3, 12.5, 0}, UVQ, g, gt); strut(m, {s * 12.5, 13.05, a + 1.95}, {0, 16.05, a + 1.95}, .14, .16, LD, k.lead); } } if (!lv()) strut(m, {0, 16.1, -23.5}, {0, 16.1, 8.5}, .3, .2, LD, k.lead); }
}
}  // namespace hdv

// ---------------------------------------------------------------- the Sacré-Cœur
namespace sc {
constexpr Rgb ST{.785, .762, .70}, TR{.82, .79, .72}, DM{.735, .712, .652}, RF{.60, .59, .56}, DK{.60, .575, .52}, VOID{.13, .12, .105}, GL{.15, .165, .185}, BZ{.37, .55, .48}, GO{.80, .62, .30}, DOOR{.24, .19, .12};
using monuments::egg;

/** a dome laid in courses of round-ended scales, each row over the head of the one below, a plain band every `band` rows (there are no ribs up it: the rows are what one sees) */
inline void scales(MB& m, double cx, double cz, double y0, double r, double h, const std::function<double(double)>& shape, int rows, int n, const Rgb& c, int band = 6, double t1 = .985) {
  int seed = (int)(cx * 7 + cz * 13); auto R = [&](double t) { return std::max(.02, r * shape(std::min(1.0, t))); };
  if (lv()) {   // smooth rings, a tone each, the plain bands kept
    const int K = lv() == 1 ? std::max(4, rows / 2) : r > 8 ? 6 : 4, N = sides(r, 48); const double p = SC_SCALE_PROUD * std::min(1.0, r / 6);
    for (int k = 0; k < K; k++) { const double a = t1 * k / K, b = t1 * (k + 1) / K; turned_(m, cx, cz, {{R(a) + p, y0 + h * a}, {R(b) + p * .6, y0 + h * b}}, N, lv() == 1 ? shade(c, k % 2 ? 1.0 : .975) : shade(c, .985), 0, 0, true); } return;
  }
  { Prof in; for (int k = 0; k <= 12; k++) in.push_back({std::max(.02, R(t1 * k / 12) * .985 - .02), y0 + h * t1 * k / 12}); turned(m, cx, cz, in, 24, shade(c, .7)); }   // a shell under them: no daylight through the joints
  for (int k = 0; k < rows; k++) {
    const double a = t1 * k / rows, b = t1 * (k + 1.12) / rows, lo = std::max(0.0, a - .42 * t1 / rows), rm = R(a); int cols = n; while (cols > 8 && 2 * M_PI * rm / cols < .5 * 2 * M_PI * r / n) cols /= 2; const double w = 2 * M_PI / cols, ph = (k % 2) * w / 2, p = SC_SCALE_PROUD * std::min(1.0, r / 6);
    const double ra = R(a) + p, rb = R(b), rl = R(lo) + p * 1.45, ya = y0 + h * a, yb = y0 + h * b, yl = y0 + h * lo; double nr = yb - ya, ny = ra - rb - p; const double l = std::max(1e-6, std::hypot(nr, ny)); nr /= l; ny /= l;
    auto P = [&](double q, double rr, double y) -> V3 { return {cx + std::sin(q) * rr, y, cz + std::cos(q) * rr}; };
    const bool plain = band > 0 && k % band == band - 1;
    for (int i = 0; i < cols; i++) {
      const double q = ph + w * (i + .5), g = 1 + SC_SCALE_TONE * (rnd(seed + k * 131, i) - .5) + (plain ? .05 : 0), s = w * .485; const Rgb cc = shade(c, g); const V3 nn{std::sin(q) * nr, ny, std::cos(q) * nr}; const size_t at = m.normals.size();
      m.quad({{P(q - s, ra, ya), P(q + s, ra, ya), P(q + s * 1.03, rb, yb), P(q - s * 1.03, rb, yb)}}, nn, UVQ, cc, 0); if (plain) m.quad({{P(q - s * 1.03, rl + .05, yl), P(q + s * 1.03, rl + .05, yl), P(q + s * 1.03, ra + .05, ya), P(q - s * 1.03, ra + .05, ya)}}, nn, UVQ, cc, 0); else m.quad({{P(q - s * .45, rl, yl), P(q + s * .45, rl, yl), P(q + s, ra, ya), P(q - s, ra, ya)}}, nn, UVQ, cc, 0);
      for (int j = 0; j < 8; j++) { const size_t o = at + (size_t)j * 3; const double x = m.positions[o] - cx, z = m.positions[o + 2] - cz, L = std::max(1e-6, std::hypot(x, z)); m.normals[o] = x / L * nr; m.normals[o + 1] = ny; m.normals[o + 2] = z / L * nr; }
    }
  }
}
/** a ring of corbels carrying a round (or many-sided) cornice */
inline void corbels(MB& m, double cx, double cz, double r, double y, int n, double w, double h, double d) { if (lv()) { if (h >= sees()) turned(m, cx, cz, {{r, y}, {r + d * .5, y + h}}, 48, shade(TR, .8)); return; } for (int i = 0; i < n; i++) course(m, spoke(cx, cz, 2 * M_PI * i / n, r), -w / 2, w / 2, y, {{0, 0}, {h * .4, d * .55}, {h, d}, {h, 0}}, TR); }
inline void corbelRow(MB& m, const Fr& f, double t0, double t1, double y, double pitch, double h, double d) { if (lv()) { if (h >= sees()) q4(m, f, {t0, y, .02}, {t1, y, .02}, {t1, y + h, d * .5}, {t0, y + h, d * .5}, {0, -.3, 1}, shade(TR, .8)); return; } const int n = std::max(1, (int)std::lround((t1 - t0) / pitch)); for (int i = 0; i < n; i++) { const double t = t0 + (t1 - t0) * (i + .5) / n; course(m, f, t - pitch * .22, t + pitch * .22, y, {{0, 0}, {h * .4, d * .55}, {h, d}, {h, 0}}, TR); } }
/** a many-sided drum with an arcade in it: n sides, each with `per` arched openings; `deep` and what is behind them */
inline void drum(MB& m, double cx, double cz, double R, int n, double y0, double y1, int per, double w, double sill, double h, const Rgb* back, double deep, double phase, double colr) {
  const double ap = R * std::cos(M_PI / n), hw = R * std::sin(M_PI / n);
  for (int i = 0; i < n; i++) {
    const double a = 2 * M_PI * i / n + phase; const Fr f = spoke(cx, cz, a, ap); const double g = per > 1 ? w * 1.42 : 2 * hw, span = per * g;
    if (lv() == 2) { flat(m, f, -hw, hw, y0, y1, 0, ST); const double u = per > 1 ? span / 2 - w * .2 : w / 2; if (w * per >= 1) flat(m, f, -u, u, sill, sill + h * .95, .1, back ? *back : per > 1 ? Rgb{.40, .385, .35} : VOID); continue; }
    flat(m, f, -hw, -span / 2, y0, y1, 0, ST); flat(m, f, span / 2, hw, y0, y1, 0, ST);
    for (int j = 0; j < per; j++) { const double t = -span / 2 + g * (j + .5); bay(m, f, t - g / 2, t + g / 2, y0, y1, {t, w, sill, h, true}, ST, back, deep, 0, 0, 6); archi(m, f, t, sill + h - w / 2, w / 2, w / 2 + std::min(.22, w * .16), .1, TR, false, 6); if (j) col(m, f, t - g / 2, .02, sill, sill + h - w / 2, w * .13, TR, true, 6); }
    if (per > 1 && !lv()) { flat(m, f, -hw * .9, hw * .9, y0, y1, -deep - 1.0, VOID); slab(m, f, -span / 2, span / 2, sill - .16, sill, 0, .14, TR); }
    if (colr > 0) col(m, spoke(cx, cz, a + M_PI / n, R), 0, .02, y0, y1, colr, TR, true, 8);
  }
}
inline void cross(MB& m, double x, double z, double y, double h) { if (lv() == 2 && h < 2.5) return; box(m, x, y + h / 2, z, h * .045, h / 2, h * .045, TR, 0); box(m, x, y + h * .66, z, h * .27, h * .045, h * .045, TR, 0); }
/** the lantern a dome carries: a flared foot, a ring of colonnettes round a dark core, a scaled cap, a finial */
inline void lantern(MB& m, double cx, double cz, double y, double r, double H, double capH, int n, double foot = 1.78) {
  if (lv() == 2) { turned_(m, cx, cz, {{r * foot, y - r * .9}, {r * 1.4, y + r * .1}, {r * .95, y + r * .2}, {r * .95, y + H}, {r * 1.2, y + H + r * .2}, {r * .9, y + H + capH * .5}, {r * .1, y + H + capH * 1.1}}, 5, shade(ST, .92), 0, 0, true); return; }
  turned(m, cx, cz, {{r * foot, y - r * .9}, {r * 1.35, y - r * .35}, {r * 1.28, y}, {r * 1.4, y}, {r * 1.4, y + r * .18}, {r * .62, y + r * .18}}, 20, TR); turned(m, cx, cz, {{r * .60, y + r * .18}, {r * .60, y + H}}, 10, DK);
  for (int i = 0; i < n; i++) { const double a = 2 * M_PI * i / n, hw = r * std::sin(M_PI / n); col(m, spoke(cx, cz, a, r), 0, 0, y + r * .18, y + H * .80, r * .115, TR, false, 7); const Fr f = spoke(cx, cz, a + M_PI / n, r * std::cos(M_PI / n) + r * .1); bay(m, f, -hw, hw, y + H * .74, y + H, {0, hw * 1.35, y + H * .74, hw * .7, true}, ST, nullptr, .12, 0, 0, 4); }
  turned(m, cx, cz, {{r * 1.05, y + H}, {r * 1.3, y + H + r * .1}, {r * 1.3, y + H + r * .28}, {r * 1.05, y + H + r * .3}}, 20, TR); scales(m, cx, cz, y + H + r * .3, r * 1.08, capH, egg, 9, 16, DM, 0); turned(m, cx, cz, {{r * .2, y + H + r * .3 + capH * .95}, {r * .26, y + H + r * .3 + capH * 1.03}, {r * .06, y + H + r * .3 + capH * 1.12}}, 8, TR);
}
/** a round turret with a scaled cap */
inline void turret(MB& m, double x, double z, double y0, double y1, double r, double capH) {
  if (lv() == 2) { turned_(m, x, z, {{r, y0}, {r, y1}}, 5, ST, 0, 0, true); turned_(m, x, z, {{r * 1.15, y1}, {r * .85, y1 + capH * .5}, {.05, y1 + capH * 1.2}}, 5, DM, 0, 0, true); return; }
  for (int i = 0; i < 8; i++) { const double a = 2 * M_PI * i / 8, ap = r * std::cos(M_PI / 8), hw = r * std::sin(M_PI / 8); const Fr f = spoke(x, z, a, ap); flat(m, f, -hw, hw, y0, y1 - 3.4, 0, ST); if (i % 2 == 0) bay(m, f, -hw, hw, y1 - 3.4, y1 - .5, {0, hw * .8, y1 - 2.9, 1.9, true}, ST, &VOID, .25, 0, 0, 4); else flat(m, f, -hw, hw, y1 - 3.4, y1 - .5, 0, ST); course(m, f, -hw, hw, y1 - 3.8, string_(.3, .13), TR, .41, .41); flat(m, f, -hw, hw, y1 - .5, y1, 0, ST); course(m, f, -hw, hw, y1 - .5, cornice(.5, .26), TR, .41, .41); }
  scales(m, x, z, y1, r * 1.08, capH, egg, 9, 18, DM, 0); turned(m, x, z, {{.16, y1 + capH * .95}, {.24, y1 + capH * 1.02}, {.24, y1 + capH * 1.06}, {.05, y1 + capH * 1.12}, {.02, y1 + capH * 1.25}}, 8, TR);
}
/** the rose under a small dome: a deep round-headed recess, in it eight petals round an eye */
inline void rose(MB& m, const Fr& f, double t, double y, double r) {
  if (lv()) { for (int i = 0; i < 8; i += 2) { auto P = [&](int j) { const double a = M_PI * (j + .5) / 4; return C{t + std::cos(a) * r, y + std::sin(a) * r, .1}; }; q4(m, f, {t, y, .1}, P(i), P(i + 1), P(i + 2), {0, 0, 1}, Rgb{.30, .285, .25}); } return; }
  archi(m, f, t, y, r * 1.0, r * 1.22, .16, TR, false, 14); for (int i = 0; i < 14; i++) { const double p = M_PI + M_PI * i / 14, q = p + M_PI / 14; q4(m, f, {t + std::cos(p) * r, y + std::sin(p) * r, .16}, {t + std::cos(q) * r, y + std::sin(q) * r, .16}, {t + std::cos(q) * r * 1.22, y + std::sin(q) * r * 1.22, .16}, {t + std::cos(p) * r * 1.22, y + std::sin(p) * r * 1.22, .16}, {0, 0, 1}, TR); }
  auto disc_ = [&](double u, double v, double s, const Rgb& c, double d) { for (int i = 0; i < 10; i += 2) { auto P = [&](int j) { const double a = 2 * M_PI * j / 10; return C{u + std::cos(a) * s, v + std::sin(a) * s, d}; }; q4(m, f, {u, v, d}, P(i), P(i + 1), P(i + 2), {0, 0, 1}, c); } };
  for (int i = 0; i < 8; i++) { const double a = 2 * M_PI * i / 8; disc_(t + std::cos(a) * r * .62, y + std::sin(a) * r * .62, r * .27, VOID, .03); disc_(t + std::cos(a) * r * .34, y + std::sin(a) * r * .34, r * .15, VOID, .03); } disc_(t, y, r * .24, VOID, .035);
}

inline void smallDome(MB& m, double x, double z) {
  for (int i = 0; i < 8; i++) { const double a = 2 * M_PI * i / 8, R = 6.25, ap = R * std::cos(M_PI / 8), hw = R * std::sin(M_PI / 8); const Fr f = spoke(x, z, a, ap); flat(m, f, -hw, hw, 15.8, 24.6, 0, ST); if (lv() != 2) course(m, f, -hw, hw, 23.7, cornice(.9, .5), TR, .41, .41); q4(m, f, {-hw, 24.6, 0}, {hw, 24.6, 0}, {hw * .9, 25.4, -.7}, {-hw * .9, 25.4, -.7}, {0, .7, .8}, RF); }
  drum(m, x, z, 5.75, 8, 24.8, 31.7, 3, .92, 26.5, 3.6, nullptr, .45, 0, .24); if (lv() != 2) turned(m, x, z, {{5.35, 31.7}, {5.75, 31.7}, {5.75, 32.0}}, 8, TR, 0, M_PI / 8, false); corbels(m, x, z, 5.45, 31.2, 40, .24, .75, .5); turned(m, x, z, {{5.6, 31.95}, {6.1, 31.95}, {6.15, 32.5}, {5.9, 32.75}, {5.55, 33.2}}, 32, TR);
  scales(m, x, z, 33.1, 5.55, 12.6, egg, 30, 56, DM, 5); lantern(m, x, z, 45.0, .98, 4.2, 2.6, 8); cross(m, x, z, 52.1, 1.5);
}
inline void greatDome(MB& m, double cx, double cz) {
  for (int i = 0; i < 4; i++) { const Fr f = spoke(cx, cz, i * M_PI / 2, 11.3); flat(m, f, -11.3, 11.3, 18, 34.2, 0, ST); course(m, f, -11.3, 11.3, 33.6, cornice(1.0, .7), TR, 1, 1); corbelRow(m, f, -11.3, 11.3, 32.9, 1.1, .7, .5); }
  slopes(m, cx - 11.6, cx + 11.6, cz - 11.6, cz + 11.6, 34.6, 35.6, 2, 2, 2, 2, RF, surfaceTag("tile")); turned(m, cx, cz, {{11.2, 34.6}, {11.2, 36.6}, {10.95, 36.9}}, 40, ST);
  drum(m, cx, cz, 10.85, 20, 36.8, 45.2, 1, 1.75, 38.0, 6.2, &GL, .7, M_PI / 20, .27); corbels(m, cx, cz, 10.7, 44.5, 80, .3, .9, .6); turned(m, cx, cz, {{10.7, 45.1}, {11.55, 45.4}, {11.65, 45.9}, {11.3, 46.0}, {10.5, 47.2}}, 48, TR);   // the arcade, its corbels, the sloped shelf
  drum(m, cx, cz, 10.6, 20, 47.1, 50.0, 3, .62, 47.9, 1.45, nullptr, .4, M_PI / 20, .2); corbels(m, cx, cz, 10.5, 49.6, 80, .26, .5, .4); turned(m, cx, cz, {{10.4, 50.0}, {11.05, 50.0}, {11.15, 50.5}, {10.6, 50.8}}, 48, TR);   // the gallery of little triple arches
  scales(m, cx, cz, 50.6, 10.45, 20.0, egg, 44, 96, DM, 5); lantern(m, cx, cz, 70.4, 2.0, 5.9, 5.0, 10, 1.42); cross(m, cx, cz, 82.0, 2.9);
}

inline void porch(MB& m, double fl) {
  const double zw = -42.2 - SC_PORCH_OUT, zf = zw - 5.2; const Fr F{0, zf, 0, -1}, W{0, zw, 0, -1};
  for (int i = 0; i < 10; i += lv() == 2 ? 9 : lv() ? 3 : 1) slab(m, F, -9.6 - .1 * i, 9.6 + .1 * i, std::min(-.5, fl - 3 - .16 * i), std::max(-.4, fl - .16 * i), 0, .5 + .34 * i, DK);   // the steps
  // three arches one can look into, on piers with colonnettes
  for (int i = -1; i <= 1; i++) { const double t = i * 5.4; bay(m, F, t - 2.7, t + 2.7, fl, 9.6, {t, 4.0, fl, 8.3 - fl, true}, ST, nullptr, .95, 0, 0, 12); archi(m, F, t, 6.3, 2.0, 2.42, .16, TR, true, 12); archi(m, F, t, 6.3, 2.5, 2.66, .26, TR, false, 12); }
  for (double t : {-8.1, -2.7, 2.7, 8.1}) { for (double s : {-.34, .34}) col(m, F, t + s, .22, fl, 6.2, .19, TR); slab(m, F, t - .72, t + .72, 6.2, 6.55, 0, .5, TR); }
  { const Fr in{0, zf + .95, 0, 1}; if (lv() != 2) for (int i = -1; i <= 1; i++) bay(m, in, i * 5.4 - 2.7, i * 5.4 + 2.7, fl, 9.6, {i * 5.4, 4.0, fl, 8.3 - fl, true}, ST, nullptr, .02, 0, 0, 12); m.quad({{{-8.2, 9.3, zf}, {8.2, 9.3, zf}, {8.2, 9.3, zw}, {-8.2, 9.3, zw}}}, {0, -1, 0}, UVQ, ST, 0); m.quad({{{-8.4, fl, zf}, {8.4, fl, zf}, {8.4, fl, zw + .5}, {-8.4, fl, zw + .5}}}, {0, 1, 0}, UVQ, DK, 0); }
  for (double s : {-1.0, 1.0}) { const Fr f{s * 8.2, (zf + zw) / 2, s, 0}, g{s * 8.1, (zf + zw) / 2, -s, 0}; bay(m, f, -2.6, 2.6, 0, 9.6, {0, 2.8, fl, 6.6, true}, ST, nullptr, .1); if (lv() != 2) bay(m, g, -2.6, 2.6, fl, 9.6, {0, 2.8, fl, 6.6, true}, ST, nullptr, .1); }
  for (int i = -1; i <= 1; i++) { const double t = i * 5.4, w = i ? 2.5 : 3.0; bay(m, W, t - 2.7, t + 2.7, fl, 9.4, {t, w, fl, 6.9 - fl, true}, ST, &DOOR, .45, 0, surfaceTag("metal"), 10); archi(m, W, t, 6.9 - w / 2, w / 2, w / 2 + .3, .16, TR, false, 10); slab(m, W, t - w / 2, t + w / 2, 5.0, 5.3, -.45, -.2, TR); for (double s : {-1.0, 1.0}) for (double y : {.3, 1.7, 3.1}) slab(m, W, t + s * w * .25 - w * .17, t + s * w * .25 + w * .17, fl + y * .9, fl + y * .9 + 1.0, -.45, -.38, shade(DOOR, 1.25), surfaceTag("metal"), false); }
  // the frieze and the balustrade over it
  flat(m, F, -8.6, 8.6, 9.6, 11.5, .3, ST); slab(m, F, -8.6, 8.6, 9.4, 9.7, 0, .42, TR); slab(m, F, -8.0, 8.0, 10.0, 10.9, .3, .36, DK); corbelRow(m, F.move(0, .3), -8.6, 8.6, 11.0, .75, .5, .32); course(m, F.move(0, .3), -8.6, 8.6, 11.4, cornice(.7, .5), TR, 1, 1); balus(m, F, -7.7, 7.7, 12.1, 1.05, .25, TR, 3.1, .33); for (double s : {-1.0, 1.0}) { const Fr f{s * 8.6, (zf + zw) / 2, s, 0}; flat(m, f, -2.9, 2.9, 9.6, 12.1, 0, ST); }
  m.quad({{{-8.6, 12.1, zf - .3}, {8.6, 12.1, zf - .3}, {8.6, 12.1, zw}, {-8.6, 12.1, zw}}}, {0, 1, 0}, UVQ, RF, 0);
  // Saint Louis and Joan of Arc in green bronze on their piers: near by the photo-made statues stand on them (paris-statues-img2glb.json, attached to the church; statues_port.cpp sets PHOTO_RIDERS), these are for afar, or where those are missing
  for (double s : {-1.0, 1.0}) { const double x = s * 9.4, z = zf + 1.2; for (int k = 0; k < 4; k++) { const Fr f = spoke(x, z, k * M_PI / 2, k % 2 ? 1.05 : 2.0); const double w = k % 2 ? 2.0 : 1.05; flat(m, f, -w, w, 0, 13.6, 0, ST); slab(m, f, -w * .62, w * .62, 2.6, 8.6, 0, .09, TR); course(m, f, -w, w, 9.2, string_(.4, .2), TR, 1, 1); course(m, f, -w, w, 12.6, cornice(1.0, .42), TR, 1, 1); flat(m, f, -w * .86, w * .86, 13.6, 14.5, k % 2 ? -.15 : -.28, TR); }
    m.quad({{{x - 1.4, 13.6, z - 2.3}, {x + 1.4, 13.6, z - 2.3}, {x + 1.4, 13.6, z + 2.3}, {x - 1.4, 13.6, z + 2.3}}}, {0, 1, 0}, UVQ, TR, 0); box(m, x, 14.56, z, .75, .1, 1.62, BZ, surfaceTag("copper")); if (lv() || !PHOTO_RIDERS) stamp(m, rider(s < 0 ? 1 : 0, BZ, surfaceTag("copper")), x, 14.65, z, M_PI, 1.5); }
}
/** the front over the porch: three great arches, the gable with Christ in his shrine, the two turrets */
inline void front(MB& m) {
  const double zw = -42.2 - SC_PORCH_OUT; const Fr W{0, zw, 0, -1}; const double top = 24.0;
  auto big = [&](double t, double a, double b, double w, double sill, double head, double ww, double wh) { bay(m, W, a, b, 9.4, top, {t, w, sill, head - sill, true}, ST, nullptr, .85, 0, 0, 14); const Fr B = W.move(0, -.85); bay(m, B, t - w / 2 - .05, t + w / 2 + .05, sill, head + .1, {t, ww, sill + 1.1, wh, true}, ST, &GL, .5); archi(m, B, t, sill + 1.1 + wh - ww / 2, ww / 2, ww / 2 + .3, .14, TR); const double sp = head - w / 2; archi(m, W, t, sp, w / 2, w / 2 + .42, .2, TR, true, 14); archi(m, W, t, sp, w / 2 + .5, w / 2 + .66, .3, TR, false, 14); for (double s : {-1.0, 1.0}) { col(m, W, t + s * (w / 2 - .3), -.35, sill, sp, .22, TR); col(m, W, t + s * (w / 2 + .35), .1, sill, sp, .24, TR); slab(m, W, t + s * (w / 2 + .05) - .75, t + s * (w / 2 + .05) + .75, sp, sp + .3, 0, .36, TR); } };
  big(0, -3.2, 3.2, 4.3, 12.8, 22.4, 1.9, 6.2); for (double s : {-1.0, 1.0}) big(s * 5.7, std::min(s * 3.2, s * 8.2), std::max(s * 3.2, s * 8.2), 3.3, 12.8, 21.0, 1.3, 4.6);
  for (double s : {-1.0, 1.0}) flat(m, W, std::min(s * 8.2, s * 10.6), std::max(s * 8.2, s * 10.6), 0, 24.6, 0, ST);
  flat(m, W, -10.6, 10.6, top, 24.6, 0, ST); corbelRow(m, W, -8.3, 8.3, 23.3, .8, .7, .45); course(m, W, -10.6, 10.6, 24.0, cornice(.8, .75), TR); slab(m, W, -8.3, 8.3, 22.9, 23.05, 0, .1, TR);
  // the gable: a stepped arcade climbs under its copings
  q4(m, W, {-10.6, 24.6, 0}, {10.6, 24.6, 0}, {0, 33.6, 0}, {0, 33.6, 0}, {0, 0, 1}, ST);
  for (double s : {-1.0, 1.0}) { const V3 a = W.at(s * 10.9, 24.7, .12), b = W.at(0, 33.95, .12); beam(m, a, b, .42, TR, .26); const V3 c = W.at(s * 9.8, 24.75, .06), d = W.at(0, 33.0, .06); beam(m, c, d, .2, TR, .14); for (int i = 0; i < 6; i++) { const double t = s * (2.9 + i * 1.05), y = 24.6 + (1 - std::fabs(t) / 10.6) * 9 - 1.75; if (y - .2 < 24.8) break; course(m, W, t - .2, t + .2, y + .55, {{0, 0}, {.3, .2}, {.55, .3}, {.55, 0}}, TR); } slab(m, W, s * 5.2 - 1.5, s * 5.2 + 1.5, 25.4, 26.7, 0, .1, TR); }
  { const Fr S = W.move(0, .55); bay(m, S, -2.1, 2.1, 24.7, 33.2, {0, 2.7, 26.0, 6.2, true}, ST, &DK, 1.1, 0, 0, 12); for (double s : {-1.0, 1.0}) { q4(m, S, {s * 2.1, 24.7, 0}, {s * 2.1, 33.2, 0}, {s * 2.1, 33.2, -2.6}, {s * 2.1, 24.7, -2.6}, {s, 0, 0}, ST); col(m, S, s * 1.72, .12, 26.0, 30.85, .2, TR); } archi(m, S, 0, 30.85, 1.35, 1.75, .2, TR, true, 12); course(m, S, -2.1, 2.1, 25.4, string_(.5, .3), TR, 1, 1); course(m, S, -2.1, 2.1, 32.9, cornice(.5, .4), TR, 1, 1); pedi(m, S, -2.5, 2.5, 33.55, 1.9, .4, TR); for (double s : {-1.0, 1.0}) q4(m, S, {s * 2.5, 33.5, .35}, {s * 2.5, 33.5, -2.6}, {0, 35.5, -2.6}, {0, 35.5, .35}, {s * 2, 2.5, 0}, RF, surfaceTag("tile"));
    { const Fr K{S.at(0, 0, -2.6)[0], S.at(0, 0, -2.6)[2], 0, 1}; flat(m, K, -2.1, 2.1, 24.7, 33.5, 0, ST); q4(m, K, {-2.5, 33.5, 0}, {2.5, 33.5, 0}, {0, 35.5, 0}, {0, 35.5, 0}, {0, 0, 1}, ST); }
    const V3 p = S.at(0, 0, -.35); box(m, p[0], 26.35, p[2], .7, .35, .45, TR, 0); stamp(m, person(3, TR), p[0], 26.7, p[2], M_PI, 4.3); const V3 c = S.at(0, 0, .1); cross(m, c[0], c[2], 35.4, 1.5); }
  for (double s : {-1.0, 1.0}) { turret(m, s * 9.6, zw + .55, 0, 29.2, 1.65, 4.4); }
}
inline void campanile(MB& m, double cx, double cz) {
  const double hx = 6.6, hz = 6.3;
  for (int i = 0; i < 4; i++) {
    const double H = i % 2 ? hz : hx; const Fr f = spoke(cx, cz, i * M_PI / 2, i % 2 ? hx : hz); flat(m, f, -H, H, 0, 25.4, 0, ST);
    for (double t : {-2.6, 2.6}) { bay(m, f, t < 0 ? -H : 0, t < 0 ? 0 : H, 25.4, 34.5, {t, 1.4, 27, 5.4, true}, ST, &GL, .6); archi(m, f, t, 31.7, .7, 1.0, .14, TR); }
    bay(m, f, -H, 0, 34.5, 45, {-1.9, 1.5, 36, 6.4, true}, ST, &VOID, .6); bay(m, f, 0, H, 34.5, 45, {1.9, 1.5, 36, 6.4, true}, ST, &VOID, .6); for (double t : {-1.9, 1.9}) archi(m, f, t, 41.65, .75, 1.1, .14, TR); archi(m, f, 0, 41.65, 3.0, 3.4, .18, TR, false, 14);
    for (double t : {-3.35, 0.0, 3.35}) { const double a = t < -1 ? -H : t - 1.675, b = t > 1 ? H : t + 1.675; bay(m, f, a, b, 45, 55.4, {t, 2.2, 46.4, 8.0, true}, ST, nullptr, .9, 0, 0, 10); archi(m, f, t, 53.3, 1.1, 1.42, .18, TR, true, 10); for (double s : {-1.0, 1.0}) col(m, f, t + s * 1.3, .08, 46.4, 53.2, .17, TR); balus(m, f, t - 1.1, t + 1.1, 46.4, 1.1, -.45, TR, 9, .3); }
    flat(m, Fr{cx, cz, f.nx, f.nz}, -H + 1, H - 1, 45, 55.5, (i % 2 ? hx : hz) - 2.2, VOID); m.quad({{{cx - hx, 46.3, cz - hz}, {cx + hx, 46.3, cz - hz}, {cx + hx, 46.3, cz + hz}, {cx - hx, 46.3, cz + hz}}}, {0, 1, 0}, UVQ, DK, 0);
    for (double y : {24.4, 33.6, 44.4}) course(m, f, -H, H, y, string_(.75, .4), TR, 1, 1); for (double s : {-1.0, 1.0}) { slab(m, f, s * (H - .75) - .75, s * (H - .75) + .75, 0, 55.4, 0, .45, ST); }
    flat(m, f, -H, H, 55.4, 57.0, 0, ST); corbelRow(m, f, -H, H, 55.5, .85, .9, .6); course(m, f, -H, H, 56.3, cornice(1.0, .85), TR, 1, 1); balus(m, f, -H, H, 57.3, 1.2, .3, TR, 3.2, .36);
    turret(m, cx + (i == 0 || i == 1 ? 1 : -1) * (hx - .7), cz + (i == 0 || i == 3 ? 1 : -1) * (hz - .7), 57.3, 62.6, 1.0, 3.0);
  }
  m.quad({{{cx - hx, 57.3, cz - hz}, {cx + hx, 57.3, cz - hz}, {cx + hx, 57.3, cz + hz}, {cx - hx, 57.3, cz + hz}}}, {0, 1, 0}, UVQ, RF, 0);
  drum(m, cx, cz, 5.6, 8, 57.3, 64.9, 2, 1.15, 58.6, 5.2, nullptr, .5, 0, .28); corbels(m, cx, cz, 5.2, 64.2, 32, .28, .7, .5); turned(m, cx, cz, {{5.3, 64.8}, {5.95, 64.8}, {6.0, 65.3}, {5.3, 65.7}}, 32, TR);
  scales(m, cx, cz, 65.5, 5.3, 11.8, egg, 28, 54, DM, 5); lantern(m, cx, cz, 76.6, .95, 3.2, 2.2, 8); cross(m, cx, cz, 82.1, 2.0);
}
/** the outer walls: OSM's outline, an arched window every few metres sunk in it, buttresses at the corners */
constexpr double T0 = -24.4, T1 = -2.9;   // the transept, along the church
inline void walls(MB& m, double fl) {
  Ring p = monuments::ccw(sacre::PLAN); for (P2& q : p) q.z = std::max(q.z, -44.0); const size_t n = p.size(); const double H = 17.2;
  auto piece = [&](const P2 a, const P2 b) {
    const double L = std::hypot(b.x - a.x, b.z - a.z); if (L < .05) return; const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L; const Fr f{(a.x + b.x) / 2, (a.z + b.z) / 2, nx, nz}; const double h = L / 2;
    if (a.z < -43.9 && b.z < -43.9) return;   // behind the front and its porch, which stand further out (SC_PORCH_OUT)
    const bool roseWall = nz < -.9 && L > 8.5 && f.oz < -38; if (lv() == 2) { flat(m, f, -h, h, 0, H, 0, ST); if (roseWall) rose(m, f, 0, 10.6, 2.6); else if (L > 3) { const int k = std::max(1, (int)std::lround(L / 4.4)); const double s = L / k, w = std::min(1.7, s * .42) / 2; for (int j = 0; j < k; j++) { const double t = -h + s * (j + .5); flat(m, f, t - w, t + w, 7.6, 13.2, .1, GL); } } if (L > 1.5) course(m, f, -h, h, 16.1, cornice(1.1, .75), TR, .3, .3); return; }
    course(m, f, -h, h, 0, {{0, .0}, {0, .35}, {fl + .9, .35}, {fl + 1.2, .12}, {fl + 1.2, 0}}, DK, .3, .3);
    if (roseWall) { bay(m, f, -h, h, 0, H, {0, 7.4, 4.6, 9.8, true}, ST, &ST, .9, 0, 0, 16); archi(m, f, 0, 10.7, 3.7, 4.25, .22, TR, true, 16); archi(m, f, 0, 10.7, 4.3, 4.5, .32, TR, false, 16); rose(m, f.move(0, -.88), 0, 10.6, 2.35); for (double t : {-2.4, 0.0, 2.4}) { const Fr g = f.move(0, -.88); slab(m, g, t - .5, t + .5, 5.2, 7.2, 0, .04, VOID); archi(m, g, t, 7.2, .5, .72, .1, TR, false, 6); } }
    else if (L > 3) { const int k = std::max(1, (int)std::lround(L / 4.4)); const double s = L / k; for (int j = 0; j < k; j++) { const double t = -h + s * (j + .5); const double w = std::min(1.7, s * .42); bay(m, f, t - s / 2, t + s / 2, 0, 6.0, {t, w * .8, fl + 1.7, 2.4, true}, ST, &VOID, .5, 0, 0, 6); bay(m, f, t - s / 2, t + s / 2, 6.0, H, {t, w, 7.6, 6.0, true}, ST, &GL, .55); archi(m, f, t, 13.6 - w / 2, w / 2, w / 2 + .32, .16, TR); archi(m, f, t, 13.6 - w / 2, s * .38, s * .38 + .2, .12, TR, false); for (double q : {-1.0, 1.0}) col(m, f, t + q * (w / 2 + .22), .04, 7.6, 13.6 - w / 2, .13, TR); if (k > 1 && j) { slab(m, f, t - s / 2 - .45, t - s / 2 + .45, 0, 13.8, 0, .6, ST); q4(m, f, {t - s / 2 - .45, 13.8, .6}, {t - s / 2 + .45, 13.8, .6}, {t - s / 2 + .45, 15.0, 0}, {t - s / 2 - .45, 15.0, 0}, {0, .5, 1}, TR); } } }
    else flat(m, f, -h, h, 0, H, 0, ST);
    course(m, f, -h, h, 5.7, string_(.42, .24), TR, .3, .3); if (L > 1.2) corbelRow(m, f, -h, h, 15.5, .8, .7, .45); course(m, f, -h, h, 16.1, cornice(1.1, .75), TR, .3, .3);
  };
  for (size_t i = 0; i < n; i++) {   // (the transept's ends stand in the two long sides: draw() makes them)
    const P2 a = p[i], b = p[(i + 1) % n]; if (std::fabs(a.x) < 24.5 || std::fabs(b.x) < 24.5 || std::fabs(b.z - a.z) < 30) { piece(a, b); continue; }
    const double z0 = b.z > a.z ? T0 : T1, z1 = b.z > a.z ? T1 : T0; auto at = [&](double z) { return P2{a.x + (b.x - a.x) * (z - a.z) / (b.z - a.z), z}; }; piece(a, at(z0)); piece(at(z1), b);
  }
  capPolygon(m, p, H - .1, RF, surfaceTag("tile"));
}
/** a roof along z (or, ax, along x) with a stone ridge, from the eaves up */
inline void gabled(MB& m, bool ax, double c, double hw, double a, double b, double ye, double yr) {
  for (double s : {-1.0, 1.0}) { const V3 p[4] = {ax ? V3{a, ye, c + s * hw} : V3{c + s * hw, ye, a}, ax ? V3{b, ye, c + s * hw} : V3{c + s * hw, ye, b}, ax ? V3{b, yr, c} : V3{c, yr, b}, ax ? V3{a, yr, c} : V3{c, yr, a}}; m.quad({{p[0], p[1], p[2], p[3]}}, ax ? V3{0, hw, s * (yr - ye)} : V3{s * (yr - ye), hw, 0}, UVQ, RF, surfaceTag("tile")); }
  if (ax) beam(m, {a, yr, c}, {b, yr, c}, .22, TR); else beam(m, {c, yr, a}, {c, yr, b}, .22, TR);
}
inline void draw(MB& m, double fl) {
  walls(m, fl); const double zw = -42.2 - SC_PORCH_OUT, tile = surfaceTag("tile");
  // the nave's upper wall and roof
  for (double s : {-1.0, 1.0}) { const Fr f{s * 10.6, 0, s, 0}; auto Z = [&](double z) { return f.tz() * z; }; auto bayAt = [&](double z0, double z1, double w) { const double a = std::min(Z(z0), Z(z1)), b = std::max(Z(z0), Z(z1)), t = (a + b) / 2; bay(m, f, a, b, 0, 24.4, {t, w, 18.4, 4.2, true}, ST, &GL, .5); archi(m, f, t, 22.6 - w / 2, w / 2, w / 2 + .3, .14, TR); corbelRow(m, f, a, b, 22.9, .8, .7, .4); course(m, f, a, b, 23.5, cornice(.9, .6), TR); };
    bayAt(zw, -40, 1.5); bayAt(-40, -36, 1.5); bayAt(-36, -32, 1.5); bayAt(-32, -24, 1.5); bayAt(-4, 5, 1.5); bayAt(5, 10, 1.5); bayAt(10, 15, 1.5); }
  gabled(m, false, 0, 11.2, zw + .1, -24, 24.4, 33.0); gabled(m, false, 0, 11.2, -4, 15, 24.4, 31.0); m.quad({{{-10.6, 24.3, -4}, {10.6, 24.3, -4}, {10.6, 24.3, 15}, {-10.6, 24.3, 15}}}, {0, -1, 0}, UVQ, RF, tile);
  // the choir's round end, and the lean-to roof of the ambulatory about it
  const int N = 13; for (int i = 0; i < N; i++) { const double a = -M_PI / 2 + M_PI * (i + .5) / N, R = 10.6, ap = R * std::cos(M_PI / 2 / N), hw = R * std::sin(M_PI / 2 / N); const Fr f = spoke(0, 15, a, ap); bay(m, f, -hw, hw, 17, 24.4, {0, 1.15, 18.6, 4.0, true}, ST, &GL, .45); archi(m, f, 0, 22.0, .575, .85, .14, TR, false); course(m, f, -hw, hw, 23.5, cornice(.9, .6), TR, .12, .12); corbelRow(m, f, -hw, hw, 22.9, .8, .7, .4); pilaster(m, f, hw - .02, 17, 22.9, .5, .3, TR);
    const double q = (i + 0.0) / N, u = (i + 1.0) / N, A = -M_PI / 2 + M_PI * q, B = -M_PI / 2 + M_PI * u; m.quad({{{std::sin(A) * 11.2, 24.4, 15 + std::cos(A) * 11.2}, {std::sin(B) * 11.2, 24.4, 15 + std::cos(B) * 11.2}, {0, 31, 15}, {0, 31, 15}}}, {std::sin(a) * 6.6, 11.2, std::cos(a) * 6.6}, UVQ, RF, tile);
    m.quad({{{std::sin(A) * 19.4, 17.1, 15.6 + std::cos(A) * 19.4}, {std::sin(B) * 19.4, 17.1, 15.6 + std::cos(B) * 19.4}, {std::sin(B) * 10.5, 19.6, 15 + std::cos(B) * 10.5}, {std::sin(A) * 10.5, 19.6, 15 + std::cos(A) * 10.5}}}, {std::sin(a) * 2.5, 8.9, std::cos(a) * 2.5}, UVQ, RF, tile); }
  // the transept: gabled ends with a great arch, a turret on each shoulder
  const double t0 = T0, t1 = T1, tc = (t0 + t1) / 2, th = (t1 - t0) / 2; gabled(m, true, tc, th + .3, -24.9, 24.9, 25.6, 33.0);
  for (double z : {t0, t1}) { const Fr f{0, z, 0, z < tc ? -1.0 : 1.0}; for (double s : {-1.0, 1.0}) { const double a = std::min(f.tx() * s * 10.6, f.tx() * s * 24.9), b = std::max(f.tx() * s * 10.6, f.tx() * s * 24.9); flat(m, f, a, b, 16, 25.6, 0, ST); course(m, f, a, b, 24.8, cornice(.9, .6), TR); corbelRow(m, f, a, b, 24.2, .8, .7, .4); } }
  for (double s : {-1.0, 1.0}) {
    const Fr f{s * 25.15, tc, s, 0}; bay(m, f, -th, th, 0, 25.6, {0, 7.2, 5.2, 16.6, true}, ST, nullptr, 1.0, 0, 0, 16); archi(m, f, 0, 18.2, 3.6, 4.15, .24, TR, true, 16); archi(m, f, 0, 18.2, 4.3, 4.5, .36, TR, false, 16); const Fr B = f.move(0, -1.0);
    for (double t : {-2.4, 0.0, 2.4}) { bay(m, B, t - 1.2, t + 1.2, 5.2, 14.4, {t, 1.3, 7.0, 6.4 - std::fabs(t) * .3, true}, ST, &GL, .5); archi(m, B, t, 7.0 + 6.4 - std::fabs(t) * .3 - .65, .65, .92, .14, TR); if (t < 2) col(m, B, t + 1.2, .1, 7, 12.6, .16, TR); } flat(m, B, -3.7, 3.7, 14.4, 21.9, 0, ST); rose(m, B, 0, 17.6, 1.9); course(m, B, -3.6, 3.6, 14.3, string_(.4, .22), TR);
    q4(m, f, {-th, 25.6, 0}, {th, 25.6, 0}, {0, 34.0, 0}, {0, 34.0, 0}, {0, 0, 1}, ST); for (double q : {-1.0, 1.0}) beam(m, f.at(q * (th + .2), 25.8, .1), f.at(0, 34.3, .1), .4, TR, .26); course(m, f, -th, th, 24.7, cornice(.9, .6), TR); corbelRow(m, f, -th, th, 24.0, .8, .7, .4); for (int i = -2; i <= 2; i++) { const double y = 26.4, w = 1.0; const Fr g = f.move(0, .02); slab(m, g, i * 1.6 - w / 2, i * 1.6 + w / 2, y, y + 2.4 - std::abs(i) * .5, 0, .03, VOID); archi(m, g, i * 1.6, y + 2.4 - std::abs(i) * .5, w / 2, w / 2 + .2, .14, TR, false, 6); } { const V3 p = f.at(0, 0, -.1); cross(m, p[0], p[2], 34.3, 1.5); }
    for (double z : {-22.9, -4.4}) { const double x = s * 23.6; for (int k = 0; k < 4; k++) { const Fr g = spoke(x, z, k * M_PI / 2, 1.8); flat(m, g, -1.8, 1.8, 0, 23.5, 0, ST); bay(m, g, -1.8, 1.8, 23.5, 28.6, {0, 1.1, 24.6, 3.0, true}, ST, &VOID, .4, 0, 0, 6); archi(m, g, 0, 27.05, .55, .8, .1, TR, false, 6); course(m, g, -1.8, 1.8, 28.0, cornice(.7, .4), TR, 1, 1); course(m, g, -1.8, 1.8, 23.2, string_(.35, .2), TR, 1, 1); q4(m, g, {-2, 28.7, .2}, {2, 28.7, .2}, {0, 31.2, -1.8}, {0, 31.2, -1.8}, {0, 2, 2.5}, RF, tile); } turned(m, x, z, {{.25, 31}, {.32, 31.4}, {.1, 31.7}, {.02, 32.3}}, 8, TR); }
    for (double z : {-34.6, 5.6}) turret(m, s * (z < 0 ? 20.6 : 20.9), z, 0, 25.2, 1.75, 4.6);
  }
  sc::smallDome(m, -14.0, -28.4); sc::smallDome(m, 14.0, -28.4); sc::smallDome(m, -14.4, .6); sc::smallDome(m, 14.4, .6); sc::greatDome(m, -.1, -14.0); sc::front(m); sc::porch(m, fl); sc::campanile(m, -.1, 40.9);
}
}  // namespace sc

inline void hotelDeVilleRich(MeshBuilder& out, const Fit& fit) {
  if (!RICH) { hotelDeVille(out, fit); return; } if (!lv()) LM_LEVELS = 3;
  palaces::fitted(out, fit, hdv::HX, hdv::HZ, [](MeshBuilder& q) { hdv::draw(q); });
}
inline void sacreCoeurRich(MeshBuilder& out, const Fit& fit) {
  if (!RICH) { sacreCoeurFull(out, fit); return; } if (!lv()) LM_LEVELS = 3;
  // the church stands on the parvis, not on the lowest ground round it (surface model: the great cross 83 m over the parvis); feet of walls stay down
  const double lift = fit.groundAt ? scLift(fit.groundAt(0, SC_LIFT_AT)) : 0;
  palaces::fitted(out, fit, sacre::HX, sacre::HZ, [&](MeshBuilder& q) { sc::draw(q, 1.5); for (size_t i = 1; i < q.positions.size(); i += 3) if (q.positions[i] > .02) q.positions[i] += lift; });
}

}  // namespace rich1
}  // namespace geo
