// landmarks/sf/showpieces/sherith-israel.ts — sherithIsrael (lmF1, for lmSPa's dispatch). Line by line; `// sherith-israel.ts:N` tags.
// The file's own slab (underside on by default), panel (skips slivers) and arch (6 segments) differ from the other showpieces',
// so all are local. Edge identity (`e === portalE`, `ring.indexOf`) is kept as ring indices. File helpers are called as (name)(args).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "sf_spa_mark_hopkins.hpp"
#include "column.hpp"
#include "parts.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace spa {
namespace sh_ts {
using mh_ts::Fr;
using mh_ts::frameOf;
using mh_ts::P;
using mh_ts::pt;
using common_ts::UV;

constexpr double FIXED_ = 0;
inline double Tstone() { return surfaceTag("ashlar"); }
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tmetal() { return surfaceTag("metal"); }

// sherith-israel.ts:45
inline const Rgb STONE{0.51, 0.45, 0.37};
inline const Rgb TRIM{0.58, 0.52, 0.43};
inline const Rgb RUSTIC{0.46, 0.41, 0.34};
inline const Rgb JOINT{0.38, 0.33, 0.27};
inline const Rgb REVEAL{0.42, 0.37, 0.3};
inline const Rgb GLASS{0.15, 0.16, 0.19};
inline const Rgb DOOR{0.22, 0.15, 0.1};
inline const Rgb GRANITE{0.7, 0.69, 0.66};
inline const Rgb DOME{0.48, 0.5, 0.53};
inline const Rgb ROOF{0.44, 0.43, 0.42};

// sherith-israel.ts:62
struct YT { double floor, pSpring, balc, sill, arc0, arc1, band, storey, string, spring, rose, eaves, apex, annex; };
inline const YT Y{1.1, 4.6, 7.4, 7.4, 9.0, 10.3, 10.75, 6.1, 13.0, 13.0, 13.7, 19.2, 23.2, 12.4};

struct UO { double u, o; };
inline UO inFr(const Fr& f, const P2& p) { return {(p.x - f.ox) * f.tx + (p.z - f.oz) * f.tz, (p.x - f.ox) * f.nx + (p.z - f.oz) * f.nz}; }
inline V3 dir(const Fr& f, double du, double dy, double dn) { return {f.tx * du + f.nx * dn, dy, f.tz * du + f.nz * dn}; }

// sherith-israel.ts:100
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = true) {
  auto Q = [&](double u, double o, double y) { return (P)(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, (dir)(f, 0, 0, 1), UV, c, tag);
  out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, (dir)(f, 0, 0, -1), UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, (dir)(f, -1, 0, 0), UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, (dir)(f, 1, 0, 0), UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
// sherith-israel.ts:111
inline void stub(MeshBuilder& out, const Fr& f, double u0, double u1, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool under = true) {
  auto Q = [&](double u, double o, double y) { return (P)(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, (dir)(f, 0, 0, 1), UV, c, tag);
  out.quad({Q(u0, 0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, 0, y1)}, (dir)(f, -1, 0, 0), UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, 0, y0), Q(u1, 0, y1), Q(u1, o1, y1)}, (dir)(f, 1, 0, 0), UV, c, tag);
  if (under) out.quad({Q(u0, o1, y0), Q(u0, 0, y0), Q(u1, 0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
// sherith-israel.ts:120
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  if (u1 - u0 < 0.01 || y1 - y0 < 0.01) return;
  out.quad({(P)(f, u0, o, y0), (P)(f, u1, o, y0), (P)(f, u1, o, y1), (P)(f, u0, o, y1)}, (dir)(f, 0, 0, 1), UV, c, tag);
}
// sherith-israel.ts:126
inline void arch(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 6, double tag = FIXED_) {
  const double r = w / 2;
  const double spring = y0 + h - r;
  if (spring > y0) (panel)(out, f, u - r, u + r, o, y0, spring, c, tag);
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    out.quad({(P)(f, u, o, spring), (P)(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r), (P)(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), (P)(f, u, o, spring)},
             (dir)(f, 0, 0, 1), UV, c, tag);
  }
}
// sherith-israel.ts:139
inline void archRing(MeshBuilder& out, const Fr& f, double u, double spring, double r0, double r1, double o, const Rgb& c, int seg = 8, double tag = FIXED_) {
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI;
    const double a1 = ((double)(i + 1) / seg) * M_PI;
    auto at = [&](double r, double a) -> V3 { return (P)(f, u + jsCos(a) * r, o, spring + jsSin(a) * r); };
    out.quad({at(r0, a0), at(r1, a0), at(r1, a1), at(r0, a1)}, (dir)(f, 0, 0, 1), UV, c, tag);
  }
}
// sherith-israel.ts:149
inline void circleRing(MeshBuilder& out, const Fr& f, double u, double y, double r0, double r1, double o, const Rgb& c, int seg = 16, double tag = FIXED_) {
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI * 2;
    const double a1 = ((double)(i + 1) / seg) * M_PI * 2;
    auto at = [&](double r, double a) -> V3 { return (P)(f, u + jsCos(a) * r, o, y + jsSin(a) * r); };
    out.quad({at(r0, a0), at(r1, a0), at(r1, a1), at(r0, a1)}, (dir)(f, 0, 0, 1), UV, c, tag);
  }
}
struct Hole { double u, w, ys, sp; };
// sherith-israel.ts:163
inline void holedWall(MeshBuilder& out, const Fr& f, double u0, double u1, double y0, double y1, const std::vector<Hole>& holes, double o, const Rgb& c, double tag, int seg = 8) {
  std::vector<Hole> hs = holes;
  std::stable_sort(hs.begin(), hs.end(), [](const Hole& a, const Hole& b) { return a.u - b.u < 0; });
  double at = u0;
  for (const Hole& h : hs) {
    const double r = h.w / 2;
    (panel)(out, f, at, h.u - r, o, y0, y1, c, tag);
    (panel)(out, f, h.u - r, h.u + r, o, y0, h.ys, c, tag);
    for (int i = 0; i < seg; i++) {
      const double a0 = M_PI - ((double)i / seg) * M_PI;
      const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
      const double ua0 = h.u + jsCos(a0) * r;
      const double ua1 = h.u + jsCos(a1) * r;
      out.quad({(P)(f, ua0, o, h.sp + jsSin(a0) * r), (P)(f, ua1, o, h.sp + jsSin(a1) * r), (P)(f, ua1, o, y1), (P)(f, ua0, o, y1)},
               (dir)(f, 0, 0, 1), UV, c, tag);
    }
    at = h.u + r;
  }
  (panel)(out, f, at, u1, o, y0, y1, c, tag);
}
// sherith-israel.ts:185
inline void reveal(MeshBuilder& out, const Fr& f, double u, double w, double ys, double sp, double o0, double o1, const Rgb& c, int seg = 8, double tag = FIXED_) {
  const double r = w / 2;
  if (sp > ys) {
    out.quad({(P)(f, u - r, o0, ys), (P)(f, u - r, o1, ys), (P)(f, u - r, o1, sp), (P)(f, u - r, o0, sp)}, (dir)(f, 1, 0, 0), UV, c, tag);
    out.quad({(P)(f, u + r, o1, ys), (P)(f, u + r, o0, ys), (P)(f, u + r, o0, sp), (P)(f, u + r, o1, sp)}, (dir)(f, -1, 0, 0), UV, c, tag);
  }
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI;
    const double a1 = ((double)(i + 1) / seg) * M_PI;
    const double am = (a0 + a1) / 2;
    auto at = [&](double a, double o) -> V3 { return (P)(f, u + jsCos(a) * r, o, sp + jsSin(a) * r); };
    out.quad({at(a0, o0), at(a0, o1), at(a1, o1), at(a1, o0)}, (dir)(f, -jsCos(am), -jsSin(am), 0), UV, c, tag);
  }
}
// sherith-israel.ts:202
inline void window_(MeshBuilder& out, const Fr& f, double u, double y0, double w, double h) {
  (arch)(out, f, u, 0.04, y0 - 0.12, w + 0.36, h + 0.3, TRIM, 6);
  (arch)(out, f, u, 0.06, y0, w, h, GLASS, 6);
  (slab)(out, f, u - w / 2 - 0.25, u + w / 2 + 0.25, 0, 0.18, y0 - 0.3, y0 - 0.12, TRIM, Tstone(), false);
}
// sherith-israel.ts:209
inline void pair(MeshBuilder& out, const Fr& f, double u, double y0, double w, double h) {
  for (int s : {-1, 1}) (window_)(out, f, u + s * (w / 2 + 0.22), y0, w, h);
  (panel)(out, f, u - 0.1, u + 0.1, 0.07, y0, y0 + h - w / 2, TRIM);
}
// sherith-israel.ts:215
inline void quoins(MeshBuilder& out, const Fr& f, double u, int side, double y0, double y1) {
  int k = 0;
  for (double y = y0; y < y1 - 0.4; y += 0.7, k++) {
    const double len = k % 2 == 0 ? 1.0 : 0.6;
    const double ua = side > 0 ? u : u - len;
    (stub)(out, f, ua, ua + len, 0.08, y + 0.04, y + 0.66, TRIM, Tstone(), false);
  }
}
// sherith-israel.ts:225
inline void modillions(MeshBuilder& out, const Fr& f, double u0, double u1, double y, double o = 0) {
  const int n = (int)jsMax(1, std::floor((u1 - u0) / 0.85));
  const double step = (u1 - u0) / n;
  for (int i = 0; i <= n; i++) {
    const double u = u0 + i * step;
    (stub)(out, f, u - 0.11, u + 0.11, o + 0.42, y - 0.32, y, TRIM);
  }
}
// sherith-israel.ts:235
inline void cornice(MeshBuilder& out, const Fr& f, double u0, double u1, double y, bool rich) {
  (panel)(out, f, u0, u1, 0.03, y - 1.2, y - 0.95, JOINT);
  (slab)(out, f, u0 - 0.1, u1 + 0.1, -0.2, 0.2, y - 0.95, y - 0.6, TRIM, Tstone(), false);
  if (rich) (modillions)(out, f, u0 + 0.3, u1 - 0.3, y - 0.6, 0.15);
  (slab)(out, f, u0 - 0.4, u1 + 0.4, -0.3, 0.65, y - 0.6, y, TRIM, Tstone());
}

