#include "tune.hpp"
#include "stage_ms.hpp"
#include "viewport_aa.h"
#include "look_port.h"
#include <godot_cpp/classes/performance.hpp>
#include <godot_cpp/classes/time.hpp>
#include "engine/trace.hpp"
#include "ride_port.h"
#include "../../geo/sound_scene.hpp"

#include "tex_compress.h"
#include "quality.h"
#include "../../geo/two_wheelers.hpp"
#include "../../geo/moto.hpp"
#include "../../geo/scooters.hpp"
#include "../../geo/fringe.hpp"
#include "tilehash.h"
#include "memtrace.h"
#include <algorithm>
#include <chrono>
#include "prof.hpp"
#include "mem_cap.hpp"
#include <cmath>
#include <cstdlib>
#include <deque>
#include <future>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include <unistd.h>

#include "street_rules.h"
#include "rain_port.h"
#include "splash_port.h"
#include "air_port.h"
#include "leaves_port.h"
#include "../../geo/pots.hpp"
#include "../../geo/works.hpp"
#include "../../geo/pot_places.hpp"
#include "../../geo/kerb_life.hpp"
#include "../../geo/greens.hpp"
#include "eiffel_night_port.h"
#include "beacon_port.h"
#include "../../geo/beside_level.hpp"
#include "lamps_port.h"
#include <godot_cpp/classes/box_mesh.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/capsule_mesh.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/importer_mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "ground_port.h"
#include "zoo_port.h"
#include "baked_people.h"
#include "ground_far.h"  // city.ts:1358 distantGround over the whole content box, past the drawn tiles
#include "farmass_port.h"
#include "trace_grid_port.h"  // trace grid
#include "trace_grid_feed.h"
#include "shadows_port.h"
#include "night_lights_port.h"
#include "veg_port.h"
#include "city_buildings.hpp"
#include "city_helpers.hpp"   // withinRing
#include "city_data.hpp"
#include "tile_full.hpp"
#include "game/loop.hpp"
#include "game/deliveries.hpp"
#include "game/free_glue.hpp"   // free rider
#include "ride/free_tents.hpp"
#include "ride/roof_slabs.hpp"
#include "game/rating.hpp"
#include "sim/energy.hpp"
#include "game/map_graph.hpp"
#include "ride/frame.hpp"
#include "ride/next_turn.hpp"
#include "ride/ridebin.hpp"
#include "sim/crowd.hpp"
#include "sim/traffic.hpp"
#include "sim/bridge_cars.hpp"
#include "trams_port.h"
#include "sim/track_run.hpp"
#include "boats_port.h"
#include "sky_life_port.h"
#include "ferris_port.h"
#include "landmarks/sf_park_gondola.hpp"
#include "game/transit_loop.hpp"
#include "game/ride_clock.hpp"
#include "cam_glide.hpp"
#include "game/transit_lights.hpp"
#include "skyline_port.h"
#include "balloons_port.h"
#include "shop_interiors_port.h"
#include "statues_port.h"
#include "cars_port.h"
#include "crowd_port.h"
#include "cast_port.h"   // people
#include "cast_riders.h"
#include "terraces.hpp"   // people: the chairs' height
#include "dogs_port.h"
#include "blobs_port.h"

using namespace godot;

// TODO(ride): FrameIn world inputs are neutral: leader (traffic.heldBy), wall (traffic.solidAt), usualRoom 7.5 (city.clearBehind), through 0 (trees.canopyAlong),
//   vaultH (passage / tunnel headroom), surfaceOf (null: the edge's own surface), power a constant (controls.ts LocalControls watts), no trainer grade request.
// TODO(tours): tour mode (src/game/tour.ts, src/city/*/tours.ts) is not ported; the platform's hands-off rider has no tour (game.ts `deliveries = !opts.tour`): its destinations are the deliveries (game/deliveries.hpp). DONE 2026-12-22: tour_route, engine/app/tours.cpp.
// TODO(city.ts): tiles carry what city_port.cpp carries (buildings + a plain ground grid); see its TODO list.
// TODO(streaming): the whole region's tile JSON is read at start (CityData::load is one-shot), only the meshes are streamed.
// TODO(rider): placeholder capsule + box, no pedalling / steer animation. (The lean sign is checked: rider.ts:515 `lean` negative to the right, body rolled about Forward = +z in the TS frame, which the one root flip F carries over; the same numeric Basis(Z, lean) here.)

namespace {
// tunables
// two-wheelers.ts:34 RANGE (tunable): a two-wheeler further than this from the camera is not drawn at all (the TS has no impostor; crowd_port.cpp RIDE_RANGE is the same number)
TUNE(double, RIDE_RANGE, 120);
constexpr double SIM_DT = 1.0 / 60;         // real-time mode: sim step (the golden uses 0.05; any dt works, the frame loop takes the dt of the frame)
TUNE(double, ADOPT_MS, 3); TUNE(double, ADOPT_FLY_MS, 9); TUNE(double, ADOPT_HOLD_MS, 3); TUNE(double, ADOPT_SKIP_DRAW_MS, 10);  // main thread: stop adopting finished tiles after this much in one frame (ADOPT_HOLD_MS while the start hold waits on the tile under the rider)
// TEST-ONLY watchdog (not the game's): tools/trainer-soak.ts's own criterion, a rider under 0.3 m/s for more than 20 s while not held
TUNE(double, WATCHDOG_SPEED, 0.3); TUNE(double, WATCHDOG_STILL_S, 20);
// game.ts:3765 START_HOLD: the one hold at the start, until the tile under the rider is drawn (released after this many sim s so a missing tile cannot hold forever)
constexpr double PICK_TAP_S = 0.25, BOB_BIKE = 0.25;   // free rider: a key held longer than this steers where turns are picked; the part of the body's dip the bike itself is drawn with
TUNE(double, START_HOLD_MAX_S, 20); TUNE(double, SCREEN_HOLD_MAX_S, 180);   // ... behind the loading screen, which lets go by itself (app/loading.cpp)
#ifdef __EMSCRIPTEN__
TUNE(double, LOAD_NEAR_M, 45); TUNE(double, LOAD_AHEAD_M, 90);   // the screen waits for the tiles this near the rider and a place ahead; the others come while he rides
#else
TUNE(double, LOAD_NEAR_M, 1e4); TUNE(double, LOAD_AHEAD_M, 0);   // all round him
#endif

TUNE(double, JUMP_TILES, 2); TUNE(double, ADOPT_SCREEN_MS, 45); TUNE(double, LOAD_MADE, 0.4); TUNE(double, LOAD_MADE_S, 6); constexpr int LOAD_RING = 1;   // under the loading screen: ms a frame for taking tiles in; the bar's share for making the ride, and about how long that takes; the tiles it waits for, each way
// streaming (game.ts wantTiles): tiles' data stays DATA_KEEP rings past the data ring before it is dropped; READ_BATCH tiles are read at once (in parallel);
// the main thread takes in the ride copy's tiles for at most RIDE_EVT_MS a frame (at least one); the rings are ordered by distance to a point AHEAD_TILES ahead
TUNE(int, DATA_KEEP, 1); TUNE(int, READ_BATCH, 6);
TUNE(double, RIDE_EVT_MS, 2); TUNE(double, AHEAD_TILES, 2);
// port-only (memory): after the worker forgets tiles, the freed heap pages go back to the OS (macOS keeps them in the footprint otherwise), at most
// once every TRIM_EVERY_S wall seconds; 0 = off (GP_TRIMHEAP overrides). (Trimming after every build too, every 5 s, gave 26-48 ms sim steps on the
// main thread in 2100-2700 s soaks: its allocations refault the released pages. None without the trim, none at this cadence.)
TUNE(double, TRIM_EVERY_S, 10); TUNE(int, TRIM_PIECE_MB, 16); TUNE(double, TRIM_PIECE_S, 0.5);
constexpr size_t TRIM_GOAL_MB = 0;  // bytes to give back per trim (malloc_zone_pressure_relief goal; 0 = all); GP_TRIMGOAL=<MB>
using TKey = std::pair<int, int>;
inline double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// facade-material.ts:1047 / :1058 (copies of city_port.cpp: they are static there)
Vector2 stonePage(const std::string& page) {
  if (page == "haussmann") return Vector2(1, 512.f / 56);
  if (page == "classical" || page == "brownstone") return Vector2(1, 512.f / 73);
  if (page == "opera") return Vector2(1, 4);
  if (page == "marais" || page == "stucco" || page == "presidioStucco") return Vector2(2, 0);
  return Vector2(0, 0);
}
std::array<float, 5> glassLook(const std::string& page) {
  static const std::map<std::string, std::array<float, 5>> m = {
    {"haussmann", {0.55f, 0.15f, 0.04f, 0, 0}}, {"classical", {0.5f, 0.15f, 0.06f, 0, 0}}, {"marais", {0.45f, 0.18f, 0.04f, 0, 0}}, {"vosges", {0.45f, 0.18f, 0.04f, 0, 0}},
    {"parismodern", {0.35f, 0.08f, 0.3f, 0, 0.1f}}, {"opera", {0, 0, 0, 0.2f, 0}}, {"operaGlass", {0, 0, 0, 0.2f, 0}},
    {"victorian", {0.35f, 0.12f, 0.3f, 0, 0}}, {"edwardian", {0.35f, 0.12f, 0.3f, 0, 0}}, {"brownstone", {0.35f, 0.12f, 0.3f, 0, 0}},
    {"bauhaus", {0.15f, 0.08f, 0.35f, 0.1f, 0.35f}}, {"brutalist", {0.1f, 0.05f, 0.35f, 0.1f, 0.3f}}, {"towerblock", {0.25f, 0.1f, 0.35f, 0, 0.05f}},
    {"chicago", {0.05f, 0.05f, 0.35f, 0.25f, 0.2f}}, {"skyscraper", {0, 0, 0.35f, 0.35f, 0.8f}}};
  auto it = m.find(page);
  return it != m.end() ? it->second : std::array<float, 5>{0.25f, 0.1f, 0.35f, 0, 0};
}
void applyLook(const Ref<ShaderMaterial>& m) {  // facade-material.ts:1297 applyLook(mat, DAYLIGHT)
  m->set_shader_parameter("weathering", 1.0f);
  lk::apply(m);
}

// One merged mesh of a tile, as plain arrays (built on the worker, turned into an ArrayMesh on the main thread). TS frame: the RidePort node carries the z flip.
struct MeshData {
  std::string style;  // "" = the ground grid
  PackedVector3Array P, N; PackedVector2Array U, U2; PackedFloat32Array C; PackedInt32Array I; bool hasU2 = false;
  Ref<ArrayMesh> mesh;  // built on the worker (with LODs) when gp::lodCfg is on; else the main thread makes it
  int64_t tris = 0;
  int level = 0;   // of a tile's houses: 1 = as built, drawn within FAR_HOUSE_M; 2 = plain walls with their windows painted on, beyond it; 0 = always
};
TUNE(float, FAR_HOUSE_M, 380.f);   // metres from the eye to the middle of a tile where its houses change over (a tile is 200 m)
MeshData pack(const std::string& style, const geo::MeshBuilder& m) {
  MeshData d; d.style = style;
  const int64_t n = (int64_t)m.vertexCount();
  d.P.resize(n); d.N.resize(n); d.U.resize(n); d.C.resize(n * 4); d.I.resize((int64_t)m.indices.size());
  d.hasU2 = m.uvs2.size() == (size_t)n * 2;
  if (d.hasU2) d.U2.resize(n);
  Vector3* p = d.P.ptrw(); Vector3* nn = d.N.ptrw(); Vector2* u = d.U.ptrw(); float* c = d.C.ptrw();
  for (int64_t i = 0; i < n; i++) {
    p[i] = Vector3((float)m.positions[i * 3], (float)m.positions[i * 3 + 1], (float)m.positions[i * 3 + 2]);
    nn[i] = Vector3((float)m.normals[i * 3], (float)m.normals[i * 3 + 1], (float)m.normals[i * 3 + 2]);
    u[i] = Vector2((float)m.uvs[i * 2], (float)m.uvs[i * 2 + 1]);
    for (int k = 0; k < 4; k++) c[i * 4 + k] = (float)m.colors[i * 4 + k];
  }
  if (d.hasU2) { Vector2* u2 = d.U2.ptrw(); for (int64_t i = 0; i < n; i++) u2[i] = Vector2((float)m.uvs2[i * 2], (float)m.uvs2[i * 2 + 1]); }
  int32_t* ix = d.I.ptrw();
  for (size_t i = 0; i < m.indices.size(); i++) ix[i] = (int32_t)m.indices[i];
  return d;
}
Ref<ArrayMesh> toMesh(const MeshData& d, bool lod = false) {
  Array arr; arr.resize(Mesh::ARRAY_MAX);
  arr[Mesh::ARRAY_VERTEX] = d.P; arr[Mesh::ARRAY_NORMAL] = d.N; arr[Mesh::ARRAY_TEX_UV] = d.U;
  if (d.hasU2) arr[Mesh::ARRAY_TEX_UV2] = d.U2;
  arr[Mesh::ARRAY_CUSTOM0] = d.C; arr[Mesh::ARRAY_INDEX] = d.I;
  const uint64_t flags = (uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT;  // vertex alpha = surface kind, kept as float
  if (lod && gp::lodCfg.on && d.I.size() / 3 >= gp::lodCfg.minTris) {
    const auto t0 = std::chrono::steady_clock::now();
    Ref<ImporterMesh> im; im.instantiate();
    im->add_surface(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), Ref<Material>(), "", flags);
    im->generate_lods(gp::lodCfg.mergeAngle, gp::lodCfg.splitAngle, Array());
    Ref<ArrayMesh> lm = im->get_mesh();
    const int nl = im->get_surface_lod_count(0);
    gp::lodCfg.meshes++; gp::lodCfg.tris0 += d.I.size() / 3;
    gp::lodCfg.trisLast += nl > 0 ? im->get_surface_lod_indices(0, nl - 1).size() / 3 : d.I.size() / 3;
    gp::lodCfg.ms += (int64_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    if (lm.is_valid()) return lm;
  }
  Ref<ArrayMesh> am; am.instantiate();
  am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), flags);
  return am;
}

// ---- placeholder sim meshes: boxes with vertex colours (rgb = colour, a = tint weight / mask), one MultiMesh per kind -------------------
struct BoxPart { Vector3 c, size; Color col; };
Ref<ArrayMesh> boxesMesh(const std::vector<BoxPart>& parts) {
  PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I;
  static const int F[6][4][3] = {  // face: 4 corners as (sx,sy,sz) signs, normal axis in the order below
    {{1,-1,-1},{1,1,-1},{1,1,1},{1,-1,1}}, {{-1,-1,1},{-1,1,1},{-1,1,-1},{-1,-1,-1}}, {{-1,1,-1},{-1,1,1},{1,1,1},{1,1,-1}},
    {{-1,-1,1},{-1,-1,-1},{1,-1,-1},{1,-1,1}}, {{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}}, {{1,-1,-1},{-1,-1,-1},{-1,1,-1},{1,1,-1}}};
  static const Vector3 NRM[6] = {Vector3(1,0,0), Vector3(-1,0,0), Vector3(0,1,0), Vector3(0,-1,0), Vector3(0,0,1), Vector3(0,0,-1)};
  for (const BoxPart& b : parts) for (int f = 0; f < 6; f++) {
    const int base = (int)P.size();
    for (int k = 0; k < 4; k++) { P.push_back(b.c + Vector3(F[f][k][0] * b.size.x, F[f][k][1] * b.size.y, F[f][k][2] * b.size.z) * 0.5f); N.push_back(NRM[f]); C.push_back(b.col); }
    for (int q : {0, 1, 2, 0, 2, 3}) I.push_back(base + q);
  }
  Array arr; arr.resize(Mesh::ARRAY_MAX);
  arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_INDEX] = I;
  Ref<ArrayMesh> am; am.instantiate();
  am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr);
  return am;
}
const char* VEHICLE_SHADER = R"(shader_type spatial;
render_mode cull_disabled;
varying vec3 tint;
void vertex() { tint = INSTANCE_CUSTOM.rgb; }
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }   // display -> linear (bjs_lin)
void fragment() { ALBEDO = lin(mix(COLOR.rgb, tint, COLOR.a)); ROUGHNESS = 0.55; METALLIC = 0.1; })";
const char* PERSON_SHADER = R"(shader_type spatial;
render_mode cull_disabled;
varying vec3 top; varying vec3 bot; varying vec3 skin;
vec3 unpack(float v) { float r = floor(v / 65536.0); float g = floor((v - r * 65536.0) / 256.0); float b = v - r * 65536.0 - g * 256.0; return vec3(r, g, b) / 255.0; }
vec3 lin(vec3 c) { c = clamp(c, 0.0, 1.0); return c * (c * (c * 0.305306011 + 0.682171111) + 0.012522878); }   // display -> linear (bjs_lin)
void vertex() { top = unpack(INSTANCE_CUSTOM.r); bot = unpack(INSTANCE_CUSTOM.g); skin = unpack(INSTANCE_CUSTOM.b); }
void fragment() {
  float rest = clamp(1.0 - COLOR.r - COLOR.g - COLOR.b, 0.0, 1.0);
  ALBEDO = lin(bot * COLOR.r + skin * COLOR.g + top * COLOR.b + vec3(0.07) * rest);
  ROUGHNESS = 0.85; })";
double hexNum(const std::string& h) { return (double)std::strtol(h.c_str() + 1, nullptr, 16); }  // "#rrggbb" -> 24-bit float-exact
// meshes: base on y = 0, forward = +z, unit footprint (width 1, length 1) for vehicles (scaled by the Size), metres for people
Ref<ArrayMesh> carMesh() {
  const Color body(1, 1, 1, 1), glass(0.16f, 0.19f, 0.23f, 0), tyre(0.04f, 0.04f, 0.04f, 0);
  return boxesMesh({{{0, 0.62f, 0}, {1, 0.62f, 1}, body}, {{0, 1.12f, -0.06f}, {0.9f, 0.5f, 0.52f}, glass}, {{0, 1.2f, -0.06f}, {0.92f, 0.34f, 0.5f}, body},
    {{-0.5f, 0.3f, 0.3f}, {0.1f, 0.6f, 0.2f}, tyre}, {{0.5f, 0.3f, 0.3f}, {0.1f, 0.6f, 0.2f}, tyre}, {{-0.5f, 0.3f, -0.3f}, {0.1f, 0.6f, 0.2f}, tyre}, {{0.5f, 0.3f, -0.3f}, {0.1f, 0.6f, 0.2f}, tyre}});
}
Ref<ArrayMesh> busMesh() {
  const Color body(1, 1, 1, 1), glass(0.14f, 0.18f, 0.22f, 0), tyre(0.04f, 0.04f, 0.04f, 0);
  return boxesMesh({{{0, 1.75f, 0}, {1, 2.7f, 1}, body}, {{0, 2.2f, 0}, {1.02f, 0.8f, 0.94f}, glass}, {{0, 0.4f, 0}, {1.02f, 0.5f, 0.96f}, tyre}});
}
Ref<ArrayMesh> twoMesh() {
  const Color body(1, 1, 1, 1), rider(0.82f, 0.62f, 0.5f, 0), dark(0.06f, 0.06f, 0.06f, 0);
  return boxesMesh({{{0, 0.35f, 0}, {0.3f, 0.5f, 1}, body}, {{0, 0.12f, 0.36f}, {0.18f, 0.24f, 0.2f}, dark}, {{0, 1.1f, -0.1f}, {0.7f, 0.9f, 0.3f}, rider}});
}
// two_wheelers.hpp machine(): avatarkit's twoWheelerParts as one mesh per type, +z ahead, true size (paint = BODY alpha 1 takes the vehicle's colour). `fit` null: the fallback mount and the rider
// as a box stand-in (torso and head) until the kit riders are baked; with the first rider's measured fit the machine is built round that body and the stand-in goes (CrowdFleet::drawRide draws the rider)
Ref<ArrayMesh> machineMesh(int kind, const geo::twowheel::Fit* fit = nullptr) {
  using namespace geo::twowheel;
  const Kind k = (Kind)kind;
  const Mount mt = mountFor(k, fit);   // two-wheelers.ts:153 mountFor(w, fit of the first body of the pose)
  geo::MeshBuilder mb;
  machineParts(mb, k, mt);
  if (!fit) {
    const double hipY = mt.root.y + (k == KICK_K ? 0.95 : 0.55), z = mt.root.z + (k == KICK_K ? 0.0 : -0.25), lean = k == MOTO_K ? 0.1 : 0.0;
    geo::box(mb, 0, hipY + 0.32, z + lean, 0.2, 0.32, 0.12, {0.25, 0.3, 0.5}, geo::FIXED);
    geo::box(mb, 0, hipY + 0.74, z + lean * 1.5, 0.1, 0.11, 0.1, {0.82, 0.62, 0.5}, geo::FIXED);
  }
  PackedVector3Array P, N; PackedColorArray C; PackedInt32Array I;
  const int64_t n = (int64_t)mb.vertexCount();
  P.resize(n); N.resize(n); C.resize(n); I.resize((int64_t)mb.indices.size());
  for (int64_t i = 0; i < n; i++) {
    P.set(i, Vector3((float)mb.positions[i * 3], (float)mb.positions[i * 3 + 1], (float)mb.positions[i * 3 + 2]));
    N.set(i, Vector3((float)mb.normals[i * 3], (float)mb.normals[i * 3 + 1], (float)mb.normals[i * 3 + 2]));
    C.set(i, Color((float)mb.colors[i * 4], (float)mb.colors[i * 4 + 1], (float)mb.colors[i * 4 + 2], (float)mb.colors[i * 4 + 3]));  // a = tag: BODY 1 (tinted), FIXED 0
  }
  for (size_t i = 0; i < mb.indices.size(); i++) I.set((int64_t)i, (int32_t)mb.indices[i]);
  Array arr; arr.resize(Mesh::ARRAY_MAX);
  arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_COLOR] = C; arr[Mesh::ARRAY_INDEX] = I;
  Ref<ArrayMesh> am; am.instantiate();
  am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr);
  std::fprintf(stderr, "[twowheelers] machine %d%s: %d tris\n", kind, fit ? " (fitted)" : "", (int)(mb.indices.size() / 3));
  return am;
}
// the port's own motorcycles (moto.hpp) in place of the last two machines; fine: 2 near, 1 further off
TUNE(double, MOTO_NEAR, 22);   // m from the camera within which spokes and fins are drawn
Ref<ArrayMesh> motoArrays(const geo::moto::Mesh& b) {   // moto.gdshader's arrays: the material in the colour, the axle in the uv
  const int64_t n = (int64_t)b.v.size(); PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U; PackedInt32Array I; P.resize(n); N.resize(n); C.resize(n); U.resize(n); I.resize((int64_t)b.i.size());
  for (int64_t i = 0; i < n; i++) { const auto& q = b.v[(size_t)i]; P.set(i, Vector3(q.p[0], q.p[1], q.p[2])); N.set(i, Vector3(q.n[0], q.n[1], q.n[2])); C.set(i, Color((float)q.mat / 255.f, 0, 0, 1)); U.set(i, Vector2(q.axle[0], q.axle[1])); } for (size_t i = 0; i < b.i.size(); i++) I.set((int64_t)i, (int32_t)b.i[i]);
  Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_INDEX] = I; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, a); return m;
}
Ref<ArrayMesh> motoMesh(int kind, const geo::twowheel::Fit& fit, int fine) { return motoArrays(geo::moto::build(kind, geo::twowheel::mountFor((geo::twowheel::Kind)kind, &fit), fine)); }
Ref<ArrayMesh> personMesh() {  // 1.75 m: mask r = trousers, g = skin, b = top
  const Color leg(1, 0, 0, 0), skin(0, 1, 0, 0), top(0, 0, 1, 0);
  return boxesMesh({{{-0.1f, 0.42f, 0}, {0.17f, 0.84f, 0.2f}, leg}, {{0.1f, 0.42f, 0}, {0.17f, 0.84f, 0.2f}, leg}, {{0, 1.2f, 0}, {0.42f, 0.62f, 0.24f}, top},
    {{0, 1.62f, 0}, {0.2f, 0.22f, 0.2f}, skin}});
}
Ref<ArrayMesh> cyclistMesh() {
  const Color leg(1, 0, 0, 0), skin(0, 1, 0, 0), top(0, 0, 1, 0), bike(0, 0, 0, 0);
  return boxesMesh({{{0, 0.38f, 0}, {0.08f, 0.76f, 1.7f}, bike}, {{-0.1f, 0.75f, -0.1f}, {0.17f, 0.7f, 0.2f}, leg}, {{0.1f, 0.75f, -0.1f}, {0.17f, 0.7f, 0.2f}, leg},
    {{0, 1.3f, 0.05f}, {0.42f, 0.6f, 0.24f}, top}, {{0, 1.7f, 0.12f}, {0.2f, 0.22f, 0.2f}, skin}});
}
struct TileOut {
  int tx = 0, tz = 0; double ms = 0;
  std::vector<MeshData> meshes; std::vector<MeshData> far_; std::shared_ptr<geo::facade_fine::Set> fine; AABB houses;   // houses: round all of them, one box for both levels, so both change at the same step
  tgp::Posts posts;  // trace grid: the tile's terrain, for the raster on the meshing thread
  gp::TileGround extra;  // the ported ground sections + landmarks (not with simple_ground)
  vp::VegTile veg;       // trees, palms, plants: instance buffers (veg_port.h)
  std::vector<geo::sim::TrainRailIn> rails;  // the tile's railways and tram stops (trams_port.cpp), copied on the worker
  std::vector<geo::Point> tramStops;
  std::vector<cityport::WaterRing> waters;  // the tile's water outlines + levels (boats_port.cpp: where the river traffic may be drawn)
  cityport::SkyTile sky;  // the tile's water, roofs and bird data for the sky's life (sky_life_port.cpp), copied on the worker
  std::vector<geo::scooters::Parked> twos;  // scooters and motorcycles standing in the tile's streets (scooters.hpp)
  std::vector<geo::Stall> stalls;  // the tile's occupied parking stalls (parked cars, cars_port.cpp), computed on the worker with the tile's neighbours' data
  std::vector<std::pair<std::string, Ref<Image>>> pages;  // wall pages this tile's styles need that no earlier tile brought
};
}  // namespace

