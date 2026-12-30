// DogsPort — see dogs_port.h. dog-walks.ts: DogWalks.update / step (geo/dogs.hpp) plus the draw: Dog.create meshes (body, eyes, mouth), the skeleton, the lead tube.
#include "helping.hpp"
#include "tune.hpp"
#include "dogs_port.h"
#include "dogs.hpp"
#include "dogkit/geometry.hpp"
#include "quality.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <map>
#include <mutex>
#include <deque>
#include <thread>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/geometry_instance3d.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace cityport {
using namespace godot;
namespace gd = geo::dogs;

namespace {
TUNE(int, LEASH_SIDES, 5);                 // dog-walks.ts CreateTube tessellation: 5
TUNE(double, LOG_EVERY_S, 5.0);
const char* const LEASH_COLOURS[7] = {"#c0262d", "#1b1b1b", "#1d4fa0", "#2f7d3a", "#d97a1a", "#6b3a1e", "#7a2a8a"};   // dog-walks.ts LEASH_COLOURS
TUNE(float, MESH_PAD, 0.7f);               // the skinned mesh's bounds, padded: the pose swings legs, tail and head beyond the bind box

// a Babylon row-vector matrix (p' = p * M, translation in m[12..14]) as a Godot transform (columns = the images of x, y, z)
Transform3D toTransform(const geo::avatarkit::bjs::Matrix& M) {
  const float* m = M.m;
  return Transform3D(Basis(Vector3(m[0], m[1], m[2]), Vector3(m[4], m[5], m[6]), Vector3(m[8], m[9], m[10])), Vector3(m[12], m[13], m[14]));
}
Color hexColor(const char* h) { return Color::html(h); }
}  // namespace

NearDog g_nearDog;
bool nearestDog(NearDog& o) { o = g_nearDog; return g_nearDog.ok; }

struct DogsPort::Impl {
  struct Draw {
    const gd::Walking* key = nullptr; gd::Breed* breed = nullptr;
    MeshInstance3D* body = nullptr; RID skel; int bones = 0;
    MeshInstance3D* leash = nullptr; Ref<ArrayMesh> leashMesh; int leashColour = -1;
    uint64_t bodyId = 0, leashId = 0;          // ObjectIDs, to tell whether the nodes still exist
    bool seen = false;
  };
  struct Meshed { size_t breed; std::shared_ptr<gd::DogGeometry> g; };
  Node3D* parent = nullptr;
  bool on = true;
  std::unique_ptr<gd::DogWalks> walks;
  std::vector<gd::WalkerIn> in;
  std::vector<Ref<ArrayMesh>> meshes;          // by breed index
  Ref<StandardMaterial3D> dogMat, leashMat[7];
  std::vector<Draw> draws;
  // the breeds' geometry, on one worker (dog-walks.ts: the dog-geometry worker, the commonest breed first)
  std::mutex mu; std::deque<Meshed> done; std::thread worker; std::atomic<bool> stop{false};
  int meshedN = 0, drawnNow = 0, liveNow = 0, maxLive = 0, maxDrawn = 0;
  double clock = 0, nextLog = 1.0;
  bool logged = false;

  int breedIndex(const gd::Breed* b) const {
    for (size_t i = 0; i < walks->breeds().size(); i++) if (walks->breeds()[i].get() == b) return (int)i;
    return -1;
  }

