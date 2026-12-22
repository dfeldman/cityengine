// lamp_port.h -- the street lamps' light after dark (render/lamp-glow.ts): the Godot side of port/geo/lamp_glow.hpp.
// The geometry (pool fans + halo quads, one `lampglow:k` mesh per tile) is built by the tile pipeline (geo::lampGlowTile) whenever geo::LAMP_NIGHT > 0; this header only
// decides that (look night > 0, env GP_NOLAMPS=1 turns it off) and dresses the part: shaders/lamp-glow.gdshader, additive, `night` + `fogDensity` from the look.
// Mobile tier: like the web, ONE additive draw per tile and no real lights (src/tier.ts has no lamp light; lamp-glow.ts "no per-frame work at all").
// The lamp heads' own glow (models.ts EMIT, vertex alpha 0.4..0.9) is the cartoon-material-static shader's `night` term, already ported.
#pragma once
#include <cstdlib>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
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
}  // namespace lamps
