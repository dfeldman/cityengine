// landmarks/paris/monuments/gothic.ts — PARTIAL: the Frame kit and the pieces temple-front.ts (the Madeleine) uses.
// Ported: faceFrame :43, rect :66, bar :71, boxOn :94, archEdge :110, fillOpening :134, niche :419, pedimentFront :909, statue :979,
// classicalDoor :986; 2026-12-13 edgeFrame :55, rib :79, springOf :107, screenRound :143, reveal :154, traceryWindow :193, pilaster :396.
// 2026-12-15 (esc2): roseWindow :285, gothicBalustrade :364, pinnacle :434, flyingButtress :456, gothicPortal :520.
// NOT ported (TODO): gable, buttress, flank, chevet, flyers, spire, louvred, blindArcade, engaged, entablature, volute.
#pragma once
#include <functional>
#include "kit.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace gothic {

using UP = std::array<double, 2>;
enum class Head { round, pointed };

// gothic.ts:35 A wall: P(u, y, d) is the point u along it, y up and d out of it; n its outward normal, t the way u runs.
struct Frame {
  MeshBuilder* out;
  std::function<V3(double, double, double)> P;
  V3 n, t;
};

// :43
inline Frame faceFrame(MeshBuilder& out, Face f, double plane) {
  const bool along = f == Face::mz || f == Face::pz;
  const double s = f == Face::mz || f == Face::mx ? -1 : 1;
  Frame fr;
  fr.out = &out;
  if (along) { fr.P = [plane, s](double u, double y, double d) -> V3 { return {u, y, plane + s * d}; }; fr.n = {0, 0, s}; fr.t = {1, 0, 0}; }
  else { fr.P = [plane, s](double u, double y, double d) -> V3 { return {plane + s * d, y, u}; }; fr.n = {s, 0, 0}; fr.t = {0, 0, 1}; }
  return fr;
}

// :66 A flat rectangle on the wall, d out of it.
inline void rect(const Frame& fr, double u0, double u1, double y0, double y1, double d, const Rgb& c) {
  fr.out->quad({{fr.P(u0, y0, d), fr.P(u1, y0, d), fr.P(u1, y1, d), fr.P(u0, y1, d)}}, fr.n, UVQ, c, FIXED);
}

// :71 A bar in the wall's plane from one point to another, w wide: flat, 2 triangles.
inline void bar(const Frame& fr, const UP& a, const UP& b, double w, double d, const Rgb& c) {
  const double L = jsOr1(jsHypot({b[0] - a[0], b[1] - a[1]}));
  const double pu = (-(b[1] - a[1]) / L) * (w / 2);
  const double py = ((b[0] - a[0]) / L) * (w / 2);
  fr.out->quad({{fr.P(a[0] - pu, a[1] - py, d), fr.P(b[0] - pu, b[1] - py, d), fr.P(b[0] + pu, b[1] + py, d), fr.P(a[0] + pu, a[1] + py, d)}}, fr.n, UVQ, c, FIXED);
}

// :94 A box out of the wall, front, sides and top (no back, no bottom unless asked): 8 triangles.
inline void boxOn(const Frame& fr, double u0, double u1, double y0, double y1, double d0, double d1, const Rgb& c, bool under = false) {
  rect(fr, u0, u1, y0, y1, d1, c);
  const Rgb side = shade(c, 0.86);
  const V3 tn = fr.t;
  fr.out->quad({{fr.P(u1, y0, d0), fr.P(u1, y0, d1), fr.P(u1, y1, d1), fr.P(u1, y1, d0)}}, tn, UVQ, side, FIXED);
  fr.out->quad({{fr.P(u0, y0, d1), fr.P(u0, y0, d0), fr.P(u0, y1, d0), fr.P(u0, y1, d1)}}, {-tn[0], 0, -tn[2]}, UVQ, side, FIXED);
  fr.out->quad({{fr.P(u0, y1, d1), fr.P(u1, y1, d1), fr.P(u1, y1, d0), fr.P(u0, y1, d0)}}, {0, 1, 0}, UVQ, shade(c, 1.04), FIXED);
  if (under) fr.out->quad({{fr.P(u0, y0, d0), fr.P(u1, y0, d0), fr.P(u1, y0, d1), fr.P(u0, y0, d1)}}, {0, -1, 0}, UVQ, shade(c, 0.6), FIXED);
}

// :110 An arch's edge, from the left springing over to the right: k segments (even), rise from spring to the crown.
inline std::vector<UP> archEdge(double u, double spring, double w, double rise, Head head, int k) {
  std::vector<UP> pts;
  if (head == Head::round) {
    for (int i = 0; i <= k; i++) {
      const double a = M_PI * (1 - (double)i / k);
      pts.push_back({u + jsCos(a) * (w / 2), spring + jsSin(a) * rise});
    }
    return pts;
  }
  const double R = (w * w / 4 + rise * rise) / w;
  const double top = std::asin(std::min(1.0, rise / R));
  for (int i = 0; i <= k / 2; i++) {
    const double a = ((double)i / (k / 2)) * top;
    pts.push_back({u - w / 2 + R - R * jsCos(a), spring + R * jsSin(a)});
  }
  for (int i = k / 2 - 1; i >= 0; i--) {
    const double a = ((double)i / (k / 2)) * top;
    pts.push_back({u + w / 2 - R + R * jsCos(a), spring + R * jsSin(a)});
  }
  return pts;
}

