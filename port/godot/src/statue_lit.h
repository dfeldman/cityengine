// statue_lit.h — the GLB statues' own surface in the traced light: a picture (or one colour), and metal that shows what it reflects.
// They used the foliage's (foliage_lit.h): its gain of 1.6 made pale stone throw back more light than it got (they glowed), and it only took a metal's colour away (bronze and gilt were black).
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <mutex>
#include <string>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture2d.hpp>
namespace sl {
using namespace godot;
TUNE(float, PIC_GAIN, 1.6f);     // the models' pictures were made dark (and carry their own occlusion)
TUNE(float, PLAIN_GAIN, 0.8f);   // a named metal (statues.ts SHADERS)
TUNE(float, STONE_GAIN, 0.5f);   // a named stone: the table's are near white, weathered stone throws back a quarter to a third
TUNE(float, MIRROR, 0.35f);      // how much of a metal's reflection is the street itself, the rest the sky's soft light
inline Ref<Shader> shader(bool cut) {
  static std::mutex mu; static auto* c = new Ref<Shader>[2]; std::lock_guard<std::mutex> g(mu); Ref<Shader>& s = c[cut ? 1 : 0]; if (s.is_valid()) return s;
  std::string t = "shader_type spatial;\nrender_mode unshaded, depth_draw_opaque, cull_disabled;\n#define TRACED_DONE 1\n"
    "uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_enable;\nuniform bool has_tex = false;\nuniform vec3 col = vec3(1.0);\nuniform float gain = 1.0;\nuniform float metal = 0.0;\nuniform float rough = 0.8;\nuniform float mirror = 0.0;\nuniform float patina = 0.0;\n"
    "varying vec3 tW; varying vec3 tN;\n"
    "void vertex() { tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); }\n"
    "void fragment() {\n  vec4 t = has_tex ? texture(tex, UV) : vec4(1.0);\n";
  if (cut) t += "  if (t.a < 0.45) discard;\n";
  // patina (the generic library): 1 green copper with dark runs, 2 brown bronze with green in the hollows, 3 stone with rain runs and dark ledges
  t += "  float mt = metal;\n  if (patina > 0.5) { float up = normalize(tN).y, run = tr_noise(vec2((tW.x + tW.z) * 14.0, tW.y * 1.3)) * 0.65 + tr_noise(vec2((tW.x - tW.z) * 37.0, tW.y * 5.0)) * 0.35, cav = clamp(1.0 - t.r * 2.2, 0.0, 1.0);\n"
    "    if (patina < 1.5) t.rgb *= mix(vec3(0.42, 0.36, 0.33), vec3(1.0), smoothstep(0.25, 0.6, run + max(up, 0.0) * 0.4));\n"
    "    else if (patina < 2.5) { float g = smoothstep(0.55, 0.8, run + cav * 0.35 + max(up, 0.0) * 0.12); t.rgb *= mix(vec3(1.0), vec3(0.95, 2.0, 2.4), g * 0.7); mt *= 1.0 - g; }\n"
    "    else t.rgb *= mix(vec3(0.5, 0.49, 0.46), vec3(1.0), smoothstep(0.18, 0.55, run + 0.18 - max(up - 0.5, 0.0) * 0.35)); }\n";
  t += "  vec3 n = normalize(tN), v = normalize(tr_eye - tW); if (dot(n, v) < 0.0) n = -n;\n"
    "  TrMat m = tr_mat(min(t.rgb * col * COLOR.rgb * gain, vec3(0.85)), rough); m.metal = mt; m.mirror = mirror * mt;\n"
    "  ALBEDO = tr_air(tr_lit(m, tW, n, n, v), tW);\n}\n";
  s.instantiate(); s->set_code(String(t.c_str())); return s;
}
inline Ref<ShaderMaterial> material(const Ref<Texture2D>& tex, bool cut, const Color& c, float metal, float rough) {
  Ref<ShaderMaterial> m; m.instantiate(); m->set_shader(shader(cut));
  if (tex.is_valid()) { m->set_shader_parameter("tex", tex); m->set_shader_parameter("has_tex", true); }
  m->set_shader_parameter("col", Vector3(c.r, c.g, c.b)); m->set_shader_parameter("gain", tex.is_valid() ? PIC_GAIN : metal > 0.1f ? PLAIN_GAIN : STONE_GAIN);
  m->set_shader_parameter("metal", metal); m->set_shader_parameter("rough", rough); m->set_shader_parameter("mirror", MIRROR); return m;
}
}  // namespace sl
