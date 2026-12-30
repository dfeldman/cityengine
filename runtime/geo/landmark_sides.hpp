// landmark_sides.hpp — landmarks.ts:1226 "drawn both sides: a builder's hand-wound quads need not all agree". The engine culls backs, so here a triangle wound against its corners' normals gets its front as well:
// a second one the other way round, or, in a model cut into pieces by its index ranges (LM_CUTS), the triangle turned. tests/lm_facing.cpp counts what is left.
#pragma once
#include <cmath>
#include "lm_level.hpp"
#include "mesh_builder.hpp"
namespace geo {
inline size_t landmarkSides(MeshBuilder& mb) {
  size_t n = 0; const size_t end = mb.indices.size(); const bool turn = !LM_CUTS.empty();
  for (size_t t = 0; t + 2 < end; t += 3) {
    const uint32_t v[3] = {mb.indices[t], mb.indices[t + 1], mb.indices[t + 2]}; double p[3][3], m[3] = {0, 0, 0}; for (int k = 0; k < 3; k++) for (int c = 0; c < 3; c++) { p[k][c] = mb.positions[v[k] * 3 + c]; m[c] += mb.normals[v[k] * 3 + c]; }
    double a[3], b[3]; for (int c = 0; c < 3; c++) a[c] = p[1][c] - p[0][c], b[c] = p[2][c] - p[0][c]; const double f[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    const double d = f[0] * m[0] + f[1] * m[1] + f[2] * m[2]; if (d <= 0 || d * d <= .04 * (f[0] * f[0] + f[1] * f[1] + f[2] * f[2]) * (m[0] * m[0] + m[1] * m[1] + m[2] * m[2])) continue;   // (.2: smooth normals lean a little)
    n++; if (turn) std::swap(mb.indices[t + 1], mb.indices[t + 2]); else mb.indices.insert(mb.indices.end(), {v[0], v[2], v[1]});
  }
  return n;
}
}  // namespace geo
