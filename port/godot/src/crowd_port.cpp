// crowd_port.cpp — see crowd_port.h. Mirrors src/render/crowd-baked.ts; `// crowd-baked.ts:N` tags the TS line each block follows.
#include "helping.hpp"
#include "tune.hpp"
#include "datafs_godot.h"
#include "crowd_port.h"
#include "dogs_port.h"
#include "cafe_diners.hpp"
#include "quality.h"
#include "look_port.h"
#include "cast_riding.hpp"
#include <godot_cpp/classes/importer_mesh.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <atomic>
#include <deque>
#include <mutex>
#include <thread>
#include <string>
#include <vector>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/geometry_instance3d.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "crowd_bake.h"
#include "avatarkit/crowd_baked.hpp"
#include "avatarkit/rider_view.hpp"
#include "tex_compress.h"
#include "city_bike.hpp"
#include "fpv_arms.hpp"
#include "food_port.h"
#ifdef __EMSCRIPTEN__
#include <atomic>
namespace eng { inline std::atomic<bool> streetUp{false}; }   // engine/src/render.hpp: the ride has begun
#endif

using namespace godot;

namespace cityport {
namespace {

// ---- tunables (crowd-baked.ts) ------------------------------------------------------------------------------------------------
constexpr double BAKE_SPEED = 1.35;       // :60 the pace the walk stride is baked at (the gaits' paces are crowd_bake / crowdPace)
constexpr int FRAMES = 32;                // :62 frames in one baked stride (the texture has FRAMES + 1 rows)
// :64 RANGE (how far away strangers are drawn at all) and :65 GROW (they grow in over the last stretch): parity 115 / 15, see quality.h
constexpr int BODIES = 10;                // tier.ts:120 desktop `bodies` (BODY_CAP = Infinity: the tier decides)
constexpr int CYCLISTS_AFTER[] = {1, 3};  // :228 the plan puts a cyclist after body 1 and body 3 (index 100 + i)
constexpr double MERGE_HAIR_ALPHA = 0.4;  // :119
constexpr bool MERGE_TWO_SIDED = true;    // :131
constexpr double WALKER_LIFT = 0.155;     // :520 a walker's feet are 0.155 under the kit's root
constexpr double CYCLE_LIFT = 0;          // :520 a bike's wheels stand on the root
constexpr bool SWAP_WINDING = false;      // TS-frame data under the root flip keeps its builder winding (city_port.cpp toArrayMesh); flip here if the bodies show inside out
constexpr double RIDER_SEED = 20261213;   // rider 0; the others follow it (setRider)
int riderPick = 0;
constexpr float BIKE_ROUGHNESS = 0.45f, BIKE_SPECULAR = 0.5f;   // rider.ts bikeSpecular 0.45 / power 48 as a PBR guess
constexpr int STRIDE = 20;                // floats per instance: transform 12, colour 4, custom 4
constexpr int CAP0 = 128;
const char* STAT_ENV = "GP_CROWDBOXES";   // =1: box placeholders only

// CrowdTint (crowd-baked.ts:718) + Babylon's bakedVertexAnimation include, as one Godot spatial shader.
// Mesh: UV = crowdUV (the hair cut's uv), CUSTOM0 = vertex colour (rgb) + part id (a), CUSTOM1 = bone indices, CUSTOM2 = bone weights.
// Instance: INSTANCE_CUSTOM = the packed skin / top / bottom / hair colours, COLOR = (frame offset, frames per second at this pace, the packed colour of the prop (chair, pram, board) or -1, 1).
const char* SHADER = R"(shader_type spatial;
#define NIGHTCUT 0.9   // tunable: share of the emissive lift removed at full night
render_mode cull_disabled, depth_draw_opaque;
uniform sampler2D bake : filter_nearest, repeat_disable;
uniform sampler2D hair_tex : filter_linear_mipmap, repeat_enable;
uniform float crowd_time = 0.0;          // BakedVertexAnimationManager.time
uniform float total_frames = 33.0;       // settings.y - settings.x + 1 (from 0 to FRAMES)
uniform float haircut = 0.0;             // CROWD_HAIRCUT
uniform float hair_alpha = 0.4;          // MERGE_HAIR_ALPHA
uniform vec3 lift = vec3(0.08, 0.075, 0.07);   // mat.emissiveColor
uniform float two_sided = 1.0;
uniform float night = 0.0;               // the day's lift is display-space grey: at night it is the whole look (pale, glowing), so it fades out
varying vec3 vCol;
varying vec2 vUV;
varying flat float vPart;
vec3 crowdUnpack(float p) { return vec3(mod(p, 256.0), mod(floor(p / 256.0), 256.0), floor(p / 65536.0)) / 255.0; }
mat4 readVAT(float bone, float frame) {   // readMatrixFromRawSamplerVAT
  int o = int(bone + 0.5) * 4;
  int f = int(frame);
  return mat4(texelFetch(bake, ivec2(o, f), 0), texelFetch(bake, ivec2(o + 1, f), 0), texelFetch(bake, ivec2(o + 2, f), 0), texelFetch(bake, ivec2(o + 3, f), 0));
}
void vertex() {
  // bakedVertexAnimation.js: frame from the manager's time, this instance's offset and speed
  float offsetFrame = COLOR.r, speed = COLOR.g;
  float time = crowd_time * speed / total_frames;
  float corr = time < 1.0 ? 0.0 : 1.0;
  float num = total_frames - corr;
  float fr = fract(time) * num;
  fr = mod(fr + offsetFrame, num);
  fr = floor(fr) + corr;
  vec4 B = CUSTOM1, W = CUSTOM2;
  mat4 M = readVAT(B.x, fr) * W.x;
  if (W.y > 0.0) M += readVAT(B.y, fr) * W.y;
  if (W.z > 0.0) M += readVAT(B.z, fr) * W.z;
  if (W.w > 0.0) M += readVAT(B.w, fr) * W.w;
  VERTEX = (M * vec4(VERTEX, 1.0)).xyz;
  NORMAL = normalize(mat3(M) * NORMAL);
  // CrowdTint CUSTOM_VERTEX_MAIN_END: the instance's colour for this vertex's part
  float part = CUSTOM0.a;
  float packed = part < 0.5 ? INSTANCE_CUSTOM.x : part < 1.5 ? INSTANCE_CUSTOM.y : part < 2.5 ? INSTANCE_CUSTOM.z : part < 3.5 ? INSTANCE_CUSTOM.w : 16777215.0;
  vCol = CUSTOM0.rgb * crowdUnpack(packed);
  if (part > 4.5) vCol = CUSTOM0.rgb * (COLOR.b < 0.0 ? crowdUnpack(INSTANCE_CUSTOM.y) * 0.5 + 0.1 : crowdUnpack(COLOR.b));   // crowd-baked.ts:541 a cyclist's frame: a darker take on the shirt; a chair's, a pram's or a board's own colour
  vPart = part;
  vUV = UV;
}
void fragment() {
  vec3 albedo = vCol;
  if (haircut > 0.5 && abs(vPart - 3.0) < 0.5) {
    vec4 h = texture(hair_tex, vec2(vUV.x, 1.0 - vUV.y));
    if (h.a < hair_alpha) discard;
    albedo *= h.rgb;
  }
  // the kit's colours are display (sRGB) values: Godot's ALBEDO is linear (bjs-common.gdshaderinc bjs_lin), else the crowd reads pale
  vec3 a = clamp(albedo, 0.0, 1.0);
  vec3 lin = a * (a * (a * 0.305306011 + 0.682171111) + 0.012522878);
  ALBEDO = lin;
  ROUGHNESS = 0.85;
  SPECULAR = 0.1;
  // the lift is a display-space grey added to the colour: in linear terms the difference it makes to this colour
  vec3 b = clamp(a + lift, 0.0, 1.0);
  EMISSION = (b * (b * (b * 0.305306011 + 0.682171111) + 0.012522878) - lin) * (1.0 - NIGHTCUT * night);
})";

// the rider (rider.ts): the kit's own meshes with their textures, posed by the crank angle between two baked frames; in first person the arms alone, forward of clip_z
const char* RIDER_SHADER = R"(shader_type spatial;
#define NIGHTCUT 0.9
render_mode cull_disabled, depth_draw_opaque;
uniform sampler2D bake : filter_nearest, repeat_disable;
uniform sampler2D tex : filter_linear_mipmap_anisotropic, repeat_enable;
uniform float frame = 0.0;        // 0..32 round the crank
uniform float clip_z = -100.0;    // rider.ts FPV_CLIP_Z
uniform float cut = 0.0;
uniform float rough = 0.8;
uniform vec3 tint = vec3(1.0);    // linear
uniform vec3 lift = vec3(0.05, 0.047, 0.044);   // the shade's floor, as the street crowd's (display space)
uniform float night = 0.0;
varying float vZ;
varying vec3 vTone;
vec3 toLin(vec3 a) { return a * (a * (a * 0.305306011 + 0.682171111) + 0.012522878); }
mat4 readVAT(float bone, float f) {
  int o = int(bone + 0.5) * 4, a = int(f); float k = f - float(a);
  mat4 A = mat4(texelFetch(bake, ivec2(o, a), 0), texelFetch(bake, ivec2(o + 1, a), 0), texelFetch(bake, ivec2(o + 2, a), 0), texelFetch(bake, ivec2(o + 3, a), 0)); a = min(a + 1, 32);
  mat4 B = mat4(texelFetch(bake, ivec2(o, a), 0), texelFetch(bake, ivec2(o + 1, a), 0), texelFetch(bake, ivec2(o + 2, a), 0), texelFetch(bake, ivec2(o + 3, a), 0));
  return A * (1.0 - k) + B * k;
}
void vertex() {
  vec4 B = CUSTOM1, W = CUSTOM2;
  mat4 M = readVAT(B.x, frame) * W.x;
  if (W.y > 0.0) M += readVAT(B.y, frame) * W.y;
  if (W.z > 0.0) M += readVAT(B.z, frame) * W.z;
  if (W.w > 0.0) M += readVAT(B.w, frame) * W.w;
  VERTEX = (M * vec4(VERTEX, 1.0)).xyz;
  NORMAL = normalize(mat3(M) * NORMAL);
  vZ = VERTEX.z; vTone = CUSTOM0.rgb;
}
void fragment() {
  if (vZ < clip_z) discard;
  vec4 t = texture(tex, vec2(UV.x, 1.0 - UV.y));
  if (t.a < cut) discard;
  vec3 lin = max(toLin(t.rgb) * tint * vTone, vec3(0.0)); lin *= min(1.0, 0.8 / max(max(lin.r, lin.g), max(lin.b, 0.001)));   // (a bright colour is dimmed whole, never clipped: a clipped red took no lift below and pale skin went blue in the shade)
  ALBEDO = lin; ROUGHNESS = rough; SPECULAR = 0.35;
  vec3 b = pow(lin, vec3(1.0 / 2.2)) + lift;
  EMISSION = max(toLin(b) - lin, vec3(0.0)) * (1.0 - NIGHTCUT * night);
})";

