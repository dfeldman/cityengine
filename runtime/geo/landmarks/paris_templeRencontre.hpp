// landmarks/paris/protestant.ts — templeRencontre (Temple de la Rencontre, travertine block with concrete fins). Line-by-line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace templeRencontre_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:2377-2394 the ring and the constants
const std::vector<EN> RE_RING = {EN{2.2, 13.3}, EN{8.8, 12.0}, EN{8.0, 7.6}, EN{7.6, 5.9}, EN{3.6, -13.1}, EN{3.4, -14.3}, EN{-8.4, -11.9}, EN{-2.9, 14.2}};
constexpr EN RE_FA = {8.8, 12.0}, RE_FB = {-2.9, 14.2};   // protestant.ts:2378 front, east corner to west corner (u to the viewer's right)
const Rgb RE_TRAV = {0.80, 0.74, 0.64};     // protestant.ts:2379
const Rgb RE_CONC = {0.50, 0.50, 0.48};     // protestant.ts:2380
const Rgb RE_MARBLE = {0.15, 0.16, 0.19};   // protestant.ts:2381
const Rgb RE_GLASS = {0.14, 0.18, 0.25};    // protestant.ts:2382
const Rgb RE_SIDE = {0.66, 0.62, 0.55};     // protestant.ts:2383
const Rgb RE_ROOF = {0.40, 0.41, 0.43};     // protestant.ts:2384
const Rgb RE_BAR = {0.72, 0.72, 0.70};      // protestant.ts:2385
constexpr double RE_H = 17.2;               // protestant.ts:2386 parapet height
constexpr double RE_GROUND_H = 4.2;         // protestant.ts:2387 top of the ground floor / travertine band
const std::vector<double> RE_FLOORS = {4.2, 7.4, 10.6, 13.8};   // protestant.ts:2388 storey bases above the ground floor
constexpr double RE_SPANDREL = 1.0, RE_GLAZE = 1.7;   // protestant.ts:2389
constexpr int RE_FINS = 13;                 // protestant.ts:2390 fins across the front
constexpr double RE_FIN_W = 0.46;           // protestant.ts:2391 fin width
constexpr double RE_FIN_D0 = 0.95, RE_FIN_D1 = 0.28;   // protestant.ts:2392 projection at the left end, at the right end
constexpr double RE_GATE_U0 = 0.5, RE_GATE_U1 = 5.3, RE_DOOR_U0 = 6.0, RE_DOOR_U1 = 7.7, RE_SHUT_U0 = 8.2, RE_SHUT_U1 = 10.2;   // protestant.ts:2393
constexpr double RE_PIL_W = 0.7;            // protestant.ts:2394

}  // namespace templeRencontre_ts

