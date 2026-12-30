// zoo_port.cpp — see zoo_port.h
#include "helping.hpp"
#include "tune.hpp"
#include "zoo_port.h"
#include "baked_people.h"
#include "quality.h"
#include "../../geo/city_state.hpp"
#include "../../geo/skinned_glb.hpp"
#include "../../geo/zoo.hpp"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>

using namespace godot;
namespace gz = geo::zoo;

namespace gp {
namespace {
const bool GIVE_WAY_ON = (geo::zoo::giveWay = true);   // no walking on the spot behind another animal
const bool SKIP_OFF_MAP_ON = (geo::zoo::skipOffMap = true);
const bool KEEP_OFF_ON = (geo::zoo::keepOff = true);   // no giraffe through the roof, no deer on the trunk road
TUNE(double, ZOO_FPS, 30); TUNE(double, LOG_EVERY, 5);      // poses a second in the bone texture (TS: 60 fps clips sampled each frame); RIDE-ZOO line
TUNE(double, BEHIND, 25);                      // an animal further than this behind the camera's plane is not drawn
TUNE(int, TEX_MAX, 1024);                      // an animal's skin at most this wide (tunable)
bool envSet(const char* k) { const char* v = std::getenv(k); return v && *v && *v != '0'; }
double msNow() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// instance: transform (with the animal's size), COLOR = (this clip's row, the last clip's row, how far the change has gone, 1)
const float GIRAFFE_SAT = 0.52f, LION_SAT = 0.75f;   // the models' skins are orange; a giraffe is buff with brown patches
const char* ZOO_SHADER = R"(shader_type spatial;
render_mode cull_back;
uniform sampler2D bake : filter_nearest, repeat_disable;
uniform sampler2D tex : source_color, filter_linear_mipmap_anisotropic, repeat_enable;
uniform vec3 tint = vec3(1.0);
uniform float sat = 1.0;
uniform vec3 lift = vec3(0.05, 0.047, 0.044);   // the shade's floor, as the street crowd's (display space)
uniform float night = 0.0;
mat4 bone(float b, int f) {
  int o = int(b + 0.5) * 3;
  vec4 x = texelFetch(bake, ivec2(o, f), 0), y = texelFetch(bake, ivec2(o + 1, f), 0), z = texelFetch(bake, ivec2(o + 2, f), 0);
  return mat4(vec4(x.x, y.x, z.x, 0.0), vec4(x.y, y.y, z.y, 0.0), vec4(x.z, y.z, z.z, 0.0), vec4(x.w, y.w, z.w, 1.0));
}
mat4 pose(vec4 B, vec4 W, int f) {
  mat4 M = bone(B.x, f) * W.x;
  if (W.y > 0.0) M += bone(B.y, f) * W.y;
  if (W.z > 0.0) M += bone(B.z, f) * W.z;
  if (W.w > 0.0) M += bone(B.w, f) * W.w;
  return M;
}
void vertex() {
  mat4 M = pose(CUSTOM1, CUSTOM2, int(COLOR.r + 0.5));
  if (COLOR.b < 0.999) M = pose(CUSTOM1, CUSTOM2, int(COLOR.g + 0.5)) * (1.0 - COLOR.b) + M * COLOR.b;
  VERTEX = (M * vec4(VERTEX, 1.0)).xyz;
  NORMAL = normalize(mat3(M) * NORMAL);
}
void fragment() {
  vec3 lin = texture(tex, UV).rgb * tint;
  ALBEDO = mix(vec3(dot(lin, vec3(0.2126, 0.7152, 0.0722))), lin, sat); ROUGHNESS = 0.85; SPECULAR = 0.15;
})";

struct Model { geo::SkinnedGlb g; Ref<Image> skin; std::vector<geo::SkinnedGlb::Clip> all; std::string species, err; };
struct Kind { bool asked = false, ok = false; Fleetlet f; Ref<ShaderMaterial> mat; int at[gz::NCLIPS] = {-1, -1, -1}, frames[gz::NCLIPS] = {}; double secs[gz::NCLIPS] = {}; };
struct FenceMesh { MeshInstance3D* node = nullptr; };

struct Menagerie {
  Node3D* node = nullptr; uint64_t rootId = 0; std::string repo; std::unique_ptr<gz::Zoo> zoo; std::function<std::optional<double>(double, double)> look; Ref<Shader> shader; std::map<std::string, Kind> kinds; std::vector<FenceMesh> fences;
  std::mutex mu; std::deque<std::string> jobs; std::deque<std::unique_ptr<Model>> done; std::thread worker; std::atomic<bool> stop{false}, busy{false}; int failed = 0, built = 0, maxDrawn = 0; double logAt = 0, msMax = 0, msSum = 0; long msN = 0;
  void join() { stop = true; if (worker.joinable()) worker.join(); }

