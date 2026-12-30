// snap/mesh_hash.hpp — hashes of what the tile worker hands to the engine: packed arrays, finished meshes, instances.
#pragma once
#include "hash.hpp"

namespace snap {
using namespace godot;

inline void put(Hash& h, const Transform3D& t) {
  for (int c = 0; c < 3; c++) {
    const Vector3 v = t.basis.get_column(c);
    h << v.x << v.y << v.z;
  }
  h << t.origin.x << t.origin.y << t.origin.z;
}

/** a mesh made for the engine: every surface's bytes as they go to the GPU, levels of detail included */
inline long long put(Hash& h, const Mesh& m) {
  long long n = 0;
  for (const Surface& s : m.surfaces) {
    n += s.nv;
    h << s.nv << s.ni << s.stride << s.wide;
    h.bytes(s.vb.data(), s.vb.size());
    h.bytes(s.ib.data(), s.ib.size());
    for (const Surface::Lod& l : s.lods) h << l.error << l.first << l.count;
  }
  return n;
}

/** a worker's arrays before they are packed (gp::PackedMesh, the ride's MeshData) */
template <class M> long long putArrays(Hash& h, const M& d) {
  h.packed(d.P), h.packed(d.N), h.packed(d.U), h.packed(d.C), h.packed(d.I);
  if (d.hasU2) h.packed(d.U2);
  return (long long)d.P.size();
}

/** Only what is drawn: past `visible` lies what an earlier frame left, and how much room there is depends on the frames too. */
inline long long put(Hash& h, const MultiMesh& m) {
  const int n = m.visible < 0 ? m.count : std::min(m.count, m.visible);
  h << n << m.colors << m.custom;
  if (n == m.count) h.packed(m.buf);
  else if (n) h.bytes(m.buf.ptr(), (size_t)m.buf.size() / m.count * n * sizeof(*m.buf.ptr()));
  if (m.mesh.is_valid()) put(h, *m.mesh.ptr());
  return n;
}

}  // namespace snap
