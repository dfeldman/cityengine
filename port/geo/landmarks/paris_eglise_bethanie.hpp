// landmarks/paris/protestant.ts — Eglise Bethanie (Paris). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace eglise_bethanie_ts {
using enframe::EN;
using enframe::tone;

constexpr std::array<EN, 13> BT_RING = {EN{4987.0, 70.8}, EN{4980.8, 67.8}, EN{4976.3, 65.5}, EN{4980.8, 56.7}, EN{4978.6, 55.5}, EN{4982.4, 48.1},
  EN{4984.6, 49.2}, EN{4990.9, 52.3}, EN{5000.5, 57.0}, EN{4997.9, 61.9}, EN{4995.8, 65.9}, EN{4993.9, 69.7}, EN{4992.1, 73.3}};   // protestant.ts:1978
constexpr EN BT_FA = {4992.1, 73.3}, BT_FB = {5000.5, 57.0};   // protestant.ts:1979 street front, viewer's right to left
const Rgb BT_WALL = {0.84, 0.80, 0.68};                        // protestant.ts:1980
const Rgb BT_STONE = {0.66, 0.64, 0.58};                       // protestant.ts:1981
const Rgb BT_BRICK = {0.55, 0.27, 0.22};                       // protestant.ts:1982
const Rgb BT_TILE = {0.45, 0.24, 0.18};                        // protestant.ts:1983
const Rgb BT_SLATE = {0.30, 0.31, 0.34};                       // protestant.ts:1984
const Rgb BT_DOOR = {0.80, 0.56, 0.10};                        // protestant.ts:1985
const Rgb BT_GLASS = {0.16, 0.19, 0.24};                       // protestant.ts:1986
constexpr double BT_N0 = 4.5, BT_N1 = 11.7;                    // protestant.ts:1987 nave bay across the front
constexpr double BT_NAVE_D = 17.0;                             // protestant.ts:1988 nave depth behind the front
constexpr double BT_EAVE = 10.2, BT_APEX = 13.3;               // protestant.ts:1989
constexpr double BT_WING_H = 4.8, BT_WING_RISE = 1.3, BT_WING_PITCH = 3.5;   // protestant.ts:1990
constexpr double BT_PLINTH = 0.8;                              // protestant.ts:1991
constexpr double BT_STRIPE = 0.85;                             // protestant.ts:1992 stripe pitch on the wings; brick fraction below
constexpr double BT_BRICK_FRAC = 0.55;                         // protestant.ts:1993

}  // namespace eglise_bethanie_ts

