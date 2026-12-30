// landmarks/sf/showpieces/grace-cathedral.ts — graceCathedral (lmF1, for lmSPa's dispatch). Line by line; `// grace-cathedral.ts:N` tags.
// The file's own slab (tag ashlar, no underside), course, panel (skips slivers) and the pointed-arch kit are local.
// File helpers are called as (name)(args).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "sf_spa_mark_hopkins.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "church.hpp"
#include "kit.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace spa {
namespace gc_ts {
using mh_ts::Fr;
using mh_ts::P;
using mh_ts::pt;
using common_ts::UV;

constexpr double FIXED_ = 0;
inline double Tstone() { return surfaceTag("ashlar"); }
inline double Troof() { return surfaceTag("tile"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline double Tgranite() { return surfaceTag("granite"); }

// grace-cathedral.ts:49
inline const Rgb STONE{0.69, 0.68, 0.65};
inline const Rgb TRIM{0.76, 0.74, 0.7};
inline const Rgb REVEAL{0.54, 0.52, 0.49};
inline const Rgb DEEP{0.4, 0.38, 0.35};
inline const Rgb GLASS{0.12, 0.13, 0.17};
inline const Rgb VOID_{0.07, 0.07, 0.08};
inline const Rgb LOUVRE{0.3, 0.29, 0.28};
inline const Rgb ROOF{0.31, 0.32, 0.34};
inline const Rgb LEAD{0.2, 0.21, 0.22};
inline const Rgb BRONZE{0.5, 0.39, 0.18};
inline const Rgb BRONZE_LIT{0.66, 0.53, 0.26};
inline const Rgb PORCH{0.79, 0.77, 0.73};
inline const Rgb PAVING{0.6, 0.59, 0.56};

// grace-cathedral.ts:72
inline Fr frN(const P2& n, const P2& at, double L = 0) { return {at.x, at.z, -n.z, n.x, n.x, n.z, L}; }
inline Fr frAB(const P2& a, const P2& b, const P2& inside) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  double tx = (b.x - a.x) / L;
  double tz = (b.z - a.z) / L;
  double ox = a.x;
  double oz = a.z;
  if ((inside.x - a.x) * tz - (inside.z - a.z) * tx > 0) { ox = b.x; oz = b.z; tx = -tx; tz = -tz; }
  return {ox, oz, tx, tz, tz, -tx, L};
}
struct UO { double u, o; };
inline UO inFr(const Fr& f, const P2& p) { return {(p.x - f.ox) * f.tx + (p.z - f.oz) * f.tz, (p.x - f.ox) * f.nx + (p.z - f.oz) * f.nz}; }
inline V3 dir(const Fr& f, double du, double dy, double dn) { return {f.tx * du + f.nx * dn, dy, f.tz * du + f.nz * dn}; }

// grace-cathedral.ts:93
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, std::optional<double> tagIn = std::nullopt, bool bottom = false) {
  const double tag = tagIn ? *tagIn : Tstone();
  auto Q = [&](double u, double o, double y) { return (P)(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, (dir)(f, 0, 0, 1), UV, c, tag);
  out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, (dir)(f, 0, 0, -1), UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, (dir)(f, -1, 0, 0), UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, (dir)(f, 1, 0, 0), UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
// grace-cathedral.ts:104
inline void course(MeshBuilder& out, const Fr& f, double u0, double u1, double o1, double y0, double y1, const Rgb& c, std::optional<double> tagIn = std::nullopt) {
  const double tag = tagIn ? *tagIn : Tstone();
  auto Q = [&](double u, double o, double y) { return (P)(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, (dir)(f, 0, 0, 1), UV, c, tag);
  out.quad({Q(u0, 0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, 0, y1)}, V3{0, 1, 0}, UV, c, tag);
  out.quad({Q(u0, 0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, 0, y1)}, (dir)(f, -1, 0, 0), UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, 0, y0), Q(u1, 0, y1), Q(u1, o1, y1)}, (dir)(f, 1, 0, 0), UV, c, tag);
}
// grace-cathedral.ts:113
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  if (u1 - u0 < 0.01 || y1 - y0 < 0.01) return;
  out.quad({(P)(f, u0, o, y0), (P)(f, u1, o, y0), (P)(f, u1, o, y1), (P)(f, u0, o, y1)}, (dir)(f, 0, 0, 1), UV, c, tag);
}
// grace-cathedral.ts:119
inline void circleRing(MeshBuilder& out, const Fr& f, double u, double y, double r0, double r1, double o, const Rgb& c, int seg = 16, double tag = FIXED_) {
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI * 2;
    const double a1 = ((double)(i + 1) / seg) * M_PI * 2;
    auto at = [&](double r, double a) -> V3 { return (P)(f, u + jsCos(a) * r, o, y + jsSin(a) * r); };
    out.quad({at(r0, a0), at(r1, a0), at(r1, a1), at(r0, a1)}, (dir)(f, 0, 0, 1), UV, c, tag);
  }
}
// grace-cathedral.ts:129
inline void bar(MeshBuilder& out, const Fr& f, double u0, double y0, double u1, double y1, double w, double o, const Rgb& c) {
  const double L = jsOr1(jsHypot({u1 - u0, y1 - y0}));
  const double pu = ((-(y1 - y0) / L) * w) / 2;
  const double py = (((u1 - u0) / L) * w) / 2;
  out.quad({(P)(f, u0 - pu, o, y0 - py), (P)(f, u1 - pu, o, y1 - py), (P)(f, u1 + pu, o, y1 + py), (P)(f, u0 + pu, o, y0 + py)}, (dir)(f, 0, 0, 1), UV, c, FIXED_);
}