namespace godot {

struct RidePort::Impl {
  std::string root, cityId, error;
  geo::CityData rideCity, buildCity;  // main thread / worker: never shared (the height caches are not thread safe)
  geo::TilePrep rideTilePrep;  // render/prepare.ts tilePreparer (it points into its manifest); the read tiles are shared by both city copies
  geo::BuildingsEnv env;
  /** the facade material of a style, made the first time it is asked for */
  Ref<ShaderMaterial> facadeMat(const std::string& style) {
    Impl& m = *this;
    auto it = m.mats.find(style);
    if (it == m.mats.end()) {
      const bool shopIM = m.shop.wants(style);
      Ref<ShaderMaterial> nm; nm.instantiate(); const bool ltW = m.litter.on && !(style.size() > 4 && style.compare(style.size() - 4, 4, "-far") == 0);   // facade-material.ts:1091 litterWalls
      nm->set_shader(shopIM ? m.shop.shader(Impl::facadeDefs() + (ltW ? m.litter.defines(0, true) : "")) : ltW ? m.litterShader() : m.shader); if (ltW) m.litter.bind(nm, 0, true);
      const std::string page = geo::wallPageOf(style);
      std::string stone = page; if (stone.size() > 4 && stone.compare(stone.size() - 4, 4, "-far") == 0) stone.resize(stone.size() - 4);
      const Vector2 sp = stonePage(stone); const auto gl = glassLook(stone);
      nm->set_shader_parameter("stoneKind", sp.x); nm->set_shader_parameter("pageCourses", sp.y); nm->set_shader_parameter("wallStuff", geo::wallStuffOf(stone));
      nm->set_shader_parameter("glassMix", Vector4(gl[0], gl[1], gl[2], gl[3])); nm->set_shader_parameter("glassCoat", gl[4]);
      auto pt = m.pageTex.find(page);
      if (pt != m.pageTex.end()) nm->set_shader_parameter("wallTex", pt->second);
      if (m.atlasTex.is_valid()) nm->set_shader_parameter("atlasTex", m.atlasTex);
      nm->set_shader_parameter("flatGround", 0.0f);
      nm->set_shader_parameter("eye", Vector3(0, 1e5f, 0)); nm->set_shader_parameter("camPos", Vector3(0, 1e5f, 0));
      applyLook(nm);
      if (shopIM) m.shop.bind(nm);
      it = m.mats.emplace(style, nm).first;
    }
    return it->second;
  }
  // facade_fine.hpp: the moulded parts of the house fronts round the eye. A tile brings its pieces; a cell of them becomes a mesh when the eye is near, in full or plain, and goes again behind it
  struct FineCell { MeshInstance3D* mi = nullptr; int lod = -1; int64_t tris = 0; }; struct FineTile { std::shared_ptr<geo::facade_fine::Set> set; std::vector<FineCell> cells; };
  std::map<TKey, FineTile> fine; int64_t fineTris = 0, fineMade = 0; double fineMs = 0, fineSaid = 0;
  void fineDrop(const TKey& k) { auto it = fine.find(k); if (it == fine.end()) return; for (auto& c : it->second.cells) if (c.mi) { c.mi->queue_free(); fineTris -= c.tris; } fine.erase(it); }
  void finePut(const TKey& k, std::shared_ptr<geo::facade_fine::Set> s) { fineDrop(k); if (s && !s->cells.empty()) { auto& t = fine[k]; t.set = std::move(s); t.cells.resize(t.set->cells.size()); } }
  void fineFrame(Node3D* root, const Vector3& eye) {   // eye: in the TS frame
    namespace ff = geo::facade_fine; const double q = ff::quality() < 2 ? .55 : 1, t0 = nowMs(); int made = 0; int64_t most = 0;
    for (int pass = 0; pass < 2; pass++) for (auto& kv : fine) for (size_t i = 0; i < kv.second.cells.size(); i++) {   // the near ones first
      FineCell& c = kv.second.cells[i]; const ff::Cell& s = kv.second.set->cells[i]; const double dx = std::max({s.x0 - eye.x, eye.x - s.x1, 0.0}), dz = std::max({s.z0 - eye.z, eye.z - s.z1, 0.0}), d = std::sqrt(dx * dx + dz * dz);
      int want = d < (ff::FF_NEAR + (c.lod == 0 ? ff::FF_KEEP : 0)) * q ? 0 : d < (ff::FF_FAR + (c.lod >= 0 ? ff::FF_KEEP : 0)) * q ? 1 : -1; if (want == c.lod) continue;
      if (want >= 0 && ((pass == 0) != (want == 0) || (made && nowMs() - t0 > 2.0))) continue;
      if (c.mi) { c.mi->queue_free(); c.mi = nullptr; fineTris -= c.tris; c.tris = 0; } c.lod = want; if (want < 0) continue;
      geo::MeshBuilder b; ff::build(b, *kv.second.set, s, want); made++; if (b.indices.empty()) continue; MeshData md = pack(s.style, b); Ref<ArrayMesh> mesh = toMesh(md); mesh->surface_set_material(0, facadeMat(s.style));
      c.mi = memnew(MeshInstance3D); c.mi->set_mesh(mesh); c.mi->set_name("facade_fine"); root->add_child(c.mi); c.tris = (int64_t)b.indices.size() / 3; fineTris += c.tris; most = std::max(most, c.tris);
    }
    if (made) { fineMade += made; fineMs += nowMs() - t0; } if (made && nowMs() - fineSaid > 2000) { fineSaid = nowMs(); std::fprintf(stderr, "[fine] %lld triangles near, %lld cells made, %.2f ms a cell\n", (long long)fineTris, (long long)fineMade, fineMs / std::max<int64_t>(1, fineMade)); if (std::getenv("GP_FINELOG")) { std::map<std::string, std::array<int, 5>> n; for (auto& kv : fine) for (size_t i = 0; i < kv.second.cells.size(); i++) if (kv.second.cells[i].lod == 0) for (const auto& e : kv.second.set->cells[i].p) { auto& q = n[kv.second.set->cells[i].style]; q[0] += e.kind == ff::WINDOW; q[1] += e.kind == ff::WINDOW && (e.flags & ff::HOOD); q[2] += e.kind == ff::CONSOLE; q[3] += e.kind == ff::CORNICE; q[4]++; }
        for (auto& e : n) std::fprintf(stderr, "[fine]   %s: %d windows, %d hoods, %d consoles, %d cornices of %d pieces\n", e.first.c_str(), e.second[0], e.second[1], e.second[2], e.second[3], e.second[4]); } }
  }
  gp::GroundBuilder ground;  // worker
  gp::GroundMats gmats;      // main thread
  vp::VegShared veg;         // worker: the ported vegetation + its asset cache; stats are atomics
  bool simpleGround = false;
  double clockS = 0;
  std::unique_ptr<geo::ride::RideGraph> graph;
  std::unique_ptr<geo::ride::Navigator> nav;
  std::unique_ptr<geo::ride::RiderFrame> frame;
  double TILE = 200;
  std::set<TKey> avail;  // every tile the city has (index.json tiles)
  // ---- streaming (game.ts wantTiles / bring; render/city.ts ingest / forget): the tiles' DATA is held in a ring round the rider, read and ingested on the worker
  int dataRing = 3;                  // tiles within this of the rider's tile are in all three copies (game.ts FULL = VIEW + 2: every tile a built tile or its neighbourhood reads)
  std::set<TKey> ingested;           // worker: in buildCity + the ground City
  std::unique_ptr<geo::ride::CityFreeWorld> freeWorld; std::unique_ptr<geo::ride::FreeRider> freeRider;   // free rider
  std::map<std::string, snd::Places> soundPlaces;   // sound: parks, water, fountains of the tiles here
  struct RideEvt { snd::Places sound; std::unique_ptr<geo::ride::FreeTile> free; bool drop = false; std::string key; geo::TileData t; double tx = 0, ty = 0; int x = 0, z = 0; };
  std::deque<RideEvt> rideIn;        // worker -> main (under mu): the ride copy's tiles in and out, in order
  // game.ts:838 the mid ring's landmarks (gp::LM::ring): each its own build, keyed by its index in ground.lms, built and dropped by the worker as the focus moves
  struct LmEvt { bool drop = false; int id = 0; std::unique_ptr<gp::TileGround> g; };
  std::deque<LmEvt> lmIn;            // worker -> main (under mu), in order
  // worker -> main (under mu): the shared pictures (a wall's page; gmats' textures), each loaded once a ride by the first tile or landmark that needs it. They go ahead of the meshes, for
  // two queues bring those: what was built next could be drawn first, and its material, made once a ride, stayed without its picture
  std::vector<std::pair<std::string, Ref<Image>>> pagesIn, imagesIn;
  void sendPics(std::vector<std::pair<std::string, Ref<Image>>>& pages, std::vector<std::pair<std::string, Ref<Image>>>& images) {
    std::lock_guard<std::mutex> lk(mu); for (auto& q : pages) pagesIn.push_back(std::move(q)); for (auto& q : images) imagesIn.push_back(std::move(q)); pages.clear(); images.clear();
  }
  void takePics() {   // main thread: before any mesh that was taken from a queue gets its material
    decltype(pagesIn) pg, im; { std::lock_guard<std::mutex> lk(mu); pg.swap(pagesIn); im.swap(imagesIn); }
    for (auto& q : pg) pageTex[q.first] = ImageTexture::create_from_image(q.second);
    gmats.addImages(im);
  }
  std::map<int, Node3D*> lmNodes;    // main: the drawn ones
  TKey lmFocus{-999999, -999999}; bool lmTurn = true;  // worker: the focus the ring was last taken at; a landmark build takes every other turn of the tile loop
  std::vector<TKey> dataWanted;      // main -> worker (under mu): the data ring, the ones ahead first
  TKey focus{0, 0}; bool haveFocus = false;
  geo::Point lastFocusAt{0, 0}; bool haveLastFocus = false;
  geo::game::MapGraphFiler filer;    // main: which kept tiles file which map edges (game.ts fileTileEdges / pruneMapGraph)
  long rideIngested = 0, rideForgot = 0, dataForgot = 0, rebuilds = 0, mapPruned = 0;
  double maxRideEvtMs = 0;
  std::atomic<long> fringeTris{0}, fringeTiles{0};  // fringe.ts massing: far-building triangles / tiles that had any (worker -> stats)
  bool trimDue = false; double pieceAt = -1e9; std::atomic<long> trims{0}; std::atomic<double> maxTrimMs{0}, trimT0{0}, trimT1{0};  // worker (-> stats): TRIM_EVERY_S (port-only)
  double fStep = 0, fEvt = 0, fAdopt = 0, fPre = 0, fStream = 0, fDraw = 0;
  double heapAt = 0, heapMb = 0;  // GP_FRAMEDBG: this frame's parts
  std::map<std::string, double> holdBy;
  double unbuiltUnder = 0, unbuiltAhead = 0;  // sim s riding over / towards a tile not drawn yet  // hold seconds by reason (loop.hpp holdWhy)
  std::atomic<long> nData{0}, nEdgesIn{0}, nGrade{0}, nCityEdgesIn{0}, nCityNodes{0}, nLmResolved{0}, nLmPending{0}, nLmById{0};  // worker -> stats
  void publish() {
    nData = (long)ingested.size(); nEdgesIn = (long)buildCity.edgesIn.size(); nGrade = (long)buildCity.gradeRefs.size();
    if (ground.city) { nCityEdgesIn = (long)ground.city->edgesIn.size(); nCityNodes = (long)ground.city->nodes.size(); }
    nLmResolved = ground.lmResolved; nLmPending = (long)ground.pendingLm.size(); nLmById = (long)ground.byIdIndex.size();
  }
  geo::ride::Position start;
  Ref<Image> atlasImage;
  double loadMs = 0;
  // worker <-> main
  std::mutex mu;
  std::vector<TKey> wanted;          // nearest first
  std::set<TKey> claimed;            // taken by the worker, pending, or loaded
  std::deque<std::unique_ptr<TileOut>> pending;
  std::unique_ptr<TileOut> cur;      // main thread: the tile being adopted, a mesh or two per frame
  Node3D* curRoot = nullptr; size_t curIdx = 0;
  std::optional<gp::FarGrid> farGrid;          // city.ts:1358 distantGround's posts (worker, _job) ...
  std::unique_ptr<gp::FarGround> farGround;     // ... and its chunks past the drawn tiles (main thread; ground_far.h)
  std::unique_ptr<gp::FarMassPort> farMass;  // far-massing.ts (quality.h farMass; off by default)
  int farMassMode = 0; double lowX = 1e9, lowZ = 1e9, lowAround = 1e9;   // the land around, for a hilltop's far view
  std::unique_ptr<geo::trace::TraceGrid> trace;  // trace grid: the height grid round the rider (geo/trace_grid.hpp)
  int traceKeep = 6;
  bool busy = false;
  std::atomic<bool> stop{false}, workerDone{false};
  std::function<void(const TileOut&)> onTile;   // (test: tests/world_snap.cpp) worker: a tile just built, while its meshes are still arrays
  std::atomic<long> idles{0};                   // (the same) the worker's turns that found nothing to do
  std::set<std::string> pagesSent;  // worker
  // main thread
  std::map<TKey, Node3D*> tiles;
  std::map<std::string, Ref<ShaderMaterial>> mats;
  Ref<ShaderMaterial> groundMat;
  Ref<Shader> shader;
  gp::ShopInteriorsPort shop;  // shop-interiors.ts: the sheet of rooms, the nearest-24 list of signed shopfronts (shop_interiors_port.h)
  Ref<ImageTexture> atlasTex;
  std::map<std::string, Ref<ImageTexture>> pageTex;
  MeshInstance3D *bikeNode = nullptr;
  Node3D* rider = nullptr;
  bp::Pool blobs;  // life.ts:483 the moving things' blob shadows (blobs_port.h)
  TKey lastWantedAt{INT32_MIN, INT32_MIN};
  // sim
  double dist = 0, holdTotal = 0, startHeld = 0;
  bool startReleased = false; double holdFrom = 0;
  geo::ride::FrameOut out; double drawnY() const { return out.groundY + (freeWorld && !out.riding ? freeWorld->drawnOver(out.at.x, out.at.z, out.groundY) : 0); }   // the bike as drawn: on the flat carriageways that hide what stands lower; rider and first-person eye with it
 
  bool haveOut = false;
  // traffic + crowd (SIM-PORT.md): the ported sims run on the ride graph, drawn as MultiMeshes in the TS frame under `simRoot`
  std::string region;
  std::unique_ptr<geo::sim::Signals> signals;
  std::unique_ptr<geo::sim::Traffic> traffic;
  std::unique_ptr<geo::sim::Crowd> crowd;
  std::unordered_map<int64_t, std::vector<const geo::ride::RideEdge*>> grid;  // 128 m cells by every vertex: the game's city.edgesNear
  std::vector<const geo::ride::RideEdge*> nearEdges;
  geo::Point nearAt{1e9, 1e9};
  // the map graph (game/map_graph.hpp) the sims run on, and the real game loop (game/loop.hpp); lit junctions arrive with the adopted tiles (main thread)
  std::unique_ptr<geo::ride::RideGraph> mapGraph;
  std::unique_ptr<geo::game::GameLoop> loop;
  std::unique_ptr<geo::game::DeliveryGlue> dglue;    // the destinations (game/deliveries.hpp): the delivery game, auto-accepted as on the platform (mode 'trainer')
  std::unique_ptr<geo::game::DeliveryDriver> ddrv;
  std::set<double> litIds;
  std::set<TKey> litTiles;
  std::vector<const geo::ride::RideEdge*> nearBuf;
  long simSteps = 0, nCars = 0, nBuses = 0, nTwo = 0, nWalk = 0, nCycle = 0, maxCars = 0, maxWalk = 0, maxTwo = 0;
  double simMs = 0, maxSimMs = 0, drawMs = 0;
  struct Fleet { MultiMeshInstance3D* node = nullptr; Ref<MultiMesh> mm; int cap = 0; PackedFloat32Array buf; int n = 0; };
  Fleet fCar, fBus, fTwo, fWalk, fCycle;
  Fleet fKickFar, fLook[2][geo::scooters::LOOKS]; std::unordered_map<long, std::vector<geo::scooters::Parked>> parkedTwos;   // scooters.hpp: the kick scooters further off, the motor scooters by nearness and look; what stands parked, a tile
  Fleet fMotoFar[2]; bool motos = false; std::unordered_map<long, std::array<double, 2>> motoRoll;   // the motorcycles further off (moto.hpp); how far each one's wheels have turned, and its speed
  Fleet fTwoM[4];  // two_wheelers.hpp: one procedural machine mesh per type (kick, vespa, moto, cruiser) when scooters are on (quality.h scooters; GP_NOSCOOTERS=1 = the box stand-in fTwo)
  bool scoot = false;
  struct RideAt { int kind; long id; double x, y, z, heading, pitch, roll; };
  geo::twowheel::LeanTracks lean;  // two-wheelers.ts:121 each two-wheeler's heading and roll, for the lean into its turns
  std::vector<RideAt> ridePending;  // this frame's two-wheelers, their riders drawn after CrowdFleet::begin (which zeroes the frame's instances)
  bool ridersFitted = false;  // the machines rebuilt round the first rider body of each pose (two-wheelers.ts:153), once those bodies are baked
  gp::Litter litter; gp::Leaves leaves; Ref<Shader> litterSh;
  Ref<Shader> litterShader() { if (litterSh.is_null()) { litterSh.instantiate(); litterSh->set_code(String(("shader_type spatial;\nrender_mode unshaded, cull_back, depth_draw_opaque, fog_disabled;\n" + facadeDefs() + litter.defines(0, true) + "#include \"res://shaders/port/facade-material.gdshaderinc\"\n").c_str())); } return litterSh; }
  static const char* phoneRoom() {   // drawn rooms behind the shops' own panes, where a phone has no pictures of them (facade-material.gdshaderinc PHONE_ROOM; GP_NOTOLD=1: plain brown, as before)
#ifdef __EMSCRIPTEN__
    return "";   // (the browser's: tools/lite_shaders.py)
#else
    return gq::cfg().mobile && !gq::cfg().shopInteriors && !std::getenv("GP_NOTOLD") ? "#define PHONE_ROOM 1\n" : "";
#endif
  }
  static std::string facadeDefs() { return (gq::cfg().facadeDetail > 1 ? "#define FACADE_DETAIL 2\n" : "") + std::string(phoneRoom()); }   // near walls (quality.h)
  double feltFov = 0;   // speedlines.ts fovFor: the view opens with speed (degrees more)
  gp::Rain rain; gp::Splash splash; gp::Air air; gp::SignalLamps lamps; gp::Beacon beacon; gp::EiffelNight eiffelNight; Node3D* simRoot = nullptr;
  std::unique_ptr<cityport::CastRiders> castR;   // people: cast_riders.cpp, those who ride, push or roll
  std::unique_ptr<cityport::CastFleet> castF;   // people: cast_port.cpp, the dressed people on foot (null with GP_OLDPEOPLE=1)
  std::unique_ptr<cityport::CrowdFleet> crowdF;  // crowd_port.cpp: real avatarkit bodies for the walkers and the rider (null with GP_CROWDBOXES=1: the box placeholders)
  StatuePool* statuePool = nullptr;  // statues_port.cpp: the GLB statues on their pedestals and Versailles's vases, a child of simRoot (null with GP_NOSTATUES=1)
  std::unique_ptr<cityport::SkylinePort> skyline;  // skyline_port.cpp: the bay's far clusters seen from San Francisco (null with GP_NOFARCLUSTERS=1 or off San Francisco)
  std::unique_ptr<cityport::BalloonPort> balloons;  // balloons_port.cpp: the Ballon de Paris and the Vasque on their cables (null with GP_NOBALLOONS=1 or outside Paris)
  std::unique_ptr<cityport::FerrisPort> ferris;  // ferris_port.cpp: the SkyStar wheel / La Grande Roue de Paris, turning (null with GP_NOFERRIS=1 or in a city with none)
  std::unique_ptr<cityport::BoatFleet> boatFleet;  // boats_port.cpp: the boats going to and fro on the Seine / the Bay (null with GP_NOBOATS=1)
  std::unique_ptr<cityport::SkyLife> skyLife;  // sky_life_port.cpp: aircraft.ts's sky and birds.ts's scenery birds (null with GP_NOAIRCRAFT=1 and GP_NOBIRDS=1)
  std::unique_ptr<cityport::TramFleet> trams;  // trams_port.cpp: the streetcars / cable cars / light rail (null with GP_NOTRAMS=1)
  geo::sim::bridgecars::Cars bridgeCars;
  std::unique_ptr<cityport::CarFleet> cars;  // cars_port.cpp: real carkit bodies for the traffic (null with GP_CARBOXES=1: the box placeholders)
  double camY = 2, camFx = 0, camFy = 0, camFz = 1;  // (and its height and forward, for the sky's life)
  int lastAxis = 0; bool fpvOn = false, fpvStaged = false; Transform3D stagedEye; double fpvHeading = 0; bool fpvAimed = false; float fpvLook[9] = {}; float chaseFov = 0, chaseNear = 0;   // first person, and the chase camera's lens to put back
  double camX = 0, camZ = 0; bool haveCam = false;  // the camera in the TS frame, for the cars' near/far split
  // stats
  long built = 0, unloaded = 0, dropped = 0, nanFrames = 0, stalls = 0, frames = 0;
  // game.ts:4083 / :4144 hud.banner after a bump (loop.hpp bumpBanner): the HUD shows it for BANNER_MS when bump_seq changes
  double tumbleTotal = 0;  // sim s spent tumbling (the RIDE-BUMPS line)
  long bumpSeq = 0; std::string bumpTitle, bumpSub; double bannerMs = geo::game::BANNER_MS;
  bool ridesMoved = false;   // the big wheel and the balloons likewise (moveRides)
  bool tramsMoved = false;   // the rail vehicles have already moved and been drawn this frame (moveTrams)
  geo::game::TransitLights transitLights;   // green lights for the tram he sits in
  std::unique_ptr<geo::game::TransitLoop> transit;   // game/transit_loop.hpp: riding the vehicles
  std::map<std::string, int64_t> trisBy;  // cumulative triangles adopted, by category
  double maxFrameMs = 0, maxAdoptMs = 0, maxTileMs = 0, sumTileMs = 0, stillFor = 0, stillMax = 0, maxSpeed = 0;
  bool stallOpen = false;
  double simT() const { return loop ? loop->simT : 0; }
};


// ---- traffic + crowd ------------------------------------------------------------------------------------------------------------
namespace {
TUNE(int, CAP_CAR, 700); TUNE(int, CAP_BUS, 120); TUNE(int, CAP_TWO, 200); TUNE(int, CAP_WALK, 900); TUNE(int, CAP_CYCLE, 250);
TUNE(int, RIDE_VARIANTS, 1);  // two-wheelers.ts:50 VARIANTS: kit bodies per ride pose (each is ~5 draw calls in the TS; one MultiMesh here)
}  // namespace

static void makeFleet(Node3D* root, RidePort::Impl::Fleet& f, const char* name, Ref<ArrayMesh> mesh, Ref<Shader> sh, int cap) {
  f.cap = cap;
  f.mm.instantiate(); f.mm->set_transform_format(MultiMesh::TRANSFORM_3D); f.mm->set_use_colors(false); f.mm->set_use_custom_data(true);
  f.mm->set_mesh(mesh); f.mm->set_instance_count(cap); f.mm->set_visible_instance_count(0);
  f.mm->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 2000, 40000)));
  Ref<ShaderMaterial> mat; mat.instantiate(); mat->set_shader(sh); mesh->surface_set_material(0, mat);
  f.buf.resize((int64_t)cap * 16);
  f.node = memnew(MultiMeshInstance3D); f.node->set_name(name); f.node->set_multimesh(f.mm);
  f.node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
  root->add_child(f.node);
}
// one instance: yaw (heading), pitch (nose up), scale (sx, sy, sz), custom colour data
static inline void putInstance(RidePort::Impl::Fleet& f, double x, double y, double z, double heading, double pitch, double sx, double sy, double sz, float c0, float c1, float c2, float c3, double roll = 0) {
  if (f.n >= f.cap) return;
  const Basis b = Basis(Vector3(0, 1, 0), (float)heading) * Basis(Vector3(1, 0, 0), (float)-pitch) * Basis(Vector3(0, 0, 1), (float)roll);   // two-wheelers.ts:244 RotationYawPitchRoll: roll first, then pitch, then yaw
  const Vector3 a = b.get_column(0) * (float)sx, u = b.get_column(1) * (float)sy, w = b.get_column(2) * (float)sz;
  float* d = f.buf.ptrw() + (int64_t)f.n * 16;
  d[0] = a.x; d[1] = u.x; d[2] = w.x; d[3] = (float)x;
  d[4] = a.y; d[5] = u.y; d[6] = w.y; d[7] = (float)y;
  d[8] = a.z; d[9] = u.z; d[10] = w.z; d[11] = (float)z;
  d[12] = c0; d[13] = c1; d[14] = c2; d[15] = c3;
  f.n++;
}
static inline void flushFleet(RidePort::Impl::Fleet& f) {
  f.mm->set_buffer(f.buf);  // (the buffer is cap*16 floats: ~45 KB for the walkers)
  f.mm->set_visible_instance_count(f.n);
}