// :134 The opening's fill: a rectangle under a fan, two wedges to the quad.
inline void fillOpening(const Frame& fr, double u, double y0, double spring, const std::vector<UP>& edge, double w, double d, const Rgb& c) {
  rect(fr, u - w / 2, u + w / 2, y0, spring, d, c);
  const V3 m = fr.P(u, spring, d);
  for (size_t i = 0; i + 2 < edge.size(); i += 2)
    fr.out->quad({{m, fr.P(edge[i][0], edge[i][1], d), fr.P(edge[i + 1][0], edge[i + 1][1], d), fr.P(edge[i + 2][0], edge[i + 2][1], d)}}, fr.n, UVQ, c, FIXED);
}

// :419 A niche: a dark round-headed niche under a little canopy, and in it the pale mass of a figure.
inline void niche(const Frame& fr, double u, double y0, double w, double h, double d, const Rgb& stone, const Rgb& dark) {
  const double spring = y0 + h - w / 2;
  const auto edge = archEdge(u, spring, w, w / 2, Head::round, 4);
  fillOpening(fr, u, y0, spring, edge, w, d + 0.02, dark);
  rect(fr, u - w * 0.18, u + w * 0.18, y0 + 0.1, y0 + h * 0.72, d + 0.05, shade(stone, 1.02));
  rect(fr, u - w * 0.1, u + w * 0.1, y0 + h * 0.72, y0 + h * 0.84, d + 0.05, shade(stone, 1.02));
  boxOn(fr, u - w * 0.65, u + w * 0.65, y0 + h, y0 + h + 0.22, 0, d + 0.2, shade(stone, 1.05));
  boxOn(fr, u - w * 0.5, u + w * 0.5, y0 - 0.2, y0, 0, d + 0.14, shade(stone, 1.03));
}

// :909 A PEDIMENT on a front, its base at y from u0 to u1, with its raking cornice, soffit and `relief` figures in the tympanum.
struct PedOpts { bool curved = false; double relief = 0; std::optional<Rgb> reliefC; double back = 0; };
inline void pedimentFront(const Frame& fr, double u0, double u1, double y, double h, double d, const Rgb& stone, const PedOpts& o = {}) {
  const double m = (u0 + u1) / 2;
  const double hw = (u1 - u0) / 2;
  const int k = o.curved ? 8 : 2;
  const double R = (hw * hw + h * h) / (2 * h);
  auto top = [&](double u) -> double {
    return o.curved ? y + std::sqrt(std::max(0.0, R * R - (u - m) * (u - m))) - (R - h) : y + h * (1 - std::fabs(u - m) / hw);
  };
  const double back = o.back;
  const double lip = 0.3;
  for (int i = 0; i < k; i++) {
    const double a = u0 + ((u1 - u0) * i) / k;
    const double b = u0 + ((u1 - u0) * (i + 1)) / k;
    const double ta = top(a);
    const double tb = top(b);
    fr.out->quad({{fr.P(a, y, d - 0.3), fr.P(b, y, d - 0.3), fr.P(b, tb, d - 0.3), fr.P(a, ta, d - 0.3)}}, fr.n, UVQ, shade(stone, 0.95), FIXED);
    fr.out->quad({{fr.P(a, ta, d + 0.05), fr.P(b, tb, d + 0.05), fr.P(b, tb + lip, d + 0.05), fr.P(a, ta + lip, d + 0.05)}}, fr.n, UVQ, shade(stone, 1.06), FIXED);
    const double su = tb - ta;
    const double sl = jsOr1(jsHypot({su, b - a}));
    const V3 up{fr.t[0] * (-su / sl), (b - a) / sl, fr.t[2] * (-su / sl)};
    fr.out->quad({{fr.P(a, ta + lip, d + 0.05), fr.P(b, tb + lip, d + 0.05), fr.P(b, tb + lip, back), fr.P(a, ta + lip, back)}}, up, UVQ, shade(stone, 1.1), FIXED);
    fr.out->quad({{fr.P(b, tb, d + 0.05), fr.P(a, ta, d + 0.05), fr.P(a, ta, d - 0.3), fr.P(b, tb, d - 0.3)}}, {-up[0], -up[1], -up[2]}, UVQ, shade(stone, 0.62), FIXED);
  }
  const int n = (int)o.relief;
  const Rgb c = o.reliefC ? *o.reliefC : shade(stone, 1.1);
  for (int i = 0; i < n; i++) {
    const double t = (((double)i + 0.5) / n) * 2 - 1;
    const double u = m + t * hw * 0.86;
    const double room = top(u) - y;
    const double sj = jsSin(i * 12.9898) * 43758.5453;
    const double jit = 0.5 + 0.28 * (sj - std::floor(sj));
    const double fh = std::max(0.3, room * jit);
    const double fw = std::min(fh * 0.24, ((u1 - u0) / n) * 0.36);
    rect(fr, u - ((u1 - u0) / n) * 0.52, u + ((u1 - u0) / n) * 0.52, y + 0.02, y + std::min(room * 0.3, 0.9), d - 0.16, shade(c, 0.94));
    const double lying = room < 1.1 ? 1.8 : 1;
    fr.out->quad({{fr.P(u - fw * 1.25 * lying, y + 0.04, d - 0.1), fr.P(u + fw * 1.25 * lying, y + 0.04, d - 0.1), fr.P(u + fw * 0.8 * lying, y + fh * 0.76, d - 0.1), fr.P(u - fw * 0.8 * lying, y + fh * 0.76, d - 0.1)}}, fr.n, UVQ, c, FIXED);
    boxOn(fr, u - fw * 0.42, u + fw * 0.42, y + fh * 0.76, y + fh, d - 0.3, d - 0.1, c);
  }
}

