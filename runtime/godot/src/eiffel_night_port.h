#pragma once
// eiffel_night_port.h — render/paris/eiffel-night.ts: the Eiffel Tower after dark. The beacon on the top, four beams turning over the city, and the sparkle (2600 bulbs for five
// minutes of every fifteen of the ride). Two copies of the same three meshes: NEAR at the tower's own point, FAR riding the skyline stand-in `skyline:Tour Eiffel` while that is drawn.
// Built only when the night is up (ON_NIGHT). GP_NOEIFFELNIGHT=1 kills it; GP_SPARKLE=1 starts in the middle of a sparkle. Shaders: runtime/shaders/eiffel-{beam,dot}.gdshader.
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include "../../geo/landmarks/paris_eiffel_tower_full.hpp"  // eiffel::half, eiffel::legW
#include "../../geo/projection.hpp"

namespace gp {
class EiffelNight {
  // ---- tunables (eiffel-night.ts) ----
  static constexpr double LAT = 48.85826, LON = 2.2945, ON_NIGHT = 0.5;
  static constexpr double BEACON_Y = 312, BEAM_TURN = 40, BEAM_LEN = 6000, BEAM_HALF = 0.9, BEAM_TILT = 1.2, BEAM_FADE = 1800, BEAM_GAIN = 0.32;
  static constexpr double LAMP_SIZE = 2.2, LAMP_MIN_PX = 3, LAMP_FLASH = 3.5, LAMP_FLASH_SHARP = 60;
  static constexpr int BEAMS = 4, SPARKLE_N = 2600;
  static constexpr double SPARKLE_SIZE = 0.9, SPARKLE_MIN_PX = 1.6, SPARKLE_DUTY = 0.13, SPARKLE_GAIN = 1.1, SPARKLE_DIM_FAR = 2.5;
  static constexpr double SPARKLE_PERIOD = 900, SPARKLE_ON = 300, SPARKLE_FIRST = 30, SPARKLE_RAMP = 1.5, PI = 3.141592653589793;

  struct Lit { godot::Node3D* root = nullptr; godot::MeshInstance3D *beams = nullptr, *sparkle = nullptr, *lamp = nullptr; godot::Ref<godot::ShaderMaterial> beamMat, sparkMat, lampMat; };
  Lit near_, far_;
  godot::Ref<godot::ArrayMesh> beamV, sparkV, lampV;
  double t = 0, bx = 0, by = 0, bz = 0;
  bool built = false;

