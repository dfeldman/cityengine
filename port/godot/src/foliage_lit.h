// foliage_lit.h — the trees' and GLB statues' own lights (vegetation.ts:850 foliageLights; statues.ts:268 "PBR, as the trees and the GLB
// statues are lit"), as an unshaded spatial shader that lights itself.
//
// Why not StandardMaterial3D under the scene's Sun + ambient: Godot reads a Light3D's colour and the Environment's ambient colour as sRGB
// and linearises them, while Babylon's PBR uses a light's diffuse as a LINEAR multiplier. The shared ambient (~0.34..0.49) became
// ~0.09..0.21 linear, the shaded side of every crown lost ~3x, and the TS foliage lights are brighter again (sky x1.5, ground x1.6, sun x1.6).
// Measured 2026-12-19, Tuileries, foliage mean sRGB before the grade: port 47,44,28 vs TS-equivalent far brighter (graded TS 53,53,26 vs port 29,29,12).
// Also: a glTF baseColorFactor / Babylon PBR baseColor is linear; StandardMaterial3D::set_albedo linearised it again (dark bronze went near black).
//
// Lighting, as Babylon PBR with no environment texture computes it (linear): albedo * (1 - metallic) * (hemi + sun * max(N.L, 0)),
//   hemi = mix(ground, sky, N.y * 0.5 + 0.5)  (HemisphericLight, up (0,1,0)); back faces of two-sided cards use the flipped normal (twoSidedLighting).
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cstdlib>
#include <map>
#include <mutex>
#include <string>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include "look_port.h"
#include "quality.h"

