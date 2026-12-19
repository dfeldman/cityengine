// ground_distant.h — the coarse ground drawn under every tile's own ground (render/city.ts:1358 distantGround + :1323 sinkDistantUnder), per tile.
// The TS draws one 20 m grid mesh in the base group under the real ground; wherever the real ground has a hole (steep triangles hidden behind a trench
// wall's face, WT_WALL_FACE_HIDE, a cut's edge) the backing shows as plain grass instead of the sky. Louvre test area: the hole beside the Tuileries
// tunnel's east mouth. Here each tile gets the cells whose centre it holds (the vertices are the same posts, so neighbours meet), built on the worker.
// Port-only: the TS draws it in a group of its own (depth cleared before the painted layers); with one depth buffer a coarse cell standing over a dip of
// the fine ground would hide the roads painted on it, so the whole backing is sunk DISTANT_PORT_SINK m (tunable; GP_DISTANT=0 turns it off).
#pragma once
#include <algorithm>
#include <chrono>
#include <optional>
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
// the SEA_PORT_SINK cap inside every sea ring (ground_port.h tile: city.ts:1583 wetAt), on top of the drawn-water test; GP_SEARING=0 turns it off
inline const bool SEA_RING_SINK_ON = [] { const char* e = std::getenv("GP_SEARING"); return !(e && *e && std::string(e) == "0"); }();
constexpr double SEA_RING_SINK_MAX = 2.0;  // (m over the sea) only base ground at most this high inside a sea ring is capped: the surf-burying shelf is ~1 m, higher is real rock
inline const bool SEA_RING_SINK_LOG = [] { const char* e = std::getenv("GP_SEARING"); return e && std::string(e) == "log"; }();  // GP_SEARING=log: per tile, how many were capped and how high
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

// ---- the far ground: city.ts:1358 distantGround over the WHOLE content box (not per tile) + its skirt, built once on the worker ----
// The TS draws the coarse grid over contentBounds(pkg) (city.ts:1253: the package box + 1500 m) in 800 m chunks, plus a 3 km skirt flat out from the grid's
// edge, so past the streamed tiles the land runs on to the horizon (Twin Peaks: the far city's ground; the Marina: the Marin headlands and the islands) and
// the sea plane (city.ts:1276 distantSea) shows only where that ground is under the sea. The port drew the backing per loaded tile only (distantTile above),
// so beyond the 7 x 7 tiles everything was the sea plane: an island city. FarGrid is the posts (with distantY0's river rule and DISTANT_PORT_SINK, so it
// meets distantTile's posts at a loaded tile's edge); ground_far.h makes the chunk meshes and leaves out the cells of the tiles that are drawn (their own
// ground and distantTile cover them: one depth buffer, a coarse cell over the fine ground would hide its roads). Not ported: sinkDistantUnder on the far
// posts (it lowers posts by trenches only as their tiles arrive; inside a drawn tile the port's distantTile does it, and from afar a 20 m cell over a cut
// does not read).
struct FarGrid {
  double x0 = 0, z0 = 0, step = 0;      // the strided grid (tier.ts groundStride; city.ts groundGrid)
  double ux0 = 0, uz0 = 0;              // the full grid's corner (the uvs' origin, city.ts:1452, whatever the stride's offset)
  long cols = 0, rows = 0;
  long ca = 0, ra = 0, nc = 0, nr = 0;  // the cells in the box: [ca, ca + nc) x [ra, ra + nr); posts one more each way
  std::vector<float> y;                 // (nr + 1) x (nc + 1) post heights, already less DISTANT_PORT_SINK
  geo::MeshBuilder skirt;               // city.ts:1481 the skirt beyond the grid's edge (and the four corners)
  double ms = 0;
  float at(long c, long r) const { return y[(size_t)((r - ra) * (nc + 1) + (c - ca))]; }
};

constexpr double FAR_SKIRT = 3000;  // city.ts:1487 `far`: the skirt's reach past the grid's edge (m)