// protestant.ts:2396 templeRencontre
inline void templeRencontre(MeshBuilder& out, const Fit& fit) {
  using namespace templeRencontre_ts;
  const enframe::Frame F = enframe::registerRing(RE_RING, fit);   // protestant.ts:2397
  enframe::Tools T = enframe::tools(out, F);   // protestant.ts:2397
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:2398 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  const double L = jsHypot({RE_FB[0] - RE_FA[0], RE_FB[1] - RE_FA[1]});   // protestant.ts:2399
  const EN fu = {(RE_FB[0] - RE_FA[0]) / L, (RE_FB[1] - RE_FA[1]) / L}, fn = {fu[1], -fu[0]};   // protestant.ts:2400
  auto EN_ = [&](double u, double v) -> EN { return {RE_FA[0] + fu[0] * u + fn[0] * v, RE_FA[1] + fu[1] * u + fn[1] * v}; };   // protestant.ts:2401 (TS EN)
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };   // protestant.ts:2402
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };   // protestant.ts:2403
  const V3 hint = {fn[0], fn[1], 0};   // protestant.ts:2404
  auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {   // protestant.ts:2405
    poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hint);
  };

  pr(RE_RING, 0, RE_H, RE_SIDE, RE_ROOF, 3, 0.04);   // protestant.ts:2408 the block
  band(0, L, 0, RE_H, 0.02, RE_TRAV);   // protestant.ts:2409 travertine front skin
  band(0, L, RE_H - 0.5, RE_H, 0.08, tone(RE_TRAV, 1.08));   // protestant.ts:2410 parapet band
  pr(rect(0, L, 0, 0.1), RE_H, RE_H + 0.25, tone(RE_TRAV, 0.95), tone(RE_TRAV, 0.95));   // protestant.ts:2411 coping
  // ground floor: black marble, barred gate, glazed door, shuttered window   (protestant.ts:2412)
  band(0, L, 0, RE_GROUND_H - 0.5, 0.05, RE_MARBLE);   // protestant.ts:2413
  band(0, L, RE_GROUND_H - 0.6, RE_GROUND_H, 0.12, tone(RE_TRAV, 1.0));   // protestant.ts:2414 travertine lintel band
  band(RE_GATE_U0, RE_GATE_U1, 0.1, RE_GROUND_H - 0.7, 0.1, Rgb{0.05, 0.05, 0.06});   // protestant.ts:2415 dark passage behind the gate
  for (double u = RE_GATE_U0 + 0.15; u < RE_GATE_U1; u += 0.24) band(u - 0.025, u + 0.025, 0.1, RE_GROUND_H - 0.7, 0.16, RE_BAR);   // protestant.ts:2416
  band(RE_GATE_U0, RE_GATE_U1, 1.3, 1.4, 0.17, RE_BAR); band(RE_GATE_U0, RE_GATE_U1, 3.1, 3.2, 0.17, RE_BAR);   // protestant.ts:2417
  band(RE_DOOR_U0, RE_DOOR_U1, 0.12, RE_GROUND_H - 0.9, 0.1, RE_GLASS);   // protestant.ts:2418
  band(RE_DOOR_U0 + (RE_DOOR_U1 - RE_DOOR_U0) / 2 - 0.03, RE_DOOR_U0 + (RE_DOOR_U1 - RE_DOOR_U0) / 2 + 0.03, 0.12, RE_GROUND_H - 0.9, 0.12, RE_BAR);   // protestant.ts:2419
  band(RE_SHUT_U0, RE_SHUT_U1, 1.2, 3.0, 0.1, tone(RE_TRAV, 0.9));   // protestant.ts:2420 roller shutter
  for (const double u : {0.0, RE_GATE_U1 + 0.1, RE_DOOR_U1 + 0.1, L - RE_PIL_W}) pr(rect(u, u + RE_PIL_W, 0, 0.18), 0, RE_GROUND_H - 0.6, tone(RE_MARBLE, 1.25), tone(RE_MARBLE, 1.1));   // protestant.ts:2421
  // upper storeys: a glazed ribbon over each travertine spandrel   (protestant.ts:2422)
  for (const double y0 : RE_FLOORS) band(0.1, L - 0.1, y0 + RE_SPANDREL, y0 + RE_SPANDREL + RE_GLAZE, 0.1, RE_GLASS);   // protestant.ts:2423
  // the fins: a sawtooth of deep concrete blades from the first floor to the parapet, shortening left to right   (protestant.ts:2424)
  const double pitch = L / RE_FINS;   // protestant.ts:2425
  for (int i = 0; i < RE_FINS; i++) {   // protestant.ts:2426
    const double c = (i + 0.5) * pitch, d = RE_FIN_D0 + (RE_FIN_D1 - RE_FIN_D0) * (double(i) / (RE_FINS - 1));   // protestant.ts:2427
    pr(rect(c - RE_FIN_W / 2, c + RE_FIN_W / 2, 0.1, 0.1 + d), RE_GROUND_H, RE_H - 0.5, tone(RE_CONC, 0.94 + (i % 3) * 0.05), tone(RE_CONC, 1.15), 3, 0.05);   // protestant.ts:2428
  }
  // flank windows: dark ribbons on the east and west walls   (protestant.ts:2430)
  for (int i = 0; i < 4; i++) for (const double y0 : RE_FLOORS) {   // protestant.ts:2431
    const double v = 3 + i * 5.5;   // protestant.ts:2432
    for (int s = 0; s < 2; s++) {   // protestant.ts:2433
      const EN a = EN_(s ? L : 0, -v), b = EN_(s ? L : 0, -v - 2.2);   // protestant.ts:2434
      const V3 o = {fu[0] * (s ? 1 : -1), fu[1] * (s ? 1 : -1), 0};
      auto n = [&](const EN& p, double y) -> V3 { return {p[0] + o[0] * 0.04, p[1] + o[1] * 0.04, y}; };   // protestant.ts:2435
      poly({n(a, y0 + 1.2), n(b, y0 + 1.2), n(b, y0 + 2.6), n(a, y0 + 2.6)}, RE_GLASS, o);   // protestant.ts:2436
    }
  }
}

}  // namespace geo
