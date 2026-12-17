// landmarks/paris/vincennes/pavillons.ts — Le Vau's Pavillons du Roi and de la Reine and the Portique at Vincennes. Complete line-by-line port;
// `// pavillons.ts:N` tags. Names live in geo::pavillons_vincennes_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {
namespace pavillons_vincennes_ts {

using bowl_ts::quadN;
using palaces::archOn;
using palaces::rectOn;
using R = std::array<double, 4>;

// pavillons.ts:20-22
inline const Rgb STONE = hex("#d8cfbb"), STONE_D = hex("#c4baa4"), SLATE = hex("#4a5058"), DARK = hex("#2e2c2a"), GLASS = hex("#3a4250");
constexpr double OX = 95, OZ = -93;
inline R sh(const R& r) { return {r[0] - OX, r[1] - OX, r[2] - OZ, r[3] - OZ}; }
// pavillons.ts:27-40
inline const R ROI = sh({8.5, 35, -148, -55});
constexpr double ROI_E = 16.5, ROI_R = 29;
constexpr double ROI_FRONT0 = -108 - OZ, ROI_FRONT1 = -92 - OZ, FRONT_D = 1.5, FRONT_H = 20.5;
inline const R REINE = sh({159.5, 171, -148, -55});
constexpr double REINE_E = 19, REINE_R = 26.5;
inline const R REINE_ENDS[2] = {sh({159.5, 182.2, -62.4, -55}), sh({159.5, 182.2, -147.7, -135})};
inline const R REINE_BULGE = sh({171, 174.1, -108.5, -92.6});
inline const R SCREEN = sh({35, 159.5, -47.3, -45.7});
constexpr double SCREEN_H = 7.5;
inline const R GATE = sh({84.7, 108.4, -47.6, -38});
constexpr double GATE_E = 6.6, GATE_R = 8.8, GATE_ARCH_W = 5.5, GATE_ARCH_H = 5.5;
constexpr double BAY = 3.6, WIN_W = 1.5, WIN_H = 3.2;
constexpr double STOREYS[3] = {1.3, 6.6, 11.6};
constexpr double CHIMNEY_W = 2.2, CHIMNEY_UP = 3.6;
constexpr double BRISIS_UP = 4.5, BRISIS_IN = 1.6;
constexpr int DORMER_EVERY = 1;
constexpr double BALUSTRADE_H = 1.1;

// pavillons.ts:47 a hipped roof, ridge along the longer side
inline void hip(MeshBuilder& out, const R& r, double yE, double yR, double o = 0.4) {
  const double x0 = r[0] - o, x1 = r[1] + o, z0 = r[2] - o, z1 = r[3] + o;
  const bool alongZ = z1 - z0 > x1 - x0;
  const double hw = alongZ ? (x1 - x0) / 2 : (z1 - z0) / 2;
  const double xm = (x0 + x1) / 2, zm = (z0 + z1) / 2;
  if (alongZ) {
    const double r0 = z0 + hw, r1 = z1 - hw;
    quadN(out, {{{x0, yE, z0}, {x0, yE, z1}, {xm, yR, r1}, {xm, yR, r0}}}, {-1, 1, 0}, SLATE);
    quadN(out, {{{x1, yE, z0}, {x1, yE, z1}, {xm, yR, r1}, {xm, yR, r0}}}, {1, 1, 0}, SLATE);
    quadN(out, {{{x0, yE, z0}, {x1, yE, z0}, {xm, yR, r0}, {xm, yR, r0}}}, {0, 1, -1}, SLATE);
    quadN(out, {{{x0, yE, z1}, {x1, yE, z1}, {xm, yR, r1}, {xm, yR, r1}}}, {0, 1, 1}, SLATE);
  } else {
    const double r0 = x0 + hw, r1 = x1 - hw;
    quadN(out, {{{x0, yE, z0}, {x1, yE, z0}, {r1, yR, zm}, {r0, yR, zm}}}, {0, 1, -1}, SLATE);
    quadN(out, {{{x0, yE, z1}, {x1, yE, z1}, {r1, yR, zm}, {r0, yR, zm}}}, {0, 1, 1}, SLATE);
    quadN(out, {{{x0, yE, z0}, {x0, yE, z1}, {r0, yR, zm}, {r0, yR, zm}}}, {-1, 1, 0}, SLATE);
    quadN(out, {{{x1, yE, z0}, {x1, yE, z1}, {r1, yR, zm}, {r1, yR, zm}}}, {1, 1, 0}, SLATE);
  }
}

// pavillons.ts:71 windows on the three storeys of one face, a dormer row on the roof above
inline void fenestrate(MeshBuilder& out, Face f, double plane, double t0, double t1, double y, double yE, double dormer) {
  const int n = (int)std::floor((t1 - t0) / BAY);
  const double step = (t1 - t0) / n;
  const double s = (f == Face::px || f == Face::pz) ? 1 : -1;
  const bool x = f == Face::px || f == Face::mx;
  for (int i = 0; i < n; i++) {
    const double t = t0 + (i + 0.5) * step;
    for (const double h : STOREYS) if (h + WIN_H < yE - 1) rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, y + h, y + h + WIN_H, GLASS);
    if (i % DORMER_EVERY) continue;
    const double d = s * dormer, yb = y + yE + 0.8;
    double a0 = plane + d - s * 1.2, a1 = plane + d + s * 0.2;
    if (a0 > a1) std::swap(a0, a1);
    if (x) block(out, a0, a1, t - 0.9, t + 0.9, yb, yb + 2.3, STONE);
    else block(out, t - 0.9, t + 0.9, a0, a1, yb, yb + 2.3, STONE);
    rectOn(out, f, plane + d + s * 0.2, t - 0.5, t + 0.5, yb + 0.2, yb + 1.8, GLASS);
    const double tp = plane + d + s * 0.2, tb = plane + d - s * 1.2;
    if (x) quadN(out, {{{tp, yb + 2.3, t - 1}, {tp, yb + 2.3, t + 1}, {tb, yb + 3.2, t}, {tp, yb + 3.2, t}}}, {s, 1, 0}, SLATE);
    else quadN(out, {{{t - 1, yb + 2.3, tp}, {t + 1, yb + 2.3, tp}, {t, yb + 3.2, tb}, {t, yb + 3.2, tp}}}, {0, 1, s}, SLATE);
  }
}

