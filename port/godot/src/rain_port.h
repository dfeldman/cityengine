#pragma once
// rain_port.h — render/rain.ts: 3600 streaks in one mesh that stands on the camera; the shader slides each down its own column. GP_WEATHER=rain (settings: weather).
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include "../../geo/daylight.hpp"
namespace gp {
class Rain {
  static constexpr int COUNT = 3600; static constexpr double BOX = 38, HEIGHT = 26, FALL = 17, LENGTH = 0.42, WIDTH = 0.014, TO_WHITE = 0.35, NIGHT_DIM = 0.55, WRAP_S = 26 * 60;   // WRAP_S: a whole number of falls, so the clock stays small
  godot::MeshInstance3D* node = nullptr; godot::Ref<godot::ShaderMaterial> mat; double t = 0;
 public:
  bool on() const { return node != nullptr; }
  void build(godot::Node3D* root) {
    using namespace godot; if (node) return; uint32_t seed = 20260921; auto r = [&] { seed = seed * 1664525u + 1013904223u; return seed / 4294967296.0; };
    PackedVector3Array P, N; PackedVector2Array U; PackedColorArray C; PackedFloat32Array T; PackedInt32Array I;
    for (int i = 0; i < COUNT; i++) {
      const double x = (r() - 0.5) * BOX, z = (r() - 0.5) * BOX, start = r() * HEIGHT, len = LENGTH * (0.7 + r() * 0.7), a = 0.10 + r() * 0.17;
      for (int k = 0; k < 2; k++) {
        const double dx = k ? 0 : WIDTH, dz = k ? WIDTH : 0; const int32_t b = (int32_t)P.size();
        for (int c = 0; c < 4; c++) { const double s = c == 1 || c == 2 ? 1 : -1, tail = c > 1 ? 1 : 0; P.push_back(Vector3((float)(x + dx * s), 0, (float)(z + dz * s))); N.push_back(Vector3(0, 1, 0)); U.push_back(Vector2((float)start, (float)(-len * tail))); C.push_back(Color(1, 1, 1, (float)a)); for (const float v : {(float)tail, 0.f, 0.f, 0.f}) T.push_back(v); }
        for (const int q : {0, 1, 2, 0, 2, 3}) I.push_back(b + q);
      }
    }
    Array arr; arr.resize(Mesh::ARRAY_MAX); arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_TEX_UV] = U; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_CUSTOM0] = T; arr[Mesh::ARRAY_INDEX] = I;
    Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), (uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT);
    Ref<Shader> sh; sh.instantiate(); sh->set_code("shader_type spatial;\nrender_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;\n#include \"res://shaders/port/rain.gdshaderinc\"\n");
    mat.instantiate(); mat->set_shader(sh); mat->set_shader_parameter("height", (float)HEIGHT); mat->set_shader_parameter("fall", (float)FALL); mat->set_shader_parameter("time", 0.0f);
    node = memnew(MeshInstance3D); node->set_name("rain"); node->set_mesh(m); node->set_material_override(mat); node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
    node->set_custom_aabb(AABB(Vector3(-BOX, -4, -BOX), Vector3(BOX * 2, HEIGHT + 8, BOX * 2))); root->add_child(node);
  }
  /** the box on the camera (the TS frame: z the other way), the drops further down */
  void step(double dt, double x, double y, double z, const geo::daylight::V3& horizon, double night) {
    if (!node) return; t = std::fmod(t + dt, WRAP_S); node->set_position(godot::Vector3((float)x, (float)y, (float)z)); mat->set_shader_parameter("time", (float)t); const double k = night > 0.5 ? NIGHT_DIM : 1;
    auto c = [&](double v) { return (float)((v + (1 - v) * TO_WHITE) * k); }; mat->set_shader_parameter("tint", godot::Vector3(c(horizon.x), c(horizon.y), c(horizon.z)));
  }
};
}  // namespace gp
