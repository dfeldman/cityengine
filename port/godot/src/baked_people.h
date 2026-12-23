// baked_people.h — main-thread pieces for people who are placed, not simulated (people_port.cpp): one baked body drawn as a MultiMesh under the street crowd's shader (crowd_port.cpp), and a small
// prop drawn as a MultiMesh in vertex colours. Same buffers as crowd_port's variants: 20 floats a body, 16 a prop.
#pragma once
#include "tune.hpp"
#include "cast_riders.h"
#include "crowd_bake.h"
#include "crowd_port.h"
#include "datafs_godot.h"
#include "look_port.h"
#include "../../geo/people.hpp"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/geometry_instance3d.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>

namespace gp {
TUNE(int, BODY_FLOATS, 20); TUNE(int, PROP_FLOATS, 16); TUNE(int, FIRST_CAP, 16);

inline float packTint(const std::array<double, 3>& c) { auto q = [](double x) { return std::round(std::min(1.0, std::max(0.0, x)) * 255.0); }; return (float)(q(c[0]) + 256 * q(c[1]) + 65536 * q(c[2])); }

// (test aid) where the placed people, players and animals stand this frame, for ride_port.cpp's GP_SHOT_FACE portraits with GP_SHOT_KIND=beach|cable|busk|player|zoo; filled only then
struct ShotSpot { double x, y, z, heading; };
inline std::map<std::string, std::vector<ShotSpot>>* shotSpots() { static std::map<std::string, std::vector<ShotSpot>> m; static const bool on = std::getenv("GP_SHOT_FACE") != nullptr; return on ? &m : nullptr; }

struct Fleetlet {   // a MultiMesh that grows
  godot::Ref<godot::MultiMesh> mm; godot::MultiMeshInstance3D* node = nullptr; godot::PackedFloat32Array buf; int cap = 0, used = 0, stride = 0; long tris = 0;
  void open(godot::Node3D* parent, const godot::Ref<godot::ArrayMesh>& mesh, bool custom, const char* name) {
    using namespace godot; stride = custom ? BODY_FLOATS : PROP_FLOATS; cap = FIRST_CAP; buf.resize((int64_t)cap * stride); mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_colors(true); mm->set_use_custom_data(custom);
    mm->set_mesh(mesh); mm->set_instance_count(cap); mm->set_visible_instance_count(0); mm->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 2000, 40000)));
    node = memnew(MultiMeshInstance3D); node->set_name(name); node->set_multimesh(mm); node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); parent->add_child(node);
  }
  float* add() { if (used >= cap) { cap *= 2; buf.resize((int64_t)cap * stride); mm->set_instance_count(cap); } return buf.ptrw() + (int64_t)(used++) * stride; }
  void flush() { node->set_visible(used > 0); mm->set_visible_instance_count(used); if (used) mm->set_buffer(buf); }
};
// rows of a rotation about y (and a scale along the body's own x), then the place
inline void yawAt(float* d, double x, double y, double z, double yaw, double sx = 1) { const float c = (float)std::cos(yaw), s = (float)std::sin(yaw); d[0] = c * (float)sx; d[1] = 0; d[2] = s; d[3] = (float)x; d[4] = 0; d[5] = 1; d[6] = 0; d[7] = (float)y; d[8] = -s * (float)sx; d[9] = 0; d[10] = c; d[11] = (float)z; }