double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
double hexByte(const std::string& h, size_t o) { return (double)std::strtol(h.substr(o, 2).c_str(), nullptr, 16) / 255.0; }
// crowd-baked.ts:655 packRgb of a "#rrggbb" (sim/crowd.ts:189 rgb(hex))
float packHex(const std::string& h) {
  auto q = [](double x) { return std::round(std::min(1.0, std::max(0.0, x)) * 255.0); };
  if (h.size() < 7) return 16777215.f;
  return (float)(q(hexByte(h, 1)) + 256 * q(hexByte(h, 3)) + 65536 * q(hexByte(h, 5)));
}

enum { G_WALK = 0, G_RUN = 1, G_CYCLE = 2, G_CHAIR = 3, G_PRAM = 4, G_SKATE = 5 };
constexpr double SKATE_YAW = 1.5707963267948966;   // crowd-baked.ts:90 side-on to the way it rolls
// crowd-baked.ts:84, :93, :103 pram bodies and hoods, decks, wheelchair frames
constexpr double PRAM_COLOURS[8][3] = {{0.1, 0.12, 0.22}, {0.07, 0.07, 0.08}, {0.2, 0.2, 0.22}, {0.45, 0.46, 0.48}, {0.3, 0.33, 0.24}, {0.62, 0.5, 0.35}, {0.4, 0.1, 0.14}, {0.45, 0.58, 0.72}};
constexpr double DECK_COLOURS[6][3] = {{0.78, 0.62, 0.42}, {0.08, 0.08, 0.08}, {0.7, 0.12, 0.1}, {0.12, 0.35, 0.6}, {0.9, 0.75, 0.15}, {0.2, 0.5, 0.3}};
constexpr double CHAIR_FRAMES[8][3] = {{0.08, 0.08, 0.09}, {0.08, 0.08, 0.09}, {0.7, 0.71, 0.73}, {0.7, 0.71, 0.73}, {0.3, 0.31, 0.33}, {0.1, 0.25, 0.6}, {0.6, 0.08, 0.1}, {0.35, 0.15, 0.5}};

}  // namespace

void setRider(int k) { riderPick = ((k % RIDERS) + RIDERS) % RIDERS; }
int riderPicked() { return riderPick; }
const char* crowdShaderCode() { return SHADER; }   // entertainers_port.cpp draws its bodies with the same skinning shader

namespace {
// ---- the café diners (cafe-diners.ts) --------------------------------------------------------------------------------------------
constexpr double RIDE_RANGE = 120;   // two-wheelers.ts:34 RANGE (tunable): machines (and their riders) further from the eye are not drawn
constexpr int RIDE_CAP = 32;         // the riders' instance buffer at first (grown by powers of two)
constexpr double DINER_REPICK = geo::cafe_diners::REPICK;    // cafe-diners.ts:33 REPICK: the set is re-picked when the eye has moved this far
// cafe-diners.ts:37..50 the per-seat choices (colours, variant, root) are geo/cafe_diners.hpp, golden-checked (cafe_diners_test)
float packRgbF(const double* c) {
  auto q = [](double x) { return std::round(std::min(1.0, std::max(0.0, x)) * 255.0); };
  return (float)(q(c[0]) + 256 * q(c[1]) + 65536 * q(c[2]));
}

}  // namespace

