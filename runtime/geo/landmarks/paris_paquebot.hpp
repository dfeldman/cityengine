// paris/commercial1/paquebot.ts — the "paquebot" (liner) building, Paris, whole file. Line-by-line; `// paquebot.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "mesh_builder.hpp"

namespace geo {

namespace paquebot_ts {  // paquebot.ts's file-local names
using P = std::array<double, 2>;  // paquebot.ts:12
using V3a = V3;
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // paquebot.ts:14
// paquebot.ts:16
struct PaquebotConst {
  double GROUND, FLOORS, ATTIC;  // base height, storeys above it, height of the tallest stepped block, metres
  double STREET_NZ, MIN_WALL;
  double SLAB_OUT, SLAB_T, PARAPET, BAND_OUT;  // the balcony deck on each storey
  double WIN_BOT, WIN_TOP, MULLION, MARGIN;
  double STEP_SET, STEP_DEPTH;
  std::array<double, 8> STEP_H;  // stepped upper blocks: setback, depth, heights as fractions of ATTIC from the prow end
  double TOWER_LEN, TOWER_DEPTH, TOWER_UP, PORTHOLE_R, PORTHOLE_SEG, PORTHOLE_Y;  // the prow block (fraction of its height)
  double DOOR_AT, DOOR_W, DOOR_H, COL_R, COL_SEG, BARS, STEM_H;
};
inline const PaquebotConst PAQUEBOT = {4.0, 5, 3.6, -0.8, 3, 0.95, 0.3, 0.95, 0.06, 0.15, 2.3, 3.1, 0.6, 1.2, 3.0, {1, 0.95, 0.85, 0.75, 0.62, 0.5, 0.4, 0.3}, 9, 4.2, 1.4, 1.5, 14, 0.55, 0.5, 2.4, 3.2, 0.5, 8, 6, 1.7};
// paquebot.ts:29
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
}  // namespace paquebot_ts

// paquebot.ts:31 — paquebot: ribbon-windowed liner block with street decks, stepped upper blocks, a prow block with porthole
inline void paquebot(MeshBuilder& out, const Fit& fit) {
  using paquebot_ts::P;
  using paquebot_ts::V3a;
  const paquebot_ts::PaquebotConst& K = paquebot_ts::PAQUEBOT;  // paquebot.ts:32
  const double H = fit.height;  // paquebot.ts:32
  const Rgb cream = hex("#e2d9c6"), white = hex("#f1ede3"), base = hex("#6d6965"), glass = hex("#3d4b58"), iron = hex("#1d1f21"), roofFlat = hex("#7a7f82"), shade = hex("#cbc1ac");  // paquebot.ts:33
  std::vector<P> raw;  // paquebot.ts:34
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = paquebot_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // paquebot.ts:35
  const int n = (int)ring.size();  // paquebot.ts:36
  const double FLOOR = (H - K.GROUND - K.ATTIC) / K.FLOORS;  // paquebot.ts:37
  const double fl0 = K.GROUND, body = fl0 + K.FLOORS * FLOOR;  // paquebot.ts:38
  auto q = [&](const std::array<V3a, 4>& pts, const V3a& nrm, const Rgb& c) { out.quad(pts, nrm, paquebot_ts::UVq, c, 0); };  // paquebot.ts:39
  auto tri = [&](const V3a& a, const V3a& b, const V3a& c2, const V3a& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, paquebot_ts::UVq, c, 0); };  // paquebot.ts:40
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // paquebot.ts:41
  auto wall = [&](const P& a, const P& b, double y0, double y1, const Rgb& c, double off = 0) {  // paquebot.ts:42
    if (y1 - y0 < 0.01) return;
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    q({V3a{a[0] + nx * off, y0, a[1] + nz * off}, V3a{b[0] + nx * off, y0, b[1] + nz * off}, V3a{b[0] + nx * off, y1, b[1] + nz * off}, V3a{a[0] + nx * off, y1, a[1] + nz * off}}, V3a{nx, 0, nz}, c);
  };
  auto strip = [&](const P& a, const P& b, double y, double o0, double o1, const Rgb& c, bool up = true) {  // paquebot.ts:47
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    const std::array<V3a, 4> pts = {V3a{a[0] + nx * o0, y, a[1] + nz * o0}, V3a{b[0] + nx * o0, y, b[1] + nz * o0}, V3a{b[0] + nx * o1, y, b[1] + nz * o1}, V3a{a[0] + nx * o1, y, a[1] + nz * o1}};
    q(up ? pts : std::array<V3a, 4>{pts[3], pts[2], pts[1], pts[0]}, V3a{0, up ? 1.0 : -1.0, 0}, c);  // paquebot.ts:51
  };
  auto at = [&](const P& a, const P& u, double s, double v) -> P { const P nn = nrmOf(a, P{a[0] + u[0], a[1] + u[1]}); return P{a[0] + u[0] * s + nn[0] * v, a[1] + u[1] * s + nn[1] * v}; };  // paquebot.ts:53

