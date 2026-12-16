// carkit/builder.hpp — assetkit/carkit/src/geometry/builder.ts: a flat-shaded triangle soup with a ROLE per vertex.
// Positions/normals/colours are accumulated as doubles (JS numbers) and narrowed to float32 only in build(), exactly as Float32Array does.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "../jsnum.hpp"
#include "spec.hpp"

namespace geo {
namespace carkit {

using V3 = std::array<double, 3>;  // builder.ts:15

// builder.ts:18  Role (what a face is, for the material; stored per vertex as a float)
namespace Role {
constexpr int FIXED = 0, PAINT = 1, PAINT2 = 2, GLASS = 3, HEAD = 4, TAIL = 5, IND_L = 6, IND_R = 7, REVERSE = 8, BEACON_A = 9, BEACON_B = 10,
              SIGN = 11, CHECKER = 12, TAXI_LAMP = 13, LETTER = 14, LETTER_PAINT = 15, LETTER_PAINT2 = 16;
}
using RoleId = int;

// builder.ts:49
struct GeometryData {
  std::vector<float> positions, normals, colors /*rgba*/, roles, uvs, labelIds;
  std::vector<std::string> labels;  // text, U+0001, aspect to one decimal
  std::vector<uint32_t> indices;
};

constexpr double LABEL_ASPECT = 8;  // builder.ts:66
constexpr Rgb WHITE{1, 1, 1};       // builder.ts:68

struct Builder {
  double alpha = 1;  // builder.ts:72
  std::vector<double> positions, normals, colors, roles, uvs, labelIds;
  std::vector<std::string> labels;

  // builder.ts:83  One triangle whose outward normal is (b - a) x (c - a). Degenerate triangles are dropped.
  void tri(const V3& a, const V3& b, const V3& c, RoleId role, const Rgb& colour = WHITE) {
    double ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2];
    double vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
    double nx = uy * vz - uz * vy;
    double ny = uz * vx - ux * vz;
    double nz = ux * vy - uy * vx;
    double len = jsHypot({nx, ny, nz});
    if (len < 1e-9) return;
    nx /= len; ny /= len; nz /= len;
    for (const V3* p : {&a, &b, &c}) {
      positions.insert(positions.end(), {(*p)[0], (*p)[1], (*p)[2]});
      normals.insert(normals.end(), {nx, ny, nz});
      colors.insert(colors.end(), {colour[0], colour[1], colour[2], alpha});
      roles.push_back(role);
      uvs.insert(uvs.end(), {0.0, 0.0});
      labelIds.push_back(-1);
    }
  }

  // builder.ts:109  A label: `text` across a flat quad (corners as the viewer sees them), facing `outward`.
  void label(const std::string& text, const V3& bl, const V3& br, const V3& tr, const V3& tl, const V3& outward, RoleId role, const Rgb& colour = WHITE) {
    double aspect = jsMin(LABEL_ASPECT, jsMax(1, jsHypot({br[0] - bl[0], br[1] - bl[1], br[2] - bl[2]}) /
                                                     jsMax(1e-6, jsHypot({tl[0] - bl[0], tl[1] - bl[1], tl[2] - bl[2]}))));
    std::string key = text + "\x01" + jsToFixed(jsRound(aspect * 2) / 2, 1);
    int id = -1;
    for (size_t i = 0; i < labels.size(); i++) if (labels[i] == key) { id = (int)i; break; }
    if (id < 0) { id = (int)labels.size(); labels.push_back(key); }
    double ux = br[0] - bl[0], uy = br[1] - bl[1], uz = br[2] - bl[2];
    double vx = tr[0] - bl[0], vy = tr[1] - bl[1], vz = tr[2] - bl[2];
    double dot = (uy * vz - uz * vy) * outward[0] + (uz * vx - ux * vz) * outward[1] + (ux * vy - uy * vx) * outward[2];
    struct P { const V3* p; double u, v; };
    P tris[2][3];
    if (dot > 0) {
      tris[0][0] = {&bl, 0, 0}; tris[0][1] = {&br, 1, 0}; tris[0][2] = {&tr, 1, 1};
      tris[1][0] = {&bl, 0, 0}; tris[1][1] = {&tr, 1, 1}; tris[1][2] = {&tl, 0, 1};
    } else {
      tris[0][0] = {&bl, 0, 0}; tris[0][1] = {&tr, 1, 1}; tris[0][2] = {&br, 1, 0};
      tris[1][0] = {&bl, 0, 0}; tris[1][1] = {&tl, 0, 1}; tris[1][2] = {&tr, 1, 1};
    }
    for (auto& t : tris) {
      size_t n0 = positions.size();
      tri(*t[0].p, *t[1].p, *t[2].p, role, colour);
      if (positions.size() == n0) continue;
      size_t v0 = n0 / 3;
      for (size_t k = 0; k < 3; k++) {
        uvs[(v0 + k) * 2] = t[k].u;
        uvs[(v0 + k) * 2 + 1] = t[k].v;
        labelIds[v0 + k] = id;
      }
    }
  }

  // builder.ts:138  A quad a->b->c->d, wound like `tri`
  void quad(const V3& a, const V3& b, const V3& c, const V3& d, RoleId role, const Rgb& colour = WHITE) {
    tri(a, b, c, role, colour);
    tri(a, c, d, role, colour);
  }

