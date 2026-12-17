// lmT14: paris/batch2/unesco.ts (unescoSiege). `// unesco.ts:N` tags. Names in geo::lmt14. batch2/tag.ts's block is unesco_ts::tblock.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "../earcut.hpp"

namespace geo {
namespace lmt14 {
namespace unesco_ts {
using Pair = std::array<double, 2>;
// unesco.ts:13
inline const std::vector<Pair> Y_RING = {{-0.1, -59.1}, {11.0, -85.5}, {22.8, -81.0}, {0.0, -25.4}, {-1.5, -11.6}, {1.1, -1.5}, {6.5, 8.1}, {35.5, 37.5}, {25.8, 47.1}, {-5.7, 16.1}, {-13.5, 11.8}, {-22.6, 9.5}, {-29.8, 9.2}, {-38.8, 11.2}, {-79.7, 27.9}, {-84.6, 15.3}, {-40.8, -2.6}, {-29.9, -9.7}, {-22.1, -16.7}, {-12.0, -31.0}};
inline const std::vector<Pair> HALL_RING = {{14.1, -34.4}, {45.7, -2.0}, {-11.8, 36.7}, {-36.1, 11.9}, {3.4, -45.3}};  // unesco.ts:15
constexpr double HALL_AT[2] = {-36.2, -104.7};
inline const std::array<Pair, 4> CANOPY = {{{-29.6, 10.5}, {-29.6, 23.0}, {-20.7, 10.5}, {-20.7, 23.0}}};  // unesco.ts:21
constexpr double CAN_Y_IN = 4.0, CAN_Y_OUT = 4.6, CAN_WAVE = 0, CAN_WAVES = 2, CAN_T = 0.3, CAN_LEG_V = 0.72;
constexpr int CAN_STRIPS = 24;
constexpr double CAN_SIDE = 1;
constexpr double PAVILION[4] = {-33.7, 23.1, -15.6, 33.9};  // unesco.ts:30
constexpr double PAV_H = 2.75;
constexpr int PAV_MULLIONS = 6;
inline const std::vector<Pair> SW_CANOPY = {{-19.2, -22.2}, {-25.0, -26.1}, {-28.4, -27.3}, {-33.0, -28.9}, {-25.9, -41.2}, {-23.3, -38.4}, {-20.2, -34.9}, {-13.9, -31.2}};  // unesco.ts:38
constexpr double SHELL_H[4] = {3.91, -0.126, -0.0692, 0.0498}, SHELL_T = 0.25;
constexpr int SHELL_SUB = 4;
constexpr double SW_CAN_POSTS[2][3] = {{-20.5, -33.8, 3.0}, {-26.5, -28.0, 3.4}};
constexpr double HALL_NW = 15.6, HALL_DIP = 10.8, HALL_DIP_AT = 0.6, HALL_SE = 13.2, FOLD_AMP = 1.1, FOLD_W = 2.05, REC_D = 1.4, REC_TIP = 3.0;  // unesco.ts:50
constexpr double HALL_BAND = 0.9, RIB_TOP = 0.18;
constexpr double HALL_BAY = 2.6;
constexpr int HALL_STOREYS = 3;
constexpr double ANDO[2] = {3.7, -94.7}, ANDO_R = 3.5, ANDO_H = 7.0;
constexpr double Y_TOP = 28.4;  // unesco.ts:63
constexpr double BAY = 3.4, WIN_W = 2.5, WIN_H = 1.75, SILL = 0.85, REVEAL = 0.22, SUN_GRID_NZ = 0.35;
constexpr double SUN_D = 0.85, SUN_FIN = 0.28, SUN_T = 0.3, SPANDREL = 1.0;

// tag.ts:5
inline void tblock(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour, double tag = 0) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}
inline Ring P(const std::vector<Pair>& r) { Ring o; for (const Pair& p : r) o.push_back(P2{p[0], p[1]}); return o; }
inline V3 cross3(const V3& e, const V3& f) { return {e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0]}; }
inline V3 sub3(const V3& b, const V3& a) { return {b[0] - a[0], b[1] - a[1], b[2] - a[2]}; }

// unesco.ts:296 — a thin warped shell over a plan, its top on h(x, z), t thick
inline void shell(MeshBuilder& out, const std::vector<Pair>& ring, const std::function<double(double, double)>& h, double t, const Rgb& c, const Rgb& under, double tag) {
  std::vector<double> flat;
  for (const Pair& p : ring) { flat.push_back(p[0]); flat.push_back(p[1]); }
  const auto tris = earcut(flat, {});
  const int N = SHELL_SUB;
  auto nrm = [](const V3& a, const V3& b, const V3& d) -> V3 {
    const V3 n = cross3(sub3(b, a), sub3(d, a));
    return n[1] < 0 ? V3{-n[0], -n[1], -n[2]} : n;
  };
  for (size_t i = 0; i < tris.size(); i += 3) {
    const Pair A = ring[tris[i]], B = ring[tris[i + 1]], C = ring[tris[i + 2]];
    auto at = [&](double p, double q) -> Pair { return {A[0] + (B[0] - A[0]) * p + (C[0] - A[0]) * q, A[1] + (B[1] - A[1]) * p + (C[1] - A[1]) * q}; };
    for (int a = 0; a < N; a++) for (int b = 0; a + b < N; b++) {
      std::vector<std::array<std::array<int, 2>, 3>> cells;
      cells.push_back({{{a, b}, {a + 1, b}, {a, b + 1}}});
      if (a + b + 1 < N) cells.push_back({{{a + 1, b}, {a + 1, b + 1}, {a, b + 1}}});
      for (const auto& cell : cells) {
        std::array<Pair, 3> pts;
        for (int q = 0; q < 3; q++) pts[q] = at((double)cell[q][0] / N, (double)cell[q][1] / N);
        std::array<V3, 3> top, bot;
        for (int q = 0; q < 3; q++) { top[q] = V3{pts[q][0], h(pts[q][0], pts[q][1]), pts[q][1]}; bot[q] = V3{pts[q][0], h(pts[q][0], pts[q][1]) - t, pts[q][1]}; }
        const V3 n = nrm(top[0], top[1], top[2]);
        out.quad({{top[0], top[1], top[2], top[2]}}, n, UVQ, c, tag);
        out.quad({{bot[0], bot[1], bot[2], bot[2]}}, V3{-n[0], -n[1], -n[2]}, UVQ, under, tag);
      }
    }
  }
  double area = 0;  // unesco.ts:319
  for (size_t i = 0; i < ring.size(); i++) { const Pair a = ring[i], b = ring[(i + 1) % ring.size()]; area += a[0] * b[1] - b[0] * a[1]; }
  const double sg = area > 0 ? 1 : -1;
  for (size_t i = 0; i < ring.size(); i++) {
    const Pair a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsOr1(jsHypot({b[0] - a[0], b[1] - a[1]})), steps = jsMax(1, std::ceil(L / 1.5));
    const V3 n{((b[1] - a[1]) / L) * sg, 0, (-(b[0] - a[0]) / L) * sg};
    for (int s = 0; s < (int)steps; s++) {
      const Pair p0 = {a[0] + ((b[0] - a[0]) * s) / steps, a[1] + ((b[1] - a[1]) * s) / steps}, p1 = {a[0] + ((b[0] - a[0]) * (s + 1)) / steps, a[1] + ((b[1] - a[1]) * (s + 1)) / steps};
      const double h0 = h(p0[0], p0[1]), h1 = h(p1[0], p1[1]);
      out.quad({{{p0[0], h0 - t, p0[1]}, {p1[0], h1 - t, p1[1]}, {p1[0], h1, p1[1]}, {p0[0], h0, p0[1]}}}, n, UVQ, shade(c, 0.9), tag);
    }
  }
}
}  // namespace unesco_ts