  void startWorker() {
    // (the specs are copied: the worker never touches `walks`, whose breeds the main thread edits)
    std::vector<std::pair<size_t, gd::DogSpec>> jobs;
    std::vector<double> w;
    for (size_t i = 0; i < walks->breeds().size(); i++) { jobs.push_back({i, walks->breeds()[i]->spec}); w.push_back(walks->breeds()[i]->weight); }
    std::vector<size_t> order(jobs.size());
    for (size_t i = 0; i < order.size(); i++) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return w[a] > w[b]; });   // dog-walks.ts: the commonest here first
    helping::start(); worker = std::thread([this, jobs, order]() { const helping::End end;
      for (size_t o : order) {
        if (stop.load()) return;
        auto g = std::make_shared<gd::DogGeometry>(gd::buildDogGeometry(jobs[o].second, gd::Quality::low));   // dog-walks.ts QUALITY 'low'
        std::lock_guard<std::mutex> lk(mu);
        done.push_back({jobs[o].first, std::move(g)});
      }
    });
  }

  // dogkit meshes -> one ArrayMesh of three skinned surfaces (body, eyes, mouth), one vertex-coloured material
  static void addSurface(ArrayMesh* am, const gd::MeshData& d, int headBone, const Ref<Material>& mat) {
    const size_t nv = d.positions.size() / 3;
    if (nv == 0 || d.indices.empty()) return;
    const size_t cs = d.colors.size() / nv;   // 3 or 4 floats a vertex
    PackedVector3Array P, N; PackedColorArray C; PackedInt32Array B, I; PackedFloat32Array W;
    P.resize((int64_t)nv); N.resize((int64_t)nv); C.resize((int64_t)nv); B.resize((int64_t)nv * 4); W.resize((int64_t)nv * 4); I.resize((int64_t)d.indices.size());
    const bool skinned = d.matricesIndices.size() >= nv * 4 && d.matricesWeights.size() >= nv * 4;
    for (size_t v = 0; v < nv; v++) {
      P.set((int64_t)v, Vector3(d.positions[v * 3], d.positions[v * 3 + 1], d.positions[v * 3 + 2]));
      N.set((int64_t)v, Vector3(d.normals[v * 3], d.normals[v * 3 + 1], d.normals[v * 3 + 2]));
      C.set((int64_t)v, cs >= 3 ? Color(d.colors[v * cs], d.colors[v * cs + 1], d.colors[v * cs + 2], cs >= 4 ? d.colors[v * cs + 3] : 1.f) : Color(0.5f, 0.5f, 0.5f, 1));
      float ws = 0;
      if (skinned) for (int k = 0; k < 4; k++) ws += d.matricesWeights[v * 4 + k];
      for (int k = 0; k < 4; k++) {
        if (skinned && ws > 1e-6f) { B.set((int64_t)(v * 4 + k), (int)d.matricesIndices[v * 4 + k]); W.set((int64_t)(v * 4 + k), d.matricesWeights[v * 4 + k] / ws); }
        else { B.set((int64_t)(v * 4 + k), k == 0 ? headBone : 0); W.set((int64_t)(v * 4 + k), k == 0 ? 1.f : 0.f); }
      }
    }
    for (size_t i = 0; i < d.indices.size(); i++) I.set((int64_t)i, (int32_t)d.indices[i]);   // the builder's winding, as the crowd's (TS frame under the root flip)
    Array arr; arr.resize(Mesh::ARRAY_MAX);
    arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_BONES] = B; arr[Mesh::ARRAY_WEIGHTS] = W; arr[Mesh::ARRAY_INDEX] = I;
    am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr);
    am->surface_set_material(am->get_surface_count() - 1, mat);
  }

  void adopt(Meshed& m) {
    const gd::DogGeometry& g = *m.g;
    int head = 0;
    for (size_t i = 0; i < g.bones.size(); i++) if (g.bones[i].name == "head") head = (int)i;
    Ref<ArrayMesh> am; am.instantiate();
    addSurface(am.ptr(), g.body, head, dogMat);
    addSurface(am.ptr(), g.eyes, head, dogMat);
    addSurface(am.ptr(), g.mouth, head, dogMat);
    am->set_custom_aabb(AABB(Vector3((float)g.measures.bmin[0] - MESH_PAD, (float)g.measures.bmin[1] - MESH_PAD, (float)g.measures.bmin[2] - MESH_PAD),
                             Vector3((float)(g.measures.bmax[0] - g.measures.bmin[0]) + 2 * MESH_PAD, (float)(g.measures.bmax[1] - g.measures.bmin[1]) + 2 * MESH_PAD, (float)(g.measures.bmax[2] - g.measures.bmin[2]) + 2 * MESH_PAD)));
    meshes[m.breed] = am;
    walks->setBreedMeshed(m.breed, g.bones);   // the skeleton the worker's geometry has (ears, tongue), then the breed is drawable
    meshedN++;
  }

  void freeDraw(Draw& d) {
    RenderingServer* rs = RenderingServer::get_singleton();
    // at teardown the parent may already have freed these nodes (2026-12-18 louvre-mini exit crash): check the ids first
    if (d.body && UtilityFunctions::is_instance_id_valid(d.bodyId)) { rs->instance_attach_skeleton(d.body->get_instance(), RID()); d.body->queue_free(); }
    d.body = nullptr;
    if (d.skel.is_valid()) { rs->free_rid(d.skel); d.skel = RID(); }
    if (d.leash && UtilityFunctions::is_instance_id_valid(d.leashId)) d.leash->queue_free();
    d.leash = nullptr;
  }

  void makeDraw(Draw& d, const gd::Walking& k) {
    RenderingServer* rs = RenderingServer::get_singleton();
    d.key = &k; d.breed = k.breed;
    const int bi = breedIndex(k.breed);
    d.body = memnew(MeshInstance3D);
    d.body->set_name("dog");
    d.body->set_mesh(meshes[(size_t)bi]);
    parent->add_child(d.body);
    d.bodyId = d.body->get_instance_id();
    d.bones = (int)k.skel->info.size();
    d.skel = rs->skeleton_create();
    rs->skeleton_allocate_data(d.skel, d.bones, false);
    rs->instance_attach_skeleton(d.body->get_instance(), d.skel);
    d.leashMesh.instantiate();
    d.leash = memnew(MeshInstance3D);
    d.leash->set_name("leash");
    d.leash->set_mesh(d.leashMesh);
    d.leash->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
    parent->add_child(d.leash);
    d.leashId = d.leash->get_instance_id();
    d.leashColour = k.seed % 7;
  }

  // dog-walks.ts:~280 CreateTube(path, LEASH_R, 5 sides): rings of 5 round the path, the lead's own colour
  void buildLeash(Draw& d, const gd::Walking& k) {
    const size_t n = k.path.size();
    d.leashMesh->clear_surfaces();
    if (n < 2) return;
    PackedVector3Array P, N; PackedInt32Array I;
    for (size_t i = 0; i < n; i++) {
      const auto& a = k.path[i == 0 ? 0 : i - 1]; const auto& b = k.path[i == n - 1 ? i : i + 1];
      Vector3 t((float)(b.x - a.x), (float)(b.y - a.y), (float)(b.z - a.z));
      if (t.length_squared() < 1e-12f) t = Vector3(0, 0, 1);
      t = t.normalized();
      Vector3 u = std::fabs(t.y) < 0.9f ? Vector3(0, 1, 0) : Vector3(1, 0, 0);
      const Vector3 s = t.cross(u).normalized(), up = s.cross(t).normalized();
      for (int j = 0; j < LEASH_SIDES; j++) {
        const float a2 = (float)(2 * M_PI * j / LEASH_SIDES);
        const Vector3 nrm = s * std::cos(a2) + up * std::sin(a2);
        P.push_back(Vector3((float)k.path[i].x, (float)k.path[i].y, (float)k.path[i].z) + nrm * (float)gd::dw::LEASH_R);
        N.push_back(nrm);
      }
    }
    for (size_t i = 0; i + 1 < n; i++) for (int j = 0; j < LEASH_SIDES; j++) {
      const int a = (int)(i * LEASH_SIDES) + j, b = (int)(i * LEASH_SIDES) + (j + 1) % LEASH_SIDES, c = a + LEASH_SIDES, e = b + LEASH_SIDES;
      I.push_back(a); I.push_back(c); I.push_back(b); I.push_back(b); I.push_back(c); I.push_back(e);
    }
    Array arr; arr.resize(Mesh::ARRAY_MAX);
    arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_INDEX] = I;
    d.leashMesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr);
    d.leashMesh->surface_set_material(0, leashMat[d.leashColour]);
  }

  void sync() {
    RenderingServer* rs = RenderingServer::get_singleton();
    for (Draw& d : draws) d.seen = false;
    int drawn = 0;
    for (const auto& kv : walks->live()) {
      const gd::Walking& k = *kv.second;
      Draw* d = nullptr;
      for (Draw& x : draws) if (x.key == &k) { d = &x; break; }
      if (d && d->breed != k.breed) { freeDraw(*d); d->key = nullptr; d = nullptr; }
      if (!d) {
        const int bi = breedIndex(k.breed);
        if (bi < 0 || meshes[(size_t)bi].is_null()) continue;
        draws.emplace_back(); d = &draws.back(); makeDraw(*d, k);
      }
      d->seen = true;
      // the bones: skinning matrix = inverse bind (a translation by -joint) * absolute (dog.ts: Babylon's skinning, the mesh's world = the root's)
      for (int i = 0; i < d->bones; i++) {
        const auto& p = k.skel->info[(size_t)i].position;
        geo::avatarkit::bjs::Matrix S;
        geo::avatarkit::bjs::Matrix::Translation(-p[0], -p[1], -p[2]).multiplyToRef(k.skel->abs[(size_t)i], S);
        rs->skeleton_bone_set_transform(d->skel, i, toTransform(S));
      }
      d->body->set_transform(toTransform(k.rootWorld));
      d->body->set_visible(k.grow > 0.01);
      buildLeash(*d, k);
      d->leash->set_visible(k.leashOn && k.hasLead);
      if (k.grow > 0.01) drawn++;
    }
    for (size_t i = 0; i < draws.size();) {
      if (!draws[i].seen) { freeDraw(draws[i]); draws.erase(draws.begin() + (long)i); } else i++;
    }
    drawnNow = drawn;
  }
};

