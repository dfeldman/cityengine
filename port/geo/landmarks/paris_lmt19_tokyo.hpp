// lmT19: paris/batch4/tokyo-wings.ts palaisTokyoWest, palaisTokyoEast. Line-by-line; file-local names in geo::lmt19::tokyo_ts. Rings MAM, TOKYO copied from batch4/rings.ts:9,13.
#pragma once
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lmt19 {
namespace tokyo_ts {
// rings.ts:9
inline const std::vector<double> MAM = {-2543.7, 462.9, -2544.8, 461.5, -2545.6, 460.8, -2547.8, 459.5, -2548.1, 459.3, -2549.9, 458.4, -2549.6, 457.7, -2551.9, 456.7, -2552.8, 457.3, -2553.5, 456.9, -2551.6, 453.2, -2555.3, 451.6, -2555.0, 450.7, -2554.9, 450.3, -2550.8, 451.5, -2549.5, 447.7, -2545.1, 449.1, -2544.1, 446.3, -2545.1, 446.0, -2544.8, 445.0, -2543.8, 445.3, -2542.9, 442.5, -2543.9, 442.1, -2543.6, 441.2, -2542.6, 441.5, -2541.7, 438.6, -2542.7, 438.3, -2542.2, 437.2, -2541.2, 437.5, -2540.4, 434.8, -2541.4, 434.5, -2541.0, 433.4, -2540.0, 433.8, -2539.1, 431.0, -2540.1, 430.7, -2539.8, 429.6, -2538.7, 429.9, -2537.9, 427.2, -2538.8, 426.8, -2538.5, 425.7, -2537.4, 426.1, -2536.5, 423.3, -2537.6, 422.9, -2537.3, 421.9, -2536.2, 422.2, -2534.9, 418.5, -2525.8, 421.6, -2515.4, 389.9, -2513.8, 386.8, -2511.5, 384.1, -2510.2, 382.9, -2507.9, 381.4, -2505.7, 380.2, -2504.1, 379.6, -2502.3, 379.2, -2500.7, 378.9, -2498.9, 378.8, -2495.4, 379.1, -2493.7, 379.4, -2488.5, 381.1, -2467.6, 387.9, -2468.6, 391.1, -2458.2, 394.6, -2457.9, 396.6, -2457.2, 399, -2455.9, 401.3, -2455.1, 402.3, -2460.3, 411.6, -2457.4, 413.2, -2480.3, 454.6, -2488.0, 468.5, -2492.9, 468.1, -2492.9, 468.4, -2541.1, 464.6, -2542.5, 464.5};
// rings.ts:13
inline const std::vector<double> TOKYO = {-2590.5, 460.9, -2603.3, 459.9, -2644.6, 456.5, -2643.7, 453.6, -2643.9, 453.6, -2629.3, 408.2, -2608.2, 342.5, -2583.2, 350.6, -2580.4, 351.8, -2578.9, 352.7, -2577.4, 353.8, -2576.1, 354.9, -2573.7, 357.6, -2572.3, 360.0, -2571.4, 362.4, -2570.9, 364.1, -2570.6, 365.9, -2570.4, 367.7, -2570.4, 369.4, -2571.0, 373.0, -2581.0, 404.2, -2571.6, 407.2, -2572.8, 410.8, -2571.7, 411.1, -2572.1, 412.2, -2573.1, 411.9, -2574.0, 414.6, -2572.9, 415.0, -2573.3, 416.0, -2574.4, 415.7, -2575.3, 418.5, -2574.2, 418.8, -2574.5, 419.9, -2575.6, 419.5, -2576.5, 422.4, -2575.5, 422.8, -2575.8, 423.8, -2576.9, 423.4, -2577.8, 426.2, -2576.7, 426.5, -2577.0, 427.5, -2578.2, 427.2, -2579.1, 430.0, -2577.9, 430.4, -2578.3, 431.4, -2579.4, 431.1, -2580.3, 433.9, -2579.2, 434.3, -2579.5, 435.3, -2580.7, 434.9, -2581.6, 437.9, -2576.4, 439.6, -2576.7, 440.5, -2576.9, 440.5, -2577.8, 443.1, -2573.8, 444.4, -2574.0, 445.0, -2574.8, 447.8, -2575.5, 450.0, -2579.6, 451.0, -2578.5, 455.0, -2579.3, 455.3, -2579.6, 454.3, -2582.5, 455.3, -2582.2, 456.0, -2584.3, 456.9, -2586.7, 458.1, -2588.8, 459.6};

// tokyo-wings.ts:14
inline const Rgb STONE = hex("#b5ad99"), TRIM = hex("#c0b9a6"), DEEP = hex("#958e7c"), GLASS = {0.1, 0.12, 0.14}, ZINC = hex("#6f787c"), PANE = hex("#7f929b"), LEADS = hex("#7c7f7c");
inline const double ash = surfaceTag("ashlar");
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// batch2/tag.ts:5 kit.ts block with a surface tag
inline void block(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour, double tag = 0) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}

// tokyo-wings.ts:19 a long glazed lantern
inline void lantern(MeshBuilder& out, double cx, double cz, double L, double W, double b, double y) {
  MeshBuilder q;
  const double HL = L / 2, HW = W / 2;
  block(q, -HW, HW, -HL, HL, y, y + 1.3, ZINC, surfaceTag("metal"));
  roof(q, -HW, HW, -HL, HL, y + 1.3, W * 0.2, HW, 0, PANE);
  for (double z = -HL; z <= HL + 0.01; z += 3.2) {
    for (double s : {-1.0, 1.0}) {
      const V3 n = {s * 0.4, 1, 0};
      auto P = [&](double t, double dz) -> V3 { return {s * HW * (1 - t), y + 1.3 + (W * 0.2 * t) + 0.04, z + dz}; };
      q.quad({{P(0, -0.09), P(0, 0.09), P(1, 0.09), P(1, -0.09)}}, n, UV, ZINC, 0);
    }
  }
  block(q, -0.14, 0.14, -HL, HL, y + 1.3 + W * 0.2 - 0.08, y + 1.3 + W * 0.2 + 0.1, ZINC, surfaceTag("metal"));
  const double a = ((b - 180) * M_PI) / 180;
  placed(out, q, a, cx, cz);
}

// tokyo-wings.ts:40
inline void wing(MeshBuilder& out, const std::vector<double>& flat, double ox, double oz, double top) {
  Ring ring;
  for (size_t i = 0; i < flat.size() / 2; i++) ring.push_back({flat[2 * i] - ox, flat[2 * i + 1] - oz});
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 q = ring[i], r = ring[(i + 1) % ring.size()]; area = area + (q.x * r.z - r.x * q.z); }
  const Ring r = area > 0 ? ring : Ring(ring.rbegin(), ring.rend());
  const double CORN = top - 3.2;
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    auto P = [&](double u, double y, double d = 0) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
    const V3 n = {e.nx, 0, e.nz};
    out.quad({{P(0, 0), P(e.L, 0), P(e.L, top), P(0, top)}}, n, UV, STONE, ash);
    out.quad({{P(0, 0, 0.1), P(e.L, 0, 0.1), P(e.L, 1.6, 0.1), P(0, 1.6, 0.1)}}, n, UV, DEEP, ash);
    out.quad({{P(0, CORN, 0.35), P(e.L, CORN, 0.35), P(e.L, CORN + 0.6, 0.35), P(0, CORN + 0.6, 0.35)}}, n, UV, TRIM, ash);
    out.quad({{P(0, CORN + 0.6, 0.35), P(e.L, CORN + 0.6, 0.35), P(e.L, CORN + 0.6, 0), P(0, CORN + 0.6, 0)}}, {0, 1, 0}, UV, TRIM, 0);
    out.quad({{P(0, top, 0.2), P(e.L, top, 0.2), P(e.L, top - 0.4, 0.2), P(0, top - 0.4, 0.2)}}, n, UV, TRIM, ash);
    if (e.L < 2.6) continue;
    const double nb = jsMax(1, jsRound(e.L / 3.9)), step = e.L / nb;
    for (int j = 0; j < nb; j++) {
      const double u = (j + 0.5) * step, w = jsMin(1.25, step * 0.34);
      out.quad({{P(u - w, 2.4, 0.05), P(u + w, 2.4, 0.05), P(u + w, 5.6, 0.05), P(u - w, 5.6, 0.05)}}, n, UV, GLASS, 0);
      out.quad({{P(u - w, 6.8, 0.05), P(u + w, 6.8, 0.05), P(u + w, CORN - 0.9, 0.05), P(u - w, CORN - 0.9, 0.05)}}, n, UV, GLASS, 0);
      for (double k : {-0.34, 0.34}) out.quad({{P(u + k * w * 1.4 - 0.05, 6.8, 0.09), P(u + k * w * 1.4 + 0.05, 6.8, 0.09), P(u + k * w * 1.4 + 0.05, CORN - 0.9, 0.09), P(u + k * w * 1.4 - 0.05, CORN - 0.9, 0.09)}}, n, UV, DEEP, 0);
      out.quad({{P(u - w, 5.8, 0.03), P(u + w, 5.8, 0.03), P(u + w, 6.6, 0.03), P(u - w, 6.6, 0.03)}}, n, UV, DEEP, 0);
    }
    for (int j = 0; j <= nb; j++) {
      const double u = j * step, hw = 0.42, d = 0.28;
      out.quad({{P(u - hw, 1.6, d), P(u + hw, 1.6, d), P(u + hw, CORN, d), P(u - hw, CORN, d)}}, n, UV, TRIM, ash);
      out.quad({{P(u - hw, 1.6, 0), P(u - hw, 1.6, d), P(u - hw, CORN, d), P(u - hw, CORN, 0)}}, {-e.tx, 0, -e.tz}, UV, DEEP, 0);
      out.quad({{P(u + hw, 1.6, d), P(u + hw, 1.6, 0), P(u + hw, CORN, 0), P(u + hw, CORN, d)}}, {e.tx, 0, e.tz}, UV, DEEP, 0);
    }
  }
  capPolygonWithHoles(out, {r}, top, LEADS, 0);
}
inline void at(double px, double py, double ox, double oz, double& x, double& z) { x = -2694.5 + px * 0.26 - ox; z = 541.9 - py * 0.26 - oz; }
inline void Lq(MeshBuilder& out, double ox, double oz, double top, double px, double py, double len, double w, double b) { double x, z; at(px, py, ox, oz, x, z); lantern(out, x, z, len, w, b, top); }
}  // namespace tokyo_ts

