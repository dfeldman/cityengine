// landmarks/paris/protestant.ts — egliseBillettes (Église luthérienne des Billettes, 24 rue des Archives). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace egliseBillettes_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:2796-2814 the ring and the constants (front-frame metres)
const std::vector<EN> BIL_RING = {EN{1681.0, -279.8}, EN{1683.1, -275.7}, EN{1686.7, -268.5}, EN{1691.8, -271.1}, EN{1690.0, -274.7}, EN{1701.9, -280.5}, EN{1703.8, -280.5}, EN{1708.0, -282.7}, EN{1709.2, -285.8}, EN{1707.5, -290.6}, EN{1704.3, -292.1}, EN{1701.1, -291.8}, EN{1698.0, -288.8}, EN{1697.6, -288.8}, EN{1686.1, -283.3}, EN{1684.3, -279.6}};
constexpr EN BIL_FA = {1681.0, -279.8}, BIL_FB = {1686.7, -268.5};   // protestant.ts:2797
const Rgb BIL_STONE = {0.80, 0.72, 0.53};   // protestant.ts:2798
const Rgb BIL_SLATE = {0.30, 0.32, 0.36};   // protestant.ts:2799
const Rgb BIL_GLASS = {0.12, 0.15, 0.20};   // protestant.ts:2800
const Rgb BIL_DOOR = {0.48, 0.09, 0.12};    // protestant.ts:2801
const Rgb BIL_LEAD = {0.42, 0.50, 0.48};    // protestant.ts:2802
const Rgb BIL_IRON = {0.08, 0.08, 0.09};    // protestant.ts:2803
constexpr double BIL_NAVE_H = 9.0;          // protestant.ts:2804 eaves of the nave and the flat of the front block
constexpr double BIL_RIDGE = 3.4;           // protestant.ts:2805 nave roof rise
constexpr double BIL_NAVE_U0 = -0.7, BIL_NAVE_U1 = 8.7, BIL_NAVE_V0 = -6.1, BIL_APSE_V = -19.1;   // protestant.ts:2806 nave strip in front-frame metres
constexpr double BIL_PAV_W = 7.2;           // protestant.ts:2807 central pavilion width, centred on the front
constexpr double BIL_WING_H = 9.9;          // protestant.ts:2808
constexpr double BIL_STRING_Y = 6.2;        // protestant.ts:2809 string cornice between the storeys
constexpr double BIL_PED_Y = 11.6, BIL_PED_PEAK = 12.8;   // protestant.ts:2810
constexpr double BIL_DOOR_W = 2.6, BIL_DOOR_SPRING = 4.1, BIL_DOOR_OUT = 3.8;   // protestant.ts:2811
constexpr double BIL_WIN_W = 1.8, BIL_WIN_Y0 = 6.9, BIL_WIN_Y1 = 10.2, BIL_CLOCK_R = 0.55, BIL_CLOCK_Y = 9.45;   // protestant.ts:2812
constexpr double BIL_PIL_W = 0.55;          // protestant.ts:2813
const std::vector<double> BIL_PIL_OUT = {3.25, 1.6};   // protestant.ts:2813
constexpr double BIL_BELFRY_V = -3.4, BIL_BELFRY_Y0 = 10.6, BIL_BELFRY_Y1 = 12.4, BIL_LANT_Y1 = 14.4, BIL_LANT_W = 1.0, BIL_DOME_Y1 = 15.8, BIL_CROSS_Y1 = 17.2;   // protestant.ts:2814

}  // namespace egliseBillettes_ts