using GroundFn = std::function<double(const P2&)>;
// sherith-israel.ts:244 (opts: from ?? 0, rich ?? false, windows === false skips the windows)
inline void plainWall(MeshBuilder& out, const Fr& f, double G, double top, const GroundFn& ground, double from = 0, bool rich = false, bool windows = true) {
  const double L = f.L;
  (panel)(out, f, 0, L, 0, from, top, STONE, Tstone());
  if (L < 2.5) return;
  const double gHi = jsMax(jsMax(ground((pt)(f, 0, 0)), ground((pt)(f, L, 0))), ground((pt)(f, L / 2, 0)));
  if (from < 0.5) {
    (slab)(out, f, -0.05, L + 0.05, 0, 0.18, 0, gHi + 1.2, RUSTIC, Tstone(), false);
    (slab)(out, f, -0.08, L + 0.08, 0, 0.26, gHi + 1.2, gHi + 1.45, TRIM, Tstone(), false);
  }
  if (top > G + Y.string + 0.6 && from < G + Y.string) (slab)(out, f, -0.1, L + 0.1, 0, 0.22, G + Y.string - 0.2, G + Y.string + 0.2, TRIM, Tstone(), false);
  if (top > G + Y.storey + 0.4 && from < G + Y.storey) (slab)(out, f, -0.05, L + 0.05, 0, 0.15, G + Y.storey - 0.12, G + Y.storey + 0.12, TRIM, Tstone(), false);
  (cornice)(out, f, 0, L, top, rich);
  if (!windows || L < 3.4) return;
  const int n = (int)jsMax(1, jsRound(L / 4.6));
  const double bay = L / n;
  for (int i = 0; i <= n; i++) {
    if (i == 0 || i == n) continue;
    (slab)(out, f, i * bay - 0.3, i * bay + 0.3, 0, 0.14, jsMax(from, gHi + 1.45), top - 1.2, STONE, Tstone(), false);
  }
  for (int i = 0; i < n; i++) {
    const double u = (i + 0.5) * bay;
    const double gy = ground((pt)(f, u, 0));
    const std::array<std::array<double, 3>, 3> tiers{{{jsMax(G, gy) + 2.5, 1.0, 2.4}, {G + 6.6, 1.3, 3.8}, {G + 14.4, 1.1, 2.7}}};
    for (const auto& t : tiers) {
      const double y0 = t[0], w = t[1], h = t[2];
      if (y0 > from + 0.4 && y0 + h < top - 1.4) (window_)(out, f, u, y0, jsMin(w, bay * 0.4), h);
    }
  }
}
// sherith-israel.ts:279
inline void pierFace(MeshBuilder& out, const Fr& f, double G, bool outerStart, const GroundFn& ground) {
  const double L = f.L;
  const double gy = jsMax(G, ground((pt)(f, L / 2, 0)));
  (panel)(out, f, 0, L, 0, 0, G + Y.eaves, STONE, Tstone());
  (slab)(out, f, -0.05, L + 0.05, 0, 0.22, 0, gy + 1.3, RUSTIC, Tstone(), false);
  (slab)(out, f, -0.08, L + 0.08, 0, 0.3, gy + 1.3, gy + 1.55, TRIM, Tstone(), false);
  (slab)(out, f, -0.05, L + 0.05, 0, 0.18, G + Y.storey - 0.12, G + Y.storey + 0.12, TRIM, Tstone(), false);
  (slab)(out, f, -0.1, L + 0.1, 0, 0.3, G + Y.string - 0.35, G + Y.string, TRIM, Tstone(), false);
  (slab)(out, f, -0.15, L + 0.15, 0, 0.45, G + Y.string, G + Y.string + 0.25, TRIM, Tstone());
  (quoins)(out, f, outerStart ? 0 : L, outerStart ? 1 : -1, gy + 1.55, G + Y.eaves - 1.2);
  const double inner = outerStart ? L : 0;
  (slab)(out, f, inner - 0.45, inner + 0.45, 0, 0.2, gy + 1.55, G + Y.eaves - 1.2, STONE, Tstone(), false);
  if (L < 4) return;
  const double u = L / 2 + (outerStart ? -0.2 : 0.2);
  (pair)(out, f, u, gy + 2.5, 1.0, 2.5);
  (pair)(out, f, u, G + 6.5, 1.15, 3.0);
  (window_)(out, f, u, G + 14.4, 1.0, 2.6);
  (window_)(out, f, outerStart ? L - 1.3 : 1.3, G + 9.0, 0.5, 2.0);
  (cornice)(out, f, 0, L, G + Y.eaves, true);
}