  // paquebot.ts:55 the street edge: the longest edge facing local -z
  int si = -1; double sl = 0;
  for (int i = 0; i < n; i++) {  // paquebot.ts:57
    const P a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    const P nm = nrmOf(a, b);
    if (nm[1] < K.STREET_NZ && l > sl) { sl = l; si = i; }  // paquebot.ts:59
  }
  // paquebot.ts:61 the prow end: the street edge's end nearer the ring vertex farthest from its middle
  P sa = {0, 0}, sb = {0, 0};  // paquebot.ts:62
  if (si >= 0) {  // paquebot.ts:63
    sa = ring[si]; sb = ring[(si + 1) % n];
    const double mx = (sa[0] + sb[0]) / 2, mz = (sa[1] + sb[1]) / 2;  // paquebot.ts:65
    P far = ring[0];
    for (const P& p : ring) if (jsHypot({p[0] - mx, p[1] - mz}) > jsHypot({far[0] - mx, far[1] - mz})) far = p;  // paquebot.ts:66
    if (jsHypot({sb[0] - far[0], sb[1] - far[1]}) < jsHypot({sa[0] - far[0], sa[1] - far[1]})) { const P t = sa; sa = sb; sb = t; }  // paquebot.ts:67 sa = prow end
  }
  const double sLen = si >= 0 ? sl : 0;  // paquebot.ts:69
  const P su = si >= 0 ? P{(sb[0] - sa[0]) / sLen, (sb[1] - sa[1]) / sLen} : P{1, 0};  // paquebot.ts:70 from the prow along the street run
  const P sn = si >= 0 ? nrmOf(sa, sb) : P{0, -1};  // paquebot.ts:71 outward normal of the street run, whichever way the ring runs
  auto sAt = [&](double s, double v) -> P { return P{sa[0] + su[0] * s + sn[0] * v, sa[1] + su[1] * s + sn[1] * v}; };  // paquebot.ts:72
  auto S3 = [&](double s, double v, double y) -> V3a { const P p = sAt(s, v); return V3a{p[0], y, p[1]}; };  // paquebot.ts:73