// :979 A STATUE on a wall's parapet or a niche's floor, h tall at (x, y, z): a draped mass that narrows to the shoulders, and a head. 22 triangles.
inline void statue(MeshBuilder& out, double x, double y, double z, double h, const Rgb& c) {
  prism(out, x, z, y, y + h * 0.5, h * 0.14, 6, c, FIXED, h * 0.115, false);
  prism(out, x, z, y + h * 0.5, y + h * 0.82, h * 0.115, 6, shade(c, 1.03), FIXED, h * 0.075, false);
  prism(out, x, z, y + h * 0.82, y + h, h * 0.065, 6, shade(c, 1.05), FIXED, h * 0.045, false);
}

// :986 A round-headed or flat classical DOOR with its panelled leaves, architrave and a cornice over. About 30 triangles.
struct DoorOpts { bool round = false; bool pediment = false; };
inline void classicalDoor(const Frame& fr, double u, double y0, double w, double h, const Rgb& stone, const Rgb& door, const DoorOpts& o = {}) {
  const double hw = w / 2;
  const double t = std::max(0.22, w * 0.11);
  const bool round = o.round;
  const double spring = round ? y0 + h - hw : y0 + h;
  rect(fr, u - hw, u + hw, y0, spring, 0.06, door);
  rect(fr, u - 0.03, u + 0.03, y0, spring, 0.08, shade(door, 0.5));
  for (double s : {-1.0, 1.0}) {
    boxOn(fr, u + s * (hw + t / 2) - t / 2, u + s * (hw + t / 2) + t / 2, y0, spring, 0, 0.16, shade(stone, 1.03));
    rect(fr, u + s * hw * 0.5 - hw * 0.28, u + s * hw * 0.5 + hw * 0.28, y0 + (spring - y0) * 0.56, y0 + (spring - y0) * 0.92, 0.08, shade(door, 1.25));
    rect(fr, u + s * hw * 0.5 - hw * 0.28, u + s * hw * 0.5 + hw * 0.28, y0 + (spring - y0) * 0.08, y0 + (spring - y0) * 0.46, 0.08, shade(door, 1.25));
  }
  if (round) {
    const auto e = archEdge(u, spring, w, hw, Head::round, 6);
    fillOpening(fr, u, spring, spring, e, w, 0.05, shade(door, 0.5));
    for (size_t i = 0; i + 1 < e.size(); i++)
      bar(fr, {u + (e[i][0] - u) * 1.12, spring + (e[i][1] - spring) * 1.12}, {u + (e[i + 1][0] - u) * 1.12, spring + (e[i + 1][1] - spring) * 1.12}, t, 0.16, shade(stone, 1.03));
  } else {
    boxOn(fr, u - hw - t, u + hw + t, spring, spring + t, 0, 0.18, shade(stone, 1.03));
    boxOn(fr, u - hw - t * 1.4, u + hw + t * 1.4, spring + t, spring + t * 1.5, 0, 0.32, shade(stone, 1.06), true);
    if (o.pediment) pedimentFront(fr, u - hw - t * 1.4, u + hw + t * 1.4, spring + t * 1.5, w * 0.24, 0.32, stone);
  }
}


// ---- 2026-12-13 (rows 18-30: bourseCommerce): edgeFrame, rib, springOf, screenRound, reveal, Tracery/traceryWindow, pilaster ----

// gothic.ts:55 The wall from a to b, u in metres from a, facing away from `inside` (any point within the building).
struct EdgeFrame : Frame { double L = 1; };
inline EdgeFrame edgeFrame(MeshBuilder& out, const P2& a, const P2& b, const P2& inside = P2{0, 0}) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  double nx = tz;
  double nz = -tx;
  if (nx * (a.x - inside.x) + nz * (a.z - inside.z) < 0) { nx = -nx; nz = -nz; }
  EdgeFrame f;
  f.out = &out;
  f.L = L;
  f.P = [a, tx, tz, nx, nz](double u, double y, double d) -> V3 { return {a.x + tx * u + nx * d, y, a.z + tz * u + nz * d}; };
  f.n = {nx, 0, nz};
  f.t = {tx, 0, tz};
  return f;
}

// gothic.ts:79 The same bar with its two sides running back from `d1` to `d0`: 6 triangles, for the bars whose side is seen.
inline void rib(const Frame& fr, const UP& a, const UP& b, double w, double d0, double d1, const Rgb& c) {
  bar(fr, a, b, w, d1, c);
  const double L = jsOr1(jsHypot({b[0] - a[0], b[1] - a[1]}));
  const double su = -(b[1] - a[1]) / L;
  const double sy = (b[0] - a[0]) / L;
  const Rgb dark = shade(c, 0.78);
  for (double s : {-1.0, 1.0}) {
    const double pu = su * s * (w / 2);
    const double py = sy * s * (w / 2);
    const V3 nn{fr.t[0] * su * s, sy * s, fr.t[2] * su * s};
    fr.out->quad({{fr.P(a[0] + pu, a[1] + py, d0), fr.P(b[0] + pu, b[1] + py, d0), fr.P(b[0] + pu, b[1] + py, d1), fr.P(a[0] + pu, a[1] + py, d1)}}, nn, UVQ, dark, FIXED);
  }
}

// gothic.ts:107 Where an opening `w` wide and `h` tall from y0 springs. A round head is a half circle; a pointed one rises 0.85 w.
inline double springOf(double y0, double w, double h, Head head) { return y0 + std::max(h * 0.4, h - (head == Head::round ? w / 2 : w * 0.85)); }

