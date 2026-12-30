// lamp_port.h -- the street lamps' light after dark (render/lamp-glow.ts): the Godot side of runtime/geo/lamp_glow.hpp.
// The geometry (pool fans + halo quads, one `lampglow:k` mesh per tile) is built by the tile pipeline (geo::lampGlowTile) whenever geo::LAMP_NIGHT > 0; this header only
// decides that (look night > 0, env GP_NOLAMPS=1 turns it off) and dresses the part: shaders/lamp-glow.gdshader, additive, `night` + `fogDensity` from the look.
// Mobile tier: like the web, ONE additive draw per tile and no real lights (src/tier.ts has no lamp light; lamp-glow.ts "no per-frame work at all").
// The lamp heads' own glow (models.ts EMIT, vertex alpha 0.4..0.9) is the cartoon-material-static shader's `night` term, already ported.
#pragma once
#include "tune.hpp"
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
  m->set_shader_parameter("fogDensity", (float)s.d.fogDensity); m->set_shader_parameter("wetness", (float)s.WETNESS);
}
/** the lamps within LAMP_NEAR of the rider go to the traced light (engine: the nearest MAX_LAMPS shine on things). Called each frame, works when the rider has moved or tiles came */
TUNE(double, LAMP_NEAR, 170); TUNE(float, LAMP_REACH, 27); TUNE(float, LAMP_POWER, 3.7f); TUNE(float, LAMP_G, 0.83f); TUNE(float, LAMP_B, 0.60f); TUNE(double, LAMP_OLD, 0.22); TUNE(double, LAMP_AREA, 170);   // (a white lamp's green and blue; the share of districts that still have the old orange ones, and their size, m)   // x its colour, over the square of the distance
TUNE(float, MAST_PART, 0.6f); TUNE(float, MAST_REACH, 21); TUNE(float, MAST_GLOBE, 0.75f);   // the tall lanterns of parks and quays: of a street lamp; their glass shines all round, up into the crowns
TUNE(double, LANTERN_NEAR, 48); TUNE(float, LANTERN_REACH, 11);   // the lanterns of the covered walks: only near the rider (there is room for few lamps), and they do not reach far
/** the lights of the rider's own bike: on from dusk to dawn, a warm white pool ahead and a weak red one behind; `y` the road under him, `slope` its rise */
TUNE(double, UNDER_NEAR, 90); TUNE(float, UNDER_REACH, 12); TUNE(double, UNDER_DAY, 7); TUNE(double, UNDER_NIGHT, 0.8);   // the lamps beneath decks and in tunnels (geo/underpass.hpp): lit day and night; by day the eye is less open, so they are fed brighter
struct BikeLights { bool on = false; double x = 0, y = 0, z = 0, heading = 0, slope = 0; };
TUNE(double, BIKE_FROM_NIGHT, 0.3); TUNE(double, BIKE_AHEAD, 2.6); TUNE(double, BIKE_UP, 0.8); TUNE(double, BIKE_REACH, 12); TUNE(double, BIKE_POWER, 1.5);   // from which NIGHT they are lit; where the white pool's middle hangs, metres; how far it goes; how bright (a street lamp: 3.4)
TUNE(double, TAIL_BEHIND, 0.9); TUNE(double, TAIL_REACH, 5); TUNE(double, TAIL_POWER, 0.5);   // the red one
inline bool& warmTown() { static bool w = false; return w; }   // Paris: its white lamps are a good deal yellower (LAMP_YELLOW, on the scale of `warm`)
TUNE(float, LAMP_YELLOW, 0.32f);
inline bool bikeLit() { return lk::state().NIGHT > BIKE_FROM_NIGHT; }
inline void feed(double x, double z, const BikeLights& bike = {}) {
  static std::vector<eng::Lamp> street; static bool had = false;
  static double ax = 1e9, az = 1e9; static int seen = -1; geo::LampBook& b = geo::lampBook(); std::lock_guard<std::mutex> g(b.mu); const bool lit = wanted() > 0; static bool wasLit = false; const bool same = lit == wasLit && seen == b.version && std::hypot(x - ax, z - az) < 5; if (same && !bike.on && !had) return; had = bike.on; if (!same) { seen = b.version; ax = x; az = z; wasLit = lit; std::vector<eng::Lamp>& out = street; out.clear();
  for (auto it = b.tiles.begin(); it != b.tiles.end();) { if (!gq::cfg().nightLights && it->first.rfind("nl:", 0) == 0) { ++it; continue; } bool near = it->second.empty(); for (auto& L : it->second) { const double d = std::hypot(L.x - x, L.z - z); near |= d < 1500; if (L.always && d < UNDER_NEAR) { const float k = L.part * (float)(UNDER_DAY + (UNDER_NIGHT - UNDER_DAY) * lk::state().NIGHT) * (float)std::clamp((UNDER_NEAR - d) / 25, 0.0, 1.0); out.push_back({L.x, L.y, L.z, -UNDER_REACH, k, k * 0.80f, k * 0.54f}); } if (L.always || d > LAMP_NEAR || !lit) continue; const double area = std::sin(std::floor(L.x / LAMP_AREA) * 127.1 + std::floor(L.z / LAMP_AREA) * 311.7) * 43758.5453; const float w = std::max(L.warm, area - std::floor(area) < LAMP_OLD ? 0.8f : warmTown() ? LAMP_YELLOW : 0.f); if (L.part < 1) { const float k = LAMP_POWER * L.part * (float)std::clamp((LANTERN_NEAR - d) / 15, 0.0, 1.0); if (k > 0) out.push_back({L.x, L.y, L.z, LANTERN_REACH, k, k * 0.74f, k * 0.46f}); continue; } if (it->first.rfind("nl:", 0) == 0) { const float k = LAMP_POWER * MAST_PART; out.push_back({L.x, L.y, L.z, MAST_REACH, k, k * (LAMP_G - 0.34f * L.warm), k * (LAMP_B - 0.44f * L.warm), MAST_GLOBE}); continue; } out.push_back({L.x, L.y, L.z, LAMP_REACH, LAMP_POWER, LAMP_POWER * (LAMP_G - 0.34f * w), LAMP_POWER * (LAMP_B - 0.44f * w)}); } it = near ? std::next(it) : b.tiles.erase(it); } }
  std::vector<eng::Lamp> all; all.reserve(street.size() + 2); const double s = std::sin(bike.heading), c = std::cos(bike.heading); const float p = (float)BIKE_POWER, r = (float)TAIL_POWER;
  if (bike.on) { all.push_back({(float)(bike.x + s * BIKE_AHEAD), (float)(bike.y + bike.slope * BIKE_AHEAD + BIKE_UP), (float)(bike.z + c * BIKE_AHEAD), (float)BIKE_REACH, p, p * 0.86f, p * 0.62f}); all.push_back({(float)(bike.x - s * TAIL_BEHIND), (float)(bike.y - bike.slope * TAIL_BEHIND + BIKE_UP), (float)(bike.z - c * TAIL_BEHIND), (float)TAIL_REACH, r, r * 0.05f, r * 0.03f}); }
  all.insert(all.end(), street.begin(), street.end()); eng::lamps(std::move(all));
}
}  // namespace lamps
