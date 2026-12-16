// landmarks/paris/protestant.ts — egliseSaintMarcel (Église luthérienne Saint-Marcel, rue Pierre-Nicole). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace egliseSaintMarcel_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:2682 the footprint ring (the three front-edge corners are pushed in by SM_IN below)
const std::vector<EN> SM_RING = {EN{556.6, -2168.2}, EN{554.4, -2172.5}, EN{552.0, -2177.4}, EN{530.2, -2170.3}, EN{530.8, -2167.1}, EN{532.6, -2157.4}, EN{536.5, -2159.1}, EN{541.1, -2161.1}, EN{544.8, -2162.7}, EN{548.3, -2164.3}, EN{548.4, -2164.1}};
constexpr EN SM_FRONT_B = {552.0, -2177.4}, SM_FRONT_A = {556.6, -2168.2};   // protestant.ts:2683 street edge, viewer's left end and right end
constexpr double SM_IN = 0.18;               // protestant.ts:2684
const Rgb SM_STONE = {0.82, 0.76, 0.62};    // protestant.ts:2685
const Rgb SM_STONE_LO = {0.70, 0.65, 0.54};   // protestant.ts:2686
const Rgb SM_SLATE = {0.34, 0.36, 0.40};    // protestant.ts:2687
const Rgb SM_GLASS = {0.17, 0.20, 0.26};    // protestant.ts:2688
const Rgb SM_SHUTTER = {0.88, 0.84, 0.70};  // protestant.ts:2689
const Rgb SM_WOOD = {0.45, 0.24, 0.10};     // protestant.ts:2690
constexpr double SM_PLINTH_H = 0.6;          // protestant.ts:2691
constexpr double SM_STRING_Y = 5.7;          // protestant.ts:2692 string course between the floors
constexpr double SM_EAVE = 9.0;              // protestant.ts:2693 cornice
constexpr double SM_ROOF_TOP = 10.4;         // protestant.ts:2694 top of the mansard / rear slate block
constexpr double SM_ROOF_RUN = 2.4;          // protestant.ts:2695 depth of the front mansard slope
constexpr double SM_PEAK = 11.7;             // protestant.ts:2696 gable apex
constexpr double SM_GABLE_DS = 2.2;          // protestant.ts:2697 gable half-width
constexpr double SM_NAVE_D = 16;             // protestant.ts:2698
constexpr double SM_DOOR_W = 2.2;            // protestant.ts:2699
constexpr double SM_DOOR_H = 3.9;            // protestant.ts:2700
const double SM_WIN_DS[2] = {3.35, 4.4};    // protestant.ts:2701 ground-floor shuttered window offsets from centre
const double SM_UP_DS[2] = {2.9, 3.95};      // protestant.ts:2702 upper arched windows
constexpr double SM_UP_Y0 = 6.2;             // protestant.ts:2703
constexpr double SM_UP_H = 2.3;              // protestant.ts:2704
constexpr double SM_BIG_W = 1.25;            // protestant.ts:2705
constexpr double SM_BIG_H = 2.3;             // protestant.ts:2706
constexpr double SM_DORMER_DS = 2.9;         // protestant.ts:2707
constexpr double SM_BELL_Y = 11.5;           // protestant.ts:2708

}  // namespace egliseSaintMarcel_ts

