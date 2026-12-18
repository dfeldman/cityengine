// lmF4 (p): paris/venues/accor-arena.ts. Line-by-line; `// accor-arena.ts:N`. The ACCOR ARENA `signText` is a documented no-op.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "jsnum.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_venues_bowl.hpp"
#include "signage.hpp"

namespace geo {
namespace lmf4 {
namespace accor_ts {
using bowl_ts::quadN;
using bowl_ts::groundMid;
inline const Rgb LAWN = {0.27, 0.43, 0.18};  // :9
inline const Rgb LAWN2 = {0.29, 0.46, 0.2};
inline const Rgb CONC = {0.72, 0.71, 0.68};
inline const Rgb GLASS = {0.18, 0.22, 0.25};
inline const Rgb GLASS_LT = {0.36, 0.44, 0.48};
inline const Rgb FRAME = {0.34, 0.37, 0.37};
inline const Rgb ROOF = {0.5, 0.52, 0.52};
inline const Rgb STONE = {0.78, 0.76, 0.71};

// accor-arena.ts:19
inline Ring oct(double hx, double hz, double c) {
  return {{hx, -hz + c}, {hx, hz - c}, {hx - c, hz}, {-hx + c, hz}, {-hx, hz - c}, {-hx, -hz + c}, {-hx + c, -hz}, {hx - c, -hz}};
}
// accor-arena.ts:24
inline void frustum(MeshBuilder& out, const Ring& a, double ya, const Ring& b, double yb, const std::function<Rgb(int, int)>& c, int split = 1, double tag = 0) {
  for (size_t i = 0; i < a.size(); i++) {
    const size_t j = (i + 1) % a.size();
    const double mx = (a[i].x + a[j].x) / 2;
    const double mz = (a[i].z + a[j].z) / 2;
    const double l = jsOr1(jsHypot({mx, mz}));
    for (int s = 0; s < split; s++) {
      const double f0 = (double)s / split;
      const double f1 = (double)(s + 1) / split;
      auto L = [](const P2& p, const P2& q, double f) -> P2 { return {p.x + (q.x - p.x) * f, p.z + (q.z - p.z) * f}; };
      const P2 a0 = L(a[i], a[j], f0);
      const P2 a1 = L(a[i], a[j], f1);
      const P2 b0 = L(b[i], b[j], f0);
      const P2 b1 = L(b[i], b[j], f1);
      quadN(out, {{{a0.x, ya, a0.z}, {a1.x, ya, a1.z}, {b1.x, yb, b1.z}, {b0.x, yb, b0.z}}}, {mx / l, 0.3, mz / l}, c((int)i, s), tag);
    }
  }
}
// accor-arena.ts:46
inline void cap(MeshBuilder& out, const Ring& r, double y, const Rgb& c, double tag = 0) {
  for (size_t i = 0; i < r.size(); i++) {
    const size_t j = (i + 1) % r.size();
    quadN(out, {{{0, y, 0}, {r[i].x, y, r[i].z}, {r[j].x, y, r[j].z}, {0, y, 0}}}, {0, 1, 0}, c, tag);
  }
}

// accor-arena.ts:53
inline void accorArena(MeshBuilder& out, const Fit& fit) {
  const double conc = surfaceTag("concrete");
  const double glass = surfaceTag("glass");
  const double metal = surfaceTag("metal");
  const double hx = std::min(std::max(fit.hx, 40.0), 95.0);
  const double hz = std::min(std::max(fit.hz, 45.0), 105.0);
  const double g = groundMid(fit);
  const double k = std::min(hx / 84, hz / 98);
  const double H = 20 * k;
  const double ch = 0.34 * std::min(hx, hz);
  const Ring foot = oct(hx, hz, ch);
  const double inset = H * 0.95;
  const Ring top = oct(hx - inset, hz - inset, ch * 0.72);
  auto K = [](const Rgb& c) { return [c](int, int) { return c; }; };

  frustum(out, foot, g - 0.5, top, g + H, [](int e, int s) { return ((s + e) % 2) ? LAWN : LAWN2; }, 6);
  frustum(out, oct(hx + 0.6, hz + 0.6, ch + 0.25), g - 0.5, oct(hx + 0.6, hz + 0.6, ch + 0.25), g + 0.9, K(CONC), 1, conc);
  cap(out, oct(hx + 0.6, hz + 0.6, ch + 0.25), g + 0.9, CONC, conc);

  const Ring t1 = oct(hx - inset - 1.5, hz - inset - 1.5, ch * 0.7);
  frustum(out, top, g + H, t1, g + H + 0.6, K(CONC), 1, conc);
  const double yG = g + H + 0.6;
  const double yG1 = yG + 3.6 * k;
  frustum(out, t1, yG, t1, yG1, K(GLASS), 1, glass);
  const Ring t2 = oct(hx - inset - 13 * k, hz - inset - 13 * k, ch * 0.5);
  const double yR = yG1 + 7 * k;
  frustum(out, t1, yG1, t2, yR, [](int, int s) { return (s % 2) ? GLASS_LT : GLASS; }, 4, glass);
  cap(out, t2, yR, ROOF, metal);
  for (size_t i = 0; i < t1.size(); i++) {
    const size_t j = (i + 1) % t1.size();
    const double n = std::max(2.0, jsRound(jsHypot({t1[j].x - t1[i].x, t1[j].z - t1[i].z}) / 9));
    for (int s = 0; s <= (int)n; s++) {
      const double f = s / n;
      const V3 p = {t1[i].x + (t1[j].x - t1[i].x) * f, yG1, t1[i].z + (t1[j].z - t1[i].z) * f};
      const V3 q = {t2[i].x + (t2[j].x - t2[i].x) * f, yR, t2[i].z + (t2[j].z - t2[i].z) * f};
      auto mid = [&](double u) -> V3 { return {p[0] + (q[0] - p[0]) * u, p[1] + (q[1] - p[1]) * u + 0.35, p[2] + (q[2] - p[2]) * u}; };
      strut(out, mid(0), mid(1), 0.5, 0.5, FRAME, metal, false);
      if (s < (int)n) {
        const double f2 = (s + 1) / n;
        const V3 q2 = {t2[i].x + (t2[j].x - t2[i].x) * f2, yR + 0.35, t2[i].z + (t2[j].z - t2[i].z) * f2};
        strut(out, mid(0), q2, 0.3, 0.3, FRAME, metal, false);
      }
    }
    for (const double u : {0.33, 0.66}) {
      auto P = [&](const Ring& r, double y, const Ring& w, double y2) -> V3 { return {r[i].x + (w[i].x - r[i].x) * u, y + (y2 - y) * u + 0.35, r[i].z + (w[i].z - r[i].z) * u}; };
      auto Q = [&](const Ring& r, double y, const Ring& w, double y2) -> V3 { return {r[j].x + (w[j].x - r[j].x) * u, y + (y2 - y) * u + 0.35, r[j].z + (w[j].z - r[j].z) * u}; };
      strut(out, P(t1, yG1, t2, yR), Q(t1, yG1, t2, yR), 0.35, 0.35, FRAME, metal, false);
    }
  }
  frustum(out, t2, yR, t2, yR + 1.2, K(FRAME), 1, metal);
  for (const double sx : {-1.0, 1.0}) box(out, sx * (hx - inset - 30 * k) * 0.5, yR + 1.6, 0, 3, 0.4, (hz - inset - 20 * k) * 0.7, FRAME, metal);

  for (const int ci : {1, 3, 5, 7}) {
    const P2 a = top[ci];
    const P2 b = top[(ci + 1) % 8];
    const double cx = (a.x + b.x) / 2;
    const double cz = (a.z + b.z) / 2;
    const double l = jsOr1(jsHypot({cx, cz}));
    const double ux = cx / l;
    const double uz = cz / l;
    const double px = cx - ux * 2;
    const double pz = cz - uz * 2;
    const double w0 = 8 * k;
    const double w1 = 5 * k;
    const double y0 = g + H * 0.55;
    const double y1 = yR + 6 * k;
    auto C = [&](double w, double y, double s, double t) -> V3 { return {px + (s * ux - t * uz) * w, y, pz + (s * uz + t * ux) * w}; };
    const double faces[4][4] = {{1, -1, 1, 1}, {1, 1, -1, 1}, {-1, 1, -1, -1}, {-1, -1, 1, -1}};
    for (const auto& fc : faces) {
      const double s0 = fc[0], t0 = fc[1], s1 = fc[2], t1_ = fc[3];
      const double nx = (s0 + s1) / 2;
      const double nt = (t0 + t1_) / 2;
      quadN(out, {{C(w0, y0, s0, t0), C(w0, y0, s1, t1_), C(w1, y1, s1, t1_), C(w1, y1, s0, t0)}}, {nx * ux - nt * uz, 0.1, nx * uz + nt * ux}, CONC, conc);
    }
    quadN(out, {{C(w1, y1, 1, -1), C(w1, y1, 1, 1), C(w1, y1, -1, 1), C(w1, y1, -1, -1)}}, {0, 1, 0}, CONC, conc);
  }

  const double hw = 0.42 * hx;
  const double zf = -hz - 10 * k;
  const double hh = 9 * k;
  box(out, 0, g + hh / 2 - 0.25, zf + 6 * k, hw, hh / 2 + 0.25, 6 * k, GLASS, glass);
  for (int i = 0; i <= 16; i++) box(out, -hw + (2 * hw * i) / 16, g + hh / 2, zf - 0.05, 0.12, hh / 2, 0.12, STONE, metal);
  box(out, 0, g + hh + 0.4, zf + 5 * k, hw + 2, 0.4, 7 * k, STONE, conc);
  signText(out, "ACCOR ARENA", 0, g + hh + 2.2, zf - 2 * k - 0.1, 2.2 * k, Rgb{0.95, 0.95, 0.93}, M_PI);  // accor-arena.ts:160

  const double px0 = hx - 2;
  const double px1 = hx + 18 * k;
  box(out, (px0 + px1) / 2, g + 3, 0, (px1 - px0) / 2, 3.5, hz - ch, CONC, conc);
  quadN(out, {{{px0, g + 6.55, -(hz - ch) + 2}, {px1 - 2, g + 6.55, -(hz - ch) + 2}, {px1 - 2, g + 6.55, hz - ch - 2}, {px0, g + 6.55, hz - ch - 2}}}, {0, 1, 0}, LAWN);
  for (int i = 0; i < 10; i++) box(out, px1 + 0.05, g + 2, -(hz - ch) + ((2 * (hz - ch)) * (i + 0.5)) / 10, 0.05, 1.6, 3, GLASS, glass);
}
}  // namespace accor_ts
}  // namespace lmf4
}  // namespace geo