TUNE(double, LAMP_GLOW, 5); TUNE(double, TAIL_GLOW, 0.35); TUNE(double, LAMP_HAZE_GLOW, 0.5); TUNE(double, TAIL_HAZE_GLOW, 0.35);   // how bright the lenses of the bike's lamps are (red much over 0.5 is drawn pale), and the haze round them
TUNE(double, LIGHT_HAZE, 0.16);   // metres: the haze round the bike's front lamp (the red one: 0.7 of it)
struct CrowdFleet::Impl {
  struct Variant {
    int index = 0, gait = G_WALK;
    double fps = 0, pace = BAKE_SPEED;
    Ref<ArrayMesh> mesh;
    Ref<ShaderMaterial> mat;
    Ref<MultiMesh> mm;
    MultiMeshInstance3D* node = nullptr;
    PackedFloat32Array buf;
    int cap = 0, n = 0, over = 0;
    long tris = 0;
    int pose = -1;                 // a two-wheeler rider: its ride pose (0 stand, 1 seat, 2 moto)
    geo::twowheel::Fit fit;        // ... and its measured fit
    double lift = 0;   // a seated diner: the root's height over the seat so the bake's lowest point is the seat (cafe-diners.ts lift); a wheelchair user or a skater: over the ground
  };
  Node3D* parent = nullptr;
  Node3D* riderNode = nullptr;
  geo::ProfilePtr place; bool boxes = false;
  std::unique_ptr<DogsPort> dogs;          // dog-walks.ts: the dogs on leads beside the walkers drawn here (dogs_port.cpp)
  Ref<Shader> shader;
  std::map<std::string, Ref<Texture2D>> hairTex;
  Ref<Texture2D> white;
  std::vector<Variant> variants;          // crowd-baked.ts:166 `variants`, in the order built
  std::vector<std::pair<int, bool>> plan; // bodies to build: (index, cycle), in the TS plan's order
  size_t planAt = 0;
  bool riderTried = false;
  // the bakes (pure C++, no Godot types) run on one worker thread, rider first then the plan; begin() adopts one finished body a frame on the main thread
  std::mutex hairMu; struct Done { bool rider = false, diner = false, ride = false; CrowdBody b; std::vector<Ref<Image>> pictures; Ref<ArrayMesh> mesh; Ref<Texture2D> bake; };   // pictures: the rider's, read there too
  int dinerBodies = 0, rideBodies = 0;
  std::vector<Variant> rvars;             // two-wheelers.ts `variants`: the riders' bodies, in the order built (stand, seat, moto, `rideBodies` each)
  int rDrawn = 0, rDrawnMax = 0;
  std::vector<Variant> dvars;             // cafe-diners.ts `variants`: the seated bodies (their own list: begin() zeroes the street crowd's each frame, the diners refill only when the seats or the eye change)
  std::map<long, std::vector<gp::DinerSeat>> seatsByTile;
  bool dDirty = false; bool dHaveAt = false; double dAtX = 0, dAtZ = 0; int dPlaced = 0, dDrawn = 0;
  std::mutex mu; std::deque<Done> done; std::thread worker; std::atomic<bool> stop{false}, cast{false}; size_t workerSent = 0; bool rAway = false; double rEye[3] = {};
  void startWorker() {
    const bool wantRider = riderNode != nullptr;
    const std::vector<std::pair<int, bool>> pl = plan;
    const int nd = dinerBodies, nr = rideBodies; const bool rolling = gq::cfg().crowdExtras;
    helping::start(); worker = std::thread([this, wantRider, pl, nd, nr, rolling]() { const helping::End end;
      if (wantRider && !stop.load()) { Done d; d.rider = true; d.b = bakeRiderBody(RIDER_SEED + riderPick, !gq::cfg().mobile); for (const RiderPart& p : d.b.parts) d.pictures.push_back(p.texture.empty() ? Ref<Image>() : tc::load(p.texture)); std::lock_guard<std::mutex> g(mu); done.push_back(std::move(d)); }
#ifdef __EMSCRIPTEN__
      for (int n = 0, late = 0; n < 2400 && late < 600 && !stop.load() && !cast.load(); n++) { std::this_thread::sleep_for(std::chrono::milliseconds(50)); if (eng::streetUp) late++; }   // the browser fetches the parts of these bodies only if the cast does not come within 30 s of the ride's start
#endif
      for (int pose = 0, i = 0; pose < 3 && nr > 0; pose++)   // two-wheelers.ts:128 the riders' bodies, pose by pose, right after the rider's own: the machines wait for their fits
        for (int k = 0; k < nr; k++, i++) {
          if (stop.load() || cast.load()) return;   // people
          Done d; d.ride = true; d.b = bakeRideBody(i, pose);
          prep(d); std::lock_guard<std::mutex> g(mu); done.push_back(std::move(d));
        }
      for (const auto& [i, cyc] : pl) {
        if (stop.load() || cast.load()) return;
        Done d; d.b = bakeCrowdBody(i, cyc);
        prep(d); std::lock_guard<std::mutex> g(mu); done.push_back(std::move(d));
      }
      for (const int g : {G_PRAM, G_SKATE, G_CHAIR}) for (int i = 0; i < ROLLING_BODIES && rolling; i++) {   // :226..252, after the walkers: they are rare
        if (stop.load() || cast.load()) return;
        Done d; d.b = bakeRolling(i, g);
        prep(d); std::lock_guard<std::mutex> l(mu); done.push_back(std::move(d));
      }
      for (int i = 0; i < nd; i++) {   // cafe-diners.ts:76 build(): after the street crowd has built its own, one body at a time
        if (stop.load() || cast.load()) return;
        Done d; d.diner = true; d.b = bakeDinerBody(i);
        prep(d); std::lock_guard<std::mutex> g(mu); done.push_back(std::move(d));
      }
    });
  }
  // the rider's body: one mesh per part of the kit's, two baked poses (the ordinary one, first person)
  struct RiderBody { std::vector<MeshInstance3D*> nodes; std::vector<Ref<ShaderMaterial>> mats; std::vector<bool> face; Ref<Texture2D> bake, fpvBake, standBake; double standFps = 0; bool standing = false; std::vector<std::array<double, 3>> eyes; bool first = false, faceOn = true; } rb;
  bool riderOk = false;
  bool adoptRider(const CrowdBody& b, const std::vector<Ref<Image>>& pictures) {
    if (!b.ok || b.parts.empty()) return false;
    Ref<Shader> sh; sh.instantiate(); sh->set_code(RIDER_SHADER); rb.bake = bakeTexture(b.bake); rb.fpvBake = bakeTexture(b.fpvBake); if (!b.standBake.empty()) { rb.standBake = bakeTexture(b.standBake); rb.standFps = b.standFps; } rb.eyes = b.eyes;
    const uint64_t f = Mesh::ARRAY_CUSTOM_RGBA_FLOAT, flags = (f << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT) | (f << Mesh::ARRAY_FORMAT_CUSTOM1_SHIFT) | (f << Mesh::ARRAY_FORMAT_CUSTOM2_SHIFT);
    for (size_t k = 0; k < b.parts.size(); k++) {
      const RiderPart& p = b.parts[k]; Ref<ArrayMesh> am; am.instantiate(); am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, bodyArrays(p.positions, p.normals, p.uvs, p.colours, p.boneIndices, p.boneWeights, p.indices), Array(), Dictionary(), flags);
      Ref<ShaderMaterial> m; m.instantiate(); m->set_shader(sh); m->set_shader_parameter("bake", rb.bake); m->set_shader_parameter("tint", Vector3(p.tint[0], p.tint[1], p.tint[2])); m->set_shader_parameter("rough", p.roughness);
      const Ref<Image> im = k < pictures.size() ? pictures[k] : Ref<Image>(); const bool have = im.is_valid() && !im->is_empty();
      if (!have && !p.texture.empty()) UtilityFunctions::printerr(String("CrowdFleet: the rider's texture was not read: ") + p.texture.c_str());
      m->set_shader_parameter("tex", have ? Ref<Texture2D>(ImageTexture::create_from_image(im)) : white); m->set_shader_parameter("cut", have ? p.cut : 0.f); m->set_shader_parameter("night", (float)lk::state().NIGHT);
      am->surface_set_material(0, m); MeshInstance3D* mi = memnew(MeshInstance3D); mi->set_name(String("rider_") + p.kind.c_str()); mi->set_mesh(am); mi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
      mi->set_custom_aabb(AABB(Vector3(-2, -1, -2), Vector3(4, 4, 4))); riderNode->add_child(mi); rb.nodes.push_back(mi); rb.mats.push_back(m); rb.face.push_back(p.face); trisAll += (long)p.indices.size() / 3;
    }
    return true;
  }

  double time = 0, dt = 0, rx = 0, rz = 0, buildMs = 0;
  // the rider's bike (rider.ts: bike.update(crank, speed * dt) + bike.steer(steer)): Node3D per moving part, bike_model from crowd_bake
  struct KitBike { bool ok = false; Node3D* n[7] = {}; BikeModel model; double wheelAngle = 0; } bk;
  // the bike's own lights: a white lamp on the bar, a red one under the saddle: a little box, its lens, and the haze round it seen from in front of the lens
  std::vector<Ref<ShaderMaterial>> bikeLights; float bikeLit = -1;
  void bikeLight(Node3D* on, const float at[3], bool front, bool bare = false) {
    static const char* LENS = R"(shader_type spatial;
render_mode unshaded, cull_disabled;
uniform float lit = 0.0; uniform float glow = 5.0;
void fragment() { ALBEDO = COLOR.rgb * (COLOR.a > 0.5 ? mix(0.35, glow, lit) : 1.0); }
)";
    static const char* HAZE = R"(shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, depth_draw_never, fog_disabled;