// sherith-israel.ts:304
inline void armFace(MeshBuilder& out, const Fr& f, double G, bool front, const GroundFn& ground) {
  const double L = f.L;
  const double uc = L / 2;
  const double R0 = jsMin(5.3, L / 2 - 0.3);
  const double R1 = R0 - 0.8;
  const double sp = G + Y.spring;
  const double deep = 1.0;
  const double top = G + Y.eaves;
  const double pw = 2.6;
  const double pier = (L - 3 * pw) / 4;
  std::vector<Hole> portal;
  for (int k = 0; k < 3; k++) portal.push_back({pier + pw / 2 + k * (pw + pier), pw, G + Y.floor, G + Y.pSpring});
  if (front) {
    (holedWall)(out, f, 0, L, 0, G + Y.balc, portal, 0, STONE, Tstone());
    for (const Hole& h : portal) {
      (reveal)(out, f, h.u, h.w, h.ys, h.sp, 0, -1.5, REVEAL, 8, Tstone());
      (arch)(out, f, h.u, -1.5, h.ys, h.w, h.sp + h.w / 2 - h.ys, DOOR, 8);
      (panel)(out, f, h.u - h.w / 2, h.u + h.w / 2, -1.45, h.sp - 0.15, h.sp, TRIM);
      out.quad({(P)(f, h.u - h.w / 2, 0, h.ys), (P)(f, h.u + h.w / 2, 0, h.ys), (P)(f, h.u + h.w / 2, -1.5, h.ys), (P)(f, h.u - h.w / 2, -1.5, h.ys)}, V3{0, 1, 0}, UV, GRANITE, Tgranite());
      (archRing)(out, f, h.u, h.sp, h.w / 2, h.w / 2 + 0.35, 0.04, TRIM, 8);
      (archRing)(out, f, h.u, h.sp, h.w / 2 + 0.35, h.w / 2 + 0.6, 0.08, STONE, 8, Tstone());
      (archRing)(out, f, h.u, h.sp, h.w / 2 + 0.6, h.w / 2 + 0.78, 0.14, TRIM, 8);
    }
    ColumnOpts co;
    co.order = ColumnOrder::corinthian; co.tier = ColumnTier::mid; co.tag = Tstone(); co.heading = jsAtan2(f.nx, f.nz);
    for (int k = 0; k < 4; k++) {
      const double u = k * (pw + pier) + pier / 2;
      (slab)(out, f, u - 0.55, u + 0.55, 0, 2.3, 0, G + Y.floor + 0.25, RUSTIC, Tstone());
      (slab)(out, f, u - 0.62, u + 0.62, -0.05, 2.37, G + Y.floor + 0.25, G + Y.floor + 0.45, TRIM, Tstone(), false);
      const P2 c = (pt)(f, u, 0.45);
      geo::classicalColumn(out, c.x, c.z, G + Y.floor + 0.45, G + Y.pSpring - 0.35, 0.3, TRIM, co);
      (slab)(out, f, u - 0.5, u + 0.5, -0.05, 0.85, G + Y.pSpring - 0.35, G + Y.pSpring, TRIM, Tstone());
    }
    StairOpts so;
    so.anchor = "top"; so.riser = 0.16; so.run = 2.2; so.colour = GRANITE; so.material = "granite";
    geo::stair(out, (pt)(f, 0, 0), (pt)(f, L, 0), G, G + Y.floor, so);
    const double gl = ground((pt)(f, 0, 2.2));
    if (gl < G - 0.2) (slab)(out, f, -0.2, L + 0.2, 0, 2.3, gl, G, RUSTIC, Tstone());
  } else {
    const double gy = jsMax(G, ground((pt)(f, uc, 0)));
    (panel)(out, f, 0, L, 0, 0, G + Y.balc, STONE, Tstone());
    (slab)(out, f, -0.05, L + 0.05, 0, 0.22, 0, gy + 1.3, RUSTIC, Tstone(), false);
    (slab)(out, f, -0.08, L + 0.08, 0, 0.3, gy + 1.3, gy + 1.55, TRIM, Tstone(), false);
    for (const Hole& h : portal) (window_)(out, f, h.u, gy + 2.4, 1.3, 3.6);
  }
  (slab)(out, f, -0.1, L + 0.1, -0.2, 0.35, G + Y.balc - 0.4, G + Y.balc, TRIM, Tstone(), false);

  // sherith-israel.ts:356 the great arch
  (holedWall)(out, f, 0, L, G + Y.balc, top, {{uc, 2 * R0, G + Y.sill, sp}}, 0, STONE, Tstone(), 12);
  (reveal)(out, f, uc, 2 * R0, G + Y.sill, sp, 0, -0.4, REVEAL, 12, Tstone());
  (archRing)(out, f, uc, sp, R1, R0, -0.4, TRIM, 12);
  (panel)(out, f, uc - R0, uc - R1, -0.4, G + Y.sill, sp, TRIM);
  (panel)(out, f, uc + R1, uc + R0, -0.4, G + Y.sill, sp, TRIM);
  (reveal)(out, f, uc, 2 * R1, G + Y.sill, sp, -0.4, -deep, REVEAL, 12, Tstone());
  (archRing)(out, f, uc, sp, R0, R0 + 0.3, 0.08, TRIM, 12);
  (arch)(out, f, uc, -deep, G + Y.sill, 2 * R1, sp + R1 - (G + Y.sill), STONE, 12, Tstone());
  ColumnOpts co2;
  co2.order = ColumnOrder::corinthian; co2.tier = ColumnTier::mid; co2.tag = Tstone(); co2.heading = jsAtan2(f.nx, f.nz);
  for (int s : {-1, 1}) {
    const P2 c = (pt)(f, uc + s * (R0 - 0.3), -0.2);
    geo::classicalColumn(out, c.x, c.z, G + Y.sill, sp - 0.4, 0.26, TRIM, co2);
    (slab)(out, f, uc + s * (R0 - 0.3) - 0.45, uc + s * (R0 - 0.3) + 0.45, -0.6, 0.25, sp - 0.4, sp, TRIM, Tstone());
  }
  const double back = -deep + 0.02;
  const double aw = jsMin(0.95, (2 * R1 - 1.0) / 5 - 0.5);
  const double ap = (2 * R1 - 1.0) / 5;
  for (int k = 0; k < 5; k++) {
    const double u = uc - R1 + 0.5 + ap * (k + 0.5);
    (arch)(out, f, u, back + 0.02, G + Y.arc0 - 0.1, aw + 0.3, Y.arc1 - Y.arc0 + 0.25, TRIM, 6);
    (arch)(out, f, u, back + 0.04, G + Y.arc0, aw, Y.arc1 - Y.arc0, GLASS, 6);
  }
  (slab)(out, f, uc - R1, uc + R1, back, back + 0.3, G + Y.band - 0.15, G + Y.band + 0.15, TRIM, Tstone(), false);
  if (front) {
    const double ry = G + Y.rose;
    const double rr = jsMin(2.3, R1 - 1.9);
    (circleRing)(out, f, uc, ry, rr, rr + 0.38, back + 0.05, TRIM, 20);
    (circleRing)(out, f, uc, ry, 0, rr, back + 0.03, GLASS, 20);
    (circleRing)(out, f, uc, ry, rr * 0.55, rr * 0.55 + 0.1, back + 0.06, TRIM, 16);
    (circleRing)(out, f, uc, ry, 0, rr * 0.2, back + 0.07, TRIM, 10);
    for (int k = 0; k < 12; k++) {
      const double a = ((double)k / 12) * M_PI * 2;
      const double ca = jsCos(a);
      const double sa = jsSin(a);
      const double w = 0.06;
      const double r0 = rr * 0.2;
      const double r1 = rr;
      out.quad({(P)(f, uc + ca * r0 - sa * w, back + 0.06, ry + sa * r0 + ca * w), (P)(f, uc + ca * r0 + sa * w, back + 0.06, ry + sa * r0 - ca * w),
                (P)(f, uc + ca * r1 + sa * w, back + 0.06, ry + sa * r1 - ca * w), (P)(f, uc + ca * r1 - sa * w, back + 0.06, ry + sa * r1 + ca * w)}, (dir)(f, 0, 0, 1), UV, TRIM, FIXED_);
      (circleRing)(out, f, uc + jsCos(a + M_PI / 12) * rr * 0.78, ry + jsSin(a + M_PI / 12) * rr * 0.78, 0.26, 0.33, back + 0.06, TRIM, 6);
    }
    for (int s : {-1, 1}) (panel)(out, f, uc + s * (rr + 0.7) - 0.35, uc + s * (rr + 0.7) + 0.35, back + 0.03, G + Y.band + 0.6, G + Y.rose + 1.6, TRIM);
  } else {
    const double ww = jsMin(4.2, 2 * R1 - 1.2);
    const double y0 = G + Y.band + 0.7;
    const double h = sp + R1 - 0.6 - y0;
    (arch)(out, f, uc, back + 0.03, y0 - 0.15, ww + 0.4, h + 0.3, TRIM, 10);
    (arch)(out, f, uc, back + 0.05, y0, ww, h, GLASS, 10);
    for (int s : {-1, 1}) (panel)(out, f, uc + (s * ww) / 6 - 0.07, uc + (s * ww) / 6 + 0.07, back + 0.07, y0, y0 + h - ww / 2 + 0.6, TRIM);
    (panel)(out, f, uc - ww / 2, uc + ww / 2, back + 0.07, y0 + h - ww / 2 - 0.05, y0 + h - ww / 2 + 0.07, TRIM);
  }
  (slab)(out, f, uc - R0 - 0.2, uc + R0 + 0.2, -deep, 0.55, G + Y.balc, G + Y.sill, TRIM, Tstone());
  const double b0 = G + Y.sill;
  const double b1 = b0 + 1.0;
  (slab)(out, f, uc - R0, uc + R0, 0.1, 0.45, b1 - 0.15, b1, TRIM, Tstone());
  (panel)(out, f, uc - R0, uc + R0, 0.16, b0, b1 - 0.15, REVEAL);
  for (double u = uc - R0 + 0.15; u <= uc + R0 - 0.1; u += 0.32) (panel)(out, f, u - 0.07, u + 0.07, 0.4, b0, b1 - 0.15, TRIM);
  for (int s : {-1, 1}) (slab)(out, f, uc + s * R0 - 0.25, uc + s * R0 + 0.25, 0.05, 0.5, b0, b1 + 0.1, TRIM, Tstone());
  (slab)(out, f, -0.1, L + 0.1, -1.3, 0.25, top - 0.35, top, TRIM, Tstone());
}