// protestant.ts:1995 egliseBethanie
inline void egliseBethanie(MeshBuilder& out, const Fit& fit) {
  using namespace eglise_bethanie_ts;
  const enframe::Frame F = enframe::registerRing(std::vector<EN>(BT_RING.begin(), BT_RING.end()), fit);
  enframe::Tools T = enframe::tools(out, F);
  // protestant.ts:1996 the street front's own axis
  const double L = jsHypot({BT_FB[0] - BT_FA[0], BT_FB[1] - BT_FA[1]});
  const EN fu = {(BT_FB[0] - BT_FA[0]) / L, (BT_FB[1] - BT_FA[1]) / L};
  const EN fn = {-fu[1], fu[0]};
  auto ENP = [&](double u, double v) -> EN { return {BT_FA[0] + fu[0] * u + fn[0] * v, BT_FA[1] + fu[1] * u + fn[1] * v}; };
  auto P = [&](double u, double v, double y) -> V3 { const EN p = ENP(u, v); return {p[0], p[1], y}; };
  const V3 hint = {fn[0], fn[1], 0};
  auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {
    T.poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hint);
  };
  // round-arched opening: centre u, base y0, width w, total height h
  auto arch = [&](double uc, double y0, double w, double h, const Rgb& col, double v) {
    const double r = w / 2, ys = y0 + h - r;
    std::vector<V3> pts = {P(uc - r, v, y0), P(uc + r, v, y0)};
    for (int i = 0; i <= 8; i++) {
      const double a = (double(i) / 8) * protestant_ts::PI;
      pts.push_back(P(uc - r * jsCos(a), v, ys + r * jsSin(a)));
    }
    T.poly(pts, col, hint);
  };
  const double mid = (BT_N0 + BT_N1) / 2, nw = BT_N1 - BT_N0;

  // protestant.ts:2012 low body over the whole plan, then the nave block with its slate gable roof
  T.prism(std::vector<EN>(BT_RING.begin(), BT_RING.end()), 0, BT_WING_H, BT_WALL, BT_TILE);
  const std::vector<EN> nave = {ENP(BT_N0, 0), ENP(BT_N1, 0), ENP(BT_N1, -BT_NAVE_D), ENP(BT_N0, -BT_NAVE_D)};
  T.prism(nave, 0, BT_EAVE, BT_WALL, BT_SLATE);
  {
    const double y0 = BT_EAVE - 0.05, vB = -BT_NAVE_D, o = 0.25;
    T.poly({P(BT_N0 - o, 0.3, y0), P(mid, 0.3, BT_APEX), P(mid, vB, BT_APEX), P(BT_N0 - o, vB, y0)}, BT_SLATE, {fu[0] * -0.5, fu[1] * -0.5, 1});
    T.poly({P(BT_N1 + o, 0.3, y0), P(mid, 0.3, BT_APEX), P(mid, vB, BT_APEX), P(BT_N1 + o, vB, y0)}, tone(BT_SLATE, 0.92), {fu[0] * 0.5, fu[1] * 0.5, 1});
    T.poly({P(BT_N0, 0.01, BT_EAVE - 0.05), P(BT_N1, 0.01, BT_EAVE - 0.05), P(mid, 0.01, BT_APEX)}, BT_WALL, hint);   // front gable
    T.poly({P(BT_N0 - o, 0.3, y0), P(mid, 0.3, BT_APEX + 0.05), P(mid, 0.3, BT_APEX - 0.25), P(BT_N0 - o, 0.3, y0 - 0.25)}, tone(BT_WALL, 1.1), hint);
    T.poly({P(BT_N1 + o, 0.3, y0), P(mid, 0.3, BT_APEX + 0.05), P(mid, 0.3, BT_APEX - 0.25), P(BT_N1 + o, 0.3, y0 - 0.25)}, tone(BT_WALL, 1.1), hint);
  }
  // wing lean-to tile roofs rising toward the nave
  for (const auto& ab : std::array<std::array<double, 3>, 2>{{{0, BT_N0, 1}, {BT_N1, L, -1}}}) {
    const double a = ab[0], b = ab[1], dir = ab[2];
    const double v1 = -BT_WING_PITCH, y0 = BT_WING_H - 0.02, y1 = BT_WING_H + BT_WING_RISE;
    T.poly({P(a, 0.25, y0), P(b, 0.25, y0), P(b, v1, y1), P(a, v1, y1)}, BT_TILE, {fn[0] * 0.5, fn[1] * 0.5, 1});
    const double e = dir > 0 ? a : b;
    T.poly({P(e, 0.25, y0), P(e, v1, y0), P(e, v1, y1)}, BT_WALL, {-fu[0] * dir, -fu[1] * dir, 0});
  }

  // protestant.ts:2037 plinth and the wing stripes
  band(0, L, 0, BT_PLINTH, 0.06, BT_STONE);
  for (const auto& ab : std::array<std::array<double, 2>, 2>{{{0, BT_N0}, {BT_N1, L}}}) {
    const double a = ab[0], b = ab[1];
    for (double y = BT_PLINTH; y < BT_WING_H - 0.1; y += BT_STRIPE) {
      band(a, b, y, jsMin(y + BT_STRIPE * BT_BRICK_FRAC, BT_WING_H - 0.1), 0.05, BT_BRICK);
    }
    band(a, b, BT_WING_H - 0.18, BT_WING_H + 0.02, 0.2, tone(BT_WALL, 1.1));   // wing cornice
  }

  // protestant.ts:2048 wing doors and windows (u from the viewer's right)
  auto door = [&](double uc, double w) {
    band(uc - w / 2 - 0.12, uc + w / 2 + 0.12, 0, 2.7, 0.08, tone(BT_WALL, 1.1));
    band(uc - w / 2, uc + w / 2, 0, 2.55, 0.14, BT_DOOR);
  };
  auto sq = [&](double uc, double w, double y0, double y1, int n) {
    band(uc - w / 2 - 0.12, uc + w / 2 + 0.12, y0 - 0.12, y1 + 0.12, 0.09, tone(BT_WALL, 1.12));
    band(uc - w / 2, uc + w / 2, y0, y1, 0.14, BT_GLASS);
    for (int k = 1; k < n; k++) {
      const double u = uc - w / 2 + (w * k) / n;
      band(u - 0.03, u + 0.03, y0, y1, 0.16, tone(BT_WALL, 1.1));
    }
    band(uc - w / 2, uc + w / 2, (y0 + y1) / 2 - 0.03, (y0 + y1) / 2 + 0.03, 0.16, tone(BT_WALL, 1.1));
  };
  door(L - 6.0, 1.0);
  sq(L - 3.1, 2.3, 1.5, 3.7, 4);   // left wing
  door(L - 14.2, 1.0);
  sq(L - 16.4, 2.0, 1.5, 3.6, 3);   // right wing (u mirrored by L-s)
  // protestant.ts:2063 nave front: oculus, twin arched windows on two tiers with sill bands, door, small flank windows
  {
    const double cy = 10.4, r = 0.85;
    std::vector<V3> pts;
    for (int i = 0; i < 16; i++) {
      const double a = (double(i) / 16) * protestant_ts::PI * 2;
      pts.push_back(P(mid + r * jsCos(a), 0.1, cy + r * jsSin(a)));
    }
    T.poly(pts, tone(BT_WALL, 1.12), hint);
    std::vector<V3> q;
    for (int i = 0; i < 16; i++) {
      const double a = (double(i) / 16) * protestant_ts::PI * 2;
      q.push_back(P(mid + r * 0.62 * jsCos(a), 0.14, cy + r * 0.62 * jsSin(a)));
    }
    T.poly(q, BT_GLASS, hint);
  }
  for (const auto& tier : std::array<std::array<double, 2>, 2>{{{7.6, 2.3}, {4.9, 2.0}}}) {
    const double y0 = tier[0], h = tier[1];
    arch(mid, y0 - 0.15, nw * 0.5, h + 0.55, tone(BT_WALL, 1.12), 0.08);   // arched surround of the pair
    for (double s : {-1.0, 1.0}) arch(mid + s * 0.62, y0, 0.8, h, BT_GLASS, 0.14);
    band(mid - nw * 0.32, mid + nw * 0.32, y0 - 0.32, y0 - 0.12, 0.2, tone(BT_WALL, 1.15));   // sill band
  }
  {
    const double dw = 1.9;
    arch(mid, 0, dw + 1.0, 4.9, tone(BT_WALL, 1.1), 0.07);   // moulded surround
    arch(mid, 0, dw, 4.1, BT_DOOR, 0.15);
    band(mid - 0.03, mid + 0.03, 0, 2.3, 0.18, tone(BT_DOOR, 0.6));
  }
  for (double s : {-1.0, 1.0}) {
    const double uc = mid + s * 3.1;
    arch(uc, 1.6, 0.95, 1.9, tone(BT_WALL, 1.12), 0.07);
    arch(uc, 1.7, 0.7, 1.7, BT_GLASS, 0.12);
  }
  // protestant.ts:2089 rake and cross on the apex
  {
    const double cu = mid, y = BT_APEX;
    band(cu - 0.09, cu + 0.09, y + 0.1, y + 1.3, 0.1, BT_STONE);
    band(cu - 0.4, cu + 0.4, y + 0.75, y + 0.95, 0.1, BT_STONE);
  }
}

}  // namespace geo
