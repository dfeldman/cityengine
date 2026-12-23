// sky_life_port.cpp — see sky_life_port.h. Counterparts: render/aircraft.ts (geo/aircraft.hpp), render/birds.ts + assetkit/birdkit (geo/birds.hpp).
#include "sky_life_port.h"
#include "city_data.hpp"   // (first of the geo headers: see layers_port.cpp)
#include "quality.h"
#include "look_port.h"
#include "aircraft.hpp"
#include "birds_presets.hpp"
#include "critters_presets.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/geometry_instance3d.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>

using namespace godot;
namespace ac = geo::aircraft;
namespace br = geo::birds;
namespace cr = geo::critters;

namespace cityport {
namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// The craft: flat per-vertex colour (the livery where the vertex tag is BODY = 1, a lamp where it is EMIT = 0.5) with a cheap hemisphere + sun shade, unshaded and with
// its own (no) fog: the TS's cartoonAircraftNear / Far materials carry their own tiny fog densities (aircraft.ts NEAR_FOG / FAR_FOG), so the city's fog (and the mobile fogMul)
// never hides a helicopter. Display colours -> linear before ALBEDO (bjs_lin).
const char* CRAFT_SHADER = R"(shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled;
#define TRACED_DONE 1
uniform float night = 0.0;
varying vec3 tint; varying vec3 tW; varying vec3 tN;
const float TRAIL_SUN = 0.3, TRAIL_SKY = 0.5, TRAIL_WHITE = 0.75;
const float CRAFT_AIR = 0.12;   // of the city's haze: they fly above most of it (and the far ones are drawn nearer than they are)
void vertex() { tint = INSTANCE_CUSTOM.rgb; tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); }
void fragment() {
  float body = step(0.9, COLOR.a), lamp = step(0.4, COLOR.a) * (1.0 - body); vec3 c = tr_lin(mix(COLOR.rgb, tint, body)), e = tr_eye - tW, v = normalize(e), n = normalize(tN); if (dot(n, v) < 0.0) n = -n;
  float nl = max(dot(n, tr_sunDir), 0.0); vec3 col = c * (tr_open(n) * TR_FILL + tr_sun * nl);   // nothing up there shades it
  if (step(0.2, COLOR.a) * step(COLOR.a, 0.3) > 0.5) { ALBEDO = mix(tr_fogOf(-v), tr_sun * TRAIL_SUN + tr_open(vec3(0.0, 1.0, 0.0)) * TRAIL_SKY, TRAIL_WHITE); } else {   // ice: the light goes through it, so it has no dark side
  float F = 0.045 + 0.955 * pow(1.0 - max(dot(n, v), 0.02), 5.0); col = mix(col, tr_skyAt(reflect(-v, n), 3.0), F * 0.6) + tr_sun * pow(max(dot(n, normalize(v + tr_sunDir)), 0.0), 120.0) * 0.5;
  col = mix(col, c * tr_unexpose * 1.6, lamp * (0.3 + 0.7 * night)); ALBEDO = mix(tr_fogOf(-v), col, exp(-length(e) * tr_fogD * CRAFT_AIR)); }
})";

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
  Ref<ArrayMesh> mesh; mesh.instantiate();
  mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr);
  mesh->surface_set_material(0, mat);
  return mesh;
}


// The birds: per-vertex plumage colour times the bird's tint, a hemisphere + sun shade (two-sided: the wing sheets are single-skinned), the city's fog left on. Display colours -> linear.
const char* BIRD_SHADER = R"(shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled;
#define TRACED_DONE 1
varying vec3 tint; varying vec3 tW; varying vec3 tN;
const float PLUME_ROUGH = 0.7;
void vertex() { tint = INSTANCE_CUSTOM.rgb; tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz * vec3(1.0, 1.0, -1.0); }
void fragment() {
  vec3 v = normalize(tr_eye - tW), n = normalize(tN); if (dot(n, v) < 0.0) n = -n; vec3 c = tr_lin(COLOR.rgb * tint);
  ALBEDO = tr_air(tr_lit(tr_mat(c, PLUME_ROUGH), tW, n, n, v), tW);
})";