// sherith-israel.ts:436
inline void gable(MeshBuilder& out, const Fr& f, double u0, double u1, double y, double rise, bool rich) {
  const double um = (u0 + u1) / 2;
  const V3 A = (P)(f, u0, 0, y);
  const V3 B = (P)(f, u1, 0, y);
  const V3 C = (P)(f, um, 0, y + rise);
  out.quad({A, B, C, C}, (dir)(f, 0, 0, 1), UV, STONE, Tstone());
  const double half = (u1 - u0) / 2;
  const double len = jsHypot({half, rise});
  for (int s : {-1, 1}) {
    const double ue = s < 0 ? u0 - 0.4 : u1 + 0.4;
    const double ye = y - 0.1;
    geo::beam(out, (P)(f, ue, 0.2, ye), (P)(f, um, 0.2, y + rise + 0.25), 0.48, TRIM, 0.32);
    if (rich) {
      const int n = (int)std::floor(len / 0.85);
      for (int i = 1; i < n; i++) {
        const double t = (double)i / n;
        const double u = (s < 0 ? u0 : u1) + (um - (s < 0 ? u0 : u1)) * t;
        const double yy = y + rise * t - 0.3;
        (stub)(out, f, u - 0.1, u + 0.1, 0.4, yy - 0.3, yy, TRIM);
      }
    }
  }
}
// sherith-israel.ts:462
inline void ridgeRoof(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y, double rise, const Rgb& c) {
  const double um = (u0 + u1) / 2;
  const double run = (u1 - u0) / 2;
  const double k = jsOr1(jsHypot({run, rise}));
  out.quad({(P)(f, u0, o0, y), (P)(f, u0, o1, y), (P)(f, um, o1, y + rise), (P)(f, um, o0, y + rise)}, (dir)(f, -rise / k, run / k, 0), UV, c, Tmetal());
  out.quad({(P)(f, u1, o1, y), (P)(f, u1, o0, y), (P)(f, um, o0, y + rise), (P)(f, um, o1, y + rise)}, (dir)(f, rise / k, run / k, 0), UV, c, Tmetal());
}
// sherith-israel.ts:473
inline void metalDome(MeshBuilder& out, const P2& c, double y0, double r, double h, int sides) {
  const int rings = 7;
  for (int k = 0; k < rings; k++) {
    const double a0 = ((double)k / rings) * (M_PI / 2);
    const double a1 = ((double)(k + 1) / rings) * (M_PI / 2);
    geo::prism(out, c.x, c.z, y0 + jsSin(a0) * h, y0 + jsSin(a1) * h, jsCos(a0) * r, sides, DOME, Tmetal(), jsMax(0.01, jsCos(a1) * r), k == rings - 1);
  }
}
// sherith-israel.ts:483
inline void drumAndDome(MeshBuilder& out, const P2& c, double y0) {
  const int sides = 20;
  const double r = 8.2;
  const double yb = y0 + 0.6;
  const double yt = yb + 3.9;
  geo::prism(out, c.x, c.z, y0 - 3, yb, r + 0.5, sides, STONE, Tstone());
  geo::prism(out, c.x, c.z, yb - 0.15, yb + 0.2, r + 0.65, sides, TRIM, Tstone());
  geo::prism(out, c.x, c.z, yb, yt, r, sides, STONE, Tstone());
  for (int i = 0; i < sides; i++) {
    const double a1 = ((double)i / sides) * M_PI * 2;
    const double a0 = ((double)(i + 1) / sides) * M_PI * 2;
    P2 A{c.x + jsSin(a0) * r, c.z + jsCos(a0) * r};
    P2 B{c.x + jsSin(a1) * r, c.z + jsCos(a1) * r};
    Fr f = (frameOf)(A, B);
    const P2 m = (pt)(f, f.L / 2, 0);
    if ((m.x - c.x) * f.nx + (m.z - c.z) * f.nz < 0) { std::swap(A, B); f = (frameOf)(A, B); }
    const double L = f.L;
    (arch)(out, f, L / 2, 0.03, yb + 0.55, 1.35, 2.65, TRIM, 6);
    (arch)(out, f, L / 2, 0.05, yb + 0.7, 1.0, 2.35, GLASS, 6);
    (stub)(out, f, -0.2, 0.2, 0.22, yb + 0.2, yt - 0.5, STONE, Tstone(), false);
  }
  geo::prism(out, c.x, c.z, yt - 0.5, yt - 0.3, r + 0.08, sides, JOINT, FIXED_);
  geo::prism(out, c.x, c.z, yt - 0.3, yt + 0.3, r + 0.55, sides, TRIM, Tstone());
  geo::prism(out, c.x, c.z, yt + 0.3, yt + 0.75, r + 0.1, 28, DOME, Tmetal());
  (metalDome)(out, c, yt + 0.75, r + 0.1, 7.0, 28);
}

