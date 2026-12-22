// entertainers_port.cpp — see entertainers_port.h. Counterpart: render/street-entertainers.ts (the layer's build, update's draw; the bake is crowd_bake.cpp bakeEntertainerBody).
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "entertainers_port.h"
#include "../../geo/street_entertainers.hpp"
#include "crowd_bake.h"
#include "crowd_port.h"
#include "datafs_godot.h"
#include "look_port.h"
#include "quality.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <thread>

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
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace se = geo::street_entertainers;

namespace gp {
using namespace godot;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
}  // namespace

// ================================================================================================ worker side: the layer's build

// :861 the clear-ground rays' meshes: the tile's own drawn parts (CPU packed arrays, city frame), the nearest hit of a downward ray at (x, z) being the topmost triangle over it.
// Two-sided, a small barycentric slack (RAY_EPS :226), a triangle edge-on to the ray a miss. Not in the TS's scene: the neighbours' meshes, thin-instanced meshes (the TS skips those too;
// here the furniture is still merged at this point), the other layers' main-thread additions.
constexpr int ACT_BITS = 8;   // EntSpot::act = act | stand mask << ACT_BITS (:131 Spot.drop; at most 7 onlookers)
struct TileRays {
  struct Piece { const PackedMesh* d; double x0, z0, x1, z1, y0, y1; std::vector<int32_t> tris; };
  std::vector<Piece> pieces;
  TileRays(const std::vector<Part>& parts, double, double, double, double) {
    for (const Part& p : parts) {
      if (p.special == 2 || p.mm.is_valid() || !p.rotor.empty() || p.name.compare(0, 7, "pathmap") == 0 || p.d.I.size() < 3) continue;
      Piece c; c.d = &p.d;
      c.x0 = c.z0 = c.y0 = 1e30; c.x1 = c.z1 = c.y1 = -1e30;
      const Vector3* v = p.d.P.ptr();
      for (int64_t i = 0, n = p.d.P.size(); i < n; i++) { c.x0 = std::min(c.x0, (double)v[i].x); c.x1 = std::max(c.x1, (double)v[i].x); c.z0 = std::min(c.z0, (double)v[i].z); c.z1 = std::max(c.z1, (double)v[i].z); c.y0 = std::min(c.y0, (double)v[i].y); c.y1 = std::max(c.y1, (double)v[i].y); }
      pieces.push_back(std::move(c));
    }
  }
  // the triangles of each piece whose box meets the act's disc (once per act, not per ray)
  void prepare(double x, double z, double reach) {
    const double pad = 0.01;
    for (Piece& c : pieces) {
      c.tris.clear();
      if (c.x1 < x - reach - pad || c.x0 > x + reach + pad || c.z1 < z - reach - pad || c.z0 > z + reach + pad) continue;
      const Vector3* v = c.d->P.ptr(); const int32_t* ix = c.d->I.ptr();
      for (int64_t t = 0, n = c.d->I.size() - 2; t < n; t += 3) {
        const Vector3 &a = v[ix[t]], &b = v[ix[t + 1]], &d = v[ix[t + 2]];
        if (std::max({a.x, b.x, d.x}) < x - reach - pad || std::min({a.x, b.x, d.x}) > x + reach + pad || std::max({a.z, b.z, d.z}) < z - reach - pad || std::min({a.z, b.z, d.z}) > z + reach + pad) continue;
        c.tris.push_back((int32_t)t);
      }
    }
  }
  double top(double x, double z, double lo, double hi) const {
    constexpr double EPS = 0.001;
    double best = -INFINITY;
    for (const Piece& c : pieces) {
      if (c.tris.empty() || x < c.x0 - 1e-4 || x > c.x1 + 1e-4 || z < c.z0 - 1e-4 || z > c.z1 + 1e-4 || c.y1 <= lo || c.y0 > hi) continue;
      const Vector3* v = c.d->P.ptr(); const int32_t* ix = c.d->I.ptr();
      for (int32_t t : c.tris) {
        const Vector3 &a = v[ix[t]], &b = v[ix[t + 1]], &d = v[ix[t + 2]];
        const double det = (double)(b.x - a.x) * (d.z - a.z) - (double)(d.x - a.x) * (b.z - a.z);   // edge-on to the vertical ray: a miss
        if (std::fabs(det) < 1e-9) continue;
        const double u = ((x - a.x) * (d.z - a.z) - (d.x - a.x) * (z - a.z)) / det, w = ((b.x - a.x) * (z - a.z) - (x - a.x) * (b.z - a.z)) / det;
        if (u < -EPS || w < -EPS || u + w > 1 + EPS) continue;
        const double y = a.y + u * (b.y - a.y) + w * (d.y - a.y);
        if (y <= hi && y >= lo && y > best) best = y;
      }
    }
    return best > -INFINITY ? best : NAN;
  }
};
struct EntertainersBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; bool on = true, debug = false;
  std::string region; std::vector<se::Hot> hot;
  std::atomic<long> nTiles{0}, nSpots{0}, nHot{0};
};
EntertainersBuilder::EntertainersBuilder() {}
EntertainersBuilder::~EntertainersBuilder() {}
long EntertainersBuilder::placed() const { return I ? I->nSpots.load() : 0; }