// gothic.ts:143 The stone wall round an arched opening, `d` out: the piers, the sill's part and the spandrels up to `top`.
inline void screenRound(const Frame& fr, double u, double y0, const std::vector<UP>& edge, double w, double u0, double u1, double base, double top, double d, const Rgb& c) {
  rect(fr, u0, u - w / 2, base, top, d, c);
  rect(fr, u + w / 2, u1, base, top, d, c);
  if (y0 > base) rect(fr, u - w / 2, u + w / 2, base, y0, d, c);
  // the spandrels, and over a round head the wall between the crown and `top`
  for (size_t i = 0; i + 1 < edge.size(); i++) {
    fr.out->quad({{fr.P(edge[i][0], edge[i][1], d), fr.P(edge[i + 1][0], edge[i + 1][1], d), fr.P(edge[i + 1][0], top, d), fr.P(edge[i][0], top, d)}}, fr.n, UVQ, c, FIXED);
  }
}

// gothic.ts:154 The reveal: jambs and soffit from the screen back to the glass; `d0` the back.
inline void reveal(const Frame& fr, double u, double y0, double spring, const std::vector<UP>& edge, double w, double d0, double d1, const Rgb& c) {
  for (double s : {-1.0, 1.0}) {
    const V3 nn{-s * fr.t[0], 0, -s * fr.t[2]};
    fr.out->quad({{fr.P(u + s * w / 2, y0, d0), fr.P(u + s * w / 2, spring, d0), fr.P(u + s * w / 2, spring, d1), fr.P(u + s * w / 2, y0, d1)}}, nn, UVQ, c, FIXED);
  }
  for (size_t i = 0; i + 1 < edge.size(); i++) {
    const double ua = edge[i][0], ya = edge[i][1];
    const double ub = edge[i + 1][0], yb = edge[i + 1][1];
    const double cu = (ua + ub) / 2 - u;
    const double cy = (ya + yb) / 2 - spring;
    const double l = jsOr1(jsHypot({cu, cy}));
    const V3 nn{(-cu / l) * fr.t[0], -cy / l, (-cu / l) * fr.t[2]};
    fr.out->quad({{fr.P(ua, ya, d0), fr.P(ub, yb, d0), fr.P(ub, yb, d1), fr.P(ua, ya, d1)}}, nn, UVQ, c, FIXED);
  }
}

// gothic.ts:170
struct Tracery {
  Rgb stone{}, glass{};
  Head head = Head::round;   // round-headed (Saint-Eustache's aisles, its Renaissance dress) or pointed
  int lights = 1;            // lights across, 1 for a plain lancet
  std::optional<int> transoms;   // horizontal bars across the lights (default 1 where the window is more than three times as tall as a light)
  bool far = false;          // the net without its sub-arches and oculus, for anything high up or across the building
  struct Screen { double u0, u1, base, top, d; };
  std::optional<Screen> screen;   // a stone screen standing `d` out of the wall, the window cut through it with its reveal back to the glass
};