  struct Dots {
    godot::PackedVector3Array P; godot::PackedVector2Array U; godot::PackedFloat32Array C; godot::PackedInt32Array I;
    void add(double x, double y, double z, double seed, double rate, double size, double duty) {
      const int b = (int)P.size(); static const float Q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
      for (auto& q : Q) { P.push_back(godot::Vector3((float)x, (float)y, (float)z)); U.push_back(godot::Vector2(q[0], q[1])); for (double v : {seed, rate, size, duty}) C.push_back((float)v); }
      for (int k : {0, 1, 2, 0, 2, 3}) I.push_back(b + k);
    }
    godot::Ref<godot::ArrayMesh> mesh() const {   // the four numbers ride in CUSTOM0 (BJS_COLOR): an 8-bit COLOR cannot hold them
      using namespace godot; Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_CUSTOM0] = C; a[Mesh::ARRAY_INDEX] = I;
      Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a, Array(), Dictionary(), (uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT); return m;
    }
  };
  // eiffel-night.ts beamData: BEAMS cones from the origin, uv.x the distance out in units of BEAM_FADE
  static godot::Ref<godot::ArrayMesh> beamData() {
    using namespace godot; PackedVector3Array P, N; PackedVector2Array U; PackedInt32Array I;
    const int SIDES = 10; const double rings[] = {0, 0.01, 0.05, 0.2, 0.5, 1}; const double tn = std::tan(BEAM_HALF * PI / 180), tilt = BEAM_TILT * PI / 180;
    for (int b = 0; b < BEAMS; b++) {
      const double a = ((double)b / BEAMS) * PI * 2;
      const Vector3 d((float)(std::sin(a) * std::cos(tilt)), (float)std::sin(tilt), (float)(std::cos(a) * std::cos(tilt)));
      const Vector3 p = d.cross(Vector3(0, 1, 0)).normalized(), q = p.cross(d).normalized();
      const int base = (int)P.size();
      for (double s : rings) {
        const double r = 0.6 + s * BEAM_LEN * tn;
        for (int j = 0; j < SIDES; j++) {
          const double a2 = ((double)j / SIDES) * PI * 2;
          const Vector3 n = p * (float)std::cos(a2) + q * (float)std::sin(a2);
          P.push_back(d * (float)(s * BEAM_LEN) + n * (float)r); N.push_back(n); U.push_back(Vector2((float)((s * BEAM_LEN) / BEAM_FADE), 0));
        }
      }
      for (int i = 0; i < 5; i++) for (int j = 0; j < SIDES; j++) {
        const int a0 = base + i * SIDES + j, a1 = base + i * SIDES + (j + 1) % SIDES, b0 = a0 + SIDES, b1 = a1 + SIDES;
        for (int k : {a0, b0, a1, a1, b0, b1}) I.push_back(k);
      }
    }
    Array ar; ar.resize(Mesh::ARRAY_MAX); ar[Mesh::ARRAY_VERTEX] = P; ar[Mesh::ARRAY_NORMAL] = N; ar[Mesh::ARRAY_TEX_UV] = U; ar[Mesh::ARRAY_INDEX] = I;
    Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, ar); return m;
  }
  // eiffel-night.ts bulbs: evenly by area over the outer faces, in the tower's frame turned 45 degrees
  static godot::Ref<godot::ArrayMesh> bulbs() {
    Dots d; uint32_t seed = 20261211u;
    auto r = [&]() { seed = (uint32_t)std::fmod((double)seed * 1664525 + 1013904223, 4294967296.0); return seed / 4294967296.0; };
    const double C = std::sqrt(0.5);
    for (int n = 0; n < SPARKLE_N;) {
      const double y = 2 + r() * (BEACON_Y - 6), h = geo::eiffel::half(y);
      const bool shaft = y > 115.7;
      const double width = shaft ? 2 * h : 2 * std::min(h, geo::eiffel::legW(y));
      if (r() * 125 > width) continue;
      double z;
      if (shaft) z = (r() * 2 - 1) * h;
      else { const double side = r() < 0.5 ? -1 : 1; z = side * (h - r() * std::min(h, geo::eiffel::legW(y))); }
      const int face = (int)std::floor(r() * 4);
      const double x = face == 0 ? h : face == 1 ? -h : z, zz = face == 0 || face == 1 ? z : face == 2 ? h : -h;
      const double phase = r(), rate = 1.2 + r() * (2.6 - 1.2);
      d.add((x + zz) * C, y, (zz - x) * C, phase, rate, SPARKLE_SIZE, SPARKLE_DUTY); n++;
    }
    return d.mesh();
  }
  static godot::Ref<godot::ShaderMaterial> material(const char* path) {
    using namespace godot; Ref<ShaderMaterial> m; m.instantiate(); m->set_shader(Ref<Shader>(ResourceLoader::get_singleton()->load(path))); return m;
  }
  Lit make(godot::Node3D* parent) {
    using namespace godot; Lit s; s.root = memnew(Node3D); s.root->set_name("eiffel_night"); parent->add_child(s.root);
    s.beamMat = material("res://shaders/port/eiffel-beam.gdshader"); s.sparkMat = material("res://shaders/port/eiffel-dot.gdshader"); s.lampMat = material("res://shaders/port/eiffel-dot.gdshader");
    auto mk = [&](const Ref<ArrayMesh>& mesh, const Ref<ShaderMaterial>& mat) {
      MeshInstance3D* n = memnew(MeshInstance3D); n->set_mesh(mesh); n->set_material_override(mat); n->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
      n->set_custom_aabb(AABB(Vector3(-6000, -100, -6000), Vector3(12000, 600, 12000))); s.root->add_child(n); return n;
    };
    s.beams = mk(beamV, s.beamMat); s.beams->set_position(Vector3(0, (float)BEACON_Y, 0)); s.sparkle = mk(sparkV, s.sparkMat); s.lamp = mk(lampV, s.lampMat);
    s.beamMat->set_shader_parameter("colour", Vector3(1.0f, 0.9f, 0.72f));
    s.sparkMat->set_shader_parameter("minPx", SPARKLE_MIN_PX); s.sparkMat->set_shader_parameter("dimFar", SPARKLE_DIM_FAR); s.sparkMat->set_shader_parameter("colour", Vector3(0.85f, 0.92f, 1.0f));
    s.lampMat->set_shader_parameter("minPx", LAMP_MIN_PX); s.lampMat->set_shader_parameter("dimFar", 1.0); s.lampMat->set_shader_parameter("colour", Vector3(1.0f, 0.9f, 0.72f));
    return s;
  }

 public:
  double sparkleLevel() const {
    if (t < SPARKLE_FIRST) return 0;
    const double u = std::fmod(t - SPARKLE_FIRST, SPARKLE_PERIOD);
    return std::max(0.0, std::min({1.0, u / SPARKLE_RAMP, (SPARKLE_ON - u) / SPARKLE_RAMP}));
  }
  /** one frame. `eye` in the city's (TS) frame; `standIn` the skyline stand-in's transform under `parent` while it is drawn, else null */
  template <class Ground>
  void step(godot::Node3D* parent, godot::Camera3D* cam, const godot::Vector3& eye, const godot::Transform3D* standIn, const geo::Projection& proj, Ground&& heightAt, double NIGHT, double dt) {
    using namespace godot;
    static const bool off = std::getenv("GP_NOEIFFELNIGHT") != nullptr, now = std::getenv("GP_SPARKLE") != nullptr;
    if (off) return;
    if (NIGHT < ON_NIGHT) { if (built) { near_.root->set_visible(false); if (far_.root) far_.root->set_visible(false); } return; }
    if (!built) {
      const auto q = proj.toLocal({LAT, LON}); bx = q.x; bz = q.z; by = heightAt(bx, bz);
      beamV = beamData(); sparkV = bulbs(); { Dots d; d.add(0, BEACON_Y, 0, 0, 0, LAMP_SIZE, 1); lampV = d.mesh(); }
      near_ = make(parent); near_.root->set_position(Vector3((float)bx, (float)by, (float)bz)); built = true;
      if (now) t = SPARKLE_FIRST + SPARKLE_ON / 2;
    }
    t += dt;
    if (standIn && !far_.root) far_ = make(parent);
    near_.root->set_visible(!standIn); if (far_.root) { far_.root->set_visible(standIn != nullptr); if (standIn) far_.root->set_transform(*standIn); }
    const Lit& set = standIn ? far_ : near_;
    const Vector3 top = standIn ? standIn->origin + Vector3(0, (float)(BEACON_Y * standIn->basis.get_column(1).length()), 0) : Vector3((float)bx, (float)(by + BEACON_Y), (float)bz);
    const double spin = (t / BEAM_TURN) * PI * 2, look = std::atan2(eye.x - top.x, eye.z - top.z), sp = sparkleLevel();
    double flash = 0; for (int b = 0; b < BEAMS; b++) flash = std::max(flash, std::cos(look - spin - ((double)b / BEAMS) * PI * 2));
    const Vector2 screen = cam->get_viewport()->get_visible_rect().size;
    set.beamMat->set_shader_parameter("eye", eye);
    set.beamMat->set_shader_parameter("gain", BEAM_GAIN * std::min(1.0, NIGHT));
    // the stand-in is pushed out past the beams' near clip (the TS drew it 80 m from the eye), so the far set is not clipped
    set.beamMat->set_shader_parameter("clip", standIn ? Vector2(1e7f, 2e7f) : Vector2(900, 1350));
    set.lampMat->set_shader_parameter("gain", 0.9 * (1 + LAMP_FLASH * std::pow(std::max(0.0, flash), LAMP_FLASH_SHARP)));
    for (const auto* m : {&set.sparkMat, &set.lampMat}) { (*m)->set_shader_parameter("screen", screen); (*m)->set_shader_parameter("time", t); }
    set.sparkMat->set_shader_parameter("gain", SPARKLE_GAIN * sp);
    set.beams->set_rotation(Vector3(0, (float)spin, 0));
    set.sparkle->set_visible(sp > 0);
  }
};
}  // namespace gp
