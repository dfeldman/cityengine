// landmarks/paris/audit/saint-pierre-de-chaillot.ts — saintPierreDeChaillot. `// saint-pierre-de-chaillot.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_catholic_common.hpp"

namespace geo {
namespace chaillot_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
constexpr double PI = 3.141592653589793;
constexpr double AXIS_DEG = 10;   // :19
constexpr double SKIRT = 13.2, SKIRT_H = 18.5;
constexpr double ARM_HALF = 5.6, ARM_LEN = 17, ARM_EAVE = 21, ARM_RIDGE = 26.5;
constexpr double BASE_R = 9.6, BASE_TOP = 29, DRUM_R = 6.9, DRUM_TOP = 38, DOME_TOP = 44;
constexpr double TOWER_W = 4.6, TOWER_H = 46, TOWER_CAP = 51;
constexpr double CAP_BASE = 46.4, CAP_PEAK = TOWER_CAP + 2;
inline std::vector<EN> makeRing() {   // :30
  const std::vector<EN> raw = {{-2474.6, 822.9}, {-2486.1, 808.3}, {-2491.4, 801.4}, {-2484.3, 795.7}, {-2485.0, 794.7}, {-2481.5, 791.5}, {-2475.7, 786.5}, {-2472.4, 790.0}, {-2470.7, 788.7}, {-2458.6, 778.5}, {-2454.4, 774.9}, {-2452.0, 778.4}, {-2448.0, 775.1}, {-2443.4, 780.3}, {-2446.8, 784.0}, {-2447.4, 787.9}, {-2434.9, 790.5}, {-2433.7, 784.4}, {-2433.2, 782.5}, {-2424.5, 784.4}, {-2426.1, 792.3}, {-2430.3, 813.8}, {-2432.4, 824.4}, {-2440.3, 823.6}, {-2457.1, 820.5}, {-2457.4, 822.5}, {-2462.7, 825.6}, {-2466.9, 824.4}, {-2469.8, 820.4}};
  std::vector<EN> r;
  for (const EN& p : raw) r.push_back({p[0] + 2455, p[1] - 800});
  return r;
}
}  // namespace chaillot_ts