void EntertainersBuilder::init(const geo::CityData& cd, geo::City& city) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.debug = envOn("GP_DEBUG");
  m.on = gq::cfg().entertainers && !envOn("GP_NOENTERTAINERS") && !envOn("GP_NOEXTRAS");
  m.region = cd.regionId.empty() ? "paris" : cd.regionId;
  if (cd.proj) m.hot = se::hotsFor(m.region, *cd.proj);   // :376 this.hot: only when the package has an origin
}

void EntertainersBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->on) return;
  Impl& m = *I;
  const geo::TileData* own = m.cd->tileAt(key);
  if (!own) return;
  // tiles.ts:356 nearOf over the loaded tiles (a missing neighbour is just absent), and the 3x3 block's areas (aroundOf)
  geo::Near near; near.key = key; near.tile = own;
  se::Around around;
  std::set<double> seen;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const geo::TileData* t = m.cd->tileAt(geo::tileKeyStr(tx + dx, tz + dz));
    if (!t) continue;
    for (const geo::PackedEdge& e : t->edges) if (!seen.count(e.id)) { seen.insert(e.id); near.edges.push_back(&e); }
    for (const geo::PackedBuilding& b : t->buildings) near.buildings.push_back(&b);
    for (const geo::TileArea& a : t->areas) around.areas.push_back(&a);
  }
  around.edges = near.edges; around.buildings = near.buildings;
  const double T = m.cd->TILE;
  const se::Rect rect{tx * T, tz * T, (tx + 1) * T, (tz + 1) * T};
  geo::Terrain& terrain = *m.city->terrain;
  const se::HeightFn hAt = [&terrain](double x, double z) { return terrain.heightAt(x, z); };
  std::vector<se::Spot> spots = se::layerBuild(near, around, rect, m.hot, m.region, hAt);
  // :861 clear: the act's nine vertical rays, against this tile's own drawn parts (the scene's meshes in the TS); a blocked act is dropped, a clear one stands on its floor
  if (!envOn("GP_NOENTCLEAR") && !spots.empty()) {
    TileRays rays(out.parts, rect.x0 - 8, rect.z0 - 8, rect.x1 + 8, rect.z1 + 8);
    std::vector<se::Spot> kept;
    for (se::Spot& s : spots) {
      const se::ClearResult r = se::clear(s, hAt, [&](double x, double z, double reach) { rays.prepare(x, z, reach); }, [&](double x, double z, double lo, double hi) { return rays.top(x, z, lo, hi); });
      if (envOn("GP_ENTSPOTS")) std::fprintf(stderr, "ENTCLEAR act=%d x=%.1f z=%.1f ok=%d floor=%.2f drop=%x y0=%.2f tops=%.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f\n", (int)s.act, s.x, s.z, (int)r.ok, r.floor, (unsigned)s.drop, s.y0, r.tops[0], r.tops[1], r.tops[2], r.tops[3], r.tops[4], r.tops[5], r.tops[6], r.tops[7], r.tops[8]);
      if (r.ok) kept.push_back(s);
    }
    spots.swap(kept);
  }
  for (const se::Spot& s : spots) { EntSpot e; e.x = s.x; e.y = s.y; e.z = s.z; e.yaw = s.yaw; e.act = (int)s.act | (int)(s.drop << ACT_BITS); e.hot = s.hasAt;   /* the onlookers' stand mask rides in act's upper bits (EntSpot has no field for it) */ out.entSpots.push_back(e); }
  if (envOn("GP_ENTSPOTS")) for (const se::Spot& s : spots) std::fprintf(stderr, "ENTSPOT act=%d x=%.1f y=%.1f z=%.1f yaw=%.2f hot=%d\n", (int)s.act, s.x, s.y, s.z, s.yaw, (int)s.hasAt);   // opt-in: aim GP_START_XZ / GP_SHOT_LOOK
  if (spots.empty()) return;
  m.nTiles++; m.nSpots += (long)spots.size();
  for (const se::Spot& s : spots) if (s.hasAt) m.nHot++;
  if (m.debug || envOn("GP_ENTDEBUG")) std::fprintf(stderr, "[entertainers] %s: %zu acts (total %ld, %ld at hotspots, %ld tiles)\n", key.c_str(), spots.size(), m.nSpots.load(), m.nHot.load(), m.nTiles.load());
}

