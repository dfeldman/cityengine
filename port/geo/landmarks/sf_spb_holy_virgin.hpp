// landmarks/sf/showpieces/holy-virgin.ts — holyVirginCathedral (lmSPb). Line by line; `// holy-virgin.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "column.hpp"
#include "kit.hpp"
#include "parts.hpp"
#include "sf_lmt9_common.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace spb {
namespace holy_virgin_ts {

// holy-virgin.ts:42
constexpr double FIXED_ = 0;
inline double Tstucco() { return surfaceTag("stucco"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline double Tgranite() { return surfaceTag("granite"); }
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// holy-virgin.ts:47
inline const Rgb WALL{0.86, 0.85, 0.82};
inline const Rgb RECESS{0.8, 0.8, 0.77};
inline const Rgb RED{0.7, 0.33, 0.3};
inline const Rgb GOLD{0.86, 0.68, 0.26};
inline const Rgb TEAL{0.5, 0.64, 0.58};
inline const Rgb ROBE{0.78, 0.42, 0.38};
inline const Rgb ROBE2{0.86, 0.72, 0.62};
inline const Rgb SKIN{0.82, 0.66, 0.52};
inline const Rgb GLASS{0.14, 0.15, 0.18};
inline const Rgb BLUE{0.2, 0.28, 0.4};
inline const Rgb DOOR{0.5, 0.34, 0.2};
inline const Rgb TYMPANUM{0.66, 0.52, 0.32};
inline const Rgb PANEL{0.2, 0.3, 0.26};
inline const Rgb ROOF{0.3, 0.34, 0.33};
inline const Rgb STEP{0.6, 0.55, 0.52};

// holy-virgin.ts:64
struct Ys { double floor, base, eave, arch, block, d0, d1, d2, d3, d4, c0, c1, c2; };
inline const Ys Y{0.9, 0.6, 13.6, 17.3, 16.4, 17.0, 19.0, 19.5, 22.0, 22.7, 14.3, 17.6, 18.1};

// holy-virgin.ts:79
struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline Fr frameOf(const P2& a, const P2& b) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {a.x, a.z, tx, tz, tz, -tx, L};
}
inline V3 P(const Fr& f, double u, double o, double y) { return {f.ox + f.tx * u + f.nx * o, y, f.oz + f.tz * u + f.nz * o}; }
inline P2 pt(const Fr& f, double u, double o) { return {f.ox + f.tx * u + f.nx * o, f.oz + f.tz * u + f.nz * o}; }
struct UO { double u, o; };
inline UO inFr(const Fr& f, const P2& p) { return {(p.x - f.ox) * f.tx + (p.z - f.oz) * f.tz, (p.x - f.ox) * f.nx + (p.z - f.oz) * f.nz}; }
inline V3 dir(const Fr& f, double du, double dy, double dn) { return {f.tx * du + f.nx * dn, dy, f.tz * du + f.nz * dn}; }
inline Fr flip(const Fr& f, double u0, double u1, double o) { return frameOf(pt(f, u1, o), pt(f, u0, o)); }

// holy-virgin.ts:95
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, dir(f, 0, 0, 1), UV, c, tag);
  out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, dir(f, 0, 0, -1), UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, dir(f, -1, 0, 0), UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, dir(f, 1, 0, 0), UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
// holy-virgin.ts:105
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  if (u1 - u0 < 0.01 || y1 - y0 < 0.01) return;
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, dir(f, 0, 0, 1), UV, c, tag);
}
// holy-virgin.ts:111
inline void arch(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 6, double tag = FIXED_) {
  const double r = w / 2;
  const double spring = y0 + h - r;
  if (spring > y0) panel(out, f, u - r, u + r, o, y0, spring, c, tag);
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    out.quad({P(f, u, o, spring), P(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r), P(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), P(f, u, o, spring)},
             dir(f, 0, 0, 1), UV, c, tag);
  }
}
// holy-virgin.ts:124
inline void archRing(MeshBuilder& out, const Fr& f, double u, double spring, double r0, double r1, double o, const Rgb& c, int seg = 8, double tag = FIXED_) {
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI;
    const double a1 = ((double)(i + 1) / seg) * M_PI;
    auto at = [&](double r, double a) { return P(f, u + jsCos(a) * r, o, spring + jsSin(a) * r); };
    out.quad({at(r0, a0), at(r1, a0), at(r1, a1), at(r0, a1)}, dir(f, 0, 0, 1), UV, c, tag);
  }
}
// holy-virgin.ts:134
inline void disc(MeshBuilder& out, const Fr& f, double u, double y, double r, double o, const Rgb& c, int seg = 8) {
  for (int i = 0; i < seg; i += 2) {
    auto at = [&](int k) { const double a = ((double)k / seg) * M_PI * 2; return P(f, u + jsCos(a) * r, o, y + jsSin(a) * r); };
    out.quad({at(i), at(i + 1), at(i + 2), P(f, u, o, y)}, dir(f, 0, 0, 1), UV, c, FIXED_);
  }
}
// holy-virgin.ts:145
inline void kokoshnik(MeshBuilder& out, const Fr& f, double u, double spring, double r, double d, int seg = 6) {
  arch(out, f, u, 0, spring, 2 * r, r, WALL, seg, Tstucco());
  arch(out, flip(f, u - r, u + r, -d), r, 0, spring, 2 * r, r, WALL, seg, Tstucco());
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI;
    const double a1 = ((double)(i + 1) / seg) * M_PI;
    const double am = (a0 + a1) / 2;
    auto at = [&](double a, double o) { return P(f, u + jsCos(a) * r, o, spring + jsSin(a) * r); };
    out.quad({at(a0, 0), at(a0, -d), at(a1, -d), at(a1, 0)}, dir(f, jsCos(am), jsSin(am), 0), UV, WALL, Tstucco());
  }
  archRing(out, f, u, spring, r - 0.2, r - 0.07, 0.03, RED, seg);
}
// holy-virgin.ts:160
inline void cross(MeshBuilder& out, const V3& base, double h, const P2& t) {
  const double x = base[0], y = base[1], z = base[2];
  auto at = [&](double s, double dy) -> V3 { return {x + t.x * s, y + dy, z + t.z * s}; };
  const double k = h * 0.045;
  geo::beam(out, at(0, 0), at(0, h), k, GOLD);
  geo::beam(out, at(-h * 0.17, h * 0.86), at(h * 0.17, h * 0.86), k * 0.8, GOLD);
  geo::beam(out, at(-h * 0.3, h * 0.68), at(h * 0.3, h * 0.68), k * 0.9, GOLD);
  geo::beam(out, at(-h * 0.2, h * 0.34), at(h * 0.2, h * 0.22), k * 0.8, GOLD);
}
// holy-virgin.ts:172
inline double onion(MeshBuilder& out, const P2& c, double y0, double R, double H, int sides) {
  const double raw[11][2] = {{R * 0.98, 0}, {R * 1.1, 0.1}, {R * 1.17, 0.22}, {R * 1.17, 0.33}, {R * 1.08, 0.45}, {R * 0.88, 0.57},
                             {R * 0.62, 0.69}, {R * 0.38, 0.79}, {R * 0.2, 0.88}, {R * 0.09, 0.95}, {R * 0.05, 1}};
  LatheProfile prof;
  for (const auto& q : raw) prof.push_back({q[0], y0 + q[1] * H});
  column_ts::lathe(out, c.x, c.z, prof, sides, GOLD, Tmetal());
  prism(out, c.x, c.z, y0 + H, y0 + H + 0.12 * R, R * 0.09, 6, GOLD, Tmetal(), R * 0.04);
  return y0 + H + 0.12 * R;
}
// holy-virgin.ts:187
inline void drum(MeshBuilder& out, const P2& c, double y0, double y1, double r, int sides, double w, double sill, double h, int every = 1) {
  prism(out, c.x, c.z, y0, y1, r, sides, WALL, Tstucco(), r, false);
  for (int i = 0; i < sides; i += every) {
    const double a1 = ((double)i / sides) * M_PI * 2;
    const double a0 = ((double)(i + 1) / sides) * M_PI * 2;
    P2 A{c.x + jsSin(a0) * r, c.z + jsCos(a0) * r};
    P2 B{c.x + jsSin(a1) * r, c.z + jsCos(a1) * r};
    Fr f = frameOf(A, B);
    const P2 m = pt(f, f.L / 2, 0);
    if ((m.x - c.x) * f.nx + (m.z - c.z) * f.nz < 0) { std::swap(A, B); f = frameOf(A, B); }
    arch(out, f, f.L / 2, 0.03, sill, w, h, GLASS, 4);
  }
}

