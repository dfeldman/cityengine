// paris/commercial1/lesueurOperaBlock.ts — Haussmann block by the Opera (Paris 9e), whole file. Line-by-line; `// lesueurOperaBlock.ts:N` tags.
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

namespace lesueur_ts {  // lesueurOperaBlock.ts's file-local names
using P = std::array<double, 2>;  // lesueurOperaBlock.ts:5
using Q3 = V3;
// lesueurOperaBlock.ts:6
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};
// lesueurOperaBlock.ts:8
struct LesueurConst {
  double GROUND, ENTRESOL, FLOOR, FLOORS, CORNICE;  // storey heights, metres
  double BAY, MARGIN, MIN_WALL, WIN_W, WIN_BOT, WIN_TOP, FRAME, LINTEL;
  double BALCONY_OUT, BALCONY_H;
  std::array<double, 2> BALCONY_FLOORS;
  double PILASTER, PILASTER_OUT;
  double INSET, DORMER_EVERY, DORMER_W, DORMER_H, DORMER_OUT, DORMER_ROOF;
  double CHIMNEYS, CHIMNEY_W, CHIMNEY_H, SEED;
};
inline const LesueurConst LESUEUR = {4.6, 0.9, 3.3, 4, 0.7, 3.1, 1.0, 3, 1.25, 0.1, 2.75, 0.18, 0.35, 0.55, 0.95, {1, 4}, 0.7, 0.18, 2.3, 2, 1.2, 1.5, 0.8, 0.7, 7, 0.9, 2.2, 5};
// lesueurOperaBlock.ts:17
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
// lesueurOperaBlock.ts:18
inline double hash(double a, double b) {
  int32_t h = toInt32(a * 374761393 + b * 668265263 + LESUEUR.SEED * 1274126177);
  h = toInt32((double)(h ^ (int32_t)(toUint32(h) >> 13)) * 1274126177);
  return (double)((uint32_t)(h ^ (int32_t)(toUint32(h) >> 16))) / 4294967296.0;
}
}  // namespace lesueur_ts

