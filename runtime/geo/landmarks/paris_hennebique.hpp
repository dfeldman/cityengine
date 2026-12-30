// paris/commercial1/hennebique.ts — Immeuble Hennebique, 1 rue Danton, Paris 6e, whole file. Line-by-line; `// hennebique.ts:N` tags.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "mesh_builder.hpp"

namespace geo {

namespace henneb_ts {  // hennebique.ts's file-local names
using P = std::array<double, 2>;  // hennebique.ts:12
using Q3 = V3;
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // hennebique.ts:13
// hennebique.ts:15
struct ConstHenneb {
  double GROUND, FLOORS, CORNICE, ATTIC, INSET, EAVE_FRAC;  // storey heights, metres
  double BAY, MARGIN, MIN_WALL, WIN_W, WIN_BOT, WIN_TOP, FRAME, LINTEL;
  double RAIL_OUT, RAIL_H, PILASTER, PILASTER_OUT, BAND_OUT;
  double ARCH_W, ARCH_SEG, PIER_FLARE, BALUSTRADE_Y;
  double BOW_W, BOW_OUT, BOW_FROM, BOW_EVERY;  // bow windows on every other bay from this floor up
  double TOWER_R, TOWER_SIDES, TOWER_IN, TIP_RADIUS, DRUM_RISE, DOME_H, LANTERN_W, LANTERN_H, SPIRE_H;
};
inline const ConstHenneb HENNEBIQUE = {5.2, 6, 0.55, 1.8, 1.4, 0.8, 3.6, 1.0, 3, 1.2, 0.15, 2.3, 0.15, 0.25, 0.3, 0.95, 0.4, 0.12, 0.1, 2.8, 6, 0.45, 0.5, 2.0, 0.85, 1, 2, 3.3, 10, 1.2, 4.5, 3.2, 3.2, 0.7, 1.0, 1.4};
// hennebique.ts:24
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
}  // namespace henneb_ts

// hennebique.ts:26 — hennebique: arched ground storey, bow windows, zinc attic, round corner turret with lantern and bulb dome
inline void hennebique(MeshBuilder& out, const Fit& fit) {
  using henneb_ts::P;
  using henneb_ts::Q3;
  const henneb_ts::ConstHenneb& K = henneb_ts::HENNEBIQUE;
  const double H = fit.height;  // hennebique.ts:27
  const Rgb stone = hex("#d6c7ab"), stoneLt = hex("#e6dbc3"), stoneDk = hex("#b3a38a"), glass = hex("#46586a"), shopGlass = hex("#2f3a44"), iron = hex("#1f2326"), tile = hex("#6f9a8c"), zinc = hex("#7d8387"), roofFlat = hex("#7a7f82"), gold = hex("#b08a3e");  // hennebique.ts:28
  std::vector<P> raw;  // hennebique.ts:29
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = henneb_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // hennebique.ts:30 outward normal of a->b is (dz,-dx)
  const int n = (int)ring.size();  // hennebique.ts:31
  const double FLOOR = (H * K.EAVE_FRAC - K.GROUND - K.CORNICE) / K.FLOORS;  // hennebique.ts:32
  const double fl0 = K.GROUND;  // hennebique.ts:33
  const double eave = fl0 + K.FLOORS * FLOOR + K.CORNICE;  // hennebique.ts:34
  const double ridge = eave + K.ATTIC;  // hennebique.ts:35
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, henneb_ts::UVq, c, 0); };  // hennebique.ts:36
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, henneb_ts::UVq, c, 0); };  // hennebique.ts:37
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // hennebique.ts:38
  auto wall = [&](const P& a, const P& b, double y0, double y1, const Rgb& c, double off = 0) {  // hennebique.ts:39
    if (y1 - y0 < 0.01) return;  // hennebique.ts:40
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];  // hennebique.ts:41
    q({Q3{a[0] + nx * off, y0, a[1] + nz * off}, Q3{b[0] + nx * off, y0, b[1] + nz * off}, Q3{b[0] + nx * off, y1, b[1] + nz * off}, Q3{a[0] + nx * off, y1, a[1] + nz * off}}, Q3{nx, 0, nz}, c);  // hennebique.ts:42
  };
  auto strip = [&](const P& a, const P& b, double y, double o0, double o1, const Rgb& c) {  // hennebique.ts:44
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];  // hennebique.ts:45
    q({Q3{a[0] + nx * o0, y, a[1] + nz * o0}, Q3{b[0] + nx * o0, y, b[1] + nz * o0}, Q3{b[0] + nx * o1, y, b[1] + nz * o1}, Q3{a[0] + nx * o1, y, a[1] + nz * o1}}, Q3{0, 1, 0}, c);  // hennebique.ts:46
  };
  auto at = [&](const P& a, const P& u, double s, double v) -> P { const P nn = nrmOf(a, P{a[0] + u[0], a[1] + u[1]}); return P{a[0] + u[0] * s + nn[0] * v, a[1] + u[1] * s + nn[1] * v}; };  // hennebique.ts:48

  // hennebique.ts:50 the corner tower stands on the edge that turns hardest at both ends (the chamfer)
  auto turn = [&](int i) -> double {  // hennebique.ts:51
    const P a = ring[(i + n - 1) % n], b = ring[i], c = ring[(i + 1) % n];
    const double d1 = jsAtan2(b[1] - a[1], b[0] - a[0]), d2 = jsAtan2(c[1] - b[1], c[0] - b[0]);
    double d = std::fabs(d2 - d1);
    if (d > M_PI) d = 2 * M_PI - d;
    return d;
  };
  int tv = 0;
  double tb = -1;  // hennebique.ts:52 the tip = the vertex whose neighbourhood (TIP_RADIUS) turns most in total
  for (int i = 0; i < n; i++) { double sum = 0; for (int j = 0; j < n; j++) if (jsHypot({ring[j][0] - ring[i][0], ring[j][1] - ring[i][1]}) < K.TIP_RADIUS) sum += turn(j); if (sum > tb) { tb = sum; tv = i; } }  // hennebique.ts:53
  // hennebique.ts:54 the turret rounds the acute tip: centre = the tip cluster's centroid pulled TOWER_IN towards the plan's middle
  const P tp = ring[tv];  // hennebique.ts:55
  std::vector<P> clus;
  for (const P& p : ring) if (jsHypot({p[0] - tp[0], p[1] - tp[1]}) < K.TIP_RADIUS) clus.push_back(p);
  double cs0 = 0, cs1 = 0; for (const P& p : clus) cs0 = cs0 + p[0]; for (const P& p : clus) cs1 = cs1 + p[1];
  const P cen = {cs0 / (double)clus.size(), cs1 / (double)clus.size()};  // hennebique.ts:56
  double ms0 = 0, ms1 = 0; for (const P& p : ring) ms0 = ms0 + p[0]; for (const P& p : ring) ms1 = ms1 + p[1];
  const P mid = {ms0 / n, ms1 / n};  // hennebique.ts:57
  const double dl00 = jsHypot({mid[0] - cen[0], mid[1] - cen[1]}), dl0 = dl00 == 0 ? 1 : dl00;  // hennebique.ts:58
  const P tn = {-(mid[0] - cen[0]) / dl0, -(mid[1] - cen[1]) / dl0};  // hennebique.ts:59
  const P tc = {cen[0] - tn[0] * K.TOWER_IN, cen[1] - tn[1] * K.TOWER_IN};  // hennebique.ts:60

  std::vector<P> inset;  // hennebique.ts:62
  for (int i = 0; i < n; i++) {
    const P p = ring[i], pa = ring[(i + n - 1) % n], pb = ring[(i + 1) % n], n1 = nrmOf(pa, p), n2 = nrmOf(p, pb);  // hennebique.ts:63
    double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
    const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
    mx /= ml; mz /= ml;  // hennebique.ts:64
    const double k = jsMin(3, 1 / jsMax(0.35, mx * n1[0] + mz * n1[1]));  // hennebique.ts:65
    inset.push_back(P{p[0] - mx * K.INSET * k, p[1] - mz * K.INSET * k});  // hennebique.ts:66
  }

  for (int i = 0; i < n; i++) {  // hennebique.ts:69
    const P a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});  // hennebique.ts:70
    if (l < 0.3) continue;  // hennebique.ts:71
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1], ux = (b[0] - a[0]) / l, uz = (b[1] - a[1]) / l;
    const P u = {ux, uz};  // hennebique.ts:72
    wall(a, b, 0, eave, stone);  // hennebique.ts:73
    wall(a, b, fl0 - 0.35, fl0 + 0.2, stoneLt, 0.3);  // hennebique.ts:74 balustraded string course over the arches
    wall(a, b, eave - K.CORNICE, eave, stoneLt, 0.3);  // hennebique.ts:75
    strip(a, b, eave, 0, 0.3, stoneLt);  // hennebique.ts:76
    const P A2 = inset[i], B2 = inset[(i + 1) % n];
    const double rise = ridge - eave;
    const Q3 sl = {nx * rise, K.INSET, nz * rise};  // hennebique.ts:77
    const double sn0 = jsHypot({sl[0], sl[1], sl[2]}), sn = sn0 == 0 ? 1 : sn0;  // hennebique.ts:78
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{B2[0], ridge, B2[1]}, Q3{A2[0], ridge, A2[1]}}, Q3{sl[0] / sn, sl[1] / sn, sl[2] / sn}, zinc);  // hennebique.ts:79
    if (l < K.MIN_WALL) continue;  // hennebique.ts:80
    const double nb = jsMax(1, jsRound((l - 2 * K.MARGIN) / K.BAY)), bw = (l - 2 * K.MARGIN) / nb;  // hennebique.ts:81
    auto P3 = [&](double s2, double v, double y) -> Q3 { const P p = at(a, u, s2, v); return Q3{p[0], y, p[1]}; };  // hennebique.ts:82
    // hennebique.ts:83 ground storey: big arches between bulbous flared piers
    wall(a, b, 0, fl0 - 0.35, stoneDk, K.BAND_OUT);  // hennebique.ts:84
    for (double w = 0; w < nb; w++) {  // hennebique.ts:85
      const double c = K.MARGIN + (w + 0.5) * bw, hw = jsMin(K.ARCH_W, bw - 1.0) / 2, y0 = 0.5, ys = fl0 - 1.4 - hw * 0.6, o = K.BAND_OUT + 0.02;  // hennebique.ts:86
      const double h2s[2] = {hw + 0.2, hw}, vs[2] = {o, o + 0.04};
      const Rgb cols[2] = {stoneLt, shopGlass};
      for (int e = 0; e < 2; e++) {  // hennebique.ts:87
        const double h2 = h2s[e], v = vs[e];
        const Rgb col = cols[e];
        q({P3(c - h2, v, y0), P3(c + h2, v, y0), P3(c + h2, v, ys), P3(c - h2, v, ys)}, Q3{nx, 0, nz}, col);  // hennebique.ts:88
        for (double k = 0; k < K.ARCH_SEG; k++) {  // hennebique.ts:89
          const double t0 = M_PI * k / K.ARCH_SEG, t1 = M_PI * (k + 1) / K.ARCH_SEG;  // hennebique.ts:90
          tri(P3(c, v, ys), P3(c + h2 * jsCos(t0), v, ys + h2 * 0.65 * jsSin(t0)), P3(c + h2 * jsCos(t1), v, ys + h2 * 0.65 * jsSin(t1)), Q3{nx, 0, nz}, col);  // hennebique.ts:91
        }
      }
      q({P3(c - 0.05, o + 0.06, y0), P3(c + 0.05, o + 0.06, y0), P3(c + 0.05, o + 0.06, ys), P3(c - 0.05, o + 0.06, ys)}, Q3{nx, 0, nz}, iron);  // hennebique.ts:94
      // hennebique.ts:95 the pier beside it flares out under the string course
      const double pc = c + bw / 2;  // hennebique.ts:96
      if (w < nb) q({P3(pc - 0.5, 0.0, fl0 - 2.2), P3(pc + 0.5, 0.0, fl0 - 2.2), P3(pc + 0.8, K.PIER_FLARE, fl0 - 0.35), P3(pc - 0.8, K.PIER_FLARE, fl0 - 0.35)}, Q3{nx, -0.3, nz}, stoneLt);  // hennebique.ts:97
    }
    // hennebique.ts:99 upper floors: bays alternate flat window + iron rail / stacked bow window
    for (double f = 0; f < K.FLOORS; f++) {  // hennebique.ts:100
      const double y = fl0 + f * FLOOR;  // hennebique.ts:101
      for (double w = 0; w < nb; w++) {  // hennebique.ts:102
        const double c = K.MARGIN + (w + 0.5) * bw;  // hennebique.ts:103
        const bool bow = f >= K.BOW_FROM && std::fmod(w, K.BOW_EVERY) == 0 && bw > K.BOW_W + 0.9;  // hennebique.ts:104
        if (bow) {  // hennebique.ts:105
          const double hb = K.BOW_W / 2, ob = K.BOW_OUT, y0 = y + 0.05, y1 = y + FLOOR - 0.05;  // hennebique.ts:106
          // hennebique.ts:107 three faces: a square front and two splayed cheeks
          q({P3(c - hb, ob, y0), P3(c + hb, ob, y0), P3(c + hb, ob, y1), P3(c - hb, ob, y1)}, Q3{nx, 0, nz}, stoneLt);  // hennebique.ts:108
          q({P3(c - hb + 0.2, ob + 0.03, y + 0.35), P3(c + hb - 0.2, ob + 0.03, y + 0.35), P3(c + hb - 0.2, ob + 0.03, y + FLOOR - 0.45), P3(c - hb + 0.2, ob + 0.03, y + FLOOR - 0.45)}, Q3{nx, 0, nz}, glass);  // hennebique.ts:109
          for (const double sgn : {-1.0, 1.0}) {  // hennebique.ts:110
            const double e0 = c + sgn * (hb + 0.5), e1 = c + sgn * hb;  // hennebique.ts:111
            const Q3 sn2 = {nx * 0.7 + ux * sgn * 0.7, 0, nz * 0.7 + uz * sgn * 0.7};  // hennebique.ts:112
            const std::array<Q3, 4> pts = sgn > 0 ? std::array<Q3, 4>{P3(e1, ob, y0), P3(e0, 0.02, y0), P3(e0, 0.02, y1), P3(e1, ob, y1)} : std::array<Q3, 4>{P3(e0, 0.02, y0), P3(e1, ob, y0), P3(e1, ob, y1), P3(e0, 0.02, y1)};  // hennebique.ts:113
            q(pts, sn2, stoneLt);  // hennebique.ts:114
          }
          q({P3(c - hb - 0.5, 0, y1 - 0.05), P3(c + hb + 0.5, 0, y1 - 0.05), P3(c + hb, ob + 0.1, y1 - 0.05), P3(c - hb, ob + 0.1, y1 - 0.05)}, Q3{0, 1, 0}, stoneDk);  // hennebique.ts:116 flat roof slab of each bow
          q({P3(c - hb, ob, y + 0.35), P3(c + hb, ob, y + 0.35), P3(c + hb, ob + 0.06, y + 1.2), P3(c - hb, ob + 0.06, y + 1.2)}, Q3{nx, 0, nz}, iron);  // hennebique.ts:117 rail on the bow front
        } else {
          const double s0 = c - K.WIN_W / 2 - K.FRAME, s1 = c + K.WIN_W / 2 + K.FRAME;  // hennebique.ts:119
          wall(at(a, u, s0, 0), at(a, u, s1, 0), y + K.WIN_BOT, y + K.WIN_TOP + K.LINTEL, stoneLt, 0.04);  // hennebique.ts:120
          wall(at(a, u, c - K.WIN_W / 2, 0), at(a, u, c + K.WIN_W / 2, 0), y + K.WIN_BOT + 0.05, y + K.WIN_TOP, glass, 0.08);  // hennebique.ts:121
          wall(at(a, u, c - K.WIN_W / 2 - 0.3, 0), at(a, u, c + K.WIN_W / 2 + 0.3, 0), y + K.WIN_BOT, y + K.WIN_BOT + K.RAIL_H, iron, K.RAIL_OUT);  // hennebique.ts:122
          strip(at(a, u, c - K.WIN_W / 2 - 0.3, 0), at(a, u, c + K.WIN_W / 2 + 0.3, 0), y + K.WIN_BOT, 0, K.RAIL_OUT, stoneDk);  // hennebique.ts:123
        }
        if (f == K.FLOORS - 1) wall(at(a, u, c - 0.5, 0), at(a, u, c + 0.5, 0), eave - 1.5, eave - 0.7, tile, 0.12);  // hennebique.ts:125 tiled panel under the cornice
      }
      for (double w = 0; w <= nb; w++) {  // hennebique.ts:127
        const double s2 = K.MARGIN + w * bw - K.PILASTER / 2;  // hennebique.ts:128
        wall(at(a, u, jsMax(0, s2), 0), at(a, u, jsMin(l, s2 + K.PILASTER), 0), y, y + FLOOR, stoneLt, K.PILASTER_OUT);  // hennebique.ts:129
      }
    }
  }

  // hennebique.ts:134 the corner turret: a round drum on corbels, windows in arches, a cornice, a lantern ring and a bulb dome
  const double S = K.TOWER_SIDES, R = K.TOWER_R, yt = eave + K.DRUM_RISE;  // hennebique.ts:135
  auto pt = [&](double rr, double k) -> P { return P{tc[0] + rr * jsCos((2 * M_PI * k) / S), tc[1] + rr * jsSin((2 * M_PI * k) / S)}; };  // hennebique.ts:136
  auto ring3 = [&](double rr, double y, double k) -> Q3 { const P p = pt(rr, k); return Q3{p[0], y, p[1]}; };  // hennebique.ts:137
  auto face = [&](double k) -> Q3 { const double m = (2 * M_PI * (k + 0.5)) / S; return Q3{jsCos(m), 0, jsSin(m)}; };  // hennebique.ts:138
  const double sideW = 2 * R * jsSin(M_PI / S);  // hennebique.ts:139
  for (double k = 0; k < S; k++) {  // hennebique.ts:140
    const Q3 nm = face(k);
    const double midA = (2 * M_PI * (k + 0.5)) / S;  // hennebique.ts:141 (TS `mid`)
    if (nm[0] * tn[0] + nm[2] * tn[1] <= -0.2) continue;  // hennebique.ts:142 faces buried in the building
    q({ring3(R, fl0 + 1.5, k), ring3(R, fl0 + 1.5, k + 1), ring3(R, yt, k + 1), ring3(R, yt, k)}, nm, stone);  // hennebique.ts:143
    q({ring3(R - 0.9, fl0 - 1.4, k), ring3(R - 0.9, fl0 - 1.4, k + 1), ring3(R, fl0 + 1.5, k + 1), ring3(R, fl0 + 1.5, k)}, Q3{nm[0], -0.5, nm[2]}, stoneLt);  // hennebique.ts:144 the corbelled swell under the drum
    q({ring3(R + 0.3, eave - K.CORNICE, k), ring3(R + 0.3, eave - K.CORNICE, k + 1), ring3(R + 0.3, eave, k + 1), ring3(R + 0.3, eave, k)}, nm, stoneLt);  // hennebique.ts:145
    const double px = jsCos(midA + M_PI / 2), pz = jsSin(midA + M_PI / 2);  // hennebique.ts:146
    const P c = pt(R + 0.08, k + 0.5);
    const double w2 = jsMin(0.5, sideW * 0.18);  // hennebique.ts:147
    for (double f = 0; f < K.FLOORS; f++) {  // hennebique.ts:148
      const double y = fl0 + f * FLOOR;  // hennebique.ts:149
      if (y + 2.4 > eave - K.CORNICE) break;  // hennebique.ts:150
      q({Q3{c[0] - px * w2, y + 0.5, c[1] - pz * w2}, Q3{c[0] + px * w2, y + 0.5, c[1] + pz * w2}, Q3{c[0] + px * w2, y + 2.3, c[1] + pz * w2}, Q3{c[0] - px * w2, y + 2.3, c[1] - pz * w2}}, nm, glass);  // hennebique.ts:151
      if (std::fmod(f, 2) == 1) q({ring3(R + 0.45, y + 0.2, k), ring3(R + 0.45, y + 0.2, k + 1), ring3(R + 0.45, y + 1.0, k + 1), ring3(R + 0.45, y + 1.0, k)}, nm, iron);  // hennebique.ts:152
    }
    // hennebique.ts:154 lantern storey above the cornice: arched openings
    const double ya = eave + 0.3;  // hennebique.ts:155
    q({Q3{c[0] - px * w2, ya, c[1] - pz * w2}, Q3{c[0] + px * w2, ya, c[1] + pz * w2}, Q3{c[0] + px * w2, ya + 1.6, c[1] + pz * w2}, Q3{c[0] - px * w2, ya + 1.6, c[1] - pz * w2}}, nm, glass);  // hennebique.ts:156
    for (double j = 0; j < 3; j++) {  // hennebique.ts:157
      const double t0 = M_PI * j / 3, t1 = M_PI * (j + 1) / 3;  // hennebique.ts:158
      const Q3 A = {c[0], ya + 1.6, c[1]};  // hennebique.ts:159
      const Q3 B = {c[0] + px * w2 * jsCos(t0), ya + 1.6 + w2 * 0.9 * jsSin(t0), c[1] + pz * w2 * jsCos(t0)};  // hennebique.ts:160
      const Q3 C = {c[0] + px * w2 * jsCos(t1), ya + 1.6 + w2 * 0.9 * jsSin(t1), c[1] + pz * w2 * jsCos(t1)};  // hennebique.ts:161
      tri(A, B, C, nm, glass);  // hennebique.ts:162
    }
    q({ring3(R + 0.3, yt, k), ring3(R + 0.3, yt, k + 1), ring3(R * 0.95, yt + 0.4, k + 1), ring3(R * 0.95, yt + 0.4, k)}, Q3{nm[0], 0.5, nm[2]}, stoneLt);  // hennebique.ts:164
    const std::array<P, 6> prof = {P{0.95, 0.4}, P{1.05, 0.9}, P{0.95, 1.7}, P{0.7, 2.4}, P{0.35, 2.9}, P{0.1, K.DOME_H}};  // hennebique.ts:165
    for (size_t j = 0; j + 1 < prof.size(); j++) {  // hennebique.ts:166
      const double r0 = prof[j][0], h0 = prof[j][1], r1 = prof[j + 1][0], h1 = prof[j + 1][1], sl = (r0 - r1) * R;  // hennebique.ts:167
      const Q3 dn = {nm[0] * (h1 - h0), sl, nm[2] * (h1 - h0)};
      const double dl1 = jsHypot({dn[0], dn[1], dn[2]}), dl = dl1 == 0 ? 1 : dl1;  // hennebique.ts:168
      q({ring3(R * r0, yt + h0, k), ring3(R * r0, yt + h0, k + 1), ring3(R * r1, yt + h1, k + 1), ring3(R * r1, yt + h1, k)}, Q3{dn[0] / dl, dn[1] / dl, dn[2] / dl}, j % 2 ? zinc : stoneLt);  // hennebique.ts:169
    }
  }
  // hennebique.ts:172 finial on top of the dome
  const double yd = yt + K.DOME_H, lw = K.LANTERN_W / 2;  // hennebique.ts:173
  const std::array<P, 4> lp = {P{-lw, -lw}, P{lw, -lw}, P{lw, lw}, P{-lw, lw}};  // hennebique.ts:174
  for (int j = 0; j < 4; j++) {  // hennebique.ts:175
    const double x0 = lp[j][0], z0 = lp[j][1], x1 = lp[(j + 1) % 4][0], z1 = lp[(j + 1) % 4][1];  // hennebique.ts:176
    q({Q3{tc[0] + x0, yd, tc[1] + z0}, Q3{tc[0] + x1, yd, tc[1] + z1}, Q3{tc[0] + x1, yd + K.LANTERN_H, tc[1] + z1}, Q3{tc[0] + x0, yd + K.LANTERN_H, tc[1] + z0}}, Q3{(x0 + x1) / 2 / lw, 0, (z0 + z1) / 2 / lw}, j % 2 ? gold : stoneLt);  // hennebique.ts:177
    tri(Q3{tc[0] + x0, yd + K.LANTERN_H, tc[1] + z0}, Q3{tc[0] + x1, yd + K.LANTERN_H, tc[1] + z1}, Q3{tc[0], yd + K.LANTERN_H + K.SPIRE_H, tc[1]}, Q3{(x0 + x1) / 2 / lw, 0.6, (z0 + z1) / 2 / lw}, stoneDk);  // hennebique.ts:178
  }

  // hennebique.ts:181 flat zinc roof: ear-clipped inset ring
  std::vector<int> idx;
  for (int i = 0; i < (int)inset.size(); i++) idx.push_back(i);
  auto cross = [](const P& a, const P& b, const P& c) -> double { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };  // hennebique.ts:182
  int guard = 0;  // hennebique.ts:183
  auto T = [&](const P& a, const P& b, const P& c) { q({Q3{c[0], ridge, c[1]}, Q3{b[0], ridge, b[1]}, Q3{a[0], ridge, a[1]}, Q3{c[0], ridge, c[1]}}, Q3{0, 1, 0}, roofFlat); };  // hennebique.ts:184
  while (idx.size() > 3 && guard++ < 400) {  // hennebique.ts:185
    bool cut = false;
    for (size_t i = 0; i < idx.size() && !cut; i++) {  // hennebique.ts:187
      const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
      const P a = inset[ia], b = inset[ib], c = inset[ic];  // hennebique.ts:188
      if (cross(a, b, c) <= 1e-9) continue;  // hennebique.ts:189
      bool some = false;
      for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, inset[k]) >= 0 && cross(b, c, inset[k]) >= 0 && cross(c, a, inset[k]) >= 0) { some = true; break; }  // hennebique.ts:190
      if (some) continue;
      T(a, b, c); idx.erase(idx.begin() + i); cut = true;  // hennebique.ts:191
    }
    if (!cut) break;  // hennebique.ts:193
  }
  if (idx.size() == 3) T(inset[idx[0]], inset[idx[1]], inset[idx[2]]);  // hennebique.ts:195
}
}  // namespace geo