uniform float lit = 0.0; uniform float glow = 0.5;
varying float face;
void vertex() { vec3 n = (MODELVIEW_MATRIX * vec4(NORMAL, 0.0)).xyz, v = (MODELVIEW_MATRIX * vec4(VERTEX, 1.0)).xyz; face = max(-dot(normalize(n), normalize(v)), 0.0); }
void fragment() { float r = clamp(1.0 - length(UV * 2.0 - 1.0), 0.0, 1.0); ALBEDO = COLOR.rgb * (r * r * r * face * glow * lit); }
)";
    const float d = front ? 1.f : -1.f, hw = front ? 0.022f : 0.021f, hh = front ? 0.022f : 0.032f, dz = front ? 0.03f : 0.012f, R = front ? (float)LIGHT_HAZE : (float)LIGHT_HAZE * 0.7f; const Color lens = front ? Color(1.f, 0.93f, 0.80f, 1.f) : Color(1.f, 0.04f, 0.02f, 1.f), box(0.02f, 0.02f, 0.022f, 0.f);
    for (int k = bare ? 1 : 0; k < 2; k++) {      // (bare: the bicycle has lamps of its own, only their glow is wanted)
      PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U; PackedInt32Array I;
      auto quad = [&](Vector3 c, Vector3 u, Vector3 v, Vector3 n, Color col) { const int b = (int)P.size(); for (int i = 0; i < 4; i++) { const float a = i == 1 || i == 2 ? 1.f : -1.f, e = i > 1 ? 1.f : -1.f; P.push_back(c + u * a + v * e); N.push_back(n); C.push_back(col); U.push_back(Vector2(a * 0.5f + 0.5f, e * 0.5f + 0.5f)); } for (int q : {0, 1, 2, 0, 2, 3}) I.push_back(b + q); };
      const Vector3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
      if (!k) { quad(Z * (dz * d), X * hw, Y * hh, Z * d, box); quad(Z * (-dz * d), X * hw, Y * hh, Z * -d, box); for (float s : {-1.f, 1.f}) { quad(X * (hw * s), Z * dz, Y * hh, X * s, box); quad(Y * (hh * s), X * hw, Z * dz, Y * s, box); } quad(Z * ((dz + 0.002f) * d), X * (hw * 0.86f), Y * (hh * 0.86f), Z * d, lens); }
      else quad(Z * ((dz + 0.02f) * d), X * R, Y * R, Z * d, lens);
      Array arr; arr.resize(Mesh::ARRAY_MAX); arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_TEX_UV] = U; arr[Mesh::ARRAY_INDEX] = I;
      Ref<ArrayMesh> am; am.instantiate(); am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr); Ref<Shader> sh; sh.instantiate(); sh->set_code(String(k ? HAZE : LENS)); Ref<ShaderMaterial> mt; mt.instantiate(); mt->set_shader(sh); mt->set_shader_parameter("lit", 0.f); mt->set_shader_parameter("glow", (float)(k ? (front ? LAMP_HAZE_GLOW : TAIL_HAZE_GLOW) : front ? LAMP_GLOW : TAIL_GLOW)); am->surface_set_material(0, mt); bikeLights.push_back(mt);
      MeshInstance3D* mi = memnew(MeshInstance3D); mi->set_name(k ? "bikeHaze" : "bikeLamp"); mi->set_mesh(am); mi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); mi->set_position(Vector3(at[0], at[1], at[2])); on->add_child(mi);
    }
  }
  /** the hire bicycle of the city (geo/city_bike.hpp), at a rider's size */
  static BikeModel cityBike(const geo::Profile& place, double size, bool imperial) {
    namespace cb = geo::citybike; const auto P = cb::build(cb::look(place.bike, imperial)); const auto& B = geo::cast::bicycle(); const float k = (float)size; BikeModel m; m.ownLamps = true; m.wheelRadius = B.wheel * size;
    for (int n = 0; n < 7; n++) { BikePart b; b.node = n; b.positions = P[(size_t)n].pos; for (float& v : b.positions) v *= k; b.normals = P[(size_t)n].nor; b.colours = P[(size_t)n].col; b.uvs = P[(size_t)n].uv; b.indices = P[(size_t)n].idx; m.parts.push_back(std::move(b)); }
    const float at[7][3] = {{0, 0, 0}, {0, 0, 0}, {0, B.wheel, B.rear}, {0, B.wheel, B.front}, {0, B.bb.y, B.bb.z}, {-B.pedalX, -B.crank, 0}, {B.pedalX, B.crank, 0}}; for (int n = 0; n < 7; n++) for (int e = 0; e < 3; e++) m.pos[n][e] = at[n][e] * k;
    const geo::cast::Vec h = cb::onAxis(.62f); for (auto [d, v, s] : {std::tuple{m.steerPivot, h, k}, std::tuple{m.steerAxis, cb::AXIS, 1.f}, std::tuple{m.lampAt, cb::LAMP_AT, k}, std::tuple{m.tailAt, cb::TAIL_AT, k}}) { d[0] = v.x * s; d[1] = v.y * s; d[2] = v.z * s; } m.ok = true; return m;
  }
  void buildBike(const BikeModel& bm) {
    bk.model = bm;
    Node3D* root = memnew(Node3D); root->set_name("kitBike"); riderNode->add_child(root);
    bk.n[0] = root;
    static const char* NAMES[7] = {"root", "steer", "rearWheel", "frontWheel", "crank", "pedalL", "pedalR"};
    for (int i = 1; i < 7; i++) {
      bk.n[i] = memnew(Node3D); bk.n[i]->set_name(NAMES[i]);
      bk.n[bm.parent[i]]->add_child(bk.n[i]);
      bk.n[i]->set_position(Vector3(bm.pos[i][0], bm.pos[i][1], bm.pos[i][2]));
    }
    Ref<StandardMaterial3D> mat; mat.instantiate();
    mat->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
    mat->set_flag(BaseMaterial3D::FLAG_SRGB_VERTEX_COLOR, true);   // the kit's colours are display (sRGB) values
    mat->set_cull_mode(BaseMaterial3D::CULL_DISABLED);   // the rider's parent is a handedness flip (city_port.cpp), as for the body
    mat->set_roughness(BIKE_ROUGHNESS); mat->set_metallic(0.f); mat->set_specular(BIKE_SPECULAR);
    Ref<ShaderMaterial> lacquer; if (bm.ownLamps) if (Ref<Shader> sh = ResourceLoader::get_singleton()->load("res://shaders/port/city-bike.gdshader"); sh.is_valid()) { lacquer.instantiate(); lacquer->set_shader(sh); }
    for (const BikePart& p : bm.parts) {
      const int64_t nv = (int64_t)p.positions.size() / 3;
      PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I;
      P.resize(nv); N.resize(nv); C.resize(nv); I.resize((int64_t)p.indices.size());
      for (int64_t i = 0; i < nv; i++) {
        P.set(i, Vector3(p.positions[i * 3], p.positions[i * 3 + 1], p.positions[i * 3 + 2]));
        N.set(i, Vector3(p.normals[i * 3], p.normals[i * 3 + 1], p.normals[i * 3 + 2]));
        C.set(i, lacquer.is_valid() ? Color(p.colours[i * 4], p.colours[i * 4 + 1], p.colours[i * 4 + 2], p.colours[i * 4 + 3]) : bm.ownLamps ? Color(p.colours[i * 4 + 1], p.colours[i * 4 + 2], p.colours[i * 4 + 3], 1.f) : Color(p.colours[i * 4], p.colours[i * 4 + 1], p.colours[i * 4 + 2], 1.f));
      }
      PackedVector2Array U; if (lacquer.is_valid()) { U.resize(nv); for (int64_t i = 0; i < nv; i++) U.set(i, Vector2(p.uvs[i * 2], p.uvs[i * 2 + 1])); }
      int32_t* ix = I.ptrw();
      for (size_t t = 0; t < p.indices.size(); t++) ix[t] = (int32_t)p.indices[t];
      Array arr; arr.resize(Mesh::ARRAY_MAX);
      arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_COLOR] = C; if (U.size()) arr[Mesh::ARRAY_TEX_UV] = U; arr[Mesh::ARRAY_INDEX] = I;
      Ref<ArrayMesh> am; am.instantiate();
      am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr);
      if (lacquer.is_valid()) { static const float LIFT[7] = {-1, -1, .42f, .42f, .40f, .3f, .3f}; Ref<ShaderMaterial> own; own.instantiate(); own->set_shader(lacquer->get_shader()); own->set_shader_parameter("lift", LIFT[p.node]); own->set_shader_parameter("front", rb.first ? 1.f : 0.f); bikeMats.push_back(own); am->surface_set_material(0, own); } else am->surface_set_material(0, mat);
      MeshInstance3D* mi = memnew(MeshInstance3D); mi->set_mesh(am);
      mi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_ON);
      bk.n[p.node]->add_child(mi);
    }
    bikeLight(bk.n[1], bm.lampAt, true, bm.ownLamps); bikeLight(bk.n[0], bm.tailAt, false, bm.ownLamps); bk.ok = true;
  }
  std::vector<Ref<ShaderMaterial>> bikeMats; int bikeShows = -1;
  int unitsAsked = -1; double bikeSize = 1;   // the console: -1 miles or kilometres as the city has them, 0 km/h, 1 mph (the player's setting)
  bool miles() const { return unitsAsked < 0 ? place->locale.imperial : unitsAsked > 0; }
  /** the player's bicycle, in place of the one that stands there (its first, or one with the other unit on its console) */
  void changeBike() {
    Node3D* old = bk.n[0]; riderNode->remove_child(old); memdelete(old); food.lost(); bikeMats.clear(); bikeShows = -1;
    for (auto& a : arm) a = nullptr;
    bikeLights.clear(); bikeLit = -1;
    const auto& b = geo::cast::bicycle();
    const CastBikeFit f{b.bb.y, b.crank, b.pedalX, b.saddle.y, b.saddle.z, b.grip.x, b.grip.y, b.grip.z, b.wheel, b.rear, b.front};
    buildBike(std::getenv("GP_OLDBIKE") ? castBike(f, bikeSize, true) : cityBike(*place, bikeSize, miles()));
    if (rb.first) bk.n[0]->set_position(Vector3(0, 0, (float)geo::avatarkit::FPV_SHIFT));
    if (rb.standing) bk.n[0]->set_visible(false);
  }
  foodport::Food food; std::string foodItem, foodEmoji; bool foodIn = false;      // the order in the basket
  Node3D* arm[5] = {}; Ref<ShaderMaterial> armMat;      // his hands, the sleeves' lower parts, their upper parts
  void armPart(int n, const geo::citybike::Part& p, Node3D* on, float k) {
    const int64_t nv = (int64_t)p.pos.size() / 3; PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U; PackedInt32Array ix; P.resize(nv); N.resize(nv); C.resize(nv); U.resize(nv); ix.resize((int64_t)p.idx.size()); int32_t* w = ix.ptrw(); for (size_t i = 0; i < p.idx.size(); i++) w[i] = (int32_t)p.idx[i];
    for (int64_t i = 0; i < nv; i++) { P.set(i, Vector3(p.pos[i * 3], p.pos[i * 3 + 1], p.pos[i * 3 + 2]) * k); N.set(i, Vector3(p.nor[i * 3], p.nor[i * 3 + 1], p.nor[i * 3 + 2])); C.set(i, Color(p.col[i * 4], p.col[i * 4 + 1], p.col[i * 4 + 2], p.col[i * 4 + 3])); U.set(i, Vector2(p.uv[i * 2], p.uv[i * 2 + 1])); }
    Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_INDEX] = ix; Ref<ArrayMesh> am; am.instantiate(); am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); am->surface_set_material(0, armMat);
    MeshInstance3D* mi = memnew(MeshInstance3D); mi->set_mesh(am); mi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_ON); arm[n] = memnew(Node3D); arm[n]->add_child(mi); on->add_child(arm[n]);
  }
  void buildArms(const float skin[3], const float cloth[3], float k) {
    auto hex = [](const float* c) { uint32_t o = 0; for (int e = 0; e < 3; e++) o = o << 8 | (uint32_t)std::lround(255 * std::pow(std::clamp(c[e], 0.f, 1.f), 1 / 2.2f)); return o; }; const uint32_t s = hex(skin), c = hex(cloth); Ref<Shader> sh = ResourceLoader::get_singleton()->load("res://shaders/port/city-bike.gdshader"); if (sh.is_null()) return;
    armMat.instantiate(); armMat->set_shader(sh); armMat->set_shader_parameter("lift", 1.f); armMat->set_shader_parameter("front", 1.f); armPart(0, geo::fpv::hands(s), bk.n[1], k); const auto low = geo::fpv::forearm(s, c), up = geo::fpv::upper(c); for (int i = 0; i < 2; i++) { armPart(1 + i, low, bk.n[0], k); armPart(3 + i, up, bk.n[0], k); }
  }
  // bike.ts:157 update(crank, distance) and :171 steer(angle), on the nodes
  void animateBike(double crank, double distance, double steer) {
    const BikeModel& bm = bk.model;
    bk.wheelAngle = std::fmod(bk.wheelAngle + distance / bm.wheelRadius, 2 * 3.14159265358979323846);
    const Vector3 X(1, 0, 0), pivot(bm.steerPivot[0], bm.steerPivot[1], bm.steerPivot[2]);
    Vector3 axis(bm.steerAxis[0], bm.steerAxis[1], bm.steerAxis[2]); axis.normalize();
    const Basis sb(axis, (float)steer);
    bk.n[1]->set_transform(Transform3D(sb, pivot - sb.xform(pivot)));   // about the head tube's own axis, through its top
    const Basis wb(X, (float)bk.wheelAngle);
    bk.n[2]->set_basis(wb); bk.n[3]->set_basis(wb);
    bk.n[4]->set_basis(Basis(X, (float)crank));
    const Basis pb(X, (float)-crank);
    bk.n[5]->set_basis(pb); bk.n[6]->set_basis(pb);
  }
  int drawn = 0, drawnMax = 0;
  long trisAll = 0;
  void updateDiners(); bool dAway = false;   // (dAway: people)

  Ref<Texture2D> bakeTexture(const std::vector<float>& bake) {   // BakedVertexAnimationManager.texture: RGBA32F, 88 x 33
    const int w = (int)(bake.size() / (FRAMES + 1) / 4), h = FRAMES + 1;
    PackedByteArray bytes; bytes.resize((int64_t)bake.size() * 4);
    std::memcpy(bytes.ptrw(), bake.data(), bake.size() * 4);
    Ref<Image> img = Image::create_from_data(w, h, false, Image::FORMAT_RGBAF, bytes);
    return ImageTexture::create_from_image(img);
  }
  Ref<Texture2D> hairTexture(const std::string& path) {
    if (path.empty()) return Ref<Texture2D>(); std::lock_guard<std::mutex> hairLock(hairMu);
    auto it = hairTex.find(path);
    if (it != hairTex.end()) return it->second;
    Ref<Texture2D> t;
    Ref<Image> img = gp::dfImage(path);  // (pack or loose file)
    if (img.is_valid() && !img->is_empty()) { img->convert(Image::FORMAT_RGBA8); img->generate_mipmaps(); t = ImageTexture::create_from_image(img); }
    else UtilityFunctions::printerr(String("CrowdFleet: hair texture not read: ") + path.c_str());
    hairTex[path] = t;
    return t;
  }
  static Array bodyArrays(const std::vector<float>& pos, const std::vector<float>& nor, const std::vector<float>& uv, const std::vector<float>& col, const std::vector<float>& bones, const std::vector<float>& weights, const std::vector<uint32_t>& idx) {
    const int64_t n = (int64_t)pos.size() / 3;
    PackedVector3Array P, N; PackedVector2Array U; PackedFloat32Array C0, C1, C2; PackedInt32Array I;
    P.resize(n); N.resize(n); U.resize(n); C0.resize(n * 4); C1.resize(n * 4); C2.resize(n * 4); I.resize((int64_t)idx.size());
    for (int64_t i = 0; i < n; i++) {
      P.set(i, Vector3(pos[i * 3], pos[i * 3 + 1], pos[i * 3 + 2]));
      N.set(i, Vector3(nor[i * 3], nor[i * 3 + 1], nor[i * 3 + 2]));
      U.set(i, Vector2(uv[i * 2], uv[i * 2 + 1]));
    }
    std::memcpy(C0.ptrw(), col.data(), (size_t)n * 16);
    std::memcpy(C1.ptrw(), bones.data(), (size_t)n * 16);
    std::memcpy(C2.ptrw(), weights.data(), (size_t)n * 16);
    int32_t* ix = I.ptrw();
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
      ix[t] = (int32_t)idx[t];
      ix[t + 1] = (int32_t)idx[SWAP_WINDING ? t + 2 : t + 1];
      ix[t + 2] = (int32_t)idx[SWAP_WINDING ? t + 1 : t + 2];
    }
    Array arr; arr.resize(Mesh::ARRAY_MAX);
    arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_TEX_UV] = U;
    arr[Mesh::ARRAY_CUSTOM0] = C0; arr[Mesh::ARRAY_CUSTOM1] = C1; arr[Mesh::ARRAY_CUSTOM2] = C2; arr[Mesh::ARRAY_INDEX] = I;
    return arr;
  }
  // one body into a Variant: the ArrayMesh, the bake texture, the material, the MultiMesh (cap instances)
  /** a body's mesh with its levels (any thread) */
  static Ref<ArrayMesh> meshOf(const CrowdBody& b) {
    Ref<ArrayMesh> mesh;
    const Array arr = bodyArrays(b.positions, b.normals, b.uvs, b.colours, b.boneIndices, b.boneWeights, b.indices);
    const uint64_t f = Mesh::ARRAY_CUSTOM_RGBA_FLOAT;
    const uint64_t flags = (f << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT) | (f << Mesh::ARRAY_FORMAT_CUSTOM1_SHIFT) | (f << Mesh::ARRAY_FORMAT_CUSTOM2_SHIFT);
    mesh.instantiate();
    if (gq::cfg().crowdLod && b.indices.size() / 3 >= 600) {   // mobile: simplified index buffers share the vertices (the bake texture still reads bone ids per vertex)
      Ref<ImporterMesh> im; im.instantiate();
      im->add_surface(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), Ref<Material>(), "", flags);
      im->generate_lods(60, 25, Array());
      Ref<ArrayMesh> lm = im->get_mesh();
      if (lm.is_valid() && lm->get_surface_count() > 0) mesh = lm; else mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), flags);
    } else
    mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), flags);
    return mesh;
  }
  void prep(Done& d) { if (d.rider || d.b.positions.empty() || d.b.bake.empty()) return; d.mesh = meshOf(d.b); d.bake = bakeTexture(d.b.bake); hairTexture(d.b.hairTexture); }   // by the baking thread: 25 to 40 ms a body on the frame before
  bool adopt(Variant& v, const CrowdBody& b, int cap, Node3D* where, const Done& d) {
    v.mesh = d.mesh.is_valid() ? d.mesh : meshOf(b);
    v.mat.instantiate();
    v.mat->set_shader(shader);
    v.mat->set_shader_parameter("bake", d.bake.is_valid() ? d.bake : bakeTexture(b.bake));
    Ref<Texture2D> ht = hairTexture(b.hairTexture);
    v.mat->set_shader_parameter("hair_tex", ht.is_valid() ? ht : white);
    v.mat->set_shader_parameter("haircut", ht.is_valid() ? 1.0f : 0.0f);
    v.mat->set_shader_parameter("night", (float)lk::state().NIGHT);
    v.mat->set_shader_parameter("hair_alpha", (float)MERGE_HAIR_ALPHA);
    v.mat->set_shader_parameter("total_frames", (float)(FRAMES + 1));
    v.mesh->surface_set_material(0, v.mat);
    v.index = b.index; v.gait = b.gait; v.fps = b.fps; v.pace = b.pace; v.tris = (long)b.indices.size() / 3;
    v.cap = cap; v.n = 0;
    v.mm.instantiate();
    v.mm->set_transform_format(MultiMesh::TRANSFORM_3D); v.mm->set_use_colors(true); v.mm->set_use_custom_data(true);
    v.mm->set_mesh(v.mesh); v.mm->set_instance_count(cap); v.mm->set_visible_instance_count(0);
    v.mm->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 2000, 40000)));
    v.buf.resize((int64_t)cap * STRIDE);
    v.node = memnew(MultiMeshInstance3D); v.node->set_name(String("crowd") + String::num_int64(b.index)); v.node->set_multimesh(v.mm);
    v.node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
    where->add_child(v.node);
    return true;
  }
  void tick(Variant& v) { v.mat->set_shader_parameter("crowd_time", (float)time); }
  void put(Variant& v, int i, const Basis& b, double s, const Vector3& at, float c0, float c1, float c2, float c3, float o0, float o1, float o2) {
    const Vector3 a = b.get_column(0) * (float)s, u = b.get_column(1) * (float)s, w = b.get_column(2) * (float)s;
    float* d = v.buf.ptrw() + (int64_t)i * STRIDE;
    d[0] = a.x; d[1] = u.x; d[2] = w.x; d[3] = at.x;
    d[4] = a.y; d[5] = u.y; d[6] = w.y; d[7] = at.y;
    d[8] = a.z; d[9] = u.z; d[10] = w.z; d[11] = at.z;
    d[12] = o0; d[13] = o1; d[14] = o2; d[15] = 1.f;
    d[16] = c0; d[17] = c1; d[18] = c2; d[19] = c3;
  }
  // crowd-baked.ts:488 variantFor: a body of the walker's gait, picked by a hash of its id
  int variantFor(const geo::sim::Walker& w) const {
    const bool ex = gq::cfg().crowdExtras; const int want = ex && w.chair ? G_CHAIR : ex && w.pram ? G_PRAM : ex && w.skate ? G_SKATE : w.kind == geo::sim::WalkerKind::Cycle ? G_CYCLE : w.kind == geo::sim::WalkerKind::Run ? G_RUN : G_WALK;
    int pool[64]; int np = 0;
    for (size_t i = 0; i < variants.size() && np < 64; i++) if (variants[i].gait == want) pool[np++] = (int)i;
    if (np == 0 && want >= G_CHAIR) return -2;   // no chair built yet: nobody, rather than a walking box
    if (np == 0) return want == G_WALK && !variants.empty() ? 0 : -1;   // :493 no variant of that gait yet: a walker falls back to any body, a runner to the box
    uint32_t h = ((uint32_t)w.id ^ 0x85ebca6bu) * 0xc2b2ae35u;
    h = h ^ (h >> 16);
    return pool[h % (uint32_t)np];
  }
};

