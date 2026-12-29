// landmarks/paris/monuments/la-defense.ts — cnitVault, quatreTemps, domeImax, araigneeRouge, lePouce (tourFirst is paris_tour_first.hpp).
// `// la-defense.ts:N`. File-local names in geo::ladefense_ts. signText is a documented no-op.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "../mesh_builder.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "paris_monuments_plaza_common.hpp"
#include "column.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace ladefense_ts {
constexpr double PI = 3.141592653589793;
constexpr double G = plaza_common_ts::G;
using Pt = std::array<double, 2>;
struct Pxz { double x, z; };

constexpr Pxz CN_A{-107.7, -93.0}, CN_B{107.7, -93.0}, CN_C{-2.2, 93.9};   // la-defense.ts:26
constexpr double CN_H = 46.3;   // :29
inline const Rgb CN_SHELL = hex("#cbc6b8");   // :30
inline const Rgb CN_RIM = hex("#e8e4d8");
inline const Rgb CN_GLASS = hex("#6f8d9a");
inline const Rgb CN_BAR = hex("#cfd8db");
inline const Rgb CN_INSIDE = hex("#47535a");

// :37
inline double shellY(double a, double b, double c) {
  const double m = std::max({a, b, c});
  const double v = std::min(1.0, std::max(0.0, (m - 1.0 / 3) / (2.0 / 3)));
  return CN_H * std::pow(1 - v * v, 0.75);
}

// :43
inline void cnit(MeshBuilder& q) {
  const Pxz corners[3] = {CN_A, CN_B, CN_C};
  auto at = [&](double a, double b, double c) -> V3 { return {a * CN_A.x + b * CN_B.x + c * CN_C.x, shellY(a, b, c), a * CN_A.z + b * CN_B.z + c * CN_C.z}; };   // :44
  const int N = 20;   // :48
  auto tri = [&](const V3& p0, const V3& p1, const V3& p2, const Rgb& c) {   // :49
    const V3 u{p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]};
    const V3 v{p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2]};
    V3 n{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
    if (n[1] < 0) n = {-n[0], -n[1], -n[2]};
    const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
    q.quad({{p0, p1, p2, p2}}, {n[0] / l, n[1] / l, n[2] / l}, UVQ, c, FIXED);
  };
  for (int i = 0; i < N; i++) {   // :57
    for (int j = 0; j < N - i; j++) {
      const int k = N - i - j;
      const double a = double(i) / N;
      const double b = double(j) / N;
      const double c = double(k) / N;
      const double d = 1.0 / N;
      const double lobe = (a >= b && a >= c) ? 1 : (b >= c ? 0.985 : 0.97);
      tri(at(a, b, c), at(a + d, b, c - d), at(a, b + d, c - d), shade(CN_SHELL, lobe));
      if (k > 1) tri(at(a + d, b, c - d), at(a, b + d, c - d), at(a + d, b + d, c - 2 * d), shade(CN_SHELL, lobe * 1.03));
    }
  }
  for (int w = 0; w < 3; w++) {   // :70
    const int n = 8;
    V3 prev = at(1.0 / 3, 1.0 / 3, 1.0 / 3);
    for (int i = 1; i <= n; i++) {
      const double t = double(i) / n;
      const double m = 1.0 / 3 + (t * 2) / 3;
      const double o = (1 - m) / 2;
      const double l0 = w == 0 ? m : o, l1 = w == 1 ? m : o, l2 = w == 2 ? m : o;
      const V3 p = at(l0, l1, l2);
      beam(q, {prev[0], prev[1] + 0.25, prev[2]}, {p[0], p[1] + 0.25, p[2]}, 0.5, shade(CN_SHELL, 0.86), 0.25);
      prev = p;
    }
  }
  for (int e = 0; e < 3; e++) {   // :84
    const Pxz a = corners[e];
    const Pxz b = corners[(e + 1) % 3];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const Pxz third = corners[(e + 2) % 3];
    const double s0 = (third.x - a.x) * tz - (third.z - a.z) * tx;
    const double nx = s0 > 0 ? -tz : tz;
    const double nz = s0 > 0 ? tx : -tx;
    const int K = 36;
    auto edgeY = [&](double s) { const double r = (std::max(s, 1 - s) - 1.0 / 3) / (2.0 / 3); return CN_H * std::pow(1 - std::min(1.0, std::pow(r, 2)), 0.75); };   // :94
    auto P = [&](double s, double y, double d) -> V3 { return {a.x + tx * L * s + nx * d, y, a.z + tz * L * s + nz * d}; };   // :95
    const V3 norm{nx, 0, nz};
    for (int i = 0; i < K; i++) {   // :97
      const double s0k = double(i) / K;
      const double s1k = double(i + 1) / K;
      const double y0 = edgeY(s0k);
      const double y1 = edgeY(s1k);
      const double yl = std::min({y0, y1, 7.5});
      q.quad({{P(s0k, yl, -1), P(s1k, yl, -1), P(s1k, std::max(yl, y1 - 0.8), -1), P(s0k, std::max(yl, y0 - 0.8), -1)}}, norm, UVQ, CN_GLASS, FIXED);
      q.quad({{P(s0k, 0, -1), P(s1k, 0, -1), P(s1k, yl, -1), P(s0k, yl, -1)}}, norm, UVQ, CN_INSIDE, FIXED);
      const double my = std::max(0.01, y0 - 0.8);
      const double w = 0.2 / L;
      q.quad({{P(s0k - w, 0, -0.85), P(s0k + w, 0, -0.85), P(s0k + w, my, -0.85), P(s0k - w, my, -0.85)}}, norm, UVQ, CN_BAR, FIXED);
      q.quad({{P(s0k, y0 - 1.5, 0), P(s1k, y1 - 1.5, 0), P(s1k, y1 + 0.5, 0), P(s0k, y0 + 0.5, 0)}}, norm, UVQ, CN_RIM, FIXED);
      const double ya = y0 + 0.5;
      const double yb = y1 + 0.5;
      q.quad({{P(s0k, ya, 0), P(s1k, yb, 0), P(s1k, yb, -4), P(s0k, ya, -4)}}, {nx * 0.25, 0.97, nz * 0.25}, UVQ, CN_RIM, FIXED);
    }
    for (double y = 5; y < CN_H - 2; y += 4.5) {   // :115
      double lo = 0;
      double hi = 0.5;
      for (int it = 0; it < 18; it++) {
        const double m = (lo + hi) / 2;
        if (edgeY(m) - 1 < y) lo = m;
        else hi = m;
      }
      const double s0t = hi;
      const double s1t = 1 - hi;
      q.quad({{P(s0t, y, -0.8), P(s1t, y, -0.8), P(s1t, y + 0.2, -0.8), P(s0t, y + 0.2, -0.8)}}, norm, UVQ, CN_BAR, FIXED);
    }
  }
  for (const Pxz& c : corners) {   // :128
    const double dx = -c.x / jsHypot({c.x, c.z});
    const double dz = -c.z / jsHypot({c.x, c.z});
    block(q, c.x + dx * 4 - 5, c.x + dx * 4 + 5, c.z + dz * 4 - 5, c.z + dz * 4 + 5, 0, 3.4, hex("#a29d90"));
  }
}

