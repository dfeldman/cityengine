// veg_gen.h — on-device tree generation: the interface to runtime/geo/treekit (kept in its own translation unit: treekit's `truthy` clashes with city_furniture's).
// Library index: (species, seed, set-list) per shipped GLB name, from tools/{deciduousgen,conifergen}/library.json (assetkit) and tools/sftrees/library*.json (repo).
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace vg {
struct GenIn { int gen = 0; std::string species; int64_t seed = 0; std::vector<std::string> sets; std::string texDir; };  // gen: 0 deciduous, 1 conifer, 2 sf
struct GenMesh { std::vector<float> pos, nrm, uv, col; std::vector<int32_t> idx; };  // TS frame (x, z, y of the Blender arrays), v flipped as the glTF exporter does; col = rgb
struct GenTree { GenMesh lod[3][2]; std::string barkTex, leafTex; };                  // [lod][0 bark, 1 leaves]
// fills `out` for every library tree whose GLB name is in fileDir (file -> its directory; the textures are <dir>/textures)
void loadLibrary(const std::string& repo, const std::string& kit, const std::map<std::string, std::string>& fileDir, std::map<std::string, GenIn>& out);
bool generate(const GenIn& in, GenTree& out);  // false: could not (missing species file ...); the caller falls back to the GLB
}  // namespace vg
