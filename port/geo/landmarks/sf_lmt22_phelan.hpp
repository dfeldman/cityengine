// landmarks/sf/showpieces/phelan-building.ts — phelanBuilding (lmT22). Line by line; function names as the TS. The TS module's
// mutable `let Y` (the storey heights scaled by fit.height / 42) is a struct passed by reference here; same values, same order.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_tan.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt22 {
namespace phelan_ts {

constexpr double PI = 3.141592653589793;
constexpr double FIXED_ = 0;
inline double Tterra() { return surfaceTag("terracotta"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline double Tglass() { return surfaceTag("glass"); }
inline double Tstucco() { return surfaceTag("stucco"); }
inline const Rgb CREAM{0.88, 0.85, 0.77};
inline const Rgb PIER{0.92, 0.9, 0.84};
inline const Rgb TRIM{0.91, 0.89, 0.83};
inline const Rgb SHADE{0.6, 0.58, 0.53};
inline const Rgb BRONZE{0.1, 0.1, 0.1};
inline const Rgb BRONZE_LIT{0.14, 0.14, 0.13};
inline const Rgb SHOP{0.13, 0.15, 0.17};
inline const Rgb GLASS{0.17, 0.19, 0.22};
inline const Rgb ROOF{0.5, 0.49, 0.47};
constexpr double R = 3.2;
struct Ys { double mezz = 4.5, base = 8.1, band = 8.6, s3 = 9.4, string = 12.9, shaft = 13.4, shaftTop = 35.9, attic = 36.3, frieze = 39.7, corona = 40.6, roof = 41.3, parapet = 42.0; };
constexpr int SHAFT_STOREYS = 7;

struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline Fr frameOf(const P2& a, const P2& b) {
  double L = jsHypot({b.x - a.x, b.z - a.z});
  if (!(L != 0) || std::isnan(L)) L = 1;
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {a.x, a.z, tx, tz, tz, -tx, L};
}
inline V3 P(const Fr& f, double u, double o, double y) { return {f.ox + f.tx * u + f.nx * o, y, f.oz + f.tz * u + f.nz * o}; }
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
inline void arch(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 5) {
  const double r = w / 2;
  const double spring = y0 + h - r;
  if (spring > y0) panel(out, f, u - r, u + r, o, y0, spring, c);
  for (int i = 0; i < seg; i++) {
    const double a0 = PI - ((double)i / seg) * PI;
    const double a1 = PI - ((double)(i + 1) / seg) * PI;
    out.quad({P(f, u, o, spring), P(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r), P(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), P(f, u, o, spring)},
             V3{f.nx, 0, f.nz}, UV, c, FIXED_);
  }
}
inline std::vector<P2> offsetPath(const std::vector<P2>& pts, bool closed, double d) {
  const int n = (int)pts.size();
  std::vector<P2> res;
  auto normal = [&](int i) -> P2 {
    const P2& a = pts[i];
    const P2& b = pts[(i + 1) % n];
    double L = jsHypot({b.x - a.x, b.z - a.z});
    if (!(L != 0) || std::isnan(L)) L = 1;
    return {(b.z - a.z) / L, -(b.x - a.x) / L};
  };
  for (int i = 0; i < n; i++) {
    const bool hasPrev = closed || i > 0;
    const bool hasNext = closed || i < n - 1;
    const P2 np = hasPrev ? normal((i + n - 1) % n) : normal(i);
    const P2 nn = hasNext ? normal(i) : np;
    const double dot = np.x * nn.x + np.z * nn.z;
    const double k = d / std::max(0.35, 1 + dot);
    res.push_back({pts[i].x + (np.x + nn.x) * k, pts[i].z + (np.z + nn.z) * k});
  }
  return res;
}
inline void band(MeshBuilder& out, const std::vector<P2>& pts, bool closed, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool soffit = false) {
  const std::vector<P2> A = offsetPath(pts, closed, o0);
  const std::vector<P2> B = offsetPath(pts, closed, o1);
  const int n = (int)pts.size();
  const int segs = closed ? n : n - 1;
  auto V = [](const P2& p, double y) { return V3{p.x, y, p.z}; };
  for (int i = 0; i < segs; i++) {
    const int j = (i + 1) % n;
    const Fr f = frameOf(pts[i], pts[j]);
    out.quad({V(B[i], y0), V(B[j], y0), V(B[j], y1), V(B[i], y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
    out.quad({V(A[i], y1), V(B[i], y1), V(B[j], y1), V(A[j], y1)}, V3{0, 1, 0}, UV, c, tag);
    if (soffit) out.quad({V(B[i], y0), V(A[i], y0), V(A[j], y0), V(B[j], y0)}, V3{0, -1, 0}, UV, c, tag);
  }
  if (!closed) {
    const Fr f0 = frameOf(pts[0], pts[1]);
    out.quad({V(A[0], y0), V(B[0], y0), V(B[0], y1), V(A[0], y1)}, V3{-f0.tx, 0, -f0.tz}, UV, c, tag);
    const Fr f1 = frameOf(pts[n - 2], pts[n - 1]);
    out.quad({V(B[n - 1], y0), V(A[n - 1], y0), V(A[n - 1], y1), V(B[n - 1], y1)}, V3{f1.tx, 0, f1.tz}, UV, c, tag);
  }
}
inline void innerFace(MeshBuilder& out, const std::vector<P2>& pts, double o, double y0, double y1, const Rgb& c) {
  const std::vector<P2> A = offsetPath(pts, true, o);
  const int n = (int)pts.size();
  for (int i = 0; i < n; i++) {
    const int j = (i + 1) % n;
    const Fr f = frameOf(pts[i], pts[j]);
    out.quad({V3{A[j].x, y0, A[j].z}, V3{A[i].x, y0, A[i].z}, V3{A[i].x, y1, A[i].z}, V3{A[j].x, y1, A[j].z}}, V3{-f.nx, 0, -f.nz}, UV, c, FIXED_);
  }
}
struct Run { std::vector<Fr> frames; std::vector<double> s; double L; };
inline Run runOf(const std::vector<P2>& pts) {
  Run r; double acc = 0;
  for (size_t i = 0; i + 1 < pts.size(); i++) {
    const Fr f = frameOf(pts[i], pts[i + 1]);
    r.frames.push_back(f);
    r.s.push_back(acc);
    acc += f.L;
  }
  r.L = acc;
  return r;
}
inline void panelAlong(MeshBuilder& out, const Run& run, double s0, double s1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  for (size_t i = 0; i < run.frames.size(); i++) {
    const double a = std::max(s0, run.s[i]);
    const double b = std::min(s1, run.s[i] + run.frames[i].L);
    if (b - a > 0.01) panel(out, run.frames[i], a - run.s[i], b - run.s[i], o, y0, y1, c, tag);
  }
}
struct At { Fr f; double u; };
inline At at(const Run& run, double s) {
  size_t i = 0;
  while (i < run.frames.size() - 1 && run.s[i + 1] <= s) i++;
  return {run.frames[i], s - run.s[i]};
}
inline void drum(MeshBuilder& out, const Ys& Y, const std::vector<P2>& arc) {
  const Run run = runOf(arc);
  for (const Fr& f : run.frames) {
    panel(out, f, 0, f.L, 0, Y.band, Y.roof, CREAM, Tterra());
    panel(out, f, 0, f.L, 0, -1.5, Y.band, BRONZE, Tmetal());
  }
  const double nWin = std::max(3.0, jsRound(run.L / 1.85));
  const double pitch = run.L / nWin;
  const double ww = pitch * 0.62;
  const double storey = (Y.shaftTop - Y.shaft) / SHAFT_STOREYS;
  for (int k = 0; k < nWin; k++) {
    const double m = (k + 0.5) * pitch;
    panelAlong(out, run, m - pitch * 0.42, m + pitch * 0.42, 0.04, 0.2, Y.mezz - 0.1, SHOP, Tglass());
    panelAlong(out, run, m - pitch * 0.42, m + pitch * 0.42, 0.04, Y.mezz + 0.35, Y.base - 0.2, SHOP, Tglass());
    panelAlong(out, run, m - ww / 2, m + ww / 2, 0.04, Y.s3 + 0.7, Y.string - 0.35, GLASS, Tglass());
    for (int s = 0; s < SHAFT_STOREYS; s++) {
      const double y = Y.shaft + s * storey;
      panelAlong(out, run, m - ww / 2, m + ww / 2, 0.04, y + 0.65, y + storey - 0.35, GLASS, Tglass());
      const At c = at(run, m);
      panel(out, c.f, c.u - 0.05, c.u + 0.05, 0.07, y + 0.65, y + storey - 0.35, TRIM, Tterra());
      const double rail = y + 0.65 + (storey - 1) * 0.58;
      panelAlong(out, run, m - ww / 2, m + ww / 2, 0.06, rail - 0.05, rail + 0.05, TRIM, Tterra());
    }
    const At fu = at(run, m);
    arch(out, fu.f, fu.u, 0.04, Y.attic + 0.45, ww, Y.frieze - Y.attic - 0.75, GLASS, 6);
    const At b = at(run, k * pitch);
    if (k > 0) slab(out, b.f, b.u - 0.12, b.u + 0.12, 0, 0.12, -1.5, Y.base, BRONZE_LIT, Tmetal());
  }
  const std::vector<P2> ext = arc;
  band(out, ext, false, 0, 0.18, Y.s3 + 0.35, Y.s3 + 0.6, TRIM, Tterra(), true);
  for (int s = 0; s <= SHAFT_STOREYS; s++) {
    const double y = Y.shaft + s * storey;
    band(out, ext, false, 0, 0.2, y + 0.3, y + 0.6, TRIM, Tterra(), true);
  }
  for (int k = 0; k < nWin; k++) {
    const At fu = at(run, (k + 0.5) * pitch);
    slab(out, fu.f, fu.u - 0.08, fu.u + 0.08, 0, 0.16, Y.frieze - 0.35, Y.frieze, PIER, Tterra());
  }
}
struct Pier { double u, w; };
inline std::vector<Pier> piersOf(double L, bool startIsDrum, bool endIsDrum) {
  const double e0 = startIsDrum ? 0.35 : 0.6;
  const double e1 = endIsDrum ? 0.35 : 0.6;
  const double n = std::max(1.0, jsRound((L - e0 - e1) / 3.7));
  const double step = (L - e0 - e1) / n;
  std::vector<Pier> res;
  for (int k = 0; k <= n; k++) {
    const bool end = k == 0 || k == n;
    const double w = end ? (((k == 0 && startIsDrum) || (k == n && endIsDrum)) ? 0.7 : 1.2) : 0.62;
    res.push_back({e0 + k * step, w});
  }
  return res;
}
inline void pairAt(MeshBuilder& out, const Fr& f, double u, double half, double y0, double y1) {
  const double ww = half * 2 - 0.42;
  for (double s : {-1.0, 1.0}) {
    const double c = u + s * (ww / 4 + 0.105);
    panel(out, f, c - ww / 4, c + ww / 4, 0.04, y0, y1, GLASS, Tglass());
  }
  const double rail = y0 + (y1 - y0) * 0.58;
  panel(out, f, u - ww / 2, u + ww / 2, 0.06, rail - 0.05, rail + 0.05, TRIM, Tterra());
  panel(out, f, u - ww / 2 - 0.12, u + ww / 2 + 0.12, 0.08, y0 - 0.16, y0, TRIM, Tterra());
}
inline void front(MeshBuilder& out, const Ys& Y, const Fr& f, bool startIsDrum, bool endIsDrum) {
  const double L = f.L;
  panel(out, f, 0, L, 0, Y.band, Y.roof, CREAM, Tterra());
  panel(out, f, 0, L, 0, -1.5, Y.band, BRONZE, Tmetal());
  const std::vector<Pier> piers = piersOf(L, startIsDrum, endIsDrum);
  const double storey = (Y.shaftTop - Y.shaft) / SHAFT_STOREYS;
  for (size_t k = 0; k < piers.size(); k++) {
    const double u = piers[k].u, w = piers[k].w;
    const double h = w / 2;
    slab(out, f, u - std::min(h, 0.3), u + std::min(h, 0.3), 0, 0.2, -1.5, Y.base, BRONZE_LIT, Tmetal());
    slab(out, f, u - h, u + h, 0, 0.24, Y.s3, Y.frieze, PIER, Tterra());
    slab(out, f, u - h - 0.08, u + h + 0.08, 0, 0.34, Y.frieze - 0.4, Y.frieze, TRIM, Tterra(), true);
    if (k == piers.size() - 1) break;
    const Pier& n = piers[k + 1];
    const double m = (u + h + n.u - n.w / 2) / 2;
    const double half = (n.u - n.w / 2 - (u + h)) / 2;
    panel(out, f, m - half + 0.1, m + half - 0.1, 0.04, 0.25, Y.mezz - 0.1, SHOP, Tglass());
    panel(out, f, m - half + 0.1, m + half - 0.1, 0.04, Y.mezz + 0.35, Y.base - 0.2, SHOP, Tglass());
    panel(out, f, m - 0.06, m + 0.06, 0.08, Y.mezz + 0.35, Y.base - 0.2, BRONZE_LIT, Tmetal());
    pairAt(out, f, m, half, Y.s3 + 0.7, Y.string - 0.35);
    for (int s = 0; s < SHAFT_STOREYS; s++) {
      const double y = Y.shaft + s * storey;
      pairAt(out, f, m, half, y + 0.65, y + storey - 0.35);
    }
    const double aw = std::min(half * 2 - 0.3, 3.0);
    arch(out, f, m, 0.04, Y.attic + 0.45, aw, Y.frieze - Y.attic - 0.65, GLASS, 7);
    panel(out, f, m - 0.07, m + 0.07, 0.07, Y.attic + 0.45, Y.frieze - 0.2 - aw / 2, TRIM, Tterra());
    slab(out, f, m - 0.14, m + 0.14, 0, 0.16, Y.frieze - 0.35, Y.frieze, PIER, Tterra());
  }
}
inline void rear(MeshBuilder& out, const Ys& Y, const Fr& f) {
  const double L = f.L;
  panel(out, f, 0, L, 0, -1.5, Y.roof, CREAM, Tstucco());
  if (L < 3) return;
  const double n = std::max(1.0, jsRound(L / 3.7));
  const double step = L / n;
  const double storey = (Y.shaftTop - Y.shaft) / SHAFT_STOREYS;
  for (int k = 0; k < n; k++) {
    const double m = (k + 0.5) * step;
    const double w = std::min(1.3, step - 1);
    for (int s = 0; s <= SHAFT_STOREYS; s++) {
      const double y = Y.shaft + s * storey;
      panel(out, f, m - w / 2, m + w / 2, 0.03, y + 0.75, y + storey - 0.45, GLASS, Tglass());
    }
  }
}
inline P2 dirOf(const P2& a, const P2& b) { double L = jsHypot({b.x - a.x, b.z - a.z}); if (!(L != 0) || std::isnan(L)) L = 1; return {(b.x - a.x) / L, (b.z - a.z) / L}; }
inline double cross(const P2& a, const P2& b) { return a.x * b.z - a.z * b.x; }

struct Prow { std::vector<P2> ring; int i0, i1; P2 centre; };
inline std::optional<Prow> withProw(const std::vector<P2>& ring) {
  const int n = (int)ring.size();
  auto len = [&](int i) { return jsHypot({ring[(i + 1) % n].x - ring[i].x, ring[(i + 1) % n].z - ring[i].z}); };
  std::vector<int> order(n);
  for (int i = 0; i < n; i++) order[i] = i;
  std::stable_sort(order.begin(), order.end(), [&](int p, int q) { return len(q) - len(p) < 0; });
  for (int ai = 0; ai < std::min(4, n); ai++) {
    for (int bi = ai + 1; bi < std::min(5, n); bi++) {
      const int pairs[2][2] = {{order[ai], order[bi]}, {order[bi], order[ai]}};
      for (const auto& pr : pairs) {
        const int a = pr[0], b = pr[1];
        double gap = 0;
        for (int i = (a + 1) % n; i != b; i = (i + 1) % n) gap += len(i);
        if (gap > 14) continue;
        const P2 da = dirOf(ring[a], ring[(a + 1) % n]);
        const P2 db = dirOf(ring[b], ring[(b + 1) % n]);
        const double turn = cross(da, db);
        if (turn < 0.2) continue;
        const P2& pa = ring[a];
        const P2& pb = ring[b];
        const double den = cross(da, db);
        const double t = cross({pb.x - pa.x, pb.z - pa.z}, db) / den;
        const P2 V{pa.x + da.x * t, pa.z + da.z * t};
        const double theta = jsAcos(std::max(-1.0, std::min(1.0, -(da.x * db.x + da.z * db.z))));
        const double tt = R / jsTan(theta / 2);
        const P2 T1{V.x - da.x * tt, V.z - da.z * tt};
        const P2 T2{V.x + db.x * tt, V.z + db.z * tt};
        if (jsHypot({T1.x - pa.x, T1.z - pa.z}) < 6 || jsHypot({ring[(b + 1) % n].x - T2.x, ring[(b + 1) % n].z - T2.z}) < 6) continue;
        const P2 bis = dirOf({0, 0}, {-da.x + db.x, -da.z + db.z});
        const double dc = R / jsSin(theta / 2);
        const P2 C{V.x + bis.x * dc, V.z + bis.z * dc};
        const double f1 = jsAtan2(T1.z - C.z, T1.x - C.x);
        double sweep = jsAtan2(T2.z - C.z, T2.x - C.x) - f1;
        while (sweep > PI) sweep -= 2 * PI;
        while (sweep < -PI) sweep += 2 * PI;
        const int segs = 12;
        std::vector<P2> arc;
        for (int k = 0; k <= segs; k++) {
          const double ang = f1 + (sweep * k) / segs;
          arc.push_back({C.x + jsCos(ang) * R, C.z + jsSin(ang) * R});
        }
        std::vector<P2> rest;
        for (int i = (b + 1) % n;; i = (i + 1) % n) { rest.push_back(ring[i]); if (i == a) break; }
        std::vector<P2> clean = rest;
        clean.insert(clean.end(), arc.begin(), arc.end());
        return Prow{clean, (int)rest.size(), (int)rest.size() + segs, C};
      }
    }
  }
  return std::nullopt;
}

// phelan-building.ts phelanBuilding
inline void phelanBuilding(MeshBuilder& out, const Fit& fit) {
  const std::vector<P2> raw = fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : std::vector<P2>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx - 4, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  std::vector<P2> ring00 = raw;
  if (!(area >= 0)) std::reverse(ring00.begin(), ring00.end());
  std::vector<P2> ring0;
  for (size_t i = 0; i < ring00.size(); i++) { const P2& p = ring00[i]; const P2& q = ring00[(i + 1) % ring00.size()]; if (jsHypot({q.x - p.x, q.z - p.z}) > 0.2) ring0.push_back(p); }
  const std::optional<Prow> prow = withProw(ring0);
  const double s = fit.height > 0 ? fit.height / 42 : 1;
  const Ys Y0;
  Ys Y;
  Y.mezz = Y0.mezz * s; Y.base = Y0.base * s; Y.band = Y0.band * s; Y.s3 = Y0.s3 * s; Y.string = Y0.string * s; Y.shaft = Y0.shaft * s;
  Y.shaftTop = Y0.shaftTop * s; Y.attic = Y0.attic * s; Y.frieze = Y0.frieze * s; Y.corona = Y0.corona * s; Y.roof = Y0.roof * s; Y.parapet = Y0.parapet * s;
  const size_t v0 = out.positions.size();
  const std::vector<P2> ring = prow ? prow->ring : ring0;
  const int n = (int)ring.size();
  std::vector<P2> path;
  if (prow) {
    const int a = (prow->i0 - 1 + n) % n;
    for (int i = a;; i = (i + 1) % n) { path.push_back(ring[i]); if (i == (prow->i1 + 1) % n) break; }
  }
  auto isFront = [&](int i) { return prow.has_value() && (i == (prow->i0 - 1 + n) % n || i == prow->i1); };
  auto isArc = [&](int i) { return prow.has_value() && i >= prow->i0 && i < prow->i1; };
  double drop = 0;
  if (prow && fit.groundAt) drop = std::max(0.0, std::min(4.0, fit.groundAt(prow->centre.x, prow->centre.z)));
  for (int i = 0; i < n; i++) {
    if (isArc(i)) continue;
    const Fr f = frameOf(ring[i], ring[(i + 1) % n]);
    if (isFront(i)) front(out, Y, f, i == prow->i1, i != prow->i1);
    else rear(out, Y, f);
  }
  if (prow) drum(out, Y, std::vector<P2>(ring.begin() + prow->i0, ring.begin() + std::min(n, prow->i1 + 1)));
  else path.clear();
  if (path.size() >= 2) {
    band(out, path, false, 0, 0.45, Y.base, Y.band, BRONZE, Tmetal(), true);
    band(out, path, false, 0, 0.12, Y.mezz - 0.1, Y.mezz + 0.35, BRONZE_LIT, Tmetal(), true);
    band(out, path, false, 0, 0.3, Y.band, Y.s3, TRIM, Tterra(), true);
    band(out, path, false, 0, 0.36, Y.string, Y.shaft, TRIM, Tterra(), true);
    band(out, path, false, 0, 0.3, Y.shaftTop, Y.attic, TRIM, Tterra(), true);
    band(out, path, false, 0, 0.34, Y.frieze, Y.corona - 0.2, CREAM, Tterra(), true);
    band(out, path, false, 0, 0.36, Y.corona - 0.2, Y.corona, SHADE, Tterra(), true);
    band(out, path, false, 0, 1.35, Y.corona, Y.roof - 0.2, TRIM, Tterra(), true);
    band(out, path, false, 0, 1.5, Y.roof - 0.2, Y.roof, PIER, Tterra(), true);
    const Run run = runOf(path);
    const double nb = jsRound(run.L / 1.0);
    for (int k = 0; k <= nb; k++) {
      const At fu = at(run, (k * run.L) / nb);
      slab(out, fu.f, fu.u - 0.09, fu.u + 0.09, 0.3, 1.15, Y.corona - 0.45, Y.corona, PIER, Tterra(), true);
    }
    band(out, path, false, 0, 0.42, Y.frieze + 0.25, Y.frieze + 0.42, TRIM, Tterra(), true);
  }
  band(out, ring, true, -0.3, 0.05, Y.roof, Y.parapet, CREAM, Tterra());
  innerFace(out, ring, -0.3, Y.roof, Y.parapet, SHADE);
  band(out, ring, true, -0.35, 0.12, Y.parapet, Y.parapet + 0.15, TRIM, Tterra());
  capPolygon(out, ring, Y.roof - 0.05, ROOF, Tmetal());
  if (prow) {
    const P2 C = prow->centre;
    prism(out, C.x, C.z, Y.roof, Y.parapet + 9, 0.07, 6, {0.86, 0.86, 0.84}, Tmetal(), 0.05);
    prism(out, C.x, C.z, Y.parapet + 9, Y.parapet + 9.25, 0.13, 6, {0.82, 0.66, 0.3}, FIXED_, 0.05);
  }
  if (drop > 0) for (size_t k = v0 + 1; k < out.positions.size(); k += 3) out.positions[k] += drop;
}

}  // namespace phelan_ts

inline bool hasPhelan(const std::string& k) { return k == "phelanBuilding"; }
inline bool buildPhelan(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "phelanBuilding") phelan_ts::phelanBuilding(out, f);
  else return false;
  return true;
}

}  // namespace lmt22
}  // namespace geo