inline const Ring QT = monuments::ring({-262.8, 27.5, -192.0, -73.5, -156.7, -57.5, -133.7, -57.3, -133.8, -76.1, -114.7, -76.2, -114.6, -92.5, -102.3, -92.5, -103.3, -77.6, -43.9, -75.6, -35.2, -85.7, 3.5, -102.3, 19.4, -93.6, 69.9, -11.7, 189.7, -11.0, 189.2, 16.3, 252.3, 16.2, 252.3, -8.9, 263.3, -6.7, 260.1, 84.5, 152.9, 82.1, 150.6, 102.3, 131.2, 102.0, 133.7, 81.3, 83.6, 81.0, 83.5, 96.5, -38.9, 95.9, -38.8, 80.4, -70.6, 80.2, -68.8, 45.9, -100.7, 45.8, -106.1, 36.5, -253.8, 37.2});   // :195
inline const Rgb QT_WALL = hex("#8e918f");   // :196
inline const Rgb QT_ROOF = hex("#878986");
inline const Rgb QT_GLASS = hex("#37474f");
inline const Rgb QT_STEP = hex("#a39e92");
constexpr double QT_STEPS_X = -110;   // :201

inline const Rgb CAL_RED = hex("#c42a1d");   // :297
inline Pt px(double x, double y) { return {(x - 440) / 28.3, (515 - y) / 28.3}; }   // :298

