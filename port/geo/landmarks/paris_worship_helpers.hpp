// landmarks/paris/worship.ts — file-local helpers shared by the lmW20 worship ports (block2 :190, discZ :218) in worship_more_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <string>
#include <vector>
#include "kit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"

namespace geo {
namespace worship_more_ts {

// worship.ts:190-192 block2: a box from its two corners, tagged
inline void block2(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour, double tag) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}

// worship.ts:218-225 discZ: a disc facing -z built from horizontal strips
inline void discZ(MeshBuilder& out, double plane, double cx, double cy, double r, const Rgb& colour, double proud) {
  const int n = 9;
  for (int i = 0; i < n; i++) {
    const double y0 = -r + (2 * r * i) / n, y1 = -r + (2 * r * (i + 1)) / n, ym = (y0 + y1) / 2;
    pane(out, Face::mz, plane, cx, cy + y0, 2 * std::sqrt(jsMax(0, r * r - ym * ym)), y1 - y0, colour, proud);
  }
}

}  // namespace worship_more_ts
}  // namespace geo
