// paris/commercial1/lePigalle.ts — Le Pigalle hotel block (Paris 9e), whole file. Line-by-line; `// lePigalle.ts:N` tags.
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

namespace pigalle_ts {  // lePigalle.ts's file-local names
using P = std::array<double, 2>;  // lePigalle.ts:5
using Q3 = V3;
// lePigalle.ts:6
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};
// lePigalle.ts:8
struct PigalleConst {
  double GROUND, FLOOR, FLOORS, CORNICE, ATTIC, INSET;  // storey heights, metres
  double BAY, MARGIN, MIN_WALL, WIN_W, WIN_BOT, WIN_TOP, FRAME, LINTEL;
  double RAIL_OUT, RAIL_H, PILASTER, PILASTER_OUT;
  double SHOP_TOP, ARCH_SPRING, ARCH_W, ARCH_SEG, PLANTER_H, PLANTER_OUT, BAND_OUT;
  double CHIMNEYS, CHIMNEY_W, CHIMNEY_H, SEED;
};
inline const PigalleConst PIGALLE = {6.2, 2.7, 5, 0.4, 0.9, 1.2, 3.6, 1.0, 3, 1.1, 0.1, 2.3, 0.15, 0.25, 0.3, 0.9, 0.5, 0.12, 2.9, 4.2, 3.0, 6, 0.55, 0.3, 0.08, 3, 0.8, 1.8, 9};
// lePigalle.ts:18
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
// lePigalle.ts:19
inline double hash(double a, double b) {
  int32_t h = toInt32(a * 374761393 + b * 668265263 + PIGALLE.SEED * 1274126177);
  h = toInt32((double)(h ^ (int32_t)(toUint32(h) >> 13)) * 1274126177);
  return (double)((uint32_t)(h ^ (int32_t)(toUint32(h) >> 16))) / 4294967296.0;
}
}  // namespace pigalle_ts

