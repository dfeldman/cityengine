// landmarks/paris/protestant.ts — Baptisterie / Eglise baptiste de Lille (rue de Lille). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace baptiste_lille_ts {
using enframe::EN;
using enframe::tone;
using protestant_ts::gothicWindow;
using protestant_ts::ogive;

constexpr std::array<EN, 24> BL_RING = {EN{-199.6, -161.7}, EN{-193.4, -164.4}, EN{-186.2, -167.7}, EN{-186.8, -169.1}, EN{-187.5, -170.5}, EN{-195.6, -166.9},
  EN{-198.1, -172.2}, EN{-190.0, -176.0}, EN{-191.6, -179.6}, EN{-193.4, -183.3}, EN{-195.2, -187.5}, EN{-200.9, -199.8}, EN{-208.3, -196.5}, EN{-214.4, -193.8},
  EN{-211.4, -187.3}, EN{-210.6, -185.6}, EN{-207.9, -180.1}, EN{-206.3, -176.5}, EN{-205.6, -175.0}, EN{-203.9, -171.3}, EN{-203.2, -169.8}, EN{-201.5, -165.9},
  EN{-200.9, -164.8}, EN{-200.2, -163.0}};   // protestant.ts:1272
constexpr EN BL_FA = {-200.9, -199.8}, BL_FB = {-214.4, -193.8};   // protestant.ts:1273 front, east to west (outward = south-south-west, onto rue de Lille)
const Rgb BL_STONE = {0.80, 0.74, 0.62};        // protestant.ts:1274
const Rgb BL_SLATE = {0.30, 0.31, 0.34};        // protestant.ts:1275
const Rgb BL_GLASS = {0.13, 0.15, 0.20};        // protestant.ts:1276
const Rgb BL_GREEN = {0.07, 0.17, 0.12};        // protestant.ts:1277
const Rgb BL_WARM = {0.78, 0.60, 0.30};         // protestant.ts:1278 lit shopfront glass
constexpr double BL_M = 0.0169;                 // protestant.ts:1279 metres per photo pixel (14.7 m front over 870 px)
constexpr double BL_GROUND = 1300;              // protestant.ts:1280 photo y of the pavement
constexpr double BL_X0 = 40;                    // protestant.ts:1281 photo x of the front's left edge
constexpr double BL_PORTAL_X = 483, BL_DOOR_W = 2.3, BL_DOOR_H = 3.6;   // protestant.ts:1282
constexpr double BL_ARCH_W = 5.1, BL_ARCH_H = 7.5;       // protestant.ts:1283 portal archivolt
constexpr double BL_STRING_H = 7.4;                      // protestant.ts:1284 ground-floor string course
constexpr double BL_CORNICE_H = 14.7;                    // protestant.ts:1285
constexpr double BL_PARAPET_H = 1.2;                     // protestant.ts:1286
constexpr double BL_EAVES_H = 18.3;                      // protestant.ts:1287 gable walls rise to here
constexpr double BL_PEAK_H = 21.3;                       // protestant.ts:1288
constexpr double BL_GABLE_X0 = 300, BL_GABLE_X1 = 655;   // protestant.ts:1289
constexpr double BL_NAVE_H = 14.7;                       // protestant.ts:1290
constexpr double BL_RIDGE = 4.5;                         // protestant.ts:1291
constexpr double BL_NAVE_DEPTH = 32;                     // protestant.ts:1292

}  // namespace baptiste_lille_ts

