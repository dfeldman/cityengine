// landmarks/sf/showpieces/hunter-dulin.ts — hunterDulinBuilding (lmSPb). Line by line; `// hunter-dulin.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace spb {
namespace hunter_dulin_ts {

// hunter-dulin.ts:32
constexpr double FIXED_ = 0;
inline double Tterra() { return surfaceTag("terracotta"); }
inline double Tgranite() { return surfaceTag("granite"); }
inline double Ttile() { return surfaceTag("tile"); }
inline double Tcopper() { return surfaceTag("copper"); }
// hunter-dulin.ts:36
inline const Rgb TERRA{0.8, 0.7, 0.6};
inline const Rgb SPAN{0.7, 0.6, 0.5};
inline const Rgb TRIM{0.86, 0.79, 0.69};
inline const Rgb BASE_C{0.79, 0.7, 0.6};
inline const Rgb JOINT{0.6, 0.53, 0.44};
inline const Rgb SHADE{0.45, 0.39, 0.33};
inline const Rgb GLASS{0.16, 0.18, 0.21};
inline const Rgb DOOR{0.11, 0.11, 0.12};
inline const Rgb ROOF{0.28, 0.19, 0.18};
inline const Rgb COPPER{0.36, 0.56, 0.48};
inline const Rgb FLAT{0.5, 0.47, 0.44};

// hunter-dulin.ts:50
constexpr double ARCH = 8.4;
constexpr double BASE = 12.6;
inline double top(double k) { return BASE + 3.6 * (k - 3); }
inline const double SHAFT = top(18);
inline const double EAVE_E = top(22);
inline const double EAVE_W = top(21);
inline const double LINK = top(23);
constexpr double RISE_E = 12.4;
constexpr double RISE_W = 10;

// hunter-dulin.ts:62
struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline Fr frame(const P2& a, const P2& b, double nx, double nz) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  return {a.x, a.z, (b.x - a.x) / L, (b.z - a.z) / L, nx, nz, L};
}
inline V3 P(const Fr& f, double u, double o, double y) { return {f.ox + f.tx * u + f.nx * o, y, f.oz + f.tz * u + f.nz * o}; }
inline P2 pt(const Fr& f, double u, double o) { return {f.ox + f.tx * u + f.nx * o, f.oz + f.tz * u + f.nz * o}; }

// hunter-dulin.ts:71
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
// hunter-dulin.ts:75
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c,
                 double tag = FIXED_, bool lid = true, bool back = false, bool under = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  if (lid) out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (back) out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, V3{-f.nx, 0, -f.nz}, UV, c, tag);
  if (under) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}

// hunter-dulin.ts:87
inline std::vector<std::array<double, 2>> semi(double u0, double u1, double spring, int seg) {
  const double r = (u1 - u0) / 2;
  std::vector<std::array<double, 2>> pts;
  for (int i = 0; i <= seg; i++) {
    const double a = ((double)i / seg) * (M_PI / 2);
    pts.push_back({u0 + r - r * jsCos(a), spring + r * jsSin(a)});
  }
  return pts;
}
// hunter-dulin.ts:97
inline void roundPanel(MeshBuilder& out, const Fr& f, double u0, double u1, double y0, double spring, double o, const Rgb& c, int seg = 3, double tag = FIXED_) {
  if (spring > y0) panel(out, f, u0, u1, o, y0, spring, c, tag);
  const auto L = semi(u0, u1, spring, seg);
  const double m = (u0 + u1) / 2;
  for (double s : {1.0, -1.0}) {
    for (int i = 0; i < seg; i++) {
      const double A = s > 0 ? L[i][0] : 2 * m - L[i][0];
      const double B = s > 0 ? L[i + 1][0] : 2 * m - L[i + 1][0];
      out.quad({P(f, A, o, L[i][1]), P(f, B, o, L[i + 1][1]), P(f, m, o, L[i + 1][1]), P(f, m, o, spring)}, V3{f.nx, 0, f.nz}, UV, c, tag);
    }
  }
}
// hunter-dulin.ts:110
inline void roundHead(MeshBuilder& out, const Fr& f, double u0, double u1, double spring, double yTop, double o, const Rgb& c, int seg = 3) {
  const auto L = semi(u0, u1, spring, seg);
  const double m = (u0 + u1) / 2;
  for (double s : {1.0, -1.0}) {
    for (int i = 0; i < seg; i++) {
      const double A = s > 0 ? L[i][0] : 2 * m - L[i][0];
      const double B = s > 0 ? L[i + 1][0] : 2 * m - L[i + 1][0];
      out.quad({P(f, A, o, L[i][1]), P(f, B, o, L[i + 1][1]), P(f, B, o, yTop), P(f, A, o, yTop)}, V3{f.nx, 0, f.nz}, UV, c, Tterra());
    }
  }
}
// hunter-dulin.ts:122
inline void tri(MeshBuilder& out, const Fr& f, std::array<double, 2> a, std::array<double, 2> b, std::array<double, 2> c, double o, const Rgb& col, double tag = FIXED_) {
  out.quad({P(f, a[0], o, a[1]), P(f, b[0], o, b[1]), P(f, c[0], o, c[1]), P(f, c[0], o, c[1])}, V3{f.nx, 0, f.nz}, UV, col, tag);
}

