// ground_distant.h — the coarse ground drawn under every tile's own ground (render/city.ts:1358 distantGround + :1323 sinkDistantUnder), per tile.
// The TS draws one 20 m grid mesh in the base group under the real ground; wherever the real ground has a hole (steep triangles hidden behind a trench
// wall's face, WT_WALL_FACE_HIDE, a cut's edge) the backing shows as plain grass instead of the sky. Louvre test area: the hole beside the Tuileries
// tunnel's east mouth. Here each tile gets the cells whose centre it holds (the vertices are the same posts, so neighbours meet), built on the worker.
// Port-only: the TS draws it in a group of its own (depth cleared before the painted layers); with one depth buffer a coarse cell standing over a dip of
// the fine ground would hide the roads painted on it, so the whole backing is sunk DISTANT_PORT_SINK m (tunable; GP_DISTANT=0 turns it off).
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "city_state.hpp"
#include "city_helpers.hpp"
#include "package.hpp"
#include "mesh_builder.hpp"

namespace gp {

constexpr double DISTANT_PORT_SINK = 0.4;
// Port-only: a post is also taken down to the lowest ground the tile draws in the cells round it (every vertex of every base-ground / painted-layer mesh, a
// coarse triangle then never stands over drawn ground whatever the slope or the lowered street: a trench, a lower quay), so the backing is seen only through holes
constexpr int PRI_DISTANT = -16;  // before the base ground (ground_port.h PRI_BASE)

// ground_port.h SEA_PORT_SINK: the base ground's draw inside a sea area is held this far (m) under the sea, so the water shows over it as the TS's group
// depth clear has it (tunable; GP_SEASINK=0 off)
constexpr double SEA_PORT_SINK = 0.4;
inline bool seaSinkWanted() { const char* e = std::getenv("GP_SEASINK"); return !(e && *e && std::string(e) == "0"); }
inline bool distantWanted() { const char* e = std::getenv("GP_DISTANT"); return !(e && *e && std::string(e) == "0"); }

/** the tile's backing cells as a mesh (positions in the TS frame); empty when the city has no coarse grid or the tile holds no cell centre */
inline geo::MeshBuilder distantTile(geo::City& city, int tx, int tz, double TILE, const std::vector<const geo::MeshBuilder*>* ground = nullptr) {
  geo::MeshBuilder out;
  const geo::PackedTerrain* tp = city.terrain ? city.terrain->coarse() : nullptr;  // (port: the Terrain's own copy; city.pt is let go after setup by the ride)
  if (!tp) return out;
  const geo::PackedTerrain& t = *tp;
  if (t.heights.empty() || t.step <= 0) return out;
  const double T = TILE, step = t.step;
  // the cells whose centre is in [tx*T, (tx+1)*T) x [tz*T, (tz+1)*T)
  auto lo = [&](double a, double o) { return std::ceil((a - o) / step - 0.5); };
  const double c0 = std::max(0.0, lo(tx * T, t.x0)), c1 = std::min(t.cols - 2, lo((tx + 1) * T, t.x0) - 1);
  const double r0 = std::max(0.0, lo(tz * T, t.z0)), r1 = std::min(t.rows - 2, lo((tz + 1) * T, t.z0) - 1);
  if (c1 < c0 || r1 < r0) return out;
  const int W = (int)(c1 - c0) + 2, H = (int)(r1 - r0) + 2;  // posts c0..c1+1, r0..r1+1
  const auto& rc = city.terrain->river();
  auto raw = [&](double c, double r) { return (double)t.heights[(size_t)(r * t.cols + c)]; };
  auto clampAt = [&](double c, double r) { const double h = raw(c, r); return rc ? rc(t.x0 + c * t.step, t.z0 + r * t.step, h) : h; };
  // city.ts:1405 distantY0: a post beside one the river's clamp took down goes down to it too
  std::vector<double> y((size_t)(W * H));
  for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
    const double c = c0 + i, r = r0 + j, own = clampAt(c, r);
    double v = own;
    if (rc) for (int dr = -1; dr <= 1; dr++) for (int dc = -1; dc <= 1; dc++) {
      if ((!dr && !dc) || c + dc < 0 || r + dr < 0 || c + dc >= t.cols || r + dr >= t.rows) continue;
      const double rw = raw(c + dc, r + dr), cl = clampAt(c + dc, r + dr);
      if (cl < rw - 0.01) v = std::min(v, cl + geo::DISTANT_BANK_LIFT);
    }
    y[(size_t)(j * W + i)] = v;
  }
  // city.ts:1323 sinkDistantUnder: every way running DISTANT_CUT_MIN m or more under the coarse surface takes the posts within DISTANT_CUT_REACH m of it
  // down to DISTANT_CUT_SINK m under its own level. The ways: this tile's and its eight neighbours' (edgesIn is bucketed by the way's first point)
  if (geo::DISTANT_CUT) {
    const auto& H0 = t.heights;
    auto coarse = [&](double x, double z) {
      const double fc = std::max(0.0, std::min(t.cols - 1.001, (x - t.x0) / t.step)), fr = std::max(0.0, std::min(t.rows - 1.001, (z - t.z0) / t.step));
      const double c = std::floor(fc), r = std::floor(fr), u = fc - c, v = fr - r;
      const size_t k = (size_t)(r * t.cols + c);
      return ((double)H0[k] * (1 - u) + (double)H0[k + 1] * u) * (1 - v) + ((double)H0[k + (size_t)t.cols] * (1 - u) + (double)H0[k + (size_t)t.cols + 1] * u) * v;
    };
    const double R = std::ceil(geo::DISTANT_CUT_REACH / t.step);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
      const auto* es = city.edgesIn.find(geo::tileKeyStr(tx + dx, tz + dz));
      if (!es) continue;
      for (const geo::PackedEdge& e : *es) {
        if (!e.heights || e.heights->empty() || e.bridge || (e.tunnel && !e.cut)) continue;
        const auto pts = geo::unpackPoints(e.points);
        const auto& eh = *e.heights;
        for (size_t p = 1; p < pts.size(); p++) {
          const auto a = pts[p - 1], b = pts[p];
          const double n = std::max(1.0, std::ceil(std::hypot(b.x - a.x, b.z - a.z) / (t.step / 2)));
          for (double q = 0; q <= n; q++) {
            const double f = q / n, x = a.x + (b.x - a.x) * f, z = a.z + (b.z - a.z) * f, h = eh[p - 1] + (eh[p] - eh[p - 1]) * f;
            if (h > coarse(x, z) - geo::DISTANT_CUT_MIN) continue;
            const double pc = std::floor((x - t.x0) / t.step), pr = std::floor((z - t.z0) / t.step);
            for (double r = std::max(r0, pr - R + 1); r <= std::min(r1 + 1, pr + R); r++)
              for (double c = std::max(c0, pc - R + 1); c <= std::min(c1 + 1, pc + R); c++) {
                double& v = y[(size_t)((r - r0) * W + (c - c0))];
                if (v > h - geo::DISTANT_CUT_SINK) v = h - geo::DISTANT_CUT_SINK;
              }
          }
        }
      }
    }
  }
  if (ground) {
    for (const geo::MeshBuilder* mb : *ground) {
      const std::vector<double>& P = mb->positions;
      for (size_t t3 = 0; t3 + 2 < mb->indices.size(); t3 += 3) {
        double lo = INFINITY, xa = INFINITY, xb = -INFINITY, za = INFINITY, zb = -INFINITY;
        for (int k = 0; k < 3; k++) {
          const size_t v = (size_t)mb->indices[t3 + (size_t)k] * 3;
          lo = std::min(lo, P[v + 1]); xa = std::min(xa, P[v]); xb = std::max(xb, P[v]); za = std::min(za, P[v + 2]); zb = std::max(zb, P[v + 2]);
        }
        // the cells the triangle's box touches, and their four posts (a triangle is above its lowest vertex everywhere)
        const long ca = std::max((long)c0, (long)std::floor((xa - t.x0) / step)), cb = std::min((long)c1, (long)std::floor((xb - t.x0) / step));
        const long ra = std::max((long)r0, (long)std::floor((za - t.z0) / step)), rb = std::min((long)r1, (long)std::floor((zb - t.z0) / step));
        for (long r = ra; r <= rb; r++) for (long c = ca; c <= cb; c++)
          for (int dj = 0; dj < 2; dj++) for (int di = 0; di < 2; di++) {
            double& v = y[(size_t)((r - (long)r0 + dj) * W + (c - (long)c0 + di))];
            if (v > lo) v = lo;
          }
      }
    }
  }
  // city.ts:1456 the cells (one vertex per post, uvs = world metres from the grid's corner, colour 0.5 grey with kind 0)
  out.positions.reserve((size_t)(W * H) * 3);
  for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
    const double x = t.x0 + (c0 + i) * t.step, z = t.z0 + (r0 + j) * t.step;
    out.positions.insert(out.positions.end(), {x, y[(size_t)(j * W + i)] - DISTANT_PORT_SINK, z});
    out.normals.insert(out.normals.end(), {0, 1, 0});
    out.uvs.insert(out.uvs.end(), {x - t.x0, z - t.z0});
    out.colors.insert(out.colors.end(), {0.5, 0.5, 0.5, 0});
  }
  for (int j = 0; j + 1 < H; j++) for (int i = 0; i + 1 < W; i++) {
    const uint32_t a = (uint32_t)(j * W + i), b = a + 1, cc = (uint32_t)((j + 1) * W + i + 1), d = (uint32_t)((j + 1) * W + i);
    out.indices.insert(out.indices.end(), {a, b, cc, a, cc, d});  // MeshBuilder.quad's winding for these corners facing up (city.ts:1457)
  }
  return out;
}

}  // namespace gp