// ================================================================================================ main side: the bodies and the draw
namespace {
constexpr int STRIDE_BODY = 20, STRIDE_PROP = 16;   // floats per instance: transform 12, colour 4 (, custom 4)
constexpr double BAKE_LOG_S = 5;                    // RIDE-ENTERTAINERS every this many seconds
constexpr int NBAKE = 7;                            // crowd, statue, mime, painter, juggler, unicycle, slackline (:299)
constexpr int KIND_OF_ORDER[NBAKE] = {se::K_CROWD, se::K_STATUE, se::K_MIME, se::K_PAINTER, se::K_JUGGLER, se::K_UNICYCLE, se::K_SLACKLINE};
constexpr int PROP_CAP[se::NPROPS] = {64, 64, 64, 128, 192, 32, 32, 96, 64};   // :388..: plinth easel gallery hat ball slack wheel beret torch
constexpr int FRAME_CAP = 32;
constexpr double MERGE_HAIR_ALPHA = 0.4;
const char* KIND_NAME[se::NKINDS] = {"mime", "juggler", "painter", "statue", "slackline", "unicycle", "crowd"};

float packRgbF(const se::Rgb& c) {   // crowd-baked.ts:655 packRgb
  auto q = [](double x) { return std::round(std::min(1.0, std::max(0.0, x)) * 255.0); };
  return (float)(q(c[0]) + 256 * q(c[1]) + 65536 * q(c[2]));
}

struct Fleet {
  struct Var {
    bool ok = false;
    Ref<ArrayMesh> mesh; Ref<ShaderMaterial> mat; Ref<MultiMesh> mm; MultiMeshInstance3D* node = nullptr;
    PackedFloat32Array buf; int cap = 0, used = 0;
    double fps = 0; int frames = 0;
  };
  struct Pool { Ref<ArrayMesh> mesh; Ref<MultiMesh> mm; MultiMeshInstance3D* node = nullptr; PackedFloat32Array buf; int cap = 0, used = 0; };
  Node3D* root = nullptr; Node3D* node = nullptr; uint64_t rootId = 0;   // (the id, not the address: a new ride's root may reuse a freed one's)
  std::map<long, std::vector<se::Spot>> tiles;
  Var vars[se::NKINDS];
  se::Measure meas[se::NKINDS];
  Pool props[se::NPROPS]; Pool uniframe; bool frameOk = false;
  Ref<StandardMaterial3D> propMat;
  Ref<Shader> shader; Ref<Texture2D> white;
  std::map<std::string, Ref<Texture2D>> hairTex;
  // the bakes run on one worker (no Godot types), one body adopted a frame
  std::mutex mu; std::deque<cityport::CrowdBody> done; std::thread worker; std::atomic<bool> stop{false}; bool started = false;
  int adopted = 0, failed = 0;
  double time = 0, eyeX = 0, eyeZ = 0, atX = 0, atZ = 0; bool haveAt = false, dirty = true;
  std::vector<se::Spot> near;
  // stats
  int nearHot = 0, bodiesDrawn = 0, propsDrawn = 0, maxNear = 0, maxHotNear = 0, maxBodies = 0, maxProps = 0;
  double logAt = 0, updMax = 0, updSum = 0; long updN = 0;
  std::vector<se::Event> events;
  std::vector<EntSpot> dummy;

  ~Fleet() { stop = true; if (worker.joinable()) worker.join(); }

  void startWorker() {
    started = true;
    worker = std::thread([this]() {
      for (int i = 0; i < NBAKE; i++) {
        if (stop.load()) return;
        cityport::CrowdBody b = cityport::bakeEntertainerBody(i);
        std::lock_guard<std::mutex> g(mu); done.push_back(std::move(b));
      }
    });
  }