template <class G> Ref<ArrayMesh> toBirdMesh(const G& g, const Ref<ShaderMaterial>& mat) {   // br:: and cr:: PartGeometry alike
  PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I;
  const size_t nv = g.positions.size() / 3;
  P.resize((int64_t)nv); N.resize((int64_t)nv); C.resize((int64_t)nv);
  for (size_t i = 0; i < nv; i++) {
    P[(int64_t)i] = Vector3(g.positions[i * 3], g.positions[i * 3 + 1], g.positions[i * 3 + 2]);
    N[(int64_t)i] = Vector3(g.normals[i * 3], g.normals[i * 3 + 1], g.normals[i * 3 + 2]);
    C[(int64_t)i] = Color(g.colors[i * 4], g.colors[i * 4 + 1], g.colors[i * 4 + 2], g.colors[i * 4 + 3]);
  }
  I.resize((int64_t)g.indices.size());
  for (size_t i = 0; i < g.indices.size(); i++) I[(int64_t)i] = (int32_t)g.indices[i];
  Array arr; arr.resize(Mesh::ARRAY_MAX);
  arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_INDEX] = I;
  Ref<ArrayMesh> mesh; mesh.instantiate();
  mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr);
  mesh->surface_set_material(0, mat);
  return mesh;
}

bool inRing(const std::vector<double>& r, double x, double z) {
  bool o = false;
  for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2)
    if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
  return o;
}
}  // namespace

/** birds.ts's view of a tile (render/city.ts edgesIn, plantingsIn, buildingsIn, areasIn) */
struct SkyBirdData {
  struct Area { std::string kind; std::vector<double> ring; };
  std::vector<br::Edge> edges; std::vector<br::Tree> trees; std::vector<br::Building> buildings; std::vector<Area> areas;
};

SkyTile skyOf(const geo::TileData& t, bool wantBirds) {
  SkyTile s;
  wantBirds = wantBirds || (gq::cfg().critters && !envOn("GP_NOCRITTERS") && !envOn("GP_NOEXTRAS"));   // critters.ts reads the same tile data as birds.ts
  if (wantBirds) {
    auto d = std::make_shared<SkyBirdData>();
    for (const geo::PackedEdge& e : t.edges) {
      br::Edge o; o.id = e.id; o.points = e.points; o.width = e.width; o.walk = e.walk; o.foot = e.foot; o.park = e.park; o.onModel = e.onModel;
      if (e.heights) { o.hasHeights = true; o.heights = *e.heights; }
      d->edges.push_back(std::move(o));
    }
    for (size_t i = 0; i + 4 < t.plantings.size(); i += 5) d->trees.push_back({t.plantings[i], t.plantings[i + 1], t.plantings[i + 2]});
    for (const geo::PackedBuilding& b : t.buildings) {
      br::Building o; o.ring = b.ring; if (b.height) { o.hasHeight = true; o.height = *b.height; } if (b.minHeight) { o.hasMin = true; o.minHeight = *b.minHeight; }
      d->buildings.push_back(std::move(o));
    }
    for (const geo::TileArea& a : t.areas) d->areas.push_back({a.kind, a.ring});
    s.bird = std::move(d);
  }
  for (const geo::TileArea& a : t.areas) if (a.kind == "water" && a.level) s.waters.push_back({a.ring, *a.level});
  for (const geo::PackedBuilding& b : t.buildings) {   // game.ts:1117 roofAt's own list: a ring of at least 3 points
    if (b.ring.size() < 6) continue;
    SkyRoof r; r.x = b.ring[0]; r.z = b.ring[1]; r.hasBase = b.baseY.has_value(); r.baseY = b.baseY ? *b.baseY : 0;
    r.top = b.height ? *b.height : (b.levels && *b.levels != 0 ? *b.levels * 3.2 : 10);
    s.roofs.push_back(r);
  }
  return s;
}