// saint-pierre-de-chaillot.ts:32
inline void saintPierreDeChaillot(MeshBuilder& out, const Fit& fit) {
  using namespace chaillot_ts;
  const EN CENTRE = {-5, 2};   // :20
  const double TOWER_C0 = 26, TOWER_C1 = -12;
  const enframe::Frame F = enframe::registerRing(makeRing(), fit);
  enframe::Tools T = enframe::tools(out, F);   // :33
  const Rgb stone = hex("#b3a78f"), trim = hex("#c2b79f"), tower = hex("#a69b86"), roofC = hex("#6b665e"), glass = hex("#2f343c"), dome = hex("#7c7a72");   // :34
  const ChurchKit k(AXIS_DEG, T, roofC, stone, trim, 12, 0.6, 0.3);   // :35
  auto en = [&](double u, double v) { return k.en(u, v); };
  auto arch = [&](double t, double y0, double w, double h) { return k.round(t, y0, w, h); };
  auto C = [&](double u, double v) -> EN { const EN e = en(u, v); return {e[0] + CENTRE[0], e[1] + CENTRE[1]}; };   // :37
  auto sol = [&](double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& side, const std::optional<Rgb>& top, double mot) {   // :38
    T.prism({C(u0, v0), C(u1, v0), C(u1, v1), C(u0, v1)}, y0, y1, side, top, mot);
  };
  auto circ = [&](double r, int n) { std::vector<EN> o; for (int i = 0; i < n; i++) o.push_back(C(r * jsCos((double(i) / n) * PI * 2), r * jsSin((double(i) / n) * PI * 2))); return o; };   // :40
  auto dec = [&](double u, double v, double nu, double nv, double t, double y0, double w, double h, const Rgb& col) {   // :41
    const EN e = en(u, v), ne = en(nu, nv), te = en(-nv, nu);
    std::vector<V3> q;
    for (const Pt2& ty : arch(t, y0, w, h)) { const double tt = ty[0], y = ty[1]; q.push_back(V3{e[0] + CENTRE[0] + te[0] * tt + ne[0] * 0.06, e[1] + CENTRE[1] + te[1] * tt + ne[1] * 0.06, y}); }
    T.poly(q, col, {ne[0], ne[1], 0});
  };
  // skirt and plinth   // :47
  sol(-SKIRT, SKIRT, -SKIRT, SKIRT, 0, SKIRT_H, stone, shade(roofC, 1.1), 3);
  sol(-SKIRT - 0.4, SKIRT + 0.4, -SKIRT - 0.4, SKIRT + 0.4, SKIRT_H - 0.6, SKIRT_H, trim, trim, 0);
  for (int q = 0; q < 4; q++) {   // :50
    const double a = (q * PI) / 2, cu = jsCos(a), sv = jsSin(a);
    auto U = [&](double u, double v) -> std::array<double, 2> { return {u * cu - v * sv, u * sv + v * cu}; };
    auto pts = [&](double u0, double u1, double v0, double v1) {
      std::vector<EN> r;
      for (const std::array<double, 2>& uv : {std::array<double, 2>{u0, v0}, std::array<double, 2>{u1, v0}, std::array<double, 2>{u1, v1}, std::array<double, 2>{u0, v1}}) { const auto w = U(uv[0], uv[1]); r.push_back(C(w[0], w[1])); }
      return r;
    };
    T.prism(pts(SKIRT - 1, ARM_LEN, -ARM_HALF, ARM_HALF), 0, ARM_EAVE, stone, std::nullopt, 3);
    T.prism(pts(SKIRT - 1, ARM_LEN + 0.4, -ARM_HALF - 0.3, ARM_HALF + 0.3), ARM_EAVE - 0.7, ARM_EAVE, trim, trim, 0);
    auto Q = [&](double u, double v, double h) -> V3 { const auto w = U(u, v); const EN xy = C(w[0], w[1]); return V3{xy[0], xy[1], h}; };
    for (const int s : {-1, 1}) {   // :56
      const auto w = U(0, s); const EN e = en(w[0], w[1]);
      T.poly({Q(SKIRT - 1, s * (ARM_HALF + 0.4), ARM_EAVE - 0.3), Q(ARM_LEN + 0.4, s * (ARM_HALF + 0.4), ARM_EAVE - 0.3), Q(ARM_LEN + 0.4, 0, ARM_RIDGE), Q(SKIRT - 1, 0, ARM_RIDGE)}, roofC, {e[0], e[1], 1});
    }
    { const auto w = U(1, 0); const EN e = en(w[0], w[1]); T.poly({Q(ARM_LEN, -ARM_HALF - 0.3, ARM_EAVE), Q(ARM_LEN, ARM_HALF + 0.3, ARM_EAVE), Q(ARM_LEN, 0, ARM_RIDGE)}, stone, {e[0], e[1], 0}); }   // :57
    const auto g = U(ARM_LEN + 0.05, 0), nn = U(1, 0);
    const double gu = g[0], gv = g[1], nu = nn[0], nv = nn[1];
    dec(gu, gv, nu, nv, 0, 8.2, 3.2, 10.5, trim); dec(gu, gv, nu, nv, 0, 8.6, 2.5, 9.7, glass);
    for (const double t : {-3.2, 3.2}) { const auto su = U(ARM_LEN + 0.05, t); dec(su[0], su[1], nu, nv, 0, 5, 1.4, 5, glass); }
    for (const int s : {-1, 1}) for (const double m : {0.3, 0.62}) {   // :61
      const auto wp = U(SKIRT - 1 + (ARM_LEN - SKIRT + 1) * m + 2, s * (ARM_HALF + 0.05)), sn = U(0, s);
      dec(wp[0], wp[1], sn[0], sn[1], 0, 7, 1.6, 6.5, glass);
    }
  }
  // central base, drum, dome   // :66
  T.prism(circ(BASE_R, 28), SKIRT_H - 1, BASE_TOP, stone, trim, 2);
  T.prism(circ(BASE_R + 0.45, 28), BASE_TOP - 0.7, BASE_TOP, trim, trim, 0);
  T.prism(circ(DRUM_R, 28), BASE_TOP, DRUM_TOP, stone, std::nullopt, 2);
  for (int i = 0; i < 12; i++) { const double a = (double(i) / 12) * PI * 2, c = jsCos(a), s = jsSin(a); dec(DRUM_R * c, DRUM_R * s, c, s, 0, BASE_TOP + 1.8, 1.7, 5.2, glass); }
  T.prism(circ(DRUM_R + 0.4, 28), DRUM_TOP - 0.6, DRUM_TOP, trim, trim, 0);
  const std::array<std::array<double, 2>, 4> rings = {{{DRUM_R + 0.2, DRUM_TOP}, {DRUM_R * 0.82, DRUM_TOP + (DOME_TOP - DRUM_TOP) * 0.38}, {DRUM_R * 0.45, DRUM_TOP + (DOME_TOP - DRUM_TOP) * 0.8}, {0.01, DOME_TOP}}};
  for (int j = 0; j + 1 < 4; j++) for (int i = 0; i < 24; i++) {   // :71
    const double a0 = (double(i) / 24) * PI * 2, a1 = (double(i + 1) / 24) * PI * 2, r0 = rings[j][0], h0 = rings[j][1], r1 = rings[j + 1][0], h1 = rings[j + 1][1], am = (a0 + a1) / 2;
    auto p = [&](double r, double a, double h) -> V3 { const EN e = C(r * jsCos(a), r * jsSin(a)); return V3{e[0], e[1], h}; };
    const EN e = en(jsCos(am), jsSin(am));
    T.poly({p(r0, a0, h0), p(r0, a1, h0), p(r1, a1, h1), p(r1, a0, h1)}, dome, {e[0], e[1], 0.8});
  }
  // bell tower   // :77
  const double te = TOWER_C0, tn = TOWER_C1, tw = TOWER_W;
  auto tq = [&](double dx, double dy) -> EN { return EN{te + dx, tn + dy}; };
  T.prism({tq(-tw, -tw * 1.15), tq(tw, -tw * 1.15), tq(tw, tw * 1.15), tq(-tw, tw * 1.15)}, 0, TOWER_H, tower, std::nullopt, 4);
  T.prism({tq(-tw - 0.35, -tw * 1.15 - 0.35), tq(tw + 0.35, -tw * 1.15 - 0.35), tq(tw + 0.35, tw * 1.15 + 0.35), tq(-tw - 0.35, tw * 1.15 + 0.35)}, TOWER_H - 0.9, TOWER_H, shade(tower, 1.12), shade(tower, 1.12), 0);
  T.prism({tq(-tw + 0.5, -tw * 1.15 + 0.5), tq(tw - 0.5, -tw * 1.15 + 0.5), tq(tw - 0.5, tw * 1.15 - 0.5), tq(-tw + 0.5, tw * 1.15 - 0.5)}, TOWER_H, CAP_BASE, shade(tower, 0.97), roofC, 2);
  T.poly({V3{te - tw + 0.5, tn - tw * 1.15 + 0.5, CAP_BASE}, V3{te + tw - 0.5, tn - tw * 1.15 + 0.5, CAP_BASE}, V3{te, tn, CAP_PEAK}}, roofC, {0, -1, 0.5});
  T.poly({V3{te - tw + 0.5, tn + tw * 1.15 - 0.5, CAP_BASE}, V3{te + tw - 0.5, tn + tw * 1.15 - 0.5, CAP_BASE}, V3{te, tn, CAP_PEAK}}, roofC, {0, 1, 0.5});
  T.poly({V3{te - tw + 0.5, tn - tw * 1.15 + 0.5, CAP_BASE}, V3{te - tw + 0.5, tn + tw * 1.15 - 0.5, CAP_BASE}, V3{te, tn, CAP_PEAK}}, roofC, {-1, 0, 0.5});
  T.poly({V3{te + tw - 0.5, tn - tw * 1.15 + 0.5, CAP_BASE}, V3{te + tw - 0.5, tn + tw * 1.15 - 0.5, CAP_BASE}, V3{te, tn, CAP_PEAK}}, roofC, {1, 0, 0.5});
  auto flat = [&](double cx, double cy, double nx, double ny, double off, const std::vector<double>& ts, double y0, double w, double h, const Rgb& col) {   // :88
    for (const double t : ts) {
      std::vector<V3> q;
      for (const Pt2& ty : arch(t, y0, w, h)) { const double tt = ty[0], y = ty[1]; q.push_back(V3{cx + (-ny) * tt + nx * off, cy + nx * tt + ny * off, y}); }
      T.poly(q, col, {nx, ny, 0});
    }
  };
  for (const std::array<double, 3>& f : {std::array<double, 3>{1, 0, tw * 1.15}, std::array<double, 3>{-1, 0, tw * 1.15}, std::array<double, 3>{0, 1, tw}, std::array<double, 3>{0, -1, tw}}) {   // :91
    const double nx = f[0], ny = f[1], hw = f[2];
    flat(te + nx * tw * (nx != 0 ? 1 : 0), tn + ny * tw * 1.15 * (ny != 0 ? 1 : 0), nx, ny, 0.05, {-hw * 0.38, hw * 0.38}, TOWER_H - 8.5, 1.8, 6.2, glass);
    flat(te + nx * tw * (nx != 0 ? 1 : 0), tn + ny * tw * 1.15 * (ny != 0 ? 1 : 0), nx, ny, 0.05, {0}, 10, 1.2, 4.2, glass);
  }
}
}  // namespace geo
