// landmarks/paris/protestant.ts — egliseSaintPierre (Église luthérienne Saint-Pierre, rue Manin). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace egliseSaintPierre_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:3146 the footprint ring
const std::vector<EN> SP_RING = {EN{3510.7, 2292.5}, EN{3507.5, 2294.8}, EN{3504.8, 2296.7}, EN{3504.6, 2296.9}, EN{3504.4, 2297.3}, EN{3494.7, 2294.7}, EN{3495.8, 2290.9}, EN{3499.7, 2288.4}, EN{3513.0, 2278.7}, EN{3515.8, 2282.4}, EN{3518.1, 2285.4}, EN{3518.9, 2286.6}};
constexpr EN SP_FA = {3494.7, 2294.7}, SP_FB = {3504.4, 2297.3};   // protestant.ts:3147 street front, viewer's right to left
const Rgb SP_BRICK = {0.66, 0.31, 0.19};   // protestant.ts:3148
const Rgb SP_STONE = {0.80, 0.75, 0.62};    // protestant.ts:3149
const Rgb SP_SLATE = {0.27, 0.28, 0.31};    // protestant.ts:3150
const Rgb SP_TIMBER = {0.39, 0.41, 0.44};   // protestant.ts:3151
const Rgb SP_DOOR = {0.27, 0.15, 0.09};     // protestant.ts:3152
const Rgb SP_GLASS = {0.18, 0.22, 0.28};    // protestant.ts:3153
const Rgb SP_GOLD = {0.80, 0.64, 0.26};     // protestant.ts:3154
const Rgb SP_IRON = {0.12, 0.12, 0.13};     // protestant.ts:3155
constexpr double SP_EAVE = 5.8;              // protestant.ts:3156 side-wing cornice
constexpr double SP_SIDE_RISE = 2.0;         // protestant.ts:3157 side slate roofs rise over SP_SIDE_D
constexpr double SP_SIDE_D = 3.6;            // protestant.ts:3158
constexpr double SP_NAVE_U0 = 2.8, SP_NAVE_U1 = 7.2;   // protestant.ts:3159 gabled bay
constexpr double SP_NAVE_D = 6.4;            // protestant.ts:3160 keeps the bay inside the ring
constexpr double SP_NAVE_EAVE = 7.8;         // protestant.ts:3161 gable shoulders
constexpr double SP_APEX = 10.3;             // protestant.ts:3162
constexpr double SP_BASE_H = 2.5;            // protestant.ts:3163 stone ground storey
constexpr double SP_WIN_Y0 = 2.8, SP_WIN_Y1 = 4.6;   // protestant.ts:3164
constexpr double SP_WIN_PAIR_W = 1.8;        // protestant.ts:3165
const double SP_WIN_U[2] = {1.95, 8.05};     // protestant.ts:3166 pair centres (right, left)
constexpr double SP_DOOR_W = 1.5, SP_DOOR_H = 3.7;   // protestant.ts:3167
constexpr double SP_HOOD_Y = 5.5, SP_HOOD_RISE = 2.4, SP_HOOD_HW = 1.9;   // protestant.ts:3168
constexpr double SP_OCULUS_Y = 8.1, SP_OCULUS_R = 0.55;   // protestant.ts:3169
constexpr double SP_DORMER_Y = 6.0, SP_DORMER_W = 1.0, SP_DORMER_H = 1.6;   // protestant.ts:3170

}  // namespace egliseSaintPierre_ts