// holy-virgin.ts:204
inline void bays(MeshBuilder& out, const Fr& f, const std::vector<double>& us, double w, double G, bool saints) {
  const double r = w / 2;
  for (double u : us) {
    panel(out, f, u - r + 0.16, u + r - 0.16, 0.02, G + Y.base, G + Y.eave, RECESS, Tstucco());
    panel(out, f, u - r + 0.16, u - r + 0.24, 0.035, G + Y.base, G + Y.eave, RED);
    panel(out, f, u + r - 0.24, u + r - 0.16, 0.035, G + Y.base, G + Y.eave, RED);
    if (saints) {
      panel(out, f, u - r + 0.26, u + r - 0.26, 0.04, G + 7.2, G + 8.0, RED);
      arch(out, f, u, 0.04, G + 8.0, w - 0.52, Y.eave + r - 0.35 - 8.0, TEAL, 6);
      const double rw = std::min(0.5, r - 0.4);
      panel(out, f, u - rw, u + rw, 0.05, G + 8.15, G + 11.4, ROBE);
      panel(out, f, u - rw * 0.45, u + rw * 0.45, 0.055, G + 8.8, G + 11.2, ROBE2);
      panel(out, f, u - rw * 0.75, u + rw * 0.75, 0.05, G + 11.4, G + 11.7, ROBE);
      (disc)(out, f, u, G + 12.15, 0.42, 0.05, GOLD, 8);
      (disc)(out, f, u, G + 12.05, 0.22, 0.056, SKIN, 6);
    } else {
      arch(out, f, u, 0.04, G + Y.eave - 3.2, w - 0.6, 3.2 + r - 0.4, RECESS, 4, Tstucco());
    }
    kokoshnik(out, f, u, G + Y.eave, r, 0.45);
  }
  std::vector<double> ps;
  for (double x : us) ps.push_back(x - r);
  ps.push_back(us[us.size() - 1] + r);
  for (double u : ps) slab(out, f, u - 0.16, u + 0.16, 0, 0.16, G + Y.base, G + Y.eave, WALL, Tstucco());
}

