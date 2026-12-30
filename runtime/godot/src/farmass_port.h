// farmass_port.h — src/render/far-massing.ts: the whole city as a coarse block grid (public/cities/<city>/v3/farmass.bin, the bake's last stage), drawn only when the eye
// stands more than SHOW_AGL above the ground (the top of the Grande Arche, a balloon, Sutro Tower). Shader: runtime/shaders/far-massing (positions are TS world coordinates,
// the shader ignores the node transform, so the meshes sit under the RidePort root flip like every tile). Header-only, main thread.
//   load()   reads FMS3 (header 'FMS3', u32 chunks; per chunk i32 ci cj, f32 yMin, u32 quads, u32 level; per quad u8 kind, u8 rgb, i16 x0 z0 x1 z1, u16 y0 y1; then the water triangles)
//   update() every frame: shows chunks (near grid within LOD_M of the eye, coarse beyond; water always), thins the hole to the loaded tile square, raises the far plane
// Tunables: FAR_*/SHOW_AGL/LOD_M are far-massing.ts's own; quality.h farMass (0 off, 1 show when high, 2 always) or env GP_FARMASS=1|2.
// Not ported: the stencil write (the Godot ground has no stencil test), trimOccluders (no ground occluder chunks). The fog thinning while it shows (game.ts:1142 onShow)
// goes through look_port.h lk::setAir (every looked material) and the env fog.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/world3d.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include "datafs.hpp"
#include "look_port.h"

namespace gp {
using namespace godot;

struct FarMassPort {
  static constexpr double CHUNK = 1000, Q_XZ = 0.1, Q_Y = 0.05;  // farmass-format.ts
  static constexpr double SHOW_AGL = 30, FAR_Z = 16000, FAR_SEA = 60000, FAR_FOG = 0.00022, FAR_HAZE_MAX = 0.85, LOD_M = 3500;  // far-massing.ts:57-67
  struct Chunk { int level = 0; double x = 0, z = 0; MeshInstance3D* mi = nullptr; bool on = false; };
  std::vector<Chunk> chunks; Ref<ShaderMaterial> mat; double tile = 200; bool shown = false, thin = false, loaded = false; float baseFar = 0;
  bool hill = false; static constexpr double HILL_ON = 45, HILL_OFF = 35;
  long quads = 0; bool seaW = false; float seaY = 0; int seaX0 = 0, seaZ0 = 0, seaZ1 = 0; bool wet = false;

  static float f32(const uint8_t* p) { float v; std::memcpy(&v, p, 4); return v; }
  static int32_t i32(const uint8_t* p) { int32_t v; std::memcpy(&v, p, 4); return v; }
  static uint32_t u32(const uint8_t* p) { uint32_t v; std::memcpy(&v, p, 4); return v; }
  static int16_t i16(const uint8_t* p) { int16_t v; std::memcpy(&v, p, 2); return v; }
  static uint16_t u16(const uint8_t* p) { uint16_t v; std::memcpy(&v, p, 2); return v; }

