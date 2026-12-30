#include "helping.hpp"
#include "tune.hpp"
#include "trams_port.h"
#include "quality.h"
#include "look_port.h"
#include "blobs_port.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <map>
#include <thread>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/geometry_instance3d.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/transform3d.hpp>

#include "mesh_builder.hpp"
#include "trains_models.hpp"
#include "rail_cars.hpp"
#include "park_cabin.hpp"

using namespace godot;
namespace gs = geo::sim;

namespace cityport {
namespace {
TUNE(int, MAIN_LINE_MAX, 2);   // kinds 0 (main line) and 1 (metro) are drawn only when gq trams.mainLine is on

const char* TRAM_SHADER = R"(shader_type spatial;
render_mode cull_disabled;
uniform float night = 0.0;
varying vec3 tint; varying float vKind; varying vec3 vP;
const float PANE_GLOW = 0.55, PANE_LONG = 1.35, PANE_ROUGH = 0.12;   // the saloon's light in the windows after dark; a window between two posts, m
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }   // display -> linear (bjs_lin)
void vertex() { tint = INSTANCE_CUSTOM.rgb; vKind = COLOR.a; vP = VERTEX; }
void fragment() {
  float body = step(0.9, vKind), pane = step(0.045, COLOR.b - COLOR.r) * step(COLOR.b, 0.28) * step(vKind, 0.39);   // the builders' glass: dark and a little blue
  float lamp = step(0.4, vKind) * (1.0 - body);
  ALBEDO = lin(mix(COLOR.rgb, tint, body));
  float post = smoothstep(0.03, 0.05, abs(fract(vP.z / PANE_LONG) - 0.5) * -1.0 + 0.5);
  EMISSION = lin(COLOR.rgb) * lamp * (0.35 + 0.65 * night) + vec3(1.0, 0.8, 0.55) * PANE_GLOW * pane * post * night;
  ROUGHNESS = mix(0.5, PANE_ROUGH, pane); METALLIC = 0.15 * (1.0 - pane);
})";

// the TS mesh (positions, normals, uvs, colours, indices) as an ArrayMesh with the tram material
Ref<ArrayMesh> toMesh(const geo::MeshBuilder& body, const Ref<ShaderMaterial>& mat) {
  PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U; PackedInt32Array I;
  const size_t nv = body.vertexCount();
  P.resize((int64_t)nv); N.resize((int64_t)nv); C.resize((int64_t)nv); U.resize((int64_t)nv);
  for (size_t i = 0; i < nv; i++) {
    P[(int64_t)i] = Vector3((float)body.positions[i * 3], (float)body.positions[i * 3 + 1], (float)body.positions[i * 3 + 2]);
    N[(int64_t)i] = Vector3((float)body.normals[i * 3], (float)body.normals[i * 3 + 1], (float)body.normals[i * 3 + 2]);
    C[(int64_t)i] = Color((float)body.colors[i * 4], (float)body.colors[i * 4 + 1], (float)body.colors[i * 4 + 2], (float)body.colors[i * 4 + 3]);
    U[(int64_t)i] = Vector2((float)body.uvs[i * 2], (float)body.uvs[i * 2 + 1]);
  }
  I.resize((int64_t)body.indices.size());
  for (size_t i = 0; i < body.indices.size(); i++) I[(int64_t)i] = (int32_t)body.indices[i];
  Array arr; arr.resize(Mesh::ARRAY_MAX);
  arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_TEX_UV] = U; arr[Mesh::ARRAY_INDEX] = I;
  Ref<ArrayMesh> mesh;
  mesh.instantiate();
  mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr); mesh->park();
  mesh->surface_set_material(0, mat);
  return mesh;
}
// the port's own cable cars, streetcars, light rail and metro (cable_car.hpp, rail_cars.hpp, moto.gdshader): the material in the colour's red, from 30 on its own colour in the rest; the axle in the uv
TUNE(double, CABLE_NEAR, 45);   // m within which the lettering, linings and slats are drawn
Ref<ArrayMesh> ownMesh(const geo::railcars::Car& b, const Ref<ShaderMaterial>& mat) {
  const int64_t n = (int64_t)b.v.size(); PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U; PackedInt32Array I; P.resize(n); N.resize(n); C.resize(n); U.resize(n); I.resize((int64_t)b.i.size());
  for (int64_t i = 0; i < n; i++) { const auto& q = b.v[(size_t)i]; P.set(i, Vector3(q.p[0], q.p[1], q.p[2])); N.set(i, Vector3(q.n[0], q.n[1], q.n[2])); const auto s = b.of(q.mat); C.set(i, Color((float)s.mat / 255.f, (float)s.c[0], (float)s.c[1], (float)s.c[2])); U.set(i, Vector2(q.axle[0], q.axle[1])); } for (size_t i = 0; i < b.i.size(); i++) I.set((int64_t)i, (int32_t)b.i[i]);
  Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_INDEX] = I; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); m->park(); m->surface_set_material(0, mat); return m;
}
// a model drawn in place of the TypeScript's: [near, further], two slots after the rest
struct OwnCar { int kind, variant, role; double wheelR = .33; int slot = -1; geo::railcars::Car body[4]; };   // the fourth: only the gondola, from within, while the camera is in it
   // (the third: near, its doors open)