// holy-virgin.ts:231
inline void wall(MeshBuilder& out, const Fr& f, double G, double top, double u0 = 0, double u1 = NAN) {
  if (std::isnan(u1)) u1 = f.L;
  panel(out, f, u0, u1, 0, 0, top, WALL, Tstucco());
  slab(out, f, u0 - 0.04, u1 + 0.04, 0, 0.12, 0, G + Y.base, RED, Tstucco());
}

// holy-virgin.ts:237
struct Spaced { std::vector<double> us; double w; };
inline Spaced spaced(double u0, double u1, double w) {
  const double n = std::max(1.0, jsRound((u1 - u0) / w));
  const double bw = (u1 - u0) / n;
  std::vector<double> us;
  for (int i = 0; i < n; i++) us.push_back(u0 + (i + 0.5) * bw);
  return {us, bw};
}

// holy-virgin.ts:249
inline std::vector<P2> mergeCollinear(const std::vector<P2>& ring, double tol = 0.05) {
  std::vector<P2> r = ring;
  for (bool changed = true; changed && r.size() > 3;) {
    changed = false;
    const int n = (int)r.size();
    for (int i = 0; i < n; i++) {
      const P2 a = r[(i - 1 + n) % n];
      const P2 b = r[i];
      const P2 c = r[(i + 1) % n];
      const double t = jsAtan2(c.z - b.z, c.x - b.x) - jsAtan2(b.z - a.z, b.x - a.x);
      if (std::abs(jsAtan2(jsSin(t), jsCos(t))) < tol) { r.erase(r.begin() + i); changed = true; break; }
    }
  }
  return r;
}

// holy-virgin.ts:264
inline double area2(const std::vector<P2>& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); s += r[i].x * r[j].z - r[j].x * r[i].z; }
  return s;
}

struct Edge { int i; Fr f; };