// protestant.ts:2710 egliseSaintMarcel
inline void egliseSaintMarcel(MeshBuilder& out, const Fit& fit) {
  const double PI = protestant_ts::PI;   // protestant.ts:2710 Math.PI
  std::vector<enframe::EN> ring = egliseSaintMarcel_ts::SM_RING;   // protestant.ts:2711 const ring = egliseSaintMarcel_ts::SM_RING.slice()
  const double L = jsHypot({egliseSaintMarcel_ts::SM_FRONT_A[0] - egliseSaintMarcel_ts::SM_FRONT_B[0], egliseSaintMarcel_ts::SM_FRONT_A[1] - egliseSaintMarcel_ts::SM_FRONT_B[1]});   // protestant.ts:2712
  const enframe::EN fu = {(egliseSaintMarcel_ts::SM_FRONT_A[0] - egliseSaintMarcel_ts::SM_FRONT_B[0]) / L, (egliseSaintMarcel_ts::SM_FRONT_A[1] - egliseSaintMarcel_ts::SM_FRONT_B[1]) / L};   // protestant.ts:2713
  const enframe::EN fn = {fu[1], -fu[0]};   // protestant.ts:2713
  for (int i = 0; i < 3; i++) ring[i] = {ring[i][0] - fn[0] * egliseSaintMarcel_ts::SM_IN, ring[i][1] - fn[1] * egliseSaintMarcel_ts::SM_IN};   // protestant.ts:2714
  const enframe::Frame F = enframe::registerRing(ring, fit);   // protestant.ts:2715
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:2715
  auto pr = [&](const std::vector<enframe::EN>& rg, double lo, double hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(rg, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:2715 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };   // protestant.ts:2715
  auto EN_ = [&](double s, double v) -> enframe::EN {   // protestant.ts:2716
    return {egliseSaintMarcel_ts::SM_FRONT_B[0] + fu[0] * s + fn[0] * (v - egliseSaintMarcel_ts::SM_IN), egliseSaintMarcel_ts::SM_FRONT_B[1] + fu[1] * s + fn[1] * (v - egliseSaintMarcel_ts::SM_IN)};
  };
  auto P = [&](double s, double v, double y) -> V3 { const enframe::EN p = EN_(s, v); return {p[0], p[1], y}; };   // protestant.ts:2717
  auto rect = [&](double s0, double s1, double v0, double v1) -> std::vector<enframe::EN> { return {EN_(s0, v0), EN_(s1, v0), EN_(s1, v1), EN_(s0, v1)}; };   // protestant.ts:2718
  const V3 nf = {fn[0], fn[1], 0};   // protestant.ts:2719
  const double sc = L / 2;   // protestant.ts:2720
  auto band = [&](double s0, double s1, double y0, double y1, double v, const Rgb& col) {   // protestant.ts:2721
    poly({P(s0, v, y0), P(s1, v, y0), P(s1, v, y1), P(s0, v, y1)}, col, nf);
  };
  // a round-headed opening centred on s: base y0, width w, total height h   (protestant.ts:2723)
  auto rnd = [&](double s, double y0, double w, double h, const Rgb& col, double v) {
    const double r = w / 2, ys = y0 + h - r;   // protestant.ts:2724
    std::vector<V3> pts = {P(s - r, v, y0), P(s + r, v, y0), P(s + r, v, ys)};
    for (int i = 1; i < 8; i++) { const double a = (double(i) / 8) * PI; pts.push_back(P(s + r * jsCos(a), v, ys + r * jsSin(a))); }   // protestant.ts:2725
    pts.push_back(P(s - r, v, ys));
    poly(pts, col, nf);   // protestant.ts:2726
  };
  auto arched = [&](double s, double y0, double w, double h, double hood) {   // protestant.ts:2727
    rnd(s, y0 - 0.12, w + hood, h + 0.12 + hood * 0.5, egliseSaintMarcel_ts::SM_STONE_LO, 0.04);
    rnd(s, y0, w, h, egliseSaintMarcel_ts::SM_GLASS, 0.08);
    band(s - 0.03, s + 0.03, y0, y0 + h - w * 0.5, 0.11, egliseSaintMarcel_ts::SM_STONE);   // protestant.ts:2729
  };

  // ---- body to the cornice, plinth, string course, cornice   (protestant.ts:2733)
  pr(ring, 0.0, egliseSaintMarcel_ts::SM_EAVE, egliseSaintMarcel_ts::SM_STONE, egliseSaintMarcel_ts::SM_STONE, 3, 0.03);   // protestant.ts:2734
  band(0, L, 0, egliseSaintMarcel_ts::SM_PLINTH_H, 0.03, egliseSaintMarcel_ts::SM_STONE_LO);   // protestant.ts:2735
  band(0, L, egliseSaintMarcel_ts::SM_STRING_Y - 0.12, egliseSaintMarcel_ts::SM_STRING_Y + 0.12, 0.08, egliseSaintMarcel_ts::SM_STONE_LO);   // protestant.ts:2736
  band(0, L, egliseSaintMarcel_ts::SM_EAVE - 0.3, egliseSaintMarcel_ts::SM_EAVE + 0.1, 0.14, egliseSaintMarcel_ts::SM_STONE_LO);   // protestant.ts:2737
  // ---- ground floor: round-arched portal under its inscribed archivolt, shuttered window pairs   (protestant.ts:2738)
  rnd(sc, 0.2, egliseSaintMarcel_ts::SM_DOOR_W + 1.9, egliseSaintMarcel_ts::SM_DOOR_H + 1.1, egliseSaintMarcel_ts::SM_STONE_LO, 0.04);   // protestant.ts:2739
  rnd(sc, 0.2, egliseSaintMarcel_ts::SM_DOOR_W + 1.3, egliseSaintMarcel_ts::SM_DOOR_H + 0.7, enframe::tone(egliseSaintMarcel_ts::SM_STONE, 0.9), 0.07);   // protestant.ts:2740
  rnd(sc, 0.3, egliseSaintMarcel_ts::SM_DOOR_W, egliseSaintMarcel_ts::SM_DOOR_H, egliseSaintMarcel_ts::SM_WOOD, 0.1);   // protestant.ts:2741
  band(sc - 0.04, sc + 0.04, 0.3, egliseSaintMarcel_ts::SM_DOOR_H - egliseSaintMarcel_ts::SM_DOOR_W * 0.5, 0.13, egliseSaintMarcel_ts::SM_STONE_LO);   // protestant.ts:2742
  for (const double sp : {sc - egliseSaintMarcel_ts::SM_DOOR_W / 2 - 0.25, sc + egliseSaintMarcel_ts::SM_DOOR_W / 2 + 0.25}) pr(rect(sp - 0.2, sp + 0.2, 0.0, 0.3), 0.3, 3.5, egliseSaintMarcel_ts::SM_STONE, egliseSaintMarcel_ts::SM_STONE);   // protestant.ts:2743
  pr(rect(sc - 1.5, sc + 1.5, 0.0, 0.35), 0.0, 0.3, enframe::tone(egliseSaintMarcel_ts::SM_STONE, 0.9), enframe::tone(egliseSaintMarcel_ts::SM_STONE, 0.9));   // protestant.ts:2744
  for (const int sg : {-1, 1}) for (const double d : egliseSaintMarcel_ts::SM_WIN_DS) {   // protestant.ts:2745
    const double s = sc + sg * d;   // protestant.ts:2746
    rnd(s, 1.85, 0.95, 2.7, egliseSaintMarcel_ts::SM_STONE_LO, 0.04); rnd(s, 1.95, 0.7, 2.5, egliseSaintMarcel_ts::SM_SHUTTER, 0.08);   // protestant.ts:2747
  }
  // ---- first floor: the big arched window over the door, pairs of arched windows   (protestant.ts:2749)
  arched(sc, egliseSaintMarcel_ts::SM_UP_Y0, egliseSaintMarcel_ts::SM_BIG_W, egliseSaintMarcel_ts::SM_BIG_H, 1.2);   // protestant.ts:2750
  for (const int sg : {-1, 1}) for (const double d : egliseSaintMarcel_ts::SM_UP_DS) arched(sc + sg * d, egliseSaintMarcel_ts::SM_UP_Y0, 0.8, egliseSaintMarcel_ts::SM_UP_H, 0.3);   // protestant.ts:2751
  // ---- slate mansard (front slope) and the rear block   (protestant.ts:2752)
  const Rgb sl = egliseSaintMarcel_ts::SM_SLATE;   // protestant.ts:2753
  poly({P(0, 0.05, egliseSaintMarcel_ts::SM_EAVE), P(L, 0.05, egliseSaintMarcel_ts::SM_EAVE), P(L, -egliseSaintMarcel_ts::SM_ROOF_RUN, egliseSaintMarcel_ts::SM_ROOF_TOP), P(0, -egliseSaintMarcel_ts::SM_ROOF_RUN, egliseSaintMarcel_ts::SM_ROOF_TOP)}, sl, V3{fn[0] * 0.6, fn[1] * 0.6, 0.8});   // protestant.ts:2754
  pr(rect(0.25, L - 0.25, -egliseSaintMarcel_ts::SM_ROOF_RUN, -egliseSaintMarcel_ts::SM_NAVE_D - 6), egliseSaintMarcel_ts::SM_EAVE, egliseSaintMarcel_ts::SM_ROOF_TOP, egliseSaintMarcel_ts::SM_STONE_LO, sl);   // protestant.ts:2755
  // ---- the central gable (nave roof) with its blind arcature   (protestant.ts:2757)
  const double sa = sc - egliseSaintMarcel_ts::SM_GABLE_DS, sb = sc + egliseSaintMarcel_ts::SM_GABLE_DS;   // protestant.ts:2758
  poly({P(sa, 0, egliseSaintMarcel_ts::SM_EAVE), P(sb, 0, egliseSaintMarcel_ts::SM_EAVE), P(sc, 0, egliseSaintMarcel_ts::SM_PEAK)}, egliseSaintMarcel_ts::SM_STONE, nf);   // protestant.ts:2759
  for (int k = 0; k < 2; k++) {   // protestant.ts:2760 for (const [s, hint] of [[sa, -1], [sb, 1]])
    const double s = k == 0 ? sa : sb;
    const double hint = k == 0 ? -1 : 1;
    poly({P(s, 0, egliseSaintMarcel_ts::SM_EAVE), P(sc, 0, egliseSaintMarcel_ts::SM_PEAK), P(sc, -egliseSaintMarcel_ts::SM_NAVE_D, egliseSaintMarcel_ts::SM_PEAK), P(s, -egliseSaintMarcel_ts::SM_NAVE_D, egliseSaintMarcel_ts::SM_EAVE)}, sl, V3{fu[0] * hint * 0.6, fu[1] * hint * 0.6, 0.8});   // protestant.ts:2761
    poly({P(s, 0.1, egliseSaintMarcel_ts::SM_EAVE), P(sc, 0.1, egliseSaintMarcel_ts::SM_PEAK), P(sc, 0.1, egliseSaintMarcel_ts::SM_PEAK - 0.4), P(s, 0.1, egliseSaintMarcel_ts::SM_EAVE - 0.4)}, egliseSaintMarcel_ts::SM_STONE_LO, nf);   // protestant.ts:2762 raking coping
  }
  poly({P(sa, -egliseSaintMarcel_ts::SM_NAVE_D, egliseSaintMarcel_ts::SM_EAVE), P(sb, -egliseSaintMarcel_ts::SM_NAVE_D, egliseSaintMarcel_ts::SM_EAVE), P(sc, -egliseSaintMarcel_ts::SM_NAVE_D, egliseSaintMarcel_ts::SM_PEAK)}, egliseSaintMarcel_ts::SM_STONE, V3{-fn[0], -fn[1], 0});   // protestant.ts:2764
  for (const double d : {-1.1, -0.4, 0.4, 1.1}) rnd(sc + d, egliseSaintMarcel_ts::SM_EAVE + 0.15, 0.5, 0.9 - std::fabs(d) * 0.35, enframe::tone(egliseSaintMarcel_ts::SM_STONE, 0.78), 0.06);   // protestant.ts:2765
  rnd(sc, egliseSaintMarcel_ts::SM_EAVE + 0.3, 0.6, 0.6, enframe::tone(egliseSaintMarcel_ts::SM_STONE, 0.78), 0.06);   // protestant.ts:2766
  // ---- two dormers on the mansard   (protestant.ts:2767)
  for (const int sg : {-1, 1}) {   // protestant.ts:2768
    const double s = sc + sg * egliseSaintMarcel_ts::SM_DORMER_DS;   // protestant.ts:2769
    pr(rect(s - 0.6, s + 0.6, -0.5, -1.6), egliseSaintMarcel_ts::SM_EAVE + 0.15, egliseSaintMarcel_ts::SM_EAVE + 1.45, egliseSaintMarcel_ts::SM_STONE, egliseSaintMarcel_ts::SM_STONE);   // protestant.ts:2770
    rnd(s, egliseSaintMarcel_ts::SM_EAVE + 0.35, 0.65, 1.1, egliseSaintMarcel_ts::SM_GLASS, -0.49);   // protestant.ts:2771
    poly({P(s - 0.7, -0.5, egliseSaintMarcel_ts::SM_EAVE + 1.45), P(s + 0.7, -0.5, egliseSaintMarcel_ts::SM_EAVE + 1.45), P(s, -0.5, egliseSaintMarcel_ts::SM_EAVE + 2.1)}, egliseSaintMarcel_ts::SM_STONE_LO, nf);   // protestant.ts:2772
  }
  // ---- bellcote with a cross on the apex   (protestant.ts:2774)
  const double bt = egliseSaintMarcel_ts::SM_PEAK - 0.1, bm = egliseSaintMarcel_ts::SM_BELL_Y + 1.45;   // protestant.ts:2775
  pr(rect(sc - 0.6, sc + 0.6, -0.9, 0.0), bt, egliseSaintMarcel_ts::SM_BELL_Y + 0.5, egliseSaintMarcel_ts::SM_STONE_LO, egliseSaintMarcel_ts::SM_STONE_LO);   // protestant.ts:2776
  pr(rect(sc - 0.5, sc + 0.5, -0.8, -0.1), egliseSaintMarcel_ts::SM_BELL_Y + 0.5, bm, egliseSaintMarcel_ts::SM_STONE, egliseSaintMarcel_ts::SM_STONE);   // protestant.ts:2777
  rnd(sc, egliseSaintMarcel_ts::SM_BELL_Y + 0.7, 0.5, 0.75, egliseSaintMarcel_ts::SM_GLASS, 0.0);   // protestant.ts:2778
  const V3 tip = P(sc, -0.45, bm + 0.55);   // protestant.ts:2779
  const std::array<V3, 4> bq = {P(sc - 0.6, 0.05, bm), P(sc + 0.6, 0.05, bm), P(sc + 0.6, -0.95, bm), P(sc - 0.6, -0.95, bm)};   // protestant.ts:2780
  for (int k = 0; k < 4; k++) {   // protestant.ts:2781
    const V3 a = bq[k], b = bq[(k + 1) % 4];
    const V3 m = {(a[0] + b[0]) / 2 - tip[0], (a[1] + b[1]) / 2 - tip[1], 0.5};   // protestant.ts:2782
    poly({a, b, tip}, egliseSaintMarcel_ts::SM_STONE_LO, m);   // protestant.ts:2783
  }
  pr(rect(sc - 0.05, sc + 0.05, -0.5, -0.4), bm + 0.55, bm + 1.6, egliseSaintMarcel_ts::SM_STONE, egliseSaintMarcel_ts::SM_STONE);   // protestant.ts:2785
  pr(rect(sc - 0.35, sc + 0.35, -0.5, -0.4), bm + 1.15, bm + 1.27, egliseSaintMarcel_ts::SM_STONE, egliseSaintMarcel_ts::SM_STONE);   // protestant.ts:2786
}

}  // namespace geo
