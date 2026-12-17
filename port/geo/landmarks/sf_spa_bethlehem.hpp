// landmarks/sf/showpieces/bethlehem-steel.ts — b4_industrial_257338315 (bethlehemSteel) (lmSPa). Line by line; `// bethlehem-steel.ts:N` tags.
#pragma once
#include <cmath>
#include <string>
#include <vector>
#include "sf_spa_common.hpp"
#include "parts.hpp"

namespace geo {
namespace spa {
namespace beth_ts {
using common_ts::Fr;
using common_ts::frameOf;
using common_ts::P;
using common_ts::pt;
using common_ts::UV;

constexpr double FIXED_ = 0;
inline double Tstucco() { return surfaceTag("stucco"); }
inline double Tterra() { return surfaceTag("terracotta"); }
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tmetal() { return surfaceTag("metal"); }

// bethlehem-steel.ts:36
inline const Rgb CREAM{0.86, 0.84, 0.78};
inline const Rgb PLINTH{0.78, 0.75, 0.68};
inline const Rgb TRIM{0.9, 0.89, 0.84};
inline const Rgb JOINT{0.62, 0.6, 0.54};
inline const Rgb FLUTE{0.7, 0.68, 0.61};
inline const Rgb RELIEF{0.76, 0.73, 0.66};
inline const Rgb SHADE{0.55, 0.53, 0.49};
inline const Rgb GLASS{0.17, 0.19, 0.22};
inline const Rgb SASH{0.86, 0.85, 0.8};
inline const Rgb DOOR{0.24, 0.22, 0.2};
inline const Rgb ROOF{0.52, 0.52, 0.51};
inline const Rgb STEP{0.74, 0.72, 0.67};

// bethlehem-steel.ts:50
struct Ys { double plinth, floor, belt, order, cap, ent, cornice, roof, parapet; };
inline const Ys Y{1.2, 0.9, 6.0, 6.6, 14.5, 15.1, 16.3, 17.0, 18.2};
struct Ws { double g0, g1, s0, s1, t0, t1; };
inline const Ws W{1.7, 5.0, 7.3, 10.2, 11.3, 14.1};

// bethlehem-steel.ts:78
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
inline void wallSlab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  (slab)(out, f, u0, u1, o0, o1, y0, y1, c, tag);
  out.quad({P(f, u1, o0, y0), P(f, u0, o0, y0), P(f, u0, o0, y1), P(f, u1, o0, y1)}, V3{-f.nx, 0, -f.nz}, UV, c, tag);
}
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
inline void arch(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 6) {
  const double r = w / 2;
  const double spring = y0 + h - r;
  if (spring > y0) (panel)(out, f, u - r, u + r, o, y0, spring, c);
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    out.quad({P(f, u, o, spring), P(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r), P(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), P(f, u, o, spring)},
      V3{f.nx, 0, f.nz}, UV, c, FIXED_);
  }
}

// bethlehem-steel.ts:109
inline void windowAt(MeshBuilder& out, const Fr& f, double u, double w, double y0, double y1, int lights, bool rich) {
  (panel)(out, f, u - w / 2, u + w / 2, 0.04, y0, y1, GLASS);
  for (int k = 1; k < lights; k++) {
    const double m = u - w / 2 + (w * k) / lights;
    (panel)(out, f, m - 0.05, m + 0.05, 0.06, y0, y1, SASH);
  }
  if (rich) {
    const double tr = y1 - (y1 - y0) * 0.32;
    (panel)(out, f, u - w / 2, u + w / 2, 0.06, tr - 0.05, tr + 0.05, SASH);
    (slab)(out, f, u - w / 2 - 0.12, u + w / 2 + 0.12, 0, 0.14, y0 - 0.14, y0, TRIM, Tterra());
  }
}
inline void pilaster(MeshBuilder& out, const Fr& f, double u, double w, double proud, bool fluted) {
  const double h = w / 2;
  (slab)(out, f, u - h - 0.08, u + h + 0.08, 0, proud + 0.08, Y.order, Y.order + 0.45, TRIM, Tterra());
  (slab)(out, f, u - h, u + h, 0, proud, Y.order + 0.45, Y.cap, CREAM, Tstucco());
  (slab)(out, f, u - h - 0.12, u + h + 0.12, 0, proud + 0.14, Y.cap, Y.ent, TRIM, Tterra(), true);
  if (fluted) {
    for (double k : {-1.0, 0.0, 1.0}) {
      const double m = u + k * w * 0.28;
      (panel)(out, f, m - 0.04, m + 0.04, proud + 0.005, Y.order + 0.7, Y.cap - 0.2, FLUTE);
    }
  }
}
inline void relief(MeshBuilder& out, const Fr& f, double u, double w, double y0, double y1) {
  (panel)(out, f, u - w / 2, u + w / 2, 0.05, y0, y1, TRIM);
  (panel)(out, f, u - w / 2 + 0.15, u + w / 2 - 0.15, 0.06, y0 + 0.15, y1 - 0.15, RELIEF);
  (panel)(out, f, u - 0.22, u + 0.22, 0.07, (y0 + y1) / 2 - 0.22, (y0 + y1) / 2 + 0.22, TRIM);
}
inline void channels(MeshBuilder& out, const Fr& f, double u0, double u1) {
  for (double y = Y.plinth + 0.6; y < Y.belt - 0.2; y += 0.6) (panel)(out, f, u0, u1, 0.02, y - 0.04, y + 0.04, JOINT);
}

// bethlehem-steel.ts:151 (module state)
inline double drop = 0;

inline void shell(MeshBuilder& out, const Fr& f, bool rich, double parapetTop = Y.parapet) {
  const double L = f.L;
  (panel)(out, f, 0, L, 0, -drop, Y.roof, CREAM, Tstucco());
  (slab)(out, f, -0.12, L + 0.12, -0.2, 0.12, -drop, Y.plinth, PLINTH, Tgranite());
  if (rich) (channels)(out, f, 0, L);
  (slab)(out, f, -0.25, L + 0.25, -0.3, 0.25, Y.belt, Y.order, TRIM, Tterra());
  (slab)(out, f, -0.2, L + 0.2, -0.3, 0.2, Y.ent, Y.cornice, CREAM, Tstucco());
  (panel)(out, f, -0.2, L + 0.2, 0.21, Y.ent + 0.42, Y.ent + 0.48, JOINT);
  if (rich) (panel)(out, f, -0.2, L + 0.2, 0.21, Y.cornice - 0.25, Y.cornice - 0.05, SHADE);
  (slab)(out, f, -0.85, L + 0.85, -0.3, 0.85, Y.cornice, Y.roof, TRIM, Tterra(), true);
  (wallSlab)(out, f, -0.1, L + 0.1, -0.3, 0.05, Y.roof, parapetTop, CREAM, Tstucco());
  (slab)(out, f, -0.2, L + 0.2, -0.4, 0.15, parapetTop, parapetTop + 0.2, TRIM, Tterra());
}

// bethlehem-steel.ts:173
inline void bays(MeshBuilder& out, const Fr& f, bool rich, bool skip0, bool skip1) {
  const double L = f.L;
  if (L < 2.4) return;
  if (L < 5) {
    const double u = L / 2;
    const double w = jsMin(1.3, L - 1.0);
    (windowAt)(out, f, u, w, W.g0, W.g1, 2, false);
    (windowAt)(out, f, u, w, W.s0, W.s1, 2, false);
    (windowAt)(out, f, u, w, W.t0, W.t1, 2, false);
    return;
  }
  const double pw = rich ? 0.85 : 0.75;
  const double e = pw / 2 + 0.05;
  const double n = jsMax(1, jsRound((L - 2 * e) / 4.3));
  const double step = (L - 2 * e) / n;
  for (int k = 0; k <= n; k++) {
    if ((k == 0 && skip0) || (k == n && skip1)) continue;
    const double u = e + k * step;
    (pilaster)(out, f, u, pw, rich ? 0.3 : 0.2, rich);
    if (rich) (slab)(out, f, u - 0.25, u + 0.25, 0.2, 0.32, Y.ent + 0.6, Y.ent + 1.1, TRIM, Tterra());
  }
  for (int k = 0; k < n; k++) {
    const double u = e + (k + 0.5) * step;
    const double clear = step - pw - 0.5;
    const bool two = clear > 2.6;
    const double ww = two ? jsMin(1.35, (clear - 0.35) / 2) : jsMin(1.6, clear);
    const std::vector<double> at = two ? std::vector<double>{u - ww / 2 - 0.2, u + ww / 2 + 0.2} : std::vector<double>{u};
    for (double wu : at) {
      (windowAt)(out, f, wu, ww, W.g0, W.g1, 2, rich);
      (windowAt)(out, f, wu, ww, W.s0, W.s1, 2, rich);
      (windowAt)(out, f, wu, ww, W.t0, W.t1, 2, rich);
      if (rich) (panel)(out, f, wu - ww / 2 + 0.1, wu + ww / 2 - 0.1, 0.13, 0.2, Y.plinth - 0.35, GLASS);
    }
    if (rich) (relief)(out, f, u, jsMin(clear, 2 * ww + 0.6), W.s1 + 0.2, W.t0 - 0.25);
  }
}

inline void balustrade(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1) {
  (slab)(out, f, u0, u1, o - 0.25, o, y0, y0 + 0.15, TRIM, Tterra());
  (slab)(out, f, u0 - 0.05, u1 + 0.05, o - 0.3, o + 0.03, y1 - 0.15, y1, TRIM, Tterra());
  (panel)(out, f, u0, u1, o - 0.2, y0 + 0.15, y1 - 0.15, SHADE);
  for (double u = u0 + 0.2; u < u1 - 0.1; u += 0.3) (panel)(out, f, u - 0.07, u + 0.07, o - 0.1, y0 + 0.15, y1 - 0.15, TRIM);
}

// bethlehem-steel.ts:218
inline void corner(MeshBuilder& out, const Fr& f, double ground) {
  const double L = f.L;
  const double m = L / 2;
  const double crest = Y.parapet + 1.0;
  (shell)(out, f, true, crest);
  const double pw = 0.85;
  for (double u : {0.5, 0.5 + pw + 0.2, L - 0.5 - pw - 0.2, L - 0.5}) (pilaster)(out, f, u, pw, 0.35, true);
  for (double u : {0.5 + pw / 2 + 0.1, L - 0.5 - pw / 2 - 0.1}) (slab)(out, f, u - 0.6, u + 0.6, 0.2, 0.32, Y.ent + 0.6, Y.ent + 1.1, TRIM, Tterra());
  const double span = jsMax(2.4, L - 2 * (0.5 + pw + 0.2) - 0.9);
  (arch)(out, f, m, 0.05, Y.floor, jsMin(3.4, span), 4.6, TRIM, 8);
  (arch)(out, f, m, 0.07, Y.floor, jsMin(2.4, span - 0.8), 4.1, DOOR, 8);
  (panel)(out, f, m - 1.2, m + 1.2, 0.09, Y.floor + 2.75, Y.floor + 2.9, TRIM);
  (panel)(out, f, m - 0.03, m + 0.03, 0.09, Y.floor, Y.floor + 2.75, TRIM);
  (slab)(out, f, m - 0.3, m + 0.3, 0, 0.2, Y.floor + 4.25, Y.floor + 4.85, TRIM, Tterra());
  for (double s : {-1.0, 1.0}) (slab)(out, f, m + s * 1.95 - 0.2, m + s * 1.95 + 0.2, 0, 0.75, Y.belt - 0.9, Y.belt, TRIM, Tterra(), true);
  (slab)(out, f, m - 2.3, m + 2.3, 0, 0.95, Y.belt, Y.belt + 0.3, TRIM, Tterra(), true);
  (balustrade)(out, f, m - 2.2, m + 2.2, 0.9, Y.belt + 0.3, Y.belt + 1.25);
  const double tw = jsMin(3.6, span);
  (windowAt)(out, f, m, tw, W.s0 + 0.3, W.s1, 3, true);
  (windowAt)(out, f, m, tw, W.t0, W.t1, 3, true);
  (relief)(out, f, m, tw, W.s1 + 0.2, W.t0 - 0.25);
  (panel)(out, f, m - 0.9, m + 0.9, 0.08, W.s1 + 0.45, W.t0 - 0.5, RELIEF);
  (slab)(out, f, m - 1.3, m + 1.3, -0.2, 0.15, crest + 0.2, crest + 0.55, TRIM, Tterra());
  (slab)(out, f, m - 0.6, m + 0.6, -0.15, 0.12, crest + 0.55, crest + 1.2, TRIM, Tterra());
  const P2 c = pt(f, m, -0.05);
  geo::prism(out, c.x, c.z, crest + 1.2, crest + 1.6, 0.3, 6, TRIM, Tterra(), 0.12);
  const double run = 1.9;
  StairOpts so;
  so.anchor = "top"; so.riser = 0.15; so.run = run; so.colour = STEP; so.material = "granite";
  geo::stair(out, pt(f, m - 1.9, 0), pt(f, m + 1.9, 0), ground, Y.floor, so);
  for (double s : {-1.0, 1.0}) (slab)(out, f, m + s * 2.15 - 0.25, m + s * 2.15 + 0.25, 0, run + 0.1, ground, Y.floor + 0.35, PLINTH, Tgranite());
  const P2 fp = pt(f, m, -1.2);
  geo::prism(out, fp.x, fp.z, Y.roof, crest + 9, 0.07, 6, Rgb{0.86, 0.86, 0.84}, Tmetal(), 0.05);
  geo::prism(out, fp.x, fp.z, crest + 9, crest + 9.25, 0.13, 6, Rgb{0.82, 0.66, 0.3}, FIXED_, 0.05);
}

// bethlehem-steel.ts:270
inline int findCorner(const Ring& ring) {
  int best = -1;
  double score = -INFINITY;
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) {
    const Fr f = frameOf(ring[i], ring[(i + 1) % n]);
    if (f.L < 4 || f.L > 14) continue;
    const Fr p = frameOf(ring[(i + n - 1) % n], ring[i]);
    const Fr q = frameOf(ring[(i + 1) % n], ring[(i + 2) % n]);
    if (p.L < 18 || q.L < 18) continue;
    const double dp = p.tx * f.tx + p.tz * f.tz;
    const double dq = q.tx * f.tx + q.tz * f.tz;
    if (dp < 0.5 || dp > 0.9 || dq < 0.5 || dq > 0.9) continue;
    const double s = p.L + q.L;
    if (s > score) { score = s; best = i; }
  }
  return best;
}

