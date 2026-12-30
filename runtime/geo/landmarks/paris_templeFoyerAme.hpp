// landmarks/paris/protestant.ts — templeFoyerAme (7bis rue du Pasteur-Wagner, Paris 11e). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace templeFoyerAme_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:3364 Front on the rue du Pasteur-Wagner (south-west); the plan is passed in its own metres.
const std::vector<EN> FA_RING_V = {EN{2764.2, -496.8}, EN{2744.7, -514.4}, EN{2745.4, -515.2}, EN{2756.4, -527.9}, EN{2765.1, -520.1}, EN{2776.9, -509.5}, EN{2766.4, -499.0}};   // protestant.ts:3364
constexpr EN FA_FA = {2744.7, -514.4}, FA_FB = {2756.4, -527.9};     // protestant.ts:3365 the street front, viewer's left to right
const Rgb FA_BRICK = {0.80, 0.72, 0.56};                              // protestant.ts:3366
const Rgb FA_STONE = {0.74, 0.70, 0.62};                              // protestant.ts:3367
const Rgb FA_STONE_D = {0.64, 0.60, 0.52};                            // protestant.ts:3368
const Rgb FA_DOOR = {0.34, 0.17, 0.09};                               // protestant.ts:3369
const Rgb FA_GLASS = {0.55, 0.62, 0.68};                              // protestant.ts:3370
const Rgb FA_GLASS_D = {0.20, 0.23, 0.28};                            // protestant.ts:3371
const Rgb FA_ZINC = {0.45, 0.47, 0.50};                               // protestant.ts:3372
constexpr double FA_H = 12.2;                // protestant.ts:3373 front and flank top
constexpr double FA_GROUND_H = 4.9;          // protestant.ts:3374 stone ground storey
constexpr double FA_PORTAL_U = 4.4, FA_PORTAL_W = 2.4, FA_PORTAL_H = 3.5;   // protestant.ts:3375
constexpr double FA_ARCH_R = 3.5, FA_ARCH_Y = 7.1;     // protestant.ts:3376 archivolt radius and spring height
constexpr double FA_CORNICE = 0.7;           // protestant.ts:3377 stone cornice depth
constexpr double FA_WIN_U0 = 10.2, FA_WIN_PITCH = 2.5, FA_WIN_W = 1.2;   // protestant.ts:3378 windows right of the portal
constexpr int FA_WIN_N = 3;
constexpr double FA_ROOF_U0 = 3.0, FA_ROOF_U1 = 14.5, FA_ROOF_V0 = 5.5, FA_ROOF_V1 = 22.0;   // protestant.ts:3379 glass roof footprint
constexpr double FA_ROOF_CURB = 0.5, FA_ROOF_RISE = 1.6;   // protestant.ts:3380

}  // namespace templeFoyerAme_ts

