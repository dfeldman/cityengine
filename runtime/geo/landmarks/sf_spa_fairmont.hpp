// landmarks/sf/showpieces/fairmont.ts — fairmontHotel (lmF1, for lmSPa's dispatch). Line by line; `// fairmont.ts:N` tags.
// The edge frame, slab, panel and the 4-segment arch are the file's own (identical to mark-hopkins.ts's, reused from
// sf_spa_mark_hopkins.hpp). File helpers are called as (name)(args).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "sf_spa_mark_hopkins.hpp"
#include "column.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace spa {
namespace fm_ts {
using mh_ts::Fr;
using mh_ts::frameOf;
using mh_ts::P;
using mh_ts::pt;
using mh_ts::slab;
using mh_ts::panel;
using mh_ts::arch;
using common_ts::UV;

constexpr double FIXED_ = 0;
constexpr double EMIT = 0.5;
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tterracotta() { return surfaceTag("terracotta"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline double Tconcrete() { return surfaceTag("concrete"); }
inline double Tfoliage() { return surfaceTag("foliage"); }
inline double Tglass() { return surfaceTag("glass"); }

// fairmont.ts:44
inline const Rgb STONE{0.88, 0.87, 0.83};
inline const Rgb RUSTIC{0.78, 0.76, 0.71};
inline const Rgb JOINT{0.52, 0.51, 0.48};
inline const Rgb TRIM{0.92, 0.91, 0.87};
inline const Rgb SHADOW{0.58, 0.57, 0.54};
inline const Rgb GLASS{0.19, 0.21, 0.24};
inline const Rgb DARK{0.12, 0.12, 0.13};
inline const Rgb ROOF{0.55, 0.55, 0.54};
inline const Rgb SKYLIGHT{0.42, 0.47, 0.5};
inline const Rgb GRASS{0.29, 0.43, 0.21};
inline const Rgb HEDGE{0.17, 0.3, 0.15};
inline const Rgb CYPRESS{0.12, 0.24, 0.13};
inline const Rgb BRONZE{0.2, 0.19, 0.16};
inline const Rgb LAMP{1, 0.86, 0.56};
inline const Rgb POLE{0.86, 0.86, 0.84};
inline const Rgb ANNEX{0.84, 0.82, 0.77};
inline const Rgb PAVING{0.66, 0.64, 0.6};
inline const std::array<Rgb, 7> FLAGS{{{0.7, 0.14, 0.15}, {0.16, 0.24, 0.55}, {0.92, 0.9, 0.86}, {0.12, 0.45, 0.25}, {0.85, 0.65, 0.12}, {0.62, 0.12, 0.18}, {0.2, 0.3, 0.62}}};

// fairmont.ts:69
struct YT { double arch, base, band, storey, frieze, eaves, cornice, crest; };
inline const YT Y{1.0, 10.4, 11.2, 3.4, 34.2, 35.0, 36.4, 0.8};
constexpr int STOREYS = 7;
constexpr double DEPTH = 64;
constexpr double PAV = 14;

inline double uOf(const Fr& f, const P2& p) { return (p.x - f.ox) * f.tx + (p.z - f.oz) * f.tz; }
inline double oOf(const Fr& f, const P2& p) { return (p.x - f.ox) * f.nx + (p.z - f.oz) * f.nz; }

// fairmont.ts:139
inline void gable(MeshBuilder& out, const Fr& f, double u, double o, double y, double w, double h, const Rgb& c) {
  out.quad({(P)(f, u - w / 2, o, y), (P)(f, u + w / 2, o, y), (P)(f, u, o, y + h), (P)(f, u, o, y + h)}, V3{f.nx, 0, f.nz}, UV, c, FIXED_);
}

// fairmont.ts:146
inline Ring clip(const Ring& ring, const Fr& f, double at, bool keepOut) {
  const double s = keepOut ? 1 : -1;
  auto d = [&](const P2& p) { return s * ((oOf)(f, p) - at); };
  Ring res;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2& a = ring[i];
    const P2& b = ring[(i + 1) % ring.size()];
    const double da = d(a);
    const double db = d(b);
    if (da >= 0) res.push_back(a);
    if ((da >= 0) != (db >= 0)) {
      const double t = da / (da - db);
      res.push_back({a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t});
    }
  }
  Ring kept;
  for (size_t i = 0; i < res.size(); i++) { const P2& p = res[i]; const P2& q = res[(i + 1) % res.size()]; if (jsHypot({p.x - q.x, p.z - q.z}) > 0.05) kept.push_back(p); }
  return kept;
}

struct Mason { Fr M; double u0, u1, pu0, pu1, proj; };

// fairmont.ts:168
inline Ring hull(const Ring& pts) {
  Ring p = pts;
  std::stable_sort(p.begin(), p.end(), [](const P2& a, const P2& b) {
    const double dx = a.x - b.x;
    const double v = (dx != 0 && !std::isnan(dx)) ? dx : a.z - b.z;
    return v < 0;
  });
  auto cross = [](const P2& o, const P2& a, const P2& b) { return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x); };
  Ring lo;
  for (const P2& q : p) { while (lo.size() >= 2 && cross(lo[lo.size() - 2], lo[lo.size() - 1], q) <= 1e-9) lo.pop_back(); lo.push_back(q); }
  Ring up;
  for (auto it = p.rbegin(); it != p.rend(); ++it) { const P2& q = *it; while (up.size() >= 2 && cross(up[up.size() - 2], up[up.size() - 1], q) <= 1e-9) up.pop_back(); up.push_back(q); }
  Ring res;
  for (size_t i = 0; i + 1 < lo.size(); i++) res.push_back(lo[i]);
  for (size_t i = 0; i + 1 < up.size(); i++) res.push_back(up[i]);
  return res;
}

// fairmont.ts:179
inline Mason findMason(const Ring& h) {
  const int n = (int)h.size();
  auto E = [&](int i) { return (frameOf)(h[((i % n) + n) % n], h[(((i + 1) % n) + n) % n]); };
  bool have = false;
  Mason best{};
  double score = -INFINITY;
  auto turn = [](const Fr& a, const Fr& b) { return jsAcos(jsMax(-1, jsMin(1, a.tx * b.tx + a.tz * b.tz))); };
  for (int i = 0; i < n && n >= 4; i++) {
    const Fr c = E(i);
    if (c.L < 12 || c.L > 32) continue;
    const Fr p = E(i - 1);
    const Fr q = E(i + 1);
    if (p.L < 15 || q.L < 15) continue;
    const double t1 = turn(p, c), t2 = turn(c, q);
    if (t1 < 0.06 || t1 > 0.6 || t2 < 0.06 || t2 > 0.6) continue;
    const P2& A = h[((i - 1) % n + n) % n];
    const P2& B = h[(i + 2) % n];
    const Fr M = (frameOf)(A, B);
    const double proj = ((oOf)(M, h[i]) + (oOf)(M, h[(i + 1) % n])) / 2;
    if (proj < 2 || proj > 15) continue;
    const double s = M.L - std::fabs(t1 - t2) * 60 - std::fabs(p.L - q.L);
    if (s > score) { score = s; have = true; best = {M, 0, M.L, (uOf)(M, h[i]), (uOf)(M, h[(i + 1) % n]), proj}; }
  }
  if (have) return best;
  double L = 0;
  Fr f = E(0);
  for (int i = 0; i < n; i++) { const Fr e = E(i); if (e.L > L) { L = e.L; f = e; } }
  return {f, 0, f.L, f.L / 2 - 10.5, f.L / 2 + 10.5, 1.5};
}

// fairmont.ts:211
inline Ring withPavilion(const Ring& h, const Mason& m) {
  const Fr& M = m.M;
  const Ring behind = (clip)(h, M, 0, false);
  Ring res;
  for (size_t i = 0; i < behind.size(); i++) {
    const P2& a = behind[i];
    const P2& b = behind[(i + 1) % behind.size()];
    res.push_back(a);
    if (std::fabs((oOf)(M, a)) < 0.3 && std::fabs((oOf)(M, b)) < 0.3 && jsHypot({b.x - a.x, b.z - a.z}) > 1) {
      const bool fwd = (uOf)(M, b) > (uOf)(M, a);
      const double s0 = fwd ? m.pu0 : m.pu1, s1 = fwd ? m.pu1 : m.pu0;
      res.push_back((pt)(M, s0, 0));
      res.push_back((pt)(M, s0, m.proj));
      res.push_back((pt)(M, s1, m.proj));
      res.push_back((pt)(M, s1, 0));
    }
  }
  return res;
}

// fairmont.ts:232
inline void lampStandard(MeshBuilder& out, const P2& p, double y0) {
  geo::prism(out, p.x, p.z, y0, y0 + 3.4, 0.09, 6, BRONZE, Tmetal(), 0.07);
  geo::prism(out, p.x, p.z, y0 + 3.4, y0 + 4.1, 0.24, 6, LAMP, EMIT, 0.28);
  geo::prism(out, p.x, p.z, y0 + 4.1, y0 + 4.4, 0.32, 6, BRONZE, Tmetal(), 0.05);
}
// fairmont.ts:239
inline void flag(MeshBuilder& out, const V3& a, const V3& b, const Rgb& c, double r = 0.04) {
  geo::beam(out, a, b, r, POLE);
  auto at = [&](double t, double dy = 0) -> V3 { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t + dy, a[2] + (b[2] - a[2]) * t}; };
  const std::array<V3, 4> q{at(0.45), at(0.97), at(0.97, -1.3), at(0.45, -1.3)};
  const double dx = b[0] - a[0], dz = b[2] - a[2];
  const double k = jsOr1(jsHypot({dx, dz}));
  const V3 n{-dz / k, 0, dx / k};
  out.quad(q, n, UV, c, FIXED_);
  out.quad({q[3], q[2], q[1], q[0]}, V3{-n[0], 0, -n[2]}, UV, c, FIXED_);
}
// fairmont.ts:252
inline void courses(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double top, double g) {
  for (double y = top - 0.8; y > -0.5 - g; y -= 0.8) (panel)(out, f, u0, u1, o + 0.03, g + y - 0.07, g + y + 0.07, JOINT);
}
// fairmont.ts:257
inline void windowBays(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double g, bool heads = false) {
  const int n = (int)jsMax(1, jsRound((u1 - u0) / 3.3));
  const double step = (u1 - u0) / n;
  for (int i = 0; i < n; i++) {
    const double u = u0 + step * (i + 0.5);
    for (int k = 0; k < STOREYS; k++) {
      const double y0 = g + Y.band + 0.8 + k * Y.storey;
      const double h = k == STOREYS - 1 ? 1.4 : 2.1;
      (panel)(out, f, u - 0.85, u + 0.85, o + 0.03, y0 - 0.25, y0 + h + 0.15, TRIM);
      (panel)(out, f, u - 0.6, u + 0.6, o + 0.05, y0, y0 + h, GLASS);
      if (heads && k == 1) (gable)(out, f, u, o + 0.06, y0 + h + 0.25, 2.1, 0.7, TRIM);
    }
  }
}
// fairmont.ts:273
inline void baseWindows(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double g) {
  const int n = (int)jsMax(1, jsRound((u1 - u0) / 3.3));
  const double step = (u1 - u0) / n;
  for (int i = 0; i < n; i++) {
    const double u = u0 + step * (i + 0.5);
    for (double y : {2.0, 6.4}) (panel)(out, f, u - 0.6, u + 0.6, o + 0.05, g + y, g + y + 2.2, GLASS);
  }
}
// fairmont.ts:283
inline void arcade(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double g) {
  const int n = (int)jsMax(1, jsRound((u1 - u0) / 3.6));
  const double step = (u1 - u0) / n;
  for (int i = 0; i < n; i++) {
    const double u = u0 + step * (i + 0.5);
    (arch)(out, f, u, o + 0.05, g + Y.arch, 3.0, 6.6, SHADOW, 4);
    (arch)(out, f, u, o + 0.07, g + Y.arch + 0.3, 2.2, 6.0, GLASS, 4);
    (panel)(out, f, u - 0.25, u + 0.25, o + 0.09, g + Y.arch + 5.6, g + Y.arch + 6.7, RUSTIC);
    (panel)(out, f, u - 0.7, u + 0.7, o + 0.06, g + 8.3, g + 9.6, GLASS);
  }
}
// fairmont.ts:296
inline void endPavilion(MeshBuilder& out, const Fr& f, double u0, double u1, double g, bool arches) {
  const double pr = 0.5;
  (slab)(out, f, u0, u1, -0.2, pr, -1, g + Y.frieze, STONE, Tterracotta());
  (panel)(out, f, u0, u1, pr + 0.01, -1, g + Y.base, RUSTIC, Tgranite());
  (courses)(out, f, u0, u1, pr, Y.base, g);
  if (arches) (arcade)(out, f, u0 + 1.5, u1 - 1.5, pr, g);
  else (baseWindows)(out, f, u0 + 3, u1 - 3, pr, g);
  for (const std::array<double, 2>& as : {std::array<double, 2>{u0, 1}, std::array<double, 2>{u1, -1}}) {
    const double a = as[0], s = as[1];
    for (double k : {0.35, 1.55}) {
      const double c = a + s * (k + 0.45);
      (slab)(out, f, c - 0.45, c + 0.45, pr, pr + 0.35, g + Y.band, g + Y.frieze - 0.6, TRIM, Tterracotta());
      (slab)(out, f, c - 0.6, c + 0.6, pr, pr + 0.5, g + Y.frieze - 0.6, g + Y.frieze, TRIM, Tterracotta());
    }
  }
  (windowBays)(out, f, u0 + 3.0, u1 - 3.0, pr, g, true);
}
// fairmont.ts:316
inline void cornice(MeshBuilder& out, const Fr& f, double u0, double u1, double g, double o = 0) {
  (slab)(out, f, u0 - 0.3, u1 + 0.3, o - 0.4, o + 0.3, g + Y.frieze, g + Y.eaves, TRIM, Tterracotta());
  (slab)(out, f, u0 - 1.4, u1 + 1.4, o - 1.4, o + 1.4, g + Y.eaves, g + Y.cornice, STONE, Tterracotta(), true);
  (panel)(out, f, u0 - 1.4, u1 + 1.4, o + 1.41, g + Y.eaves + 0.25, g + Y.eaves + 0.45, SHADOW);
  const int n = (int)jsMax(1, jsRound((u1 - u0 + 2.8) / 1.9));
  const double step = (u1 - u0 + 2.8) / n;
  const double y = g + Y.cornice;
  for (int i = 0; i < n; i++) {
    const double u = u0 - 1.4 + step * (i + 0.5);
    out.quad({(P)(f, u - 0.38, o + 1.25, y), (P)(f, u + 0.38, o + 1.25, y), (P)(f, u, o + 1.25, y + Y.crest), (P)(f, u, o + 1.25, y + Y.crest)}, V3{f.nx, 0, f.nz}, UV, TRIM, FIXED_);
  }
}

