// landmarks/sf/showpieces/one-oh-one-california.ts — oneOhOneCalifornia (lmSPa). Line by line; `// one-oh-one-california.ts:N` tags.
// out.grounds is real (MeshBuilder::grounds).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "sf_spa_common.hpp"

namespace geo {
namespace spa {
namespace c101_ts {
using common_ts::UV;

inline double Tgranite() { return surfaceTag("granite"); }
inline double Tglass() { return surfaceTag("glass"); }
inline double Tconcrete() { return surfaceTag("concrete"); }

// one-oh-one-california.ts:39
inline const Rgb RIB{0.76, 0.68, 0.65};
inline const Rgb GLASS{0.2, 0.26, 0.32};
inline const Rgb PIER{0.78, 0.7, 0.67};
inline const Rgb SOFFIT{0.7, 0.64, 0.6};
inline const Rgb CORE{0.66, 0.6, 0.57};
inline const Rgb LOBBY{0.38, 0.45, 0.5};
inline const Rgb FRAME{0.9, 0.9, 0.88};
inline const Rgb ANNEX{0.8, 0.73, 0.67};
inline const Rgb HOLE{0.13, 0.14, 0.16};
inline const Rgb ROOF{0.5, 0.49, 0.48};
inline const Rgb PAVE{0.7, 0.67, 0.63};

// one-oh-one-california.ts:63
inline const std::vector<std::array<double, 2>> OUTLINE{
  {-69.6, 44.1}, {-60.4, -16.8}, {-56.7, -38.3}, {-27.3, -34.0}, {-29.6, -19.1}, {-26.2, -22.0}, {-22.3, -24.7},
  {-17.6, -26.1}, {-12.6, -27.0}, {-7.0, -26.9}, {-2.8, -26.1}, {1.4, -25.4}, {1.9, -29.0}, {24.6, -25.2},
  {14.3, -17.5}, {17.8, -12.6}, {19.8, -6.5}, {20.8, 0.2}, {20.2, 6.2}, {17.9, 10.3}, {14.6, 16.7}, {10.4, 20.9},
  {3.9, 25.4}, {-2.2, 27.7}, {-8.7, 28.7}, {-14.8, 27.9}, {-25.6, 12.6}, {-29.7, 15.6},
};
inline const P2 C0{-8.12, 0.32};
constexpr double R_NOSE = 29.2;
constexpr double R_ROOT = 28.3;
constexpr int TEETH = 80;
inline const P2 N1{-29.7, 15.6};
inline const P2 N2{-25.6, 12.6};
inline const P2 N3{-14.8, 27.9};
inline const std::vector<std::array<double, 2>> ANNEX_W{
  {-69.6, 44.1}, {-60.4, -16.8}, {-56.7, -38.3}, {-27.3, -34.0}, {-29.6, -19.1}, {-33.0, -13.1}, {-35.8, -6.1},
  {-36.6, 0.5}, {-35.3, 6.7}, {-33.4, 12.7}, {-29.7, 15.6},
};
inline const std::vector<std::array<double, 2>> ANNEX_S{{1.9, -29.0}, {24.6, -25.2}, {14.3, -17.5}, {10.2, -20.5}, {5.7, -23.0}, {1.4, -25.4}};

struct Ys { double sink, soffit, lobbyGlass, annex; };
inline const Ys Y{-2, 28, 9, 16.5};

inline Ring toRing(const std::vector<std::array<double, 2>>& v) { Ring r; for (const auto& p : v) r.push_back({p[0], p[1]}); return r; }

// one-oh-one-california.ts:93
inline double area(const Ring& r) { double a = 0; for (size_t i = 0; i < r.size(); i++) { const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; } return a / 2; }
inline Ring ccw(const Ring& r) { return (area)(r) >= 0 ? r : Ring(r.rbegin(), r.rend()); }

// one-oh-one-california.ts:96
inline Ring hull(const Ring& pts) {
  Ring p = pts;
  std::stable_sort(p.begin(), p.end(), [](const P2& a, const P2& b) { const double d = a.x - b.x; if (d != 0) return d < 0; return a.z - b.z < 0; });
  auto cross = [](const P2& o, const P2& a, const P2& b) { return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x); };
  Ring lo, hi;
  for (const P2& q : p) { while (lo.size() >= 2 && cross(lo[lo.size() - 2], lo[lo.size() - 1], q) <= 0) lo.pop_back(); lo.push_back(q); }
  for (int i = (int)p.size() - 1; i >= 0; i--) { const P2 q = p[i]; while (hi.size() >= 2 && cross(hi[hi.size() - 2], hi[hi.size() - 1], q) <= 0) hi.pop_back(); hi.push_back(q); }
  Ring r(lo.begin(), lo.end() - (lo.empty() ? 0 : 1));
  r.insert(r.end(), hi.begin(), hi.end() - (hi.empty() ? 0 : 1));
  return r;
}

// one-oh-one-california.ts:106
inline P2 centroid(const Ring& r) {
  double a = 0, x = 0, z = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()];
    const double k = p.x * q.z - q.x * p.z;
    a += k; x += (p.x + q.x) * k; z += (p.z + q.z) * k;
  }
  return {x / (3 * a), z / (3 * a)};
}