namespace {
TUNE(double, PARKED_TWO_RANGE, 90); TUNE(double, PARKED_TWO_NEAR, 14); TUNE(double, PARKED_TWO_UP, .15);   // m from the camera within which parked scooters and motorcycles are drawn, and drawn in full; the pavement over the terrain (city_clutter.hpp's furniture)
static RidePort::Impl::Fleet& machineFleet(RidePort::Impl& m, int kind, int look, bool close) { return kind == geo::twowheel::VESPA_K ? m.fLook[close ? 0 : 1][look] : close ? m.fTwoM[kind] : kind == geo::twowheel::KICK_K ? m.fKickFar : m.fMotoFar[kind - 2]; }
/** the trains, trams and cable cars step and draw. With the rider aboard one it runs BEFORE his own steps (game/ride_clock.hpp), else his camera stands where the car was a frame ago and the car jerks before it */
void moveTrams(RidePort::Impl& m, double dt) {
  using geo::sim::Obst; using geo::sim::Vehicle; using geo::sim::Walker;
  geo::CityData* rc = &m.rideCity;
  if (m.trams) {  // game.ts:4167 life.update(dt, traffic.all.filter(!tunnels.hides), crowd.all, at, ..., focus): the trains step and draw (trams_port.cpp)
    static std::vector<Obst> vs, ws; vs.clear(); ws.clear();
    for (auto& vp : m.traffic->all()) { const Vehicle& v = *vp; if (m.gmats.L && gp::layersHides(*m.gmats.L, v.edgeId)) continue; vs.push_back({v.at.x, v.at.z, v.size ? v.size->len : 4.4, v.size ? v.size->wid : 1.9, v.speed, v.heading}); }
    for (auto& wp : m.crowd->all()) { const Walker& w = *wp; if (m.gmats.L && gp::layersHides(*m.gmats.L, w.edgeId)) continue; ws.push_back({w.at.x, w.at.z}); }
    const geo::Point at = m.haveOut ? m.out.at : geo::Point{m.camX, m.camZ};
    if (m.haveCam) m.trams->setEye(m.camX, m.camZ);
    m.trams->update(dt, vs, ws, at, at, [rc](double x, double z) { return rc->heightAt(x, z); });
  }
}

/** the balloons rise and fall, the wheel turns (balloons.ts, ferris.ts update); aboard one BEFORE the rider's steps, as moveTrams */
void moveRides(RidePort::Impl& m, double dt) {
  const double x = m.haveOut ? m.out.at.x : m.camX, z = m.haveOut ? m.out.at.z : m.camZ; if (m.balloons) m.balloons->update(dt, x, z); if (m.ferris) m.ferris->update(dt, x, z);
}

void drawSims(RidePort::Impl& m, double dtDraw) {
  using namespace geo::sim;
  const double t0 = nowMs();
  geo::CityData* rc = &m.rideCity;
  // Who stands where: the deck or the ground at the height `feet` of the one being drawn (the decks: CityFreeWorld::standAt). NAN: his height is not known, the ground
  double feet = NAN; const geo::ride::CityFreeWorld* decks = m.freeWorld.get();
  const auto stand = [rc, decks, &feet](double x, double z) { const double T = rc->heightAt(x, z); return decks ? decks->standAt(x, z, std::isnan(feet) ? T : feet) : T; };
  auto ground = [rc](const std::optional<double>& y, double x, double z) { return y ? *y : rc->heightAt(x, z); };
  m.fCar.n = m.fBus.n = m.fTwo.n = m.fWalk.n = m.fCycle.n = 0;
  for (auto& t : m.fTwoM) t.n = 0; for (auto& t : m.fMotoFar) t.n = 0; m.fKickFar.n = 0; for (auto& q : m.fLook) for (auto& t : q) t.n = 0;
  // life.ts:483 blob: lay one under something `height` tall, `long` by `wide` on the ground (a carkit car lays its own, spec-sized, in CarFleet::draw: street-fleet.ts:381;
  // the box stand-ins and two-wheelers use the vehicle's size and the TS fallback heights)
  const double blobR = gq::cfg().blobRange;
  const auto& blobGround = stand;
  const auto nearCam = [&](double x, double z) { return std::hypot(x - m.camX, z - m.camZ) < blobR; };  // street-fleet.ts:110 BLOB_M
  // GP_PROFILE: where a slow draw went (printed when the whole draw passes 30 ms)
  char dsmBuf[256]; int dsmLen = 0; double dsmT = nowMs();
  auto DSM = [&](const char* n) { if (!geo::profOn() && !geo::stage::on()) return; const double t = nowMs(); geo::stage::add(n, t - dsmT); if (dsmLen < 220) dsmLen += std::snprintf(dsmBuf + dsmLen, sizeof dsmBuf - dsmLen, " %s=%.1f", n, t - dsmT); dsmT = t; };
  if (!m.tramsMoved) m.blobs.begin();
  m.lean.beginFrame(); m.rain.cars.clear(); m.splash.movers.clear();
  if (m.cars) m.cars->begin(dtDraw, m.camX, m.camZ, m.haveCam);
  for (auto& vp : m.traffic->all()) {
    Vehicle& v = *vp;
    if (m.gmats.L && gp::layersHides(*m.gmats.L, v.edgeId)) continue;  // game.ts:4167 life.update(traffic.all.filter(!tunnels.hides(v.edgeId)))
    const double y = feet = ground(v.y, v.at.x, v.at.z), pitch = v.slope ? std::atan(*v.slope) : 0;
    if (gq::cfg().splash > 0 && nearCam(v.at.x, v.at.z)) { const bool two = v.ride != TwoWheel::None; const Size q = v.size ? *v.size : v.kind == VehicleKind::Bus ? SIZE_bus : two ? TWO_SIZE[(int)v.ride] : SIZE_car; m.splash.movers.push_back({(long)v.id, two ? 0 : 1, v.at.x, y, v.at.z, v.heading, v.speed, q.len, q.wid}); }
    if (m.rain.splashes() && nearCam(v.at.x, v.at.z)) { const bool bus = v.kind == VehicleKind::Bus; const Size q = v.size ? *v.size : bus ? SIZE_bus : v.ride != TwoWheel::None ? TWO_SIZE[(int)v.ride] : SIZE_car; m.rain.cars.push_back({v.at.x, v.at.z, y, v.heading, v.speed, q.len, q.wid, bus ? 3.1 : v.ride != TwoWheel::None ? 1.0 : 1.45}); }   // roofs that drops burst on, wheels that throw spray
    if (m.blobs.on() && nearCam(v.at.x, v.at.z) && !(m.cars && v.ride == TwoWheel::None)) {  // life.ts:518 (a carkit car lays its own, spec-sized: CarFleet::draw, street-fleet.ts:381)
      const bool bus = v.kind == VehicleKind::Bus;
      const Size bs = v.size ? *v.size : bus ? SIZE_bus : v.ride != TwoWheel::None ? TWO_SIZE[(int)v.ride] : SIZE_car;
      m.blobs.push(v.at.x, v.at.z, v.heading, bs.len, bs.wid, bus ? 3.2 : v.ride != TwoWheel::None ? 1.6 : 1.4, blobGround);
    }
    const float cr = (float)v.colour[0], cg = (float)v.colour[1], cb = (float)v.colour[2];
    if (m.cars && v.ride == TwoWheel::None) {  // street-fleet.ts: carkit near the camera, the box stand-in beyond FAR_M
      if (m.cars->draw(v, stand)) continue;
      const float* pc = m.cars->paint(); const Size sz = *v.size;
      putInstance(m.cars->tall() ? m.fBus : m.fCar, v.at.x, y, v.at.z, v.heading, pitch, sz.wid, 1, sz.len, pc[0], pc[1], pc[2], 0);
      continue;
    }
    if (v.kind == VehicleKind::Bus) { const Size sz = v.size ? *v.size : SIZE_bus; putInstance(m.fBus, v.at.x, y, v.at.z, v.heading, pitch, sz.wid, 1, sz.len, cr, cg, cb, 0); }
    else if (v.ride != TwoWheel::None && m.scoot) {
      if (m.haveCam && std::hypot(v.at.x - m.camX, v.at.z - m.camZ) > RIDE_RANGE) continue;   // two-wheelers.ts:198 RANGE: further than this from the camera, neither machine nor rider is drawn (no impostor in the TS)
      double roll = m.lean.step((long)v.id, v.heading, v.speed, dtDraw); if (m.castR) roll = m.castR->leanOf((int)v.ride, (long)v.id, v.speed, roll, dtDraw);   // two-wheelers.ts:233 leaning into the turn
      const double* pc = geo::twowheel::paintOf((geo::twowheel::Kind)(int)v.ride, (double)v.id);   // :259 the vehicle's own frame colour
      if (m.motos) {
        const int kind = (int)v.ride, look = geo::scooters::lookOf((double)v.id); if (kind == geo::twowheel::VESPA_K) pc = geo::scooters::paintOf(look, (double)v.id); const double wr = kind == geo::twowheel::MOTO_K ? geo::twowheel::MotoC().wheelR : kind == geo::twowheel::CRUISER_K ? geo::twowheel::CruiserC().wheelR : geo::scooters::wheelR(kind, look);
        if (m.motoRoll.size() > 2000) m.motoRoll.clear(); auto& w = m.motoRoll[(long)v.id]; const bool brakes = v.speed < w[1] - 0.6 * dtDraw || v.speed < 0.2; w[0] = std::fmod(w[0] + v.speed * dtDraw / wr, 2 * M_PI); w[1] = v.speed;
        const bool close = !m.haveCam || std::hypot(v.at.x - m.camX, v.at.z - m.camZ) < MOTO_NEAR; putInstance(machineFleet(m, kind, look, close), v.at.x, y, v.at.z, v.heading, pitch, 1, 1, 1, (float)pc[0], (float)pc[1], (float)pc[2], (float)(w[0] + (brakes ? 100 : 0)), roll);
      } else
      putInstance(m.fTwoM[(int)v.ride], v.at.x, y, v.at.z, v.heading, pitch, 1, 1, 1, (float)pc[0], (float)pc[1], (float)pc[2], 0, roll);  // two-wheelers.ts machine(): true size
      if (m.ridersFitted && m.crowdF) m.ridePending.push_back({(int)v.ride, (long)v.id, v.at.x, y, v.at.z, v.heading, pitch, roll});  // two-wheelers.ts:247 its rider at the mount (drawn once the crowd's begin() has cleared the frame)
    }
    else if (v.ride != TwoWheel::None) { const Size sz = v.size ? *v.size : TWO_SIZE[(int)v.ride]; putInstance(m.fTwo, v.at.x, y, v.at.z, v.heading, pitch, sz.wid, 1, sz.len, cr, cg, cb, 0); }
    else { const Size sz = v.size ? *v.size : SIZE_car; putInstance(m.fCar, v.at.x, y, v.at.z, v.heading, pitch, sz.wid, 1, sz.len, cr, cg, cb, 0); }
  }
  m.lean.endFrame();   // two-wheelers.ts:258
  if (m.motos && m.haveCam) for (auto& kv : m.parkedTwos) for (const auto& q : kv.second) {   // the parked ones (scooters.hpp)
    const double d = std::hypot(q.x - m.camX, q.z - m.camZ); if (d > PARKED_TWO_RANGE) continue; feet = q.y; const double tx = std::sin(q.yaw) * .65, tz = std::cos(q.yaw) * .65, yf = stand(q.x + tx, q.z + tz), yb = stand(q.x - tx, q.z - tz), y = (yf + yb) / 2 + PARKED_TWO_UP;   // (both wheels down on a slope)
    putInstance(machineFleet(m, q.kind, q.look, d < PARKED_TWO_NEAR), q.x, y, q.z, q.yaw, std::atan2(yf - yb, 1.3), 1, 1, 1, (float)q.paint[0], (float)q.paint[1], (float)q.paint[2], -1, q.roll); if (m.blobs.on() && nearCam(q.x, q.z)) m.blobs.push(q.x, q.z, q.yaw, 1.8, .6, 1.1, blobGround);
  }
  DSM("cars.draw");
  if (m.cars && m.buildCity.profile->surface.longDecks) m.bridgeCars.keep = m.buildCity.profile->traffic.side, m.bridgeCars.each(dtDraw, m.camX, m.camZ, [&](Vehicle& v) { m.cars->draw(v, [&v](double, double) { return *v.y; }); });   // the Golden Gate's lanes
  feet = NAN; if (m.cars) { m.cars->drawParked(stand, m.haveOut ? m.out.at.x : m.camX, m.haveOut ? m.out.at.z : m.camZ); m.cars->end(); }
  DSM("parked.draw");
  if (m.crowdF) m.crowdF->begin(dtDraw, m.haveOut ? m.out.at.x : m.camX, m.haveOut ? m.out.at.z : m.camZ);
  if (m.scoot && m.crowdF && !m.ridersFitted) {   // two-wheelers.ts:151 the machines fitted to the first body of each pose: rebuilt (stand-in rider boxes gone) once all three poses have their body
    geo::twowheel::Fit fit[4]; bool all = true;
    const bool dressed = m.castR && m.castR->ready() && m.castF->ready(); for (int k = 0; k < 4; k++) if (dressed) fit[k] = cityport::CastRiders::fit(k); else all = all && m.crowdF->rideFit(k, fit[k]);   // people
    if (all) {
      for (int k = 0; k < 4; k++) {
        Ref<ArrayMesh> nm = machineMesh(k, &fit[k]);
        nm->surface_set_material(0, m.fTwoM[k].mm->get_mesh()->surface_get_material(0));
        m.fTwoM[k].mm->set_mesh(nm);
      }
      if (Ref<Shader> sh = ResourceLoader::get_singleton()->load("res://shaders/port/moto.gdshader"); sh.is_valid()) {   // the port's motorcycles
        Ref<ShaderMaterial> mat; mat.instantiate(); mat->set_shader(sh);
        for (int k = 2; k < 4; k++) { Ref<ArrayMesh> a = motoMesh(k, fit[k], 2), b = motoMesh(k, fit[k], 1); a->surface_set_material(0, mat); m.fTwoM[k].mm->set_mesh(a); makeFleet(m.simRoot, m.fMotoFar[k - 2], k == 2 ? "motos_far" : "cruisers_far", b, sh, CAP_TWO); b->surface_set_material(0, mat); m.fMotoFar[k - 2].n = 0; }
        const auto fleetOf = [&](RidePort::Impl::Fleet& f, const char* name, const geo::moto::Mesh& b) { Ref<ArrayMesh> a = motoArrays(b); makeFleet(m.simRoot, f, name, a, sh, CAP_TWO); a->surface_set_material(0, mat); f.n = 0; };   // scooters.hpp
        { using namespace geo::twowheel; const Mount k0 = mountFor(KICK_K, &fit[0]), k1 = mountFor(VESPA_K, &fit[1]); Ref<ArrayMesh> a = motoArrays(geo::scooters::build(KICK_K, k0, 2)); a->surface_set_material(0, mat); m.fTwoM[0].mm->set_mesh(a); fleetOf(m.fKickFar, "scooters_far", geo::scooters::build(KICK_K, k0, 1));
          for (int far = 0; far < 2; far++) for (int l = 0; l < geo::scooters::LOOKS; l++) fleetOf(m.fLook[far][l], ((far ? "vespas_far_" : "vespas_") + std::to_string(l)).c_str(), geo::scooters::build(VESPA_K, k1, 2 - far, l)); }
        m.motos = true;
      }
      m.ridersFitted = true;
    }
  }
  if (m.castF) {   // people
    static std::vector<geo::sim::StrollCar> cars; cars.clear(); const double ex = m.haveCam ? m.camX : m.out.at.x, ez = m.haveCam ? m.camZ : m.out.at.z; for (auto& vp : m.traffic->all()) { const Vehicle& v = *vp; if (std::fabs(v.at.x - ex) < 130 && std::fabs(v.at.z - ez) < 130) cars.push_back({v.at.x, v.at.z, std::sin(v.heading) * v.speed, std::cos(v.heading) * v.speed}); }
    geo::sim::StrollRider rd; rd.on = m.haveOut && !m.out.riding; if (m.haveOut) { rd.x = m.out.at.x; rd.z = m.out.at.z; rd.heading = m.out.pose.heading; rd.speed = m.out.state.speed; } m.castF->begin(dtDraw, ex, ez, *m.crowd, cars, rd);
    if (static const char* n = std::getenv("GP_DUMMIES"); n && m.castF->ready() && m.haveOut) { static bool stood = false; if (!stood) { stood = true; for (int k = 0; k < std::atoi(n); k++) { const double x = m.out.at.x + 3 + k * .85, z = m.out.at.z + 3; m.castF->mannequin(x, rc->heightAt(x, z), z, 3.1, 40 + k); if (!k) std::fprintf(stderr, "dummies: x=%.1f z=%.1f\n", x + (std::atoi(n) - 1) * .425, z); } } }   // (test aid) GP_DUMMIES=n: shop dummies in a row beside the start
  }
  const bool dressed = m.castR && m.castF && m.castF->ready() && (m.castR->begin(dtDraw), m.castR->ready());   // people: everybody who rides, too
  if (m.crowdF) { if (dressed) m.crowdF->castUp(); for (const auto& r : m.ridePending) if (dressed) m.castR->drive(r.kind, r.id, r.x, r.y, r.z, r.heading, r.pitch, r.roll); else m.crowdF->drawRide(r.kind, r.id, r.x, r.y, r.z, r.heading, r.pitch, r.roll); }
  m.ridePending.clear();
  const cityport::CastFleet::Ground castGround = stand;   // people
  for (auto& wp : m.crowd->all()) {
    const Walker& w = *wp;
    if (m.gmats.L && gp::layersHides(*m.gmats.L, w.edgeId)) continue;  // game.ts:4155 crowd.all.filter(!tunnels.hides(w.edgeId))
    const double y = feet = ground(w.y, w.at.x, w.at.z), k = w.height > 0 ? w.height / 1.75 : 1;
    if (gq::cfg().splash > 0 && nearCam(w.at.x, w.at.z)) m.splash.movers.push_back({-1 - (long)w.id, w.kind == WalkerKind::Cycle ? 0 : 2, w.at.x, y, w.at.z, w.heading, w.speed, 1.7, 0.3});
    if (m.castF) if (const auto* b = m.castF->draw(w, y, castGround)) { if (m.blobs.on() && nearCam(b->x, b->z)) m.blobs.push(b->x, b->z, b->yaw, 1.0, 0.8, 1.7 * w.height, blobGround); if (m.crowdF && w.dog) { Walker held = w; held.at.x = b->x; held.at.z = b->z; held.heading = b->yaw; m.crowdF->dog(held, y); if (dressed) m.castR->note(19, b->x, b->z, b->yaw); } continue; }   // people
    if (double at[3]; dressed && m.castR->walker(w, y, (bool)w.y, castGround, at)) { if (m.blobs.on() && nearCam(at[0], at[1])) m.blobs.push(at[0], at[1], at[2], w.kind == WalkerKind::Cycle ? 1.8 : 1.0, 0.7, 1.7 * w.height, blobGround); continue; }
    if (m.blobs.on() && nearCam(w.at.x, w.at.z)) m.blobs.push(w.at.x, w.at.z, w.heading, 1.0, 0.8, 1.7 * w.height, blobGround);  // life.ts:526 (everyone gets a shadow, the real bodies included)
    if (m.crowdF && m.crowdF->draw(w, y)) continue;   // crowd-baked.ts update: a body in range, else the box
    if (m.castF) continue;   // people: too far, or not loaded yet: nobody rather than a box without a face
    const float top = (float)hexNum(w.look.top), bot = (float)hexNum(w.look.bottom), skin = (float)hexNum(w.look.skin);
    const double bob = w.kind == WalkerKind::Cycle ? 0 : std::fabs(std::sin(w.phase)) * 0.03;
    putInstance(w.kind == WalkerKind::Cycle ? m.fCycle : m.fWalk, w.at.x, y + bob, w.at.z, w.heading, 0, k, k, k, top, bot, skin, 0);
  }
  if (static const bool dl = std::getenv("GP_DECKLOG") != nullptr; dl && m.haveOut) { static double left = 0; if ((left -= dtDraw) < 0) { left = 2; int n = 0, near = 0, view = 0, wheels = 0; const double hs_ = std::sin(m.out.pose.heading), hc_ = std::cos(m.out.pose.heading); const Walker* q = nullptr; double best = 1e9; for (auto& wp : m.crowd->all()) { const auto& e = m.mapGraph->edge(wp->edgeId); if (!m.crowd->longDeck(e)) continue; n++; const double d = std::hypot(wp->at.x - m.out.at.x, wp->at.z - m.out.at.z); if (d < 60) near++; { const double f_ = (wp->at.x - m.out.at.x) * hs_ + (wp->at.z - m.out.at.z) * hc_; if (d < 120 && f_ > 0.8 * d) { view++; if (wp->kind == WalkerKind::Cycle) wheels++; } } if (d < best) best = d, q = wp.get(); }
    std::printf("decklog all %d deck %d within60 %d nearest %.1f y %.2f ground %.2f rider %.1f %.1f y %.2f walker %.1f %.1f kind %d view %d wheels %d speed %.2f tumble %d\n", (int)m.crowd->all().size(), n, near, best, q && q->y ? *q->y : -999., q ? rc->heightAt(q->at.x, q->at.z) : 0., m.out.at.x, m.out.at.z, m.out.groundY, q ? q->at.x : 0., q ? q->at.z : 0., q ? (int)q->kind : -1, view, wheels, m.out.state.speed, m.loop && m.loop->tumbleRoll() ? 1 : 0); std::fflush(stdout); } }
  feet = NAN; if (m.crowdF) gp::courtPlayersTick(m.simRoot, dtDraw, m.haveOut ? m.out.at.x : m.camX, m.haveOut ? m.out.at.z : m.camZ, [&](const Walker& w) { if (m.blobs.on() && nearCam(w.at.x, w.at.z)) m.blobs.push(w.at.x, w.at.z, w.heading, 1.0, 0.8, 1.7 * w.height, blobGround); const double cy = stand(w.at.x, w.at.z); if (!dressed || !m.castF->draw(w, cy, castGround)) m.crowdF->draw(w, cy); else m.castR->note(20, w.at.x, w.at.z, w.heading); }, stand);  // game.ts:4157 the games on the courts
  if (m.haveOut) feet = m.out.groundY;
  if (m.blobs.on() && m.haveOut) m.blobs.push(m.out.at.x, m.out.at.z, m.out.pose.heading, 2.0, 0.7, 1.6, blobGround);  // life.ts:746 the rider
  if (m.crowdF) { if (m.haveOut) m.crowdF->rider(m.out.state.crank, m.out.state.speed, m.out.state.coasting, m.out.pose.steer);
    if (dressed && m.haveOut && std::isfinite(m.out.at.x) && std::isfinite(m.out.groundY)) {   // people: the player, in the frame his node is given further down this tick
      const geo::ride::FrameOut& o = m.out; const std::optional<double> tumble = m.loop ? m.loop->tumbleRoll() : std::nullopt; const Basis b = Basis(Vector3(0, 1, 0), (float)o.pose.heading) * Basis(Vector3(0, 0, 1), (float)(tumble ? *tumble : o.pose.lean)) * Basis(Vector3(1, 0, 0), (float)-o.pitch); const float at[3] = {(float)o.at.x, (float)(m.drawnY() + BOB_BIKE * o.bob), (float)o.at.z};
      cityport::CastRiders::Player p; p.crank = o.state.crank; p.speed = o.state.speed; p.steer = o.pose.steer; p.slope = std::tan(o.pitch); p.first = m.fpvOn; p.aimed = m.fpvOn && m.fpvAimed; if (p.aimed) std::memcpy(p.look, m.fpvLook, sizeof p.look); p.standing = o.standing; p.hidden = o.riderHidden; for (int r = 0; r < 3; r++) { for (int k = 0; k < 3; k++) p.T[r * 4 + k] = (float)b.rows[r][k]; p.T[r * 4 + 3] = at[r]; } m.castR->player(p); double e[3]; if (m.castR->eye(e)) { m.crowdF->riderElsewhere(m.castR->playerBike(), e); float sk[3], cl[3]; if (m.castR->sleeves(sk, cl)) m.crowdF->riderArms(p.first && p.aimed && !p.standing && !p.hidden, p.T, p.look, sk, cl, p.steer); } }
    m.crowdF->end(); }
  DSM("folk.draw");
  flushFleet(m.fCar); flushFleet(m.fBus); flushFleet(m.fTwo); if (m.scoot) for (auto& t : m.fTwoM) flushFleet(t); if (m.motos) { for (auto& t : m.fMotoFar) flushFleet(t); const auto some = [](RidePort::Impl::Fleet& t) { if (t.n || t.mm->get_visible_instance_count()) flushFleet(t); }; some(m.fKickFar); for (auto& q : m.fLook) for (auto& t : q) some(t); } flushFleet(m.fWalk); flushFleet(m.fCycle);
  DSM("flush");
  if (!m.tramsMoved) moveTrams(m, dtDraw); m.tramsMoved = false;
  DSM("trams");
  if (m.statuePool) m.statuePool->tick(dtDraw, m.haveCam ? m.camX : m.haveOut ? m.out.at.x : m.camX, m.haveCam ? m.camZ : m.haveOut ? m.out.at.z : m.camZ);  // game.ts:4343 statues.update(camera.position): the nearest figures to the camera (not the rider: a fixed shot camera kept the rider's), loaded off-thread, placed a few a tick
  { static std::vector<gp::CableCar> cars; cars.clear(); if (m.trams) for (const auto& c : m.trams->sim().transitBodies) cars.push_back({c.x, c.y, c.z, c.heading, c.pitch, c.len, (double)c.seed, (int)c.kind});  // beach-crowd.ts, buskers.ts, cable-riders.ts update
    gp::peopleTick(m.simRoot, dtDraw, m.haveCam || !m.haveOut ? m.camX : m.out.at.x, m.haveCam || !m.haveOut ? m.camZ : m.out.at.z, cars, /* round the eye, as the cast (a picture, a film or a tour away from the rider had an empty beach) */ stand); }
  if (m.simRoot && m.ground.city && rc->terrain && rc->proj) {   // zoo.ts, game.ts:1162
    if (!gp::zooHas(m.simRoot)) gp::zooInit(m.simRoot, m.root, *rc->proj, m.ground.city->profile->places<geo::places::ZooHerds>(), m.ground.city->water, *rc->terrain, m.ground.city->profile->water.riverDrop, m.ground.city->rules.holes);
    gp::zooTick(m.simRoot, dtDraw, m.haveCam ? m.camX : m.out.at.x, m.haveCam ? m.camZ : m.out.at.z, m.haveCam ? m.camFx : 0, m.haveCam ? m.camFz : 0); }
  feet = NAN; gp::entTick(m.simRoot, dtDraw, m.haveOut ? m.out.at.x : m.camX, m.haveOut ? m.out.at.z : m.camZ, [&](double x, double z, double y) { feet = y; return stand(x, z); });  // street-entertainers.ts update
  if (dressed) m.castF->lineup(castGround), m.castR->end(); if (m.castF) { m.castF->end(castGround); if (m.castF->ready() && m.crowdF) m.crowdF->dinersElsewhere(); }   // people: after everybody has been posed
  DSM("statues");
  if (m.skyLife) { cityport::SkyCam sc; sc.have = m.haveCam; sc.x = m.camX; sc.y = m.camY; sc.z = m.camZ; sc.fx = m.camFx; sc.fy = m.camFy; sc.fz = m.camFz; m.skyLife->update(dtDraw, m.haveOut ? m.out.at.x : m.camX, m.haveOut ? m.out.at.z : m.camZ, sc); }  // game.ts:4159 birds.update / :4177 aircraft.update(dt, at)
  DSM("sky");
  if (m.boatFleet) m.boatFleet->update(dtDraw, m.haveCam || !m.haveOut ? m.camX : m.out.at.x, m.haveCam || !m.haveOut ? m.camZ : m.out.at.z, m.haveCam ? m.camFx : 0, m.haveCam ? m.camFz : 0);  // river-traffic.ts update(dt, rider): the boats step and are posed
  if (!m.ridesMoved) moveRides(m, dtDraw); m.ridesMoved = false;
  DSM("boats+");
  m.blobs.end();   // (after the trains: life.ts:742 each drawn car lays its blob inside the same begin / end)
  DSM("end"); if (geo::profOn() && nowMs() - t0 > 30) std::fprintf(stderr, "GP_PROFILE draw %.1f ms:%.*s\n", nowMs() - t0, dsmLen, dsmBuf);
  m.nCars = m.fCar.n; m.nBuses = m.fBus.n; m.nTwo = m.fTwo.n + m.fTwoM[0].n + m.fTwoM[1].n + m.fTwoM[2].n + m.fTwoM[3].n; m.nWalk = m.fWalk.n; m.nCycle = m.fCycle.n;
  m.maxTwo = std::max(m.maxTwo, m.nTwo); m.maxCars = std::max(m.maxCars, m.nCars + m.nBuses + m.nTwo); m.maxWalk = std::max(m.maxWalk, m.nWalk + m.nCycle);
  m.drawMs += nowMs() - t0;
}
}  // namespace

RidePort::RidePort() {}
RidePort::~RidePort() {
  eng::traceGridGone();
  if (I) I->stop = true;
  if (task >= 0) WorkerThreadPool::get_singleton()->wait_for_task_completion(task);
}

std::string RidePort::townCensus(double r) {
  Impl& m = *I; const double x = m.out.at.x, z = m.out.at.z; const auto in = [&](double a, double b) { return std::hypot(a - x, b - z) < r; }; int car = 0, taxi = 0, bus = 0, two = 0, still = 0, parked = 0, walk = 0, cyc = 0, all = 0;
  if (m.traffic) { for (auto& v : m.traffic->all()) { all++; if (!in(v->at.x, v->at.z)) continue; if (v->kind == geo::sim::VehicleKind::Bus) bus++; else if (v->ride != geo::sim::TwoWheel::None) two++; else if (v->taxi) taxi++; else car++; if (v->speed < 0.3) still++; } }
  if (m.cars) for (auto& s : m.cars->parkedNear(x, z, r)) if (in(s.x, s.z)) parked++;
  if (m.crowd) for (auto& w : m.crowd->all()) if (in(w->at.x, w->at.z)) { if (w->kind == geo::sim::WalkerKind::Cycle) cyc++; else walk++; }
  int n[geo::town::PAINTS] = {}; { std::lock_guard<std::mutex> g(geo::town::PM); for (auto& s : geo::town::SPOTS) if (in(s.x, s.z)) n[s.k]++; }
  char b[600]; std::snprintf(b, sizeof b, "TOWN %.0f m round %.0f,%.0f heat %.2f: cars %d taxis %d buses %d two %d (standing %d, all %d) parked %d walkers %d cyclists %d | m of centre %d edge %d lane %d, bays %d stop %d cross %d", r, x, z, geo::town::heat(x, z), car, taxi, bus, two, still, all, parked, walk, cyc, n[0] * 2, n[1] * 2, n[2] * 2, n[3], n[4], n[5]); return b;
}
void RidePort::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_repo_root", "v"), &RidePort::set_repo_root);
  ClassDB::bind_method(D_METHOD("get_repo_root"), &RidePort::get_repo_root);
  ClassDB::bind_method(D_METHOD("set_city", "v"), &RidePort::set_city);
  ClassDB::bind_method(D_METHOD("get_city"), &RidePort::get_city);
  ClassDB::bind_method(D_METHOD("set_view_ring", "v"), &RidePort::set_view_ring);
  ClassDB::bind_method(D_METHOD("get_view_ring"), &RidePort::get_view_ring);
  ClassDB::bind_method(D_METHOD("set_power", "v"), &RidePort::set_power);
  ClassDB::bind_method(D_METHOD("get_power"), &RidePort::get_power);
  ClassDB::bind_method(D_METHOD("set_fixed_dt", "v"), &RidePort::set_fixed_dt);
  ClassDB::bind_method(D_METHOD("get_fixed_dt"), &RidePort::get_fixed_dt);
  ClassDB::bind_method(D_METHOD("set_paused", "v"), &RidePort::set_paused);
  ClassDB::bind_method(D_METHOD("get_paused"), &RidePort::get_paused);
  ClassDB::bind_method(D_METHOD("set_seed", "v"), &RidePort::set_seed);
  ClassDB::bind_method(D_METHOD("get_seed"), &RidePort::get_seed);
  ClassDB::bind_method(D_METHOD("set_lod", "v"), &RidePort::set_lod);
  ClassDB::bind_method(D_METHOD("get_lod"), &RidePort::get_lod);
  ClassDB::bind_method(D_METHOD("set_lod_threshold", "v"), &RidePort::set_lod_threshold);
  ClassDB::bind_method(D_METHOD("get_lod_threshold"), &RidePort::get_lod_threshold);
  ClassDB::bind_method(D_METHOD("set_lod_min_tris", "v"), &RidePort::set_lod_min_tris);
  ClassDB::bind_method(D_METHOD("get_lod_min_tris"), &RidePort::get_lod_min_tris);
  ClassDB::bind_method(D_METHOD("set_traffic_level", "v"), &RidePort::set_traffic_level);
  ClassDB::bind_method(D_METHOD("get_traffic_level"), &RidePort::get_traffic_level);
  ClassDB::bind_method(D_METHOD("set_crowd_level", "v"), &RidePort::set_crowd_level);
  ClassDB::bind_method(D_METHOD("get_crowd_level"), &RidePort::get_crowd_level);
  ClassDB::bind_method(D_METHOD("set_simple_ground", "v"), &RidePort::set_simple_ground);
  ClassDB::bind_method(D_METHOD("get_simple_ground"), &RidePort::get_simple_ground);
  ClassDB::bind_method(D_METHOD("start"), &RidePort::start);
  ClassDB::bind_method(D_METHOD("is_ready"), &RidePort::is_ready);
  ClassDB::bind_method(D_METHOD("has_failed"), &RidePort::has_failed);
  ClassDB::bind_method(D_METHOD("get_sim_time"), &RidePort::get_sim_time);
  ClassDB::bind_method(D_METHOD("streaming_idle"), &RidePort::streaming_idle);
  ClassDB::bind_method(D_METHOD("get_stats"), &RidePort::get_stats);
  ClassDB::bind_method(D_METHOD("_job"), &RidePort::_job);
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "repo_root", PROPERTY_HINT_GLOBAL_DIR), "set_repo_root", "get_repo_root");
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "city"), "set_city", "get_city");
  ADD_PROPERTY(PropertyInfo(Variant::INT, "view_ring"), "set_view_ring", "get_view_ring");
  ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "power"), "set_power", "get_power");
  ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "fixed_dt"), "set_fixed_dt", "get_fixed_dt");
  ADD_PROPERTY(PropertyInfo(Variant::BOOL, "paused"), "set_paused", "get_paused");
  ADD_PROPERTY(PropertyInfo(Variant::INT, "seed"), "set_seed", "get_seed");
  ADD_PROPERTY(PropertyInfo(Variant::BOOL, "lod"), "set_lod", "get_lod");
  ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "lod_threshold"), "set_lod_threshold", "get_lod_threshold");
  ADD_PROPERTY(PropertyInfo(Variant::INT, "lod_min_tris"), "set_lod_min_tris", "get_lod_min_tris");
  ADD_PROPERTY(PropertyInfo(Variant::INT, "traffic_level"), "set_traffic_level", "get_traffic_level");
  ADD_PROPERTY(PropertyInfo(Variant::INT, "crowd_level"), "set_crowd_level", "get_crowd_level");
  ADD_PROPERTY(PropertyInfo(Variant::BOOL, "simple_ground"), "set_simple_ground", "get_simple_ground");
  ADD_SIGNAL(MethodInfo("ride_ready"));
}

void RidePort::start() {
  if (std::getenv("GP_MEMTRACE")) memtrace::install();  // (test: memtrace.h)
  if (task >= 0) return;
  I.reset(new Impl());
  I->root = repo_root.utf8().get_data(); I->cityId = city.utf8().get_data();
  (void)seed;  // (no sim randomness here: traffic and crowd seed themselves from edge ids, and there is no random driver any more)
  I->simpleGround = simple_ground;
  const gq::Cfg& q = gq::cfg(); { static const vp::Cfg asked = vp::cfg(); vp::Cfg& v = vp::cfg(); v.trees = asked.trees && q.trees; v.palms = asked.palms && q.trees; v.crowns = asked.crowns && q.trees; v.plants = asked.plants && q.plants; }
  if (view_ring == 3) view_ring = q.viewRing;                 // 3 is the parity default: an explicit --view=3 on mobile needs --q.viewRing=3
  if (lod_threshold == 4) lod_threshold = q.lodThreshold;
  gp::lodCfg.on = lod; gp::lodCfg.minTris = lod_min_tris;
  if (Viewport* vp = get_viewport()) {
    if (lod) vp->set_mesh_lod_threshold((float)lod_threshold);
    if (q.scale3d != 1.0) vp->set_scaling_3d_scale((float)q.scale3d);
    applyViewportAA(vp);
  }
  UtilityFunctions::print("QUALITY profile=", q.name, " viewRing=", view_ring, " crowdRange=", q.crowdRange, " carFar=", q.carFar, " lodThreshold=", lod_threshold, " wheelSides=", q.wheelSides, " scale3d=", q.scale3d, " fogMul=", q.fogMul);
  set_scale(Vector3(1, 1, -1));  // the one root flip F: everything below is in the TS frame (see city_port.cpp toArrayMesh)
  set_process(true);
  task = WorkerThreadPool::get_singleton()->add_task(Callable(this, "_job"), false, "rideport");
}

double RidePort::get_sim_time() const { return I ? I->simT() : 0; }

bool RidePort::streaming_idle() const {
  if (!I || !ready) return false;
  std::lock_guard<std::mutex> lk(I->mu);
  if (!I->pending.empty() || I->busy || I->cur) return false;
  if (I->haveOut && I->lastWantedAt != geo::datafs::focusOr({(int)std::floor((obsOn ? leadX : I->out.at.x) / I->TILE), (int)std::floor((obsOn ? leadZ : I->out.at.z) / I->TILE)})) return false;   // (a new place, not asked for yet)
  for (const TKey& k : I->wanted) if (!I->claimed.count(k)) return false;
  return true;
}

