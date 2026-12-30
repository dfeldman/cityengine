// paris/commercial1/creditLyonnais.ts — Ancien Siege du Credit Lyonnais, 19 boulevard des Italiens, Paris 2e, whole file.
// Line-by-line; `// creditLyonnais.ts:N` tags.
#pragma once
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

namespace credly_ts {  // creditLyonnais.ts's file-local names
using P = std::array<double, 2>;  // creditLyonnais.ts:16
using Q3 = V3;  // creditLyonnais.ts:17
inline const std::array<V2, 4> UVq = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};  // creditLyonnais.ts:18
// creditLyonnais.ts:20
struct ConstCredly {
  double STREET_NZ, PARTY_NZ;  // front edges below STREET_NZ; party walls above PARTY_NZ
  double GROUND, MEZZ, FLOOR, FLOORS, ATTIC, CORNICE;  // eave = 19.3
  double MANSARD, INSET, CREST, COURT_Y, COURT_INSET, SKY_H;
  double BAY, MARGIN, WIN_W, ARCH_W, ARCH_TOP, FRAME;
  double RUST, RUST_OUT, PIL_W, PIL_OUT, BAL_OUT, BAL_H;
  double DORMER_W, DORMER_H, DORMER_OUT;
  double PAV_T, PAV_W, PAV_OUT, PAV_TOP, PORTAL_W, PORTAL_H;
  double CARY_R, CLOCK_R, CLOCK_Y, PED_H, PED_SEG;
  double DOME_W, DOME_Y0, DOME_H, DOME_SEG, LANTERN;
};
inline const ConstCredly CREDIT_LYONNAIS = {-0.6, 0.6, 4.6, 2.4, 3.9, 2, 2.6, 1.0, 5.4, 3.0, 0.7, 21.5, 17, 1.6, 4.0, 1.4, 1.6, 2.4, 6.2, 0.25,
                                             0.55, 0.06, 0.75, 0.22, 0.35, 0.9, 1.5, 1.8, 1.1, 0.49, 13, 1.6, 23.5, 4.4, 8.5, 0.42, 1.3, 15.4, 3.2, 10,
                                             12, 24.5, 10.5, 9, 1.4};