// holy-virgin.ts:270
inline void holyVirgin(MeshBuilder& out, const Fit& fit) {
  const std::vector<P2> raw = fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : std::vector<P2>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  std::vector<P2> ring0 = raw;
  if (!((area2)(raw) >= 0)) std::reverse(ring0.begin(), ring0.end());
  const std::vector<P2> ring = (mergeCollinear)(lmt9::simplifyRing(ring0, 0.4));
  const double G = fit.grade.value_or(0);
  std::vector<Edge> edges;
  for (size_t i = 0; i < ring.size(); i++) edges.push_back({(int)i, frameOf(ring[i], ring[(i + 1) % ring.size()])});

  // holy-virgin.ts:279
  auto midZ = [](const Fr& f) { return f.oz + f.tz * f.L / 2; };
  std::vector<Edge> fronts;
  for (const Edge& e : edges) if (e.f.nz < -0.92 && e.f.L > 1.5) fronts.push_back(e);
  std::vector<Edge> cand;
  for (const Edge& e : fronts) if (e.f.L >= 3.5 && e.f.L <= 9) cand.push_back(e);
  std::stable_sort(cand.begin(), cand.end(), [&](const Edge& a, const Edge& b) { return midZ(a.f) - midZ(b.f) < 0; });
  Edge portalE = edges[0];
  if (!cand.empty()) portalE = cand[0];
  else if (!fronts.empty()) {
    std::vector<Edge> fs = fronts;
    std::stable_sort(fs.begin(), fs.end(), [](const Edge& a, const Edge& b) { return b.f.L - a.f.L < 0; });
    portalE = fs[0];
  }
  const Fr Fp = portalE.f;
  const double uc = Fp.L / 2;
  double depth = 0;
  double uL = INFINITY;
  double uR = -INFINITY;
  for (const P2& p : ring) {
    const UO q = inFr(Fp, p);
    depth = jsMax(depth, -q.o);
    uL = jsMin(uL, q.u);
    uR = jsMax(uR, q.u);
  }
  (void)uL;
  (void)uR;
  std::vector<int> flanks;
  for (const Edge& e : fronts) if (e.i != portalE.i && e.f.L > 2.5) flanks.push_back(e.i);
  double o0 = 0;
  if (!flanks.empty()) {
    o0 = -INFINITY;
    for (int i : flanks) o0 = jsMax(o0, inFr(Fp, P2{edges[i].f.ox, edges[i].f.oz}).o);
  }
  const double oc = o0 - (depth + o0) * 0.48;
  const P2 centre = pt(Fp, uc, oc);
  auto back = [&](const P2& p) { return o0 - inFr(Fp, p).o; };

  // holy-virgin.ts:303
  for (const Edge& e : edges) {
    const Fr& f = e.f;
    if (e.i == portalE.i) continue;
    if (std::find(flanks.begin(), flanks.end(), e.i) != flanks.end()) {
      const bool outerAtStart = inFr(Fp, P2{f.ox, f.oz}).u < uc;
      const double pier = 0.9;
      const double b0 = outerAtStart ? pier : 0, b1 = outerAtStart ? f.L : f.L - pier;
      const Spaced s = (spaced)(b0, b1, (b1 - b0) / 3);
      wall(out, f, G, G + Y.eave);
      const double pu = outerAtStart ? 0 : f.L - pier;
      slab(out, f, pu, pu + pier, 0, 0.12, G + Y.base, G + Y.eave + 0.3, WALL, Tstucco());
      slab(out, f, pu - 0.05, pu + pier + 0.05, -0.4, 0.2, G + Y.eave + 0.3, G + Y.eave + 0.75, RED, Tstucco());
      bays(out, f, s.us, s.w, G, true);
      continue;
    }
    const bool along = std::abs(f.tz * Fp.nz + f.tx * Fp.nx) > 0.92;
    if (along && f.L > 8) {
      const double ba = back(pt(f, 0, 0));
      const double bb = back(pt(f, f.L, 0));
      auto uAt = [&](double d) { return (d - ba) / (bb - ba) * f.L; };
      wall(out, f, G, G + Y.eave);
      std::array<double, 2> plain{uAt(0.5), uAt(6.0)};
      if (plain[1] - plain[0] < 0) std::swap(plain[0], plain[1]);
      panel(out, f, std::max(0.0, plain[0]), std::min(f.L, plain[1]), 0.03, G + Y.eave - 0.7, G + Y.eave, RED);
      slab(out, f, std::max(0.0, plain[0]), std::min(f.L, plain[1]), -0.3, 0.1, G + Y.eave, G + Y.eave + 0.5, WALL, Tstucco());
      panel(out, f, std::max(0.0, plain[0]), std::min(f.L, plain[1]), 0.105, G + Y.eave + 0.3, G + Y.eave + 0.5, RED);
      const double gd = depth + o0 - 5.6;
      const double gu = uAt(gd);
      const double gw = 5.0;
      const double r = gw / 2;
      archRing(out, f, gu, G + Y.eave + 0.3, r - 0.35, r - 0.12, 0.05, RED, 10);
      panel(out, f, gu - r + 0.12, gu - r + 0.35, 0.05, G + Y.base, G + Y.eave + 0.3, RED);
      panel(out, f, gu + r - 0.35, gu + r - 0.12, 0.05, G + Y.base, G + Y.eave + 0.3, RED);
      arch(out, f, gu, 0.04, G + 3.6, 2.0, 10.4, WALL, 8);
      arch(out, f, gu, 0.06, G + 3.8, 1.6, 10.0, BLUE, 8);
      panel(out, f, gu - 0.04, gu + 0.04, 0.07, G + 3.8, G + 13.0, WALL);
      kokoshnik(out, f, gu, G + Y.eave + 0.3, r, 0.5, 10);
      panel(out, f, gu - r, gu + r, 0, G + Y.eave, G + Y.eave + 0.3, WALL, Tstucco());
      panel(out, flip(f, gu - r, gu + r, -0.5), 0, gw, 0, G + Y.eave, G + Y.eave + 0.3, WALL, Tstucco());
      const std::array<double, 2> ranges[2] = {
          plain[1] < gu ? std::array<double, 2>{plain[1], gu - r} : std::array<double, 2>{0, gu - r},
          plain[1] < gu ? std::array<double, 2>{gu + r, f.L} : std::array<double, 2>{gu + r, plain[0]}};
      for (const auto& ab : ranges) {
        const double s0 = std::max(0.0, ab[0]) + 0.2;
        const double s1 = std::min(f.L, ab[1]) - 0.2;
        if (s1 - s0 > 1.2) { const Spaced s = (spaced)(s0, s1, 1.7); bays(out, f, s.us, s.w, G, false); }
      }
      continue;
    }
    const bool isRear = f.nx * Fp.nx + f.nz * Fp.nz < -0.92;
    if (isRear && f.L > 4) {
      wall(out, f, G, G + Y.eave);
      const Spaced s = (spaced)(0.4, f.L - 0.4, 1.9);
      bays(out, f, s.us, s.w, G, false);
      continue;
    }
    const bool nearPortal = std::min(std::abs(inFr(Fp, pt(f, 0, 0)).o), std::abs(inFr(Fp, pt(f, f.L, 0)).o)) < 0.3
      && std::abs(inFr(Fp, pt(f, f.L / 2, 0)).u - uc) < uc + 0.5;
    wall(out, f, G, nearPortal ? G + Y.arch - uc : G + Y.eave);
  }

  // holy-virgin.ts:367
  {
    const Fr& f = Fp;
    const double r = uc;
    const double sp = G + Y.arch - r;
    panel(out, f, 0, f.L, 0, 0, sp, WALL, Tstucco());
    slab(out, f, -0.04, f.L + 0.04, 0, 0.12, 0, G + Y.base, RED, Tstucco());
    kokoshnik(out, f, uc, sp, r, 1.2, 12);
    panel(out, flip(f, 0, f.L, -1.2), 0, f.L, 0, G + Y.eave, sp, WALL, Tstucco());
    archRing(out, f, uc, sp, r - 0.62, r - 0.32, 0.05, RED, 12);
    panel(out, f, 0.32, 0.62, 0.05, G + Y.base, sp, RED);
    panel(out, f, f.L - 0.62, f.L - 0.32, 0.05, G + Y.base, sp, RED);
    const double cy = G + 10.2;
    panel(out, f, uc - 0.95, uc + 0.95, 0.04, cy - 0.2, cy + 4.1, PANEL);
    auto g = [&](double u0, double u1, double y0, double y1) { panel(out, f, uc + u0, uc + u1, 0.07, cy + y0, cy + y1, GOLD); };
    g(-0.17, 0.17, 0, 3.9);
    g(-0.4, 0.4, 3.35, 3.55);
    g(-0.8, 0.8, 2.6, 2.85);
    out.quad({P(f, uc - 0.55, 0.07, cy + 1.02), P(f, uc + 0.55, 0.07, cy + 0.62), P(f, uc + 0.55, 0.07, cy + 0.82), P(f, uc - 0.55, 0.07, cy + 1.22)},
             dir(f, 0, 0, 1), UV, GOLD, FIXED_);
    const double fl = G + Y.floor;
    arch(out, f, uc, 0.06, fl, 4.0, 8.1, RED, 10);
    arch(out, f, uc, 0.08, fl + 4.7, 3.3, 2.95, TYMPANUM, 10);
    panel(out, f, uc - 1.65, uc + 1.65, 0.085, fl + 4.35, fl + 4.65, GOLD);
    panel(out, f, uc - 1.4, uc + 1.4, 0.08, fl, fl + 4.35, DOOR);
    panel(out, f, uc - 0.03, uc + 0.03, 0.09, fl, fl + 4.35, Rgb{0.32, 0.22, 0.13});
    out.quad({P(f, uc - 0.5, 0.065, fl + 7.85), P(f, uc + 0.5, 0.065, fl + 7.85), P(f, uc, 0.065, fl + 8.6), P(f, uc, 0.065, fl + 8.6)}, dir(f, 0, 0, 1), UV, RED, FIXED_);
    StairOpts so;
    so.anchor = "top";
    so.riser = 0.15;
    so.colour = STEP;
    so.material = "granite";
    geo::stair(out, pt(f, -0.9, 0), pt(f, f.L + 0.9, 0), G, G + Y.floor, so);
    out.quad({P(f, -0.9, 0.01, fl), P(f, f.L + 0.9, 0.01, fl), P(f, f.L + 0.9, -0.01, fl), P(f, -0.9, -0.01, fl)}, V3{0, 1, 0}, UV, STEP, Tgranite());
  }

  // holy-virgin.ts:404
  capPolygon(out, ring, G + Y.eave, ROOF, Tmetal());
  const double hb = 3.8;
  {
    const Fr fb = frameOf(pt(Fp, uc - hb, oc + hb), pt(Fp, uc + hb, oc + hb));
    slab(out, fb, 0, 2 * hb, -2 * hb, 0, G + Y.eave, G + Y.block - 0.6, WALL, Tstucco());
    slab(out, fb, -0.05, 2 * hb + 0.05, -2 * hb - 0.05, 0.05, G + Y.block - 0.6, G + Y.block, RED, Tstucco());
  }

  // holy-virgin.ts:413
  prism(out, centre.x, centre.z, G + Y.block, G + Y.d0, hb - 0.2, 8, RED, Tstucco());
  (drum)(out, centre, G + Y.d0, G + Y.d1, 3.3, 16, 0.55, G + Y.d0 + 0.45, 1.25, 2);
  prism(out, centre.x, centre.z, G + Y.d1, G + Y.d2, 3.42, 16, RED, Tstucco());
  (drum)(out, centre, G + Y.d2, G + Y.d3, 2.85, 16, 0.62, G + Y.d2 + 0.4, 1.75, 1);
  prism(out, centre.x, centre.z, G + Y.d3, G + Y.d3 + 0.45, 3.02, 16, RED, Tstucco());
  prism(out, centre.x, centre.z, G + Y.d3 + 0.45, G + Y.d4, 2.95, 16, WALL, Tstucco());
  const P2 t{Fp.tx, Fp.tz};
  const double tip = (onion)(out, centre, G + Y.d4, 2.9, 5.5, 18);
  (cross)(out, V3{centre.x, tip, centre.z}, 3.2, t);

  // holy-virgin.ts:424
  const double sus[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
  for (const auto& q : sus) {
    const double su = q[0], so = q[1];
    const P2 c = pt(Fp, uc + su * 5.0, oc + so * 5.0);
    prism(out, c.x, c.z, G + Y.eave, G + Y.c0, 1.32, 10, RED, Tstucco());
    (drum)(out, c, G + Y.c0, G + Y.c1, 1.12, 10, 0.4, G + Y.c0 + 0.6, 1.9, 2);
    prism(out, c.x, c.z, G + Y.c1, G + Y.c2, 1.24, 10, RED, Tstucco());
    const double ct = (onion)(out, c, G + Y.c2, 1.18, 2.7, 12);
    (cross)(out, V3{c.x, ct, c.z}, 1.9, t);
  }
}

}  // namespace holy_virgin_ts
}  // namespace spb
}  // namespace geo