// gothic.ts:193 A TRACERY WINDOW centred at `u`, `w` wide, `h` from y0 to the crown: dark glass and a pale stone net. 40-100 triangles.
inline void traceryWindow(const Frame& fr, double u, double y0, double w, double h, const Tracery& o) {
  const double spring = springOf(y0, w, h, o.head);
  const double rise = y0 + h - spring;
  const int k = o.far ? 6 : 8;
  const auto edge = archEdge(u, spring, w, rise, o.head, k);
  const double front = o.screen ? o.screen->d : 0.12;
  const double glassD = 0.03;
  const double netD = std::max(0.06, front * 0.5);
  const double sw = std::max(0.09, w * 0.035);
  fillOpening(fr, u, y0, spring, edge, w, glassD, o.glass);
  if (o.screen) {
    const Tracery::Screen& s = *o.screen;
    screenRound(fr, u, y0, edge, w, s.u0, s.u1, s.base, s.top, s.d, o.stone);
    reveal(fr, u, y0, spring, edge, w, glassD, s.d, shade(o.stone, 0.66));
    // the sill: what the light catches, sloping out of the window
    rect(fr, u - w / 2 - 0.1, u + w / 2 + 0.1, y0 - 0.14, y0, s.d + 0.06, shade(o.stone, 1.05));
  } else {
    // a rim in place of a screen: the jambs and the arch as bars standing on the wall
    const double t = std::max(0.14, w * 0.06);
    for (double s : {-1.0, 1.0}) bar(fr, {u + s * (w / 2 + t / 2), y0}, {u + s * (w / 2 + t / 2), spring}, t, front, o.stone);
    for (size_t i = 0; i + 1 < edge.size(); i++) {
      auto out = [&](const UP& p) -> UP {
        const double cu = p[0] - u;
        const double cy = p[1] - spring;
        const double l = jsOr1(jsHypot({cu, cy}));
        return {p[0] + (cu / l) * (t / 2), p[1] + (cy / l) * (t / 2)};
      };
      bar(fr, out(edge[i]), out(edge[i + 1]), t, front, o.stone);
    }
    rect(fr, u - w / 2 - t, u + w / 2 + t, y0 - t, y0, front, o.stone);
  }
  if (o.lights <= 1) return;
  const double lw = w / o.lights;
  // the mullions, solid: their sides are the depth a rider sees going by; only the first is worth the sides high up
  for (int i = 1; i < o.lights; i++) {
    const double m = u - w / 2 + i * lw;
    if (o.far) bar(fr, {m, y0}, {m, spring}, sw, netD, o.stone);
    else rib(fr, {m, y0}, {m, spring}, sw, glassD, netD, o.stone);
  }
  const int transoms = o.transoms ? *o.transoms : (spring - y0 > lw * 3 ? 1 : 0);
  for (int i = 1; i <= transoms; i++) {
    const double y = y0 + ((spring - y0) * i) / (transoms + 1);
    bar(fr, {u - w / 2, y}, {u + w / 2, y}, sw * 0.8, netD, o.stone);
  }
  if (o.far) {
    // the head: the mullions carried up to the arch, which from far off is the whole of the net
    for (int i = 1; i < o.lights; i++) {
      const double m = u - w / 2 + i * lw;
      const double q = (m - u) / (w / 2);
      const double yTop = spring + rise * std::sqrt(std::max(0.0, 1 - q * q)) * (o.head == Head::round ? 1 : 0.86);
      bar(fr, {m, spring}, {m + (m - u) * 0.3, yTop}, sw * 0.8, netD, o.stone);
    }
    return;
  }
  // each light's own arch
  for (int i = 0; i < o.lights; i++) {
    const double m = u - w / 2 + (i + 0.5) * lw;
    const auto a = archEdge(m, spring, lw, o.head == Head::round ? lw / 2 : lw * 0.8, o.head, 4);
    for (size_t j = 0; j + 1 < a.size(); j++) bar(fr, a[j], a[j + 1], sw * 0.7, netD, o.stone);
  }
  // the oculus in what is left of the head, and the bars out to the arch
  const double headLeft = rise - (o.head == Head::round ? lw / 2 : lw * 0.8);
  if (headLeft > 0.5) {
    const double r = std::min(headLeft * 0.33, w * 0.17);
    const double cy = spring + (o.head == Head::round ? lw / 2 : lw * 0.8) + headLeft * 0.42;
    for (int i = 0; i < 6; i++) {
      const double a0 = ((double)i / 6) * M_PI * 2;
      const double a1 = ((double)(i + 1) / 6) * M_PI * 2;
      bar(fr, {u + jsCos(a0) * r, cy + jsSin(a0) * r}, {u + jsCos(a1) * r, cy + jsSin(a1) * r}, sw * 0.7, netD, o.stone);
    }
    for (double s : {-1.0, 1.0}) {
      bar(fr, {u + s * r * 0.8, cy - r * 0.6}, {u + s * lw * (o.lights % 2 ? 0.5 : 1), spring + lw * 0.42}, sw * 0.6, netD, o.stone);
      bar(fr, {u + s * r * 0.8, cy + r * 0.6}, {u + s * w * 0.3, spring + rise * 0.8}, sw * 0.6, netD, o.stone);
    }
  }
}

// gothic.ts:396 A PILASTER on the wall at u from y0 to y1, `w` wide, standing `d` out: a base, a fluted shaft (two dark lines), and a capital
// that flares to an abacus. About 30 triangles.
inline void pilaster(const Frame& fr, double u, double y0, double y1, double w, double d, const Rgb& stone) {
  const double capH = std::min(1.0, w * 1.05);
  const double baseH = w * 0.55;
  const double hw = w / 2;
  boxOn(fr, u - hw - 0.08, u + hw + 0.08, y0, y0 + baseH, 0, d + 0.08, shade(stone, 1.03));
  boxOn(fr, u - hw, u + hw, y0 + baseH, y1 - capH, 0, d, stone);
  for (double s : {-0.3, 0.3}) rect(fr, u + s * w - 0.025, u + s * w + 0.025, y0 + baseH + 0.15, y1 - capH - 0.15, d + 0.01, shade(stone, 0.7));
  // the bell, flaring out of the shaft's head, and the abacus
  const double yb = y1 - capH;
  const double ya = y1 - capH * 0.25;
  const double flare = w * 0.18;
  const Rgb c = shade(stone, 1.03);
  fr.out->quad({{fr.P(u - hw, yb, d), fr.P(u + hw, yb, d), fr.P(u + hw + flare, ya, d + flare), fr.P(u - hw - flare, ya, d + flare)}}, fr.n, UVQ, c, FIXED);
  for (double s : {-1.0, 1.0}) {
    fr.out->quad({{fr.P(u + s * hw, yb, d), fr.P(u + s * hw, yb, 0), fr.P(u + s * (hw + flare), ya, 0), fr.P(u + s * (hw + flare), ya, d + flare)}}, {fr.t[0] * s, 0, fr.t[2] * s}, UVQ, shade(c, 0.86), FIXED);
  }
  boxOn(fr, u - hw - flare - 0.05, u + hw + flare + 0.05, ya, y1, 0, d + flare + 0.05, c);
}

// gothic.ts:269
struct Rose {
  Rgb stone{}, glass{};
  std::optional<int> spokes;     // radiating bars (default 12); fewer on a small rose
  std::optional<double> d;       // how far its frame stands out of the wall (default 0.3)
  std::optional<double> panel;   // a square panel of wall round it, half this wide, at the frame's depth: the rose cut through a stone sheet
  bool far = false;
};