// grace-cathedral.ts:140 the pointed-arch kit
constexpr int SEG = 3;
inline double rise(double W, double R) { return std::sqrt(jsMax(0, R * R - std::pow(R - W / 2, 2))); }
inline std::array<double, 2> arcPt(double W, double R, double side, int k, int n = SEG) {
  const double c = R - W / 2;
  const double th = jsAcos(jsMin(1, c / R)) * ((double)k / n);
  return {side * (-c + R * jsCos(th)), R * jsSin(th)};
}
// grace-cathedral.ts:150
inline void lancetFill(MeshBuilder& out, const Fr& f, double u, double o, double y0, double W, double H, const Rgb& c, std::optional<double> Rin = std::nullopt) {
  const double R = Rin ? *Rin : W;
  const double sp = y0 + H - (rise)(W, R);
  (panel)(out, f, u - W / 2, u + W / 2, o, y0, sp, c);
  for (int s : {-1, 1}) {
    for (int k = 0; k < SEG; k++) {
      const auto p0 = (arcPt)(W, R, s, k);
      const auto p1 = (arcPt)(W, R, s, k + 1);
      out.quad({(P)(f, u, o, sp), (P)(f, u + p0[0], o, sp + p0[1]), (P)(f, u + p1[0], o, sp + p1[1]), (P)(f, u, o, sp)}, (dir)(f, 0, 0, 1), UV, c, FIXED_);
    }
  }
}
// grace-cathedral.ts:163
inline void lancetRing(MeshBuilder& out, const Fr& f, double u, double o, double y0, double W, double H, double t, const Rgb& c, std::optional<double> Rin = std::nullopt) {
  const double R = Rin ? *Rin : W;
  const double sp = y0 + H - (rise)(W, R);
  for (int s : {-1, 1}) {
    (panel)(out, f, s < 0 ? u - W / 2 - t : u + W / 2, s < 0 ? u - W / 2 : u + W / 2 + t, o, y0, sp, c);
    for (int k = 0; k < SEG; k++) {
      const auto a = (arcPt)(W, R, s, k);
      const auto a1 = (arcPt)(W, R, s, k + 1);
      const auto c0 = (arcPt)(W + 2 * t, R + t, s, k);
      const auto c1 = (arcPt)(W + 2 * t, R + t, s, k + 1);
      out.quad({(P)(f, u + a[0], o, sp + a[1]), (P)(f, u + c0[0], o, sp + c0[1]), (P)(f, u + c1[0], o, sp + c1[1]), (P)(f, u + a1[0], o, sp + a1[1])}, (dir)(f, 0, 0, 1), UV, c, FIXED_);
    }
  }
}
// grace-cathedral.ts:180
inline void lancet(MeshBuilder& out, const Fr& f, double u, double y0, double W, double H, const Rgb& glass = GLASS, double o = 0, bool sill = true) {
  (lancetFill)(out, f, u, o + 0.03, y0, W, H, glass);
  (lancetRing)(out, f, u, o + 0.07, y0, W, H, jsMax(0.14, W * 0.12), TRIM);
  if (sill) (course)(out, f, u - W / 2 - 0.25, u + W / 2 + 0.25, o + 0.22, y0 - 0.22, y0, TRIM);
}
struct Hole { double u, W, ys, H; };
// grace-cathedral.ts:187
inline void holedWall(MeshBuilder& out, const Fr& f, double u0, double u1, double y0, double y1, const std::vector<Hole>& holes, double o, const Rgb& c, std::optional<double> tagIn = std::nullopt) {
  const double tag = tagIn ? *tagIn : Tstone();
  std::vector<Hole> hs = holes;
  std::stable_sort(hs.begin(), hs.end(), [](const Hole& a, const Hole& b) { return a.u - b.u < 0; });
  double at = u0;
  for (const Hole& h : hs) {
    (panel)(out, f, at, h.u - h.W / 2, o, y0, y1, c, tag);
    if (h.ys > y0) (panel)(out, f, h.u - h.W / 2, h.u + h.W / 2, o, y0, h.ys, c, tag);
    const double sp = h.ys + h.H - (rise)(h.W, h.W);
    for (int s : {-1, 1}) {
      for (int k = 0; k < SEG; k++) {
        const auto a0 = (arcPt)(h.W, h.W, s, k);
        const auto a1 = (arcPt)(h.W, h.W, s, k + 1);
        out.quad({(P)(f, h.u + a0[0], o, sp + a0[1]), (P)(f, h.u + a1[0], o, sp + a1[1]), (P)(f, h.u + a1[0], o, y1), (P)(f, h.u + a0[0], o, y1)}, (dir)(f, 0, 0, 1), UV, c, tag);
      }
    }
    at = h.u + h.W / 2;
  }
  (panel)(out, f, at, u1, o, y0, y1, c, tag);
}
// grace-cathedral.ts:208
inline void holeReveal(MeshBuilder& out, const Fr& f, double u, double W, double ys, double H, double o0, double o1, const Rgb& c) {
  const double sp = ys + H - (rise)(W, W);
  out.quad({(P)(f, u - W / 2, o0, ys), (P)(f, u - W / 2, o1, ys), (P)(f, u - W / 2, o1, sp), (P)(f, u - W / 2, o0, sp)}, (dir)(f, 1, 0, 0), UV, c, Tstone());
  out.quad({(P)(f, u + W / 2, o1, ys), (P)(f, u + W / 2, o0, ys), (P)(f, u + W / 2, o0, sp), (P)(f, u + W / 2, o1, sp)}, (dir)(f, -1, 0, 0), UV, c, Tstone());
  for (int s : {-1, 1}) {
    for (int k = 0; k < SEG; k++) {
      const auto a0 = (arcPt)(W, W, s, k);
      const auto a1 = (arcPt)(W, W, s, k + 1);
      out.quad({(P)(f, u + a0[0], o0, sp + a0[1]), (P)(f, u + a0[0], o1, sp + a0[1]), (P)(f, u + a1[0], o1, sp + a1[1]), (P)(f, u + a1[0], o0, sp + a1[1])},
               (dir)(f, -s * (a1[1] - a0[1]), -std::fabs(a1[0] - a0[0]), 0), UV, c, Tstone());
    }
  }
}
// grace-cathedral.ts:224
inline void gableFace(MeshBuilder& out, const Fr& f, double u0, double u1, double y, double h, double o, const Rgb& c) {
  const double um = (u0 + u1) / 2;
  out.quad({(P)(f, u0, o, y), (P)(f, u1, o, y), (P)(f, um, o, y + h), (P)(f, um, o, y + h)}, (dir)(f, 0, 0, 1), UV, c, Tstone());
}
// grace-cathedral.ts:230
inline void rose(MeshBuilder& out, const Fr& f, double u, double y, double r, double o, int n = 12, bool square = true) {
  (circleRing)(out, f, u, y, 0, r, o + 0.02, GLASS, 20);
  (circleRing)(out, f, u, y, r, r + jsMax(0.3, r * 0.1), o + 0.08, TRIM, 20);
  (circleRing)(out, f, u, y, r * 0.42, r * 0.42 + 0.14, o + 0.06, TRIM, 14);
  (circleRing)(out, f, u, y, 0, r * 0.14, o + 0.06, TRIM, 8);
  for (int k = 0; k < n; k++) {
    const double a = ((double)k / n) * M_PI * 2;
    (bar)(out, f, u + jsCos(a) * r * 0.14, y + jsSin(a) * r * 0.14, u + jsCos(a) * r, y + jsSin(a) * r, jsMax(0.1, r * 0.035), o + 0.05, TRIM);
    if (r > 3.5) {
      const double b = a + M_PI / n;
      (circleRing)(out, f, u + jsCos(b) * r * 0.73, y + jsSin(b) * r * 0.73, r * 0.15, r * 0.15 + 0.09, o + 0.05, TRIM, 6);
    }
  }
  if (!square) return;
  const double q = r + jsMax(0.3, r * 0.1) + 0.35;
  const std::array<std::array<double, 4>, 4> sides{{{u - q, u + q, y + q - 0.3, y + q}, {u - q, u + q, y - q, y - q + 0.3}, {u - q, u - q + 0.3, y - q, y + q}, {u + q - 0.3, u + q, y - q, y + q}}};
  for (const auto& s : sides) (course)(out, f, s[0], s[1], o + 0.25, s[2], s[3], TRIM);
}
inline void pin(MeshBuilder& out, const P2& p, double y0, double h, double w, const Rgb& c = TRIM) { geo::pinnacle(out, p.x, p.z, y0, h, w, c); }