CrowdFleet::CrowdFleet(Node3D* parent, geo::ProfilePtr place, Node3D* riderNode, int dinerBodies, int rideBodies) : I(new Impl) {
  I->parent = parent; I->place = place; I->riderNode = riderNode; I->dinerBodies = dinerBodies; I->rideBodies = rideBodies;
  const char* e = std::getenv(STAT_ENV);
  I->boxes = e && *e && std::string(e) != "0";
  I->shader.instantiate(); I->shader->set_code(SHADER);
  Ref<Image> wi = Image::create(1, 1, false, Image::FORMAT_RGBA8); wi->fill(Color(1, 1, 1, 1));
  I->white = ImageTexture::create_from_image(wi);
  crowdWardrobe(place->people.wardrobe, place->people.warmShare);   // crowd-baked.ts:1104 wardrobeFor(pkg.region), game.ts:1650
  // crowd-baked.ts:211 the plan: bodies 0..BODIES-1, with a cyclist after 1 and 3
  for (int i = 0; i < BODIES; i++) {
    I->plan.push_back({i, false});
    for (int c : CYCLISTS_AFTER) if (i == c) I->plan.push_back({i, true});
  }
  if (!I->boxes) { I->startWorker(); I->dogs.reset(new DogsPort(parent, place->people.dogs)); }
}
CrowdFleet::~CrowdFleet() { I->stop = true; if (I->worker.joinable()) I->worker.join(); }