// hunter-dulin.ts:127
inline void pinnacle(MeshBuilder& out, const P2& at, double y0, double h, double w) {
  const double r = w * 0.7071;
  prism(out, at.x, at.z, y0, y0 + h * 0.45, r, 4, TRIM, Tterra(), r, false);
  prism(out, at.x, at.z, y0 + h * 0.45, y0 + h, r * 1.1, 4, COPPER, Tcopper(), 0, false);
}
// hunter-dulin.ts:133
inline void turret(MeshBuilder& out, const P2& at, double y0, double y1, double r) {
  prism(out, at.x, at.z, y0 - 1.2, y0, r * 0.4, 8, TRIM, Tterra(), r, false);
  prism(out, at.x, at.z, y0, y1, r, 8, TERRA, Tterra(), r, false);
  prism(out, at.x, at.z, y1, y1 + 0.35, r * 1.15, 8, TRIM, Tterra(), r * 1.15, false);
  prism(out, at.x, at.z, y1 + 0.35, y1 + r * 3.6, r * 1.1, 8, COPPER, Tcopper(), 0, false);
  prism(out, at.x, at.z, y1 + r * 3.6, y1 + r * 3.6 + 1.6, 0.06, 4, COPPER, Tcopper(), 0.02, false);
}

// hunter-dulin.ts:143
struct Dress {
  double y0, y1;
  bool street = false;
  bool lancets = false;
  bool corbel = false;
  double bay = 5.5;
};

constexpr double R = 0.4;

// hunter-dulin.ts:159
inline std::vector<double> floorTops(double y0, double y1) {
  std::vector<double> ys{4.2, ARCH, BASE};
  for (int k = 4; top(k) < y1 + 0.1; k++) ys.push_back(top(k));
  std::vector<double> r;
  for (double y : ys) if (y > y0 + 0.5 && y < y1 - 0.5) r.push_back(y);
  return r;
}

inline void streetBase(MeshBuilder& out, const Fr& f, double n, double b, double drop);
inline void corbelTable(MeshBuilder& out, const Fr& f, double y);