struct BakedShader {
  godot::Ref<godot::Shader> shader; godot::Ref<godot::Texture2D> white; std::map<std::string, godot::Ref<godot::Texture2D>> hair; godot::Ref<godot::StandardMaterial3D> props;
  void open() {
    using namespace godot; shader.instantiate(); shader->set_code(cityport::crowdShaderCode()); Ref<Image> wi = Image::create(1, 1, false, Image::FORMAT_RGBA8); wi->fill(Color(1, 1, 1, 1)); white = ImageTexture::create_from_image(wi);
    props.instantiate(); props->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true); props->set_flag(BaseMaterial3D::FLAG_SRGB_VERTEX_COLOR, true); props->set_cull_mode(BaseMaterial3D::CULL_DISABLED); props->set_roughness(0.85f); props->set_metallic(0.f);   // as entertainers_port.cpp's
  }
  godot::Ref<godot::Texture2D> hairOf(const std::string& path) {
    using namespace godot; auto it = hair.find(path); return it == hair.end() ? Ref<Texture2D>() : it->second;
  }
  static godot::Ref<godot::Image> readHair(const std::string& path) {   // worker: decoding a hair picture took 30 ms of a frame
    using namespace godot; Ref<Image> img; if (path.empty()) return img; img = dfImage(path); if (img.is_valid() && !img->is_empty()) { img->convert(Image::FORMAT_RGBA8); img->generate_mipmaps(); } return img;
  }
  void addHair(const std::string& path, const godot::Ref<godot::Image>& img) { if (!path.empty() && !hair.count(path)) hair[path] = img.is_valid() && !img->is_empty() ? godot::Ref<godot::Texture2D>(godot::ImageTexture::create_from_image(img)) : godot::Ref<godot::Texture2D>(); }
};

struct BakedBody {
  bool ok = false; Fleetlet f; godot::Ref<godot::ShaderMaterial> mat; double fps = 0, lift = 0, per = 1; cityport::CrowdBody seed; std::string name;      // fps: in the phase's own sixteenths of a loop, per: baked frames in one of those; seed: the motion alone, for the dressed people (cast_riders.h)
  void adopt(const cityport::CrowdBody& b, BakedShader& sh, godot::Node3D* parent, const char* name) {
    using namespace godot; const int64_t n = (int64_t)b.positions.size() / 3; PackedVector3Array P, N; PackedVector2Array U; PackedFloat32Array C0, C1, C2; PackedInt32Array I;
    P.resize(n); N.resize(n); U.resize(n); C0.resize(n * 4); C1.resize(n * 4); C2.resize(n * 4); I.resize((int64_t)b.indices.size());
    std::memcpy((void*)P.ptrw(), b.positions.data(), (size_t)n * 12); std::memcpy((void*)N.ptrw(), b.normals.data(), (size_t)n * 12); std::memcpy((void*)U.ptrw(), b.uvs.data(), (size_t)n * 8);
    std::memcpy(C0.ptrw(), b.colours.data(), (size_t)n * 16); std::memcpy(C1.ptrw(), b.boneIndices.data(), (size_t)n * 16); std::memcpy(C2.ptrw(), b.boneWeights.data(), (size_t)n * 16);
    int32_t* ix = I.ptrw(); for (size_t t = 0; t < b.indices.size(); t++) ix[t] = (int32_t)b.indices[t];
    Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_CUSTOM0] = C0; a[Mesh::ARRAY_CUSTOM1] = C1; a[Mesh::ARRAY_CUSTOM2] = C2; a[Mesh::ARRAY_INDEX] = I;
    const uint64_t q = Mesh::ARRAY_CUSTOM_RGBA_FLOAT, flags = (q << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT) | (q << Mesh::ARRAY_FORMAT_CUSTOM1_SHIFT) | (q << Mesh::ARRAY_FORMAT_CUSTOM2_SHIFT);
    Ref<ArrayMesh> mesh; mesh.instantiate(); mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a, Array(), Dictionary(), flags);
    const int h = (int)(b.bake.size() / (22 * 16)), w = (int)(b.bake.size() / (size_t)h / 4); PackedByteArray bytes; bytes.resize((int64_t)b.bake.size() * 4); std::memcpy(bytes.ptrw(), b.bake.data(), b.bake.size() * 4);
    mat.instantiate(); mat->set_shader(sh.shader); mat->set_shader_parameter("bake", ImageTexture::create_from_image(Image::create_from_data(w, h, false, Image::FORMAT_RGBAF, bytes)));
    Ref<Texture2D> ht = sh.hairOf(b.hairTexture); mat->set_shader_parameter("hair_tex", ht.is_valid() ? ht : sh.white); mat->set_shader_parameter("haircut", ht.is_valid() ? 1.0f : 0.0f); mat->set_shader_parameter("night", (float)lk::state().NIGHT);
    mat->set_shader_parameter("hair_alpha", 0.4f); mat->set_shader_parameter("total_frames", (float)h); mesh->surface_set_material(0, mat);
    per = (h - 1.) / geo::people::BAKE_FRAMES; fps = b.fps / per; lift = b.lift; seed.bake = b.bake; seed.rest = b.rest; seed.fps = b.fps; this->name = name; f.open(parent, mesh, true, name); f.tris = (long)b.indices.size() / 3; ok = true;
  }
  /** the same person as one of the dressed ones, posed by this body's motion; false: they are not loaded yet */
  bool act(const geo::people::PersonAt& p, double time, int holds, const char* suits, float curl = 0, int person = -1, const geo::cast::Dress* dress = nullptr) {
    auto* R = cityport::CastRiders::now(); if (!R) return false; cityport::CastRiders::Act a; a.track = R->track(name.c_str(), seed); a.holds = holds; a.phase = (p.phase + time * fps) / geo::people::BAKE_FRAMES; a.suits = suits; a.curl = curl; a.person = person; a.dress = dress;
    const double tint[6] = {p.look.top[0], p.look.top[1], p.look.top[2], p.look.bottom[0], p.look.bottom[1], p.look.bottom[2]}; a.tint = tint; uint32_t h = 2166136261u ^ (uint32_t)std::llround(p.phase * 1e4); for (double t : tint) h = (h ^ (uint32_t)std::llround(t * 255)) * 16777619u; a.who = h ^ (uint32_t)p.variant * 7919u;
    const double c = std::cos(p.yaw), s = std::sin(p.yaw), M[16] = {c, 0, -s, 0, 0, 1, 0, 0, s, 0, c, 0, p.x, p.y + lift, p.z, 1}; return R->act(a, M, lift);
  }
  void put(const geo::people::PersonAt& p) {
    float* d = f.add(); yawAt(d, p.x, p.y + lift, p.z, p.yaw); d[12] = (float)(p.phase * per); d[13] = (float)(fps * per); d[14] = -1.f; d[15] = 1.f; d[16] = packTint(p.look.skin); d[17] = packTint(p.look.top); d[18] = packTint(p.look.bottom); d[19] = packTint(p.look.hair);
  }
};

