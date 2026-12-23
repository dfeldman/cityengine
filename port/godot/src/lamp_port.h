// lamp_port.h -- the street lamps' light after dark (render/lamp-glow.ts): the Godot side of port/geo/lamp_glow.hpp.
// The geometry (pool fans + halo quads, one `lampglow:k` mesh per tile) is built by the tile pipeline (geo::lampGlowTile) whenever geo::LAMP_NIGHT > 0; this header only
// decides that (look night > 0, env GP_NOLAMPS=1 turns it off) and dresses the part: shaders/lamp-glow.gdshader, additive, `night` + `fogDensity` from the look.
// Mobile tier: like the web, ONE additive draw per tile and no real lights (src/tier.ts has no lamp light; lamp-glow.ts "no per-frame work at all").
// The lamp heads' own glow (models.ts EMIT, vertex alpha 0.4..0.9) is the cartoon-material-static shader's `night` term, already ported.
#pragma once
#include <cstdlib>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <cmath>
#include "engine/trace.hpp"
#include "look_port.h"
#include "quality.h"
#include "lamp_glow.hpp"

namespace lamps {
using namespace godot;
/** whether any glow is built: the look is dark (daylight.hpp NIGHT > 0) and GP_NOLAMPS is not set. Read on the tile worker: look state is fixed before the first tile. */
inline double wanted() {
  static const bool off = std::getenv("GP_NOLAMPS") != nullptr && std::getenv("GP_NOLAMPS")[0] == '1';
  return off || !gq::cfg().lamps ? 0.0 : lk::state().NIGHT;
}
/** lamp-glow.ts:73 material(): shader + the two uniforms set once (NIGHT, DAYLIGHT.fogDensity) */
inline void material(const Ref<ShaderMaterial>& m) {
  // heap, never destroyed: a static Ref would be released at library unload, after Godot's teardown (segfault on exit)
  static Ref<Shader>& sh = *new Ref<Shader>();
  if (sh.is_null()) { sh.instantiate(); sh->set_code(String("shader_type spatial;\nrender_mode unshaded, blend_add, cull_disabled, depth_draw_never, fog_disabled;\n#include \"res://shaders/port/lamp-glow.gdshaderinc\"\n")); }
  m->set_shader(sh);
  const geo::daylight::State& s = lk::state();
  m->set_shader_parameter("night", (float)s.NIGHT);
  m->set_shader_parameter("fogDensity", (float)s.d.fogDensity);
}
/** the lamps within LAMP_NEAR of the rider go to the traced light (engine: the nearest MAX_LAMPS shine on things). Called each frame, works when the rider has moved or tiles came */
constexpr double LAMP_NEAR = 170; constexpr float LAMP_REACH = 19, LAMP_POWER = 9.5f;   // x its colour, over the square of the distance
inline void feed(double x, double z) {
  static double ax = 1e9, az = 1e9; static int seen = -1; geo::LampBook& b = geo::lampBook(); std::lock_guard<std::mutex> g(b.mu); if (seen == b.version && std::hypot(x - ax, z - az) < 5) return; seen = b.version; ax = x; az = z; std::vector<eng::Lamp> out;
  for (auto it = b.tiles.begin(); it != b.tiles.end();) { bool near = it->second.empty(); for (auto& L : it->second) { const double d = std::hypot(L.x - x, L.z - z); near |= d < 1500; if (d > LAMP_NEAR) continue; const float w = L.warm; out.push_back({L.x, L.y, L.z, LAMP_REACH, LAMP_POWER, LAMP_POWER * (0.72f - 0.30f * w), LAMP_POWER * (0.42f - 0.32f * w)}); } it = near ? std::next(it) : b.tiles.erase(it); }
  eng::lamps(std::move(out));
}
}  // namespace lamps