// hunter-dulin.ts:170
inline void dress(MeshBuilder& out, const Fr& f, const Dress& d, double drop) {
  const double L = f.L;
  const bool street = d.street;
  const double y0 = d.y0 <= 0.01 ? -drop : d.y0;
  const double wallFrom = street ? BASE : y0;
  const double n = std::max(1.0, jsRound(L / d.bay));
  const double b = L / n;
  const double pw = std::min(1.3, b * 0.24);
  panel(out, f, 0, L, -R, wallFrom, d.y1, GLASS);
  if (d.y0 > 0.01) slab(out, f, 0, L, -R, 0, y0, y0 + 0.4, SPAN, Tterra(), true);
  const double lanTop = top(20);
  const bool lancets = d.lancets && d.y0 < top(19) && d.y1 > lanTop;
  for (double y : floorTops(wallFrom, d.y1)) {
    if (lancets && std::abs(y - top(19)) < 0.1) continue;
    if (lancets && std::abs(y - lanTop) < 0.1) {
      for (int i = 0; i < n; i++) {
        const double u0 = i * b + pw / 2;
        const double u1 = (i + 1) * b - pw / 2;
        const double m = (u0 + u1) / 2;
        roundHead(out, f, u0, m - 0.32, lanTop - 0.45 - (m - 0.32 - u0) / 2, lanTop + 1.05, -0.22, TRIM, 3);
        roundHead(out, f, m + 0.32, u1, lanTop - 0.45 - (u1 - m - 0.32) / 2, lanTop + 1.05, -0.22, TRIM, 3);
      }
      continue;
    }
    panel(out, f, 0, L, -0.25, y - 0.75, y + 1.05, SPAN, Tterra());
  }
  for (int i = 0; i < n; i++) {
    const double m = (i + 0.5) * b;
    panel(out, f, m - 0.32, m + 0.32, -0.2, wallFrom, d.y1, TERRA, Tterra());
  }
  for (int i = 0; i <= n; i++) {
    const bool end = i == 0 || i == n;
    const double half = end ? pw * 0.8 : pw / 2;
    slab(out, f, std::max(0.0, i * b - half), std::min(L, i * b + half), -R, 0, wallFrom, d.y1, TERRA, Tterra(), false);
  }
  if (street) streetBase(out, f, n, b, drop);
  else if (d.y0 <= 0.01) slab(out, f, 0, L, -R, 0.12, y0, 0.9, BASE_C, Tgranite(), true);
  if (d.corbel) corbelTable(out, f, d.y1);
}

// hunter-dulin.ts:213
inline void streetBase(MeshBuilder& out, const Fr& f, double n, double b, double drop) {
  const double L = f.L;
  slab(out, f, 0, L, -R, 0.3, -drop, BASE, BASE_C, Tterra(), false);
  for (double y = 0.9; y < ARCH; y += 1.05) panel(out, f, 0, L, 0.305, y, y + 0.07, JOINT, Tterra());
  slab(out, f, -0.1, L + 0.1, -R, 0.42, -drop, 0.7, Rgb{0.66, 0.62, 0.56}, Tgranite(), true);
  for (int i = 0; i < n; i++) {
    const double m = (i + 0.5) * b;
    const double w = std::min(4.2, b * 0.62);
    const double spring = ARCH - 0.5 - w / 2;
    roundPanel(out, f, m - w / 2 - 0.35, m + w / 2 + 0.35, 0, spring, 0.315, TRIM, 4, Tterra());
    roundPanel(out, f, m - w / 2, m + w / 2, 0, spring, 0.33, DOOR, 4);
    panel(out, f, m - w / 2, m + w / 2, 0.335, 3.4, 3.65, Rgb{0.42, 0.36, 0.26});
    for (double s : {-1.0, 1.0}) panel(out, f, m + s * 0.25, m + s * (0.25 + w * 0.36), 0.31, ARCH + 0.9, BASE - 1.0, GLASS);
  }
  slab(out, f, -0.15, L + 0.15, -R, 0.6, BASE - 0.15, BASE + 0.5, TRIM, Tterra(), true, false, true);
  panel(out, f, 0, L, 0.31, BASE - 0.55, BASE - 0.15, SHADE);
  slab(out, f, -0.1, L + 0.1, -R, 0.45, ARCH - 0.2, ARCH + 0.15, TRIM, Tterra(), true, false, true);
}

// hunter-dulin.ts:236
inline void corbelTable(MeshBuilder& out, const Fr& f, double y) {
  const double L = f.L;
  const double k = std::max(4.0, jsRound(L / 1.6));
  const double s = L / k;
  slab(out, f, 0, L, -R, 0.35, y - 1.6, y, TERRA, Tterra(), false, false, true);
  for (int i = 0; i < k; i++) roundPanel(out, f, i * s + 0.25, (i + 1) * s - 0.25, y - 1.5, y - 1.0 - (s - 0.5) / 2, 0.36, SHADE, 2);
  slab(out, f, -0.2, L + 0.2, -R, 0.6, y, y + 0.4, TRIM, Tterra(), true, false, true);
  slab(out, f, 0, L, -0.1, 0.3, y + 0.4, y + 1.5, TERRA, Tterra(), false, true);
  slab(out, f, -0.1, L + 0.1, -0.2, 0.4, y + 1.5, y + 1.75, TRIM, Tterra(), true, false, true);
}

