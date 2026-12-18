// surfacenets.hpp — assetkit/dogkit/src/surfacenets.ts: naive surface nets over a scalar grid.
#pragma once
#include "dkmath.hpp"
namespace geo { namespace dogs {
struct Grid { int nx, ny, nz; double ox, oy, oz, h; const double* v; };
struct RawMesh { std::vector<double> positions; std::vector<int> indices; };
inline RawMesh surfaceNets(const Grid& g) {   // surfacenets.ts:23
  const int nx = g.nx, ny = g.ny, nz = g.nz; const double h = g.h; const double* v = g.v;
  std::vector<int> cellIndex((size_t)nx * ny * nz, -1);
  RawMesh out;
  const int sx = 1, sy = nx, sz = nx * ny;
  const int corner[8] = {0, sx, sy, sx + sy, sz, sx + sz, sy + sz, sx + sy + sz};
  const double cx[8] = {0, 1, 0, 1, 0, 1, 0, 1}, cy[8] = {0, 0, 1, 1, 0, 0, 1, 1}, cz[8] = {0, 0, 0, 0, 1, 1, 1, 1};
  const int edges[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
  double val[8];
  for (int z = 0; z < nz - 1; z++) for (int y = 0; y < ny - 1; y++) for (int x = 0; x < nx - 1; x++) {
    const int base = x + nx * (y + ny * z);
    int mask = 0;
    for (int c = 0; c < 8; c++) { val[c] = v[base + corner[c]]; if (val[c] < 0) mask |= 1 << c; }
    if (mask == 0 || mask == 255) continue;
    double px = 0, py = 0, pz = 0; int n = 0;
    for (const auto& e : edges) {
      const int a = e[0], b = e[1];
      const int ia = (mask >> a) & 1, ib = (mask >> b) & 1;
      if (ia == ib) continue;
      const double t = val[a] / (val[a] - val[b]);
      px += cx[a] + (cx[b] - cx[a]) * t;
      py += cy[a] + (cy[b] - cy[a]) * t;
      pz += cz[a] + (cz[b] - cz[a]) * t;
      n++;
    }
    cellIndex[base] = (int)(out.positions.size() / 3);
    out.positions.push_back(g.ox + (x + px / n) * h); out.positions.push_back(g.oy + (y + py / n) * h); out.positions.push_back(g.oz + (z + pz / n) * h);
  }
  auto quad = [&](int a, int b, int c, int d, bool flip) {
    const int ia = cellIndex[a], ib = cellIndex[b], ic = cellIndex[c], id = cellIndex[d];
    if (ia < 0 || ib < 0 || ic < 0 || id < 0) return;
    if (flip) { for (int q : {ia, ic, ib, ia, id, ic}) out.indices.push_back(q); }
    else { for (int q : {ia, ib, ic, ia, ic, id}) out.indices.push_back(q); }
  };
  for (int z = 1; z < nz - 1; z++) for (int y = 1; y < ny - 1; y++) for (int x = 1; x < nx - 1; x++) {
    const int i = x + nx * (y + ny * z);
    const bool inside = v[i] < 0;
    if (x < nx - 1 && inside != (v[i + sx] < 0)) quad(i, i - sy, i - sy - sz, i - sz, inside);
    if (y < ny - 1 && inside != (v[i + sy] < 0)) quad(i, i - sz, i - sz - sx, i - sx, inside);
    if (z < nz - 1 && inside != (v[i + sz] < 0)) quad(i, i - sx, i - sx - sy, i - sy, inside);
  }
  return out;
}
}}
