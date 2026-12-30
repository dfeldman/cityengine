// landmarks/paris/monuments/plaza-common.ts — only G, blob, set, seated (the pieces lmA22's builders use). `// plaza-common.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include "kit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace plaza_common_ts {
constexpr double PI = 3.141592653589793;
constexpr double G = 0.5;   // plaza-common.ts:12

// plaza-common.ts:61 A ball drawn out to (rx, ry, rz)
inline void blob(MeshBuilder& out, double x, double y, double z, double rx, double ry, double rz, const Rgb& c, int sides = 8, int rows = 5) {
  for (int k = 0; k < rows; k++) {
    const double p0 = -PI / 2 + (double(k) / rows) * PI;
    const double p1 = -PI / 2 + (double(k + 1) / rows) * PI;
    const double pm = (p0 + p1) / 2;
    for (int i = 0; i < sides; i++) {
      const double a0 = (double(i) / sides) * PI * 2;
      const double a1 = (double(i + 1) / sides) * PI * 2;
      const double am = (a0 + a1) / 2;
      auto P = [&](double a, double p) -> V3 { return {x + jsSin(a) * jsCos(p) * rx, y + jsSin(p) * ry, z + jsCos(a) * jsCos(p) * rz}; };
      const V3 n = {jsSin(am) * jsCos(pm) / rx, jsSin(pm) / ry, jsCos(am) * jsCos(pm) / rz};
      const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
      out.quad({{P(a0, p0), P(a1, p0), P(a1, p1), P(a0, p1)}}, {n[0] / l, n[1] / l, n[2] / l}, UVQ, c, FIXED);
    }
  }
}

// plaza-common.ts:79 `draw` set at (x, y, z), turned to `heading`, scaled by s
inline void set(MeshBuilder& out, double x, double y, double z, double heading, double s, const std::function<void(MeshBuilder&)>& draw) {
  MeshBuilder q;
  draw(q);
  for (size_t i = 0; i < q.positions.size(); i += 3) {
    q.positions[i] *= s;
    q.positions[i + 1] = q.positions[i + 1] * s + y;
    q.positions[i + 2] *= s;
  }
  placed(out, q, heading, x, z);
}

// plaza-common.ts:91 A figure seated on a block
inline void seated(MeshBuilder& q, const Rgb& c, const Rgb& block) {
  prism(q, 0, -0.1, 0, 0.36, 0.28, 4, block, FIXED);
  blob(q, 0, 0.22, 0.2, 0.25, 0.24, 0.17, c, 7, 4);
  blob(q, 0, 0.41, 0.08, 0.26, 0.11, 0.3, c, 7, 3);
  blob(q, 0, 0.62, -0.08, 0.25, 0.28, 0.19, c, 8, 4);
  blob(q, 0, 0.92, -0.05, 0.095, 0.115, 0.105, c, 6, 4);
  for (const double s : {-1.0, 1.0}) beam(q, {s * 0.24, 0.76, -0.06}, {s * 0.19, 0.46, 0.16}, 0.055, c);
}
}  // namespace plaza_common_ts
}  // namespace geo