// :301 Catmull-Rom through the traced points
inline std::vector<Pt> smooth(const std::vector<Pt>& p, int n = 4) {
  std::vector<Pt> out;
  for (size_t i = 0; i + 1 < p.size(); i++) {
    const Pt a = p[i == 0 ? 0 : i - 1];
    const Pt b = p[i];
    const Pt c = p[i + 1];
    const Pt d = p[std::min(p.size() - 1, i + 2)];
    for (int k = 0; k < n; k++) {
      const double t = double(k) / n;
      auto f = [&](double u, double v, double w, double x) { return 0.5 * (2 * v + (w - u) * t + (2 * u - 5 * v + 4 * w - x) * t * t + (3 * v - u - 3 * w + x) * t * t * t); };
      out.push_back({f(a[0], b[0], c[0], d[0]), f(a[1], b[1], c[1], d[1])});
    }
  }
  out.push_back(p.back());
  return out;
}

// :319 A flat plate as a fan round c, in the plane z = z0, both faces.
inline void plate(MeshBuilder& q, const std::vector<Pt>& pts, const Pt& c, double z0) {
  for (size_t i = 0; i < pts.size(); i++) {
    const Pt a = pts[i];
    const Pt b = pts[(i + 1) % pts.size()];
    for (const double s : {-1.0, 1.0}) {
      q.quad({{{a[0], a[1], z0 + s * 0.06}, {b[0], b[1], z0 + s * 0.06}, {c[0], c[1], z0 + s * 0.06}, {c[0], c[1], z0 + s * 0.06}}}, {0, 0, s}, UVQ, CAL_RED, FIXED);
    }
  }
}

// :330 A strip between two polylines of the same length, in z = z0.
inline void arch(MeshBuilder& q, const std::vector<Pt>& outer, const std::vector<Pt>& inner, double z0) {
  for (size_t i = 0; i + 1 < outer.size(); i++) {
    for (const double s : {-1.0, 1.0}) {
      q.quad({{{outer[i][0], outer[i][1], z0 + s * 0.06}, {outer[i + 1][0], outer[i + 1][1], z0 + s * 0.06}, {inner[i + 1][0], inner[i + 1][1], z0 + s * 0.06}, {inner[i][0], inner[i][1], z0 + s * 0.06}}}, {0, 0, s}, UVQ, CAL_RED, FIXED);
    }
  }
}

inline std::vector<Pt> pxs(const std::vector<Pt>& v) { std::vector<Pt> o; for (const Pt& p : v) o.push_back(px(p[0], p[1])); return o; }
}  // namespace ladefense_ts

// :141
inline void cnitVault(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, 107.7, 93.9, ladefense_ts::cnit); }

// :203
inline void quatreTemps(MeshBuilder& out, const Fit& fit) {
  using namespace ladefense_ts;
  const double sx = fit.hx > 0 ? fit.hx / 263.3 : 1;
  const double sz = fit.hz > 0 ? fit.hz / 102.3 : 1;
  auto at = [&](double x, double z) { return fit.groundAt ? fit.groundAt(x * sx, z * sz) : 0.0; };
  const double foot = at(QT_STEPS_X, 80);
  double top = foot + 13;
  for (const P2& p : QT) top = std::max(top, at(p.x, p.z) + 1);
  for (const Pt& p : std::vector<Pt>{{-200, 10}, {-100, 0}, {0, 0}, {100, 30}, {200, 40}}) top = std::max(top, at(p[0], p[1]) + 1);
  palaces::fitted(out, fit, 263.3, 102.3, [&](MeshBuilder& q) {
    const Ring r = monuments::ccw(QT);
    monuments::walls(q, r, 0, top, QT_WALL);
    capPolygonWithHoles(q, {r}, top, QT_ROOF, FIXED);
    for (size_t i = 0; i < r.size(); i++) {
      const EdgeAt e = edgeAt(r, (int)i);
      if (e.L < 8) continue;
      auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * 0.08, y, e.a.z + e.tz * u + e.nz * 0.08}; };
      q.quad({{P(0, top - 1.1), P(e.L, top - 1.1), P(e.L, top - 0.5), P(0, top - 0.5)}}, {e.nx, 0, e.nz}, UVQ, shade(QT_WALL, 0.72), FIXED);
    }
    for (const std::array<double, 3>& s : {std::array<double, 3>{-230, -110, 2}, std::array<double, 3>{-100, 60, 28}, std::array<double, 3>{70, 240, 42}}) {
      for (double x = s[0]; x < s[1]; x += 22) block(q, x, x + 16, s[2] - 3, s[2] + 3, top, top + 1.4, hex("#7e969f"));
    }
    const double X = QT_STEPS_X;
    const double w = 13;
    const double z1 = 78;
    const double z0 = 42;
    const double rise = 11.5;
    const int steps = 24;
    for (int k = 0; k < steps; k++) {
      const double z = z1 - (k * (z1 - z0)) / steps;
      block(q, X - w, X + w, z0 - 6, z, 0, foot + ((k + 1) * rise) / steps, k % 2 ? QT_STEP : shade(QT_STEP, 1.06));
    }
    for (const double s : {-1.0, 1.0}) {
      const double x0 = X + s * (w + 4);
      block(q, x0 - 4, x0 + 4, z0 - 6, z1 - 3, 0, foot + 4.2, hex("#4a5d3b"));
      block(q, x0 - 4, x0 + 4, z0 - 6, z0 + 14, foot + 4.2, foot + 9, hex("#4a5d3b"));
    }
    const double py = foot + rise;
    block(q, X - 14, X + 14, z0 - 14, z0 - 3, py, py + 6.5, QT_GLASS);
    block(q, X - 16, X + 16, z0 - 16, z0 - 0.5, py + 6.5, py + 7.2, hex("#3c4043"));
    for (const double s : {-1.0, 1.0}) block(q, X + s * 37 - 14, X + s * 37 + 14, 45.6, 46.3, foot, foot + 4.2, QT_GLASS);
  });
  signText(out, "LE D\xC3\x94ME", QT_STEPS_X * sx, foot + 11.5 + 6.85, (42 - 0.45) * sz, 0.8, {0.97, 0.97, 0.97}, 0);
}

