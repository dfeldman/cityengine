// landmarks/monuments/minor/monument-bicyclette-ensevelie.ts — bicycletteSelle/Pedale/Guidon/Roue. `// monument-bicyclette-ensevelie.ts:N`.
// sweptTube (monument-kit.ts:184, with a radius function) and hoop (:227) are copied into geo::bicyclette_ts.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_plaza_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace bicyclette_ts {
constexpr double PI = 3.141592653589793;
constexpr double G = plaza_common_ts::G;

// monument-kit.ts:184
inline void sweptTube(MeshBuilder& out, const std::vector<V3>& path, const std::function<double(double)>& rr, int n, const Rgb& c, bool caps = true) {
  struct R { std::vector<V3> p, nn; V3 c, t; };
  std::vector<R> rings;
  for (size_t i = 0; i < path.size(); i++) {
    const V3 a = path[i == 0 ? 0 : i - 1], b = path[std::min(path.size() - 1, i + 1)];
    V3 t{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    const double tl = jsOr1(jsHypot({t[0], t[1], t[2]}));
    t = {t[0] / tl, t[1] / tl, t[2] / tl};
    V3 s{t[2], 0, -t[0]};
    const double sl = jsHypot({s[0], s[2]});
    s = sl < 1e-3 ? V3{1, 0, 0} : V3{s[0] / sl, 0, s[2] / sl};
    const V3 u{t[1] * s[2] - t[2] * s[1], t[2] * s[0] - t[0] * s[2], t[0] * s[1] - t[1] * s[0]};
    const double r = rr(double(i) / double(path.size() - 1));
    std::vector<V3> p, nn;
    for (int k = 0; k < n; k++) {
      const double th = (double(k) / n) * PI * 2;
      const V3 d{s[0] * jsCos(th) + u[0] * jsSin(th), s[1] * jsCos(th) + u[1] * jsSin(th), s[2] * jsCos(th) + u[2] * jsSin(th)};
      nn.push_back(d);
      p.push_back({path[i][0] + d[0] * r, path[i][1] + d[1] * r, path[i][2] + d[2] * r});
    }
    rings.push_back({p, nn, path[i], t});
  }
  for (size_t i = 0; i + 1 < rings.size(); i++) {
    const R& A = rings[i];
    const R& B = rings[i + 1];
    for (int k = 0; k < n; k++) {
      const int k2 = (k + 1) % n;
      const V3 m{A.nn[k][0] + A.nn[k2][0], A.nn[k][1] + A.nn[k2][1], A.nn[k][2] + A.nn[k2][2]};
      const double ml = jsOr1(jsHypot({m[0], m[1], m[2]}));
      out.quad({{A.p[k], A.p[k2], B.p[k2], B.p[k]}}, V3{m[0] / ml, m[1] / ml, m[2] / ml}, UVQ, c, FIXED);
    }
  }
  if (!caps) return;
  for (int ci = 0; ci < 2; ci++) {
    const R& Rg = ci == 0 ? rings.front() : rings.back();
    const double sg = ci == 0 ? -1 : 1;
    const V3 nrm{Rg.t[0] * sg, Rg.t[1] * sg, Rg.t[2] * sg};
    for (int k = 0; k < n; k++) {
      const int k2 = (k + 1) % n;
      out.quad({{Rg.c, Rg.p[k], Rg.p[k2], Rg.c}}, nrm, UVQ, c, FIXED);
    }
  }
}
inline void sweptTube(MeshBuilder& out, const std::vector<V3>& path, double r, int n, const Rgb& c) {
  sweptTube(out, path, [r](double) { return r; }, n, c);
}

// monument-kit.ts:227
inline void hoop(MeshBuilder& out, const V3& c, const V3& t, double r, double w, const Rgb& col, int n = 14) {
  const double tl = jsOr1(jsHypot({t[0], t[1], t[2]}));
  const V3 T{t[0] / tl, t[1] / tl, t[2] / tl};
  V3 s{T[2], 0, -T[0]};
  const double sl = jsHypot({s[0], s[2]});
  s = sl < 1e-3 ? V3{1, 0, 0} : V3{s[0] / sl, 0, s[2] / sl};
  const V3 u{T[1] * s[2] - T[2] * s[1], T[2] * s[0] - T[0] * s[2], T[0] * s[1] - T[1] * s[0]};
  auto pt = [&](int k) -> V3 {
    const double th = (double(k) / n) * PI * 2;
    return {c[0] + (s[0] * jsCos(th) + u[0] * jsSin(th)) * r, c[1] + (s[1] * jsCos(th) + u[1] * jsSin(th)) * r, c[2] + (s[2] * jsCos(th) + u[2] * jsSin(th)) * r};
  };
  for (int k = 0; k < n; k++) beam(out, pt(k), pt(k + 1), w, col);
}

inline const Rgb SADDLE = hex("#1c2333");   // :20
inline const Rgb WHITE = hex("#e9e9e5");
inline const Rgb GREY = hex("#cfd0cd");
inline const Rgb BLACK = hex("#1b1b1c");
inline const Rgb BLUE = hex("#2d62b5");
inline const Rgb ORANGE = hex("#e2611e");
inline const Rgb TYRE = hex("#1f2a3e");
constexpr double BURY = 0.35;   // :27

constexpr double S_LEN = 7.2, S_NOSE_H = 0.3, S_BACK_H = 3.0;   // :30
constexpr double S_NOSE_W = 0.55, S_BACK_W = 1.75;   // :31
constexpr double S_CROWN = 0.22;   // :32
constexpr double SPRING_R = 0.42, SPRING_TUBE = 0.085, SPRING_LEN = 1.9, SPRING_TURNS = 3.2, SPRING_Y = 1.95, SPRING_Z = 0.85;   // :33
const double SELLE_HX = S_LEN / 2 + SPRING_LEN / 2 + 0.3;   // :34
const double SELLE_HZ = S_BACK_W + 0.2;   // :35

inline double saddleTop(double t) { return S_NOSE_H + (S_BACK_H - S_NOSE_H) * (0.55 * t + 0.45 * t * t * t); }   // :37
inline double saddleW(double t) { return S_NOSE_W + (S_BACK_W - S_NOSE_W) * std::pow(t, 1.4); }   // :38

// :40
inline void drawSelle(MeshBuilder& q) {
  const int N = 16, M = 10;   // :41
  const double x0 = -SELLE_HX + 0.2;   // :42
  auto sect = [&](int i) {   // :43
    const double t = double(i) / N, x = x0 + t * S_LEN, w = saddleW(t), top = saddleTop(t);
    std::vector<V3> pts = {{x, G - BURY, -w}};
    for (int k = 0; k <= M; k++) {
      const double s = -1 + (2.0 * k) / M;
      const double edge = std::pow(std::fabs(s), 6);
      pts.push_back({x, G + top + S_CROWN * (1 - s * s) - 0.35 * edge, s * w * (1 - 0.04 * edge)});
    }
    pts.push_back({x, G - BURY, w});
    return pts;
  };
  std::vector<std::vector<V3>> rows;
  for (int i = 0; i <= N; i++) rows.push_back(sect(i));   // :52
  for (int i = 0; i < N; i++) {   // :53
    const std::vector<V3>& A = rows[i];
    const std::vector<V3>& B = rows[i + 1];
    for (size_t k = 0; k + 1 < A.size(); k++) {
      const V3 a = A[k], b = A[k + 1], c = B[k + 1], d = B[k];
      const V3 u{c[0] - a[0], c[1] - a[1], c[2] - a[2]}, v{b[0] - d[0], b[1] - d[1], b[2] - d[2]};
      V3 n{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
      const double mid = (a[2] + b[2]) / 2, up = (a[1] + b[1]) / 2 - G;
      const V3 want{0, up > 0.2 ? 1.0 : 0.0, mid};
      if (n[0] * want[0] + n[1] * want[1] + n[2] * want[2] < 0) n = {-n[0], -n[1], -n[2]};
      const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
      q.quad({{a, d, c, b}}, {n[0] / l, n[1] / l, n[2] / l}, UVQ, (k == 0 || k == A.size() - 2) ? shade(SADDLE, 0.85) : SADDLE, FIXED);
    }
  }
  for (int ri = 0; ri < 2; ri++) {   // :69
    const std::vector<V3>& row = ri == 0 ? rows[N] : rows[0];
    const double sg = ri == 0 ? 1 : -1;
    const int L = (int)row.size();
    for (int k = 0; k < L / 2.0 - 1; k++) {
      const V3 a = row[k], b = row[k + 1], c = row[L - 2 - k], d = row[L - 1 - k];
      q.quad({{a, b, c, d}}, {sg, 0, 0}, UVQ, shade(SADDLE, 0.9), FIXED);
    }
  }
  const double xb = x0 + S_LEN;   // :77
  for (const double zs : {-SPRING_Z, SPRING_Z}) {   // :78
    std::vector<V3> path;
    const int n = (int)jsRound(SPRING_TURNS * 18);
    for (int i = 0; i <= n; i++) {
      const double a = (double(i) / n) * SPRING_TURNS * PI * 2;
      path.push_back({xb - 0.1 + (double(i) / n) * SPRING_LEN, G + SPRING_Y + SPRING_R * jsSin(a), zs + SPRING_R * jsCos(a)});
    }
    sweptTube(q, path, SPRING_TUBE, 8, WHITE);
  }
}

constexpr double P_W = 2.6, P_D = 1.2, P_Y0 = 1.55, P_Y1 = 6.1;   // :90
constexpr double P_RAIL = 0.3, P_TOOTH = 0.32;   // :91
constexpr int P_TEETH = 7;
constexpr double P_BASE_W = 1.9, P_BASE_D = 1.6, P_BASE_H = 1.05;   // :92
const double PEDALE_HX = P_W / 2 + P_TOOTH + 0.2;   // :93
const double PEDALE_HZ = P_BASE_D / 2 + 0.2;   // :94

// :96
inline void drawPedale(MeshBuilder& q) {
  auto y = [](double v) { return G + v; };
  const double hw = P_W / 2, hd = P_D / 2;
  block(q, -P_BASE_W / 2, P_BASE_W / 2, -P_BASE_D / 2, P_BASE_D / 2, y(-BURY), y(P_BASE_H), WHITE);
  block(q, -0.45, 0.45, -0.4, 0.4, y(P_BASE_H), y(P_Y0), GREY);
  block(q, -hw + P_RAIL, hw - P_RAIL, -0.22, 0.22, y(P_Y0 + 0.1), y(P_Y1 - 0.1), ORANGE);
  for (const double zs : {-1.0, 1.0}) block(q, -0.75, -0.45, zs * 0.22 - 0.01, zs * 0.22 + 0.01, y(P_Y0 + 0.6), y(P_Y1 - 0.6), shade(ORANGE, 0.35));
  for (const double zs : {-1.0, 1.0}) {
    const double z0 = zs > 0 ? hd - 0.25 : -hd, z1 = zs > 0 ? hd : -hd + 0.25;
    for (const double xs : {-1.0, 1.0}) block(q, xs > 0 ? hw - P_RAIL : -hw, xs > 0 ? hw : -hw + P_RAIL, z0, z1, y(P_Y0), y(P_Y1), GREY);
    block(q, -hw, hw, z0, z1, y(P_Y0), y(P_Y0 + 0.3), GREY);
    block(q, -hw, hw, z0, z1, y(P_Y1 - 0.3), y(P_Y1), GREY);
  }
  { LatheOpts o; o.capBottom = true; lathe(q, 0.55, -hd - 0.25, {{0.32, y(P_Y0)}, {0.32, y(P_Y1 - 0.2)}, {0.22, y(P_Y1 + 0.05)}, {0, y(P_Y1 + 0.12)}}, 14, WHITE, FIXED, o); }
  const double step = (P_Y1 - P_Y0) / P_TEETH;
  for (const double xs : {-1.0, 1.0}) {
    block(q, xs > 0 ? hw : -hw - 0.12, xs > 0 ? hw + 0.12 : -hw, -hd, hd, y(P_Y0), y(P_Y1), BLACK);
    for (int i = 0; i < P_TEETH; i++) {
      const double yb = P_Y0 + i * step + step * 0.2;
      block(q, xs > 0 ? hw + 0.12 : -hw - P_TOOTH, xs > 0 ? hw + P_TOOTH : -hw - 0.12, -hd, hd, y(yb), y(yb + step * 0.6), BLACK);
    }
  }
}

constexpr double H_TUBE = 0.36, H_GRIP_R = 0.44, H_GRIP_Y = 4.9, H_GRIP_X0 = -1.1, H_GRIP_X1 = -4.0;   // :122
constexpr double BELL_R = 0.95, BELL_H = 0.75, BELL_X = 0.35, BELL_Y = 5.35;   // :123
constexpr double GUIDON_HX = 4.4, GUIDON_HZ = 1.2;   // :124

// :127
inline void drawGuidon(MeshBuilder& q) {
  auto y = [](double v) { return G + v; };
  std::vector<V3> bar;
  const std::vector<std::array<double, 2>> pts = {{2.0, -BURY}, {1.9, 1.0}, {1.7, 2.3}, {1.35, 3.4}, {0.85, 4.3}, {0.2, 4.78}, {-0.5, 4.9}, {H_GRIP_X0 + 0.05, H_GRIP_Y}};
  for (const auto& p : pts) bar.push_back({p[0], y(p[1]), 0});
  sweptTube(q, bar, H_TUBE, 14, WHITE);
  sweptTube(q, {{H_GRIP_X0, y(H_GRIP_Y), 0}, {H_GRIP_X1, y(H_GRIP_Y + 0.05), 0}}, H_GRIP_R, 14, BLACK);
  for (int i = 1; i < 9; i++) {
    const double x = H_GRIP_X0 + ((H_GRIP_X1 - H_GRIP_X0) * i) / 9;
    hoop(q, {x, y(H_GRIP_Y + 0.05 * (double(i) / 9)), 0}, {1, 0, 0}, H_GRIP_R + 0.02, 0.05, shade(BLACK, 1.3), 12);
  }
  sweptTube(q, {{0.55, y(4.9), 0}, {BELL_X, y(BELL_Y - 0.05), 0}}, 0.12, 8, GREY);
  { LatheOpts o; o.capBottom = true; lathe(q, BELL_X, 0, {{BELL_R, y(BELL_Y)}, {BELL_R * 0.98, y(BELL_Y + BELL_H * 0.35)}, {BELL_R * 0.8, y(BELL_Y + BELL_H * 0.75)}, {BELL_R * 0.4, y(BELL_Y + BELL_H)}, {0, y(BELL_Y + BELL_H + 0.04)}}, 18, BLUE, FIXED, o); }
  lathe(q, BELL_X, 0, {{0.18, y(BELL_Y + BELL_H)}, {0.14, y(BELL_Y + BELL_H + 0.18)}, {0, y(BELL_Y + BELL_H + 0.22)}}, 10, GREY);
  sweptTube(q, {{BELL_X - 0.3, y(BELL_Y + 0.25), 0.4}, {BELL_X - 0.9, y(BELL_Y + 0.55), 0.9}, {BELL_X - 1.25, y(BELL_Y + 0.85), 1.0}}, [](double t) { return 0.1 + 0.12 * t; }, 8, BLUE);
}

constexpr double W_CHORD = 14, W_RISE = 2.8;   // :149
constexpr double W_TYRE = 0.42, W_RIM = 0.3, W_SPOKE_R = 0.055, W_HUB = 0.9;   // :150
constexpr int W_SPOKES = 22;
const double ROUE_HX = W_CHORD / 2 + 1;   // :151
constexpr double ROUE_HZ = 1.2;   // :152

// :154
inline void drawRoue(MeshBuilder& q) {
  const double R = (W_CHORD * W_CHORD / 4 + W_RISE * W_RISE) / (2 * W_RISE);
  const double cy = G + W_RISE - R;
  const double a0 = std::asin((W_CHORD / 2 + 0.6) / R);
  auto ring = [&](double r, double z) {
    std::vector<V3> p;
    for (int i = 0; i <= 40; i++) {
      const double a = -a0 + (2 * a0 * i) / 40;
      p.push_back({r * jsSin(a), cy + r * jsCos(a), z});
    }
    return p;
  };
  sweptTube(q, ring(R - W_TYRE, 0), W_TYRE, 14, TYRE);
  const double rimC = R - 2 * W_TYRE - W_RIM * 0.6;
  sweptTube(q, ring(rimC, 0), W_RIM, 10, WHITE);
  const double rr = rimC - W_RIM * 0.8;
  for (int i = 0; i < W_SPOKES; i++) {
    const double a = -a0 + (2 * a0 * (i + 0.5)) / W_SPOKES;
    const V3 p{rr * jsSin(a), cy + rr * jsCos(a), i % 2 ? 0.12 : -0.12};
    const double b = a + (i % 2 ? 1 : -1) * PI / 2;
    const V3 h{W_HUB * jsSin(b), cy + W_HUB * jsCos(b), i % 2 ? 0.35 : -0.35};
    const double tCut = (p[1] - (G - BURY)) / (p[1] - h[1]);
    if (tCut <= 0) continue;
    const V3 e{p[0] + (h[0] - p[0]) * tCut, G - BURY, p[2] + (h[2] - p[2]) * tCut};
    sweptTube(q, {p, e}, W_SPOKE_R, 6, GREY);
  }
}
}  // namespace bicyclette_ts

// :175
inline void bicycletteSelle(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, bicyclette_ts::SELLE_HX, bicyclette_ts::SELLE_HZ, bicyclette_ts::drawSelle); }
inline void bicyclettePedale(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, bicyclette_ts::PEDALE_HX, bicyclette_ts::PEDALE_HZ, bicyclette_ts::drawPedale); }
inline void bicycletteGuidon(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, bicyclette_ts::GUIDON_HX, bicyclette_ts::GUIDON_HZ, bicyclette_ts::drawGuidon); }
inline void bicycletteRoue(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, bicyclette_ts::ROUE_HX, bicyclette_ts::ROUE_HZ, bicyclette_ts::drawRoue); }

}  // namespace geo