std::vector<OwnCar> ownCars(bool metro) {
  std::vector<OwnCar> o; if (metro) { for (int r = 0; r < 3; r++) { o.push_back({1, 0, r}); o.push_back({2, 0, r}); } } else { for (int v = 0; v < 2; v++) o.push_back({3, v, 0}); for (int v = 0; v < 7; v++) o.push_back({2, v, 0}); o.push_back({4, 0, 0}); o.push_back({5, 0, 0}); }
  return o;
}
void buildOwn(OwnCar& o, bool metro) {
  namespace rc = geo::railcars; for (int k = 0; k < 3; k++) { const int fine = k == 1 ? 1 : 2; const bool open = k == 2; if (open && (o.kind == 3 || o.kind == 1)) { o.body[2] = o.body[0]; continue; } rc::Car& c = o.body[k];
    if (metro) c = o.kind == 1 ? rc::mp73(o.role, fine) : rc::citadis(o.role, fine, open); else if (o.kind == 3) { static_cast<geo::cablecar::Car&>(c) = geo::cablecar::build(o.variant, fine); c.wheelR = .28; } else c = o.kind == 5 ? rc::parkCabin(fine, open) : o.kind == 4 ? rc::lrv(fine, open) : o.variant < 6 ? rc::pcc(o.variant, fine, open) : rc::witt(fine, open); }
  if (o.kind == 5 && !metro) o.body[3] = rc::parkCabinInside();
  o.wheelR = o.body[0].wheelR;
}
}  // namespace

// One model: a (stock kind, variant, role) body, built on the worker, drawn by its own MultiMesh.
// role 0 is the middle car, 1 the head (car 0), 2 the tail (the last car): life.ts:736.
struct TramSlot {
  geo::MeshBuilder body;
  Ref<MultiMesh> mm;
  MultiMeshInstance3D* node = nullptr;
  PackedFloat32Array buf;
  int n = 0;
};

struct TramFleet::Impl {
  Node3D* parent = nullptr;
  bool metro = false;
  gs::Trains trains;
  geo::TrainModels models;                         // trains_models.hpp: the region's model lists, [kind][variant]
  std::vector<std::vector<std::array<int, 3>>> slotOf;  // [kind][variant][role] -> slot index, -1 when the variant has no such model
  std::vector<TramSlot> slots;
  std::vector<OwnCar> own;
  std::map<long, std::array<double, 3>> ownRoll;           // a car's last place and how far its wheels have turned
  Ref<Shader> shader;
  Ref<ShaderMaterial> mat;
  int cap = 0, n = 0, nearMaxV = 0;
  long capHitsV = 0;
  double updMax = 0;
  bp::Pool* blobs = nullptr; geo::Point eye{}; bool haveEye = false;
  bool haveCar = false; double carX = 0, carY = 0, carZ = 0, carH = 0;
  // the bodies are built on a worker (pure C++), adopted by the main thread when done
  std::thread worker;
  std::atomic<bool> built{false};
  bool adopted = false;
  std::map<long, std::vector<double>> tileRails;  // tile -> the rail ids (kept for stats only)
  explicit Impl(bool p) : metro(p), trains(p ? gs::stockRer() : gs::stockSF()), models(p ? geo::rerTrainModels() : geo::bartTrainModels()) {
    slotOf.resize(models.size());
    for (size_t k = 0; k < models.size(); k++) {
      slotOf[k].resize(models[k].size());
      for (size_t v = 0; v < models[k].size(); v++) {
        const geo::TrainModel& tm = models[k][v];
        const bool has[3] = {(bool)tm.mid, tm.hasHead && (bool)tm.head, tm.hasTail && (bool)tm.tail};
        for (int r = 0; r < 3; r++) {
          slotOf[k][v][(size_t)r] = -1;
          if (!has[r]) continue;
          slotOf[k][v][(size_t)r] = (int)slots.size();
          slots.emplace_back();
        }
      }
    }
  }

