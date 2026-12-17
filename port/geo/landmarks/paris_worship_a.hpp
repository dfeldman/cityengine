// landmarks/paris/worship.ts — cathedraleSaintEtienne (:89), synagogueBuffault (:315). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_helpers.hpp"

namespace geo {
namespace worship_more_ts {

// worship.ts:76-87 constants
constexpr double SE_WING_FRAC = 0.2, SE_WING_H = 9.6, SE_TIER_H = 7.4, SE_EAVES = 12.6, SE_RIDGE = 18.0, SE_REAR_H = 10.5, SE_REAR_FRAC = 0.62,
                 SE_INSET = 0.25, SE_WIN_W = 1.55, SE_WIN_H = 5.4, SE_WIN_Y = 0.9, SE_ROOF_RISE = 3.6;
// worship.ts:294-313 constants
constexpr double BF_INSET = 0.15, BF_FRONT_T = 1.4, BF_LOGGIA_D = 1.6, BF_CORNICE = 7.4, BF_FRIEZE = 0.8, BF_EAVES = 15.2, BF_APEX = 19.8,
                 BF_NAVE_EAVES = 14.0, BF_NAVE_RIDGE = 19.6, BF_MID_FRAC = 0.58, BF_ARCH_H = 5.6, BF_COL_W = 0.55, BF_GREAT_R = 5.0,
                 BF_GREAT_SPRING = 10.3, BF_ROSE_R = 2.3, BF_ROSE_Y = 11.6, BF_SIDE_WIN_W = 1.1, BF_SIDE_WIN_H = 3.4;
constexpr int BF_PETALS = 12, BF_OCULI = 11;

}  // namespace worship_more_ts

// worship.ts:89 cathedraleSaintEtienne
inline void cathedraleSaintEtienne(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb stone = hex("#c8a974"), pale = hex("#dccfa9"), red = hex("#b4573a"), dark = hex("#2b241d"), glass = hex("#2e4672"),
            slate = hex("#5a5e66"), lead = hex("#6e7078");
  const double ASH = surfaceTag("ashlar"), BRK = surfaceTag("brick");
  const double z0 = -fit.hz;  // worship.ts:93
  const std::optional<Ring>& ring = fit.ring;
  auto xAt = [&](double z) -> std::array<double, 2> {  // worship.ts:96
    if (!ring) return {-fit.hx, fit.hx};
    double lo = INFINITY, hi = -INFINITY;
    for (size_t i = 0; i < ring->size(); i++) {
      const P2& a = (*ring)[i]; const P2& b = (*ring)[(i + 1) % ring->size()];
      if ((a.z - z) * (b.z - z) > 0 || a.z == b.z) continue;
      const double x = a.x + ((z - a.z) / (b.z - a.z)) * (b.x - a.x);
      lo = jsMin(lo, x); hi = jsMax(hi, x);
    }
    return lo > hi ? std::array<double, 2>{-fit.hx, fit.hx} : std::array<double, 2>{lo, hi};
  };
  auto span = [&](double za, double zb) -> std::array<double, 2> {  // worship.ts:107
    double lo = -INFINITY, hi = INFINITY;
    for (int k = 0; k <= 6; k++) { const auto lh = xAt(za + ((zb - za) * k) / 6); lo = jsMax(lo, lh[0]); hi = jsMin(hi, lh[1]); }
    return {lo + SE_INSET, hi - SE_INSET};
  };
  const double zEnd = fit.hz - SE_INSET, zRear = z0 + SE_REAR_FRAC * (zEnd - z0);  // worship.ts:112
  const auto flfr = span(z0 + 0.4, z0 + 1.2);
  const double fl = flfr[0], fr = flfr[1];
  const double W = fr - fl, wing = W * SE_WING_FRAC;
  const double cl = fl + wing, cr = fr - wing, cx = (cl + cr) / 2, Wc = cr - cl;
  const double zf = z0 + SE_INSET;  // worship.ts:116
  auto body = [&](double x0, double x1, double za, double zb, double y1, double tag) { block2(out, x0, x1, za, zb, 0, y1, stone, tag); };

  body(cl, cr, zf, zf + 6, SE_EAVES, ASH);  // worship.ts:120
  const auto nlnr = span(zf + 5, zRear);
  const double nl = nlnr[0], nr = nlnr[1];
  body(nl, nr, zf + 5, zRear, SE_EAVES, ASH);
  roof(out, nl, nr, zf + 5, zRear, SE_EAVES, SE_ROOF_RISE, (nr - nl) / 2, 0, slate);
  roof(out, cl, cr, zf, zf + 5.2, SE_EAVES, SE_RIDGE - SE_EAVES, Wc / 2, 0, slate);  // worship.ts:125
  const auto rlrr = span(zRear - 1, zEnd);
  const double rl = rlrr[0], rr = rlrr[1];
  body(rl, rr, zRear - 1, zEnd, SE_REAR_H, ASH);
  roof(out, rl, rr, zRear - 1, zEnd, SE_REAR_H, 1.6, 0.5, 0.5, lead);
  const std::array<std::array<double, 2>, 2> wings = {{{fl, cl}, {cr, fr}}};
  for (const auto& w : wings) {  // worship.ts:130
    const double x0 = w[0], x1 = w[1];
    const auto ab = span(zf, zf + 8);
    body(jsMax(x0, ab[0]), jsMin(x1, ab[1]), zf, zf + 8, SE_WING_H, ASH);
    roof(out, jsMax(x0, ab[0]), jsMin(x1, ab[1]), zf, zf + 8, SE_WING_H, 1.2, 0.4, 0.4, lead);
  }

  auto band = [&](double x0, double x1, double y, double h, double out2 = 0.35) { block2(out, x0 - 0.05, x1 + 0.05, zf - out2, zf, y, y + h, shade(stone, 1.05), ASH); };  // worship.ts:138
  band(fl, fr, SE_TIER_H, 0.7);
  band(fl, cl, SE_WING_H - 0.7, 0.7); band(cr, fr, SE_WING_H - 0.7, 0.7);
  band(cl, cr, SE_EAVES - 0.5, 0.5, 0.25);
  for (const auto& w : wings)  // worship.ts:143
    for (double x = w[0] + 0.5; x < w[1] - 0.2; x += 0.9) block2(out, x - 0.2, x + 0.2, zf - 0.3, zf, SE_WING_H - 1.3, SE_WING_H - 0.7, shade(stone, 0.9), ASH);

  auto field = [&](double x0, double x1, double y0, double y1) { block2(out, x0, x1, zf - 0.03, zf, y0, y1, pale, BRK); };  // worship.ts:147
  const double gap = Wc / 3;
  const double wx[3] = {cx - gap, cx, cx + gap};
  field(cl + 0.2, cr - 0.2, 0.4, 0.9);  // worship.ts:150
  for (const double t : {cx - gap / 2, cx + gap / 2}) field(t - 0.8, t + 0.8, 1.2, SE_TIER_H - 0.4);
  field(cl + 0.3, cl + 1.5, 1.2, SE_TIER_H - 0.4); field(cr - 1.5, cr - 0.3, 1.2, SE_TIER_H - 0.4);
  field(cl + 0.4, cx - 2.6, SE_TIER_H + 1.0, SE_EAVES - 1.6); field(cx + 2.6, cr - 0.4, SE_TIER_H + 1.0, SE_EAVES - 1.6);
  field(cx - 1.8, cx + 1.8, SE_TIER_H + 0.9, SE_TIER_H + 1.8);
  for (const auto& w : wings) field(w[0] + 0.3, w[1] - 0.3, 1.0, SE_WING_H - 1.6);  // worship.ts:156

  for (const double t : wx) {  // worship.ts:159
    archedPane(out, zf - 0.00, t, SE_WIN_Y + 0.2, SE_WIN_W + 2.0, SE_WIN_H + 1.1, red);
    archedPane(out, zf - 0.03, t, SE_WIN_Y + 0.2, SE_WIN_W + 1.6, SE_WIN_H + 0.9, pale);
    archedPane(out, zf - 0.06, t, SE_WIN_Y, SE_WIN_W + 0.7, SE_WIN_H + 0.2, stone);
    archedPane(out, zf - 0.09, t, SE_WIN_Y, SE_WIN_W, SE_WIN_H, dark);
    block2(out, t - SE_WIN_W / 2 - 0.4, t + SE_WIN_W / 2 + 0.4, zf - 0.25, zf, SE_WIN_Y - 0.25, SE_WIN_Y, stone, ASH);
  }
  const double uy = SE_TIER_H + 1.5;  // worship.ts:168
  archedPane(out, zf - 0.00, cx, uy + 0.2, 6.6, 5.6, red);
  archedPane(out, zf - 0.03, cx, uy + 0.1, 6.2, 5.4, pale);
  const double lights[3][3] = {{-1.55, 1.3, 4.3}, {0, 1.55, 5.2}, {1.55, 1.3, 4.3}};
  for (const auto& l : lights) {  // worship.ts:171
    const double dx = l[0], w = l[1], h = l[2];
    archedPane(out, zf - 0.06, cx + dx, uy, w + 0.5, h + 0.2, stone);
    archedPane(out, zf - 0.09, cx + dx, uy, w, h, glass);
  }
  for (const double dx : {-2.4, 2.4}) pane(out, Face::mz, zf - 0.02, cx + dx, uy + 4.45, 0.55, 0.55, red, 0.04);  // worship.ts:175
  block2(out, cx - 3.3, cx + 3.3, zf - 0.3, zf, uy - 0.3, uy, stone, ASH);  // worship.ts:176

  const int n = 12;  // worship.ts:179
  for (int i = 0; i < n; i++) {
    const double t = cl + 1.2 + ((Wc - 2.4) * (i + 0.5)) / n;
    const double top = SE_EAVES + (SE_RIDGE - SE_EAVES) * (1 - std::fabs(t - cx) / (Wc / 2));
    const double h = 1.35;
    if (top - 0.9 - h < SE_EAVES - 0.2) continue;
    archedPane(out, zf - 0.09, t, top - 0.9 - h, 0.55, h, dark);
  }
  for (const auto& w : wings) {  // worship.ts:187
    const double t = (w[0] + w[1]) / 2;
    archedPane(out, zf - 0.0, t, 3.6, 1.7, 4.0, red);
    archedPane(out, zf - 0.06, t, 3.4, 1.3, 3.6, dark);
  }
}

// worship.ts:315 synagogueBuffault
inline void synagogueBuffault(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb stone = hex("#d9ceb4"), lite = hex("#e6dcc4"), deep = hex("#ad9e7c"), dark = hex("#2a2620"), recess = hex("#5b5246"),
            bronze = hex("#6a4a2a"), glass = hex("#34405a"), zinc = hex("#7b8088"), gold = hex("#c9a44c"), render = hex("#cfc6b0");
  const double ASH = surfaceTag("ashlar"), STU = surfaceTag("stucco");
  const double x0 = -fit.hx + BF_INSET, x1 = fit.hx - BF_INSET, z0 = -fit.hz + BF_INSET, z1 = fit.hz - BF_INSET;  // worship.ts:319
  const double cx = (x0 + x1) / 2, W = x1 - x0, mw = W * BF_MID_FRAC, mx0 = cx - mw / 2, mx1 = cx + mw / 2;
  const double zb = z0 + BF_FRONT_T;
  block2(out, x0, x1, zb, z1, 0, BF_NAVE_EAVES, render, STU);  // worship.ts:322
  roof(out, x0 - 0.2, x1 + 0.2, zb, z1, BF_NAVE_EAVES, BF_NAVE_RIDGE - BF_NAVE_EAVES, W / 2 + 0.2, 0, zinc);
  block2(out, x0, mx0, z0, zb, 0, BF_EAVES, stone, ASH);  // worship.ts:325
  block2(out, mx1, x1, z0, zb, 0, BF_EAVES, stone, ASH);
  block2(out, mx0, mx1, z0, zb, BF_ARCH_H + 0.9, BF_EAVES, stone, ASH);
  block2(out, mx0, mx1, z0 + BF_LOGGIA_D, zb, 0, BF_ARCH_H + 0.9, recess, 0);
  block2(out, x0 - 0.05, x1 + 0.05, z0 - 0.08, zb, 0, 0.5, deep, ASH);
  const double pitch = (mw - BF_COL_W) / 3;  // worship.ts:331
  for (int i = 0; i <= 3; i++) {
    const double t = mx0 + BF_COL_W / 2 + i * pitch;
    block2(out, t - BF_COL_W / 2, t + BF_COL_W / 2, z0, z0 + 0.6, 0, BF_ARCH_H - pitch / 2 + 0.1, lite, ASH);
    block2(out, t - BF_COL_W * 0.8, t + BF_COL_W * 0.8, z0 - 0.05, z0 + 0.65, BF_ARCH_H - pitch / 2 - 0.3, BF_ARCH_H - pitch / 2 + 0.1, deep, ASH);
  }
  for (int i = 0; i < 3; i++) {  // worship.ts:336
    const double t = mx0 + BF_COL_W / 2 + (i + 0.5) * pitch, aw = pitch - BF_COL_W;
    archedPane(out, z0 - 0.03, t, 0, aw + 0.9, BF_ARCH_H + 0.45, deep);
    archedPane(out, z0 - 0.06, t, 0, aw + 0.35, BF_ARCH_H + 0.15, lite);
    archedPane(out, z0 - 0.09, t, 0, aw, BF_ARCH_H - 0.1, recess);
    archedPane(out, z0 + BF_LOGGIA_D - 0.02, t, 0.5, aw * 0.7, BF_ARCH_H * 0.72, bronze);
    for (int k = -4; k <= 4; k++) pane(out, Face::mz, z0 - 0.12, t + (k * aw) / 9.5, 0.5, 0.05, 2.0, dark, 0.02);
    pane(out, Face::mz, z0 - 0.12, t, 2.45, aw, 0.08, dark, 0.02);
  }
  for (const double s : {-1.0, 1.0}) {  // worship.ts:346
    const double bx = s < 0 ? (x0 + mx0) / 2 : (mx1 + x1) / 2;
    pane(out, Face::mz, z0, bx, 1.6, BF_SIDE_WIN_W + 0.4, BF_SIDE_WIN_H + 0.4, lite, 0.05);
    pane(out, Face::mz, z0 - 0.04, bx, 1.8, BF_SIDE_WIN_W, BF_SIDE_WIN_H, glass, 0.05);
    pane(out, Face::mz, z0 - 0.04, bx, 1.8 + BF_SIDE_WIN_H + 0.3, BF_SIDE_WIN_W * 0.8, 0.7, glass, 0.05);
    for (const double d : {-0.55, 0.55}) {
      archedPane(out, z0 - 0.03, bx + d, 9.6, 0.95, 2.9, lite);
      archedPane(out, z0 - 0.06, bx + d, 9.75, 0.65, 2.6, glass);
    }
    const double ex = s < 0 ? x0 : x1;
    block2(out, ex - 0.35, ex + 0.35, z0 - 0.15, z0 + 0.5, 0, BF_EAVES, lite, ASH);
  }
  block2(out, x0 - 0.1, x1 + 0.1, z0 - 0.18, z0 + 0.3, BF_CORNICE - BF_FRIEZE, BF_CORNICE - 0.25, deep, ASH);  // worship.ts:359
  block2(out, x0 - 0.25, x1 + 0.25, z0 - 0.4, z0 + 0.3, BF_CORNICE - 0.25, BF_CORNICE, lite, ASH);
  for (double t = x0 + 0.4; t < x1 - 0.2; t += 0.7) pane(out, Face::mz, z0 - 0.2, t, BF_CORNICE - BF_FRIEZE + 0.12, 0.35, 0.3, lite, 0.02);
  block2(out, x0 - 0.15, x1 + 0.15, z0 - 0.25, z0 + 0.3, BF_EAVES - 0.35, BF_EAVES, lite, ASH);
  auto arch = [&](double r, double plane, const Rgb& c) {  // worship.ts:364
    pane(out, Face::mz, plane, cx, BF_CORNICE, 2 * r, BF_GREAT_SPRING - BF_CORNICE, c, 0.03);
    discZ(out, plane, cx, BF_GREAT_SPRING, r, c, 0.03);
  };
  arch(BF_GREAT_R + 0.55, z0 - 0.03, lite);  // worship.ts:368
  arch(BF_GREAT_R + 0.05, z0 - 0.07, deep);
  arch(BF_GREAT_R - 0.6, z0 - 0.11, stone);
  for (int k = 0; k < BF_OCULI; k++) {  // worship.ts:371
    const double a = (M_PI * (k + 0.5)) / BF_OCULI, rr = BF_GREAT_R - 0.28;
    discZ(out, z0 - 0.15, cx + jsCos(a) * rr, BF_GREAT_SPRING + jsSin(a) * rr, 0.24, dark, 0.02);
  }
  discZ(out, z0 - 0.15, cx, BF_ROSE_Y, BF_ROSE_R + 0.35, lite, 0.03);  // worship.ts:375
  discZ(out, z0 - 0.19, cx, BF_ROSE_Y, BF_ROSE_R, glass, 0.03);
  for (int k = 0; k < BF_PETALS; k++) {
    const double a = (2 * M_PI * k) / BF_PETALS;
    for (const double f : {0.38, 0.6, 0.8}) {
      const double r = BF_ROSE_R * f;
      discZ(out, z0 - 0.23, cx + jsCos(a) * r, BF_ROSE_Y + jsSin(a) * r, BF_ROSE_R * (0.08 + 0.06 * f), lite, 0.02);
    }
  }
  discZ(out, z0 - 0.25, cx, BF_ROSE_Y, BF_ROSE_R * 0.22, lite, 0.02);  // worship.ts:383
  const double rise = BF_APEX - BF_EAVES;  // worship.ts:385
  const int n = 14;
  for (int i = 0; i < n; i++) {
    const double y0 = BF_EAVES + (rise * i) / n, hw = (W / 2) * (1 - (i + 0.5) / n);
    pane(out, Face::mz, z0 + 0.3, cx, y0, 2 * hw, rise / n + 0.02, stone, 0.3);
    for (const double s : {-1.0, 1.0}) {
      const double ex = cx + s * hw;
      block2(out, ex - 0.4, ex + 0.4, z0 - 0.2, zb, y0 + rise / n - 0.05, y0 + rise / n + 0.3, lite, ASH);
      if (i < n - 1) pane(out, Face::mz, z0 - 0.02, ex - s * 0.7, y0 + rise / n - 0.35, 0.2, 0.3, deep, 0.06);
    }
  }
  for (const double d : {-0.32, 0.32}) archedPane(out, z0 - 0.2, cx + d, BF_APEX + 0.3, 0.6, 1.1, lite);  // worship.ts:396
  block2(out, cx - 0.8, cx + 0.8, z0 - 0.15, z0 + 0.4, BF_APEX - 0.1, BF_APEX + 0.35, lite, ASH);
  pane(out, Face::mz, z0 - 0.05, cx, BF_CORNICE + 0.15, 4.2, 0.22, gold, 0.02);
  (void)bronze; (void)gold;
}

}  // namespace geo