// gothic.ts:285 A ROSE WINDOW at (u, y), `r` to the glass's edge: a moulded rim with its reveal back to the glass, a hub, spokes out of it to a
// ring, and between the spokes the pointed heads of the petals. 50 triangles `far`, about 270 near.
inline void roseWindow(const Frame& fr, double u, double y, double r, const Rose& o) {
  const int n = o.spokes ? *o.spokes : 12;
  const double d = o.d ? *o.d : 0.3;
  const double g = 0.04;
  const int k = o.far ? 12 : 16;
  auto at = [&](double a, double rr) -> UP { return {u + jsCos(a) * rr, y + jsSin(a) * rr}; };   // :292
  const double net = d * 0.5;
  const double t = r * 0.09;
  // the glass: two wedges to the quad
  for (int i = 0; i < k; i += 2) {
    const UP a = at((double(i) / k) * M_PI * 2, r), b = at((double(i + 1) / k) * M_PI * 2, r), c = at((double(i + 2) / k) * M_PI * 2, r);
    fr.out->quad({{fr.P(u, y, g), fr.P(a[0], a[1], g), fr.P(b[0], b[1], g), fr.P(c[0], c[1], g)}}, fr.n, UVQ, o.glass, FIXED);
  }
  const Rgb dark = shade(o.stone, 0.66);
  for (int i = 0; i < k; i++) {
    const double a0 = (double(i) / k) * M_PI * 2;
    const double a1 = (double(i + 1) / k) * M_PI * 2;
    const UP p0 = at(a0, r), p1 = at(a1, r);
    const UP q0 = at(a0, r + t), q1 = at(a1, r + t);
    // the rim, and its reveal back to the glass
    fr.out->quad({{fr.P(p0[0], p0[1], d), fr.P(p1[0], p1[1], d), fr.P(q1[0], q1[1], d), fr.P(q0[0], q0[1], d)}}, fr.n, UVQ, shade(o.stone, 1.05), FIXED);
    if (!o.far) {
      const double am = (a0 + a1) / 2;
      const V3 nn{-jsCos(am) * fr.t[0], -jsSin(am), -jsCos(am) * fr.t[2]};
      fr.out->quad({{fr.P(p0[0], p0[1], g), fr.P(p1[0], p1[1], g), fr.P(p1[0], p1[1], d), fr.P(p0[0], p0[1], d)}}, nn, UVQ, dark, FIXED);
    }
  }
  if (o.panel) {
    // the sheet of wall round it: a fan from each corner to its quarter of the rim
    const double w = *o.panel;
    for (int q = 0; q < 4; q++) {
      const double a0 = (double(q) / 4) * M_PI * 2;
      const double cu = u + (q == 0 || q == 3 ? w : -w);
      const double cy = y + (q < 2 ? w : -w);
      for (int i = 0; i < k / 4; i++) {
        const UP p0 = at(a0 + (double(i) / k) * M_PI * 2, r + t * 0.5);
        const UP p1 = at(a0 + (double(i + 1) / k) * M_PI * 2, r + t * 0.5);
        fr.out->quad({{fr.P(cu, cy, d), fr.P(p0[0], p0[1], d), fr.P(p1[0], p1[1], d), fr.P(cu, cy, d)}}, fr.n, UVQ, o.stone, FIXED);
      }
    }
  }
  const double sw = std::max(0.08, r * 0.035);
  const double hub = r * 0.16;
  const double ring = r * 0.62;
  // the hub, as a disc in stone
  for (int i = 0; i < 6; i += 2) {
    const UP a = at((double(i) / 6) * M_PI * 2, hub), b = at((double(i + 1) / 6) * M_PI * 2, hub), c = at((double(i + 2) / 6) * M_PI * 2, hub);
    fr.out->quad({{fr.P(u, y, net), fr.P(a[0], a[1], net), fr.P(b[0], b[1], net), fr.P(c[0], c[1], net)}}, fr.n, UVQ, shade(o.stone, 1.05), FIXED);
  }
  for (int i = 0; i < n; i++) {
    const double a = (double(i) / n) * M_PI * 2;
    const double b = ((i + 0.5) / n) * M_PI * 2;
    const double c = (double(i + 1) / n) * M_PI * 2;
    if (o.far) { bar(fr, at(a, hub), at(a, r), sw, net, o.stone); continue; }
    rib(fr, at(a, hub), at(a, r), sw * 1.2, g, net, o.stone);
    // the ring across the spokes, and a petal's pointed head between each pair
    bar(fr, at(a, ring), at(c, ring), sw * 0.8, net, o.stone);
    bar(fr, at(a, r * 0.8), at(b, r * 0.97), sw * 0.7, net, o.stone);
    bar(fr, at(c, r * 0.8), at(b, r * 0.97), sw * 0.7, net, o.stone);
    // the inner bar halving the petal, out from the ring
    bar(fr, at(b, ring), at(b, r * 0.97), sw * 0.6, net, o.stone);
  }
}

// gothic.ts:349
struct BalustradeOpts {
  Rgb stone{};
  std::optional<double> d;       // how far its front stands out of the wall (default 0.4)
  std::optional<double> pitch;   // baluster spacing (default 0.75; 1.2 and more high up, where they only make a line of shadow)
  std::optional<double> every;   // a pedestal every this many balusters (default 6)
};