// creditLyonnais.ts:32
inline double area(const std::vector<P>& p) {
  double s = 0;
  for (size_t i = 0; i < p.size(); i++) { const P a = p[i], b = p[(i + 1) % p.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
// creditLyonnais.ts:46 edge frame: s along a->b, v outward, y up
struct F { P a; P u; double nx, nz, l; };
}  // namespace credly_ts

// creditLyonnais.ts:34 — creditLyonnais: rusticated arcade, giant pilasters, mansard with dormers, centre pavilion with caryatids, clock,
// segmental pediment and a square imperial dome, glazed court roof
inline void creditLyonnais(MeshBuilder& out, const Fit& fit) {
  using credly_ts::P;
  using credly_ts::Q3;
  using credly_ts::F;
  const credly_ts::ConstCredly& K = credly_ts::CREDIT_LYONNAIS;  // creditLyonnais.ts:35
  const Rgb stone = hex("#e4dac4"), stoneLt = hex("#f0e8d6"), stoneDk = hex("#c2b79e"), party = hex("#b8ac94"), glass = hex("#2c353d"), door = hex("#3a3026");  // creditLyonnais.ts:36
  const Rgb iron = hex("#22262a"), slate = hex("#4b5260"), slateLt = hex("#5c6372"), roofFlat = hex("#6c7176"), sky = hex("#8fa3b0"), gold = hex("#c9a54a"), clock = hex("#f4f0e2");  // creditLyonnais.ts:37
  std::vector<P> raw;  // creditLyonnais.ts:38
  if (fit.ring && !fit.ring->empty()) { for (const P2& q : *fit.ring) raw.push_back(P{q.x, q.z}); }
  else raw = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<P> ring = credly_ts::area(raw) < 0 ? std::vector<P>(raw.rbegin(), raw.rend()) : raw;  // creditLyonnais.ts:39
  const int n = (int)ring.size();  // creditLyonnais.ts:40
  const double eave = K.GROUND + K.MEZZ + K.FLOORS * K.FLOOR + K.ATTIC + K.CORNICE, ridge = eave + K.MANSARD;  // creditLyonnais.ts:41
  auto q = [&](const std::array<Q3, 4>& pts, const Q3& nrm, const Rgb& c) { out.quad(pts, nrm, credly_ts::UVq, c, 0); };  // creditLyonnais.ts:42
  auto tri = [&](const Q3& a, const Q3& b, const Q3& c2, const Q3& nrm, const Rgb& c) { out.quad({a, b, c2, a}, nrm, credly_ts::UVq, c, 0); };  // creditLyonnais.ts:43
  auto nrmOf = [](const P& a, const P& b) -> P { const double l0 = jsHypot({b[0] - a[0], b[1] - a[1]}), l = l0 == 0 ? 1 : l0; return P{(b[1] - a[1]) / l, -(b[0] - a[0]) / l}; };  // creditLyonnais.ts:44

  auto P3 = [](const F& f, double s, double v, double y) -> Q3 { return Q3{f.a[0] + f.u[0] * s + f.nx * v, y, f.a[1] + f.u[1] * s + f.nz * v}; };  // creditLyonnais.ts:48
  auto face = [&](const F& f, double s0, double s1, double y0, double y1, double v, const Rgb& c) {  // creditLyonnais.ts:49
    if (y1 - y0 < 0.01 || s1 - s0 < 0.01) return;
    q({P3(f, s0, v, y0), P3(f, s1, v, y0), P3(f, s1, v, y1), P3(f, s0, v, y1)}, Q3{f.nx, 0, f.nz}, c);  // creditLyonnais.ts:51
  };
  // creditLyonnais.ts:53 a block standing proud of the wall: front, both cheeks, top
  auto boss = [&](const F& f, double s0, double s1, double y0, double y1, double v, const Rgb& c, bool top = true) {
    face(f, s0, s1, y0, y1, v, c);  // creditLyonnais.ts:55
    q({P3(f, s0, 0, y0), P3(f, s0, v, y0), P3(f, s0, v, y1), P3(f, s0, 0, y1)}, Q3{-f.u[0], 0, -f.u[1]}, c);  // creditLyonnais.ts:56
    q({P3(f, s1, v, y0), P3(f, s1, 0, y0), P3(f, s1, 0, y1), P3(f, s1, v, y1)}, Q3{f.u[0], 0, f.u[1]}, c);  // creditLyonnais.ts:57
    if (top) q({P3(f, s0, v, y1), P3(f, s1, v, y1), P3(f, s1, 0, y1), P3(f, s0, 0, y1)}, Q3{0, 1, 0}, c);  // creditLyonnais.ts:58
  };
  // creditLyonnais.ts:60 round-headed opening: rectangle to spring, then a fan of SEG strips
  auto arch = [&](const F& f, double c, double w, double y0, double top, double v, const Rgb& col, double seg = 6) {
    const double r = w / 2, spring = top - r;  // creditLyonnais.ts:62
    face(f, c - r, c + r, y0, spring, v, col);  // creditLyonnais.ts:63
    for (double k = 0; k < seg; k++) {  // creditLyonnais.ts:64
      const double t0 = M_PI * k / seg, t1 = M_PI * (k + 1) / seg;
      tri(P3(f, c, v, spring), P3(f, c + r * jsCos(t0), v, spring + r * jsSin(t0)), P3(f, c + r * jsCos(t1), v, spring + r * jsSin(t1)), Q3{f.nx, 0, f.nz}, col);  // creditLyonnais.ts:66
    }
  };
  auto disc = [&](const F& f, double c, double y, double r, double v, const Rgb& col, double seg = 12) {  // creditLyonnais.ts:69
    for (double k = 0; k < seg; k++) {
      const double t0 = 2 * M_PI * k / seg, t1 = 2 * M_PI * (k + 1) / seg;  // creditLyonnais.ts:71
      tri(P3(f, c, v, y), P3(f, c + r * jsCos(t0), v, y + r * jsSin(t0)), P3(f, c + r * jsCos(t1), v, y + r * jsSin(t1)), Q3{f.nx, 0, f.nz}, col);  // creditLyonnais.ts:72
    }
  };
  auto post = [&](const F& f, double c, double v, double y0, double y1, double r, const Rgb& col) { F g = f; g.a = P{f.a[0] + f.nx * (v - r), f.a[1] + f.nz * (v - r)}; boss(g, c - r, c + r, y0, y1, 2 * r, col); };  // creditLyonnais.ts:75

  // creditLyonnais.ts:77 inset ring for the mansard top
  std::vector<P> inset;
  for (int i = 0; i < n; i++) {  // creditLyonnais.ts:78
    const P p = ring[i], pa = ring[(i + n - 1) % n], pb = ring[(i + 1) % n], n1 = nrmOf(pa, p), n2 = nrmOf(p, pb);  // creditLyonnais.ts:79
    double mx = n1[0] + n2[0], mz = n1[1] + n2[1];
    const double ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
    mx /= ml; mz /= ml;  // creditLyonnais.ts:80
    const double k = jsMin(3, 1 / jsMax(0.35, mx * n1[0] + mz * n1[1]));  // creditLyonnais.ts:81
    inset.push_back(P{p[0] - mx * K.INSET * k, p[1] - mz * K.INSET * k});  // creditLyonnais.ts:82
  }

  // creditLyonnais.ts:85 the front chord: the longest edge facing -z carries the pavilion
  int fi = -1;
  double fl = 0;  // creditLyonnais.ts:86
  for (int i = 0; i < n; i++) { const P a = ring[i], b = ring[(i + 1) % n]; const double l = jsHypot({b[0] - a[0], b[1] - a[1]}); if (nrmOf(a, b)[1] < K.STREET_NZ && l > fl) { fl = l; fi = i; } }  // creditLyonnais.ts:87
  if (fi < 0) return;  // creditLyonnais.ts:90 the TS reads ring[-1] here and throws before drawing anything

  // creditLyonnais.ts:89 the boulevard run: every front edge projected onto the longest one's direction; the pavilion sits at PAV_T along it
  const P fa = ring[fi], fb = ring[(fi + 1) % n], fu = {(fb[0] - fa[0]) / fl, (fb[1] - fa[1]) / fl};
  const P fn = nrmOf(fa, fb);
  const double fnx = fn[0], fnz = fn[1];  // creditLyonnais.ts:90
  double s0r = INFINITY, s1r = -INFINITY, vr = -INFINITY;  // creditLyonnais.ts:91
  for (int i = 0; i < n; i++) {  // creditLyonnais.ts:92
    const P a = ring[i], b = ring[(i + 1) % n];
    if (nrmOf(a, b)[1] >= K.STREET_NZ) continue;  // creditLyonnais.ts:94
    for (const P& p : {a, b}) { const double s = (p[0] - fa[0]) * fu[0] + (p[1] - fa[1]) * fu[1], v = (p[0] - fa[0]) * fnx + (p[1] - fa[1]) * fnz; s0r = jsMin(s0r, s); s1r = jsMax(s1r, s); vr = jsMax(vr, v); }  // creditLyonnais.ts:95
  }
  const F runF = {P{fa[0] + fu[0] * s0r + fnx * vr, fa[1] + fu[1] * s0r + fnz * vr}, fu, fnx, fnz, s1r - s0r};  // creditLyonnais.ts:97
  const double pavS = s0r + K.PAV_T * (s1r - s0r);  // creditLyonnais.ts:98 in the front chord's s
  auto inPav = [&](const F& f, double s) -> bool { if (f.nz >= K.STREET_NZ) return false; const double x = f.a[0] + f.u[0] * s - fa[0], z = f.a[1] + f.u[1] * s - fa[1]; return std::fabs(x * fu[0] + z * fu[1] - pavS) < K.PAV_W / 2 + 0.5; };  // creditLyonnais.ts:99
  auto yF = [&](double f) -> double { return K.GROUND + K.MEZZ + f * K.FLOOR; };  // creditLyonnais.ts:100
  for (int i = 0; i < n; i++) {  // creditLyonnais.ts:101
    const P a = ring[i], b = ring[(i + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});  // creditLyonnais.ts:102
    if (l < 0.2) continue;  // creditLyonnais.ts:103
    const P nn = nrmOf(a, b);
    const double nx = nn[0], nz = nn[1];
    const F f = {a, P{(b[0] - a[0]) / l, (b[1] - a[1]) / l}, nx, nz, l};  // creditLyonnais.ts:104
    // creditLyonnais.ts:105 mansard slope
    const P A2 = inset[i], B2 = inset[(i + 1) % n];
    const double rise = K.MANSARD, sn = jsHypot({nx * rise, K.INSET, nz * rise});  // creditLyonnais.ts:106
    q({Q3{a[0], eave, a[1]}, Q3{b[0], eave, b[1]}, Q3{B2[0], ridge, B2[1]}, Q3{A2[0], ridge, A2[1]}}, Q3{nx * rise / sn, K.INSET / sn, nz * rise / sn}, slate);  // creditLyonnais.ts:107
    if (nz > K.PARTY_NZ || l < 2.5) { face(f, 0, l, 0, eave, 0, l < 2.5 ? stone : party); continue; }  // creditLyonnais.ts:108
    face(f, 0, l, 0, eave, 0, stone);  // creditLyonnais.ts:109
    // creditLyonnais.ts:110 cornice and string courses
    boss(f, 0, l, eave - K.CORNICE, eave, 0.55, stoneLt);  // creditLyonnais.ts:111
    boss(f, 0, l, yF(0) - 0.3, yF(0), 0.2, stoneLt);  // creditLyonnais.ts:112
    boss(f, 0, l, yF(K.FLOORS) - 0.25, yF(K.FLOORS), 0.15, stoneLt);  // creditLyonnais.ts:113
    {  // creditLyonnais.ts:114 crest rail on the mansard ridge
      const double h0 = jsHypot({B2[0] - A2[0], B2[1] - A2[1]}), hd = h0 == 0 ? 1 : h0;
      F g = f; g.a = A2; g.u = P{(B2[0] - A2[0]) / hd, (B2[1] - A2[1]) / hd};
      face(g, 0, jsHypot({B2[0] - A2[0], B2[1] - A2[1]}), ridge, ridge + K.CREST, 0, iron);  // creditLyonnais.ts:115
    }
    if (l < K.BAY) continue;  // creditLyonnais.ts:116
    // creditLyonnais.ts:117 rusticated ground storey + mezzanine: courses as thin proud bands
    for (double y = K.RUST; y < yF(0) - 0.3; y += K.RUST) boss(f, 0, l, y - 0.06, y, K.RUST_OUT, stoneDk, false);  // creditLyonnais.ts:118
    const double nb = jsMax(1, std::floor((l - 2 * K.MARGIN) / K.BAY)), bw = (l - 2 * K.MARGIN) / nb;  // creditLyonnais.ts:119
    for (double w = 0; w < nb; w++) {  // creditLyonnais.ts:120
      const double c = K.MARGIN + (w + 0.5) * bw;  // creditLyonnais.ts:121
      if (inPav(f, c)) continue;  // creditLyonnais.ts:122
      arch(f, c, K.ARCH_W, 0, K.ARCH_TOP, 0.08, glass);  // creditLyonnais.ts:123
      face(f, c - 0.25, c + 0.25, K.ARCH_TOP - 0.7, K.ARCH_TOP + 0.15, 0.12, stoneLt);  // creditLyonnais.ts:124 keystone
      for (double fl2 = 0; fl2 < K.FLOORS; fl2++) {  // creditLyonnais.ts:125
        const double y = yF(fl2), top = y + 2.9;  // creditLyonnais.ts:126
        face(f, c - K.WIN_W / 2 - K.FRAME, c + K.WIN_W / 2 + K.FRAME, y + 0.3, top + 0.35, 0.05, stoneLt);  // creditLyonnais.ts:127
        face(f, c - K.WIN_W / 2, c + K.WIN_W / 2, y + 0.4, top, 0.09, glass);  // creditLyonnais.ts:128
        boss(f, c - K.WIN_W / 2 - 0.4, c + K.WIN_W / 2 + 0.4, top + 0.35, top + 0.6, 0.3, stoneLt);  // creditLyonnais.ts:129 cornice hood
        if (fl2 == 0) { boss(f, c - K.WIN_W / 2 - 0.2, c + K.WIN_W / 2 + 0.2, y, y + 0.12, K.BAL_OUT, stoneLt); face(f, c - K.WIN_W / 2 - 0.2, c + K.WIN_W / 2 + 0.2, y + 0.12, y + K.BAL_H, K.BAL_OUT, stoneLt); }  // creditLyonnais.ts:130
        else face(f, c - K.WIN_W / 2, c + K.WIN_W / 2, y + 0.4, y + 1.2, 0.14, iron);  // creditLyonnais.ts:131
      }
      // creditLyonnais.ts:133 attic windows (small, square)
      face(f, c - 0.6, c + 0.6, yF(K.FLOORS) + 0.4, yF(K.FLOORS) + 1.8, 0.07, glass);  // creditLyonnais.ts:134
      // creditLyonnais.ts:135 dormer on the mansard
      auto vs = [&](double y) -> double { return -K.INSET * (y - eave) / K.MANSARD; };  // creditLyonnais.ts:136
      const double yb = eave + 0.9, y1 = yb + K.DORMER_H, hw = K.DORMER_W / 2, vf = vs(yb) + K.DORMER_OUT;
      face(f, c - hw - 0.25, c + hw + 0.25, yb - 0.1, y1 + 0.3, vf - 0.05, stoneLt);  // creditLyonnais.ts:137
      face(f, c - hw, c + hw, yb, y1, vf, glass);  // creditLyonnais.ts:138
      q({P3(f, c - hw - 0.25, vs(y1), yb), P3(f, c - hw - 0.25, vf - 0.05, yb), P3(f, c - hw - 0.25, vf - 0.05, y1 + 0.3), P3(f, c - hw - 0.25, vs(y1), y1 + 0.3)}, Q3{-f.u[0], 0, -f.u[1]}, stoneDk);  // creditLyonnais.ts:139
      q({P3(f, c + hw + 0.25, vf - 0.05, yb), P3(f, c + hw + 0.25, vs(y1), yb), P3(f, c + hw + 0.25, vs(y1), y1 + 0.3), P3(f, c + hw + 0.25, vf - 0.05, y1 + 0.3)}, Q3{f.u[0], 0, f.u[1]}, stoneDk);  // creditLyonnais.ts:140
      // creditLyonnais.ts:141 segmental dormer head
      tri(P3(f, c - hw - 0.35, vf, y1 + 0.3), P3(f, c + hw + 0.35, vf, y1 + 0.3), P3(f, c, vf, y1 + 0.95), Q3{f.nx, 0, f.nz}, stoneLt);  // creditLyonnais.ts:142
      q({P3(f, c - hw - 0.35, vf, y1 + 0.3), P3(f, c, vf, y1 + 0.95), P3(f, c, vs(y1 + 0.95), y1 + 0.95), P3(f, c - hw - 0.35, vs(y1), y1 + 0.3)}, Q3{0, 1, 0}, slateLt);  // creditLyonnais.ts:143
      q({P3(f, c, vf, y1 + 0.95), P3(f, c + hw + 0.35, vf, y1 + 0.3), P3(f, c + hw + 0.35, vs(y1), y1 + 0.3), P3(f, c, vs(y1 + 0.95), y1 + 0.95)}, Q3{0, 1, 0}, slateLt);  // creditLyonnais.ts:144
    }
    // creditLyonnais.ts:146 giant-order pilasters between bays through the two noble floors + attic
    for (double w = 0; w <= nb; w++) {  // creditLyonnais.ts:147
      const double s = K.MARGIN + w * bw;  // creditLyonnais.ts:148
      if (inPav(f, s)) continue;  // creditLyonnais.ts:149
      boss(f, jsMax(0, s - K.PIL_W / 2), jsMin(l, s + K.PIL_W / 2), yF(0), eave - K.CORNICE, K.PIL_OUT, stoneLt);  // creditLyonnais.ts:150
      boss(f, jsMax(0, s - K.PIL_W / 2 - 0.1), jsMin(l, s + K.PIL_W / 2 + 0.1), eave - K.CORNICE - 0.6, eave - K.CORNICE, K.PIL_OUT + 0.08, stoneLt, false);  // creditLyonnais.ts:151 capital
    }
  }

  // creditLyonnais.ts:156 pavilion (a hoisted function in the TS)
  auto pavilion = [&](const F& f, double pc) {
    const double p0 = pc - K.PAV_W / 2, p1 = pc + K.PAV_W / 2, v = K.PAV_OUT, top = K.PAV_TOP;  // creditLyonnais.ts:157
    boss(f, p0, p1, 0, top, v, stone, false);  // creditLyonnais.ts:158
    for (double y = K.RUST; y < yF(0) - 0.3; y += K.RUST) { F g = f; g.a = P{f.a[0] + f.nx * v, f.a[1] + f.nz * v}; boss(g, p0, p1, y - 0.06, y, K.RUST_OUT, stoneDk, false); }  // creditLyonnais.ts:159
    F pf = f; pf.a = P{f.a[0] + f.nx * v, f.a[1] + f.nz * v};  // creditLyonnais.ts:160
    // creditLyonnais.ts:161 great portal with two side arches
    arch(pf, pc, K.PORTAL_W, 0, K.PORTAL_H, 0.06, door, 8);  // creditLyonnais.ts:162
    for (const double d : {-1.0, 1.0}) {  // creditLyonnais.ts:163
      arch(pf, pc + d * 4.3, 1.8, 0, 5.2, 0.06, glass);  // creditLyonnais.ts:164
      disc(pf, pc + d * 4.3, 7.6, 0.7, 0.06, glass, 10);  // creditLyonnais.ts:165 oeil-de-boeuf
      boss(pf, pc + d * 4.3 - 0.5, pc + d * 4.3 + 0.5, 0, top - 0.8, 0.15, stoneLt, false);  // creditLyonnais.ts:166 ground-to-attic pilaster strips are hidden behind the caryatids above
    }
    boss(pf, p0 - 0.2, p1 + 0.2, yF(0) + 2.3, yF(0) + 2.7, 0.35, stoneLt);  // creditLyonnais.ts:168 balcony slab over the portal
    face(pf, pc - 3, pc + 3, yF(0) + 2.7, yF(0) + 3.5, 0.45, iron);  // creditLyonnais.ts:169
    // creditLyonnais.ts:170 upper storeys: a tall arched window flanked by caryatid pairs
    arch(pf, pc, 2.6, yF(0) + 2.8, yF(1) + 2.6, 0.06, glass);  // creditLyonnais.ts:171
    for (const double d : {-1.0, 1.0}) for (const double e : {2.2, 3.1}) {  // creditLyonnais.ts:172
      const double s = pc + d * e;  // creditLyonnais.ts:173
      post(pf, s, 0.6, yF(1) + 0.4, K.CLOCK_Y + 1.6, K.CARY_R, stoneLt);  // creditLyonnais.ts:174 caryatid
      boss(pf, s - 0.5, s + 0.5, yF(1), yF(1) + 0.4, 1.0, stoneLt);  // creditLyonnais.ts:175 plinth
      boss(pf, s - 0.55, s + 0.55, K.CLOCK_Y + 1.6, K.CLOCK_Y + 2.1, 1.05, stoneLt);  // creditLyonnais.ts:176 abacus
      boss(pf, s - 0.3, s + 0.3, K.CLOCK_Y + 1.15, K.CLOCK_Y + 1.6, 0.95, stoneDk, false);  // creditLyonnais.ts:177 heads
    }
    for (const double d : {-1.0, 1.0}) arch(pf, pc + d * 5.3, 1.2, yF(0) + 3.0, yF(0) + 6.4, 0.06, glass);  // creditLyonnais.ts:179
    // creditLyonnais.ts:180 clock
    disc(pf, pc, K.CLOCK_Y, K.CLOCK_R + 0.25, 0.1, gold, 14);  // creditLyonnais.ts:181
    disc(pf, pc, K.CLOCK_Y, K.CLOCK_R, 0.14, clock, 14);  // creditLyonnais.ts:182
    face(pf, pc - 0.06, pc + 0.06, K.CLOCK_Y, K.CLOCK_Y + K.CLOCK_R * 0.8, 0.17, iron);  // creditLyonnais.ts:183
    face(pf, pc, pc + K.CLOCK_R * 0.6, K.CLOCK_Y - 0.05, K.CLOCK_Y + 0.05, 0.17, iron);  // creditLyonnais.ts:184
    // creditLyonnais.ts:185 entablature, then a segmental pediment holding a sculpture relief
    boss(pf, p0 - 0.3, p1 + 0.3, top - 1.4, top, 0.6, stoneLt);  // creditLyonnais.ts:186
    const double yP = top, R = (K.PAV_W / 2 + 0.3), segs = K.PED_SEG, vp = 0.3;  // creditLyonnais.ts:187
    for (double k = 0; k < segs; k++) {  // creditLyonnais.ts:188
      const double t0 = M_PI * k / segs, t1 = M_PI * (k + 1) / segs;  // creditLyonnais.ts:189
      const Q3 A = P3(pf, pc + R * jsCos(t0), vp, yP + K.PED_H * jsSin(t0)), B = P3(pf, pc + R * jsCos(t1), vp, yP + K.PED_H * jsSin(t1));  // creditLyonnais.ts:190
      tri(P3(pf, pc, vp, yP), A, B, Q3{f.nx, 0, f.nz}, stone);  // creditLyonnais.ts:191
      const Q3 A0 = P3(pf, pc + R * jsCos(t0), -v - 1, yP + K.PED_H * jsSin(t0)), B0 = P3(pf, pc + R * jsCos(t1), -v - 1, yP + K.PED_H * jsSin(t1));  // creditLyonnais.ts:192
      q({A, B, B0, A0}, Q3{0, 1, 0}, slateLt);  // creditLyonnais.ts:193
    }
    // creditLyonnais.ts:195 sculpture group in the tympanum
    for (double k = -2; k <= 2; k++) post(pf, pc + k * 1.2, vp + 0.5, yP + 0.2, yP + K.PED_H * 0.75 * jsCos(k * 0.3) - 0.4, 0.35, stoneLt);  // creditLyonnais.ts:196
    // creditLyonnais.ts:197 square slate dome with an imperial (bell) profile, set back over the pavilion
    const double hw0 = K.DOME_W / 2, cv = -K.DOME_W / 2 + v * 0.5, segD = K.DOME_SEG;  // creditLyonnais.ts:198
    auto prof = [&](double t) -> double { return hw0 * (t < 0.55 ? 1 - 0.25 * std::pow(t / 0.55, 2) : 0.75 * jsCos((t - 0.55) / 0.45 * M_PI / 2) + 0.05); };  // creditLyonnais.ts:199
    auto sq = [&](double hw, double y) -> std::array<Q3, 4> { return {P3(f, pc - hw, cv - hw, y), P3(f, pc + hw, cv - hw, y), P3(f, pc + hw, cv + hw, y), P3(f, pc - hw, cv + hw, y)}; };  // creditLyonnais.ts:200
    auto band = [&](const std::array<Q3, 4>& r0, const std::array<Q3, 4>& r1, const Rgb& c) {  // creditLyonnais.ts:201
      for (int j = 0; j < 4; j++) {
        const Q3 a0 = r0[j], b0 = r0[(j + 1) % 4];
        const double mx = (a0[0] + b0[0]) / 2 - (r0[0][0] + r0[2][0]) / 2, mz = (a0[2] + b0[2]) / 2 - (r0[0][2] + r0[2][2]) / 2, ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;
        q({a0, b0, r1[(j + 1) % 4], r1[j]}, Q3{mx / ml, 0, mz / ml}, c);
      }
    };
    band(sq(hw0, K.DOME_Y0 - 1.5), sq(hw0, K.DOME_Y0), stoneLt);  // creditLyonnais.ts:202 drum plinth
    for (double k = 0; k < segD; k++) {  // creditLyonnais.ts:203
      const double t0 = k / segD, t1 = (k + 1) / segD, y0 = K.DOME_Y0 + t0 * K.DOME_H, y1 = K.DOME_Y0 + t1 * K.DOME_H;  // creditLyonnais.ts:204
      const std::array<Q3, 4> r0 = sq(prof(t0), y0), r1 = sq(prof(t1), y1);  // creditLyonnais.ts:205
      for (int j = 0; j < 4; j++) {  // creditLyonnais.ts:206
        const Q3 a0 = r0[j], b0 = r0[(j + 1) % 4], a1 = r1[j], b1 = r1[(j + 1) % 4];  // creditLyonnais.ts:207
        const double mx = (a0[0] + b0[0]) / 2 - (r0[0][0] + r0[2][0]) / 2, mz = (a0[2] + b0[2]) / 2 - (r0[0][2] + r0[2][2]) / 2, ml0 = jsHypot({mx, mz}), ml = ml0 == 0 ? 1 : ml0;  // creditLyonnais.ts:208
        q({a0, b0, b1, a1}, Q3{mx / ml, 0.5, mz / ml}, std::fmod(k, 3) == 2 ? slateLt : slate);  // creditLyonnais.ts:209
      }
    }
    // creditLyonnais.ts:212 lantern + cresting finial, and an oeil-de-boeuf on the dome front
    const double yT = K.DOME_Y0 + K.DOME_H;  // creditLyonnais.ts:213
    band(sq(0.6, yT), sq(0.6, yT + K.LANTERN), iron);  // creditLyonnais.ts:214
    q(sq(0.6, yT + K.LANTERN), Q3{0, 1, 0}, iron);  // creditLyonnais.ts:215
    {  // creditLyonnais.ts:216
      const Q3 o = P3(f, 0, cv - hw0 * 0.97 + 0.3, 0);
      F g = f; g.a = P{o[0], o[2]};
      disc(g, pc, K.DOME_Y0 + 2.3, 0.9, 0, stoneLt, 10);
    }
  };
  if (fi >= 0) pavilion(runF, pavS - s0r);  // creditLyonnais.ts:154

  // creditLyonnais.ts:219 flat roof inside the mansard, then a glazed court roof
  auto fan = [&](const std::vector<P>& pts, double y, const Rgb& c) {  // creditLyonnais.ts:220
    std::vector<int> idx;
    for (int i = 0; i < (int)pts.size(); i++) idx.push_back(i);
    auto cross = [](const P& a, const P& b, const P& c2) -> double { return (b[0] - a[0]) * (c2[1] - a[1]) - (b[1] - a[1]) * (c2[0] - a[0]); };  // creditLyonnais.ts:221
    auto T = [&](const P& a, const P& b, const P& c2) { q({Q3{c2[0], y, c2[1]}, Q3{b[0], y, b[1]}, Q3{a[0], y, a[1]}, Q3{c2[0], y, c2[1]}}, Q3{0, 1, 0}, c); };  // creditLyonnais.ts:222
    int guard = 0;  // creditLyonnais.ts:223
    while (idx.size() > 3 && guard++ < 400) {  // creditLyonnais.ts:224
      bool cut = false;
      for (size_t i = 0; i < idx.size() && !cut; i++) {  // creditLyonnais.ts:226
        const int ia = idx[(i + idx.size() - 1) % idx.size()], ib = idx[i], ic = idx[(i + 1) % idx.size()];
        const P a = pts[ia], b = pts[ib], c2 = pts[ic];  // creditLyonnais.ts:227
        if (cross(a, b, c2) <= 1e-9) continue;  // creditLyonnais.ts:228
        bool some = false;
        for (const int k : idx) if (k != ia && k != ib && k != ic && cross(a, b, pts[k]) >= 0 && cross(b, c2, pts[k]) >= 0 && cross(c2, a, pts[k]) >= 0) { some = true; break; }  // creditLyonnais.ts:229
        if (some) continue;
        T(a, b, c2); idx.erase(idx.begin() + i); cut = true;  // creditLyonnais.ts:230
      }
      if (!cut) break;  // creditLyonnais.ts:232
    }
    if (idx.size() == 3) T(pts[idx[0]], pts[idx[1]], pts[idx[2]]);  // creditLyonnais.ts:234
  };
  fan(inset, ridge, roofFlat);  // creditLyonnais.ts:236
  // creditLyonnais.ts:237 glazed court lantern: a low hipped skylight over the middle
  const double cx = 0, cz = 0, sw = jsMax(3, fit.hx - K.COURT_INSET), sd = jsMax(3, fit.hz - K.COURT_INSET), y0 = ridge + 0.05, y1 = y0 + K.SKY_H;  // creditLyonnais.ts:238
  const std::array<Q3, 4> S = {Q3{cx - sw, y0, cz - sd}, Q3{cx + sw, y0, cz - sd}, Q3{cx + sw, y0, cz + sd}, Q3{cx - sw, y0, cz + sd}};  // creditLyonnais.ts:239
  const std::array<Q3, 2> T2 = {Q3{cx - sw * 0.6, y1, cz}, Q3{cx + sw * 0.6, y1, cz}};  // creditLyonnais.ts:240
  q({S[0], S[1], T2[1], T2[0]}, Q3{0, 0.7, -0.7}, sky);  // creditLyonnais.ts:241
  q({S[2], S[3], T2[0], T2[1]}, Q3{0, 0.7, 0.7}, sky);  // creditLyonnais.ts:242
  tri(S[3], S[0], T2[0], Q3{-0.7, 0.7, 0}, sky);  // creditLyonnais.ts:243
  tri(S[1], S[2], T2[1], Q3{0.7, 0.7, 0}, sky);  // creditLyonnais.ts:244
}
}  // namespace geo
