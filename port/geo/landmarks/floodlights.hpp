// floodlights.hpp — a landmark's own floodlights at night: how bright and how white each face is, written into its uv (shaders/cartoon-material-static.gdshaderinc `beams`). Without it a landmark
// has the lamps at its foot only (landmark-surface.gdshaderinc lmFlood), which leave a dome dark and light a sheet of lead or copper hardly at all.
#pragma once
#include "models.hpp"
namespace geo {
struct Beam { double strength = 0, white = 0; };   // strength 1: as at the foot of a monument; white 0 amber .. 1 near white
/** fn(position, normal, colour) for every vertex from `from` on; strength <= 0 leaves the face as it is. Not for faces whose uv says something else (the Louvre's stone) */
template <class F> inline void floodlights(MeshBuilder& m, F fn, size_t from = 0) {
  for (size_t i = from; i < m.positions.size() / 3 && i * 2 + 1 < m.uvs.size(); i++) {
    const V3 p{m.positions[i * 3], m.positions[i * 3 + 1], m.positions[i * 3 + 2]}, n{m.normals[i * 3], m.normals[i * 3 + 1], m.normals[i * 3 + 2]}; const Rgb c{m.colors[i * 4], m.colors[i * 4 + 1], m.colors[i * 4 + 2]};
    const Beam b = fn(p, n, c); if (b.strength > 0) { m.uvs[i * 2] = -7000 - 100 * std::clamp(b.white, 0.0, 1.0); m.uvs[i * 2 + 1] = b.strength; }
  }
}
}  // namespace geo