// hunter-dulin.ts:248
inline void cresting(MeshBuilder& out, const Fr& f, double y, double h) {
  const double L = f.L;
  slab(out, f, -0.05, L + 0.05, -0.08, 0.08, y + h - 0.12, y + h, COPPER, Tcopper(), true, true);
  const double k = std::max(2.0, jsRound(L / 1.4));
  for (int i = 0; i <= k; i++) {
    const double u = (i / k) * L;
    slab(out, f, u - 0.05, u + 0.05, -0.05, 0.05, y, y + h + (i % 2 ? 0 : 0.45), COPPER, Tcopper(), true);
  }
}

// hunter-dulin.ts:264
inline void chateau(MeshBuilder& out, const std::vector<P2>& c, double y0, double rise, double flat) {
  const double cx = (c[0].x + c[2].x) / 2;
  const double cz = (c[0].z + c[2].z) / 2;
  const double a = jsHypot({c[1].x - c[0].x, c[1].z - c[0].z});
  const double bb = jsHypot({c[2].x - c[1].x, c[2].z - c[1].z});
  const double inset = std::min(a, bb) / 2 - flat;
  std::vector<P2> inner;
  for (const P2& p : c) {
    const double dx = cx - p.x;
    const double dz = cz - p.z;
    const double ex = (c[1].x - c[0].x) / a;
    const double ez = (c[1].z - c[0].z) / a;
    const double fx = (c[2].x - c[1].x) / bb;
    const double fz = (c[2].z - c[1].z) / bb;
    const double s1 = jsSign(dx * ex + dz * ez);
    const double s2 = jsSign(dx * fx + dz * fz);
    inner.push_back({p.x + ex * inset * s1 + fx * inset * s2, p.z + ez * inset * s1 + fz * inset * s2});
  }
  const double y1 = y0 + rise;
  for (int i = 0; i < 4; i++) {
    const P2 p = c[i];
    const P2 q = c[(i + 1) % 4];
    const double mx = (p.x + q.x) / 2 - cx;
    const double mz = (p.z + q.z) / 2 - cz;
    const double ex = q.x - p.x;
    const double ez = q.z - p.z;
    double nx = ez;
    double nz = -ex;
    if (nx * mx + nz * mz < 0) { nx = -nx; nz = -nz; }
    const double nl = jsHypot({nx, nz});
    const double h = jsHypot({rise, inset});
    const V3 n{(nx / nl) * (rise / h), inset / h, (nz / nl) * (rise / h)};
    out.quad({V3{p.x, y0, p.z}, V3{q.x, y0, q.z}, V3{inner[(i + 1) % 4].x, y1, inner[(i + 1) % 4].z}, V3{inner[i].x, y1, inner[i].z}}, n, UV, ROOF, Ttile());
  }
  out.quad({V3{inner[0].x, y1, inner[0].z}, V3{inner[1].x, y1, inner[1].z}, V3{inner[2].x, y1, inner[2].z}, V3{inner[3].x, y1, inner[3].z}}, V3{0, 1, 0}, UV, FLAT, Ttile());
  for (int i = 0; i < 4; i++) {
    const P2 p = inner[i];
    const P2 q = inner[(i + 1) % 4];
    const double mx = (p.x + q.x) / 2 - cx;
    const double mz = (p.z + q.z) / 2 - cz;
    const double L = jsOr1(jsHypot({q.x - p.x, q.z - p.z}));
    double nx = (q.z - p.z) / L;
    double nz = -(q.x - p.x) / L;
    if (nx * mx + nz * mz < 0) { nx = -nx; nz = -nz; }
    cresting(out, frame(p, q, nx, nz), y1, 1.1);
    prism(out, p.x, p.z, y1, y1 + 1.6, 0.32, 4, COPPER, Tcopper(), 0.22, true);
    prism(out, p.x, p.z, y1 + 1.6, y1 + 4.8, 0.24, 4, COPPER, Tcopper(), 0, false);
  }
}