void CrowdFleet::begin(double dt, double rx, double rz) {
  Impl& m = *I;
  m.time += dt; m.dt = dt; m.rx = rx; m.rz = rz; m.drawn = 0;
  if (m.boxes) return;
  const double t0 = nowMs();
  Impl::Done d; bool have = false;
  { std::lock_guard<std::mutex> g(m.mu); if (!m.done.empty()) { d = std::move(m.done.front()); m.done.pop_front(); have = true; } }
  if (have && d.rider) {   // game.ts:1801 the rider's own body first
    CrowdBody& b = d.b;
    if (m.adoptRider(b, d.pictures)) {
      m.riderOk = true;
      if (m.riderNode->get_child_count() > 1) { Node3D* cap = Object::cast_to<Node3D>(m.riderNode->get_child(1)); if (cap) cap->set_visible(false); }   // the capsule stand-in
      if (b.bike.ok && !std::getenv("GP_NOKITBIKE")) {   // rider.ts:167 the kit's bike under the body; the orange box (child 0) goes
        m.buildBike(b.bike);
        if (m.riderNode->get_child_count() > 0) { Node3D* box = Object::cast_to<Node3D>(m.riderNode->get_child(0)); if (box) box->set_visible(false); }
        for (const BikePart& p : b.bike.parts) m.trisAll += (long)p.indices.size() / 3;
      }
    } else UtilityFunctions::printerr("CrowdFleet: the rider's body did not build");
  } else if (have && d.ride) {   // two-wheelers.ts:134 a rider's body
    CrowdBody& b = d.b;
    if (b.ok && b.pose >= 0) {
      Impl::Variant v;
      if (m.adopt(v, b, RIDE_CAP, m.parent, d)) {
        v.pose = b.pose;
        v.fit.low = b.rideFit[0];
        v.fit.hip = {b.rideFit[1], b.rideFit[2], b.rideFit[3]}; v.fit.hand = {b.rideFit[4], b.rideFit[5], b.rideFit[6]}; v.fit.foot = {b.rideFit[7], b.rideFit[8], b.rideFit[9]};
        m.trisAll += v.tris; m.rvars.push_back(std::move(v));
      }
      if (std::getenv("GP_CROWDLOG")) UtilityFunctions::print(String("ride body ") + String::num_int64(b.index) + " pose " + String::num_int64(b.pose) + " " + String::num_int64((int64_t)b.positions.size() / 3) + " verts low " + String::num(b.rideFit[0]) + " fps " + String::num(b.fps));
    } else UtilityFunctions::printerr(String("CrowdFleet: ride body ") + String::num_int64(b.index) + " did not build");
  } else if (have && d.diner) {   // cafe-diners.ts:84 a seated body
    CrowdBody& b = d.b;
    if (b.ok) {
      Impl::Variant v;
      if (m.adopt(v, b, 16, m.parent, d)) { v.lift = -b.lowestY; m.trisAll += v.tris; m.dvars.push_back(std::move(v)); m.dDirty = true; }
      if (std::getenv("GP_CROWDLOG")) UtilityFunctions::print(String("diner body ") + String::num_int64(b.index) + " " + String::num_int64((int64_t)b.positions.size() / 3) + " verts lowest " + String::num(b.lowestY) + " fps " + String::num(b.fps));
    } else UtilityFunctions::printerr(String("CrowdFleet: diner body ") + String::num_int64(b.index) + " did not build");
  } else if (have) {   // one variant a frame
    CrowdBody& b = d.b;
    if (b.ok) {
      Impl::Variant v;
      v.lift = b.lift; if (m.adopt(v, b, b.gait >= G_CHAIR ? 16 : CAP0, m.parent, d)) { m.trisAll += v.tris; m.variants.push_back(std::move(v)); }
      if (std::getenv("GP_CROWDLOG")) UtilityFunctions::print(String("crowd body ") + String::num_int64(b.index) + " gait " + String::num_int64(b.gait) + " " + String::num_int64((int64_t)b.positions.size() / 3) + " verts " + b.clothes.c_str() + " lowest " + String::num(b.lowestY) + " stride " + String::num(b.stride) + " adopt_ms " + String::num(nowMs() - t0));
    } else UtilityFunctions::printerr(String("CrowdFleet: body ") + String::num_int64(b.index) + " did not build");
  }
  m.buildMs += nowMs() - t0;
  for (auto& v : m.variants) { v.n = 0; m.tick(v); }
  for (auto& v : m.dvars) m.tick(v);   // cafe-diners.ts update: `manager.time = this.time`
  for (auto& v : m.rvars) { v.n = 0; m.tick(v); }   // two-wheelers.ts update: `manager.time = this.time`; the riders refill every frame
  m.rDrawn = 0;
}

