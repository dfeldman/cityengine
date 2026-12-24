// layer_cover.hpp — PORT-ONLY: where a tile's painted ground (lawns, paving, streets' corridors, paths) lies in plan, on a grid. ground_conform.hpp lowers the bare ground under it: both may leave the true ground by
// their tolerance, and where the bare one stood higher its grass burst through the paving in shards with torn edges (Val-de-Grace, Square Paul Langevin, the lawns at the Golden Gate's toll plaza).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "tune.hpp"
#include "city_roads.hpp"

namespace geo {
namespace cover {
TUNE(double, CELL, 0.5);
struct Grid {
  double x0 = 0, z0 = 0; int n = 0; std::vector<uint8_t> on;
  bool at(double x, double z) const { if (!n) return false; const int i = std::max(0, std::min(n - 1, (int)std::floor((x - x0) / CELL))), j = std::max(0, std::min(n - 1, (int)std::floor((z - z0) / CELL))); return on[(size_t)j * n + i] != 0; }   // (past the tile: its rim, as the neighbour sees it)
  /** a house's plan (x, z pairs): a court's paving ends at its walls, and a corner of the bare ground left high inside them held up the grass in the court */
  void house(const std::vector<double>& r) {
    std::vector<double> xs; double lo = INFINITY, hi = -INFINITY; for (size_t q = 1; q < r.size(); q += 2) lo = std::min(lo, r[q]), hi = std::max(hi, r[q]);
    for (int j = std::max(0, (int)std::floor((lo - z0) / CELL)), j1 = std::min((double)n - 1, std::floor((hi - z0) / CELL)); j <= j1; j++) { const double z = z0 + (j + .5) * CELL; xs.clear(); for (size_t a = 0, m = r.size() / 2, b = m - 1; a < m; b = a++) if ((r[a * 2 + 1] > z) != (r[b * 2 + 1] > z)) xs.push_back(r[a * 2] + (r[b * 2] - r[a * 2]) * (z - r[a * 2 + 1]) / (r[b * 2 + 1] - r[a * 2 + 1]));
      std::sort(xs.begin(), xs.end()); for (size_t q = 0; q + 1 < xs.size(); q += 2) for (int i = std::max(0., std::ceil((xs[q] - x0) / CELL - .5)), i1 = std::min((double)n - 1, std::floor((xs[q + 1] - x0) / CELL - .5)); i <= i1; i++) on[(size_t)j * n + i] = 1; }
  }
  void add(const MeshBuilder& b) {
    const auto& P = b.positions; for (size_t q = 0; q + 2 < b.indices.size(); q += 3) { const double *A = &P[b.indices[q] * 3], *B = &P[b.indices[q + 1] * 3], *C = &P[b.indices[q + 2] * 3], d = (B[0] - A[0]) * (C[2] - A[2]) - (C[0] - A[0]) * (B[2] - A[2]); if (std::fabs(d) < 1e-9) continue;
      const auto lo = [&](int k, double o) { return std::max(0, (int)std::ceil((std::min({A[k], B[k], C[k]}) - o) / CELL - .5)); }; const auto hi = [&](int k, double o) { return std::min(n - 1, (int)std::floor((std::max({A[k], B[k], C[k]}) - o) / CELL - .5)); };
      for (int j = lo(2, z0), j1 = hi(2, z0), i1 = hi(0, x0); j <= j1; j++) for (int i = lo(0, x0); i <= i1; i++) { const double x = x0 + (i + .5) * CELL, z = z0 + (j + .5) * CELL, u = ((x - A[0]) * (C[2] - A[2]) - (C[0] - A[0]) * (z - A[2])) / d, v = ((B[0] - A[0]) * (z - A[2]) - (x - A[0]) * (B[2] - A[2])) / d;
        if (u >= -1e-9 && v >= -1e-9 && u + v <= 1 + 1e-9) on[(size_t)j * n + i] = 1; } }
  }
};
inline Grid& here() { static thread_local Grid g; return g; }   // the tile being conformed
}  // namespace cover
}  // namespace geo
