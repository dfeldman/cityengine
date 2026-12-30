// paris/commercial1/malesherbes5.ts — 5 boulevard Malesherbes (Paris 8e), whole file. Line-by-line; `// malesherbes5.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "mesh_builder.hpp"

namespace geo {

namespace malesherbes5_ts {  // malesherbes5.ts's file-local names
using P = std::array<double, 2>;  // malesherbes5.ts:5
using Q3 = V3;
// malesherbes5.ts:6
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};
// malesherbes5.ts:8
struct MalConst {
  std::array<double, 5> FLOORS;  // ground, then four upper floors: relative heights
  double CORNICE, MANSARD, INSET, STREET_NZ;
  double BAYS, ARCH_W, ARCH_SEG, DOOR_W, DOOR_H, SHOP_BAND, BAND_OUT;
  double WIN_W, WIN_BOT, WIN_TOP, FRAME, RAIL_H, RAIL_OUT, SLAB_OUT;
  std::array<std::array<double, 2>, 4> BALC;  // balcony span as fractions of the front, floors 1..4
  double OCULUS_R, OCULUS_RING, OCULUS_Y;
};
inline const MalConst MALESHERBES5 = {{1.5, 1.1, 1.0, 1.0, 0.95}, 0.5, 3.6, 2.0, -0.8, 9, 1.7, 8, 2.8, 3.9, 0.35, 0.06, 1.15, 0.1, 2.6, 0.14, 0.95, 0.45, 0.5, {{{0.3, 0.7}, {0.0, 0.62}, {0.0, 0.7}, {0, 1}}}, 0.55, 0.2, 1.3};
// malesherbes5.ts:19
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
}  // namespace malesherbes5_ts