// hunter-dulin.ts:320
inline void wallDormer(MeshBuilder& out, const Fr& f, double m, double w, double eave, double h, double g) {
  const double u0 = m - w / 2;
  const double u1 = m + w / 2;
  slab(out, f, u0, u1, -3.2, 0.15, eave - 0.3, eave + h, TERRA, Tterra(), false, false);
  tri(out, f, {u0, eave + h}, {u1, eave + h}, {m, eave + h + g}, 0.15, TERRA, Tterra());
  const double bnx = -f.nx, bnz = -f.nz;
  out.quad({P(f, u0, -3.2, eave + h), P(f, u1, -3.2, eave + h), P(f, m, -3.2, eave + h + g), P(f, m, -3.2, eave + h + g)},
           V3{bnx, 0, bnz}, UV, TERRA, Tterra());
  for (double s : {-1.0, 1.0}) {
    const double ue = s < 0 ? u0 - 0.25 : u1 + 0.25;
    const double nh = jsHypot({g, w / 2});
    V3 n{0, (w / 2) / nh, 0};
    const double tilt = (g / nh) * s;
    n[0] = f.tx * tilt;
    n[2] = f.tz * tilt;
    out.quad({P(f, ue, 0.35, eave + h - 0.15), P(f, m, 0.35, eave + h + g + 0.2), P(f, m, -3.4, eave + h + g + 0.2), P(f, ue, -3.4, eave + h - 0.15)},
             n, UV, ROOF, Ttile());
  }
  const double ww = std::min(1.5, w * 0.24);
  roundPanel(out, f, m - 0.2 - ww, m - 0.2, eave + 0.6, eave + h - 0.9 - ww / 2, 0.17, GLASS, 2);
  roundPanel(out, f, m + 0.2, m + 0.2 + ww, eave + 0.6, eave + h - 0.9 - ww / 2, 0.17, GLASS, 2);
  roundPanel(out, f, m - 0.5, m + 0.5, eave + h + 0.6, eave + h + g * 0.45, 0.17, GLASS, 2);
  slab(out, f, u0 - 0.15, u1 + 0.15, -0.1, 0.35, eave + h - 0.35, eave + h, TRIM, Tterra(), true, false, true);
  const P2 tip = pt(f, m, 0);
  prism(out, tip.x, tip.z, eave + h + g, eave + h + g + 2.6, 0.2, 4, COPPER, Tcopper(), 0, false);
  (pinnacle)(out, pt(f, u0 - 0.1, 0.1), eave + h - 0.2, 2.6, 0.5);
  (pinnacle)(out, pt(f, u1 + 0.1, 0.1), eave + h - 0.2, 2.6, 0.5);
}

// hunter-dulin.ts:352
inline void slopeDormer(MeshBuilder& out, const Fr& f, double m, double eave, double rise, double inset) {
  const double k = rise / inset;
  const double o0 = -1.2;
  const double yb = eave + 1.2 * k;
  const double w = 1.0;
  const double h = 2.0;
  const double back = -1.2 - std::min(3.0, (h + 0.8) / k + 0.5);
  slab(out, f, m - w, m + w, back, o0, yb - 0.5, yb + h, COPPER, Tcopper(), false);
  panel(out, f, m - w + 0.3, m + w - 0.3, o0 + 0.01, yb, yb + h - 0.3, GLASS);
  tri(out, f, {m - w - 0.15, yb + h}, {m + w + 0.15, yb + h}, {m, yb + h + 1.3}, o0, COPPER, Tcopper());
  for (double s : {-1.0, 1.0}) {
    const double ue = m + s * (w + 0.15);
    const double nh = jsHypot({1.3, w});
    const V3 n{f.tx * (1.3 / nh) * s, w / nh, f.tz * (1.3 / nh) * s};
    out.quad({P(f, ue, o0 + 0.1, yb + h), P(f, m, o0 + 0.1, yb + h + 1.3), P(f, m, back, yb + h + 1.3), P(f, ue, back, yb + h)}, n, UV, COPPER, Tcopper());
  }
}