// gothic.ts:364 A BALUSTRADE along the wall from u0 to u1 standing on y, `h` tall: a plinth, a rail, pedestals, and between them balusters of two
// faces each. 8 triangles a rail and 4 a baluster.
inline void gothicBalustrade(const Frame& fr, double u0, double u1, double y, double h, const BalustradeOpts& o) {
  const double d = o.d ? *o.d : 0.4;
  const double pitch = o.pitch ? *o.pitch : 0.75;
  const double every = o.every ? *o.every : 6;
  const double plinth = h * 0.16;
  const double rail = h * 0.14;
  boxOn(fr, u0, u1, y, y + plinth, 0, d, o.stone);
  boxOn(fr, u0, u1, y + h - rail, y + h, 0, d + 0.04, shade(o.stone, 1.04), true);
  const double n = std::max(2.0, jsRound((u1 - u0) / pitch));
  const double step = (u1 - u0) / n;
  const double yb0 = y + plinth;
  const double yb1 = y + h - rail;
  const double hw = std::min(0.12, step * 0.26);
  for (int i = 0; i <= n; i++) {
    const double u = u0 + i * step;
    if (std::fmod(double(i), every) == 0) {
      boxOn(fr, u - 0.2, u + 0.2, yb0, yb1, 0, d + 0.03, shade(o.stone, 1.02));
      continue;
    }
    // two faces meeting at the front: a square baluster set corner-on, lit differently on its two sides
    const double dm = d - 0.04;
    const V3 nl{fr.n[0] * 0.7 - fr.t[0] * 0.7, 0, fr.n[2] * 0.7 - fr.t[2] * 0.7};
    const V3 nr{fr.n[0] * 0.7 + fr.t[0] * 0.7, 0, fr.n[2] * 0.7 + fr.t[2] * 0.7};
    fr.out->quad({{fr.P(u - hw, yb0, dm - hw), fr.P(u, yb0, dm), fr.P(u, yb1, dm), fr.P(u - hw, yb1, dm - hw)}}, nl, UVQ, o.stone, FIXED);
    fr.out->quad({{fr.P(u, yb0, dm), fr.P(u + hw, yb0, dm - hw), fr.P(u + hw, yb1, dm - hw), fr.P(u, yb1, dm)}}, nr, UVQ, shade(o.stone, 0.92), FIXED);
  }
}

// gothic.ts:434 A PINNACLE, stacked: a shaft, a wider gabled tier with a dark slit, a slimmer tier, and a needle. (gothic::pinnacle, not kit's.)
inline void pinnacle(MeshBuilder& out, double x, double z, double y0, double h, double w, const Rgb& c, int tiers = 1) {
  const double hw = w * 0.72;
  const double shaft = h * (tiers > 1 ? 0.3 : 0.42);
  prism(out, x, z, y0, y0 + shaft, hw, 4, c, FIXED, hw, false);
  double y = y0 + shaft;
  const double stage = h * 0.2;
  prism(out, x, z, y, y + stage * 0.35, hw, 4, shade(c, 1.05), FIXED, hw * 1.22, false);
  prism(out, x, z, y + stage * 0.35, y + stage, hw * 1.22, 4, shade(c, 0.98), FIXED, hw * 0.72, false);
  y += stage;
  if (tiers > 1) {
    prism(out, x, z, y, y + stage * 0.8, hw * 0.62, 4, c, FIXED, hw * 0.62, false);
    y += stage * 0.8;
  }
  prism(out, x, z, y, y0 + h, hw * 0.62, 4, shade(c, 1.04), FIXED, 0.03, false);
}

// gothic.ts:456 ONE FLIGHT OF A FLYING BUTTRESS, from the head of a pier to the wall it holds up: the arch that reads, not a beam. `w` its
// thickness across, `k` the arc's segments. (`o` = { k?, drop?, thin? })
struct FlyerOpts { std::optional<int> k; std::optional<double> drop, thin; };
inline void flyingButtress(MeshBuilder& out, const V3& pier, const V3& wall, double w, const Rgb& c, const FlyerOpts& o = {}) {
  const int k = o.k ? *o.k : 4;
  const double dx = wall[0] - pier[0];
  const double dz = wall[2] - pier[2];
  const double span = jsOr1(jsHypot({dx, dz}));
  const double tx = dx / span;
  const double tz = dz / span;
  const double sx = tz * (w / 2);
  const double sz = -tx * (w / 2);
  const double thin = o.thin ? *o.thin : std::max(0.3, span * 0.07);
  const double drop = o.drop ? *o.drop : span * 0.55;
  auto top = [&](double t) { return pier[1] + (wall[1] - pier[1]) * t; };
  // the soffit's quadratic: it starts `drop` under the top at the pier and ends `thin` under it at the wall
  const double y0 = pier[1] - drop;
  const double y2 = wall[1] - thin;
  const double y1 = y2 - thin * 0.3;
  auto under = [&](double t) { return (1 - t) * (1 - t) * y0 + 2 * (1 - t) * t * y1 + t * t * y2; };
  auto pt = [&](double t, double y, double s) -> V3 { return {pier[0] + dx * t + sx * s, y, pier[2] + dz * t + sz * s}; };
  const V3 nSide{tz, 0, -tx};
  const double upN = jsHypot({wall[1] - pier[1], span});
  const V3 topN{(-tx * (wall[1] - pier[1])) / upN, span / upN, (-tz * (wall[1] - pier[1])) / upN};
  out.quad({{pt(0, top(0), -1), pt(0, top(0), 1), pt(1, top(1), 1), pt(1, top(1), -1)}}, topN, UVQ, shade(c, 1.04), FIXED);
  for (int i = 0; i < k; i++) {
    const double a = double(i) / k;
    const double b = double(i + 1) / k;
    for (double s : {-1.0, 1.0}) {
      out.quad({{pt(a, under(a), s), pt(b, under(b), s), pt(b, top(b), s), pt(a, top(a), s)}}, {nSide[0] * s, 0, nSide[2] * s}, UVQ, c, FIXED);
    }
    const double dyu = under(b) - under(a);
    const double l = jsHypot({dyu, span / k});
    const V3 nu{(tx * dyu) / l, -(span / k) / l, (tz * dyu) / l};
    out.quad({{pt(a, under(a), -1), pt(b, under(b), -1), pt(b, under(b), 1), pt(a, under(a), 1)}}, nu, UVQ, shade(c, 0.7), FIXED);
  }
}