  Ref<Texture2D> bakeTexture(const cityport::CrowdBody& b) {   // BakedVertexAnimationManager.texture: RGBA32F, (BONES x 4) x (frames + 1)
    const int h = b.entFrames + 1, w = (int)(b.bake.size() / (size_t)h / 4);
    PackedByteArray bytes; bytes.resize((int64_t)b.bake.size() * 4);
    std::memcpy(bytes.ptrw(), b.bake.data(), b.bake.size() * 4);
    Ref<Image> img = Image::create_from_data(w, h, false, Image::FORMAT_RGBAF, bytes);
    return ImageTexture::create_from_image(img);
  }
  Ref<Texture2D> hairTexture(const std::string& path) {
    if (path.empty()) return Ref<Texture2D>();
    auto it = hairTex.find(path);
    if (it != hairTex.end()) return it->second;
    Ref<Texture2D> t;
    Ref<Image> img = dfImage(path);
    if (img.is_valid() && !img->is_empty()) { img->convert(Image::FORMAT_RGBA8); img->generate_mipmaps(); t = ImageTexture::create_from_image(img); }
    hairTex[path] = t;
    return t;
  }

  static Ref<ArrayMesh> meshOf(const geo::MeshBuilder& b) {
    const int64_t n = (int64_t)b.vertexCount();
    PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I;
    P.resize(n); N.resize(n); C.resize(n); I.resize((int64_t)b.indices.size());
    for (int64_t i = 0; i < n; i++) {
      P.set(i, Vector3((float)b.positions[i * 3], (float)b.positions[i * 3 + 1], (float)b.positions[i * 3 + 2]));
      N.set(i, b.normals.size() == b.positions.size() ? Vector3((float)b.normals[i * 3], (float)b.normals[i * 3 + 1], (float)b.normals[i * 3 + 2]) : Vector3());
      C.set(i, Color((float)b.colors[i * 4], (float)b.colors[i * 4 + 1], (float)b.colors[i * 4 + 2], (float)b.colors[i * 4 + 3]));
    }
    int32_t* ix = I.ptrw();
    for (size_t t = 0; t < b.indices.size(); t++) ix[t] = (int32_t)b.indices[t];
    Array arr; arr.resize(Mesh::ARRAY_MAX);
    arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_INDEX] = I;
    Ref<ArrayMesh> am; am.instantiate();
    am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr);
    return am;
  }
  void makePool(Pool& p, const geo::MeshBuilder& b, int cap, const char* name) {   // :383 Pool: a static mesh thin-instanced with per-instance colours
    p.mesh = meshOf(b); p.mesh->surface_set_material(0, propMat);
    p.cap = cap; p.used = 0; p.buf.resize((int64_t)cap * STRIDE_PROP);
    p.mm.instantiate();
    p.mm->set_transform_format(MultiMesh::TRANSFORM_3D); p.mm->set_use_colors(true);
    p.mm->set_mesh(p.mesh); p.mm->set_instance_count(cap); p.mm->set_visible_instance_count(0);
    p.mm->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 2000, 40000)));
    p.node = memnew(MultiMeshInstance3D); p.node->set_name(name); p.node->set_multimesh(p.mm);
    p.node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
    node->add_child(p.node);
  }

  void build(Node3D* r) {
    root = r; rootId = r->get_instance_id();
    node = memnew(Node3D); node->set_name("entertainers"); root->add_child(node);
    shader.instantiate(); shader->set_code(cityport::crowdShaderCode());
    Ref<Image> wi = Image::create(1, 1, false, Image::FORMAT_RGBA8); wi->fill(Color(1, 1, 1, 1));
    white = ImageTexture::create_from_image(wi);
    propMat.instantiate();
    propMat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
    propMat->set_flag(BaseMaterial3D::FLAG_SRGB_VERTEX_COLOR, true);   // the builders' colours are display values
    propMat->set_cull_mode(BaseMaterial3D::CULL_DISABLED);             // TS-frame data under the root's handedness flip
    propMat->set_roughness(0.85f); propMat->set_metallic(0.f);
    const se::Props pm = se::propMeshes();
    for (int p = 0; p < se::NPROPS; p++) makePool(props[p], pm.m[p], PROP_CAP[p], se::propName(p));
  }

  bool adoptBody(const cityport::CrowdBody& b) {
    const int kind = b.entKind;
    Var& v = vars[kind];
    const int64_t n = (int64_t)b.positions.size() / 3;
    PackedVector3Array P, N; PackedVector2Array U; PackedFloat32Array C0, C1, C2; PackedInt32Array I;
    P.resize(n); N.resize(n); U.resize(n); C0.resize(n * 4); C1.resize(n * 4); C2.resize(n * 4); I.resize((int64_t)b.indices.size());
    for (int64_t i = 0; i < n; i++) {
      P.set(i, Vector3(b.positions[i * 3], b.positions[i * 3 + 1], b.positions[i * 3 + 2]));
      N.set(i, Vector3(b.normals[i * 3], b.normals[i * 3 + 1], b.normals[i * 3 + 2]));
      U.set(i, Vector2(b.uvs[i * 2], b.uvs[i * 2 + 1]));
    }
    std::memcpy(C0.ptrw(), b.colours.data(), (size_t)n * 16);
    std::memcpy(C1.ptrw(), b.boneIndices.data(), (size_t)n * 16);
    std::memcpy(C2.ptrw(), b.boneWeights.data(), (size_t)n * 16);
    int32_t* ix = I.ptrw();
    for (size_t t = 0; t < b.indices.size(); t++) ix[t] = (int32_t)b.indices[t];
    Array arr; arr.resize(Mesh::ARRAY_MAX);
    arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_TEX_UV] = U;
    arr[Mesh::ARRAY_CUSTOM0] = C0; arr[Mesh::ARRAY_CUSTOM1] = C1; arr[Mesh::ARRAY_CUSTOM2] = C2; arr[Mesh::ARRAY_INDEX] = I;
    const uint64_t f = Mesh::ARRAY_CUSTOM_RGBA_FLOAT;
    const uint64_t flags = (f << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT) | (f << Mesh::ARRAY_FORMAT_CUSTOM1_SHIFT) | (f << Mesh::ARRAY_FORMAT_CUSTOM2_SHIFT);
    v.mesh.instantiate();
    v.mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), flags);
    v.mat.instantiate();
    v.mat->set_shader(shader);
    v.mat->set_shader_parameter("bake", bakeTexture(b));
    Ref<Texture2D> ht = hairTexture(b.hairTexture);
    v.mat->set_shader_parameter("hair_tex", ht.is_valid() ? ht : white);
    v.mat->set_shader_parameter("haircut", ht.is_valid() ? 1.0f : 0.0f);
    v.mat->set_shader_parameter("night", (float)lk::state().NIGHT);
    v.mat->set_shader_parameter("hair_alpha", (float)MERGE_HAIR_ALPHA);
    v.mat->set_shader_parameter("total_frames", (float)(b.entFrames + 1));   // settings.y - settings.x + 1
    v.mesh->surface_set_material(0, v.mat);
    v.fps = b.fps; v.frames = b.entFrames;
    v.cap = kind == se::K_CROWD ? se::CAP * 3 : se::CAP; v.used = 0;   // :364 cap
    v.buf.resize((int64_t)v.cap * STRIDE_BODY);
    v.mm.instantiate();
    v.mm->set_transform_format(MultiMesh::TRANSFORM_3D); v.mm->set_use_colors(true); v.mm->set_use_custom_data(true);
    v.mm->set_mesh(v.mesh); v.mm->set_instance_count(v.cap); v.mm->set_visible_instance_count(0);
    v.mm->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 2000, 40000)));
    v.node = memnew(MultiMeshInstance3D); v.node->set_name(String("ent.") + KIND_NAME[kind]); v.node->set_multimesh(v.mm);
    v.node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
    node->add_child(v.node);
    v.ok = true;
    se::Measure& M = meas[kind];
    M.lift = b.entLift; M.fps = b.fps; M.frames = b.entFrames;
    for (int k = 0; k < 3; k++) { M.head[k] = b.entHead[k]; M.handR[k] = b.entHandR[k]; M.handL[k] = b.entHandL[k]; M.hub[k] = b.entHub[k]; M.hips[k] = b.entHips[k]; }
    if (kind == se::K_UNICYCLE && !frameOk) {   // :306 the fork, built around the measured hub and hips
      makePool(uniframe, se::frameMesh(M.hips[1] - 0.1 - M.hub[1], M.hips[2] - M.hub[2]), FRAME_CAP, "ent.uniframe");
      frameOk = true;
    }
    if (std::getenv("GP_ENTDEBUG")) std::fprintf(stderr, "[entertainers] body %s: %lld verts lift %.3f fps %.2f frames %d\n", KIND_NAME[kind], (long long)n, b.entLift, b.fps, b.entFrames);
    return true;
  }

  // transpose a Babylon row-vector matrix into the MultiMesh rows (basis columns = the images of the axes): TS frame under the flipped root, as the crowd
  static void putXform(float* d, const se::Mat& m) {
    d[0] = m[0]; d[1] = m[4]; d[2] = m[8]; d[3] = m[12];
    d[4] = m[1]; d[5] = m[5]; d[6] = m[9]; d[7] = m[13];
    d[8] = m[2]; d[9] = m[6]; d[10] = m[10]; d[11] = m[14];
  }

  void flush() {
    for (int k = 0; k < se::NKINDS; k++) {
      Var& v = vars[k];
      if (!v.ok) continue;
      v.node->set_visible(v.used > 0);
      v.mm->set_visible_instance_count(v.used);
      if (v.used) v.mm->set_buffer(v.buf);
    }
    for (int p = 0; p < se::NPROPS; p++) {
      Pool& q = props[p];
      q.node->set_visible(q.used > 0); q.mm->set_visible_instance_count(q.used);
      if (q.used) q.mm->set_buffer(q.buf);
    }
    if (frameOk) { uniframe.node->set_visible(uniframe.used > 0); uniframe.mm->set_visible_instance_count(uniframe.used); if (uniframe.used) uniframe.mm->set_buffer(uniframe.buf); }
  }

  void tick(double dt, double ex, double ez, const std::function<double(double, double)>& heightAt) {
    const double t0 = nowMs();
    time += dt; eyeX = ex; eyeZ = ez;
    if (!started) startWorker();
    cityport::CrowdBody b; bool have = false;
    { std::lock_guard<std::mutex> g(mu); if (!done.empty()) { b = std::move(done.front()); done.pop_front(); have = true; } }
    if (have) { if (b.ok && b.entKind >= 0 && adoptBody(b)) { adopted++; dirty = true; } else failed++; }
    for (int k = 0; k < se::NKINDS; k++) if (vars[k].ok) vars[k].mat->set_shader_parameter("crowd_time", (float)time);
    if (adopted == 0) return;
    const double range = gq::cfg().entertainerRange;
    if (!haveAt || std::hypot(ex - atX, ez - atZ) > se::REPICK) { atX = ex; atZ = ez; haveAt = true; dirty = true; }
    if (dirty) {   // :925 the acts in range, re-picked when the eye has moved REPICK m (no clear-ground rays: see the header)
      dirty = false; near.clear(); nearHot = 0;
      for (const auto& kv : tiles) for (const se::Spot& s : kv.second) {
        if (std::hypot(s.x - atX, s.z - atZ) >= range) continue;
        if (!vars[s.act].ok) continue;   // :1007 no body of that act built yet
        near.push_back(s);
        if (s.hasAt) nearHot++;
      }
    }
    for (int k = 0; k < se::NKINDS; k++) vars[k].used = 0;
    for (auto& p : props) p.used = 0;
    uniframe.used = 0;
    events.clear();
    if (!near.empty()) se::layout(near, time, meas, heightAt, se::standsFromDrop, events);
    for (const se::Event& e : events) {
      if (e.what.compare(0, 5, "body:") == 0) {
        int kind = -1;
        for (int k = 0; k < se::NKINDS; k++) if (e.what.compare(5, std::string::npos, KIND_NAME[k]) == 0) kind = k;
        if (kind < 0 || !vars[kind].ok) continue;
        Var& v = vars[kind];
        if (v.used >= v.cap) continue;   // :1196 body(): the buffer's full
        float* d = v.buf.ptrw() + (int64_t)v.used * STRIDE_BODY;
        putXform(d, e.m);
        d[12] = (float)(e.offset * v.frames); d[13] = (float)(v.fps * e.speed); d[14] = -1.f; d[15] = 1.f;   // settings (0, frames, offset * frames, fps * speed)
        d[16] = packRgbF(e.look.skin); d[17] = packRgbF(e.look.top); d[18] = packRgbF(e.look.bottom); d[19] = packRgbF(e.look.hair);
        v.used++;
      } else {
        Pool* p = nullptr;
        if (e.what == "uniframe") { if (frameOk) p = &uniframe; }
        else for (int k = 0; k < se::NPROPS; k++) if (e.what == se::propName(k)) p = &props[k];
        if (!p || p->used >= p->cap) continue;
        float* d = p->buf.ptrw() + (int64_t)p->used * STRIDE_PROP;
        putXform(d, e.m);
        d[12] = (float)e.colour[0]; d[13] = (float)e.colour[1]; d[14] = (float)e.colour[2]; d[15] = 1.f;
        p->used++;
      }
    }
    flush();
    bodiesDrawn = 0; propsDrawn = 0;
    for (const Var& v : vars) bodiesDrawn += v.used;
    for (const Pool& p : props) propsDrawn += p.used;
    propsDrawn += uniframe.used;
    maxNear = std::max(maxNear, (int)near.size()); maxHotNear = std::max(maxHotNear, nearHot);
    maxBodies = std::max(maxBodies, bodiesDrawn); maxProps = std::max(maxProps, propsDrawn);
    const double ms = nowMs() - t0; updMax = std::max(updMax, ms); updSum += ms; updN++;
    if (time - logAt >= BAKE_LOG_S && gq::rideLog()) { logAt = time; log(); }
  }

  void log() {
    int placed = 0, placedHot = 0;
    for (const auto& kv : tiles) for (const se::Spot& s : kv.second) { placed++; if (s.hasAt) placedHot++; }
    std::fprintf(stderr, "RIDE-ENTERTAINERS bodies=%d/%d placed=%d hot_placed=%d near=%zu hot_near=%d drawn_bodies=%d drawn_props=%d max_near=%d max_hot_near=%d max_bodies=%d max_props=%d update_ms_max=%.3f update_ms_avg=%.3f\n",
                 adopted, NBAKE, placed, placedHot, near.size(), nearHot, bodiesDrawn, propsDrawn, maxNear, maxHotNear, maxBodies, maxProps, updMax, updN ? updSum / (double)updN : 0.0);
  }
};