// protestant.ts:3172 egliseSaintPierre
inline void egliseSaintPierre(MeshBuilder& out, const Fit& fit) {
  const double PI = protestant_ts::PI;   // Math.PI
  const enframe::Frame F = enframe::registerRing(egliseSaintPierre_ts::SP_RING, fit);   // protestant.ts:3173
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:3173
  auto pr = [&](const std::vector<enframe::EN>& rg, double lo, double hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(rg, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:3174 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };   // protestant.ts:3174
  const double L = jsHypot({egliseSaintPierre_ts::SP_FB[0] - egliseSaintPierre_ts::SP_FA[0], egliseSaintPierre_ts::SP_FB[1] - egliseSaintPierre_ts::SP_FA[1]});   // protestant.ts:3175
  const enframe::EN fu = {(egliseSaintPierre_ts::SP_FB[0] - egliseSaintPierre_ts::SP_FA[0]) / L, (egliseSaintPierre_ts::SP_FB[1] - egliseSaintPierre_ts::SP_FA[1]) / L};   // protestant.ts:3176
  const enframe::EN fn = {-fu[1], fu[0]};   // protestant.ts:3176
  auto EN_ = [&](double u, double v) -> enframe::EN { return {egliseSaintPierre_ts::SP_FA[0] + fu[0] * u + fn[0] * v, egliseSaintPierre_ts::SP_FA[1] + fu[1] * u + fn[1] * v}; };   // protestant.ts:3177
  auto P = [&](double u, double v, double y) -> V3 { const enframe::EN p = EN_(u, v); return {p[0], p[1], y}; };   // protestant.ts:3178
  const V3 hint = {fn[0], fn[1], 0};   // protestant.ts:3179
  auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {   // protestant.ts:3180
    poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hint);
  };
  auto arch = [&](double uc, double y0, double w, double h, const Rgb& col, double v) {   // protestant.ts:3182
    const double r = w / 2, ys = y0 + h - r;
    std::vector<V3> pts = {P(uc - r, v, y0), P(uc + r, v, y0)};
    for (int i = 0; i <= 8; i++) { const double a = (double(i) / 8) * PI; pts.push_back(P(uc - r * jsCos(a), v, ys + r * jsSin(a))); }   // protestant.ts:3184
    poly(pts, col, hint);
  };
  const double mid = (egliseSaintPierre_ts::SP_NAVE_U0 + egliseSaintPierre_ts::SP_NAVE_U1) / 2;   // protestant.ts:3186

  // ---- body over the whole plan, then the gabled bay   (protestant.ts:3188)
  pr(egliseSaintPierre_ts::SP_RING, 0.0, egliseSaintPierre_ts::SP_EAVE, egliseSaintPierre_ts::SP_BRICK, egliseSaintPierre_ts::SP_SLATE);   // protestant.ts:3189
  pr({EN_(egliseSaintPierre_ts::SP_NAVE_U0, 0), EN_(egliseSaintPierre_ts::SP_NAVE_U1, 0), EN_(egliseSaintPierre_ts::SP_NAVE_U1, -egliseSaintPierre_ts::SP_NAVE_D), EN_(egliseSaintPierre_ts::SP_NAVE_U0, -egliseSaintPierre_ts::SP_NAVE_D)}, 0.0, egliseSaintPierre_ts::SP_NAVE_EAVE, egliseSaintPierre_ts::SP_BRICK, egliseSaintPierre_ts::SP_SLATE);   // protestant.ts:3190
  {   // protestant.ts:3191
    const double y0 = egliseSaintPierre_ts::SP_NAVE_EAVE - 0.05, vB = -egliseSaintPierre_ts::SP_NAVE_D;
    poly({P(egliseSaintPierre_ts::SP_NAVE_U0, 0, y0), P(mid, 0, egliseSaintPierre_ts::SP_APEX), P(mid, vB, egliseSaintPierre_ts::SP_APEX), P(egliseSaintPierre_ts::SP_NAVE_U0, vB, y0)}, egliseSaintPierre_ts::SP_SLATE, V3{-fu[0] * 0.5, -fu[1] * 0.5, 1});   // protestant.ts:3192
    poly({P(egliseSaintPierre_ts::SP_NAVE_U1, 0, y0), P(mid, 0, egliseSaintPierre_ts::SP_APEX), P(mid, vB, egliseSaintPierre_ts::SP_APEX), P(egliseSaintPierre_ts::SP_NAVE_U1, vB, y0)}, enframe::tone(egliseSaintPierre_ts::SP_SLATE, 0.92), V3{fu[0] * 0.5, fu[1] * 0.5, 1});   // protestant.ts:3193
    poly({P(egliseSaintPierre_ts::SP_NAVE_U0, 0, y0), P(egliseSaintPierre_ts::SP_NAVE_U1, 0, y0), P(mid, 0, egliseSaintPierre_ts::SP_APEX)}, egliseSaintPierre_ts::SP_BRICK, hint);   // protestant.ts:3194 front gable
    poly({P(egliseSaintPierre_ts::SP_NAVE_U0 - 0.1, 0.1, y0 - 0.1), P(mid, 0.1, egliseSaintPierre_ts::SP_APEX + 0.08), P(mid, 0.1, egliseSaintPierre_ts::SP_APEX - 0.22), P(egliseSaintPierre_ts::SP_NAVE_U0 - 0.1, 0.1, y0 - 0.36)}, egliseSaintPierre_ts::SP_STONE, hint);   // protestant.ts:3195 rake bands
    poly({P(egliseSaintPierre_ts::SP_NAVE_U1 + 0.1, 0.1, y0 - 0.1), P(mid, 0.1, egliseSaintPierre_ts::SP_APEX + 0.08), P(mid, 0.1, egliseSaintPierre_ts::SP_APEX - 0.22), P(egliseSaintPierre_ts::SP_NAVE_U1 + 0.1, 0.1, y0 - 0.36)}, egliseSaintPierre_ts::SP_STONE, hint);   // protestant.ts:3196
  }
  // side slate roofs, rising away from the street toward the bay   (protestant.ts:3198)
  const double sideAB[2][3] = {{0.0, egliseSaintPierre_ts::SP_NAVE_U0, 1.0}, {egliseSaintPierre_ts::SP_NAVE_U1, L, -1.0}};   // protestant.ts:3199
  for (const auto& q : sideAB) {
    const double a = q[0], b = q[1], s = q[2];
    const double y0 = egliseSaintPierre_ts::SP_EAVE - 0.02, y1 = egliseSaintPierre_ts::SP_EAVE + egliseSaintPierre_ts::SP_SIDE_RISE;   // protestant.ts:3200
    poly({P(a, 0, y0), P(b, 0, y0), P(b, -egliseSaintPierre_ts::SP_SIDE_D, y1), P(a, -egliseSaintPierre_ts::SP_SIDE_D, y1)}, egliseSaintPierre_ts::SP_SLATE, V3{fn[0] * 0.5, fn[1] * 0.5, 1});   // protestant.ts:3201
    const double e = s > 0 ? a : b;   // protestant.ts:3202
    poly({P(e, 0, y0), P(e, -egliseSaintPierre_ts::SP_SIDE_D, y0), P(e, -egliseSaintPierre_ts::SP_SIDE_D, y1)}, egliseSaintPierre_ts::SP_BRICK, V3{-fu[0] * s, -fu[1] * s, 0});   // protestant.ts:3203
  }
  // ---- ground storey, cornice, string   (protestant.ts:3205)
  band(0, L, 0, egliseSaintPierre_ts::SP_BASE_H, 0.06, egliseSaintPierre_ts::SP_STONE);   // protestant.ts:3206
  band(0, L, egliseSaintPierre_ts::SP_EAVE - 0.22, egliseSaintPierre_ts::SP_EAVE + 0.02, 0.1, egliseSaintPierre_ts::SP_STONE);   // protestant.ts:3207
  // ---- twin windows either side of the portal, stone surrounds   (protestant.ts:3208)
  for (const double uc : egliseSaintPierre_ts::SP_WIN_U) {   // protestant.ts:3209
    const double w = egliseSaintPierre_ts::SP_WIN_PAIR_W;
    band(uc - w / 2 - 0.15, uc + w / 2 + 0.15, egliseSaintPierre_ts::SP_WIN_Y0 - 0.15, egliseSaintPierre_ts::SP_WIN_Y1 + 0.15, 0.07, egliseSaintPierre_ts::SP_STONE);   // protestant.ts:3210
    for (const int s : {-1, 1}) band(uc + s * 0.45 - 0.37, uc + s * 0.45 + 0.37, egliseSaintPierre_ts::SP_WIN_Y0, egliseSaintPierre_ts::SP_WIN_Y1, 0.11, egliseSaintPierre_ts::SP_GLASS);   // protestant.ts:3211
    band(uc - 0.03, uc + 0.03, egliseSaintPierre_ts::SP_WIN_Y0, egliseSaintPierre_ts::SP_WIN_Y1, 0.13, egliseSaintPierre_ts::SP_STONE);   // protestant.ts:3212
    band(uc - w / 2 + 0.15, uc + w / 2 - 0.15, 0.75, 1.75, 0.1, egliseSaintPierre_ts::SP_IRON);   // protestant.ts:3213 barred basement window
  }
  band(0.7, 1.7, 0.4, 2.2, 0.0, egliseSaintPierre_ts::SP_DOOR);   // protestant.ts:3214 small side door (viewer's right)
  band(0.7, 1.7, 0.4, 2.2, 0.1, egliseSaintPierre_ts::SP_DOOR);   // protestant.ts:3215
  // ---- portal: stone jambs, arched door, gold tympanum, lettering band, iron gate   (protestant.ts:3216)
  for (const int s : {-1, 1}) band(mid + s * (egliseSaintPierre_ts::SP_DOOR_W / 2 + 0.2) - 0.18, mid + s * (egliseSaintPierre_ts::SP_DOOR_W / 2 + 0.2) + 0.18, 0, egliseSaintPierre_ts::SP_DOOR_H + 0.4, 0.09, egliseSaintPierre_ts::SP_STONE);   // protestant.ts:3217
  arch(mid, 0.1, egliseSaintPierre_ts::SP_DOOR_W, egliseSaintPierre_ts::SP_DOOR_H - 0.1, egliseSaintPierre_ts::SP_DOOR, 0.12);   // protestant.ts:3218
  band(mid - 0.03, mid + 0.03, 0.1, egliseSaintPierre_ts::SP_DOOR_H - 0.9, 0.15, enframe::tone(egliseSaintPierre_ts::SP_DOOR, 0.6));   // protestant.ts:3219
  band(mid - egliseSaintPierre_ts::SP_DOOR_W / 2 - 0.35, mid + egliseSaintPierre_ts::SP_DOOR_W / 2 + 0.35, egliseSaintPierre_ts::SP_DOOR_H + 0.4, egliseSaintPierre_ts::SP_DOOR_H + 0.75, 0.1, egliseSaintPierre_ts::SP_GOLD);   // protestant.ts:3220 ÉGLISE ÉVANGÉLIQUE
  arch(mid, egliseSaintPierre_ts::SP_DOOR_H + 0.75, egliseSaintPierre_ts::SP_DOOR_W + 0.6, 1.1, egliseSaintPierre_ts::SP_GOLD, 0.1);   // protestant.ts:3221 tympanum
  for (int k = 0; k <= 8; k++) {   // protestant.ts:3222
    const double kk = k;
    band(mid - egliseSaintPierre_ts::SP_DOOR_W / 2 + (egliseSaintPierre_ts::SP_DOOR_W * kk) / 8 - 0.02, mid - egliseSaintPierre_ts::SP_DOOR_W / 2 + (egliseSaintPierre_ts::SP_DOOR_W * kk) / 8 + 0.02, 0.1, 1.2, 0.16, egliseSaintPierre_ts::SP_IRON);
  }
  band(mid - egliseSaintPierre_ts::SP_DOOR_W / 2, mid + egliseSaintPierre_ts::SP_DOOR_W / 2, 1.1, 1.18, 0.16, egliseSaintPierre_ts::SP_IRON);   // protestant.ts:3223
  // ---- timber hood over the portal (flat on the face: a grey triangular frame with an inner arch)   (protestant.ts:3225)
  {
    const double hw = egliseSaintPierre_ts::SP_HOOD_HW, y0 = egliseSaintPierre_ts::SP_HOOD_Y, y1 = egliseSaintPierre_ts::SP_HOOD_Y + egliseSaintPierre_ts::SP_HOOD_RISE, v = 0.1;   // protestant.ts:3226
    poly({P(mid - hw, v, y0), P(mid + hw, v, y0), P(mid, v, y1)}, egliseSaintPierre_ts::SP_TIMBER, hint);   // protestant.ts:3227
    poly({P(mid - hw * 0.62, v + 0.03, y0 + 0.2), P(mid + hw * 0.62, v + 0.03, y0 + 0.2), P(mid, v + 0.03, y1 - 0.65)}, egliseSaintPierre_ts::SP_BRICK, hint);   // protestant.ts:3228
    arch(mid, y0 - 0.05, hw * 1.0, hw * 0.55, enframe::tone(egliseSaintPierre_ts::SP_TIMBER, 0.8), v + 0.05);   // protestant.ts:3229
    band(mid - 0.05, mid + 0.05, y0, y1 - 0.5, v + 0.06, enframe::tone(egliseSaintPierre_ts::SP_TIMBER, 0.8));   // protestant.ts:3232
  }
  // ---- oculus, cross   (protestant.ts:3234)
  {
    const double cy = egliseSaintPierre_ts::SP_OCULUS_Y, r = egliseSaintPierre_ts::SP_OCULUS_R;   // protestant.ts:3235
    std::vector<V3> ringV, glV;
    for (int i = 0; i < 16; i++) {   // protestant.ts:3236
      const double a = (double(i) / 16) * PI * 2;
      ringV.push_back(P(mid + (r + 0.18) * jsCos(a), 0.08, cy + (r + 0.18) * jsSin(a)));
      glV.push_back(P(mid + r * jsCos(a), 0.12, cy + r * jsSin(a)));
    }
    poly(ringV, egliseSaintPierre_ts::SP_STONE, hint);   // protestant.ts:3237
    poly(glV, egliseSaintPierre_ts::SP_GLASS, hint);
    band(mid - 0.07, mid + 0.07, egliseSaintPierre_ts::SP_APEX + 0.05, egliseSaintPierre_ts::SP_APEX + 1.1, 0.1, egliseSaintPierre_ts::SP_STONE);   // protestant.ts:3238
    band(mid - 0.32, mid + 0.32, egliseSaintPierre_ts::SP_APEX + 0.65, egliseSaintPierre_ts::SP_APEX + 0.85, 0.1, egliseSaintPierre_ts::SP_STONE);
  }
  // ---- dormers on the side roofs   (protestant.ts:3240)
  for (const double uc : egliseSaintPierre_ts::SP_WIN_U) {   // protestant.ts:3241
    const double w = egliseSaintPierre_ts::SP_DORMER_W, y0 = egliseSaintPierre_ts::SP_DORMER_Y;
    band(uc - w / 2, uc + w / 2, y0, y0 + egliseSaintPierre_ts::SP_DORMER_H, 0.04, egliseSaintPierre_ts::SP_STONE);   // protestant.ts:3242
    band(uc - w / 2 + 0.12, uc + w / 2 - 0.12, y0 + 0.15, y0 + egliseSaintPierre_ts::SP_DORMER_H - 0.15, 0.08, egliseSaintPierre_ts::SP_GLASS);   // protestant.ts:3243
    poly({P(uc - w / 2 - 0.1, 0.1, y0 + egliseSaintPierre_ts::SP_DORMER_H), P(uc + w / 2 + 0.1, 0.1, y0 + egliseSaintPierre_ts::SP_DORMER_H), P(uc, 0.1, y0 + egliseSaintPierre_ts::SP_DORMER_H + 0.55)}, egliseSaintPierre_ts::SP_SLATE, hint);   // protestant.ts:3244
  }
}

}  // namespace geo
