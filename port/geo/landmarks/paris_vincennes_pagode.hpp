// landmarks/paris/vincennes/pagode.ts — the Pagode de Vincennes (bullet thatch roof, bowed post screen, side arms) and Kagyu-Dzong with its stupa.
// Complete line-by-line port; `// pagode.ts:N` tags. Names live in geo::pagode_vincennes_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {
namespace pagode_vincennes_ts {

using bowl_ts::quadN;
using FL = std::array<double, 2>;
using FLs = std::vector<FL>;

// pagode.ts:22-25
inline const Rgb THATCH = hex("#6f685c"), THATCH_EDGE = hex("#4e4840"), REED = hex("#cdb47c"), TIMBER = hex("#5e4c3c"),
  POST = hex("#7a6a58"), GLASS = hex("#2c323c"), WHITE = hex("#e8e4da"), RED = hex("#a8302a"), GOLD = hex("#d4a640"), BLUE = hex("#2f5a78");
// pagode.ts:28-62
constexpr double HW = 8.2, F_BACK = -14.2, F_BOW = 5.6, BOW_DEPTH = 8.6, BOW_N = 2.6;
constexpr int BOW_SAMPLES = 26;
constexpr double APEX_F = -6, APEX_L = 0, APEX_Y = 22, OVER = 1.7, EAVE_FRONT = 6.4, EAVE_BACK = 9.2;
constexpr double P_FRONT = 1.2, P_SIDE = 2.0, P_BACK = 1.1;
constexpr int ROOF_RINGS = 9;
constexpr double FASCIA = 0.35;
constexpr double ARM_F0 = -7.5, ARM_F1 = 5.6, ARM_L = 13.1, ARM_WALL = 8.3;
constexpr double ARM_APEX_F = -1, ARM_APEX_L = 6.5, ARM_APEX_Y = 17, ARM_OVER = 0.9, ARM_P = 1.5, ARM_INNER = 2;
constexpr double POST_OUT = 1.15, POST_W = 0.16, POST_ARC = 0.86;
constexpr int POSTS = 15;
constexpr double BEAM_H = 0.55, RAIL_Y = 5.2;
constexpr double BAY_HW = 2.8, BAY_Y0 = 0.6, BAY_Y1 = 6.0;
constexpr double WHEEL_Y = 4.0, WHEEL_R = 1.45;
constexpr int WHEEL_SPOKES = 8;
constexpr double GATE_HW = 1.9, GATE_OUT = 2.4, GATE_H = 3.3;
constexpr double LOWER_PANEL[2][2] = {{3.3, 5.0}, {5.3, 7.0}};

// pagode.ts:65
inline V3 P(double F, double L, double y) { return {-L, y, -F}; }

// pagode.ts:68 the bow's front half
inline double bowF(double L, double o) {
  const double a = HW + o, b = BOW_DEPTH + o, u = jsMin(1, std::fabs(L) / a);
  return F_BOW + b * std::pow(1 - std::pow(u, BOW_N), 1 / BOW_N);
}

// pagode.ts:74 the main body's outline, offset outward by `o`
inline FLs mainRing(double o) {
  FLs r = {{F_BACK - o, HW + o}, {F_BOW, HW + o}};
  for (int i = 1; i < BOW_SAMPLES; i++) {
    const double th = M_PI / 2 - (M_PI * i) / BOW_SAMPLES;
    const double c = jsCos(th), s = jsSin(th);
    const double a = HW + o, b = BOW_DEPTH + o;
    const double e = 2 / BOW_N;
    r.push_back({F_BOW + b * jsSign(c) * std::pow(std::fabs(c), e), a * jsSign(s) * std::pow(std::fabs(s), e)});
  }
  r.push_back({F_BOW, -HW - o});
  r.push_back({F_BACK - o, -HW - o});
  return r;
}

// pagode.ts:88
inline double smooth(double t) { const double u = jsMax(0, jsMin(1, t)); return u * u * (3 - 2 * u); }
inline double eaveAt(double F) { return EAVE_BACK + (EAVE_FRONT - EAVE_BACK) * smooth((F - F_BACK) / (F_BOW + 4 - F_BACK)); }

// pagode.ts:96 a tent roof from an apex down to an eave ring
inline void tentRoof(MeshBuilder& out, double y0, const FLs& ring, const FLs& wall, const std::function<double(int)>& eave, const V3& apex,
                     const std::function<double(double, double)>& pOf, const std::function<double(int)>& wallTop, double tag) {
  const int n = (int)ring.size();
  std::vector<std::vector<V3>> pts;
  for (int i = 0; i < n; i++) {
    const double F = ring[i][0], L = ring[i][1];
    const double dF = apex[0] - F, dL = apex[1] - L, d = jsOr1(jsHypot({dF, dL})), p = pOf(-dF / d, -dL / d), yE = eave(i);
    std::vector<V3> col;
    for (int k = 0; k <= ROOF_RINGS; k++) {
      const double t = (double)k / ROOF_RINGS, s = 1 - std::pow(1 - t, p);
      col.push_back(P(F + dF * t, L + dL * t, y0 + yE + (apex[2] - yE) * s));
    }
    pts.push_back(col);
  }
  for (int i = 0; i < n; i++) {
    const int j = (i + 1) % n;
    const std::vector<V3>& a = pts[i]; const std::vector<V3>& b = pts[j];
    const double F0 = ring[i][0], L0 = ring[i][1], F1 = ring[j][0], L1 = ring[j][1];
    const double mF = (F0 + F1) / 2 - apex[0], mL = (L0 + L1) / 2 - apex[1];
    const V3 want = P(mF, mL, jsHypot({mF, mL}));
    for (int k = 0; k < ROOF_RINGS; k++) quadN(out, {{a[k], b[k], b[k + 1], a[k + 1]}}, want, THATCH, tag);
    const double ya = y0 + eave(i), yb = y0 + eave(j);
    quadN(out, {{P(F0, L0, ya - FASCIA), P(F1, L1, yb - FASCIA), P(F1, L1, yb), P(F0, L0, ya)}}, P(mF, mL, 0), THATCH_EDGE);
    const double wF0 = wall[i][0], wL0 = wall[i][1], wF1 = wall[j][0], wL1 = wall[j][1];
    quadN(out, {{P(F0, L0, ya - FASCIA), P(F1, L1, yb - FASCIA), P(wF1, wL1, y0 + wallTop(j)), P(wF0, wL0, y0 + wallTop(i))}}, {0, -1, 0}, THATCH_EDGE);
  }
}

// pagode.ts:127 walls straight up from the ground along a polyline (F, L), outward from `inside`
inline void walls(MeshBuilder& out, double y0, const FLs& line, const std::function<double(int)>& top, const Rgb& c, double tag, const FL& inside, bool closed = true) {
  const int n = (int)line.size();
  for (int i = 0; i < (closed ? n : n - 1); i++) {
    const int j = (i + 1) % n;
    const double F0 = line[i][0], L0 = line[i][1], F1 = line[j][0], L1 = line[j][1];
    const double mF = (F0 + F1) / 2 - inside[0], mL = (L0 + L1) / 2 - inside[1];
    quadN(out, {{P(F0, L0, y0), P(F1, L1, y0), P(F1, L1, y0 + top(j)), P(F0, L0, y0 + top(i))}}, P(mF, mL, 0), c, tag);
  }
}

// pagode.ts:138 a strip laid on the bow's wall face
inline void onBow(MeshBuilder& out, double L0, double L1, double y0, double y1, double o, const Rgb& c, double tag = 0) {
  const int steps = (int)jsMax(1, std::ceil(std::fabs(L1 - L0) / 0.8));
  for (int i = 0; i < steps; i++) {
    const double la = L0 + ((L1 - L0) * i) / steps, lb = L0 + ((L1 - L0) * (i + 1)) / steps;
    const double fa = bowF(la, o), fb = bowF(lb, o);
    quadN(out, {{P(fa, la, y0), P(fb, lb, y0), P(fb, lb, y1), P(fa, la, y1)}}, P(1, (la + lb) / 2 / HW, 0), c, tag);
  }
}

// pagode.ts:148 a flat bar in the front's plane
inline void bar(MeshBuilder& out, double F, double L0, double y0, double L1, double y1, double w, const Rgb& c) {
  const double dl = L1 - L0, dy = y1 - y0, len = jsOr1(jsHypot({dl, dy})), nl = (-dy / len) * w / 2, ny = (dl / len) * w / 2;
  quadN(out, {{P(F, L0 + nl, y0 + ny), P(F, L1 + nl, y1 + ny), P(F, L1 - nl, y1 - ny), P(F, L0 - nl, y0 - ny)}}, P(1, 0, 0), c);
}

// pagode.ts:154
inline void pagodeVincennes(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const double REEDS = surfaceTag("planks"), SHINGLE = surfaceTag("tile");

  // pagode.ts:158 side arms
  for (const double sd : {1.0, -1.0}) {
    const FLs wl = {{ARM_F0, sd * HW}, {ARM_F0, sd * ARM_L}, {ARM_F1, sd * ARM_L}, {ARM_F1, sd * HW}};
    walls(out, y, wl, [](int) { return ARM_WALL + 0.3; }, REED, REEDS, {(ARM_F0 + ARM_F1) / 2, sd * HW}, false);
    block(out, jsMin(-sd * HW, -sd * ARM_L) - 0.05, jsMax(-sd * HW, -sd * ARM_L) + 0.05, -ARM_F1 - 0.05, -ARM_F0 + 0.05, y + ARM_WALL - 0.5, y + ARM_WALL, TIMBER);
    const double o = ARM_OVER;
    const FLs ring = sd > 0
      ? FLs{{ARM_F0 - o, sd * ARM_INNER}, {ARM_F0 - o, sd * (ARM_L + o)}, {ARM_F1 + o, sd * (ARM_L + o)}, {ARM_F1 + o, sd * ARM_INNER}}
      : FLs{{ARM_F1 + o, sd * ARM_INNER}, {ARM_F1 + o, sd * (ARM_L + o)}, {ARM_F0 - o, sd * (ARM_L + o)}, {ARM_F0 - o, sd * ARM_INNER}};
    FLs wring;
    for (const FL& fl : ring) wring.push_back({jsMax(ARM_F0, jsMin(ARM_F1, fl[0])), std::fabs(fl[1]) > ARM_L ? sd * ARM_L : fl[1]});
    tentRoof(out, y, ring, wring, [](int) { return ARM_WALL; }, {ARM_APEX_F, sd * ARM_APEX_L, ARM_APEX_Y}, [](double, double) { return ARM_P; }, [](int) { return ARM_WALL + 0.3; }, SHINGLE);
  }

  // pagode.ts:172 the main hall
  const FLs wall = mainRing(0), eaveR = mainRing(OVER);
  auto top = [&](int i) -> double { return eaveAt(wall[i][0]) + 0.3; };
  walls(out, y, wall, top, REED, REEDS, {0, 0});
  tentRoof(out, y, eaveR, wall, [&](int i) { return eaveAt(eaveR[i][0]); }, {APEX_F, APEX_L, APEX_Y},
           [](double dF, double) { return dF > 0 ? P_SIDE + (P_FRONT - P_SIDE) * dF * dF : P_SIDE + (P_BACK - P_SIDE) * dF * dF; }, top, SHINGLE);
  prism(out, -APEX_L, -APEX_F, y + APEX_Y - 0.3, y + APEX_Y + 0.5, 0.45, 8, THATCH_EDGE, 0, 0.12);

  // pagode.ts:181 the bowed front
  const double yW = EAVE_FRONT + 0.3;
  onBow(out, -HW + 0.2, HW - 0.2, yW - 0.7, yW, 0.06, TIMBER);
  onBow(out, -HW + 0.2, HW - 0.2, 0, 0.45, 0.06, TIMBER);
  onBow(out, -BAY_HW, BAY_HW, BAY_Y0, BAY_Y1, 0.08, GLASS, surfaceTag("glass"));
  const double fFront = bowF(0, 0.12);
  for (int m = -3; m <= 3; m++) bar(out, fFront, m * BAY_HW / 3.5, BAY_Y0, m * BAY_HW / 3.5, BAY_Y1, 0.12, TIMBER);
  bar(out, fFront, -BAY_HW, BAY_Y1 - 0.1, BAY_HW, BAY_Y1 - 0.1, 0.25, TIMBER);
  const double fw = fFront + 0.06;
  for (int i = 0; i < 20; i++) {
    const double a0 = ((double)i / 20) * M_PI * 2, a1 = ((double)(i + 1) / 20) * M_PI * 2;
    bar(out, fw, jsCos(a0) * WHEEL_R, WHEEL_Y + jsSin(a0) * WHEEL_R, jsCos(a1) * WHEEL_R, WHEEL_Y + jsSin(a1) * WHEEL_R, 0.22, GOLD);
  }
  for (int i = 0; i < WHEEL_SPOKES; i++) {
    const double a = ((double)i / WHEEL_SPOKES) * M_PI * 2, c = jsCos(a), s = jsSin(a);
    bar(out, fw, c * 0.3, WHEEL_Y + s * 0.3, c * WHEEL_R, WHEEL_Y + s * WHEEL_R, 0.1, GOLD);
    bar(out, fw, c * (WHEEL_R + 0.05), WHEEL_Y + s * (WHEEL_R + 0.05), c * (WHEEL_R + 0.3), WHEEL_Y + s * (WHEEL_R + 0.3), 0.18, GOLD);
  }
  bar(out, fw + 0.01, -0.35, WHEEL_Y, 0.35, WHEEL_Y, 0.7, RED);
  for (const double sd : {1.0, -1.0}) for (const auto& ab : LOWER_PANEL) {
    const double a = ab[0], b = ab[1];
    onBow(out, sd * a - 0.12, sd * b + 0.12, 0.45, 2.75, 0.07, RED);
    onBow(out, sd * a, sd * b, 0.6, 2.6, 0.1, WHITE, surfaceTag("stucco"));
  }
  FLs postPts;
  for (int i = 0; i < POSTS; i++) {
    const double th = M_PI / 2 * POST_ARC * (1 - (2.0 * i) / (POSTS - 1));
    const double c = jsCos(th), s = jsSin(th), e = 2 / BOW_N, a = HW + POST_OUT, b = BOW_DEPTH + POST_OUT;
    postPts.push_back({F_BOW + b * std::pow(std::fabs(c), e), a * jsSign(s) * std::pow(std::fabs(s), e)});
  }
  for (const FL& fl : postPts) box(out, -fl[1], y + yW / 2, -fl[0], POST_W, yW / 2, POST_W, POST, 0);
  for (size_t i = 0; i + 1 < postPts.size(); i++) {
    const double F0 = postPts[i][0], L0 = postPts[i][1], F1 = postPts[i + 1][0], L1 = postPts[i + 1][1];
    const V3 want = P((F0 + F1) / 2 - F_BOW, (L0 + L1) / 2, 0);
    for (const auto& yy : {FL{yW - BEAM_H, yW}, FL{RAIL_Y - 0.12, RAIL_Y + 0.12}}) {
      const double ya = yy[0], yb = yy[1];
      quadN(out, {{P(F0, L0, y + ya), P(F1, L1, y + ya), P(F1, L1, y + yb), P(F0, L0, y + yb)}}, want, TIMBER);
      quadN(out, {{P(F0, L0, y + ya), P(F1, L1, y + ya), P(F1, L1, y + yb), P(F0, L0, y + yb)}}, {-want[0], 0, -want[2]}, TIMBER);
    }
  }
  // pagode.ts:222 the red gate
  const double fg = bowF(0, 0) + GATE_OUT;
  for (const double sd : {1.0, -1.0}) box(out, -sd * GATE_HW, y + GATE_H / 2, -fg, 0.17, GATE_H / 2, 0.17, RED, 0);
  block(out, -GATE_HW - 0.7, GATE_HW + 0.7, -fg - 0.22, -fg + 0.22, y + GATE_H - 0.1, y + GATE_H + 0.3, RED);
  block(out, -GATE_HW - 0.3, GATE_HW + 0.3, -fg - 0.15, -fg + 0.15, y + GATE_H - 0.75, y + GATE_H - 0.5, RED);
  for (const double sd : {1.0, -1.0}) block(out, sd * (GATE_HW + 0.45) - 0.25, sd * (GATE_HW + 0.45) + 0.25, -fg - 0.22, -fg + 0.22, y + GATE_H + 0.3, y + GATE_H + 0.55, RED);
  block(out, -GATE_HW, GATE_HW, -bowF(0, 0) - 0.02, -bowF(0, 0) + 0.3, y, y + 2.9, RED);
}

// pagode.ts:236 A white rendered block tagged stucco
inline void wblock(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, WHITE, surfaceTag("stucco"));
}