struct SkyLife::Impl {
  Node3D* parent = nullptr; geo::CityData* cd = nullptr; Node3D* root = nullptr;
  bool wantAir = false, wantBirds = false;
  Ref<Shader> shader; Ref<ShaderMaterial> mat;
  // tiles' snapshots, by tile coordinates (the surface and the roofs)
  std::map<std::pair<int, int>, SkyTile> tiles; std::map<long, std::pair<int, int>> keys;
  double TILE = 200;
  // ---- the aircraft
  std::unique_ptr<ac::Aircraft> air;
  struct PoolDraw { Ref<MultiMesh> mm; MultiMeshInstance3D* node = nullptr; PackedFloat32Array buf; };
  PoolDraw draw[ac::P_COUNT];
  int craftShownV = 0, craftMaxV = 0;
  double updMax = 0, adoptMax = 0; long frames = 0;
  std::string region;
  // ---- the birds
  std::unique_ptr<br::Birds> birds;
  struct BKind { Ref<MultiMesh> mm[br::P_COUNT]; MultiMeshInstance3D* node[br::P_COUNT] = {}; PackedFloat32Array buf[br::P_COUNT]; int cap = 0; };
  std::map<std::string, BKind> bkinds; Ref<Shader> bshader; Ref<ShaderMaterial> bmat;
  int birdsShownV = 0, birdsMaxV = 0, flocksV = 0;
  // ---- the critters (critters.ts + critterkit): squirrels, rabbits, foxes, coyotes, the cemetery cats; twenty part MultiMeshes per coat
  bool wantCritters = false;
  std::unique_ptr<cr::Critters> critters;
  struct CKind { Ref<MultiMesh> mm[cr::P_COUNT]; MultiMeshInstance3D* node[cr::P_COUNT] = {}; PackedFloat32Array buf[cr::P_COUNT]; int cap = 0; };
  std::map<std::string, CKind> ckinds; Ref<Shader> cshader; Ref<ShaderMaterial> cmat;
  int crittersShownV = 0, crittersMaxV = 0, cgroupsV = 0;

  /** game.ts:1115 (x, z) => city.waterLevelAt(x, z) ?? city.terrain.heightAt(x, z) */
  double surfaceAt(double x, double z) {
    const auto it = tiles.find({(int)std::floor(x / TILE), (int)std::floor(z / TILE)});
    if (it != tiles.end()) for (const SkyWater& w : it->second.waters) if (inRing(w.ring, x, z)) return w.level + 0.03;   // city.ts waterLevelAt
    return cd->heightAt(x, z);
  }
  /** game.ts:1117 roofAt: the tallest roof near a point, so low passes clear it */
  double roofAt(double x, double z, double r) {
    double top = -INFINITY;
    for (const auto& kv : tiles) for (const SkyRoof& b : kv.second.roofs) {
      if (std::fabs(b.x - x) > r + 60 || std::fabs(b.z - z) > r + 60) continue;
      top = std::max(top, (b.hasBase ? b.baseY : cd->heightAt(b.x, b.z)) + b.top);
    }
    return top;
  }


