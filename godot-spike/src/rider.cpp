#include "rider.h"
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/marshalls.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <map>

// Skinning as in the crowd's REAL_SHADER: the palette is in Babylon space (left-handed), so z is flipped in and out. Two frames are blended.
// A wheel's vertices (UV2.x = 1 or 2) are first turned about its centre on the axle (Babylon x) by wheelAngle.
static const char *RIDER_SHADER = R"(
shader_type spatial;
render_mode cull_back;
uniform sampler2D pal : filter_nearest, repeat_disable;
uniform sampler2D albedoTex : source_color, filter_linear_mipmap, repeat_enable;
uniform bool hasTex = false;
uniform bool alphaTest = false;
uniform vec3 colour = vec3(1.0);
uniform float rough = 0.7;
uniform int nframes = 32;
uniform vec3 wheelC0;
uniform vec3 wheelC1;
instance uniform float phase = 0.0;
instance uniform float wheelAngle = 0.0;
mat4 bone(int b, int f) {
  return mat4(texelFetch(pal, ivec2(b * 4, f), 0), texelFetch(pal, ivec2(b * 4 + 1, f), 0), texelFetch(pal, ivec2(b * 4 + 2, f), 0), texelFetch(pal, ivec2(b * 4 + 3, f), 0));
}
void vertex() {
  float fp = fract(phase) * float(nframes);
  int f0 = int(floor(fp)) % nframes, f1 = (f0 + 1) % nframes; float t = fract(fp);
  mat4 M = mat4(0.0);
  for (int i = 0; i < 4; i++) { float w = CUSTOM1[i]; if (w > 0.0) { int b = int(CUSTOM0[i] + 0.5); M += (bone(b, f0) * (1.0 - t) + bone(b, f1) * t) * w; } }
  vec3 p = vec3(VERTEX.x, VERTEX.y, -VERTEX.z), n = vec3(NORMAL.x, NORMAL.y, -NORMAL.z);
  if (UV2.x > 0.5) {
    vec3 c = UV2.x > 1.5 ? wheelC1 : wheelC0;
    float s = sin(wheelAngle), k = cos(wheelAngle);
    mat3 R = mat3(vec3(1.0, 0.0, 0.0), vec3(0.0, k, s), vec3(0.0, -s, k));
    p = c + R * (p - c); n = R * n;
  }
  vec3 pb = (M * vec4(p, 1.0)).xyz, nb = mat3(M[0].xyz, M[1].xyz, M[2].xyz) * n;
  VERTEX = vec3(pb.x, pb.y, -pb.z);
  NORMAL = normalize(vec3(nb.x, nb.y, -nb.z));
}
void fragment() {
  vec3 a = colour; float al = 1.0;
  if (hasTex) { vec4 tx = texture(albedoTex, UV); a *= tx.rgb; al = tx.a; }
  if (alphaTest && al < 0.5) discard;
  ALBEDO = a; ROUGHNESS = rough; SPECULAR = 0.3;
  EMISSION = a * 0.08;
}
)";

static PackedByteArray b64(const Variant &v) { return v.get_type() == Variant::STRING ? Marshalls::get_singleton()->base64_to_raw(v) : PackedByteArray(); }