// bethlehem-steel.ts:291
inline void bethlehemSteel(MeshBuilder& out, const Fit& fit) {
  const Ring raw = common_ts::rawRing(fit);
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  const Ring ring0 = area >= 0 ? raw : Ring(raw.rbegin(), raw.rend());
  Ring ring = geo::lmt9::simplifyRing(ring0, 0.5);
  int ci = (findCorner)(ring);
  if (ci < 0) {
    const int n = (int)ring.size();
    int li = 0;
    for (int i = 0; i < n; i++) {
      const Fr f = frameOf(ring[i], ring[(i + 1) % n]);
      const Fr g = frameOf(ring[(i + 1) % n], ring[(i + 2) % n]);
      const Fr lf = frameOf(ring[li], ring[(li + 1) % n]);
      const Fr lg = frameOf(ring[(li + 1) % n], ring[(li + 2) % n]);
      if (f.L + g.L > lf.L + lg.L) li = i;
    }
    const P2 v = ring[(li + 1) % n];
    const P2 a = ring[li];
    const P2 b = ring[(li + 2) % n];
    const double cut = 4;
    const double da = jsOr1(jsHypot({a.x - v.x, a.z - v.z}));
    const double db = jsOr1(jsHypot({b.x - v.x, b.z - v.z}));
    const P2 p1{v.x + ((a.x - v.x) / da) * cut, v.z + ((a.z - v.z) / da) * cut};
    const P2 p2{v.x + ((b.x - v.x) / db) * cut, v.z + ((b.z - v.z) / db) * cut};
    const int vi = (li + 1) % n;
    Ring r2;
    for (int j = 0; j < n; j++) { if (j == vi) { r2.push_back(p1); r2.push_back(p2); } else r2.push_back(ring[j]); }
    ring = r2;
    ci = vi;
  }
  const int n = (int)ring.size();
  const int prev = (ci + n - 1) % n;
  const int next = (ci + 1) % n;
  const Fr C = frameOf(ring[ci], ring[next]);
  const P2 at = pt(C, C.L / 2, 2);
  drop = fit.groundAt ? jsMax(0, jsMin(8, fit.groundAt(at.x, at.z))) : 0;
  const double ground = 0;
  const size_t v0 = out.positions.size();

  for (int i = 0; i < n; i++) {
    const Fr f = frameOf(ring[i], ring[(i + 1) % n]);
    if (i == ci) { (corner)(out, f, jsMax(0, jsMin(Y.floor - 0.15, ground))); continue; }
    const bool front = (i == prev || i == next);
    (shell)(out, f, front);
    (bays)(out, f, front, i == next, i == prev);
  }
  geo::capPolygon(out, ring, Y.roof, ROOF, Tmetal());

  // bethlehem-steel.ts:343
  double cx = 0;
  double cz = 0;
  for (const P2& p : ring) { cx += p.x; cz += p.z; }
  cx /= n;
  cz /= n;
  const Fr F = frameOf(ring[next], ring[(next + 1) % n]);
  const double cu = (cx - F.ox) * F.tx + (cz - F.oz) * F.tz;
  const double co = (cx - F.ox) * F.nx + (cz - F.oz) * F.nz;
  (slab)(out, F, cu - 7, cu + 7, co - 3, co + 3, Y.roof, Y.roof + 2.4, CREAM, Tterra());
  (slab)(out, F, cu - 7.15, cu + 7.15, co - 3.15, co + 3.15, Y.roof + 2.4, Y.roof + 2.6, TRIM, Tterra());
  double cornerward = jsSign(-cu);
  if (cornerward == 0 || std::isnan(cornerward)) cornerward = -1;
  (slab)(out, F, cu + cornerward * 9 - 2.2, cu + cornerward * 9 + 2.2, co + 2, co + 6.5, Y.roof, Y.roof + 3.6, CREAM, Tterra());
  (slab)(out, F, cu + cornerward * 9 - 2.3, cu + cornerward * 9 + 2.3, co + 1.9, co + 6.6, Y.roof + 3.6, Y.roof + 3.8, TRIM, Tterra());
  const P2 vp = pt(F, cu + 4, co - 1);
  geo::prism(out, vp.x, vp.z, Y.roof + 2.6, Y.roof + 4.4, 0.18, 6, Rgb{0.6, 0.6, 0.6}, Tmetal(), 0.12);
  if (drop > 0) for (size_t k = v0 + 1; k < out.positions.size(); k += 3) out.positions[k] += drop;
  drop = 0;
}

}  // namespace beth_ts

inline bool hasBethlehem(const std::string& k) { return k == "b4_industrial_257338315"; }
inline bool buildBethlehem(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "b4_industrial_257338315") { beth_ts::bethlehemSteel(out, fit); return true; }
  return false;
}

}  // namespace spa
}  // namespace geo