DogsPort::DogsPort(Node3D* parent, const std::map<std::string, double>& breeds) : I(new Impl) {
  Impl& m = *I;
  m.parent = parent; 
  const char* e = std::getenv("GP_NODOGS");
  m.on = gq::cfg().dogs && !(e && *e && std::string(e) != "0");
  if (!m.on) return;
  m.walks.reset(new gd::DogWalks(breeds));
  m.walks->maxDogs = gq::cfg().dogMax;
  m.meshes.resize(m.walks->breeds().size());
  m.dogMat.instantiate(); m.dogMat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true); m.dogMat->set_roughness(0.9f); m.dogMat->set_specular(0.15f);
  for (int i = 0; i < 7; i++) { m.leashMat[i].instantiate(); m.leashMat[i]->set_albedo(hexColor(LEASH_COLOURS[i])); m.leashMat[i]->set_roughness(0.8f); m.leashMat[i]->set_cull_mode(BaseMaterial3D::CULL_DISABLED); }
  m.startWorker();
}

DogsPort::~DogsPort() {
  Impl& m = *I;
  m.stop = true;
  if (m.worker.joinable()) m.worker.join();
  for (auto& d : m.draws) m.freeDraw(d);
}

void DogsPort::add(const geo::sim::Walker& w, double groundY) {
  Impl& m = *I;
  if (!m.on || !w.dog) return;
  gd::WalkerIn x;
  x.id = w.id; x.atx = w.at.x; x.atz = w.at.z; x.heading = w.heading; x.height = w.height;
  x.y = groundY + 0.155 - gd::dw::FEET;   // the walker's feet (crowd_port.cpp WALKER_LIFT above the ground) are the dog's FEET above its ground
  x.park = w.park; x.level = w.level;
  x.hasDog = true; x.dogSeed = (int)w.dog->seed; x.dogSide = w.dog->side;
  x.hasDogAt = true; x.dogAtX = w.dogAt.x; x.dogAtZ = w.dogAt.z; x.dogLead = w.dogLead;
  m.in.push_back(x);
}

