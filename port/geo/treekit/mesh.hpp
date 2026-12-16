// treekit/mesh.hpp — tools/treekit/mesh.py: tube sweep and leaf card into flat arrays
#pragma once
#include "spine.hpp"

namespace geo {
namespace treekit {

typedef std::array<double, 2> V2;
typedef std::array<double, 4> V4;
typedef std::array<int64_t, 3> Tri;

struct MeshData {  // mesh.py:20 (merged() is the arrays themselves: add() already offsets the indices)
  std::vector<V3> positions, normals;
  std::vector<V2> uvs;
  std::vector<V4> colors;
  std::vector<Tri> indices;
  size_t triangles() const { return indices.size(); }
  size_t count() const { return positions.size(); }
};

inline int radial_for(double radius, double scale = 1.0) {  // mesh.py:49
  double r = radius;
  int n;
  if (r > 0.30) n = 10;
  else if (r > 0.15) n = 8;
  else if (r > 0.06) n = 6;
  else if (r > 0.025) n = 5;
  else if (r > 0.010) n = 4;
  else n = 3;
  return std::max(3, (int)pyroundi((double)n * scale));
}

// ring-index list used by tube (mesh.py:75): range(0, n-1, stride) + [n-1]
inline std::vector<size_t> tube_rings(size_t npoints, int ring_stride) {
  std::vector<size_t> idx;
  for (size_t i = 0; i + 1 < npoints; i += (size_t)ring_stride) idx.push_back(i);
  idx.push_back(npoints - 1);
  return idx;
}
inline size_t tube_triangles(size_t npoints, int ring_stride, int radial) {  // quads 2 per cell + the tip cap
  size_t rings = tube_rings(npoints, ring_stride).size();
  return (rings - 1) * (size_t)radial * 2 + (size_t)radial;
}

// mesh.py:67. Appends to `m`. color is (r,g,b,a).
inline void tube(MeshData& m, const Spine& spine, int radial, double tile, V4 color, double flare = 0.0, double flare_span = 0.15,
                 int ring_stride = 1, double snow = 0.0) {
  std::vector<size_t> idx = tube_rings(spine.points.size(), ring_stride);
  size_t n_rings = idx.size();
  std::vector<double> arcAll = spine.arc();
  std::vector<V3> pts(n_rings), tgs(n_rings), nms(n_rings);
  std::vector<double> rad(n_rings), arc(n_rings);
  for (size_t i = 0; i < n_rings; i++) {
    pts[i] = spine.points[idx[i]]; tgs[i] = spine.tangents[idx[i]]; nms[i] = spine.normals[idx[i]];
    rad[i] = spine.radii[idx[i]]; arc[i] = arcAll[idx[i]];
  }
  if (flare > 0) {
    double den = std::max(arc.back(), 1e-9);
    for (size_t i = 0; i < n_rings; i++) {
      double ts = arc[i] / den;
      double f = clip(1 - ts / std::max(flare_span, 1e-6), 0, 1);
      rad[i] = rad[i] * (1 + flare * f * f);
    }
  }
  std::vector<double> ang(radial);
  {
    double step = (2 * PI) / (double)radial;  // np.linspace(0, 2pi, radial, endpoint=False)
    for (int j = 0; j < radial; j++) ang[j] = (double)j * step;
  }
  if (snow > 0) {  // every ring's u = 0 faces up
    for (size_t i = 0; i < n_rings; i++) {
      V3 proj = UP - tgs[i] * tgs[i].z;
      if (norm(proj) > 0.15) nms[i] = proj / norm(proj);
    }
  }
  std::vector<V3> bis(n_rings);
  for (size_t i = 0; i < n_rings; i++) bis[i] = cross(tgs[i], nms[i]);
  std::vector<double> cs(radial), sn(radial);
  for (int j = 0; j < radial; j++) { cs[j] = std::cos(ang[j]); sn[j] = std::sin(ang[j]); }
  size_t base = m.positions.size();
  for (size_t i = 0; i < n_rings; i++) {
    double reps = snow <= 0 ? std::max(1.0, pyround(2 * PI * rad[i] / tile)) : 1.0;
    for (int j = 0; j < radial; j++) {
      V3 ring = nms[i] * cs[j] + bis[i] * sn[j];
      m.positions.push_back(pts[i] + ring * rad[i]);
      m.normals.push_back(ring);
      m.uvs.push_back({reps * (ang[j] / (2 * PI)), arc[i] / tile});
    }
  }
  size_t tip = n_rings * (size_t)radial;
  m.positions.push_back(pts.back() + tgs.back() * rad.back() * 0.5);
  m.normals.push_back(tgs.back());
  m.uvs.push_back({0.5, arc.back() / tile + rad.back() / tile});
  for (size_t i = 0; i + 1 < n_rings; i++)
    for (int j = 0; j < radial; j++) {
      int64_t a = (int64_t)(i * radial + j), b = (int64_t)(i * radial + (j + 1) % radial), c = a + radial, d = b + radial;
      m.indices.push_back({(int64_t)base + a, (int64_t)base + c, (int64_t)base + b});
      m.indices.push_back({(int64_t)base + b, (int64_t)base + c, (int64_t)base + d});
    }
  for (int j = 0; j < radial; j++) {
    int64_t last = (int64_t)((n_rings - 1) * radial + j);
    m.indices.push_back({(int64_t)base + last, (int64_t)base + (int64_t)tip, (int64_t)base + (int64_t)((n_rings - 1) * radial + (j + 1) % radial)});
  }
  for (size_t k = base; k < m.positions.size(); k++) m.colors.push_back(color);
  if (snow > 0) {
    for (size_t i = 0; i < n_rings; i++) {
      double slope = 1 - std::fabs(tgs[i].z);
      for (int j = 0; j < radial; j++) {
        double topness = clip(cs[j], 0, 1);
        double keep = clip(snow * (0.25 + 0.75 * slope), 0, 1);
        double hide = 1 - topness * (1 - keep);
        double band = 0.45 + 0.55 * hide;
        V4& c = m.colors[base + i * radial + j];
        c[0] *= band; c[1] *= band; c[2] *= band;
      }
    }
  }
}

// mesh.py:128. uv_cell is (u0, pv0, u1, pv1) in image fractions, top-down.
inline void card(MeshData& m, V3 center, V3 along, V3 across, double width, double height, V3 normal, const double uv_cell[4],
                 V4 color, double fold = 0.0, double anchor = 0.0) {
  double u0 = uv_cell[0], pv0 = uv_cell[1], u1 = uv_cell[2], pv1 = uv_cell[3];
  double v0 = 1 - pv1, v1 = 1 - pv0;
  V3 a = normalize(along);
  V3 x = normalize(across - a * dot(across, a));
  V3 n = normalize(cross(a, x));
  V3 base = center - a * height * anchor;
  size_t b0 = m.positions.size();
  V3 nn = normalize(normal);
  if (fold <= 0.001) {
    V3 p[4] = {base - x * width / 2, base + x * width / 2, base + x * width / 2 + a * height, base - x * width / 2 + a * height};
    V2 uv[4] = {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}};
    for (int i = 0; i < 4; i++) { m.positions.push_back(p[i]); m.uvs.push_back(uv[i]); m.normals.push_back(nn); m.colors.push_back(color); }
    int64_t B = (int64_t)b0;
    m.indices.push_back({B + 0, B + 1, B + 2});
    m.indices.push_back({B + 0, B + 2, B + 3});
  } else {
    double lift = std::sin(fold / 2) * width / 2;
    double w = std::cos(fold / 2) * width / 2;
    double um = (u0 + u1) / 2;
    V3 p[6] = {base - x * w + n * lift, base, base + x * w + n * lift,
               base - x * w + n * lift + a * height, base + a * height, base + x * w + n * lift + a * height};
    V2 uv[6] = {{u0, v0}, {um, v0}, {u1, v0}, {u0, v1}, {um, v1}, {u1, v1}};
    for (int i = 0; i < 6; i++) { m.positions.push_back(p[i]); m.uvs.push_back(uv[i]); m.normals.push_back(nn); m.colors.push_back(color); }
    int64_t B = (int64_t)b0;
    m.indices.push_back({B + 0, B + 1, B + 4});
    m.indices.push_back({B + 0, B + 4, B + 3});
    m.indices.push_back({B + 1, B + 2, B + 5});
    m.indices.push_back({B + 1, B + 5, B + 4});
  }
}

}  // namespace treekit
}  // namespace geo