  void want(const std::string& sp) {
    Kind& k = kinds[sp]; if (k.asked) return; k.asked = true; { std::lock_guard<std::mutex> l(mu); jobs.push_back(sp); if (busy) return; busy = true; } if (worker.joinable()) worker.join();
    helping::start(); worker = std::thread([this]() { const helping::End end; while (!stop) { std::string s; { std::lock_guard<std::mutex> l(mu); if (jobs.empty()) { busy = false; return; } s = jobs.front(); jobs.pop_front(); } auto m = read(s); std::lock_guard<std::mutex> l(mu); done.push_back(std::move(m)); } });
  }
  std::unique_ptr<Model> read(const std::string& sp) const {   // worker
    auto m = std::make_unique<Model>(); m->species = sp; const std::string path = repo + "/public/models/" + gz::speciesOf(sp).file; std::string b;
    try { if (!geo::datafs::read(path, b)) throw std::runtime_error("no file"); m->g = geo::SkinnedGlb::load(b, {"idle", "browse", "walk"}, ZOO_FPS, &m->all);
      PackedByteArray a; a.resize((int64_t)m->g.image.size()); if (!m->g.image.empty()) std::memcpy(a.ptrw(), m->g.image.data(), m->g.image.size()); m->skin.instantiate(); const Error e = m->g.webp ? m->skin->load_webp_from_buffer(a) : m->g.image.size() > 3 && (uint8_t)m->g.image[0] == 0x89 ? m->skin->load_png_from_buffer(a) : m->skin->load_jpg_from_buffer(a); if (e != OK || m->skin->is_empty()) throw std::runtime_error("its picture");
      const int w = m->skin->get_width(), h = m->skin->get_height(); if (std::max(w, h) > TEX_MAX) m->skin->resize(std::max(1, w * TEX_MAX / std::max(w, h)), std::max(1, h * TEX_MAX / std::max(w, h))); m->skin->convert(Image::FORMAT_RGBA8); m->skin->generate_mipmaps(); m->g.image.clear();
    } catch (const std::exception& e) { m->err = path + ": " + e.what(); }
    return m;
  }
  void adopt() {
    std::unique_ptr<Model> m; { std::lock_guard<std::mutex> l(mu); if (done.empty()) return; m = std::move(done.front()); done.pop_front(); } if (!m->err.empty()) { failed++; std::fprintf(stderr, "ZOO failed %s\n", m->err.c_str()); return; }
    const geo::SkinnedGlb& g = m->g; Kind& k = kinds[m->species]; const int64_t n = (int64_t)g.positions.size() / 3; PackedVector3Array P, N; PackedVector2Array U; PackedFloat32Array C1, C2; PackedInt32Array I; P.resize(n); N.resize(n); U.resize(n); C1.resize(n * 4); C2.resize(n * 4); I.resize((int64_t)g.indices.size());
    std::memcpy((void*)P.ptrw(), g.positions.data(), (size_t)n * 12); std::memcpy((void*)N.ptrw(), g.normals.data(), (size_t)n * 12); std::memcpy((void*)U.ptrw(), g.uvs.data(), (size_t)n * 8); std::memcpy(C1.ptrw(), g.joints.data(), (size_t)n * 16); std::memcpy(C2.ptrw(), g.weights.data(), (size_t)n * 16); int32_t* ix = I.ptrw(); for (size_t t = 0; t < g.indices.size(); t++) ix[t] = (int32_t)g.indices[t];
    Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_CUSTOM1] = C1; a[Mesh::ARRAY_CUSTOM2] = C2; a[Mesh::ARRAY_INDEX] = I; const uint64_t q = Mesh::ARRAY_CUSTOM_RGBA_FLOAT, flags = (q << Mesh::ARRAY_FORMAT_CUSTOM1_SHIFT) | (q << Mesh::ARRAY_FORMAT_CUSTOM2_SHIFT);
    Ref<ArrayMesh> mesh; mesh.instantiate(); mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a, Array(), Dictionary(), flags);
    PackedByteArray bytes; const int64_t texels = (int64_t)g.nFrames * g.nJoints * 3; bytes.resize(texels * 16); std::memcpy(bytes.ptrw(), g.bones.data(), (size_t)texels * 16);
    if (shader.is_null()) { shader.instantiate(); shader->set_code(ZOO_SHADER); } k.mat.instantiate(); k.mat->set_shader(shader); k.mat->set_shader_parameter("bake", ImageTexture::create_from_image(Image::create_from_data(g.nJoints * 3, g.nFrames, false, Image::FORMAT_RGBAF, bytes)));
    k.mat->set_shader_parameter("tex", ImageTexture::create_from_image(m->skin)); k.mat->set_shader_parameter("tint", Vector3((float)g.baseColour[0], (float)g.baseColour[1], (float)g.baseColour[2])); k.mat->set_shader_parameter("sat", m->species == "giraffe" ? GIRAFFE_SAT : m->species == "lion" ? LION_SAT : 1.0f); k.mat->set_shader_parameter("night", (float)lk::state().NIGHT); mesh->surface_set_material(0, k.mat);
    for (const auto& c : g.clips) { const int i = gz::Zoo::clipOf(c.name); k.at[i] = c.at; k.frames[i] = c.frames; k.secs[i] = c.secs; } auto& cs = zoo->clips[m->species]; cs.clear(); for (const auto& c : m->all) cs.push_back({c.name, c.secs});
    k.f.open(node, mesh, false, ("zoo." + m->species).c_str()); k.f.tris = (long)g.indices.size() / 3; k.ok = true; built++;
  }

  // a pen's fence as one mesh: boxes, and for a big cat the steel net between the posts
  void fence(size_t i) {
    const gz::Pen& pen = zoo->pens[i]; if (!pen.herd->fence || fences[i].node) return; const bool net = pen.herd->fence == 2; const auto bs = zoo->fence(pen); PackedVector3Array P, N; PackedInt32Array I;
    for (const auto& b : bs) { const double cy = std::cos(b.yaw), sy = std::sin(b.yaw), cp = std::cos(b.pitch), sp = std::sin(b.pitch), ax[3][3] = {{cy, 0, -sy}, {sy * sp, cp, cy * sp}, {sy * cp, -sp, cy * cp}}, s[3] = {b.sx / 2, b.sy / 2, b.sz / 2};
      for (int f = 0; f < 6; f++) { const int k = f / 2, u = (k + 1) % 3, v = (k + 2) % 3; const double sg = f % 2 ? -1 : 1; const int32_t v0 = (int32_t)P.size(); for (int c = 0; c < 4; c++) { const double cu = c == 0 || c == 3 ? -1 : 1, cv = c < 2 ? -1 : 1; double p[3] = {b.x, b.y, b.z}; for (int d = 0; d < 3; d++) p[d] += ax[k][d] * s[k] * sg + ax[u][d] * s[u] * cu + ax[v][d] * s[v] * cv; P.push_back(Vector3((float)p[0], (float)p[1], (float)p[2])); N.push_back(Vector3((float)(ax[k][0] * sg), (float)(ax[k][1] * sg), (float)(ax[k][2] * sg))); } for (int o : {0, 1, 2, 0, 2, 3}) I.push_back(v0 + o); } }
    Ref<ArrayMesh> m; m.instantiate(); auto surf = [&](const double* c, float alpha) { Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_INDEX] = I; m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); Ref<StandardMaterial3D> t; t.instantiate(); t->set_albedo(Color((float)c[0], (float)c[1], (float)c[2], alpha)); t->set_roughness(0.9f); t->set_metallic(0.f); t->set_cull_mode(BaseMaterial3D::CULL_DISABLED); if (alpha < 1) t->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA); m->surface_set_material(m->get_surface_count() - 1, t); };
    surf(net ? gz::STEEL : gz::WOOD, 1);
    if (net) { P.clear(); N.clear(); I.clear(); const auto ps = zoo->fencePosts(pen); for (size_t k = 0; k < ps.size(); k++) { const auto &p = ps[k], &q = ps[(k + 1) % ps.size()]; const double dx = q[0] - p[0], dz = q[2] - p[2], l = std::hypot(dx, dz); const Vector3 nn((float)(dz / l), 0.f, (float)(-dx / l)); const int32_t v0 = (int32_t)P.size(); for (int c = 0; c < 4; c++) { const auto& e = c == 0 || c == 3 ? p : q; P.push_back(Vector3((float)e[0], (float)(e[1] + (c > 1 ? gz::MESH_H : 0)), (float)e[2])); N.push_back(nn); } for (int o : {0, 1, 2, 0, 2, 3}) I.push_back(v0 + o); } surf(gz::STEEL, (float)gz::MESH_ALPHA); }
    MeshInstance3D* mi = memnew(MeshInstance3D); mi->set_name("zoo.fence"); mi->set_mesh(m); mi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); node->add_child(mi); fences[i].node = mi;
  }

  void tick(double dt, double x, double z, double fx, double fz) {
    const double t0 = msNow(), R = gq::cfg().zooRange; zoo->time += dt; adopt(); for (auto& k : kinds) k.second.f.used = 0; int drawn = 0; long tris = 0;
    for (size_t i = 0; i < zoo->pens.size(); i++) {   // zoo.ts:828
      gz::Pen& pen = zoo->pens[i]; const double d = std::hypot(pen.centre.x - x, pen.centre.z - z), load = std::min(gz::LOAD, R + 200); if (fences[i].node) fences[i].node->set_visible(d < R);
      if (!pen.ready) { if (d >= load) continue; Kind& k = kinds[pen.herd->species]; if (!k.asked) want(pen.herd->species); if (!k.ok) continue; zoo->load(pen); fence(i); if (envSet("GP_ZOODEBUG")) for (const auto& b : pen.beasts) std::fprintf(stderr, "ZOO %s x=%.1f y=%.1f z=%.1f heading=%.2f sink=%.2f\n", pen.herd->name.c_str(), b.at.x, b.y, b.at.z, b.heading, b.sink); continue; }
      if (d >= R) continue; Kind& k = kinds[pen.herd->species]; const gz::Species& sp = *pen.sp;
      for (auto& b : pen.beasts) { zoo->step(pen, b, std::min(dt, 0.1)); if ((b.at.x - x) * fx + (b.at.z - z) * fz < -BEHIND) continue;
        auto row = [&](int c) { if (k.at[c] < 0) c = gz::IDLE; const int n = std::max(1, k.frames[c]); return (float)(k.at[c] + (k.secs[c] > 0 ? std::min(n - 1, (int)(b.t[c] / k.secs[c] * n)) : 0)); };
        float* o = k.f.add(); yawAt(o, b.at.x, b.y, b.at.z, b.heading + sp.yaw); const float s = (float)(sp.size * b.size); for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) o[r * 4 + c] *= s; o[12] = row(b.clip); o[13] = b.from >= 0 ? row(b.from) : o[12]; o[14] = b.from >= 0 ? (float)b.fade : 1.f; o[15] = 1.f; drawn++; tris += k.f.tris; }
    }
    if (auto* sp = shotSpots()) { auto& v = (*sp)["zoo"]; v.clear(); for (const auto& p : zoo->pens) for (const auto& b : p.beasts) v.push_back({b.at.x, b.y, b.at.z, b.heading}); }
    for (auto& k : kinds) if (k.second.ok) k.second.f.flush(); maxDrawn = std::max(maxDrawn, drawn); const double ms = msNow() - t0; msMax = std::max(msMax, ms); msSum += ms; msN++;
    if (zoo->time - logAt >= LOG_EVERY && gq::rideLog()) { logAt = zoo->time; std::fprintf(stderr, "RIDE-ZOO kinds=%d failed=%d drawn=%d max=%d tris=%ld ms_max=%.3f ms_avg=%.3f\n", built, failed, drawn, maxDrawn, tris, msMax, msSum / (double)msN); msMax = msSum = 0; msN = 0; }
  }
};
Menagerie* g_zoo = nullptr;   // replaced when the ride's root changes, never destroyed (as people_port.cpp's)
}  // namespace