bool CrowdFleet::draw(const geo::sim::Walker& w, double groundY) {
  Impl& m = *I;
  using geo::sim::WalkerKind;
  if (m.boxes) return false;
  const double d = std::hypot(w.at.x - m.rx, w.at.z - m.rz);
  const double RANGE = gq::cfg().crowdRange, GROW = gq::cfg().crowdGrow;
  if (d > RANGE) return false;                     // :510
  const int vi = m.variantFor(w);
  if (vi < 0) return vi == -2;
  Impl::Variant& v = m.variants[(size_t)vi];
  if (v.n >= v.cap) { v.over++; m.drawn++; if (m.dogs) m.dogs->add(w, groundY); return true; }   // grown at end(): this frame's extras are not drawn (not boxed either)
  // :520 the root's height; :528 grow in over the last stretch; the walker's own height varies the body a little around life size
  const double y = groundY + (v.lift ? v.lift : v.gait == G_CYCLE ? CYCLE_LIFT : WALKER_LIFT);
  const double grow = std::min(1.0, std::max(0.0, (RANGE - d) / GROW));
  const double s = (0.94 + (w.height - 0.9) * 0.5) * grow;
  const Basis b = Basis(Vector3(0, 1, 0), (float)(w.heading + (v.gait == G_SKATE ? SKATE_YAW : 0)));   // Quaternion.RotationYawPitchRoll(heading, 0, 0)
  // :533 offset = (id * 7.31) % FRAMES; speed = fps * (walker speed / pace): crowdInstanceSettings
  const auto st = geo::avatarkit::crowdInstanceSettings((double)w.id, v.fps, w.speed, v.pace, v.gait == G_CHAIR || v.gait == G_SKATE);
  float prop = -1.f;
  if (v.gait >= G_CHAIR) { const uint32_t h = (uint32_t)w.id * 2654435761u; prop = packRgbF(v.gait == G_CHAIR ? CHAIR_FRAMES[h % 8] : v.gait == G_PRAM ? PRAM_COLOURS[h % 8] : DECK_COLOURS[h % 6]); }   // :540
  m.put(v, v.n, b, s, Vector3((float)w.at.x, (float)y, (float)w.at.z), packHex(w.look.skin), packHex(w.look.top), packHex(w.look.bottom), packHex(w.look.hair), st[2], st[3], prop);
  v.n++; m.drawn++;
  if (m.dogs) m.dogs->add(w, groundY);   // dog-walks.ts update(walkers, rider, terrain, drawn): the dog walkers drawn as bodies
  return true;
}

void CrowdFleet::dog(const geo::sim::Walker& w, double groundY) { if (I->dogs) I->dogs->add(w, groundY); }   // people

static double crankPhase(double crank) { const double p = std::fmod(crank / (2 * 3.14159265358979323846), 1.0); return p < 0 ? p + 1 : p; }
void CrowdFleet::riderView(bool first, bool faceSeen) {
  Impl& m = *I; if (!m.riderOk) return; Impl::RiderBody& r = m.rb; faceSeen = faceSeen && !first;
  if (first != r.first) {
    r.first = first; for (auto& mt : r.mats) { mt->set_shader_parameter("bake", first ? r.fpvBake : r.bake); mt->set_shader_parameter("clip_z", first ? (float)geo::avatarkit::FPV_CLIP_Z : -100.f); }
    if (m.bk.ok) m.bk.n[0]->set_position(Vector3(0, 0, first ? (float)geo::avatarkit::FPV_SHIFT : 0.f)); for (auto& mt : m.bikeMats) mt->set_shader_parameter("front", first ? 1.f : 0.f); m.food.view(first);
  }
  if (faceSeen != r.faceOn) { r.faceOn = faceSeen; for (size_t i = 0; i < r.nodes.size(); i++) if (r.face[i]) r.nodes[i]->set_visible(faceSeen && !m.rAway); }
}
void CrowdFleet::riderArms(bool on, const float T[12], const float look[9], const float skin[3], const float cloth[3], double steer) {
  Impl& m = *I; if (!m.bk.ok || !m.rAway || !m.rb.first) on = false; if (!on) { for (auto* a : m.arm) if (a) a->set_visible(false); return; } const float k = m.bk.model.steerPivot[1] / geo::citybike::onAxis(.62f).y; if (!m.arm[0]) m.buildArms(skin, cloth, k); if (!m.arm[0]) return;
  geo::cast::Vec v[3]; for (int c = 0; c < 3; c++) v[c] = {T[0] * look[c] + T[4] * look[3 + c] + T[8] * look[6 + c], T[1] * look[c] + T[5] * look[3 + c] + T[9] * look[6 + c], T[2] * look[c] + T[6] * look[3 + c] + T[10] * look[6 + c]}; const geo::cast::Vec eye{(float)m.rEye[0], (float)m.rEye[1], (float)m.rEye[2]}; m.arm[0]->set_visible(true);
  for (int s = 0; s < 2; s++) { const auto a = geo::fpv::arm(s, k, (float)steer, 0, eye - geo::cast::Vec{0, 0, (float)geo::avatarkit::FPV_SHIFT}, v[0], v[1], v[2]); auto lay = [&](Node3D* n, geo::cast::Vec p, geo::cast::Vec q, float full) { const auto d = q - p; const Vector3 z(d.x, d.y, d.z), Z = z.normalized(), X = Vector3(0, 1, 0).cross(Z).normalized(), Y = Z.cross(X); n->set_transform(Transform3D(Basis(X, Y, Z * (z.length() / full)), Vector3(p.x, p.y, p.z))); n->set_visible(true); };
    lay(m.arm[1 + s], a.wrist, a.elbow, geo::fpv::FOREARM * k); lay(m.arm[3 + s], a.elbow, a.shoulder, geo::fpv::UPPER * k); }
}
void CrowdFleet::bikeLights(float lit) { Impl& m = *I; if (!m.bk.ok || lit == m.bikeLit) return; m.bikeLit = lit; for (auto& mt : m.bikeLights) mt->set_shader_parameter("lit", lit); }
void CrowdFleet::riderStanding(bool on) {
  Impl& m = *I; Impl::RiderBody& r = m.rb; if (!m.riderOk || r.standBake.is_null() || on == r.standing) return; if (on) riderView(false, true);
  r.standing = on; for (auto& mt : r.mats) mt->set_shader_parameter("bake", on ? r.standBake : r.bake); if (m.bk.ok) m.bk.n[0]->set_visible(!on);
}
bool CrowdFleet::riderEye(double crank, double out[3]) const {
  if (I->rAway) { for (int i = 0; i < 3; i++) out[i] = I->rEye[i]; return true; }   // people
  const auto& e = I->rb.eyes; if (!I->riderOk || e.size() < (size_t)FRAMES + 1) return false;
  const double f = crankPhase(crank) * FRAMES; const size_t a = std::min((size_t)f, (size_t)FRAMES - 1); const double k = f - (double)a; for (int i = 0; i < 3; i++) out[i] = e[a][i] * (1 - k) + e[a + 1][i] * k; return true;
}
void CrowdFleet::order(const std::string& repo, const std::string& item, const std::string& emoji, bool carried) { I->food.repo = repo; I->foodItem = item; I->foodEmoji = emoji; I->foodIn = carried; }
void CrowdFleet::rider(double crank, double speed, bool coasting, double steer) {
  Impl& m = *I;
  if (!m.riderOk) return;
  (void)speed; (void)coasting;
  const float fr = m.rb.standing ? (float)std::fmod(m.time * m.rb.standFps, (double)FRAMES) : (float)(crankPhase(crank) * FRAMES);
  for (auto& mt : m.rb.mats) mt->set_shader_parameter("frame", fr);
  if (const int v = (int)std::lround(std::min(99., std::fabs(speed) < .3 ? 0. : std::fabs(speed) * (m.miles() ? 2.23694 : 3.6))); m.bk.ok && v != m.bikeShows) { m.bikeShows = v; for (auto& mt : m.bikeMats) mt->set_shader_parameter("speed", (float)v); }
  if (m.bk.ok && m.bk.model.ownLamps) m.food.tick(m.foodItem, m.foodEmoji, m.foodIn, m.bk.n[1], (float)(m.bk.model.wheelRadius / geo::cast::bicycle().wheel), m.rb.first, (float)m.dt, (float)speed, (float)steer);
  if (m.bk.ok) m.animateBike(crank, speed * m.dt, steer);   // rider.ts:554 the wheels turn with the distance rolled, the cranks with the legs' angle
}