// pavillons.ts:87
inline void wing(MeshBuilder& out, const R& r, double y, double yE, double yR, double dormer, bool mansard = false) {
  const double x0 = r[0], x1 = r[1], z0 = r[2], z1 = r[3];
  block(out, x0, x1, z0, z1, y, y + yE, STONE);
  block(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, y, y + 0.9, STONE_D);
  block(out, x0 - 0.4, x1 + 0.4, z0 - 0.4, z1 + 0.4, y + yE - 0.6, y + yE, STONE_D);
  block(out, x0 - 0.1, x1 + 0.1, z0 - 0.1, z1 + 0.1, y + 5.9, y + 6.3, STONE_D);
  block(out, x0 - 0.1, x1 + 0.1, z0 - 0.1, z1 + 0.1, y + 11, y + 11.4, STONE_D);
  if (mansard) {
    const double a = x0, b = x1, c = z0, d = z1, i = BRISIS_IN, yb = y + yE + BRISIS_UP;
    quadN(out, {{{a - 0.4, y + yE, c - 0.4}, {b + 0.4, y + yE, c - 0.4}, {b - i, yb, c + i}, {a + i, yb, c + i}}}, {0, 0.4, -1}, SLATE);
    quadN(out, {{{a - 0.4, y + yE, d + 0.4}, {b + 0.4, y + yE, d + 0.4}, {b - i, yb, d - i}, {a + i, yb, d - i}}}, {0, 0.4, 1}, SLATE);
    quadN(out, {{{a - 0.4, y + yE, c - 0.4}, {a - 0.4, y + yE, d + 0.4}, {a + i, yb, d - i}, {a + i, yb, c + i}}}, {-1, 0.4, 0}, SLATE);
    quadN(out, {{{b + 0.4, y + yE, c - 0.4}, {b + 0.4, y + yE, d + 0.4}, {b - i, yb, d - i}, {b - i, yb, c + i}}}, {1, 0.4, 0}, SLATE);
    hip(out, {a + i, b - i, c + i, d - i}, yb, y + yR, 0);
  } else hip(out, r, y + yE, y + yR);
  fenestrate(out, Face::px, x1, z0, z1, y, yE, dormer); fenestrate(out, Face::mx, x0, z0, z1, y, yE, dormer);
  fenestrate(out, Face::pz, z1, x0, x1, y, yE, dormer); fenestrate(out, Face::mz, z0, x0, x1, y, yE, dormer);
}

