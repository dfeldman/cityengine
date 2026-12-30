// landmarks/paris/protestant.ts — Temple des Batignolles (pale-limestone Gothic-Romanesque temple, 1860s). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace templeBatignolles_ts {
using enframe::EN;
using enframe::tone;

constexpr std::array<EN, 41> BG_RING = {EN{-675.2, 2511.2}, EN{-676.0, 2510.9}, EN{-677.2, 2510.5}, EN{-685.4, 2508.0}, EN{-688.5, 2507.0}, EN{-689.1, 2509.0}, EN{-691.2, 2516.4}, EN{-694.5, 2515.4}, EN{-702.9, 2513.0}, EN{-702.2, 2510.3}, EN{-698.9, 2511.2}, EN{-695.1, 2512.3}, EN{-693.0, 2505.6}, EN{-696.7, 2504.4}, EN{-696.1, 2502.7}, EN{-696.4, 2502.8}, EN{-696.7, 2502.3}, EN{-696.2, 2502.0}, EN{-693.7, 2494.0}, EN{-693.8, 2493.6}, EN{-693.3, 2493.4}, EN{-693.1, 2493.8}, EN{-689.6, 2494.6}, EN{-688.4, 2490.9}, EN{-689.0, 2490.7}, EN{-688.8, 2490.1}, EN{-688.2, 2490.3}, EN{-687.0, 2486.5}, EN{-687.6, 2486.2}, EN{-687.5, 2485.6}, EN{-686.7, 2485.8}, EN{-685.7, 2482.2}, EN{-686.3, 2482.0}, EN{-686.1, 2481.2}, EN{-685.5, 2481.3}, EN{-684.2, 2477.0}, EN{-670.0, 2481.4}, EN{-664.3, 2483.1}, EN{-667.4, 2492.8}, EN{-670.3, 2502.3}, EN{-673.3, 2511.8}};   // protestant.ts:3274 (ring of the plot, absolute metres)
constexpr EN BG_FA = {-684.2, 2477.0}, BG_FB = {-664.3, 2483.1};   // protestant.ts:3262 the front, viewer's left to right
const Rgb BG_STONE = {0.80, 0.76, 0.67};                  // protestant.ts:3263
const Rgb BG_STONE_D = {0.74, 0.68, 0.55};                // protestant.ts:3264
const Rgb BG_SLATE = {0.27, 0.28, 0.31};                  // protestant.ts:3265
const Rgb BG_DOOR = {0.15, 0.20, 0.40};                   // protestant.ts:3266
const Rgb BG_GLASS = {0.17, 0.20, 0.26};                  // protestant.ts:3267
const Rgb BG_IRON = {0.12, 0.12, 0.13};                   // protestant.ts:3268
constexpr double BG_EAVE = 8.0;                           // protestant.ts:3269 the whole plan, and the wing cornice
constexpr double BG_NAVE_U0 = 0.06, BG_NAVE_U1 = 9.6, BG_NAVE_D = 28.0;   // protestant.ts:3270
constexpr double BG_NAVE_EAVE = 9.6, BG_NAVE_APEX = 14.6;                // protestant.ts:3271
constexpr double BG_TOWER_U0 = 9.6, BG_TOWER_U1 = 14.6, BG_TOWER_D = 5.0;   // protestant.ts:3272
constexpr double BG_TOWER_CORN = 19.0, BG_BELFRY_Y0 = 14.6, BG_BELFRY_Y1 = 18.2, BG_SPIRE_TOP = 31.0;   // protestant.ts:3273
constexpr double BG_WING_U0 = 14.6, BG_WING_U1 = 20.7, BG_WING_D = 11.0, BG_WING_RISE = 2.6;   // protestant.ts:3274+
constexpr double BG_PORTAL_U = 3.0, BG_PORTAL_W = 2.4, BG_PORTAL_H = 4.2;
constexpr double BG_ROSE_U = 4.8, BG_ROSE_Y = 5.9, BG_ROSE_H = 3.6;

}  // namespace templeBatignolles_ts

