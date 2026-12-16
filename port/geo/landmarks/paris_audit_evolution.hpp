// paris/audit/evolution.ts — grandeGalerieEvolution (5e, Jardin des Plantes; Jules Andre's gallery of 1889), line by line.
// `// evolution.ts:N` tags on every block. Uses parts.hpp edgeAt/boxAlong, models.hpp box/prism/surfaceTag, kit.hpp dome/hex,
// fit.hpp Fit, mesh_builder.hpp quad, js_trig.hpp jsSin/jsCos, js_atrig.hpp jsAtan2, jsnum.hpp jsHypot/jsOr1/jsRound/jsMin/jsMax.
// File-local names (the T tunables, the walls and roof helpers) live in geo::evolution_ts; the export is geo::audit_evolution.
// The TS `void x` statements and unused locals (sq, h0, f, the mxc/mzc tails) have no effect and are left out.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "parts.hpp"

namespace geo {

namespace evolution_ts {  // evolution.ts's file-local names

// evolution.ts:24 — T: the tunables, metres
struct T {
  static constexpr double plinth = 1.0;        // the stone base under the rustication
  static constexpr double ground = 8.2;        // top of the rusticated ground storey
  static constexpr double eaves = 21;          // the cornice's top
  static constexpr double cornice = 1.4;
  static constexpr double mansardLow = 4.2;    // first (steep) roof band: inset and rise
  static constexpr double mansardLowRise = 5.5;
  static constexpr double mansardTopInset = 9; // second band reaches this inset, y = flatTop
  static constexpr double flatTop = 28;
  static constexpr double glassHalfW = 8.5, glassRise = 3.2, glassInsetX = 12;
  static constexpr double bay = 3.9;           // front bay pitch
  static constexpr double endPav = 13;         // end pavilion width along the front
  static constexpr double endPavTop = 24.5;    // walls of the end pavilions
  static constexpr double endProj = 1.6;
  static constexpr double domeR = 5.6, domeH = 5.2, drumH = 3;
  static constexpr double centre = 17, centreTop = 24.0, pedH = 3.2;
  static constexpr double sideBay = 4.4;
};

// evolution.ts:42 — colours
inline const Rgb STONE{0.82, 0.76, 0.62}, TRIM{0.86, 0.81, 0.69}, RUST{0.78, 0.72, 0.58};
inline const Rgb SLATE = hex("#4a5057"), ZINC{0.5, 0.55, 0.58}, GLASS{0.22, 0.27, 0.3};
inline const Rgb SKY{0.55, 0.68, 0.72}, IRON{0.18, 0.2, 0.2}, DARKW{0.16, 0.18, 0.2};
// evolution.ts:21 — surface tags
inline const double STUCCO = surfaceTag("stucco"), METAL = surfaceTag("metal"), GLASSY = surfaceTag("glass");

using E = EdgeAt;  // evolution.ts:48 — ReturnType<typeof edgeAt>
// the unit quad's UVs
inline const std::array<V2, 4> UV01{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// evolution.ts:46 — area: the shoelace sum over half (signed)
inline double area(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 q = r[(i + 1) % r.size()];
    a += r[i].x * q.z - q.x * r[i].z;
  }
  return a / 2;
}
// evolution.ts:47 — ccw: the ring, anticlockwise
inline Ring ccw(const Ring& r) {
  if (area(r) > 0) return r;
  return Ring(r.rbegin(), r.rend());
}

// evolution.ts:50 — panel: one flat quad on edge e, u0..u1 along it, y0..y1 up, proud by d
inline void panel(MeshBuilder& out, const E& e, double u0, double u1, double y0, double y1, double d, const Rgb& c, double tag = 0) {
  auto P = [&](double u, double y) -> V3 { return V3{e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
  out.quad({P(u0, y0), P(u1, y0), P(u1, y1), P(u0, y1)}, V3{e.nx, 0, e.nz}, UV01, c, tag);
}

// evolution.ts:55 — head: a round head, a half disc of width w centred at u, springing at y
inline void head(MeshBuilder& out, const E& e, double u, double y, double w, double d, const Rgb& c, double tag = 0) {
  const double r = w / 2;
  const int n = 6;
  auto P = [&](double uu, double yy) -> V3 { return V3{e.a.x + e.tx * uu + e.nx * d, yy, e.a.z + e.tz * uu + e.nz * d}; };
  for (int k = 0; k < n; k++) {
    const double a0 = ((double)k / n) * M_PI, a1 = ((double)(k + 1) / n) * M_PI;
    out.quad({P(u, y), P(u + jsCos(a0) * r, y + jsSin(a0) * r), P(u + jsCos(a1) * r, y + jsSin(a1) * r), P(u, y)}, V3{e.nx, 0, e.nz}, UV01, c, tag);
  }
}

// evolution.ts:64 — arched: an arched window, surround (stone) then glass, springing at `top`
inline void arched(MeshBuilder& out, const E& e, double u, double y0, double y1, double w, double d, double sur = 0.28) {
  const double top = y1 - w / 2;
  panel(out, e, u - w / 2 - sur, u + w / 2 + sur, y0 - 0.2, top, d, TRIM, STUCCO);
  head(out, e, u, top, w + sur * 2, d, TRIM, STUCCO);
  panel(out, e, u - w / 2, u + w / 2, y0, top, d + 0.05, GLASS, GLASSY);
  head(out, e, u, top, w, d + 0.05, GLASS, GLASSY);
  // glazing bars: one mullion and a transom
  panel(out, e, u - 0.05, u + 0.05, y0, y1, d + 0.09, IRON, METAL);
  panel(out, e, u - w / 2, u + w / 2, y0 + (y1 - y0) * 0.45 - 0.05, y0 + (y1 - y0) * 0.45 + 0.05, d + 0.09, IRON, METAL);
}

// evolution.ts:74 — square: a square-headed window
inline void square(MeshBuilder& out, const E& e, double u, double y0, double y1, double w, double d) {
  panel(out, e, u - w / 2 - 0.2, u + w / 2 + 0.2, y0 - 0.15, y1 + 0.25, d, TRIM, STUCCO);
  panel(out, e, u - w / 2, u + w / 2, y0, y1, d + 0.05, GLASS, GLASSY);
  panel(out, e, u - 0.04, u + 0.04, y0, y1, d + 0.08, IRON, METAL);
}

// evolution.ts:80 — pil: a pilaster / engaged column strip on an edge
inline void pil(MeshBuilder& out, const E& e, double u, double y0, double y1, double w, double d) {
  panel(out, e, u - w / 2, u + w / 2, y0, y1, d, TRIM, STUCCO);
  panel(out, e, u - w / 2 - 0.1, u + w / 2 + 0.1, y1 - 0.5, y1, d, TRIM, STUCCO);
}

// evolution.ts:85 — band: a horizontal band (string course / cornice) along u0..u1 of an edge, proud by d, y0..y1
inline void band(MeshBuilder& out, const E& e, double u0, double u1, double y0, double y1, double d, const Rgb& c = TRIM) {
  const double x0 = e.a.x + e.tx * u0, z0 = e.a.z + e.tz * u0, x1 = e.a.x + e.tx * u1, z1 = e.a.z + e.tz * u1;
  boxAlong(out, (x0 + x1) / 2 + e.nx * d / 2, (y0 + y1) / 2, (z0 + z1) / 2 + e.nz * d / 2, (u1 - u0) / 2, (y1 - y0) / 2, d / 2, e.heading, c, STUCCO);
}

// evolution.ts:91 — inset: a convex ccw ring inset by d; each edge's line moved inwards, corners at the intersections
struct EvoLine { P2 p, t; };
inline EvoLine evoLine(const Ring& r, int i, double d) {
  const E e = edgeAt(r, i);
  return EvoLine{P2{e.a.x - e.nx * d, e.a.z - e.nz * d}, P2{e.tx, e.tz}};
}
inline Ring inset(const Ring& r, double d) {
  const int n = (int)r.size();
  Ring out;
  for (int i = 0; i < n; i++) {
    const EvoLine A = evoLine(r, (i + n - 1) % n, d), B = evoLine(r, i, d);
    const double den = A.t.x * B.t.z - A.t.z * B.t.x;
    if (std::fabs(den) < 1e-6) { out.push_back(P2{B.p.x, B.p.z}); continue; }
    const double s = ((B.p.x - A.p.x) * B.t.z - (B.p.z - A.p.z) * B.t.x) / den;
    out.push_back(P2{A.p.x + A.t.x * s, A.p.z + A.t.z * s});
  }
  return out;
}

// evolution.ts:107 — normalOf: the unit normal of the triangle a, b, c
inline V3 normalOf(const V3& a, const V3& b, const V3& c) {
  const double ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
  double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
  const double l = jsOr1(jsHypot({nx, ny, nz}));
  nx /= l;
  ny /= l;
  nz /= l;
  return V3{nx, ny, nz};
}

// evolution.ts:114 — band3: a roof band between ring A at yA and ring B at yB (both ccw, same length)
inline void band3(MeshBuilder& out, const Ring& A, double yA, const Ring& B, double yB, const Rgb& c, double tag = 0) {
  for (size_t i = 0; i < A.size(); i++) {
    const size_t j = (i + 1) % A.size();
    const std::array<V3, 4> p{{{A[i].x, yA, A[i].z}, {A[j].x, yA, A[j].z}, {B[j].x, yB, B[j].z}, {B[i].x, yB, B[i].z}}};
    V3 n = normalOf(p[0], p[1], p[3]);
    // outward-up: the normal must lean away from the centroid
    const double mx = (A[i].x + A[j].x) / 2, mz = (A[i].z + A[j].z) / 2;
    double sx = 0, sz = 0;
    for (const P2& q : A) sx += q.x;
    for (const P2& q : A) sz += q.z;
    const double cx = sx / A.size(), cz = sz / A.size();
    if (n[0] * (mx - cx) + n[2] * (mz - cz) < 0) n = V3{-n[0], -n[1], -n[2]};
    if (n[1] < 0) n = V3{-n[0], -n[1], -n[2]};
    out.quad(p, n, UV01, c, tag);
  }
}

// evolution.ts:127 — cap: a flat fan cap over ring R at height y
inline void cap(MeshBuilder& out, const Ring& R, double y, const Rgb& c, double tag = 0) {
  for (size_t i = 1; i + 1 < R.size(); i++)
    out.quad({V3{R[0].x, y, R[0].z}, V3{R[i].x, y, R[i].z}, V3{R[i + 1].x, y, R[i + 1].z}, V3{R[i + 1].x, y, R[i + 1].z}}, V3{0, 1, 0}, UV01, c, tag);
}

// evolution.ts:134 — run: the plain run of an edge: rusticated ground, bays of windows, first-floor arched windows between pilasters
inline void run(MeshBuilder& out, const E& e, double u0, double u1, double bay, bool front) {
  const double n = jsMax(1, jsRound((u1 - u0) / bay)), step = (u1 - u0) / n;
  const double Y1 = T::ground + 0.9, Y2 = T::eaves - 3.2;
  for (int j = 0; j < (int)n; j++) {
    const double u = u0 + step * (j + 0.5), w = jsMin(step - 1.5, 2.3);
    // ground storey: a square-headed window in a rusticated bay
    square(out, e, u, T::plinth + 1.3, T::ground - 1.9, w, 0.08);
    // first floor: tall arched windows
    arched(out, e, u, Y1 + 0.9, Y2, front ? w + 0.3 : w, 0.12);
    if (j > 0) pil(out, e, u0 + step * j, Y1 - 0.3, T::eaves - 0.2, 0.7, 0.3);
  }
  // horizontal courses: rustication joints on the ground storey, string course, cornice
  for (double y = T::plinth + 1.5; y < T::ground - 0.2; y += 1.55) panel(out, e, u0, u1, y, y + 0.1, 0.03, DARKW, STUCCO);
  band(out, e, u0 - 0.2, u1 + 0.2, T::ground - 0.3, T::ground + 0.5, 0.5);
  band(out, e, u0 - 0.3, u1 + 0.3, T::eaves - T::cornice, T::eaves, 0.9);
  band(out, e, u0 - 0.1, u1 + 0.1, 0, T::plinth, 0.35, RUST);
}

// evolution.ts:153 — frieze: the garden front's entablature frieze and ornament: the medallions between the arches under the cornice
inline void frieze(MeshBuilder& out, const E& e, double u0, double u1, double bay) {
  const double n = jsMax(1, jsRound((u1 - u0) / bay)), step = (u1 - u0) / n;
  for (int j = 0; j < (int)n; j++) {
    const double u = u0 + step * (j + 0.5);
    const double cx = e.a.x + e.tx * u + e.nx * 0.2, cz = e.a.z + e.tz * u + e.nz * 0.2;
    prism(out, cx, cz, T::eaves - 3.0, T::eaves - 1.6, 0.6, 8, TRIM, STUCCO, 0.6, true);
  }
}

// evolution.ts:164 — pavilion: an end pavilion on the front edge at uc: a block rising to its own roof, great arch, steps, a dome
inline void pavilion(MeshBuilder& out, const E& e, double uc, double wide) {
  const double u0 = uc - wide / 2, u1 = uc + wide / 2, d = T::endProj;
  // the projecting block
  const double cx = e.a.x + e.tx * uc + e.nx * (d - 6.5), cz = e.a.z + e.tz * uc + e.nz * (d - 6.5);
  boxAlong(out, cx, T::endPavTop / 2, cz, wide / 2, T::endPavTop / 2, 6.5, e.heading, STONE, 0);
  // (evolution.ts:173-175: the front face `f` is never read; its offset is the `d` arguments below)
  const double m = d + 0.02;
  // rusticated ground, with a great arched window to the first floor and the balcony
  for (double y = T::plinth + 1.5; y < T::ground - 0.2; y += 1.55) panel(out, e, u0, u1, y, y + 0.1, m + 0.02, DARKW, STUCCO);
  band(out, e, u0 - 0.2, u1 + 0.2, 0, T::plinth, d + 0.35, RUST);
  band(out, e, u0 - 0.2, u1 + 0.2, T::ground - 0.3, T::ground + 0.5, d + 0.5);
  band(out, e, u0 - 0.3, u1 + 0.3, T::endPavTop - 1.6, T::endPavTop, d + 0.9);
  // corner pilasters
  pil(out, e, u0 + 0.5, 0.5, T::endPavTop - 1.6, 1.0, m + 0.15);
  pil(out, e, u1 - 0.5, 0.5, T::endPavTop - 1.6, 1.0, m + 0.15);
  // the door under the balcony, the great arched window above
  panel(out, e, uc - 1.6, uc + 1.6, T::plinth, T::ground - 1.2, m + 0.06, DARKW, GLASSY);
  head(out, e, uc, T::ground - 1.2, 3.2, m + 0.06, DARKW, GLASSY);
  boxAlong(out, e.a.x + e.tx * uc + e.nx * (m + 0.6), T::ground + 0.9, e.a.z + e.tz * uc + e.nz * (m + 0.6), 3.2, 0.25, 0.6, e.heading, TRIM, STUCCO);
  arched(out, e, uc, T::ground + 1.2, T::endPavTop - 3.2, 4.4, m + 0.1, 0.5);
  for (double s : {-1.0, 1.0}) arched(out, e, uc + s * 4.2, T::ground + 1.8, T::endPavTop - 4.5, 1.4, m + 0.1, 0.2);
  // steps to the door
  for (int k = 0; k < 4; k++) {
    boxAlong(out, e.a.x + e.tx * uc + e.nx * (m + 0.9 + k * 0.4), 0.2 + (3.0 - k) * 0.0 + 0.0,
             e.a.z + e.tz * uc + e.nz * (m + 0.9 + k * 0.4), 3.4 + (3.0 - k) * 0.4, 0.2 + (3.0 - k) * 0.2 + 0.15, 0.4, e.heading, TRIM, STUCCO);
  }
  // roof: a simple pyramid roof (hip) on the block, then the drum and dome
  const P2 ci{e.a.x + e.tx * uc - e.nx * 6.5, e.a.z + e.tz * uc - e.nz * 6.5};
  const double hw = wide / 2;
  const double topY = T::endPavTop;
  const Ring base{
      P2{ci.x + e.tx * -hw - e.nx * 6.5, ci.z + e.tz * -hw - e.nz * 6.5},
      P2{ci.x + e.tx * hw - e.nx * 6.5, ci.z + e.tz * hw - e.nz * 6.5},
      P2{ci.x + e.tx * hw + e.nx * (6.5 + d), ci.z + e.tz * hw + e.nz * (6.5 + d)},
      P2{ci.x + e.tx * -hw + e.nx * (6.5 + d), ci.z + e.tz * -hw + e.nz * (6.5 + d)},
  };
  const Ring bc = ccw(base);
  const Ring top = inset(bc, 3.2);
  band3(out, bc, topY, top, topY + 3.4, SLATE);
  cap(out, top, topY + 3.4, SLATE);
  const double mx = (top[0].x + top[2].x) / 2, mz = (top[0].z + top[2].z) / 2;
  prism(out, mx, mz, topY + 3.4, topY + 3.4 + T::drumH, T::domeR * 0.75, 12, STONE, 0);
  dome(out, mx, mz, topY + 3.4 + T::drumH, T::domeR * 0.8, T::domeH, hex("#59656b"), 16, &ZINC);
  prism(out, mx, mz, topY + 3.4 + T::drumH + T::domeH, topY + 3.4 + T::drumH + T::domeH + 2.6, 0.12, 6, IRON, METAL);
}

// evolution.ts:221 — centre: the low centre of the front: a projecting attic with a medallion and a pediment
inline void centre(MeshBuilder& out, const E& e, double uc, double wide) {
  const double u0 = uc - wide / 2, u1 = uc + wide / 2, d = 0.9;
  const double cx = e.a.x + e.tx * uc + e.nx * (d - 4), cz = e.a.z + e.tz * uc + e.nz * (d - 4);
  boxAlong(out, cx, T::centreTop / 2, cz, wide / 2, T::centreTop / 2, 4, e.heading, STONE, 0);
  band(out, e, u0 - 0.2, u1 + 0.2, T::ground - 0.3, T::ground + 0.5, d + 0.5);
  band(out, e, u0 - 0.3, u1 + 0.3, T::eaves - T::cornice, T::eaves, d + 0.9);
  const int n = 3;
  const double step = wide / (n + 1);
  for (int j = 1; j <= n; j++) {
    const double u = u0 + step * j;
    square(out, e, u, T::plinth + 1.3, T::ground - 1.9, 2.4, d + 0.08);
    arched(out, e, u, T::ground + 1.8, T::eaves - 3.2, 2.6, d + 0.12, 0.3);
  }
  for (int j = 0; j <= n + 1; j++) pil(out, e, u0 + 0.6 + (wide - 1.2) * j / (n + 1), T::ground + 0.5, T::eaves - 0.2, 0.9, d + 0.2);
  for (double y = T::plinth + 1.5; y < T::ground - 0.2; y += 1.55) panel(out, e, u0, u1, y, y + 0.1, d + 0.03, DARKW, STUCCO);
  // attic with the medallion of the pediment
  band(out, e, u0 - 0.2, u1 + 0.2, T::eaves, T::centreTop, d + 0.5, STONE);
  prism(out, e.a.x + e.tx * uc + e.nx * (d + 0.6), e.a.z + e.tz * uc + e.nz * (d + 0.6), T::eaves + 0.2, T::centreTop - 0.4, 0, 3, TRIM, STUCCO);
  // medallion: a disc proud of the attic
  auto q = [&](double a, double r) -> V3 {
    return V3{e.a.x + e.tx * (uc + jsCos(a) * r) + e.nx * (d + 0.75), (T::eaves + T::centreTop) / 2 + jsSin(a) * r * 0.9,
              e.a.z + e.tz * (uc + jsCos(a) * r) + e.nz * (d + 0.75)};
  };
  for (int k = 0; k < 10; k++) {
    const double a0 = ((double)k / 10) * 6.283, a1 = ((double)(k + 1) / 10) * 6.283;
    out.quad({q(0, 0), q(a0, 1.3), q(a1, 1.3), q(0, 0)}, V3{e.nx, 0, e.nz}, UV01, Rgb{0.62, 0.57, 0.45}, STUCCO);
  }
  // the pediment on top (a triangle with its slope)
  auto pm = [&](double u, double y) -> V3 { return V3{e.a.x + e.tx * u + e.nx * (d + 0.9), y, e.a.z + e.tz * u + e.nz * (d + 0.9)}; };
  out.quad({pm(u0, T::centreTop), pm(u1, T::centreTop), pm(uc, T::centreTop + T::pedH), pm(uc, T::centreTop + T::pedH)}, V3{e.nx, 0, e.nz}, UV01, TRIM, STUCCO);
}

// evolution.ts:245 — glassRoof: the nave's glass-and-iron roof over the middle of the footprint
inline void glassRoof(MeshBuilder& out, const Ring& R, const Fit& fit) {
  double sx = 0, sz = 0;
  for (const P2& p : R) sx += p.x;
  for (const P2& p : R) sz += p.z;
  const double cx = sx / R.size(), cz = sz / R.size();
  const double hx = fit.hx - T::glassInsetX, hw = T::glassHalfW, y0 = T::flatTop, y1 = T::flatTop + T::glassRise;
  const std::array<double, 2> slope{hw, T::glassRise};
  const double nl = jsHypot({slope[1], slope[0]});
  for (double s : {-1.0, 1.0})
    out.quad({V3{cx - hx, y0, cz + s * hw}, V3{cx + hx, y0, cz + s * hw}, V3{cx + hx, y1, cz}, V3{cx - hx, y1, cz}},
             V3{0, slope[0] / nl, s * (slope[1] / nl)}, UV01, SKY, GLASSY);
  for (double s : {-1.0, 1.0})
    out.quad({V3{cx + s * hx, y0, cz - hw}, V3{cx + s * hx, y0, cz + hw}, V3{cx + s * hx, y1, cz}, V3{cx + s * hx, y1, cz}},
             V3{s, 0, 0}, UV01, SKY, GLASSY);
  const double nb = jsRound((2 * hx) / 3.4);
  for (int k = 0; k <= (int)nb; k++) {
    const double x = cx - hx + (2 * hx * k) / nb;
    for (double s : {-1.0, 1.0})
      boxAlong(out, x, (y0 + y1) / 2 + 0.05, cz + s * hw / 2, 0.07, 0.07, nl / 2, s > 0 ? jsAtan2(slope[1], slope[0]) * 0 : 0, IRON, METAL);
  }
  box(out, cx, y1, cz, hx, 0.12, 0.15, IRON, METAL);
}

}  // namespace evolution_ts

namespace audit_evolution {

// evolution.ts:262 — grandeGalerieEvolution(out, fit): the garden front, its end pavilions and centre, the plainer sides, the mansard and the glass nave
inline void grandeGalerieEvolution(MeshBuilder& out, const Fit& fit) {
  using evolution_ts::T;
  using E = evolution_ts::E;
  using evolution_ts::ccw;
  using evolution_ts::panel;
  using evolution_ts::inset;
  using evolution_ts::band3;
  using evolution_ts::cap;
  using evolution_ts::run;
  using evolution_ts::frieze;
  using evolution_ts::pavilion;
  using evolution_ts::centre;
  using evolution_ts::glassRoof;
  using evolution_ts::STONE;
  using evolution_ts::SLATE;
  using evolution_ts::ZINC;
  using evolution_ts::METAL;
  // evolution.ts:263 — the footprint, or a rectangle from hx/hz when the fit has no ring; anticlockwise
  const Ring ring = ccw((fit.ring && fit.ring->size() >= 3)
                            ? *fit.ring
                            : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}});
  // evolution.ts:266 — simplify: keep the corners (drop near-collinear vertices) so each wall is one run
  Ring R;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 p = ring[i];
    const P2 a = ring[(i + ring.size() - 1) % ring.size()], b = ring[(i + 1) % ring.size()];
    if (std::fabs((p.x - a.x) * (b.z - p.z) - (p.z - a.z) * (b.x - p.x)) > 8) R.push_back(p);
  }
  // evolution.ts:271 — the front edge: the longest edge whose outward normal points most to -z
  size_t fi = 0;
  double best = -1e9;
  for (size_t i = 0; i < R.size(); i++) {
    const E e = edgeAt(R, (int)i);
    const double sc = -e.nz * e.L;
    if (sc > best) { best = sc; fi = i; }
  }
  // evolution.ts:275 — walls up to the eaves as a solid
  for (size_t i = 0; i < R.size(); i++) {
    const E e = edgeAt(R, (int)i);
    panel(out, e, 0, e.L, 0, T::eaves, 0, STONE, 0);
  }
  for (size_t i = 0; i < R.size(); i++) {
    const E e = edgeAt(R, (int)i);
    if (i == fi) {
      // evolution.ts:281 — the garden front: runs, frieze, end pavilions and the centre
      const double L = e.L, pw = T::endPav;
      run(out, e, pw + 1.5, L / 2 - T::centre / 2, T::bay, true);
      run(out, e, L / 2 + T::centre / 2, L - pw - 1.5, T::bay, true);
      frieze(out, e, pw + 1.5, L / 2 - T::centre / 2, T::bay);
      frieze(out, e, L / 2 + T::centre / 2, L - pw - 1.5, T::bay);
      pavilion(out, e, pw / 2 + 1, pw);
      pavilion(out, e, L - pw / 2 - 1, pw);
      centre(out, e, L / 2, T::centre);
    } else {
      run(out, e, 2, e.L - 2, T::sideBay, false);
    }
  }
  // evolution.ts:292 — roof: a steep mansard band, a shallow band, the flat top, the glass nave
  const Ring r1 = inset(R, T::mansardLow), r2 = inset(R, T::mansardTopInset);
  band3(out, R, T::eaves, r1, T::eaves + T::mansardLowRise, SLATE);
  band3(out, r1, T::eaves + T::mansardLowRise, r2, T::flatTop, SLATE);
  cap(out, r2, T::flatTop, ZINC, METAL);
  glassRoof(out, R, fit);
}

}  // namespace audit_evolution

}  // namespace geo