// pavillons.ts:109
inline void chimneys(MeshBuilder& out, const R& r, double y, double yR, int n) {
  const double x0 = r[0], x1 = r[1], z0 = r[2], z1 = r[3];
  const double xm = (x0 + x1) / 2, hw = (x1 - x0) / 2;
  for (int i = 0; i < n; i++) {
    const double z = z0 + hw + 2 + (i * (z1 - z0 - 2 * hw - 4)) / (n - 1);
    for (const double dx : {-hw * 0.35, hw * 0.35}) {
      block(out, xm + dx - CHIMNEY_W / 2, xm + dx + CHIMNEY_W / 2, z - 1.6, z + 1.6, y + yR - 4, y + yR + CHIMNEY_UP, STONE);
      block(out, xm + dx - CHIMNEY_W / 2 - 0.2, xm + dx + CHIMNEY_W / 2 + 0.2, z - 1.8, z + 1.8, y + yR + CHIMNEY_UP - 0.4, y + yR + CHIMNEY_UP, STONE_D);
    }
  }
}

// pavillons.ts:120
inline void roiFront(MeshBuilder& out, double y) {
  const double x = ROI[1], z0 = ROI_FRONT0, z1 = ROI_FRONT1, xf = x + FRONT_D, zm = (z0 + z1) / 2;
  block(out, x, xf, z0, z1, y, y + FRONT_H, STONE);
  for (int i = 0; i <= 4; i++) {
    const double z = z0 + 0.6 + (i * (z1 - z0 - 1.2)) / 4;
    block(out, xf, xf + 0.35, z - 0.45, z + 0.45, y + 0.9, y + FRONT_H - 1, STONE_D);
  }
  for (const double h : {6.0, 11.2, FRONT_H - 1}) block(out, xf, xf + 0.5, z0, z1, y + h, y + h + 0.5, STONE_D);
  for (int i = 0; i < 4; i++) {
    const double t = z0 + 0.6 + ((i + 0.5) * (z1 - z0 - 1.2)) / 4;
    archOn(out, Face::px, xf, t, y + 1.2, 1.8, 4, i == 1 || i == 2 ? DARK : GLASS);
    for (const double h : {6.8, 12.0}) rectOn(out, Face::px, xf, t - 0.8, t + 0.8, y + h, y + h + 3.4, GLASS);
  }
  const double yp = y + FRONT_H - 0.5;
  quadN(out, {{{xf + 0.5, yp, z0 - 0.3}, {xf + 0.5, yp, z1 + 0.3}, {xf + 0.5, yp + 4, zm}, {xf + 0.5, yp + 4, zm}}}, {1, 0, 0}, STONE_D);
  quadN(out, {{{xf + 0.5, yp, z0 - 0.3}, {xf + 0.5, yp + 4, zm}, {x - 2, yp + 4, zm}, {x - 2, yp, z0 - 0.3}}}, {0, 1, -1}, SLATE);
  quadN(out, {{{xf + 0.5, yp, z1 + 0.3}, {xf + 0.5, yp + 4, zm}, {x - 2, yp + 4, zm}, {x - 2, yp, z1 + 0.3}}}, {0, 1, 1}, SLATE);
}