// one-oh-one-california.ts:117
inline double toBoundary(const P2& p, const Ring& r) {
  double best = INFINITY;
  for (size_t i = 0; i < r.size(); i++) {
    const P2& a = r[i]; const P2& b = r[(i + 1) % r.size()];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double t = jsMax(0, jsMin(1, ((p.x - a.x) * dx + (p.z - a.z) * dz) / jsOr1(dx * dx + dz * dz)));
    best = jsMin(best, jsHypot({p.x - a.x - dx * t, p.z - a.z - dz * t}));
  }
  return best;
}

// one-oh-one-california.ts:128
struct Placement {
  bool ring = false;
  P2 gs{0, 0}, gd{0, 0};
  double c = 1, s = 0;
  P2 at(const P2& p) const {
    if (!ring) return {p.x - gs.x, p.z - gs.z};
    const double dx = p.x - gs.x, dz = p.z - gs.z;
    return {gd.x + dx * c - dz * s, gd.z + dx * s + dz * c};
  }
  std::array<double, 2> dir(double x, double z) const {
    if (!ring) return {x, z};
    return {x * c - z * s, x * s + z * c};
  }
};
inline Placement placement(const Fit& fit) {
  const Ring src = (hull)(toRing(OUTLINE));
  const P2 gs = (centroid)(src);
  Placement M;
  M.gs = gs;
  if (!(fit.ring && fit.ring->size() >= 3)) return M;
  const Ring dst = (ccw)((hull)(*fit.ring));
  const P2 gd = (centroid)(dst);
  auto err = [&](double th) {
    const double c = jsCos(th), s = jsSin(th);
    double e = 0;
    for (const P2& p : src) {
      const double dx = p.x - gs.x, dz = p.z - gs.z;
      e += (toBoundary)(P2{gd.x + dx * c - dz * s, gd.z + dx * s + dz * c}, dst);
    }
    return e;
  };
  double best = 0, be = INFINITY;
  for (int k = 0; k < 360; k += 2) { const double th = (k * M_PI) / 180; const double e = err(th); if (e < be) { be = e; best = th; } }
  for (double step = 1; step > 0.02; step /= 2) {
    for (double d : {-step, step}) { const double th = best + (d * M_PI) / 180; const double e = err(th); if (e < be) { be = e; best = th; } }
  }
  M.ring = true;
  M.gd = gd;
  M.c = jsCos(best);
  M.s = jsSin(best);
  return M;
}

struct PY { P2 p; double y; };