Dictionary RidePort::get_stats() const {
  Dictionary s;
  if (!I) return s;
  Impl& m = *I;
  s["sim_s"] = m.simT(); s["dist_m"] = m.dist; s["speed"] = m.haveOut ? m.out.state.speed : 0.0; s["grade"] = m.haveOut ? m.out.state.grade : 0.0; s["max_speed"] = m.maxSpeed;
  s["footprint_mb"] = geo::footprintMB();
  if (m.simT() >= m.heapAt) { m.heapAt = m.simT() + 30; m.heapMb = geo::heapMB(); }  // malloc in use (soak: fragmentation vs growth); sampled, it walks every zone
  s["heap_mb"] = m.heapMb;
  if (std::getenv("GP_SIZES") && m.ground.city) {  // (test: what the long ride holds, by container)
    const geo::City& c = *m.ground.city;
    char buf[512];
    std::snprintf(buf, sizeof buf, "pageTex=%zu gtex=%zu lms=%zu seen=%zu bay=%zu nodes=%zu edgeSeen=%zu raised=%zu outlines=%zu own=%zu edgeRefs=%zu bucketsG=%zu ride_edgeSeen=%zu ride_gradeRefs=%zu build_edgeSeen=%zu build_tiles=%zu ride_tiles=%zu filer=%zu tiles=%zu",
      m.pageTex.size(), m.gmats.tex.size(), m.ground.lms.size(), m.ground.seenTiles.size(), c.bayCache.size(), c.nodes.size(), c.edgeSeen.size(), c.raisedIds.size(), c.outlines.size(), c.own.size(), c.edgeRefs.size(), c.edgeBuckets.size(),
      m.rideCity.edgeSeen.size(), m.rideCity.gradeRefs.size(), m.buildCity.edgeSeen.size(), m.buildCity.tiles.size(), m.rideCity.tiles.size(), m.filer.edgeRefs.size(), m.tiles.size());
    s["dbg"] = String(buf);
  }
  if (m.farGround) s["far_ground"] = String(m.farGround->stats().c_str());
  s["tiles_loaded"] = (int64_t)m.tiles.size(); s["tiles_built"] = (int64_t)m.built; s["tiles_unloaded"] = (int64_t)m.unloaded; s["tiles_dropped"] = (int64_t)m.dropped;
  s["max_frame_ms"] = m.maxFrameMs; s["max_adopt_ms"] = m.maxAdoptMs; s["max_tile_build_ms"] = m.maxTileMs;
  s["avg_tile_build_ms"] = m.built ? m.sumTileMs / (double)m.built : 0.0; s["load_ms"] = m.loadMs;
  s["nan_frames"] = (int64_t)m.nanFrames; s["stalls"] = (int64_t)m.stalls; s["still_max_s"] = m.stillMax; s["hold_s"] = m.holdTotal;
  s["frames"] = (int64_t)m.frames; s["error"] = String(m.error.c_str());
  s["data_tiles"] = (int64_t)m.nData.load();
  s["ride_tiles"] = (int64_t)m.rideCity.tiles.size(); s["ride_in"] = (int64_t)m.rideIngested; s["ride_forgot"] = (int64_t)m.rideForgot; s["data_forgot"] = (int64_t)m.dataForgot;
  { String hb; for (auto& kv : m.holdBy) hb += String(kv.first.c_str()).replace(" ", "_") + ":" + String::num(kv.second, 1) + ","; s["hold_by"] = hb; }
  s["unbuilt_under_s"] = m.unbuiltUnder; s["unbuilt_ahead_s"] = m.unbuiltAhead;
  s["trims"] = (int64_t)m.trims.load(); s["max_trim_ms"] = m.maxTrimMs.load();
  s["rebuilds"] = (int64_t)m.rebuilds; s["max_ride_evt_ms"] = m.maxRideEvtMs;
  s["map_edges"] = (int64_t)(m.mapGraph ? m.mapGraph->edgeIdx.size() : 0); s["map_slots"] = (int64_t)(m.mapGraph ? m.mapGraph->edgeList.size() : 0); s["map_pruned"] = (int64_t)m.mapPruned;
  s["edges_in"] = (int64_t)m.nEdgesIn.load(); s["grade_ids"] = (int64_t)m.nGrade.load(); s["city_edges_in"] = (int64_t)m.nCityEdgesIn.load(); s["city_nodes"] = (int64_t)m.nCityNodes.load();
  s["lm_resolved"] = (int64_t)m.nLmResolved.load(); s["lm_pending"] = (int64_t)m.nLmPending.load(); s["lm_byid"] = (int64_t)m.nLmById.load();
  if (m.frame) { s["replans"] = m.frame->replans; s["arrivals"] = m.frame->arrivals; s["uturns"] = m.frame->uTurns; s["walls"] = m.frame->walls; }
  s["free"] = m.freeRider ? 1 : 0; if (m.freeRider) { const auto& f = m.freeRider->stats; const auto& c = m.freeRider->cam; s["free_spared"] = (int)(f.spared + m.loop->slidPast); s["free_through"] = (int)f.through; s["free_hits"] = (int)f.hits; s["free_falls"] = (int)f.falls; s["free_backs"] = (int)f.backs; s["free_walks"] = (int)f.walks; s["free_put"] = (int)f.rescues; s["free_person_s"] = f.personS; s["cam_view"] = c.seen(); s["cam_changes"] = (int)c.changes; s["cam_inside_s"] = c.insideS; }   // free rider
  if (m.ddrv) { const auto& d = m.ddrv->stats; s["destinations"] = (int64_t)d.routes; s["offers"] = (int64_t)d.offers; s["accepted"] = (int64_t)d.accepted; s["pickups"] = (int64_t)d.pickups;
    s["deliveries"] = (int64_t)d.deliveries; s["spoiled"] = (int64_t)d.spoiled; s["level"] = (int64_t)m.ddrv->delivery.level;
    s["arrivals"] = (int64_t)(m.frame ? m.frame->arrivals : 0) + d.pickups + d.deliveries; }  // a stop reached: the GPS's own arrivals plus the delivery game's pickups and drop-offs
  else s["destinations"] = (int64_t)0;
  s["region"] = String::utf8(m.region.c_str());
  if (m.ddrv) {  // for the HUD (sky/HUD port): where the current offer / job is and what it carries
    const geo::game::Delivery& dl = m.ddrv->delivery;
    s["job_phase"] = (int64_t)dl.phase;  // 0 idle, 1 offered, 2 toPickup, 3 toDropoff
    if (dl.job) { s["job_from"] = String::utf8(dl.job->pickup.label.c_str()); s["job_to"] = String::utf8(dl.job->dropoff.label.c_str()); s["job_metres"] = dl.job->metres;
      s["job_item"] = dl.job->item ? String::utf8(dl.job->item->name.c_str())  /* no emoji: the default font has none */ : String(); s["job_source"] = dl.job->source ? String::utf8(dl.job->source->name.c_str()) : String();
      s["job_s"] = dl.t - (dl.phase == geo::game::Phase::offered ? dl.offeredAt : dl.startedAt); }
  }
  if (m.loop) { const geo::game::Stats& g = m.loop->stats; s["squeezed"] = (int64_t)g.squeezed; s["cyclists_passed"] = (int64_t)g.cyclistsPassed; s["ped_hits"] = (int64_t)g.pedHits;
    s["bumps"] = (int64_t)g.pedHits; s["dog_bumps"] = (int64_t)g.dogHits; s["lead_bumps"] = (int64_t)g.leadHits; s["car_bumps"] = (int64_t)g.carHits; s["tumble_s"] = m.tumbleTotal; }
  s["bump_seq"] = (int64_t)m.bumpSeq; s["bump_title"] = String::utf8(m.bumpTitle.c_str()); s["bump_sub"] = String::utf8(m.bumpSub.c_str()); s["banner_ms"] = m.bannerMs;
  { const vp::Stats& v = m.veg.stats; s["veg_tiles"] = (int64_t)v.tiles.load(); s["veg_trees"] = (int64_t)v.trees.load(); s["veg_palms"] = (int64_t)v.palms.load(); s["veg_plants"] = (int64_t)v.plants.load();
    s["veg_inst"] = (int64_t)v.inst.load(); s["veg_groups"] = (int64_t)v.groups.load(); s["veg_glbs"] = (int64_t)v.glbs.load(); s["veg_glb_bytes"] = (int64_t)v.glbBytes.load();
    s["veg_texs"] = (int64_t)v.texs.load(); s["veg_tex_bytes"] = (int64_t)v.texBytes.load(); s["veg_ms"] = (int64_t)v.ms.load(); s["veg_max_ms"] = (int64_t)v.maxMs.load();
    s["veg_gens"] = (int64_t)v.gens.load(); s["veg_gen_ms"] = (int64_t)(v.genUs.load() / 1000); s["veg_gen_skipped_bytes"] = (int64_t)v.genSkippedBytes.load(); }
  { tc::Stats& t = tc::stats(); s["tex_files"] = (int64_t)t.files.load(); s["tex_hits"] = (int64_t)t.hits.load(); s["tex_encoded"] = (int64_t)t.encoded.load(); s["tex_raw_bytes"] = (int64_t)t.rawBytes.load(); s["tex_packed_bytes"] = (int64_t)t.packedBytes.load(); s["tex_encode_ms"] = (int64_t)t.encodeMs.load(); s["tex_load_ms"] = (int64_t)t.loadMs.load(); }
  s["lod_meshes"] = (int64_t)gp::lodCfg.meshes.load(); s["lod_tris0"] = (int64_t)gp::lodCfg.tris0.load(); s["lod_tris_last"] = (int64_t)gp::lodCfg.trisLast.load(); s["lod_ms"] = (int64_t)gp::lodCfg.ms.load();
  { Dictionary tb; for (auto& kv : m.trisBy) tb[String::utf8(kv.first.c_str())] = (int64_t)kv.second; s["tris_by"] = tb; }
  s["cars"] = (int64_t)(m.nCars + m.nBuses + m.nTwo); s["buses"] = (int64_t)m.nBuses; s["two_wheelers"] = (int64_t)m.nTwo; s["walkers"] = (int64_t)m.nWalk; s["cyclists"] = (int64_t)m.nCycle;
  s["max_cars"] = (int64_t)m.maxCars; s["car_shapes"] = (int64_t)(m.cars ? m.cars->shapes() : 0); s["car_near_max"] = (int64_t)(m.cars ? m.cars->nearMax() : 0); s["car_cap_hits"] = (int64_t)(m.cars ? m.cars->capHits() : 0); s["car_wheels_max"] = (int64_t)(m.cars ? m.cars->wheelsMax() : 0); s["parked_now"] = (int64_t)(m.cars ? m.cars->parkedNow() : 0); s["parked_total"] = (int64_t)(m.cars ? m.cars->parkedTotal() : 0); s["parked_sim"] = (int64_t)(m.traffic ? m.traffic->parkedList().size() : 0); s["tram_now"] = (int64_t)(m.trams ? m.trams->nearNow() : 0); s["tram_near_max"] = (int64_t)(m.trams ? m.trams->nearMax() : 0); s["tram_cap_hits"] = (int64_t)(m.trams ? m.trams->capHits() : 0); s["tram_rails"] = (int64_t)(m.trams ? m.trams->railsLive() : 0); s["tram_trains"] = (int64_t)(m.trams ? m.trams->trainsLive() : 0); s["tram_update_ms_max"] = m.trams ? m.trams->updateMsMax() : 0.0; s["boats_moored"] = (int64_t)m.ground.boats.boatsBuilt(); s["boats_tiles"] = (int64_t)m.ground.boats.tilesBuilt(); s["boats_moving"] = (int64_t)(m.boatFleet ? m.boatFleet->moving() : 0); s["boats_paths"] = (int64_t)(m.boatFleet ? m.boatFleet->paths() : 0); s["boats_drawn_max"] = (int64_t)(m.boatFleet ? m.boatFleet->drawnMax() : 0); s["boats_update_ms_max"] = m.boatFleet ? m.boatFleet->updateMsMax() : 0.0; s["boats_adopt_ms_max"] = m.boatFleet ? m.boatFleet->adoptMsMax() : 0.0; s["boats_drawn"] = (int64_t)(m.boatFleet ? m.boatFleet->drawnNow() : 0);
  s["statues_entries"] = (int64_t)m.ground.statues.entries(); s["statues_placed"] = (int64_t)m.ground.statues.placed(); s["statues_attached"] = (int64_t)m.ground.statues.attached(); s["statues_attached_placed"] = (int64_t)m.ground.statues.attachedPlaced(); s["statues_pedestals"] = (int64_t)m.ground.statues.pedestals(); s["statues_monuments"] = (int64_t)m.ground.statues.monuments();
  s["statues_glb"] = (int64_t)(m.statuePool ? m.statuePool->copies() : 0); s["statues_glb_max"] = (int64_t)(m.statuePool ? m.statuePool->copiesMax() : 0); s["statues_files"] = (int64_t)(m.statuePool ? m.statuePool->files() : 0); s["statues_files_max"] = (int64_t)(m.statuePool ? m.statuePool->filesMax() : 0); s["statues_loads"] = (int64_t)(m.statuePool ? m.statuePool->loads() : 0); s["statues_failed"] = (int64_t)(m.statuePool ? m.statuePool->failed() : 0); s["statues_tick_ms_max"] = m.statuePool ? m.statuePool->tickMsMax() : 0.0; s["vases"] = (int64_t)(m.statuePool ? m.statuePool->vaseCount() : 0); s["vase_cells_shown"] = (int64_t)(m.statuePool ? m.statuePool->vaseCellsShown() : 0);
  s["max_people"] = (int64_t)m.maxWalk; s["collisions"] = (int64_t)(m.loop ? m.loop->stats.collisions : 0);
  s["balloons_built"] = (int64_t)(m.balloons ? m.balloons->built() : 0); s["balloons_tris"] = (int64_t)(m.balloons ? m.balloons->triangles() : 0);
  s["sky_far_items"] = (int64_t)(m.skyline ? m.skyline->count() : 0); s["sky_far_tris"] = (int64_t)(m.skyline ? m.skyline->triangles() : 0);
  s["ferris_built"] = (int64_t)(m.ferris && m.ferris->built()); s["ferris_shown"] = (int64_t)(m.ferris && m.ferris->shown()); s["ferris_tris"] = (int64_t)(m.ferris ? m.ferris->triangles() : 0);
  s["ivy_tiles"] = (int64_t)m.ground.ivyTiles.load(); s["ivy_tris"] = (int64_t)m.ground.ivyTris.load();
  s["signal_lamps"] = (int64_t)m.lamps.shown; { int64_t bad = 0, all = 0; if (m.traffic && m.mapGraph) for (auto& v : m.traffic->all()) { all++; if (const auto* e = m.mapGraph->findEdge(v->edgeId)) bad += m.traffic->privateCarOn(*v, *e); } s["cars_not_allowed"] = bad; s["cars_all"] = all; }
  s["affiche_faces"] = (int64_t)m.ground.afficheFaces.load();
  s["mosaic_tiles"] = (int64_t)m.ground.mosaicsB.tiles(); s["mosaic_pieces"] = (int64_t)m.ground.mosaicsB.pieces(); s["mosaic_halls"] = (int64_t)m.ground.mosaicsB.halls(); s["mosaic_squares"] = (int64_t)m.ground.mosaicsB.squares();
  s["flags_poles"] = (int64_t)m.ground.flagsB.poles(); s["flags_flags"] = (int64_t)m.ground.flagsB.flags(); s["flags_streamers"] = (int64_t)m.ground.flagsB.streamers(); s["flags_loaded"] = (int64_t)m.ground.flagsB.poleCount();
  s["houses_tiles"] = (int64_t)m.ground.houses.tiles(); s["houses"] = (int64_t)m.ground.houses.houses(); s["houses_tris"] = (int64_t)m.ground.houses.tris();
  s["cemeteries_laid"] = (int64_t)m.ground.cemeteries.builtCemeteries(); s["cemetery_parts"] = (int64_t)m.ground.cemeteries.layoutParts(); s["cemetery_instances"] = (int64_t)m.ground.cemeteries.builtInstances();
  s["fringe_tiles"] = (int64_t)m.fringeTiles.load(); s["fringe_tris"] = (int64_t)m.fringeTris.load();
  s["overhead_rails"] = (int64_t)m.ground.overhead.builtRails(); s["overhead_tris"] = (int64_t)m.ground.overhead.builtTris();
  s["terraces_built"] = (int64_t)m.ground.terraces.builtTerraces(); s["terrace_seats"] = (int64_t)m.ground.terraces.builtSeats();
  if (m.crowdF) { s["riders_drawn"] = (int64_t)m.crowdF->ridersDrawn(); s["riders_max"] = (int64_t)m.crowdF->ridersDrawnMax(); s["rider_bodies"] = (int64_t)m.crowdF->rideBodiesBuilt(); s["riders_fitted"] = (int64_t)m.ridersFitted; s["two_max"] = (int64_t)m.maxTwo; }
  if (m.crowdF) { s["diners_placed"] = (int64_t)m.crowdF->dinersPlaced(); s["diners_drawn"] = (int64_t)m.crowdF->dinersDrawn(); s["diner_bodies"] = (int64_t)m.crowdF->dinerVariants(); }
  if (m.castF) { const auto c = m.castF->stats(); s["cast_people"] = c.people; s["cast_drawn"] = c.drawn; s["cast_diners"] = c.diners; s["cast_ms"] = c.msMean; s["cast_ms_most"] = c.msMost; s["cast_tex_mb"] = c.textureMB; s["cast_mesh_mb"] = c.meshMB; s["cast_shoves"] = (int64_t)c.shoves; s["cast_dodges"] = (int64_t)c.dodges; if (m.castR) { const auto r = m.castR->stats(); s["riders_ms"] = r.ms; s["riders_ms_most"] = r.msMost; s["riders_drawn"] = (int64_t)(r.cyclists + r.drivers + r.rolling + r.acts); } }   // people
  if (m.crowdF) { s["crowd_built"] = (int64_t)m.crowdF->built(); s["crowd_drawn"] = (int64_t)m.crowdF->drawnNow(); s["crowd_max"] = (int64_t)m.crowdF->drawnMax(); s["crowd_bake_ms"] = m.crowdF->bakeMs(); s["crowd_rider"] = m.crowdF->riderReady(); }
  s["lm_ring_nodes"] = (int64_t)m.lmNodes.size();
  s["sim_avg_ms"] = m.simSteps ? m.simMs / (double)m.simSteps : 0.0; s["sim_max_ms"] = m.maxSimMs; s["draw_avg_ms"] = m.frames ? m.drawMs / (double)m.frames : 0.0;
  return s;
}

geo::trace::TraceGrid* RidePort::trace_grid() const { return I && ready ? I->trace.get() : nullptr; }  // trace grid

// ---- worker --------------------------------------------------------------------------------------------------------------------
// the ride copy's side of a tile arriving / leaving (main thread once the ride runs; the worker before it starts): City.ingest / forget of the copy the sims read,
// the map graph's streets filed (game.ts:866 addEdges + fileTileEdges) or unfiled (:946 unfileTileEdges; pruned by the caller)
static void applyRide(RidePort::Impl& m, RidePort::Impl::RideEvt& e) {
  if (e.drop) { m.soundPlaces.erase(e.key); if (m.freeWorld) m.freeWorld->forget(e.key); m.rideCity.forget(e.key); m.filer.unfileTileEdges(e.key); m.rideForgot++; return; }
  if (m.rideCity.has(e.key)) return;
  m.soundPlaces[e.key] = std::move(e.sound);
  double lapT = nowMs(); const auto lap = [&lapT](const char* n) { const double t = nowMs(); geo::stage::add(n, t - lapT); lapT = t; };
  if (e.free) { if (!m.freeWorld) { geo::CityData* rc = &m.rideCity; m.freeWorld.reset(new geo::ride::CityFreeWorld([rc](double x, double z) { return rc->heightAt(x, z); })); m.freeWorld->walls(*rc); geo::ride::roofSlabs(*m.freeWorld, *rc); } e.free->key = e.key; m.freeWorld->add(std::move(e.free)); }   // free rider
  lap("in.free"); geo::game::addTileEdges(*m.mapGraph, e.t); lap("in.map");
  m.filer.fileTileEdges(e.key, e.t.edges); lap("in.file");
  m.rideCity.ingestOne(std::move(e.t), e.tx, e.ty, e.x, e.z, false); lap("in.city");
  if (geo::TileData* td = const_cast<geo::TileData*>(m.rideCity.tileAt(e.key))) { std::vector<geo::PackedEdge>().swap(td->edges); td->terrain.reset(); }  // (filed: edgesIn, grade, the map graph)
  m.rideIngested++;
}

// worker: read these tiles and take them into the build copy and the ground City (landmarks, tunnels); the ride copy's share is queued (or applied, before the ride runs)
static void ingestBatch(RidePort::Impl& m, const std::vector<TKey>& ks, bool direct) {
  std::vector<geo::CityData::LoadedTile> lts = m.buildCity.readSome(ks);
  std::vector<std::string> re;
  const auto exists = [&m](int x, int z) { return m.avail.count({x, z}) > 0; };
  for (geo::CityData::LoadedTile& lt : lts) {
    m.ingested.insert({lt.x, lt.z});
    if (!lt.present) continue;
    RidePort::Impl::RideEvt e; e.key = lt.t.key.empty() ? geo::tileKeyStr(lt.tx, lt.ty) : lt.t.key; e.free = geo::ride::makeFreeTile(lt.t); e.sound = snd::placesOf(lt.t); if (m.ground.city) geo::ride::openTents(*e.free, *m.ground.city, lt.t, e.key); if (m.ground.city) geo::ride::openSquares(*e.free, lt.t, [&](const geo::TileArea& a) { return geo::setts::underWheels(*m.ground.city, a); }); if (m.env.galleries) { const double T = m.buildCity.TILE; geo::walks::openFree(*e.free, {lt.x * T, lt.z * T, (lt.x + 1) * T, (lt.z + 1) * T}); } e.t = geo::CityData::slimCopy(lt.t); e.tx = lt.tx; e.ty = lt.ty; e.x = lt.x; e.z = lt.z;
    if (!m.simpleGround) { auto r = m.ground.addTile(lt.t, exists); re.insert(re.end(), r.begin(), r.end()); }
    m.buildCity.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true);
    if (direct) applyRide(m, e);
    else { std::lock_guard<std::mutex> lk(m.mu); m.rideIn.push_back(std::move(e)); }
  }
  // (no StreetGrade::freeze here: a ring's grade is small, and freeze/thaw at every tile cost more than it saves)
  m.publish();
  // a tile already built that this batch changed (a landmark now stands on it, a cover lies over it, a tunnel grew into it) is built again
  if (!re.empty()) {
    std::lock_guard<std::mutex> lk(m.mu);
    for (const std::string& k : re) {
      int x = 0, z = 0; if (std::sscanf(k.c_str(), "%d,%d", &x, &z) != 2) continue;
      if (m.claimed.erase({x, z})) m.rebuilds++;
    }
  }
}
// worker: a ring landmark's own build (gp::GroundBuilder::lmJob), handed to the main thread whole
static void runLmJob(RidePort::Impl& m, int id) {
  const double t0 = nowMs();
  RidePort::Impl::LmEvt e; e.id = id; e.g.reset(new gp::TileGround());
  static const bool lg = std::getenv("GP_LMLOG") != nullptr;
  if (lg) std::fprintf(stderr, "[lmlog] ring job %d %s\n", id, m.ground.lms[(size_t)id].name.c_str());
  m.ground.lmJob(id, *e.g);
  if (m.veg.ready) for (const std::vector<double>& r : e.g->groundRings) m.veg.clear(r);  // landmarks.ts:1828 its paving: the trees and plants on it go
  if (std::getenv("GP_LMLOG")) { const gp::LM& l = m.ground.lms[(size_t)id]; std::fprintf(stderr, "[lmlog] ring build %s tile %d,%d: %zu parts, %.0f ms%s\n", l.name.c_str(), l.tx, l.tz, e.g->parts.size(), nowMs() - t0, l.waits.empty() ? "" : " (coarse ground)"); }
  if (!e.g->error.empty()) UtilityFunctions::printerr(String("RidePort landmark: ") + e.g->error.c_str());
  { decltype(m.pagesIn) none; m.sendPics(none, e.g->images); }
  std::lock_guard<std::mutex> lk(m.mu);
  for (const std::string& gk : m.ground.groundRe) { int x = 0, z = 0; if (std::sscanf(gk.c_str(), "%d,%d", &x, &z) == 2 && m.claimed.erase({x, z})) m.rebuilds++; }  // its paving / decks: those tiles are built again
  m.ground.groundRe.clear();
  m.lmIn.push_back(std::move(e));
}
static void forgetTile(RidePort::Impl& m, const TKey& k) {
  const std::string key = geo::tileKeyStr(k.first, k.second);
  m.ingested.erase(k);
  m.buildCity.forget(key);
  if (!m.simpleGround) m.ground.forget(key);
  RidePort::Impl::RideEvt e; e.drop = true; e.key = key;
  std::lock_guard<std::mutex> lk(m.mu);
  m.rideIn.push_back(std::move(e));
  m.dataForgot++;
  m.publish();
}

