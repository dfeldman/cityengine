// blobs_port.h — the moving things' ground shadows: render/life.ts:483 `blob` + render/shadows.ts:379 blobMaterial / :423 blobQuad.
// One MultiMesh of unit quads (the TS `blobs` Pool); each frame begin() / push() per walker, vehicle and the rider / end(). A blob is stretched along the sun
// (life.ts:490) and lifted 0.185 over the ground (life.ts:493). Drawn after the static shadows, multiplying, testing the shadow stencil without writing it.
// Also pushed from cars_port.cpp (the carkit's own spec-sized blob, street-fleet.ts:381, and one under each parked car, life.ts:510) and trams_port.cpp (life.ts:742);
// the box stand-ins' and two-wheelers' blobs are laid from ride_port.cpp with the vehicle's size. Env: GP_NOBLOBS=1 turns them off; quality.h blobs / blobRange.
#pragma once
#include "tune.hpp"
#include <functional>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include "look_port.h"
#include "quality.h"
#include "shadows.hpp"

namespace bp {
using namespace godot;

// tunables: render priority (after shadows_port.h PRI_SHADOW_SOFT -3), the lift over the ground (life.ts:493), the stretch per metre of the sun's reach (life.ts:490), the fog constant (shadows.ts:410)
TUNE(int, PRI_BLOB, -2);
TUNE(double, LIFT, 0.185); TUNE(double, STRETCH, 0.55); TUNE(double, FOG_DENSITY, 0.0016);
constexpr double SHADE[3] = {0.74, 0.76, 0.81};  // shadows.ts:411
TUNE(int, START_CAP, 256);

inline bool enabled() { const char* e = std::getenv("GP_NOBLOBS"); return gq::cfg().blobs && !(e && *e && std::string(e) != "0"); }

class Pool {
 public:
  /** `parent`: the TS-frame node (its children are in TS coordinates; the z flip is its own) */
  void init(Node3D* parent) {
    Ref<ArrayMesh> am; am.instantiate();
    PackedVector3Array P, N; PackedVector2Array U; PackedInt32Array I;
    const float c[4][2] = {{-0.5f, -0.5f}, {0.5f, -0.5f}, {0.5f, 0.5f}, {-0.5f, 0.5f}};  // life.ts blobQuad: shadows.ts:423
    for (int i = 0; i < 4; i++) { P.push_back(Vector3(c[i][0], 0, c[i][1])); N.push_back(Vector3(0, 1, 0)); U.push_back(Vector2(c[i][0] + 0.5f, c[i][1] + 0.5f)); }
    for (int i : {0, 1, 2, 0, 2, 3}) I.push_back(i);
    Array a; a.resize(Mesh::ARRAY_MAX);
    a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_INDEX] = I;
    am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a);
    Ref<Shader> sh; sh.instantiate();
    sh->set_code("shader_type spatial;\nrender_mode unshaded, blend_mul, cull_disabled, depth_draw_never, fog_disabled;\nstencil_mode read, compare_not_equal, 2;\n#include \"res://shaders/port/shadows-blob.gdshaderinc\"\n");
    mat.instantiate(); mat->set_shader(sh); mat->set_render_priority(PRI_BLOB);
    mat->set_shader_parameter("fogDensity", (float)FOG_DENSITY);
    setShade();
    am->surface_set_material(0, mat);
    mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_mesh(am);
    cap = START_CAP; mm->set_instance_count(cap); mm->set_visible_instance_count(0);
    mmi = memnew(MultiMeshInstance3D); mmi->set_name("blobs"); mmi->set_multimesh(mm);
    mmi->set_custom_aabb(AABB(Vector3(-1e5f, -1e3f, -1e5f), Vector3(2e5f, 2e3f, 2e5f)));  // (the pool's bounds sit at the origin in the TS too: never culled)
    mmi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
    parent->add_child(mmi);
    sun = geo::shadows::shadowOffset(lk::state().d.sun.x, lk::state().d.sun.y, lk::state().d.sun.z);
    stretch = 1 + std::hypot(sun.x, sun.z) * STRETCH;  // life.ts:490
    ready = true;
  }
  bool on() const { return ready; }
  void begin() { n = 0; }
  /** life.ts:485 blob: lay one under something `height` tall, `len` by `wide` on the ground, facing `heading` (TS frame) */
  void push(double x, double z, double heading, double len, double wide, double height, const std::function<double(double, double)>& groundAt) {
    if (!ready || n >= MAXN) return;
    if (n >= cap) { cap *= 2; mm->set_instance_count(cap); }  // (grown: the instance buffer is reallocated and refilled each frame anyway)
    const double cx = x + sun.x * height * 0.5, cz = z + sun.z * height * 0.5;
    const Basis b = Basis(Vector3(0, 1, 0), (float)heading).scaled(Vector3((float)wide, 1.f, (float)(len * stretch)));
    mm->set_instance_transform(n++, Transform3D(b, Vector3((float)cx, (float)(LIFT + groundAt(cx, cz)), (float)cz)));
  }
  void end() { if (ready) mm->set_visible_instance_count(n); }
  /** overcast / sky changes: shadows.ts:165 softened */
  void setShade() {
    const double oc = lk::state().OVERCAST, k = oc < 0.01 ? 0.0 : 0.78 * oc;
    mat->set_shader_parameter("shade", Vector3((float)(SHADE[0] + (1 - SHADE[0]) * k), (float)(SHADE[1] + (1 - SHADE[1]) * k), (float)(SHADE[2] + (1 - SHADE[2]) * k)));
  }
 private:
  static constexpr int MAXN = 4096;
  Ref<ShaderMaterial> mat; Ref<MultiMesh> mm; MultiMeshInstance3D* mmi = nullptr;
  geo::shadows::XZv sun{0, 0}; double stretch = 1; int n = 0, cap = 0; bool ready = false;
};

}  // namespace bp