bool RiderView::load(const std::string &path, Node3D *parent) {
  std::ifstream f(path + ".json"); if (!f) return false;
  std::string js((std::istreambuf_iterator<char>(f)), {});
  Dictionary d = JSON::parse_string(String::utf8(js.c_str()));
  if (d.is_empty()) return false;
  frames_ = (int)d["frames"]; int P = (int)d["palette"];
  PackedByteArray pb = b64(d["pal"]);
  if (pb.size() != (int64_t)frames_ * P * 64) return false;
  pal_ = ImageTexture::create_from_image(Image::create_from_data(P * 4, frames_, false, Image::FORMAT_RGBAF, pb));
  Dictionary ch = d["chase"]; chaseRight_ = (double)ch["right"]; chaseFwd_ = (double)ch["fwd"];
  wheelR_ = (double)d.get("wheelR", 0.33);
  Ref<Shader> sh; sh.instantiate(); sh->set_code(RIDER_SHADER);
  Dictionary mats = d["mats"];
  // the face is hidden behind the chase camera in the game too (rider.ts RIDER_PERF.faceParts)
  static const char *FACE[] = {"eyes", "cornea", "eyebrows", "eyelashes", "teeth", "tongue"};
  root_ = memnew(Node3D); root_->set_name("Rider"); parent->add_child(root_);
  Array meshes = d["meshes"];
  Vector3 wheelC[2]; int wheels = 0;
  for (int i = 0; i < meshes.size(); i++) { Dictionary m = meshes[i]; String nm = m["name"];
    if (nm.contains("Wheel") && m.has("centre") && wheels < 2) { Array c = m["centre"]; wheelC[wheels++] = Vector3(c[0], c[1], c[2]); } }
  std::map<std::string, Ref<ShaderMaterial>> cache;
  auto material = [&](const String &mn) -> Ref<ShaderMaterial> {
    std::string k = mn.utf8().get_data(); auto it = cache.find(k); if (it != cache.end()) return it->second;
    Dictionary r = mats.get(mn, Dictionary());
    Ref<ShaderMaterial> sm; sm.instantiate(); sm->set_shader(sh);
    sm->set_shader_parameter("pal", pal_); sm->set_shader_parameter("nframes", frames_);
    sm->set_shader_parameter("wheelC0", wheelC[0]); sm->set_shader_parameter("wheelC1", wheelC[1]);
    Array c = r.get("color", Array()); Vector3 col(1, 1, 1);
    if (c.size() == 3) col = Vector3(c[0], c[1], c[2]);
    // PBR colours are linear already; the bike's StandardMaterial colours are sRGB
    if (!(bool)r.get("linear", false)) col = Vector3(std::pow(col.x, 2.2f), std::pow(col.y, 2.2f), std::pow(col.z, 2.2f));
    sm->set_shader_parameter("colour", col);
    if (r.get("rough", Variant()).get_type() != Variant::NIL) sm->set_shader_parameter("rough", (double)r["rough"]);
    if (r.has("file")) {
      Ref<Image> img = Image::load_from_file(String::utf8((path + ".tex/").c_str()) + String(r["file"]));
      if (img.is_valid() && !img->is_empty()) { img->generate_mipmaps(); sm->set_shader_parameter("albedoTex", ImageTexture::create_from_image(img)); sm->set_shader_parameter("hasTex", true); }
    }
    sm->set_shader_parameter("alphaTest", (bool)r.get("test", false) || (bool)r.get("texAlpha", false));
    cache[k] = sm; return sm;
  };
  int tris = 0, wi = 0;
  for (int i = 0; i < meshes.size(); i++) {
    Dictionary m = meshes[i]; String nm = m["name"];
    bool face = false; for (auto *p : FACE) if (nm.begins_with(String("player.") + p)) face = true;
    if (face) continue;
    int nv = (int)m["v"];
    PackedByteArray P8 = b64(m["pos"]), N8 = b64(m["nrm"]), U8 = b64(m["uv"]), I8 = b64(m["idx"]), BI = b64(m.get("bi", Variant())), BW = b64(m.get("bw", Variant()));
    if (P8.size() != nv * 12) continue;
    const float *P = (const float *)P8.ptr(), *N = N8.size() == nv * 12 ? (const float *)N8.ptr() : nullptr, *U = U8.size() == nv * 8 ? (const float *)U8.ptr() : nullptr;
    PackedVector3Array pv, nv3; PackedVector2Array uv, uv2; PackedFloat32Array c0, c1;
    pv.resize(nv); nv3.resize(nv); uv.resize(nv); uv2.resize(nv); c0.resize(nv * 4); c1.resize(nv * 4);
    float wflag = 0; if (nm.contains("Wheel")) wflag = (float)(++wi);
    int bone = (int)m.get("bone", -1);
    for (int v = 0; v < nv; v++) {
      pv.set(v, Vector3(P[v * 3], P[v * 3 + 1], -P[v * 3 + 2]));
      nv3.set(v, N ? Vector3(N[v * 3], N[v * 3 + 1], -N[v * 3 + 2]) : Vector3(0, 1, 0));
      uv.set(v, U ? Vector2(U[v * 2], U[v * 2 + 1]) : Vector2());
      uv2.set(v, Vector2(wflag, 0));
      for (int k = 0; k < 4; k++) {
        if (bone >= 0) { c0.set(v * 4 + k, k == 0 ? bone : 0); c1.set(v * 4 + k, k == 0 ? 1 : 0); }
        else if (BI.size() == nv * 16 && BW.size() == nv * 16) { c0.set(v * 4 + k, ((const float *)BI.ptr())[v * 4 + k]); c1.set(v * 4 + k, ((const float *)BW.ptr())[v * 4 + k]); }
      }
    }
    const uint32_t *I = (const uint32_t *)I8.ptr(); int ni = I8.size() / 4;
    Ref<ArrayMesh> am; am.instantiate();
    Array subs = m["sub"];
    for (int s = 0; s < subs.size(); s++) {
      Dictionary sd = subs[s]; int st = (int)sd["start"], cnt = (int)sd["count"];
      if (st + cnt > ni) continue;
      PackedInt32Array ix; ix.resize(cnt);
      for (int t = 0; t + 2 < cnt; t += 3) { ix.set(t, I[st + t]); ix.set(t + 1, I[st + t + 2]); ix.set(t + 2, I[st + t + 1]); }  // winding flips with z
      Array arr; arr.resize(Mesh::ARRAY_MAX);
      arr[Mesh::ARRAY_VERTEX] = pv; arr[Mesh::ARRAY_NORMAL] = nv3; arr[Mesh::ARRAY_TEX_UV] = uv; arr[Mesh::ARRAY_TEX_UV2] = uv2;
      arr[Mesh::ARRAY_CUSTOM0] = c0; arr[Mesh::ARRAY_CUSTOM1] = c1; arr[Mesh::ARRAY_INDEX] = ix;
      am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(),
        ((uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT) | ((uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << Mesh::ARRAY_FORMAT_CUSTOM1_SHIFT));
      am->surface_set_material(am->get_surface_count() - 1, material(sd["mat"]));
      tris += cnt / 3;
    }
    if (!am->get_surface_count()) continue;
    MeshInstance3D *mi = memnew(MeshInstance3D); mi->set_mesh(am); mi->set_name(nm);
    mi->set_custom_aabb(AABB(Vector3(-2, -1, -2.5), Vector3(4, 3.5, 5)));  // skinned in the shader: the rest AABB is not where it draws
    root_->add_child(mi); parts_.push_back(mi);
  }
  UtilityFunctions::print("rider: ", (int)parts_.size(), " parts, ", tris, " tris, ", frames_, " frames, palette ", P, ", wheel r ", wheelR_);
  return !parts_.empty();
}

void RiderView::step(double dt, float x, float z, float camHeading, float y) {
  if (!root_) return;
  float a = 1.0f - std::exp(-tune.posSmooth * (float)dt);
  if (!have_) { x_ = x; z_ = z; y_ = y; head_ = camHeading; have_ = true; }
  float px = x_, pz = z_;
  x_ += (x - x_) * a; z_ += (z - z_) * a; y_ += (y - y_) * a;
  float vx = (x_ - px) / std::max(1e-3f, (float)dt), vz = (z_ - pz) / std::max(1e-3f, (float)dt), sp = std::sqrt(vx * vx + vz * vz);
  if (sp > 30) { x_ = x; z_ = z; sp = 0; }   // the replay looped: jump
  speed_ += (sp - speed_) * a;
  // heading: the way the rider is moving when moving, else the camera's
  float want = speed_ > 1.0f ? std::atan2(vx, vz) : camHeading;
  float dh = std::remainder(want - head_, 2.0f * (float)Math_PI);
  float turn = dh * a / std::max(1e-3f, (float)dt);
  head_ += dh * a;
  float leanWant = std::clamp(tune.leanSign * speed_ * turn / 9.81f, -tune.leanMax, tune.leanMax);
  lean_ += (leanWant - lean_) * (1.0f - std::exp(-tune.leanSmooth * (float)dt));
  float rpm = speed_ < 0.5f ? 0 : std::clamp(speed_ * tune.cadencePerMps, tune.cadenceMin, tune.cadenceMax);
  phase_ = std::fmod(phase_ + rpm / 60.0f * (float)dt, 1.0f);
  wheel_ = std::fmod(wheel_ + speed_ / wheelR_ * (float)dt, 2.0f * (float)Math_PI);
  root_->set_transform(Transform3D(Basis(Vector3(0, 1, 0), -head_) * Basis(Vector3(0, 0, 1), lean_), Vector3(x_, y_ + tune.liftY, -z_)));
  for (auto *p : parts_) { p->set_instance_shader_parameter("phase", phase_); p->set_instance_shader_parameter("wheelAngle", wheel_); }
}