// protestant.ts:2816 egliseBillettes
inline void egliseBillettes(MeshBuilder& out, const Fit& fit) {
  using namespace egliseBillettes_ts;
  const enframe::Frame F = enframe::registerRing(BIL_RING, fit);   // protestant.ts:2817
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:2817
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:2818 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  const double L = jsHypot({BIL_FB[0] - BIL_FA[0], BIL_FB[1] - BIL_FA[1]});   // protestant.ts:2819
  const EN fu = {(BIL_FB[0] - BIL_FA[0]) / L, (BIL_FB[1] - BIL_FA[1]) / L}, fn = {-fu[1], fu[0]};   // protestant.ts:2820
  auto EN_ = [&](double u, double v) -> EN { return {BIL_FA[0] + fu[0] * u + fn[0] * v, BIL_FA[1] + fu[1] * u + fn[1] * v}; };   // protestant.ts:2821 (TS EN)
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };   // protestant.ts:2822
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };   // protestant.ts:2823
  const V3 hint = {fn[0], fn[1], 0};   // protestant.ts:2824
  const Rgb stone = BIL_STONE;   // protestant.ts:2825
  const double uc = L / 2;   // protestant.ts:2825
  auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {   // protestant.ts:2826
    poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hint);
  };
  auto arch = [&](double c, double w, double y0, double spring, double v, const Rgb& col) {   // protestant.ts:2828
    const double r = w / 2;
    std::vector<V3> pts = {P(c - r, v, y0), P(c + r, v, y0), P(c + r, v, spring)};
    for (int i = 1; i < 10; i++) { const double a = (double(i) / 10) * protestant_ts::PI; pts.push_back(P(c + jsCos(a) * r, v, spring + jsSin(a) * r)); }
    pts.push_back(P(c - r, v, spring));
    poly(pts, col, hint);
  };   // protestant.ts:2833
  const double V = 0.04;   // protestant.ts:2834 relief sits this far proud of the ring edge

  // ---- the whole plan as walls, a flat top for the front block   (protestant.ts:2836)
  pr(BIL_RING, 0, BIL_NAVE_H, tone(stone, 0.92), tone(stone, 0.7), 0.9, 0.1);   // protestant.ts:2837

  // ---- nave roof: slate gable, ridge along the nave; a stone gable end toward the front; a conical hip over the apse   (protestant.ts:2839)
  {   // protestant.ts:2840
    const double uR = (BIL_NAVE_U0 + BIL_NAVE_U1) / 2, y0 = BIL_NAVE_H - 0.05, y1 = BIL_NAVE_H + BIL_RIDGE, vA = BIL_NAVE_V0, vB = BIL_APSE_V;
    poly({P(BIL_NAVE_U0, vA, y0), P(uR, vA, y1), P(uR, vB, y1), P(BIL_NAVE_U0, vB, y0)}, BIL_SLATE, V3{-fu[0] * 0.5, -fu[1] * 0.5, 1});   // protestant.ts:2841
    poly({P(BIL_NAVE_U1, vB, y0), P(uR, vB, y1), P(uR, vA, y1), P(BIL_NAVE_U1, vA, y0)}, tone(BIL_SLATE, 0.92), V3{fu[0] * 0.5, fu[1] * 0.5, 1});   // protestant.ts:2842
    poly({P(BIL_NAVE_U0, vA, y0), P(BIL_NAVE_U1, vA, y0), P(uR, vA, y1)}, tone(stone, 0.85), hint);   // protestant.ts:2843
    const EN apex = EN_(uR, vB - 1.5);   // protestant.ts:2844 the rounded end, from the north corner round to the south
    const std::vector<EN> apseArc(BIL_RING.begin() + 5, BIL_RING.begin() + 14);   // protestant.ts:2844 BIL_RING.slice(5, 14)
    for (size_t i = 0; i + 1 < apseArc.size(); i++) {   // protestant.ts:2845
      const EN p = apseArc[i], q = apseArc[i + 1];   // protestant.ts:2846
      const double mx = (p[0] + q[0]) / 2 - apex[0], my = (p[1] + q[1]) / 2 - apex[1];
      poly({V3{p[0], p[1], BIL_NAVE_H}, V3{q[0], q[1], BIL_NAVE_H}, V3{apex[0], apex[1], y1 - 0.9}}, i % 2 ? tone(BIL_SLATE, 0.9) : BIL_SLATE, V3{mx, my, 0.8});   // protestant.ts:2847
    }
    // the gap between the nave ridge end and the apse fan is closed by the two end slopes meeting the cone   (protestant.ts:2849)
    poly({P(BIL_NAVE_U0, vB, y0), P(uR, vB, y1), V3{apex[0], apex[1], y1 - 0.9}}, BIL_SLATE, V3{-fu[0] * 0.3, -fu[1] * 0.3 - 0.0, 1});   // protestant.ts:2850
    poly({P(BIL_NAVE_U1, vB, y0), P(uR, vB, y1), V3{apex[0], apex[1], y1 - 0.9}}, tone(BIL_SLATE, 0.92), V3{fu[0] * 0.3, fu[1] * 0.3, 1});   // protestant.ts:2851
  }

  // ---- the front: plinth, string cornice, wings, central pavilion   (protestant.ts:2854)
  band(0, L, 0, 0.7, V, tone(stone, 0.78));   // protestant.ts:2855
  band(0, L, BIL_STRING_Y - 0.15, BIL_STRING_Y + 0.25, V, tone(stone, 1.14));   // protestant.ts:2856
  const double pu0 = uc - BIL_PAV_W / 2, pu1 = uc + BIL_PAV_W / 2;   // protestant.ts:2857
  pr({EN_(0.0, 0), EN_(pu0, 0), EN_(pu0, -1.2), EN_(0.75, -1.2)}, BIL_NAVE_H - 0.1, BIL_WING_H, tone(stone, 1.0), BIL_SLATE, 0.8, 0.1);   // protestant.ts:2858 south wing
  pr({EN_(pu1, 0), EN_(L, 0), EN_(L, -1.2), EN_(pu1, -1.2)}, BIL_NAVE_H - 0.1, BIL_WING_H, tone(stone, 1.0), BIL_SLATE, 0.8, 0.1);   // protestant.ts:2859 north wing
  pr(rect(pu0, pu1, -1.4, 0), BIL_NAVE_H - 0.1, BIL_PED_Y, tone(stone, 1.04), tone(stone, 0.8), 0.8, 0.1);   // protestant.ts:2860 pavilion
  band(0, L, BIL_WING_H - 0.3, BIL_WING_H, V, tone(stone, 1.16));   // protestant.ts:2861 wing cornice
  band(pu0 - 0.05, pu1 + 0.05, BIL_PED_Y - 0.55, BIL_PED_Y, V, tone(stone, 1.18));   // protestant.ts:2862 pavilion entablature
  for (const int s : {-1, 1}) {   // protestant.ts:2863 scrolled ramps from wing to pavilion
    const double ue = s < 0 ? pu0 : pu1;   // protestant.ts:2864
    poly({P(ue, V, BIL_WING_H), P(ue + s * -0.0 + s * -1.0 * -1, V, BIL_WING_H), P(ue, V, BIL_PED_Y - 0.55)}, tone(stone, 1.08), hint);   // protestant.ts:2865
  }
  // pediment   (protestant.ts:2867)
  poly({P(pu0 - 0.1, V + 0.01, BIL_PED_Y), P(pu1 + 0.1, V + 0.01, BIL_PED_Y), P(uc, V + 0.01, BIL_PED_PEAK)}, tone(stone, 1.02), hint);   // protestant.ts:2868
  for (const int s : {-1, 1}) poly({P(uc + s * (BIL_PAV_W / 2 + 0.2), V + 0.02, BIL_PED_Y - 0.05), P(uc, V + 0.02, BIL_PED_PEAK), P(uc, V + 0.02, BIL_PED_PEAK + 0.22), P(uc + s * (BIL_PAV_W / 2 + 0.2), V + 0.02, BIL_PED_Y + 0.15)}, tone(stone, 1.22), hint);   // protestant.ts:2869

  // ---- pilasters on the pavilion (upper) and flanking the door (lower)   (protestant.ts:2871)
  for (const int s : {-1, 1}) for (const double o : BIL_PIL_OUT) {   // protestant.ts:2872
    band(uc + s * o - BIL_PIL_W / 2, uc + s * o + BIL_PIL_W / 2, BIL_STRING_Y + 0.25, BIL_PED_Y - 0.55, V + 0.01, tone(stone, 1.1));   // protestant.ts:2873
    band(uc + s * o - BIL_PIL_W / 2 - 0.08, uc + s * o + BIL_PIL_W / 2 + 0.08, BIL_PED_Y - 0.85, BIL_PED_Y - 0.55, V + 0.02, tone(stone, 1.2));   // protestant.ts:2874
  }
  for (const int s : {-1, 1}) {   // protestant.ts:2876
    band(uc + s * 2.55 - 0.3, uc + s * 2.55 + 0.3, 0.7, BIL_STRING_Y - 0.15, V + 0.01, tone(stone, 1.1));   // protestant.ts:2877
    band(uc + s * 2.55 - 0.38, uc + s * 2.55 + 0.38, BIL_STRING_Y - 0.5, BIL_STRING_Y - 0.15, V + 0.02, tone(stone, 1.2));   // protestant.ts:2878
  }

  // ---- door: moulded round arch, red leaves with a fanlight panel   (protestant.ts:2881)
  arch(uc, BIL_DOOR_OUT, 0.7, BIL_DOOR_SPRING + 0.35, V + 0.01, tone(stone, 1.2));   // protestant.ts:2882
  arch(uc, BIL_DOOR_W, 0.7, BIL_DOOR_SPRING, V + 0.03, BIL_DOOR);   // protestant.ts:2883
  band(uc - BIL_DOOR_W / 2, uc + BIL_DOOR_W / 2, 2.9, 3.0, V + 0.05, tone(BIL_DOOR, 1.5));   // protestant.ts:2884 transom
  band(uc - 0.04, uc + 0.04, 0.7, 2.9, V + 0.05, tone(BIL_DOOR, 0.6));   // protestant.ts:2885 meeting stile
  for (const int s : {-1, 1}) band(uc + s * 0.62 - 0.4, uc + s * 0.62 + 0.4, 1.1, 2.5, V + 0.05, tone(BIL_DOOR, 0.85));   // protestant.ts:2886
  for (int k = 0; k < 3; k++) band(uc - 1.9 - k * 0.0, uc + 1.9, 0.0 + 0.1 * k, 0.1 + 0.1 * k, V + 0.06, tone(stone, 0.8 - 0.05 * k));   // protestant.ts:2887 steps

  // ---- lower blind windows, wing windows   (protestant.ts:2889)
  for (const int s : {-1, 1}) {   // protestant.ts:2890
    const double c = uc + s * 4.9;   // protestant.ts:2891
    if (c > 0.5 && c < L - 0.5) { arch(c, 1.1, 1.4, 4.1, V + 0.01, tone(stone, 1.15)); arch(c, 0.8, 1.55, 4.1, V + 0.03, BIL_GLASS); band(c - 0.4, c + 0.4, 2.8, 2.85, V + 0.05, BIL_IRON); }   // protestant.ts:2892
    const double w = uc + s * 5.1;   // protestant.ts:2893
    if (w > 0.5 && w < L - 0.5) { band(w - 0.45, w + 0.45, 7.2, 9.0, V + 0.01, tone(stone, 1.15)); band(w - 0.32, w + 0.32, 7.35, 8.85, V + 0.03, BIL_GLASS); }   // protestant.ts:2894
  }

  // ---- the tall arched window with the clock in its head   (protestant.ts:2897)
  arch(uc, BIL_WIN_W + 0.8, BIL_WIN_Y0 - 0.15, BIL_WIN_Y1 - BIL_WIN_W / 2 - 0.1, V + 0.01, tone(stone, 1.2));   // protestant.ts:2898
  arch(uc, BIL_WIN_W, BIL_WIN_Y0, BIL_WIN_Y1 - BIL_WIN_W / 2, V + 0.03, BIL_GLASS);   // protestant.ts:2899
  for (double y = BIL_WIN_Y0 + 0.45; y < BIL_CLOCK_Y - 0.7; y += 0.45) band(uc - BIL_WIN_W / 2, uc + BIL_WIN_W / 2, y, y + 0.04, V + 0.05, BIL_IRON);   // protestant.ts:2900
  for (double u = -0.6; u <= 0.61; u += 0.3) band(uc + u - 0.02, uc + u + 0.02, BIL_WIN_Y0, BIL_CLOCK_Y - 0.6, V + 0.05, BIL_IRON);   // protestant.ts:2901
  {   // protestant.ts:2902
    std::vector<V3> face;
    for (int i = 0; i < 14; i++) { const double a = (double(i) / 14) * protestant_ts::PI * 2; face.push_back(P(uc + jsCos(a) * BIL_CLOCK_R, V + 0.07, BIL_CLOCK_Y + jsSin(a) * BIL_CLOCK_R)); }   // protestant.ts:2903
    poly(face, Rgb{0.92, 0.9, 0.84}, hint);   // protestant.ts:2904
    band(uc - 0.03, uc + 0.03, BIL_CLOCK_Y, BIL_CLOCK_Y + 0.42, V + 0.09, BIL_IRON);   // protestant.ts:2905
    band(uc, uc + 0.3, BIL_CLOCK_Y - 0.03, BIL_CLOCK_Y + 0.03, V + 0.09, BIL_IRON);   // protestant.ts:2906
  }

  // ---- the belfry behind the pediment: stone base, square lantern with arched louvres, lead dome, cross   (protestant.ts:2908)
  {   // protestant.ts:2909
    const EN bc = EN_(uc, BIL_BELFRY_V);
    const double w = 1.5;
    pr(rect(uc - w, uc + w, BIL_BELFRY_V - w, BIL_BELFRY_V + w), BIL_BELFRY_Y0, BIL_BELFRY_Y1, tone(stone, 1.0), tone(stone, 0.8));   // protestant.ts:2910
    const double lw = BIL_LANT_W + 0.15;   // protestant.ts:2911
    pr(rect(uc - lw, uc + lw, BIL_BELFRY_V - lw, BIL_BELFRY_V + lw), BIL_BELFRY_Y1 - 0.05, BIL_LANT_Y1, tone(stone, 1.06), tone(stone, 0.8));   // protestant.ts:2912
    pr(rect(uc - lw - 0.15, uc + lw + 0.15, BIL_BELFRY_V - lw - 0.15, BIL_BELFRY_V + lw + 0.15), BIL_LANT_Y1 - 0.25, BIL_LANT_Y1, tone(stone, 1.18), tone(stone, 0.8));   // protestant.ts:2913
    const double vf = BIL_BELFRY_V + lw + 0.03;   // protestant.ts:2914
    arch(uc, 1.1, BIL_BELFRY_Y1 + 0.2, BIL_LANT_Y1 - 1.0, vf, BIL_GLASS);   // protestant.ts:2915
    for (const int s : {-1, 1}) {   // protestant.ts:2916 the side faces
      const double us = uc + s * (lw + 0.03), r = 0.55;   // protestant.ts:2917
      const V3 sh = {fu[0] * s, fu[1] * s, 0};
      std::vector<V3> pts = {P(us, BIL_BELFRY_V - r, BIL_BELFRY_Y1 + 0.2), P(us, BIL_BELFRY_V + r, BIL_BELFRY_Y1 + 0.2), P(us, BIL_BELFRY_V + r, BIL_LANT_Y1 - 1.0)};   // protestant.ts:2918
      for (int i = 1; i < 8; i++) { const double a = (double(i) / 8) * protestant_ts::PI; pts.push_back(P(us, BIL_BELFRY_V + jsCos(a) * r, BIL_LANT_Y1 - 1.0 + jsSin(a) * r)); }   // protestant.ts:2919
      pts.push_back(P(us, BIL_BELFRY_V - r, BIL_LANT_Y1 - 1.0));   // protestant.ts:2920
      poly(pts, BIL_GLASS, sh);   // protestant.ts:2921
    }
    const std::vector<EN> ring8 = protestant_ts::rectPoly(bc, lw * 1.2, 8);   // protestant.ts:2923
    for (size_t i = 0; i < 8; i++) {   // protestant.ts:2924
      const EN p = ring8[i], q = ring8[(i + 1) % 8];   // protestant.ts:2925
      const double mx = (p[0] + q[0]) / 2 - bc[0], my = (p[1] + q[1]) / 2 - bc[1];
      poly({V3{p[0], p[1], BIL_LANT_Y1}, V3{q[0], q[1], BIL_LANT_Y1}, V3{bc[0], bc[1], BIL_DOME_Y1}}, i % 2 ? tone(BIL_LEAD, 0.92) : BIL_LEAD, V3{mx, my, 0.5});   // protestant.ts:2926
    }
    pr(rect(uc - 0.05, uc + 0.05, BIL_BELFRY_V - 0.05, BIL_BELFRY_V + 0.05), BIL_DOME_Y1 - 0.05, BIL_CROSS_Y1, BIL_IRON, BIL_IRON);   // protestant.ts:2928
    pr(rect(uc - 0.3, uc + 0.3, BIL_BELFRY_V - 0.04, BIL_BELFRY_V + 0.04), BIL_CROSS_Y1 - 0.6, BIL_CROSS_Y1 - 0.5, BIL_IRON, BIL_IRON);   // protestant.ts:2929
  }
}

}  // namespace geo