void DogsPort::update(double dt, double rx, double rz) {
  Impl& m = *I;
  if (!m.on) return;
  { Impl::Meshed d; bool have = false;   // one breed's meshes a frame
    { std::lock_guard<std::mutex> lk(m.mu); if (!m.done.empty()) { d = std::move(m.done.front()); m.done.pop_front(); have = true; } }
    if (have) m.adopt(d); }
  m.walks->update(dt, m.in, rx, rz, nullptr);
  m.in.clear();
  m.sync();
  if (std::getenv("GP_DOGCAM") || std::getenv("GP_DOGPOS")) {   // opt-in test aid: the nearest drawn dog (TS frame x,y,z), for GP_DOGCAM in ride_port and the DOGPOS line
    double best = 1e18; const gd::Walking* bk = nullptr;
    for (const auto& kv : m.walks->live()) { const gd::Walking& k = *kv.second; if (std::isnan(k.pos.x)) continue; const double d = std::hypot(k.pos.x - rx, k.pos.z - rz); if (d < best) { best = d; bk = &k; } }
    g_nearDog.ok = bk != nullptr;
    if (bk) { g_nearDog = {true, bk->pos.x, bk->pos.y, bk->pos.z, bk->heading}; static int say = 0; if (std::getenv("GP_DOGPOS") && say++ % 60 == 0) std::fprintf(stderr, "DOGPOS x=%.2f y=%.2f z=%.2f heading=%.2f dist=%.1f\n", bk->pos.x, bk->pos.y, bk->pos.z, bk->heading, best); }
  }
  m.liveNow = (int)m.walks->walkingCount();
  m.maxLive = std::max(m.maxLive, m.liveNow); m.maxDrawn = std::max(m.maxDrawn, m.drawnNow);
  m.clock += dt;
  if (m.clock >= m.nextLog && gq::rideLog()) {
    m.nextLog = m.clock + LOG_EVERY_S;
    if (m.liveNow > 0 || m.maxLive > 0 || m.meshedN < (int)m.meshes.size())
      UtilityFunctions::print(String("RIDE-DOGS live=") + String::num_int64(m.liveNow) + " drawn=" + String::num_int64(m.drawnNow) + " maxLive=" + String::num_int64(m.maxLive) + " maxDrawn=" + String::num_int64(m.maxDrawn) +
                              " breeds=" + String::num_int64(m.meshedN) + "/" + String::num_int64((int64_t)m.meshes.size()));
  }
}

// dog-walks.ts:103 where(): the rider's bump check (game.ts:4129); ride_port has no pedestrian bump yet, so nothing calls it
bool DogsPort::where(int id, double& x, double& z, double& heading, double hand[2]) const { return I->walks && I->walks->where(id, x, z, heading, hand); }
int DogsPort::live() const { return I->liveNow; }
int DogsPort::drawn() const { return I->drawnNow; }

}  // namespace cityport
