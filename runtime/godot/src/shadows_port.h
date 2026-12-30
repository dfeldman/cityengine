// shadows_port.h — the Medium tier's baked building shadows (src/render/shadows.ts + the city.ts:7018 call site), per tile.
//   worker thread:  TileShadows::add(env, call) from buildingsStep's observe hook, then finish(city, out) adds one hard and one soft Part to the tile's ground parts
//   main thread:    sp::material(part.mat) -> the multiply-blend ShaderMaterial (runtime/godot/shaders/port/shadows.gdshader, shadows-soft.gdshader)
// Env: GP_NOBAKEDSHADOWS=1 turns them off (this is city.ts `off.has('shadows')`).
#pragma once
#include "tune.hpp"
#include <string>
#include "ground_port.h"
#include "city_buildings.hpp"
#include "shadows.hpp"

namespace sp {
using namespace godot;

// tunables. Render priority: after the painted ground layers (ground_port.h PRI_*; the shadows are transparent, so after every opaque anyway) and the
// penumbra after every hard core (city.ts:1964 SHADOW_RANK: shadowSoft 2 after the hard shadow 0)
TUNE(int, PRI_SHADOW, -4); TUNE(int, PRI_SHADOW_SOFT, -3);
// shadows.ts:107 the fog fade is exp(-depth * fogDensity * 1.6) with the material's own constant density (the daylight fog does not reach it)
TUNE(float, FOG_DENSITY, 0.0016f);
// shadows.ts:374 HARD_SHADE, and softened(): shadows.ts:166 lerp toward white by 0.78 * OVERCAST
constexpr double HARD_SHADE[3] = {0.62, 0.645, 0.72};
TUNE(double, OVERCAST_LIFT, 0.78);
// shadows.ts:376 under leaves the light is a little greener than under a wall
constexpr double LEAF_SHADE[3] = {0.63, 0.67, 0.7};

inline bool enabled() { const char* e = std::getenv("GP_NOBAKEDSHADOWS"); return !(e && *e && std::string(e) != "0"); }

struct TileShadows {
  geo::MeshBuilder hard, soft;
  geo::shadows::XZv off{0, 0};
  bool on = true;
  long n = 0;
  TileShadows();
  /** city.ts:7018: one building's shadow (called with the building's plan before it is built) */
  void add(geo::BuildingsEnv& env, const geo::BuildingCall& c);
  /** city.ts:7024-7041: drape (terrain.drapeSteps) and add the tile's shadow meshes as ground parts (materials "shadow" / "shadowSoft") */
  void finish(geo::CityData& city, const std::string& key, gp::TileGround& out);
};

/** main thread: the shared material of a Part with mat "shadow" or "shadowSoft" (empty Ref for anything else) */
Ref<ShaderMaterial> material(const std::string& mat);
inline bool isShadowPart(const gp::Part& p) { return p.mat == "shadow" || p.mat == "shadowSoft" || p.mat == "shadowLeaf"; }

/** vegetation.ts:180 castShadows: the tile's tree shade (veg_port.h VegTile::leaf, already draped) as a ground part drawn with leafMaterial (shadows.ts:346; material "shadowLeaf"). It writes the shadow stencil like the hard shadows, drawn before the penumbra skirts (city.ts SHADOW_RANK) */
inline void addLeafPart(gp::TileGround& out, const geo::MeshBuilder& leaf, const std::string& key) {
  if (leaf.indices.empty()) return;
  gp::Part p; p.name = "shadow:trees:" + key; p.mat = "shadowLeaf"; p.pri = PRI_SHADOW;
  p.d = gp::pack(leaf, true);  // COLOR carries (darkness, edge, solid, seed) to the shader
  p.nv = p.d.P.size(); p.nt = p.d.I.size() / 3;
  p.mesh = gp::toMesh(p.d, false); p.d = gp::PackedMesh();
  out.parts.push_back(std::move(p));
}
/** main thread, once a frame: shadows.ts:368 the leaf gaps drift in the wind (`time` = performance.now() / 1000) */
void tick(double seconds);
}  // namespace sp
