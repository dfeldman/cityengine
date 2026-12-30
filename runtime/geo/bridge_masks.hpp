// bridge_masks.hpp — the Pont Neuf's mascarons: five stone heads (runtime/tools/masks-header.py writes bridge_masks_data.hpp from the models) set along the cornice.
// The bridge's builder reports where they hang (put); statues_port.cpp draws them in cells near the rider. Farther off the builder's own small blocks stand for them.
#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <vector>
#include "bridge_masks_file.hpp"
#include "mesh_builder.hpp"

namespace geo {
namespace masks {
inline double CELL = 40, NEAR = 45, FAR = 170;   // metres: the fine heads to NEAR, the coarse ones to FAR
inline double HEIGHT = 0.62, DEPTH = 0.36, SINK = 0.03;   // (Paris Musées' stones: about 60 cm high)
struct Spot { double x, y, z, nx, nz; int kind; };   // y: the head's top; n: out of the bridge's face
struct Store { std::mutex mu; std::map<std::string, std::vector<Spot>> by; std::atomic<int> version{0}; };
inline Store& store() { static Store s; return s; }
inline void put(const std::string& key, std::vector<Spot>&& v) {
  Store& s = store(); std::lock_guard<std::mutex> g(s.mu);
  if (s.by.count(key)) return;   // (a tile built again: the same bridge)
  s.by[key] = std::move(v); s.version++;
}
/** one head: x across the face, y up from the head's foot, z out of the wall, all in units of its height; ao 0..255 */
inline void add(MeshBuilder& out, const Spot& p, bool fine, const std::array<double, 3>& stone, double tag) {
  const auto& all = heads();
  if (all.empty()) return;
  const Head& h = all[(size_t)p.kind % all.size()][fine ? 0 : 1];
  const double q = 1.0 / 1000, y0 = p.y - HEIGHT, dz = DEPTH / (h.depth * q);
  auto P = [&](int i) -> V3 { const int16_t* v = h.v.data() + i * 4; const double a = v[0] * q * HEIGHT, b = v[1] * q * HEIGHT, c = v[2] * q * dz - SINK; return {p.x - p.nz * a + p.nx * c, y0 + b, p.z + p.nx * a + p.nz * c}; };   // (the world is left-handed: the viewer's right is (-nz, nx))
  std::vector<V3> pos((size_t)h.nv), nrm((size_t)h.nv, V3{0, 0, 0});
  for (int i = 0; i < h.nv; i++) pos[(size_t)i] = P(i);
  for (int t = 0; t < h.nt; t++) {
    const uint16_t *f = h.f.data() + t * 3; const V3 &a = pos[f[0]], &b = pos[f[1]], &c = pos[f[2]];
    const V3 u{b[0] - a[0], b[1] - a[1], b[2] - a[2]}, w{c[0] - a[0], c[1] - a[1], c[2] - a[2]}, n{u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
    for (int k = 0; k < 3; k++) for (size_t j = 0; j < 3; j++) nrm[f[k]][j] += n[j];
  }
  const uint32_t base = (uint32_t)out.vertexCount();
  for (int i = 0; i < h.nv; i++) {
    const V3& n = nrm[(size_t)i]; const double l = std::max(1e-9, std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2])), s = -1 / l, ao = 0.42 + 0.58 * h.v[i * 4 + 3] / 255.0;
    for (size_t j = 0; j < 3; j++) { out.positions.push_back(pos[(size_t)i][j]); out.normals.push_back(n[j] * s); }
    out.uvs.push_back(0); out.uvs.push_back(0);
    for (size_t j = 0; j < 3; j++) out.colors.push_back(stone[j] * ao);
    out.colors.push_back(tag);
  }
  for (int t = 0; t < h.nt * 3; t++) out.indices.push_back(base + h.f[t]);
}
}  // namespace masks
}  // namespace geo