// grace-cathedral.ts:262
inline std::optional<std::pair<double, double>> slice(const std::vector<UO>& R, double o) {
  double lo = INFINITY;
  double hi = -INFINITY;
  for (size_t i = 0; i < R.size(); i++) {
    const UO& a = R[i];
    const UO& b = R[(i + 1) % R.size()];
    if (a.o == b.o || (a.o - o) * (b.o - o) > 0) continue;
    const double u = a.u + ((o - a.o) / (b.o - a.o)) * (b.u - a.u);
    lo = jsMin(lo, u);
    hi = jsMax(hi, u);
  }
  if (hi > lo) return std::make_pair(lo, hi);
  return std::nullopt;
}
inline double width(const std::vector<UO>& R, double o) { const auto s = (slice)(R, o); return s ? s->second - s->first : 0; }

// grace-cathedral.ts:589
inline void buttressAt(MeshBuilder& out, const Fr& f, double u, double F, double top, double w, double d) {
  (slab)(out, f, u - w / 2, u + w / 2, 0, d, 0, F + 8, STONE);
  (slab)(out, f, u - w / 2 + 0.1, u + w / 2 - 0.1, 0, d * 0.65, F + 8, top + 1.6, STONE);
  out.quad({(P)(f, u - w / 2, d, F + 8), (P)(f, u + w / 2, d, F + 8), (P)(f, u + w / 2, d * 0.65, F + 8.6), (P)(f, u - w / 2, d * 0.65, F + 8.6)},
           (dir)(f, 0, 0.8, 0.6), UV, STONE, Tstone());
  (pin)(out, (pt)(f, u, d * 0.33), top + 1.6, 3.2, jsMin(0.75, w * 0.6));
}
// grace-cathedral.ts:598
inline void gableRoof(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y, double h) {
  const double um = (u0 + u1) / 2;
  const double half = (u1 - u0) / 2;
  for (int sg : {-1, 1}) {
    const double ue = sg < 0 ? u0 : u1;
    out.quad({(P)(f, ue, o0, y), (P)(f, ue, o1, y), (P)(f, um, o1, y + h), (P)(f, um, o0, y + h)}, (dir)(f, sg * h, half, 0), UV, ROOF, Troof());
    out.quad({(P)(f, ue, o0, y), (P)(f, ue, o1, y), (P)(f, ue, o1, y - 0.3), (P)(f, ue, o0, y - 0.3)}, (dir)(f, sg, 0, 0), UV, ROOF, Troof());
  }
  out.quad({(P)(f, um - 0.08, o0, y + h), (P)(f, um + 0.08, o0, y + h), (P)(f, um + 0.08, o1, y + h + 0.35), (P)(f, um - 0.08, o1, y + h + 0.35)}, V3{0, 1, 0}, UV, LEAD, Tmetal());
}

using GroundFn = std::function<double(const P2&)>;
// grace-cathedral.ts:611
inline void transeptEnd(MeshBuilder& out, const Fr& f, double F, double E, double RIDGE, const GroundFn& ground) {
  const double L = f.L;
  const double um = L / 2;
  (gableFace)(out, f, 0, L, E + 1.3, RIDGE - E - 0.8, 0, STONE);
  (gableFace)(out, f, 0.3, L - 0.3, E + 1.3, RIDGE - E - 1.4, 0.06, STONE);
  for (int sg : {-1, 1}) (bar)(out, f, sg < 0 ? 0 : L, E + 1.3, um, RIDGE + 0.5, 0.45, 0.12, TRIM);
  (circleRing)(out, f, um, E + 4.2, 0, 1.0, 0.1, VOID_, 10);
  (pin)(out, (pt)(f, um, -0.2), RIDGE + 0.2, 2.6, 0.6);
  const double W = jsMin(10.5, L - 3.2);
  const double y0 = F + 9.5;
  const double H = jsMin(E + 1 - y0, 17);
  (lancetRing)(out, f, um, 0.1, y0, W, H, 0.4, TRIM, W * 0.8);
  (lancetFill)(out, f, um, 0.03, y0, W, H, REVEAL, W * 0.8);
  const int nL = 5;
  for (int k = 0; k < nL; k++) {
    const double u = um - W / 2 + 0.5 + ((k + 0.5) / nL) * (W - 1);
    (lancetFill)(out, f, u, 0.06, y0 + 0.5, (W - 1) / nL - 0.35, 4.4, GLASS);
  }
  const double rr = jsMin(3.4, W / 2 - 1.0);
  (rose)(out, f, um, y0 + 5.3 + rr + 0.3, rr, 0.07, 12, false);
  const double g = ground((pt)(f, um, 1));
  const double sill = jsMax(g, jsMin(F, g + 1.2));
  const double Wp = jsMin(4.6, L * 0.33);
  (lancetFill)(out, f, um, 0.04, sill, Wp, 7.6, VOID_);
  for (int k = 0; k < 3; k++) (lancetRing)(out, f, um, 0.08 + k * 0.12, sill, Wp + k * 0.6, 7.6 + k * 0.35, 0.3, k % 2 == 0 ? TRIM : REVEAL);
  (panel)(out, f, um - Wp / 2 + 0.3, um + Wp / 2 - 0.3, 0.06, sill, sill + 4.8, BRONZE, Tmetal());
  (gableFace)(out, f, um - Wp / 2 - 1.4, um + Wp / 2 + 1.4, sill + 8.4, 3.2, 0.3, TRIM);
  if (sill > g + 0.3) {
    StairOpts so;
    so.anchor = "top"; so.riser = 0.17; so.colour = PAVING; so.material = "granite";
    geo::stair(out, (pt)(f, um - Wp / 2 - 0.6, 0), (pt)(f, um + Wp / 2 + 0.6, 0), g, sill, so);
  }
  for (double u : {0.9, L - 0.9}) {
    const P2 c = (pt)(f, u, 0.5);
    geo::prism(out, c.x, c.z, 0, E + 3, 1.25, 6, STONE, Tstone(), 1.25, false);
    geo::prism(out, c.x, c.z, E + 3, E + 3.4, 1.45, 6, TRIM, Tstone());
    geo::prism(out, c.x, c.z, E + 3.4, E + 8.2, 1.0, 6, STONE, Tstone(), 1.0, false);
    geo::prism(out, c.x, c.z, E + 8.2, E + 12.5, 1.05, 6, STONE, Tstone(), 0.04);
  }
}