  // ---- the city's accessors for birds.ts (render/city.ts edgeObjectsNear ... areaKindsAt), over the tiles' snapshots; an unloaded tile is dry and has no trees
  template <class F> void near9(double x, double z, F f) const {
    const int cx = (int)std::floor(x / TILE), cz = (int)std::floor(z / TILE);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
      const auto it = tiles.find({cx + dx, cz + dz});
      if (it != tiles.end() && it->second.bird) f(*it->second.bird);
    }
  }
  br::City birdCity() {
    br::City c;
    c.edgeObjectsNear = [this](double x, double z) { std::vector<const br::Edge*> out; near9(x, z, [&](const SkyBirdData& d) { for (const br::Edge& e : d.edges) out.push_back(&e); }); return out; };
    c.treesNear = [this](double x, double z, double r) {
      std::vector<br::Tree> out;
      near9(x, z, [&](const SkyBirdData& d) { for (const br::Tree& t : d.trees) if (std::hypot(t.x - x, t.z - z) < r) out.push_back(t); });
      return out;
    };
    c.buildingsNear = [this](double x, double z) { std::vector<const br::Building*> out; near9(x, z, [&](const SkyBirdData& d) { for (const br::Building& b : d.buildings) out.push_back(&b); }); return out; };
    c.dryAt = [this](double x, double z) {
      const auto it = tiles.find({(int)std::floor(x / TILE), (int)std::floor(z / TILE)});
      if (it == tiles.end() || !it->second.bird) return true;
      bool wet = false;
      for (const SkyBirdData::Area& a : it->second.bird->areas) if (a.kind == "water" && inRing(a.ring, x, z)) { wet = true; break; }
      if (!wet) return true;
      for (const SkyBirdData::Area& a : it->second.bird->areas) if (a.kind != "water" && inRing(a.ring, x, z)) return true;   // a breakwater, a quay, a park on the fill
      return false;
    };
    c.areaKindsAt = [this](double x, double z) {
      std::vector<std::string> out;
      const auto it = tiles.find({(int)std::floor(x / TILE), (int)std::floor(z / TILE)});
      if (it != tiles.end() && it->second.bird) for (const SkyBirdData::Area& a : it->second.bird->areas) if (inRing(a.ring, x, z)) out.push_back(a.kind);
      return out;
    };
    c.heightAt = [this](double x, double z) { return cd->heightAt(x, z); };
    c.loaded = [this](double x, double z) { const auto it = tiles.find({(int)std::floor(x / TILE), (int)std::floor(z / TILE)}); return it != tiles.end() && it->second.bird; };
    return c;
  }
  void makeBirds() {
    const geo::LatLon origin = cd->proj ? cd->proj->origin : geo::LatLon{};
    birds.reset(new br::Birds(birdCity(), region, origin, envOn("GP_BIRDSDENSE")));
    birds->drawR = gq::cfg().birdDraw; birds->maxDraw = gq::cfg().birdCap; birds->cellsPerUpdate = 1;   // one square decided a frame
    birdsMaxV = gq::cfg().birdCap;
    bshader.instantiate(); bshader->set_code(BIRD_SHADER);
    bmat.instantiate(); bmat->set_shader(bshader);
    bmat->set_shader_parameter("night", (float)lk::state().NIGHT);
    { const geo::daylight::V3 s = lk::state().d.sun; bmat->set_shader_parameter("sunG", Vector3((float)s.x, (float)s.y, (float)-s.z)); }
  }
  /** one species' ten part meshes (built the first frame it is drawn: at most one a frame) */
  bool makeKind(const std::string& name, const br::Kind& k, BKind& b) {
    const br::BirdGeometry g = br::buildBird(*k.spec);
    for (int p = 0; p < br::P_COUNT; p++) {
      b.mm[p].instantiate();
      b.mm[p]->set_transform_format(MultiMesh::TRANSFORM_3D); b.mm[p]->set_use_colors(false); b.mm[p]->set_use_custom_data(true);
      b.mm[p]->set_mesh(toBirdMesh(g[(size_t)p], bmat));
      b.mm[p]->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 6000, 40000)));
      b.node[p] = memnew(MultiMeshInstance3D); b.node[p]->set_name(String((std::string("bird_") + name + "_" + br::partName(p)).c_str())); b.node[p]->set_multimesh(b.mm[p]);
      b.node[p]->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
      b.node[p]->set_visible(false);
      root->add_child(b.node[p]);
    }
    return true;
  }
  void drawBirds() {
    int shown = 0, built = 0;
    for (const auto& kv : birds->drawer().kinds()) {
      const br::Kind& k = kv.second;
      if (k.n == 0 && !bkinds.count(kv.first)) continue;
      auto it = bkinds.find(kv.first);
      if (it == bkinds.end()) { if (built >= 1) continue; built++; it = bkinds.emplace(kv.first, BKind()).first; makeKind(kv.first, k, it->second); }
      BKind& b = it->second;
      if (b.cap < k.cap) {   // the drawer's cap doubled: more instances
        for (int p = 0; p < br::P_COUNT; p++) { b.mm[p]->set_instance_count(k.cap); b.mm[p]->set_visible_instance_count(0); b.buf[p].resize((int64_t)k.cap * 16); }
        b.cap = k.cap;
      }
      for (int p = 0; p < br::P_COUNT; p++) {
        if (k.n > 0) {
          float* o = b.buf[p].ptrw(); const float* m = k.mats[p].data();
          for (int i = 0; i < k.n; i++) {   // the Babylon row-vector matrix -> the MultiMesh's 3x4 rows, the tint as custom data
            const float* s = m + (size_t)i * 16; float* q = o + (int64_t)i * 16;
            q[0] = s[0]; q[1] = s[4]; q[2] = s[8]; q[3] = s[12];
            q[4] = s[1]; q[5] = s[5]; q[6] = s[9]; q[7] = s[13];
            q[8] = s[2]; q[9] = s[6]; q[10] = s[10]; q[11] = s[14];
            q[12] = k.colors[(size_t)i * 4]; q[13] = k.colors[(size_t)i * 4 + 1]; q[14] = k.colors[(size_t)i * 4 + 2]; q[15] = 0;
          }
          b.mm[p]->set_buffer(b.buf[p]);
        }
        b.mm[p]->set_visible_instance_count(k.n);
        if (b.node[p]->is_visible() != (k.n > 0)) b.node[p]->set_visible(k.n > 0);
      }
      shown += k.n;
    }
    birdsShownV = shown; flocksV = (int)birds->liveCount();
  }

  void makeCritters() {
    const geo::LatLon origin = cd->proj ? cd->proj->origin : geo::LatLon{};
    critters.reset(new cr::Critters(birdCity(), region, origin, envOn("GP_CRITTERSDENSE")));
    critters->drawR = gq::cfg().critterDraw; critters->maxDraw = gq::cfg().critterCap; critters->cellsPerUpdate = 1;   // one square decided a frame
    crittersMaxV = gq::cfg().critterCap;
    cshader.instantiate(); cshader->set_code(BIRD_SHADER);   // fur: the per-vertex coat times the animal's tint, as the birds' plumage
    cmat.instantiate(); cmat->set_shader(cshader);
    cmat->set_shader_parameter("night", (float)lk::state().NIGHT);
    { const geo::daylight::V3 s = lk::state().d.sun; cmat->set_shader_parameter("sunG", Vector3((float)s.x, (float)s.y, (float)-s.z)); }
  }
  /** one coat's twenty part meshes (built the first frame it is drawn: at most one a frame) */
  void makeCKind(const std::string& name, const cr::Kind& k, CKind& b) {
    const cr::CritterGeometry g = cr::buildCritter(*k.spec);
    for (int p = 0; p < cr::P_COUNT; p++) {
      b.mm[p].instantiate();
      b.mm[p]->set_transform_format(MultiMesh::TRANSFORM_3D); b.mm[p]->set_use_colors(false); b.mm[p]->set_use_custom_data(true);
      b.mm[p]->set_mesh(toBirdMesh(g[(size_t)p], cmat));
      b.mm[p]->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 6000, 40000)));
      b.node[p] = memnew(MultiMeshInstance3D); b.node[p]->set_name(String((std::string("critter_") + name + "_" + cr::partName(p)).c_str())); b.node[p]->set_multimesh(b.mm[p]);
      b.node[p]->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
      b.node[p]->set_visible(false);
      root->add_child(b.node[p]);
    }
  }
  void drawCritters() {
    int shown = 0, built = 0;
    for (const auto& kv : critters->drawer().kinds()) {
      const cr::Kind& k = kv.second;
      if (k.n == 0 && !ckinds.count(kv.first)) continue;
      auto it = ckinds.find(kv.first);
      if (it == ckinds.end()) { if (built >= 1) continue; built++; it = ckinds.emplace(kv.first, CKind()).first; makeCKind(kv.first, k, it->second); }
      CKind& b = it->second;
      if (b.cap < k.cap) {   // the drawer's cap doubled: more instances
        for (int p = 0; p < cr::P_COUNT; p++) { b.mm[p]->set_instance_count(k.cap); b.mm[p]->set_visible_instance_count(0); b.buf[p].resize((int64_t)k.cap * 16); }
        b.cap = k.cap;
      }
      for (int p = 0; p < cr::P_COUNT; p++) {
        if (k.n > 0) {
          float* o = b.buf[p].ptrw(); const float* m = k.mats[p].data();
          for (int i = 0; i < k.n; i++) {   // the Babylon row-vector matrix -> the MultiMesh's 3x4 rows, the tint as custom data
            const float* s = m + (size_t)i * 16; float* q = o + (int64_t)i * 16;
            q[0] = s[0]; q[1] = s[4]; q[2] = s[8]; q[3] = s[12];
            q[4] = s[1]; q[5] = s[5]; q[6] = s[9]; q[7] = s[13];
            q[8] = s[2]; q[9] = s[6]; q[10] = s[10]; q[11] = s[14];
            q[12] = k.colors[(size_t)i * 4]; q[13] = k.colors[(size_t)i * 4 + 1]; q[14] = k.colors[(size_t)i * 4 + 2]; q[15] = 0;
          }
          b.mm[p]->set_buffer(b.buf[p]);
        }
        b.mm[p]->set_visible_instance_count(k.n);
        if (b.node[p]->is_visible() != (k.n > 0)) b.node[p]->set_visible(k.n > 0);
      }
      shown += k.n;
    }
    crittersShownV = shown; cgroupsV = (int)critters->liveCount();
  }

  /** port-only: two white trails behind an airliner, each a flat ribbon and an upright one, thin at the engine, wide a little way back, then to nothing */
  static void contrails(geo::MeshBuilder& mb) {
    constexpr double ENGINE_X = 6, TAIL_Z = -14, LONG = 900, HALF = 3, SIDE = 0.12; constexpr struct { double t, w; } CUT[] = {{0, 0.25}, {0.12, 1}, {0.45, 0.8}, {1, 0.02}};
    for (const double x : {-ENGINE_X, ENGINE_X}) for (int up = 0; up < 2; up++) for (int i = 0; i < 3; i++) {
      const double z0 = TAIL_Z - LONG * CUT[i].t, z1 = TAIL_Z - LONG * CUT[i + 1].t, w0 = HALF * CUT[i].w, w1 = HALF * CUT[i + 1].w; auto at = [&](double w, double z) { return up ? geo::V3{x, w, z} : geo::V3{x + w, 0, z}; };
      mb.quad({at(-w0, z0), at(w0, z0), at(w1, z1), at(-w1, z1)}, up ? geo::V3{SIDE, 1, 0} : geo::V3{0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, {1, 1, 1}, 0.25);   // 0.25: the shader's mark for a trail
    }
  }
  void makeAircraft() {
    uint32_t seed;
    if (const char* s = std::getenv("GP_SKYSEED")) seed = (uint32_t)std::atoi(s) & 0x7fffffffu;
    else { std::random_device rd; seed = (uint32_t)(rd() & 0x7fffffffu); }
    const double busy = std::getenv("GP_SKYBUSY") ? std::max(0.1, std::atof(std::getenv("GP_SKYBUSY"))) : 1.0;   // ?aircraft=N
    const geo::LatLon origin = cd->proj ? cd->proj->origin : geo::LatLon{};
    air.reset(new ac::Aircraft(region, origin, [this](double x, double z) { return surfaceAt(x, z); }, busy, seed,
                               [this](double x, double z, double r) { return roofAt(x, z, r); }, gq::cfg().aircraftScale));
    for (int p = 0; p < ac::P_COUNT; p++) {
      const ac::Pool& pl = air->pool(p);
      if (!pl.exists) continue;
      geo::MeshBuilder mb; ac::buildPool(p, mb);
      if (p == ac::P_JET && !envOn("GP_TSSKY")) contrails(mb);
      PoolDraw& d = draw[p];
      d.mm.instantiate();
      d.mm->set_transform_format(MultiMesh::TRANSFORM_3D); d.mm->set_use_colors(false); d.mm->set_use_custom_data(true);
      d.mm->set_mesh(toMesh(mb, mat)); d.mm->set_instance_count(pl.max); d.mm->set_visible_instance_count(0);
      d.mm->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 6000, 40000)));
      d.node = memnew(MultiMeshInstance3D); d.node->set_name(String((std::string("aircraft_") + ac::poolName(p)).c_str())); d.node->set_multimesh(d.mm);
      d.node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); d.node->noShadow = true;   // (an airliner's trails lay as two black bands across the street)
      d.node->set_visible(false);
      root->add_child(d.node);
      d.buf.resize((int64_t)pl.max * 16);
      craftMaxV += pl.max;
    }
  }

  void drawAircraft() {
    int shown = 0;
    for (int p = 0; p < ac::P_COUNT; p++) {
      PoolDraw& d = draw[p];
      if (!d.node) continue;
      const ac::Pool& pl = air->pool(p);
      if (pl.shown > 0) {
        float* o = d.buf.ptrw();
        for (int k = 0; k < pl.shown; k++) {   // Babylon's row-vector matrix = Godot's basis columns (and the root's z flip is above this node)
          const ac::Inst& s = pl.buf[(size_t)k]; float* q = o + (int64_t)k * 16;
          q[0] = s.m[0]; q[1] = s.m[4]; q[2] = s.m[8]; q[3] = s.m[12];
          q[4] = s.m[1]; q[5] = s.m[5]; q[6] = s.m[9]; q[7] = s.m[13];
          q[8] = s.m[2]; q[9] = s.m[6]; q[10] = s.m[10]; q[11] = s.m[14];
          q[12] = s.c[0]; q[13] = s.c[1]; q[14] = s.c[2]; q[15] = 0;
        }
        d.mm->set_buffer(d.buf);
      }
      d.mm->set_visible_instance_count(pl.shown);
      if (d.node->is_visible() != (pl.shown > 0)) d.node->set_visible(pl.shown > 0);
      shown += pl.shown;
    }
    static const bool lg = std::getenv("GP_CRAFTLOG") != nullptr; static int tick = 0;   // where they are, relative to the camera as drawn
    if (lg && tick++ % 60 == 0) for (int p = 0; p < ac::P_COUNT; p++) if (const ac::Pool& pl = air->pool(p); draw[p].node) for (int k = 0; k < pl.shown; k++) { const float* q = pl.buf[(size_t)k].m; std::fprintf(stderr, "CRAFT t=%d pool=%d at=%.0f,%.0f,%.0f size=%.2f\n", tick / 60, p, q[12], q[13], q[14], std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2])); }
    craftShownV = shown;
  }
};

