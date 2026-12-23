// landmarks/sf/salesforce-tower.ts — Salesforce Tower. Line-by-line; `// salesforce-tower.ts:N`.
#pragma once
#include "kit.hpp"
#include "tower.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace salesforce {
constexpr Rgb GLASS{0.5, 0.62, 0.74}, FIN{0.86, 0.88, 0.9}, CROWN{0.74, 0.8, 0.86}, SLOT{0.62, 0.68, 0.76};  // :19-22
constexpr double TOP = 326, GLASS_TOP = 268;
TUNE(double, SHADE_HIGH, 0.3);   // (port) the white sunshade at each floor, m

// :28 The half-width at height y: a slight straight taper, then the curve closing over the top.
inline double half(double y, double base) {
  const double straight = base - (base * 0.1 * std::min(y, 190.0)) / 190;
  if (y <= 190) return straight;
  const double t = std::min(1.0, (y - 190) / (TOP - 190));
  return straight * std::pow(std::max(0.0, 1 - std::pow(t, 2.4) * 0.92), 0.5);
}

// :38 A point on the rounded-square plan: angle a, half-width w (a superellipse, n = 4 at the corners).
inline std::array<double, 2> plan(double a, double w) {
  const double c = jsCos(a);
  const double s = jsSin(a);
  const double n = 4;
  const double k = w / std::pow(std::pow(std::fabs(c), n) + std::pow(std::fabs(s), n), 1 / n);
  return {c * k, s * k};
}
}  // namespace salesforce

// :46
inline void salesforceTower(MeshBuilder& out, const Fit& fit) {
  using namespace salesforce;
  const double base = std::min(27.0, std::max(20.0, std::min(fit.hx, fit.hz)));
  const int sides = 48;
  const double floor = 4.35;
  auto ring = [&](double y) {
    const double w = half(y, base);
    std::vector<V3> pts;
    for (int i = 0; i < sides; i++) { const auto xz = plan(((double)i / sides) * M_PI * 2, w); pts.push_back({xz[0], y, xz[1]}); }
    return pts;
  };
  auto band = [&](double y0, double y1, const Rgb& c, int every = 1, const Rgb* alt = nullptr) {
    const auto a = ring(y0);
    const auto b = ring(y1);
    for (int i = 0; i < sides; i++) {
      const int j = (i + 1) % sides;
      const double mx = (a[i][0] + a[j][0]) / 2;
      const double mz = (a[i][2] + a[j][2]) / 2;
      const double l = jsOr1(jsHypot({mx, mz}));
      const Rgb& col = alt && i % every == 0 ? *alt : c;
      out.quad({{a[i], a[j], b[j], b[i]}}, {mx / l, 0.1, mz / l}, UVQ, col, 0);
    }
  };
  // (port) glass: panes, frames and rooms by the shader (tower.hpp glassCode); a storey's sunshade stands out from it
  auto glazed = [&](double y0, double y1, bool lobby) {
    const auto a = ring(y0), b = ring(y1); const V2 k = glassCode(FIN, lobby);
    for (int i = 0; i < sides; i++) { const int j = (i + 1) % sides; const V3 n = {(a[i][0] + a[j][0]) / 2, 0, (a[i][2] + a[j][2]) / 2}; const double ex = a[j][0] - a[i][0], ez = a[j][2] - a[i][2], l = jsOr1(jsHypot({ex, ez})), nx = ez / l, nz = -ex / l, s = nx * n[0] + nz * n[2] < 0 ? -1 : 1, nb = jsMax(1, jsRound(l / 1.5));
      out.quad({{a[i], a[j], b[j], b[i]}}, {nx * s, 0, nz * s}, {{{k[0], k[1]}, {k[0] + nb, k[1]}, {k[0] + nb, k[1] + 1}, {k[0], k[1] + 1}}}, {0.42, 0.55, 0.68}, surfaceTag("glass")); }
  };
  if (TOWER_SHEETS) {
    glazed(0, 6, true); glazed(6, 12, true);
    for (double y = 12; y < GLASS_TOP; y += floor) { glazed(y, y + floor - SHADE_HIGH, false); band(y + floor - SHADE_HIGH, y + floor, FIN); }
  } else band(0, 12, {0.3, 0.36, 0.42});                                          // :66
  const Rgb altGlass{0.62, 0.72, 0.8};
  if (!TOWER_SHEETS) for (double y = 12; y < GLASS_TOP; y += floor) {
    band(y, y + floor - 0.7, GLASS, 2, &altGlass);
    band(y + floor - 0.7, y + floor, FIN);
  }
  for (double y = GLASS_TOP; y < TOP - 2; y += 3) band(y, std::min(TOP - 2, y + 3), CROWN, 3, &SLOT);
  const auto top = ring(TOP - 2);                                          // :77
  for (int i = 0; i < sides; i++) {
    const int j = (i + 1) % sides;
    out.quad({{top[i], top[j], {0, TOP, 0}, {0, TOP, 0}}}, {0, 1, 0}, UVQ, CROWN, 0);
  }
}

}  // namespace geo
