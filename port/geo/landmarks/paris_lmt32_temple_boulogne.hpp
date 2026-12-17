// landmarks/paris/protestant.ts — templeBoulogne (Temple protestant de Boulogne-Billancourt), agent lmT32. Line by line; `// protestant.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_museums_enframe.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt32 {
namespace temple_boulogne_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:2217-2243 the ring and the constants
inline const std::vector<EN> BO_RING = {EN{-10.7, -12.3}, EN{8.0, -9.0}, EN{7.5, -6.1}, EN{3.9, -7.0}, EN{3.2, -4.2}, EN{2.0, -0.3}, EN{2.2, 0.8}, EN{1.2, 2.8}, EN{2.8, 2.9}, EN{11.7, 5.3}, EN{10.5, 10.2}, EN{0.8, 7.6}, EN{-0.2, 8.3}, EN{-4.3, 7.1}, EN{-8.0, 6.0}, EN{-7.8, 5.2}, EN{-12.6, 3.6}, EN{-13.4, 2.2}, EN{-12.7, -1.8}};
inline const std::vector<EN> BO_PAV = {EN{2.2, 0.8}, EN{1.2, 2.8}, EN{0.8, 7.6}, EN{-0.2, 8.3}, EN{-4.3, 7.1}, EN{-8.0, 6.0}, EN{-7.8, 5.2}, EN{-12.6, 3.6}, EN{-13.4, 2.2}, EN{-12.7, -1.8}};
constexpr EN BO_FA = {10.5, 10.2}, BO_FB = {0.8, 7.6};   // protestant.ts:2219 the gable front, east corner to west corner
inline const Rgb BO_STONE = {0.84, 0.77, 0.58};
inline const Rgb BO_BRICK = {0.60, 0.29, 0.20};
inline const Rgb BO_OCHRE = {0.82, 0.74, 0.52};
inline const Rgb BO_ROUGH = {0.38, 0.33, 0.28};
inline const Rgb BO_SLATE = {0.28, 0.30, 0.35};
inline const Rgb BO_GLASS = {0.13, 0.17, 0.26};
inline const Rgb BO_WOOD = {0.34, 0.20, 0.10};
constexpr double BO_EAVE = 10.0;          // protestant.ts:2227 nave eaves = gable shoulders
constexpr double BO_RIDGE = 13.2;
constexpr double BO_NAVE_D = 12.0;        // nave length behind the front
constexpr double BO_BASE_H = 4.6;         // low block under the rest of the ring
constexpr double BO_PLINTH = 0.6;
constexpr double BO_PIL_W = 0.8;          // brick pilaster strips
constexpr double BO_PIL_OUT = 0.07;
constexpr double BO_PIL_STEP = 0.9;
constexpr double BO_DOOR_U = 5.1, BO_DOOR_W = 2.1, BO_DOOR_H = 3.9, BO_ARCH_W = 2.9, BO_ARCH_TOP = 5.1;   // protestant.ts:2235
constexpr double BO_HOOD_W = 4.2, BO_HOOD_Y = 5.2, BO_HOOD_PEAK = 6.9;
constexpr double BO_WIN_DX = 1.3, BO_WIN_W = 0.9, BO_WIN_Y0 = 7.3, BO_WIN_Y1 = 9.5, BO_WIN_SIDE_DROP = 0.6;
constexpr double BO_BARCH_W = 4.8, BO_BARCH_SPRING = 8.8;     // polychrome arch over the windows
constexpr double BO_LOW_WIN_DX = 3.8, BO_LOW_WIN_W = 1.0, BO_LOW_WIN_Y0 = 1.6, BO_LOW_WIN_Y1 = 3.6;
constexpr double BO_SLIT_Y0 = 11.3, BO_SLIT_Y1 = 12.3;
constexpr double BO_BELL_Y0 = 12.5, BO_BELL_W = 1.7, BO_BELL_H = 2.1, BO_BELL_ROOF = 0.9, BO_BELL_CROSS = 0.9;
constexpr double BO_MANSARD_Y1 = 6.9, BO_MANSARD_IN = 1.4;
constexpr double BO_DORMER_U = 0.52;   // protestant.ts:2243 dormer position along the pavilion front
constexpr double BO_PI = 3.141592653589793;