// sherith-israel.ts:516
inline double area2(const Ring& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); s += r[i].x * r[j].z - r[j].x * r[i].z; }
  return s;
}

// sherith-israel.ts:522
inline void sherith(MeshBuilder& out, const Fit& fit) {
  const Ring raw = common_ts::rawRing(fit);
  const Ring ring0 = (area2)(raw) >= 0 ? raw : Ring(raw.rbegin(), raw.rend());
  const Ring ring = geo::lmt9::simplifyRing(ring0, 0.25);
  const int n = (int)ring.size();
  const double G = fit.grade ? *fit.grade : 0;
  const GroundFn ground = [&](const P2& p) -> double { return fit.groundAt ? fit.groundAt(p.x, p.z) : G; };
  std::vector<Fr> E;
  for (int i = 0; i < n; i++) E.push_back((frameOf)(ring[i], ring[(i + 1) % n]));

  std::vector<int> fronts;
  for (int i = 0; i < n; i++) if (E[i].nz < -0.92 && E[i].L > 2) fronts.push_back(i);
  auto midZ = [](const Fr& f) { return f.oz + (f.tz * f.L) / 2; };
  auto midX = [](const Fr& f) { return f.ox + (f.tx * f.L) / 2; };
  int portalI = -1;
  for (int i : fronts) if (E[i].L >= 6 && E[i].L <= 16 && (portalI < 0 || midZ(E[i]) - midZ(E[portalI]) < 0)) portalI = i;
  if (portalI < 0) for (int i : fronts) if (portalI < 0 || E[i].L - E[portalI].L > 0) portalI = i;
  if (portalI < 0) portalI = 0;
  const Fr Fp = E[portalI];
  double uL = 0;
  double uR = Fp.L;
  for (const P2& p : ring) {
    const UO q = (inFr)(Fp, p);
    if (q.o > -3) { uL = jsMin(uL, q.u); uR = jsMax(uR, q.u); }
  }
  std::vector<int> piers;
  for (int i : fronts) if (i != portalI && E[i].L > 4 && std::fabs((inFr)(Fp, P2{midX(E[i]), midZ(E[i])}).o) < 2.5) piers.push_back(i);
  double pierO = -1;
  if (!piers.empty()) { pierO = INFINITY; for (int i : piers) pierO = jsMin(pierO, (inFr)(Fp, P2{E[i].ox, E[i].oz}).o); }
  double depth = 0;
  for (const P2& p : ring) depth = jsMax(depth, -(inFr)(Fp, p).o);
  int westI = -1;
  for (int i = 0; i < n; i++) {
    const Fr& f = E[i];
    if (!(f.nx * -Fp.tx + f.nz * -Fp.tz > 0.92 && f.L >= 6 && f.L <= 16)) continue;
    if (westI < 0 || (inFr)(Fp, P2{f.ox, f.oz}).u - (inFr)(Fp, P2{E[westI].ox, E[westI].oz}).u < 0) westI = i;
  }
  int eastI = -1;
  for (int i = 0; i < n; i++) {
    const Fr& f = E[i];
    if (!(f.nx * Fp.tx + f.nz * Fp.tz > 0.92)) continue;
    if (eastI < 0 || E[eastI].L - f.L < 0) eastI = i;
  }
  const double eastU = eastI >= 0 ? (inFr)(Fp, P2{E[eastI].ox, E[eastI].oz}).u : INFINITY;
  auto inAnnex = [&](const P2& p) { return (inFr)(Fp, p).u > eastU + 1.0; };
  auto annexed = [&](int i) { return inAnnex(ring[i]) || inAnnex(ring[(i + 1) % n]); };
  std::vector<int> mainIdx;
  for (int i = 0; i < n; i++) if (!inAnnex(ring[i])) mainIdx.push_back(i);
  bool anyAnnex = false;
  for (const P2& p : ring) if (inAnnex(p)) anyAnnex = true;
  Ring annexRing;
  if (anyAnnex) for (int i = 0; i < n; i++) if (inAnnex(ring[i]) || inAnnex(ring[(i + 1) % n]) || inAnnex(ring[(i - 1 + n) % n])) annexRing.push_back(ring[i]);
  uR = jsMin(uR, eastU + 0.5);

  // sherith-israel.ts:567
  for (int i = 0; i < n; i++) {
    const Fr& f = E[i];
    if (i == portalI) { (armFace)(out, f, G, true, ground); continue; }
    if (westI >= 0 && i == westI) { (armFace)(out, f, G, false, ground); continue; }
    if (annexed(i)) { (plainWall)(out, f, G, G + Y.annex, ground, 0, false, f.L > 5); continue; }
    if (westI >= 0 && f.L > 5 && f.nx * E[westI].nx + f.nz * E[westI].nz > 0.92) {
      const Fr& wf = E[westI];
      const P2 wc = (pt)(wf, wf.L / 2, 0);
      const double d0 = jsHypot({f.ox - wc.x, f.oz - wc.z});
      const P2 e1 = (pt)(f, f.L, 0);
      (pierFace)(out, f, G, d0 > jsHypot({e1.x - wc.x, e1.z - wc.z}), ground);
      continue;
    }
    if (std::find(piers.begin(), piers.end(), i) != piers.end()) {
      const double startO = (inFr)(Fp, P2{f.ox, f.oz}).u;
      (pierFace)(out, f, G, startO < Fp.L / 2, ground);
      continue;
    }
    (plainWall)(out, f, G, G + Y.eaves, ground, 0, std::fabs(f.nz) < 0.5 && f.nx < 0);
  }
  Ring mainRing;
  for (int i : mainIdx) mainRing.push_back(ring[i]);
  if (annexRing.size() >= 3) {
    const int m = (int)mainIdx.size();
    for (int i = 0; i < m; i++) {
      const int ka = mainIdx[i];
      const int kb = mainIdx[(i + 1) % m];
      if ((ka + 1) % n == kb) continue;
      (plainWall)(out, (frameOf)(ring[ka], ring[kb]), G, G + Y.eaves, ground, G + Y.annex);
    }
    geo::capPolygon(out, annexRing, G + Y.annex, ROOF, Tmetal());
  }
  geo::capPolygon(out, mainRing, G + Y.eaves, ROOF, Tmetal());

  // sherith-israel.ts:597
  const Fr ff = (frameOf)((pt)(Fp, uL, pierO), (pt)(Fp, uR, pierO));
  const double rise = Y.apex - Y.eaves;
  (gable)(out, ff, 0, ff.L, G + Y.eaves, rise, true);
  const double pitch = rise / (ff.L / 2);
  (ridgeRoof)(out, Fp, uL, uR, -depth + 0.4, pierO - 0.3, G + Y.eaves + 0.02, rise, ROOF);
  const Fr fb = (frameOf)((pt)(Fp, uR, -depth), (pt)(Fp, uL, -depth));
  (gable)(out, fb, 0, fb.L, G + Y.eaves, rise, false);

  double ow = -depth * 0.55;
  if (westI >= 0) {
    const Fr& wf = E[westI];
    const P2 wm = (pt)(wf, wf.L / 2, 0);
    ow = (inFr)(Fp, wm).o;
    const double wallU = (inFr)(Fp, P2{wf.ox, wf.oz}).u + 0.6;
    const double frontEdge = pierO - 8.8;
    const double hw = jsMax(5, jsMin(jsMin(14, frontEdge - ow), ow + depth - 0.5));
    const double wr = pitch * hw;
    const Fr fg = (frameOf)((pt)(Fp, wallU, ow - hw), (pt)(Fp, wallU, ow + hw));
    (gable)(out, fg, 0, fg.L, G + Y.eaves, wr, true);
    (cornice)(out, fg, 0, fg.L, G + Y.eaves, false);
    const double k = jsOr1(jsHypot({hw, wr}));
    const double umid = (uL + uR) / 2;
    auto Q = [&](double u, double o, double y) { return (P)(Fp, u, o, y); };
    out.quad({Q(wallU, ow + hw, G + Y.eaves + 0.03), Q(umid, ow + hw, G + Y.eaves + 0.03), Q(umid, ow, G + Y.eaves + wr), Q(wallU, ow, G + Y.eaves + wr)},
             (dir)(Fp, 0, hw / k, wr / k), UV, ROOF, Tmetal());
    out.quad({Q(umid, ow - hw, G + Y.eaves + 0.03), Q(wallU, ow - hw, G + Y.eaves + 0.03), Q(wallU, ow, G + Y.eaves + wr), Q(umid, ow, G + Y.eaves + wr)},
             (dir)(Fp, 0, hw / k, -wr / k), UV, ROOF, Tmetal());
  }

  const P2 dc = (pt)(Fp, (uL + uR) / 2, jsMin(ow, pierO - 12));
  (drumAndDome)(out, dc, G + Y.apex - 1.0);
}

}  // namespace sh_ts

inline bool hasSherith(const std::string& k) { return k == "sherithIsrael"; }
inline bool buildSherith(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "sherithIsrael") { sh_ts::sherith(out, fit); return true; }
  return false;
}

}  // namespace spa
}  // namespace geo
