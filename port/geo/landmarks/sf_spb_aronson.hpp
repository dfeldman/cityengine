// landmarks/sf/showpieces/aronson.ts — b2_prewarOffice_112878589, the Aronson Building (lmSPb). Line by line; `// aronson.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "sf_lmt9_common.hpp"
#include "sf_lmt2_common.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace spb {
namespace aronson_ts {

// aronson.ts:35
constexpr double FIXED_ = 0;
inline double Tbrick() { return surfaceTag("brick"); }
inline double Tterra() { return surfaceTag("terracotta"); }
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline double Tstucco() { return surfaceTag("stucco"); }

// aronson.ts:39
inline const Rgb BUFF{0.8, 0.64, 0.47};
inline const Rgb PIER{0.83, 0.67, 0.49};
inline const Rgb TRIM{0.84, 0.74, 0.58};
inline const Rgb CARVE{0.66, 0.5, 0.33};
inline const Rgb SHADE{0.5, 0.38, 0.26};
inline const Rgb BASE{0.58, 0.6, 0.55};
inline const Rgb BASE_TRIM{0.64, 0.66, 0.61};
inline const Rgb JOINT{0.46, 0.48, 0.44};
inline const Rgb COMMON{0.6, 0.39, 0.28};
inline const Rgb COPING{0.66, 0.5, 0.38};
inline const Rgb GLASS{0.16, 0.18, 0.21};
inline const Rgb SHOP{0.12, 0.13, 0.14};
inline const Rgb SASH{0.84, 0.82, 0.76};
inline const Rgb DOOR{0.2, 0.17, 0.14};
inline const Rgb ROOF{0.5, 0.5, 0.49};

// aronson.ts:58
struct Ys { double ground, s2, belt, s3, bc0, bc1, shaft, storey, s9, band0, band1, attic0, attic1, frieze, mod, corona, top, rear; };
inline const Ys Y0{5.6, 6.1, 9.9, 10.3, 13.6, 14.7, 14.7, 4.05, 34.95, 40.2, 40.75, 41.3, 43.1, 44.1, 44.9, 45.6, 46.5, 46.9};
inline Ys Y = Y0;

// aronson.ts:82
struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline Fr frameOf(const P2& a, const P2& b) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {a.x, a.z, tx, tz, tz, -tx, L};
}
inline V3 P(const Fr& f, double u, double o, double y) { return {f.ox + f.tx * u + f.nx * o, y, f.oz + f.tz * u + f.nz * o}; }
inline P2 pt(const Fr& f, double u, double o) { return {f.ox + f.tx * u + f.nx * o, f.oz + f.tz * u + f.nz * o}; }
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// aronson.ts:95
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
// aronson.ts:104
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
// aronson.ts:108
inline void archField(MeshBuilder& out, const Fr& f, double u, double o, double y0, double y1, double w, const Rgb& c, int seg = 8, double tag = FIXED_) {
  const double r = w / 2;
  const double spring = y1 - r;
  if (spring > y0) panel(out, f, u - r, u + r, o, y0, spring, c, tag);
  for (int i = 0; i < seg; i += 2) {
    auto a = [&](int k) { return M_PI - ((double)(i + k) / seg) * M_PI; };
    out.quad({P(f, u, o, spring), P(f, u + jsCos(a(0)) * r, o, spring + jsSin(a(0)) * r),
              P(f, u + jsCos(a(1)) * r, o, spring + jsSin(a(1)) * r), P(f, u + jsCos(a(2)) * r, o, spring + jsSin(a(2)) * r)},
             V3{f.nx, 0, f.nz}, UV, c, tag);
  }
}
// aronson.ts:121
inline void archivolt(MeshBuilder& out, const Fr& f, double u, double spring, double r, double w, double o, const Rgb& c, int seg = 8) {
  const double R = r + w;
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    const double c0 = jsCos(a0), s0 = jsSin(a0), c1 = jsCos(a1), s1 = jsSin(a1);
    out.quad({P(f, u + c0 * r, o, spring + s0 * r), P(f, u + c1 * r, o, spring + s1 * r), P(f, u + c1 * R, o, spring + s1 * R), P(f, u + c0 * R, o, spring + s0 * R)},
             V3{f.nx, 0, f.nz}, UV, c, Tterra());
    const double am = (a0 + a1) / 2;
    out.quad({P(f, u + c0 * r, 0, spring + s0 * r), P(f, u + c1 * r, 0, spring + s1 * r), P(f, u + c1 * r, o, spring + s1 * r), P(f, u + c0 * r, o, spring + s0 * r)},
             V3{-jsCos(am) * f.tx, -jsSin(am), -jsCos(am) * f.tz}, UV, SHADE, Tterra());
  }
}