// two-wheelers.ts update: the rider of a machine (Matrix.Translation(mount.root) * the machine's matrix)
bool CrowdFleet::drawRide(int kind, long id, double x, double y, double z, double heading, double pitch, double roll) {
  Impl& m = *I;
  if (m.boxes || m.rvars.empty()) return false;
  const int pose = geo::twowheel::poseOf((geo::twowheel::Kind)kind);
  if (std::hypot(x - m.rx, z - m.rz) > RIDE_RANGE) return false;   // :99 RANGE: two-wheelers further than this are not drawn
  int list[16]; int nl = 0;
  for (size_t i = 0; i < m.rvars.size() && nl < 16; i++) if (m.rvars[i].pose == pose) list[nl++] = (int)i;   // :104 byPose
  if (nl == 0) return false;
  Impl::Variant& v = m.rvars[(size_t)list[(size_t)std::floor(geo::twowheel::hash01((double)id, 9) * nl) % (size_t)nl]];   // :250 hash01(v.id, 9)
  if (v.n >= v.cap) { v.over++; m.rDrawn++; return true; }   // grown at end(), as the walkers'
  const geo::twowheel::Vec3 root = geo::twowheel::mountFor((geo::twowheel::Kind)kind, &v.fit).root;   // :254 each body sits by its own measure
  const Basis b = Basis(Vector3(0, 1, 0), (float)heading) * Basis(Vector3(1, 0, 0), (float)-pitch) * Basis(Vector3(0, 0, 1), (float)roll);   // the machine's own basis (two-wheelers.ts:244: yaw, pitch, roll) (ride_port.cpp putInstance)
  const Vector3 at = Vector3((float)x, (float)y, (float)z) + b.xform(Vector3((float)root.x, (float)root.y, (float)root.z));
  const geo::twowheel::RiderLook L = geo::twowheel::riderLook((double)id);   // :281
  m.put(v, v.n, b, 1.0, at, packRgbF(L.skin), packRgbF(L.top), packRgbF(L.bottom), packRgbF(L.hair),
        (float)std::fmod((double)id * 3.7, (double)FRAMES), (float)v.fps, -1.f);   // :270 settings (0, FRAMES, (seed * 3.7) % FRAMES, fps)
  v.n++; m.rDrawn++;
  return true;
}
bool CrowdFleet::rideFit(int kind, geo::twowheel::Fit& out) const {
  const int pose = geo::twowheel::poseOf((geo::twowheel::Kind)kind);
  for (const auto& v : I->rvars) if (v.pose == pose) { out = v.fit; return true; }
  return false;
}
int CrowdFleet::rideBodiesBuilt() const { return (int)I->rvars.size(); }
int CrowdFleet::ridersDrawn() const { return I->rDrawn; }
int CrowdFleet::ridersDrawnMax() const { return I->rDrawnMax; }
const DogsPort* CrowdFleet::dogs() const { return I->dogs.get(); }

void CrowdFleet::setDinerSeats(long key, const std::vector<gp::DinerSeat>& seats) {
  Impl& m = *I;
  if (!seats.empty()) m.seatsByTile[key] = seats;
  else if (!m.seatsByTile.erase(key)) return;
  m.dDirty = true;
}
void CrowdFleet::dropDinerSeats(long key) { if (I->seatsByTile.erase(key)) I->dDirty = true; }
void CrowdFleet::showBike(Node3D* on, const geo::Profile& place, double size, double crank, double steer) { Impl* m = new Impl(); m->riderNode = on; m->buildBike(Impl::cityBike(place, size, place.locale.imperial)); m->animateBike(crank, 0, steer); }      // (kept as long as the studio is open)
void CrowdFleet::castUp() { I->cast = true; }   // people
void CrowdFleet::riderElsewhere(double size, const double eye[3]) {   // people
  Impl& m = *I; if (!m.riderOk) return; for (int i = 0; i < 3; i++) m.rEye[i] = eye[i]; if (m.rAway) return; m.rAway = true; for (auto* n : m.rb.nodes) n->set_visible(false);
  m.bikeSize = size; if (m.bk.ok) m.changeBike();
}
void CrowdFleet::units(int asked) {
  Impl& m = *I; const bool was = m.miles(); m.unitsAsked = asked;
  if (m.miles() != was && m.rAway && m.bk.ok) m.changeBike();   // (its unit is written on the console's glass: the bicycle is built anew)
}
void CrowdFleet::dinersElsewhere() { if (I->dAway) return; I->dAway = true; for (auto& v : I->dvars) { v.n = 0; v.mm->set_visible_instance_count(0); } I->dDrawn = 0; }   // people
int CrowdFleet::dinersPlaced() const { int n = 0; for (const auto& kv : I->seatsByTile) n += (int)kv.second.size(); return n; }
int CrowdFleet::dinersDrawn() const { return I->dDrawn; }
int CrowdFleet::dinerVariants() const { return (int)I->dvars.size(); }

// cafe-diners.ts:176 update: the instance buffers, when the seats changed or the eye moved on
void CrowdFleet::Impl::updateDiners() {
  if (dvars.empty() || dAway) return;   // people
  if (!dHaveAt || std::hypot(rx - dAtX, rz - dAtZ) > DINER_REPICK) { dAtX = rx; dAtZ = rz; dHaveAt = true; dDirty = true; }
  if (!dDirty) return;
  dDirty = false;
  const double range = gq::cfg().cafeDinerRange;
  struct Near { const gp::DinerSeat* s; double d; };
  std::vector<Near> near;
  for (const auto& kv : seatsByTile) for (const gp::DinerSeat& s : kv.second) { const double d = std::hypot(s.x - dAtX, s.z - dAtZ); if (d < range) near.push_back({&s, d}); }
  const size_t cap = (size_t)std::max(0, gq::cfg().cafeDinerMax);
  if (near.size() > cap) { std::nth_element(near.begin(), near.begin() + (long)cap, near.end(), [](const Near& a, const Near& b) { return a.d < b.d; }); near.resize(cap); }
  dDrawn = (int)near.size();
  const size_t nv = dvars.size();
  std::vector<std::vector<const gp::DinerSeat*>> groups(nv);
  for (const Near& n : near) groups[geo::cafe_diners::look(n.s->x, n.s->z, n.s->yaw, nv).variant].push_back(n.s);
  for (size_t vi = 0; vi < nv; vi++) {
    Variant& v = dvars[vi];
    const auto& list = groups[vi];
    int c = v.cap; while (c < (int)list.size()) c *= 2;
    if (c != v.cap) { v.cap = c; v.mm->set_instance_count(c); v.buf.resize((int64_t)c * STRIDE); }
    v.n = 0;
    for (const gp::DinerSeat* sp : list) {
      const gp::DinerSeat& s = *sp;
      const geo::cafe_diners::Look L = geo::cafe_diners::look(s.x, s.z, s.yaw, nv);
      put(v, v.n, Basis(Vector3(0, 1, 0), (float)s.yaw), 1.0, Vector3((float)L.bx, (float)(s.y + v.lift + geo::cafe_diners::SEAT_UP), (float)L.bz), packRgbF(L.skin), packRgbF(L.top), packRgbF(L.bottom), packRgbF(L.hair),
          (float)(L.phase * (double)FRAMES / geo::cafe_diners::FRAMES), (float)v.fps, -1.f);
      v.n++;
    }
    v.mm->set_buffer(v.buf);
    v.mm->set_visible_instance_count(v.n);
  }
}

void CrowdFleet::end() {
  Impl& m = *I;
  if (m.dogs) m.dogs->update(m.dt, m.rx, m.rz);
  m.updateDiners();
  m.drawnMax = std::max(m.drawnMax, m.drawn);
  m.rDrawnMax = std::max(m.rDrawnMax, m.rDrawn);
  for (auto& v : m.rvars) {
    if (v.over > 0) {   // the riders' buffers grow to the next power of two, as the walkers'
      int cap = v.cap; while (cap < v.n + v.over) cap *= 2;
      v.cap = cap; v.mm->set_instance_count(cap); v.buf.resize((int64_t)cap * STRIDE); v.over = 0;
      v.mm->set_visible_instance_count(0);
      continue;
    }
    v.mm->set_buffer(v.buf);
    v.mm->set_visible_instance_count(v.n);
  }
  for (auto& v : m.variants) {
    if (v.over > 0) {   // :549 the buffers grow to the next power of two when the crowd outgrows them
      int cap = v.cap; while (cap < v.n + v.over) cap *= 2;
      v.cap = cap; v.mm->set_instance_count(cap); v.buf.resize((int64_t)cap * STRIDE); v.over = 0;
      v.mm->set_visible_instance_count(0);
      continue;
    }
    v.mm->set_buffer(v.buf);
    v.mm->set_visible_instance_count(v.n);
  }
}

bool CrowdFleet::riderReady() const { return I->riderOk; }
int CrowdFleet::built() const { return (int)I->variants.size(); }
int CrowdFleet::planned() const { return (int)I->plan.size(); }
int CrowdFleet::drawnNow() const { return I->drawn; }
int CrowdFleet::drawnMax() const { return I->drawnMax; }
double CrowdFleet::bakeMs() const { return I->buildMs; }
long CrowdFleet::tris() const { return I->trisAll; }

}  // namespace cityport