// malesherbes5.ts:21 — malesherbes5: a Haussmann front with arched shopfronts and a porte-cochere, balconied upper floors, a mansard with oculus dormers
inline void malesherbes5(MeshBuilder& out, const Fit& fit) {
  using malesherbes5_ts::P;
  using malesherbes5_ts::Q3;
  const malesherbes5_ts::MalConst& K = malesherbes5_ts::MALESHERBES5;  // malesherbes5.ts:22
  const double H = fit.height;  // malesherbes5.ts:22
  const Rgb warm = hex("#c79a52"), stone = hex("#d9cdb0"), stoneLt = hex("#e2d8bf"), stoneDk = hex("#b3a481"), party = hex("#b0a590"), glass = hex("#5a6a78"), shopGlass = hex("#2f3a44");  // malesherbes5.ts:23
  const Rgb door = hex("#1d2c48"), iron = hex("#33505e"), slate = hex("#4f5560"), slateLt = hex("#5d6470"), roofFlat = hex("#6c7176");  // malesherbes5.ts:24
  std::vector<P> raw;  // malesherbes5.ts:25
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = malesherbes5_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // malesherbes5.ts:26
  const int n = (int)ring.size();  // malesherbes5.ts:27
  double sumW = 0;  // malesherbes5.ts:28
  for (const double v : K.FLOORS) sumW = sumW + v;
  std::vector<double> fh;  // malesherbes5.ts:29
  for (const double w : K.FLOORS) fh.push_back(w * (H - K.MANSARD - K.CORNICE) / sumW);
  std::vector<double> fy = {0};  // malesherbes5.ts:30 floor levels, last = eave base
  for (const double h : fh) fy.push_back(fy.back() + h);
  const double ridge = H, eave = H - K.MANSARD, fl0 = fh[0];  // malesherbes5.ts:31
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, malesherbes5_ts::UVq, c, 0); };  // malesherbes5.ts:32
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, malesherbes5_ts::UVq, c, 0); };  // malesherbes5.ts:33
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // malesherbes5.ts:34
  auto faces = [&](int i) -> bool { const P a = ring[i], b = ring[(i + 1) % n]; return jsHypot({b[0] - a[0], b[1] - a[1]}) > 2 && nrmOf(a, b)[1] < K.STREET_NZ; };  // malesherbes5.ts:35
  // malesherbes5.ts:36 only the longest run of -z-facing edges is the street front (courtyard returns face -z too)
  auto elen = [&](int i) -> double { return jsHypot({ring[(i + 1) % n][0] - ring[i][0], ring[(i + 1) % n][1] - ring[i][1]}); };  // malesherbes5.ts:37
  std::set<int> street;  // malesherbes5.ts:38
  {  // malesherbes5.ts:39
    double best = 0;
    for (int i = 0; i < n; i++) {
      if (!faces(i) || faces((i + n - 1) % n)) continue;
      std::vector<int> run = {i};
      while (faces((run.back() + 1) % n) && (int)run.size() < n) run.push_back((run.back() + 1) % n);
      double t = 0;
      for (const int e : run) t = t + elen(e);
      if (t > best) { best = t; street.clear(); for (const int e : run) street.insert(e); }
    }
  }
  auto isStreet = [&](int i) -> bool { return street.count(i) > 0; };  // malesherbes5.ts:40

  // malesherbes5.ts:42 inset only where the mansard stands: vertices on street edges move in along their normals
  std::vector<P> inset;
  for (int i = 0; i < n; i++) {  // malesherbes5.ts:43
    const P p = ring[i];
    const bool e0 = isStreet((i + n - 1) % n), e1 = isStreet(i);
    const P n1 = nrmOf(ring[(i + n - 1) % n], p), n2 = nrmOf(p, ring[(i + 1) % n]);
    if (!e0 && !e1) { inset.push_back(P{p[0], p[1]}); continue; }  // malesherbes5.ts:46
    if (e0 && !e1) { inset.push_back(P{p[0] - n1[0] * K.INSET, p[1] - n1[1] * K.INSET}); continue; }  // malesherbes5.ts:47
    if (!e0 && e1) { inset.push_back(P{p[0] - n2[0] * K.INSET, p[1] - n2[1] * K.INSET}); continue; }  // malesherbes5.ts:48
    double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
    const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
    mx /= ml; mz /= ml;  // malesherbes5.ts:49
    const double k = jsMin(3, 1 / jsMax(0.35, mx * n1[0] + mz * n1[1]));  // malesherbes5.ts:50
    inset.push_back(P{p[0] - mx * K.INSET * k, p[1] - mz * K.INSET * k});  // malesherbes5.ts:51
  }

  for (int i = 0; i < n; i++) {  // malesherbes5.ts:54
    if (isStreet(i) && isStreet((i + n - 1) % n)) continue;
    int j = i;  // malesherbes5.ts:56
    if (isStreet(i)) while (isStreet((j + 1) % n) && (j + 1) % n != i) j++;  // malesherbes5.ts:57
    const P a = ring[i], b = ring[(j + 1) % n];  // malesherbes5.ts:58
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 0.05) continue;
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1], ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l;  // malesherbes5.ts:61
    auto P3 = [&](double s, double v, double y) -> Q3 { return Q3{a[0] + ux * s + nx * v, y, a[1] + uz * s + nz * v}; };  // malesherbes5.ts:62
    auto wl = [&](double s0, double s1, double y0, double y1, const Rgb& c, double v = 0) { if (y1 - y0 > 0.005 && s1 > s0) q({P3(s0, v, y0), P3(s1, v, y0), P3(s1, v, y1), P3(s0, v, y1)}, Q3{nx, 0, nz}, c); };  // malesherbes5.ts:63
    auto sl = [&](double s0, double s1, double y, double v0, double v1, const Rgb& c) { q({P3(s0, v0, y), P3(s1, v0, y), P3(s1, v1, y), P3(s0, v1, y)}, Q3{0, 1, 0}, c); };  // malesherbes5.ts:64
    if (!isStreet(i)) { wl(0, l, 0, ridge, party); continue; }  // malesherbes5.ts:65
    wl(0, l, 0, eave, stone);  // malesherbes5.ts:66
    wl(0, l, eave - K.CORNICE, eave, stoneLt, 0.26); sl(0, l, eave, 0, 0.26, stoneLt);  // malesherbes5.ts:67
    const P A2 = inset[i], B2 = inset[(j + 1) % n];  // malesherbes5.ts:68
    const double rise = ridge - eave, k1 = 0.78, k2 = 0.52;
    const P mA = {a[0] + (A2[0] - a[0]) * k2, a[1] + (A2[1] - a[1]) * k2}, mB = {b[0] + (B2[0] - b[0]) * k2, b[1] + (B2[1] - b[1]) * k2};  // malesherbes5.ts:69
    const double ym = eave + rise * k1;
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{mB[0], ym, mB[1]}, Q3{mA[0], ym, mA[1]}}, Q3{nx, 0.4, nz}, slate);  // malesherbes5.ts:70
    q({Q3{mA[0], ym, mA[1]}, Q3{mB[0], ym, mB[1]}, Q3{B2[0], ridge, B2[1]}, Q3{A2[0], ridge, A2[1]}}, Q3{0, 1, 0}, slateLt);  // malesherbes5.ts:71
    tri(Q3{a[0], eave, a[1]}, Q3{a[0], ridge, a[1]}, Q3{A2[0], ridge, A2[1]}, Q3{-ux, 0, -uz}, slate);  // malesherbes5.ts:72
    tri(Q3{b[0], eave, b[1]}, Q3{B2[0], ridge, B2[1]}, Q3{b[0], ridge, b[1]}, Q3{ux, 0, uz}, slate);  // malesherbes5.ts:73
    const double bw = l / K.BAYS, mid = std::floor(K.BAYS / 2);  // malesherbes5.ts:74
    auto cen = [&](double k) -> double { return (k + 0.5) * bw; };
    // malesherbes5.ts:75 ground storey: rusticated base, arched openings (shopfronts), central porte-cochere
    wl(0, l, 0, fl0, stoneDk, K.BAND_OUT);  // malesherbes5.ts:76
    wl(0, l, fl0 - 0.15, fl0 + 0.2, stoneLt, 0.1);  // malesherbes5.ts:77 string course
    auto arch = [&](double c, double hw, double y0, double yr, double v, const Rgb& c1, const Q3& nrm) {  // malesherbes5.ts:78
      wl(c - hw, c + hw, y0, yr, c1, v);  // malesherbes5.ts:79
      for (double k = 0; k < K.ARCH_SEG; k++) {  // malesherbes5.ts:80
        const double t0 = M_PI * k / K.ARCH_SEG, t1 = M_PI * (k + 1) / K.ARCH_SEG;
        q({P3(c + jsCos(t0) * hw, v, yr + jsSin(t0) * hw * 0.9), P3(c + jsCos(t1) * hw, v, yr + jsSin(t1) * hw * 0.9), P3(c, v, yr), P3(c, v, yr)}, nrm, c1);  // malesherbes5.ts:81
      }
    };
    for (double k = 0; k < K.BAYS; k++) {  // malesherbes5.ts:84
      const double c = cen(k);
      if (k == mid) {  // malesherbes5.ts:86
        const double hw = K.DOOR_W / 2, spr = K.DOOR_H - hw * 0.9;
        arch(c, hw + 0.3, 0, spr, 0.1, stoneLt, Q3{nx, 0, nz}); arch(c, hw, 0, spr, 0.14, door, Q3{nx, 0, nz}); wl(c - 0.03, c + 0.03, 0, spr + hw * 0.9, hex("#0e1626"), 0.16);  // malesherbes5.ts:88
        wl(c - 0.25, c + 0.25, spr + hw * 0.9 + 0.1, spr + hw * 0.9 + 0.7, stoneLt, 0.2);  // malesherbes5.ts:89 keystone
        continue;  // malesherbes5.ts:90
      }
      const double hw = K.ARCH_W / 2, yr = fl0 - 1.5, y0 = 0.35;  // malesherbes5.ts:92
      arch(c, hw + 0.15, y0 - 0.1, yr, 0.1, stoneLt, Q3{nx, 0, nz}); arch(c, hw, y0, yr, 0.14, shopGlass, Q3{nx, 0, nz});  // malesherbes5.ts:93
      wl(c - hw, c + hw, y0 + 0.9, y0 + 0.9 + K.SHOP_BAND, hex("#1c1c20"), 0.17);  // malesherbes5.ts:94 shop sign band
      wl(c - hw, c + hw, y0, y0 + 0.9, warm, 0.16);  // malesherbes5.ts:95 lit display
    }
    // malesherbes5.ts:97 upper floors
    for (size_t f = 1; f < K.FLOORS.size(); f++) {  // malesherbes5.ts:98
      const double y = fy[f];
      wl(0, l, y - 0.1, y + 0.1, stoneLt, 0.07);  // malesherbes5.ts:100
      const double b0 = K.BALC[f - 1][0], b1 = K.BALC[f - 1][1], by = y + K.WIN_BOT;  // malesherbes5.ts:101
      if (b1 > b0) {  // malesherbes5.ts:102
        sl(b0 * l, b1 * l, by, 0, K.SLAB_OUT, stoneDk); wl(b0 * l, b1 * l, by - 0.2, by, stoneLt, K.SLAB_OUT);
        wl(b0 * l, b1 * l, by, by + K.RAIL_H, iron, K.RAIL_OUT + 0.05); wl(b0 * l, b1 * l, by + K.RAIL_H - 0.07, by + K.RAIL_H, hex("#1d2f38"), K.RAIL_OUT + 0.08);  // malesherbes5.ts:103
      }
      for (double k = 0; k < K.BAYS; k++) {  // malesherbes5.ts:105
        const double c = cen(k), top = y + K.WIN_TOP, bot = y + K.WIN_BOT, hw = K.WIN_W / 2;
        wl(c - hw - K.FRAME, c + hw + K.FRAME, bot, top + 0.3, stoneLt, 0.04); wl(c - hw, c + hw, bot + 0.05, top, glass, 0.08);  // malesherbes5.ts:107
        wl(c - 0.03, c + 0.03, bot + 0.05, top, hex("#c9c2ae"), 0.1);  // malesherbes5.ts:108
        wl(c - hw - 0.2, c + hw + 0.2, top + 0.3, top + 0.45, stoneLt, 0.1);  // malesherbes5.ts:109 lintel cornice
        const double sf = c / l; if (!(sf >= b0 - 1e-6 && sf <= b1 + 1e-6)) wl(c - hw - 0.1, c + hw + 0.1, bot, bot + K.RAIL_H * 0.7, iron, 0.22);  // malesherbes5.ts:110
      }
    }
    // malesherbes5.ts:113 round oculus dormers on the mansard's steep slope
    for (double k = 0; k < K.BAYS; k++) {  // malesherbes5.ts:114
      const double c = cen(k), dv = -K.INSET * k2 * 0.5, cy = eave + K.OCULUS_Y + K.OCULUS_R, N = 8;
      for (double m = 0; m < N; m++) {  // malesherbes5.ts:116
        const double t0 = M_PI * 2 * m / N, t1 = M_PI * 2 * (m + 1) / N, r = K.OCULUS_R, ro = r + K.OCULUS_RING;
        q({P3(c + jsCos(t0) * r, dv + 0.06, cy + jsSin(t0) * r), P3(c + jsCos(t0) * ro, dv + 0.04, cy + jsSin(t0) * ro), P3(c + jsCos(t1) * ro, dv + 0.04, cy + jsSin(t1) * ro), P3(c + jsCos(t1) * r, dv + 0.06, cy + jsSin(t1) * r)}, Q3{nx, 0, nz}, stoneLt);  // malesherbes5.ts:117
        tri(P3(c, dv + 0.08, cy), P3(c + jsCos(t0) * r, dv + 0.08, cy + jsSin(t0) * r), P3(c + jsCos(t1) * r, dv + 0.08, cy + jsSin(t1) * r), Q3{nx, 0, nz}, glass);  // malesherbes5.ts:118
      }
    }
  }

  // malesherbes5.ts:123 flat roof: ear-clipped inset ring
  std::vector<int> idx;
  for (int i = 0; i < (int)inset.size(); i++) idx.push_back(i);
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // malesherbes5.ts:124
  int guard = 0;  // malesherbes5.ts:125
  auto T = [&](const P& a, const P& b, const P& c) { q({Q3{c[0], ridge, c[1]}, Q3{b[0], ridge, b[1]}, Q3{a[0], ridge, a[1]}, Q3{c[0], ridge, c[1]}}, Q3{0, 1, 0}, roofFlat); };  // malesherbes5.ts:126
  while (idx.size() > 3 && guard++ < 400) {  // malesherbes5.ts:127
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // malesherbes5.ts:129
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = inset[ia], b = inset[ib], c = inset[ic];
      if (cross(a, b, c) <= 1e-9) continue;  // malesherbes5.ts:131
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, inset[k]) >= 0 && cross(b, c, inset[k]) >= 0 && cross(c, a, inset[k]) >= 0) { some = true; break; }  // malesherbes5.ts:132
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // malesherbes5.ts:133
    }
    if (!cut) break;  // malesherbes5.ts:135
  }
  if (idx.size() == 3) T(inset[idx[0]], inset[idx[1]], inset[idx[2]]);  // malesherbes5.ts:137
}

}  // namespace geo