// aronson.ts:139
inline void windowAt(MeshBuilder& out, const Fr& f, double u, double w, double y0, double y1, bool sill) {
  panel(out, f, u - w / 2, u + w / 2, 0.03, y0, y1, GLASS);
  const double m = y0 + (y1 - y0) * 0.55;
  panel(out, f, u - w / 2, u + w / 2, 0.05, m - 0.05, m + 0.05, SASH);
  if (sill) slab(out, f, u - w / 2 - 0.1, u + w / 2 + 0.1, 0, 0.12, y0 - 0.14, y0, TRIM, Tterra());
}
// aronson.ts:147
inline void pairAt(MeshBuilder& out, const Fr& f, double u, double bw, double y0, double y1, bool sill) {
  const double gap = 0.45;
  const double w = std::min(1.9, (bw - 0.7 - gap) / 2);
  windowAt(out, f, u - gap / 2 - w / 2, w, y0, y1, false);
  windowAt(out, f, u + gap / 2 + w / 2, w, y0, y1, false);
  if (sill) slab(out, f, u - gap / 2 - w - 0.12, u + gap / 2 + w + 0.12, 0, 0.12, y0 - 0.14, y0, TRIM, Tterra());
}

// aronson.ts:156
struct Layout { std::vector<double> cs; double bw, cp, ip; };
inline Layout layout(double L) {
  const double cp = std::min(2.4, L * 0.08);
  const double ip = 1.7;
  const double n = std::max(1.0, jsRound((L - 2 * cp + ip) / 6.3));
  const double bw = (L - 2 * cp - (n - 1) * ip) / n;
  std::vector<double> cs;
  for (int k = 0; k < n; k++) cs.push_back(cp + bw / 2 + k * (bw + ip));
  return {cs, bw, cp, ip};
}

