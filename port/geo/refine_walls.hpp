// Port of src/city/wall-ground.ts refineAtWalls / refineAtWallsSteps (lines 190-330): the ground's triangles split where a quay wall's step,
// a steep drop or a bulge off the ground lies in them. (WallGround itself is wall_ground.hpp.)
#pragma once
#include <cmath>
#include <vector>
#include "mesh_builder.hpp"
#include "terrain.hpp"
#include "wall_ground.hpp"

namespace geo {

// wall-ground.ts:190
constexpr bool WT_ON = true;
constexpr double WT_NEAR_EDGE = 4, WT_EDGE = 0.4;
// wall-ground.ts:194 WT_TUNE
struct WtTune { bool drop = true; double dropMin = 0.5, dropGrade = 1.0, dropEdge = 0.4, dropScan = 1, dropStepFrac = 0.5; bool walls = true; double conform = 0.15, conformEdge = 1, conformStep = 2; };
inline WtTune WT_TUNE;
inline double wallTrianglesAdded = 0;  // wall-ground.ts:213

// wall-ground.ts:212 `marked`: pushed the out.indices offset of each triangle split here (null: not asked)
inline double refineAtWalls(MeshBuilder& out, Terrain& terrain, std::vector<double>* marked = nullptr) {
  WallGround* W = terrain.walls();
  const WtTune& D = WT_TUNE;
  if (!WT_ON || ((!W || !D.walls) && !D.drop) || out.indices.empty() || terrain.flat()) return 0;
  std::vector<double>& P = out.positions; std::vector<double>& N = out.normals; std::vector<double>& U = out.uvs; std::vector<double>& C = out.colors;
  const std::vector<uint32_t> I = std::move(out.indices);
  out.indices.clear();
  const double n0 = (double)I.size() / 3;
  auto mid = [&](uint32_t a, uint32_t b) -> uint32_t {
    const uint32_t k = (uint32_t)(P.size() / 3);
    for (int d = 0; d < 3; d++) { P.push_back((P[a * 3 + d] + P[b * 3 + d]) / 2); N.push_back((N[a * 3 + d] + N[b * 3 + d]) / 2); }
    for (int d = 0; d < 2; d++) U.push_back((U[a * 2 + d] + U[b * 2 + d]) / 2);
    for (int d = 0; d < 4; d++) C.push_back((C[a * 4 + d] + C[b * 4 + d]) / 2);
    return k;
  };
  auto side = [&](double x, double z) -> double { return W && D.walls ? W->side(x, z, terrain.stepAt(x, z)) : 0; };
  std::vector<double> hs(std::max<size_t>(1024, P.size() / 3 * 2), NAN);
  auto hOf = [&](uint32_t v) -> double {
    if (v >= hs.size()) hs.resize(std::max<size_t>((size_t)v + 1, hs.size() * 2), NAN);
    double h = hs[v];
    if (std::isnan(h)) { h = terrain.heightAt(P[v * 3], P[v * 3 + 2]); hs[v] = h; }
    return h;
  };
  auto sharp = [&](uint32_t v) { return std::fabs(hOf(v) - terrain.rawHeightAt(P[v * 3], P[v * 3 + 2])) > 0.05; };
  auto steep = [&](uint32_t a, uint32_t b, double l) -> bool {
    if (l <= std::max(D.dropEdge, terrain.stepAt(P[a * 3], P[a * 3 + 2]) * D.dropStepFrac) && !sharp(a) && !sharp(b)) return false;
    const double ha = hOf(a), hb = hOf(b), d = std::fabs(ha - hb);
    if (d >= D.dropMin && d > D.dropGrade * l) return true;
    if (l <= D.dropScan * 1.5) return false;
    const double n = std::ceil(l / D.dropScan), st = l / n, ax = P[a * 3], az = P[a * 3 + 2], dx = (P[b * 3] - ax) / n, dz = (P[b * 3 + 2] - az) / n;
    double prev = ha;
    for (double k = 1; k <= n; k++) {
      const double h = k == n ? hb : terrain.heightAt(ax + dx * k, az + dz * k);
      if (std::fabs(h - prev) >= D.dropMin && std::fabs(h - prev) > D.dropGrade * st) return true;
      prev = h;
    }
    return false;
  };
  auto len = [&](uint32_t a, uint32_t b) { const double dx = P[a * 3] - P[b * 3], dz = P[a * 3 + 2] - P[b * 3 + 2]; return std::sqrt(dx * dx + dz * dz); };
  auto bulge = [&](uint32_t a, uint32_t b, double l) -> bool {
    return l > D.conformEdge && terrain.stepAt(P[a * 3], P[a * 3 + 2]) <= D.conformStep &&
           std::fabs(terrain.heightAt((P[a * 3] + P[b * 3]) / 2, (P[a * 3 + 2] + P[b * 3 + 2]) / 2) - (hOf(a) + hOf(b)) / 2) > D.conform;
  };
  std::vector<uint32_t> stack;
  bool lo = false, hi = false;
  auto look = [&](double x, double z) { const double v = side(x, z); if (v < 0) lo = true; else if (v > 0) hi = true; };
  auto split = [&](uint32_t a, uint32_t b, uint32_t c, uint32_t depth) {
    const double ab = len(a, b), bc = len(b, c), ca = len(c, a), m = std::max({ab, bc, ca});
    if (m > WT_EDGE && depth < 16) {
      const double x0 = P[a * 3], z0 = P[a * 3 + 2], x1 = P[b * 3], z1 = P[b * 3 + 2], x2 = P[c * 3], z2 = P[c * 3 + 2];
      lo = false; hi = false;
      look(x0, z0); look((x0 + x1) / 2, (z0 + z1) / 2);
      look(x1, z1); look((x1 + x2) / 2, (z1 + z2) / 2);
      look(x2, z2); look((x2 + x0) / 2, (z2 + z0) / 2);
      look((x0 + x1 + x2) / 3, (z0 + z1 + z2) / 3);
      if ((lo && hi) || ((lo || hi) && m > WT_NEAR_EDGE) || (D.drop && m > D.dropEdge && (steep(a, b, ab) || steep(b, c, bc) || steep(c, a, ca))) ||
          (D.conform > 0 && m > D.conformEdge && (bulge(a, b, ab) || bulge(b, c, bc) || bulge(c, a, ca)))) {
        if (m == ab) { const uint32_t q = mid(a, b); stack.insert(stack.end(), {q, b, c, depth + 1, a, q, c, depth + 1}); }
        else if (m == bc) { const uint32_t q = mid(b, c); stack.insert(stack.end(), {q, c, a, depth + 1, b, q, a, depth + 1}); }
        else { const uint32_t q = mid(c, a); stack.insert(stack.end(), {q, a, b, depth + 1, c, q, b, depth + 1}); }
        return;
      }
    }
    if (marked && depth > 0) marked->push_back((double)out.indices.size());
    out.indices.insert(out.indices.end(), {a, b, c});
  };
  for (size_t i = 0; i < I.size(); i += 3) {
    stack.insert(stack.end(), {I[i], I[i + 1], I[i + 2], 0});
    while (!stack.empty()) {
      const uint32_t depth = stack.back(); stack.pop_back();
      const uint32_t c = stack.back(); stack.pop_back();
      const uint32_t b = stack.back(); stack.pop_back();
      const uint32_t a = stack.back(); stack.pop_back();
      split(a, b, c, depth);
    }
  }
  const double added = (double)out.indices.size() / 3 - n0;
  wallTrianglesAdded += added;
  return added;
}

}  // namespace geo