// protestant.ts:2245 templeBoulogne
inline void templeBoulogne(MeshBuilder& out, const Fit& fit) {
  const enframe::Frame F = enframe::registerRing(BO_RING, fit);   // protestant.ts:2246
  enframe::Tools T = enframe::tools(out, F);
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    T.prism(ring, lo, hi, side, top, mottle, spread);
  };   // protestant.ts:2247 const { prism: pr, poly } = T
  auto poly = [&](const std::vector<V3>& pts, const Rgb& col, const V3& hint) { T.poly(pts, col, hint); };
  const double L = jsHypot({BO_FB[0] - BO_FA[0], BO_FB[1] - BO_FA[1]});   // protestant.ts:2248
  const EN fu = {(BO_FB[0] - BO_FA[0]) / L, (BO_FB[1] - BO_FA[1]) / L}, fn = {fu[1], -fu[0]};   // protestant.ts:2249
  auto EN_ = [&](double u, double v) -> EN { return {BO_FA[0] + fu[0] * u + fn[0] * v, BO_FA[1] + fu[1] * u + fn[1] * v}; };   // protestant.ts:2250 (TS EN)
  auto P = [&](double u, double v, double y) -> V3 { const EN p = EN_(u, v); return {p[0], p[1], y}; };   // protestant.ts:2251
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };
  const V3 hint = {fn[0], fn[1], 0};   // protestant.ts:2253
  const double W = L, mid = W / 2;
  auto band = [&](double u0, double u1, double y0, double y1, double v, const Rgb& col) {   // protestant.ts:2254
    poly({P(u0, v, y0), P(u1, v, y0), P(u1, v, y1), P(u0, v, y1)}, col, hint);
  };
  auto arch = [&](double c, double w, double y0, double spring, double v, const Rgb& col) {   // protestant.ts:2256
    const double r = w / 2;
    std::vector<V3> pts = {P(c - r, v, y0), P(c + r, v, y0), P(c + r, v, spring)};
    for (int i = 1; i < 10; i++) { const double a = ((double)i / 10) * BO_PI; pts.push_back(P(c + jsCos(a) * r, v, spring + jsSin(a) * r)); }
    pts.push_back(P(c - r, v, spring));
    poly(pts, col, hint);
  };
  auto win = [&](double c, double w, double y0, double y1, double v) {   // protestant.ts:2263
    const double sp = y1 - w / 2;
    arch(c, w + 0.34, y0 - 0.12, sp, v, tone(BO_STONE, 1.12));
    arch(c, w, y0, sp, v + 0.03, BO_GLASS);
    band(c - 0.025, c + 0.025, y0, sp + w / 2, v + 0.06, tone(BO_STONE, 1.1));
    band(c - w / 2, c + w / 2, y0 + (sp - y0) * 0.5, y0 + (sp - y0) * 0.5 + 0.04, v + 0.06, tone(BO_STONE, 1.1));
    band(c - w / 2 - 0.25, c + w / 2 + 0.25, y0 - 0.2, y0 - 0.06, v + 0.05, tone(BO_STONE, 1.05));
  };
  auto brickRing = [&](double c, double w, double spring, double v, double th) {   // protestant.ts:2271
    arch(c, w + 2 * th, spring, spring, v, BO_BRICK); arch(c, w, spring, spring, v + 0.02, tone(BO_STONE, 1.04));
  };

  // ---- the rest of the ring: ochre stucco low block, slate flat roof   protestant.ts:2275
  pr(BO_RING, 0, BO_BASE_H, BO_OCHRE, BO_SLATE, 0.9, 0.06);
  // ---- the pavilion: slate mansard with a dormer on the street front
  pr(BO_PAV, BO_BASE_H - 0.1, BO_BASE_H + 0.02, tone(BO_OCHRE, 1.1), BO_SLATE);
  {
    EN c = {0, 0};   // protestant.ts:2279
    const double nPav = (double)BO_PAV.size();
    for (const EN& p : BO_PAV) { c[0] += p[0] / nPav; c[1] += p[1] / nPav; }
    std::vector<EN> inner;
    for (const EN& q : BO_PAV) {
      const double e = q[0], n = q[1];
      const double dx = c[0] - e, dy = c[1] - n, d = jsHypot({dx, dy});
      inner.push_back({e + (dx / d) * BO_MANSARD_IN, n + (dy / d) * BO_MANSARD_IN});
    }
    for (size_t i = 0; i < BO_PAV.size(); i++) {   // protestant.ts:2281
      const size_t j = (i + 1) % BO_PAV.size();
      const EN a = BO_PAV[i], b = BO_PAV[j];
      poly({{a[0], a[1], BO_BASE_H}, {b[0], b[1], BO_BASE_H}, {inner[j][0], inner[j][1], BO_MANSARD_Y1}, {inner[i][0], inner[i][1], BO_MANSARD_Y1}}, tone(BO_SLATE, i % 2 ? 0.9 : 1.0), {(a[0] + b[0]) / 2 - c[0], (a[1] + b[1]) / 2 - c[1], 0.8});
    }
    T.cap(inner, BO_MANSARD_Y1, tone(BO_SLATE, 0.85));   // protestant.ts:2285
    // dormer on the long street edge C->D   protestant.ts:2287
    const EN C = BO_PAV[4], D = BO_PAV[5];
    const double dx = D[0] - C[0], dz = D[1] - C[1], dl = jsHypot({dx, dz});
    const EN du = {dx / dl, dz / dl}, dn = {du[1], -du[0]};
    const EN m = {C[0] + du[0] * dl * BO_DORMER_U, C[1] + du[1] * dl * BO_DORMER_U};
    auto dp = [&](double s, double t, double y) -> V3 { return {m[0] + du[0] * s + dn[0] * (t - 0.6), m[1] + du[1] * s + dn[1] * (t - 0.6), y}; };
    pr({EN{dp(-0.7, 0, 0)[0], dp(-0.7, 0, 0)[1]}, EN{dp(0.7, 0, 0)[0], dp(0.7, 0, 0)[1]}, EN{dp(0.7, 1.4, 0)[0], dp(0.7, 1.4, 0)[1]}, EN{dp(-0.7, 1.4, 0)[0], dp(-0.7, 1.4, 0)[1]}}, BO_BASE_H + 0.9, BO_BASE_H + 2.4, tone(BO_STONE, 1.0), BO_SLATE);   // protestant.ts:2291
    const V3 dh = {dn[0], dn[1], 0};
    poly({dp(-0.78, 0.05, BO_BASE_H + 2.3), dp(0.78, 0.05, BO_BASE_H + 2.3), dp(0, 0.05, BO_BASE_H + 3.2)}, tone(BO_STONE, 1.0), dh);
    poly({dp(-0.8, 0.0, BO_BASE_H + 2.3), dp(0, 0.0, BO_BASE_H + 3.25), dp(0, 1.4, BO_BASE_H + 3.25), dp(-0.8, 1.4, BO_BASE_H + 2.3)}, BO_SLATE, {-du[0], -du[1], 1});
    poly({dp(0.8, 1.4, BO_BASE_H + 2.3), dp(0, 1.4, BO_BASE_H + 3.25), dp(0, 0.0, BO_BASE_H + 3.25), dp(0.8, 0.0, BO_BASE_H + 2.3)}, tone(BO_SLATE, 0.92), {du[0], du[1], 1});
    poly({dp(-0.4, 0.07, BO_BASE_H + 1.0), dp(0.4, 0.07, BO_BASE_H + 1.0), dp(0.4, 0.07, BO_BASE_H + 2.1), dp(-0.4, 0.07, BO_BASE_H + 2.1)}, BO_GLASS, dh);
    // big ground-floor window and quoin strips on the pavilion front   protestant.ts:2298
    auto wp = [&](double s, double y) -> V3 { return {m[0] + du[0] * s + dn[0] * 0.05, m[1] + du[1] * s + dn[1] * 0.05, y}; };
    poly({wp(-0.8, 0.9), wp(0.8, 0.9), wp(0.8, 3.4), wp(-0.8, 3.4)}, tone(BO_STONE, 1.2), dh);
    poly({wp(-0.65, 1.05), wp(0.65, 1.05), wp(0.65, 3.3), wp(-0.65, 3.3)}, BO_GLASS, dh);
    for (const EN& q : {C, D}) for (double y = 0.4; y < BO_BASE_H - 0.3; y += 0.7) {   // protestant.ts:2302
      const double e = q[0], n = q[1];
      poly({{e + dn[0] * 0.05 - du[0] * 0.35, n + dn[1] * 0.05 - du[1] * 0.35, y}, {e + dn[0] * 0.05 + du[0] * 0.35, n + dn[1] * 0.05 + du[1] * 0.35, y}, {e + dn[0] * 0.05 + du[0] * 0.35, n + dn[1] * 0.05 + du[1] * 0.35, y + 0.32}, {e + dn[0] * 0.05 - du[0] * 0.35, n + dn[1] * 0.05 - du[1] * 0.35, y + 0.32}}, BO_BRICK, dh);
    }
  }

  // ---- nave: stone walls, slate gable roof, ridge running away from the street   protestant.ts:2307
  pr(rect(0.05, W - 0.05, -BO_NAVE_D, -0.02), 0, BO_EAVE, BO_STONE, std::nullopt, 1.0, 0.05);
  {
    const double y0 = BO_EAVE - 0.05, y1 = BO_RIDGE, u0 = -0.25, u1 = W + 0.25, vA = 0.25, vB = -BO_NAVE_D;   // protestant.ts:2309
    poly({P(u0, vA, y0), P(mid, vA, y1), P(mid, vB, y1), P(u0, vB, y0)}, BO_SLATE, {-fu[0], -fu[1], 1});
    poly({P(u1, vB, y0), P(mid, vB, y1), P(mid, vA, y1), P(u1, vA, y0)}, tone(BO_SLATE, 0.92), {fu[0], fu[1], 1});
    poly({P(0.05, 0.0, y0), P(W - 0.05, 0.0, y0), P(mid, 0.0, y1 - 0.05)}, BO_STONE, hint);
    poly({P(W - 0.05, vB + 0.02, y0), P(0.05, vB + 0.02, y0), P(mid, vB + 0.02, y1 - 0.05)}, tone(BO_STONE, 0.9), {-hint[0], -hint[1], 0});
    for (int s : {0, 1}) {   // protestant.ts:2314 brick raking bands
      const double ua = s ? W - 0.05 : 0.05, ub = mid;
      poly({P(ua, 0.05, y0 - 0.1), P(ub, 0.05, y1 - 0.12), P(ub, 0.05, y1 - 0.55), P(ua, 0.05, y0 - 0.55)}, BO_BRICK, hint);
      poly({P(ua, 0.12, y0 + 0.02), P(ub, 0.12, y1), P(ub, 0.12, y1 + 0.12), P(ua, 0.12, y0 + 0.14)}, tone(BO_STONE, 1.18), hint);
    }
  }
  band(0, W, 0, BO_PLINTH, 0.04, BO_ROUGH);   // protestant.ts:2320
  // brick pilaster strips at the corners and round the door   protestant.ts:2322
  {
    const double pils[4][2] = {{0.0, BO_PIL_W}, {W - BO_PIL_W, W}, {BO_DOOR_U - BO_DOOR_W / 2 - 0.55, BO_DOOR_U - BO_DOOR_W / 2 - 0.12}, {BO_DOOR_U + BO_DOOR_W / 2 + 0.12, BO_DOOR_U + BO_DOOR_W / 2 + 0.55}};
    for (const auto& pu : pils) {
      const double u0 = pu[0], u1 = pu[1];
      const double top = u0 < 1 || u1 > W - 1 ? BO_EAVE - 0.4 : BO_DOOR_H + 0.4;
      int k = 0;
      for (double y = BO_PLINTH; y < top; y += BO_PIL_STEP, k++) {
        const double grow = k % 2 ? 0.0 : 0.25;
        band(u0 - (u0 < 1 ? 0 : 0.0), u1 + (u1 > W - 1 ? 0 : grow), y, y + 0.36, 0.04 + BO_PIL_OUT, BO_BRICK);
      }
    }
  }
  // door: oak leaves in a brick arch under a gabled stone hood   protestant.ts:2330
  const double dsp = BO_DOOR_H;
  arch(BO_DOOR_U, BO_ARCH_W, BO_DOOR_H - 0.2, BO_ARCH_TOP - BO_ARCH_W / 2, 0.06, BO_BRICK);
  arch(BO_DOOR_U, BO_ARCH_W - 0.7, BO_DOOR_H - 0.2, BO_ARCH_TOP - BO_ARCH_W / 2, 0.08, tone(BO_STONE, 1.14));
  band(BO_DOOR_U - BO_DOOR_W / 2, BO_DOOR_U + BO_DOOR_W / 2, 0.15, dsp, 0.1, BO_WOOD);
  band(BO_DOOR_U - 0.03, BO_DOOR_U + 0.03, 0.15, dsp, 0.12, tone(BO_WOOD, 0.6));
  for (double s : {-1.0, 1.0}) band(BO_DOOR_U + s * BO_DOOR_W * 0.25 - 0.3, BO_DOOR_U + s * BO_DOOR_W * 0.25 + 0.3, 0.5, dsp - 0.5, 0.12, tone(BO_WOOD, 1.18));
  {
    const double hw = BO_HOOD_W / 2, c = BO_DOOR_U;   // protestant.ts:2337
    poly({P(c - hw, 0.1, BO_HOOD_Y), P(c + hw, 0.1, BO_HOOD_Y), P(c, 0.1, BO_HOOD_PEAK)}, tone(BO_STONE, 1.05), hint);
    for (double s : {-1.0, 1.0}) poly({P(c + s * (hw + 0.1), 0.1, BO_HOOD_Y - 0.12), P(c, 0.1, BO_HOOD_PEAK), P(c, 0.1, BO_HOOD_PEAK + 0.26), P(c + s * (hw + 0.1), 0.1, BO_HOOD_Y + 0.16)}, tone(BO_STONE, 1.22), hint);
    for (double s : {-1.0, 1.0}) { band(c + s * (hw - 0.2) - 0.18, c + s * (hw - 0.2) + 0.18, BO_HOOD_Y - 0.7, BO_HOOD_Y - 0.1, 0.12, tone(BO_STONE, 1.0)); }
    band(c - 0.07, c + 0.07, BO_HOOD_PEAK + 0.2, BO_HOOD_PEAK + 0.9, 0.12, tone(BO_STONE, 1.15)); band(c - 0.26, c + 0.26, BO_HOOD_PEAK + 0.5, BO_HOOD_PEAK + 0.68, 0.12, tone(BO_STONE, 1.15));
  }
  band(BO_DOOR_U - 0.8, BO_DOOR_U + 0.8, 0, 0.45, 0.5, tone(BO_STONE, 0.9));   // protestant.ts:2343 steps
  // three stepped arched windows under a polychrome brick arch   protestant.ts:2344
  brickRing(BO_DOOR_U, BO_BARCH_W - 0.9, BO_BARCH_SPRING, 0.07, 0.45);
  win(BO_DOOR_U, BO_WIN_W, BO_WIN_Y0, BO_WIN_Y1, 0.12);
  for (double s : {-1.0, 1.0}) win(BO_DOOR_U + s * BO_WIN_DX, BO_WIN_W, BO_WIN_Y0 - BO_WIN_SIDE_DROP, BO_WIN_Y1 - BO_WIN_SIDE_DROP, 0.12);
  arch(BO_DOOR_U, 0.55, BO_SLIT_Y0, BO_SLIT_Y1 - 0.28, 0.1, BO_BRICK); arch(BO_DOOR_U, 0.32, BO_SLIT_Y0, BO_SLIT_Y1 - 0.28, 0.12, BO_GLASS);
  // two small low windows with segmental brick heads   protestant.ts:2349
  for (double s : {-1.0, 1.0}) {
    const double c = BO_DOOR_U + s * BO_LOW_WIN_DX;
    band(c - BO_LOW_WIN_W / 2 - 0.12, c + BO_LOW_WIN_W / 2 + 0.12, BO_LOW_WIN_Y0 - 0.12, BO_LOW_WIN_Y1 + 0.05, 0.08, tone(BO_STONE, 1.15));
    band(c - BO_LOW_WIN_W / 2, c + BO_LOW_WIN_W / 2, BO_LOW_WIN_Y0, BO_LOW_WIN_Y1, 0.11, BO_GLASS);
    band(c - BO_LOW_WIN_W / 2 - 0.2, c + BO_LOW_WIN_W / 2 + 0.2, BO_LOW_WIN_Y1 + 0.05, BO_LOW_WIN_Y1 + 0.45, 0.08, BO_BRICK);
  }
  // flank windows along the nave sides   protestant.ts:2356
  for (double v = 3.0; v < BO_NAVE_D - 1; v += 3.2) for (double u : {0.0, W}) {
    const V3 a = P(u, -v, 3.0), b = P(u, -v - 1.0, 3.0);
    const double s = u ? 1 : -1;
    const V3 o = {fu[0] * s, fu[1] * s, 0};
    auto n = [&](const V3& p, double y) -> V3 { return {p[0] + o[0] * 0.05, p[1] + o[1] * 0.05, y}; };
    poly({n(a, 2.2), n(b, 2.2), n(b, 5.2), n(a, 5.2)}, BO_GLASS, o);
  }
  // bellcote on the ridge: stone box with an arched louvre, little pyramid roof, cross   protestant.ts:2362
  {
    const double c = mid, v0 = -0.45, v1 = 0.55;
    pr(rect(c - BO_BELL_W / 2, c + BO_BELL_W / 2, v0, v1), BO_BELL_Y0 - 0.4, BO_BELL_Y0 + BO_BELL_H, tone(BO_STONE, 1.05), std::nullopt);
    pr(rect(c - BO_BELL_W / 2 - 0.12, c + BO_BELL_W / 2 + 0.12, v0 - 0.1, v1 + 0.1), BO_BELL_Y0 + BO_BELL_H, BO_BELL_Y0 + BO_BELL_H + 0.2, tone(BO_STONE, 1.2), tone(BO_STONE, 0.9));
    arch(c, 0.75, BO_BELL_Y0 + 0.2, BO_BELL_Y0 + BO_BELL_H - 0.8, v1 + 0.02, BO_GLASS);
    const double yt = BO_BELL_Y0 + BO_BELL_H + 0.2, hw = BO_BELL_W / 2 + 0.12;   // protestant.ts:2367
    const V3 apex = P(c, (v0 + v1) / 2, yt + BO_BELL_ROOF);
    const std::array<V3, 4> cs = {P(c - hw, v1 + 0.1, yt), P(c + hw, v1 + 0.1, yt), P(c + hw, v0 - 0.1, yt), P(c - hw, v0 - 0.1, yt)};
    for (int i = 0; i < 4; i++) { const V3 p = cs[i], q = cs[(i + 1) % 4]; poly({p, q, apex}, tone(BO_STONE, i % 2 ? 0.95 : 1.08), {(p[0] + q[0]) / 2 - apex[0], (p[1] + q[1]) / 2 - apex[1], 0.4}); }
    pr(rect(c - 0.05, c + 0.05, -0.05, 0.05), yt + BO_BELL_ROOF - 0.05, yt + BO_BELL_ROOF + BO_BELL_CROSS, tone(BO_STONE, 1.1), tone(BO_STONE, 1.0));
    pr(rect(c - 0.3, c + 0.3, -0.04, 0.04), yt + BO_BELL_ROOF + 0.4, yt + BO_BELL_ROOF + 0.55, tone(BO_STONE, 1.1), tone(BO_STONE, 1.0));
  }
}

}  // namespace temple_boulogne_ts
}  // namespace lmt32
}  // namespace geo
