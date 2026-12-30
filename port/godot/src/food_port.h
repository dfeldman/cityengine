// food_port.h — the order in the front basket of the player's bicycle: public/food/*.glb (one mesh, one 512 px WebP picture, metres, foot at y 0). Only the running order's model is in memory: read on a
// worker while he rides to the pick-up, shown from there to the drop-off, freed then. crowd_port.cpp hangs it on the node that turns with the bars and calls tick() a frame.
#pragma once
#include "helping.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <thread>
namespace foodport {
using namespace godot;
// the basket of geo/city_bike.hpp inside its lowest loop, in the bicycle's own metres
constexpr float FLOOR_Y = .7850f, RIM_Y = .968f, MID_Z = .5565f, WIDE = .286f, DEEP = .232f, WALL = .012f;      // WALL: free round the food at the rim, where the basket is that much wider
TUNE(double, FOOD_LEAST, 0.5);       // the most a big thing is shrunk to stand on the floor
TUNE(double, FOOD_SWAY, 1.0);        // 0: as if screwed down
TUNE(double, FOOD_HIGH, 0.53);       // metres over the floor at most: it hides no road
struct Loaded { Ref<Mesh> mesh; Ref<Texture2D> pic; bool ok = false; };
struct Job { std::string name; Loaded got; std::atomic<bool> done{false}; };
class Food {
  std::map<std::string, std::string> of; bool read = false; std::string dir, have, shown; std::shared_ptr<Job> job; Loaded now;
  Node3D* node = nullptr; Ref<ShaderMaterial> mat; float k = 1, high = .2f, playX = 0, playZ = 0;
  float ax = 0, az = 0, vx = 0, vz = 0, hop = 0, vh = 0, lastV = 0, lastS = 0, toBump = 3; unsigned seed = 7;
  float rnd() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.f; }
  void list() { if (read) return; read = true;
    bool ok = false; const PackedByteArray b = gp::dfBytes(dir + "/index.json", &ok); const std::string text((const char*)b.ptr(), (size_t)b.size());
    try { const geo::Json j = geo::Json::parse(text); if (const geo::Json* l = j.find("orders")) for (const auto& e : l->a) of[e["order"].str()] = e["file"].str(); } catch (...) { std::fprintf(stderr, "[food] no index\n"); } }
  static void load(std::shared_ptr<Job> j, std::string path) {
    bool ok = false; const PackedByteArray b = gp::dfBytes(path, &ok); Ref<GLTFDocument> d; d.instantiate(); Ref<GLTFState> st; st.instantiate();
    if (ok && d->append_from_buffer(b, String(), st, 0) == OK) if (Node* n = d->generate_scene(st)) {
      std::function<void(Node*)> walk = [&](Node* x) { if (auto* mi = Object::cast_to<MeshInstance3D>(x); mi && !j->got.ok && mi->get_mesh().is_valid()) { j->got.mesh = mi->get_mesh(); if (Ref<BaseMaterial3D> m = j->got.mesh->surface_get_material(0); m.is_valid()) j->got.pic = m->get_texture(BaseMaterial3D::TEXTURE_ALBEDO); j->got.ok = j->got.pic.is_valid(); }
        for (int i = 0; i < x->get_child_count(); i++) walk(x->get_child(i)); };
      walk(n); memdelete(n); }
    j->done = true; }
  static void say(const char* what, const std::string& n) { if (std::getenv("GP_DEBUG")) std::fprintf(stderr, "[food] %s %s\n", what, n.c_str()); }
public:
  std::string repo;
  /** the bicycle was taken apart (its nodes are gone) */
  void lost() { node = nullptr; mat = Ref<ShaderMaterial>(); shown.clear(); }
  void view(bool first) { if (mat.is_valid()) mat->set_shader_parameter("front", first ? 1.f : 0.f); }
  /** order: what he fetches or carries ("" for nothing); carried: it is in the basket; on: the node that turns with the bars; size: the bicycle's */
  void tick(const std::string& order, const std::string& emoji, bool carried, Node3D* on, float size, bool first, float dt, float speed, float steer) {
    dir = repo + "/public/food"; list(); std::string want; if (!order.empty()) { if (order[0] == '=') want = order.substr(1) + ".glb"; auto i = want.empty() ? of.find(order) : of.end(); if (want.empty() && i == of.end()) i = of.find("emoji " + emoji); if (want.empty() && i == of.end()) i = of.find("*"); if (i != of.end()) want = i->second; }
    if (want != have) { if (!have.empty()) say("freed", have); have = want; if (node) { node->queue_free(); lost(); } now = Loaded(); job.reset();
      if (!want.empty()) { job = std::make_shared<Job>(); job->name = want; auto j = job; const std::string p = dir + "/" + want; helping::start(); std::thread([j, p] { const helping::End end; load(j, p); }).detach(); } }
    if (job && job->done) { now = job->got; say(now.ok ? "read" : "MISSING", job->name); job.reset(); }
    if (node && !carried) { node->queue_free(); lost(); say("out of the basket", have); }
    if (!node && carried && now.ok && on) put(on, size, first);
    if (node) sway(std::min(dt, .05f), speed, steer, size); }
private:
  void put(Node3D* on, float size, bool first) {
    const AABB b = now.mesh->get_aabb(); const Vector3 e = b.size; const auto fit = [&](float w, float d) { return std::min({1.f, WIDE / w, DEEP / d, (float)FOOD_HIGH / e.y}); };
    const bool turn = fit(e.z, e.x) > fit(e.x, e.z) + .02f; const float w = turn ? e.z : e.x, d = turn ? e.x : e.z; k = std::max((float)FOOD_LEAST, fit(w, d)); high = e.y * k;
    playX = std::max(0.f, (WIDE - w * k) / 2); playZ = std::max(0.f, (DEEP - d * k) / 2);
    Ref<Shader> sh = ResourceLoader::get_singleton()->load("res://shaders/port/food.gdshader"); if (sh.is_null()) return; mat.instantiate(); mat->set_shader(sh); mat->set_shader_parameter("pic", now.pic); mat->set_shader_parameter("rim", (RIM_Y - FLOOR_Y) / k); view(first);
    node = memnew(Node3D); node->set_name("order"); MeshInstance3D* mi = memnew(MeshInstance3D); mi->set_mesh(now.mesh); mi->set_material_override(mat); mi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_ON);
    const Basis q(Vector3(0, 1, 0), turn ? 1.5707963f : 0.f); const Vector3 mid = b.position + b.size * .5f; mi->set_transform(Transform3D(q, -q.xform(Vector3(mid.x, b.position.y, mid.z)))); node->add_child(mi); on->add_child(node);
    ax = az = vx = vz = hop = vh = 0; say("in the basket", have); sway(0, 0, 0, size); }
  /** a damped spring: it leans out of a bend, back when he pulls away, and hops a little over what the wheel meets; never further than the basket leaves it, never through the floor */
  void sway(float dt, float speed, float steer, float size) {
    if (dt > 0) {
      const float pull = std::clamp((speed - lastV) / dt, -4.f, 4.f), bend = std::clamp(speed * speed * std::tan(steer) / 1.05f, -4.f, 4.f); lastV = speed; const float s = (float)FOOD_SWAY;
      if ((toBump -= std::fabs(speed) * dt) < 0) { toBump = 1.5f + 6 * rnd(); const float g = s * std::min(1.f, std::fabs(speed) / 6) * (.3f + .7f * rnd()); vx += g * .30f * (rnd() - .5f); vz += g * .30f * (rnd() - .5f); vh += g * .16f; }
      const int n = 1 + (int)(dt / .012f); const float h = dt / n; for (int i = 0; i < n; i++) { vx += (-90 * (ax - s * .008f * bend) - 5 * vx) * h; vz += (-90 * (az + s * .006f * pull) - 5 * vz) * h; ax += vx * h; az += vz * h; vh -= 9.8f * h; hop += vh * h; if (hop < 0) { hop = 0; vh = vh < -.05f ? -.25f * vh : 0; } } }
    // what the walls leave at the height of the rim, as an angle about its foot; a corner of the foot that would dip under the floor lifts the whole
    const float up = std::max(.05f, std::min(high, RIM_Y - FLOOR_Y)), mx = std::min(.05f, (playX + WALL * up / (RIM_Y - FLOOR_Y)) / up), mz = std::min(.05f, (playZ + WALL * up / (RIM_Y - FLOOR_Y)) / up); ax = std::clamp(ax, -mx, mx); az = std::clamp(az, -mz, mz); hop = std::min(hop, .008f);
    const float lift = hop + std::fabs(ax) * (WIDE / 2 - playX) + std::fabs(az) * (DEEP / 2 - playZ);
    node->set_transform(Transform3D(Basis(Vector3(1, 0, 0), az) * Basis(Vector3(0, 0, 1), -ax) * Basis::from_scale(Vector3(k, k, k) * size), Vector3(0, FLOOR_Y + lift, MID_Z) * size)); }
};
}