SkyLife::SkyLife(Node3D* parent, geo::CityData* cd) : I(new Impl()) {
  Impl& m = *I; m.parent = parent; m.cd = cd; m.TILE = cd->TILE; m.region = cd->regionId;
  const bool killed = envOn("GP_NOEXTRAS");
  m.wantAir = gq::cfg().aircraft && !envOn("GP_NOAIRCRAFT") && !killed;
  m.wantBirds = gq::cfg().birds && !envOn("GP_NOBIRDS") && !killed;
  m.wantCritters = gq::cfg().critters && !envOn("GP_NOCRITTERS") && !killed;
  if (!m.wantAir && !m.wantBirds && !m.wantCritters) return;
  m.root = memnew(Node3D); m.root->set_name("sky_life"); parent->add_child(m.root);
  m.shader.instantiate(); m.shader->set_code(CRAFT_SHADER);
  m.mat.instantiate(); m.mat->set_shader(m.shader);
  m.mat->set_shader_parameter("night", (float)lk::state().NIGHT);
  { const geo::daylight::V3 s = lk::state().d.sun; m.mat->set_shader_parameter("sunG", Vector3((float)s.x, (float)s.y, (float)-s.z)); }   // the TS frame's sun, in the flipped world
  const double t0 = nowMs();
  if (m.wantAir && !envOn("GP_TSSKY")) ac::livelySky();
  if (m.wantAir) m.makeAircraft();
  if (m.wantBirds) m.makeBirds();
  if (m.wantCritters) m.makeCritters();
  m.adoptMax = nowMs() - t0;
}
SkyLife::~SkyLife() {
  if (!I) return;
  Impl& m = *I;
  std::fprintf(stderr, "RIDE-SKYLIFE aircraft=%s craft_max=%d craft_shown=%d birds=%s birds_cap=%d birds_shown=%d flocks=%d species=%zu tiles=%zu update_ms_max=%.3f build_ms=%.1f\n", m.wantAir ? "on" : "off", m.craftMaxV, m.craftShownV,
               m.wantBirds ? "on" : "off", m.birdsMaxV, m.birdsShownV, m.flocksV, m.bkinds.size(), m.tiles.size(), m.updMax, m.adoptMax);
  std::fprintf(stderr, "RIDE-CRITTERS critters=%s critters_cap=%d critters_shown=%d groups=%d coats=%zu\n", m.wantCritters ? "on" : "off", m.crittersMaxV, m.crittersShownV, m.cgroupsV, m.ckinds.size());
}
bool SkyLife::aircraftOn() const { return I->wantAir; }
bool SkyLife::birdsOn() const { return I->wantBirds || I->wantCritters; }   // (ride_port.cpp drops the SkyLife when aircraft and birds are both off: the critters keep it, as they ride on the same tile data)
bool SkyLife::crittersOn() const { return I->wantCritters; }