/** city.ts:1358 distantGround's posts over contentBounds(pkg) at `stride` terrain steps, and its skirt; nullopt with no coarse grid */
inline std::optional<FarGrid> farGrid(geo::City& city, int stride, double TILE) {
  const geo::PackedTerrain* tp = city.terrain ? city.terrain->coarse() : nullptr;
  if (!tp || tp->heights.empty() || tp->step <= 0) return std::nullopt;
  const auto t0 = std::chrono::steady_clock::now();
  const geo::PackedTerrain& T0 = *tp;
  // city.ts:161 groundGrid: every k-th post
  const long k = std::max(1, stride);
  // port-only: at a stride the subsample starts on the first post that lies on a tile edge (the TS starts at post 0: its far ground is drawn under the
  // tiles, depth cleared; here a tile's cells are left out, so a coarse cell must not straddle a tile's edge: San Francisco's z0 -14300 with 40 m cells did)
  auto offs = [&](double o0) { for (long i = 0; i < 64; i++) { const double e = std::fmod(o0 + i * T0.step, TILE); if (std::abs(e) < 1e-6 || std::abs(std::abs(e) - TILE) < 1e-6) return i % k; } return 0L; };
  const long ox = k > 1 ? offs(T0.x0) : 0, oz = k > 1 ? offs(T0.z0) : 0;
  const long cols = (long)std::floor((T0.cols - 1 - ox) / k) + 1, rows = (long)std::floor((T0.rows - 1 - oz) / k) + 1;
  auto H = [&](long c, long r) { return (double)T0.heights[(size_t)((oz + r * k) * (long)T0.cols + ox + c * k)]; };
  FarGrid g; g.x0 = T0.x0 + ox * T0.step; g.z0 = T0.z0 + oz * T0.step; g.ux0 = T0.x0; g.uz0 = T0.z0; g.step = T0.step * (double)k; g.cols = cols; g.rows = rows;
  const double step = g.step;
  // city.ts:1253 contentBounds(pkg): the index's box + 1500 m (and its contentBox + 400 m)
  auto boxOf = [](const geo::Json& j) -> std::optional<geo::Box> { if (j.type != geo::Json::Obj) return std::nullopt; return geo::Box{j["x0"].n, j["x1"].n, j["z0"].n, j["z1"].n}; };
  const auto box = geo::contentBounds(boxOf(city.index["box"]), boxOf(city.index["contentBox"]));
  // city.ts:1384 inBox: a cell is drawn unless it lies wholly outside the box (boxMargin 0)
  long ca = 0, cb = cols - 2, ra = 0, rb = rows - 2;
  if (box) {
    ca = std::max(0L, (long)std::ceil((box->x0 - step - g.x0) / step)); cb = std::min(cols - 2, (long)std::floor((box->x1 - g.x0) / step));
    ra = std::max(0L, (long)std::ceil((box->z0 - step - g.z0) / step)); rb = std::min(rows - 2, (long)std::floor((box->z1 - g.z0) / step));
  }
  if (cb >= ca && rb >= ra) {
    g.ca = ca; g.ra = ra; g.nc = cb - ca + 1; g.nr = rb - ra + 1;
    // city.ts:1405 clampAt (the river's clamp, Terrain.river) over the posts and one ring round them, then :1413 distantY0
    const auto& rc = city.terrain->river();
    const long W = g.nc + 3, Hh = g.nr + 3;  // posts ca-1 .. cb+2
    std::vector<float> raw((size_t)(W * Hh), NAN), cl((size_t)(W * Hh), NAN);
    for (long j = 0; j < Hh; j++) for (long i = 0; i < W; i++) {
      const long c = ca - 1 + i, r = ra - 1 + j;
      if (c < 0 || r < 0 || c >= cols || r >= rows) continue;
      const double h = H(c, r);
      raw[(size_t)(j * W + i)] = (float)h;
      cl[(size_t)(j * W + i)] = (float)(rc ? rc(g.x0 + c * step, g.z0 + r * step, h) : h);
    }
    g.y.resize((size_t)((g.nr + 1) * (g.nc + 1)));
    for (long r = ra; r <= rb + 1; r++) for (long c = ca; c <= cb + 1; c++) {
      const long i = c - ca + 1, j = r - ra + 1;
      double v = cl[(size_t)(j * W + i)];
      if (rc) for (int dr = -1; dr <= 1; dr++) for (int dc = -1; dc <= 1; dc++) {
        if (!dr && !dc) continue;
        const float rw = raw[(size_t)((j + dr) * W + i + dc)], cn = cl[(size_t)((j + dr) * W + i + dc)];
        if (std::isnan(rw)) continue;
        if (cn < rw - 0.01) v = std::min(v, (double)cn + geo::DISTANT_BANK_LIFT);
      }
      g.y[(size_t)((r - ra) * (g.nc + 1) + (c - ca))] = (float)(v - DISTANT_PORT_SINK);
    }
  }
  // city.ts:1481 the skirt: FAR_SKIRT m out from the grid's edge, flat at the edge's own height (uvs as the TS's quads: 0..step x 0..far)
  const double far = FAR_SKIRT, X1 = g.x0 + (cols - 1) * step, Z1 = g.z0 + (rows - 1) * step;
  auto skirt = [&](geo::V3 a, geo::V3 b, double ox, double oz) {
    g.skirt.quad({a, b, geo::V3{b[0] + ox, b[1], b[2] + oz}, geo::V3{a[0] + ox, a[1], a[2] + oz}}, geo::V3{0, 1, 0},
                 {geo::V2{0, 0}, geo::V2{step, 0}, geo::V2{step, far}, geo::V2{0, far}}, geo::V3{0.5, 0.5, 0.5}, 0);
  };
  for (long c = 0; c + 1 < cols; c++) {
    const double xa = g.x0 + c * step, xb = xa + step;
    skirt({xa, H(c, 0), g.z0}, {xb, H(c + 1, 0), g.z0}, 0, -far);
    skirt({xa, H(c, rows - 1), Z1}, {xb, H(c + 1, rows - 1), Z1}, 0, far);
  }
  for (long r = 0; r + 1 < rows; r++) {
    const double za = g.z0 + r * step, zb = za + step;
    skirt({g.x0, H(0, r), za}, {g.x0, H(0, r + 1), zb}, -far, 0);
    skirt({X1, H(cols - 1, r), za}, {X1, H(cols - 1, r + 1), zb}, far, 0);
  }
  const double cs[4][6] = {{g.x0, g.z0, 0, 0, -1, -1}, {X1, g.z0, (double)cols - 1, 0, 1, -1}, {g.x0, Z1, 0, (double)rows - 1, -1, 1}, {X1, Z1, (double)cols - 1, (double)rows - 1, 1, 1}};
  for (const auto& q : cs) {
    const double cx = q[0], cz = q[1], h = H((long)q[2], (long)q[3]), sx = q[4], sz = q[5];
    g.skirt.quad({geo::V3{cx, h, cz}, geo::V3{cx + sx * far, h, cz}, geo::V3{cx + sx * far, h, cz + sz * far}, geo::V3{cx, h, cz + sz * far}}, geo::V3{0, 1, 0},
                 {geo::V2{0, 0}, geo::V2{far, 0}, geo::V2{far, far}, geo::V2{0, far}}, geo::V3{0.5, 0.5, 0.5}, 0);
  }
  g.ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  if (const char* e = std::getenv("GP_FARPROBE")) { double px, pz; if (std::sscanf(e, "%lf,%lf", &px, &pz) == 2 && g.nc > 0) {  // (debug: a post's raw / far height)
    const long c = std::max(g.ca, std::min(g.ca + g.nc, (long)std::lround((px - g.x0) / step))), r = std::max(g.ra, std::min(g.ra + g.nr, (long)std::lround((pz - g.z0) / step)));
    std::fprintf(stderr, "GP_FARPROBE %.0f,%.0f raw %.2f far %.2f box cells c %ld+%ld r %ld+%ld\n", g.x0 + c * step, g.z0 + r * step, H(c, r), (double)g.at(c, r), g.ca, g.nc, g.ra, g.nr); } }
  return g;
}

}  // namespace gp