  /** `parent`: the RidePort (carries the z flip). false: no file / not FMS3 (the layer is optional) */
  bool load(const std::string& path, double tile_, Node3D* parent) {
    tile = tile_;
    std::string raw;
    if (!geo::datafs::read(path, raw)) return false;  // (pack or loose file)
    const long n = (long)raw.size();
    std::vector<uint8_t> b(raw.begin(), raw.end());
    if (n < 12 || std::memcmp(b.data(), "FMS3", 4) != 0) { UtilityFunctions::printerr("farmass.bin: not format FMS3 (re-run tools/far-massing.ts)"); return false; }
    Ref<Shader> sh; sh.instantiate();
    sh->set_code("shader_type spatial;\nrender_mode unshaded, cull_disabled, depth_draw_opaque, fog_disabled;\n#include \"res://shaders/port/far-massing.gdshaderinc\"\n");
    mat.instantiate(); mat->set_shader(sh);
    mat->set_shader_parameter("tile", (float)tile); mat->set_shader_parameter("hazeMax", (float)FAR_HAZE_MAX); mat->set_shader_parameter("debug", 0.0f);
    const uint8_t* d = b.data(); size_t o = 8; const uint32_t nc = u32(d + 4);
    static const float NRM[5][3] = {{0, 1, 0}, {1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}};
    const auto emit = [&](int ci, int cj, int level, const PackedVector3Array& P, const PackedVector3Array& N, const PackedColorArray& C, const PackedInt32Array& I) {
      Array arr; arr.resize(Mesh::ARRAY_MAX);
      arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_INDEX] = I;
      Ref<ArrayMesh> am; am.instantiate(); am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr);
      MeshInstance3D* mi = memnew(MeshInstance3D);
      mi->set_name(String("farmass:") + String::num_int64(level) + ":" + String::num_int64(ci) + "," + String::num_int64(cj));
      mi->set_mesh(am); mi->set_material_override(mat); mi->set_visible(false);
      parent->add_child(mi);
      Chunk c; c.level = level; c.x = (ci + 0.5) * CHUNK; c.z = (cj + 0.5) * CHUNK; c.mi = mi; chunks.push_back(c);
    };
    for (uint32_t c = 0; c < nc; c++) {
      const int ci = i32(d + o), cj = i32(d + o + 4); const double yMin = f32(d + o + 8); const uint32_t q = u32(d + o + 12); const int level = (int)u32(d + o + 16);
      o += 20;
      const double ox = ci * CHUNK, oz = cj * CHUNK;
      PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I; P.resize(q * 4); N.resize(q * 4); C.resize(q * 4); I.resize(q * 6);
      Vector3* pp = P.ptrw(); Vector3* nn = N.ptrw(); Color* cc = C.ptrw(); int32_t* ii = I.ptrw();
      for (uint32_t k = 0; k < q; k++, o += 16) {
        const int kind = d[o]; const float r = d[o + 1] / 255.f, g = d[o + 2] / 255.f, bl = d[o + 3] / 255.f;
        const float x0 = (float)(ox + i16(d + o + 4) * Q_XZ), z0 = (float)(oz + i16(d + o + 6) * Q_XZ), x1 = (float)(ox + i16(d + o + 8) * Q_XZ), z1 = (float)(oz + i16(d + o + 10) * Q_XZ);
        const float y0 = (float)(yMin + u16(d + o + 12) * Q_Y), y1 = (float)(yMin + u16(d + o + 14) * Q_Y);
        if (kind == 0) { pp[k * 4] = Vector3(x0, y1, z0); pp[k * 4 + 1] = Vector3(x0, y1, z1); pp[k * 4 + 2] = Vector3(x1, y1, z1); pp[k * 4 + 3] = Vector3(x1, y1, z0); }
        else { pp[k * 4] = Vector3(x0, y0, z0); pp[k * 4 + 1] = Vector3(x1, y0, z1); pp[k * 4 + 2] = Vector3(x1, y1, z1); pp[k * 4 + 3] = Vector3(x0, y1, z0); }
        const int kk = std::min(kind, 4);
        for (int s = 0; s < 4; s++) { nn[k * 4 + s] = Vector3(NRM[kk][0], NRM[kk][1], NRM[kk][2]); cc[k * 4 + s] = Color(r, g, bl, 1); }
        const int b4 = (int)k * 4; const int idx[6] = {b4, b4 + 1, b4 + 2, b4, b4 + 2, b4 + 3};
        for (int s = 0; s < 6; s++) ii[k * 6 + s] = idx[s];
      }
      if (q) emit(ci, cj, level, P, N, C, I);
      quads += q;
    }
    const uint32_t nw = u32(d + o); o += 4;  // the water triangles (alpha 0: the shader paints them as sky-fresnel water)
    for (uint32_t c = 0; c < nw; c++) {
      const int ci = i32(d + o), cj = i32(d + o + 4); const double yMin = f32(d + o + 8); const uint32_t t = u32(d + o + 12);
      o += 16;
      const double ox = ci * CHUNK, oz = cj * CHUNK;
      PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I; P.resize(t * 3); N.resize(t * 3); C.resize(t * 3); I.resize(t * 3);
      Vector3* pp = P.ptrw(); Vector3* nn = N.ptrw(); Color* cc = C.ptrw(); int32_t* ii = I.ptrw();
      for (uint32_t k = 0; k < t * 3; k++, o += 6) {
        pp[k] = Vector3((float)(ox + i16(d + o) * Q_XZ), (float)(yMin + u16(d + o + 4) * Q_Y), (float)(oz + i16(d + o + 2) * Q_XZ));
        nn[k] = Vector3(0, 1, 0); cc[k] = Color(0, 0, 0, 0); ii[k] = (int32_t)k;
      }
      if (t) emit(ci, cj, 2, P, N, C, I);
      if (yMin < -50 && t > 20) { if (!seaW || ci < seaX0) { seaX0 = ci; seaW = true; seaY = (float)yMin; } seaZ0 = std::min(seaZ0, cj); seaZ1 = std::max(seaZ1, cj); }
    }
    // the open ocean past the data's edge (San Francisco): out to the horizon on the sides where the sheet of water reaches the edge
    if (seaW) { const float y = seaY, x1 = (float)(seaX0 * CHUNK), x0 = x1 - 60000, z0 = (float)(seaZ0 * CHUNK) - 60000, z1 = (float)((seaZ1 + 1) * CHUNK) + 60000;
      PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I; for (const Vector3& p : {Vector3(x0, y, z0), Vector3(x0, y, z1), Vector3(x1, y, z1), Vector3(x1, y, z0)}) { P.push_back(p); N.push_back(Vector3(0, 1, 0)); C.push_back(Color(0, 0, 0, 0)); }
      for (int k : {0, 1, 2, 0, 2, 3}) I.push_back(k); emit(0, 0, 2, P, N, C, I); }
    loaded = true;
    UtilityFunctions::print("far massing: ", (int64_t)chunks.size(), " chunks, ", (int64_t)quads, " quads");
    return true;
  }

  /** camTS: the camera in the TS frame; groundY: the ground under the eye (far-massing.ts:190 groundAt(e.x, e.z)); force: show at street level (?farmass);
   *  ringI/ringJ: the rider's streaming tile (game.ts:1143 city.ringAt), ringHalf: tiles kept round it (the hole); fogMul: quality.h (the env fog's multiplier) */
  void update(Camera3D* cam, const Vector3& camTS, double groundY, int ringI, int ringJ, int ringHalf, bool force, double fogMul = 1, bool observeAir = false, double lowAround = 1e9) {
    if (!loaded || !cam) return;
    // from a tower or the air (SHOW_AGL), and from the top of a hill: high over the land around (HILL_*, with some hold so that it does not come and go)
    const double over = camTS.y - lowAround; hill = hill ? over > HILL_OFF : over > HILL_ON;
    const bool show = force || hill || camTS.y - groundY > SHOW_AGL;
    if (show != shown || observeAir != thin) {
      const bool turned = show != shown; shown = show; thin = observeAir;   // (observeAir: looking from a tower's top, game.ts:3089 setRegionFog(scene, placeAir()))
      const bool air = show || observeAir; if (!turned) {}   // far-massing.ts:238 the far plane out while it shows
      // game.ts:1142 onShow -> setRegionFog(scene, placeAir()): the city's own air thins to FAR_FOG with it (daylight.hpp placeAir; no park / observe air in the port)
      const geo::daylight::State& st = lk::state();
      const double airD = st.d.fogDensity > 0 ? geo::daylight::placeAir(st, observeAir, show, -1) : 0;  // (fog off stays off: photo.ts fogOff)
      lk::setAir(air ? airD : -1);
      if (Ref<World3D> w = cam->get_world_3d(); w.is_valid()) if (Ref<Environment> env = w->get_environment(); env.is_valid())
        env->set_fog_density((float)((air ? airD : st.d.fogDensity) * geo::daylight::PBR_FOG * fogMul));  // photo.ts:98 scene.fogDensity = density * PBR_FOG (sky_port.cpp:108 x fogMul)
    }
    for (Chunk& c : chunks) {
      const bool on = c.level == 2 || show && ((c.level == 0) == (std::hypot(c.x - camTS.x, c.z - camTS.z) < LOD_M));
      if (on != c.on) { c.on = on; c.mi->set_visible(on); }
    }
    if (!wet) { wet = true; baseFar = cam->get_far(); }
    { const float far_ = std::max(baseFar, show || over > 12 ? (float)FAR_SEA : (float)FAR_Z); if (cam->get_far() != far_) cam->set_far(far_); }   // (the water shows at all times: at the end of a street, too)
    lk::apply(mat);
    mat->set_shader_parameter("eye", camTS);
    mat->set_shader_parameter("fogDensity", (float)FAR_FOG);  // far-massing.ts:236 regionFog() ?? FAR_FOG (no region air set in the port)
    mat->set_shader_parameter("ringCentre", Vector2((float)ringI, (float)ringJ));  // far-massing.ts:228 the rider's tile centres the hole
    mat->set_shader_parameter("ringHalf", (float)ringHalf);
  }
};
}  // namespace gp
