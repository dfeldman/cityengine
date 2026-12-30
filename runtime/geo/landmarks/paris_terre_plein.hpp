// paris/bugs/terre-plein.ts — THE TERRE-PLEIN OF THE PONT NEUF, WHOLE FILE. Line-by-line; `// terre-plein.ts:N` tags.
#pragma once
#include <algorithm>
#include <cmath>
#include "fit.hpp"
#include "models.hpp"

namespace geo {

namespace terre_plein_ts {  // terre-plein.ts's file-local constants
// terre-plein.ts:12
inline const Rgb WALL{0.74, 0.69, 0.58};
// terre-plein.ts:13
inline const Rgb PAVING{0.46, 0.44, 0.39};
// terre-plein.ts:14
inline const Rgb COPING{0.82, 0.78, 0.68};
}  // namespace terre_plein_ts

// terre-plein.ts:16 — export function terrePlein(out, fit)
inline void terrePlein(MeshBuilder& out, const Fit& fit) {
  using namespace terre_plein_ts;
  const double stone = surfaceTag("ashlar");  // terre-plein.ts:17
  const double hx = fit.hx, hz = fit.hz;  // terre-plein.ts:18
  // terre-plein.ts:19
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0; };
  const double top = g(0, 0) + 0.3;  // terre-plein.ts:20
  const double bottom = std::min(std::min(top - 9, g(-hx - 3, hz + 3) - 1), g(hx + 3, hz + 3) - 1);  // terre-plein.ts:21
  const double mid = (top + bottom) / 2, half = (top - bottom) / 2;  // terre-plein.ts:22

  // terre-plein.ts:24 — the paving, and the walls on the three sides away from the road
  box(out, 0, top - 0.15, 0, hx, 0.15, hz, PAVING, stone);  // terre-plein.ts:25
  box(out, -hx - 0.4, mid, 0, 0.4, half, hz, WALL, stone);  // terre-plein.ts:26
  box(out, hx + 0.4, mid, 0, 0.4, half, hz, WALL, stone);  // terre-plein.ts:27
  box(out, 0, mid, hz + 0.4, hx + 0.8, half, 0.4, WALL, stone);  // terre-plein.ts:28
  // terre-plein.ts:29 — a parapet round them, breast high, broken over the stairs
  const double gap = 3.2;  // terre-plein.ts:30
  box(out, -hx - 0.4, top + 0.45, 0, 0.4, 0.55, hz + 0.8, COPING, stone);  // terre-plein.ts:31
  box(out, hx + 0.4, top + 0.45, 0, 0.4, 0.55, hz + 0.8, COPING, stone);  // terre-plein.ts:32
  for (double s : {-1.0, 1.0}) box(out, s * (hx + gap) / 2, top + 0.45, hz + 0.4, (hx + 0.8 - gap) / 2, 0.55, 0.4, COPING, stone);  // terre-plein.ts:33

  // terre-plein.ts:35 — the stairs, a flight each way from the gap, against the wall, down to the garden
  const double W = 1.6, RISE = 0.17, GOING = 0.3;  // terre-plein.ts:36
  for (double s : {-1.0, 1.0}) {  // terre-plein.ts:37
    const double foot = g(s * (hx - 2), hz + 2);  // terre-plein.ts:38
    const double n = std::max(3.0, std::min(32.0, std::ceil((top - foot) / RISE)));  // terre-plein.ts:39
    for (int i = 0; i < n; i++) {  // terre-plein.ts:40
      const double y = top - (i + 1) * RISE;  // terre-plein.ts:41
      const double x = s * (gap / 2 + (i + 0.5) * GOING);  // terre-plein.ts:42
      box(out, x, (y + foot) / 2 - 0.2, hz + 0.8 + W / 2, GOING / 2, (y - foot) / 2 + 0.2, W / 2, WALL, stone);  // terre-plein.ts:43
    }
    box(out, s * (gap / 2 + n * GOING / 2), top - (n * RISE) / 2 + 0.65, hz + 0.8 + W + 0.15, n * GOING / 2, 0.15, 0.15, COPING, stone);  // terre-plein.ts:45
  }  // terre-plein.ts:46
}  // terre-plein.ts:47

}  // namespace geo