// aronson.ts:170
inline void front(MeshBuilder& out, const Fr& f, double ext0, double ext1, int door) {
  const double L = f.L;
  const Layout lay = (layout)(L);
  const std::vector<double>& cs = lay.cs;
  const double bw = lay.bw, cp = lay.cp;
  const double below = -1.2;
  panel(out, f, 0, L, 0, below, Y.bc1, BASE, Tgranite());
  panel(out, f, 0, L, 0, Y.bc1, Y.frieze, BUFF, Tbrick());
  std::vector<std::array<double, 2>> piers{{-ext0, cp}};
  for (size_t k = 0; k + 1 < cs.size(); k++) piers.push_back({cs[k] + bw / 2, cs[k + 1] - bw / 2});
  piers.push_back({L - cp, L + ext1});
  for (const auto& pr : piers) {
    const double u0 = pr[0], u1 = pr[1];
    slab(out, f, u0, u1, 0, 0.25, below, Y.bc0, BASE, Tgranite());
    for (double y = 1.2; y < Y.bc0 - 0.3; y += 1.1) panel(out, f, u0, u1, 0.26, y - 0.03, y + 0.03, JOINT);
    slab(out, f, u0, u1, 0, 0.2, Y.bc1, Y.band0, PIER, Tbrick());
    const double r = bw / 2;
    const double spring = Y.band0 - 0.35 - r - 0.4;
    slab(out, f, u0 - 0.05, u1 + 0.05, 0, 0.3, spring - 0.35, spring, TRIM, Tterra());
  }
  // aronson.ts:192
  slab(out, f, -ext0, L + ext1, 0, 0.32, below, 0.45, JOINT, Tgranite());
  for (size_t k = 0; k < cs.size(); k++) {
    const double u = cs[k];
    if ((int)k == door) {
      archField(out, f, u, 0.02, 0.3, Y.ground - 0.1, std::min(3.4, bw - 0.4), BASE_TRIM, 8, Tgranite());
      archField(out, f, u, 0.04, 0.3, Y.ground - 0.5, std::min(2.6, bw - 1.2), DOOR, 8);
      panel(out, f, u - 1.3, u + 1.3, 0.06, 3.3, 3.42, BASE_TRIM);
      slab(out, f, u - 0.3, u + 0.3, 0, 0.2, Y.ground - 0.6, Y.ground + 0.1, BASE_TRIM, Tgranite());
    } else {
      panel(out, f, u - bw / 2, u + bw / 2, 0.02, 0.45, Y.ground - 0.6, SHOP);
      panel(out, f, u - bw / 2, u + bw / 2, 0.04, Y.ground - 1.6, Y.ground - 1.5, BASE_TRIM);
      const P2 c = pt(f, u, 0.15);
      prism(out, c.x, c.z, 0.45, Y.ground - 0.6, 0.2, 8, BASE_TRIM, Tgranite(), 0.2, false);
    }
    pairAt(out, f, u, bw, Y.s2 + 0.5, Y.belt - 0.35, false);
    pairAt(out, f, u, bw, Y.s3 + 0.35, Y.bc0 - 0.35, false);
  }
  slab(out, f, -ext0, L + ext1, 0, 0.35, Y.ground - 0.15, Y.s2, BASE_TRIM, Tgranite());
  slab(out, f, -ext0, L + ext1, 0, 0.32, Y.belt, Y.s3, BASE_TRIM, Tgranite());
  slab(out, f, -ext0 - 0.1, L + ext1 + 0.1, 0, 0.35, Y.bc0, Y.bc0 + 0.5, BASE_TRIM, Tgranite());
  for (double u = 0.6; u < L - 0.3; u += 1.4) slab(out, f, u - 0.14, u + 0.14, 0.35, 0.8, Y.bc0 + 0.1, Y.bc0 + 0.6, BASE_TRIM, Tgranite(), true);
  slab(out, f, -ext0 - 0.9, L + ext1 + 0.9, 0, 0.95, Y.bc0 + 0.6, Y.bc1, BASE_TRIM, Tgranite(), true);

  // aronson.ts:219
  for (int s = 0; s < 5; s++) {
    const double y = Y.shaft + s * Y.storey;
    for (double u : cs) pairAt(out, f, u, bw, y + 0.95, y + Y.storey - 0.55, true);
  }
  // aronson.ts:224
  const double r = bw / 2;
  const double crown = Y.band0 - 0.35;
  const double spring = crown - r - 0.4;
  for (double u : cs) {
    archField(out, f, u, 0.01, Y.s9 + 0.4, crown - 0.4, bw, CARVE, 8, Tterra());
    archField(out, f, u, 0.03, Y.s9 + 0.75, spring + r - 0.2, bw - 0.5, GLASS, 8);
    panel(out, f, u - 0.06, u + 0.06, 0.05, Y.s9 + 0.75, spring + r - 0.2, SASH);
    panel(out, f, u - r + 0.25, u + r - 0.25, 0.05, spring - 0.06, spring + 0.06, SASH);
    slab(out, f, u - r - 0.05, u + r + 0.05, 0, 0.14, Y.s9 + 0.6, Y.s9 + 0.75, TRIM, Tterra());
    archivolt(out, f, u, spring, r, 0.45, 0.24, TRIM);
    slab(out, f, u - 0.25, u + 0.25, 0, 0.3, spring + r - 0.05, crown + 0.35, TRIM, Tterra());
  }
  const size_t nc = cs.size();
  for (size_t k = 0; k <= nc; k++) {
    const double u = k == 0 ? cs[0] - r - 0.9 : k == nc ? cs[k - 1] + r + 0.9 : (cs[k - 1] + cs[k]) / 2;
    panel(out, f, u - 0.75, u + 0.75, 0.21, spring + 0.6, crown - 0.1, CARVE, Tterra());
    panel(out, f, u - 0.4, u + 0.4, 0.22, (spring + crown) / 2 + 0.05, (spring + crown) / 2 + 0.85, TRIM, Tterra());
  }
  // aronson.ts:245
  slab(out, f, -ext0 - 0.1, L + ext1 + 0.1, 0, 0.35, Y.band0, Y.band1, TRIM, Tterra());
  for (double u : cs) pairAt(out, f, u, std::min(bw, 3.6), Y.attic0, Y.attic1, true);
  for (size_t k = 0; k <= nc; k++) {
    const double u = k == 0 ? cp / 2 : k == nc ? L - cp / 2 : (cs[k - 1] + cs[k]) / 2;
    panel(out, f, u - 0.8, u + 0.8, 0.04, Y.attic0 - 0.1, Y.attic1 + 0.1, TRIM, Tterra());
    panel(out, f, u - 0.55, u + 0.55, 0.05, Y.attic0 + 0.2, Y.attic1 - 0.2, CARVE, Tterra());
  }
  // aronson.ts:254
  slab(out, f, -ext0 - 0.25, L + ext1 + 0.25, 0, 0.3, Y.frieze, Y.mod, TRIM, Tterra());
  panel(out, f, -ext0 - 0.25, L + ext1 + 0.25, 0.31, Y.mod - 0.35, Y.mod - 0.1, SHADE);
  for (double u = 0.15; u < L + ext1 + 0.1; u += 0.32) panel(out, f, u, u + 0.16, 0.32, Y.mod - 0.35, Y.mod - 0.1, TRIM);
  slab(out, f, -ext0 - 0.4, L + ext1 + 0.4, 0, 0.45, Y.mod, Y.corona, SHADE, Tterra());
  for (double u = 0.3; u < L + ext1; u += 0.85) slab(out, f, u - 0.15, u + 0.15, 0.45, 1.45, Y.mod + 0.15, Y.corona, TRIM, Tterra(), true);
  slab(out, f, -ext0 - 1.55, L + ext1 + 1.55, 0, 1.55, Y.corona, Y.top - 0.25, TRIM, Tterra(), true);
  slab(out, f, -ext0 - 1.65, L + ext1 + 1.65, -0.3, 1.65, Y.top - 0.25, Y.top, TRIM, Tterra(), true);
}