// protestant.ts:3274 templeBatignolles
inline void templeBatignolles(MeshBuilder& out, const Fit& fit) {
  using namespace templeBatignolles_ts;
  const std::vector<EN> ringV(BG_RING.begin(), BG_RING.end());
  const enframe::Frame F = enframe::registerRing(ringV, fit);
  enframe::Tools T = enframe::tools(out, F);
  const auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top) {
    T.prism(ring, lo, hi, side, top);
  };
  const auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  // protestant.ts:3283 frame
  const double L = jsHypot({BG_FB[0] - BG_FA[0], BG_FB[1] - BG_FA[1]});
  const EN fu = {(BG_FB[0] - BG_FA[0]) / L, (BG_FB[1] - BG_FA[1]) / L}, fn = {fu[1], -fu[0]};   // fn: outward over the street
  const auto EN_ = [&](double u, double v) -> EN { return {BG_FA[0] + fu[0] * u + fn[0] * v, BG_FA[1] + fu[1] * u + fn[1] * v}; };
  const auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };
  const V3 hint = {fn[0], fn[1], 0};
  const auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {
    poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hint);
  };
  const auto arch = [&](double uc, double y0, double w, double h, const Rgb& col, double v) {
    const double r = w / 2, ys = y0 + h - r;
    std::vector<V3> pts = {P(uc - r, v, y0), P(uc + r, v, y0)};
    for (int i = 0; i <= 8; i++) { const double a = (double(i) / 8) * protestant_ts::PI; pts.push_back(P(uc - r * jsCos(a), v, ys + r * jsSin(a))); }
    poly(pts, col, hint);
  };
  const auto lancet = [&](double uc, double y0, double w, double h, double v, bool frame = true) {
    if (frame) arch(uc, y0 - 0.12, w + 0.4, h + 0.2, BG_STONE_D, v);
    arch(uc, y0, w, h, BG_GLASS, v + 0.05);
  };
  const double mid = (BG_NAVE_U0 + BG_NAVE_U1) / 2;

  // protestant.ts:3297 the whole plan, then the nave under its ridge
  pr(ringV, 0, BG_EAVE, BG_STONE, BG_SLATE);
  pr({EN_(BG_NAVE_U0, -0.02), EN_(BG_NAVE_U1, -0.02), EN_(BG_NAVE_U1, -BG_NAVE_D), EN_(BG_NAVE_U0, -BG_NAVE_D)}, 0, BG_NAVE_EAVE, BG_STONE, std::nullopt);
  {
    const double y0 = BG_NAVE_EAVE - 0.05, vB = -BG_NAVE_D;
    poly({P(BG_NAVE_U0, 0, y0), P(mid, 0, BG_NAVE_APEX), P(mid, vB, BG_NAVE_APEX), P(BG_NAVE_U0, vB, y0)}, BG_SLATE, {-fu[0] * 0.5, -fu[1] * 0.5, 1});
    poly({P(BG_NAVE_U1, 0, y0), P(mid, 0, BG_NAVE_APEX), P(mid, vB, BG_NAVE_APEX), P(BG_NAVE_U1, vB, y0)}, tone(BG_SLATE, 0.92), {fu[0] * 0.5, fu[1] * 0.5, 1});
    poly({P(BG_NAVE_U0, 0.01, y0), P(BG_NAVE_U1, 0.01, y0), P(mid, 0.01, BG_NAVE_APEX)}, BG_STONE, hint);   // front gable
    // corbelled rake bands
    poly({P(BG_NAVE_U0 - 0.08, 0.12, y0 - 0.1), P(mid, 0.12, BG_NAVE_APEX + 0.08), P(mid, 0.12, BG_NAVE_APEX - 0.28), P(BG_NAVE_U0 - 0.08, 0.12, y0 - 0.4)}, BG_STONE_D, hint);
    poly({P(BG_NAVE_U1 + 0.08, 0.12, y0 - 0.1), P(mid, 0.12, BG_NAVE_APEX + 0.08), P(mid, 0.12, BG_NAVE_APEX - 0.28), P(BG_NAVE_U1 + 0.08, 0.12, y0 - 0.4)}, BG_STONE_D, hint);
    band(mid - 0.06, mid + 0.06, BG_NAVE_APEX, BG_NAVE_APEX + 1.4, 0.1, BG_STONE_D);                           // cross
    band(mid - 0.4, mid + 0.4, BG_NAVE_APEX + 0.75, BG_NAVE_APEX + 0.95, 0.1, BG_STONE_D);
  }
  // protestant.ts:3320 the wing: a slate shed rising backward, side cheeks
  {
    const double y0 = BG_EAVE - 0.02, y1 = BG_EAVE + BG_WING_RISE, vB = -BG_WING_D;
    poly({P(BG_WING_U0, 0, y0), P(BG_WING_U1, 0, y0), P(BG_WING_U1, vB, y1), P(BG_WING_U0, vB, y1)}, BG_SLATE, {fn[0] * 0.5, fn[1] * 0.5, 1});
    poly({P(BG_WING_U1, 0, y0), P(BG_WING_U1, vB, y0), P(BG_WING_U1, vB, y1)}, BG_STONE, {fu[0], fu[1], 0});
    poly({P(BG_WING_U0, 0, y0), P(BG_WING_U0, vB, y0), P(BG_WING_U0, vB, y1)}, BG_STONE, {-fu[0], -fu[1], 0});
    // dormer on the wing roof
    band(16.9, 18.3, 8.6, 10.0, 0.1, BG_STONE_D); band(17.1, 18.1, 8.8, 9.9, 0.15, BG_GLASS);
    poly({P(16.8, 0.1, 10.0), P(18.4, 0.1, 10.0), P(17.6, 0.1, 10.7)}, BG_SLATE, hint);
  }
  // protestant.ts:3334 tower: shaft, corbel cornice, belfry louvres, slate spire
  {
    const double u0 = BG_TOWER_U0, u1 = BG_TOWER_U1, d = BG_TOWER_D, uc = (u0 + u1) / 2;
    pr({EN_(u0, -0.02), EN_(u1, -0.02), EN_(u1, -d), EN_(u0, -d)}, 0, BG_TOWER_CORN, BG_STONE, BG_STONE_D);
    band(u0 - 0.25, u1 + 0.25, BG_TOWER_CORN - 0.5, BG_TOWER_CORN + 0.1, 0.18, BG_STONE_D);
    band(u0 - 0.1, u1 + 0.1, BG_EAVE - 0.3, BG_EAVE, 0.08, BG_STONE_D);
    for (const double y : {4.4, 11.6}) lancet(uc, y, 0.55, 1.9, 0.02);
    for (const double du : {-1.35, 0.0, 1.35}) lancet(uc + du, BG_BELFRY_Y0, 0.62, BG_BELFRY_Y1 - BG_BELFRY_Y0, 0.02, false);
    const double sp = 2.2, y0 = BG_TOWER_CORN + 0.1;
    const V3 tip = P(uc, -d / 2, BG_SPIRE_TOP);
    // corners in order: front-left, front-right, back-right, back-left
    const V3 fl = P(uc - sp, 0.1, y0), fr = P(uc + sp, 0.1, y0), br = P(uc + sp, -d + 0.2, y0), bl = P(uc - sp, -d + 0.2, y0);
    poly({fl, fr, tip}, BG_SLATE, {fn[0], fn[1], 0.4});
    poly({fr, br, tip}, tone(BG_SLATE, 0.9), {fu[0], fu[1], 0.4});
    poly({br, bl, tip}, tone(BG_SLATE, 0.85), {-fn[0], -fn[1], 0.4});
    poly({bl, fl, tip}, tone(BG_SLATE, 0.95), {-fu[0], -fu[1], 0.4});
    band(uc - 0.05, uc + 0.05, BG_SPIRE_TOP, BG_SPIRE_TOP + 1.3, 0, BG_STONE_D);
  }
  // protestant.ts:3361 string courses and cornices along the front
  band(0.06, BG_WING_U1, 3.55, 3.75, 0.08, BG_STONE_D);
  band(0.06, BG_WING_U1, BG_EAVE - 0.35, BG_EAVE + 0.02, 0.14, BG_STONE_D);
  // protestant.ts:3366 portal: stepped jambs, deep arch, door, tympanum
  {
    const double uc = BG_PORTAL_U, w = BG_PORTAL_W, h = BG_PORTAL_H;
    arch(uc, 0, w + 1.5, h + 1.2, BG_STONE_D, 0.12);
    arch(uc, 0, w + 0.7, h + 0.4, tone(BG_STONE, 0.9), 0.2);
    arch(uc, 0, w, h, BG_DOOR, 0.26);
    band(uc - 0.04, uc + 0.04, 0, h - 1.1, 0.3, tone(BG_DOOR, 0.6));
    for (const double s : {-1.0, 1.0}) band(uc + s * (w / 2 + 0.55) - 0.15, uc + s * (w / 2 + 0.55) + 0.15, 0, 2.3, 0.3, BG_STONE_D);   // shafts
    arch(uc, h - 0.9, w - 0.4, 1.0, BG_GLASS, 0.3);
  }
  // protestant.ts:3381 great round arch over three lancets in the gable, oculus above
  {
    const double uc = BG_ROSE_U, y0 = BG_ROSE_Y;
    arch(uc, y0 - 0.6, 4.6, BG_ROSE_H + 1.6, BG_STONE_D, 0.1);
    arch(uc, y0 - 0.5, 4.1, BG_ROSE_H + 1.3, tone(BG_STONE, 0.93), 0.16);
    for (const double du : {-1.2, 0.0, 1.2}) lancet(uc + du, y0, 0.8, du == 0.0 ? BG_ROSE_H : BG_ROSE_H - 0.5, 0.22);
    std::vector<V3> ring;
    for (int i = 0; i < 12; i++) { const double a = (double(i) / 12) * protestant_ts::PI * 2; ring.push_back(P(mid + 0.28 * jsCos(a), 0.1, 12.0 + 0.28 * jsSin(a))); }
    poly(ring, BG_GLASS, hint);
  }
  // protestant.ts:3393 presbytery: blue door, ground arches, upper two-light windows
  {
    band(15.1, 16.3, 0, 2.9, 0.1, BG_STONE_D);
    arch(15.7, 0, 1.3, 3.4, BG_DOOR, 0.18);
    for (const double uc : {17.7, 19.5}) { arch(uc, 0, 1.0, 3.2, BG_STONE_D, 0.1); arch(uc, 0.15, 0.8, 2.9, BG_GLASS, 0.16); }
    for (const double uc : {16.6, 19.0})
      for (const double s : {-1.0, 1.0}) { band(uc + s * 0.4 - 0.33, uc + s * 0.4 + 0.33, 4.3, 6.9, 0.05, BG_STONE_D); band(uc + s * 0.4 - 0.25, uc + s * 0.4 + 0.25, 4.45, 6.75, 0.1, BG_GLASS); }
  }
  // protestant.ts:3405 small barred window beside the portal
  band(7.1, 8.0, 1.6, 3.1, 0.08, BG_IRON);
}

}  // namespace geo