// tokyo-wings.ts:97
inline void palaisTokyoWest(MeshBuilder& out, const Fit&) {
  using namespace tokyo_ts;
  const double ox = -2595, oz = 400, top = 25;
  wing(out, TOKYO, ox, oz, top);
  Lq(out, ox, oz, top, 362, 450, 22, 9, 162); Lq(out, ox, oz, top, 432, 620, 40, 13, 162); Lq(out, ox, oz, top, 385, 545, 22, 9, 162);
  Lq(out, ox, oz, top, 290, 450, 19, 7, 72); Lq(out, ox, oz, top, 310, 540, 19, 7, 72); Lq(out, ox, oz, top, 330, 610, 19, 7, 72); Lq(out, ox, oz, top, 350, 680, 19, 7, 72); Lq(out, ox, oz, top, 280, 345, 40, 9, 72);
  double dx, dz; at(405, 333, ox, oz, dx, dz);
  prism(out, dx, dz, 0, top + 2.4, 4.3, 18, STONE, ash);
  prism(out, dx, dz, top + 2.4, top + 2.8, 4.6, 18, TRIM, ash);
  prism(out, dx, dz, top + 2.8, top + 3.4, 4.2, 18, ZINC, surfaceTag("metal"), 2.2);
}

// tokyo-wings.ts:112
inline void palaisTokyoEast(MeshBuilder& out, const Fit&) {
  using namespace tokyo_ts;
  const double ox = -2505, oz = 424, top = 25;
  wing(out, MAM, ox, oz, top);
  Lq(out, ox, oz, top, 715, 470, 34, 10, 162); Lq(out, ox, oz, top, 610, 385, 24, 9, 162); Lq(out, ox, oz, top, 655, 375, 22, 9, 162); Lq(out, ox, oz, top, 735, 350, 22, 13, 72); Lq(out, ox, oz, top, 790, 480, 19, 7, 72); Lq(out, ox, oz, top, 835, 545, 22, 7, 72); Lq(out, ox, oz, top, 775, 562, 22, 9, 72);
  const double px[2] = {580, 885}, py[2] = {318, 540};
  const Rgb cs[2] = {ZINC, hex("#4f7d70")};
  for (int k = 0; k < 2; k++) {
    double dx, dz; at(px[k], py[k], ox, oz, dx, dz);
    prism(out, dx, dz, 0, top + 2.4, 4.3, 18, STONE, ash);
    prism(out, dx, dz, top + 2.4, top + 2.8, 4.6, 18, TRIM, ash);
    prism(out, dx, dz, top + 2.8, top + 3.4, 4.2, 18, cs[k], surfaceTag("metal"), 2.2);
  }
}
}  // namespace lmt19
}  // namespace geo
