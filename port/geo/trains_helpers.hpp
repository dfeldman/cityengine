// Two helpers the rolling-stock models share, line-by-line ports:
//   wheel  <- src/render/models.ts:320   (a wheel: a rim ring of quads, fan-capped sides)
//   turned <- src/render/rolling-stock.ts:60 (a builder turned round, front for back)
// Both use landmarks/models.hpp's box/strut/UVQ and js_trig's V8 sin/cos. Namespace geo.
#pragma once
#include <functional>
#include <vector>

#include "js_trig.hpp"
#include "landmarks/models.hpp"

namespace geo {

using Build = std::function<void(MeshBuilder&)>;  // rolling-stock.ts: (out: MeshBuilder) => void

// models.ts:320 wheel(out, cx, cy, cz, r, halfWidth, colour, segments = 14)
inline void trainWheel(MeshBuilder& out, double cx, double cy, double cz, double r, double halfWidth, const Rgb& colour, int segments = 14) {
  auto ring = [&](double s) {
    std::vector<V3> v((size_t)segments);
    for (int i = 0; i < segments; i++) {
      const double a = ((double)i / segments) * M_PI * 2;
      v[(size_t)i] = {cx + s * halfWidth, cy + jsSin(a) * r, cz + jsCos(a) * r};
    }
    return v;
  };
  const std::vector<V3> left = ring(-1), right = ring(1);
  for (int i = 0; i < segments; i++) {
    const int j = (i + 1) % segments;
    const double nx = 0;
    const double ny = (left[(size_t)i][1] - cy) / r;
    const double nz = (left[(size_t)i][2] - cz) / r;
    out.quad({{left[(size_t)i], right[(size_t)i], right[(size_t)j], left[(size_t)j]}}, {nx, ny, nz}, UVQ, colour, FIXED);
  }
  // the sides, as fans, so a wheel seen head-on is not a hole
  for (int side = 0; side < 2; side++) {
    const std::vector<V3>& sd = side == 0 ? left : right;
    const double dir = side == 0 ? -1 : 1;
    for (int i = 0; i < segments; i++) {
      const int j = (i + 1) % segments;
      const uint32_t base = (uint32_t)out.vertexCount();
      const V3 centre = {cx + dir * halfWidth, cy, cz};
      const std::array<V3, 3> tri = dir > 0 ? std::array<V3, 3>{centre, sd[(size_t)i], sd[(size_t)j]}
                                           : std::array<V3, 3>{centre, sd[(size_t)j], sd[(size_t)i]};
      for (const V3& v : tri) {
        out.positions.insert(out.positions.end(), {v[0], v[1], v[2]});
        out.normals.insert(out.normals.end(), {dir, 0, 0});
        out.uvs.insert(out.uvs.end(), {0, 0});
        out.colors.insert(out.colors.end(), {colour[0], colour[1], colour[2], FIXED});
      }
      out.indices.insert(out.indices.end(), {base, base + 1, base + 2});
    }
  }
}

// rolling-stock.ts:60 turned(f): the builder's output mirrored through the origin (x and z negated), the same triangles
inline Build turned(Build f) {
  return [f](MeshBuilder& out) {
    MeshBuilder m;
    f(m);
    const uint32_t base = (uint32_t)out.vertexCount();
    for (size_t i = 0; i < m.positions.size(); i += 3) {
      out.positions.insert(out.positions.end(), {-m.positions[i], m.positions[i + 1], -m.positions[i + 2]});
      out.normals.insert(out.normals.end(), {-m.normals[i], m.normals[i + 1], -m.normals[i + 2]});
    }
    out.uvs.insert(out.uvs.end(), m.uvs.begin(), m.uvs.end());
    out.colors.insert(out.colors.end(), m.colors.begin(), m.colors.end());
    for (uint32_t idx : m.indices) out.indices.push_back(base + idx);
  };
}

}  // namespace geo
