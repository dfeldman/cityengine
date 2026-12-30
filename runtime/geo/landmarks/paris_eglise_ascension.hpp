// landmarks/paris/protestant.ts — Eglise de l'Ascension (Paris). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace eglise_ascension_ts {
using enframe::EN;
using enframe::tone;
using protestant_ts::ogive;

constexpr std::array<EN, 12> AS_RING = {EN{-1191.68, 2799.68}, EN{-1198.0, 2793.85}, EN{-1200.53, 2791.55}, EN{-1203.03, 2789.26}, EN{-1194.54, 2779.66},
  EN{-1195.45, 2779.49}, EN{-1202.69, 2772.98}, EN{-1201.36, 2771.39}, EN{-1199.74, 2772.68}, EN{-1198.09, 2770.75}, EN{-1180.82, 2786.06}, EN{-1184.07, 2790.14}};   // protestant.ts:2566
constexpr EN AS_FRONT_B = {-1180.82, 2786.06}, AS_FRONT_A = {-1191.68, 2799.68};   // protestant.ts:2567 the street edge, viewer's left end and right end
constexpr double AS_IN = 0.18;                  // protestant.ts:2568 the drawn front edge sits this far inside the OSM edge
const Rgb AS_STUCCO = {0.87, 0.77, 0.58};      // protestant.ts:2569
const Rgb AS_PLINTH = {0.62, 0.47, 0.20};      // protestant.ts:2570
const Rgb AS_STONE = {0.90, 0.83, 0.67};       // protestant.ts:2571
const Rgb AS_SLATE = {0.42, 0.46, 0.52};       // protestant.ts:2572
const Rgb AS_GLASS = {0.16, 0.19, 0.26};       // protestant.ts:2573
const Rgb AS_WOOD = {0.34, 0.17, 0.08};        // protestant.ts:2574
const Rgb AS_IRON = {0.08, 0.08, 0.09};        // protestant.ts:2575
const Rgb AS_GOLD = {0.78, 0.60, 0.20};        // protestant.ts:2576
constexpr double AS_WING_H = 9.4;              // protestant.ts:2577 wing eaves (top of the cornice)
constexpr double AS_RAIL_H = 1.0;              // protestant.ts:2578 balustrade above it
constexpr double AS_PLINTH_H = 1.0;            // protestant.ts:2579
constexpr double AS_GABLE_S0 = 6.3, AS_GABLE_S1 = 11.7;   // protestant.ts:2580 central gable across the front (s from the viewer's left)
constexpr double AS_PEAK = 14.2;               // protestant.ts:2581 gable apex
constexpr double AS_CORNICE_H = 0.5;           // protestant.ts:2582
constexpr double AS_PINN_TOP = 12.4;           // protestant.ts:2583 flank pinnacles
constexpr double AS_BELL_H = 4.0;              // protestant.ts:2584 bellcote above the apex
constexpr double AS_CROSS_H = 1.8;             // protestant.ts:2585
constexpr double AS_NAVE_D = 14.0;             // protestant.ts:2586 nave roof depth behind the front
constexpr double AS_PORTAL_W = 2.1, AS_PORTAL_H = 3.9;   // protestant.ts:2587
constexpr double AS_UP_WIN_W = 1.5, AS_UP_WIN_Y0 = 5.6, AS_UP_WIN_H = 3.4;   // protestant.ts:2588
constexpr double AS_GABLE_WIN_W = 1.5, AS_GABLE_WIN_Y0 = 6.6, AS_GABLE_WIN_H = 4.4;   // protestant.ts:2589
constexpr double AS_LANCET_W = 0.8, AS_LANCET_Y0 = 1.9, AS_LANCET_H = 2.4;   // protestant.ts:2590
constexpr double AS_POST_PITCH = 0.45;         // protestant.ts:2591

}  // namespace eglise_ascension_ts