void SkyLife::tileIn(long key, int tx, int tz, SkyTile t) {
  if (!I->root) return;
  I->tiles[{tx, tz}] = std::move(t); I->keys[key] = {tx, tz};
}
void SkyLife::tileOut(long key) {
  const auto it = I->keys.find(key);
  if (it == I->keys.end()) return;
  I->tiles.erase(it->second); I->keys.erase(it);
}

void SkyLife::update(double dt, double x, double z, const SkyCam& cam) {
  Impl& m = *I;
  if (!m.root) return;
  const double t0 = nowMs();
  if (m.air) {
    ac::Cam c; c.have = cam.have; c.x = cam.x; c.y = cam.y; c.z = cam.z; c.fx = cam.fx; c.fy = cam.fy; c.fz = cam.fz;
    m.air->update(dt, {x, z}, c);
    m.drawAircraft();
  }
  if (m.birds) { m.birds->update(dt, x, z); m.drawBirds(); }
  if (m.critters) { m.critters->update(dt, x, z); m.drawCritters(); }
  m.updMax = std::max(m.updMax, nowMs() - t0);
  m.frames++;
}

int SkyLife::craftShown() const { return I->craftShownV; }
int SkyLife::craftMax() const { return I->craftMaxV; }
int SkyLife::birdsShown() const { return I->birdsShownV; }
int SkyLife::birdsMax() const { return I->birdsMaxV; }
int SkyLife::flocksLive() const { return I->flocksV; }
int SkyLife::crittersShown() const { return I->crittersShownV; }
int SkyLife::crittersMax() const { return I->crittersMaxV; }
int SkyLife::critterGroupsLive() const { return I->cgroupsV; }
double SkyLife::updateMsMax() const { return I->updMax; }
double SkyLife::adoptMsMax() const { return I->adoptMax; }
}  // namespace cityport
