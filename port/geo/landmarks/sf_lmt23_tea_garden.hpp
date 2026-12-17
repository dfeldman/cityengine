// lmT23: sf/tea-garden.ts (teaGardenTeaHouse, teaGardenGiftShop, teaGardenGrounds). Line-by-line; `// tea-garden.ts:N`. Names in geo::lmt23_tea_garden_ts.
// The drum bridge's arch and the lanterns are HAVE_LANTERN_MODELS / withArch=false paths: only the pool quad and the plinth stay.
#pragma once
#include <optional>
#include "kit.hpp"
#include "sf_lmt23_tea_kit.hpp"

namespace geo {
namespace lmt23_tea_garden_ts {

inline const Rgb TILE{0.24, 0.26, 0.25}, HINOKI{0.62, 0.48, 0.32}, DARKWOOD{0.3, 0.22, 0.15}, STONE{0.6, 0.59, 0.55};  // :22
inline const Rgb PLASTER{0.9, 0.88, 0.82}, BAMBOO{0.6, 0.55, 0.35}, WATER{0.16, 0.24, 0.24};

// :31 a hipped roof with its eaves kicked out
inline void flaredRoof(MeshBuilder& out, double hx, double hz, double y, double rise, double over, const Rgb& c) {
  const double ex = hx + over, ez = hz + over;
  roof(out, -ex, ex, -ez, ez, y, rise * 0.25, over * 0.7, over * 0.7, c);
  const double ix = ex - over * 0.7, iz = ez - over * 0.7;
  const double m = jsMin(ix, iz);
  roof(out, -ix, ix, -iz, iz, y + rise * 0.25, rise * 0.75, m * 0.92, m * 0.92, c);
  for (const double sx : {-1.0, 1.0}) for (const double sz : {-1.0, 1.0}) strut(out, {sx * (ex - 0.4), y + 0.05, sz * (ez - 0.4)}, {sx * (ex + 0.25), y + 0.45, sz * (ez + 0.25)}, 0.12, 0.08, c);
}

// :42
inline void posts(MeshBuilder& out, double hx, double hz, double y0, double y1, int n, double r, const Rgb& c) {
  for (int i = 0; i <= n; i++) {
    const double t = -1 + (2.0 * i) / n;
    for (const double s : {-1.0, 1.0}) {
      box(out, t * hx, (y0 + y1) / 2, s * hz, r, (y1 - y0) / 2, r, c, 0);
      if (i > 0 && i < n) box(out, s * hx, (y0 + y1) / 2, t * hz, r, (y1 - y0) / 2, r, c, 0);
    }
  }
}

// :72 the open tea house
inline void teaGardenTeaHouse(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(3, fit.hx * 0.9), hz = jsMax(3, fit.hz * 0.9);
  box(out, 0, 0.3, 0, hx, 0.3, hz, DARKWOOD, surfaceTag("clapboard"));
  posts(out, hx * 0.95, hz * 0.95, 0.6, 3.1, 4, 0.12, DARKWOOD);
  box(out, 0, 1.85, -hz * 0.92, hx * 0.95, 1.25, 0.08, HINOKI, surfaceTag("clapboard"));
  flaredRoof(out, hx, hz, 3.1, 1.8, 1.2, TILE);
}

// :82 the gift shop
inline void teaGardenGiftShop(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(2.5, fit.hx * 0.9), hz = jsMax(2.5, fit.hz * 0.9);
  box(out, 0, 1.6, 0, hx, 1.6, hz, HINOKI, surfaceTag("clapboard"));
  for (const double s : {-1.0, 1.0}) box(out, 0, 1.5, s * (hz + 0.02), hx * 0.7, 0.9, 0.02, PLASTER, 0);
  flaredRoof(out, hx, hz, 3.2, 1.5, 0.9, TILE);
}

constexpr double MIDX = -5110, MIDZ = -2530;  // :90
using LP = std::array<double, 2>;
inline LP L(double x, double z) { return {x - MIDX, z - MIDZ}; }
// :100 the fence's corners in city metres; nullopt is a gap
inline const std::vector<std::optional<LP>> FENCE = {LP{-5032.9, -2503.4}, LP{-5078.3, -2586.3}, std::nullopt, LP{-5089.74, -2597.5}, LP{-5129.0, -2596.1}, LP{-5144.88, -2599.36}, std::nullopt, LP{-5154.32, -2586.44}, LP{-5176.3, -2556.4}, LP{-5180.5, -2543.2}, LP{-5175.0, -2512.3}, LP{-5113.1, -2463.0}, LP{-5093.3, -2448.3}, LP{-5032.9, -2503.4}};

// :122 the drum bridge with withArch = false: only the pool it crosses
inline void drumBridge(MeshBuilder& out, const LP& a, const LP& b) {
  const double dx = b[0] - a[0], dz = b[1] - a[1], len = jsHypot({dx, dz});
  const double tx = dx / len, tz = dz / len, nx = -tz, nz = tx;
  const double mx = (a[0] + b[0]) / 2, mz = (a[1] + b[1]) / 2;
  const double pool = 4.2;
  out.quad({V3{mx - tx * pool - nx * pool, 0.06, mz - tz * pool - nz * pool}, V3{mx + tx * pool - nx * pool, 0.06, mz + tz * pool - nz * pool}, V3{mx + tx * pool + nx * pool, 0.06, mz + tz * pool + nz * pool}, V3{mx - tx * pool + nx * pool, 0.06, mz - tz * pool + nz * pool}}, {0, 1, 0}, UVQ, WATER, 0);
}

// :158
inline void teaGardenGrounds(MeshBuilder& out, const Fit&) {
  {
    const LP a = L(-5089.7, -2544.9), b = L(-5088.0, -2538.6);
    drumBridge(out, a, b);
  }
  const LP bz_ = L(-5105, -2526);
  const double bx = bz_[0], bz = bz_[1];
  box(out, bx, 0.5, bz, 1.6, 0.5, 1.6, STONE, surfaceTag("granite"));
  box(out, bx, 1.25, bz, 1.2, 0.25, 1.2, STONE, surfaceTag("granite"));
  for (size_t i = 1; i < FENCE.size(); i++) {
    const auto& fa = FENCE[i - 1];
    const auto& fb = FENCE[i];
    if (!fa || !fb) continue;
    const LP a = L((*fa)[0], (*fa)[1]), b = L((*fb)[0], (*fb)[1]);
    for (const double y : {0.4, 1.1, 1.7}) strut(out, {a[0], y, a[1]}, {b[0], y, b[1]}, 0.05, 0.05, BAMBOO);
    const int n = (int)jsMax(1, jsRound(jsHypot({b[0] - a[0], b[1] - a[1]}) / 2.5));
    for (int k = 0; k <= n; k++) {
      const double t = (double)k / n;
      if (k == n && i + 1 < FENCE.size() && FENCE[i + 1]) continue;
      box(out, a[0] + (b[0] - a[0]) * t, 0.95, a[1] + (b[1] - a[1]) * t, 0.06, 0.95, 0.06, BAMBOO, 0);
    }
  }
}

}  // namespace lmt23_tea_garden_ts
}  // namespace geo