// grace-cathedral.ts:655
inline void towerAt(MeshBuilder& out, const Fr& f0, double u0, double u1, double oB, double oF, double F, double TOP, bool south) {
  const double side = u1 - u0;
  const double ob = jsMax(oB, oF - side);
  const double um = (u0 + u1) / 2;
  const double om = (ob + oF) / 2;
  const double hs = side / 2;
  if (ob > oB + 0.3) (slab)(out, f0, u0, u1, oB, ob + 0.1, 0, F + 15.8, STONE);
  struct Face { Fr f; bool front, outer, inner; };
  std::vector<Face> faces;
  for (const std::array<double, 2>& d : {std::array<double, 2>{0, 1}, std::array<double, 2>{1, 0}, std::array<double, 2>{0, -1}, std::array<double, 2>{-1, 0}}) {
    const double nx = d[0], nz = d[1];
    const P2 n{f0.nx * nz + f0.tx * nx, f0.nz * nz + f0.tz * nx};
    const P2 mid = (pt)(f0, um + nx * hs, om + nz * hs);
    const Fr fr = (frN)(n, mid, side);
    Fr f = fr;
    f.ox = mid.x - fr.tx * hs;
    f.oz = mid.z - fr.tz * hs;
    const bool outerSide = nx != 0 && ((um < 0 && nx < 0) || (um > 0 && nx > 0));
    faces.push_back({f, nz > 0, outerSide, nx != 0 && !outerSide});
  }
  const double yG0 = F + 23.4;
  const double yG1 = F + 25.6;
  const double yBl = F + 33.2;
  const double yB0 = yBl + 0.9;
  const double yB1 = TOP - 2.6;
  const double pierW = jsMin(2.1, side * 0.24);
  const double W = (side - 2 * pierW - 0.9) / 2;
  const double Hb = yB1 - 0.5 - yB0;
  for (const Face& fc : faces) {
    const Fr& f = fc.f;
    const bool front = fc.front, outer = fc.outer, inner = fc.inner;
    const bool back = !front && !outer && !inner;
    (panel)(out, f, 0, side, 0, inner ? F + 33 : 0, yBl, STONE, Tstone());
    const std::vector<Hole> holes{{pierW + W / 2, W, yB0, Hb}, {side - pierW - W / 2, W, yB0, Hb}};
    (holedWall)(out, f, 0, side, yBl, yB1, holes, 0, STONE);
    for (const Hole& h : holes) {
      (holeReveal)(out, f, h.u, h.W, h.ys, h.H, 0, -0.9, REVEAL);
      (lancetRing)(out, f, h.u, 0.05, h.ys, h.W, h.H, 0.3, TRIM);
      (lancetFill)(out, f, h.u, -0.9, h.ys, h.W, h.H, VOID_);
      for (int k = 0; k < 4; k++) {
        const double y = h.ys + 0.6 + k * 1.1;
        out.quad({(P)(f, h.u - h.W / 2, -0.75, y), (P)(f, h.u + h.W / 2, -0.75, y), (P)(f, h.u + h.W / 2, -0.4, y + 0.35), (P)(f, h.u - h.W / 2, -0.4, y + 0.35)},
                 (dir)(f, 0, 0.7, 0.7), UV, LOUVRE, FIXED_);
      }
      (course)(out, f, h.u - h.W / 2 - 0.3, h.u + h.W / 2 + 0.3, 0.3, h.ys - 0.3, h.ys, TRIM);
    }
    (course)(out, f, side / 2 - 0.35, side / 2 + 0.35, 0.3, yB0, yB1 - 0.6, STONE);
    (course)(out, f, 0, side, 0.45, yB1 - 0.4, yB1, TRIM);
    (slab)(out, f, -0.1, side + 0.1, -0.3, 0.3, yB1, TOP - 0.3, STONE);
    for (int k = 0; k < 7; k++) (panel)(out, f, 0.6 + (k * (side - 1.2)) / 7 + 0.25, 0.6 + ((k + 1) * (side - 1.2)) / 7 - 0.25, 0.32, yB1 + 0.5, TOP - 0.9, REVEAL);
    (course)(out, f, -0.2, side + 0.2, 0.45, TOP - 0.3, TOP, TRIM);
    (course)(out, f, 0, side, 0.4, yBl - 0.3, yBl + 0.15, TRIM);
    if (inner) continue;
    for (const Hole& h : holes) {
      (lancetFill)(out, f, h.u, 0.03, yG1 + 0.9, W * 0.9, yBl - yG1 - 1.9, REVEAL);
      (lancetRing)(out, f, h.u, 0.06, yG1 + 0.9, W * 0.9, yBl - yG1 - 1.9, 0.2, TRIM);
    }
    (course)(out, f, -0.1, side + 0.1, 0.55, yG0 - 0.35, yG0, TRIM);
    const int nG = 7;
    for (int k = 0; k < nG; k++) {
      const double u = 0.5 + ((k + 0.5) / nG) * (side - 1);
      (panel)(out, f, u - (side - 1) / nG / 2 + 0.3, u + (side - 1) / nG / 2 - 0.3, 0.04, yG0 + 0.45, yG1 - 0.6, DEEP);
    }
    (course)(out, f, -0.1, side + 0.1, 0.5, yG1 - 0.25, yG1 + 0.1, TRIM);
    if (back) continue;
    if (!front) {
      for (double y : {F + 4, F + 15}) (lancet)(out, f, side / 2, y, 1.0, 4.8);
    }
    if (front) {
      (lancet)(out, f, side / 2, F + 15, 1.3, 5.5);
      (lancetFill)(out, f, side / 2, 0.04, F, 2.4, 5.4, VOID_);
      (panel)(out, f, side / 2 - 1.0, side / 2 + 1.0, 0.05, F, F + 3.6, BRONZE, Tmetal());
      for (int k = 0; k < 3; k++) (lancetRing)(out, f, side / 2, 0.08 + k * 0.1, F, 2.4 + k * 0.6, 5.4 + k * 0.32, 0.3, k % 2 == 0 ? TRIM : REVEAL);
      for (double u : {1.6, side - 1.6}) {
        (lancetFill)(out, f, u, 0.03, F + 0.8, 1.2, 7.5, REVEAL);
        (lancetRing)(out, f, u, 0.06, F + 0.8, 1.2, 7.5, 0.15, TRIM);
      }
      (course)(out, f, 0, side, 0.3, F + 12.6, F + 13, TRIM);
    }
    if (south && outer) {
      const P2 p = (pt)(f, side / 2, 0.05);
      geo::ClockOpts co;
      co.dial = Rgb{0.82, 0.8, 0.74}; co.rim = TRIM; co.marks = Rgb{0.2, 0.2, 0.2}; co.hands = Rgb{0.15, 0.15, 0.15};
      geo::clockFace(out, p.x, F + 20.5, p.z, f.nx, f.nz, 1.5, co);
    }
  }
  out.quad({(P)(f0, u0, ob, TOP - 1.2), (P)(f0, u1, ob, TOP - 1.2), (P)(f0, u1, oF, TOP - 1.2), (P)(f0, u0, oF, TOP - 1.2)}, V3{0, 1, 0}, UV, ROOF, Troof());
  for (const std::array<double, 2>& cc : {std::array<double, 2>{-1, -1}, std::array<double, 2>{-1, 1}, std::array<double, 2>{1, -1}, std::array<double, 2>{1, 1}}) {
    const double cx = cc[0], cz = cc[1];
    const std::array<std::array<double, 3>, 3> stages{{{0, yG0 - 0.4, 1.15}, {yG0 - 0.4, yBl, 0.85}, {yBl, TOP + 0.4, 0.6}}};
    for (const auto& st : stages) {
      const double ya = st[0], yb = st[1], d = st[2];
      const double ua = cx < 0 ? u0 - d : u1 - 1.3;
      const double ub = cx < 0 ? u0 + 1.3 : u1 + d;
      const double oa = cz < 0 ? ob - d * 0.2 : oF - 1.3;
      const double obb = cz < 0 ? ob + 1.3 : oF + d;
      (slab)(out, f0, ua, ub, oa, obb, ya, yb, STONE);
    }
    const P2 p = (pt)(f0, cx < 0 ? u0 + 0.2 : u1 - 0.2, cz < 0 ? ob + 0.4 : oF - 0.2);
    (pin)(out, p, TOP + 0.4, 3.4, 1.0);
  }
}