Fleet* g_fleet = nullptr;   // never destroyed (no static teardown at library unload): replaced when the ride's root changes (the old nodes went with the old root)
Fleet* fleetFor(Node3D* root, bool create) {
  if (g_fleet && root && g_fleet->rootId != (uint64_t)root->get_instance_id()) {
    g_fleet->stop = true; if (g_fleet->worker.joinable()) g_fleet->worker.join();
    g_fleet->log();
    g_fleet = nullptr;   // (leaked: its Refs live on, as the crowd's do)
  }
  if (!g_fleet && create && root) { g_fleet = new Fleet(); g_fleet->build(root); }
  return g_fleet;
}
}  // namespace

void entSetTile(Node3D* root, long key, const std::vector<EntSpot>& spots) {
  if (!root || gq::cfg().entertainers == false || envOn("GP_NOENTERTAINERS")) return;
  if (spots.empty()) { Fleet* o = fleetFor(root, false); if (o && o->tiles.erase(key)) o->dirty = true; return; }   // (a rebuilt tile with none clears its old ones)
  Fleet* f = fleetFor(root, true);
  std::vector<se::Spot>& out = f->tiles[key];
  out.clear();
  for (const EntSpot& e : spots) { se::Spot s; s.x = e.x; s.y = e.y; s.z = e.z; s.yaw = e.yaw; s.act = (se::Act)(e.act & ((1 << ACT_BITS) - 1)); s.drop = (uint32_t)e.act >> ACT_BITS; s.hasAt = e.hot; out.push_back(s); }
  f->dirty = true;
}
void entDropTile(Node3D* root, long key) {
  if (!g_fleet || !root || g_fleet->rootId != (uint64_t)root->get_instance_id()) return;
  if (g_fleet->tiles.erase(key)) g_fleet->dirty = true;
}
void entTick(Node3D* root, double dt, double ex, double ez, const std::function<double(double, double)>& heightAt) {
  if (!g_fleet || !root) return;
  Fleet* f = g_fleet && root && g_fleet->rootId == (uint64_t)root->get_instance_id() ? g_fleet : nullptr;
  if (!f) return;   // (created by the first tile with acts: a ride whose tiles hold none draws nothing)
  f->tick(dt, ex, ez, heightAt);
}
}  // namespace gp