  void adopt() {
    cap = std::max(1, (int)gq::cfg().tramCap);
    for (auto& s : slots) {
      Ref<MultiMesh> mm;
      mm.instantiate();
      mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_use_colors(false); mm->set_use_custom_data(true);
      mm->set_mesh(toMesh(s.body, mat)); mm->set_instance_count(cap); mm->set_visible_instance_count(0);
      mm->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 2000, 40000)));
      s.mm = mm;
      s.node = memnew(MultiMeshInstance3D); s.node->set_name("tram_model"); s.node->set_multimesh(mm);
      s.node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
      s.node->set_visible(false);
      parent->add_child(s.node);
      s.buf.resize((int64_t)cap * 16);
    }
    if (Ref<Shader> sh = ResourceLoader::get_singleton()->load("res://shaders/port/moto.gdshader"); sh.is_valid()) {
      Ref<ShaderMaterial> cm; cm.instantiate(); cm->set_shader(sh);
      for (auto& o : own) { const int first = (int)slots.size(); for (auto& b : o.body) { if (&b == o.body + 3 && o.kind != 5) continue;
        TramSlot s; s.mm.instantiate(); s.mm->set_transform_format(MultiMesh::TRANSFORM_3D); s.mm->set_use_colors(false); s.mm->set_use_custom_data(true); s.mm->set_mesh(ownMesh(b, cm)); s.mm->set_instance_count(cap); s.mm->set_visible_instance_count(0); s.mm->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 2000, 40000)));
        s.node = memnew(MultiMeshInstance3D); s.node->set_name((std::string(o.kind == 3 ? "cable_car_" : "rail_car_") + std::to_string(o.kind) + "_" + std::to_string(o.variant) + "_" + std::to_string(o.role) + (&b == o.body ? "_near" : &b == o.body + 1 ? "_far" : &b == o.body + 2 ? "_open" : "_inside")).c_str()); s.node->set_multimesh(s.mm); s.node->set_visible(false); parent->add_child(s.node); s.buf.resize((int64_t)cap * 16); slots.push_back(std::move(s)); b = {};
      } o.slot = first; }
    }
    adopted = true;
  }
};

TramFleet::TramFleet(Node3D* parent, const std::string& stock) : I(new Impl(stock == "metro")) {
  I->parent = parent;
  I->shader.instantiate(); I->shader->set_code(TRAM_SHADER);
  I->mat.instantiate(); I->mat->set_shader(I->shader);
  I->mat->set_shader_parameter("night", (float)lk::state().NIGHT);
  Impl* m = I.get();
  helping::start(); m->worker = std::thread([m]() { const helping::End end;
    for (size_t k = 0; k < m->models.size(); k++)
      for (size_t v = 0; v < m->models[k].size(); v++) {
        const geo::TrainModel& tm = m->models[k][v];
        const std::array<geo::Build, 3> roles = {tm.mid, tm.hasHead ? tm.head : geo::Build(), tm.hasTail ? tm.tail : geo::Build()};
        for (int r = 0; r < 3; r++) {
          const int si = m->slotOf[k][v][(size_t)r];
          if (si >= 0 && roles[(size_t)r]) roles[(size_t)r](m->slots[(size_t)si].body);
        }
      }
    m->own = ownCars(m->metro); for (auto& o : m->own) buildOwn(o, m->metro);
    m->built = true;
  });
}
TramFleet::~TramFleet() { if (I->worker.joinable()) I->worker.join(); }