// :259
inline void domeImax(MeshBuilder& out, const Fit& fit) {
  using namespace ladefense_ts;
  palaces::fitted(out, fit, 19, 19, [](MeshBuilder& q) {
    const Rgb glass = hex("#73aaa6");
    const Rgb bar = hex("#b9d5d0");
    const double R = 19;
    const double yc = 27 - R;
    LatheProfile prof;
    for (int k = -3; k <= 9; k++) {
      const double p = (double(k) / 9) * (PI / 2);
      prof.push_back({std::max(0.05, jsCos(p) * R), yc + jsSin(p) * R});
    }
    column_ts::lathe(q, 0, 0, prof, 36, glass);
    for (int i = 0; i < 18; i++) {
      const double a = (double(i) / 18) * PI * 2;
      for (int k = -3; k < 8; k++) {
        const double p0 = (double(k) / 9) * (PI / 2);
        const double p1 = (double(k + 1) / 9) * (PI / 2);
        auto P = [&](double p) -> V3 { return {jsSin(a) * jsCos(p) * (R + 0.06), yc + jsSin(p) * (R + 0.06), jsCos(a) * jsCos(p) * (R + 0.06)}; };
        beam(q, P(p0), P(p1), 0.09, bar);
      }
    }
    for (int k = -2; k < 9; k += 2) {
      const double p = (double(k) / 9) * (PI / 2);
      const double r = jsCos(p) * (R + 0.08);
      const double y = yc + jsSin(p) * (R + 0.08);
      column_ts::lathe(q, 0, 0, {{r, y - 0.09}, {r, y + 0.09}}, 36, bar);
    }
  });
}

