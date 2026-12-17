// landmarks/sf/showpieces/custom-house.ts — usCustomHouse_32859013 (lmSPb). Line by line; `// custom-house.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "column.hpp"
#include "parts.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace spb {
namespace custom_house_ts {

// custom-house.ts:32
constexpr double FIXED_ = 0;
constexpr double EMIT = 0.5;
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline double Tconcrete() { return surfaceTag("concrete"); }
// custom-house.ts:37
inline const Rgb GRANITE{0.77, 0.76, 0.72};
inline const Rgb RUSTIC{0.72, 0.71, 0.67};
inline const Rgb TRIM{0.8, 0.79, 0.75};
inline const Rgb JOINT{0.44, 0.44, 0.42};
inline const Rgb SHADE{0.58, 0.57, 0.54};
inline const Rgb CARVE{0.66, 0.65, 0.61};
inline const Rgb REAR{0.71, 0.7, 0.66};
inline const Rgb GLASS{0.18, 0.2, 0.23};
inline const Rgb BRONZE{0.24, 0.22, 0.18};
inline const Rgb LAMP{1, 0.86, 0.56};
inline const Rgb ROOF{0.5, 0.5, 0.49};
inline const Rgb PENT{0.66, 0.66, 0.64};

// custom-house.ts:51
struct Hs { double plinth, base, string, mid, arch, frieze, cornice, top; };
inline const Hs H0{1.0, 7.0, 7.6, 19.2, 19.7, 22.3, 24.0, 25.0};

// custom-house.ts:64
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

// custom-house.ts:81
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = true, bool back = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  if (back) out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, V3{-f.nx, 0, -f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
// custom-house.ts:92
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
// custom-house.ts:97
inline void roundel(MeshBuilder& out, const Fr& f, double u, double o, double y, double r, double ry, const Rgb& c, int seg = 4) {
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI * 2;
    const double a1 = ((i + 0.5) / seg) * M_PI * 2;
    const double a2 = ((double)(i + 1) / seg) * M_PI * 2;
    out.quad({P(f, u, o, y), P(f, u + jsCos(a0) * r, o, y + jsSin(a0) * ry), P(f, u + jsCos(a1) * r, o, y + jsSin(a1) * ry), P(f, u + jsCos(a2) * r, o, y + jsSin(a2) * ry)},
             V3{f.nx, 0, f.nz}, UV, c, FIXED_);
  }
}
// custom-house.ts:108
inline void gable(MeshBuilder& out, const Fr& f, double u, double o, double y, double w, double h, const Rgb& c) {
  out.quad({P(f, u - w / 2, o, y), P(f, u + w / 2, o, y), P(f, u, o, y + h), P(f, u, o, y + h)}, V3{f.nx, 0, f.nz}, UV, c, FIXED_);
}
// custom-house.ts:113
inline void eagle(MeshBuilder& out, const Fr& f, double u, double o, double y, double s) {
  out.quad({P(f, u - 0.15 * s, o, y + 0.2 * s), P(f, u - 1.0 * s, o, y + 0.55 * s), P(f, u - 0.9 * s, o, y + 1.0 * s), P(f, u - 0.1 * s, o, y + 0.75 * s)}, V3{f.nx, 0, f.nz}, UV, CARVE, FIXED_);
  out.quad({P(f, u + 0.1 * s, o, y + 0.75 * s), P(f, u + 0.9 * s, o, y + 1.0 * s), P(f, u + 1.0 * s, o, y + 0.55 * s), P(f, u + 0.15 * s, o, y + 0.2 * s)}, V3{f.nx, 0, f.nz}, UV, CARVE, FIXED_);
  roundel(out, f, u, o + 0.02, y + 0.5 * s, 0.32 * s, 0.45 * s, TRIM, 4);
}
// custom-house.ts:120
inline void wallLantern(MeshBuilder& out, const Fr& f, double u, double y) {
  slab(out, f, u - 0.06, u + 0.06, 0, 0.45, y - 0.05, y + 0.05, BRONZE);
  slab(out, f, u - 0.2, u + 0.2, 0.35, 0.75, y - 0.55, y + 0.15, BRONZE);
  slab(out, f, u - 0.16, u + 0.16, 0.39, 0.71, y - 0.45, y + 0.05, LAMP, EMIT);
}
// custom-house.ts:127
inline void lampStandard(MeshBuilder& out, double x, double z, double y0) {
  prism(out, x, z, y0, y0 + 0.5, 0.26, 6, BRONZE, Tmetal(), 0.2);
  prism(out, x, z, y0 + 0.5, y0 + 3.4, 0.08, 6, BRONZE, Tmetal(), 0.07);
  prism(out, x, z, y0 + 3.4, y0 + 4.1, 0.25, 6, LAMP, EMIT, 0.3);
  prism(out, x, z, y0 + 4.1, y0 + 4.45, 0.32, 6, BRONZE, Tmetal(), 0.05);
}

// custom-house.ts:137
inline void baseCourses(MeshBuilder& out, const Fr& f, double u0, double u1, const Hs& Y, double o = 0) {
  panel(out, f, u0, u1, o, 0, Y.base, RUSTIC, Tgranite());
  slab(out, f, u0 - 0.05, u1 + 0.05, o - 0.3, o + 0.25, 0, Y.plinth, GRANITE, Tgranite(), false);
  for (double y = Y.plinth + 0.75; y < Y.base - 0.2; y += 0.75) panel(out, f, u0, u1, o + 0.03, y - 0.07, y + 0.07, JOINT);
  slab(out, f, u0 - 0.1, u1 + 0.1, o - 0.3, o + 0.35, Y.base, Y.string, TRIM, Tgranite());
}
// custom-house.ts:145
inline void topCourses(MeshBuilder& out, const Fr& f, double u0, double u1, const Hs& Y, bool rich) {
  slab(out, f, u0 - 0.1, u1 + 0.1, -0.3, 0.3, Y.mid, Y.arch, TRIM, Tgranite());
  panel(out, f, u0, u1, 0, Y.arch, Y.frieze, GRANITE, Tgranite());
  const double fz = Y.frieze;
  slab(out, f, u0 - 0.3, u1 + 0.3, -0.3, 0.35, fz, fz + 0.35, TRIM, Tgranite());
  if (rich) {
    panel(out, f, u0 - 1.2, u1 + 1.2, 0.36, fz + 0.35, fz + 0.75, SHADE);
    for (double u = u0 + 0.4; u < u1 - 0.2; u += 1.1) slab(out, f, u - 0.13, u + 0.13, 0.35, 1.2, fz + 0.4, fz + 0.75, TRIM, FIXED_);
  }
  const double proj = rich ? 1.3 : 0.6;
  slab(out, f, u0 - proj, u1 + proj, -0.3, proj, rich ? fz + 0.75 : fz + 0.35, Y.cornice, TRIM, Tgranite());
  panel(out, f, u0 - proj, u1 + proj, proj + 0.01, Y.cornice - 0.45, Y.cornice - 0.38, JOINT);
  slab(out, f, u0, u1, -0.5, 0, Y.cornice, Y.top, GRANITE, Tgranite(), false, true);
}

// custom-house.ts:165
inline void cornerPier(MeshBuilder& out, const Fr& f, double u0, double u1, const Hs& Y, bool outerLo) {
  const double p = 0.4;
  const double a = outerLo ? u0 - p : u0;
  const double b = !outerLo ? u1 + p : u1;
  slab(out, f, a, b, 0, p, Y.string, Y.mid, GRANITE, Tgranite(), false);
  panel(out, f, a, b, p + 0.01, Y.string, Y.string + 0.3, TRIM);
  const double c = (u0 + u1) / 2;
  const double k = (Y.mid - Y.string) / 11.6;
  slab(out, f, c - 0.55, c + 0.55, p, p + 0.2, Y.string + 5.0 * k, Y.string + 9.2 * k, CARVE, FIXED_, false);
  panel(out, f, c - 0.3, c + 0.3, p + 0.21, Y.string + 5.4 * k, Y.string + 8.6 * k, SHADE);
  roundel(out, f, c, p + 0.22, Y.string + 9.7 * k, 0.75, 0.6, CARVE, 6);
  roundel(out, f, c, p + 0.24, Y.string + 9.7 * k, 0.4, 0.33, SHADE, 4);
  eagle(out, f, c, 0.05, Y.arch + 0.3, 1.4);
  slab(out, f, u0, u1, -0.6, 0, Y.top, Y.top + 0.9, GRANITE, Tgranite(), false, true);
}

// custom-house.ts:186
inline void tripleBay(MeshBuilder& out, const Fr& f, double u, double w, const Hs& Y, double o) {
  const double fl = (Y.mid - Y.string) / 3;
  const double ww = std::min(3.0, w * 0.5);
  for (int s = 0; s < 3; s++) {
    const double y0 = Y.string + s * fl + (s == 0 ? 0.8 : 0.7);
    const double y1 = y0 + fl - (s == 0 ? 1.4 : 1.6);
    panel(out, f, u - ww / 2 - 0.25, u + ww / 2 + 0.25, o + 0.04, y0 - 0.2, y1 + 0.25, TRIM);
    panel(out, f, u - ww / 2, u + ww / 2, o + 0.06, y0, y1, GLASS);
    for (double d : {-1.0, 1.0}) panel(out, f, u + d * ww / 6 - 0.12, u + d * ww / 6 + 0.12, o + 0.07, y0, y1, TRIM);
    if (s == 0) {
      slab(out, f, u - ww / 2 - 0.45, u + ww / 2 + 0.45, o, o + 0.5, y0 - 0.3, y0 - 0.1, TRIM, FIXED_);
      panel(out, f, u - ww / 2 - 0.35, u + ww / 2 + 0.35, o + 0.3, y0 - 0.95, y0 - 0.3, SHADE);
      for (double b = u - ww / 2 - 0.2; b < u + ww / 2 + 0.3; b += 0.3) panel(out, f, b - 0.07, b + 0.07, o + 0.4, y0 - 0.95, y0 - 0.3, TRIM);
      slab(out, f, u - ww / 2 - 0.45, u + ww / 2 + 0.45, o, o + 0.45, y0 - 1.1, y0 - 0.95, TRIM, FIXED_, false);
    }
    if (s == 2) {
      slab(out, f, u - ww / 2 - 0.4, u + ww / 2 + 0.4, o, o + 0.35, y1 + 0.25, y1 + 0.42, TRIM, FIXED_);
      gable(out, f, u, o + 0.05, y1 + 0.42, ww + 0.4, 0.45, TRIM);
      roundel(out, f, u, o + 0.1, y1 + 0.6, 0.45, 0.42, CARVE, 6);
      roundel(out, f, u, o + 0.12, y1 + 0.6, 0.22, 0.2, SHADE, 4);
    }
    if (s > 0) {
      slab(out, f, u - ww / 2 - 0.35, u + ww / 2 + 0.35, o, o + 0.2, y0 - 0.35, y0 - 0.2, TRIM, FIXED_);
      panel(out, f, u - ww / 2, u + ww / 2, o + 0.03, y0 - 1.15, y0 - 0.45, CARVE);
    }
  }
}
// custom-house.ts:218
inline void friezeWindows(MeshBuilder& out, const Fr& f, double u, double w, int n, const Hs& Y) {
  const double step = std::min(1.25, w / (n + 1));
  for (int j = 0; j < n; j++) {
    const double c = u + (j - (n - 1) / 2.0) * step;
    panel(out, f, c - 0.38, c + 0.38, 0.05, Y.arch + 0.55, Y.frieze - 0.5, GLASS);
  }
}
// custom-house.ts:227
inline void baseOpening(MeshBuilder& out, const Fr& f, double u, double w, const Hs& Y, double o = 0) {
  const double y0 = Y.plinth;
  const double y1 = Y.base - 1.1;
  panel(out, f, u - w / 2 - 0.3, u + w / 2 + 0.3, o + 0.04, y0, y1 + 0.3, GRANITE);
  panel(out, f, u - w / 2, u + w / 2, o + 0.06, y0, y1, GLASS);
  for (int k = 1; k < 4; k++) panel(out, f, u - w / 2 + (w * k) / 4 - 0.04, u - w / 2 + (w * k) / 4 + 0.04, o + 0.08, y0, y1, BRONZE);
  panel(out, f, u - w / 2, u + w / 2, o + 0.08, y0 + (y1 - y0) * 0.62, y0 + (y1 - y0) * 0.62 + 0.1, BRONZE);
  slab(out, f, u - 0.3, u + 0.3, o, o + 0.2, y1 - 0.1, y1 + 0.6, TRIM, FIXED_, false);
}

// custom-house.ts:239
inline void batteryFront(MeshBuilder& out, const Fr& f, const Hs& Y, double floor) {
  const double L = f.L;
  const double pw = std::min(6.5, L * 0.085);
  const double n = std::max(5.0, (double)(toInt32(jsRound((L - 2 * pw) / 6)) | 1));
  const double step = (L - 2 * pw) / n;
  auto mid = [&](double k) { return pw + (k + 0.5) * step; };
  const double centre = (n - 1) / 2;

  baseCourses(out, f, 0, L, Y);
  panel(out, f, 0, L, 0, Y.string, Y.mid, GRANITE, Tgranite());
  topCourses(out, f, 0, L, Y, true);
  cornerPier(out, f, 0, pw, Y, true);
  cornerPier(out, f, L - pw, L, Y, false);
  for (const auto& ab : {std::array<double, 2>{0, pw}, std::array<double, 2>{L - pw, L}}) baseOpening(out, f, (ab[0] + ab[1]) / 2, 1.6, Y);

  for (int k = 1; k < n; k++) {
    const double u = pw + k * step;
    slab(out, f, u - 1.0, u + 1.0, 0, 0.3, Y.string, Y.mid, GRANITE, Tgranite(), false);
    slab(out, f, u - 1.15, u + 1.15, 0, 0.42, Y.mid - 0.6, Y.mid, TRIM, FIXED_, false);
    eagle(out, f, u, 0.05, Y.arch + 0.35, 1.0);
  }

  for (int k = 0; k < n; k++) {
    const double u = mid(k);
    const bool isC = k == centre;
    const double o = isC ? 0.6 : 0;
    tripleBay(out, f, u, step, Y, o);
    friezeWindows(out, f, u, step, 3, Y);
    if (!isC) baseOpening(out, f, u, std::min(2.2, step * 0.38), Y);
  }

  // custom-house.ts:274
  const double cu = mid(centre);
  const double hw = step / 2 + 0.6;
  slab(out, f, cu - hw, cu + hw, 0, 0.6, 0, Y.mid, GRANITE, Tgranite(), false);
  for (double y = Y.plinth + 0.75; y < Y.base - 0.2; y += 0.75) panel(out, f, cu - hw, cu + hw, 0.63, y - 0.07, y + 0.07, JOINT);
  slab(out, f, cu - hw - 0.15, cu + hw + 0.15, 0.3, 1.0, Y.base, Y.string, TRIM, Tgranite());
  const double dw = std::min(3.4, step * 0.6);
  const double dTop = Y.base - 0.9;
  panel(out, f, cu - dw / 2 - 0.5, cu + dw / 2 + 0.5, 0.64, floor, dTop + 0.4, TRIM);
  panel(out, f, cu - dw / 2, cu + dw / 2, 0.66, floor, dTop, SHADE);
  panel(out, f, cu - dw / 2 + 0.25, cu + dw / 2 - 0.25, 0.67, floor, dTop - 0.25, BRONZE);
  panel(out, f, cu - 0.04, cu + 0.04, 0.68, floor, floor + (dTop - floor) * 0.62, GLASS);
  panel(out, f, cu - dw / 2 + 0.35, cu + dw / 2 - 0.35, 0.68, floor + (dTop - floor) * 0.66, dTop - 0.35, GLASS);
  slab(out, f, cu - dw / 2 - 0.9, cu + dw / 2 + 0.9, 0.6, 1.25, dTop + 0.4, dTop + 0.95, TRIM, FIXED_);
  for (double s : {-1.0, 1.0}) slab(out, f, cu + s * (dw / 2 + 0.55) - 0.2, cu + s * (dw / 2 + 0.55) + 0.2, 0.6, 1.1, dTop - 0.6, dTop + 0.4, TRIM, FIXED_, false);
  roundel(out, f, cu, 1.0, dTop + 1.35, 0.55, 0.5, CARVE, 6);
  for (double s : {-1.0, 1.0}) wallLantern(out, f, cu + s * (dw / 2 + 1.5), floor + 3.0);

  // custom-house.ts:294
  const double run = std::max(1.2, std::min(4.2, floor * 2.6));
  const double sOut = 0.6;
  const P2 a = pt(f, cu - hw + 0.6, sOut);
  const P2 b = pt(f, cu + hw - 0.6, sOut);
  StairOpts so;
  so.anchor = "top";
  so.riser = 0.16;
  so.run = run;
  so.colour = GRANITE;
  so.material = "granite";
  geo::stair(out, a, b, 0, floor, so);
  slab(out, f, cu - hw + 0.6, cu + hw - 0.6, 0, sOut + 0.01, 0, floor, GRANITE, Tgranite(), false);
  for (const auto& uu : {std::array<double, 2>{cu - hw - 0.2, cu - hw + 0.6}, std::array<double, 2>{cu + hw - 0.6, cu + hw + 0.2}}) {
    const double u0 = uu[0], u1 = uu[1];
    slab(out, f, u0, u1, sOut, sOut + run + 0.2, 0, floor + 0.5, RUSTIC, Tgranite());
    const P2 c = pt(f, (u0 + u1) / 2, sOut + run - 0.3);
    (lampStandard)(out, c.x, c.z, floor + 0.5);
  }

  // custom-house.ts:307
  const double sy = Y.top;
  slab(out, f, cu - 3.2, cu + 3.2, -1.6, 0.2, sy - 0.2, sy + 1.0, GRANITE, Tgranite(), false, true);
  const P2 ce = pt(f, cu, -0.7);
  prism(out, ce.x, ce.z, sy + 1.0, sy + 2.6, 0.55, 6, CARVE, Tgranite(), 0.25);
  slab(out, f, cu - 2.0, cu - 0.3, -0.75, -0.55, sy + 1.9, sy + 3.0, CARVE, Tgranite(), false, true);
  slab(out, f, cu + 0.3, cu + 2.0, -0.75, -0.55, sy + 1.9, sy + 3.0, CARVE, Tgranite(), false, true);
  for (double s : {-1.0, 1.0}) {
    const P2 c = pt(f, cu + s * 2.3, -0.6);
    prism(out, c.x, c.z, sy + 1.0, sy + 1.9, 0.65, 6, CARVE, Tgranite(), 0.45);
    prism(out, c.x, c.z, sy + 1.9, sy + 2.9, 0.35, 6, CARVE, Tgranite(), 0.22);
    prism(out, c.x, c.z, sy + 2.9, sy + 3.3, 0.2, 5, CARVE, Tgranite(), 0.12);
  }
}

// custom-house.ts:324
inline void endFront(MeshBuilder& out, const Fr& f, const Hs& Y) {
  const double L = f.L;
  const double pw = std::min(5.5, L * 0.17);
  const double n = std::max(2.0, jsRound((L - 2 * pw) / 4.4));
  const double step = (L - 2 * pw) / n;
  baseCourses(out, f, 0, L, Y);
  panel(out, f, 0, L, 0, Y.string, Y.mid, GRANITE, Tgranite());
  topCourses(out, f, 0, L, Y, true);
  cornerPier(out, f, 0, pw, Y, true);
  cornerPier(out, f, L - pw, L, Y, false);
  const double heading = jsAtan2(f.nx, f.nz);
  const double r = 0.5;
  for (int k = 0; k <= n; k++) {
    const double u = pw + k * step;
    const P2 c = pt(f, u, 0.15);
    ColumnOpts co;
    co.order = ColumnOrder::corinthian;
    co.tier = ColumnTier::mid;
    co.tag = Tgranite();
    co.heading = heading;
    classicalColumn(out, c.x, c.z, Y.string + 0.6, Y.mid, r, GRANITE, co);
    slab(out, f, u - 0.75, u + 0.75, 0, 0.75, Y.string, Y.string + 0.6, TRIM, FIXED_, false);
    if (k > 0 && k < n) eagle(out, f, u, 0.05, Y.arch + 0.35, 1.0);
  }
  const double fl = (Y.mid - Y.string) / 3;
  for (int k = 0; k < n; k++) {
    const double u = pw + (k + 0.5) * step;
    const double ww = std::min(1.9, step * 0.45);
    for (int s = 0; s < 3; s++) {
      const double y0 = Y.string + s * fl + (s == 0 ? 0.8 : 0.7);
      const double y1 = y0 + fl - (s == 0 ? 1.4 : 1.6);
      panel(out, f, u - ww / 2 - 0.25, u + ww / 2 + 0.25, 0.04, y0 - 0.2, y1 + 0.25, TRIM);
      panel(out, f, u - ww / 2, u + ww / 2, 0.06, y0, y1, GLASS);
      panel(out, f, u - 0.05, u + 0.05, 0.07, y0, y1, TRIM);
      if (s == 0) {
        slab(out, f, u - ww / 2 - 0.4, u + ww / 2 + 0.4, 0, 0.45, y0 - 0.25, y0 - 0.1, TRIM, FIXED_);
        panel(out, f, u - ww / 2 - 0.3, u + ww / 2 + 0.3, 0.25, y0 - 0.85, y0 - 0.25, SHADE);
        for (double b = u - ww / 2 - 0.15; b < u + ww / 2 + 0.25; b += 0.3) panel(out, f, b - 0.07, b + 0.07, 0.35, y0 - 0.85, y0 - 0.25, TRIM);
        slab(out, f, u - ww / 2 - 0.35, u + ww / 2 + 0.35, 0, 0.3, y1 + 0.25, y1 + 0.42, TRIM, FIXED_);
        gable(out, f, u, 0.04, y1 + 0.42, ww + 0.7, 0.6, TRIM);
      }
    }
    friezeWindows(out, f, u, step, 2, Y);
    baseOpening(out, f, u, std::min(1.8, step * 0.4), Y);
  }
}

// custom-house.ts:371
inline void rearWall(MeshBuilder& out, const Fr& f, const Hs& Y) {
  const double L = f.L;
  panel(out, f, 0, L, 0, 0, Y.top, REAR, Tgranite());
  for (double y = Y.plinth + 0.75; y < Y.base - 0.2; y += 0.75) panel(out, f, 0, L, 0.02, y - 0.05, y + 0.05, JOINT);
  slab(out, f, -0.05, L + 0.05, -0.2, 0.2, Y.base, Y.string, REAR, Tgranite());
  slab(out, f, -0.3, L + 0.3, -0.2, 0.5, Y.frieze + 0.3, Y.cornice, REAR, Tgranite());
  slab(out, f, 0, L, -0.4, 0, Y.cornice, Y.top, REAR, Tgranite(), false, true);
  if (L < 4) return;
  const double n = std::max(1.0, jsRound((L - 2) / 3.4));
  const double step = (L - 2) / n;
  const double fl = (Y.mid - Y.string) / 3;
  for (int k = 0; k < n; k++) {
    const double u = 1 + step * (k + 0.5);
    panel(out, f, u - 0.65, u + 0.65, 0.04, Y.plinth + 1.6, Y.base - 1.3, GLASS);
    for (int s = 0; s < 3; s++) panel(out, f, u - 0.65, u + 0.65, 0.04, Y.string + s * fl + 0.8, Y.string + (s + 1) * fl - 0.8, GLASS);
    panel(out, f, u - 0.5, u + 0.5, 0.04, Y.arch + 0.5, Y.frieze - 0.4, GLASS);
  }
}

// custom-house.ts:392
inline void customHouse(MeshBuilder& out, const Fit& fit) {
  const std::vector<P2> raw = fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : std::vector<P2>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  std::vector<P2> ring = raw;
  if (!(area >= 0)) std::reverse(ring.begin(), ring.end());

  const double k = ((fit.height == 0 || std::isnan(fit.height)) ? 25 : fit.height) / 25;
  const Hs Y{H0.plinth * k, H0.base * k, H0.string * k, H0.mid * k, H0.arch * k, H0.frieze * k, H0.cornice * k, H0.top * k};

  const int N = (int)ring.size();
  auto len = [&](int i) { const P2 a = ring[(i + N) % N]; const P2 b = ring[(i + 1) % N]; return jsHypot({b.x - a.x, b.z - a.z}); };
  int front = 0;
  for (int i = 1; i < N; i++) if (len(i) > len(front)) front = i;
  const int e0 = (front - 1 + N) % N, e1 = (front + 1) % N;
  const Fr F = frameOf(ring[front], ring[(front + 1) % N]);

  const P2 cm = pt(F, F.L / 2, 1.5);
  const double g = fit.groundAt ? fit.groundAt(cm.x, cm.z) : 0;
  const double floor = std::max(0.6, g + 1.0);

  for (int i = 0; i < N; i++) {
    const Fr f = frameOf(ring[i], ring[(i + 1) % N]);
    if (i == front) batteryFront(out, f, Y, floor);
    else if ((i == e0 || i == e1) && f.L > 15) endFront(out, f, Y);
    else rearWall(out, f, Y);
  }
  capPolygon(out, ring, Y.cornice + 0.4, ROOF, Tmetal());

  // custom-house.ts:424
  const double depth = std::min(10.0, F.L * 0.13);
  const double s0 = F.L * 0.2;
  const double s1 = F.L * 0.8;
  const double o0 = -8;
  const double o1 = -4.5 - depth;
  const Fr pent = frameOf(pt(F, s0, o0), pt(F, s1, o0));
  const double py0 = Y.cornice + 0.4;
  const double py1 = Y.top + 2.2 * k;
  slab(out, F, s0, s1, o1, o0, py0, py1, PENT, Tconcrete(), false, true);
  slab(out, F, s0 - 0.2, s1 + 0.2, o1 - 0.2, o0 + 0.2, py1 - 0.35, py1, GRANITE, Tgranite(), false, true);
  const double pn = jsRound((s1 - s0) / 3.6);
  for (int j = 0; j < pn; j++) {
    const double u = ((j + 0.5) * (s1 - s0)) / pn;
    panel(out, pent, u - 0.5, u + 0.5, 0.04, py0 + 1.0, py1 - 0.6, GLASS);
  }

  const P2 fp = pt(F, F.L / 2, o0 - depth / 2);
  prism(out, fp.x, fp.z, py1, py1 + 9, 0.08, 6, Rgb{0.86, 0.86, 0.84}, Tmetal(), 0.05);
  prism(out, fp.x, fp.z, py1 + 9, py1 + 9.2, 0.14, 6, Rgb{0.82, 0.66, 0.3}, FIXED_, 0.14);
}

}  // namespace custom_house_ts
}  // namespace spb
}  // namespace geo