  for (int i = 0; i < n; i++) {  // paquebot.ts:75
    const P a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 0.3) continue;  // paquebot.ts:77
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1], ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l;
    const P u = {ux, uz};  // paquebot.ts:78
    const bool street = nz < K.STREET_NZ && l > K.MIN_WALL;  // paquebot.ts:79
    wall(a, b, 0, body, cream);  // paquebot.ts:80
    wall(a, b, 0, fl0, base, street ? 0.04 : 0.02);  // paquebot.ts:81 dark rough-cast base
    if (l < K.MIN_WALL) continue;  // paquebot.ts:82
    auto P3 = [&](double s, double v, double y) -> V3a { const P p = at(a, u, s, v); return V3a{p[0], y, p[1]}; };  // paquebot.ts:83
    const double m0 = K.MARGIN, m1 = l - K.MARGIN;  // paquebot.ts:84
    for (double f = 0; f < K.FLOORS; f++) {  // paquebot.ts:85
      const double y = fl0 + f * FLOOR;
      // paquebot.ts:87 ribbon of windows between the decks, broken by cream mullions
      q({P3(m0, K.BAND_OUT, y + K.WIN_BOT), P3(m1, K.BAND_OUT, y + K.WIN_BOT), P3(m1, K.BAND_OUT, y + K.WIN_TOP), P3(m0, K.BAND_OUT, y + K.WIN_TOP)}, V3a{nx, 0, nz}, glass);  // paquebot.ts:88
      const double nm = std::floor((m1 - m0) / K.MULLION);  // paquebot.ts:89
      for (double k = 1; k <= nm; k++) { const double s = m0 + k * (m1 - m0) / (nm + 1); wall(at(a, u, s - 0.07, 0), at(a, u, s + 0.07, 0), y + K.WIN_BOT, y + K.WIN_TOP, cream, K.BAND_OUT + 0.02); }  // paquebot.ts:90
      if (!street) continue;  // paquebot.ts:91
      // paquebot.ts:92 the deck: white slab, edge face, parapet with a dark rail line, all along the street run
      strip(at(a, u, 0, 0), at(a, u, l, 0), y, 0, K.SLAB_OUT, white);  // paquebot.ts:93
      wall(at(a, u, 0, 0), at(a, u, l, 0), y - K.SLAB_T, y, white, K.SLAB_OUT);  // paquebot.ts:94
      strip(at(a, u, 0, 0), at(a, u, l, 0), y - K.SLAB_T, 0, K.SLAB_OUT, shade, false);  // paquebot.ts:95
      wall(at(a, u, 0, 0), at(a, u, l, 0), y, y + K.PARAPET, white, K.SLAB_OUT);  // paquebot.ts:96
      strip(at(a, u, 0, 0), at(a, u, l, 0), y + K.PARAPET, K.SLAB_OUT - 0.12, K.SLAB_OUT, white);  // paquebot.ts:97
      wall(at(a, u, 0, 0), at(a, u, l, 0), y + 0.45, y + 0.52, iron, K.SLAB_OUT + 0.01);  // paquebot.ts:98
    }
    if (street) {  // paquebot.ts:100
      // paquebot.ts:101 ground storey: dark slit windows and the iron door between round columns
      const double dc = l * K.DOOR_AT;  // paquebot.ts:102
      for (double k = 0; k < std::floor(l / 6); k++) {  // paquebot.ts:103
        const double c = 3 + k * 6; if (std::fabs(c - dc) < 3) continue;
        wall(at(a, u, c - 0.9, 0), at(a, u, c + 0.9, 0), 1.2, 2.6, glass, 0.08);  // paquebot.ts:105
      }
      const double hd = K.DOOR_W / 2;  // paquebot.ts:107
      wall(at(a, u, dc - hd, 0), at(a, u, dc + hd, 0), 0, K.DOOR_H, glass, 0.1);  // paquebot.ts:108
      for (double k = 0; k <= K.BARS; k++) { const double s = dc - hd + (K.DOOR_W * k) / K.BARS; wall(at(a, u, s - 0.04, 0), at(a, u, s + 0.04, 0), 0, K.DOOR_H, iron, 0.14); }  // paquebot.ts:109
      for (const double y : {1.1, 2.2}) wall(at(a, u, dc - hd, 0), at(a, u, dc + hd, 0), y, y + 0.06, iron, 0.14);  // paquebot.ts:110
      wall(at(a, u, dc - hd - 1.4, 0), at(a, u, dc + hd + 1.4, 0), K.DOOR_H, K.DOOR_H + 0.25, white, 0.2);  // paquebot.ts:111 lintel
      for (const double sg : {-1.0, 1.0}) {  // paquebot.ts:112 round columns: dark rough-cast stem, cream shaft
        const P c0 = at(a, u, dc + sg * (hd + 0.7), 0.45 + K.COL_R * 0.4);  // paquebot.ts:113
        for (double k = 0; k < K.COL_SEG; k++) {  // paquebot.ts:114
          const double t0 = (2 * M_PI * k) / K.COL_SEG, t1 = (2 * M_PI * (k + 1)) / K.COL_SEG, tm = (t0 + t1) / 2;  // paquebot.ts:115
          const double nmx = nx * jsCos(tm) + ux * jsSin(tm), nmz = nz * jsCos(tm) + uz * jsSin(tm);  // paquebot.ts:116
          auto pp = [&](double t, double y) -> V3a { return V3a{c0[0] + K.COL_R * (nx * jsCos(t) + ux * jsSin(t)), y, c0[1] + K.COL_R * (nz * jsCos(t) + uz * jsSin(t))}; };  // paquebot.ts:117
          if (nmx * nx + nmz * nz < -0.3) continue;  // paquebot.ts:118
          q({pp(t0, 0), pp(t1, 0), pp(t1, K.STEM_H), pp(t0, K.STEM_H)}, V3a{nmx, 0, nmz}, base);  // paquebot.ts:119
          q({pp(t0, K.STEM_H), pp(t1, K.STEM_H), pp(t1, K.DOOR_H + 0.25), pp(t0, K.DOOR_H + 0.25)}, V3a{nmx, 0, nmz}, white);  // paquebot.ts:120
        }
      }
    }
  }

  // paquebot.ts:127 the stepped upper blocks along the street run, falling away from the prow end
  if (si >= 0) {  // paquebot.ts:128
    const double nb = (double)K.STEP_H.size(), bl = (sLen - K.TOWER_LEN) / nb;  // paquebot.ts:129
    auto box = [&](double s0, double s1, double v0, double v1, double h, const Rgb& c) {  // paquebot.ts:130
      const double y1 = body + h;
      q({S3(s0, v0, body), S3(s1, v0, body), S3(s1, v0, y1), S3(s0, v0, y1)}, V3a{sn[0], 0, sn[1]}, c);  // paquebot.ts:132
      q({S3(s1, v1, body), S3(s0, v1, body), S3(s0, v1, y1), S3(s1, v1, y1)}, V3a{-sn[0], 0, -sn[1]}, c);  // paquebot.ts:133
      q({S3(s0, v1, body), S3(s0, v0, body), S3(s0, v0, y1), S3(s0, v1, y1)}, V3a{-su[0], 0, -su[1]}, shade);  // paquebot.ts:134
      q({S3(s1, v0, body), S3(s1, v1, body), S3(s1, v1, y1), S3(s1, v0, y1)}, V3a{su[0], 0, su[1]}, shade);  // paquebot.ts:135
      q({S3(s0, v0, y1), S3(s1, v0, y1), S3(s1, v1, y1), S3(s0, v1, y1)}, V3a{0, 1, 0}, roofFlat);  // paquebot.ts:136
    };
    for (size_t k = 0; k < K.STEP_H.size(); k++) {  // paquebot.ts:138
      const double s0 = K.TOWER_LEN + (double)k * bl, s1 = s0 + bl - 0.15, h = K.ATTIC * K.STEP_H[k];  // paquebot.ts:139
      box(s0, s1, -K.STEP_SET, -K.STEP_SET - K.STEP_DEPTH, h, cream);  // paquebot.ts:140
      q({S3(s0 + 0.5, -K.STEP_SET + 0.04, body + 0.5), S3(s1 - 0.5, -K.STEP_SET + 0.04, body + 0.5), S3(s1 - 0.5, -K.STEP_SET + 0.04, body + h - 0.4), S3(s0 + 0.5, -K.STEP_SET + 0.04, body + h - 0.4)}, V3a{sn[0], 0, sn[1]}, glass);  // paquebot.ts:141
    }
    // paquebot.ts:143 the prow block with its porthole
    const double th = K.ATTIC + K.TOWER_UP;  // paquebot.ts:144
    box(0, K.TOWER_LEN, 0, -K.TOWER_DEPTH, th, cream);  // paquebot.ts:145
    const V3a pc = S3(K.TOWER_LEN / 2, 0.06, body + th * K.PORTHOLE_Y);  // paquebot.ts:146
    const double R = K.PORTHOLE_R;
    auto pt = [&](double r, double k) -> V3a { return V3a{pc[0] + su[0] * r * jsCos((2 * M_PI * k) / K.PORTHOLE_SEG), pc[1] + r * jsSin((2 * M_PI * k) / K.PORTHOLE_SEG), pc[2] + su[1] * r * jsCos((2 * M_PI * k) / K.PORTHOLE_SEG)}; };  // paquebot.ts:147
    for (double k = 0; k < K.PORTHOLE_SEG; k++) {  // paquebot.ts:148
      tri(pc, pt(R * 0.8, k), pt(R * 0.8, k + 1), V3a{sn[0], 0, sn[1]}, glass);  // paquebot.ts:149
      q({pt(R * 0.8, k), pt(R, k), pt(R, k + 1), pt(R * 0.8, k + 1)}, V3a{sn[0], 0, sn[1]}, iron);  // paquebot.ts:150
    }
  }

  // paquebot.ts:154 flat roof: ear-clipped ring at the body top
  std::vector<int> idx;
  for (int i = 0; i < n; i++) idx.push_back(i);  // paquebot.ts:155
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // paquebot.ts:155
  int guard = 0;  // paquebot.ts:156
  auto T = [&](const P& a, const P& b, const P& c) { q({V3a{c[0], body, c[1]}, V3a{b[0], body, b[1]}, V3a{a[0], body, a[1]}, V3a{c[0], body, c[1]}}, V3a{0, 1, 0}, roofFlat); };  // paquebot.ts:157
  while (idx.size() > 3 && guard++ < 400) {  // paquebot.ts:158
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // paquebot.ts:160
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = ring[ia], b = ring[ib], c = ring[ic];
      if (cross(a, b, c) <= 1e-9) continue;  // paquebot.ts:162
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, ring[k]) >= 0 && cross(b, c, ring[k]) >= 0 && cross(c, a, ring[k]) >= 0) { some = true; break; }  // paquebot.ts:163
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // paquebot.ts:164
    }
    if (!cut) break;  // paquebot.ts:166
  }
  if (idx.size() == 3) T(ring[idx[0]], ring[idx[1]], ring[idx[2]]);  // paquebot.ts:168
}
}  // namespace geo
