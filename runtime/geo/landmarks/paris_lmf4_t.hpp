// lmF4 (t): paris/minor/auteuil.ts (auteuilGrounds). Line-by-line; `// auteuil.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"

namespace geo {
namespace lmf4 {
namespace auteuil_ts {
constexpr double LAT = 48.8504, LON = 2.2559;  // :6
inline P2 PX(double px, double py) { return {(2.25317 + (px / 1000) * 0.00546 - LON) * 73270, (48.852197 - (py / 1000) * 0.003594 - LAT) * 111320}; }

// auteuil.ts:9
inline void patch(MeshBuilder& out, const P2& a, const P2& b, const P2& c, const P2& d, double y, const Rgb& col, double step = 18, double tag = 0) {
  const double nu = std::max(1.0, std::ceil(std::max(jsHypot({b.x - a.x, b.z - a.z}), jsHypot({c.x - d.x, c.z - d.z})) / step));
  const double nv = std::max(1.0, std::ceil(std::max(jsHypot({d.x - a.x, d.z - a.z}), jsHypot({c.x - b.x, c.z - b.z})) / step));
  auto P = [&](int i, int j) -> V3 {
    const double u = i / nu, v = j / nv;
    const P2 l = {a.x + (d.x - a.x) * v, a.z + (d.z - a.z) * v};
    const P2 r = {b.x + (c.x - b.x) * v, b.z + (c.z - b.z) * v};
    return {l.x + (r.x - l.x) * u, y, l.z + (r.z - l.z) * u};
  };
  for (int i = 0; i < (int)nu; i++) for (int j = 0; j < (int)nv; j++) out.quad({{P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1)}}, {0, 1, 0}, UVQ, col, tag);
}

using Lines = std::function<void(double, double, double, double)>;
// auteuil.ts:22
inline Lines pitchLines(MeshBuilder& out, const std::array<P2, 4>& q, double y) {
  auto at = [q](double u, double v) -> P2 {
    const P2 l = {q[0].x + (q[3].x - q[0].x) * v, q[0].z + (q[3].z - q[0].z) * v};
    const P2 r = {q[1].x + (q[2].x - q[1].x) * v, q[1].z + (q[2].z - q[1].z) * v};
    return {l.x + (r.x - l.x) * u, l.z + (r.z - l.z) * u};
  };
  const Rgb white = hex("#e8e8e2");
  return [&out, at, white, y](double u0, double v0, double u1, double v1) {
    const double w = 0.3;
    const P2 a = at(u0, v0), b = at(u1, v1);
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    const double nx = (-(b.z - a.z) / L) * w / 2, nz = ((b.x - a.x) / L) * w / 2;
    patch(out, {a.x + nx, a.z + nz}, {b.x + nx, b.z + nz}, {b.x - nx, b.z - nz}, {a.x - nx, a.z - nz}, y, white, 30);
  };
}

// auteuil.ts:38
inline void auteuilGrounds(MeshBuilder& out, const Fit&) {
  const double y = 0.1;
  const double ip[15][2] = {{228, 615}, {226, 690}, {255, 765}, {300, 825}, {370, 860}, {450, 870}, {525, 845}, {590, 770}, {650, 680}, {705, 575}, {755, 455}, {790, 340}, {815, 220}, {825, 100}, {822, 40}};
  std::vector<P2> inner;
  for (const auto& p : ip) inner.push_back(PX(p[0], p[1]));
  const Rgb turf = hex("#55803f"), turf2 = hex("#4c7739");
  const double lane = 46;
  std::vector<P2> normals;
  for (size_t i = 0; i < inner.size(); i++) {
    const P2 q = inner[std::max<int>(0, (int)i - 1)], r = inner[std::min<size_t>(inner.size() - 1, i + 1)];
    const double L = jsOr1(jsHypot({r.x - q.x, r.z - q.z}));
    normals.push_back({(-(r.z - q.z) / L), ((r.x - q.x) / L)});
  }
  for (size_t i = 0; i + 1 < inner.size(); i++) {
    const P2 a = inner[i], b = inner[i + 1], na = normals[i], nb = normals[i + 1];
    auto O = [](const P2& p, const P2& n, double d) -> P2 { return {p.x - n.x * d, p.z - n.z * d}; };
    for (int k = 0; k < 3; k++) {
      const double d0 = 3 + (lane * k) / 3, d1 = 3 + (lane * (k + 1)) / 3;
      patch(out, O(a, na, d0), O(b, nb, d0), O(b, nb, d1), O(a, na, d1), y, k % 2 ? turf : turf2, 22);
    }
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double n = std::max(1.0, jsRound(L / 10));
    const Rgb rail = hex("#e9e9e4");
    const P2 pa = O(a, na, 3), pb = O(b, nb, 3);
    for (int j = 0; j < (int)n; j++) {
      const double u0 = j / n, u1 = (j + 1) / n;
      const P2 s = {pa.x + (pb.x - pa.x) * u0, pa.z + (pb.z - pa.z) * u0}, e = {pa.x + (pb.x - pa.x) * u1, pa.z + (pb.z - pa.z) * u1};
      out.quad({{{s.x, 0.95, s.z}, {e.x, 0.95, e.z}, {e.x, 1.1, e.z}, {s.x, 1.1, s.z}}}, {(e.z - s.z), 0, -(e.x - s.x)}, UVQ, rail, 0);
      out.quad({{{s.x, 0.95, s.z}, {e.x, 0.95, e.z}, {e.x, 1.1, e.z}, {s.x, 1.1, s.z}}}, {-(e.z - s.z), 0, (e.x - s.x)}, UVQ, rail, 0);
      for (const double sg : {-1.0, 1.0}) out.quad({{{s.x - 0.05, 0, s.z}, {s.x + 0.05, 0, s.z}, {s.x + 0.05, 1.05, s.z}, {s.x - 0.05, 1.05, s.z}}}, {0, 0, sg}, UVQ, shade(rail, 0.94), 0);
    }
  }

  const double yp = y + 0.03, yl = y + 0.12;
  const std::array<P2, 4> R = {{{-64, -131.8}, {8.5, -122.7}, {-7.4, 3.2}, {-79.9, -5.9}}};
  patch(out, R[0], R[1], R[2], R[3], yp, hex("#2c5237"), 22, surfaceTag("foliage"));
  const Lines r = pitchLines(out, R, yl);
  const double m = 0.055;
  const double t = 0.05;
  r(m, t, 1 - m, t); r(m, 1 - t, 1 - m, 1 - t); r(m, t, m, 1 - t); r(1 - m, t, 1 - m, 1 - t);
  for (const double v : {t + 0.09, 0.5 - 0.09, 0.5, 0.5 + 0.09, 1 - t - 0.09, t + 0.05, 1 - t - 0.05}) {
    if (v == 0.5 || v == t + 0.09 || v == 1 - t - 0.09) r(m, v, 1 - m, v);
    else for (int k = 0; k < 8; k++) { const double u = m + ((1 - 2 * m) * (k + 0.25)) / 8; r(u, v, u + 0.05, v); }
  }
  for (const double v : {t, 1 - t}) {
    auto p = [&](double u) -> P2 {
      const P2 l = {R[0].x + (R[3].x - R[0].x) * v, R[0].z + (R[3].z - R[0].z) * v};
      const P2 rr = {R[1].x + (R[2].x - R[1].x) * v, R[1].z + (R[2].z - R[1].z) * v};
      return {l.x + (rr.x - l.x) * u, l.z + (rr.z - l.z) * u};
    };
    const P2 a = p(0.462), b = p(0.538);
    const Rgb post = hex("#ededec");
    for (const P2& c : {a, b}) for (const double s : {-1.0, 1.0}) {
      out.quad({{{c.x - 0.09, 0, c.z}, {c.x + 0.09, 0, c.z}, {c.x + 0.09, 13, c.z}, {c.x - 0.09, 13, c.z}}}, {0, 0, s}, UVQ, post, 0);
      out.quad({{{c.x, 0, c.z - 0.09}, {c.x, 0, c.z + 0.09}, {c.x, 13, c.z + 0.09}, {c.x, 13, c.z - 0.09}}}, {s, 0, 0}, UVQ, post, 0);
    }
    for (const double s : {-1.0, 1.0}) out.quad({{{a.x, 3, a.z}, {b.x, 3, b.z}, {b.x, 3.16, b.z}, {a.x, 3.16, a.z}}}, {s * (b.z - a.z), 0, -s * (b.x - a.x)}, UVQ, post, 0);
  }

  const std::array<P2, 4> S = {{{18.3, 39.5}, {85.2, 27.6}, {103.7, 131}, {36.7, 142.9}}};
  const double cx = (S[0].x + S[1].x + S[2].x + S[3].x) / 4, cz = (S[0].z + S[1].z + S[2].z + S[3].z) / 4;
  const P2 ax = {(S[3].x - S[0].x) / jsHypot({S[3].x - S[0].x, S[3].z - S[0].z}), (S[3].z - S[0].z) / jsHypot({S[3].x - S[0].x, S[3].z - S[0].z})};
  const P2 ac = {ax.z, -ax.x};
  const Rgb TEAL = hex("#4d8a86"), TEAL2 = hex("#568f8c");
  auto T = [&](double along, double across) -> P2 { return {cx + ax.x * along + ac.x * across, cz + ax.z * along + ac.z * across}; };
  const double halfS = 52.6, rIn = 36.2, rOut = 44;
  for (const double s : {-1.0, 1.0}) {
    patch(out, T(-halfS, s * rIn), T(halfS, s * rIn), T(halfS, s * rOut), T(-halfS, s * rOut), yp, TEAL, 18);
    for (int k = 1; k < 4; k++) {
      const double d = rIn + ((rOut - rIn) * k) / 4;
      patch(out, T(-halfS, s * (d - 0.06)), T(halfS, s * (d - 0.06)), T(halfS, s * (d + 0.06)), T(-halfS, s * (d + 0.06)), yl, hex("#d7e0dc"), 30);
    }
  }
  const int arcN = 16;
  for (const double e : {-1.0, 1.0}) {
    for (int i = 0; i < arcN; i++) {
      const double a0 = (((double)i / arcN) - 0.5) * M_PI, a1 = ((((double)i + 1) / arcN) - 0.5) * M_PI;
      auto P = [&](double a, double r0) -> P2 { return T(e * (halfS + jsCos(a) * r0), jsSin(a) * r0); };
      patch(out, P(a0, rIn), P(a1, rIn), P(a1, rOut), P(a0, rOut), yp, TEAL, 30);
      patch(out, T(e * halfS, jsSin(a0) * rIn), T(e * halfS, jsSin(a1) * rIn), P(a1, rIn), P(a0, rIn), yp, TEAL2, 30);
      for (int k = 1; k < 4; k++) {
        const double d = rIn + ((rOut - rIn) * k) / 4;
        patch(out, P(a0, d - 0.06), P(a1, d - 0.06), P(a1, d + 0.06), P(a0, d + 0.06), yl, hex("#d7e0dc"), 30);
      }
    }
  }
  patch(out, T(-52.5, -34), T(52.5, -34), T(52.5, 34), T(-52.5, 34), yl - 0.05, hex("#36633c"), 22, surfaceTag("foliage"));
  auto line = [&](double a0, double c0, double a1, double c1) {
    const P2 a = T(a0, c0), b = T(a1, c1);
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    const double nx = (-(b.z - a.z) / L) * 0.07, nz = ((b.x - a.x) / L) * 0.07;
    patch(out, {a.x + nx, a.z + nz}, {b.x + nx, b.z + nz}, {b.x - nx, b.z - nz}, {a.x - nx, a.z - nz}, yl + 0.05, hex("#e8e8e2"), 40);
  };
  line(-52.5, -34, 52.5, -34); line(-52.5, 34, 52.5, 34); line(-52.5, -34, -52.5, 34); line(52.5, -34, 52.5, 34); line(0, -34, 0, 34);
  for (const double e : {-1.0, 1.0}) {
    const double g = e * 52.5, h = e * 36;
    line(g, -20.15, h, -20.15); line(g, 20.15, h, 20.15); line(h, -20.15, h, 20.15);
    line(g, -9.15, e * 47, -9.15); line(g, 9.15, e * 47, 9.15); line(e * 47, -9.15, e * 47, 9.15);
    const P2 a = T(g, -3.66), b = T(g, 3.66);
    for (const P2& c : {a, b}) for (const double s : {-1.0, 1.0}) out.quad({{{c.x - 0.07, 0, c.z}, {c.x + 0.07, 0, c.z}, {c.x + 0.07, 2.44, c.z}, {c.x - 0.07, 2.44, c.z}}}, {0, 0, s}, UVQ, hex("#efefef"), 0);
    for (const double s : {-1.0, 1.0}) out.quad({{{a.x, 2.34, a.z}, {b.x, 2.34, b.z}, {b.x, 2.46, b.z}, {a.x, 2.46, a.z}}}, {s * (b.z - a.z), 0, -s * (b.x - a.x)}, UVQ, hex("#efefef"), 0);
  }
  for (int i = 0; i < 20; i++) {
    const double a0 = ((double)i / 20) * M_PI * 2, a1 = ((double)(i + 1) / 20) * M_PI * 2;
    line(jsCos(a0) * 9.15, jsSin(a0) * 9.15, jsCos(a1) * 9.15, jsSin(a1) * 9.15);
  }
}
}  // namespace auteuil_ts
}  // namespace lmf4
}  // namespace geo