namespace fl {
using namespace godot;

// vegetation.ts:852..868 foliageLights (tunable)
TUNE(double, HEMI_SKY, 1.5);          // sky.diffuse = skyColour.scale(1.5)
TUNE(double, HEMI_GROUND, 1.6);       // sky.groundColor = groundColour.scale(1.6)
TUNE(double, HEMI_OVERCAST, 0.35);    // sky.intensity = 1 - 0.35 * OVERCAST
TUNE(double, SUN_GAIN, 1.6);          // sun.intensity = 1.6 * (0.2 + 0.8 * min(1, sunColour.r))
TUNE(float, ALPHA_CUTOFF, 0.45f);     // vegetation.ts:432 alphaCutOff

inline bool off() { static const bool o = std::getenv("GP_FOLIAGE_STD") && std::atoi(std::getenv("GP_FOLIAGE_STD")) != 0; return o; }  // A/B: the old StandardMaterial3D path
constexpr const char* FOLIAGE_DEF = "#define FOLIAGE_GAIN 1.6\n";   // the leaf pictures were painted for the old, brighter lights
inline double gain() { static const double g = std::getenv("GP_FOLIAGE_GAIN") ? std::atof(std::getenv("GP_FOLIAGE_GAIN")) : 1.0; return g; }  // A/B only (1 = the TS lights)
inline bool flipN() { static const bool f = std::getenv("GP_FOLIAGE_FLIPN") && std::atoi(std::getenv("GP_FOLIAGE_FLIPN")) != 0; return f; }  // A/B: negate the normal

inline Ref<Shader> shader(bool cut, bool twoSided) {
  static std::mutex mu; static auto* cache = new std::map<int, Ref<Shader>>();  // (never destroyed: a static Ref released at library unload crashes)
  const bool a2c = false;  // (ALPHA_ANTIALIASING_EDGE without ALPHA_TEXTURE_COORDINATE thinned the far crowns to wisps: plain scissor)
  const int key = (cut ? 1 : 0) | (twoSided ? 2 : 0) | (a2c ? 4 : 0);
  std::lock_guard<std::mutex> g(mu);
  auto it = cache->find(key);
  if (it != cache->end()) return it->second;
  std::string code = "shader_type spatial;\nrender_mode unshaded, depth_draw_opaque, ";
  code += twoSided ? "cull_disabled" : "cull_back";
  code += std::string(";\n") + FOLIAGE_DEF +
    "uniform sampler2D tex : source_color, filter_linear_mipmap, repeat_enable;\n"
    "uniform bool has_tex = false;\n"
    "uniform vec3 col = vec3(1.0);\n"            // linear (glTF baseColorFactor, Babylon baseColor)
    "uniform float metallic = 0.0;\n"
    "uniform vec3 hemi_sky; uniform vec3 hemi_ground; uniform vec3 sun_col; uniform vec3 sun_to;\n"  // sun_to: world, towards the sun
    "uniform int bark = -1;\n"   // a scanned bark over the painted one, near by: the layer (materials.gdshaderinc), -1 none
    "#define TRACED_DONE 1\n"
    "varying vec3 tW; varying vec3 tN;\n"
    "void vertex() { tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); }\n"
    "void fragment() {\n"
    "  vec4 t = has_tex ? texture(tex, UV) : vec4(1.0);\n"
    "  vec3 n = normalize(tN), v = normalize(tr_eye - tW), base = t.rgb * col * COLOR.rgb * (1.0 - metallic) * FOLIAGE_GAIN;\n";
  // a leaf: lit from either side, the light that comes through it is greener; bark and trunks: an ordinary surface
  code += cut ? "  float nl = dot(n, tr_sunDir), nv = max(dot(n, v), 0.0); vec3 sun = tr_sun * tr_sunSeen(tW, tr_sunDir, true), through = base * vec3(1.15, 1.3, 0.55);\n"
                "  vec3 amb = tr_ambient(tW, normalize(n + vec3(0.0, 0.35, 0.0))) + tr_lamps(tW, n);\n"
                "  ALBEDO = tr_air(base * (sun * (0.18 + 0.62 * max(nl, 0.0)) + amb) + through * sun * 0.42 * max(-nl * 0.5 + 0.5, 0.0) * (0.4 + 0.6 * max(dot(-v, tr_sunDir), 0.0)) + sun * 0.02 * pow(1.0 - nv, 3.0), tW);\n"
              : "  TrMat m = tr_mat(base, 0.9); vec3 nb = n; vec2 bu = UV * 1.3, bx = dFdx(bu), by = dFdy(bu); vec3 px = dFdx(tW), py = dFdy(tW);\n"
                "  if (bark >= 0 && tr_scans) { float see = tr_seen(bx, by); if (see > 0.01) { TrPic q = tr_picFree(bark, bu, bx, by); vec3 a = cross(py, n), b = cross(n, px), T = a * bx.x + b * by.x, B = a * bx.y + b * by.y; float k = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-12));\n"
                "    float dk = dot(q.rel, vec3(0.333)); m.alb *= mix(vec3(1.0), q.rel * mix(1.0, dk, 0.6), see); m.ao = mix(1.0, clamp(0.35 + 0.65 * dk, 0.3, 1.0), see); nb = normalize(n + (T * q.lean.x - B * q.lean.y) * k * 1.2 * see); m.rough = mix(m.rough, q.rough, see); } }\n"
                "  ALBEDO = tr_air(tr_lit(m, tW, n, nb, v), tW);\n";
  if (cut) {
    code += "  ALPHA = t.a;\n  ALPHA_SCISSOR_THRESHOLD = " + std::to_string(ALPHA_CUTOFF) + ";\n";
    if (a2c) code += "  ALPHA_ANTIALIASING_EDGE = " + std::to_string(ALPHA_CUTOFF) + ";\n";
  }
  code += "}\n";
  Ref<Shader> s; s.instantiate(); s->set_code(String(code.c_str()));
  (*cache)[key] = s;
  return s;
}

/** a material lit by the foliage lights; `colLinear` is linear, `tex` an sRGB albedo texture (may be null) */
inline Ref<ShaderMaterial> material(const Ref<Texture2D>& tex, bool cut, bool twoSided, const Color& colLinear, float metallic = 0.f) {
  const geo::daylight::State& s = lk::state();
  const auto& d = s.d;
  const double hI = (1 - HEMI_OVERCAST * s.OVERCAST) * gain();
  const double sI = SUN_GAIN * (0.2 + 0.8 * std::min(1.0, (double)d.sunColour.x)) * gain();
  Ref<ShaderMaterial> m; m.instantiate();
  m->set_shader(shader(cut, twoSided));
  if (tex.is_valid()) { m->set_shader_parameter("tex", tex); m->set_shader_parameter("has_tex", true); }
  m->set_shader_parameter("col", Vector3(colLinear.r, colLinear.g, colLinear.b));
  m->set_shader_parameter("metallic", metallic);
  m->set_shader_parameter("hemi_sky", Vector3((float)(d.skyColour.x * HEMI_SKY * hI), (float)(d.skyColour.y * HEMI_SKY * hI), (float)(d.skyColour.z * HEMI_SKY * hI)));
  m->set_shader_parameter("hemi_ground", Vector3((float)(d.groundColour.x * HEMI_GROUND * hI), (float)(d.groundColour.y * HEMI_GROUND * hI), (float)(d.groundColour.z * HEMI_GROUND * hI)));
  m->set_shader_parameter("sun_col", Vector3((float)(d.sunColour.x * sI), (float)(d.sunColour.y * sI), (float)(d.sunColour.z * sI)));
  // the TS frame's sun (the direction the light travels) -> Godot (z negated, sky_port.cpp), then towards the light
  const Vector3 to = Vector3(-(float)d.sun.x, -(float)d.sun.y, (float)d.sun.z).normalized();
  m->set_shader_parameter("sun_to", to);
  return m;
}
}  // namespace fl