// lePigalle.ts:21 — lePigalle: a Haussmann hotel block: navy ground band, arched shopfronts, railed windows, cornice, zinc attic, chimneys
inline void lePigalle(MeshBuilder& out, const Fit& fit) {
  using pigalle_ts::P;
  using pigalle_ts::Q3;
  const pigalle_ts::PigalleConst& K = pigalle_ts::PIGALLE;  // lePigalle.ts:22
  const double H = fit.height;  // lePigalle.ts:22
  const Rgb stone = hex("#e8dfc9"), stoneLt = hex("#f2ebd9"), stoneDk = hex("#bdb299"), glass = hex("#35404a"), navy = hex("#1b2230"), gold = hex("#c98f3c"), warm = hex("#4a3626"), shopGlass = hex("#6b4a2c"), iron = hex("#1d2124"), zinc = hex("#6b7176"), brick = hex("#a8624a"), green = hex("#4f7a3a"), shutter = hex("#d9d2bd"), roofFlat = hex("#7a7f82");  // lePigalle.ts:23
  std::vector<P> raw;  // lePigalle.ts:24
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = pigalle_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // lePigalle.ts:25 outward normal of a->b is (dz,-dx)
  const int n = (int)ring.size();  // lePigalle.ts:26
  const double eave = K.GROUND + K.FLOORS * K.FLOOR + K.CORNICE;  // lePigalle.ts:27
  const double ridge = jsMax(eave + K.ATTIC, H);  // lePigalle.ts:28
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, pigalle_ts::UVq, c, 0); };  // lePigalle.ts:29
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, pigalle_ts::UVq, c, 0); };  // lePigalle.ts:30
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // lePigalle.ts:31
  auto wall = [&](const P& a, const P& b, double y0, double y1, const Rgb& c, double off = 0) {  // lePigalle.ts:32
    if (y1 - y0 < 0.01) return;
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    q({Q3{a[0] + nx * off, y0, a[1] + nz * off}, Q3{b[0] + nx * off, y0, b[1] + nz * off}, Q3{b[0] + nx * off, y1, b[1] + nz * off}, Q3{a[0] + nx * off, y1, a[1] + nz * off}}, Q3{nx, 0, nz}, c);
  };
  // lePigalle.ts:38 horizontal strip along a->b between offsets o0..o1, facing up
  auto strip = [&](const P& a, const P& b, double y, double o0, double o1, const Rgb& c) {
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    q({Q3{a[0] + nx * o0, y, a[1] + nz * o0}, Q3{b[0] + nx * o0, y, b[1] + nz * o0}, Q3{b[0] + nx * o1, y, b[1] + nz * o1}, Q3{a[0] + nx * o1, y, a[1] + nz * o1}}, Q3{0, 1, 0}, c);
  };
  auto at = [&](const P& a, const P& u, double s, double v) -> P { const P nn = nrmOf(a, P{a[0] + u[0], a[1] + u[1]}); return P{a[0] + u[0] * s + nn[0] * v, a[1] + u[1] * s + nn[1] * v}; };  // lePigalle.ts:43

  // lePigalle.ts:45 inset ring (miter) for the mansard's top edge
  std::vector<P> inset;
  for (int i = 0; i < n; i++) {
    const P p = ring[i], pa = ring[(i + n - 1) % n], pb = ring[(i + 1) % n];
    const P n1 = nrmOf(pa, p), n2 = nrmOf(p, pb);  // lePigalle.ts:47
    double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
    const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
    mx /= ml; mz /= ml;  // lePigalle.ts:48
    const double k = jsMin(3, 1 / jsMax(0.35, mx * n1[0] + mz * n1[1]));  // lePigalle.ts:49
    inset.push_back(P{p[0] - mx * K.INSET * k, p[1] - mz * K.INSET * k});  // lePigalle.ts:50
  }

  for (int i = 0; i < n; i++) {  // lePigalle.ts:53
    const P a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 0.3) continue;
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1], ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l;
    const P u = {ux, uz};  // lePigalle.ts:56
    wall(a, b, 0, eave, stone);  // lePigalle.ts:57
    wall(a, b, 0, K.GROUND, navy, K.BAND_OUT);  // lePigalle.ts:58
    wall(a, b, K.GROUND - 0.2, K.GROUND, gold, K.BAND_OUT + 0.04);  // lePigalle.ts:59 gold cornice line over the dark band
    wall(a, b, eave - K.CORNICE, eave, stoneLt, 0.2);  // lePigalle.ts:60 cornice
    strip(a, b, eave, 0, 0.2, stoneLt);  // lePigalle.ts:61
    // lePigalle.ts:62 low zinc attic slope
    const P A2 = inset[i], B2 = inset[(i + 1) % n];
    const double rise = ridge - eave;
    const Q3 sl = {nx * rise, K.INSET, nz * rise};  // lePigalle.ts:63
    const double sn0 = jsHypot({sl[0], sl[1], sl[2]}), sn = sn0 == 0 ? 1 : sn0;  // lePigalle.ts:64
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{B2[0], ridge, B2[1]}, Q3{A2[0], ridge, A2[1]}}, Q3{sl[0] / sn, sl[1] / sn, sl[2] / sn}, zinc);  // lePigalle.ts:65
    if (l < K.MIN_WALL) continue;  // lePigalle.ts:66
    const double nb = jsMax(1, jsRound((l - 2 * K.MARGIN) / K.BAY)), bw = (l - 2 * K.MARGIN) / nb;  // lePigalle.ts:67
    auto P3 = [&](double s, double v, double y) -> Q3 { const P p = at(a, u, s, v); return Q3{p[0], y, p[1]}; };  // lePigalle.ts:68
    // lePigalle.ts:69 arched openings: gold surround, warm interior, planter and railing below
    for (double w = 0; w < nb; w++) {  // lePigalle.ts:70
      const double c = K.MARGIN + (w + 0.5) * bw, hw = jsMin(K.ARCH_W, bw - 0.8) / 2, ys = K.ARCH_SPRING, o = K.BAND_OUT;
      auto arch = [&](double hw2, double v, const Rgb& col) {  // lePigalle.ts:72
        q({P3(c - hw2, v, K.SHOP_TOP + K.PLANTER_H), P3(c + hw2, v, K.SHOP_TOP + K.PLANTER_H), P3(c + hw2, v, ys), P3(c - hw2, v, ys)}, Q3{nx, 0, nz}, col);  // lePigalle.ts:73
        for (double k = 0; k < K.ARCH_SEG; k++) {  // lePigalle.ts:74
          const double t0 = M_PI * k / K.ARCH_SEG, t1 = M_PI * (k + 1) / K.ARCH_SEG;
          tri(P3(c, v, ys), P3(c + hw2 * jsCos(t0), v, ys + hw2 * jsSin(t0)), P3(c + hw2 * jsCos(t1), v, ys + hw2 * jsSin(t1)), Q3{nx, 0, nz}, col);  // lePigalle.ts:76
        }
      };
      arch(hw + 0.12, o + 0.01, gold); arch(hw, o + 0.03, warm);  // lePigalle.ts:79
      // lePigalle.ts:80 wooden shopfront glazing with gold mullions below
      q({P3(c - hw, o + 0.02, 0.4), P3(c + hw, o + 0.02, 0.4), P3(c + hw, o + 0.02, K.SHOP_TOP), P3(c - hw, o + 0.02, K.SHOP_TOP)}, Q3{nx, 0, nz}, shopGlass);  // lePigalle.ts:81
      for (const double m : {-hw, 0.0, hw}) q({P3(c + m - 0.05, o + 0.04, 0.4), P3(c + m + 0.05, o + 0.04, 0.4), P3(c + m + 0.05, o + 0.04, K.SHOP_TOP), P3(c + m - 0.05, o + 0.04, K.SHOP_TOP)}, Q3{nx, 0, nz}, gold);  // lePigalle.ts:82
      // lePigalle.ts:83 green planter band and terrace railing
      wall(at(a, u, c - hw - 0.3, 0), at(a, u, c + hw + 0.3, 0), K.SHOP_TOP, K.SHOP_TOP + K.PLANTER_H, green, K.PLANTER_OUT);  // lePigalle.ts:84
      wall(at(a, u, c - hw, 0), at(a, u, c + hw, 0), K.SHOP_TOP + K.PLANTER_H, K.SHOP_TOP + K.PLANTER_H + 0.7, iron, 0.15);  // lePigalle.ts:85
    }
    // lePigalle.ts:87 upper floors: a railing at every window
    for (double f = 0; f < K.FLOORS; f++) {  // lePigalle.ts:88
      const double y = K.GROUND + f * K.FLOOR;
      for (double w = 0; w < nb; w++) {  // lePigalle.ts:90
        const double c = K.MARGIN + (w + 0.5) * bw, s0 = c - K.WIN_W / 2 - K.FRAME, s1 = c + K.WIN_W / 2 + K.FRAME;
        wall(at(a, u, s0, 0), at(a, u, s1, 0), y + K.WIN_BOT, y + K.WIN_TOP + K.LINTEL, stoneLt, 0.04);  // lePigalle.ts:92 frame
        wall(at(a, u, c - K.WIN_W / 2, 0), at(a, u, c + K.WIN_W / 2, 0), y + K.WIN_BOT + 0.05, y + K.WIN_TOP, glass, 0.08);  // lePigalle.ts:93
        if (std::fmod(w + f, 2) == 0) wall(at(a, u, c - K.WIN_W / 2, 0), at(a, u, c - K.WIN_W / 2 + 0.3, 0), y + K.WIN_BOT + 0.05, y + K.WIN_TOP, shutter, 0.1);  // lePigalle.ts:94
        wall(at(a, u, c - K.WIN_W / 2 - 0.15, 0), at(a, u, c + K.WIN_W / 2 + 0.15, 0), y + K.WIN_BOT, y + K.WIN_BOT + K.RAIL_H, iron, K.RAIL_OUT);  // lePigalle.ts:95
      }
      for (double w = 0; w <= nb; w++) {  // lePigalle.ts:97 pilaster strips between windows
        const double s = K.MARGIN + w * bw - K.PILASTER / 2;
        wall(at(a, u, jsMax(0, s), 0), at(a, u, jsMin(l, s + K.PILASTER), 0), y, y + K.FLOOR, stoneLt, K.PILASTER_OUT);  // lePigalle.ts:99
      }
    }
  }

  // lePigalle.ts:104 flat zinc roof: ear-clipped inset ring
  std::vector<int> idx;
  for (int i = 0; i < (int)inset.size(); i++) idx.push_back(i);
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // lePigalle.ts:105
  int guard = 0;  // lePigalle.ts:106
  auto T = [&](const P& a, const P& b, const P& c) { q({Q3{c[0], ridge, c[1]}, Q3{b[0], ridge, b[1]}, Q3{a[0], ridge, a[1]}, Q3{c[0], ridge, c[1]}}, Q3{0, 1, 0}, roofFlat); };  // lePigalle.ts:107
  while (idx.size() > 3 && guard++ < 400) {  // lePigalle.ts:108
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // lePigalle.ts:110
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = inset[ia], b = inset[ib], c = inset[ic];
      if (cross(a, b, c) <= 1e-9) continue;  // lePigalle.ts:112
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, inset[k]) >= 0 && cross(b, c, inset[k]) >= 0 && cross(c, a, inset[k]) >= 0) { some = true; break; }  // lePigalle.ts:113
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // lePigalle.ts:114
    }
    if (!cut) break;  // lePigalle.ts:116
  }
  if (idx.size() == 3) T(inset[idx[0]], inset[idx[1]], inset[idx[2]]);  // lePigalle.ts:118

  // lePigalle.ts:120 brick chimney stacks on the roof, hashed along the longest inset edges
  struct Edge { P p, q; double l; };
  std::vector<Edge> edges;
  for (int i = 0; i < (int)inset.size(); i++) { const P p = inset[i], qq = inset[(i + 1) % n]; edges.push_back({p, qq, jsHypot({qq[0] - p[0], qq[1] - p[1]})}); }  // lePigalle.ts:121
  std::stable_sort(edges.begin(), edges.end(), [](const Edge& x, const Edge& y) { return y.l < x.l; });  // lePigalle.ts:121 sort((x, y) => y.l - x.l)
  for (double k = 0; k < K.CHIMNEYS; k++) {  // lePigalle.ts:122
    const Edge& e = edges[(size_t)k % std::min<size_t>(4, edges.size())];
    if (e.l < 4) continue;
    const double t = 0.15 + 0.7 * pigalle_ts::hash(k, 3), cx = e.p[0] + (e.q[0] - e.p[0]) * t, cz = e.p[1] + (e.q[1] - e.p[1]) * t;  // lePigalle.ts:125
    const P nn = nrmOf(e.p, e.q);
    const double px = cx - nn[0] * 0.6, pz = cz - nn[1] * 0.6, w = K.CHIMNEY_W / 2, y1 = ridge + K.CHIMNEY_H;  // lePigalle.ts:126
    const std::array<P, 4> fx = {P{-w, -w}, P{w, -w}, P{w, w}, P{-w, w}};  // lePigalle.ts:127
    for (int j = 0; j < 4; j++) {  // lePigalle.ts:128
      const double x0 = fx[j][0], z0 = fx[j][1], x1 = fx[(j + 1) % 4][0], z1 = fx[(j + 1) % 4][1], mx = (x0 + x1) / 2, mz = (z0 + z1) / 2;
      q({Q3{px + x0, ridge, pz + z0}, Q3{px + x1, ridge, pz + z1}, Q3{px + x1, y1, pz + z1}, Q3{px + x0, y1, pz + z0}}, Q3{mx / w, 0, mz / w}, brick);  // lePigalle.ts:130
    }
    q({Q3{px - w, y1, pz - w}, Q3{px + w, y1, pz - w}, Q3{px + w, y1, pz + w}, Q3{px - w, y1, pz + w}}, Q3{0, 1, 0}, stoneDk);  // lePigalle.ts:132
  }
}

}  // namespace geo