// pavillons.ts:141
inline void portique(MeshBuilder& out, double y) {
  const double x0 = SCREEN[0], x1 = SCREEN[1], z0 = SCREEN[2], z1 = SCREEN[3], g0 = GATE[0], g1 = GATE[1], gz0 = GATE[2], gz1 = GATE[3];
  for (const auto& ab : {std::array<double, 2>{x0, g0}, std::array<double, 2>{g1, x1}}) {
    const double a = ab[0], b = ab[1];
    block(out, a, b, z0, z1, y, y + SCREEN_H, STONE);
    block(out, a, b, z0 - 0.3, z1 + 0.3, y + SCREEN_H - 0.7, y + SCREEN_H, STONE_D);
    block(out, a, b, z0, z0 + 0.25, y + SCREEN_H, y + SCREEN_H + BALUSTRADE_H, STONE_D);
    block(out, a, b, z1 - 0.25, z1, y + SCREEN_H, y + SCREEN_H + BALUSTRADE_H, STONE_D);
    const int n = (int)jsRound((b - a) / 4.2);
    const double step = (b - a) / n;
    for (int i = 0; i < n; i++) {
      const double t = a + (i + 0.5) * step;
      archOn(out, Face::pz, z1, t, y, step * 0.62, 5.2, DARK); archOn(out, Face::mz, z0, t, y, step * 0.62, 5.2, DARK);
    }
  }
  block(out, g0, g1, gz0, gz1, y, y + GATE_E, STONE);
  block(out, g0 - 0.3, g1 + 0.3, gz0 - 0.3, gz1 + 0.3, y + GATE_E - 0.6, y + GATE_E, STONE_D);
  hip(out, GATE, y + GATE_E, y + GATE_R, 0.3);
  const double gm = (g0 + g1) / 2;
  for (int fi = 0; fi < 2; fi++) {
    const Face f = fi == 0 ? Face::pz : Face::mz;
    const double p = fi == 0 ? gz1 : gz0;
    const double s = fi == 0 ? 1 : -1;
    archOn(out, f, p, gm, y, GATE_ARCH_W, GATE_ARCH_H, DARK);
    for (const double t : {-1.0, 1.0}) {
      archOn(out, f, p, gm + t * 7, y, 2.6, 4, DARK);
      for (const double c : {4.2, 9.8}) {
        double q0 = p, q1 = p + s * 0.6;
        if (q0 > q1) std::swap(q0, q1);
        block(out, gm + t * c - 0.4, gm + t * c + 0.4, q0, q1, y, y + GATE_E - 0.6, STONE_D);
      }
    }
  }
}

}  // namespace pavillons_vincennes_ts

// pavillons.ts:166
inline void pavillonsVincennes(MeshBuilder& out, const Fit& fit) {
  using namespace pavillons_vincennes_ts;
  const double y = fit.grade.value_or(0);
  wing(out, ROI, y, ROI_E, ROI_R, 3);
  chimneys(out, ROI, y, ROI_R, 5);
  roiFront(out, y);
  wing(out, REINE, y, REINE_E, REINE_R, 1.8, true);
  chimneys(out, REINE, y, REINE_R, 3);
  for (const R& e : REINE_ENDS) wing(out, e, y, REINE_E, REINE_R + 0.5, 1.8, true);
  block(out, REINE_BULGE[0], REINE_BULGE[1], REINE_BULGE[2], REINE_BULGE[3], y, y + REINE_E, STONE);
  portique(out, y);
}

}  // namespace geo
