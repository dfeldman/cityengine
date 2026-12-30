// landmarks/paris/pompidou.ts — the Centre Pompidou. Line-by-line; `// pompidou.ts:N`.
#pragma once
#include "kit.hpp"

namespace geo {

inline void pompidou(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx, hz = fit.hz;
  const double h = std::min(fit.height, 42.0);
  const Rgb white{0.93, 0.93, 0.92}, cast{0.78, 0.79, 0.8}, glass{0.46, 0.55, 0.62}, tube{0.72, 0.8, 0.84}, red{0.78, 0.14, 0.1};
  const double bays = std::max(4.0, jsRound((2 * hx) / 12.8));
  const double bay = (2 * hx) / bays;
  const int floors = 6;
  const double fh = h / floors;
  const double inner = hz - 3.2;
  box(out, 0, h / 2, 0, hx - 1.2, h / 2, inner - 1.2, glass, FIXED);                       // :33
  box(out, 0, h + 0.3, 0, hx - 1.2, 0.3, inner - 1.2, cast, FIXED);
  for (double s : {-1.0, 1.0}) {
    for (int i = 0; i <= bays; i++) {
      const double x = -hx + i * bay;
      prism(out, x, s * inner, 0, h + 0.8, 0.45, 10, white);
      prism(out, x, s * hz, 0, h, 0.16, 6, white);
      for (int f = 1; f <= floors; f++) {
        const double y = f * fh;
        beam(out, {x, y - 0.2, s * (inner - 1.4)}, {x, y - 0.35, s * (hz + 0.2)}, 0.28, cast, 0.45);
        beam(out, {x, y - 1.6, s * inner}, {x, y - 0.5, s * (hz - 0.6)}, 0.12, cast);
      }
    }
    for (int f = 0; f <= floors; f++) beam(out, {-hx, f * fh, s * hz}, {hx, f * fh, s * hz}, 0.14, white, 0.22);   // :47
    for (int i = 0; i < bays; i++) {
      const double x0 = -hx + i * bay;
      const double x1 = x0 + bay;
      for (int f = 0; f < floors; f++) {
        const double y0 = f * fh;
        const double y1 = y0 + fh;
        beam(out, {x0, y0, s * (hz + 0.1)}, {x1, y1, s * (hz + 0.1)}, 0.06, white);
        beam(out, {x1, y0, s * (hz + 0.1)}, {x0, y1, s * (hz + 0.1)}, 0.06, white);
      }
    }
  }
  for (double s : {-1.0, 1.0}) {                                                           // :60
    for (double z = -inner; z <= inner + 0.01; z += (2 * inner) / 4) prism(out, s * hx, z, 0, h, 0.35, 8, white);
    for (int f = 0; f <= floors; f++) box(out, s * hx, f * fh, 0, 0.25, 0.2, inner, white, FIXED);
  }
  const double zf = -hz - 2.2;                                                             // :66
  double x = -hx + bay * 0.6;
  double y = 1;
  const double flight = bay * 1.9;
  std::vector<V3> pts{{x, y, zf}};
  for (int f = 1; f < floors && x + flight < hx - 4; f++) {
    x += flight;
    y = f * fh + 1;
    pts.push_back({x, y, zf});
    x += 3.5;
    pts.push_back({x, y, zf});
  }
  pts.push_back({hx - 3, y, zf});
  for (size_t i = 1; i < pts.size(); i++) {
    beam(out, pts[i - 1], pts[i], 1.25, tube, 1.5);
    auto lo = [](const V3& p) -> V3 { return {p[0], p[1] - 1.6, p[2] - 1.26}; };
    beam(out, lo(pts[i - 1]), lo(pts[i]), 0.08, red, 0.12);
  }
  for (const V3& p : pts) beam(out, {p[0], p[1] - 1.5, zf}, {p[0], p[1] - 1.5, -hz + 0.2}, 0.15, white);
  const Rgb ducts[6] = {{0.12, 0.32, 0.72}, {0.12, 0.55, 0.3}, {0.9, 0.78, 0.15}, {0.12, 0.32, 0.72}, {0.12, 0.55, 0.3}, {0.78, 0.14, 0.1}};   // :88
  for (int i = 0; i < 20; i++) {
    const double xd = -hx + 4 + (i * (2 * hx - 8)) / 19;
    prism(out, xd, hz + 1.8, 0, h + 1.5, i % 3 == 0 ? 0.95 : 0.55, 10, ducts[i % 6]);
  }
  for (int f = 1; f < floors; f += 2) beam(out, {-hx + 2, f * fh + 2, hz + 2.8}, {hx - 2, f * fh + 2, hz + 2.8}, 0.4, ducts[f % 3]);
  for (int i = 0; i < 6; i++) {                                                            // :95
    const double xr = -hx * 0.7 + (i * hx * 1.4) / 5;
    box(out, xr, h + 1.8, -inner * 0.3, 2.8, 1.5, 3.2, {0.12, 0.32, 0.72}, FIXED);
    box(out, xr, h + 1.0, inner * 0.4, 0.45, 0.45, inner * 0.3, {0.12, 0.55, 0.3}, FIXED);
  }
  block(out, -hx - 4, hx + 4, -hz - 1, -inner + 1, 0, 0.55, {0.62, 0.59, 0.54});          // :102
  for (int k = 0; k < 6; k++) {
    const double z0 = -hz - 1 - k * 7.5;
    block(out, -hx - 4, hx + 4, z0 - 7.5, z0, 0, 0.55 + k * 0.22, k % 2 ? Rgb{0.6, 0.57, 0.52} : Rgb{0.62, 0.59, 0.54});
  }
  for (double t : {-0.55, -0.1, 0.35}) {                                                   // :107
    const double xt = hx * t;
    const double zt = -hz - 16;
    prism(out, xt, zt, 0.5, 3.9, 0.55, 12, white);
    prism(out, xt, zt, 3.9, 5.3, 0.6, 12, white, FIXED, 1.5);
    prism(out, xt, zt, 5.3, 5.5, 1.5, 12, {0.25, 0.25, 0.27}, FIXED, 1.4);
  }
}

}  // namespace geo
