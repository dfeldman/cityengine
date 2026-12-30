// landmarks/sf/transamerica.ts — the Transamerica Pyramid. Line-by-line; `// transamerica.ts:N`.
#pragma once
#include "golden_gate.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace transamerica {
constexpr Rgb WHITE{0.9, 0.89, 0.86}, WINDOW{0.22, 0.25, 0.3}, SHADOW{0.72, 0.71, 0.69};  // :17-19

// :22 A square frustum's four trapezoid faces between half-widths a (at y0) and b (at y1).
inline void frustum(MeshBuilder& out, double y0, double y1, double a, double b, const Rgb& c, std::initializer_list<int> faces = {0, 1, 2, 3}) {
  const double slope = (a - b) / std::max(0.01, y1 - y0);
  for (int f : faces) {
    const double ang = (f * M_PI) / 2;
    const double cs = jsCos(ang);
    const double sn = jsSin(ang);
    auto P = [&](double x, double y, double z) -> V3 { return {x * cs + z * sn, y, -x * sn + z * cs}; };
    const V3 n = P(0, slope, 1);
    out.quad({{P(-a, y0, a), P(a, y0, a), P(b, y1, b), P(-b, y1, b)}}, n, UVQ, c, 0);
  }
}
}  // namespace transamerica

// :36
inline void transamericaPyramid(MeshBuilder& out, const Fit& fit) {
  using namespace transamerica;
  const double base = std::min(28.0, std::max(20.0, std::min(fit.hx, fit.hz)));
  const double roofY = 212;
  const double topHalf = 6.5;
  auto halfAt = [&](double y) { return base + (topHalf - base) * (y / roofY); };
  const int floors = 48;
  const double legTop = 16;
  for (int f = 0; f < 4; f++) {
    const double ang = (f * M_PI) / 2;
    auto P = [&](double x, double y, double z) -> V3 { return {x * jsCos(ang) + z * jsSin(ang), y, -x * jsSin(ang) + z * jsCos(ang)}; };
    const int n = 5;
    for (int i = 0; i <= n; i++) {
      const double x = -base + (2 * base * i) / n;
      const double w = halfAt(legTop);
      if (i < n) gg::beam(out, P(x, 0, base), P(-w + (2 * w * (i + 0.5)) / n, legTop, w), 1.2, 1.2, WHITE);
      if (i > 0) gg::beam(out, P(x, 0, base), P(-w + (2 * w * (i - 0.5)) / n, legTop, w), 1.2, 1.2, WHITE);
    }
  }
  box(out, 0, 6, 0, base - 5, 6, base - 5, {0.3, 0.33, 0.36}, 0);          // :55
  for (int i = 0; i < floors; i++) {
    const double y0 = legTop + ((roofY - legTop) * i) / floors;
    const double y1 = legTop + ((roofY - legTop) * (i + 1)) / floors;
    const double ym = y0 + (y1 - y0) * 0.66;
    frustum(out, y0, ym, halfAt(y0), halfAt(ym), WHITE);
    frustum(out, ym, y1, halfAt(ym) - 0.35, halfAt(y1) - 0.35, WINDOW);
  }
  const double wingHalf = 12.8;                                            // :65
  const double wingDepth = 7.5;
  const double wingStart = roofY * ((base - wingHalf) / (base - topHalf));
  const double wingTop = roofY + 8;
  for (double s : {-1.0, 1.0}) {
    const int segs = 6;
    for (int k = 0; k < segs; k++) {
      const double y0 = wingStart + ((wingTop - wingStart) * k) / segs;
      const double y1 = wingStart + ((wingTop - wingStart) * (k + 1)) / segs;
      const double inner = std::max(topHalf, halfAt(y0));
      const double zHalf = std::max(4.0, wingDepth - k * 0.4);
      box(out, s * (inner + wingHalf) / 2, (y0 + y1) / 2, 0, (wingHalf - inner) / 2 + 0.3, (y1 - y0) / 2, zHalf, WHITE, 0);
      box(out, s * (wingHalf + 0.05), (y0 + y1) / 2, 0, 0.05, (y1 - y0) / 2 - 0.4, 1.2, SHADOW, 0);
    }
  }
  frustum(out, roofY, roofY + 6, topHalf, topHalf - 0.4, WHITE);           // :84
  frustum(out, roofY + 6, 258, topHalf - 0.4, 0.25, WHITE);
  box(out, 0, 259, 0, 0.3, 1, 0.3, {1, 0.35, 0.25}, 0.5);
}

}  // namespace geo
