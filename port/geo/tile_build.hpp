// The per-tile build record shared by the buildSteps sections (BUILDSTEPS-MAP.md): the builders city.ts declares at 3945-3970, the meshes pushed,
// and the golden's stream hashes (BUILDSTEPS-MAP.md section 7: FNV-1a 32 over the little-endian Float32 bytes of each stream, Uint32 for indices).
#pragma once
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "city_state.hpp"
#include "mesh_builder.hpp"

namespace geo {

// the renderingGroupId values (city.ts:323 GROUP)
namespace GROUP { constexpr int base = 0, areas = 1, corridor = 1, road = 2, walk = 3, building = 3; }

struct TileMesh { std::string name; int group = 0; std::string mat; MeshBuilder b; };

// the golden's hashes of one mesh
struct MeshHash { size_t nv = 0, ni = 0; uint32_t hP = 0, hN = 0, hU = 0, hC = 0, hI = 0; };
constexpr uint32_t FNV_BASIS = 0x811c9dc5u, FNV_PRIME = 0x01000193u;
inline uint32_t fnvBytes(uint32_t h, const unsigned char* p, size_t n) { for (size_t i = 0; i < n; i++) { h ^= p[i]; h *= FNV_PRIME; } return h; }
// Float32Array of a JS number array: round-to-nearest, NaN canonical
inline uint32_t hashF32(const std::vector<double>& v) {
  uint32_t h = FNV_BASIS;
  for (double d : v) {
    float f = (float)d;
    uint32_t u;
    if (std::isnan(f)) u = 0x7fc00000u; else std::memcpy(&u, &f, 4);
    const unsigned char b[4] = {(unsigned char)(u & 255), (unsigned char)((u >> 8) & 255), (unsigned char)((u >> 16) & 255), (unsigned char)(u >> 24)};
    h = fnvBytes(h, b, 4);
  }
  return h;
}
inline uint32_t hashU32(const std::vector<uint32_t>& v) {
  uint32_t h = FNV_BASIS;
  for (uint32_t u : v) { const unsigned char b[4] = {(unsigned char)(u & 255), (unsigned char)((u >> 8) & 255), (unsigned char)((u >> 16) & 255), (unsigned char)(u >> 24)}; h = fnvBytes(h, b, 4); }
  return h;
}
inline MeshHash hashMesh(const MeshBuilder& b) {
  MeshHash r;
  r.nv = b.positions.size() / 3; r.ni = b.indices.size();
  r.hP = hashF32(b.positions); r.hN = hashF32(b.normals); r.hU = hashF32(b.uvs); r.hC = hashF32(b.colors); r.hI = hashU32(b.indices);
  return r;
}

// city.ts:3945-3970 builders and the tile's derived lists. Pointers into City::edgesIn stay valid for the whole build (no ingest meanwhile).
struct TileBuild {
  std::string k;
  double tx = 0, tz = 0;
  std::vector<const PackedEdge*> aroundEdges;  // the 3x3 tiles' edges
  std::vector<const PackedEdge*> groundEdges;  // this tile's, not raised, not on a model's level
  std::vector<double> pads;                    // junction node ids
  // the builders
  MeshBuilder areas, sandOut, walks, markings, corridor, shadows, shadowSkirts, water;
  OMap<std::string, MeshBuilder> pagedOut, trails, roads;
  // the tile's AREA_MAX_EDGE / terrain step (city.ts:4038)
  double stepK = 20, AREA_MAX_EDGE = 8;
  std::vector<TileMesh> meshes;
  void push(const std::string& name, int group, const std::string& mat, MeshBuilder b) { meshes.push_back({name, group, mat, std::move(b)}); }
};

}  // namespace geo