// aronson.ts:264
inline void rear(MeshBuilder& out, const Fr& f) {
  const double L = f.L;
  panel(out, f, 0, L, 0, -1.2, Y.rear, COMMON, Tbrick());
  slab(out, f, -0.1, L + 0.1, -0.3, 0.12, Y.rear, Y.rear + 0.3, COPING, Tstucco());
  slab(out, f, 0, L, 0, 0.15, -1.2, 0.6, JOINT, Tgranite());
  const double n = std::max(1.0, jsRound(L / 7.5));
  const double step = L / n;
  std::vector<double> floors{Y.s2, Y.s3};
  for (int s = 0; s < 5; s++) floors.push_back(Y.shaft + s * Y.storey);
  floors.push_back(Y.s9);
  floors.push_back(Y.attic0 - 0.6);
  for (int k = 0; k < n; k++) {
    const double u = (k + 0.5) * step;
    for (double y : floors) {
      for (double s : {-0.75, 0.75}) panel(out, f, u + s - 0.5, u + s + 0.5, 0.02, y + 0.8, y + 2.9, GLASS);
    }
  }
}

// aronson.ts:332
constexpr int THIRD = 1;

// aronson.ts:282
inline void aronson(MeshBuilder& out, const Fit& fit) {
  const std::vector<P2> raw = fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : std::vector<P2>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  std::vector<P2> rv = raw;
  if (!(area >= 0)) std::reverse(rv.begin(), rv.end());
  const std::vector<P2> ring = lmt9::simplifyRing(rv, 0.6);
  const int n = (int)ring.size();
  // aronson.ts:290
  const double h = (fit.height == 0 || std::isnan(fit.height)) ? 55 : fit.height;
  const double k = std::max(0.9, std::min(1.08, h / 55));
  const Ys& o = Y0;
  Y = {o.ground * k, o.s2 * k, o.belt * k, o.s3 * k, o.bc0 * k, o.bc1 * k, o.shaft * k, o.storey * k, o.s9 * k, o.band0 * k, o.band1 * k,
       o.attic0 * k, o.attic1 * k, o.frieze * k, o.mod * k, o.corona * k, o.top * k, o.rear * k};

  const int mi = lmt2::edgeFacing(ring, 0);
  const int ti = (mi + THIRD + n) % n;
  const size_t v0 = out.positions.size();
  const bool cornerAtEnd = ti == (mi + 1) % n;
  for (int i = 0; i < n; i++) {
    const Fr f = frameOf(ring[i], ring[(i + 1) % n]);
    if (i == mi) {
      front(out, f, cornerAtEnd ? 0 : 0.25, cornerAtEnd ? 0.25 : 0, -1);
    } else if (i == ti) {
      const int bays = (int)(layout)(f.L).cs.size();
      front(out, f, cornerAtEnd ? 0.25 : 0, cornerAtEnd ? 0 : 0.25, cornerAtEnd ? bays - 1 : 0);
    } else rear(out, f);
  }
  capPolygon(out, ring, Y.top - 0.3, ROOF, Tmetal());

  // aronson.ts:311
  double cx = 0;
  double cz = 0;
  for (const P2& p : ring) { cx += p.x; cz += p.z; }
  cx /= n;
  cz /= n;
  const Fr M = frameOf(ring[mi], ring[(mi + 1) % n]);
  const double cu = (cx - M.ox) * M.tx + (cz - M.oz) * M.tz;
  const double co = (cx - M.ox) * M.nx + (cz - M.oz) * M.nz;
  const double back = cornerAtEnd ? -1 : 1;
  slab(out, M, cu + back * 6 - 4, cu + back * 6 + 4, co - 9, co - 3, Y.top - 0.3, Y.top + 3.2, COMMON, Tbrick());
  slab(out, M, cu + back * 6 - 4.1, cu + back * 6 + 4.1, co - 9.1, co - 2.9, Y.top + 3.2, Y.top + 3.4, COPING, Tstucco());
  const P2 fp = pt(M, cornerAtEnd ? M.L - 2.2 : 2.2, -2.2);
  prism(out, fp.x, fp.z, Y.top, Y.top + 9, 0.07, 6, Rgb{0.86, 0.86, 0.84}, Tmetal(), 0.05);
  prism(out, fp.x, fp.z, Y.top + 9, Y.top + 9.25, 0.13, 6, Rgb{0.82, 0.66, 0.3}, FIXED_, 0.05);
  const P2 g = pt(M, cornerAtEnd ? M.L - 1 : 1, 2);
  const double drop = fit.groundAt ? std::max(0.0, std::min(3.0, fit.groundAt(g.x, g.z))) : 0;
  if (drop > 0) for (size_t q = v0 + 1; q < out.positions.size(); q += 3) out.positions[q] += drop;
}

}  // namespace aronson_ts
}  // namespace spb
}  // namespace geo