// protestant.ts:3386 templeFoyerAme
inline void templeFoyerAme(MeshBuilder& out, const Fit& fit) {
  using namespace templeFoyerAme_ts;
  const enframe::Frame F = enframe::registerRing(FA_RING_V, fit);
  enframe::Tools T = enframe::tools(out, F);
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:3388 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  const double L = jsHypot({FA_FB[0] - FA_FA[0], FA_FB[1] - FA_FA[1]});   // protestant.ts:3389
  const EN fu = {(FA_FB[0] - FA_FA[0]) / L, (FA_FB[1] - FA_FA[1]) / L}, fn = {fu[1], -fu[0]};   // protestant.ts:3390 fn: outward over the street
  auto EN_ = [&](double u, double v) -> EN { return {FA_FA[0] + fu[0] * u + fn[0] * v, FA_FA[1] + fu[1] * u + fn[1] * v}; };   // protestant.ts:3391 (TS EN)
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };   // protestant.ts:3392
  const V3 hint = {fn[0], fn[1], 0};   // protestant.ts:3393
  auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {   // protestant.ts:3394
    poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hint);
  };
  auto arch = [&](double uc, double y0, double w, double h, const Rgb& col, double v) {   // protestant.ts:3396
    const double r = w / 2, ys = y0 + h - r;
    std::vector<V3> pts = {P(uc - r, v, y0), P(uc + r, v, y0)};
    for (int i = 0; i <= 10; i++) { const double a = (double(i) / 10) * protestant_ts::PI; pts.push_back(P(uc - r * jsCos(a), v, ys + r * jsSin(a))); }
    poly(pts, col, hint);
  };
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, -v0), EN_(u1, -v0), EN_(u1, -v1), EN_(u0, -v1)}; };   // protestant.ts:3401

  // ---- the block, a stone ground storey and cornice on the front   (protestant.ts:3403)
  pr(FA_RING_V, 0, FA_H, FA_BRICK, FA_ZINC);   // protestant.ts:3404
  band(0, L, 0, FA_GROUND_H, 0.03, FA_STONE);   // protestant.ts:3405
  band(0, L, FA_GROUND_H, FA_GROUND_H + 0.35, 0.1, FA_STONE_D);   // protestant.ts:3406 string course
  band(0, L, FA_H - FA_CORNICE, FA_H, 0.14, FA_STONE_D);   // protestant.ts:3407 cornice
  band(0, L, FA_H - 0.1, FA_H + 0.45, 0.06, FA_STONE);   // protestant.ts:3408 parapet coping
  // stone pilasters either side of the front   (protestant.ts:3409)
  for (const double u : {0.0, L - 0.9}) pr({EN_(u, 0.0), EN_(u + 0.9, 0.0), EN_(u + 0.9, 0.18), EN_(u, 0.18)}, 0, FA_GROUND_H, FA_STONE_D, FA_STONE_D);   // protestant.ts:3410
  // ---- portal: pilastered jambs, hood on brackets, oak doors   (protestant.ts:3411)
  {   // protestant.ts:3412
    const double uc = FA_PORTAL_U, w = FA_PORTAL_W, h = FA_PORTAL_H;
    band(uc - w / 2 - 0.9, uc + w / 2 + 0.9, 0, h + 0.5, 0.1, FA_STONE_D);   // protestant.ts:3413
    band(uc - w / 2, uc + w / 2, 0, h, 0.2, FA_DOOR);   // protestant.ts:3414
    band(uc - w / 2 + 0.1, uc + w / 2 - 0.1, h - 0.7, h - 0.15, 0.24, FA_GLASS_D);   // protestant.ts:3415 door transom glass
    band(uc - 0.04, uc + 0.04, 0, h - 0.8, 0.26, tone(FA_DOOR, 0.6));   // protestant.ts:3416
    for (const double s : {-1.0, 1.0}) for (const EN yy : {EN{0.4, 1.4}, EN{1.6, 2.6}}) band(uc + s * (w / 4) - 0.35, uc + s * (w / 4) + 0.35, yy[0], yy[1], 0.24, tone(FA_DOOR, 1.25));   // protestant.ts:3417
    pr({EN_(uc - w / 2 - 1.1, -0.0), EN_(uc + w / 2 + 1.1, -0.0), EN_(uc + w / 2 + 1.1, 0.55), EN_(uc - w / 2 - 1.1, 0.55)}, h + 0.5, h + 0.8, FA_STONE, FA_STONE);   // protestant.ts:3418 the hood slab
    for (const double s : {-1.0, 1.0}) pr({EN_(uc + s * (w / 2 + 0.35) - 0.12, 0.0), EN_(uc + s * (w / 2 + 0.35) + 0.12, 0.0), EN_(uc + s * (w / 2 + 0.35) + 0.12, 0.3), EN_(uc + s * (w / 2 + 0.35) - 0.12, 0.3)}, h - 0.1, h + 0.5, FA_STONE_D, FA_STONE_D);   // protestant.ts:3419 brackets
  }
  // ---- great half-round archivolt over three windows split by colonnettes   (protestant.ts:3421)
  {   // protestant.ts:3422
    const double uc = FA_PORTAL_U, r = FA_ARCH_R, ys = FA_ARCH_Y;
    arch(uc, ys, 2 * r + 1.0, r + 0.5, FA_STONE_D, 0.08);   // protestant.ts:3423 outer ring (half disc)
    arch(uc, ys, 2 * r, r, FA_STONE, 0.11);   // protestant.ts:3424
    arch(uc, ys, 2 * r - 0.8, r - 0.4, FA_BRICK, 0.13);   // protestant.ts:3425 tympanum recess
    for (const double du : {-1.9, 0.0, 1.9}) {   // protestant.ts:3426
      const double w = du == 0 ? 1.3 : 1.35;   // protestant.ts:3427
      const double x = uc + du, y0 = ys + 0.3, h = du == 0 ? 2.4 : 2.0;   // protestant.ts:3428
      if (du == 0) band(x - w / 2, x + w / 2, y0, y0 + h, 0.15, FA_GLASS);   // protestant.ts:3429
      else band(x - w / 2, x + w / 2, y0, y0 + 1.6, 0.15, FA_GLASS);   // protestant.ts:3430
    }
    for (const double du : {-0.95, 0.95}) band(uc + du - 0.09, uc + du + 0.09, ys + 0.1, ys + 2.7, 0.18, FA_STONE);   // protestant.ts:3432 colonnettes
    band(uc - r - 0.5, uc + r + 0.5, ys - 0.2, ys + 0.1, 0.1, FA_STONE_D);   // protestant.ts:3433 impost course
    band(uc - 0.5, uc + 0.5, ys + r + 0.5, ys + r + 1.2, 0.1, FA_STONE);   // protestant.ts:3434 keystone
  }
  // ---- windows right of the portal: grilled at ground level, brick-framed above   (protestant.ts:3436)
  for (int i = 0; i < FA_WIN_N; i++) {   // protestant.ts:3437
    const double uc = FA_WIN_U0 + i * FA_WIN_PITCH;   // protestant.ts:3438
    band(uc - FA_WIN_W / 2, uc + FA_WIN_W / 2, 1.2, 3.8, 0.1, FA_GLASS_D);   // protestant.ts:3439
    band(uc - FA_WIN_W / 2 - 0.1, uc + FA_WIN_W / 2 + 0.1, 3.8, 3.95, 0.12, FA_STONE_D);   // protestant.ts:3440
    band(uc - FA_WIN_W / 2, uc + FA_WIN_W / 2, 6.0, 9.2, 0.07, FA_GLASS_D);   // protestant.ts:3441
    band(uc - FA_WIN_W / 2 - 0.1, uc + FA_WIN_W / 2 + 0.1, 5.85, 6.0, 0.1, FA_STONE_D);   // protestant.ts:3442
    band(uc - FA_WIN_W / 2 - 0.1, uc + FA_WIN_W / 2 + 0.1, 9.2, 9.35, 0.1, FA_STONE_D);   // protestant.ts:3443
  }
  // ---- the glass roof: a curb and a low ridged lantern over the hall   (protestant.ts:3445)
  {   // protestant.ts:3446
    const double y0 = FA_H + 0.02, y1 = y0 + FA_ROOF_CURB, ym = y1 + FA_ROOF_RISE;
    const double um = (FA_ROOF_U0 + FA_ROOF_U1) / 2;   // protestant.ts:3447
    pr(rect(FA_ROOF_U0, FA_ROOF_U1, FA_ROOF_V0, FA_ROOF_V1), y0, y1, FA_STONE_D, FA_STONE_D);   // protestant.ts:3448
    const double v0 = -FA_ROOF_V0, v1 = -FA_ROOF_V1;   // protestant.ts:3449
    poly({P(FA_ROOF_U0, v0, y1), P(um, v0, ym), P(um, v1, ym), P(FA_ROOF_U0, v1, y1)}, FA_GLASS, V3{-fu[0] * 0.5, -fu[1] * 0.5, 1});   // protestant.ts:3450
    poly({P(FA_ROOF_U1, v0, y1), P(um, v0, ym), P(um, v1, ym), P(FA_ROOF_U1, v1, y1)}, tone(FA_GLASS, 0.92), V3{fu[0] * 0.5, fu[1] * 0.5, 1});   // protestant.ts:3451
    poly({P(FA_ROOF_U0, v0, y1), P(FA_ROOF_U1, v0, y1), P(um, v0, ym)}, FA_GLASS_D, hint);   // protestant.ts:3452
    poly({P(FA_ROOF_U0, v1, y1), P(FA_ROOF_U1, v1, y1), P(um, v1, ym)}, FA_GLASS_D, V3{-hint[0], -hint[1], 0});   // protestant.ts:3453
    for (int k = 1; k < 5; k++) {   // protestant.ts:3454 glazing bars
      const double v = v0 + (v1 - v0) * (double(k) / 5);
      poly({P(FA_ROOF_U0, v, y1 + 0.02), P(um, v, ym + 0.02), P(um, v - 0.06, ym + 0.02), P(FA_ROOF_U0, v - 0.06, y1 + 0.02)}, FA_STONE_D, V3{0, 0, 1});   // protestant.ts:3455
      poly({P(FA_ROOF_U1, v, y1 + 0.02), P(um, v, ym + 0.02), P(um, v - 0.06, ym + 0.02), P(FA_ROOF_U1, v - 0.06, y1 + 0.02)}, FA_STONE_D, V3{0, 0, 1});   // protestant.ts:3456
    }
  }
}

}  // namespace geo