void RidePort::_job() {
  Impl& m = *I;
  const double t0 = nowMs();
  try {
    const std::string dir = m.root + "/public/cities/" + m.cityId + "/v3/";
    { geo::ProfTimer pt("tilePrep install");
    m.rideTilePrep.install(m.rideCity, m.root, m.cityId); }  // the tilePreparer runs once per tile; both copies ingest the same prepared tiles (ground/grade edges and buildings agree)
    {
      geo::ProfTimer pt("cities setup x2");
      m.rideCity.setup(m.root, m.cityId);
      m.buildCity.setup(m.root, m.cityId);
      m.buildCity.prepare = m.rideCity.prepare;  // (the build copy reads the tiles now: the same preparer)
      m.buildCity.modelLevel_ = m.rideCity.modelLevel_;
      m.rideCity.forgets = m.buildCity.forgets = true;
    }
    const geo::Json& idx = m.buildCity.index;
    m.TILE = m.buildCity.TILE;
    for (const geo::Json& t : idx["tiles"].a) m.avail.insert({(int)t["tx"].n, (int)t["ty"].n});
    m.dataRing = view_ring + 2;
    m.traceKeep = view_ring + (int)std::ceil(gq::cfg().viewKeep) + 2;  // trace grid: past where the drawn tile goes, so one that comes back is always built again
    if (const char* e = std::getenv("GP_DATARING")) m.dataRing = std::max(view_ring + 2, std::atoi(e));  // (a wider data ring: what the build reads does not depend on it)
    geo::ProfTimer* pStyles = new geo::ProfTimer("styles+looks+specials");
    geo::loadStyles(m.root + "/runtime/data/buildings/styles.json");
    geo::loadHandLooks(*m.buildCity.profile);
    geo::loadSpecials(geo::cityReadFile(m.root + "/data/appearance/specials.json"));
    if (idx["origin"].type == geo::Json::Obj) geo::setHandOrigin({idx["origin"]["lat"].n, idx["origin"]["lon"].n});
    delete pStyles;
    m.env.city = &m.buildCity;
    if (!m.simpleGround) { geo::ProfTimer pt("ground.init"); m.ground.init(m.buildCity, m.root); m.env.coversBuilding = m.ground.coversBuildingFn(); m.env.housesLayer = m.ground.houses.on(); m.env.galleries = gq::cfg().arcades && gq::cfg().galleryRange > 0; m.env.poi = m.ground.signs.decider(); m.ground.city->streetsForget = !std::getenv("GP_NOSTREETFORGET"); }
    if (!m.simpleGround) m.ground.midRing = std::getenv("GP_NOLMRING") ? 0 : gq::cfg().midRing;  // game.ts:838 (before the start tiles: their point entries are ring landmarks)
    if (!m.simpleGround) { m.shop.init(m.buildCity.profile->shops.rooms, m.root); m.ground.signs.setShopRegistry(m.shop.registry()); m.env.uses = m.shop.uses(m.buildCity.city); }  // shop-interiors.ts: the facade shader's SHOP_IM (quality.h shopInteriors; GP_NOINTERIORS=1 off)
    if (!m.simpleGround && gq::cfg().litter && !std::getenv("GP_NOLITTER") && idx["origin"].type == geo::Json::Obj) try {   // litter-glsl.ts setLitterPlace
      const geo::Profile& place = *m.buildCity.profile;
      m.litter.init(geo::Json::parse(geo::cityReadFile(m.root + "/runtime/assets/litter/litter.json")), place.id, {idx["origin"]["lat"].n, idx["origin"]["lon"].n}, tc::load(m.root + "/runtime/assets/litter/tags-" + place.words->pictures.graffiti + ".png", false));
    } catch (const std::exception& e) { UtilityFunctions::printerr(String("litter: ") + e.what()); }
    geo::greens::root() = m.root;
    if (!m.simpleGround) { geo::ProfTimer pt("veg.init"); m.veg.init(m.buildCity, m.root); if (m.litter.on) m.veg.litter = &m.litter; if (!m.veg.error.empty()) UtilityFunctions::printerr(String("RidePort veg: ") + m.veg.error.c_str()); }
    // memory: the index's `legacy` block (quay walls, garden, water, walls: ~85% of a big index) is read at setup (terrain walls) and by the ground City, which
    // holds its own copy; the two CityData copies let theirs go
    // the ground City read legacy.quayWalls / .water into its own structs at setup (city_state.hpp:433, :468) and never reads them again: they go too
    // (walls and garden stay until their readers' structs are built after the start tiles: see "what each index copy still reads" below)
    if (!std::getenv("GP_KEEPLEGACY") && m.ground.city) {
      geo::Json& lg = const_cast<geo::Json&>(m.ground.city->index["legacy"]);
      if (lg.type == geo::Json::Obj) lg.o.erase(std::remove_if(lg.o.begin(), lg.o.end(), [](const std::pair<std::string, geo::Json>& kv) { return kv.first == "quayWalls" || kv.first == "water"; }), lg.o.end());
    }
    if (!std::getenv("GP_KEEPLEGACY")) for (geo::CityData* cd : {&m.rideCity, &m.buildCity}) { auto& o = cd->index.o; o.erase(std::remove_if(o.begin(), o.end(), [](const std::pair<std::string, geo::Json>& kv) { return kv.first == "legacy"; }), o.end()); }
    std::vector<geo::QuayWall>().swap(m.buildCity.quays); decltype(m.buildCity.wallLines)().swap(m.buildCity.wallLines);   // (only the free rider reads them, from rideCity)
    { geo::ProfTimer pt("loadRide"); m.graph.reset(new geo::ride::RideGraph(geo::ride::loadRide(dir.substr(0, dir.size() - 1)))); m.graph->side = m.rideCity.profile->traffic.side; }
    // game.ts:474-487 the ride graph's walks on a model's own paved levels take its levels (region modelWalks, the Trocadero's parvis); the map graph's tiles got theirs as they were read (map/store.ts:77)
    if (m.rideCity.proj) geo::ride::liftRideWalks(*m.graph, m.rideCity.profile->ground.modelWalks, *m.rideCity.proj);
    geo::shoreland::rides(*m.graph, geo::shoreland::fromIndex(m.rideCity.index));   // the ways along the shore stand on the land the tiles have there (shore_land.hpp)
    if (!m.simpleGround) geo::feet::setLanes(*m.graph);   // tree beds keep off every ridden lane (green_feet.hpp)
    if (!m.simpleGround) m.ground.signs.setJunctions(*m.graph);  // game.ts:1250 the signed junctions (signs_port.cpp)
    geo::ride::warmRoute(*m.graph);  // the GPS's adjacency + nearest grid, built here rather than in the first replan (12 + 7 ms)
    m.region = m.rideCity.profile->id;
    const geo::Json& st = idx["start"];
    if (const auto on = geo::ride::locateAlong(*m.graph, (geo::ride::Id)st["edgeId"].n, st["s"].n)) m.start = {on->edgeId, on->s, false};   // (it names a map edge; ride edges are joined from several)
    else m.start = {(geo::ride::Id)st["edgeId"].n, st["s"].n, false};
    if (!m.graph->edgeIdx.count(m.start.edgeId) && !m.graph->edgeList.empty()) m.start = {m.graph->edgeList[m.graph->edgeList.size() / 2].id, 0, false};  // an index whose start edge is not in the ride graph (edge() would throw)
    if (const char* e = std::getenv("GP_START_XZ")) { double sx, sz; if (std::sscanf(e, "%lf,%lf", &sx, &sz) == 2) if (auto on = geo::ride::nearestOnGraph(*m.graph, {sx, sz})) m.start = {on->edgeId, on->s, false}; }  // (test: start on the street nearest this TS-frame x,z)
    if (const char* e = std::getenv("GP_START_BORE")) { double sx, sz, at = 20; if (std::sscanf(e, "%lf,%lf,%lf", &sx, &sz, &at) >= 2) { double best = 1e18; for (const auto& g : m.graph->edgeList) if (g.bore && !g.foot && g.length > 40) for (const auto& p : g.points) if (const double d = std::hypot(p.x - sx, p.z - sz); d < best) { best = d; m.start = {g.id, std::min(at, g.length * 0.5), false}; } } }  // (test: start in the street tunnel nearest this place, so far along)
    // game.ts:961 START ON THE TILES YOU ARE STANDING ON: the start tile and what its build reads (5 x 5) are in before the first frame; the rest of the ring follows the rider
    {
      geo::ProfTimer pt("start tiles (read, ingest x3)");
      const geo::ride::RideEdge& se = m.graph->edge(m.start.edgeId);
      const geo::Point at = geo::ride::pointAlong(se.points, m.start.s);
      const TKey k0{(int)std::floor(at.x / m.TILE), (int)std::floor(at.z / m.TILE)};
      std::vector<std::pair<double, TKey>> ring;
      const char* io = std::getenv("GP_INDEXORDER");  // (test: the whole data ring at start, in index order, as the whole-city load ingested it)
      const int r0 = io ? m.dataRing : 2;
      std::map<TKey, int> order; { int i = 0; for (const geo::Json& t : idx["tiles"].a) order[{(int)t["tx"].n, (int)t["ty"].n}] = i++; }
      for (int dz = -r0; dz <= r0; dz++) for (int dx = -r0; dx <= r0; dx++) { const TKey k{k0.first + dx, k0.second + dz}; if (m.avail.count(k)) ring.push_back({io ? (double)order[k] : std::hypot(dx, dz), k}); }
      std::sort(ring.begin(), ring.end());
      std::vector<TKey> ks; for (auto& p : ring) ks.push_back(p.second);
      m.mapGraph.reset(new geo::ride::RideGraph()); m.mapGraph->side = m.rideCity.profile->traffic.side;
      const bool lmLate = std::getenv("GP_LMLATE") && m.ground.landmarksOn;  // (test: landmarks resolved after every start tile is in, as the whole-city load did)
      if (lmLate) m.ground.landmarksOn = false;
      ingestBatch(m, ks, true);
      if (lmLate) {
        m.ground.landmarksOn = true;
        const auto exists = [&m](int x, int z) { return m.avail.count({x, z}) > 0; };
        std::vector<std::string> re;
        for (const TKey& k : ks) if (const geo::TileData* td = m.buildCity.tileAt(geo::tileKeyStr(k.first, k.second))) m.ground.lmAddTile(*td, exists, re);
      }
      std::lock_guard<std::mutex> lk(m.mu);
      m.focus = k0; m.haveFocus = true;
      m.wanted.assign(1, k0);  // the worker builds the start tile at once (the first frame sets the whole ring, ahead first)
    }
    // memory (port-only): what each index copy still reads once the start is in. The ground City reads legacy.walls (railingsOf) and legacy.garden
    // (gardenTiles, gardenPlantOf) once, into its own structs: they are built now and the Json goes; it never reads `tiles` / `dict` (the build copy's
    // reader has its own `dict`). The build copy's `tiles` list was read just above (avail, the start order); the ride copy reads none of `dict` and its
    // `tiles` only for DeliveryGlue (main thread, dropped there).
    if (!std::getenv("GP_KEEPLEGACY")) {
      auto drop = [](geo::Json& j, std::initializer_list<const char*> ks) {
        if (j.type != geo::Json::Obj) return;
        for (auto& kv : j.o) for (const char* k : ks) if (kv.first == k) kv.second = geo::Json();  // (nulled in place: no entry moves under a held reference)
      };
      if (m.ground.city) {
        geo::City& c = *m.ground.city;
        geo::railingsOf(c, ""); c.gardenTiles(); geo::gardenPlantOf(c);
        drop(c.index, {"legacy", "tiles", "dict"});
      }
      drop(m.rideCity.index, {"dict"});
      // the coarse terrain grid: each copy read it into `pt` and copied it into its Terrain (six copies); `pt` is not read after setup (the ground
      // backing reads the Terrain's), and the three Terrains share the ride copy's
      std::vector<float>().swap(m.rideCity.pt.heights); std::vector<float>().swap(m.buildCity.pt.heights);
      if (m.rideCity.terrain) {
        const std::shared_ptr<const geo::PackedTerrain> sh = m.rideCity.terrain->coarseShared();
        if (m.buildCity.terrain) m.buildCity.terrain->shareCoarse(sh);
        if (m.ground.city && m.ground.city->terrain) m.ground.city->terrain->shareCoarse(sh);
      }
      if (m.ground.city) std::vector<float>().swap(m.ground.city->pt.heights);
      drop(m.buildCity.index, {"tiles"});
    }
    { geo::ProfTimer pt("crowd");  // game.ts:1651 the crowd on the map graph; its road grid follows the graph as it grows (crowd.ts:382)
    geo::sim::CrowdConfig folk = crowd_level == 0 ? geo::sim::CROWD_none : crowd_level == 1 ? geo::sim::CROWD_some : crowd_level == 2 ? geo::sim::CROWD_busy : geo::sim::CROWD_crowded; const double pour = lk::state().POUR; folk.perKm *= pour > 0.5 ? (double)geo::cast::FOLK_POUR : pour > 0 ? (double)geo::cast::FOLK_DRIZZLE : 1;   // rain: many have gone in
    m.crowd.reset(new geo::sim::Crowd(*m.mapGraph, folk, gp::rules::zoneProp(m.rideCity.index, "crowd")));
    { auto all = [](const char* e, double& v) { if (std::getenv(e)) v = 1; }; all("GP_CHAIRS", m.crowd->G.chairShare); all("GP_PRAMS", m.crowd->G.pramShare); all("GP_SKATERS", m.crowd->G.skateShare); }   // (test aid) crowd.ts ?chairs=1, ?prams=1, ?skaters=1: every group that can has one
    m.crowd->fillNear = true;
    m.crowd->shut = [&m](const geo::ride::RideEdge& e) { return m.rideCity.rules.holes.bars(e.points, e.heights, e.foot || std::isnan(e.walk) ? 0 : e.width / 2 + e.walk / 2); };
    if (m.rideCity.profile->surface.longDecks) { m.crowd->longDecks = true; geo::game::attachDeck(*m.crowd, m.rideCity); }
    if (m.rideCity.profile->traits.downtownGrid) { geo::town::carsShare = gq::cfg().townCars; geo::town::folkShare = gq::cfg().townFolk; m.crowd->more = [](geo::Point p) { return geo::town::folk(p.x, p.z); }; m.crowd->lazyFrom = gq::cfg().lazyFolk; }
    { const geo::profile::People& folk = m.rideCity.profile->people; m.crowd->cycling = folk.cycling; m.crowd->density = folk.density; if (!folk.tops.empty()) m.crowd->G.tops = &folk.tops; if (!folk.bottoms.empty()) m.crowd->G.bottoms = &folk.bottoms; }
    geo::cast::rainy = pour > 0; geo::cast::umbrellasUp = pour > 0.5 ? (float)geo::cast::UP_POUR : pour > 0 ? (float)geo::cast::UP_DRIZZLE : 0;
    if (m.ground.city) {  // game.ts:1661 crowd.setWater(wholeWater(pkg)): a footway over water is a bridge's, its walkers live on the deck's own edges
      std::vector<std::pair<std::vector<geo::Point>, std::vector<std::vector<geo::Point>>>> rings;
      auto pts = [](const geo::Flat& f) { std::vector<geo::Point> o; for (size_t i = 0; i + 1 < f.size(); i += 2) o.push_back({f[i], f[i + 1]}); return o; };
      for (const geo::WaterBody& a : m.ground.city->water) { std::vector<std::vector<geo::Point>> hs; for (const geo::Flat& h : a.holes) hs.push_back(pts(h)); rings.push_back({pts(a.ring), std::move(hs)}); }
      m.crowd->setWater(rings);
    }
    m.crowd->warm(); }
    geo::trimHeap();
    { geo::ProfTimer pt("atlas png"); m.atlasImage = tc::load(m.root + "/public/facades/atlas.png"); }
    if (tgp::wanted() && m.buildCity.terrain) {  // trace grid: the city's rough ground and roofs; ring landmarks go in as they are built (this thread)
      geo::ProfTimer pt("trace grid"); m.trace.reset(new geo::trace::TraceGrid()); m.trace->setFar(tgp::farField(*m.buildCity.terrain, geo::memcap::tiny ? std::string() : dir + "farmass.bin"));
      m.ground.beforeMesh = [&m](int id, gp::TileGround& g) { geo::CityData* bc = &m.buildCity; tgp::tr::TileRaster r(0, 0, 0, 0, [bc](double x, double z) { return bc->heightAt(x, z); }); for (const gp::Part& p : g.parts) tgp::addPart(r, p); tgp::put(*m.trace, "lm:" + std::to_string(id), r); };
    }
    if (!m.simpleGround && m.ground.city && gp::farWanted()) { geo::ProfTimer pt("far ground grid"); m.farGrid = gp::farGrid(*m.ground.city, gq::cfg().groundStride, m.TILE); }  // city.ts:2596 distantGround (ground_far.h)
  } catch (const std::exception& e) { m.error = e.what(); }
  m.loadMs = nowMs() - t0;
  if (geo::profOn()) std::fprintf(stderr, "GP_PROFILE _job total %.0f ms\n", m.loadMs);
  std::fprintf(stderr, "[landmarks] resolved %ld entries at start, parisCivic %ld (%zu wait for their tiles)\n", m.ground.lmResolved, m.ground.lmCivic, m.ground.pendingLm.size());
  loaded = true;
  if (geo::profOn()) std::fprintf(stderr, "GP_TILE loop starts at %.0f\n", nowMs());
  if (!m.error.empty()) return;
  // the tile loop: take the nearest wanted tile nobody has taken, build it, hand it over. Its meshes and their distance models (a third to a half of the time) are made on another
  // thread while the next tile is built, one tile at a time: they arrive in the order they were built
  m.ground.meshesLater = !th::on(); std::future<void> meshing; int inHand = 0; bool building = false;   // both under m.mu; m.busy is either
  while (!m.stop) {
    std::vector<TKey> dw; TKey f{0, 0}; bool hf = false;
    { std::lock_guard<std::mutex> lk(m.mu); dw = m.dataWanted; f = m.focus; hf = m.haveFocus; }
    auto cheb = [](const TKey& a, const TKey& b) { return std::max(std::abs(a.first - b.first), std::abs(a.second - b.second)); };
    // game.ts:937 drop what is out of range (one ring past the data ring, so a rider along a boundary does not thrash)
    if (hf) {
      std::vector<TKey> far; for (const TKey& k : m.ingested) if (cheb(k, f) > m.dataRing + (int)geo::memcap::keep(DATA_KEEP)) far.push_back(k); for (const TKey& k : far) forgetTile(m, k);
      static const double trimEvery = std::getenv("GP_TRIMHEAP") ? std::atof(std::getenv("GP_TRIMHEAP")) : TRIM_EVERY_S;
      static double lastTrim = 0;
      if (!far.empty()) m.trimDue = true;
      // the memory cap (app/memcap.cpp): a piece at a time, so that nobody waits long for the heap; -1 ends when nothing more comes back
      if (const int mb = geo::memcap::trim; mb && nowMs() - m.pieceAt >= TRIM_PIECE_S * 1000) {
        const double t0 = nowMs(); const size_t got = geo::trimHeap((size_t)TRIM_PIECE_MB << 20); m.pieceAt = nowMs(); geo::memcap::trimWorst = std::max(geo::memcap::trimWorst.load(), m.pieceAt - t0); geo::memcap::trimGot = geo::memcap::trimGot + got / 1048576.0;
        int was = mb; geo::memcap::trim.compare_exchange_strong(was, got < (size_t)1 << 20 ? 0 : mb < 0 ? -1 : std::max(0, mb - TRIM_PIECE_MB));   // (asked again meanwhile: the new wish stands)
      }
      if (m.trimDue && trimEvery > 0 && nowMs() - lastTrim >= trimEvery * 1000) {
        static const size_t goal = std::getenv("GP_TRIMGOAL") ? (size_t)std::atof(std::getenv("GP_TRIMGOAL")) << 20 : (size_t)TRIM_GOAL_MB << 20;
        const double t0 = nowMs(); m.trimT0 = t0; m.trimT1 = t0 + 1e9; geo::trimHeap(goal); lastTrim = nowMs(); m.trimT1 = lastTrim; m.trimDue = false;
        m.trims++; m.maxTrimMs = std::max(m.maxTrimMs.load(), lastTrim - t0);
      }
    }
    // game.ts:838 the mid ring: point entries within it are placed (landmarks.ts:1358), those past it + 1 dropped (game.ts:936 -> landmarks.ts:1442 dropTile)
    int lj = -1;
    if (hf && !m.simpleGround && m.ground.midRing > 0) {
      if (f != m.lmFocus) {
        m.lmFocus = f;
        std::vector<std::string> re; m.ground.lmRing(f.first, f.second, re);
        const std::vector<int> gone = m.ground.lmFar(f.first, f.second);
        std::lock_guard<std::mutex> lk(m.mu);
        for (const std::string& k2 : re) { int x = 0, z = 0; if (std::sscanf(k2.c_str(), "%d,%d", &x, &z) == 2 && m.claimed.erase({x, z})) m.rebuilds++; }
        if (m.trace) for (int id : gone) m.trace->drop("lm:" + std::to_string(id));  // trace grid
        for (int id : gone) { RidePort::Impl::LmEvt e; e.drop = true; e.id = id; m.lmIn.push_back(std::move(e)); }
        if (std::getenv("GP_LMLOG") && !gone.empty()) std::fprintf(stderr, "[lmlog] ring drop %zu landmark(s) at focus %d,%d\n", gone.size(), f.first, f.second);
      }
      m.ground.lmDue(f.first, f.second, m.dataRing, [&m](int x, int z) { return m.avail.count({x, z}) > 0; });
      lj = m.ground.lmNext(f.first, f.second);
      if (lj >= 0 && m.lmTurn) { m.lmTurn = false; runLmJob(m, lj); m.publish(); continue; }  // (between the tile builds, nearest first)
      m.lmTurn = true;
    }
    // the first wanted tile nobody has taken (they come the way ahead first): built if what its build reads (two rings round it: city.ts ready(k)) is in,
    // else that is read first; with every wanted tile taken, the rest of the data ring
    TKey k{0, 0}; bool got = false;
    std::vector<TKey> need;
    {
      std::lock_guard<std::mutex> lk(m.mu);
      for (const TKey& w : m.wanted) {
        if (m.claimed.count(w)) continue;
        for (int dz = -2; dz <= 2; dz++) for (int dx = -2; dx <= 2; dx++) { const TKey n{w.first + dx, w.second + dz}; if (m.avail.count(n) && !m.ingested.count(n)) need.push_back(n); }
        if (need.empty()) { k = w; got = true; m.claimed.insert(k); m.busy = building = true; }
        break;
      }
    }
    std::vector<TKey> miss = need;
    if (!got && miss.empty()) for (const TKey& d : dw) { if (!m.ingested.count(d)) miss.push_back(d); if (miss.size() >= READ_BATCH) break; }
    if (!miss.empty()) {
      try { ingestBatch(m, miss, false); } catch (const std::exception& e) { UtilityFunctions::printerr(String("RidePort ingest: ") + e.what()); for (const TKey& d : miss) m.ingested.insert(d); }
      continue;
    }
    if (!got) { if (lj < 0) { m.idles++; std::this_thread::sleep_for(std::chrono::milliseconds(4)); } continue; }
    std::unique_ptr<TileOut> out(new TileOut());
    out->tx = k.first; out->tz = k.second;
    const double tb = nowMs();
    try {
      geo::CityData& city = m.buildCity;
      const std::string key = geo::tileKeyStr(k.first, k.second);
      std::map<std::string, geo::MeshBuilder> byStyle;
      { geo::TileBuildGuard one;  // exactly one tile build worker (the geo model/instance globals are not thread safe)
        sp::TileShadows shadows;  // city.ts:7018 the baked shadows (shadows_port.h), collected as each building is planned
        std::map<double, std::vector<geo::DrawnWall>> drawn;  // city.ts:6956 DRAWN_WALLS: what the shop signs hang on (signs_port.cpp)
        m.env.drawn = !m.simpleGround && m.ground.signs.on() ? &drawn : nullptr;
        m.ground.pendingMurals.clear(); m.env.muralOut = !m.simpleGround && gq::cfg().murals && !std::getenv("GP_NOEXTRAS") ? &m.ground.pendingMurals : nullptr;
        m.ground.pendingIvy = geo::MeshBuilder(); m.env.ivyOut = !m.simpleGround && gq::cfg().ivy && !std::getenv("GP_NOIVY") && !std::getenv("GP_NOEXTRAS") ? &m.ground.pendingIvy : nullptr;  // building-ivy.ts
        std::vector<geo::fringe::Massing> plainOnes;   // the same houses for afar (geo/fringe.hpp massing: a far page's bay by storey on flat walls, the roof kept)
        geo::door_side::Side doorSide; doorSide.classic = m.buildCity.profile->furnitureSet.plants == "classic"; doorSide.porte = m.buildCity.profile->buildings.doors == "porte"; geo::door_side::Collect doorOn(!m.simpleGround && furn::on() ? &doorSide : nullptr);   // doors, pipes, boxes at the houses' feet (furniture_port.h)
        out->fine = std::make_shared<geo::facade_fine::Set>(); geo::facade_fine::Collect fineOn(m.simpleGround ? nullptr : out->fine.get());   // the fronts' moulded parts, as pieces
        geo::buildingsStep(m.env, key, byStyle, [&](const geo::BuildingCall& c) { shadows.add(m.env, c); if (FAR_HOUSE_M > 0) { geo::fringe::Massing f = geo::fringe::asMassing(c.b); f.baseY = c.foot; f.height = c.plan.height > 0 ? c.plan.height : f.height; f.minHeight = c.minHeight; f.style = c.styleId; if (c.marin.kind) { f.wall = c.marin.paint.wall; f.shingled = c.marin.paint.roof != "#7a4a34" && c.marin.paint.roof != "#74462f"; f.roof = c.marin.roof; if (c.roofSpec) { f.roofHeight = c.roofSpec->height.value_or(0); if (c.roofSpec->colour) f.roofColour = *c.roofSpec->colour; } } plainOnes.push_back(std::move(f)); } }, [](const geo::BuildingCall&, const std::exception&) {});
        m.env.drawn = nullptr; m.env.ivyOut = nullptr; m.env.muralOut = nullptr; geo::door_side::SIDE = nullptr; if (!std::getenv("GP_OLDPOTS")) { const auto h = [&](double x, double z) { return m.env.heightAt(x, z); }; geo::pots::doors(doorSide.marks, doorSide.classic); geo::pots::ready(*m.env.city, key, m.env.nearEdges, doorSide); geo::pots::sweep(doorSide.marks, h, false); std::vector<geo::fine::Mark> more; geo::pots::street(more, doorSide, out->fine.get(), h); doorSide.marks.insert(doorSide.marks.end(), more.begin(), more.end()); if (!m.simpleGround && furn::on()) geo::kerb_life::ready(*m.env.city, key, m.env.nearEdges, doorSide); } if (m.ground.city && gq::cfg().parked && !std::getenv("GP_NOPARKED")) { auto sts = geo::stallsIn(*m.ground.city, key); if (!m.simpleGround && furn::on() && !std::getenv("GP_NOWORKS")) { geo::works::claim(sts); if (m.buildCity.profile->furnitureSet.works == "trestles" && !std::getenv("GP_OLDPOTS")) geo::works::walkSide(*m.ground.city, key, sts); geo::works::lay(doorSide.marks, sts, m.buildCity.profile->furnitureSet.works == "crowd-rails", [&](double x, double z) { return m.env.heightAt(x, z); }); } geo::kerb_life::vans(sts); for (geo::Stall& st : sts) if (st.occupied && !m.ground.city->rules.holes.open(st.x, st.z)) out->stalls.push_back(std::move(st)); }   /* none of what stands at the kerb over a hole */ doorSide.marks.erase(std::remove_if(doorSide.marks.begin(), doorSide.marks.end(), [&](const geo::fine::Mark& q) { double fl; return m.ground.city && m.ground.city->rules.holes.at(q.x, q.z, fl) != nullptr; }), doorSide.marks.end());   // road works in some kerb bays
        if (!doorSide.marks.empty()) gp::addFurniture(out->extra, key + ":doors", std::move(doorSide.marks));
        // fringe.ts massing (render/fringe.ts fringeLayer.build): the tile's `lod: far` buildings as plain walls in the style's FAR page (key "<style>-far") and the roof in the style's own;
        // the TS's non-merged fallback path (geo/fringe.hpp massing merge=false). Tile data only the bake's far ring has.
        if (gq::cfg().fringe && !std::getenv("GP_NOFRINGE")) {
          if (const geo::TileData* td = city.tileAt(key); td && !td->fringe.empty()) {
            std::vector<geo::fringe::Massing> fr;
            for (const geo::PackedFringe& p : td->fringe) { geo::fringe::Massing mm; static_cast<geo::PackedFringe&>(mm) = p; fr.push_back(std::move(mm)); }
            auto ms = geo::fringe::massing(fr, *city.profile, [&](double x, double z) { return m.env.heightAt(x, z); }, false, [](const std::string&, const std::string&) { return -1; }, key);
            for (auto& nm : ms) {
              geo::MeshBuilder& d = byStyle[nm.style];
              const size_t nv0 = d.vertexCount();
              if (!d.uvs2.empty() || true) { while (d.uvs2.size() < nv0 * 2) { d.uvs2.push_back(geo::NO_FOOT); d.uvs2.push_back(0); } }
              const uint32_t base = (uint32_t)nv0;
              d.positions.insert(d.positions.end(), nm.mesh.positions.begin(), nm.mesh.positions.end());
              d.normals.insert(d.normals.end(), nm.mesh.normals.begin(), nm.mesh.normals.end());
              d.uvs.insert(d.uvs.end(), nm.mesh.uvs.begin(), nm.mesh.uvs.end());
              d.colors.insert(d.colors.end(), nm.mesh.colors.begin(), nm.mesh.colors.end());
              for (size_t i = 0; i < nm.mesh.vertexCount(); i++) { d.uvs2.push_back(geo::NO_FOOT); d.uvs2.push_back(0); }
              for (uint32_t i : nm.mesh.indices) d.indices.push_back(base + i);
              m.fringeTris += (long)nm.mesh.indices.size() / 3;
            }
            m.fringeTiles++;
            if (m.fringeTiles <= 3 || m.fringeTiles % 50 == 0) std::fprintf(stderr, "[fringe] %s: %zu far buildings (total %ld tiles, %ld tris)\n", key.c_str(), fr.size(), m.fringeTiles.load(), m.fringeTris.load());
          }
        }
        if (!plainOnes.empty()) { std::map<std::string, geo::MeshBuilder> far_; for (auto& nm : geo::fringe::massing(plainOnes, *city.profile, [&](double x, double z) { return m.env.heightAt(x, z); }, false, [](const std::string&, const std::string&) { return -1; }, key)) far_[nm.style] = std::move(nm.mesh);
          for (auto& kv : far_) { kv.second.uvs2.clear(); for (size_t i = 0; i < kv.second.vertexCount(); i++) { kv.second.uvs2.push_back(geo::NO_FOOT); kv.second.uvs2.push_back(0); } out->far_.push_back(pack(kv.first, kv.second)); auto& q = out->far_.back(); q.level = 2; q.tris = (int64_t)q.I.size() / 3; } }
        if (!drawn.empty() && !m.simpleGround) m.ground.shopGoods.tile(city, *m.ground.city, m.root, key, k.first, k.second, drawn, out->extra);   // what the shops put out on the pavement (goods_port.cpp)
        if (!drawn.empty()) m.ground.signs.addWalls(key, std::move(drawn));
        if (!m.simpleGround) m.ground.lettering.tile(key, k.first, k.second, byStyle, out->extra);   // the famous name signs on ordinary buildings (letters_port.cpp)
        if (!m.simpleGround) shadows.finish(city, key, out->extra); }
      th::Acc hacc;
      if (th::on()) for (auto& kv : byStyle) if (!kv.second.indices.empty()) hacc.add("b:" + kv.first, kv.second.positions.data(), kv.second.positions.size(), kv.second.indices.data(), kv.second.indices.size());
      auto needPage = [&](const std::string& style) {
        const std::string page = geo::wallPageOf(style); if (m.pagesSent.count(page)) return; m.pagesSent.insert(page);
        Ref<Image> im = tc::load(m.root + "/public/facades/walls/" + page + ".png"); if (im.is_valid()) out->pages.push_back({page, im});
      };
      for (auto& kv : byStyle) {
        if (kv.second.indices.empty()) continue;
        out->meshes.push_back(pack(kv.first, kv.second));
        out->meshes.back().tris = (int64_t)out->meshes.back().I.size() / 3;
        if (!out->far_.empty()) out->meshes.back().level = 1;
        needPage(kv.first); kv.second = geo::MeshBuilder();   // (packed: its doubles go before the ground is built)
      }
      if (out->fine) for (const auto& c : out->fine->cells) needPage(c.style);
      for (auto& q : out->far_) { needPage(q.style); out->meshes.push_back(std::move(q)); } out->far_.clear();
      { bool any = false; Vector3 lo, hi; for (auto& q : out->meshes) if (q.level) for (int64_t i = 0; i < q.P.size(); i++) { const Vector3 p = q.P[i]; lo = any ? lo.min(p) : p; hi = any ? hi.max(p) : p; any = true; } if (any) out->houses = AABB(lo, hi - lo); }
      if (!m.simpleGround) {
        const bool ownTwos = m.ground.city && gq::cfg().scooters != 0 && !std::getenv("GP_NOSCOOTERS"); if (ownTwos) geo::j6(*m.ground.city).motoRows.emplace();   // (the rows of parked motorcycles come back as places, not as boxes)
        m.ground.tile(key, k.first, k.second, out->extra);
        if (ownTwos) { auto& rows = geo::j6(*m.ground.city).motoRows; if (rows) for (const auto& r : *rows) { const double lv = geo::beside::at([&](int i, int j) { return m.ground.city->edgesIn.find(geo::tileKeyStr(i, j)); }, k.first, k.second, r[0], r[1]); for (auto q : geo::scooters::parkedIn({r[0], r[1], r[2], r[3], r[4]})) { if (std::isnan(lv) && m.ground.city->rules.holes.open(q.x, q.z)) continue; q.y = lv; out->twos.push_back(q); } } rows.reset(); }
        // landmarks.ts:1828 a landmark's new paving: its trees and plants go (game.ts:1230), and every built tile it reaches is built again (city.ts paveGround)
        if (m.veg.ready) for (const std::vector<double>& r : out->extra.groundRings) m.veg.clear(r);
        if (!m.ground.groundRe.empty()) {
          std::lock_guard<std::mutex> lk(m.mu);
          for (const std::string& gk : m.ground.groundRe) { int x = 0, z = 0; if (std::sscanf(gk.c_str(), "%d,%d", &x, &z) == 2 && m.claimed.erase({x, z})) m.rebuilds++; }
          m.ground.groundRe.clear();
        }
        if (out->stalls.empty() && m.ground.city && gq::cfg().parked && !std::getenv("GP_NOPARKED")) for (geo::Stall& st : geo::stallsIn(*m.ground.city, key)) if (st.occupied && !m.ground.city->rules.holes.open(st.x, st.z)) out->stalls.push_back(std::move(st));
        if (const geo::TileData* td = city.tileAt(key)) {  // life.addStops / addRails (game.ts:1778): the tile's railways and tram stops
          out->waters = cityport::waterOf(*td);
          out->sky = cityport::skyOf(*td, gq::cfg().birds && !std::getenv("GP_NOBIRDS"));
          for (const geo::PackedFurniture& f : td->furniture) if (f.kind == "tramstop") out->tramStops.push_back({f.x, f.z});
          for (const geo::PackedRail& r : td->rails) {
            geo::sim::TrainRailIn x; x.id = r.id; x.kind = r.kind; x.cable = r.cable; x.light = r.light; x.funicular = r.funicular; x.disused = r.disused;
            x.points = r.points; x.heights = r.heights;
            out->rails.push_back(std::move(x));
          }
        }
        if (!out->extra.error.empty()) UtilityFunctions::printerr(String("RidePort ground: ") + out->extra.error.c_str());
        if (th::on()) {
          for (const gp::Part& p : out->extra.parts) hacc.add("g:" + p.name + "|" + p.mat, (const float*)p.d.P.ptr(), (size_t)p.d.P.size() * 3, p.d.I.ptr(), (size_t)p.d.I.size(), (uint64_t)(p.nv * 1000003 + p.nt * 1009 + p.ninst));
          hacc.print(key);
        }
        if (m.veg.ready) {
          const geo::TileData* td = city.tileAt(key);
          geo::CityData* bc = &city;
          if (!m.veg.waterAt && m.ground.city) { geo::City* gc = m.ground.city.get(); m.veg.waterAt = [gc](double x, double z) { return gc->waterLevelAt(x, z); }; }
          m.veg.open = [bc](double x, double z, double y) { return bc->rules.holes.open(x, z, y); }; m.veg.drawnParts = &out->extra.parts; if (td) out->veg = m.veg.tile(*td, k.first, k.second, m.TILE, [bc](double x, double z) { return bc->heightAt(x, z); }, &out->extra.decks, &out->extra.lmPlants, &out->extra.quayTrees, &out->extra.boulders); m.veg.drawnParts = nullptr;
          sp::addLeafPart(out->extra, out->veg.leaf, key);  // vegetation.ts:180 the tile's tree shade
          if (td) try { nlp::tile(out->extra, *m.ground.city, city, out->veg, *td, key, k.first, k.second, m.TILE); } catch (const std::exception& e) { UtilityFunctions::printerr(String("night lights: ") + e.what()); }
        }
      } else {
      // ground: one grid per tile (city_port.cpp)
      const double STEP = 4;
      const int nq = (int)(m.TILE / STEP), nv = nq + 1;
      const double gx = k.first * m.TILE, gz = k.second * m.TILE;
      geo::MeshBuilder g;
      std::vector<double> H((size_t)nv * nv);
      for (int j = 0; j < nv; j++) for (int i = 0; i < nv; i++) H[(size_t)j * nv + i] = city.heightAt(gx + i * STEP, gz + j * STEP);
      auto h = [&](int i, int j) { return H[(size_t)std::min(std::max(j, 0), nq) * nv + (size_t)std::min(std::max(i, 0), nq)]; };
      for (int j = 0; j < nv; j++) for (int i = 0; i < nv; i++) {
        g.positions.insert(g.positions.end(), {gx + i * STEP, h(i, j), gz + j * STEP});
        const double dx = (h(i + 1, j) - h(i - 1, j)) / (2 * STEP), dz = (h(i, j + 1) - h(i, j - 1)) / (2 * STEP);
        const double l = std::sqrt(dx * dx + 1 + dz * dz);
        g.normals.insert(g.normals.end(), {-dx / l, 1 / l, -dz / l});
        g.uvs.insert(g.uvs.end(), {(double)i, (double)j});
        g.colors.insert(g.colors.end(), {0.3, 0.34, 0.27, 7});
      }
      for (int j = 0; j < nq; j++) for (int i = 0; i < nq; i++) {
        const uint32_t a = (uint32_t)(j * nv + i);
        g.indices.insert(g.indices.end(), {a, a + 1, a + (uint32_t)nv, a + 1, a + (uint32_t)nv + 1, a + (uint32_t)nv});
      }
      out->meshes.push_back(pack("", g)); out->meshes.back().tris = (int64_t)out->meshes.back().I.size() / 3;
      }
    } catch (const std::exception& e) { UtilityFunctions::printerr(String("RidePort tile: ") + e.what()); }
    if (m.trace) try { geo::CityData* bc = &m.buildCity; out->posts.take(k.first * m.TILE, k.second * m.TILE, m.TILE, [bc](double x, double z) { return bc->heightAt(x, z); }); } catch (const std::exception&) {}  // trace grid
    out->ms = nowMs() - tb;
    if (geo::profOn()) std::fprintf(stderr, "GP_TILE built %d,%d %.0f ms (start %.0f, done %.0f)\n", k.first, k.second, out->ms, tb, nowMs());
    // memory (port-only): the per-station street-furniture models (velib / bike / moto parking, keyed by count and seed) go after each build
    // instead of piling up for the whole ride (geo::forgetMemoModels); the next build that wants one makes it again, the same
    geo::forgetMemoModels({"velib|", "moto|", "parking|"});
    if (m.onTile) m.onTile(*out);
    m.sendPics(out->pages, out->extra.images);
    if (meshing.valid()) meshing.wait();
    { std::lock_guard<std::mutex> lk(m.mu); inHand++; building = false; }
    meshing = std::async(std::launch::async, [&m, &inHand, &building, o = out.release()] {
      std::unique_ptr<TileOut> out(o); const double t0 = nowMs();
      if (m.trace) try {  // trace grid: the tile's meshes, while they are still arrays
        const auto far = m.trace->farForWorker(); const TileOut* q = out.get(); const double T = m.TILE; tgp::tr::TileRaster r(q->tx * T, q->tz * T, (q->tx + 1) * T, (q->tz + 1) * T, [q, far](double x, double z) { return q->posts.at(x, z, *far); });
        for (const MeshData& d : q->meshes) r.add(tgp::tr::wallInfo(d.style), (const float*)d.P.ptr(), (size_t)d.P.size(), d.C.ptr(), d.I.ptr(), (size_t)d.I.size());
        for (const gp::Part& p : q->extra.parts) tgp::addPart(r, p);
        tgp::addVeg(r, q->veg); tgp::put(*m.trace, geo::tileKeyStr(q->tx, q->tz), r);
        TKey f; { std::lock_guard<std::mutex> lk(m.mu); f = m.focus; } m.trace->forgetTiles(f.first, f.second, m.traceKeep);
      } catch (const std::exception& e) { UtilityFunctions::printerr(String("RidePort trace grid: ") + e.what()); }
      try {
        if (gp::lodCfg.on) gp::par::each((int)out->meshes.size(), [&](int i) { auto& q = out->meshes[(size_t)i]; q.mesh = toMesh(q, true); q.P = {}; q.N = {}; q.U = {}; q.U2 = {}; q.C = {}; q.I = {}; });
        gp::GroundBuilder::meshParts(out->extra);
      } catch (const std::exception& e) { UtilityFunctions::printerr(String("RidePort meshes: ") + e.what()); }
      if (geo::profOn()) std::fprintf(stderr, "GP_TILE meshed %d,%d %.0f ms\n", out->tx, out->tz, nowMs() - t0);
      std::lock_guard<std::mutex> lk(m.mu); m.pending.push_back(std::move(out)); if (--inHand == 0 && !building) m.busy = false;
    });
    if (geo::memcap::lean || geo::memcap::level >= 2) meshing.wait();   // the cap: one after the other, a lower peak
  }
  if (meshing.valid()) meshing.wait();
}

// ---- main thread ---------------------------------------------------------------------------------------------------------------
// (port-only test, GP_MEMATTR=<sim s>: where the long ride's heap goes) at that sim time the worker is stopped and the big holders are freed one by one,
// each printing the malloc-in-use it gave back (RIDE-MEMATTR); then the process exits. Destructive: the numbers are live bytes, not estimates.
static void memAttrib(RidePort::Impl& m) {
  geo::trimHeap();
  const double h00 = geo::heapMB();
  std::string line = "RIDE-MEMATTR heap=" + std::to_string((int)h00);
  { Performance* pf = Performance::get_singleton(); char b[200];
    std::snprintf(b, sizeof b, " objs=%.0f res=%.0f nodes=%.0f gdstatic=%.1f crowdBuilt=%ld carShapes=%ld", pf->get_monitor(Performance::OBJECT_COUNT), pf->get_monitor(Performance::OBJECT_RESOURCE_COUNT), pf->get_monitor(Performance::OBJECT_NODE_COUNT), pf->get_monitor(Performance::MEMORY_STATIC) / 1048576.0, m.crowdF ? (long)m.crowdF->built() : 0L, m.cars ? (long)m.cars->shapes() : 0L);
    line += b; }
  auto step = [&line](const char* name, const std::function<void()>& f) { const double h0 = geo::heapMB(); f(); const double d = h0 - geo::heapMB(); char b[64]; std::snprintf(b, sizeof b, " %s=%.1f", name, d); line += b; };
  step("pending", [&] { m.pending.clear(); m.cur.reset(); m.rideIn.clear(); });
  step("sims", [&] { m.transit.reset(); m.ddrv.reset(); m.dglue.reset(); m.freeRider.reset(); m.freeWorld.reset(); geo::lowwalls::clear(); m.loop.reset(); m.traffic.reset(); m.crowd.reset(); m.signals.reset(); m.frame.reset(); m.nav.reset(); m.grid.clear(); });
  step("mapGraph", [&] { m.mapGraph.reset(); m.filer = geo::game::MapGraphFiler(); });
  step("rideGraph", [&] { m.graph.reset(); });
  if (m.ground.city) {
    geo::City& c = *m.ground.city;
    step("g.legacy", [&] { auto& o = const_cast<geo::Json&>(c.index).o; o.erase(std::remove_if(o.begin(), o.end(), [](const std::pair<std::string, geo::Json>& kv) { return kv.first == "legacy"; }), o.end()); });
    step("g.bayCache", [&] { c.bayCache.clear(); });
    step("g.j6", [&] { geo::j6(c) = geo::J6State(); });
    step("g.index", [&] { c.index = geo::Json(); });
    step("g.terrain", [&] { c.terrain.reset(); c.pt = geo::PackedTerrain(); c.rules.clear(); });
    step("g.grade", [&] { c.grade = geo::StreetGrade(); c.gradeIn = decltype(c.gradeIn)(); c.gradeRefs = decltype(c.gradeRefs)(); });
    step("g.water", [&] { c.water.clear(); c.quayWalls.clear(); c.waterRings.clear(); });
    step("g.tiles", [&] { c.edgesIn = decltype(c.edgesIn)(); c.nodes = decltype(c.nodes)(); c.buildingsIn = decltype(c.buildingsIn)(); c.areasIn = decltype(c.areasIn)(); c.pointsIn = decltype(c.pointsIn)(); c.nodesIn = decltype(c.nodesIn)(); c.own.clear(); c.outlines = decltype(c.outlines)(); });
    step("g.city", [&] { m.ground.covers.reset(); m.ground.city.reset(); });
  }
  step("g.lmPending", [&] { m.ground.pendingLm.clear(); m.ground.byIdIndex.clear(); m.ground.wantedIds.clear(); });
  step("g.lms", [&] { std::vector<gp::LM>().swap(m.ground.lms); });
  step("g.rest", [&] { m.ground.~GroundBuilder(); new (&m.ground) gp::GroundBuilder(); });
  step("tileNodes", [&] { for (auto& kv : m.tiles) { if (kv.second->get_parent()) kv.second->get_parent()->remove_child(kv.second); memdelete(kv.second); } m.tiles.clear(); });
  step("castR", [&] { m.castR.reset(); }); step("castF", [&] { m.castF.reset(); });   // people
  step("crowdF", [&] { m.crowdF.reset(); });
  step("cars", [&] { m.cars.reset(); });
  step("ferris", [&] { m.ferris.reset(); });
  step("skyline", [&] { m.skyline.reset(); });
  step("balloons", [&] { m.balloons.reset(); });
  step("boats", [&] { m.boatFleet.reset(); });
  step("skyLife", [&] { m.skyLife.reset(); });
  step("trams", [&] { m.trams.reset(); m.farMass.reset(); });
  step("simRoot", [&] { m.statuePool = nullptr; if (m.simRoot) { if (m.simRoot->get_parent()) m.simRoot->get_parent()->remove_child(m.simRoot); memdelete(m.simRoot); m.simRoot = nullptr; } m.fCar = m.fBus = m.fTwo = m.fWalk = m.fCycle = RidePort::Impl::Fleet(); });
  step("veg", [&] { m.veg.~VegShared(); new (&m.veg) vp::VegShared(); });
  step("prep+env", [&] { m.rideTilePrep.~TilePrep(); new (&m.rideTilePrep) geo::TilePrep(); m.env = geo::BuildingsEnv(); m.rideCity.prepare = nullptr; m.buildCity.prepare = nullptr; });
  step("tex", [&] { m.pageTex.clear(); m.atlasTex.unref(); m.atlasImage.unref(); m.mats.clear(); m.gmats = gp::GroundMats(); });
  for (geo::CityData* cd : {&m.buildCity, &m.rideCity}) {
    const std::string p = cd == &m.buildCity ? "b." : "r.";
    step((p + "buildingsIn").c_str(), [&] { cd->buildingsIn.clear(); });
    step((p + "tiles").c_str(), [&] { std::vector<geo::TileData>().swap(cd->tiles); });
    step((p + "edgesIn").c_str(), [&] { cd->edgesIn.clear(); });
    step((p + "terrain").c_str(), [&] { cd->terrain.reset(); cd->rules.clear(); });
    step((p + "grade").c_str(), [&] { cd->grade = geo::StreetGrade(); cd->gradeIn.clear(); cd->gradeRefs.clear(); cd->edgeBuckets.clear(); cd->edgeSeen.clear(); });
    step((p + "index").c_str(), [&] { cd->index = geo::Json(); cd->profile = geo::profile::none(); });
  }
  memtrace::dump("rest");
  char b[96]; std::snprintf(b, sizeof b, " rest=%.1f gdstatic_end=%.1f", geo::heapMB(), Performance::get_singleton()->get_monitor(Performance::MEMORY_STATIC) / 1048576.0); line += b;
  std::printf("%s\n", line.c_str()); std::fflush(stdout);
  if (const char* w = std::getenv("GP_MEMATTR_WAIT")) { std::printf("RIDE-MEMATTR-WAIT pid=%d\n", (int)getpid()); std::fflush(stdout); std::this_thread::sleep_for(std::chrono::seconds(std::atoi(w))); }  // (attach heap / malloc_history)
  std::_Exit(0);
}