enum class Kind { mason, centre, ret, side, back, plain };
// fairmont.ts:334
inline void wall(MeshBuilder& out, const Fr& f, Kind kind, double g, bool cornerA, bool cornerB) {
  const double L = f.L;
  (panel)(out, f, 0, L, 0, -1, g + Y.frieze, STONE, Tterracotta());
  (panel)(out, f, 0, L, 0.01, -1, g + Y.base, RUSTIC, Tgranite());
  (courses)(out, f, 0, L, 0, Y.base, g);
  (slab)(out, f, -0.2, L + 0.2, -0.3, 0.35, g + Y.base, g + Y.band, TRIM, Tgranite());
  (cornice)(out, f, 0, L, g);
  if (kind == Kind::plain || L < 4) return;
  if (kind == Kind::ret) {
    (windowBays)(out, f, 1, L - 1, 0, g);
    if (L > 5) (arcade)(out, f, 1, L - 1, 0, g);
    return;
  }
  const double a = cornerA && L > 2 * PAV ? PAV : 0;
  const double b = cornerB && L > 2 * PAV ? PAV : 0;
  if (a != 0) (endPavilion)(out, f, 0, a, g, kind != Kind::back);
  if (b != 0) (endPavilion)(out, f, L - b, L, g, kind != Kind::back);
  (windowBays)(out, f, a + 0.6, L - b - 0.6, 0, g);
  if (kind == Kind::back) (baseWindows)(out, f, a + 0.6, L - b - 0.6, 0, g);
  else (arcade)(out, f, a + 0.6, L - b - 0.6, 0, g);
}

