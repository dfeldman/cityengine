// landmarks/paris/protestant.ts — egliseTrinite (Église de la Sainte-Trinité, rue Godefroy). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace egliseTrinite_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:2941 the footprint ring
const std::vector<EN> TR_RING = {EN{1880.98, -3181.25}, EN{1883.86, -3191.58}, EN{1884.15, -3191.51}, EN{1885.68, -3197.07}, EN{1888.24, -3202.48}, EN{1888.70, -3202.25}, EN{1887.40, -3199.53}, EN{1891.36, -3198.46}, EN{1894.59, -3197.58}, EN{1895.37, -3198.88}, EN{1897.67, -3197.69}, EN{1899.73, -3196.63}, EN{1897.68, -3189.33}, EN{1896.96, -3186.52}, EN{1894.55, -3187.24}, EN{1895.49, -3190.61}, EN{1893.55, -3191.14}, EN{1891.80, -3184.89}, EN{1895.17, -3183.93}, EN{1895.71, -3185.86}, EN{1896.67, -3185.57}, EN{1894.37, -3177.43}, EN{1891.13, -3178.35}, EN{1884.07, -3180.37}};
constexpr EN TR_A = {1887.40, -3199.53}, TR_B = {1894.59, -3197.58};   // protestant.ts:2942
const Rgb TR_FLINT = {0.48, 0.43, 0.37};    // protestant.ts:2943
const Rgb TR_CREAM = {0.86, 0.82, 0.70};    // protestant.ts:2944
const Rgb TR_PLASTER = {0.83, 0.81, 0.75};  // protestant.ts:2945
const Rgb TR_SLATE = {0.34, 0.36, 0.40};    // protestant.ts:2946
const Rgb TR_GLASS = {0.15, 0.17, 0.22};    // protestant.ts:2947
const Rgb TR_WOOD = {0.45, 0.26, 0.12};     // protestant.ts:2948
constexpr double TR_IN = 0.15;              // protestant.ts:2949 front plane inset from the ring
constexpr double TR_N0 = 0.25, TR_N1 = 7.2;   // protestant.ts:2950 nave strip along the front, metres
constexpr double TR_VR = -19.35;            // protestant.ts:2951 rear gable plane
constexpr double TR_LOW_H = 7.0;            // protestant.ts:2952 the lower wings and the flat block
constexpr double TR_EAVE = 8.0, TR_PEAK = 11.2;   // protestant.ts:2953 nave eaves and gable apex
constexpr double TR_WIN_Y0 = 5.2, TR_WIN_W = 1.9, TR_WIN_H = 3.4;   // protestant.ts:2954
constexpr double TR_DOOR_W = 2.0, TR_DOOR_H = 3.3, TR_PORCH_W = 3.3, TR_PORCH_H = 4.2;   // protestant.ts:2955
constexpr double TR_LANCET_DS = 2.9, TR_LANCET_Y0 = 1.5;   // protestant.ts:2956
constexpr double TR_QUOIN_STEP = 0.7;       // protestant.ts:2957
constexpr double TR_CROSS_Y1 = 13.0;        // protestant.ts:2958
constexpr double TR_REAR_WIN_Y0 = 2.6, TR_REAR_WIN_W = 2.2, TR_REAR_WIN_H = 4.4;   // protestant.ts:2959

}  // namespace egliseTrinite_ts