  // builder.ts:144  A quad whose winding is chosen so its normal points along `hint` (for lathed parts like wheels)
  void quadToward(const V3& a, const V3& b, const V3& c, const V3& d, const V3& hint, RoleId role, const Rgb& colour = WHITE) {
    double ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2];
    double vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
    double dot = (uy * vz - uz * vy) * hint[0] + (uz * vx - ux * vz) * hint[1] + (ux * vy - uy * vx) * hint[2];
    if (std::fabs(dot) < 1e-12) {
      double wx = d[0] - a[0], wy = d[1] - a[1], wz = d[2] - a[2];
      dot = (vy * wz - vz * wy) * hint[0] + (vz * wx - vx * wz) * hint[1] + (vx * wy - vy * wx) * hint[2];
    }
    if (dot >= 0) quad(a, b, c, d, role, colour);
    else quad(d, c, b, a, role, colour);
  }

  // builder.ts:158  A convex (or star-shaped about its centroid) polygon, wound like `tri`
  void fan(const std::vector<V3>& pts, RoleId role, const Rgb& colour = WHITE) {
    V3 c{0, 0, 0};
    for (auto& p : pts) { c[0] += p[0]; c[1] += p[1]; c[2] += p[2]; }
    c[0] /= (double)pts.size(); c[1] /= (double)pts.size(); c[2] /= (double)pts.size();
    for (size_t i = 0; i < pts.size(); i++) tri(c, pts[i], pts[(i + 1) % pts.size()], role, colour);
  }

  // builder.ts:170  An axis-aligned box from its min and max corners, every edge chamfered by `bevel` (0 for a plain box)
  void box(const V3& min, const V3& max, RoleId role, const Rgb& colour = WHITE, double bevel = 0) {
    double x0 = min[0], y0 = min[1], z0 = min[2];
    double x1 = max[0], y1 = max[1], z1 = max[2];
    double b = jsMin(jsMin(jsMin(bevel, (x1 - x0) / 3), (y1 - y0) / 3), (z1 - z0) / 3);
    if (b <= 0) {
      quad({x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}, role, colour);  // +z
      quad({x1, y0, z0}, {x0, y0, z0}, {x0, y1, z0}, {x1, y1, z0}, role, colour);  // -z
      quad({x1, y0, z1}, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, role, colour);  // +x
      quad({x0, y0, z0}, {x0, y0, z1}, {x0, y1, z1}, {x0, y1, z0}, role, colour);  // -x
      quad({x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0}, role, colour);  // +y
      quad({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1}, role, colour);  // -y
      return;
    }
    auto ring = [&](double inset, double z) -> std::vector<V3> {
      double e = b - inset;
      double xa = x0 + inset, xb = x1 - inset, ya = y0 + inset, yb = y1 - inset;
      return {{xa + e, ya, z}, {xb - e, ya, z}, {xb, ya + e, z}, {xb, yb - e, z}, {xb - e, yb, z}, {xa + e, yb, z}, {xa, yb - e, z}, {xa, ya + e, z}};
    };
    std::vector<std::vector<V3>> rings = {ring(b, z0), ring(0, z0 + b), ring(0, z1 - b), ring(b, z1)};
    sweep(rings, role, colour);
  }

  // builder.ts:197  Quads between consecutive rings, then the two end caps
  void sweep(const std::vector<std::vector<V3>>& rings, const std::function<RoleId(int, int)>& roleOf, const Rgb& colour = WHITE) {
    size_t n = rings[0].size();
    for (size_t r = 0; r + 1 < rings.size(); r++) {
      const auto& A = rings[r];
      const auto& B = rings[r + 1];
      for (size_t i = 0; i < n; i++) {
        size_t j = (i + 1) % n;
        quad(A[i], A[j], B[j], B[i], roleOf((int)i, (int)r), colour);
      }
    }
    std::vector<V3> first(rings[0].rbegin(), rings[0].rend());
    fan(first, roleOf(-1, 0), colour);
    fan(rings.back(), roleOf(-2, (int)rings.size() - 1), colour);
  }
  void sweep(const std::vector<std::vector<V3>>& rings, RoleId role, const Rgb& colour = WHITE) {
    sweep(rings, [role](int, int) { return role; }, colour);
  }

  // builder.ts:211  Append another builder's triangles, transformed by `f`
  void append(const Builder& other, const std::function<V3(const V3&)>& f = [](const V3& p) { return p; }) {
    for (size_t i = 0; i < other.positions.size(); i += 9) {
      auto pt = [&](size_t k) { return f({other.positions[i + k], other.positions[i + k + 1], other.positions[i + k + 2]}); };
      size_t ci = (i / 3) * 4;
      tri(pt(0), pt(3), pt(6), (RoleId)other.roles[i / 3], {other.colors[ci], other.colors[ci + 1], other.colors[ci + 2]});
    }
  }

  size_t triangles() const { return positions.size() / 9; }  // builder.ts:220

  // builder.ts:222  build — indices list each triangle a, c, b (Babylon is left-handed); everything narrowed to float32
  GeometryData build() const {
    size_t n = positions.size() / 3;
    GeometryData g;
    g.indices.resize(n);
    for (size_t i = 0; i < n; i += 3) { g.indices[i] = (uint32_t)i; g.indices[i + 1] = (uint32_t)(i + 2); g.indices[i + 2] = (uint32_t)(i + 1); }
    auto f32 = [](const std::vector<double>& v) { return std::vector<float>(v.begin(), v.end()); };
    g.positions = f32(positions); g.normals = f32(normals); g.colors = f32(colors); g.roles = f32(roles); g.uvs = f32(uvs); g.labelIds = f32(labelIds);
    g.labels = labels;
    return g;
  }
};

}  // namespace carkit
}  // namespace geo