// fairmont.ts:357
inline void centre(MeshBuilder& out, const Fr& f, double g) {
  const double L = f.L;
  const double m = L / 2;
  (panel)(out, f, 0, L, 0, -1, g + Y.frieze, STONE, Tterracotta());
  (panel)(out, f, 0, L, 0.01, -1, g + Y.base, RUSTIC, Tgranite());
  (courses)(out, f, 0, L, 0, Y.base, g);
  (cornice)(out, f, 0, L, g, 0.9);
  (slab)(out, f, 0.4, L - 0.4, 0, 1.0, -1, g + Y.base - 1.2, RUSTIC, Tgranite());
  (courses)(out, f, 0.4, L - 0.4, 1.0, Y.base - 1.2, g);
  (arch)(out, f, m, 1.05, g + 0.3, 6.0, 8.3, SHADOW, 6);
  (arch)(out, f, m, 1.07, g + 0.3, 4.6, 7.6, DARK, 6);
  (panel)(out, f, m - 2.3, m + 2.3, 1.09, g + 3.6, g + 3.8, BRONZE);
  (slab)(out, f, m - 0.45, m + 0.45, 1.0, 1.3, g + 7.4, g + 8.7, TRIM, Tgranite());
  for (int s : {-1, 1}) {
    const double u = m + s * (L / 2 - 2.6);
    (arch)(out, f, u, 1.05, g + 1.4, 2.6, 5.2, SHADOW, 4);
    (arch)(out, f, u, 1.07, g + 1.7, 1.9, 4.6, GLASS, 4);
  }
  const double heading = jsAtan2(f.nx, f.nz);
  ColumnOpts near;
  near.order = ColumnOrder::corinthian; near.tier = ColumnTier::near; near.tag = Tterracotta(); near.heading = heading;
  for (int s : {-1, 1}) {
    for (double d : {3.6, 5.3}) {
      const double u = m + s * d;
      (slab)(out, f, u - 0.6, u + 0.6, 1.0, 2.6, g, g + 1.5, RUSTIC, Tgranite());
      const P2 c = (pt)(f, u, 1.8);
      geo::classicalColumn(out, c.x, c.z, g + 1.5, g + 7.9, 0.4, TRIM, near);
    }
  }
  (slab)(out, f, 0.4, L - 0.4, 0, 2.7, g + 7.9, g + 9.2, TRIM, Tterracotta(), true);
  (panel)(out, f, 0.4, L - 0.4, 2.71, g + 8.5, g + 8.6, SHADOW);
  (slab)(out, f, 0.2, L - 0.2, 0, 3.0, g + 9.2, g + 9.5, TRIM, Tterracotta(), true);
  (slab)(out, f, 0.2, L - 0.2, 2.75, 3.0, g + 9.5, g + 10.4, SHADOW);
  (slab)(out, f, 0.2, L - 0.2, 2.7, 3.05, g + 10.4, g + 10.6, TRIM, Tterracotta());
  for (double uu = 0.6; uu < L - 0.4; uu += 0.45) (panel)(out, f, uu - 0.1, uu + 0.1, 3.01, g + 9.5, g + 10.4, TRIM);
  const int nf = 12;
  for (int i = 0; i < nf; i++) {
    const double u = 1.2 + ((L - 2.4) * i) / (nf - 1);
    const double spread = (u - m) * 0.25;
    const V3 a = (P)(f, u, 2.9, g + 10.4);
    const P2 tip = (pt)(f, u + spread, 7.2);
    (flag)(out, a, V3{tip.x, g + 15.0, tip.z}, FLAGS[i % FLAGS.size()]);
  }
  const int n = 6;
  ColumnOpts mid;
  mid.order = ColumnOrder::corinthian; mid.tier = ColumnTier::mid; mid.tag = Tterracotta(); mid.heading = heading;
  for (int k = 0; k < n; k++) {
    const double u = 1.2 + ((L - 2.4) * k) / (n - 1);
    (slab)(out, f, u - 0.75, u + 0.75, 0, 1.15, g + Y.band, g + Y.band + 1.2, TRIM, Tterracotta());
    const P2 c = (pt)(f, u, 0.5);
    geo::classicalColumn(out, c.x, c.z, g + Y.band + 1.2, g + Y.frieze, 0.62, TRIM, mid);
    if (k < n - 1) {
      const double md = u + (L - 2.4) / (n - 1) / 2;
      for (int s = 0; s < STOREYS; s++) {
        const double y0 = g + Y.band + 0.8 + s * Y.storey;
        const double h = s == STOREYS - 1 ? 1.4 : 2.1;
        (panel)(out, f, md - 0.85, md + 0.85, 0.03, y0 - 0.25, y0 + h + 0.15, TRIM);
        (panel)(out, f, md - 0.6, md + 0.6, 0.05, y0, y0 + h, GLASS);
        if (s == 0) (panel)(out, f, md - 0.9, md + 0.9, 0.25, y0 - 0.3, y0 + 0.5, TRIM);
      }
    }
  }
  (slab)(out, f, -0.2, L + 0.2, 0, 1.2, g + Y.frieze - 0.6, g + Y.eaves, TRIM, Tterracotta());
  const double c0 = 4.2, c1 = 12.5;
  (slab)(out, f, m - 4.6, m + 4.6, c0, c1, g + 3.9, g + 4.5, DARK, Tmetal(), true);
  out.quad({(P)(f, m + 4.6, c0, g + 4.5), (P)(f, m + 4.6, c1, g + 4.5), (P)(f, m - 4.6, c1, g + 4.5), (P)(f, m - 4.6, c0, g + 4.5)}, V3{0, 1, 0}, UV, DARK, Tmetal());
  (slab)(out, f, m - 4.6, m + 4.6, c1 - 0.6, c1, g + 4.5, g + 5.0, DARK, Tmetal());
  (panel)(out, f, m - 1.4, m + 1.4, c1 + 0.01, g + 4.0, g + 4.4, TRIM);
  for (double su : {-4.2, 4.2}) {
    for (double so : {c0 + 0.6, c1 - 0.6}) {
      const P2 p = (pt)(f, m + su, so);
      geo::prism(out, p.x, p.z, g, g + 3.9, 0.08, 6, DARK, Tmetal());
    }
  }
  (slab)(out, f, 0.4, L - 0.4, 2.6, 3.8, g - 0.5, g + 0.3, RUSTIC, Tgranite());
  (slab)(out, f, 0.4, L - 0.4, 3.8, 4.2, g - 0.5, g + 0.15, RUSTIC, Tgranite());
  for (int s : {-1, 1}) (lampStandard)(out, (pt)(f, m + s * 6.6, 3.5), g + 0.3);
}