// one-oh-one-california.ts:160
inline void oneOhOneCalifornia(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height >= 100 ? fit.height : 183;
  const Placement M = (placement)(fit);
  auto V = [&](const P2& p, double y) -> V3 { const P2 q = M.at(p); return {q.x, y, q.z}; };
  auto N = [&](double x, double y, double z) -> V3 { const auto ab = M.dir(x, z); return {ab[0], y, ab[1]}; };
  auto wall = [&](const P2& a, const P2& b, double y0, double y1, const Rgb& c, double tag, const std::array<V2, 4>& uv = UV, bool flip = false) {
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.02) return;
    const double s = flip ? -1 : 1;
    out.quad({V(a, y0), V(b, y0), V(b, y1), V(a, y1)}, N(s * (b.z - a.z) / L, 0, -s * (b.x - a.x) / L), uv, c, tag);
  };
  auto polar = [&](double r, double ang) -> P2 { return {C0.x + r * jsSin(ang), C0.z + r * jsCos(ang)}; };
  auto bearingOf = [&](const P2& p) { return jsAtan2(p.x - C0.x, p.z - C0.z); };

  // one-oh-one-california.ts:174
  const double tooth = (2 * M_PI) / TEETH;
  auto drum = [&](double inset) {
    Ring r;
    for (int k = 0; k < TEETH; k++) {
      const double a = k * tooth;
      r.push_back(polar(R_NOSE - inset, a - 0.2 / R_NOSE));
      r.push_back(polar(R_NOSE - inset, a + 0.2 / R_NOSE));
      r.push_back(polar(R_ROOT - inset, a + tooth * 0.14));
    }
    return r;
  };
  auto drumBand = [&](const Ring& ring, double y0, double y1) {
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
      if (i % 3 != 2) wall(a, b, y0, y1, RIB, Tgranite(), UV, true);
      else {
        const double k = ((double)i - 2) / 3;
        wall(a, b, y0, y1, GLASS, Tglass(), {{{k, y0 / 3.8}, {k + 1, y0 / 3.8}, {k + 1, y1 / 3.8}, {k, y1 / 3.8}}}, true);
      }
    }
  };
  auto annulus = [&](const Ring& outer, const Ring* inner, double y, const Rgb& c, bool down) {
    for (size_t i = 0; i < outer.size(); i++) {
      const size_t j = (i + 1) % outer.size();
      const P2 a = outer[i], b = outer[j];
      if (inner) out.quad({V(a, y), V(b, y), V((*inner)[j], y), V((*inner)[i], y)}, V3{0, down ? -1.0 : 1.0, 0}, UV, c, Tgranite());
      else out.quad({V(a, y), V(b, y), V(C0, y), V(C0, y)}, V3{0, down ? -1.0 : 1.0, 0}, UV, c, down ? Tgranite() : Tconcrete());
    }
  };
  const double tiers[4][2] = {{Y.soffit, 0}, {H - 34, 0.8}, {H - 22, 1.7}, {H - 11, 2.7}};
  Ring prev;
  bool hasPrev = false;
  for (int t = 0; t < 4; t++) {
    const double y0 = tiers[t][0], inset = tiers[t][1];
    const double y1 = t + 1 < 4 ? tiers[t + 1][0] : H;
    const Ring ring = drum(inset);
    if (hasPrev) annulus(prev, &ring, y0, ROOF, false);
    drumBand(ring, y0, y1);
    prev = ring;
    hasPrev = true;
  }
  annulus(prev, nullptr, H, ROOF, false);
  const Ring base = drum(0);
  annulus(base, nullptr, Y.soffit, SOFFIT, true);
  {
    Ring pave;
    for (int k = 0; k < 48; k++) pave.push_back(M.at(polar(R_NOSE + 0.5, (k * 2 * M_PI) / 48)));
    out.grounds.push_back((ccw)(pave));
  }
  for (size_t i = 0; i < base.size(); i += 3) wall(base[i], base[(i + 3) % base.size()], Y.soffit - 1.2, Y.soffit, PIER, Tgranite(), UV, true);

  // one-oh-one-california.ts:226
  const double R_ENC = R_NOSE - 5.5;
  const double aA = bearingOf(N2);
  auto cross = [&](const P2& p, const P2& q, double r) -> P2 {
    const double dx = q.x - p.x, dz = q.z - p.z, fx = p.x - C0.x, fz = p.z - C0.z;
    const double a = dx * dx + dz * dz, b = 2 * (fx * dx + fz * dz), c = fx * fx + fz * fz - r * r;
    const double t = (-b + std::sqrt(jsMax(0, b * b - 4 * a * c))) / (2 * a);
    return {p.x + dx * t, p.z + dz * t};
  };
  const P2 C2 = cross(N2, N3, R_NOSE - 2.5);
  const double aB = bearingOf(C2);
  const P2 C1 = polar(R_ENC, aA);
  const int seg = 48;
  double span = aA - aB;
  while (span <= 0) span += 2 * M_PI;
  for (int k = 0; k < seg; k++) {
    const P2 p = polar(R_ENC, aB + (span * k) / seg), q = polar(R_ENC, aB + (span * (k + 1)) / seg);
    const double L = jsHypot({q.x - p.x, q.z - p.z}) / 1.5;
    wall(p, q, Y.sink, Y.soffit, LOBBY, Tglass(), {{{k * L, Y.sink / 3.8}, {(k + 1) * L, Y.sink / 3.8}, {(k + 1) * L, Y.soffit / 3.8}, {k * L, Y.soffit / 3.8}}}, true);
    const P2 pp = polar(R_ENC + 0.08, aB + (span * k) / seg), qq = polar(R_ENC + 0.08, aB + (span * (k + 1)) / seg);
    for (double yt : {Y.lobbyGlass, 18.5}) wall(pp, qq, yt - 0.4, yt, FRAME, 0, UV, true);
  }
  wall(C1, N2, Y.sink, Y.lobbyGlass, LOBBY, Tglass(), UV, true);
  wall(C1, N2, Y.lobbyGlass, Y.soffit, CORE, Tgranite(), UV, true);

  // one-oh-one-california.ts:255
  const double ux = (N3.x - N2.x), uz = (N3.z - N2.z);
  const double ul = jsHypot({ux, uz});
  const double inx = ux / ul, inz = uz / ul;
  P2 nIn{inz, -inx};
  if ((C0.x - N2.x) * nIn.x + (C0.z - N2.z) * nIn.z < 0) { nIn.x = -nIn.x; nIn.z = -nIn.z; }
  auto onRay = [&](double d, double ang) -> P2 {
    const double px = N2.x + nIn.x * d, pz = N2.z + nIn.z * d;
    const double rx = jsSin(ang), rz = jsCos(ang);
    const double det = rx * -inz - rz * -inx;
    const double s = ((px - C0.x) * -inz - (pz - C0.z) * -inx) / det;
    return {C0.x + rx * s, C0.z + rz * s};
  };
  const double steps[3][3] = {{0, 8, 5}, {3.6, 2.5, 5}, {7.2, 2.5, 5}};
  double y = 0;
  std::vector<PY> profileA, profileB;
  for (int k = 0; k < 3; k++) {
    const double d = steps[k][0], riser = steps[k][1], rise = steps[k][2];
    const double dn = k + 1 < 3 ? steps[k + 1][0] : d + 3.6;
    const P2 a0 = onRay(d, aA), b0 = onRay(d, aB);
    const P2 a1 = onRay(dn, aA), b1 = onRay(dn, aB);
    const double yb = k == 0 ? Y.sink : y;
    const double yr = y + riser;
    const V3 nOut = N(-nIn.x, 0, -nIn.z);
    const double L = jsHypot({b0.x - a0.x, b0.z - a0.z});
    out.quad({V(a0, yb), V(b0, yb), V(b0, yr), V(a0, yr)}, nOut, {{{0, yb / 3.8}, {L / 1.5, yb / 3.8}, {L / 1.5, yr / 3.8}, {0, yr / 3.8}}}, LOBBY, Tglass());
    out.quad({V(a0, yr - 0.35), V(b0, yr - 0.35), V(b0, yr + 0.05), V(a0, yr + 0.05)}, nOut, UV, FRAME, 0);
    for (double u = 3; u < L - 0.5; u += 3) {
      const double t = u / L;
      const P2 m{a0.x + (b0.x - a0.x) * t - nIn.x * 0.12, a0.z + (b0.z - a0.z) * t - nIn.z * 0.12};
      const P2 m2{m.x + inx * 0.25, m.z + inz * 0.25};
      out.quad({V(m, yb), V(m2, yb), V(m2, yr), V(m, yr)}, nOut, UV, FRAME, 0);
    }
    const double yt = jsMin(Y.soffit, yr + rise);
    V3 sn;
    { const double run = dn - d; const double l = jsHypot({run, rise}); sn = N(-nIn.x * rise / l, run / l, -nIn.z * rise / l); }
    out.quad({V(a0, yr), V(b0, yr), V(b1, yt), V(a1, yt)}, sn, {{{0, 0}, {L / 1.5, 0}, {L / 1.5, 2}, {0, 2}}}, LOBBY, Tglass());
    out.quad({V(a0, yr), V(b0, yr), V(b0, yr + 0.3), V(a0, yr + 0.3)}, nOut, UV, FRAME, 0);
    profileA.push_back({a0, yr}); profileA.push_back({a1, yt});
    profileB.push_back({b0, yr}); profileB.push_back({b1, yt});
    y = yt;
  }
  {
    const double d = steps[2][0] + 3.6;
    const P2 a = onRay(d, aA), b = onRay(d, aB);
    out.quad({V(a, y), V(b, y), V(b, Y.soffit), V(a, Y.soffit)}, N(-nIn.x, 0, -nIn.z), UV, CORE, Tgranite());
  }
  auto rOf = [&](const P2& p) { return jsHypot({p.x - C0.x, p.z - C0.z}); };
  for (int side = 0; side < 2; side++) {
    const std::vector<PY>& prof = side == 0 ? profileA : profileB;
    const double sgn = side == 0 ? 1 : -1;
    const double ang = sgn > 0 ? aA : aB;
    const double nx = jsCos(ang) * sgn, nz = -jsSin(ang) * sgn;
    for (size_t i = 0; i + 1 < prof.size(); i++) {
      PY p = prof[i];
      const PY q = prof[i + 1];
      const double rp = rOf(p.p), rq = rOf(q.p);
      if (rp - rq < 0.05) continue;
      auto at = [&](double r) -> PY {
        const double t = (rp - r) / (rp - rq);
        return {{p.p.x + (q.p.x - p.p.x) * t, p.p.z + (q.p.z - p.p.z) * t}, p.y + (q.y - p.y) * t};
      };
      if (rp > R_ENC) {
        const PY e = rq < R_ENC ? at(R_ENC) : q;
        out.quad({V(p.p, Y.sink), V(e.p, Y.sink), V(e.p, e.y), V(p.p, p.y)}, N(-nx, 0, -nz), UV, LOBBY, Tglass());
        if (rq >= R_ENC) continue;
        p = e;
      }
      out.quad({V(p.p, p.y), V(q.p, q.y), V(q.p, Y.soffit), V(p.p, Y.soffit)}, N(nx, 0, nz), UV, CORE, Tgranite());
    }
  }

  // one-oh-one-california.ts:335
  const int PIERS = 28;
  const Ring annexW = toRing(ANNEX_W);
  const Ring annexS = toRing(ANNEX_S);
  auto inside = [](const P2& p, const Ring& r) {
    bool s = false;
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
      const P2& a = r[i]; const P2& b = r[j];
      if ((a.z > p.z) != (b.z > p.z) && p.x < ((b.x - a.x) * (p.z - a.z)) / (b.z - a.z) + a.x) s = !s;
    }
    return s;
  };
  for (int k = 0; k < PIERS; k++) {
    const double ang = (k + 0.5) * (2 * M_PI) / PIERS;
    const P2 c = polar(R_ROOT - 1.2, ang);
    if (inside(c, annexW) || inside(c, annexS)) continue;
    const double h = 0.8;
    const P2 r{jsSin(ang), jsCos(ang)}, t{jsCos(ang), -jsSin(ang)};
    auto corner = [&](double i, double j) -> P2 { return {c.x + (r.x * i + t.x * j) * h, c.z + (r.z * i + t.z * j) * h}; };
    const Ring sq{corner(1, 1), corner(1, -1), corner(-1, -1), corner(-1, 1)};
    for (int i = 0; i < 4; i++) wall(sq[i], sq[(i + 1) % 4], Y.sink, Y.soffit - 1.2, PIER, Tgranite());
  }

  // one-oh-one-california.ts:358
  for (const auto* raw : {&ANNEX_W, &ANNEX_S}) {
    const Ring ring = (ccw)(toRing(*raw));
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      wall(a, b, Y.sink, Y.annex, ANNEX, Tgranite());
      wall(a, b, Y.annex, Y.annex + 1, ANNEX, Tgranite());
      if (L < 9 || (toBoundary)(P2{(a.x + b.x) / 2, (a.z + b.z) / 2}, base) < 4) continue;
      const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
      const double n = std::floor((L - 3) / 4.2);
      const double u0 = (L - (n - 1) * 4.2) / 2;
      for (int f = 0; f < 4; f++) {
        const double y0 = 1.6 + f * 3.8, y1 = y0 + 2.1;
        for (int w = 0; w < n; w++) {
          const double u = u0 + w * 4.2;
          const P2 p{a.x + (b.x - a.x) * (u - 1.05) / L + nx * 0.04, a.z + (b.z - a.z) * (u - 1.05) / L + nz * 0.04};
          const P2 q{a.x + (b.x - a.x) * (u + 1.05) / L + nx * 0.04, a.z + (b.z - a.z) * (u + 1.05) / L + nz * 0.04};
          wall(p, q, y0, y1, HOLE, Tglass(), {{{0, (double)f}, {1, (double)f}, {1, f + 0.99}, {0, f + 0.99}}});
        }
      }
    }
    const P2 g = (centroid)(ring);
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
      out.quad({V(a, Y.annex), V(b, Y.annex), V(g, Y.annex), V(g, Y.annex)}, V3{0, 1, 0}, UV, ROOF, Tconcrete());
    }
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
      const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
      auto o = [&](const P2& p) -> P2 { return {p.x - (b.z - a.z) / L * 0.4, p.z + (b.x - a.x) / L * 0.4}; };
      wall(o(a), o(b), Y.annex, Y.annex + 1, ANNEX, Tgranite(), UV, true);
      out.quad({V(a, Y.annex + 1), V(b, Y.annex + 1), V(o(b), Y.annex + 1), V(o(a), Y.annex + 1)}, V3{0, 1, 0}, UV, ANNEX, Tgranite());
    }
  }

  // one-oh-one-california.ts:394
  {
    const P2 a{-69.6, 44.1}, b = N1;
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    double nx = tz, nz = -tx;
    if (nx * 1 + nz * 1 < 0) { nx = -nx; nz = -nz; }
    for (int s = 0; s < 3; s++) {
      const double o0 = 0, o1 = 3.6 - s * 1.2, top = 0.5 * (s + 1);
      const double u0 = 8 + s * 1.2, u1 = L - 6 - s * 1.2;
      auto P = [&](double u, double o) -> P2 { return {a.x + tx * u + nx * o, a.z + tz * u + nz * o}; };
      const Ring q{P(u0, o0), P(u1, o0), P(u1, o1), P(u0, o1)};
      out.quad({V(q[3], Y.sink), V(q[2], Y.sink), V(q[2], top), V(q[3], top)}, N(nx, 0, nz), UV, PAVE, Tgranite());
      out.quad({V(q[0], Y.sink), V(q[3], Y.sink), V(q[3], top), V(q[0], top)}, N(-tx, 0, -tz), UV, PAVE, Tgranite());
      out.quad({V(q[1], Y.sink), V(q[2], Y.sink), V(q[2], top), V(q[1], top)}, N(tx, 0, tz), UV, PAVE, Tgranite());
      out.quad({V(q[0], top), V(q[1], top), V(q[2], top), V(q[3], top)}, V3{0, 1, 0}, UV, PAVE, Tgranite());
    }
  }
}

}  // namespace c101_ts

inline bool has101California(const std::string& k) { return k == "oneOhOneCalifornia"; }
inline bool build101California(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "oneOhOneCalifornia") { c101_ts::oneOhOneCalifornia(out, fit); return true; }
  return false;
}

}  // namespace spa
}  // namespace geo
