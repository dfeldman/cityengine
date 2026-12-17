// paris/commercial1/homeHamonicMasson.ts — "Home" (Hamonic+Masson), Paris 13e, whole file. Line-by-line; `// homeHamonicMasson.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "mesh_builder.hpp"

namespace geo {

namespace home_ts {  // homeHamonicMasson.ts's file-local names
using P = std::array<double, 2>;  // homeHamonicMasson.ts:13
using Q3 = V3;
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // homeHamonicMasson.ts:14
// homeHamonicMasson.ts:16
struct HomeConst {
  double GROUND, FLOOR, PARAPET, BAY, MARGIN, WIN_BOT, WIN_TOP, SLAB;
  double BOX_DEPTH, BOX_W, BOX_CHANCE, BOX_LAYERS;  // projecting loggia boxes
  double CORE_H, CORE_SHARE, PANEL_H;
  double TERRACE_PLANTER, SEED;
};
inline const HomeConst HOME = {4.5, 3.0, 1.0, 4.5, 0.8, 0.35, 2.5, 0.3, 1.8, 3.6, 0.42, 2, 3, 0.12, 0.6, 0.5, 7};
// homeHamonicMasson.ts:25 OSM outline vertices, metres east/north of the box centre (for registering the fitted frame)
inline const std::vector<P> OUTLINE = {{-11.4, 34.7}, {-9.6, 32.3}, {-8.8, 31.1}, {-0.7, 19.6}, {-0.7, 4.9}, {8.5, -9.8}, {16, -5.3}, {20.3, -2.6}, {30.4, -19.3}, {26.3, -21.8}, {5, -34.8}, {-5.2, -18.1}, {-7.5, -14.4}, {-22.2, 9.2}, {-30.4, 22.7}, {-14.8, 32.6}};
inline const std::vector<P> NW_BLOCK = {{-30.3, 23.9}, {-13.8, 33.6}, {-10, 30.3}, {-10, 24}, {-4.8, 23.1}, {-2.9, 20.5}, {-2.9, 10}, {-19.8, 5.9}};  // homeHamonicMasson.ts:26
inline const std::vector<P> SE_BLOCK = {{-4.8, -17.7}, {7.9, -7.2}, {18.4, -3.4}, {26, -16}, {4.2, -33.8}};  // homeHamonicMasson.ts:27
inline const std::vector<P> TERRACE = {{-19.8, 5.9}, {-2.9, 10}, {1.9, 1}, {7.2, -7.9}, {-4.8, -18.1}, {-10, -11.7}, {-16.8, -0.8}};  // homeHamonicMasson.ts:28
// homeHamonicMasson.ts:29 north edge of each step and its roof height (lidar rows z = 12 .. -6)
inline const std::vector<std::array<double, 2>> STEPS = {{9, 37}, {7, 34}, {5, 31.5}, {3, 28.5}, {1, 25}, {-1, 22}, {-3, 19}, {-5, 16.5}};
constexpr double TERRACE_BASE = 15;  // homeHamonicMasson.ts:30
constexpr double NW_H = 43.5, SE_H = 51;  // homeHamonicMasson.ts:31

// homeHamonicMasson.ts:33
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
inline std::vector<P> ccw(const std::vector<P>& p) { return area(p) < 0 ? std::vector<P>(p.rbegin(), p.rend()) : p; }  // homeHamonicMasson.ts:34
// homeHamonicMasson.ts:35
inline double hash(double a, double b, double c) {
  int32_t h = toInt32(a * 374761393 + b * 668265263 + c * 2147483647 + HOME.SEED * 1274126177);
  h = toInt32((double)(h ^ (int32_t)(toUint32(h) >> 13)) * 1274126177);
  return (double)((uint32_t)(h ^ (int32_t)(toUint32(h) >> 16))) / 4294967296.0;
}
// homeHamonicMasson.ts:38 polygon clipped to z >= zk
inline std::vector<P> clipZ(const std::vector<P>& p, double zk) {
  std::vector<P> o;
  for (size_t i = 0; i < p.size(); i++) {  // homeHamonicMasson.ts:40
    const P a = p[i], b = p[(i + 1) % p.size()];
    const bool ia = a[1] >= zk, ib = b[1] >= zk;
    if (ia) o.push_back(a);
    if (ia != ib) { const double t = (zk - a[1]) / (b[1] - a[1]); o.push_back(P{a[0] + (b[0] - a[0]) * t, zk}); }  // homeHamonicMasson.ts:43
  }
  return o;
}
}  // namespace home_ts

// homeHamonicMasson.ts:49 — homeHamonicMasson: two lidar-planted blocks and a terraced mass registered onto the fitted ring
inline void homeHamonicMasson(MeshBuilder& out, const Fit& fit) {
  using home_ts::P;
  using home_ts::Q3;
  const home_ts::HomeConst& K = home_ts::HOME;  // homeHamonicMasson.ts:50
  // homeHamonicMasson.ts:51 registration: rotation + shift taking the ENU outline onto the fitted ring
  std::vector<P> ring;
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) ring.push_back(P{q.x, q.z}); }
  else ring = home_ts::OUTLINE;
  double th = 0, tx = 0, tz = 0, best = INFINITY;  // homeHamonicMasson.ts:53
  auto xf = [](const P& p, double t, double ax, double az) -> P { return P{p[0] * jsCos(t) - p[1] * jsSin(t) + ax, p[0] * jsSin(t) + p[1] * jsCos(t) + az}; };  // homeHamonicMasson.ts:54
  auto cen = [](const std::vector<P>& p) -> P { double sx = 0, sz = 0; for (const P& q : p) sx = sx + q[0]; for (const P& q : p) sz = sz + q[1]; return P{sx / p.size(), sz / p.size()}; };  // homeHamonicMasson.ts:55
  const P cr = cen(ring), co = cen(home_ts::OUTLINE);  // homeHamonicMasson.ts:56
  for (int d = 0; d < 720; d++) {  // homeHamonicMasson.ts:57
    const double t = (d / 720.0) * M_PI * 2;
    const P c0 = xf(co, t, 0, 0);
    const double ax = cr[0] - c0[0], az = cr[1] - c0[1];  // homeHamonicMasson.ts:59
    double e = 0;
    for (const P& v : home_ts::OUTLINE) {  // homeHamonicMasson.ts:61
      const P w = xf(v, t, ax, az);
      double mn = INFINITY;
      for (const P& q : ring) mn = jsMin(mn, jsHypot({q[0] - w[0], q[1] - w[1]}));
      e = e + mn;
    }
    if (e < best) { best = e; th = t; tx = ax; tz = az; }  // homeHamonicMasson.ts:63
  }
  auto T = [&](const P& p) -> P { return xf(p, th, tx, tz); };  // homeHamonicMasson.ts:65
  const bool flipped = home_ts::area(ring) < 0;  // homeHamonicMasson.ts:66 keep walls outward whichever way the fitted ring runs
  const Rgb plaster = hex("#dcd9d0"), slab = hex("#f1efe8"), glass = hex("#34414c"), roofC = hex("#8e8c86"), green = hex("#5f8a3c"), wood = hex("#b9753f"), white = hex("#f4f2ec"), awn = hex("#c9553a"), solar = hex("#23324f");  // homeHamonicMasson.ts:67
  const std::vector<Rgb> boxCols = {wood, white, hex("#d7a15f"), plaster};  // homeHamonicMasson.ts:68

  auto wall = [&](const P& a, const P& b, double y0, double y1, const Rgb& c, double off = 0) {  // homeHamonicMasson.ts:70
    if (y1 - y0 < 0.01) return;
    const double dx = b[0] - a[0], dz = b[1] - a[1], l0 = jsHypot({dx, dz}), l = l0 == 0 ? 1 : l0, nx = dz / l, nz = -dx / l;
    const P A = T(a), B = T(b), N = T(P{a[0] + nx, a[1] + nz});
    const double nxl = N[0] - A[0], nzl = N[1] - A[1];  // homeHamonicMasson.ts:73
    const double f = flipped ? -1 : 1;  // homeHamonicMasson.ts:74
    out.quad({Q3{A[0] + nxl * off, y0, A[1] + nzl * off}, Q3{B[0] + nxl * off, y0, B[1] + nzl * off}, Q3{B[0] + nxl * off, y1, B[1] + nzl * off}, Q3{A[0] + nxl * off, y1, A[1] + nzl * off}}, Q3{nxl * f, 0, nzl * f}, home_ts::UVq, c, 0);  // homeHamonicMasson.ts:75
  };
  auto tri = [&](const P& a, const P& b, const P& c2, double y, const Rgb& c) {  // homeHamonicMasson.ts:96
    const P A = T(a), B = T(b), C = T(c2);
    if (flipped) out.quad({Q3{A[0], y, A[1]}, Q3{B[0], y, B[1]}, Q3{C[0], y, C[1]}, Q3{A[0], y, A[1]}}, Q3{0, 1, 0}, home_ts::UVq, c, 0);
    else out.quad({Q3{C[0], y, C[1]}, Q3{B[0], y, B[1]}, Q3{A[0], y, A[1]}, Q3{C[0], y, C[1]}}, Q3{0, 1, 0}, home_ts::UVq, c, 0);  // homeHamonicMasson.ts:98
  };
  auto top = [&](const std::vector<P>& pts, double y, const Rgb& c) {  // homeHamonicMasson.ts:78 ear-clipped roof
    const std::vector<P> p = home_ts::ccw(pts);
    std::vector<int> idx;
    for (int i = 0; i < (int)p.size(); i++) idx.push_back(i);  // homeHamonicMasson.ts:79
    auto cross = [](const P& a, const P& b, const P& c2) -> double { return (b[0] - a[0]) * (c2[1] - a[1]) - (b[1] - a[1]) * (c2[0] - a[0]); };  // homeHamonicMasson.ts:80
    int guard = 0;  // homeHamonicMasson.ts:81
    while (idx.size() > 3 && guard++ < 200) {  // homeHamonicMasson.ts:82
      bool cut = false;
      for (size_t i = 0; i < idx.size() && !cut; i++) {  // homeHamonicMasson.ts:84
        const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
        const P a = p[ia], b = p[ib], c2 = p[ic];
        if (cross(a, b, c2) <= 1e-9) continue;  // homeHamonicMasson.ts:86
        bool some = false;
        for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, p[k]) >= 0 && cross(b, c2, p[k]) >= 0 && cross(c2, a, p[k]) >= 0) { some = true; break; }  // homeHamonicMasson.ts:87
        if (some) continue;
        tri(a, b, c2, y, c); idx.erase(idx.begin() + i); cut = true;  // homeHamonicMasson.ts:88
      }
      if (!cut) break;  // homeHamonicMasson.ts:90
    }
    if (idx.size() == 3) tri(p[idx[0]], p[idx[1]], p[idx[2]], y, c);  // homeHamonicMasson.ts:93
  };
  auto shade2 = [](const Rgb& c) -> Rgb { return Rgb{c[0] * 0.85, c[1] * 0.85, c[2] * 0.85}; };  // homeHamonicMasson.ts:114
  // homeHamonicMasson.ts:101 an outward-projecting box on a wall at metre s..s+w along it
  auto proj = [&](const P& a, const P& b, double s, double w, double y0, double y1, const Rgb& c) {
    const double dx = b[0] - a[0], dz = b[1] - a[1], l0 = jsHypot({dx, dz}), l = l0 == 0 ? 1 : l0, ux = dx / l, uz = dz / l, nx = uz, nz = -ux;  // homeHamonicMasson.ts:102
    const P p = {a[0] + ux * s, a[1] + uz * s}, q = {a[0] + ux * (s + w), a[1] + uz * (s + w)};  // homeHamonicMasson.ts:103
    const P pe = {p[0] + nx * K.BOX_DEPTH, p[1] + nz * K.BOX_DEPTH}, qe = {q[0] + nx * K.BOX_DEPTH, q[1] + nz * K.BOX_DEPTH};  // homeHamonicMasson.ts:104
    wall(p, q, y0, y1, c, K.BOX_DEPTH);  // homeHamonicMasson.ts:105
    wall(qe, q, y0, y1, shade2(c)); wall(p, pe, y0, y1, shade2(c));  // homeHamonicMasson.ts:106
    top({p, q, qe, pe}, y1, slab);  // homeHamonicMasson.ts:107
    wall(p, q, y0 + 0.5, y1 - 0.5, glass, K.BOX_DEPTH + 0.04);  // homeHamonicMasson.ts:108 dark loggia opening in the front
  };

  // homeHamonicMasson.ts:116 walls of a polygon prism from yBase to yTop with window bays, slab lines and hashed projecting boxes
  auto tower = [&](const std::vector<P>& poly, double yBase, double yTop, double tag, std::function<bool(const P&, const P&)> skip, bool boxes, double yWall0) {
    const std::vector<P> p = home_ts::ccw(poly);
    const double floors = jsMax(1, std::floor((yTop - yBase - K.PARAPET) / K.FLOOR));  // homeHamonicMasson.ts:117
    for (int i = 0; i < (int)p.size(); i++) {  // homeHamonicMasson.ts:118
      const P a = p[i], b = p[(i + 1) % p.size()];
      const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
      if (l < 0.3) continue;  // homeHamonicMasson.ts:120
      const bool cutEdge = skip(a, b);  // homeHamonicMasson.ts:121
      wall(a, b, cutEdge ? yBase : yWall0, yTop, plaster);  // homeHamonicMasson.ts:122
      if (l < 3) continue;  // homeHamonicMasson.ts:123
      const double n = jsMax(1, std::floor((l - 2 * K.MARGIN) / K.BAY)), bw = (l - 2 * K.MARGIN) / n;  // homeHamonicMasson.ts:124
      for (double f = 0; f < floors; f++) {  // homeHamonicMasson.ts:125
        const double y = yBase + f * K.FLOOR + (yBase > 1 ? 0 : K.GROUND - K.FLOOR);
        if (y + K.FLOOR > yTop - K.PARAPET + 0.01) break;  // homeHamonicMasson.ts:127
        const double ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l;  // homeHamonicMasson.ts:128
        for (double w = 0; w < n; w++) {  // homeHamonicMasson.ts:129
          const double s = K.MARGIN + w * bw;
          const P pa = {a[0] + ux * s + ux * 0.3, a[1] + uz * s + uz * 0.3}, pb = {a[0] + ux * (s + bw) - ux * 0.3, a[1] + uz * (s + bw) - uz * 0.3};  // homeHamonicMasson.ts:131
          if (boxes && home_ts::hash(tag * 17 + i, f, w) < K.BOX_CHANCE && f > 0 && bw > K.BOX_W) {  // homeHamonicMasson.ts:132
            const double off = (home_ts::hash(tag, f * 7 + i, w) - 0.5) * (bw - K.BOX_W);  // homeHamonicMasson.ts:133
            proj(a, b, s + (bw - K.BOX_W) / 2 + off, K.BOX_W, y + 0.2, y + K.FLOOR - 0.2, boxCols[(size_t)std::floor(home_ts::hash(tag + 3, f, w + i * 5) * boxCols.size())]);  // homeHamonicMasson.ts:134
          } else wall(pa, pb, y + K.WIN_BOT, y + K.WIN_TOP, glass, 0.04);  // homeHamonicMasson.ts:135
        }
        wall(a, b, y + K.FLOOR - K.SLAB, y + K.FLOOR, slab, 0.05);  // homeHamonicMasson.ts:137
      }
    }
  };
  auto noSkip = [](const P&, const P&) { return false; };
  // homeHamonicMasson.ts:143 --- NW block (43.5 m), ground storey recessed glazing, roof with lift cores
  tower(home_ts::NW_BLOCK, 0, home_ts::NW_H, 1, noSkip, true, 0);  // homeHamonicMasson.ts:144
  top(home_ts::NW_BLOCK, home_ts::NW_H, roofC);  // homeHamonicMasson.ts:145
  const std::vector<std::vector<P>> cores = {{{-27, 22}, {-24.5, 23.5}, {-23.5, 21.7}, {-26, 20.2}}, {{-14, 25}, {-11.5, 26.5}, {-10.6, 24.8}, {-13, 23.3}}};  // homeHamonicMasson.ts:146
  for (const auto& c : cores) { tower(c, home_ts::NW_H, home_ts::NW_H + K.CORE_H, 5, noSkip, false, 0); top(c, home_ts::NW_H + K.CORE_H, roofC); }  // homeHamonicMasson.ts:147
  // homeHamonicMasson.ts:148 --- SE block (51 m), solar roof
  tower(home_ts::SE_BLOCK, 0, home_ts::SE_H, 2, noSkip, true, 0);  // homeHamonicMasson.ts:149
  top(home_ts::SE_BLOCK, home_ts::SE_H, roofC);  // homeHamonicMasson.ts:150
  const std::vector<std::array<P, 2>> panels = {{P{3, -14}, P{8, -11}}, {P{5, -19}, P{10, -16}}, {P{7, -24}, P{12, -21}}, {P{12, -9}, P{16, -7}}, {P{14, -14}, P{18, -12}}, {P{11, -20}, P{16, -17}}};  // homeHamonicMasson.ts:151
  for (const auto& pr : panels) {  // homeHamonicMasson.ts:152
    const P a = pr[0], b = pr[1];
    const std::vector<P> q = {{a[0], a[1]}, {b[0], a[1]}, {b[0], b[1]}, {a[0], b[1]}};  // homeHamonicMasson.ts:153
    tower(q, home_ts::SE_H, home_ts::SE_H + K.PANEL_H, 6, noSkip, false, 0); top(q, home_ts::SE_H + K.PANEL_H, solar);  // homeHamonicMasson.ts:154
  }
  // homeHamonicMasson.ts:156 --- terraced mass: each step a prism clipped at its north edge, its riser glazed, its roof planted
  const size_t NS = home_ts::STEPS.size();
  for (size_t k = 0; k < NS + 1; k++) {  // homeHamonicMasson.ts:157
    const double zk = k < NS ? home_ts::STEPS[k][0] : -99, h = k < NS ? home_ts::STEPS[k][1] : home_ts::TERRACE_BASE;  // homeHamonicMasson.ts:158
    const std::vector<P> poly = home_ts::clipZ(home_ts::TERRACE, zk);  // homeHamonicMasson.ts:159
    if (poly.size() < 3) continue;  // homeHamonicMasson.ts:160
    const double lower = k < NS ? (k + 1 < NS ? home_ts::STEPS[k + 1][1] : home_ts::TERRACE_BASE) : 0;  // homeHamonicMasson.ts:161
    tower(poly, lower, h, 10 + (double)k, [zk](const P& a, const P& b) { return std::fabs(a[1] - zk) < 1e-3 && std::fabs(b[1] - zk) < 1e-3; }, false, lower);  // homeHamonicMasson.ts:162
    top(poly, h, green);  // homeHamonicMasson.ts:163
    // homeHamonicMasson.ts:164 the planter lip and an awning along the riser
    std::vector<P> ra;
    for (const P& q : poly) if (std::fabs(q[1] - zk) < 1e-3) ra.push_back(q);
    std::stable_sort(ra.begin(), ra.end(), [](const P& u, const P& v) { return u[0] - v[0] < 0; });  // homeHamonicMasson.ts:165
    if (ra.size() == 2 && k < NS) { wall(ra[0], ra[1], h - 0.9, h, awn, 0.1); wall(ra[1], ra[0], h - 0.9, h, awn, -0.1); }  // homeHamonicMasson.ts:166
  }
}
}  // namespace geo