// protestant.ts:2593 egliseAscension
inline void egliseAscension(MeshBuilder& out, const Fit& fit) {
  using namespace eglise_ascension_ts;
  std::vector<EN> ring(AS_RING.begin(), AS_RING.end());
  const double L = jsHypot({AS_FRONT_A[0] - AS_FRONT_B[0], AS_FRONT_A[1] - AS_FRONT_B[1]});
  const EN fu = {(AS_FRONT_A[0] - AS_FRONT_B[0]) / L, (AS_FRONT_A[1] - AS_FRONT_B[1]) / L};
  const EN fn = {fu[1], -fu[0]};
  // protestant.ts:2598 pull the street edge's three vertices inside
  for (int i : {0, 10, 11}) ring[i] = {ring[i][0] - fn[0] * AS_IN, ring[i][1] - fn[1] * AS_IN};
  const enframe::Frame F = enframe::registerRing(ring, fit);
  enframe::Tools T = enframe::tools(out, F);
  auto ENP = [&](double s, double v) -> EN { return {AS_FRONT_B[0] + fu[0] * s + fn[0] * (v - AS_IN), AS_FRONT_B[1] + fu[1] * s + fn[1] * (v - AS_IN)}; };
  auto P = [&](double s, double v, double y) -> V3 { const EN p = ENP(s, v); return {p[0], p[1], y}; };
  auto rect = [&](double s0, double s1, double v0, double v1) -> std::vector<EN> { return {ENP(s0, v0), ENP(s1, v0), ENP(s1, v1), ENP(s0, v1)}; };
  const V3 nf = {fn[0], fn[1], 0}, nl = {-fu[0], -fu[1], 0}, nr = {fu[0], fu[1], 0};
  const double sc = (AS_GABLE_S0 + AS_GABLE_S1) / 2;
  auto band = [&](double s0, double s1, double y0, double y1, double v, const Rgb& col) {
    T.poly({P(s0, v, y0), P(s1, v, y0), P(s1, v, y1), P(s0, v, y1)}, col, nf);
  };
  // protestant.ts:2612 an ogive (pointed arch) on the front at along-position s
  auto og = [&](double s, double y0, double w, double h, const Rgb& col, double v) { protestant_ts::ogive(T, ENP(s, 0), fu, fn, y0, w, h, col, v); };
  auto lancet = [&](double s, double y0, double w, double h) {
    og(s, y0 - 0.15, w + 0.45, h + 0.3, AS_STONE, 0.04);
    og(s, y0, w, h, AS_GLASS, 0.08);
  };

  // protestant.ts:2619 the body: the whole ring to the wing eaves, then the plinth, cornice and balustrade on the street
  T.prism(ring, 0, AS_WING_H, AS_STUCCO, AS_STUCCO, 3, 0.03);
  band(0, L, 0, AS_PLINTH_H, 0.03, AS_PLINTH);
  band(0, L, AS_WING_H - AS_CORNICE_H, AS_WING_H, 0.1, AS_STONE);
  band(0, L, 4.55, 4.85, 0.06, AS_STONE);   // first-floor string course
  for (const auto& ab : std::array<std::array<double, 2>, 2>{{{0, AS_GABLE_S0}, {AS_GABLE_S1, L}}}) {
    const double a = ab[0], b = ab[1];
    band(a, b, AS_WING_H, AS_WING_H + 0.12, 0.08, AS_STONE);
    band(a, b, AS_WING_H + AS_RAIL_H - 0.12, AS_WING_H + AS_RAIL_H, 0.08, AS_STONE);
    for (double s = a + 0.2; s < b - 0.1; s += AS_POST_PITCH)
      T.prism(rect(s - 0.07, s + 0.07, 0.0, 0.12), AS_WING_H + 0.12, AS_WING_H + AS_RAIL_H - 0.12, AS_STONE, AS_STONE);
  }
  // protestant.ts:2634 the wings: a pointed upper window over paired lancets, on each side of the gable
  for (double sw : {3.1, 14.1}) {
    og(sw, AS_UP_WIN_Y0 - 0.2, AS_UP_WIN_W + 0.7, AS_UP_WIN_H + 0.5, AS_STONE, 0.04);
    og(sw, AS_UP_WIN_Y0, AS_UP_WIN_W, AS_UP_WIN_H, AS_GLASS, 0.08);
    band(sw - 0.05, sw + 0.05, AS_UP_WIN_Y0, AS_UP_WIN_Y0 + AS_UP_WIN_H - AS_UP_WIN_W * 0.5, 0.12, AS_STONE);
    band(sw - 0.9, sw + 0.9, 4.3, 5.1, 0.08, tone(AS_STONE, 0.96));   // the quatrefoil panel under the sill
    lancet(sw - 0.5, AS_LANCET_Y0, AS_LANCET_W, AS_LANCET_H);
    lancet(sw + 0.5, AS_LANCET_Y0, AS_LANCET_W, AS_LANCET_H);
  }
  // protestant.ts:2648 the gable: steep slate roof, stone-edged front, pointed window, portal with its mosaic arch
  const double s0 = AS_GABLE_S0, s1 = AS_GABLE_S1;
  T.poly({P(s0, 0, AS_WING_H), P(s1, 0, AS_WING_H), P(sc, 0, AS_PEAK)}, AS_STUCCO, nf);
  for (const auto& sh : std::array<std::pair<double, V3>, 2>{{{s0, nl}, {s1, nr}}}) {
    const double sa = sh.first;
    const V3& hn = sh.second;
    T.poly({P(sa, 0, AS_WING_H), P(sc, 0, AS_PEAK), P(sc, -AS_NAVE_D, AS_PEAK), P(sa, -AS_NAVE_D, AS_WING_H)}, AS_SLATE, {hn[0] * 0.6, hn[1] * 0.6, 0.8});
    T.poly({P(sa, 0.1, AS_WING_H), P(sc, 0.1, AS_PEAK), P(sc, 0.1, AS_PEAK - 0.45), P(sa, 0.1, AS_WING_H - 0.45)}, AS_STONE, nf);   // raking coping
  }
  T.poly({P(s0, -AS_NAVE_D, AS_WING_H), P(s1, -AS_NAVE_D, AS_WING_H), P(sc, -AS_NAVE_D, AS_PEAK)}, AS_STUCCO, {-fn[0], -fn[1], 0});
  og(sc, AS_GABLE_WIN_Y0 - 0.25, AS_GABLE_WIN_W + 0.8, AS_GABLE_WIN_H + 0.55, AS_STONE, 0.04);
  og(sc, AS_GABLE_WIN_Y0, AS_GABLE_WIN_W, AS_GABLE_WIN_H, AS_GLASS, 0.08);
  band(sc - 0.05, sc + 0.05, AS_GABLE_WIN_Y0, AS_GABLE_WIN_Y0 + AS_GABLE_WIN_H - AS_GABLE_WIN_W * 0.6, 0.12, AS_STONE);
  band(sc - 1.1, sc + 1.1, 4.7, 5.9, 0.08, tone(AS_STONE, 0.96));   // the quatrefoil panel and statuette
  og(sc, 0.2, AS_PORTAL_W + 1.6, AS_PORTAL_H + 1.5, AS_STONE, 0.04);   // the arch with its mosaic band
  og(sc, 0.2, AS_PORTAL_W + 1.0, AS_PORTAL_H + 0.9, AS_GOLD, 0.07);
  og(sc, 0.2, AS_PORTAL_W + 0.35, AS_PORTAL_H + 0.3, AS_STONE, 0.1);
  og(sc, 0.35, AS_PORTAL_W, AS_PORTAL_H, AS_WOOD, 0.13);   // the door
  band(sc - 0.04, sc + 0.04, 0.35, 2.9, 0.15, AS_IRON);
  for (double dy : {0.8, 1.7, 2.6})
    for (double ds : {-0.5, 0.5}) band(sc + ds - 0.3, sc + ds + 0.3, dy, dy + 0.14, 0.16, AS_IRON);
  for (double sa : {sc - AS_PORTAL_W / 2 - 0.1, sc + AS_PORTAL_W / 2 + 0.1})
    T.prism(rect(sa - 0.12, sa + 0.12, 0.0, 0.15), 0.35, 3.3, AS_STONE, AS_STONE);   // jamb shafts
  T.prism(rect(sc - 1.6, sc + 1.6, 0.0, 0.15), 0, 0.3, tone(AS_STONE, 0.9), tone(AS_STONE, 0.9));   // the threshold
  // protestant.ts:2680 pinnacles flanking the gable
  for (double sp : {s0 + 0.35, s1 - 0.35}) {
    T.prism(rect(sp - 0.4, sp + 0.4, 0.0, 0.8), AS_WING_H, AS_PINN_TOP, AS_STUCCO, AS_STONE);
    const V3 tip = P(sp, 0.4, AS_PINN_TOP + 1.8);
    const std::vector<V3> q = {P(sp - 0.4, 0, AS_PINN_TOP), P(sp + 0.4, 0, AS_PINN_TOP), P(sp + 0.4, 0.8, AS_PINN_TOP), P(sp - 0.4, 0.8, AS_PINN_TOP)};
    for (int k = 0; k < 4; k++) {
      const V3 a = q[k], b = q[(k + 1) % 4];
      const V3 m = {(a[0] + b[0]) / 2 - tip[0], (a[1] + b[1]) / 2 - tip[1], 0.4};
      T.poly({a, b, tip}, AS_STONE, m);
    }
  }
  // protestant.ts:2692 the bellcote on the apex: a stone frame with two open bays, a pyramid cap and a cross
  const double bt = AS_PEAK - 0.2, bm = bt + AS_BELL_H * 0.55;
  T.prism(rect(sc - 0.55, sc + 0.55, -0.9, 0.0), bt, bm, AS_STONE, AS_STONE);
  band(sc - 0.4, sc + 0.4, bt + 0.4, bm - 0.15, 0.03, AS_GLASS);
  const V3 roofTip = P(sc, -0.45, bt + AS_BELL_H);
  const std::vector<V3> bq = {P(sc - 0.6, 0.05, bm), P(sc + 0.6, 0.05, bm), P(sc + 0.6, -0.95, bm), P(sc - 0.6, -0.95, bm)};
  for (int k = 0; k < 4; k++) {
    const V3 a = bq[k], b = bq[(k + 1) % 4];
    const V3 m = {(a[0] + b[0]) / 2 - roofTip[0], (a[1] + b[1]) / 2 - roofTip[1], 0.5};
    T.poly({a, b, roofTip}, AS_STONE, m);
  }
  T.prism(rect(sc - 0.05, sc + 0.05, -0.5, -0.4), bt + AS_BELL_H, bt + AS_BELL_H + AS_CROSS_H, AS_STONE, AS_STONE);
  T.prism(rect(sc - 0.4, sc + 0.4, -0.5, -0.4), bt + AS_BELL_H + AS_CROSS_H * 0.55, bt + AS_BELL_H + AS_CROSS_H * 0.55 + 0.12, AS_STONE, AS_STONE);
}

}  // namespace geo