// :338
inline void araigneeRouge(MeshBuilder& out, const Fit& fit) {
  using namespace ladefense_ts;
  palaces::fitted(out, fit, 12.5, 8.5, [](MeshBuilder& q) {
    const std::vector<Pt> mass = pxs({{100, 265}, {135, 310}, {240, 250}, {258, 205}, {263, 240}, {330, 210}, {395, 130}, {445, 160}, {445, 300}, {385, 420}, {345, 513}, {315, 513}, {250, 440}, {165, 420}});
    plate(q, mass, px(310, 330), 0);
    plate(q, pxs({{65, 513}, {125, 513}, {165, 420}, {100, 265}}), px(115, 420), 0);
    plate(q, pxs({{215, 515}, {255, 515}, {262, 440}, {225, 440}}), px(240, 480), 0);
    const std::vector<Pt> a1o = pxs({{430, 520}, {432, 300}, {440, 200}, {510, 90}, {570, 130}, {610, 230}, {640, 420}, {668, 517}});
    const std::vector<Pt> a1i = pxs({{462, 520}, {465, 300}, {470, 210}, {510, 160}, {545, 190}, {585, 290}, {615, 440}, {640, 515}});
    arch(q, smooth(a1o), smooth(a1i), 0);
    const std::vector<Pt> a2o = pxs({{590, 190}, {690, 140}, {760, 180}, {805, 300}, {815, 528}});
    const std::vector<Pt> a2i = pxs({{600, 240}, {690, 198}, {745, 240}, {775, 320}, {785, 528}});
    arch(q, smooth(a2o), smooth(a2i), 0);
    auto cross = [&](double x, double y0, double y1, double z0, double z1) {
      for (const double sd : {-1.0, 1.0}) {
        q.quad({{{x + sd * 0.06, y0, z0}, {x + sd * 0.06, y0, z1}, {x + sd * 0.06, y1, z1 * 0.12}, {x + sd * 0.06, y1, z0 * 0.12}}}, {sd, 0, 0}, UVQ, CAL_RED, FIXED);
      }
    };
    cross(px(445, 0)[0], 0, 8.5, -2.6, 2.6);
    cross(px(655, 0)[0], 0, 7, -3, 2.4);
    cross(px(800, 0)[0], 0, 7.5, -2.4, 4);
    cross(px(85, 0)[0], 0, 6.5, -4, 2);
    cross(px(330, 0)[0], 2.5, 10.5, -3.4, 3.4);
  });
}

// :370
inline void lePouce(MeshBuilder& out, const Fit& fit) {
  using namespace ladefense_ts;
  palaces::fitted(out, fit, 2.25, 2.25, [](MeshBuilder& q) {
    const Rgb bronze = hex("#8a6a45");
    const Rgb dark = hex("#6b5135");
    const Rgb nail = hex("#a58a62");
    block(q, -2.25, 2.25, -2.25, 2.25, 0, G + 0.2, hex("#7f7a70"));
    const std::vector<std::array<double, 4>> rows = {
      {0.2, 1.75, 1.45, 0}, {1.4, 1.8, 1.55, 0.05}, {3.0, 1.72, 1.55, 0.1}, {4.6, 1.78, 1.5, 0.12}, {5.5, 1.82, 1.48, 0.12}, {6.4, 1.7, 1.45, 0.14},
      {8.0, 1.62, 1.42, 0.25}, {9.4, 1.58, 1.38, 0.34}, {10.5, 1.46, 1.28, 0.42}, {11.2, 1.22, 1.08, 0.48}, {11.7, 0.84, 0.76, 0.52}, {12.0, 0.36, 0.34, 0.54}, {12.05, 0.03, 0.03, 0.55}};
    const int sides = 16;
    auto P = [&](double t, double y, double a, double b, double l, double k = 1) -> V3 { return {jsSin(t) * a * k, G + y, jsCos(t) * b * k + l}; };
    for (size_t k = 0; k + 1 < rows.size(); k++) {
      const double y0 = rows[k][0], a0 = rows[k][1], b0 = rows[k][2], l0 = rows[k][3];
      const double y1 = rows[k + 1][0], a1 = rows[k + 1][1], b1 = rows[k + 1][2], l1 = rows[k + 1][3];
      const Rgb c = (k == 3 || k == 4) ? dark : bronze;
      for (int i = 0; i < sides; i++) {
        const double t0 = (double(i) / sides) * PI * 2;
        const double t1 = (double(i + 1) / sides) * PI * 2;
        const double tm = (t0 + t1) / 2;
        const double ny = (a0 - a1) / std::max(0.3, y1 - y0);
        const V3 n{jsSin(tm), ny, jsCos(tm)};
        q.quad({{P(t0, y0, a0, b0, l0), P(t1, y0, a0, b0, l0), P(t1, y1, a1, b1, l1), P(t0, y1, a1, b1, l1)}}, n, UVQ, c, FIXED);
        const double off = std::fabs(tm - PI);
        if (k >= 6 && k <= 9 && off < 0.95) q.quad({{P(t0, y0, a0, b0, l0, 1.015), P(t1, y0, a0, b0, l0, 1.015), P(t1, y1, a1, b1, l1, 1.015), P(t0, y1, a1, b1, l1, 1.015)}}, n, UVQ, nail, FIXED);
      }
    }
    for (const double y : {4.75, 5.15, 5.55}) column_ts::lathe(q, 0, 0.12, {{1.85, G + y}, {1.87, G + y + 0.1}}, 16, shade(dark, 0.8));
  });
}

}  // namespace geo