inline double maxOf(const std::vector<double>& v) { double m = -INFINITY; for (double x : v) m = jsMax(m, x); return m; }
inline double minOf(const std::vector<double>& v) { double m = INFINITY; for (double x : v) m = jsMin(m, x); return m; }

// grace-cathedral.ts:285
inline void graceCathedral(MeshBuilder& out, const Fit& fit) {
  const Ring given = common_ts::rawRing(fit);
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : given) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  const bool alongZ = z1 - z0 >= x1 - x0;
  const P2 centre{(x0 + x1) / 2, (z0 + z1) / 2};
  auto spread = [&](double s) -> double {
    std::vector<double> vals;
    for (const P2& p : given) vals.push_back((alongZ ? p.z : p.x) * s);
    const double m = (maxOf)(vals);
    std::vector<double> near;
    for (size_t i = 0; i < given.size(); i++) if (vals[i] > m - 2.5) near.push_back(alongZ ? given[i].x : given[i].z);
    return (maxOf)(near) - (minOf)(near);
  };
  const double s = spread(1) >= spread(-1) ? 1 : -1;
  const P2 A = alongZ ? P2{0, s} : P2{s, 0};
  const Fr f0 = (frN)(A, centre);
  std::vector<double> gu, go;
  for (const P2& p : given) { const UO q = (inFr)(f0, p); gu.push_back(q.u); go.push_back(q.o); }
  const double oMax = (maxOf)(go);
  const double oMin = (minOf)(go);
  const double Lall = oMax - oMin;
  const double Wall = (maxOf)(gu) - (minOf)(gu);

  // grace-cathedral.ts:318 the plan
  const double sL = Lall / 95.74;
  const double sW = Wall / 43.4;
  const double nH = 13.45 * sW;
  const double cH = 8.83 * sW;
  const double tH = Wall / 2;
  const double pH = 5.15 * sW;
  const double oAp = oMax - 88.2 * sL;
  const std::vector<UO> right{
      {pH, oMax}, {pH, oMax - 1.83 * sL}, {nH, oMax - 1.83 * sL}, {nH, oMax - 12.66 * sL},
      {nH, oMax - 54.4 * sL}, {tH, oMax - 54.4 * sL}, {tH, oMax - 67.5 * sL},
      {cH, oMax - 67.5 * sL}, {cH, oAp}};
  std::vector<UO> plan = right;
  for (int k = 1; k < 6; k++) {
    const double th = ((double)k / 6) * M_PI;
    plan.push_back({jsCos(th) * cH, oAp - jsSin(th) * (oAp - oMin)});
  }
  for (auto it = right.rbegin(); it != right.rend(); ++it) plan.push_back({-it->u, it->o});
  Ring ring;
  for (const UO& p : plan) ring.push_back((pt)(f0, p.u, p.o));
  double twice = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2& a = ring[i]; const P2& b = ring[(i + 1) % ring.size()]; twice += a.x * b.z - b.x * a.z; }
  if (twice < 0) std::reverse(ring.begin(), ring.end());
  std::vector<UO> R;
  for (const P2& p : ring) R.push_back((inFr)(f0, p));

  // grace-cathedral.ts:345
  const double w6 = (width)(R, oMax - 6);
  const double wRef = (w6 != 0 && !std::isnan(w6)) ? w6 : 27;
  double oF = oMax;
  for (double o = oMax; o > oMax - 8; o -= 0.2) if ((width)(R, o) >= 0.85 * wRef) { oF = o; break; }
  const auto naveS = (slice)(R, oF - 16);
  const std::array<double, 2> nave = naveS ? std::array<double, 2>{naveS->first, naveS->second} : std::array<double, 2>{-13, 13};
  const double naveW = nave[1] - nave[0];
  const double uc = (nave[0] + nave[1]) / 2;
  double oX0 = INFINITY, oX1 = -INFINITY;
  for (double o = oF - 12; o > oMin + 4; o -= 0.25) {
    if ((width)(R, o) > naveW + 5) { oX0 = jsMin(oX0, o); oX1 = jsMax(oX1, o); }
  }
  if (!std::isfinite(oX0)) { oX1 = oMin + Lall * 0.42; oX0 = oX1 - 12.5; }
  const auto transS = (slice)(R, (oX0 + oX1) / 2);
  const std::array<double, 2> trans = transS ? std::array<double, 2>{transS->first, transS->second} : std::array<double, 2>{nave[0] - 8, nave[1] + 8};
  const auto choirS = (slice)(R, oX0 - 4);
  const std::array<double, 2> choir = choirS ? std::array<double, 2>{choirS->first, choirS->second} : std::array<double, 2>{uc - 9, uc + 9};
  const double choirW = choir[1] - choir[0];
  double oA = oX0 - 6;
  for (double o = oX0 - 4; o > oMin; o -= 0.25) { if ((width)(R, o) < 0.94 * choirW) { oA = o + 0.5; break; } }
  const double vw = jsMin(6.6, naveW / 2 - 4);
  const double tw = jsMin(9, naveW * 0.34);
  const double td = jsMin(11, jsMax(tw, (oF - oX1) * 0.26));
  const double oB = oF - td;
  const double oC = oF - 2.2;
  const std::array<std::array<double, 2>, 2> towers{{{nave[0], nave[0] + tw}, {nave[1] - tw, nave[1]}}};
  const double cu0 = nave[0] + tw;
  const double cu1 = nave[1] - tw;

  const double G = jsMax(0, fit.grade ? *fit.grade : 0);
  const GroundFn ground = [&](const P2& p) -> double { return fit.groundAt ? fit.groundAt(p.x, p.z) : G; };
  double gMax = G;
  for (const P2& p : ring) gMax = jsMax(gMax, ground(p));
  const double F = jsMax(G + 6.1, jsMin(gMax + 0.3, G + 9));
  const double yA = F + 14.5;
  const double E = F + 24;
  const double RIDGE = E + vw * 1.5;
  const double TOP = jsMax(G + 53, RIDGE + 12);
  const double FLECHE = jsMax(G + 75, RIDGE + 30);

  TowerFace stone;
  stone.kind = FaceKind::blank; stone.wall = STONE; stone.material = "ashlar";

  // grace-cathedral.ts:384
  const P2 inside = (pt)(f0, uc, (oB + oX1) / 2);
  std::vector<int> low, high;
  for (size_t i = 0; i < ring.size(); i++) {
    const UO& a = R[i];
    const UO& b = R[(i + 1) % R.size()];
    const double mo = (a.o + b.o) / 2;
    const double mu = (a.u + b.u) / 2;
    if (jsMax(a.o, b.o) > oB + 0.5) continue;
    const bool inTransept = mo > oX0 - 0.5 && mo < oX1 + 0.5 && (std::fabs(mu - uc) > naveW / 2 - 0.5 || std::fabs(a.o - b.o) < 0.5);
    (inTransept && std::fabs(mu - uc) > jsMin(naveW, choirW) / 2 - 0.5 ? high : low).push_back((int)i);
  }
  geo::faceBand(out, ring, 0, yA, stone, &low);
  geo::faceBand(out, ring, 0, E, stone, &high);
  geo::capPolygon(out, ring, yA, ROOF, Troof());

  // grace-cathedral.ts:400
  for (size_t i = 0; i < ring.size(); i++) {
    const P2& a = ring[i];
    const P2& b = ring[(i + 1) % ring.size()];
    const UO& ua = R[i];
    const UO& ub = R[(i + 1) % R.size()];
    if (jsMax(ua.o, ub.o) > oB + 0.5) continue;
    const Fr f = (frAB)(a, b, inside);
    if (f.L < 1.5) continue;
    const UO n = (inFr)(f0, P2{f0.ox + f.nx, f0.oz + f.nz});
    const bool isHigh = std::find(high.begin(), high.end(), (int)i) != high.end();
    const double top = isHigh ? E : yA;
    (course)(out, f, -0.1, f.L + 0.1, 0.3, F - 0.3, F + 0.1, TRIM);
    (course)(out, f, -0.2, f.L + 0.2, 0.35, top - 0.2, top + 0.25, TRIM);
    (slab)(out, f, -0.1, f.L + 0.1, -0.35, 0.1, top + 0.25, top + 1.3, STONE);
    (panel)(out, f, 0.2, f.L - 0.2, 0.11, top + 0.55, top + 1.0, REVEAL);
    const bool side = std::fabs(n.u) > 0.85;
    if (isHigh && side) { (transeptEnd)(out, f, F, E, RIDGE, ground); continue; }
    if (isHigh) {
      if (f.L > 4) (lancet)(out, f, f.L / 2, F + 2.5, jsMin(2.6, f.L * 0.3), 13);
      continue;
    }
    if (ub.o < oA + 0.5 && ua.o < oA + 0.5 && !side) {
      if (f.L > 2.4) (lancet)(out, f, f.L / 2, F + 2.2, jsMin(2.2, f.L * 0.42), 11);
      if (f.L > 2.4) (buttressAt)(out, f, 0, F, yA, 0.9, 1.2);
      continue;
    }
    if (!side) continue;
    const int bays = (int)jsMax(1, jsRound(f.L / 8));
    const double bw = f.L / bays;
    for (int k = 0; k < bays; k++) {
      const double u = (k + 0.5) * bw;
      const double W = jsMin(5.0, bw - 2.2);
      (lancetRing)(out, f, u, 0.1, F + 1.6, W, 11.5, 0.3, TRIM);
      (lancetFill)(out, f, u, 0.02, F + 1.6, W, 11.5, REVEAL);
      for (int sg : {-1, 1}) (lancet)(out, f, u + sg * W * 0.24, F + 2.0, W * 0.36, 7.4, GLASS, 0.04, false);
      const double rr = W * 0.2;
      (circleRing)(out, f, u, F + 2.0 + 7.4 + rr + 0.35, 0, rr, 0.05, GLASS, 8);
      (circleRing)(out, f, u, F + 2.0 + 7.4 + rr + 0.35, rr, rr + 0.18, 0.08, TRIM, 8);
    }
    for (int k = 0; k <= bays; k++) {
      if ((k == 0 || k == bays) && f.L > 30) continue;
      (buttressAt)(out, f, k * bw, F, yA, 1.3, 1.8);
      const V3 foot = (P)(f, k * bw, 0.4, yA + 2.6);
      const V3 head = (P)(f, k * bw, -(std::fabs((ua.u + ub.u) / 2 - uc) - vw), E - 3.5);
      geo::beam(out, foot, head, 0.32, STONE, 0.45);
    }
  }

  // grace-cathedral.ts:441 the clerestory
  for (int sg : {-1, 1}) {
    const std::array<std::array<double, 3>, 2> runs{{{oX1, oB, sg > 0 ? nave[1] : nave[0]}, {oA, oX0, sg > 0 ? choir[1] : choir[0]}}};
    for (const auto& rn : runs) {
      const double o0 = rn[0], o1 = rn[1], uo = rn[2];
      if (o1 - o0 < 2) continue;
      const double ui = uc + sg * vw;
      out.quad({(P)(f0, uo, o0, yA + 0.3), (P)(f0, uo, o1, yA + 0.3), (P)(f0, ui, o1, yA + 2.2), (P)(f0, ui, o0, yA + 2.2)},
               (dir)(f0, sg * 1.9, std::fabs(uo - ui), 0), UV, ROOF, Troof());
      const Fr f = (frN)(P2{f0.tx * sg, f0.tz * sg}, (pt)(f0, uc + sg * vw, 0));
      const double ua = (inFr)(f, (pt)(f0, 0, o0)).u;
      const double ub = (inFr)(f, (pt)(f0, 0, o1)).u;
      const double u0 = jsMin(ua, ub);
      const double u1 = jsMax(ua, ub);
      (panel)(out, f, u0, u1, 0, yA, E, STONE, Tstone());
      (course)(out, f, u0, u1, 0.3, E - 0.2, E + 0.2, TRIM);
      const int bays = (int)jsMax(1, jsRound((u1 - u0) / 8));
      const double bw = (u1 - u0) / bays;
      for (int k = 0; k < bays; k++) {
        const double u = u0 + (k + 0.5) * bw;
        for (int t : {-1, 1}) (lancet)(out, f, u + t * 1.0, yA + 2.6, 1.15, 4.6);
        (circleRing)(out, f, u, yA + 7.0, 0, 0.55, 0.04, GLASS, 8);
        (circleRing)(out, f, u, yA + 7.0, 0.55, 0.72, 0.07, TRIM, 8);
      }
      for (int k = 0; k <= bays; k++) (course)(out, f, u0 + k * bw - 0.35, u0 + k * bw + 0.35, 0.35, yA + 1, E - 0.2, STONE);
    }
  }
  for (const std::array<double, 3>& xr : {std::array<double, 3>{oX1, 1, naveW / 2}, std::array<double, 3>{oX0, -1, choirW / 2}}) {
    const double o = xr[0], nrm = xr[1], half = xr[2];
    const Fr fx = (frN)(P2{f0.nx * nrm, f0.nz * nrm}, (pt)(f0, uc, o));
    for (int sg : {-1, 1}) {
      const double a = (inFr)(fx, (pt)(f0, uc + sg * vw, o)).u;
      const double b = (inFr)(fx, (pt)(f0, uc + sg * (half + 0.2), o)).u;
      (panel)(out, fx, jsMin(a, b), jsMax(a, b), 0, yA, E, STONE, Tstone());
      (course)(out, fx, jsMin(a, b), jsMax(a, b), 0.3, E - 0.2, E + 0.2, TRIM);
    }
  }
  (gableRoof)(out, f0, uc - vw - 0.5, uc + vw + 0.5, oA, oB, E, RIDGE - E);
  const Fr fT = (frN)(P2{-f0.tx, -f0.tz}, (pt)(f0, uc, (oX0 + oX1) / 2));
  {
    const double tu0 = (inFr)(fT, (pt)(f0, uc, oX0)).u;
    const double tu1 = (inFr)(fT, (pt)(f0, uc, oX1)).u;
    const double to0 = (inFr)(fT, (pt)(f0, trans[1], 0)).o;
    const double to1 = (inFr)(fT, (pt)(f0, trans[0], 0)).o;
    (gableRoof)(out, fT, jsMin(tu0, tu1) - 0.4, jsMax(tu0, tu1) + 0.4, jsMin(to0, to1) - 0.3, jsMax(to0, to1) + 0.3, E, RIDGE - E);
  }
  {
    const double dA = jsMax(3, jsMin(vw, oA - oMin - 2.5));
    std::vector<P2> pts;
    for (int k = 0; k <= 4; k++) {
      const double th = ((double)k / 4) * M_PI;
      pts.push_back((pt)(f0, uc + jsCos(th) * vw, oA - jsSin(th) * dA));
    }
    const P2 c = (pt)(f0, uc, oA);
    for (int k = 0; k < 4; k++) {
      const Fr f = (frAB)(pts[k], pts[k + 1], c);
      (panel)(out, f, 0, f.L, 0, yA, E, STONE, Tstone());
      (course)(out, f, -0.1, f.L + 0.1, 0.3, E - 0.2, E + 0.2, TRIM);
      (lancet)(out, f, f.L / 2, yA + 1.8, jsMin(1.6, f.L * 0.3), 6.2);
      const P2& a = pts[k];
      const P2& b = pts[k + 1];
      out.quad({V3{a.x, E + 0.2, a.z}, V3{b.x, E + 0.2, b.z}, V3{c.x, RIDGE, c.z}, V3{c.x, RIDGE, c.z}}, V3{f.nx, 0.8, f.nz}, UV, ROOF, Troof());
    }
  }

  // grace-cathedral.ts:500 the flèche
  {
    const P2 c = (pt)(f0, uc, (oX0 + oX1) / 2);
    const double yb = RIDGE - 1.5;
    geo::prism(out, c.x, c.z, yb, RIDGE + 1.2, 2.9, 8, LEAD, Tmetal());
    geo::prism(out, c.x, c.z, RIDGE + 1.2, RIDGE + 6.5, 2.4, 8, LEAD, Tmetal(), 2.2);
    for (int k = 0; k < 8; k++) {
      const double a = ((k + 0.5) / 8) * M_PI * 2;
      const Fr fo = (frN)(P2{jsSin(a), jsCos(a)}, P2{c.x + jsSin(a) * 2.3 * jsCos(M_PI / 8), c.z + jsCos(a) * 2.3 * jsCos(M_PI / 8)});
      (lancetFill)(out, fo, 0, 0.03, RIDGE + 2, 0.75, 3.8, VOID_);
      const double pa = ((double)k / 8) * M_PI * 2;
      (pin)(out, P2{c.x + jsSin(pa) * 2.5, c.z + jsCos(pa) * 2.5}, RIDGE + 5.5, 4.2, 0.45, LEAD);
    }
    geo::prism(out, c.x, c.z, RIDGE + 6.5, FLECHE - 1.2, 2.1, 8, LEAD, Tmetal(), 0.06);
    geo::church_ts::crossFinial(out, c, FLECHE - 1.3, 1.6, LEAD);
  }

  // grace-cathedral.ts:516 the west front
  const Fr fF = (frN)(A, (pt)(f0, 0, oF));
  (slab)(out, f0, cu0, cu1, oB, oC, 0, F + 34, STONE);
  for (const auto& t : towers) (towerAt)(out, f0, t[0], t[1], oB, oF, F, TOP, t[0] < uc);
  {
    const Fr fC = (frN)(A, (pt)(f0, 0, oC));
    const double um = (cu0 + cu1) / 2;
    const double cw = cu1 - cu0;
    (course)(out, fC, cu0, cu1, 0.4, F + 19.4, F + 19.8, TRIM);
    (rose)(out, fC, um, F + 25, jsMin(3.8, cw / 2 - 0.9), 0.05, 16);
    (course)(out, fC, cu0, cu1, 0.45, F + 30.2, F + 30.6, TRIM);
    const int nA = 7;
    for (int k = 0; k < nA; k++) {
      const double u = cu0 + 0.5 + ((k + 0.5) / nA) * (cw - 1);
      (lancetFill)(out, fC, u, 0.03, F + 30.8, (cw - 1) / nA - 0.45, 2.6, VOID_);
    }
    (course)(out, fC, cu0, cu1, 0.5, F + 33.4, F + 34, TRIM);
    (slab)(out, fC, cu0, cu1, -0.2, 0.3, F + 34, F + 34.9, STONE);
    (gableFace)(out, fC, cu0 + 0.3, cu1 - 0.3, F + 34.9, 4.6, 0.05, STONE);
    (gableFace)(out, fC, cu0 + 0.3, cu1 - 0.3, F + 34.9, 4.6, -1.0, STONE);
    (lancetFill)(out, fC, um, 0.09, F + 35.6, 1.0, 2.2, VOID_);
    for (int sg : {-1, 1}) {
      const double uu = um + sg * (cw / 2 - 0.3);
      (bar)(out, fC, uu, F + 34.9, um, F + 39.5, 0.5, 0.12, TRIM);
    }
    (pin)(out, (pt)(fC, um, -0.3), F + 39.2, 2.6, 0.6);
    const double pu0 = cu0 + 0.25;
    const double pu1 = cu1 - 0.25;
    const Fr fP = (frN)(A, (pt)(f0, 0, jsMax(oF + 0.6, oMax) + 0.8));
    const double depth = jsMax(oF + 0.6, oMax) + 0.8 - oC;
    const double pTop = F + 13;
    const double W = jsMin(6.2, (pu1 - pu0) - 3);
    const double H = 12;
    (holedWall)(out, fP, pu0, pu1, F, pTop, {{um, W, F, H}}, 0, PORCH);
    (panel)(out, fP, pu0, pu1, 0, 0, F, PORCH, Tstone());
    for (const std::array<double, 2>& us : {std::array<double, 2>{pu0, -1}, std::array<double, 2>{pu1, 1}}) {
      const double uu = us[0], sg = us[1];
      const Fr fs = (frN)(P2{f0.tx * sg, f0.tz * sg}, (pt)(f0, uu, 0));
      const double a0 = (inFr)(fs, (pt)(f0, uu, oC)).u;
      const double a1 = (inFr)(fs, (pt)(f0, uu, oC + depth)).u;
      (panel)(out, fs, jsMin(a0, a1), jsMax(a0, a1), 0, 0, pTop, PORCH, Tstone());
    }
    out.quad({(P)(f0, pu0, oC, pTop), (P)(f0, pu1, oC, pTop), (P)(f0, pu1, oC + depth, pTop), (P)(f0, pu0, oC + depth, pTop)}, V3{0, 1, 0}, UV, PORCH, Tstone());
    const int orders = 4;
    const double back = depth - 0.15;
    for (int k = 0; k < orders; k++) {
      const double Wk = W - k * 0.55;
      const double ok0 = -(k * back) / orders;
      const double ok1 = -((k + 1) * back) / orders;
      (holeReveal)(out, fP, um, Wk, F, H - k * 0.45, ok0, ok1, k % 2 == 0 ? REVEAL : DEEP);
      if (k > 0) (lancetRing)(out, fP, um, ok0, F, Wk, H - k * 0.45, 0.275, k % 2 == 0 ? TRIM : STONE);
    }
    const double Wd = W - orders * 0.55;
    const double Hd = H - orders * 0.45;
    (lancetFill)(out, fP, um, -back, F, Wd + 0.1, Hd, REVEAL);
    const double dh = jsMin(Hd - (rise)(Wd, Wd) - 0.2, 7.2);
    (panel)(out, fP, um - Wd / 2 + 0.15, um + Wd / 2 - 0.15, -back + 0.03, F, F + dh, BRONZE, Tmetal());
    for (int r = 0; r < 5; r++) {
      for (int sg : {-1, 1}) {
        const double cx = um + sg * (Wd / 4 - 0.02);
        const double ph = (dh - 0.6) / 5;
        (panel)(out, fP, cx - Wd / 4 + 0.35, cx + Wd / 4 - 0.35, -back + 0.06, F + 0.4 + r * ph + 0.12, F + 0.4 + (r + 1) * ph - 0.12, BRONZE_LIT, Tmetal());
      }
    }
    (panel)(out, fP, um - 0.06, um + 0.06, -back + 0.07, F, F + dh, VOID_);
    (course)(out, fP, pu0 - 0.1, pu1 + 0.1, 0.35, pTop - 0.4, pTop, TRIM);
    (gableFace)(out, fP, pu0 + 0.6, pu1 - 0.6, pTop, 8.5, 0.06, PORCH);
    (gableFace)(out, fP, pu0 + 0.6, pu1 - 0.6, pTop, 8.5, -0.5, STONE);
    for (int sg : {-1, 1}) {
      const double ue = sg < 0 ? pu0 + 0.3 : pu1 - 0.3;
      (bar)(out, fP, ue, pTop, um, pTop + 9.0, 0.75, 0.16, TRIM);
      for (int k = 1; k < 4; k++) {
        const double t = (double)k / 4;
        (course)(out, fP, ue + (um - ue) * t - 0.2, ue + (um - ue) * t + 0.2, 0.35, pTop + 9 * t + 0.25, pTop + 9 * t + 0.75, TRIM);
      }
    }
    (lancetFill)(out, fP, um, 0.1, pTop + 1.4, 2.0, 4.0, REVEAL);
    (lancetRing)(out, fP, um, 0.12, pTop + 1.4, 2.0, 4.0, 0.16, TRIM);
    (pin)(out, (pt)(fP, um, -0.2), pTop + 8.4, 2.4, 0.5);
    for (double uu : {pu0 + 0.1, pu1 - 0.1}) {
      (slab)(out, f0, uu - 0.5, uu + 0.5, oC + depth - 1.0, oC + depth + 0.35, F, pTop + 3.5, TRIM);
      (pin)(out, (pt)(f0, uu, oC + depth - 0.32), pTop + 3.5, 6.5, 0.9);
    }
  }

  // grace-cathedral.ts:557 the terrace and its steps
  {
    const double oT = jsMax(oF + 0.6, oMax) + 0.8 + 1.6;
    (slab)(out, f0, nave[0], nave[1], oF - 0.2, oT, 0, F, PAVING, Tgranite());
    (course)(out, fF, nave[0], nave[1], oT - oF + 0.15, F - 0.05, F + 0.15, TRIM);
    const double run = 12.5;
    const double foot = ground((pt)(f0, uc, oT + run + 3));
    const double mid = (F + jsMin(foot, F - 0.5)) / 2 + 0.3;
    const double r1 = run * 0.5;
    const double land = 2.6;
    const double su0 = nave[0] + 0.6;
    const double su1 = nave[1] - 0.6;
    StairOpts s1;
    s1.anchor = "top"; s1.riser = 0.17; s1.run = r1; s1.colour = PAVING; s1.material = "granite";
    geo::stair(out, (pt)(f0, su0, oT), (pt)(f0, su1, oT), mid, F, s1);
    (slab)(out, f0, su0, su1, oT + r1, oT + r1 + land, jsMin(foot, mid) - 0.5, mid, PAVING, Tgranite());
    StairOpts s2;
    s2.anchor = "top"; s2.riser = 0.17; s2.run = run - r1; s2.colour = PAVING; s2.material = "granite";
    geo::stair(out, (pt)(f0, su0, oT + r1 + land), (pt)(f0, su1, oT + r1 + land), jsMin(foot, mid - 0.2), mid, s2);
    for (const std::array<double, 2>& uab : {std::array<double, 2>{nave[0], su0}, std::array<double, 2>{su1, nave[1]}}) {
      const double ua = uab[0], ub = uab[1];
      const std::array<std::array<double, 2>, 4> prof{{{oT, F + 0.9}, {oT + r1, mid + 0.9}, {oT + r1 + land, mid + 0.9}, {oT + run + land, jsMin(foot, mid) + 0.9}}};
      for (size_t k = 0; k + 1 < prof.size(); k++) {
        const double oa = prof[k][0], ya = prof[k][1];
        const double ob = prof[k + 1][0], yb = prof[k + 1][1];
        const double yl = jsMin(foot, mid) - 0.5;
        out.quad({(P)(f0, ua, oa, ya), (P)(f0, ub, oa, ya), (P)(f0, ub, ob, yb), (P)(f0, ua, ob, yb)}, V3{0, 1, 0}, UV, TRIM, Tgranite());
        for (const std::array<double, 2>& us : {std::array<double, 2>{ua, -1}, std::array<double, 2>{ub, 1}}) {
          const double uu = us[0], sg = us[1];
          out.quad({(P)(f0, uu, oa, yl), (P)(f0, uu, ob, yl), (P)(f0, uu, ob, yb), (P)(f0, uu, oa, ya)}, (dir)(f0, sg, 0, 0), UV, STONE, Tstone());
        }
      }
      out.quad({(P)(f0, ua, oT + run + land, jsMin(foot, mid) - 0.5), (P)(f0, ub, oT + run + land, jsMin(foot, mid) - 0.5),
                (P)(f0, ub, oT + run + land, jsMin(foot, mid) + 0.9), (P)(f0, ua, oT + run + land, jsMin(foot, mid) + 0.9)}, (dir)(f0, 0, 0, 1), UV, STONE, Tstone());
    }
  }
}

}  // namespace gc_ts

inline bool hasGrace(const std::string& k) { return k == "graceCathedral"; }
inline bool buildGrace(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "graceCathedral") { gc_ts::graceCathedral(out, fit); return true; }
  return false;
}

}  // namespace spa
}  // namespace geo