void RidePort::_process(double delta) {
  if (!I) return;
  Impl& m = *I;
  const double f0 = nowMs(); if (ready) delta = m.splash.slow(delta);   // (test aid)
  m.clockS += delta;
  if (!ready) {
    if (!loaded) return;
    if (!m.error.empty()) { if (!m.workerDone) { m.workerDone = true; UtilityFunctions::printerr(String("RidePort: ") + m.error.c_str()); failed = true; emit_signal("ride_ready"); } return; }
    m.nav.reset(new geo::ride::Navigator(*m.graph, m.start, geo::ride::rideExitsOf));
    m.nav->fast = false;
    m.frame.reset(new geo::ride::RiderFrame(*m.graph, *m.nav));
    m.groundMat.instantiate();
    m.groundMat->set_shader(ResourceLoader::get_singleton()->load("res://shaders/ground_simple.gdshader"));
    if (!*Impl::phoneRoom()) m.shader = ResourceLoader::get_singleton()->load("res://shaders/port/facade-material.gdshader");
    else { m.shader.instantiate(); m.shader->set_code(String((std::string("shader_type spatial;\nrender_mode unshaded, cull_back, depth_draw_opaque, fog_disabled;\n") + Impl::phoneRoom() + "#include \"res://shaders/port/facade-material.gdshaderinc\"\n").c_str())); }
    if (m.atlasImage.is_valid()) m.atlasTex = ImageTexture::create_from_image(m.atlasImage);
    if (m.litter.on) m.gmats.litter = &m.litter;
    m.gmats.atlas = m.atlasTex; m.gmats.stones = m.buildCity.profile->surface; m.gmats.houses = [this](const std::string& s) { return I->facadeMat(s); };
    if (!m.simpleGround) if (Node3D* sea = gp::distantSeaNode(m.rideCity, m.gmats)) add_child(sea);  // city.ts:2597 distantSea: the open sea, owned by the city (ground_port.h)
    if (m.farGrid) { m.farGround.reset(new gp::FarGround(std::move(*m.farGrid), m.TILE, gq::cfg().farGroundChunk)); m.farGrid.reset(); if (m.farGround->empty()) m.farGround.reset(); }  // city.ts:2596 distantGround past the tiles
    // the placeholder rider (TS frame, child of this node): a box bike and a capsule body
    m.rider = memnew(Node3D); m.rider->set_name("rider"); add_child(m.rider);
    if (bp::enabled()) m.blobs.init(this);
    {  // far-massing.ts: the whole city as blocks beyond the streamed tiles, from high up (game.ts:1133-1142)
      m.farMassMode = gq::cfg().farMass;
      if (const char* e = std::getenv("GP_FARMASS")) m.farMassMode = std::atoi(e);
      if (m.farMassMode > 0 && !geo::memcap::tiny) { m.farMass.reset(new gp::FarMassPort()); if (!m.farMass->load(m.root + "/public/cities/" + m.cityId + "/v3/farmass.bin", m.TILE, this)) m.farMass.reset(); }
    }
    Ref<StandardMaterial3D> bm; bm.instantiate(); bm->set_albedo(Color(0.9f, 0.35f, 0.1f)); bm->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
    Ref<StandardMaterial3D> pm; pm.instantiate(); pm->set_albedo(Color(0.15f, 0.25f, 0.8f)); pm->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
    Ref<BoxMesh> bx; bx.instantiate(); bx->set_size(Vector3(0.12f, 0.9f, 1.7f)); bx->set_material(bm);
    MeshInstance3D* bike = memnew(MeshInstance3D); bike->set_mesh(bx); bike->set_position(Vector3(0, 0.45f, 0)); m.rider->add_child(bike);
    Ref<CapsuleMesh> cp; cp.instantiate(); cp->set_radius(0.25f); cp->set_height(1.0f); cp->set_material(pm);
    MeshInstance3D* body = memnew(MeshInstance3D); body->set_mesh(cp); body->set_position(Vector3(0, 1.05f, 0)); m.rider->add_child(body);
    // traffic + crowd on the MAP graph (game.ts:1299 Signals over city.lit, :1435 Traffic, :1651 Crowd (level 'some'; Paris x2 people, x1.6 cyclists)), driven by the real game loop (game/loop.hpp)
    Impl* mp = &m;
    m.signals.reset(new geo::sim::Signals(*m.mapGraph, [mp](geo::ride::Id id) { return mp->litIds.count((double)id) > 0; },
      [mp](geo::ride::Id id) { const geo::ride::Node* n = mp->mapGraph->findNode(id); return n && mp->litTiles.count({(int)std::floor(n->at.x / mp->TILE), (int)std::floor(n->at.z / mp->TILE)}) > 0; }));
    geo::sim::TrafficOptions topt; topt.signals = m.signals.get(); topt.density = m.rideCity.profile->traffic.density; for (int i = 0; i < 4; i++) topt.twoWheelers.v[i] = m.rideCity.profile->traffic.twoWheelers[i]; gp::rules::fill(topt, m.rideCity);
    m.traffic.reset(new geo::sim::Traffic(*m.mapGraph, traffic_level == 0 ? geo::sim::TRAFFIC_none : traffic_level == 1 ? geo::sim::TRAFFIC_some : traffic_level == 2 ? geo::sim::TRAFFIC_busy : geo::sim::TRAFFIC_dense, topt)); if (m.rideCity.profile->traits.downtownGrid) m.traffic->lazyFrom = gq::cfg().lazyCars;
    {
      geo::game::World w;
      w.edgesNear = [mp](double x, double z) {  // city.edgesNear (city.ts:7220): the ids of the 3x3 tiles' edge pieces, as map edges (game.ts:4000)
        std::vector<const geo::ride::RideEdge*> out;
        const auto [cx, cz] = mp->rideCity.tileOf(x, z);
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
          auto it = mp->rideCity.edgesIn.find(geo::tileKeyStr(cx + dx, cz + dz));
          if (it == mp->rideCity.edgesIn.end()) continue;
          for (const geo::PackedEdge& e : it->second) if (const geo::ride::RideEdge* g = mp->mapGraph->findEdge((geo::ride::Id)e.id)) out.push_back(g);
        }
        return out;
      };
      geo::CityData* rc = &m.rideCity;
      w.heightAt = [rc](double x, double z) { return rc->heightAt(x, z); };
      w.clearBehind = [rc](double x, double z, double dx, double dz, double want) {   // city.ts clearBehind: the chase camera stops short of a wall behind the rider
        const auto [cx, cz] = rc->tileOf(x, z); constexpr double STEP = 0.6, MARGIN = 0.9, LEAST = 2.2;
        for (double d = STEP; d <= want; d += STEP) for (int tz = -1; tz <= 1; tz++) for (int tx = -1; tx <= 1; tx++) { const geo::TileData* td = rc->tileAt(geo::tileKeyStr(cx + tx, cz + tz)); if (!td) continue;   // (the rider's copy has no buildingsIn)
          for (const geo::PackedBuilding& b : td->buildings) if (!b.vault && b.minHeight.value_or(0) < 3 && geo::withinRing(b.ring, x + dx * d, z + dz * d, MARGIN)) return std::max(LEAST, d - STEP - 0.3); }
        return want;
      };
      w.loading = [mp, this]() {
        if (loadingScreen && loading() < 1 && mp->loop->simT - mp->holdFrom < SCREEN_HOLD_MAX_S) return true;   // (nobody rides off behind the loading screen)
        // START_HOLD: nobody rides off onto a tile that is not drawn yet; the one hold at the start (released once the tile under them is in)
        if (mp->startReleased) return false;
        const geo::Point at = mp->nav->at();
        const TKey under{(int)std::floor(at.x / mp->TILE), (int)std::floor(at.z / mp->TILE)};
        if (!mp->avail.count(under) || mp->tiles.count(under) || mp->loop->simT - mp->holdFrom > START_HOLD_MAX_S) { mp->startReleased = true; return false; }
        return true;
      };
      double* pw = &power; auto* en = &energy;
      w.power = [pw, en]() -> std::optional<double> { return *en ? (*en)->allowed(*pw) : *pw; };   // game.ts:3776
      m.loop.reset(new geo::game::GameLoop(*m.graph, *m.mapGraph, *m.nav, *m.frame, *m.traffic, *m.crowd, std::move(w)));
      // game.ts:2111 new Delivery(...) with modes.ts trainer's autoAccept 12 s: the hands-off rider's whole route (offer -> pickup -> drop-off -> next offer)
      m.dglue.reset(new geo::game::DeliveryGlue(m.rideCity.tiles, *m.mapGraph, *m.graph, m.rideCity.index, [rc](double x, double z) { return rc->heightAt(x, z); }));
      m.ddrv.reset(new geo::game::DeliveryDriver(*m.dglue, geo::game::DeliveryDriver::config(*m.dglue, m.rideCity.index, *m.rideCity.profile, m.root, true, std::optional<double>(12.0)   /* couch too: nobody has a hand free (the owner) */, true), (double)seed));
      if (!std::getenv("GP_KEEPLEGACY")) { for (auto& kv : m.rideCity.index.o) if (kv.first == "tiles") kv.second = geo::Json(); }  // memory (port-only): read just above, never again
      m.ddrv->attach(*m.loop); m.ddrv->onEvent = [this](const geo::game::DeliveryEvent& e, std::optional<geo::Point>) { if (onJob) onJob(e); }; if (delivered0) set_delivered(delivered0);
      { auto* dd = m.ddrv.get(); bool* on = &jobs; m.loop->deliver = [dd, on](double dt, geo::Point at, bool hold, double) { if (*on) dd->update(dt, at, hold); }; }
      m.frame->ride.speedup = play == "couch" ? 2 : play == "trainer" ? 1.25 : 1; fastFrom(); set_free(freeOn);   // modes.ts MODES
    }
    m.simRoot = memnew(Node3D); m.simRoot->set_name("sims"); add_child(m.simRoot);
    Ref<Shader> vsh; vsh.instantiate(); vsh->set_code(VEHICLE_SHADER);
    Ref<Shader> psh; psh.instantiate(); psh->set_code(PERSON_SHADER);
    makeFleet(m.simRoot, m.fCar, "cars", carMesh(), vsh, CAP_CAR); makeFleet(m.simRoot, m.fBus, "buses", busMesh(), vsh, CAP_BUS);
    makeFleet(m.simRoot, m.fTwo, "twowheelers", twoMesh(), vsh, CAP_TWO);
    m.scoot = gq::cfg().scooters != 0 && !std::getenv("GP_NOSCOOTERS");
    if (m.scoot) { static const char* nm[4] = {"scooters", "vespas", "motos", "cruisers"}; for (int k = 0; k < 4; k++) makeFleet(m.simRoot, m.fTwoM[k], nm[k], machineMesh(k), vsh, CAP_TWO); }
    makeFleet(m.simRoot, m.fWalk, "walkers", personMesh(), psh, CAP_WALK); makeFleet(m.simRoot, m.fCycle, "cyclists", cyclistMesh(), psh, CAP_CYCLE);
    { const char* cb = std::getenv("GP_CARBOXES"); if (!(cb && *cb && std::string(cb) != "0")) { m.cars.reset(new cityport::CarFleet(m.simRoot, m.rideCity.profile)); m.cars->setBlobs(&m.blobs); } }
    if (m.cars) m.loop->parkedNear = [mp](double x, double z, double r) { return mp->cars->parkedNear(x, z, r); };   // game.ts:4164 traffic.setParked(city.parkedNear)
    { const char* nt = std::getenv("GP_NOTRAMS"); if (gq::cfg().trams && !(nt && *nt && std::string(nt) != "0")) { m.trams.reset(new cityport::TramFleet(m.simRoot, m.rideCity.profile->transit.stock)); m.trams->setBlobs(&m.blobs); } }
    m.boatFleet.reset(new cityport::BoatFleet(m.simRoot, &m.gmats, m.rideCity));
    m.skyLife.reset(new cityport::SkyLife(m.simRoot, &m.rideCity));   // aircraft.ts + birds.ts
    if (!m.skyLife->aircraftOn() && !m.skyLife->birdsOn()) m.skyLife.reset();
    m.ferris.reset(new cityport::FerrisPort(m.simRoot, &m.gmats, m.rideCity));
    m.balloons.reset(new cityport::BalloonPort(m.simRoot, &m.gmats, m.rideCity)); if (!m.balloons->count()) m.balloons.reset();  // paris/balloons.ts
    { geo::CityData* cdp = &m.rideCity; m.skyline.reset(new cityport::SkylinePort(m.simRoot, &m.gmats, m.root, m.cityId, [cdp](double x, double z) { return cdp->heightAt(x, z); })); if (!m.skyline->count()) m.skyline.reset(); }  // render/landmarks.ts placeSkyline + sf/far-clusters.ts
    if (auto sh = m.ground.statues.shared()) { m.statuePool = memnew(StatuePool); m.statuePool->set_name("statues"); m.simRoot->add_child(m.statuePool); m.statuePool->setup(sh, &m.gmats); }
    if (m.trams) {
      m.loop->beforeTraffic = [mp]() { if (mp->trams) { mp->traffic->setTransit(mp->trams->sim().transitBodies); mp->traffic->clearWay = mp->trams->sim().wayAhead; mp->traffic->tramWay = mp->trams->sim().rideWay; if (mp->crowd) mp->crowd->tramWay = mp->trams->sim().rideWay; mp->trams->sim().riderAboard = mp->transit && mp->transit->aboard(); mp->trams->sim().watch = mp->loop->freeStep ? &mp->traffic->watch : nullptr; } };
      // game.ts:1720 life.trackDirection: which way a street track runs, from where it lies in its street (the map graph's edges near the track's middle)
      mp->trams->sim().trackDirection = [mp](const std::vector<geo::ProfPt>& pts) { return geo::sim::trackRun(pts, [mp](double x, double z) { std::vector<const geo::ride::RideEdge*> o; const auto [cx, cz] = mp->rideCity.tileOf(x, z); for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { auto it = mp->rideCity.edgesIn.find(geo::tileKeyStr(cx + dx, cz + dz)); if (it != mp->rideCity.edgesIn.end()) for (const geo::PackedEdge& e : it->second) if (auto* f = mp->mapGraph->findEdge((geo::ride::Id)e.id)) o.push_back(f); } return o; }, mp->mapGraph->side); };
    }
    if (!std::getenv("GP_OLDPEOPLE")) m.castF.reset(new cityport::CastFleet(m.simRoot, m.root, *m.mapGraph)), m.castF->livesIn(m.rideCity.profile->people); if (m.castF && !std::getenv("GP_OLDRIDERS")) m.castR.reset(new cityport::CastRiders(m.simRoot, m.rideCity.profile->people.helmets, std::getenv("GP_RIDER") ? std::atoi(std::getenv("GP_RIDER")) : cityport::riderPicked()));   // people
    { const char* cb = std::getenv("GP_CROWDBOXES"); if (!(cb && *cb && std::string(cb) != "0")) m.crowdF.reset(new cityport::CrowdFleet(m.simRoot, m.rideCity.profile, m.rider, !m.simpleGround && m.ground.terraces.wantsDiners() && lk::state().POUR < 0.5 ? gq::cfg().cafeDinerBodies : 0, m.scoot ? RIDE_VARIANTS : 0)); if (m.crowdF) m.crowdF->units(unitsAsked); }
    // game.ts:4129 the rider's bump on a walker's dog / lead reads the dog where it is drawn (dog-walks.ts:103); the banner for the HUD (game.ts:4144)
    m.loop->leadTest = std::getenv("GP_LEADTEST") != nullptr;  // (test aid, off by default) see Loop::leadTest
    m.loop->dogWhere = [mp](int id, double& x, double& z, double& h, double hand[2]) { const cityport::DogsPort* d = mp->crowdF ? mp->crowdF->dogs() : nullptr; return d && d->where(id, x, z, h, hand); };
    {   // the transit (game.ts:2685-2782): the vehicles that run here, boarded
      m.transit.reset(new geo::game::TransitLoop(*m.nav, *m.graph, *m.frame)); geo::game::TransitLoop& t = *m.transit; t.words = m.rideCity.profile->transit; t.trains = m.trams ? &m.trams->sim() : nullptr;
      { geo::CityData* rc = &m.rideCity; t.heightAt = [rc](double x, double z) { return rc->heightAt(x, z); }; }
      if (m.ferris && m.ferris->ride()) t.rides.all.push_back(m.ferris->ride()); if (m.balloons) for (int i = 0; i < m.balloons->count(); i++) t.rides.all.push_back(m.balloons->ride(i));
      if (m.trams && m.rideCity.profile->modules.has("salesforce-park") && m.rideCity.proj) m.trams->sim().addRails({geo::game::parkGondola(*m.rideCity.proj)}, "park");   // game.ts:1713 (a tile of its own: no tile's going drops it)
      t.banner = [this](const std::string& a, const std::string& b) { banner(a, b); }; t.note = [this](const std::string& s) { if (onNote) onNote(s); };
      t.placeName = [mp]() {   // game.ts:2387: the landmark there, else the street
        const geo::Point p = mp->nav->at(); std::string best = mp->nav->edge().name; double d = 150; for (auto& q : gp::placedModels().within(p.x, p.z, d)) { const double e = std::hypot(q.x - p.x, q.z - p.z); if (e < d) { d = e; best = q.name.substr(0, q.name.find(" \u2014 ")); } } return best;
      };
      t.changed = [mp](bool aboard) {   // game.ts:2752 boarding drops the destination; PORT-ONLY: off again, the job under way is aimed at again (else its rider would hold the course for ever)
        if (aboard) { mp->frame->destination.reset(); mp->frame->clearRoute(); } else if (mp->ddrv && mp->ddrv->lastDest && mp->ddrv->setRoute) mp->ddrv->setRoute(mp->ddrv->lastDest);
      };
      if (const char* ab = std::getenv("GP_AUTOBOARD")) t.autoBoard = ab;   // (test aid) board this kind whenever one is offered: cable, streetcar, gondola, wheel, a ride's id, or 1 = any
      m.loop->heldFor = [this, mp](double dt) -> std::string { if (obsOn) return "frozen"; if (mp->trams && mp->signals) { const auto& on = mp->transit->transit.aboard(); mp->transitLights.step(dt, on && (on->kind == geo::game::TransitKind::streetcar || on->kind == geo::game::TransitKind::cable) ? std::atoi(on->id.c_str()) : -1, mp->trams->sim(), *mp->graph, *mp->signals, mp->traffic->clock()); } const geo::Point at = mp->haveOut ? mp->out.at : mp->nav->at(); return mp->transit->step(dt, at, mp->haveOut ? mp->out.groundY : 0); };
      m.loop->onBoard = [mp]() { return mp->transit->onBoard(); };
    }
    m.loop->bumped = [mp](const geo::game::Bump& b) {
      const auto t = geo::game::bumpBanner(b, mp->rideCity.profile->words->shouts); mp->bumpSeq++; mp->bannerMs = geo::game::BANNER_MS; mp->bumpTitle = t.first; mp->bumpSub = t.second;
      if (std::getenv("GP_DEBUG")) std::fprintf(stderr, "RIDE-BUMP sim=%.1f %s side=%d | %s | %s\n", mp->loop->simT, b.what.c_str(), b.side, t.first.c_str(), t.second.c_str());
    };
    ready = true;
    emit_signal("ride_ready");
  }
  if (static const char* ma = std::getenv("GP_MEMATTR"); ma && m.simT() >= std::atof(ma)) {  // (test: memAttrib)
    m.stop = true; if (task >= 0) { WorkerThreadPool::get_singleton()->wait_for_task_completion(task); task = -1; }
    memAttrib(m);
  }
  Viewport* vp = get_viewport();
  Camera3D* cam = vp ? vp->get_camera_3d() : nullptr;

  // ---- the sim: game.ts frame order via RiderFrame::step ----
  int steps = 0; double dt = 0;
  static geo::game::RideClock clk;
  if (!paused) {
    if (fixed_dt > 0) { steps = 1; dt = fixed_dt; }
    else {
      const bool up = m.haveOut && m.transit && m.transit->aboard(), wheel = up && m.transit->transit.aboard()->kind == geo::game::TransitKind::wheel, rail = up && !wheel && m.trams;
      clk.frame(delta, rail || wheel); if (wheel) { moveRides(m, clk.dt * clk.steps); m.ridesMoved = true; } dt = clk.dt; steps = clk.steps; if (rail) { m.blobs.begin(); moveTrams(m, dt * steps); m.tramsMoved = true; }
    }
  }
  for (int s = 0; s < steps; s++) {
    // the game's frame (game/loop.hpp): the rider, the sims, the collisions — and no driver: with no destination the rider holds the course (RIDE-PORT.md)
    const double t0 = nowMs(); m.fPre = t0 - f0;
    if (m.freeRider) { barsS = barsHeld ? barsS + dt : 0; m.freeRider->steer = fastWanted || std::fabs(barsHeld) < 1 || barsS > PICK_TAP_S ? barsHeld : 0; m.freeRider->wet = lk::state().WETNESS; }   // free rider (where turns are picked, a tap picks and a held key steers)
    m.out = m.loop->step(dt);
    { static const char* wob = std::getenv("GP_WOBBLE"); static double wl = 0, ws = 0; static const bool on = wob && std::sscanf(wob, "%lf,%lf", &wl, &ws) == 2; if (on) { m.out.pose.lean = wl; m.out.pose.steer = ws; } }      // (test: "lean,steer" in radians, held)
    m.haveOut = true;
    const geo::ride::FrameOut& o = m.out; if (energy) { if (o.riding) energy->spend(0, dt); else if (m.loop->holdWhy.empty()) energy->spend(std::max(0.0, energy->allowed(power)), dt); }   // game.ts:3778
    const bool finite = std::isfinite(o.at.x) && std::isfinite(o.at.z) && std::isfinite(o.groundY) && std::isfinite(o.state.speed) && std::isfinite(o.heading)
      && std::isfinite(o.eye.x) && std::isfinite(o.eye.y) && std::isfinite(o.eye.z) && std::isfinite(o.target.x) && std::isfinite(o.target.y) && std::isfinite(o.target.z);
    if (!finite) m.nanFrames++;
    const bool held = !m.loop->holdWhy.empty();
    if (held) { m.holdTotal += dt; m.holdBy[m.loop->holdWhy] += dt; }
    if (m.loop->tumbling()) m.tumbleTotal += dt;
    else {
     if (m.startReleased) {  // pop-in watch: the tile under the rider, and the one 60 m ahead, not drawn yet
      const TKey u{(int)std::floor(o.at.x / m.TILE), (int)std::floor(o.at.z / m.TILE)};
      const TKey a{(int)std::floor((o.at.x + std::sin(o.heading) * 60) / m.TILE), (int)std::floor((o.at.z + std::cos(o.heading) * 60) / m.TILE)};
      if (m.avail.count(u) && !m.tiles.count(u)) m.unbuiltUnder += dt;
      if (m.avail.count(a) && !m.tiles.count(a)) m.unbuiltAhead += dt;
      { static const bool LOG = std::getenv("GP_TRAMLOG") != nullptr; static long n = 0; if (LOG && ++n % 300 == 0) std::fprintf(stderr, "UNBUILT under %.1f s, ahead %.1f s\n", (double)m.unbuiltUnder, (double)m.unbuiltAhead); }
     }
      m.dist += o.state.speed * dt; m.maxSpeed = std::max(m.maxSpeed, o.state.speed);
      // the test-only watchdog: a stall = under WATCHDOG_SPEED for more than WATCHDOG_STILL_S while not held (trainer-soak.ts)
      const bool carried = obsOn || o.riding || !m.startReleased || m.loop->holdWhy == "gondola" || m.loop->holdWhy == "lift";   // (the transit's holds have their own limits: transit_loop.hpp, RIDE-TRANSIT)
      if (carried) m.stillFor = 0; else if (o.state.speed < WATCHDOG_SPEED) { m.stillFor += dt; m.stillMax = std::max(m.stillMax, m.stillFor); if (m.stillFor > WATCHDOG_STILL_S && !m.stallOpen) { m.stallOpen = true; m.stalls++; } }
      else { m.stillFor = 0; m.stallOpen = false; }
    }
    const double ms = nowMs() - t0; m.fStep = ms;
    if (geo::stage::on()) { using geo::stage::add; add("STEP", ms); add("rider", m.loop->profMs[0]); add("traffic", m.loop->profMs[1]); add("folk", m.loop->profMs[2]); add("folk.new", m.crowd->profPop); add("folk.near", m.crowd->profNear); add("folk.move", m.crowd->profMove); add("rest", m.loop->profMs[3]); }
    if (geo::profOn() && ms > 12) std::fprintf(stderr, "GP_PROFILE spike sim=%.1fs step=%.1f ms: frame.step=%.1f traffic.update=%.1f crowd.update=%.1f rest=%.1f deliver=%.1f replans=%d crowdPop=%.1f near=%.1f move=%.1f fresh=%d lastReplan: nearest=%.1f plan=%.1f\n", m.loop->simT, ms, m.loop->profMs[0], m.loop->profMs[1], m.loop->profMs[2], m.loop->profMs[3], m.loop->profDeliverMs, m.frame->replans, m.crowd->profPop, m.crowd->profNear, m.crowd->profMove, m.crowd->profFresh, m.frame->profNearestMs, m.frame->profPlanMs);
    m.simMs += ms; m.maxSimMs = std::max(m.maxSimMs, ms); m.simSteps++;
  }

  if (cam && m.simRoot && (gq::cfg().steam || gq::cfg().bags)) { const Vector3 cp = cam->get_global_position(); m.air.step(m.simRoot, paused ? 0 : delta, cp.x, cp.y, -cp.z, m.trace.get(), [&m](double x, double z) { return m.rideCity.heightAt(x, z); }); }   // steam, blown bags (rideCity: m.env is the worker's)
  if (cam && lk::state().WETNESS > 0) {   // game.ts:1240 (rain.ts)
    if (!m.rain.on() && m.simRoot && !std::getenv("GP_NORAIN")) m.rain.build(m.simRoot, lk::state().POUR, gq::cfg().rain);
    const Vector3 cp = cam->get_global_position(); const Vector3 cf = -cam->get_global_transform().basis.get_column(2);
    m.rain.step(paused ? 0 : delta, cp.x, cp.y, -cp.z, cf.x, -cf.z, m.trace.get(), m.haveOut ? m.out.at.x : 0, m.haveOut ? m.out.groundY : 0, m.haveOut ? m.out.at.z : 0, m.haveOut ? m.out.pose.heading : 0, m.haveOut ? m.out.state.speed : -1);
  }
  if (cam && m.simRoot && gq::cfg().splash > 0) {   // splash_port.h
    const Vector3 cp = cam->get_global_position(); if (m.haveOut) m.splash.movers.push_back({0, 0, m.out.at.x, m.out.groundY, m.out.at.z, m.out.pose.heading, m.out.state.speed, m.fpvOn ? 4.0 : 1.7, 0.1});   // (from the rider's eyes the fan stands a little before the wheel, or the bars hide it)
    m.splash.step(m.simRoot, paused ? 0 : delta, cp.x, cp.y, -cp.z, m.trace.get(), m.rideCity, m.graph ? &*m.graph : nullptr, lk::state().WETNESS, lk::state().POUR); m.splash.tryStep(lookCam, paused);
  }
  if (cam) { const Vector3 cp = cam->get_global_position(); m.litter.step(cp.x, -cp.z); }   // game.ts updateLeafMap
  if (cam && m.simRoot) { const Vector3 cp = cam->get_global_position(); const double hd = m.haveOut ? m.out.pose.heading : 0; m.leaves.step(m.simRoot, paused ? 0 : delta, cp.x, -cp.z, m.haveOut, m.haveOut ? m.out.at.x : 0, m.haveOut ? m.out.at.z : 0, std::sin(hd), std::cos(hd), m.haveOut ? m.out.state.speed : 0, [&m](double x, double z) { return m.rideCity.heightAt(x, z); }); }   // fallen leaves (leaves_port.h)
  if (m.crowdF) {      // the order in his basket: fetched from the shop, carried to the door (GP_FOOD=pizza: that model, now)
    using geo::game::Phase; const char* f = std::getenv("GP_FOOD"); const geo::game::Delivery* d = jobs && m.ddrv ? &m.ddrv->delivery : nullptr; const bool on = d && d->job && d->job->item && (d->phase == Phase::toPickup || d->phase == Phase::toDropoff);
    m.crowdF->order(m.root, f && *f ? "=" + std::string(f) : on ? d->job->item->name : std::string(), on ? d->job->item->emoji : std::string(), (f && *f) || (on && d->phase == Phase::toDropoff)); }
  if (m.simRoot) { geo::CityData* rc = &m.rideCity; m.beacon.step(m.simRoot, jobs ? m.ddrv.get() : nullptr, [rc, w = m.freeWorld.get()](double x, double z) { const double T = rc->heightAt(x, z); if (!w) return T; const auto [i, j] = rc->tileOf(x, z); const double lv = geo::beside::at([rc](int a, int b) -> const std::vector<geo::PackedEdge>* { const auto it = rc->edgesIn.find(geo::tileKeyStr(a, b)); return it == rc->edgesIn.end() ? nullptr : &it->second; }, i, j, x, z); return w->standAt(x, z, std::isnan(lv) ? T : lv); }, paused ? 0 : delta); }   // a door on a bridge: its deck; game.ts:2183, :4062
  if (cam && m.simRoot && m.signals && m.traffic) { const Vector3 cp = cam->get_global_position(); m.lamps.step(m.simRoot, *m.signals, m.traffic->clock(), (double)Time::get_singleton()->get_ticks_usec() / 1e6, cp.x, -cp.z); }   // game.ts:1540
  bool restage = steps > 0;   // paused, with the camera taken round: everybody is put up again where they stand for the new eye (the rider whole, no longer only his arms), and once more after coming back
  if (!restage && cam && m.traffic && (freeCamera || m.fpvOn != m.fpvStaged)) { const Transform3D now = cam->get_global_transform(); restage = m.fpvOn != m.fpvStaged || now.origin.distance_to(m.stagedEye.origin) > 0.01f || now.basis.get_column(2).distance_to(m.stagedEye.basis.get_column(2)) > 0.001f; }
  if (m.traffic && restage) {
    m.fpvStaged = m.fpvOn; if (cam) m.stagedEye = cam->get_global_transform();
    if (cam) { const Vector3 cp = cam->get_global_position(); m.camX = cp.x; m.camZ = -cp.z; m.haveCam = true; const Vector3 cf = -cam->get_global_transform().basis.get_column(2); m.camY = cp.y; m.camFx = cf.x; m.camFy = cf.y; m.camFz = -cf.z; }  // (root flip: TS z = -Godot z)
    { const double d0 = nowMs(); drawSims(m, std::max(dt * steps, 1e-4)); m.fDraw = nowMs() - d0; }
  }

  // ---- streaming: wanted ring around the rider's tile, adopt finished tiles, drop far ones (city.ts:3659 / :3689) ----
  if (m.haveOut) {
    const TKey rt = geo::datafs::focusOr({(int)std::floor((obsOn ? leadX : m.out.at.x) / m.TILE), (int)std::floor((obsOn ? leadZ : m.out.at.z) / m.TILE)});  // PACK SWEEP hook (datafs.hpp focusOr; main.gd --pack-sweep): the rider's tile unless a sweep moves the focus
    if (rt != m.lastWantedAt) {
      m.lastWantedAt = rt;
      // game.ts:880 ASK FOR WHAT IS AHEAD FIRST: the ring is the rider's; its order is by distance to a point AHEAD_TILES ahead along where the rider has gone
      // since the last ask (the heading when it has not moved), so the tile they are about to ride onto is not late
      double lx = m.out.at.x, lz = m.out.at.z;
      static const double aheadT = std::getenv("GP_AHEAD") ? std::atof(std::getenv("GP_AHEAD")) : AHEAD_TILES;  // (test: 0 = the whole-city load's nearest-first order)
      bool jumped = !m.haveLastFocus;   // the start, or set down somewhere else: the streets the loading screen waits for come first
      if (m.haveLastFocus) {
        const double dx = m.out.at.x - m.lastFocusAt.x, dz = m.out.at.z - m.lastFocusAt.z, d = std::hypot(dx, dz);
        jumped = d > JUMP_TILES * m.TILE;
        if (jumped) { lx += std::sin(m.out.heading) * m.TILE * aheadT; lz += std::cos(m.out.heading) * m.TILE * aheadT; } else if (d > 1) { lx += dx / d * m.TILE * aheadT; lz += dz / d * m.TILE * aheadT; }
      } else { lx += std::sin(m.out.heading) * m.TILE * aheadT; lz += std::cos(m.out.heading) * m.TILE * aheadT; }
      m.lastFocusAt = {m.out.at.x, m.out.at.z}; m.haveLastFocus = true;
      if (rt.first != (int)std::floor(m.out.at.x / m.TILE) || rt.second != (int)std::floor(m.out.at.z / m.TILE)) { lx = (rt.first + 0.5) * m.TILE; lz = (rt.second + 0.5) * m.TILE; jumped = true; }   // looking somewhere else (flying, a viewpoint, the picture tool): nearest to there first
      std::vector<std::pair<double, TKey>> w, dw;
      for (int dz = -m.dataRing; dz <= m.dataRing; dz++) for (int dx = -m.dataRing; dx <= m.dataRing; dx++) {
        const TKey k{rt.first + dx, rt.second + dz};
        if (!m.avail.count(k)) continue;
        double o = (dx == 0 && dz == 0 && !std::getenv("GP_NOFIRST")) ? -1.0 : std::hypot((k.first + 0.5) * m.TILE - lx, (k.second + 0.5) * m.TILE - lz);  // the tile under the rider first (the start hold waits on it alone)
        if (jumped && std::max(std::abs(dx), std::abs(dz)) <= LOAD_RING && o >= 0) o = o / 1e6;
        dw.push_back({o, k});
        if (std::max(std::abs(dx), std::abs(dz)) <= view_ring) w.push_back({o, k});
      }
      std::sort(w.begin(), w.end()); std::sort(dw.begin(), dw.end());
      std::lock_guard<std::mutex> lk(m.mu);
      m.wanted.clear(); m.dataWanted.clear();
      for (auto& p : w) m.wanted.push_back(p.second);
      for (auto& p : dw) m.dataWanted.push_back(p.second);
      m.focus = rt; m.haveFocus = true;
    }
    // the ride copy's tiles in / out, spread over frames (game.ts BUDGET): RIDE_EVT_MS a frame, at least one; then the map graph's orphans go (game.ts:950 pruneMapGraph)
    {
      const double e0 = nowMs();
      bool any = false;
      for (;;) {
        Impl::RideEvt e;
        { std::lock_guard<std::mutex> lk(m.mu); if (m.rideIn.empty()) break; e = std::move(m.rideIn.front()); m.rideIn.pop_front(); }
        const double a0 = nowMs(); applyRide(m, e); any = true; geo::stage::add(e.drop ? "evt.out" : "evt.in", nowMs() - a0);
        if (nowMs() - e0 > RIDE_EVT_MS) break;
      }
      if (any) {
        const double b0 = nowMs(); std::unordered_set<geo::ride::Id> busy;
        m.traffic->edgesInUse(busy); m.crowd->edgesInUse(busy);
        geo::sim::Crowd* cr = m.crowd.get(); geo::sim::Traffic* tr = m.traffic.get();
        m.mapPruned += (long)m.filer.prune(*m.mapGraph, busy, [cr, tr](const std::unordered_set<geo::ride::Id>& ids) { cr->forgetEdges(ids); tr->forgetEdges(ids); }).size();
        const double b1 = nowMs(); m.dglue->refresh(); geo::stage::add("evt.prune", b1 - b0); geo::stage::add("evt.glue", nowMs() - b1);
        m.fEvt = nowMs() - e0; m.maxRideEvtMs = std::max(m.maxRideEvtMs, m.fEvt);
      }
    }
    auto dist = [&](const TKey& k) { return std::max(std::abs(k.first - rt.first), std::abs(k.second - rt.second)); };
    // drop (one per frame)
    for (auto it = m.tiles.begin(); it != m.tiles.end(); ++it) {
      if (dist(it->first) > view_ring + geo::memcap::keep(gq::cfg().viewKeep)) {
        m.fineDrop(it->first); it->second->queue_free(); remove_child(it->second);
        { std::lock_guard<std::mutex> lk(m.mu); m.claimed.erase(it->first); }
        if (m.cars) m.cars->unparkTile((long)it->first.first * 100003L + it->first.second);
        m.parkedTwos.erase((long)it->first.first * 100003L + it->first.second);
        if (m.boatFleet) m.boatFleet->tileOut((long)it->first.first * 100003L + it->first.second);
        if (m.skyLife) m.skyLife->tileOut((long)it->first.first * 100003L + it->first.second);
        if (m.trams) m.trams->tileOut((long)it->first.first * 100003L + it->first.second);
        if (m.castF) { m.castF->setDinerSeats((long)it->first.first * 100003L + it->first.second, {}); m.castF->setPosts((long)it->first.first * 100003L + it->first.second, {}); }   // people
        if (m.crowdF) m.crowdF->dropDinerSeats((long)it->first.first * 100003L + it->first.second);  // cafe-diners.ts dropTile
        gp::peopleDropTile(m.simRoot, (long)it->first.first * 100003L + it->first.second);
        gp::entDropTile(m.simRoot, (long)it->first.first * 100003L + it->first.second);  // street-entertainers.ts layer release
        if (m.farGround) m.farGround->tileOut(it->first.first, it->first.second);  // the far ground's cells come back where the tile's own ground went
        m.lamps.drop(it->first.first, it->first.second); m.litter.drop(it->first.first, it->first.second); m.leaves.drop(it->first.first, it->first.second); m.tiles.erase(it); m.unloaded++;
        break;
      }
    }
    // adopt, one mesh at a time (a dense tile's ground is ~100 MB of vertices: its parts go in over several frames), until the budget is spent (at least one)
    const double a0 = nowMs();
    // a frame that already built a crowd / car body (drawSims: one variant a call, 20-40 ms at the start) adopts nothing: the tile waits a frame
    for (int n = 0; n < (m.fDraw > ADOPT_SKIP_DRAW_MS && !loadingScreen ? 0 : m.startReleased ? 64 : 1024); n++) {
      if (!m.cur) {
        std::unique_ptr<TileOut> t;
        {
          std::lock_guard<std::mutex> lk(m.mu);
          if (m.pending.empty()) break;
          t = std::move(m.pending.front()); m.pending.pop_front();
        }
        const TKey k{t->tx, t->tz};
        m.takePics();
        if (dist(k) > view_ring + geo::memcap::keep(gq::cfg().viewKeep)) { std::lock_guard<std::mutex> lk(m.mu); m.claimed.erase(k); m.dropped++; continue; }
        m.leaves.put(k.first, k.second, std::move(t->veg.leaves), t->veg.fall); m.litter.put(k.first, k.second, std::move(t->veg.fall)); m.lamps.put(k.first, k.second, std::move(t->extra.heads)); m.litTiles.insert(k); for (double id : t->extra.lit) m.litIds.insert(id);  // city.lit / litTiles: published for the signals (city.ts:3893)
        m.curRoot = memnew(Node3D);
        m.curRoot->set_name(String::num_int64(k.first) + "_" + String::num_int64(k.second));
        add_child(m.curRoot);
        m.finePut(k, t->fine); m.cur = std::move(t); m.curIdx = 0;
      }
      TileOut& t = *m.cur;
      const TKey k{t.tx, t.tz};
      const size_t nb = t.meshes.size(), np = nb + t.extra.parts.size(), total = np + t.veg.groups.size();
      if (m.curIdx < nb) {
        const MeshData& md = t.meshes[m.curIdx];
        Ref<ArrayMesh> mesh = md.mesh.is_valid() ? md.mesh : toMesh(md);
        Ref<ShaderMaterial> mat = m.groundMat;
        if (!md.style.empty()) {
          mat = m.facadeMat(md.style);
        }
        mesh->surface_set_material(0, mat);
        m.trisBy[md.style.empty() ? "ground" : "buildings"] += md.tris;
        MeshInstance3D* mi = memnew(MeshInstance3D);
        if (md.level) { mi->set_custom_aabb(t.houses); if (md.level == 1) mi->set_visibility_range_end(FAR_HOUSE_M); else mi->set_visibility_range_begin(FAR_HOUSE_M); }
        mi->set_mesh(mesh); mi->set_name(md.style.empty() ? String("ground") : String(("b_" + md.style).c_str()));
        m.curRoot->add_child(mi); t.meshes[m.curIdx].mesh.unref();
      } else if (m.curIdx < np) {
        const gp::Part& pt = t.extra.parts[m.curIdx - nb];
        m.trisBy[pt.mat + (pt.tag.empty() ? "" : "/" + pt.tag)] += pt.nt * std::max<int64_t>(1, pt.ninst);
        Node* pn = gp::makeNode(pt, sp::isShadowPart(pt) ? sp::material(pt.mat) : m.gmats.get(pt), String(pt.name.c_str()));
        m.curRoot->add_child(pn);
        // debug: GP_HIDE=a,b hides every streamed ground part whose name|mat contains one of them (as city_port.cpp; a token ending in $ must end it: |road:grass$)
        if (const char* h = std::getenv("GP_HIDE")) { const std::string key2 = pt.name + "|" + pt.mat; std::string tok; for (const char* c = h;; c++) { if (*c == ',' || !*c) { if (!tok.empty() && (tok.back() == '$' ? key2.size() >= tok.size() - 1 && key2.compare(key2.size() - (tok.size() - 1), tok.size() - 1, tok, 0, tok.size() - 1) == 0 : key2.find(tok) != std::string::npos)) { if (Node3D* n3 = Object::cast_to<Node3D>(pn)) n3->hide(); } tok.clear(); if (!*c) break; } else tok += *c; } }
      } else if (m.curIdx < total) {
        vp::Group& g = t.veg.groups[m.curIdx - np];
        m.trisBy[g.kind == 1 ? "palms" : g.kind == 2 ? "plants" : g.kind == 3 ? "crowns" : "trees"] += (int64_t)g.n * g.tris;  // cumulative instance tris (not what one frame draws)
        vp::adoptGroup(m.curRoot, g);
      }
      m.curIdx++;
      if (m.curIdx >= total) {
        auto old = m.tiles.find(k);  // a rebuild (the tile's data changed after it was built): the new one replaces it in the same frame
        if (old != m.tiles.end()) { old->second->queue_free(); remove_child(old->second); }
        if (geo::profOn()) std::fprintf(stderr, "GP_TILE adopted %d,%d at %.0f sim %.1f\n", k.first, k.second, nowMs(), m.simT());
        if (m.cars) m.cars->parkTile((long)k.first * 100003L + k.second, t.stalls);
        m.parkedTwos[(long)k.first * 100003L + k.second] = std::move(t.twos);
        if (m.boatFleet) m.boatFleet->tileIn((long)k.first * 100003L + k.second, k.first, k.second, std::move(t.waters));
        if (m.skyLife) { for (const auto& b : t.extra.benches) t.sky.bench(b.model, b.x, b.z, b.heading); for (const auto& s : t.extra.seats) t.sky.low.push_back({s.x, 0, s.z, false}); }   // the pigeons' benches and cafes
        if (m.skyLife) m.skyLife->tileIn((long)k.first * 100003L + k.second, k.first, k.second, std::move(t.sky));
        if (m.trams) m.trams->tileIn((long)k.first * 100003L + k.second, t.rails, t.tramStops);
        if (m.castF) { std::vector<cityport::CastFleet::Seat> q; for (const auto& s : t.extra.seats) { cityport::CastFleet::Seat p; p.x = s.x; p.y = s.y; p.z = s.z; p.yaw = s.yaw; p.seat = (float)geo::terraces::SEAT_Y + .02f; p.front = .2f; p.back = -.178f; p.table = true; p.tx = s.tx; p.tz = s.tz; p.ty = (float)(s.ty - s.y) + .735f; q.push_back(p); } for (const auto& b : t.extra.benches) geo::cast::sitOn(b.model, b.x, b.z, b.heading, q); m.castF->setDinerSeats((long)k.first * 100003L + k.second, q); std::vector<geo::sim::StrollPost> ps; for (const auto& b : t.extra.posts) ps.push_back({b[0], b[1], b[2]}); m.castF->setPosts((long)k.first * 100003L + k.second, ps); }   // people
        if (m.crowdF) m.crowdF->setDinerSeats((long)k.first * 100003L + k.second, t.extra.seats);  // cafe-diners.ts setTile: the tile's taken chairs (an empty list clears a rebuilt tile's)
        gp::peopleSetTile(m.simRoot, (long)k.first * 100003L + k.second, t.extra.people);
        gp::entSetTile(m.simRoot, (long)k.first * 100003L + k.second, t.extra.entSpots);  // street-entertainers.ts layer build: the tile's acts
        if (m.farGround) m.farGround->tileIn(k.first, k.second);  // the tile's own ground is in: its far-ground cells go
        m.tiles[k] = m.curRoot; m.built++; m.sumTileMs += t.ms; m.maxTileMs = std::max(m.maxTileMs, t.ms);
        m.cur.reset(); m.curRoot = nullptr;
      }
      if (nowMs() - a0 > (loadingScreen ? ADOPT_SCREEN_MS : obsOn ? ADOPT_FLY_MS : m.startReleased ? ADOPT_MS : ADOPT_HOLD_MS)) break;  // (during the start hold the rider waits on this tile: a bigger budget)
    }
    // game.ts:838 the ring landmarks' own builds and drops: at least one a frame, then while the adopt budget lasts
    for (int n = 0; n < 64; n++) {
      Impl::LmEvt e;
      { std::lock_guard<std::mutex> lk(m.mu); if (m.lmIn.empty()) break; e = std::move(m.lmIn.front()); m.lmIn.pop_front(); }
      auto old = m.lmNodes.find(e.id);  // (a rebuild replaces it in the same frame)
      if (old != m.lmNodes.end()) { old->second->queue_free(); remove_child(old->second); m.lmNodes.erase(old); }
      if (!e.drop && e.g && !e.g->parts.empty()) {
        m.takePics();
        Node3D* r = memnew(Node3D); r->set_name(String(("lm_" + std::to_string(e.id)).c_str())); add_child(r);
        for (const gp::Part& pt : e.g->parts) r->add_child(gp::makeNode(pt, sp::isShadowPart(pt) ? sp::material(pt.mat) : m.gmats.get(pt), String(pt.name.c_str())));
        m.lmNodes[e.id] = r;
      }
      if (n > 0 && nowMs() - a0 > (loadingScreen ? ADOPT_SCREEN_MS : obsOn ? ADOPT_FLY_MS : m.startReleased ? ADOPT_MS : ADOPT_HOLD_MS)) break;
    }
    m.fAdopt = nowMs() - a0; m.fStream = nowMs() - f0; m.maxAdoptMs = std::max(m.maxAdoptMs, m.fAdopt);
    if (m.trace) { const double ax = lookCam.on ? lookCam.x : obsOn ? obsX : m.out.at.x, az = lookCam.on ? lookCam.z : obsOn ? obsZ : m.out.at.z; { const double q0 = nowMs(); m.trace->update(ax, az); geo::stage::add("trace", nowMs() - q0); } tgp::feed(*m.trace); { lamps::warmTown() = m.rideCity.profile->light.warmLamps; lamps::BikeLights b; b.on = m.haveOut && !m.out.riding && lamps::bikeLit(); b.x = m.out.at.x; b.y = m.out.groundY; b.z = m.out.at.z; b.heading = m.out.pose.heading; b.slope = m.freeRider ? std::tan(m.freeRider->slope) : 0; lamps::feed(ax, az, b); }   // bike lights
       nlp::sw(); tgp::look(*m.trace, m.out.at.x, m.out.at.z); }  // trace grid: ~0.4 ms at most
    if (m.farGround) { const double q0 = nowMs(); m.farGround->frame(this, m.gmats); geo::stage::add("farground", nowMs() - q0); }  // the far ground's chunks, rebuilt where tiles came or went (FAR_BUILD_MS)
  }

  // ---- the rider and the chase camera (TS frame -> Godot world: z negated) ----
  if (m.haveOut && m.rider) {
    const geo::ride::FrameOut& o = m.out;
    if (std::isfinite(o.at.x) && std::isfinite(o.groundY)) {
      // rider.ts:514 a tip-over after a collision is the cornering lean carried all the way (tumbleRoll in place of the lean)
      const std::optional<double> tumble = m.loop ? m.loop->tumbleRoll() : std::nullopt;
      Basis b = Basis(Vector3(0, 1, 0), (float)o.pose.heading) * Basis(Vector3(0, 0, 1), (float)(tumble ? *tumble : o.pose.lean)) * Basis(Vector3(1, 0, 0), (float)-o.pitch);   // free rider: the slope and the dive of braking; a rail ride's pitch is 0
      m.rider->set_visible(!o.riderHidden); if (m.crowdF) { m.crowdF->riderStanding(o.standing); m.crowdF->bikeLights(lamps::bikeLit() ? 1.f : 0.f); }
      m.rider->set_transform(Transform3D(b, Vector3((float)o.at.x, (float)(m.drawnY() + BOB_BIKE * o.bob), (float)o.at.z)));
    }
    // game.ts:4314 first person: at the rider's eyes, looking down a little so the bars are in the picture; the view turns after the bike's heading and leans with part of its lean
    constexpr double FPV_MIN_Z = 0.3, FPV_FOV = 1.4, FPV_PITCH = 0.4, FPV_ROLL = 0.6, FPV_TURN = 10, FPV_LEAN_MAX = 0.35;   // game.ts:3158 FPV
    double el[3]; const bool fpv = cam && (o.view >= 0 ? o.view == 0 : firstPerson) && !freeCamera && !lookCam.on && !o.riding && m.crowdF && m.crowdF->riderEye(o.state.crank, el);
    if (cam && fpv != m.fpvOn) {
      m.fpvOn = fpv; m.fpvAimed = false; if (fpv) { m.fpvHeading = o.pose.heading; m.chaseFov = cam->get_fov() - (float)m.feltFov; m.chaseNear = cam->get_near(); }
      cam->set_fov(fpv ? (float)(FPV_FOV * 180 / 3.14159265358979) : m.chaseFov); cam->set_near(fpv ? (float)FPV_MIN_Z : m.chaseNear);
    }
    if (cam && !fpv && !freeCamera) {   // game.ts:4304
      if (m.chaseFov <= 0) m.chaseFov = cam->get_fov(); const double t = std::max(0.0, std::min(1.0, (o.state.speed - 8) / 17)), want = o.riding ? 0 : 0.2 * t * t * (3 - 2 * t) * 180 / 3.14159265358979;
      const double was = m.feltFov; m.feltFov += (want - m.feltFov) * std::min(1.0, delta * 2); if (std::fabs(m.feltFov) > 0.01 || was > 0.01) cam->set_fov(m.chaseFov + (float)m.feltFov);
    }
    if (fpv) {
      m.fpvHeading += std::remainder(o.pose.heading - m.fpvHeading, 2 * 3.14159265358979) * std::min(1.0, delta * FPV_TURN);
      const Vector3 e = m.rider->get_transform().xform(Vector3((float)el[0], (float)el[1], (float)el[2])) + Vector3(0, (float)((1 - BOB_BIKE) * o.bob), 0);
      const double ahead = o.target.y - 1.9 + 0.4 * o.tuck, tilt = std::atan2(ahead + 1.3 - e.y, 12) - FPV_PITCH, roll = FPV_ROLL * std::clamp(o.pose.lean, -FPV_LEAN_MAX, FPV_LEAN_MAX);   // (ahead: the road's height there, out of the chase camera's aim)
      const Basis look = Basis(Vector3(0, 1, 0), (float)m.fpvHeading) * Basis(Vector3(1, 0, 0), (float)-tilt) * Basis(Vector3(0, 0, 1), (float)roll);
      for (int r = 0; r < 3; r++) for (int k = 0; k < 3; k++) m.fpvLook[r * 3 + k] = (float)look.rows[r][k]; m.fpvAimed = true;      // the arms' shoulders keep to it (cast_riders.cpp player)
      const Vector3 fwd = look.get_column(2), up = look.get_column(1), at(e.x, e.y, -e.z);
      cam->look_at_from_position(at, at + Vector3(fwd.x, fwd.y, -fwd.z), Vector3(up.x, up.y, -up.z));
    } else if (cam && !freeCamera && std::isfinite(o.eye.x) && std::isfinite(o.target.x)) {
      static const float eyeLift = std::getenv("GP_EYELIFT") ? (float)std::atof(std::getenv("GP_EYELIFT")) : 0.f;  // (test: the chase camera raised this many metres, to see the far massing from high up)
      static cityport::CamGlide glide; cityport::CamGlide::V ge{o.eye.x, o.eye.y, o.eye.z}, gt{o.target.x, o.target.y, o.target.z}; glide.frame(delta, o.riding, o.heading, ge, gt);   // (on to a tram and off: cam_glide.hpp)
      const Vector3 eye((float)ge[0], (float)ge[1] + eyeLift, -(float)ge[2]), tg((float)gt[0], (float)gt[1] + eyeLift * 0.9f, -(float)gt[2]);
      static const bool carCam = std::getenv("GP_CARCAM") != nullptr;
      static const bool tramCam = std::getenv("GP_TRAMCAM") != nullptr;  // (test: the camera beside the street car nearest the rider, to look at it)
      static const bool dogCam = std::getenv("GP_DOGCAM") != nullptr; cityport::NearDog nd;
      double cx, cy, cz, ch;
      if (tramCam && m.trams && m.trams->nearestCar(cx, cy, cz, ch)) {
        const Vector3 car((float)cx, (float)cy + 1.5f, -(float)cz), off((float)(std::cos(ch) * 11.0 + std::sin(ch) * -9.0), 3.5f, -(float)(-std::sin(ch) * 11.0 + std::cos(ch) * -9.0));
        cam->look_at_from_position(car + off, car, Vector3(0, 1, 0));
      } else if (dogCam && cityport::nearestDog(nd)) {   // (test: the camera 1.6 m off the nearest drawn dog, GP_DOGCAM=side angle in degrees from its heading)
        const double a = nd.heading + std::atof(std::getenv("GP_DOGCAM")) * 3.14159265 / 180.0, D = 1.6;
        const Vector3 dog((float)nd.x, (float)nd.y + 0.35f, -(float)nd.z), off((float)(std::sin(a) * D), 0.35f, -(float)(std::cos(a) * D));
        cam->look_at_from_position(dog + off, dog, Vector3(0, 1, 0));
      } else if (carCam && m.cars && m.cars->nearestCar(cx, cy, cz, ch)) {   // (test: the camera behind and beside the carkit car nearest the rider, lettered ones first)
        static const bool flat = *std::getenv("GP_CARCAM") == 's'; const double cb = flat ? -3.0 : -7.0, cs = flat ? 8.5 : 3.5;   // (side: square on to its flank)
        const Vector3 car((float)cx, (float)cy + 1.0f, -(float)cz), off((float)(std::sin(ch) * cb + std::cos(ch) * cs), 2.2f, -(float)(std::cos(ch) * cb - std::sin(ch) * cs));
        cam->look_at_from_position(car + off, car, Vector3(0, 1, 0));
      } else
      if (eye.distance_to(tg) > 0.01f) cam->look_at_from_position(eye, tg, Vector3(0, 1, 0));
      {  // (test aid) GP_SHOT_LOOK=x,y,z (TS frame): the chase camera turns to that point, to photograph a sight beside the route
        static const char* lk = std::getenv("GP_SHOT_LOOK"); static double lx, ly, lz; static const bool lok = lk && std::sscanf(lk, "%lf,%lf,%lf", &lx, &ly, &lz) == 3;
        static const char* sc = std::getenv("GP_SHOT_CAM"); static double cxx, cyy, czz; static const bool cok = sc && std::sscanf(sc, "%lf,%lf,%lf", &cxx, &cyy, &czz) == 3;  // (test aid, off by default) GP_SHOT_CAM=x,y,z (TS frame): the shot camera stands there instead of on the chase rig
        static const char* fv = std::getenv("GP_SHOT_FOV"); static const double fovd = fv ? std::atof(fv) : 0.0;  // (test aid, off by default) GP_SHOT_FOV=degrees (vertical): a telephoto, to read a far sign
        if (fovd > 0) cam->set_fov((float)fovd);
        const char* fc = std::getenv("GP_SHOT_FACE"); if (fc && !*fc) fc = nullptr; if (fc && m.crowd) { /* people: read each frame */   // (test aid) GP_SHOT_FACE=n: a portrait of the n-th nearest walker (GP_SHOT_KIND=chair|pram|skate: of those; GP_SHOT_UP height, GP_SHOT_TURN radians round it)
          std::vector<std::pair<double, const geo::sim::Walker*>> by; const Vector3 rp = cam->get_global_position(); static const std::string kd = std::getenv("GP_SHOT_KIND") ? std::getenv("GP_SHOT_KIND") : ""; for (auto& w : m.crowd->all()) if (kd == "chair" ? w->chair : kd == "pram" ? w->pram : kd == "skate" ? w->skate : w->kind == geo::sim::WalkerKind::Walk) by.push_back({m.haveOut ? std::hypot(w->at.x - m.out.at.x, w->at.z - m.out.at.z) : std::hypot(w->at.x - rp.x, w->at.z + rp.z), w.get()}); std::sort(by.begin(), by.end()); const size_t n = (size_t)std::atoi(fc);
          if (n < by.size()) { const geo::sim::Walker& w = *by[n].second; const double y = m.rideCity.heightAt(w.at.x, w.at.z) + (std::getenv("GP_SHOT_UP") ? std::atof(std::getenv("GP_SHOT_UP")) : 1.72), R = std::getenv("GP_SHOT_R") ? std::atof(std::getenv("GP_SHOT_R")) : 0.75, a = w.heading + (std::getenv("GP_SHOT_TURN") ? std::atof(std::getenv("GP_SHOT_TURN")) : 0.35); const Vector3 h((float)w.at.x, (float)y, (float)-w.at.z); cam->look_at_from_position(h + Vector3((float)(std::sin(a) * R), 0.05f, (float)(-std::cos(a) * R)), h, Vector3(0, 1, 0)); }
        }
        if (auto* sp = fc ? gp::shotSpots() : nullptr) {   // …GP_SHOT_KIND=beach|cable|busk|player|zoo: the n-th nearest of those to the rider (GP_SHOT_R, _UP, _TURN as above)
          static const std::string kd = std::getenv("GP_SHOT_KIND") ? std::getenv("GP_SHOT_KIND") : ""; auto num = [](const char* e, double d) { return std::getenv(e) ? std::atof(std::getenv(e)) : d; }; auto it = sp->find(kd); const size_t n = (size_t)std::max(0, std::atoi(fc));
          if (it != sp->end() && n < it->second.size()) { std::vector<gp::ShotSpot> v = it->second; const double rx = m.haveOut ? m.out.at.x : m.camX, rz = m.haveOut ? m.out.at.z : m.camZ; std::sort(v.begin(), v.end(), [&](const auto& a, const auto& b) { return std::hypot(a.x - rx, a.z - rz) < std::hypot(b.x - rx, b.z - rz); });
            const auto& w = v[n]; const double y = w.y + num("GP_SHOT_UP", 1.2), R = num("GP_SHOT_R", 3), a = w.heading + num("GP_SHOT_TURN", 0.35); const Vector3 h((float)w.x, (float)y, (float)-w.z); cam->look_at_from_position(h + Vector3((float)(std::sin(a) * R), (float)(R * 0.12), (float)(-std::cos(a) * R)), h, Vector3(0, 1, 0)); }
        }
        if (lookCam.on) {
          double turned = 0; if (lookCam.car >= 20 && lookCam.car < 24) { double qh; if (m.trams && m.trams->lookCar((int)lookCam.car, lookCam.x, lookCam.z, qh)) turned = qh; } else if (lookCam.car > 10) { double qh; if (m.castR && m.castR->nearest((int)lookCam.car, lookCam.x, lookCam.z, qh)) turned = qh; } else if (lookCam.car > 0 && m.cars) { double qx, qy, qz, qh; if (m.cars->nearestCar(qx, qy, qz, qh)) { lookCam.x = qx; lookCam.z = qz; } }   // (test: the car nearest the eye)
          const Look& L = lookCam; const double b = L.bearing * 3.14159265358979 / 180 + turned + L.turn, ex = L.x + std::sin(b) * L.dist, ez = L.z + std::cos(b) * L.dist, own = L.y, gy = std::isnan(own) ? m.rideCity.heightAt(L.x, L.z) : own, ey = std::isnan(own) ? m.rideCity.heightAt(ex, ez) : own;
          cam->set_fov((float)L.fov); cam->look_at_from_position(Vector3((float)ex, (float)(std::max(ey, L.dist > 400 ? gy : ey) + L.up), (float)-ez), Vector3((float)L.x, (float)(gy + L.aim), (float)-L.z), std::fabs(L.dist) < 0.5 ? Vector3(0, 0, -1) : Vector3(0, 1, 0));
        } else if (lok) cam->look_at_from_position(cok ? Vector3((float)cxx, (float)cyy, (float)-czz) : cam->get_global_position(), Vector3((float)lx, (float)ly, (float)-lz), Vector3(0, 1, 0));
        else if (cok) { const Vector3 at((float)cxx, (float)cyy, (float)-czz); cam->look_at_from_position(at, at + (-cam->get_global_transform().basis.get_column(2)), Vector3(0, 1, 0)); }  // CAM alone: stand there, keep the chase heading
      }
    }
  }
  if (static const bool sl = std::getenv("GP_SEATLOG") != nullptr; sl && cam && m.haveOut && m.transit) {  // (test aid: the seat and the camera every frame, one line "SL …"; build/live/notes/trams.md)
    const auto ob = m.transit->onBoard(); const auto& on = m.transit->transit.aboard(); const Vector3 c = cam->get_global_position(), f = -cam->get_global_transform().basis.get_column(2); std::string pr = m.transit->prompt(); for (char& q : pr) if (q == '|' || q == '\n') q = ' ';
    std::fprintf(stderr, "SL|%.4f|%.4f|%d|%d|%.3f|%.3f|%.3f|%.3f|%.3f|%.3f|%.3f|%.2f|%.3f|%ld|%s|%s\n", delta, dt * steps, on ? (int)on->kind : -1, on && on->dwelling ? 1 : 0, ob ? (double)ob->x : (double)m.out.at.x, ob ? (double)ob->y : (double)m.out.groundY, ob ? (double)ob->z : (double)m.out.at.z, (double)c.x, (double)c.y, (double)-c.z, std::atan2((double)f.x, (double)-f.z) * 180 / 3.14159265358979, (double)m.out.state.speed, (double)std::hypot(m.out.at.x - c.x, m.out.at.z + c.z), m.bumpSeq, m.bumpTitle.c_str(), pr.c_str());
    static double slt = 0; if ((slt += delta) > 1 && m.transit->trains && !on) { slt = 0; std::fprintf(stderr, "SLT|%s\n", m.transit->trains->callLog({m.out.at.x, m.out.at.z}).c_str()); }
  }
  eng::traceHim((float)m.out.at.x, (float)m.out.groundY + 1.2f, (float)m.out.at.z, cam && m.haveOut && !m.fpvOn && !freeCamera && !lookCam.on && (!m.out.riding || m.out.standing));   // (leaves before him: foliage_lit.h)
  if (cam && m.crowdF && m.haveOut && m.rider) {   // rider.ts applyFace: his face is there while a camera can see it
    constexpr double FACE_Y = 1.5, FACE_COS = -0.35; const Transform3D t = m.rider->get_transform(); const Vector3 c = cam->get_global_position(), h = t.xform(Vector3(0, (float)FACE_Y, 0)), d = (Vector3(c.x, c.y, -c.z) - h).normalized();
    m.crowdF->riderView(m.fpvOn, d.dot(t.basis.get_column(2)) > FACE_COS);
  }
  double fm0 = nowMs();
  if (cam) {  // facade shader: camPos / eye in the TS frame
    const Vector3 p = cam->get_global_position(), ts(p.x, p.y, -p.z);
    const double q0 = nowMs(); m.fineFrame(this, ts);
    for (auto& kv : m.mats) { kv.second->set_shader_parameter("camPos", ts); kv.second->set_shader_parameter("eye", ts); }
    const double q1 = nowMs();
    m.gmats.frame(ts, m.clockS);
    const double p0 = nowMs();
    if (geo::profOn() && p0 - q0 > 5) std::fprintf(stderr, "GP_PROFILE post mats=%.1f (%d) gmats=%.1f ms\n", q1 - q0, (int)m.mats.size(), p0 - q1);
    m.shop.frame(ts, m.mats);
    const double p1 = nowMs();
    sp::tick((double)Time::get_singleton()->get_ticks_msec() / 1000.0);
    const double p2 = nowMs();
    if (m.skyline) m.skyline->update(cam, ts.x, ts.y, ts.z);
    if (m.rideCity.profile->modules.has("eiffel-night") && m.simRoot && m.rideCity.proj) {   // game.ts:1113 (render/paris/eiffel-night.ts)
      godot::Transform3D stand; const bool far = m.skyline && m.skyline->standIn("skyline:Tour Eiffel", stand); geo::CityData* ec = &m.rideCity;
      m.eiffelNight.step(m.simRoot, cam, ts, far ? &stand : nullptr, *ec->proj, [ec](double x, double z) { return ec->heightAt(x, z); }, lk::state().NIGHT, paused ? 0 : delta);
    }
    if (geo::stage::on()) { using geo::stage::add; add("fine", q1 - q0); add("gmats", p0 - q1); add("shop", p1 - p0); add("statues", p2 - p1); add("skyline", nowMs() - p2); }
    if (geo::profOn() && nowMs() - p0 > 5) std::fprintf(stderr, "GP_PROFILE post shop=%.1f statues=%.1f skyline=%.1f ms\n", p1 - p0, p2 - p1, nowMs() - p2);
    fm0 = nowMs();
    if (m.farMass) {  // game.ts:1143 f.update(cam, city.ringAt.x, city.ringAt.z, force): AGL over the ground under the eye; the hole round the rider's streaming tile
      const bool ringOk = m.lastWantedAt.first != INT32_MIN;
      if (std::hypot(ts.x - m.lowX, ts.z - m.lowZ) > 120) { m.lowX = ts.x; m.lowZ = ts.z; std::vector<double> h; for (int k = 0; k < 24; k++) { const double a = k * 0.7853981634, d = k < 8 ? 350 : k < 16 ? 800 : 1400; h.push_back(m.rideCity.heightAt(ts.x + std::sin(a) * d, ts.z + std::cos(a) * d)); } std::nth_element(h.begin(), h.begin() + 8, h.end()); m.lowAround = h[8]; }
      m.farMass->update(cam, ts, m.rideCity.heightAt(ts.x, ts.z), ringOk ? m.lastWantedAt.first : (int)std::floor(ts.x / m.TILE), ringOk ? m.lastWantedAt.second : (int)std::floor(ts.z / m.TILE),
                        view_ring, m.farMassMode >= 2, gq::cfg().fogMul, obsOn && obsAir, m.lowAround);
    }  // the hole = the built square (ride_port streams viewRing; the kept ring only while the rider is near its border)
  }
  m.frames++;
  if (geo::profOn() && m.frames > 3 && nowMs() - f0 > 30 && cam) std::fprintf(stderr, "GP_PROFILE post farMass+rest=%.1f ms\n", nowMs() - fm0);
  if (geo::profOn() && m.frames > 3 && nowMs() - f0 > 30)   // where a long frame went: pre, sim step, sim draw, ride events, adopt, then the rest (sky life, skyline, shop list, ...)
    std::fprintf(stderr, "GP_PROFILE frame %.1f ms sim=%.1fs: pre=%.1f step=%.1f draw=%.1f evt=%.1f adopt=%.1f post=%.1f\n", nowMs() - f0, m.simT(), m.fPre, m.fStep, m.fDraw, m.fEvt, m.fAdopt, nowMs() - f0 - m.fStream);
  if (m.frames > 3) m.maxFrameMs = std::max(m.maxFrameMs, nowMs() - f0);
  if (nowMs() - f0 > 30 && std::getenv("GP_FRAMEDBG")) std::fprintf(stderr, "FRAMEDBG frame=%ld ms=%.1f pre=%.1f step=%.1f evt=%.1f adopt=%.1f draw=%.1f to_adopt_end=%.1f trim_overlap=%d\n", (long)m.frames, nowMs() - f0, m.fPre, m.fStep, m.fEvt, m.fAdopt, m.fDraw, m.fStream,
    (int)(m.trimT1.load() >= f0 && m.trimT0.load() <= nowMs()));
  times = {m.fStep, m.fDraw, m.fEvt, m.fAdopt};
  if (geo::stage::on()) { using geo::stage::add; add("DRAWSIMS", m.fDraw); add("PRE", m.fPre); add("EVT", m.fEvt); add("ADOPT", m.fAdopt); add("POST", nowMs() - f0 - m.fStream); add("RIDEPORT", nowMs() - f0);
    char b[160]; std::snprintf(b, sizeof b, "walkers %d cars %d at %.0f,%.0f sim %.0f", (int)(m.crowd ? m.crowd->all().size() : 0), (int)(m.traffic ? m.traffic->all().size() : 0), m.haveOut ? m.out.at.x : 0, m.haveOut ? m.out.at.z : 0, m.simT()); geo::stage::frame(b); }
  m.fStep = m.fEvt = m.fAdopt = m.fDraw = 0;
}