// a builder's quads as an ArrayMesh in vertex colours; `tag` >= 0: only the vertices of that tag (models.ts BODY takes the instance's colour, FIXED keeps its own)
inline godot::Ref<godot::ArrayMesh> propArrayMesh(const geo::MeshBuilder& b, const godot::Ref<godot::Material>& mat, int tag = -1) {
  using namespace godot; const int64_t n = (int64_t)b.vertexCount(); PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I; P.resize(n); N.resize(n); C.resize(n);
  for (int64_t i = 0; i < n; i++) { P.set(i, Vector3((float)b.positions[i * 3], (float)b.positions[i * 3 + 1], (float)b.positions[i * 3 + 2])); N.set(i, Vector3((float)b.normals[i * 3], (float)b.normals[i * 3 + 1], (float)b.normals[i * 3 + 2])); C.set(i, Color((float)b.colors[i * 4], (float)b.colors[i * 4 + 1], (float)b.colors[i * 4 + 2], 1.f)); }
  for (size_t t = 0; t + 2 < b.indices.size(); t += 3) if (tag < 0 || (b.colors[(size_t)b.indices[t] * 4 + 3] > 0.75) == (tag == 1)) for (int k = 0; k < 3; k++) I.push_back((int32_t)b.indices[t + (size_t)k]);
  Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_INDEX] = I; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); m->surface_set_material(0, mat); return m;
}
inline void tintProp(float* d, const std::array<double, 3>& c) { d[12] = (float)c[0]; d[13] = (float)c[1]; d[14] = (float)c[2]; d[15] = 1.f; }
}  // namespace gp