// lesueurOperaBlock.ts:20 — lesueurOperaBlock: a Haussmann block: shopfronts between pilasters, entresol, balconied floors, mansard with dormers, chimneys
inline void lesueurOperaBlock(MeshBuilder& out, const Fit& fit) {
  using lesueur_ts::P;
  using lesueur_ts::Q3;
  const lesueur_ts::LesueurConst& K = lesueur_ts::LESUEUR;  // lesueurOperaBlock.ts:21
  const double H = fit.height;  // lesueurOperaBlock.ts:21
  const Rgb stone = hex("#d9cfb6"), stoneLt = hex("#e8e0cc"), stoneDk = hex("#bdb299"), glass = hex("#2f3a44"), shop = hex("#23292e"), iron = hex("#1d2124"), zinc = hex("#6b7176"), zincLt = hex("#7d848a"), brick = hex("#a8624a"), roofFlat = hex("#7a7f82");  // lesueurOperaBlock.ts:22
  std::vector<P> raw;  // lesueurOperaBlock.ts:23
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = lesueur_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // lesueurOperaBlock.ts:24
  const int n = (int)ring.size();  // lesueurOperaBlock.ts:25
  const double eave = K.GROUND + K.ENTRESOL + K.FLOORS * K.FLOOR + K.CORNICE;  // lesueurOperaBlock.ts:26
  const double ridge = jsMax(eave + 2, H);  // lesueurOperaBlock.ts:27
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, lesueur_ts::UVq, c, 0); };  // lesueurOperaBlock.ts:28
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, lesueur_ts::UVq, c, 0); };  // lesueurOperaBlock.ts:29
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // lesueurOperaBlock.ts:30
  auto wall = [&](const P& a, const P& b, double y0, double y1, const Rgb& c, double off = 0) {  // lesueurOperaBlock.ts:31
    if (y1 - y0 < 0.01) return;
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    q({Q3{a[0] + nx * off, y0, a[1] + nz * off}, Q3{b[0] + nx * off, y0, b[1] + nz * off}, Q3{b[0] + nx * off, y1, b[1] + nz * off}, Q3{a[0] + nx * off, y1, a[1] + nz * off}}, Q3{nx, 0, nz}, c);
  };
  // lesueurOperaBlock.ts:37 horizontal strip along a->b between offsets o0..o1, facing up
  auto strip = [&](const P& a, const P& b, double y, double o0, double o1, const Rgb& c) {
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    q({Q3{a[0] + nx * o0, y, a[1] + nz * o0}, Q3{b[0] + nx * o0, y, b[1] + nz * o0}, Q3{b[0] + nx * o1, y, b[1] + nz * o1}, Q3{a[0] + nx * o1, y, a[1] + nz * o1}}, Q3{0, 1, 0}, c);
  };
  auto at = [&](const P& a, const P& u, double s, double v) -> P { const P nn = nrmOf(a, P{a[0] + u[0], a[1] + u[1]}); return P{a[0] + u[0] * s + nn[0] * v, a[1] + u[1] * s + nn[1] * v}; };  // lesueurOperaBlock.ts:42

  // lesueurOperaBlock.ts:44 inset ring (miter) for the mansard's top edge
  std::vector<P> inset;
  for (int i = 0; i < n; i++) {
    const P p = ring[i], pa = ring[(i + n - 1) % n], pb = ring[(i + 1) % n];
    const P n1 = nrmOf(pa, p), n2 = nrmOf(p, pb);  // lesueurOperaBlock.ts:46
    double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
    const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
    mx /= ml; mz /= ml;  // lesueurOperaBlock.ts:47
    const double k = jsMin(3, 1 / jsMax(0.35, mx * n1[0] + mz * n1[1]));  // lesueurOperaBlock.ts:48
    inset.push_back(P{p[0] - mx * K.INSET * k, p[1] - mz * K.INSET * k});  // lesueurOperaBlock.ts:49
  }

  for (int i = 0; i < n; i++) {  // lesueurOperaBlock.ts:52
    const P a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 0.3) continue;
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1], ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l;
    const P u = {ux, uz};  // lesueurOperaBlock.ts:55
    wall(a, b, 0, eave, stone);  // lesueurOperaBlock.ts:56
    wall(a, b, K.GROUND + K.ENTRESOL - 0.25, K.GROUND + K.ENTRESOL, stoneLt, 0.1);  // lesueurOperaBlock.ts:57 string course over the entresol
    wall(a, b, eave - K.CORNICE, eave, stoneLt, 0.25);  // lesueurOperaBlock.ts:58 cornice
    strip(a, b, eave, 0, 0.25, stoneLt);  // lesueurOperaBlock.ts:59
    // lesueurOperaBlock.ts:60 mansard slope, a -> b to the inset ring
    const P A2 = inset[i], B2 = inset[(i + 1) % n];
    const double rise = ridge - eave;
    const Q3 sl = {nx * rise, K.INSET, nz * rise};  // lesueurOperaBlock.ts:61
    const double sn0 = jsHypot({sl[0], sl[1], sl[2]}), sn = sn0 == 0 ? 1 : sn0;  // lesueurOperaBlock.ts:62
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{B2[0], ridge, B2[1]}, Q3{A2[0], ridge, A2[1]}}, Q3{sl[0] / sn, sl[1] / sn, sl[2] / sn}, zinc);  // lesueurOperaBlock.ts:63
    if (l < K.MIN_WALL) continue;  // lesueurOperaBlock.ts:64
    // lesueurOperaBlock.ts:65 ground storey: dark shopfronts between pilasters
    const double nb = jsMax(1, std::floor((l - 2 * K.MARGIN) / K.BAY)), bw = (l - 2 * K.MARGIN) / nb;  // lesueurOperaBlock.ts:66
    wall(a, b, 0.3, K.GROUND - 0.7, shop, 0.05);  // lesueurOperaBlock.ts:67
    wall(a, b, K.GROUND - 0.7, K.GROUND - 0.4, stoneDk, 0.12);  // lesueurOperaBlock.ts:68 shop fascia
    for (double w = 0; w <= nb; w++) {  // lesueurOperaBlock.ts:69
      const double s = K.MARGIN + w * bw - K.PILASTER / 2;
      const P p0 = at(a, u, jsMax(0, s), 0), p1 = at(a, u, jsMin(l, s + K.PILASTER), 0);  // lesueurOperaBlock.ts:70
      wall(p0, p1, 0, K.GROUND + K.ENTRESOL - 0.25, stoneLt, K.PILASTER_OUT);  // lesueurOperaBlock.ts:71
    }
    // lesueurOperaBlock.ts:73 upper floors
    for (double f = 0; f < K.FLOORS; f++) {  // lesueurOperaBlock.ts:74
      const double y = K.GROUND + K.ENTRESOL + f * K.FLOOR;
      const bool balc = f == K.BALCONY_FLOORS[0] || f == K.BALCONY_FLOORS[1];  // lesueurOperaBlock.ts:76
      for (double w = 0; w < nb; w++) {  // lesueurOperaBlock.ts:77
        const double c = K.MARGIN + (w + 0.5) * bw, s0 = c - K.WIN_W / 2 - K.FRAME, s1 = c + K.WIN_W / 2 + K.FRAME;
        wall(at(a, u, s0, 0), at(a, u, s1, 0), y + K.WIN_BOT, y + K.WIN_TOP + K.LINTEL, stoneLt, 0.04);  // lesueurOperaBlock.ts:79 frame
        wall(at(a, u, c - K.WIN_W / 2, 0), at(a, u, c + K.WIN_W / 2, 0), y + K.WIN_BOT + 0.05, y + K.WIN_TOP, glass, 0.08);  // lesueurOperaBlock.ts:80
        if (!balc && f > 0) wall(at(a, u, s0, 0), at(a, u, s1, 0), y + K.WIN_BOT, y + K.WIN_BOT + 0.5, iron, 0.12);  // lesueurOperaBlock.ts:81 window-rail
      }
      if (balc) { strip(a, b, y, 0, K.BALCONY_OUT, stoneLt); wall(a, b, y, y + K.BALCONY_H, iron, K.BALCONY_OUT); }  // lesueurOperaBlock.ts:83
    }
    // lesueurOperaBlock.ts:85 dormers on the mansard slope
    const double nd = std::floor(nb / K.DORMER_EVERY);
    for (double w = 0; w < nd; w++) {  // lesueurOperaBlock.ts:86
      const double c = K.MARGIN + (w * K.DORMER_EVERY + K.DORMER_EVERY / 2) * bw, yb = eave + 0.8, y1 = yb + K.DORMER_H, y2 = y1 + K.DORMER_ROOF;
      auto vs = [&](double y) -> double { return -K.INSET * (y - eave) / (ridge - eave); };  // lesueurOperaBlock.ts:88 slope surface offset at a height
      const double vf = vs(yb) + K.DORMER_OUT, hw = K.DORMER_W / 2;  // lesueurOperaBlock.ts:89
      auto P3 = [&](double s, double v, double y) -> Q3 { const P p = at(a, u, s, v); return Q3{p[0], y, p[1]}; };  // lesueurOperaBlock.ts:90
      q({P3(c - hw, vf, yb), P3(c + hw, vf, yb), P3(c + hw, vf, y1), P3(c - hw, vf, y1)}, Q3{nx, 0, nz}, glass);  // lesueurOperaBlock.ts:91
      tri(P3(c - hw, vf, y1), P3(c + hw, vf, y1), P3(c, vf, y2), Q3{nx, 0, nz}, zincLt);  // lesueurOperaBlock.ts:92
      q({P3(c - hw, vs(y1), yb), P3(c - hw, vf, yb), P3(c - hw, vf, y1), P3(c - hw, vs(y1), y1)}, Q3{-ux, 0, -uz}, zincLt);  // lesueurOperaBlock.ts:93
      q({P3(c + hw, vf, yb), P3(c + hw, vs(y1), yb), P3(c + hw, vs(y1), y1), P3(c + hw, vf, y1)}, Q3{ux, 0, uz}, zincLt);  // lesueurOperaBlock.ts:94
      const double sx = K.DORMER_ROOF / jsOr1(hw);  // lesueurOperaBlock.ts:95
      q({P3(c - hw, vf, y1), P3(c, vf, y2), P3(c, vs(y2), y2), P3(c - hw, vs(y1), y1)}, Q3{-ux * sx + nx * 0.3, 1, -uz * sx + nz * 0.3}, zinc);  // lesueurOperaBlock.ts:96
      q({P3(c, vf, y2), P3(c + hw, vf, y1), P3(c + hw, vs(y1), y1), P3(c, vs(y2), y2)}, Q3{ux * sx + nx * 0.3, 1, uz * sx + nz * 0.3}, zinc);  // lesueurOperaBlock.ts:97
    }
  }

  // lesueurOperaBlock.ts:104 flat zinc roof: ear-clipped inset ring
  std::vector<int> idx;
  for (int i = 0; i < (int)inset.size(); i++) idx.push_back(i);
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // lesueurOperaBlock.ts:105
  int guard = 0;  // lesueurOperaBlock.ts:106
  auto T = [&](const P& a, const P& b, const P& c) { q({Q3{c[0], ridge, c[1]}, Q3{b[0], ridge, b[1]}, Q3{a[0], ridge, a[1]}, Q3{c[0], ridge, c[1]}}, Q3{0, 1, 0}, roofFlat); };  // lesueurOperaBlock.ts:107
  while (idx.size() > 3 && guard++ < 400) {  // lesueurOperaBlock.ts:108
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // lesueurOperaBlock.ts:110
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = inset[ia], b = inset[ib], c = inset[ic];
      if (cross(a, b, c) <= 1e-9) continue;  // lesueurOperaBlock.ts:112
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, inset[k]) >= 0 && cross(b, c, inset[k]) >= 0 && cross(c, a, inset[k]) >= 0) { some = true; break; }  // lesueurOperaBlock.ts:113
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // lesueurOperaBlock.ts:114
    }
    if (!cut) break;  // lesueurOperaBlock.ts:116
  }
  if (idx.size() == 3) T(inset[idx[0]], inset[idx[1]], inset[idx[2]]);  // lesueurOperaBlock.ts:118

  // lesueurOperaBlock.ts:120 brick chimney stacks on the roof, hashed along the longest inset edges
  struct Edge { P p, q; double l; };
  std::vector<Edge> edges;
  for (int i = 0; i < (int)inset.size(); i++) { const P p = inset[i], qq = inset[(i + 1) % n]; edges.push_back({p, qq, jsHypot({qq[0] - p[0], qq[1] - p[1]})}); }  // lesueurOperaBlock.ts:121
  std::stable_sort(edges.begin(), edges.end(), [](const Edge& x, const Edge& y) { return y.l < x.l; });  // lesueurOperaBlock.ts:121 sort((x, y) => y.l - x.l)
  for (double k = 0; k < K.CHIMNEYS; k++) {  // lesueurOperaBlock.ts:122
    const Edge& e = edges[(size_t)k % std::min<size_t>(4, edges.size())];
    if (e.l < 4) continue;
    const double t = 0.15 + 0.7 * lesueur_ts::hash(k, 3), cx = e.p[0] + (e.q[0] - e.p[0]) * t, cz = e.p[1] + (e.q[1] - e.p[1]) * t;  // lesueurOperaBlock.ts:125
    const P nn = nrmOf(e.p, e.q);
    const double px = cx - nn[0] * 0.6, pz = cz - nn[1] * 0.6, w = K.CHIMNEY_W / 2, y1 = ridge + K.CHIMNEY_H;  // lesueurOperaBlock.ts:126
    const std::array<P, 4> fx = {P{-w, -w}, P{w, -w}, P{w, w}, P{-w, w}};  // lesueurOperaBlock.ts:127
    for (int j = 0; j < 4; j++) {  // lesueurOperaBlock.ts:128
      const double x0 = fx[j][0], z0 = fx[j][1], x1 = fx[(j + 1) % 4][0], z1 = fx[(j + 1) % 4][1], mx = (x0 + x1) / 2, mz = (z0 + z1) / 2;
      q({Q3{px + x0, ridge, pz + z0}, Q3{px + x1, ridge, pz + z1}, Q3{px + x1, y1, pz + z1}, Q3{px + x0, y1, pz + z0}}, Q3{mx / w, 0, mz / w}, brick);  // lesueurOperaBlock.ts:130
    }
    q({Q3{px - w, y1, pz - w}, Q3{px + w, y1, pz - w}, Q3{px + w, y1, pz + w}, Q3{px - w, y1, pz + w}}, Q3{0, 1, 0}, stoneDk);  // lesueurOperaBlock.ts:132
  }
}
}  // namespace geo