// ---- the player's hand and the development tools (ride_port.h) ----
RidePort::Place RidePort::place() const {
  Place p; if (!I || !ready || !I->haveOut) return p; const geo::ride::FrameOut& o = I->out; p.ok = true; p.x = o.at.x; p.y = o.groundY; p.z = o.at.z; p.heading = o.heading;
  to_ll(p.x, p.z, p.lat, p.lon); p.street = I->nav->edge().name; return p;
}
bool RidePort::to_xz(double lat, double lon, double& x, double& z) const { if (!I || !ready || !I->rideCity.proj) return false; const geo::Point p = I->rideCity.proj->toLocal({lat, lon}); x = p.x; z = p.z; return true; }
bool RidePort::to_ll(double x, double z, double& lat, double& lon) const { if (!I || !ready || !I->rideCity.proj) return false; const geo::LatLon l = I->rideCity.proj->toLatLon({x, z}); lat = l.lat; lon = l.lon; return true; }
bool RidePort::go_to_xz(double x, double z, double face) {
  if (!I || !ready || !I->loop) return false; Impl& m = *I; const auto on = geo::ride::landOn(*m.graph, {x, z}); if (!on || !m.graph->findEdge(on->edgeId)) return false;   // (a street, not a way through a tunnel or a flight of steps)
  { const geo::Point at = geo::ride::pointAlong(m.graph->edge(on->edgeId).points, on->s); constexpr double GO_MAX = 1500; if (std::hypot(at.x - x, at.z - z) > GO_MAX) return false; }   // outside the baked city
  if (m.transit) m.transit->jumped(); observe(false);
  if (m.ddrv) m.ddrv->onDelivery(m.ddrv->delivery.forfeit());
  if (const char* fe = std::getenv("GP_FACE"); fe && *fe && !std::isfinite(face)) face = std::atof(fe);   // (development: a pasted ride starts this way; 0 north, 3.14 south)
  m.nav->placeAt({on->edgeId, on->s, false}); if (std::isfinite(face) && std::cos(m.nav->heading() - face) < 0) m.nav->turnAround(); m.frame->clearRoute(); m.frame->ownChoiceAt.reset();
  m.startReleased = false; m.holdFrom = m.loop->simT; m.stillFor = 0;   // held until the tile there is drawn, as at the start
  return true;
}
double RidePort::loading() const {
  static double t0 = nowMs(); if (!ready || !I || !I->loop) return LOAD_MADE * (1 - std::exp(-(nowMs() - t0) / 1000 / LOAD_MADE_S)); const Impl& m = *I; const geo::Point at = m.nav->at(); int want = 0, have = 0;
  const double hd = m.nav->heading(); auto near = [&](const TKey& k) { for (int i = 0; i < 2; i++) { const double x = at.x + i * LOAD_AHEAD_M * std::cos(hd), z = at.z + i * LOAD_AHEAD_M * std::sin(hd); if (std::hypot(x - std::clamp(x, k.first * m.TILE, (k.first + 1) * m.TILE), z - std::clamp(z, k.second * m.TILE, (k.second + 1) * m.TILE)) <= LOAD_NEAR_M) return true; } return false; };
  const int tx = (int)std::floor(at.x / m.TILE), tz = (int)std::floor(at.z / m.TILE); for (int dz = -LOAD_RING; dz <= LOAD_RING; dz++) for (int dx = -LOAD_RING; dx <= LOAD_RING; dx++) { const TKey k{tx + dx, tz + dz}; if (!near(k)) continue; if (m.avail.count(k)) { want++; have += (int)m.tiles.count(k); } }
  return want == have ? 1 : LOAD_MADE + (1 - LOAD_MADE) * have / want;
}
void RidePort::set_play(const std::string& mode, bool deliveries) { play = mode; jobs = deliveries; }
std::string RidePort::dataRoot() const { return I ? I->root : std::string(); }
std::vector<RidePort::Sight> RidePort::landmarkPlaces() const { std::vector<Sight> o; if (!I) return o; std::lock_guard<std::mutex> lk(I->ground.placesMu); for (const auto& p : I->ground.lmPlaces) o.push_back({p.name, p.x, p.z}); return o; }
double RidePort::speedup() const { return play == "couch" ? 2 : play == "trainer" ? 1.25 : 1; }
void RidePort::set_units(int asked) { unitsAsked = asked; if (I && I->crowdF) I->crowdF->units(asked); }
void RidePort::set_steering(int how) { steering = how; set_mode(play); }
void RidePort::set_mode(const std::string& mode) {
  play = mode; if (!I || !ready || !I->ddrv) return; Impl& m = *I; hold(0); m.lastAxis = 0; m.ddrv->delivery.cfg.autoAccept = std::optional<double>(12.0)   /* couch too: nobody has a hand free (the owner) */; m.frame->ride.speedup = speedup(); fastFrom(); m.nav->fast = fastWanted && !m.freeRider;
}
void RidePort::set_energy(bool on) { if (!on) energy.reset(); else if (!energy) energy = std::make_shared<geo::sim::Energy>(); }
void RidePort::refill() { if (energy) { energy->level = 1; energy->bonked = false; } }
void RidePort::set_delivered(int n) { delivered0 = n; if (I && I->ddrv) { I->ddrv->delivered = n; I->ddrv->delivery.level = geo::game::DeliveryDriver::levelFor(n); } }
void RidePort::take_exit(double edge) {
  if (!I || !ready || !I->nav || (I->transit && I->transit->aboard())) return; const auto j = I->nav->next(); for (const auto& x : j.exits) if ((double)x.edgeId == edge) { if (!I->nav->isCommitted()) I->nav->request(x.turn); I->nav->requestEdge(x.edgeId); I->frame->ownChoiceAt = j.nodeId; }
}
std::string RidePort::sound_city() const { return I ? I->rideCity.profile->sound.bank : geo::profile::Sound().bank; }
bool RidePort::sound_world(snd::World& w, bool full) {
  if (!I || !ready || !I->haveOut || !I->loop || paused) return false; Impl& m = *I; const auto& o = m.out; w.t = m.simT(); w.x = o.at.x; w.z = o.at.z; w.y = o.groundY; w.heading = o.heading; w.speed = o.state.speed;
  if (m.haveCam && std::hypot(m.camFx, m.camFz) > .2) w.heading = std::atan2(m.camFx, m.camFz);   // the ears look where the picture looks
  if (!full) return true;
  w.city = sound_city(); w.water = profile().sound.water; if (const auto& sea = profile().sound.ocean; sea.south < sea.north && m.rideCity.proj) { const auto a = m.rideCity.proj->toLocal({sea.south, sea.coast}), b = m.rideCity.proj->toLocal({sea.north, sea.coast}); w.ocean = {a.x, std::min(a.z, b.z), std::max(a.z, b.z)}; } w.coasting = o.state.coasting; w.working = o.state.working; w.braking = o.state.braking; w.aboard = m.transit && m.transit->aboard();
  if (const geo::ride::RideEdge* e = m.nav ? m.graph->findEdge(m.nav->mapEdgeId()) : nullptr) { w.surface = e->surface.str(); w.streetKind = e->kind.str(); w.width = std::isnan(e->width) ? 6 : e->width; w.tunnel = e->tunnel; }
  if (!w.xz) { double a0 = 0, o0 = 0, a1 = 0, o1 = 0; if (to_ll(0, 0, a0, o0) && to_ll(1000, 1000, a1, o1)) w.xz = [=](double la, double lo) { return std::pair<double, double>{(lo - o0) / (o1 - o0) * 1000, (la - a0) / (a1 - a0) * 1000}; }; }
  w.places.clear(); const double T = m.buildCity.TILE; for (auto& p : m.soundPlaces) { int a = 0, b = 0; if (std::sscanf(p.first.c_str(), "%d,%d", &a, &b) == 2 && std::abs(a - (int)std::floor(w.x / T)) <= 1 && std::abs(b - (int)std::floor(w.z / T)) <= 1) w.places.push_back(&p.second); }
  w.cars.clear(); w.dogs.clear(); w.trains.clear(); w.busks.clear(); w.birds.clear(); auto near = [&](double x, double z, double r) { return std::fabs(x - w.x) < r && std::fabs(z - w.z) < r; };
  if (m.traffic) for (const auto& v : m.traffic->all()) if (v->id >= 0 && v->ride != geo::sim::TwoWheel::Kick && near(v->at.x, v->at.z, 130)) w.cars.push_back({v->uid, v->at.x, v->y ? *v->y : w.y, v->at.z, v->heading, v->speed, v->ride != geo::sim::TwoWheel::None ? 2 : v->kind == geo::sim::VehicleKind::Bus ? 1 : 0, v->speed < .6});
  if (m.crowd) for (const auto& p : m.crowd->all()) if (p->dog && near(p->dogAt.x, p->dogAt.z, 12)) w.dogs.push_back({(uint64_t)p->id, p->dogAt.x, p->y ? *p->y : w.y, p->dogAt.z, 0, 0, p->dog->seed > .6 ? 1 : 0, false});
  if (m.trams) for (const auto& t : m.trams->sim().trainInfo()) if (near(t.x, t.z, 120)) w.trains.push_back({(uint64_t)t.id, t.x, t.y, t.z, t.heading, std::fabs(t.v), t.kind == 3 ? 1 : t.kind <= 1 ? 2 : 0, false});
  gp::busksNear(m.simRoot, w.x, w.z, 70, w.busks); if (m.skyLife) m.skyLife->soundBirds(w.x, w.z, 40, w.birds); return true;
}
RidePort::Hud RidePort::hud() const {
  Hud h; if (!I || !ready || !I->haveOut || !I->loop) return h; Impl& m = *I; h.ok = true; h.speed = paused ? 0 : m.out.state.speed; h.dist = m.dist; h.sim = m.simT(); h.held = !m.loop->holdWhy.empty(); h.region = m.region; h.x = m.out.at.x; h.z = m.out.at.z; h.heading = m.out.heading;
  h.aboard = m.transit && m.transit->aboard(); h.bumpSeq = (double)m.bumpSeq; h.bumpMs = m.bannerMs; h.bumpTitle = m.bumpTitle; h.bumpSub = m.bumpSub; if (energy) { h.energyOn = true; h.energy = energy->level; h.bonked = energy->bonked; }
  h.picking = !fastWanted && !h.aboard;
  if (h.picking) {
    const auto j = m.nav->next(); using geo::ride::Turn; h.deadEnd = j.deadEnd; h.junction = !j.passThrough; h.ahead = j.ahead; h.committed = m.nav->isCommitted(); const Turn t = m.nav->requested(); h.want = t == Turn::Left ? -1 : t == Turn::Right ? 1 : 0;
    if (h.junction) { for (const auto& x : j.exits) h.offered |= x.turn == Turn::Left ? 1 : x.turn == Turn::Straight ? 2 : 4; const auto* w = geo::ride::resolve(j.exits, t); h.picked = m.nav->requestedEdge() ? (double)*m.nav->requestedEdge() : w ? (double)w->edgeId : 0;
      for (const auto& x : j.exits) { const geo::ride::RideEdge* e = m.graph->findEdge(x.edgeId); h.exits.push_back({(double)x.edgeId, x.angle, e ? e->name : std::string()}); } }
  }
  if (jobs && m.ddrv) {
    const geo::game::Delivery& d = m.ddrv->delivery; h.phase = (int)d.phase; h.level = d.level;
    if (d.job) {
      const geo::game::Job& j = *d.job; h.from = j.pickup.label; h.to = j.dropoff.label; h.metres = j.metres; if (j.item) { h.hasItem = true; h.item = j.item->name; h.emoji = j.item->emoji; h.blurb = j.item->blurb; h.fragile = j.item->fragile; } if (j.source) { h.hasSource = true; h.fromBlurb = j.source->blurb; }
      const bool offer = d.phase == geo::game::Phase::offered; h.jobS = d.t - (offer ? d.offeredAt : d.startedAt); h.autoTake = d.cfg.autoAccept.has_value(); h.offerLasts = h.autoTake ? *d.cfg.autoAccept : d.cfg.offerLasts;
      if (m.frame->destination && !offer) { h.hasTarget = true; h.targetX = m.frame->destination->x; h.targetZ = m.frame->destination->z; }
      h.late = d.phase == geo::game::Phase::toDropoff && h.jobS > geo::game::expectedSeconds(j.metres, geo::game::STEADY_PACE * speedup(), m.rideCity.profile->traffic.deliveryTime) * 1.7;   // game.ts:4043
    }
  }
  return h;
}
RidePort::HudTurn RidePort::next_turn(double within) const {
  HudTurn t; if (!I || !ready || !I->haveOut || !I->nav || !I->graph || (I->transit && I->transit->aboard())) return t;
  const auto& route = I->frame->route; if (route && route->turnRound) { t.ok = t.round = true; return t; }
  const auto n = geo::ride::nextTurn(*I->nav, *I->graph, within, route ? std::optional<geo::ride::Id>(route->target.edgeId) : std::nullopt);
  t.ok = n.ok; t.round = n.round; t.ahead = n.ahead; t.angle = n.angle; t.node = (double)n.node; t.street = n.street; return t;
}
void RidePort::set_deliveries(bool on) { if (jobs && !on && I && I->ddrv) I->ddrv->onDelivery(I->ddrv->delivery.phase == geo::game::Phase::offered ? I->ddrv->delivery.decline() : I->ddrv->delivery.forfeit()); jobs = on; }
bool RidePort::accept() { if (!I || !I->ddrv) return false; const auto e = I->ddrv->delivery.accept(); I->ddrv->onDelivery(e); return !e.empty(); }
bool RidePort::decline() { if (!I || !I->ddrv) return false; auto& d = I->ddrv->delivery; const auto e = d.phase == geo::game::Phase::offered ? d.decline() : d.forfeit(); I->ddrv->onDelivery(e); return !e.empty(); }
bool RidePort::eat() { if (!I || !I->ddrv) return false; const auto e = I->ddrv->delivery.eat(); I->ddrv->onDelivery(e); return !e.empty(); }
// free rider ----
void RidePort::set_free(bool on) {
  freeOn = on; if (!I || !I->loop) return; Impl& m = *I; if (!m.freeWorld) on = false;
  if (on && !m.freeRider) { m.freeRider.reset(new geo::ride::FreeRider(*m.nav, *m.graph, *m.frame, *m.freeWorld)); geo::game::attachFree(*m.loop, *m.freeRider); geo::game::attachWander(*m.freeRider, m.rideCity); m.nav->hold(0); m.lastAxis = 0; }
  if (!on && m.freeRider) { m.loop->freeStep = nullptr; m.freeWorld->open = nullptr; m.freeWorld->level = nullptr; m.freeRider.reset(); m.frame->ride.set(std::max(0.0, m.out.state.speed)); }
  m.nav->fast = fastWanted && !m.freeRider; set_view(viewWanted);
}
void RidePort::set_view(int v) { viewWanted = std::clamp(v, 0, 2); firstPerson = viewWanted == 0; if (I && I->freeRider) I->freeRider->cam.chosen = viewWanted; }
void RidePort::bars(double x) { if (!I || !I->freeRider) return; barsHeld = I->transit && I->transit->aboard() ? 0 : std::clamp(x, -1.0, 1.0); }
void RidePort::brake(double x) { if (I && I->freeRider) I->freeRider->brake = std::clamp(x, 0.0, 1.0); }
void RidePort::back(bool down) { if (I && I->freeRider) I->freeRider->back = down && !(I->transit && I->transit->aboard()); }
bool RidePort::standing() const { return I && I->freeRider && std::fabs(I->freeRider->v) < geo::ride::BACK_FROM; }
void RidePort::hop(bool down) { if (I && I->freeRider) I->freeRider->hop = down; }
// aboard a tram or cable car: its speed, the wait at its stop, and how often the lights ahead were turned for it (scripted checks)
static std::string tramState(const RidePort::Impl& m) {
  if (!m.trams || !m.transit) return ""; const auto& on = m.transit->transit.aboard(); if (!on || (on->kind != geo::game::TransitKind::streetcar && on->kind != geo::game::TransitKind::cable)) return "";
  const size_t i = (size_t)std::atoi(on->id.c_str()); const auto& T = m.trams->sim(); if (i >= T.trains.size()) return ""; char b[80]; std::snprintf(b, sizeof b, " tram_v=%.1f tram_wait=%.0f green=%ld", T.trains[i].v, T.trains[i].wait, m.transitLights.favoured); return b;
}
std::string RidePort::freeState() const { if (!I || !I->freeRider) return " ride=rails" + (I ? tramState(*I) : std::string()); const auto& f = *I->freeRider; char b[200]; std::snprintf(b, sizeof b, " ride=free view=%d/%d hand=%d person_s=%.1f steer=%.2f brake=%.2f v=%.1f air=%d y=%.1f lean=%.2f falls=%ld", f.cam.seen(), viewWanted, (int)f.person(), f.stats.personS, f.steer, f.brake, f.v, (int)f.air, f.y, f.lean, f.stats.falls); return b + tramState(*I); }
bool RidePort::picking() const { return !fastWanted; }
void RidePort::hold(int dir) {
  if (I && ready && I->freeRider) { bars(dir); return; }   // free rider
  if (!I || !ready || !I->nav || !I->nav->fast) return; Impl& m = *I; if (dir && dir != m.lastAxis) m.nav->tap(dir); m.nav->hold(dir); m.lastAxis = dir; if (dir) m.frame->ownChoiceAt = m.nav->next().nodeId;
}
std::vector<RidePort::PathLine> RidePort::turn_lines(double within, double length, std::string& key) const {
  std::vector<PathLine> v; key.clear(); if (!I || !ready || !I->haveOut) return v; Impl& m = *I; const auto j = m.nav->next(); if (j.passThrough || j.deadEnd || j.ahead > within || j.exits.size() < 2) return v;
  const auto* want = geo::ride::resolve(j.exits, m.nav->requested()); geo::ride::Id picked = want ? want->edgeId : 0; if (const auto e = m.nav->requestedEdge()) picked = *e; key = std::to_string((long long)j.nodeId) + "|" + std::to_string((long long)picked);
  constexpr double STEP = 2;
  for (const auto& x : j.exits) {
    const geo::ride::RideEdge* e = m.graph->findEdge(x.edgeId); if (!e || e->points.empty()) continue; PathLine l; l.turn = x.turn == geo::ride::Turn::Left ? -1 : x.turn == geo::ride::Turn::Right ? 1 : 0; l.chosen = x.edgeId == picked;
    std::vector<geo::ProfPt> pts; for (const geo::Point& p : e->points) pts.push_back({p.x, p.z}); const double len = std::min(length, e->length); const int n = std::max(1, (int)std::ceil(len / STEP));
    for (int i = 0; i <= n; i++) { const double s = len * i / n, at = e->a == j.nodeId ? s : e->length - s; const geo::Point p = geo::ride::pointAlong(e->points, at); double y = e->hasHeights ? geo::profileAt(pts, &e->heights, at).y : m.rideCity.heightAt(p.x, p.z); if (!std::isfinite(y)) y = m.out.groundY; l.at.push_back(Vector3((float)p.x, (float)y, (float)p.z)); }
    v.push_back(std::move(l));
  }
  return v;
}
geo::game::TransitLoop* RidePort::transit() const { return I && ready ? I->transit.get() : nullptr; }
void RidePort::observe(bool on, double x, double z, bool air) {
  if (!I || !ready || !I->loop) return; if (obsOn && !on) { I->startReleased = false; I->holdFrom = I->loop->simT; I->stillFor = 0; }   // back to the rider: held until their own tile is in, when the look had left it
  obsOn = on; obsX = leadX = x; obsZ = leadZ = z; obsAir = air;
}
void RidePort::banner(const std::string& title, const std::string& sub, double ms) { if (!I) return; I->bumpSeq++; I->bumpTitle = title; I->bumpSub = sub; I->bannerMs = ms > 0 ? ms : geo::game::BANNER_MS; if (std::getenv("GP_DEBUG")) std::fprintf(stderr, "RIDE-BANNER sim=%.1f %s | %s\n", I->simT(), title.c_str(), sub.c_str()); }
double RidePort::ground(double x, double z) const { return I && ready ? I->rideCity.heightAt(x, z) : 0; }
std::string RidePort::region() const { return I ? I->region : ""; }
const geo::Profile& RidePort::profile() const { return I && I->rideCity.profile ? *I->rideCity.profile : *geo::profile::none(); }
void RidePort::steer(int dir) {
  if (I && ready && I->transit && I->transit->aboard()) return;   // (nobody steers a tram)
  if (!I || !ready || !I->nav) return; Impl& m = *I; geo::ride::Navigator& n = *m.nav; using geo::ride::Turn; constexpr double TURN_SOON_S = 6;
  if (dir == 2) { n.turnAround(); return; } if (m.freeRider && fastWanted) return; if (n.fast) { if (dir == 0) n.nudge(0); return; }
  const auto j = n.next(); const bool far = j.passThrough || j.ahead / std::max(2.0, m.out.state.speed) > TURN_SOON_S;
  if (dir == 0 && !n.isCommitted() && n.requested() != Turn::Straight) { n.request(Turn::Straight); m.frame->ownChoiceAt = j.nodeId; return; }
  if (far) n.nudge(dir); else { n.request(dir < 0 ? Turn::Left : dir > 0 ? Turn::Right : Turn::Straight); m.frame->ownChoiceAt = j.nodeId; }
}
std::vector<std::pair<double, double>> RidePort::route_line() const { std::vector<std::pair<double, double>> v; if (I && ready && I->frame && I->frame->route) for (const geo::Point& p : I->frame->route->line) v.push_back({p.x, p.z}); return v; }
void RidePort::clear_route() { if (I && ready && I->frame) { I->frame->deliveryRouted = false; I->frame->clearRoute(); } }
bool RidePort::ride_to_xz(double x, double z) { if (!I || !ready || !I->frame) return false; auto& f = *I->frame; f.tourMode = f.guided = f.deliveryRouted = false; f.destination = geo::Point{x, z}; f.tour.reset(); f.replan(); if (f.route) return true; f.clearRoute(); return false; }
void RidePort::tour_route(bool on, double x, double z) { if (!I || !ready || !I->frame) return; auto& f = *I->frame; f.tourMode = f.guided = on; f.deliveryRouted = false; if (!on) { f.clearRoute(); return; } f.destination = geo::Point{x, z}; f.tour.reset(); f.replan(); }
double RidePort::route_left() const { return I && ready && I->frame && I->frame->route ? I->frame->route->length : -1; }
bool RidePort::route_end(double& x, double& z) const { if (!I || !ready || !I->frame || !I->frame->route) return false; const auto& p = I->frame->route->target.at; x = p.x; z = p.z; return true; }
bool RidePort::destination(double& x, double& z) const { if (!I || !ready || !I->frame || !I->frame->destination) return false; x = I->frame->destination->x; z = I->frame->destination->z; return true; }
std::vector<RidePort::PathLine> RidePort::path_lines(double radius) const {
  std::vector<PathLine> v; if (!I || !ready || !I->haveOut) return v; Impl& m = *I; const geo::Point c = m.out.at; std::set<geo::ride::Id> on; if (m.frame->route) for (auto& kv : m.frame->route->leave) on.insert(kv.second);
  constexpr double STEP = 6;   // metres between the points of a line, so it follows the ground
  for (const geo::ride::RideEdge& e : m.graph->edgeList) {
    if (e.points.empty()) continue; bool near = false; for (const geo::Point& p : e.points) near |= std::hypot(p.x - c.x, p.z - c.z) < radius; if (!near) continue;
    PathLine l; l.foot = e.foot; l.noBike = e.noBike; l.route = on.count(e.id) > 0; std::vector<geo::ProfPt> pts; for (const geo::Point& p : e.points) pts.push_back({p.x, p.z});
    const int n = std::max(1, (int)std::ceil(e.length / STEP)); for (int i = 0; i <= n; i++) { const double s = e.length * i / n; const geo::Point p = geo::ride::pointAlong(e.points, s); double y = e.hasHeights ? geo::profileAt(pts, &e.heights, s).y : m.rideCity.heightAt(p.x, p.z); if (!std::isfinite(y)) y = m.out.groundY; l.at.push_back(Vector3((float)p.x, (float)y, (float)p.z)); }
    v.push_back(std::move(l));
  }
  return v;
}

}  // namespace godot