gs::Trains& TramFleet::sim() { return I->trains; }
void TramFleet::setEye(double x, double z) { I->eye = {x, z}; I->haveEye = true; }
void TramFleet::setBlobs(bp::Pool* p) { I->blobs = p; }
int TramFleet::nearNow() const { return I->n; }
int TramFleet::nearMax() const { return I->nearMaxV; }
long TramFleet::capHits() const { return I->capHitsV; }
int TramFleet::railsLive() const { return (int)I->trains.liveRails(); }
int TramFleet::trainsLive() const { int c = 0; for (auto& t : I->trains.trains) if (!I->trains.rails[t.rail].dead) c++; return c; }
double TramFleet::updateMsMax() const { return I->updMax; }
bool TramFleet::lookCar(int what, double& x, double& z, double& h) const {
  const auto& T = I->trains; const gs::TransitBody* got = nullptr; double best = 1e18, wait = 0;
  for (auto& b : T.transitBodies) {
    if ((b.kind == 3) != (what == 21 || what == 23)) continue; const size_t i = (size_t)std::atoi(b.id.c_str()); const double w = i < T.trains.size() ? T.trains[i].wait : 0;
    if (what >= 22 && w <= 1.5) continue; const double d = std::hypot(b.x - x, b.z - z); if (d < best) best = d, got = &b, wait = w;
  }
  static auto said = std::chrono::steady_clock::time_point(); const auto t = std::chrono::steady_clock::now(); const bool say = std::chrono::duration<double>(t - said).count() > 2; if (say) said = t;
  if (!got) { if (say) std::fprintf(stderr, "LOOKTRAM %d none of %zu\n", what, T.transitBodies.size()); return false; }
  x = got->x; z = got->z; h = got->heading; if (say) std::fprintf(stderr, "LOOKTRAM %d id=%s kind=%d at=(%.1f,%.1f) head=%.2f v=%.1f wait=%.0f off=%.0f\n", what, got->id.c_str(), got->kind, x, z, h, got->speed, wait, best);
  return true;
}
bool TramFleet::nearestCar(double& x, double& y, double& z, double& h) const { if (!I->haveCar) return false; x = I->carX; y = I->carY; z = I->carZ; h = I->carH; return true; }

void TramFleet::tileIn(long key, const std::vector<gs::TrainRailIn>& rails, const std::vector<geo::Point>& stops) {
  const std::string k = std::to_string(key);
  I->trains.addStops(stops);   // game.ts:1778: the tile's stops first, so its own lines find them
  static const bool LOG = std::getenv("GP_TRAMLOG") != nullptr; if (LOG && !rails.empty()) for (auto& r : rails) std::fprintf(stderr, "TRAMTILE %s rail %ld %s n=%zu h=%d off=%d\n", k.c_str(), (long)r.id, r.kind.c_str(), r.points.size() / 2, (int)(bool)r.heights, (int)r.disused);
  I->trains.addRails(rails, k);
}
void TramFleet::tileOut(long key) { I->trains.dropTile(std::to_string(key)); }