// pagode.ts:241-242
constexpr double K_HX = 7.5, K_HZ = 5, K_H1 = 4, K_H2 = 8, K_TOP = 10.5, K_EAVE = 0.9;
constexpr double STUPA_X = -K_HX - 5, STUPA_H = 7;

// pagode.ts:244
inline void kagyuDzong(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const double STUCCO = surfaceTag("stucco");
  wblock(out, -K_HX, K_HX, -K_HZ, K_HZ, y, y + K_H2);
  for (const auto& yd : {FL{K_H1, 0.6}, FL{K_H2, K_EAVE}}) {
    const double yy = yd[0], d = yd[1];
    block(out, -K_HX - d, K_HX + d, -K_HZ - d, K_HZ + d, y + yy - 0.5, y + yy, RED);
    block(out, -K_HX - d, K_HX + d, -K_HZ - d, K_HZ + d, y + yy, y + yy + 0.3, BLUE);
  }
  block(out, -K_HX + 2.5, K_HX - 2.5, -K_HZ + 1, K_HZ - 1, y + K_H2 + 0.3, y + K_TOP - 0.6, RED);
  block(out, -K_HX + 2, K_HX - 2, -K_HZ + 0.5, K_HZ - 0.5, y + K_TOP - 0.6, y + K_TOP, GOLD);
  block(out, -3.5, 3.5, -K_HZ - 0.05, -K_HZ, y + K_H1 + 0.8, y + K_H2 - 1, GLASS);
  block(out, -1.2, 1.2, -K_HZ - 0.05, -K_HZ, y, y + 2.8, RED);
  for (const double x : {-4.5, -2.0, 2.0, 4.5}) prism(out, x, -K_HZ - 1.5, y + 0.6, y + K_H1 - 0.5, 0.3, 8, RED);
  block(out, -5.2, 5.2, -K_HZ - 2.2, -K_HZ, y + K_H1 - 0.5, y + K_H1, RED);
  wblock(out, -5.5, 5.5, -K_HZ - 3, -K_HZ, y, y + 0.6);
  prism(out, 0, 0, y + K_TOP, y + K_TOP + 1.2, 0.6, 12, GOLD);
  wblock(out, STUPA_X - 2, STUPA_X + 2, -2, 2, y, y + 1.2);
  wblock(out, STUPA_X - 1.5, STUPA_X + 1.5, -1.5, 1.5, y + 1.2, y + 2.2);
  prism(out, STUPA_X, 0, y + 2.2, y + 3.8, 1.4, 12, WHITE, STUCCO, 1.2);
  prism(out, STUPA_X, 0, y + 3.8, y + STUPA_H - 1, 0.5, 8, WHITE, STUCCO, 0.2);
  prism(out, STUPA_X, 0, y + STUPA_H - 1, y + STUPA_H, 0.25, 8, GOLD, FIXED, 0.05);
}

}  // namespace pagode_vincennes_ts

inline void pagodeVincennes(MeshBuilder& out, const Fit& fit) { pagode_vincennes_ts::pagodeVincennes(out, fit); }
inline void kagyuDzong(MeshBuilder& out, const Fit& fit) { pagode_vincennes_ts::kagyuDzong(out, fit); }

}  // namespace geo
