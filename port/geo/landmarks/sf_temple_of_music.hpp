// sf_temple_of_music.hpp — PORT-ONLY: the Spreckels Temple of Music (1900, Reid Brothers), the bandshell of Golden Gate Park, in place of sf_lmt1.hpp's plain one (the owner, D7).
// A frame of its own: u along the front, y up, o out of the front; o = 0 is the pavilion's front wall. Size from OSM's outline: pavilion 17.7 m wide, wings 17.4 m long and 6.5 m deep, 2.8 m back; 21 m high.
// Carved work (spandrels, friezes) is relief kind 7 of shaders/wall-relief.gdshaderinc; dentils are its kind 4.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../tune.hpp"
namespace geo {
namespace sf_temple_music {
TUNE(double, TM_HALF, 8.85); TUNE(double, TM_ARCH, 6.05); TUNE(double, TM_SPRING, 8.3); TUNE(double, TM_WING, 17.4); TUNE(double, TM_WING_D, 6.4); TUNE(double, TM_WING_BACK, 2.8); TUNE(double, TM_DEEP, 12.5);
TUNE(double, TM_STAGE, 1.35); TUNE(double, TM_WFLOOR, 1.2); TUNE(double, TM_WCOL, 5.9); TUNE(double, TM_APRON, 6.5); TUNE(double, TM_TOP, 21.2); TUNE(double, TM_SUNK, 0.8);
struct Pen {
  MeshBuilder& out; P2 c; double tx, tz, nx, nz;
  V3 P(double u, double y, double o) const { return {c.x + tx * u + nx * o, y, c.z + tz * u + nz * o}; }
  V3 N(double u, double y, double o) const { const double l = std::max(1e-9, std::sqrt(u * u + y * y + o * o)); u /= l; y /= l; o /= l; return {tx * u + nx * o, y, tz * u + nz * o}; }
  void quad(const std::array<V3, 4>& p, const V3& n, const Rgb& col, double tag) { out.quad({{P(p[0][0], p[0][1], p[0][2]), P(p[1][0], p[1][1], p[1][2]), P(p[2][0], p[2][1], p[2][2]), P(p[3][0], p[3][1], p[3][2])}}, N(n[0], n[1], n[2]), UVQ, col, tag); }
  /** with a normal at every corner: round things */
  void soft(const std::array<V3, 4>& p, const std::array<V3, 4>& n, const Rgb& col, double tag) {
    quad(p, {n[0][0] + n[1][0] + n[2][0] + n[3][0], n[0][1] + n[1][1] + n[2][1] + n[3][1], n[0][2] + n[1][2] + n[2][2] + n[3][2]}, col, tag);
    double* w = &out.normals[out.normals.size() - 12]; for (int i = 0; i < 4; i++) { const V3 m = N(n[i][0], n[i][1], n[i][2]); for (int k = 0; k < 3; k++) w[i * 3 + k] = m[k]; }
  }
  void box(double u0, double u1, double y0, double y1, double o0, double o1, const Rgb& col, double tag, bool under = true) {
    if (u0 > u1) std::swap(u0, u1);
    quad({{{u0, y0, o1}, {u1, y0, o1}, {u1, y1, o1}, {u0, y1, o1}}}, {0, 0, 1}, col, tag); quad({{{u0, y0, o0}, {u1, y0, o0}, {u1, y1, o0}, {u0, y1, o0}}}, {0, 0, -1}, col, tag);
    quad({{{u0, y0, o0}, {u0, y0, o1}, {u0, y1, o1}, {u0, y1, o0}}}, {-1, 0, 0}, col, tag); quad({{{u1, y0, o0}, {u1, y0, o1}, {u1, y1, o1}, {u1, y1, o0}}}, {1, 0, 0}, col, tag);
    quad({{{u0, y1, o0}, {u1, y1, o0}, {u1, y1, o1}, {u0, y1, o1}}}, {0, 1, 0}, col, tag); if (under) quad({{{u0, y0, o0}, {u1, y0, o0}, {u1, y0, o1}, {u0, y0, o1}}}, {0, -1, 0}, col, tag);
  }
  /** turned round an upright axis: {height, radius}, the same height twice makes an edge */
  void turned(double u, double o, const std::vector<std::array<double, 2>>& pr, int n, const Rgb& col, double tag) {
    for (size_t k = 1; k < pr.size(); k++) { const double y0 = pr[k - 1][0], r0 = pr[k - 1][1], y1 = pr[k][0], r1 = pr[k][1], dy = y1 - y0, dr = r1 - r0; if (std::fabs(dy) + std::fabs(dr) < 1e-6) continue;
      for (int i = 0; i < n; i++) { const double a = 2 * M_PI * i / n, b = 2 * M_PI * (i + 1) / n, ca = std::cos(a), sa = std::sin(a), cb = std::cos(b), sb = std::sin(b); const V3 na{ca * dy, -dr, sa * dy}, nb{cb * dy, -dr, sb * dy};
        soft({{{u + ca * r0, y0, o + sa * r0}, {u + cb * r0, y0, o + sb * r0}, {u + cb * r1, y1, o + sb * r1}, {u + ca * r1, y1, o + sa * r1}}}, {{na, nb, nb, na}}, col, tag); } }
  }
  /** a thin carrier of drawn relief (wall-relief.gdshaderinc) on a front (side 0) or a flank (side -1, 1; u is then where the flank stands and a, b run along o) */
  void relief(int kind, int side, double at, double a, double b, double y0, double y1, const Rgb& col, double tag) {
    const double e = 0.012, x = -(100.0 + 4 * kind); std::array<V3, 4> p; V3 n;
    if (!side) { p = {{{a, y0, at + e}, {b, y0, at + e}, {b, y1, at + e}, {a, y1, at + e}}}; n = {0, 0, 1}; } else { const double u = at + side * e; if (side > 0) std::swap(a, b); p = {{{u, y0, a}, {u, y0, b}, {u, y1, b}, {u, y1, a}}}; n = {(double)side, 0, 0}; }
    out.quad({{P(p[0][0], p[0][1], p[0][2]), P(p[1][0], p[1][1], p[1][2]), P(p[2][0], p[2][1], p[2][2]), P(p[3][0], p[3][1], p[3][2])}}, N(n[0], n[1], n[2]), {{{x, 0}, {x + 1, 0}, {x + 1, 1}, {x, 1}}}, col, tag);
  }
};
/** a column from its plinth to the top of its abacus: 0 Ionic with two bolsters, 1 Corinthian with leaves */
inline void column(Pen& p, double u, double o, double y0, double h, double r, int n, bool rich, const Rgb& col, double tag) {
  p.box(u - r * 1.38, u + r * 1.38, y0, y0 + r * .42, o - r * 1.38, o + r * 1.38, col, tag, false); const double y1 = y0 + h, b = y0 + r * .42, cap = rich ? r * 2.3 : r * .78;
  p.turned(u, o, {{b, r * 1.34}, {b + r * .16, r * 1.40}, {b + r * .30, r * 1.28}, {b + r * .42, r * 1.12}, {b + r * .52, r * 1.2}, {b + r * .64, r * 1.16}, {b + r * .74, r * 1.0}, {b + h * .34, r * .99}, {b + h * .66, r * .93}, {y1 - cap - r * .12, r * .845}, {y1 - cap - r * .1, r * .93}, {y1 - cap, r * .93}}, n, col, tag);
  if (!rich) {
    p.turned(u, o, {{y1 - cap, r * .86}, {y1 - r * .42, r * 1.08}, {y1 - r * .22, r * 1.1}}, n, col, tag); p.box(u - r * 1.16, u + r * 1.16, y1 - r * .2, y1, o - r * 1.16, o + r * 1.16, col, tag);
    for (int s : {-1, 1}) { const double cu = u + s * r * 1.02, cy = y1 - r * .52, R = r * .34; const int m = 10; for (int i = 0; i < m; i++) { const double a = 2 * M_PI * i / m, c = 2 * M_PI * (i + 1) / m; const V3 na{std::cos(a), std::sin(a), 0}, nc{std::cos(c), std::sin(c), 0};
        const V3 A{cu + R * na[0], cy + R * na[1], o - r * 1.04}, B{cu + R * nc[0], cy + R * nc[1], o - r * 1.04}; V3 A1 = A, B1 = B; A1[2] = B1[2] = o + r * 1.04; p.soft({{A, B, B1, A1}}, {{na, nc, nc, na}}, col, tag);
        for (int f : {-1, 1}) { const double z = o + f * r * 1.04, z2 = z - f * r * .1; p.quad({{{A[0], A[1], z}, {B[0], B[1], z}, {cu + (B[0] - cu) * .45, cy + (B[1] - cy) * .45, z2}, {cu + (A[0] - cu) * .45, cy + (A[1] - cy) * .45, z2}}}, {0, 0, (double)f}, col, tag); } } }
    return;
  }
  p.turned(u, o, {{y1 - cap, r * .84}, {y1 - r * .9, r * .9}, {y1 - r * .3, r * 1.22}}, n, col, tag); p.box(u - r * 1.32, u + r * 1.32, y1 - r * .28, y1, o - r * 1.32, o + r * 1.32, col, tag);
  for (int row = 0; row < 3; row++) { const int m = row == 2 ? 4 : 8; const double y = y1 - cap + row * r * .62, H = row == 2 ? r * .86 : r * .84; for (int i = 0; i < m; i++) { const double a = 2 * M_PI * (i + (row == 1 ? .5 : row == 2 ? .5 : 0)) / m, ca = std::cos(a), sa = std::sin(a), w = row == 2 ? r * .2 : r * .3;
      const double rr[5] = {.90, .98, 1.10, row == 2 ? 1.62 : 1.36, row == 2 ? 1.58 : 1.34}, hh[5] = {0, .45, .80, 1.0, .84}, ww[5] = {.8, 1, .95, .6, .25};
      for (int k = 0; k < 4; k++) { const auto q = [&](int j, int s) { return V3{u + ca * r * rr[j] - sa * w * ww[j] * s, y + H * hh[j], o + sa * r * rr[j] + ca * w * ww[j] * s}; }; const double dy = H * (hh[k + 1] - hh[k]), dr = r * (rr[k + 1] - rr[k]); const V3 nn{ca * dy, -dr, sa * dy};
        p.quad({{q(k, -1), q(k, 1), q(k + 1, 1), q(k + 1, -1)}}, nn, col, tag); if (k > 1) p.quad({{q(k, -1), q(k, 1), q(k + 1, 1), q(k + 1, -1)}}, {-nn[0], -nn[1], -nn[2]}, col, tag); } } }
}
/** a moulded band round a box: {height, how far it stands out} steps */
inline void band(Pen& p, double u0, double u1, double o0, double o1, const std::vector<std::array<double, 3>>& st, const Rgb& col, double tag) { for (auto& s : st) p.box(u0 - s[2], u1 + s[2], s[0], s[1], o0 - s[2], o1 + s[2], col, tag); }

inline void build(MeshBuilder& out, const Fit& fit, const P2& c, double tx, double tz, double nx, double nz) {
  (void)fit; Pen p{out, c, tx, tz, nx, nz};
  const double ST = surfaceTag("ashlar"), PL = surfaceTag("stucco"), CO = surfaceTag("concrete");
  const Rgb SAND{.60, .56, .485}, CARVE{.63, .59, .52}, SHELL{.70, .69, .63}, DEEP{.60, .595, .55}, FLOOR{.52, .50, .46}, STEP{.60, .56, .49}, WOOD{.10, .13, .17}, DARK{.10, .10, .10};
  const double W = TM_HALF, R = TM_ARCH, Y0 = -TM_SUNK, S = TM_STAGE, YS = TM_SPRING, D = TM_DEEP, YE = 15.6;   // YE: under the entablature
  // the pavilion's block: flanks, back, roof
  for (int s : {-1, 1}) { p.quad({{{s * W, Y0, -D}, {s * W, Y0, 0}, {s * W, YE, 0}, {s * W, YE, -D}}}, {(double)s, 0, 0}, SAND, ST); for (double o : {-.75, -D + .75}) { p.box(s * W, s * (W + .22), 3.1, YE - .9, o - .65, o + .65, CARVE, ST); p.box(s * W, s * (W + .32), YE - .9, YE, o - .75, o + .75, CARVE, ST); } }
  p.quad({{{-W, Y0, -D}, {W, Y0, -D}, {W, YE, -D}, {-W, YE, -D}}}, {0, 0, -1}, SAND, ST);
  p.box(-W - .3, W + .3, Y0, .55, -D - .3, .3, SAND, ST, false); for (int s : {-1, 1}) p.box(s * W, s * (W + .18), .55, 3.1, -D - .15, 0, SAND, ST, false);
  // the front: piers beside the arch, the wall over it with its carved spandrels
  const int NA = 28; const double RO = R + .62; const auto front = [&](double u, double y) { return V3{u, y, 0}; };
  for (int s : {-1, 1}) p.quad({{front(s * W, .5), front(s * RO, .5), front(s * RO, YS), front(s * W, YS)}}, {0, 0, 1}, SAND, ST);
  const double SPT = YS + RO + .25, KW = W; for (int s : {-1, 1}) for (int k = 0; k < NA / 2; k++) {   // between the arch and the rectangle round it, in upright strips
      const double a = M_PI / 2 * k / (NA / 2), b = M_PI / 2 * (k + 1) / (NA / 2), ua = RO * std::cos(a), ub = RO * std::cos(b), ya = YS + RO * std::sin(a), yb = YS + RO * std::sin(b);
      const std::array<V3, 4> q{{{s * ua, ya, .0}, {s * ub, yb, .0}, {s * ub, SPT, .0}, {s * ua, SPT, .0}}}; std::array<V2, 4> t; for (int i = 0; i < 4; i++) t[i] = {-128.0 + (q[i][0] + KW) / (2 * KW), (q[i][1] - YS) / (SPT - YS)};
      out.quad({{p.P(q[0][0], q[0][1], .02), p.P(q[1][0], q[1][1], .02), p.P(q[2][0], q[2][1], .02), p.P(q[3][0], q[3][1], .02)}}, p.N(0, 0, 1), t, CARVE, ST); }
  for (int s : {-1, 1}) p.quad({{front(s * W, YS), front(s * RO, YS), front(s * RO, SPT), front(s * W, SPT)}}, {0, 0, 1}, SAND, ST);
  p.quad({{front(-W, SPT), front(W, SPT), front(W, YE), front(-W, YE)}}, {0, 0, 1}, SAND, ST);
  // archivolt in three steps, its soffit; the jambs
  const double ar[4] = {R, R + .22, R + .44, RO}, pr[4] = {.10, .16, .24, 0}; for (int k = 0; k < NA; k++) { const double a = M_PI * k / NA, b = M_PI * (k + 1) / NA; const V3 na{std::cos(a), std::sin(a), 0}, nb{std::cos(b), std::sin(b), 0}; const auto A = [&](const V3& n, double r, double o) { return V3{n[0] * r, YS + n[1] * r, o}; }; const auto neg = [](const V3& n) { return V3{-n[0], -n[1], 0}; };
    for (int j = 0; j < 3; j++) { p.quad({{A(na, ar[j], pr[j]), A(nb, ar[j], pr[j]), A(nb, ar[j + 1], pr[j]), A(na, ar[j + 1], pr[j])}}, {0, 0, 1}, CARVE, ST); if (j) p.soft({{A(na, ar[j], pr[j - 1]), A(nb, ar[j], pr[j - 1]), A(nb, ar[j], pr[j]), A(na, ar[j], pr[j])}}, {{neg(na), neg(nb), neg(nb), neg(na)}}, CARVE, ST); }
    p.soft({{A(na, RO, 0), A(nb, RO, 0), A(nb, RO, pr[2]), A(na, RO, pr[2])}}, {{na, nb, nb, na}}, CARVE, ST); p.soft({{A(na, R, pr[0]), A(nb, R, pr[0]), A(nb, R, -.9), A(na, R, -.9)}}, {{neg(na), neg(nb), neg(nb), neg(na)}}, CARVE, ST); }
  for (int s : {-1, 1}) { p.box(s * R, s * RO, S, YS - .5, -.9, .12, CARVE, ST); p.box(s * (R - .1), s * (RO + .12), YS - .5, YS, -.9, .3, CARVE, ST); p.box(s * (R - .05), s * (RO + .1), S, S + .5, -.9, .28, CARVE, ST); }
  p.box(-.42, .42, YS + R - .12, YS + R + .95, -.2, .52, CARVE, ST); p.box(-.62, .62, YS + R + .8, YS + R + 1.05, -.1, .62, CARVE, ST);
  // the shell: a drum of plain wall, a cornice, a quarter sphere of coffers; its axis stands behind the arch
  const double CZ = -.9, RS = R; const int NC = 14, NR = 6; const auto sp = [&](double az, double el, double r) { return V3{r * std::cos(el) * std::cos(az), YS + r * std::sin(el), CZ - r * std::cos(el) * std::sin(az)}; };
  const auto inn = [&](double az, double el) { return V3{-std::cos(el) * std::cos(az), -std::sin(el), std::cos(el) * std::sin(az)}; };
  for (int k = 0; k < NC * 2; k++) { const double a = M_PI * k / (NC * 2), b = M_PI * (k + 1) / (NC * 2); const V3 na = inn(a, 0), nb = inn(b, 0); const auto w = [&](double az, double r, double y) { V3 v = sp(az, 0, r); v[1] = y; return v; };
    p.soft({{w(a, RS, S), w(b, RS, S), w(b, RS, YS - .45), w(a, RS, YS - .45)}}, {{na, nb, nb, na}}, SHELL, PL);
    const double cr[4][2] = {{RS, YS - .45}, {RS - .14, YS - .3}, {RS - .24, YS - .1}, {RS - .24, YS}}; for (int j = 0; j < 3; j++) p.soft({{w(a, cr[j][0], cr[j][1]), w(b, cr[j][0], cr[j][1]), w(b, cr[j + 1][0], cr[j + 1][1]), w(a, cr[j + 1][0], cr[j + 1][1])}}, {{na, nb, nb, na}}, SHELL, PL);
    p.quad({{w(a, RS - .24, YS), w(b, RS - .24, YS), w(b, RS, YS), w(a, RS, YS)}}, {0, 1, 0}, SHELL, PL); }
  const double EL = 1.30; for (int i = 0; i < NC; i++) for (int j = 0; j < NR; j++) {
      const auto el = [&](int q) { return EL * (1 - std::pow(1 - (double)q / NR, 1.18)); }; const double a0 = M_PI * i / NC, a1 = M_PI * (i + 1) / NC, e0 = el(j), e1 = el(j + 1), fr[3] = {0, .13, .25}, dp[3] = {0, .20, .36};   // rib, first step, bottom: shares of the cell, metres deeper
      const auto at = [&](int k, int ca, int ce, double r) { const double f = fr[k]; return sp(ca ? a1 + (a0 - a1) * f : a0 + (a1 - a0) * f, ce ? e1 + (e0 - e1) * f : e0 + (e1 - e0) * f, r); };
      const int C[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}}; const V3 nm = inn((a0 + a1) / 2, (e0 + e1) / 2); const V3 mid = sp((a0 + a1) / 2, (e0 + e1) / 2, RS);
      for (int s = 0; s < 4; s++) { const int* c0 = C[s]; const int* c1 = C[(s + 1) % 4]; const auto wall = [&](int k, double r0, double r1) { const V3 q0 = at(k, c0[0], c0[1], r0), q1 = at(k, c1[0], c1[1], r0); p.quad({{q0, q1, at(k, c1[0], c1[1], r1), at(k, c0[0], c0[1], r1)}}, {mid[0] - (q0[0] + q1[0]) / 2, mid[1] - (q0[1] + q1[1]) / 2, mid[2] - (q0[2] + q1[2]) / 2}, DEEP, PL); };
        p.quad({{at(0, c0[0], c0[1], RS), at(0, c1[0], c1[1], RS), at(1, c1[0], c1[1], RS), at(1, c0[0], c0[1], RS)}}, nm, SHELL, PL); wall(1, RS, RS + dp[1]);
        p.quad({{at(1, c0[0], c0[1], RS + dp[1]), at(1, c1[0], c1[1], RS + dp[1]), at(2, c1[0], c1[1], RS + dp[1]), at(2, c0[0], c0[1], RS + dp[1])}}, nm, SHELL, PL); wall(2, RS + dp[1], RS + dp[2]); }
      p.quad({{at(2, 0, 0, RS + dp[2]), at(2, 1, 0, RS + dp[2]), at(2, 1, 1, RS + dp[2]), at(2, 0, 1, RS + dp[2])}}, nm, DEEP, PL); }
  for (int i = 0; i < NC; i++) { const double a = M_PI * i / NC, b = M_PI * (i + 1) / NC; const V3 t = sp(0, M_PI / 2, RS); p.soft({{sp(a, EL, RS), sp(b, EL, RS), t, t}}, {{inn(a, EL), inn(b, EL), {0, -1, 0}, {0, -1, 0}}}, SHELL, PL); }
  // the stage: floor, door in the back wall, risers for the band, rails
  p.box(-W + .1, W - .1, Y0, S, -D + .2, .9, STEP, CO, false); p.quad({{{-R, S + .01, CZ - R}, {R, S + .01, CZ - R}, {R, S + .01, .9}, {-R, S + .01, .9}}}, {0, 1, 0}, FLOOR, CO);
  { const double z = CZ - R + .12; p.box(-.85, .85, S, S + 2.9, z - .1, z + .1, CARVE, ST); p.box(-.62, .62, S, S + 2.55, z + .1, z + .13, WOOD, 0); }
  for (int k = 0; k < 3; k++) for (int i = 0; i < 12; i++) { const double r0 = 5.3 - k * .95, r1 = r0 - .95, a = M_PI * (.07 + .86 * i / 12), b = M_PI * (.07 + .86 * (i + 1) / 12), y = S + .75 - k * .25; if (std::fabs((a + b) / 2 - M_PI / 2) < .1) continue; const auto w = [&](double az, double r, double yy) { V3 v = sp(az, 0, r); v[1] = yy; return v; };
      p.quad({{w(a, r1, y), w(b, r1, y), w(b, r0, y), w(a, r0, y)}}, {0, 1, 0}, WOOD, 0); p.quad({{w(a, r1, y - .25), w(b, r1, y - .25), w(b, r1, y), w(a, r1, y)}}, inn((a + b) / 2, 0), WOOD, 0); }
  // a giant Corinthian column on its pedestal on each side of the arch
  for (int s : {-1, 1}) { const double u = s * 7.75, o = .95; p.box(u - 1.12, u + 1.12, Y0, .7, -.1, o + 1.12, SAND, ST, false); p.box(u - .98, u + .98, .7, 2.85, -.1, o + .98, SAND, ST, false); p.box(u - 1.14, u + 1.14, 2.85, 3.12, -.1, o + 1.14, CARVE, ST); column(p, u, o, 3.12, YE - 3.12, .74, 26, true, CARVE, ST);
    p.box(u - .8, u + .8, 3.12, YE - 1.7, 0, .16, SAND, ST); }
  // the entablature, breaking forward over the columns; the attic with its end blocks
  const std::vector<std::array<double, 3>> EN = {{YE, YE + .38, .10}, {YE + .38, YE + .80, .16}, {YE + .80, YE + .92, .26}, {YE + .92, YE + 1.72, .10}, {YE + 1.72, YE + 2.22, .30}, {YE + 2.22, YE + 2.52, 1.0}, {YE + 2.52, YE + 2.74, 1.12}};
  band(p, -W, W, -D, 0, EN, CARVE, ST); for (int s : {-1, 1}) { band(p, s * 7.75 - .84, s * 7.75 + .84, -.5, 1.7, EN, CARVE, ST); p.relief(7, 0, 1.8, s * 7.75 - .94, s * 7.75 + .94, YE + .92, YE + 1.72, CARVE, ST); p.relief(7, s, s * (W + .1), -D, 0, YE + .92, YE + 1.72, CARVE, ST); p.relief(4, s, s * (W + .3), -D, 0, YE + 1.70, YE + 2.24, CARVE, ST); p.relief(4, 0, 2.0, s * 7.75 - 1.14, s * 7.75 + 1.14, YE + 1.70, YE + 2.24, CARVE, ST); }
  p.relief(7, 0, .1, -6.8, 6.8, YE + .92, YE + 1.72, CARVE, ST); p.relief(4, 0, .3, -6.6, 6.6, YE + 1.70, YE + 2.24, CARVE, ST);
  const double YA = YE + 2.74, YT = TM_TOP; p.box(-W + .3, W - .3, YA, YT, -D + .3, -.5, SAND, ST, false); p.box(-W + .1, W - .1, YT, YT + .3, -D + .1, -.25, CARVE, ST);
  for (int s : {-1, 1}) { p.box(s * 7.75 - 1.05, s * 7.75 + 1.05, YA, YT + .1, -1.6, .75, SAND, ST, false); p.box(s * 7.75 - 1.2, s * 7.75 + 1.2, YT + .1, YT + .42, -1.75, .9, CARVE, ST); p.box(s * 7.75 - .8, s * 7.75 + .8, YT + .42, YT + .8, -1.35, .5, CARVE, ST); }
  // the wings: a floor on steps, two rows of Ionic columns, entablature, balustrade
  const double F = TM_WFLOOR, H = TM_WCOL, O1 = -TM_WING_BACK, O0 = O1 - TM_WING_D, L = TM_WING, YW = F + H; const int NW = 8;
  for (int s : {-1, 1}) { const double u0 = s * W, u1 = s * (W + L); const auto lo = std::min(u0, u1), hi = std::max(u0, u1);
    p.box(lo, hi, Y0, F, O0, O1, SAND, ST, false); for (int k = 0; k < 6; k++) p.box(lo, hi, Y0, F - (k + 1) * F / 7, O1, O1 + (k + 1) * .34, STEP, CO, false);
    p.box(u1 - s * .1, u1 + s * .75, Y0, F + .15, O0, O1 + 2.3, SAND, ST, false);
    for (int k = 0; k < NW; k++) { const double u = u0 + s * (1.0 + (L - 1.75) * k / (NW - 1)); for (double o : {O1 - .62, O0 + .62}) column(p, u, o, F, H, .46, 16, false, CARVE, ST); }
    for (double o : {O0 + 2.45, O0 + 4.0}) column(p, u1 - s * .75, o, F, H, .46, 16, false, CARVE, ST);
    const std::vector<std::array<double, 3>> WE = {{YW, YW + .52, .02}, {YW + .52, YW + .62, .1}, {YW + .62, YW + 1.02, .02}, {YW + 1.02, YW + 1.2, .16}, {YW + 1.2, YW + 1.42, .55}, {YW + 1.42, YW + 1.56, .64}};
    band(p, lo + (s > 0 ? .7 : 0), hi - (s < 0 ? .7 : 0), O0, O1, WE, CARVE, ST); p.relief(4, 0, O1 + .02, lo, hi, YW + .60, YW + 1.14, CARVE, ST); p.relief(4, s, u1 + s * .02, O0, O1, YW + .60, YW + 1.14, CARVE, ST);
    for (int k = 0; k < NW - 1; k++) { const double a = u0 + s * (1.0 + (L - 1.75) * k / (NW - 1)), b = u0 + s * (1.0 + (L - 1.75) * (k + 1) / (NW - 1)); p.box(a + s * .5, b - s * .5, YW - .06, YW, O0 + 1.1, O1 - 1.1, SHELL, PL); }   // the ceiling's fields
    const double B = YW + 1.56, OF = O1 - .1; const auto rail = [&](double a0, double a1, double o0, double o1, bool alongU) { p.box(a0, a1, B, B + .22, o0, o1, SAND, ST, false); p.box(a0, a1, B + .92, B + 1.12, o0, o1, CARVE, ST); const double len = alongU ? a1 - a0 : o1 - o0; const int bays = std::max(1, (int)std::lround(std::fabs(len) / 2.4)); for (int q = 0; q <= bays; q++) { const double t = (double)q / bays, cu = alongU ? a0 + (a1 - a0) * t : (a0 + a1) / 2, co = alongU ? (o0 + o1) / 2 : o0 + (o1 - o0) * t; p.box(cu - .24, cu + .24, B, B + 1.2, co - .24, co + .24, CARVE, ST, false);
          if (q < bays) for (int g = 1; g < 7; g++) { const double tt = (q + g / 7.0) / bays; p.turned(alongU ? a0 + (a1 - a0) * tt : cu, alongU ? co : o0 + (o1 - o0) * tt, {{B + .22, .07}, {B + .40, .115}, {B + .68, .05}, {B + .92, .085}}, 6, CARVE, ST); } } };
    rail(lo + .3, hi - .3, OF - .3, OF, true); rail(u1 - s * .3 - .15, u1 - s * .3 + .15, O0 + .2, OF - .15, false); p.box(lo, hi, B, B + 1.1, O0, O0 + .25, SAND, ST, false);
  }
  // before it all: the low curved terrace and its long round steps
  const double AP = TM_APRON; const int NS = 24; const double HW = 11.5; const auto arc = [&](double t, double out_, double y) { const double u = -HW - out_ * .9 + (2 * HW + 1.8 * out_) * t, k = 2 * t - 1; return V3{u, y, .9 + (AP - .9) * std::sqrt(std::max(0.0, 1 - std::pow(std::fabs(k), 2.6))) + out_}; };
  const double tops[4] = {.95, .42, .28, .14}, outs[4] = {0, .9, 1.7, 2.5}; for (int j = 0; j < 4; j++) for (int k = 0; k < NS; k++) { const double a = (double)k / NS, b = (double)(k + 1) / NS; const V3 A = arc(a, outs[j], tops[j]), B = arc(b, outs[j], tops[j]); V3 A0 = A, B0 = B; A0[1] = B0[1] = j == 3 ? Y0 : tops[j + 1] - .02; const V3 n{A[2] - B[2], 0, B[0] - A[0]}; const Rgb& cc = j ? STEP : SAND;
      p.quad({{A0, B0, B, A}}, n, cc, j ? CO : ST); if (j) p.quad({{arc(a, outs[j - 1] - .05, tops[j]), arc(b, outs[j - 1] - .05, tops[j]), B, A}}, {0, 1, 0}, STEP, CO); else { V3 Ab = A, Bb = B; Ab[2] = Bb[2] = .8; p.quad({{Ab, Bb, B, A}}, {0, 1, 0}, FLOOR, CO);
        V3 A1 = arc(a, .12, tops[0]), B1 = arc(b, .12, tops[0]), A2 = A1, B2 = B1, A3 = arc(a, -.3, tops[0] + .16), B3 = arc(b, -.3, tops[0] + .16); A2[1] = B2[1] = tops[0] + .16; p.quad({{A1, B1, B2, A2}}, n, CARVE, ST); p.quad({{A2, B2, B3, A3}}, {0, 1, 0}, CARVE, ST); V3 A4 = A3, B4 = B3; A4[1] = B4[1] = tops[0]; p.quad({{A3, B3, B4, A4}}, {-n[0], 0, -n[2]}, CARVE, ST); } }
  for (int s : {-1, 1}) for (int k = 0; k < 4; k++) { p.box(s * 3.2, s * 5.2, .9, S - k * .1, .9, 1.25 + k * .33, STEP, CO, false); if (k == 3) for (double u : {3.2, 5.2}) { p.box(s * u - .025, s * u + .025, .95, 2.0, 2.2, 2.25, DARK, surfaceTag("metal")); p.box(s * u - .025, s * u + .025, 1.95, 2.0, .9, 2.25, DARK, surfaceTag("metal")); } }
}
}  // namespace sf_temple_music
}  // namespace geo
