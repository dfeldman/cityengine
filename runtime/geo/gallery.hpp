// gallery.hpp — covered walks under buildings, modelled whole (port only, no TS counterpart): the street wall with its true openings, piers, imposts, archivolts,
// keystones; behind it floor, ceiling, beams or vaults and lanterns; the ends and the corners. Rue de Rivoli and its side streets, the gardens of the Palais-Royal,
// place des Vosges (called from landmarks/paris_lmf2_vosges.hpp). geo/gallery_rows.hpp says where they stand and cuts the ground storeys back; geo/arcades.hpp stays as
// the TS has it (findArcades still finds the raised strips elsewhere).
// Frame: t along the wall, d out of it (negative: into the walk), y up. `body` is always drawn, `fine` near by only.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "landmarks/models.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "gallery_near.hpp"
#include "tune.hpp"

namespace geo {
namespace walks {

enum class Kind { RIVOLI, PALAIS, VOSGES };

TUNE(double, GAL_FLOOR, 0.17);      // the walk's floor over the terrain (buildings stand 0.16 over it)
TUNE(double, GAL_BEAM_W, 0.38);
TUNE(double, GAL_BEAM_H, 0.30);
TUNE(double, GAL_RIVOLI_LAMP, 4.0); // the lantern's foot over the floor
TUNE(double, GAL_PALAIS_LAMP, 3.35);

struct Spec {
  Kind kind = Kind::RIVOLI;
  double bay = 3.2;         // m from pier to pier
  double pier = 0.95;       // the piers are square: width along the street = depth
  double crown = 1.75;      // the arch's crown under the upper storeys' foot
  double rise = 1;          // of half the opening: 1 = round
  double minImpost = 2.4;   // the arch springs at least this far over the floor
  double ceil = 0.24;       // the ceiling under the upper storeys' foot
  int seg = 12;
  V3 stone{0.90, 0.875, 0.81}, plaster{0.92, 0.90, 0.85}, floorA{0.68, 0.65, 0.59}, floorB{0.56, 0.52, 0.47}, iron{0.07, 0.075, 0.075};
};
inline Spec specOf(Kind k) {
  Spec s; s.kind = k;
  if (k == Kind::PALAIS) { s.bay = 3.1; s.pier = 0.92; s.crown = 1.0; s.ceil = 0.30; s.stone = {0.80, 0.765, 0.685}; s.floorA = {0.74, 0.71, 0.65}; s.floorB = {0.57, 0.53, 0.48}; }
  if (k == Kind::VOSGES) { s.bay = 3; s.pier = 0.9; s.crown = 0.85; s.rise = 0.92; s.floorA = {0.66, 0.63, 0.57}; s.floorB = {0.55, 0.51, 0.45}; }
  return s;
}

inline const std::array<V2, 4> GUV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline V3 dim(const V3& c, double k) { return {c[0] * k, c[1] * k, c[2] * k}; }
inline double tagOf(const char* s) { return surfaceTag(s); }

struct Frame {
  double ax = 0, az = 0, ux = 1, uz = 0, nx = 0, nz = 1;
  V3 P(double t, double d, double y) const { return {ax + ux * t + nx * d, y, az + uz * t + nz * d}; }
  V3 N(double st, double sd, double sy) const { return {ux * st + nx * sd, sy, uz * st + nz * sd}; }
};
using DY = std::array<double, 2>;   // a moulding's outline, foot to head: how far out, how high

/** draws in one frame into one mesh */
struct Pen {
  MeshBuilder* mb; const Frame* f; V3 c{1, 1, 1}; double tag = FIXED;
  void q(const V3& a, const V3& b, const V3& c2, const V3& d, const V3& n) const { mb->quad({{a, b, c2, d}}, n, GUV, c, tag); }
  void face(double t0, double t1, double y0, double y1, double d, int s = 1) const { if (t1 - t0 > 1e-3 && y1 - y0 > 1e-3) q(f->P(t0, d, y0), f->P(t1, d, y0), f->P(t1, d, y1), f->P(t0, d, y1), f->N(0, s, 0)); }
  void side(double t, double d0, double d1, double y0, double y1, int s) const { if (y1 - y0 > 1e-3) q(f->P(t, d0, y0), f->P(t, d1, y0), f->P(t, d1, y1), f->P(t, d0, y1), f->N(s, 0, 0)); }
  void flat(double t0, double t1, double d0, double d1, double y, int s) const { q(f->P(t0, d0, y), f->P(t1, d0, y), f->P(t1, d1, y), f->P(t0, d1, y), V3{0, (double)s, 0}); }
  /** faces: 1 front 2 back 4 the t0 side 8 the t1 side 16 top 32 underside */
  void box(double t0, double t1, double d0, double d1, double y0, double y1, int faces = 63) const {
    if (faces & 1) face(t0, t1, y0, y1, d1, 1);
    if (faces & 2) face(t0, t1, y0, y1, d0, -1);
    if (faces & 4) side(t0, d0, d1, y0, y1, -1);
    if (faces & 8) side(t1, d0, d1, y0, y1, 1);
    if (faces & 16) flat(t0, t1, d0, d1, y1, 1);
    if (faces & 32) flat(t0, t1, d0, d1, y0, -1);
  }
  /** a moulding along the wall at depth `at`, standing out on side s; m0, m1: how each end runs on per metre it stands out (1: round an outer corner, -1: into an inner one, 0: cut) */
  void run(double t0, double t1, double at, int s, const std::vector<DY>& o, double y, double m0 = 0, double m1 = 0) const {
    for (size_t i = 0; i + 1 < o.size(); i++) {
      const double a = o[i][0], b = o[i + 1][0], ya = y + o[i][1], yb = y + o[i + 1][1], l = std::hypot(b - a, yb - ya); if (l < 1e-6) continue;
      q(f->P(t0 - m0 * a, at + s * a, ya), f->P(t1 + m1 * a, at + s * a, ya), f->P(t1 + m1 * b, at + s * b, yb), f->P(t0 - m0 * b, at + s * b, yb), f->N(0, s * (yb - ya) / l, (a - b) / l));
      if (m0 == 0) q(f->P(t0, at, ya), f->P(t0, at + s * a, ya), f->P(t0, at + s * b, yb), f->P(t0, at, yb), f->N(-1, 0, 0));
      if (m1 == 0) q(f->P(t1, at, ya), f->P(t1, at + s * a, ya), f->P(t1, at + s * b, yb), f->P(t1, at, yb), f->N(1, 0, 0));
    }
  }
  /** the same round all four sides of a pier */
  void ring(double t0, double t1, double d0, double d1, const std::vector<DY>& o, double y) const {
    for (size_t i = 0; i + 1 < o.size(); i++) {
      const double a = o[i][0], b = o[i + 1][0], ya = y + o[i][1], yb = y + o[i + 1][1], l = std::hypot(b - a, yb - ya); if (l < 1e-6) continue;
      const double no = (yb - ya) / l, nu = (a - b) / l;
      q(f->P(t0 - a, d1 + a, ya), f->P(t1 + a, d1 + a, ya), f->P(t1 + b, d1 + b, yb), f->P(t0 - b, d1 + b, yb), f->N(0, no, nu));
      q(f->P(t0 - a, d0 - a, ya), f->P(t1 + a, d0 - a, ya), f->P(t1 + b, d0 - b, yb), f->P(t0 - b, d0 - b, yb), f->N(0, -no, nu));
      q(f->P(t0 - a, d0 - a, ya), f->P(t0 - a, d1 + a, ya), f->P(t0 - b, d1 + b, yb), f->P(t0 - b, d0 - b, yb), f->N(-no, 0, nu));
      q(f->P(t1 + a, d0 - a, ya), f->P(t1 + a, d1 + a, ya), f->P(t1 + b, d1 + b, yb), f->P(t1 + b, d0 - b, yb), f->N(no, 0, nu));
    }
  }
};

/** a lantern's light: x, z, over the ground, reach (rows: LampLight) */
struct Light { double x, z, h, r; };
struct Pier { double t0 = 0, t1 = 0; bool draw = true, closeL = false, closeR = false; };
struct Out { MeshBuilder* body; MeshBuilder* fine; std::vector<Light>* lights; };
TUNE(double, GAL_NIGHT_OUT, 0.30);   // how bright the arches' street side and the walk's inside are at night, of a monument's foot (landmarks/floodlights.hpp says how it is written)
TUNE(double, GAL_NIGHT_IN, 0.16);
/** the night's light on what was drawn since `from` for the front f: the lanterns inside, little outside */
inline void nightLight(MeshBuilder& m, size_t from, const Frame& f, double out = GAL_NIGHT_OUT) {
  if (m.uvs.size() < m.vertexCount() * 2) m.uvs.resize(m.vertexCount() * 2, 0);
  for (size_t i = from; i < m.vertexCount(); i++) { if (m.colors[i * 4 + 3] == EMIT) continue; const double d = (m.positions[i * 3] - f.ax) * f.nx + (m.positions[i * 3 + 2] - f.az) * f.nz, up = std::fabs(m.normals[i * 3 + 1]), o = m.normals[i * 3] * f.nx + m.normals[i * 3 + 2] * f.nz;
    m.uvs[i * 2] = -7020; m.uvs[i * 2 + 1] = d > -0.2 && o > -0.3 ? out : GAL_NIGHT_IN * (1 + 2.2 * up); }
}
using Ground = std::function<double(double t, double d)>;
using Mine = std::function<bool(double t, double d)>;

inline const std::vector<DY> PLINTH{{0.05, 0}, {0.05, 0.62}, {0.0, 0.68}}, IMPOST{{0.0, -0.36}, {0.045, -0.32}, {0.045, -0.20}, {0.13, -0.09}, {0.13, 0.0}, {0.0, 0.01}};

/** the street wall between its piers: outer face at d = 0, thick `D`; yOut, yIn: where its two faces end; impost, rise0: where the arches spring and how high they go */
inline void archWall(const Out& o, const Frame& f, const Spec& s, const std::vector<Pier>& piers, double D, double impost, double rise0, double yOut, double yIn, const Ground& ground, const Mine& mine) {
  const double tag = tagOf("ashlar"); Pen p{o.body, &f, s.stone, tag}; const bool vosges = s.kind == Kind::VOSGES;
  const V3 brick{0.56, 0.27, 0.19}; const double brickTag = tagOf("brick"); const V3 in = s.kind == Kind::VOSGES ? s.plaster : dim(s.stone, 0.97);
  const auto spandrel = [&](double t0, double t1, double y0a, double y0b, bool overPier) {
    (void)overPier; p.c = vosges ? brick : s.stone; p.tag = vosges ? brickTag : tag;
    p.q(f.P(t0, 0, y0a), f.P(t1, 0, y0b), f.P(t1, 0, yOut), f.P(t0, 0, yOut), f.N(0, 1, 0));
    p.c = in; p.tag = tag; p.q(f.P(t0, -D, y0a), f.P(t1, -D, y0b), f.P(t1, -D, yIn), f.P(t0, -D, yIn), f.N(0, -1, 0));
  };
  for (const Pier& w : piers) {
    if (!w.draw || !mine((w.t0 + w.t1) / 2, -D / 2)) continue;
    const double g = ground((w.t0 + w.t1) / 2, -D / 2) - 0.35, base = g + 0.35;
    p.c = s.stone; p.tag = tag;
    p.face(w.t0, w.t1, g, impost, 0, 1); p.face(w.t0, w.t1, g, impost, -D, -1);
    p.side(w.t0, -D, 0, g, w.closeL ? yOut : impost, -1); p.side(w.t1, -D, 0, g, w.closeR ? yOut : impost, 1);
    spandrel(w.t0, w.t1, impost, impost, true);
    p.c = dim(s.stone, 0.96); std::vector<DY> pl = PLINTH; pl[0][1] = -0.35; p.ring(w.t0, w.t1, -D, 0, pl, base);
    p.c = dim(s.stone, 1.03); p.ring(w.t0, w.t1, -D, 0, IMPOST, impost);
  }
  for (size_t k = 1; k < piers.size(); k++) {
    const double tL = piers[k - 1].t1, tR = piers[k].t0, hs = (tR - tL) / 2, tm = (tL + tR) / 2; if (hs < 0.3 || !mine(tm, -D / 2)) continue;
    const double rise = std::min(hs * s.rise, rise0), R = (hs * hs + rise * rise) / (2 * rise), cy = impost + rise - R, th = std::asin(std::min(1.0, hs / R)) * (rise > hs ? 1 : 1);
    const double aw = std::min(0.26, (yOut - impost - rise) * 0.4), out = 0.055; std::vector<std::array<double, 4>> a;
    for (int i = 0; i <= s.seg; i++) { const double ph = -th + 2 * th * i / s.seg; a.push_back({tm + R * std::sin(ph), cy + R * std::cos(ph), std::sin(ph), std::cos(ph)}); }
    a[0][0] = tL; a[0][1] = impost; a[(size_t)s.seg][0] = tR; a[(size_t)s.seg][1] = impost;
    for (int i = 0; i < s.seg; i++) {
      const auto &u = a[(size_t)i], &v = a[(size_t)i + 1]; const double sm = (u[2] + v[2]) / 2, cm = (u[3] + v[3]) / 2, half = std::hypot(sm, cm);
      spandrel(u[0], v[0], u[1], v[1], false);
      p.c = dim(s.stone, 0.98); p.tag = tag; p.q(f.P(u[0], out, u[1]), f.P(v[0], out, v[1]), f.P(v[0], -D, v[1]), f.P(u[0], -D, u[1]), f.N(-sm / half, 0, -cm / half));
      // the archivolt: a band of dressed stone round the opening, a little proud (place des Vosges: stone and brick by turns)
      if (vosges && i % 2 && i != s.seg / 2) { p.c = brick; p.tag = brickTag; } else p.c = dim(s.stone, 1.04);
      const auto P2 = [&](const std::array<double, 4>& e, double r, double d) { return f.P(e[0] + e[2] * r, d, e[1] + e[3] * r); };
      p.q(P2(u, 0, out), P2(v, 0, out), P2(v, aw, out), P2(u, aw, out), f.N(0, 1, 0));
      p.q(P2(u, aw, out), P2(v, aw, out), P2(v, aw, 0), P2(u, aw, 0), f.N(sm / half, 0, cm / half));
    }
    // the keystone
    const double yk = impost + rise - 0.03, yt = std::min(yOut - 0.42, yk + aw + 0.2), w0 = 0.12, w1 = 0.17, kd = 0.13; p.c = dim(s.stone, 1.05); p.tag = tag;
    if (yt > yk + 0.15) {
      p.q(f.P(tm - w0, kd, yk), f.P(tm + w0, kd, yk), f.P(tm + w1, kd, yt), f.P(tm - w1, kd, yt), f.N(0, 1, 0));
      p.q(f.P(tm - w0, 0, yk), f.P(tm - w0, kd, yk), f.P(tm - w1, kd, yt), f.P(tm - w1, 0, yt), f.N(-1, 0, 0)); p.q(f.P(tm + w0, 0, yk), f.P(tm + w0, kd, yk), f.P(tm + w1, kd, yt), f.P(tm + w1, 0, yt), f.N(1, 0, 0));
      p.flat(tm - w0, tm + w0, 0, kd, yk, -1); p.flat(tm - w1, tm + w1, 0, kd, yt, 1);
    }
  }
}

/** a hanging lantern, six panes in an iron cage under a small dome; its foot at y */
constexpr double LANTERN_H = 1.02;
inline void lantern(const Out& o, double x, double y, double z, double k, const V3& iron) {
  LatheOpts hard; hard.hard = true; const auto L = [&](MeshBuilder& m, LatheProfile p, int n, const V3& c, double tag) { for (auto& q : p) { q.first *= k; q.second = y + q.second * k; } lathe(m, x, z, p, n, c, tag, hard); };
  L(*o.body, {{0.0, 0.0}, {0.03, 0.02}, {0.15, 0.07}, {0.16, 0.10}}, 6, iron, FIXED); L(*o.body, {{0.145, 0.10}, {0.205, 0.62}}, 6, {0.95, 0.88, 0.72}, EMIT);
  L(*o.body, {{0.215, 0.61}, {0.26, 0.64}, {0.26, 0.67}, {0.17, 0.78}, {0.08, 0.85}, {0.09, 0.90}, {0.02, 0.96}, {0.02, 1.02}}, 6, iron, FIXED);
  for (int i = 0; i < 6; i++) { const double a = i * M_PI / 3, s = std::sin(a), c = std::cos(a); tube(*o.fine, {{x + s * 0.15 * k, y + 0.09 * k, z + c * 0.15 * k}, {x + s * 0.212 * k, y + 0.63 * k, z + c * 0.212 * k}}, {0.012 * k}, 3, iron); }
}

/** one bay of the walk, t0 to t1 between the piers' middles, from the wall's inner face back to -depth. beamL/R: a beam stands on that line */
inline void interior(const Out& o, const Frame& f, const Spec& s, double t0, double t1, double D, double depth, double yc, const Ground& ground, bool beamL, bool beamR, bool lamp, bool lit, int k, double backTo = 1e9) {
  const double w = t1 - t0, tm = (t0 + t1) / 2, dm = -(D + depth) / 2, back = -depth - 0.06; Pen b{o.body, &f, s.floorA, tagOf("granite")}, n{o.fine, &f, s.floorA, tagOf("granite")};
  // the floor follows the ground
  const auto fy = [&](double t, double d) { return ground(t, d) + GAL_FLOOR; };
  const auto slab = [&](Pen& p, double a0, double a1, double d0, double d1, double up) { p.q(f.P(a0, d0, fy(a0, d0) + up), f.P(a1, d0, fy(a1, d0) + up), f.P(a1, d1, fy(a1, d1) + up), f.P(a0, d1, fy(a0, d1) + up), {0, 1, 0}); };
  slab(b, t0, t1, back, 0.03, 0); b.c = dim(s.floorA, 0.8); b.q(f.P(t0, 0.03, fy(t0, 0) - 0.3), f.P(t1, 0.03, fy(t1, 0) - 0.3), f.P(t1, 0.03, fy(t1, 0)), f.P(t0, 0.03, fy(t0, 0)), f.N(0, 1, 0));
  const double band = 0.32, i0 = -D - 0.04, i1 = -depth + 0.02, up = 0.02;   // (a darker border along both walls and over from pier to pier, squares or lozenges between)
  n.c = s.floorB; slab(n, t0, t1, i0 - band, i0, up); slab(n, t0, t1, i1, i1 + band, up); slab(n, t0, t0 + band / 2, i1 + band, i0 - band, up); slab(n, t1 - band / 2, t1, i1 + band, i0 - band, up);
  { const double a0 = t0 + band / 2, a1 = t1 - band / 2, d0 = i1 + band, d1 = i0 - band; const int nt = 4, nd = std::max(1, (int)std::lround((d1 - d0) / ((a1 - a0) / nt)));
    for (int i = 0; i < nt; i++) for (int j = 0; j < nd; j++) { const bool dark = (i + j) % 2; n.c = dark ? dim(s.floorA, 0.84) : dim(s.floorA, 1.10); slab(n, a0 + (a1 - a0) * i / nt, a0 + (a1 - a0) * (i + 1) / nt, d0 + (d1 - d0) * j / nd, d0 + (d1 - d0) * (j + 1) / nd, up); } }
  b.c = s.plaster; b.tag = tagOf("stucco"); n.c = s.plaster; n.tag = b.tag;
  if (s.kind == Kind::VOSGES) {
    // a groined vault: a barrel along the walk met by one from every arch; brick, its groins and the arches between the bays in stone
    const double in = -D, dh = (in - (-depth)) / 2, dc = (in - depth) / 2, hv = std::min(1.35, dh); const int nt = 8, nd = 8; const double foot = yc - hv, wt = w / 2;
    const auto h = [&](double t, double d) { const double a = std::min(1.0, std::fabs(t - tm) / wt), e = std::min(1.0, std::fabs(d - dc) / dh); return foot + hv * std::max(std::sqrt(std::max(0.0, 1 - a * a)), std::sqrt(std::max(0.0, 1 - e * e))); };
    const auto at = [&](int i, int n_) { return std::sin((i - n_ / 2.0) / (n_ / 2.0) * M_PI / 2); };   // (finer at the foot, where it bends)
    b.c = {0.58, 0.34, 0.26}; b.tag = tagOf("brick");
    for (int i = 0; i < nt; i++) for (int j = 0; j < nd; j++) {
      const double ta = tm + wt * at(i, nt), tb = tm + wt * at(i + 1, nt), da = dc + dh * at(j, nd), db = dc + dh * at(j + 1, nd); const V3 A = f.P(ta, da, h(ta, da)), B = f.P(tb, da, h(tb, da)), C = f.P(tb, db, h(tb, db)), E = f.P(ta, db, h(ta, db));
      const double x1 = C[0] - A[0], y1 = C[1] - A[1], z1 = C[2] - A[2], x2 = E[0] - B[0], y2 = E[1] - B[1], z2 = E[2] - B[2]; V3 m{y1 * z2 - z1 * y2, z1 * x2 - x1 * z2, x1 * y2 - y1 * x2}; const double l = std::sqrt(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]) * (m[1] > 0 ? -1 : 1);
      if (std::fabs(l) > 1e-9) b.q(A, B, C, E, {m[0] / l, m[1] / l, m[2] / l});
    }
    for (int g = 0; g < 2; g++) { std::vector<V3> path; for (int i = 0; i <= 10; i++) { const double a = at(i, 10), t = tm + wt * a, d = dc + dh * a * (g ? 1 : -1); path.push_back(f.P(t, d, h(t, d) - 0.01)); } tube(*o.fine, path, {0.07}, 4, s.stone, tagOf("ashlar")); }
    b.c = s.stone; b.tag = tagOf("ashlar");
    if (beamL || k == 0) for (int i = 0; i < 8; i++) { const double a = at(i, 8), e = at(i + 1, 8), r = 0.86; const auto Q = [&](double q_, double z, double kk) { return f.P(t0 + z, dc + dh * q_ * kk, foot + hv * kk * std::sqrt(std::max(0.0, 1 - q_ * q_))); };   // the arch over the walk between two bays
      const double m = (a + e) / 2; b.q(Q(a, -0.2, r), Q(e, -0.2, r), Q(e, 0.2, r), Q(a, 0.2, r), f.N(0, -m, -std::sqrt(1 - m * m))); for (int z : {-1, 1}) b.q(Q(a, 0.2 * z, r), Q(e, 0.2 * z, r), Q(e, 0.2 * z, 1.02), Q(a, 0.2 * z, 1.02), f.N(z, 0, 0)); }
    n.c = s.stone; n.tag = tagOf("ashlar"); n.box(t0 - 0.24, t0 + 0.24, -depth, -depth + 0.36, foot - 0.28, foot + 0.05, 1 | 4 | 8 | 32);
  } else {
    b.flat(t0, t1, back, -D + 0.02, yc, -1);
    const double bw = GAL_BEAM_W / 2, bh = GAL_BEAM_H, a0 = t0 + (beamL ? bw : 0), a1 = t1 - (beamR ? bw : 0); const V3 pale = dim(s.plaster, 1.02); n.c = pale;
    if (beamL) { b.c = pale; b.box(t0 - bw, t0 + bw, back, -D + 0.02, yc - bh, yc, 4 | 8 | 32); n.box(t0 - bw - 0.03, t0 + bw + 0.03, -depth, -depth + 0.2, yc - bh - 0.32, yc - bh, 1 | 4 | 8 | 32); n.box(t0 - bw + 0.05, t0 + bw - 0.05, -depth + 0.2, -depth + 0.34, yc - bh - 0.14, yc - bh, 1 | 4 | 8 | 32); }
    const std::vector<DY> crown{{0.0, -0.24}, {0.05, -0.22}, {0.06, -0.13}, {0.17, -0.05}, {0.17, 0.0}};
    if (D > 0.1) n.run(a0, a1, -D, -1, crown, yc, 1e-9, 1e-9);
    if (const double a2 = std::min(a1, backTo); a2 > a0 + 0.05) n.run(a0, a2, -depth, 1, crown, yc, 1e-9, 1e-9);
    // a moulded frame on the plaster; the Palais-Royal has a second, a sunk panel with a rose
    const auto frame = [&](double in, double fw, double h) { const double t2 = a0 + in, t3 = a1 - in, e0 = -depth + 0.1 + in, e1 = -D - 0.1 - in; if (t3 - t2 < 0.5 || e1 - e0 < 0.5) return;
      n.box(t2, t3, e0, e0 + fw, yc - h, yc, 1 | 2 | 32); n.box(t2, t3, e1 - fw, e1, yc - h, yc, 1 | 2 | 32); n.box(t2, t2 + fw, e0 + fw, e1 - fw, yc - h, yc, 4 | 8 | 32); n.box(t3 - fw, t3, e0 + fw, e1 - fw, yc - h, yc, 4 | 8 | 32); };
    frame(0.32, 0.10, 0.05); if (s.kind == Kind::PALAIS) frame(0.56, 0.05, 0.03);
    const V3 c = f.P(tm, dm, 0); lathe(*o.fine, c[0], c[2], {{0.02, yc - 0.09}, {0.16, yc - 0.07}, {0.30, yc - 0.02}, {0.32, yc}}, 10, pale, b.tag);
  }
  if (lamp) {
    const V3 c = f.P(tm, dm, 0); const double g = fy(tm, dm), sc = s.kind == Kind::PALAIS ? 0.82 : 0.78, y = std::min(g + (s.kind == Kind::RIVOLI ? GAL_RIVOLI_LAMP : GAL_PALAIS_LAMP), yc - LANTERN_H * sc - 0.25);
    tube(*o.body, {{c[0], y + LANTERN_H * sc - 0.05, c[2]}, {c[0], yc + (s.kind == Kind::VOSGES ? 0.03 : 0), c[2]}}, {0.014}, 4, s.iron); lantern(o, c[0], y, c[2], sc, s.iron);
    if (lit && o.lights) { o.lights->push_back({c[0], c[2], y + 0.35 * sc - ground(tm, dm), 3.4}); }
  }
}

/** the back of a walk whose houses are not generic ones (place des Vosges): a painted timber shopfront, a dealer's window or a carriage door between stone jambs. The wall faces +d and stands at d = at */
inline void backWall(const Out& o, const Frame& f, const Spec& s, double t0, double t1, double at, double y0, double yTop, unsigned seed) {
  Pen b{o.body, &f, s.plaster, tagOf("stucco")}, n{o.fine, &f, s.stone, tagOf("stucco")}; const double w = t1 - t0, tm = (t0 + t1) / 2; seed = (seed * 2654435761u) >> 7; const bool door = seed % 5 == 0;
  static const V3 PAINT[] = {{0.10, 0.17, 0.14}, {0.13, 0.15, 0.24}, {0.30, 0.08, 0.08}, {0.16, 0.13, 0.11}, {0.56, 0.55, 0.48}, {0.22, 0.27, 0.29}}; const V3 paint = PAINT[seed / 5 % 6], glass{0.16, 0.20, 0.27};
  const double hw = std::min(door ? 1.15 : 1.35, w / 2 - 0.3), head = y0 + (door ? 3.1 : 3.0); const auto F = [&](Pen& p, double a0, double a1, double e0, double e1, double d) { p.face(a0, a1, e0, e1, at + d); };
  F(b, t0, tm - hw, y0 - 0.3, yTop, 0); F(b, tm + hw, t1, y0 - 0.3, yTop, 0); F(b, tm - hw, tm + hw, head, yTop, 0);
  b.c = s.stone; b.tag = tagOf("ashlar"); for (int sd : {-1, 1}) { const double a = tm + sd * (hw + 0.09); b.box(a - 0.10, a + 0.10, at, at + 0.05, y0 - 0.3, head, 13); } b.box(tm - hw - 0.19, tm + hw + 0.19, at, at + 0.05, head, head + 0.2, 61);
  const double in = -0.22; b.tag = tagOf("stucco"); b.c = dim(s.stone, 0.9); b.side(tm - hw, at + in, at, y0 - 0.3, head, 1); b.side(tm + hw, at + in, at, y0 - 0.3, head, -1); b.flat(tm - hw, tm + hw, at + in, at, head, -1);
  b.c = paint;
  if (door) {
    F(b, tm - hw, tm + hw, y0 - 0.3, head, in); n.c = dim(paint, 1.25);
    for (int sd : {-1, 1}) for (int k = 0; k < 3; k++) { const double c = tm + sd * hw / 2, e0 = y0 + 0.2 + k * 0.95, e1 = e0 + 0.8; n.box(c - hw / 2 + 0.12, c + hw / 2 - 0.12, at + in, at + in + 0.035, e0, e1, 63 - 2); }
    n.c = s.iron; n.box(tm - 0.012, tm + 0.012, at + in, at + in + 0.02, y0, head, 13); return;
  }
  const double sill = y0 + 0.55, fas = head - 0.42; const int leaf = seed / 30 % 3;   // (the door's leaf: left, middle or right of three)
  F(b, tm - hw, tm + hw, fas, head, in + 0.12); b.flat(tm - hw, tm + hw, at + in, at + in + 0.12, fas, -1); n.c = dim(paint, 1.5); n.box(tm - hw + 0.1, tm + hw - 0.1, at + in + 0.12, at + in + 0.135, fas + 0.08, head - 0.08, 61);
  const double lw = 2 * hw / 3; for (int k = 0; k < 3; k++) { const double a = tm - hw + k * lw, e = a + lw, foot = k == leaf ? y0 + 0.16 : sill; b.c = glass; b.tag = FIXED; F(b, a + 0.05, e - 0.05, foot, fas, in); b.c = paint; b.tag = tagOf("stucco");
    F(b, a, a + 0.05, y0 - 0.3, fas, in + 0.04); F(b, e - 0.05, e, y0 - 0.3, fas, in + 0.04); b.box(a, e, at + in, at + in + (k == leaf ? 0.04 : 0.10), y0 - 0.3, foot, 17); n.c = paint; if (k == leaf) { n.box(e - 0.14, e - 0.11, at + in + 0.04, at + in + 0.09, y0 + 0.95, y0 + 1.25, 61); } else n.face(a + 0.05, e - 0.05, fas - 0.45, fas - 0.41, at + in + 0.02); }
}

/** over the arches of the rue de Rivoli: the string course, the balcony that runs the whole street on its consoles, its rail */
inline void rivoliBalcony(const Out& o, const Frame& f, const Spec& s, double t0, double t1, double y, double m0, double m1) {
  Pen b{o.body, &f, dim(s.stone, 1.03), tagOf("ashlar")}, n{o.fine, &f, dim(s.stone, 1.03), tagOf("ashlar")}; const double out = 0.62, dr = out - 0.07;
  b.run(t0, t1, 0, 1, {{0.0, -0.62}, {0.07, -0.58}, {0.07, -0.46}, {0.0, -0.44}}, y, m0, m1);
  b.run(t0, t1, 0, 1, {{0.0, -0.26}, {0.10, -0.22}, {out - 0.05, -0.20}, {out, -0.15}, {out, 0.0}, {0.0, 0.005}}, y, m0, m1);
  for (double st = (t1 - t0) / std::max(1.0, std::round((t1 - t0) / 0.8)), t = t0 + st / 2; t < t1; t += st) for (int k = 0; k < 4; k++) { const double x0 = 0.44 * (1 - std::pow(k / 4.0, 1.6)), y0 = y - 0.2 - 0.38 * (k + 1) / 4; n.box(t - 0.075, t + 0.075, 0, std::max(0.07, x0), y0, y0 + 0.095, k == 3 ? 45 : 45); }
  b.c = s.iron; b.tag = FIXED; n.c = s.iron; n.tag = FIXED;
  const double e0 = t0 - m0 * dr, e1 = t1 + m1 * dr; b.box(e0, e1, dr - 0.025, dr + 0.025, y + 0.90, y + 0.945, 51); b.box(e0, e1, dr - 0.015, dr + 0.015, y + 0.08, y + 0.11, 51); n.box(e0, e1, dr - 0.012, dr + 0.012, y + 0.76, y + 0.785, 51);
  for (double st = (e1 - e0) / std::max(1.0, std::round((e1 - e0) / 0.13)), t = e0 + st / 2; t < e1; t += st) { n.face(t - 0.009, t + 0.009, y, y + 0.9, dr, 1); n.face(t - 0.009, t + 0.009, y, y + 0.9, dr, -1); n.side(t, dr - 0.009, dr + 0.009, y, y + 0.9, 1); n.side(t, dr - 0.009, dr + 0.009, y, y + 0.9, -1); }
}

/** the garden front of the Palais-Royal over its arches (Victor Louis, 1781): one bay c0 to c1 between two pilasters; y0: the arches' wall ends, g: the ground there */
struct PalaisT { double winW = 1.24, win0 = 6.75, win1 = 9.15, cap0 = 9.35, cap1 = 10.0, frieze1 = 11.35, top = 11.95, rail = 12.9; };
inline constexpr PalaisT PT{};
inline void palaisPilaster(const Out& o, const Frame& f, const Spec& s, double c, double base, double ground) {
  Pen b{o.body, &f, dim(s.stone, 1.04), tagOf("ashlar")}, n{o.fine, &f, dim(s.stone, 1.05), tagOf("stucco")}; const double hw = 0.31, y0 = base + 1.0, y1 = base + PT.cap0;
  b.box(c - 0.40, c + 0.40, 0, 0.17, ground - 0.3, y0 - 0.12, 13); b.box(c - 0.43, c + 0.43, 0, 0.20, y0 - 0.12, y0, 61); b.box(c - 0.35, c + 0.35, 0, 0.145, y0, y0 + 0.14, 29);
  b.box(c - hw, c + hw, 0, 0.10, y0, y1, 13);
  const int N = 5; const double fil = 0.034, gr = (2 * hw - 0.02 - fil * (N + 1)) / N, a = 0.128, e = 0.103, f0 = y0 + 0.2, f1 = y1 - 0.06; double t = c - hw + 0.01;
  for (int i = 0; i <= N; i++) { n.face(t, t + fil, f0, f1, a, 1); t += fil; if (i == N) break; const double m = t + gr / 2, h = std::hypot(gr / 2, a - e), sn = (a - e) / h, cs = gr / 2 / h;
    n.q(f.P(t, a, f0), f.P(m, e, f0), f.P(m, e, f1), f.P(t, a, f1), f.N(sn, cs, 0)); n.q(f.P(m, e, f0), f.P(t + gr, a, f0), f.P(t + gr, a, f1), f.P(m, e, f1), f.N(-sn, cs, 0)); t += gr; }
  // the capital: two rows of leaves under a hollow-sided slab
  Pen r{o.body, &f, dim(s.stone, 1.06), tagOf("stucco")}; const double h = PT.cap1 - PT.cap0;
  r.run(c - hw, c + hw, 0.10, 1, {{0.0, 0}, {0.035, 0.02}, {0.035, 0.06}, {0.01, 0.07}, {0.05, 0.28}, {0.03, 0.30}, {0.09, 0.50}, {0.15, h - 0.1}, {0.15, h}, {-0.1, h}}, y1, 1, 1);
  for (int sd : {-1, 1}) r.side(c + sd * hw, 0, 0.13, y1, y1 + h, sd);
  for (int i = 0; i < 4; i++) { const double x = c - hw + (i + 0.5) * hw / 2; n.box(x - 0.055, x + 0.055, 0.12, 0.185, y1 + 0.16, y1 + 0.29, 45); if (i < 3) n.box(x + 0.1, x + 0.21, 0.13, 0.215, y1 + 0.36, y1 + 0.48, 45); }
}
inline void palaisBay(const Out& o, const Frame& f, const Spec& s, double c0, double c1, double y0, double base, int k) {
  Pen b{o.body, &f, s.stone, tagOf("ashlar")}, n{o.fine, &f, dim(s.stone, 1.05), tagOf("stucco")}; const double tm = (c0 + c1) / 2, hw = PT.winW / 2, w0 = base + PT.win0, w1 = base + PT.win1, yc = base + PT.cap1, yf = base + PT.frieze1; const V3 glass{0.16, 0.20, 0.27}, wood{0.88, 0.87, 0.83};
  const auto window = [&](double hw_, double a, double e, double wallLo, double wallHi, double in) {
    b.c = s.stone; b.tag = tagOf("ashlar"); b.face(c0, tm - hw_, wallLo, wallHi, 0); b.face(tm + hw_, c1, wallLo, wallHi, 0); b.face(tm - hw_, tm + hw_, wallLo, a, 0); b.face(tm - hw_, tm + hw_, e, wallHi, 0);
    b.side(tm - hw_, -in, 0, a, e, 1); b.side(tm + hw_, -in, 0, a, e, -1); b.flat(tm - hw_, tm + hw_, -in, 0, a, 1); b.flat(tm - hw_, tm + hw_, -in, 0, e, -1);
    b.tag = FIXED; b.c = glass; b.face(tm - hw_, tm + hw_, a, e, -in); b.c = wood; b.tag = tagOf("stucco"); const double z = -in + 0.05;
    b.face(tm - hw_, tm - hw_ + 0.06, a, e, z); b.face(tm + hw_ - 0.06, tm + hw_, a, e, z); b.face(tm - 0.045, tm + 0.045, a, e, z); b.face(tm - hw_, tm + hw_, e - 0.06, e, z);
    n.c = wood; const int rows = std::max(2, (int)std::lround((e - a) / 0.55)); for (int i = 1; i < rows; i++) { const double y = a + (e - a) * i / rows; n.face(tm - hw_, tm + hw_, y - 0.018, y + 0.018, z - 0.01); }
  };
  window(hw, w0, w1, y0, yc, 0.24); window(0.42, yc + 0.42, yc + 1.12, yc, yf, 0.2);
  // the window's frame, its little cornice, the rail before it
  b.c = dim(s.stone, 1.05); b.tag = tagOf("ashlar"); b.box(tm - hw - 0.17, tm - hw, 0, 0.06, w0, w1 + 0.17, 13); b.box(tm + hw, tm + hw + 0.17, 0, 0.06, w0, w1 + 0.17, 13); b.box(tm - hw, tm + hw, 0, 0.06, w1, w1 + 0.17, 33);
  b.box(tm - hw - 0.24, tm + hw + 0.24, 0, 0.11, w0 - 0.16, w0, 61); b.box(tm - 0.11, tm + 0.11, 0, 0.12, w1 - 0.02, w1 + 0.2, 45);
  // the garland over the arch
  { std::vector<V3> g; const double y = base + 6.35, x = 0.74; for (int i = 0; i <= 8; i++) { const double u = i / 4.0 - 1; g.push_back(f.P(tm + x * u, 0.06, y - 0.34 * (1 - u * u))); } tube(*o.fine, g, {0.045, 0.06, 0.075, 0.085, 0.09, 0.085, 0.075, 0.06, 0.045}, 5, dim(s.stone, 1.06), tagOf("stucco")); for (int sd : {-1, 1}) n.c = dim(s.stone, 1.06), n.box(tm + sd * x - 0.05, tm + sd * x + 0.05, 0, 0.08, y - 0.5, y + 0.08, 45); }
  // frieze consoles, two at each pilaster
  for (double c : {c0, c1}) for (double x : {-0.17, 0.17}) if (c == c0 ? x > 0 : x < 0) { b.c = dim(s.stone, 1.05); b.box(c + x - 0.08, c + x + 0.08, 0, 0.17, yc + 0.42, yf - 0.06, 45); b.box(c + x - 0.08, c + x + 0.08, 0, 0.32, yf - 0.30, yf, 45); }
  (void)k;
}
/** the entablature and the balustrade, bay after bay */
inline void palaisTop(const Out& o, const Frame& f, const Spec& s, double t0, double t1, double base, double m0, double m1) {
  Pen b{o.body, &f, dim(s.stone, 1.04), tagOf("ashlar")}, n{o.fine, &f, dim(s.stone, 1.04), tagOf("stucco")}; const double yc = base + PT.cap1, yf = base + PT.frieze1, yt = base + PT.top, yr = base + PT.rail;
  b.run(t0, t1, 0, 1, {{0.10, 0}, {0.10, 0.13}, {0.13, 0.14}, {0.13, 0.30}, {0.20, 0.37}, {0.20, 0.40}, {0, 0.41}}, yc, m0, m1);
  b.run(t0, t1, 0, 1, {{0.10, 0}, {0.16, 0.10}, {0.55, 0.16}, {0.55, 0.34}, {0.66, 0.50}, {0.66, 0.58}, {0, 0.60}}, yf, m0, m1);
  const double d0 = 0.02, d1 = 0.30, dm = 0.16; const double e0 = t0 - m0 * d1, e1 = t1 + m1 * d1; (void)yt;
  b.box(e0, e1, d0, d1, yt, yt + 0.16, 19); b.box(e0, e1, d0, d1, yr - 0.13, yr, 51);
  for (double st = (e1 - e0) / std::max(1.0, std::round((e1 - e0) / 0.27)), t = e0 + st / 2; t < e1; t += st) { const V3 p = f.P(t, dm, 0); lathe(*o.fine, p[0], p[2], {{0.05, yt + 0.16}, {0.045, yt + 0.22}, {0.085, yt + 0.36}, {0.04, yt + 0.60}, {0.055, yr - 0.13}}, 6, n.c, n.tag); }
}
inline void palaisUrn(const Out& o, const Frame& f, const Spec& s, double t, double base) {
  Pen b{o.body, &f, dim(s.stone, 1.04), tagOf("ashlar")}; const double yt = base + PT.top, y = base + PT.rail; b.box(t - 0.27, t + 0.27, -0.03, 0.34, yt, y + 0.06, 31); const V3 p = f.P(t, 0.155, 0);
  lathe(*o.body, p[0], p[2], {{0.15, y + 0.06}, {0.15, y + 0.12}, {0.06, y + 0.17}, {0.08, y + 0.24}, {0.20, y + 0.45}, {0.21, y + 0.62}, {0.12, y + 0.68}, {0.17, y + 0.76}, {0.06, y + 0.86}, {0.0, y + 0.96}}, 8, dim(s.stone, 1.03), tagOf("stucco"));
}

}  // namespace walks
}  // namespace geo