// fairmont.ts:470
inline void fairmontHotel(MeshBuilder& out, const Fit& fit) {
  const Ring raw = common_ts::rawRing(fit);
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  const Ring h = (hull)(geo::lmt9::simplifyRing(area >= 0 ? raw : Ring(raw.rbegin(), raw.rend()), 0.6));
  const Mason mason = (findMason)(h);
  const Fr M = mason.M;
  const double u0 = mason.u0, u1 = mason.u1, pu0 = mason.pu0, pu1 = mason.pu1, proj = mason.proj;
  const Ring ring = (withPavilion)(h, mason);
  const double uc = (pu0 + pu1) / 2;
  auto ground = [&](const P2& p) -> double {
    if (fit.groundAt) return fit.groundAt(p.x, p.z);
    return fit.grade ? *fit.grade : 0;
  };
  const double g = jsMax(0, ground((pt)(M, uc, proj + 3)));

  double deepest = -INFINITY;
  for (const P2& p : ring) deepest = jsMax(deepest, -(oOf)(M, p));
  const double cut = jsMin(DEPTH, deepest);
  const Ring hist = cut < deepest - 2 ? (clip)(ring, M, -cut, true) : ring;
  const Ring annex = cut < deepest - 2 ? (clip)(ring, M, -cut, false) : Ring{};

  // fairmont.ts:492
  for (size_t i = 0; i < hist.size(); i++) {
    const P2& a = hist[i];
    const P2& b = hist[(i + 1) % hist.size()];
    const Fr f = (frameOf)(a, b);
    if (f.L < 0.5) continue;
    const double facing = f.nx * M.nx + f.nz * M.nz;
    const double mo = (oOf)(M, (pt)(f, f.L / 2, 0));
    Kind kind;
    if (facing > 0.95 && mo > 2.5 && f.L > 10) kind = Kind::centre;
    else if (facing > 0.95 && std::fabs(mo) <= 2.5) kind = Kind::mason;
    else if (std::fabs(facing) < 0.35 && mo > -1 && f.L < 14) kind = Kind::ret;
    else if (facing < -0.95 && mo < -cut + 3) kind = Kind::back;
    else kind = f.L >= 8 ? Kind::side : Kind::plain;
    if (kind == Kind::centre) { (centre)(out, f, g); continue; }
    bool cA = false;
    bool cB = false;
    if (kind == Kind::mason) {
      const double ua = (uOf)(M, a), ub = (uOf)(M, b);
      if (std::fabs(ua - uc) > std::fabs(ub - uc)) cA = true;
      else cB = true;
    } else if (kind == Kind::side || kind == Kind::back) { cA = true; cB = true; }
    (wall)(out, f, kind, g, cA, cB);
  }

  // fairmont.ts:520
  const Ring court{(pt)(M, uc - 19.3, -44.8), (pt)(M, uc + 19.3, -44.8), (pt)(M, uc + 19.3, -22.6), (pt)(M, uc - 19.3, -22.6)};
  const bool haveCourt = cut > 50 && u1 - u0 > 60;
  const double yr = g + Y.cornice - 0.05;
  if (haveCourt) {
    geo::capPolygonWithHoles(out, {hist, court}, yr, ROOF, Tconcrete());
    const Ring& cyc = court;
    for (int i = 0; i < 4; i++) {
      const Fr f = (frameOf)(cyc[i], cyc[(i + 1) % 4]);
      (panel)(out, f, 0, f.L, 0, g + Y.band, yr, STONE, Tterracotta());
      (windowBays)(out, f, 1, f.L - 1, 0, g);
    }
    geo::capPolygon(out, Ring(court.rbegin(), court.rend()), g + Y.band, SKYLIGHT, Tglass());
  } else geo::capPolygon(out, hist, yr, ROOF, Tconcrete());
  for (const std::array<double, 4>& r : {std::array<double, 4>{-16, -12, 5, 4}, std::array<double, 4>{14, -54, 7, 5}, std::array<double, 4>{-22, -56, 4, 4}}) {
    const double du = r[0], o = r[1], w = r[2], d = r[3];
    const Fr& fr = M;
    (slab)(out, fr, uc + du - w / 2, uc + du + w / 2, o - d / 2, o + d / 2, yr, yr + 3.2, ANNEX, Tconcrete());
  }
  for (int j = 0; j < 2; j++) {
    const double du = j == 0 ? -9 : 9;
    const Rgb c = j == 0 ? Rgb{0.7, 0.14, 0.15} : Rgb{0.92, 0.9, 0.86};
    const P2 p = (pt)(M, uc + du, -5);
    geo::prism(out, p.x, p.z, yr, yr + 11, 0.1, 6, POLE, Tmetal(), 0.06);
    Fr f2 = M;
    f2.ox = p.x;
    f2.oz = p.z;
    (slab)(out, f2, 0.1, 2.6, -0.01, 0.01, yr + 9.2, yr + 10.8, c);
  }

  // fairmont.ts:545
  for (int s : {-1, 1}) {
    const double a = s < 0 ? u0 + PAV : pu1;
    const double b = s < 0 ? pu0 : u1 - PAV;
    if (b - a < 4) continue;
    const P2 md = (pt)(M, (a + b) / 2, 3);
    const double gy = ground(md);
    (slab)(out, M, a, b, 0.3, 5.6, gy - 3, gy + 0.12, GRASS, Tfoliage());
    (slab)(out, M, a, b, 5.6, 6.1, gy - 3, gy + 0.6, HEDGE, Tfoliage());
    const P2 cy = (pt)(M, s < 0 ? b - 2.2 : a + 2.2, 3.4);
    geo::prism(out, cy.x, cy.z, gy, gy + 1.5, 0.3, 6, BRONZE, FIXED_, 0.3);
    geo::prism(out, cy.x, cy.z, gy + 1.5, gy + 10.5, 1.7, 6, CYPRESS, Tfoliage(), 0.15);
    const P2 st = (pt)(M, (a + b) / 2, 3.2);
    geo::prism(out, st.x, st.z, gy + 0.1, gy + 1.0, 0.7, 6, RUSTIC, Tgranite(), 0.6);
    geo::prism(out, st.x, st.z, gy + 1.0, gy + 2.8, 0.22, 6, BRONZE, Tmetal(), 0.14);
  }

  // fairmont.ts:563
  if (annex.size() >= 3) {
    const double top = jsMax(4, g + 1.2);
    for (size_t i = 0; i < annex.size(); i++) {
      const Fr f = (frameOf)(annex[i], annex[(i + 1) % annex.size()]);
      if (f.L < 1) continue;
      const double mo = (oOf)(M, (pt)(f, f.L / 2, 0));
      if (std::fabs(mo + cut) < 0.5 && f.nx * M.nx + f.nz * M.nz > 0.95) continue;
      (panel)(out, f, 0, f.L, -0.4, -1, top, ANNEX, Tconcrete());
      (slab)(out, f, 0, f.L, -0.7, -0.15, top, top + 1.1, TRIM, Tconcrete());
      const int n = (int)std::floor(f.L / 3.4);
      for (int k = 0; k < n; k++) {
        const double u = (f.L / n) * (k + 0.5);
        for (double y = top - 3; y > ground((pt)(f, u, 0)) + 0.5; y -= 3.4) (panel)(out, f, u - 0.7, u + 0.7, -0.36, y - 1.6, y, GLASS);
      }
    }
    geo::capPolygon(out, annex, top, PAVING, Tconcrete());
    const Ring lawn = (clip)((clip)(annex, M, -cut - 3, false), M, -deepest + 3, true);
    if (lawn.size() >= 3) geo::capPolygon(out, lawn, top + 0.12, GRASS, Tfoliage());
  }
}

}  // namespace fm_ts

inline bool hasFairmont(const std::string& k) { return k == "fairmontHotel"; }
inline bool buildFairmont(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "fairmontHotel") { fm_ts::fairmontHotel(out, fit); return true; }
  return false;
}

}  // namespace spa
}  // namespace geo