// gothic.ts:504
struct PortalOpts {
  Rgb stone{}, dark{}, door{};
  std::optional<double> depth;    // how deep the arch is, in all (default 1.0): the first order at the wall's face this far out, the last at 0.1
  std::optional<int> orders;      // receding orders of moulding (default 3)
  Head head = Head::round;        // TS default 'round'
};

// gothic.ts:520 A DEEP ARCHED PORTAL at `u`, `w` wide at its outermost and `h` to its crown: receding orders of moulding, each with its reveal; at
// the back, paired doors either side of a central pier under a lintel, and over the lintel a FAN of tracery in dark glass.
inline void gothicPortal(const Frame& fr, double u, double y0, double w, double h, const PortalOpts& o) {
  const int orders = o.orders ? *o.orders : 3;
  const double depth = o.depth ? *o.depth : 1.0;
  const Head head = o.head;
  const int k = 8;
  struct Edge { std::vector<UP> edge; double spring; };
  auto edgeOf = [&](double ww, double hh) -> Edge {
    const double spring = springOf(y0, ww, hh, head);
    return {archEdge(u, spring, ww, y0 + hh - spring, head, k), spring};
  };
  const Rgb dark = shade(o.stone, 0.62);
  // from the outer order in: each a flat ring of stone at its depth, and a reveal back to the next
  for (int j = 0; j < orders; j++) {
    const double f0 = 1 - (j * 0.34) / orders;
    const double f1 = 1 - ((j + 1) * 0.34) / orders;
    const double d0 = 0.1 + (depth - 0.1) * (1 - double(j) / orders);
    const double d1 = 0.1 + (depth - 0.1) * (1 - double(j + 1) / orders);
    const Edge a = edgeOf(w * f0, h * (0.76 + 0.24 * f0));
    const Edge b = edgeOf(w * f1, h * (0.76 + 0.24 * f1));
    const Rgb c = shade(o.stone, 1.05 - j * 0.06);
    for (int i = 0; i < k; i++) {
      fr.out->quad({{fr.P(a.edge[i][0], a.edge[i][1], d0), fr.P(a.edge[i + 1][0], a.edge[i + 1][1], d0), fr.P(b.edge[i + 1][0], b.edge[i + 1][1], d0), fr.P(b.edge[i][0], b.edge[i][1], d0)}}, fr.n, UVQ, c, FIXED);
    }
    for (double s : {-1.0, 1.0}) rect(fr, s < 0 ? u - w * f0 / 2 : u + w * f1 / 2, s < 0 ? u - w * f1 / 2 : u + w * f0 / 2, y0, std::min(a.spring, b.spring), d0, c);
    reveal(fr, u, y0, b.spring, b.edge, w * f1, d1, d0, dark);
  }
  // the back of the arch: the last order's opening
  const double fin = 1 - 0.34;
  const Edge fe = edgeOf(w * fin, h * (0.76 + 0.24 * fin));
  const std::vector<UP>& edge = fe.edge;
  const double spring = fe.spring;
  const double ww = w * fin;
  const double back = 0.1;
  const double lintel = y0 + (spring - y0) * 0.92;
  fillOpening(fr, u, lintel, spring, edge, ww, back - 0.02, o.dark);
  rect(fr, u - ww / 2, u + ww / 2, y0, lintel, back - 0.02, o.door);
  // the lintel, the central pier between the doors, and the doors' own panels
  boxOn(fr, u - ww / 2, u + ww / 2, lintel - 0.18, lintel + 0.18, back - 0.02, back + 0.15, shade(o.stone, 1.03));
  boxOn(fr, u - 0.22, u + 0.22, y0, lintel - 0.18, back - 0.02, back + 0.25, o.stone);
  for (double s : {-1.0, 1.0}) {
    const double c = u + s * ww / 4;
    rect(fr, c - 0.03, c + 0.03, y0, lintel - 0.18, back, shade(o.door, 0.55));
    rect(fr, c - ww / 4 + 0.3, c + ww / 4 - 0.3, y0 + (lintel - y0) * 0.5, y0 + (lintel - y0) * 0.53, back, shade(o.door, 0.6));
  }
  // the fan: spokes from the lintel's middle to the arch, a small half-wheel at their foot
  const UP m{u, lintel + 0.18};
  const double rise = y0 + h * (0.76 + 0.24 * fin) - lintel;
  (void)rise;
  for (int i = 1; i < 7; i++) {
    const double a = (double(i) / 7) * M_PI;
    const double cc = jsCos(a) / (ww / 2), ss = jsSin(a) / rise;
    const double r = std::sqrt(1 / (cc * cc + ss * ss));
    bar(fr, {m[0] + jsCos(a) * 0.5, m[1] + jsSin(a) * 0.5}, {m[0] + jsCos(a) * r, m[1] + jsSin(a) * r}, 0.1, back + 0.02, o.stone);
  }
  for (int i = 0; i < 4; i++) {
    const double a0 = (double(i) / 4) * M_PI;
    const double a1 = (double(i + 1) / 4) * M_PI;
    bar(fr, {m[0] + jsCos(a0) * 0.55, m[1] + jsSin(a0) * 0.55}, {m[0] + jsCos(a1) * 0.55, m[1] + jsSin(a1) * 0.55}, 0.12, back + 0.02, o.stone);
  }
}

}  // namespace gothic
}  // namespace geo