// unesco.ts:73
inline void unescoSiege(MeshBuilder& out, const Fit& fit) {
  using namespace unesco_ts;
  const Rgb PAV_GLASS = hex("#aebdc2");
  const Rgb CAN_TOP = hex("#7b8276"), CAN_UNDER = hex("#5d5f5b"), CAN_EDGE = hex("#8c8f86");
  const Rgb HALL_C = hex("#c8c5bb");
  const Rgb PALE = hex("#d3d0c7"), FRAME = hex("#e9e8e2");
  const Rgb CONC = hex("#a9a598"), CONC_DK = hex("#7d7a6f"), GLASS = hex("#7f9aa6"), COPPER = hex("#88a497");
  const double conc = surfaceTag("concrete");
  const double y = fit.grade ? *fit.grade : 0, Y0 = y + 5, Y1 = y + Y_TOP, FL = 3.3;
  const Ring ring = P(Y_RING);
  const size_t n = ring.size();
  double area = 0;
  for (size_t i = 0; i < n; i++) { const P2 a = ring[i], b = ring[(i + 1) % n]; area += a.x * b.z - b.x * a.z; }
  const double sgn = area > 0 ? 1 : -1;
  for (size_t i = 0; i < n; i++) {  // unesco.ts:80
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.5) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz * sgn, nz = -tx * sgn;
    auto at = [&](double u, double h, double d) -> V3 { return {a.x + tx * u + nx * d, h, a.z + tz * u + nz * d}; };
    const V3 N{nx, 0, nz};
    auto q = [&](double u0, double u1, double y0, double y1, double d, const Rgb& c, double tag = 0) { out.quad({{at(u0, y0, d), at(u1, y0, d), at(u1, y1, d), at(u0, y1, d)}}, N, UVQ, c, tag); };
    q(0, L, y, Y0, -2.4, shade(GLASS, 0.78), surfaceTag("glass"));
    const double floors = jsRound((Y1 - Y0) / FL), bays = jsMax(1, jsRound(L / BAY));
    if (nz < -SUN_GRID_NZ) {  // unesco.ts:93
      q(0, L, Y0, Y1, 0, GLASS, surfaceTag("glass"));
      for (int f = 0; f < (int)floors; f++) q(0, L, Y0 + f * FL, Y0 + f * FL + SPANDREL, 0.02, shade(PALE, 0.9), conc);
      for (int f = 0; f <= (int)floors; f++) {
        const double yy = Y0 + f * FL, y0 = yy - SUN_T;
        out.quad({{at(0, yy, 0), at(L, yy, 0), at(L, yy, SUN_D), at(0, yy, SUN_D)}}, {0, 1, 0}, UVQ, PALE, conc);
        out.quad({{at(0, y0, 0), at(L, y0, 0), at(L, y0, SUN_D), at(0, y0, SUN_D)}}, {0, -1, 0}, UVQ, shade(PALE, 0.7), conc);
        q(0, L, y0, yy, SUN_D, PALE, conc);
      }
      for (int b_ = 0; b_ <= (int)bays; b_++) {
        const double u = (b_ * L) / bays, h = SUN_FIN / 2;
        const double uus[2] = {u - h, u + h}, ss[2] = {-1, 1};
        for (int k = 0; k < 2; k++) {
          const double uu = uus[k], s_ = ss[k];
          out.quad({{at(uu, Y0, 0), at(uu, Y0, SUN_D), at(uu, Y1, SUN_D), at(uu, Y1, 0)}}, {tx * s_, 0, tz * s_}, UVQ, shade(PALE, 0.86), conc);
        }
        q(u - h, u + h, Y0, Y1, SUN_D, PALE, conc);
      }
    } else {  // unesco.ts:113
      const V3 T{tx, 0, tz}, up{0, 1, 0}, dn{0, -1, 0};
      const double bw = L / bays, ww = jsMin(WIN_W, bw - 0.6), side = (bw - ww) / 2;
      for (int f = 0; f < (int)floors; f++) {
        const double f0 = Y0 + f * FL, s0 = f0 + SILL, s1 = s0 + WIN_H;
        q(0, L, f0, s0, 0, PALE, conc);
        q(0, L, s1, f0 + FL, 0, PALE, conc);
        for (int b_ = 0; b_ < (int)bays; b_++) {
          const double u0 = b_ * bw, w0 = u0 + side, w1 = w0 + ww;
          q(u0, w0, s0, s1, 0, PALE, conc);
          q(w1, u0 + bw, s0, s1, 0, PALE, conc);
          q(w0, w1, s0, s1, -REVEAL, shade(GLASS, 0.8), surfaceTag("glass"));
          out.quad({{at(w0, s0, 0), at(w0, s0, -REVEAL), at(w0, s1, -REVEAL), at(w0, s1, 0)}}, T, UVQ, shade(PALE, 0.85), conc);
          out.quad({{at(w1, s0, 0), at(w1, s0, -REVEAL), at(w1, s1, -REVEAL), at(w1, s1, 0)}}, {-tx, 0, -tz}, UVQ, shade(PALE, 0.85), conc);
          out.quad({{at(w0, s0, 0), at(w1, s0, 0), at(w1, s0, -REVEAL), at(w0, s0, -REVEAL)}}, up, UVQ, shade(PALE, 0.95), conc);
          out.quad({{at(w0, s1, 0), at(w1, s1, 0), at(w1, s1, -REVEAL), at(w0, s1, -REVEAL)}}, dn, UVQ, shade(PALE, 0.7), conc);
          for (int k = 1; k < 4; k++) { const double u = w0 + (ww * k) / 4; q(u - 0.035, u + 0.035, s0, s1, -REVEAL + 0.02, FRAME, conc); }
          q(w0, w1, s1 - WIN_H * 0.28 - 0.035, s1 - WIN_H * 0.28 + 0.035, -REVEAL + 0.02, FRAME, conc);
        }
      }
    }
    if (i == 1 || i == 7 || i == 14) q(0, L, Y0, Y1 + 0.4, 0.82, shade(CONC, 1.08), surfaceTag("ashlar"));  // unesco.ts:141
    for (int k = 0; k * 6.8 < L; k++) {  // unesco.ts:143
      const double u = 3.4 + k * 6.8;
      if (u > L) break;
      const double bx = a.x + tx * u - nx * 0.9, bz = a.z + tz * u - nz * 0.9;
      tblock(out, bx - 0.5, bx + 0.5, bz - 0.5, bz + 0.5, y, Y0 - 1.3, CONC_DK, conc);
      strut(out, {bx, Y0 - 1.3, bz}, {bx + nx * 0.8, Y0, bz + nz * 0.8}, 0.9, 0.9, CONC_DK, conc);
    }
  }
  capPolygon(out, ring, Y0 - 0.2, CONC_DK, conc);  // unesco.ts:151
  capPolygon(out, ring, Y1, hex("#77756d"), conc);
  tblock(out, -22, -8, -10, 2, Y1, Y1 + 3, CONC_DK, conc);
  auto c = [&](double u, double v, double h) -> V3 {  // unesco.ts:157
    const Pair w0 = CANOPY[0], w1 = CANOPY[1], e0 = CANOPY[2], e1 = CANOPY[3];
    const double sx = w0[0] + (e0[0] - w0[0]) * u, sz = w0[1] + (e0[1] - w0[1]) * u, nx = w1[0] + (e1[0] - w1[0]) * u, nz = w1[1] + (e1[1] - w1[1]) * u;
    return {sx + (nx - sx) * v, h, sz + (nz - sz) * v};
  };
  auto ch = [&](double v) -> double { const double s = jsSin(v * M_PI * CAN_WAVES); return y + CAN_Y_IN + (CAN_Y_OUT - CAN_Y_IN) * v - CAN_WAVE * (s * s); };  // unesco.ts:163
  for (int i = 0; i < CAN_STRIPS; i++) {
    const double v0 = (double)i / CAN_STRIPS, v1 = (double)(i + 1) / CAN_STRIPS, h0 = ch(v0), h1 = ch(v1);
    out.quad({{c(0, v0, h0 + CAN_T), c(1, v0, h0 + CAN_T), c(1, v1, h1 + CAN_T), c(0, v1, h1 + CAN_T)}}, {0, 1, 0}, UVQ, CAN_TOP, conc);
    out.quad({{c(1, v0, h0), c(0, v0, h0), c(0, v1, h1), c(1, v1, h1)}}, {0, -1, 0}, UVQ, CAN_UNDER, conc);
    const double us[2] = {0, 1}, ss[2] = {-1, 1};
    for (int k = 0; k < 2; k++) {
      const double u = us[k], s = ss[k];
      const V3 A = c(u, v0, h0), B = c(u, v1, h1);
      const double dx = B[0] - A[0], dz = B[2] - A[2], l = jsOr1(jsHypot({dx, dz}));
      out.quad({{A, B, c(u, v1, h1 + CAN_T), c(u, v0, h0 + CAN_T)}}, {(dz / l) * s * CAN_SIDE, 0, (-dx / l) * s * CAN_SIDE}, UVQ, CAN_EDGE, conc);
    }
  }
  out.quad({{c(0, 1, ch(1)), c(1, 1, ch(1)), c(1, 1, ch(1) + CAN_T), c(0, 1, ch(1) + CAN_T)}}, {0, 0, 1}, UVQ, CAN_EDGE, conc);
  for (double u : {0.25, 0.75}) { const V3 b0 = c(u, CAN_LEG_V, y), b1 = c(u, CAN_LEG_V, ch(CAN_LEG_V)); strut(out, b0, b1, 0.9, 0.6, CONC_DK, conc); }
  const double gx0 = PAVILION[0], gz0 = PAVILION[1], gx1 = PAVILION[2], gz1 = PAVILION[3];  // unesco.ts:178
  const Rgb steel = shade(hex("#b9bcbe"), 1);
  const double metal = surfaceTag("metal");
  tblock(out, gx0 + 0.1, gx1 - 0.1, gz0 + 0.1, gz1 - 0.1, y, y + PAV_H, PAV_GLASS, surfaceTag("glass"));
  tblock(out, gx0, gx1, gz0, gz1, y + PAV_H, y + PAV_H + 0.3, steel, metal);
  tblock(out, gx0 + 0.3, gx1 - 0.3, gz0 + 0.3, gz1 - 0.3, y + PAV_H + 0.3, y + PAV_H + 0.34, hex("#3c3f42"), metal);
  for (double x : {gx0, gx1}) for (double z : {gz0, gz1}) tblock(out, x - 0.12, x + 0.12, z - 0.12, z + 0.12, y, y + PAV_H, steel, metal);
  for (int k = 1; k < PAV_MULLIONS; k++) { const double x = gx0 + ((gx1 - gx0) * k) / PAV_MULLIONS; tblock(out, x - 0.04, x + 0.04, gz1 - 0.04, gz1 + 0.12, y, y + PAV_H, steel, metal); }
  shell(out, SW_CANOPY, [&](double x, double z) { return y + SHELL_H[0] + SHELL_H[1] * (x + 24) + SHELL_H[2] * (z + 31) + SHELL_H[3] * (x + 24) * (z + 31); }, SHELL_T, CONC, CONC_DK, conc);  // unesco.ts:187
  for (const auto& pp : SW_CAN_POSTS) strut(out, {pp[0], y, pp[1]}, {pp[0], y + pp[2], pp[1]}, 0.7, 0.5, CONC_DK, conc);
  prism(out, ANDO[0], ANDO[1], y, y + ANDO_H, ANDO_R, 32, shade(CONC, 1.12), conc);  // unesco.ts:191
  { Ring dr; for (int i = 0; i < 24; i++) dr.push_back(P2{ANDO[0] + jsCos(((double)i / 24) * M_PI * 2) * (ANDO_R - 0.7), ANDO[1] + jsSin(((double)i / 24) * M_PI * 2) * (ANDO_R - 0.7)});
    capPolygon(out, dr, y + ANDO_H + 0.03, hex("#6b5446"), conc); }
  // unesco.ts:196 — the Conference building
  std::vector<Pair> hall;
  for (const Pair& p : HALL_RING) hall.push_back({p[0] + HALL_AT[0], p[1] + HALL_AT[1]});
  const size_t m = hall.size();
  const double t = (135 * M_PI) / 180, ux = jsSin(t), uz = jsCos(t), vx = uz, vz = -ux;
  struct UV_ { double u, v; };
  std::vector<UV_> coords;
  for (const Pair& p : hall) coords.push_back({p[0] * ux + p[1] * uz, p[0] * vx + p[1] * vz});
  double u0 = INFINITY, u1 = -INFINITY, v0 = INFINITY, v1 = -INFINITY;
  for (const auto& cc : coords) u0 = jsMin(u0, cc.u);
  for (const auto& cc : coords) u1 = jsMax(u1, cc.u);
  for (const auto& cc : coords) v0 = jsMin(v0, cc.v);
  for (const auto& cc : coords) v1 = jsMax(v1, cc.v);
  auto mid = [&](double u) -> double {  // unesco.ts:203
    const double f = jsMax(0, jsMin(1, (u - u0) / (u1 - u0)));
    return y + (f < HALL_DIP_AT ? HALL_NW + ((HALL_DIP - HALL_NW) * f) / HALL_DIP_AT : HALL_DIP + ((HALL_SE - HALL_DIP) * (f - HALL_DIP_AT)) / (1 - HALL_DIP_AT));
  };
  auto toW = [&](double u, double v, double h) -> V3 { return {ux * u + vx * v, h, uz * u + vz * v}; };
  const double W2 = (v1 - v0) / jsRound((v1 - v0) / FOLD_W);
  auto ridge = [](int k) { return k % 2 == 1; };
  auto roofY = [&](double u, int k) -> double { return mid(u) + (ridge(k) ? FOLD_AMP : -FOLD_AMP); };
  for (size_t i = 0; i < m; i++) {  // unesco.ts:213
    const double ax = hall[i][0], az = hall[i][1], bx = hall[(i + 1) % m][0], bz = hall[(i + 1) % m][1];
    const double L = jsHypot({bx - ax, bz - az});
    const double dx = (bx - ax) / L, dz = (bz - az) / L, nx = dz, nz = -dx;
    if (std::fabs(dx * ux + dz * uz) < 0.7) continue;
    const V3 n{nx, 0, nz};
    const double steps = jsMax(2, jsRound(L / HALL_BAY));
    for (int s = 0; s < (int)steps; s++) {
      const double f0 = s / steps, f1 = (s + 1) / steps;
      const double p0x = ax + (bx - ax) * f0, p0z = az + (bz - az) * f0, p1x = ax + (bx - ax) * f1, p1z = az + (bz - az) * f1;
      const double m0 = mid(p0x * ux + p0z * uz) - FOLD_AMP, m1 = mid(p1x * ux + p1z * uz) - FOLD_AMP;
      const double e0 = m0 - 1, e1 = m1 - 1;
      out.quad({{{p0x, y, p0z}, {p1x, y, p1z}, {p1x, e1, p1z}, {p0x, e0, p0z}}}, n, UVQ, GLASS, surfaceTag("glass"));
      out.quad({{{p0x, e0, p0z}, {p1x, e1, p1z}, {p1x, m1 + 0.2, p1z}, {p0x, m0 + 0.2, p0z}}}, n, UVQ, HALL_C, conc);
      const double mx = p0x + nx * 0.25, mz = p0z + nz * 0.25;
      tblock(out, mx - 0.18, mx + 0.18, mz - 0.18, mz + 0.18, y, e0, shade(HALL_C, 0.92), conc);
      for (int f = 1; f < HALL_STOREYS; f++) {
        const double h0 = y + ((e0 - y) * f) / HALL_STOREYS, h1 = y + ((e1 - y) * f) / HALL_STOREYS;
        out.quad({{{p0x + nx * 0.3, h0 - 0.5, p0z + nz * 0.3}, {p1x + nx * 0.3, h1 - 0.5, p1z + nz * 0.3}, {p1x + nx * 0.3, h1, p1z + nz * 0.3}, {p0x + nx * 0.3, h0, p0z + nz * 0.3}}}, n, UVQ, HALL_C, conc);
      }
    }
  }
  std::vector<bool> isEnd;  // unesco.ts:239
  for (size_t i = 0; i < m; i++) {
    const UV_ a = coords[i], b = coords[(i + 1) % m];
    const double l = jsOr1(jsHypot({b.u - a.u, b.v - a.v}));
    isEnd.push_back(std::fabs(b.u - a.u) / l < 0.7);
  }
  struct Ends { double lo, hi; int eLo, eHi; };
  auto ends = [&](double v, Ends& r) -> bool {  // unesco.ts:241
    std::vector<std::pair<double, int>> hits;
    for (size_t i = 0; i < m; i++) { const UV_ a = coords[i], b = coords[(i + 1) % m]; if ((a.v - v) * (b.v - v) <= 0 && a.v != b.v) hits.push_back({a.u + ((v - a.v) / (b.v - a.v)) * (b.u - a.u), (int)i}); }
    if (hits.size() < 2) return false;
    std::stable_sort(hits.begin(), hits.end(), [](const auto& p, const auto& q) { return p.first < q.first; });
    r = Ends{hits.front().first, hits.back().first, hits.front().second, hits.back().second};
    return true;
  };
  {
    int k = 0;
    for (double v = v0; v < v1 - 0.01; k++, v += W2) {  // unesco.ts:250
      Ends a, b;
      const bool oa = ends(v + 0.01, a), ob = ends(v + W2 - 0.01, b);
      if (!oa || !ob) continue;
      const bool pleatLo = isEnd[a.eLo] && isEnd[b.eLo], pleatHi = isEnd[a.eHi] && isEnd[b.eHi];
      const double ra0 = a.lo + (pleatLo ? REC_D : 0), rb0 = b.lo + (pleatLo ? REC_D : 0), ra1 = a.hi - (pleatHi ? REC_D : 0), rb1 = b.hi - (pleatHi ? REC_D : 0);
      const double am = (ra0 + ra1) / 2, bm = (rb0 + rb1) / 2;
      const double halves[2][4] = {{ra0, rb0, am, bm}, {am, bm, ra1, rb1}};
      for (const auto& hv : halves) {  // unesco.ts:259
        const double ua = hv[0], ub = hv[1], ua2 = hv[2], ub2 = hv[3];
        const V3 pA = toW(ua, v, roofY(ua, k)), pB = toW(ub, v + W2, roofY(ub, k + 1)), pC = toW(ub2, v + W2, roofY(ub2, k + 1)), pD = toW(ua2, v, roofY(ua2, k));
        V3 nn = cross3(sub3(pB, pA), sub3(pD, pA));
        if (nn[1] < 0) nn = V3{-nn[0], -nn[1], -nn[2]};
        out.quad({{pA, pB, pC, pD}}, nn, UVQ, shade(COPPER, 0.92 + (k % 2) * 0.16), surfaceTag("copper"));
      }
      struct EndSpec { double ua, ub, sd; bool pleat; };
      const EndSpec specs[2] = {{a.lo, b.lo, -1, pleatLo}, {a.hi, b.hi, 1, pleatHi}};
      for (const EndSpec& es : specs) {  // unesco.ts:268
        const double ua = es.ua, ub = es.ub, sd = es.sd;
        const V3 out_{ux * sd, 0, uz * sd}, in_{-ux * sd, 0, -uz * sd};
        auto top = [&](double u) { return mid(u) + FOLD_AMP; };
        if (!es.pleat) {
          const bool corner = isEnd[a.eLo] != isEnd[b.eLo] || isEnd[a.eHi] != isEnd[b.eHi];
          const double h0 = corner ? y : mid(ua) - FOLD_AMP, h1 = corner ? y : mid(ub) - FOLD_AMP;
          out.quad({{toW(ua, v, h0), toW(ub, v + W2, h1), toW(ub, v + W2, corner ? top(ub) : roofY(ub, k + 1)), toW(ua, v, corner ? top(ua) : roofY(ua, k))}}, out_, UVQ, HALL_C, conc);
          continue;
        }
        const double tip = y + REC_TIP;  // unesco.ts:279
        const UV_ R = ridge(k) ? UV_{ua, v} : UV_{ub, v + W2};
        const UV_ V = ridge(k) ? UV_{ub, v + W2} : UV_{ua, v};
        auto wt = [&](double u) { return top(u) - HALL_BAND; };
        const double ru = R.u + (V.u - R.u) * RIB_TOP, rv = R.v + (V.v - R.v) * RIB_TOP;
        const V3 Rb = toW(R.u, R.v, tip), Vb = toW(V.u, V.v, tip), Rt = toW(R.u, R.v, wt(R.u)), Rt2 = toW(ru, rv, wt(ru));
        const V3 Vf = toW(V.u, V.v, wt(V.u)), Vt = toW(V.u - sd * REC_D, V.v, wt(V.u));
        out.quad({{toW(ua, v, y), toW(ub, v + W2, y), toW(ub, v + W2, tip), toW(ua, v, tip)}}, out_, UVQ, HALL_C, conc);
        out.quad({{Rb, Vb, Rt2, Rt}}, out_, UVQ, HALL_C, conc);
        V3 rn = cross3(sub3(Vt, Vb), sub3(Rt2, Vb));
        if (rn[0] * out_[0] + rn[2] * out_[2] < 0) rn = V3{-rn[0], -rn[1], -rn[2]};
        out.quad({{Vb, Vt, Rt2, Rt2}}, rn, UVQ, shade(HALL_C, 0.82), conc);
        out.quad({{Rt2, Vf, Vt, Vt}}, {0, -1, 0}, UVQ, shade(HALL_C, 0.55), conc);
        out.quad({{toW(ua, v, wt(ua)), toW(ub, v + W2, wt(ub)), toW(ub, v + W2, top(ub)), toW(ua, v, top(ua))}}, out_, UVQ, HALL_C, conc);
        const double pa = ua - sd * REC_D, pb = ub - sd * REC_D;
        out.quad({{toW(ua, v, top(ua)), toW(ub, v + W2, top(ub)), toW(pb, v + W2, top(pb)), toW(pa, v, top(pa))}}, {0, 1, 0}, UVQ, shade(HALL_C, 0.95), conc);
        out.quad({{toW(pa, v, roofY(pa, k)), toW(pb, v + W2, roofY(pb, k + 1)), toW(pb, v + W2, top(pb)), toW(pa, v, top(pa))}}, in_, UVQ, shade(HALL_C, 0.9), conc);
      }
    }
  }
}

inline bool unescoHas(const std::string& k) { return k == "unescoSiege"; }
inline bool unescoBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "unescoSiege") unescoSiege(out, fit);
  else return false;
  return true;
}

}  // namespace lmt14
}  // namespace geo