struct Walls { Fr sutter, east, north, west; };

// hunter-dulin.ts:372
inline void hunterDulinBuilding(MeshBuilder& out, const Fit& fit) {
  const std::vector<P2> ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : std::vector<P2>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  const double W = x1 - x0;
  const double D = z1 - z0;
  auto at = [&](double u, double d) -> P2 { return {x1 - u, z1 - d}; };
  auto walls = [&](double u0, double u1, double d0, double d1) -> Walls {
    return {frame(at(u0, d0), at(u1, d0), 0, 1), frame(at(u1, d0), at(u1, d1), -1, 0), frame(at(u1, d1), at(u0, d1), 0, -1), frame(at(u0, d1), at(u0, d0), 1, 0)};
  };
  auto corners = [&](double u0, double u1, double d0, double d1) -> std::vector<P2> { return {at(u0, d0), at(u1, d0), at(u1, d1), at(u0, d1)}; };
  auto lid = [&](const std::vector<P2>& c, double y) {
    out.quad({V3{c[0].x, y, c[0].z}, V3{c[1].x, y, c[1].z}, V3{c[2].x, y, c[2].z}, V3{c[3].x, y, c[3].z}}, V3{0, 1, 0}, UV, FLAT, Tterra());
  };
  auto truthy = [](double v) { return v != 0 && !std::isnan(v); };

  // hunter-dulin.ts:395
  const P2 door = at(W * 0.45, -2);
  const double drop = fit.groundAt ? std::max(0.0, std::min(6.0, fit.groundAt(door.x, door.z))) : 0;
  const size_t v0 = out.positions.size();

  // hunter-dulin.ts:400
  const Walls S = walls(0, W, 0, D);
  dress(out, S.sutter, {0, SHAFT, true, false, true}, drop);
  dress(out, S.east, {0, SHAFT, true, false, true}, drop);
  dress(out, S.north, {0, SHAFT, false, false, true}, drop);
  dress(out, S.west, {0, SHAFT, false, false, true}, drop);
  lid(corners(0, W, 0, D), SHAFT + 0.4);
  const double ud[4][2] = {{0, 0}, {W, 0}, {W, D}, {0, D}};
  for (const auto& q : ud) {
    const double u = q[0], d = q[1];
    (turret)(out, at(u + (truthy(u) ? -0.2 : 0.2), d + (truthy(d) ? -0.2 : 0.2)), SHAFT - 2.2, SHAFT + 2.2, 0.85);
  }

  // hunter-dulin.ts:411
  const double sb = 1.6;
  const double PE = std::min(18.0, W * 0.36);
  const double PW = std::min(14.0, W * 0.28);
  const double eu0 = W - sb - PE;
  const double eu1 = W - sb;
  const Walls E = walls(eu0, eu1, sb, D - sb);
  const double wu0 = sb;
  const double wu1 = sb + PW;
  const double wd0 = sb + 1.4;
  const double wd1 = D - sb - 1.4;
  const Walls Wp = walls(wu0, wu1, wd0, wd1);
  const double lu0 = wu1;
  const double lu1 = eu0;
  const double ld0 = sb + 3.4;
  const double ld1 = D - sb - 3.4;
  const Walls Lk = walls(lu0, lu1, ld0, ld1);

  // hunter-dulin.ts:429
  {
    const std::pair<Fr, bool> fs[4] = {{E.sutter, true}, {E.east, true}, {E.north, false}, {E.west, false}};
    for (const auto& [f, lan] : fs) {
      Dress d{SHAFT, EAVE_E};
      d.lancets = lan;
      d.bay = 4.6;
      dress(out, f, d, drop);
      slab(out, f, -0.2, f.L + 0.2, -R, 0.55, EAVE_E - 0.6, EAVE_E, TRIM, Tterra(), false, false, true);
    }
  }
  (chateau)(out, corners(eu0 - 0.6, eu1 + 0.6, sb - 0.6, D - sb + 0.6), EAVE_E, RISE_E, 1.6);
  wallDormer(out, E.sutter, E.sutter.L / 2, std::min(8.0, E.sutter.L * 0.46), EAVE_E, 4, 6.5);
  wallDormer(out, E.east, E.east.L / 2, 8.5, EAVE_E, 4, 6.5);
  const double inE = std::min(PE, D - 2 * sb) / 2 + 0.6 - 1.6;
  for (double m : {0.3, 0.7}) slopeDormer(out, E.north, E.north.L * m, EAVE_E, RISE_E, inE);
  for (double m : {0.22, 0.78}) slopeDormer(out, E.east, E.east.L * m, EAVE_E, RISE_E, inE);
  {
    const double c4[4][2] = {{eu0, sb}, {eu1, sb}, {eu1, D - sb}, {eu0, D - sb}};
    for (const auto& q : c4) (pinnacle)(out, at(q[0], q[1]), EAVE_E, 4.2, 0.9);
  }

  // hunter-dulin.ts:442
  {
    const std::pair<Fr, bool> fs[4] = {{Wp.sutter, true}, {Wp.east, false}, {Wp.north, false}, {Wp.west, true}};
    for (const auto& [f, lan] : fs) {
      Dress d{SHAFT, EAVE_W};
      d.lancets = lan;
      d.bay = 4.6;
      dress(out, f, d, drop);
      slab(out, f, -0.2, f.L + 0.2, -R, 0.55, EAVE_W - 0.6, EAVE_W, TRIM, Tterra(), false, false, true);
    }
  }
  (chateau)(out, corners(wu0 - 0.6, wu1 + 0.6, wd0 - 0.6, wd1 + 0.6), EAVE_W, RISE_W, 1.4);
  wallDormer(out, Wp.sutter, Wp.sutter.L / 2, std::min(7.0, Wp.sutter.L * 0.5), EAVE_W, 3.6, 5);
  wallDormer(out, Wp.west, Wp.west.L / 2, 7.5, EAVE_W, 3.6, 5);
  const double inW = std::min(PW, wd1 - wd0) / 2 + 0.6 - 1.4;
  for (double m : {0.3, 0.7}) slopeDormer(out, Wp.north, Wp.north.L * m, EAVE_W, RISE_W, inW);
  {
    const double c4[4][2] = {{wu0, wd0}, {wu1, wd0}, {wu1, wd1}, {wu0, wd1}};
    for (const auto& q : c4) (pinnacle)(out, at(q[0], q[1]), EAVE_W, 3.8, 0.85);
  }

  // hunter-dulin.ts:454
  for (const Fr& f : {Lk.sutter, Lk.north}) {
    Dress d{SHAFT, LINK};
    d.bay = 4.4;
    dress(out, f, d, drop);
    slab(out, f, -0.2, f.L + 0.2, -R, 0.45, LINK - 0.5, LINK, TRIM, Tterra(), false, false, true);
    slab(out, f, 0, f.L, -0.3, 0.1, LINK, LINK + 0.9, TERRA, Tterra(), true, true);
    cresting(out, f, LINK + 0.9, 1.0);
  }
  for (const Fr& f : {Lk.east, Lk.west}) panel(out, f, 0, f.L, 0, SHAFT, LINK + 0.9, TERRA, Tterra());
  lid(corners(lu0, lu1, ld0, ld1), LINK + 0.1);
  const P2 pc = at((lu0 + lu1) / 2, (ld0 + ld1) / 2);
  prism(out, pc.x, pc.z, LINK, LINK + 3.2, 2.2, 4, TERRA, Tterra(), 2.2, true);
  prism(out, pc.x, pc.z, LINK + 3.2, LINK + 13, 0.08, 6, Rgb{0.86, 0.86, 0.84}, FIXED_, 0.05, false);

  if (drop > 0) for (size_t k = v0 + 1; k < out.positions.size(); k += 3) out.positions[k] += drop;
}

}  // namespace hunter_dulin_ts
}  // namespace spb
}  // namespace geo