// protestant.ts:1294 baptisteLille
inline void baptisteLille(MeshBuilder& out, const Fit& fit) {
  using namespace baptiste_lille_ts;
  const enframe::Frame F = enframe::registerRing(std::vector<EN>(BL_RING.begin(), BL_RING.end()), fit);
  enframe::Tools T = enframe::tools(out, F);
  // protestant.ts:1295 the front's own axis: fu along it (east to west), fn its outward normal
  const double L = jsHypot({BL_FB[0] - BL_FA[0], BL_FB[1] - BL_FA[1]});
  const EN fu = {(BL_FB[0] - BL_FA[0]) / L, (BL_FB[1] - BL_FA[1]) / L};
  const EN fn = {-fu[1], fu[0]};
  auto ENP = [&](double u, double v) -> EN { return {BL_FA[0] + fu[0] * u + fn[0] * v, BL_FA[1] + fu[1] * u + fn[1] * v}; };
  auto P = [&](double u, double v, double y) -> V3 { const EN p = ENP(u, v); return {p[0], p[1], y}; };
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {ENP(u0, v0), ENP(u1, v0), ENP(u1, v1), ENP(u0, v1)}; };
  const V3 hint = {fn[0], fn[1], 0};
  const double W = L, mid = W / 2;
  const Rgb stone = BL_STONE;
  auto uOfX = [&](double px) -> double { return W * ((px - BL_X0) / 870); };   // photo x (left = west, seen from the street) to u from the east end
  auto yOf = [&](double py) -> double { return (BL_GROUND - py) * BL_M; };
  auto wOf = [&](double px) -> double { return px * BL_M; };
  auto uOf = [&](double e, double n) -> double { return (e - BL_FA[0]) * fu[0] + (n - BL_FA[1]) * fu[1]; };

  // protestant.ts:1305 nave, front block, cornice, balustrades, central gable
  T.prism(std::vector<EN>(BL_RING.begin(), BL_RING.end()), 0, BL_NAVE_H, tone(stone, 0.92), BL_SLATE, 0.9, 0.12);
  T.prism(rect(0.5, W - 0.5, -BL_NAVE_DEPTH, -3), BL_NAVE_H - 0.1,
          [&](double e, double n) -> double { return BL_NAVE_H + BL_RIDGE * jsMax(0.0, 1 - std::fabs(uOf(e, n) - mid) / (mid - 0.5)); }, BL_SLATE, tone(BL_SLATE, 0.9));
  T.prism(rect(0, W, -3.5, 0), 0, BL_CORNICE_H, tone(stone, 1.03), tone(stone, 0.9));
  T.prism(rect(0, W, -3.5, 0.35), BL_CORNICE_H - 0.55, BL_CORNICE_H, tone(stone, 1.1), tone(stone, 0.85));   // cornice
  const double g0 = uOfX(BL_GABLE_X1), g1 = uOfX(BL_GABLE_X0), gm = (g0 + g1) / 2;
  T.prism(rect(g0, g1, -4, -0.1), BL_CORNICE_H - 0.1,
          [&](double e, double n) -> double { return BL_EAVES_H + (BL_PEAK_H - BL_EAVES_H) * jsMax(0.0, 1 - std::fabs(uOf(e, n) - gm) / ((g1 - g0) / 2 - 0.05)); },
          tone(stone, 1.0), BL_SLATE, 0.8, 0.2);
  for (const auto& ab : std::array<std::array<double, 2>, 2>{{{40, 310}, {640, 910}}}) {   // balustrades
    const double ua = uOfX(ab[1]), ub = uOfX(ab[0]);
    T.prism(rect(ua, ub, -0.7, -0.15), BL_CORNICE_H, BL_CORNICE_H + BL_PARAPET_H, tone(stone, 0.9), tone(stone, 0.8));   // balustrade
  }
  for (double px : {75.0, 215.0, 740.0, 860.0}) {   // corner and mid pinnacles
    const double u = uOfX(px), h = (px == 75 || px == 860) ? 3.4 : 2.3;
    T.prism(rect(u - 0.3, u + 0.3, -0.9, -0.2), BL_CORNICE_H, BL_CORNICE_H + h, tone(stone, 1.05), tone(stone, 0.95));
  }
  T.poly({P(0, 0.12, 0), P(W, 0.12, 0), P(W, 0.12, 0.9), P(0, 0.12, 0.9)}, tone(stone, 0.78), hint);   // plinth
  T.poly({P(0, 0.14, BL_STRING_H), P(W, 0.14, BL_STRING_H), P(W, 0.14, BL_STRING_H + 0.5), P(0, 0.14, BL_STRING_H + 0.5)}, tone(stone, 1.1), hint);   // string course
  T.poly({P(0, 0.14, BL_CORNICE_H - 0.5), P(W, 0.14, BL_CORNICE_H - 0.5), P(W, 0.14, BL_CORNICE_H - 0.1), P(0, 0.14, BL_CORNICE_H - 0.1)}, tone(stone, 0.8), hint);   // carved frieze
  for (double px : {335.0, 625.0}) {   // pilaster strips either side of the rose window
    const double u = uOfX(px);
    T.prism(rect(u - 0.45, u + 0.45, 0, 0.3), BL_STRING_H, BL_CORNICE_H, tone(stone, 1.06), tone(stone, 0.9));
  }

  // protestant.ts:1331 windows: helper at a photo x
  auto win = [&](double px, double wpx, double y0px, double y1px, int mull, const Rgb& glass) {
    const EN c = ENP(uOfX(px), 0.1);
    gothicWindow(T, c, fu, fn, yOf(y0px), wOf(wpx), yOf(y1px) - yOf(y0px), mull, stone, glass);
  };
  // upper floor: rose window (centre) between two two-light traceried windows
  win(480, 160, 800, 470, 2, BL_GLASS);
  win(220, 120, 795, 560, 2, BL_GLASS);
  win(743, 120, 795, 560, 2, BL_GLASS);
  {   // rose: a pale ring with a dark disc
    const double uc = uOfX(480), cy = yOf(630), R = 1.0;
    std::vector<V3> pts, ring;
    for (int i = 0; i < 20; i++) {
      const double a = (double(i) / 20) * protestant_ts::PI * 2;
      pts.push_back(P(uc + jsCos(a) * R, 0.2, cy + jsSin(a) * R));
      ring.push_back(P(uc + jsCos(a) * R * 1.12, 0.17, cy + jsSin(a) * R * 1.12));
    }
    T.poly(ring, tone(stone, 1.15), hint);
    T.poly(pts, tone(BL_GLASS, 1.3), hint);
  }
  // gable: three louvred lancets
  for (double px : {435.0, 478.0, 520.0}) win(px, 38, 395, 235, 0, BL_GLASS);
  // ground floor: two triplets of lancets
  for (double x0 : {152.0, 682.0})
    for (int k = 0; k < 3; k++) win(x0 + k * 50, 28, 1030, 905, 0, BL_GLASS);
  // shopfronts: dark green frame, warm lit glass under a pointed-arch transom
  for (const auto& xx : std::array<std::array<double, 2>, 2>{{{125, 305}, {660, 840}}}) {
    const double ua = uOfX(xx[1]), ub = uOfX(xx[0]);
    T.poly({P(ua - 0.15, 0.2, 0.2), P(ub + 0.15, 0.2, 0.2), P(ub + 0.15, 0.2, yOf(1078)), P(ua - 0.15, 0.2, yOf(1078))}, BL_GREEN, hint);
    T.poly({P(ua, 0.28, yOf(1250)), P(ub, 0.28, yOf(1250)), P(ub, 0.28, yOf(1138)), P(ua, 0.28, yOf(1138))}, BL_WARM, hint);
    T.poly({P(ua, 0.28, yOf(1135)), P(ub, 0.28, yOf(1135)), P(ub, 0.28, yOf(1092)), P(ua, 0.28, yOf(1092))}, tone(BL_GREEN, 1.4), hint);
  }

  // protestant.ts:1350 portal: crocketed pointed archivolt, trefoil tympanum, lettered lintel, green double door
  const EN pc = ENP(uOfX(BL_PORTAL_X), 0);
  ogive(T, pc, fu, fn, 0.1, BL_ARCH_W + 0.5, BL_ARCH_H + 0.4, tone(stone, 1.15), 0.1);
  ogive(T, pc, fu, fn, 0.12, BL_ARCH_W - 0.5, BL_ARCH_H - 0.5, tone(stone, 0.95), 0.16);
  ogive(T, pc, fu, fn, 3.7, 2.4, 2.1, BL_GLASS, 0.24);   // trefoil tympanum glass
  T.poly({P(uOfX(BL_PORTAL_X) - 1.35, 0.26, 3.75), P(uOfX(BL_PORTAL_X) + 1.35, 0.26, 3.75), P(uOfX(BL_PORTAL_X) + 1.35, 0.26, 4.15), P(uOfX(BL_PORTAL_X) - 1.35, 0.26, 4.15)}, tone(stone, 0.8), hint);   // EGLISE BAPTISTE
  ogive(T, pc, fu, fn, 0.12, BL_DOOR_W, BL_DOOR_H, BL_GREEN, 0.3);
  for (double k : {-0.5, 0.5})
    for (double y : {0.35, 2.0}) {
      const double uc = uOfX(BL_PORTAL_X) + k * BL_DOOR_W * 0.5;
      T.poly({P(uc - 0.3, 0.34, y), P(uc + 0.3, 0.34, y), P(uc + 0.3, 0.34, y + 1.2), P(uc - 0.3, 0.34, y + 1.2)}, tone(BL_WARM, 0.55), hint);
    }
  for (double s : {-1.0, 1.0})
    for (int k = 0; k < 3; k++) {   // jamb colonnettes
      const double uc = uOfX(BL_PORTAL_X) + s * (BL_DOOR_W / 2 + 0.2 + k * 0.28);
      T.poly({P(uc - 0.09, 0.28, 0.2), P(uc + 0.09, 0.28, 0.2), P(uc + 0.09, 0.28, 3.65), P(uc - 0.09, 0.28, 3.65)}, tone(stone, 1.15), hint);
    }
}

}  // namespace geo