void TramFleet::update(double dt, const std::vector<gs::Obst>& vehicles, const std::vector<gs::Obst>& walkers, geo::Point at, geo::Point focus,
                       const std::function<double(double, double)>& groundAt) {
  Impl& m = *I;
  const auto t0 = std::chrono::steady_clock::now();
  if (!m.adopted && m.built) m.adopt();
  m.trains.heightAt = groundAt;
  m.n = 0;
  for (auto& s : m.slots) s.n = 0;
  const bool mainLine = gq::cfg().tramMainLine != 0;
  m.trains.drawn = [&m, mainLine, &groundAt, at](size_t train, int car, geo::Point p, double heading, double pitch, double y, int kind, int variant, int rail) {
    if (!m.adopted || (kind < MAIN_LINE_MAX && !mainLine)) return;
    if (m.n >= m.cap) { m.capHitsV++; return; }
    const gs::TrainKind* kd = m.trains.kindOf(kind);
    if (!kd || kind < 0 || (size_t)kind >= m.slotOf.size() || variant < 0 || (size_t)variant >= m.slotOf[(size_t)kind].size()) return;
    const gs::TrainVariant& vp = kd->variants[(size_t)variant];
    // life.ts:736 `c === 0 && vp.head ? head : c === cars - 1 && vp.tail ? tail : mid`
    const geo::TrainModel& tm = m.models[(size_t)kind][(size_t)variant];
    const bool head = car == 0 && tm.hasHead;
    const bool tail = !head && car == kd->cars - 1 && tm.hasTail;
    const int role = head ? 1 : tail ? 2 : 0;
    int si = m.slotOf[(size_t)kind][(size_t)variant][(size_t)role];
    const OwnCar* own = nullptr; for (auto& o : m.own) if (o.slot >= 0 && o.kind == kind && o.variant == variant && o.role == role) { own = &o; si = o.slot + (std::hypot(p.x - (m.haveEye ? m.eye.x : at.x), p.z - (m.haveEye ? m.eye.z : at.z)) > CABLE_NEAR + vp.shadow[0] / 2 ? 1 : m.trains.trains[train].wait > 1.5 ? 2 : 0); if (kind == 5 && !m.metro && m.haveEye && std::hypot(p.x - m.eye.x, p.z - m.eye.z) < 1.9 && m.trains.riderCar == (int)train) si = o.slot + 3; break; }
    if (si < 0) return;
    if (m.blobs && m.blobs->on()) m.blobs->push(p.x, p.z, heading, vp.shadow[0], vp.shadow[1], vp.shadow[2], groundAt);   // life.ts:742 the blob under each car drawn
    TramSlot& s = m.slots[(size_t)si];
    gs::Rgb col = kd->colour;
    if (!vp.liveries.empty()) col = vp.liveries[(size_t)rail % vp.liveries.size()];                 // life.ts: liveries[t.rail % n]
    (void)train;
    // the model is built in metres, facing +z: its own size, placed by heading and pitch (life.ts: the car's rotation)
    const Basis b = Basis(Vector3(0, 1, 0), (float)heading) * Basis(Vector3(1, 0, 0), kind == 5 && !m.metro ? 0.f : (float)pitch);   // (San Francisco's gondola hangs level from its cable) pitch: life.ts (Babylon: positive drops the nose) = Godot +X rotation of the car's nose
    const Vector3 a = b.get_column(0), u = b.get_column(1), w = b.get_column(2);
    float* d = s.buf.ptrw() + (int64_t)s.n * 16;
    d[0] = a.x; d[1] = u.x; d[2] = w.x; d[3] = (float)p.x;
    d[4] = a.y; d[5] = u.y; d[6] = w.y; d[7] = (float)y;
    d[8] = a.z; d[9] = u.z; d[10] = w.z; d[11] = (float)p.z;
    d[12] = (float)col[0]; d[13] = (float)col[1]; d[14] = (float)col[2]; d[15] = 0;
    if (own) { auto [it, fresh] = m.ownRoll.try_emplace((long)train * 8 + car, std::array<double, 3>{p.x, p.z, 0}); auto& c = it->second; const double go = (p.x - c[0]) * std::sin(heading) + (p.z - c[1]) * std::cos(heading); if (std::fabs(go) < 5) c[2] = std::fmod(c[2] + go / own->wheelR + 2 * M_PI, 2 * M_PI); c[0] = p.x; c[1] = p.z; (void)fresh; const long tr = (long)train; d[15] = (float)c[2]; if (kind != 3) d[15] += (float)(2 * M_PI * ((tr & 1) + 2 * ((tr / 2 + car * 3) % 7))); }   // + whole turns: the car's number, 0 to 13 (its passengers; odd or even, where it goes)
    s.n++;
    m.n++;
  };
  m.trains.update(dt, vehicles, walkers, at, focus, gq::cfg().tramRange);
  m.trains.drawn = nullptr;
  m.haveCar = false;
  { double best = 1e18; for (auto& b : m.trains.transitBodies) { const double d = std::hypot(b.x - at.x, b.z - at.z); if (d < best) { best = d; m.haveCar = true; m.carX = b.x; m.carY = b.y; m.carZ = b.z; m.carH = b.heading; } } }
  static const bool LOG = std::getenv("GP_TRAMLOG") != nullptr; static long fr = 0;
  if (LOG && fr % 120 == 119) std::fprintf(stderr, "TRAMLOG rails=%zu live=%d trains=%d built=%d adopted=%d drawn=%d dt=%.3f\n", m.trains.rails.size(), railsLive(), trainsLive(), (int)m.built, (int)m.adopted, m.n, dt);
  if (LOG && (++fr % 120) == 0) for (auto& b : m.trains.transitBodies) if (b.id.size() > 1 && b.id.back() == '0') std::fprintf(stderr, "TRAMLOG %s at=(%.1f,%.1f) head=%.2f v=%.1f rider=(%.1f,%.1f) d=%.0f\n", b.id.c_str(), b.x, b.z, b.heading, b.speed, at.x, at.z, std::hypot(b.x - at.x, b.z - at.z));
  if (m.adopted) {
    for (auto& s : m.slots) {
      if (s.n > 0) s.mm->set_buffer(s.buf);
      s.mm->set_visible_instance_count(s.n);
      s.node->set_visible(s.n > 0);
    }
    m.nearMaxV = std::max(m.nearMaxV, m.n);
  }
  m.updMax = std::max(m.updMax, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
}

}  // namespace cityport
