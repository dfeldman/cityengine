// sky_life_port.cpp — see sky_life_port.h. Counterparts: render/aircraft.ts (geo/aircraft.hpp), render/birds.ts + assetkit/birdkit (geo/birds.hpp).
#include "helping.hpp"
#include "sky_life_port.h"
#include "../../geo/sound_scene.hpp"
#include "city_data.hpp"   // (first of the geo headers: see layers_port.cpp)
#include "quality.h"
#include "look_port.h"
#include "aircraft.hpp"
#include "birds_presets.hpp"
#include "bird_skin.hpp"
#include "waterfowl.hpp"
#include "water_kind.h"
#include "critters_presets.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <future>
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
TUNE(double, PAVED, .170); TUNE(double, LAND_UP, .037); TUNE(double, BIRD_TOWN, .5); TUNE(double, BIRD_NEAR, 20); TUNE(double, BIRD_FAR_FINE, .45);   // the fine skin (with a shadow) to here, metres from the rider; what is left of its triangles beyond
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
  if (step(0.2, COLOR.a) * step(COLOR.a, 0.3) > 0.5) { ALBEDO = max(tr_fogOf(-v), mix(tr_fogOf(-v), tr_sun * TRAIL_SUN + tr_open(vec3(0.0, 1.0, 0.0)) * TRAIL_SKY, TRAIL_WHITE)); } else {   // ice: the light goes through it, so it has no dark side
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

// Ducks, geese and swans (geo/waterfowl.hpp): one mesh a kind. INSTANCE_CUSTOM: x flap or stride (0..127) + 128 open wings + 256 legs, the fraction half its brightness; y z where the head goes;
// w pitch (0..511 over 4 rad) + yaw (the fraction, over 6.4). COLOR: follows the head, .5 a leg / 1 an open wing, sky it sees.
const char* FOWL_SHADER = R"(shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled;
#define TRACED_DONE 1
uniform sampler2D plume : filter_linear_mipmap_anisotropic, repeat_disable;
uniform vec3 headRest = vec3(0.0);
varying vec3 tW; varying vec3 tN; varying vec2 vUv; varying vec2 vI;
const vec3 GREEN = vec3(0.020, 0.170, 0.085), PURPLE = vec3(0.060, 0.050, 0.170);
vec3 turnHead(vec3 p, float pitch, float yaw) { float c = cos(pitch), s = sin(pitch); p.yz = vec2(p.y * c - p.z * s, p.y * s + p.z * c); c = cos(yaw); s = sin(yaw); p.xz = vec2(p.x * c + p.z * s, -p.x * s + p.z * c); return p; }
void vertex() {
  float q = floor(INSTANCE_CUSTOM.x), legs = floor(q / 256.0), open = floor(mod(q, 256.0) / 128.0), flap = mod(q, 128.0) / 63.5 - 1.0, w = COLOR.r;
  float pw = floor(INSTANCE_CUSTOM.w), pitch = pw / 128.0 - 2.0, yaw = (INSTANCE_CUSTOM.w - pw) * 6.4 - 3.2; vec3 v = VERTEX, n = NORMAL;
  if (COLOR.g > 0.75) { if (open < 0.5) v = vec3(0.0); else { float a = flap * 0.9 + 0.15, x = abs(v.x); v.y += x * sin(a); v.x *= cos(a); } }
  else if (COLOR.g > 0.25) { if (legs < 0.5) v = vec3(0.0); else v.z += (VERTEX.x > 0.0 ? 1.0 : -1.0) * flap * max(0.0, -v.y) * 0.35; }
  v = mix(v, turnHead(v - headRest, pitch, yaw) + headRest + vec3(0.0, INSTANCE_CUSTOM.y, INSTANCE_CUSTOM.z), w); n = mix(n, turnHead(n, pitch, yaw), w);
  VERTEX = v; NORMAL = n; vUv = UV; vI = vec2((INSTANCE_CUSTOM.x - q) * 2.0, COLOR.b);
  tW = (MODEL_MATRIX * vec4(v, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(n, 0.0)).xyz * vec3(1.0, 1.0, -1.0);
}
void fragment() {
  vec3 v = normalize(tr_eye - tW), n = normalize(tN + vec3(0.0, 0.0001, 0.0)); if (dot(n, v) < 0.0) n = -n; vec4 t = texture(plume, vUv); vec3 c = tr_lin(t.rgb) * vI.x; float nv = max(dot(n, v), 0.0);
  c = mix(c, mix(PURPLE, GREEN, clamp(nv * 1.6, 0.0, 1.0)), t.a * 0.6);
  TrMat m = tr_mat(c, mix(0.7, 0.4, t.a)); m.ao = mix(0.5, 1.0, vI.y); m.f0 = mix(0.03, 0.08, t.a);
  ALBEDO = tr_air(tr_lit(m, tW, n, n, v), tW);
})";
// The rings and the little wake a swimming bird leaves: a flat sheet just over the water, brighter and darker as the slopes turn to the sky. COLOR.rg: place in the sheet; INSTANCE_CUSTOM: speed, age, strength
const char* FOWL_WAKE_SHADER = R"(shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled, depth_draw_never, blend_mix;
#define TRACED_DONE 1
varying vec3 tW; varying vec2 vP; varying vec3 vC;
void vertex() { vP = COLOR.rg * 2.0 - 1.0; vC = INSTANCE_CUSTOM.xyz; tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); }
void fragment() {
  float r = length(vP), ring = sin(r * 26.0 - vC.y * 5.0) * smoothstep(1.0, 0.35, r) * smoothstep(0.10, 0.25, r);
  float arm = abs(vP.x) - max(0.0, 0.15 - vP.y) * 0.42, vee = (smoothstep(0.10, 0.0, abs(arm)) - 0.5 * smoothstep(0.10, 0.0, abs(arm - 0.10))) * smoothstep(1.0, 0.3, r) * step(vP.y, 0.2);
  float s = mix(ring * 0.5, vee, clamp(vC.x * 4.0, 0.0, 1.0)) * vC.z;
  ALBEDO = tr_air(s > 0.0 ? vec3(0.30, 0.36, 0.40) : vec3(0.01, 0.015, 0.015), tW); ALPHA = clamp(abs(s) * 0.38, 0.0, 0.5);
})";
// The birds' skin (geo/bird_skin.hpp): body, neck, head, tail and folded wings in one mesh with a painted picture. INSTANCE_CUSTOM: x packs open wings (16384), puff (0..63 x 256), brightness (0..255)
// and the bird's own number (the fraction); y z where the head goes; w pitch (0..511 over 4 rad) + yaw (the fraction). COLOR: follows the head, folded wing, sky it sees.
const char* BIRD_SKIN_SHADER = R"(shader_type spatial;
render_mode unshaded, cull_disabled, fog_disabled;
#define TRACED_DONE 1
uniform sampler2D plume : filter_linear_mipmap_anisotropic, repeat_disable;
uniform vec3 headRest = vec3(0.0);
uniform float pigeon = 0.0;
varying vec3 tW; varying vec3 tN; varying vec3 vB; varying vec2 vUv; varying vec4 vI;
const vec3 GREEN = vec3(0.030, 0.150, 0.090), PURPLE = vec3(0.150, 0.050, 0.150);
vec3 turnHead(vec3 p, float pitch, float yaw) { float c = cos(pitch), s = sin(pitch); p.yz = vec2(p.y * c - p.z * s, p.y * s + p.z * c); c = cos(yaw); s = sin(yaw); p.xz = vec2(p.x * c + p.z * s, -p.x * s + p.z * c); return p; }
void vertex() {
  float q = floor(INSTANCE_CUSTOM.x), open = floor(q / 16384.0), puff = floor(mod(q, 16384.0) / 256.0) / 63.0, lum = mod(q, 256.0) / 128.0, pw = floor(INSTANCE_CUSTOM.w), w = COLOR.r;
  float pitch = pw / 128.0 - 2.0, yaw = (INSTANCE_CUSTOM.w - pw) * 4.0 - 2.0; vec3 v = VERTEX, n = NORMAL; vB = VERTEX;
  if (open > 0.5 && COLOR.g > 0.5) v = vec3(0.0);
  v.x *= 1.0 + 0.16 * puff * (1.0 - w); v.y *= 1.0 + 0.10 * puff * (1.0 - w);
  v = mix(v, turnHead(v - headRest, pitch, yaw) + headRest + vec3(0.0, INSTANCE_CUSTOM.y, INSTANCE_CUSTOM.z), w); n = mix(n, turnHead(n, pitch, yaw), w);
  VERTEX = v; NORMAL = n; vUv = UV; vI = vec4(lum, INSTANCE_CUSTOM.x - q, COLOR.b, w);
  tW = (MODEL_MATRIX * vec4(v, 1.0)).xyz * vec3(1.0, 1.0, -1.0); tN = (MODEL_MATRIX * vec4(n, 0.0)).xyz * vec3(1.0, 1.0, -1.0);
}
void fragment() {
  vec3 v = normalize(tr_eye - tW), n = normalize(tN); if (dot(n, v) < 0.0) n = -n; vec4 t = texture(plume, vUv); vec3 c = tr_lin(t.rgb) * vI.x; float sh = t.a;
  if (pigeon > 0.5 && vUv.y < 0.8 || pigeon > 0.5 && vUv.x < 0.5) {
    if (vI.y > 0.80) { vec3 b = vec3(abs(vB.x), vB.yz) * 24.0 + vI.y * 91.0; float m = tr_noise(b.yz) * 0.6 + tr_noise(b.xz * 1.9) * 0.4, k = smoothstep(0.50, 0.56, m + (vI.y - 0.9) * 1.2); c = mix(c, vec3(0.74, 0.73, 0.70) * (0.7 + 0.6 * dot(c, vec3(0.33))), k); sh *= 1.0 - k; }   // splashed with white
    else if (vI.y > 0.72) { float g = dot(c, vec3(0.3, 0.6, 0.1)); c = mix(c, vec3(1.45, 0.78, 0.52) * (g * 0.8 + 0.03), 0.8); }   // the red ones
  }
  float nv = max(dot(n, v), 0.0), hue = clamp((nv - 0.35) * 2.0 + 0.15 * n.y + (tr_noise(vB.yz * 60.0) - 0.5) * 0.5, 0.0, 1.0);
  c = mix(c, mix(PURPLE, GREEN, hue) * (0.75 + 0.5 * vI.x), sh * 0.62);
  TrMat m = tr_mat(c, mix(0.72, 0.42, sh)); m.ao = mix(0.45, 1.0, vI.z); m.f0 = mix(0.03, 0.09, sh); if (vUv.x > 0.79 && vUv.y > 0.81) { m.rough = 0.25; m.f0 = 0.05; }
  ALBEDO = tr_air(tr_lit(m, tW, n, n, v), tW);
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
    s.bird = std::move(d); s.fowl = std::make_shared<geo::fowl::Tile>(geo::fowl::tileOf(t));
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

void SkyTile::bench(const std::string& model, double x, double z, double h) {   // the top of its back (geo/furniture_fine.hpp), five places along it
  const bool davioud = model.rfind("boulevardBench", 0) == 0; const double top = davioud ? .93 : model == "bench" ? .875 : 0, lz = davioud ? -.222 : -.322;
  if (!top) { low.push_back({x, 0, z, false}); return; }
  for (int k = -2; k <= 2; k++) { const double lx = k * .30 + .06; low.push_back({x + lx * std::cos(h) + lz * std::sin(h), top + PAVED, z - lx * std::sin(h) + lz * std::cos(h), true}); }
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
 
  // ---- the birds
  std::unique_ptr<br::Birds> birds;
  struct BKind { Ref<MultiMesh> mm[br::P_COUNT]; MultiMeshInstance3D* node[br::P_COUNT] = {}; PackedFloat32Array buf[br::P_COUNT]; int cap = 0;
    Ref<MultiMesh> smm[2]; MultiMeshInstance3D* snode[2] = {}; PackedFloat32Array sbuf[2]; std::unique_ptr<br::skin::Line> line; };   // the skin, near and far
  std::map<std::string, BKind> bkinds; Ref<Shader> sshader; Ref<Shader> bshader; Ref<ShaderMaterial> bmat;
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
    br::City c; c.walkUp = PAVED; c.landUp = LAND_UP;
    c.edgeObjectsNear = [this](double x, double z) { std::vector<const br::Edge*> out; near9(x, z, [&](const SkyBirdData& d) { for (const br::Edge& e : d.edges) out.push_back(&e); }); return out; };
    c.treesNear = [this](double x, double z, double r) {
      std::vector<br::Tree> out;
      near9(x, z, [&](const SkyBirdData& d) { for (const br::Tree& t : d.trees) if (std::hypot(t.x - x, t.z - z) < r) out.push_back(t); });
      return out;
    };
    c.buildingsNear = [this](double x, double z) { std::vector<const br::Building*> out; near9(x, z, [&](const SkyBirdData& d) { for (const br::Building& b : d.buildings) out.push_back(&b); }); return out; };
    c.lowNear = [this](double x, double z, double r) { std::vector<br::City::Low> out; const int tx = (int)std::floor(x / TILE), tz = (int)std::floor(z / TILE); for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { const auto it = tiles.find({tx + a, tz + b}); if (it != tiles.end()) for (const SkyTile::Low& q : it->second.low) if (std::hypot(q.x - x, q.z - z) < r) out.push_back({q.x, q.y, q.z, q.perch}); } return out; };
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
    c.open = [this](double x, double z) { return cd->rules.holes.open(x, z); };
    c.loaded = [this](double x, double z) { const auto it = tiles.find({(int)std::floor(x / TILE), (int)std::floor(z / TILE)}); return it != tiles.end() && it->second.bird; };
    return c;
  }
  void makeBirds() {
    const geo::LatLon origin = cd->proj ? cd->proj->origin : geo::LatLon{};
    birds.reset(new br::Birds(birdCity(), cd->profile->nature.wildlife, cd->profile->places<geo::places::Wildlife>(), origin, envOn("GP_BIRDSDENSE")));
    birds->drawR = gq::cfg().birdDraw; birds->maxDraw = gq::cfg().birdCap; birds->cellsPerUpdate = 1; birds->town = BIRD_TOWN;   // one square decided a frame
    birdsMaxV = gq::cfg().birdCap;
    bshader.instantiate(); bshader->set_code(BIRD_SHADER);
    bmat.instantiate(); bmat->set_shader(bshader);
    bmat->set_shader_parameter("night", (float)lk::state().NIGHT);
    { const geo::daylight::V3 s = lk::state().d.sun; bmat->set_shader_parameter("sunG", Vector3((float)s.x, (float)s.y, (float)-s.z)); }
  }
  /** one species' ten part meshes (built the first frame it is drawn: at most one a frame) */
  struct BirdPre { br::BirdGeometry g; Ref<Image> img; br::skin::Skin s[2]; }; std::map<std::string, std::future<BirdPre>> birdPre; std::map<std::string, std::future<cr::CritterGeometry>> critPre;   // a species took 50 to 64 ms of one frame
  template <class T> static bool readyPre(const std::future<T>& f) { return f.wait_for(std::chrono::seconds(0)) == std::future_status::ready; }
  static BirdPre birdOf(const std::decay_t<decltype(*std::declval<br::Kind>().spec)>& spec) {
    BirdPre q; q.g = br::buildBird(spec); q.g[br::P_LEG_L] = q.g[br::P_LEG_R] = br::skin::legOf(spec); const int N = br::skin::SKIN_TEX; const std::vector<uint8_t> px = br::skin::paintOf(spec, N); PackedByteArray d; d.resize((int64_t)px.size()); std::memcpy(d.ptrw(), px.data(), px.size());
    q.img = Image::create_from_data(N, N, false, Image::FORMAT_RGBA8, d); q.img->generate_mipmaps(); for (int l = 0; l < 2; l++) q.s[l] = br::skin::skinOf(spec, l ? BIRD_FAR_FINE : 1.0); return q;
  }
  bool makeKind(const std::string& name, const br::Kind& k, BKind& b, const BirdPre& pre) {
    const br::BirdGeometry& g = pre.g; makeSkin(name, k, b, pre);
    for (int p = br::P_TAIL; p < br::P_COUNT; p++) {   // body, neck and head: the skin has them
      b.mm[p].instantiate();
      b.mm[p]->set_transform_format(MultiMesh::TRANSFORM_3D); b.mm[p]->set_use_colors(false); b.mm[p]->set_use_custom_data(true);
      b.mm[p]->set_mesh(toBirdMesh(g[(size_t)p], bmat));
      b.mm[p]->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 6000, 40000)));
      b.node[p] = memnew(MultiMeshInstance3D); b.node[p]->set_name(String((std::string("bird_") + name + "_" + br::partName(p)).c_str())); b.node[p]->set_multimesh(b.mm[p]);
      if (p == br::P_TAIL) b.node[p]->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
      b.node[p]->set_visible(false);
      root->add_child(b.node[p]);
    }
    return true;
  }
  void makeSkin(const std::string& name, const br::Kind& k, BKind& b, const BirdPre& pre) {
    const Ref<Image>& img = pre.img;
    if (sshader.is_null()) { sshader.instantiate(); sshader->set_code(BIRD_SKIN_SHADER); }
    Ref<ShaderMaterial> mat; mat.instantiate(); mat->set_shader(sshader); mat->set_shader_parameter("plume", ImageTexture::create_from_image(img)); mat->set_shader_parameter("pigeon", name.rfind("pigeon", 0) == 0 && name != "pigeonPale" ? 1.0f : 0.0f);
    b.line.reset(new br::skin::Line(*k.spec));
    for (int lod = 0; lod < 2; lod++) {
      const br::skin::Skin& s = pre.s[lod]; if (!lod) mat->set_shader_parameter("headRest", Vector3((float)s.headRest[0], (float)s.headRest[1], (float)s.headRest[2]));
      PackedVector3Array P, Q; PackedVector2Array U; PackedColorArray C; PackedInt32Array I; const size_t n = s.pos.size() / 3; P.resize((int64_t)n); Q.resize((int64_t)n); U.resize((int64_t)n); C.resize((int64_t)n); I.resize((int64_t)s.idx.size());
      for (size_t i = 0; i < n; i++) { P[(int64_t)i] = Vector3(s.pos[i * 3], s.pos[i * 3 + 1], s.pos[i * 3 + 2]); Q[(int64_t)i] = Vector3(s.nrm[i * 3], s.nrm[i * 3 + 1], s.nrm[i * 3 + 2]); U[(int64_t)i] = Vector2(s.uv[i * 2], s.uv[i * 2 + 1]); C[(int64_t)i] = Color(s.col[i * 4], s.col[i * 4 + 1], s.col[i * 4 + 2], 1); }
      for (size_t i = 0; i < s.idx.size(); i++) I[(int64_t)i] = (int32_t)s.idx[i];
      Array arr; arr.resize(Mesh::ARRAY_MAX); arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = Q; arr[Mesh::ARRAY_TEX_UV] = U; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_INDEX] = I;
      Ref<ArrayMesh> mesh; mesh.instantiate(); mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr); mesh->surface_set_material(0, mat);
      b.smm[lod].instantiate(); b.smm[lod]->set_transform_format(MultiMesh::TRANSFORM_3D); b.smm[lod]->set_use_colors(false); b.smm[lod]->set_use_custom_data(true); b.smm[lod]->set_mesh(mesh); b.smm[lod]->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 6000, 40000)));
      auto* nd = b.snode[lod] = memnew(MultiMeshInstance3D); nd->set_name(String((std::string(lod ? "birdfar_" : "bird_") + name).c_str())); nd->set_multimesh(b.smm[lod]); if (lod) nd->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); nd->set_visible(false); root->add_child(nd);
    }
  }
  static void rowsOf(const float* s, float* q) { q[0] = s[0]; q[1] = s[4]; q[2] = s[8]; q[3] = s[12]; q[4] = s[1]; q[5] = s[5]; q[6] = s[9]; q[7] = s[13]; q[8] = s[2]; q[9] = s[6]; q[10] = s[10]; q[11] = s[14]; }
  void drawSkins(const br::Kind& k, BKind& b) {
    int n[2] = {0, 0}; float* o[2] = {b.sbuf[0].ptrw(), b.sbuf[1].ptrw()};
    for (int i = 0; i < k.n; i++) {
      const br::Bird& w = *k.who[(size_t)i]; const br::skin::Bend d = br::skin::bendOf(*b.line, w.pose, k.spec->shape.stance); const int lod = std::hypot(w.pose.x - atX, w.pose.z - atZ) > BIRD_NEAR ? 1 : 0; float* q = o[lod] + (int64_t)n[lod]++ * 16; rowsOf(d.at.data(), q);
      const auto bits = [](double v, double most) { return std::floor(std::max(0.0, std::min(most, v))); }; const double own = w.tint[1] * 613.0; double pw = bits((d.pitch + 2) * 128, 511), yw = std::max(0.0, std::min(.999, (d.yaw + 2) / 4.0));
      q[12] = (float)((d.open ? 16384 : 0) + bits(d.puff * 63, 63) * 256 + bits((w.tint[0] + w.tint[1] + w.tint[2]) / 3 * 128, 255) + std::min(.99, own - std::floor(own))); q[13] = d.dy; q[14] = d.dz; q[15] = (float)(pw + yw);
    }
    for (int l = 0; l < 2; l++) { if (n[l]) b.smm[l]->set_buffer(b.sbuf[l]); b.smm[l]->set_visible_instance_count(n[l]); if (b.snode[l]->is_visible() != (n[l] > 0)) b.snode[l]->set_visible(n[l] > 0); }
  }
  // ---- ducks, geese and swans (geo/waterfowl.hpp)
  struct FKind { Ref<MultiMesh> mm[2]; MultiMeshInstance3D* node[2] = {}; PackedFloat32Array buf[2]; int n[2] = {0, 0}; };
  std::unique_ptr<geo::fowl::Land> fland; std::unique_ptr<geo::fowl::Fowl> fowl; std::vector<FKind> fkinds; FKind fwake; double fowlLog = 0, fpx = 0, fpz = 0; bool fowlOn = false;
  static constexpr int FMOST = 400;
  void fowlMM(FKind& k, int l, const Ref<ArrayMesh>& mesh, const std::string& name, bool shadow) {
    k.mm[l].instantiate(); k.mm[l]->set_transform_format(MultiMesh::TRANSFORM_3D); k.mm[l]->set_use_colors(false); k.mm[l]->set_use_custom_data(true); k.mm[l]->set_mesh(mesh); k.mm[l]->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 6000, 40000))); k.mm[l]->set_instance_count(FMOST); k.mm[l]->set_visible_instance_count(0); k.buf[l].resize((int64_t)FMOST * 16);
    auto* nd = k.node[l] = memnew(MultiMeshInstance3D); nd->set_name(String(name.c_str())); nd->set_multimesh(k.mm[l]); if (!shadow) nd->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); nd->set_visible(false); root->add_child(nd); }
  static Ref<ArrayMesh> fowlMesh(const geo::fowl::Mesh& s, const Ref<ShaderMaterial>& mat) {
    PackedVector3Array P, Q; PackedVector2Array U; PackedColorArray C; PackedInt32Array I; const size_t n = s.pos.size() / 3; P.resize((int64_t)n); Q.resize((int64_t)n); U.resize((int64_t)n); C.resize((int64_t)n); I.resize((int64_t)s.idx.size());
    for (size_t i = 0; i < n; i++) { P[(int64_t)i] = Vector3(s.pos[i * 3], s.pos[i * 3 + 1], s.pos[i * 3 + 2]); Q[(int64_t)i] = Vector3(s.nrm[i * 3], s.nrm[i * 3 + 1], s.nrm[i * 3 + 2]); U[(int64_t)i] = Vector2(s.uv[i * 2], s.uv[i * 2 + 1]); C[(int64_t)i] = Color(s.col[i * 4], s.col[i * 4 + 1], s.col[i * 4 + 2], 1); }
    for (size_t i = 0; i < s.idx.size(); i++) I[(int64_t)i] = (int32_t)s.idx[i];
    Array arr; arr.resize(Mesh::ARRAY_MAX); arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = Q; arr[Mesh::ARRAY_TEX_UV] = U; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_INDEX] = I; Ref<ArrayMesh> mesh; mesh.instantiate(); mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr); mesh->surface_set_material(0, mat); return mesh; }
  void makeFowl() {
    namespace fw = geo::fowl; fland.reset(new fw::Land(TILE)); fw::World w; fland->fill(w); w.lawn = [this, f = w.lawn](double x, double z) { return !cd->rules.holes.open(x, z) && f(x, z); }; w.soft = [this, f = w.soft](double x, double z) { return !cd->rules.holes.open(x, z) && f(x, z); }; w.riverTown = cd->profile->nature.wildlife == "river-town"; w.sea = [](double l) { return l < (double)WATER_TOP.load() + .6; }; w.ground = [this](double x, double z) { return cd->heightAt(x, z) + LAND_UP; };
    if (const auto& ponds = cd->profile->places<geo::places::Wildlife>().ponds; !ponds.empty()) { const geo::LatLon at0 = cd->proj ? cd->proj->origin : geo::LatLon{}; const geo::Projection proj(at0); const auto p = proj.toLocal(ponds[0].at); w.gift = [p, r = ponds[0].radius, n = ponds[0].times](double x, double z) { return std::hypot(x - p.x, z - p.z) < r ? n : 1.0; }; }
    fowl.reset(new fw::Fowl(std::move(w))); Ref<Shader> sh; sh.instantiate(); sh->set_code(FOWL_SHADER); fkinds.resize(fw::KINDS);
    for (size_t i = 0; i < fw::KINDS; i++) { const fw::Kind& k = fw::kinds()[i]; const std::vector<uint8_t> px = fw::paintOf(k); PackedByteArray d; d.resize((int64_t)px.size()); std::memcpy(d.ptrw(), px.data(), px.size()); Ref<Image> img = Image::create_from_data(256, 256, false, Image::FORMAT_RGBA8, d); img->generate_mipmaps();
      Ref<ShaderMaterial> mat; mat.instantiate(); mat->set_shader(sh); mat->set_shader_parameter("plume", ImageTexture::create_from_image(img)); mat->set_shader_parameter("headRest", Vector3(0, (float)k.neck, (float)k.headFwd));
      for (int l = 0; l < 2; l++) fowlMM(fkinds[i], l, fowlMesh(fw::meshOf(k, !l), mat), std::string(l ? "fowlfar_" : "fowl_") + k.key, !l); }
    fw::Mesh q; q.pos = {-1, 0, -1, 1, 0, -1, 1, 0, 1, -1, 0, 1}; q.nrm = {0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0}; q.uv = {0, 0, 1, 0, 1, 1, 0, 1}; q.col = {0, 0, 0, 1, 1, 0, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1}; q.idx = {0, 1, 2, 0, 2, 3};
    Ref<Shader> ws; ws.instantiate(); ws->set_code(FOWL_WAKE_SHADER); Ref<ShaderMaterial> wm; wm.instantiate(); wm->set_shader(ws); fowlMM(fwake, 0, fowlMesh(q, wm), "fowl_wake", false);
  }
  void drawFowl(double dt, double x, double z, double cx, double cz) {
    namespace fw = geo::fowl; const double v = dt > 1e-4 ? std::min(20.0, std::hypot(x - fpx, z - fpz) / dt) : 0; fpx = x; fpz = z; fowl->update(dt, x, z, v); for (FKind& k : fkinds) k.n[0] = k.n[1] = 0; fwake.n[0] = 0; const bool say = envOn("GP_BIRDPOS") && (fowlLog -= dt) < 0;
    fowl->each([&](const fw::Bird& b) { const double d = std::hypot(b.p.x - cx, b.p.z - cz); FKind& k = fkinds[(size_t)b.kind]; const int l = d > fw::NEAR_M * (b.kind == fw::DUCKLING ? .5 : 1) ? 1 : 0; if (k.n[l] >= FMOST) return; fw::instance(b, k.buf[l].ptrw() + (int64_t)k.n[l]++ * 16);
      if (say && d < 60) std::fprintf(stderr, "FOWLPOS %s act %d %.1f,%.1f,%.1f d=%.0f %s\n", fw::kinds()[(size_t)b.kind].key, b.act, b.p.x, b.p.y, b.p.z, d, b.ashore ? "ashore" : "afloat");
      if (d < 30 && !b.ashore && b.act != fw::FLY && fwake.n[0] < FMOST) { const double s = fw::kinds()[(size_t)b.kind].len * (b.p.speed > .08 ? 2.1 : 1.5), h = b.p.heading, c = std::cos(h), sn = std::sin(h), strong = b.act == fw::SLEEP ? .25 : b.act == fw::DABBLE ? 1 : b.p.speed > .08 ? 1 : .45; const float q[16] = {(float)(c * s), 0, (float)(sn * s), (float)b.p.x, 0, 1, 0, (float)(b.p.y + .012), (float)(-sn * s), 0, (float)(c * s), (float)b.p.z, (float)b.p.speed, (float)std::fmod(b.clock, 62.8), (float)(strong * (1 - d / 30)), 0}; std::copy(q, q + 16, fwake.buf[0].ptrw() + (int64_t)fwake.n[0]++ * 16); } });
    if (say) fowlLog = 2; const auto put = [](FKind& k, int l) { if (k.n[l]) k.mm[l]->set_buffer(k.buf[l]); k.mm[l]->set_visible_instance_count(k.n[l]); if (k.node[l]->is_visible() != (k.n[l] > 0)) k.node[l]->set_visible(k.n[l] > 0); }; for (FKind& k : fkinds) for (int l = 0; l < 2; l++) put(k, l); put(fwake, 0);
  }
  double atX = 0, atZ = 0, birdLog = 0, scareIn = 3;
  void drawBirds() {
    int shown = 0, built = 0;
    for (const auto& kv : birds->drawer().kinds()) {
      const br::Kind& k = kv.second;
      if (k.n == 0 && !bkinds.count(kv.first)) continue;
      auto it = bkinds.find(kv.first);
      if (it == bkinds.end()) { if (built >= 1) continue; const auto f = birdPre.find(kv.first); if (f == birdPre.end()) { if (birdPre.empty()) helping::start(), birdPre[kv.first] = std::async(std::launch::async, [spec = *k.spec] { const helping::End end; return birdOf(spec); }); continue; }
        if (!readyPre(f->second)) continue; const BirdPre pre = f->second.get(); birdPre.erase(f); built++; it = bkinds.emplace(kv.first, BKind()).first; makeKind(kv.first, k, it->second, pre); }
      BKind& b = it->second;
      if (b.cap < k.cap) {   // the drawer's cap doubled: more instances
        for (int l = 0; l < 2; l++) { b.smm[l]->set_instance_count(k.cap); b.smm[l]->set_visible_instance_count(0); b.sbuf[l].resize((int64_t)k.cap * 16); }
        for (int p = br::P_TAIL; p < br::P_COUNT; p++) { b.mm[p]->set_instance_count(k.cap); b.mm[p]->set_visible_instance_count(0); b.buf[p].resize((int64_t)k.cap * 16); }
        b.cap = k.cap;
      }
      drawSkins(k, b);
      for (int p = br::P_TAIL; p < br::P_COUNT; p++) {
        const bool leg = p >= br::P_LEG_L; int n = 0;
        if (k.n > 0) {
          float* o = b.buf[p].ptrw(); const float* m = k.mats[p].data();
          for (int i = 0; i < k.n; i++) {
            if (!leg && k.who[(size_t)i]->pose.open <= .05) continue;   // folded: the skin has wings and tail   // the Babylon row-vector matrix -> the MultiMesh's 3x4 rows, the tint as custom data
            const float* s = m + (size_t)i * 16; float* q = o + (int64_t)n++ * 16; rowsOf(s, q);
            q[12] = k.colors[(size_t)i * 4]; q[13] = k.colors[(size_t)i * 4 + 1]; q[14] = k.colors[(size_t)i * 4 + 2]; q[15] = 0;
          }
          if (n) b.mm[p]->set_buffer(b.buf[p]);
        }
        b.mm[p]->set_visible_instance_count(n);
        if (b.node[p]->is_visible() != (n > 0)) b.node[p]->set_visible(n > 0);
      }
      shown += k.n;
    }
    birdsShownV = shown; flocksV = (int)birds->liveCount();
  }

  void makeCritters() {
    const geo::LatLon origin = cd->proj ? cd->proj->origin : geo::LatLon{};
    critters.reset(new cr::Critters(birdCity(), cd->profile->nature.wildlife, cd->profile->places<geo::places::Wildlife>(), origin, envOn("GP_CRITTERSDENSE")));
    critters->drawR = gq::cfg().critterDraw; critters->maxDraw = gq::cfg().critterCap; critters->cellsPerUpdate = 1;   // one square decided a frame
    crittersMaxV = gq::cfg().critterCap;
    cshader.instantiate(); cshader->set_code(BIRD_SHADER);   // fur: the per-vertex coat times the animal's tint, as the birds' plumage
    cmat.instantiate(); cmat->set_shader(cshader);
    cmat->set_shader_parameter("night", (float)lk::state().NIGHT);
    { const geo::daylight::V3 s = lk::state().d.sun; cmat->set_shader_parameter("sunG", Vector3((float)s.x, (float)s.y, (float)-s.z)); }
  }
  /** one coat's twenty part meshes (built the first frame it is drawn: at most one a frame) */
  void makeCKind(const std::string& name, const cr::Kind& k, CKind& b, const cr::CritterGeometry& g) {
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
      if (it == ckinds.end()) { if (built >= 1) continue; const auto f = critPre.find(kv.first); if (f == critPre.end()) { if (critPre.empty()) helping::start(), critPre[kv.first] = std::async(std::launch::async, [spec = *k.spec] { const helping::End end; return cr::buildCritter(spec); }); continue; }
        if (!readyPre(f->second)) continue; const cr::CritterGeometry g = f->second.get(); critPre.erase(f); built++; it = ckinds.emplace(kv.first, CKind()).first; makeCKind(kv.first, k, it->second, g); }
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
    air.reset(new ac::Aircraft(*cd->profile, origin, [this](double x, double z) { return surfaceAt(x, z); }, busy, seed,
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
  Impl& m = *I; m.parent = parent; m.cd = cd; m.TILE = cd->TILE;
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
  if (m.wantBirds && !envOn("GP_NOFOWL")) { m.makeFowl(); m.fowlOn = true; }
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
  if (I->fowlOn && t.fowl) I->fland->tiles[{tx, tz}] = t.fowl;
  I->tiles[{tx, tz}] = std::move(t); I->keys[key] = {tx, tz};
}
void SkyLife::tileOut(long key) {
  const auto it = I->keys.find(key);
  if (it == I->keys.end()) return;
  if (I->fowlOn) I->fland->tiles.erase(it->second);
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
  if (m.fowlOn) m.drawFowl(dt, x, z, cam.have ? cam.x : x, cam.have ? cam.z : z);
  if (m.birds) {
    if (static const char* sc = std::getenv("GP_BIRDSCARE"); sc && (m.scareIn -= dt) < 0) { m.scareIn = std::atof(sc); for (const auto& kv : m.birds->drawer().kinds()) if (!kv.second.who.empty()) { const auto& p = kv.second.who[0]->pose; m.birds->scares.push_back({p.x + .5, p.z + .5, 6}); } }   // for pictures: every so many seconds something runs at them
    m.birds->update(dt, x, z); m.atX = cam.have ? cam.x : x; m.atZ = cam.have ? cam.z : z; m.drawBirds();
    if (envOn("GP_BIRDPOS") && (m.birdLog -= dt) < 0) { m.birdLog = 2;   // where the nearest of each kind stand, for pictures
      for (const auto& kv : m.birds->drawer().kinds()) { const br::Bird* w = nullptr; double best = 1e9; for (const br::Bird* b : kv.second.who) { const double d = std::hypot(b->pose.x - x, b->pose.z - z); if (d < best) best = d, w = b; } if (w) std::fprintf(stderr, "BIRDPOS %s n=%d x=%.2f y=%.2f z=%.2f dist=%.0f mode=%d heading=%.0f\n", kv.first.c_str(), kv.second.n, w->pose.x, w->pose.y, w->pose.z, best, (int)w->mode, w->pose.heading * 57.3); } }
  }
  if (m.critters) { m.critters->update(dt, x, z); m.drawCritters(); }
  m.updMax = std::max(m.updMax, nowMs() - t0);
  m.frames++;
}

int SkyLife::craftShown() const { return I->craftShownV; }
int SkyLife::craftMax() const { return I->craftMaxV; }
int SkyLife::birdsShown() const { return I->birdsShownV; }
int SkyLife::birdsMax() const { return I->birdsMaxV; }
void SkyLife::soundBirds(double x, double z, double r, std::vector<snd::BirdsNear>& out) const {
  if (!I->birds) return; for (const auto* f : I->birds->live()) { if (std::hypot(f->x - x, f->z - z) > r) continue; snd::BirdsNear b; b.name = f->spec->name; b.x = f->x; b.y = f->birds.empty() ? 0 : f->birds[0].pose.y; b.z = f->z; b.n = (int)f->birds.size(); b.id = (uint64_t)(uintptr_t)f; for (const auto& q : f->birds) b.flying += q.mode != geo::birds::Mode::Ground && q.mode != geo::birds::Mode::Perch; out.push_back(b); }
}
int SkyLife::flocksLive() const { return I->flocksV; }
int SkyLife::crittersShown() const { return I->crittersShownV; }
int SkyLife::crittersMax() const { return I->crittersMaxV; }
int SkyLife::critterGroupsLive() const { return I->cgroupsV; }
double SkyLife::updateMsMax() const { return I->updMax; }
double SkyLife::adoptMsMax() const { return I->adoptMax; }
}  // namespace cityport