// protestant.ts:2961 egliseTrinite
inline void egliseTrinite(MeshBuilder& out, const Fit& fit) {
  using namespace egliseTrinite_ts;
  const EN A = TR_A, B = TR_B;   // protestant.ts:2962
  const double L = jsHypot({B[0] - A[0], B[1] - A[1]});   // protestant.ts:2963
  const EN fu = {(B[0] - A[0]) / L, (B[1] - A[1]) / L}, fn = {fu[1], -fu[0]};   // protestant.ts:2964
  const enframe::Frame F = enframe::registerRing(TR_RING, fit);   // protestant.ts:2965
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:2965
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:2966 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  auto EN_ = [&](double s, double v) -> EN { return {A[0] + fu[0] * s + fn[0] * v, A[1] + fu[1] * s + fn[1] * v}; };   // protestant.ts:2967
  auto P = [&](double s, double v, double y) -> V3 { const EN p = EN_(s, v); return {p[0], p[1], y}; };   // protestant.ts:2968
  auto rect = [&](double s0, double s1, double v0, double v1) -> std::vector<EN> { return {EN_(s0, v0), EN_(s1, v0), EN_(s1, v1), EN_(s0, v1)}; };   // protestant.ts:2969
  const V3 nf = {fn[0], fn[1], 0}, nb = {-fn[0], -fn[1], 0};   // protestant.ts:2970
  const double sc = (TR_N0 + TR_N1) / 2;   // protestant.ts:2971
  const double vF = -TR_IN, VF = vF + 0.04, VRd = TR_VR - 0.0;   // protestant.ts:2972 decor planes
  auto hint2 = [&](double v) -> EN { return v > -5 ? fn : EN{-fn[0], -fn[1]}; };   // protestant.ts:2977
  auto bandH = [&](double s0, double s1, double y0, double y1, double v, const Rgb& col, const V3& hint) {   // protestant.ts:2973
    poly({P(s0, v, y0), P(s1, v, y0), P(s1, v, y1), P(s0, v, y1)}, col, hint);
  };
  auto band = [&](double s0, double s1, double y0, double y1, double v, const Rgb& col) { bandH(s0, s1, y0, y1, v, col, nf); };
  auto win = [&](double s, double y0, double w, double h, double v, const std::optional<Rgb>& hood, const Rgb& glass) {   // protestant.ts:2975
    const EN c = EN_(s, v);
    if (hood) protestant_ts::ogive(T, c, fu, hint2(v), y0 - 0.2, w + 0.6, h + 0.35, *hood, 0.0);
    protestant_ts::ogive(T, c, fu, hint2(v), y0, w, h, glass, 0.03);
  };

  // ---- body: the ring without the forecourt spur, front inset, flat roof, plaster   (protestant.ts:2980)
  std::vector<EN> body;   // protestant.ts:2981 TR_RING.filter(i != 4 && i != 5).map(...)
  {
    std::vector<EN> kept;
    for (size_t i = 0; i < TR_RING.size(); i++) if (i != 4 && i != 5) kept.push_back(TR_RING[i]);
    for (size_t i = 0; i < kept.size(); i++) {
      const EN p = kept[i];
      body.push_back((i >= 4 && i <= 6) ? EN{p[0] - fn[0] * TR_IN, p[1] - fn[1] * TR_IN} : p);   // protestant.ts:2982-2983
    }
  }
  pr(body, 0.0, TR_LOW_H, TR_PLASTER, Rgb{0.48, 0.48, 0.46}, 3, 0.02);   // protestant.ts:2984
  // low cream coping along the wings   (protestant.ts:2985)
  pr(body, TR_LOW_H - 0.02, TR_LOW_H + 0.12, TR_CREAM, TR_CREAM);   // protestant.ts:2986

  // ---- nave: flank walls to the eaves, slate roof, flint gable front, rendered gable rear   (protestant.ts:2988)
  pr(rect(TR_N0, TR_N1, TR_VR, vF), TR_LOW_H, TR_EAVE, TR_PLASTER, TR_PLASTER);   // protestant.ts:2989
  for (const std::array<double, 2>& sh : std::vector<std::array<double, 2>>{{TR_N0, -1}, {TR_N1, 1}}) {   // protestant.ts:2990
    const double s = sh[0], h = sh[1];
    poly({P(s, vF, TR_EAVE), P(sc, vF, TR_PEAK), P(sc, TR_VR, TR_PEAK), P(s, TR_VR, TR_EAVE)}, TR_SLATE, V3{fu[0] * h * 0.7, fu[1] * h * 0.7, 0.7});   // protestant.ts:2991
  }
  // front gable face: flint with cream quoins and rake coping   (protestant.ts:2993)
  poly({P(TR_N0, VF, 0.1), P(TR_N1, VF, 0.1), P(TR_N1, VF, TR_EAVE), P(sc, VF, TR_PEAK), P(TR_N0, VF, TR_EAVE)}, TR_FLINT, nf);   // protestant.ts:2994
  for (double y = 1.0; y < TR_EAVE - 0.4; y += TR_QUOIN_STEP) {   // protestant.ts:2995
    const double k = (static_cast<long long>(std::floor(y / TR_QUOIN_STEP + 0.5)) % 2) ? 0.55 : 0.4;   // protestant.ts:2996 Math.round
    band(TR_N0, TR_N0 + k, y, y + 0.42, VF + 0.03, TR_CREAM); band(TR_N1 - k, TR_N1, y, y + 0.42, VF + 0.03, TR_CREAM);   // protestant.ts:2997
  }
  for (const std::array<double, 2>& sr : std::vector<std::array<double, 2>>{{TR_N0, sc}, {sc, TR_N1}}) {   // protestant.ts:2999
    const double s0 = sr[0], s1 = sr[1];
    const double y0 = s0 == sc ? TR_PEAK : TR_EAVE, y1 = s0 == sc ? TR_EAVE : TR_PEAK;   // protestant.ts:3000
    poly({P(s0, VF + 0.05, y0 - 0.1), P(s1, VF + 0.05, y1 - 0.1), P(s1, VF + 0.05, y1 + 0.2), P(s0, VF + 0.05, y0 + 0.2)}, TR_CREAM, nf);   // protestant.ts:3001
  }
  // the big pointed window with its cream hood, the porch, the door, two lancets, the fleuron   (protestant.ts:3003)
  win(sc, TR_WIN_Y0, TR_WIN_W, TR_WIN_H, VF + 0.03, TR_CREAM, TR_GLASS);   // protestant.ts:3004
  for (const double d : {-0.32, 0.32}) band(sc + d - 0.03, sc + d + 0.03, TR_WIN_Y0, TR_WIN_Y0 + TR_WIN_H - TR_WIN_W * 0.6, VF + 0.1, TR_CREAM);   // protestant.ts:3005
  band(sc - TR_WIN_W / 2, sc + TR_WIN_W / 2, TR_WIN_Y0 + 1.6, TR_WIN_Y0 + 1.66, VF + 0.1, TR_CREAM);   // protestant.ts:3006
  band(sc - TR_PORCH_W / 2, sc + TR_PORCH_W / 2, 0.1, TR_PORCH_H, VF + 0.05, TR_CREAM);   // protestant.ts:3007
  band(sc - TR_PORCH_W / 2 - 0.15, sc + TR_PORCH_W / 2 + 0.15, TR_PORCH_H - 0.05, TR_PORCH_H + 0.2, VF + 0.08, TR_CREAM);   // protestant.ts:3008
  win(sc, 0.15, TR_DOOR_W + 0.7, TR_DOOR_H + 0.5, VF + 0.07, std::nullopt, tone(TR_CREAM, 0.85));   // protestant.ts:3009
  win(sc, 0.2, TR_DOOR_W, TR_DOOR_H, VF + 0.1, std::nullopt, TR_WOOD);   // protestant.ts:3011
  band(sc - 0.03, sc + 0.03, 0.2, TR_DOOR_H - 0.8, VF + 0.12, tone(TR_WOOD, 0.6));   // protestant.ts:3012
  for (const double sg : {-1.0, 1.0}) win(sc + sg * TR_LANCET_DS, TR_LANCET_Y0, 0.6, 1.6, VF + 0.05, TR_CREAM, TR_GLASS);   // protestant.ts:3013
  band(sc - 0.12, sc + 0.12, TR_PEAK - 1.6, TR_PEAK - 1.0, VF + 0.05, TR_CREAM);   // protestant.ts:3014
  // cross on the apex   (protestant.ts:3015)
  pr(rect(sc - 0.18, sc + 0.18, vF - 0.0, vF - 0.36), TR_PEAK - 0.1, TR_PEAK + 0.7, TR_CREAM, TR_CREAM);   // protestant.ts:3016
  pr(rect(sc - 0.07, sc + 0.07, vF - 0.1, vF - 0.24), TR_PEAK + 0.7, TR_CROSS_Y1, TR_CREAM, TR_CREAM);   // protestant.ts:3017
  pr(rect(sc - 0.45, sc + 0.45, vF - 0.1, vF - 0.24), TR_CROSS_Y1 - 0.7, TR_CROSS_Y1 - 0.5, TR_CREAM, TR_CREAM);   // protestant.ts:3018

  // ---- rear (rue Godefroy): rendered gable with the tall pointed window, barred wing windows   (protestant.ts:3020)
  poly({P(TR_N0, VRd, TR_LOW_H), P(TR_N1, VRd, TR_LOW_H), P(TR_N1, VRd, TR_EAVE), P(sc, VRd, TR_PEAK), P(TR_N0, VRd, TR_EAVE)}, TR_PLASTER, nb);   // protestant.ts:3021
  for (const std::array<double, 2>& sr : std::vector<std::array<double, 2>>{{TR_N0, sc}, {sc, TR_N1}}) {   // protestant.ts:3022
    const double s0 = sr[0], s1 = sr[1];
    const double y0 = s0 == sc ? TR_PEAK : TR_EAVE, y1 = s0 == sc ? TR_EAVE : TR_PEAK;   // protestant.ts:3023
    poly({P(s0, VRd - 0.04, y0 - 0.1), P(s1, VRd - 0.04, y1 - 0.1), P(s1, VRd - 0.04, y1 + 0.15), P(s0, VRd - 0.04, y0 + 0.15)}, tone(TR_CREAM, 0.9), nb);   // protestant.ts:3024
  }
  win(sc, TR_REAR_WIN_Y0, TR_REAR_WIN_W, TR_REAR_WIN_H, VRd - 0.03, TR_CREAM, TR_GLASS);   // protestant.ts:3026
  for (const double d : {-0.37, 0.37}) bandH(sc + d - 0.03, sc + d + 0.03, TR_REAR_WIN_Y0, TR_REAR_WIN_Y0 + TR_REAR_WIN_H - TR_REAR_WIN_W * 0.6, VRd - 0.08, TR_CREAM, nb);   // protestant.ts:3027
  for (const double s : {-0.5, 9.4}) {   // protestant.ts:3028
    bandH(s - 0.5, s + 0.5, 3.1, 3.4 + 2.1, VRd - 0.03, TR_CREAM, nb);   // protestant.ts:3029
    bandH(s - 0.35, s + 0.35, 3.25, 5.15, VRd - 0.06, TR_GLASS, nb);   // protestant.ts:3030
    for (const double d : {-0.18, 0.0, 0.18}) bandH(s + d - 0.015, s + d + 0.015, 3.25, 5.15, VRd - 0.08, Rgb{0.1, 0.1, 0.11}, nb);   // protestant.ts:3031
  }
}

}  // namespace geo