void zooInit(Node3D* root, const std::string& repo, const geo::Projection& proj, const geo::places::ZooHerds& herds, const std::vector<geo::WaterBody>& water, geo::Terrain& terrain, double riverDrop, const geo::surfaces::Holes& holes) {
  if (!root) return; const double t0 = msNow(); if (g_zoo) g_zoo->join(); Menagerie* m = g_zoo = new Menagerie(); m->rootId = root->get_instance_id(); m->repo = repo; m->node = memnew(Node3D); m->node->set_name("zoo"); root->add_child(m->node); if (envSet("GP_NOZOO") || envSet("GP_NOEXTRAS")) return;
  m->zoo = std::make_unique<gz::Zoo>(proj, herds); m->fences.resize(m->zoo->pens.size()); geo::Terrain* t = &terrain; const auto lv = geo::waterLevels(water, [t](double x, double z) { return t->heightAt(x, z); }, riverDrop); std::vector<geo::WetBody> bodies;
  for (size_t i = 0; i < water.size(); i++) {   // game.ts:1153 zooWet, with the level the water is drawn at (city.ts:2687 waterLevelAt); only the bodies a paddock touches
    geo::WetBody b; b.x0 = b.z0 = INFINITY; b.x1 = b.z1 = -INFINITY; auto pts = [](const geo::Flat& f) { std::vector<geo::XZ> o; for (size_t k = 0; k + 1 < f.size(); k += 2) o.push_back({f[k], f[k + 1]}); return o; }; b.ring = pts(water[i].ring); for (const auto& q : b.ring) { b.x0 = std::min(b.x0, q.x); b.x1 = std::max(b.x1, q.x); b.z0 = std::min(b.z0, q.z); b.z1 = std::max(b.z1, q.z); }
    bool near = false; for (const auto& p : m->zoo->pens) near = near || (p.x0 <= b.x1 && p.x1 >= b.x0 && p.z0 <= b.z1 && p.z1 >= b.z0); if (!near) continue; for (const auto& h : water[i].holes) b.holes.push_back(pts(h)); b.level = (water[i].level ? *water[i].level : lv[i]) + 0.03; bodies.push_back(std::move(b));
  }
  auto look = geo::waterLookup(std::move(bodies)); m->zoo->wet = [look](double x, double z) { return look(x, z).has_value(); }; m->zoo->surface = [look](double x, double z, double& s) { const auto v = look(x, z); if (v) s = *v; return v.has_value(); }; m->zoo->hole = [h = std::make_shared<geo::surfaces::Holes>(holes)](double x, double z) { return h->open(x, z); }; m->zoo->rawHeightAt = [t](double x, double z) { return t->rawHeightAt(x, z); };
  if (gq::rideLog()) std::fprintf(stderr, "RIDE-ZOO ready in %.1f ms\n", msNow() - t0);
}
bool zooHas(Node3D* root) { return g_zoo && g_zoo->rootId == (uint64_t)root->get_instance_id(); }
void zooTick(Node3D* root, double dt, double x, double z, double fx, double fz) { if (!root || !g_zoo || g_zoo->rootId != (uint64_t)root->get_instance_id()) return; const bool on = gq::cfg().zoo && g_zoo->zoo; g_zoo->node->set_visible(on); if (on) g_zoo->tick(dt, x, z, fx, fz); }
}  // namespace gp
