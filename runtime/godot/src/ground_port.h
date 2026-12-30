// ground_port.h — the ground sections of City.buildSteps (runtime/geo/city_roads.hpp buildTile: areas, water, roads, markings, walks) plus the ported landmarks,
// shared by CityPort and RidePort. Header-only (inline), so each .cpp is self-contained.
//   worker thread:  GroundBuilder::init(cityData)  once, then tile(key, out)  per tile -> TileGround (packed arrays, one merged mesh per material)
//   main thread:    GroundMats::addImages(out.images); GroundMats::get(part) -> ShaderMaterial; GroundMats::frame(camera in the TS frame)
// Frame: meshes stay in the TS frame, the owning node carries F = diag(1,1,-1) (runtime/shaders/README.md).
// Emulating Babylon's rendering groups (depth cleared between groups, painted layers do not write depth): every painted layer is lifted a few cm
// (LIFT_*), drawn with depth_draw_never and a render_priority in ground order; the base ground and the pavements write depth. The depth-only
// "occluder" copies exist only to undo that clear, so they are dropped here.
// The base grass ground is road-material.ts GRASS_GROUND, the areas' lawns facade-material.ts GRASS_AREAS, at gq::cfg().grass (grass-glsl.ts GRASS_DETAIL). TODO(city.ts): litter off (tier).
#pragma once
#include "places/square_benches.hpp"
#include "../../geo/lm_level.hpp"
#include "water_kind.h"
#include "tune.hpp"
#include "placed_models.h"
#include "look_port.h"
#include "litter_port.h"
#include "../../geo/boulders.hpp"
#include "../../geo/dry_ground.hpp"
#include "quality.h"  // gq::cfg().grass (grass-glsl.ts GRASS_DETAIL)
#include "../../geo/prepare.hpp"  // lm::packedIds
#include "../../geo/clocks.hpp"  // clocks.ts: the street clocks' hands
#include "tex_compress.h"
#include <algorithm>
#include <cstring>
#include <atomic>
#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/importer_mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "city_data.hpp"
#include "covers.hpp"
#include "tile_full.hpp"
#include "ground_conform.hpp"
#include "green_feet.hpp"
#include "square_benches.hpp"
#include "cafe_guests.hpp"
#include "walk_posts.hpp"
#include "landmarks_port.h"
#include "layers_port.h"
#include "extras_port.h"
#include "arcades_port.h"
#include "../../geo/landmarks/paris_gallery_rows.hpp"
#include "letters_port.h"
#include "goods_port.h"
#include "houses_port.h"
#include "flags_port.h"
#include "mosaics_port.h"
#include "par.h"
#include "affiches_port.h"
#include "statues_port.h"
#include "boats_port.h"
#include "road_signs_port.h"
#include "terraces_port.h"
#include "../../geo/map_board.hpp"
#include "../../geo/kerb_life.hpp"
#include "furniture_port.h"
#include "furniture_clear.hpp"
#include "entertainers_port.h"
#include "people_port.h"
#include "cemeteries_port.h"
#include "signs_port.h"
#include "quickmarks_port.h"
#include "lamp_port.h"
#include "ground_distant.h"
#include "underpass.hpp"
#include "lm_shadows.hpp"
#include "quality.h"
#include "rotors_port.h"

namespace gp {
using namespace godot;

// tunables (metres): the painted layers' lift over the base ground, standing in for Babylon's per-group depth clear
TUNE(double, LIFT_BEACH, 0.25);  // (tunable: the sand layer on a sloped shore: 2 cm hid it under the ground's own chords)
TUNE(double, LIFT_AREAS, 0.02); TUNE(double, LIFT_ROAD, 0.04); TUNE(double, LIFT_MARKINGS, 0.10);
TUNE(int, PRI_SHADOW_LM, -4); TUNE(int, PRI_SHADOW_SOFT_LM, -3);  // = shadows_port.h PRI_SHADOW / PRI_SHADOW_SOFT
// Port-only LAYER_PULL (road-material / facade-material vertexPost, runtime/shaders/tools/config.mjs): Babylon clears depth before the areas, road and walk
// groups (city.ts:1206 setupGroundLayers), so a painted layer always covers the base ground; here the layers are depth-tested against the base ground,
// whose coarse triangles stand over the layers' draped ones in places by more than LIFT_AREAS (Republique's square and a pedestrian street showed
// lawn through the paving, 2026-12-19). A painted layer (depth_draw_never: it hides nothing itself) is drawn nearer along its own eye ray by
// LAYER_PULL_K x its depth + LAYER_PULL_C m: the same pixels, so it beats the base ground under it but not a hill or a building in front. The water
// is left out (a bank over the river stays a bank). Tunable: GP_LAYER_PULL=k,c (0,0 off).
TUNE(double, LAYER_PULL_K, 0.04); TUNE(double, LAYER_PULL_C, 0.6);   // (.02 and .2 till 24 Dec: 6 cm of height for a rider 12 m away, now 15)
inline std::string layerPullDefs() {
  double k = LAYER_PULL_K, c = LAYER_PULL_C;
  if (const char* e = std::getenv("GP_LAYER_PULL"); e && *e) { k = std::atof(e); if (const char* q = std::strchr(e, ',')) c = std::atof(q + 1); }
  if (k <= 0 && c <= 0) return "";
  char b[160]; std::snprintf(b, sizeof b, "#define LAYER_PULL 1\n#define LAYER_PULL_K %.4f\n#define LAYER_PULL_C %.4f\n", k, c);
  return b;
}
inline bool sp_lm_enabled() { const char* e = std::getenv("GP_NOBAKEDSHADOWS"); return !(e && *e && std::string(e) != "0"); }
TUNE(int, PRI_BASE, -15); TUNE(int, PRI_AREAS, -14); TUNE(int, PRI_ROAD, -8); TUNE(int, PRI_MARK, -7); TUNE(int, PRI_WALK, -6); TUNE(int, PRI_WATER, -5);
// the areas group in the TS draw order (city.ts:1955 rank: 'areas:' then 'corridor:' then the rest, ties in creation order: the plain areas,
// then the sand, then the paged squares, city.ts:4684/4711/4725): Godot sorts one priority's opaque draws by shader and depth, not by node
// order, so each gets its own (one priority for all let the lawn of the areas mesh paint over Ocean Beach's sand, 2026-12-18)
TUNE(int, PRI_AREAS_SAND, -13); TUNE(int, PRI_AREAS_PAGED, -12); TUNE(int, PRI_CORRIDOR, -11); TUNE(int, PRI_TRAIL, -10);
// a painted layer's priority by its material (`road:<surface>:layer:<kind>`)
inline int areaLayerPri(const std::string& mat) {
  if (mat.find(":layer:beach") != std::string::npos) return PRI_AREAS_SAND;
  if (mat.find(":layer:square-") != std::string::npos) return PRI_AREAS_PAGED;
  if (mat.find(":layer:corridor") != std::string::npos) return PRI_CORRIDOR;
  if (mat.find(":layer:trail") != std::string::npos) return PRI_TRAIL;
  return PRI_AREAS;
}

struct PackedMesh {
  PackedVector3Array P, N; PackedVector2Array U, U2; PackedFloat32Array C; PackedColorArray Col; PackedInt32Array I;
  bool hasU2 = false, hasCol = false;
};
// `withColor`: also the plain COLOR channel (cartoon shaders read COLOR; facade/road read CUSTOM0 = float RGBA)
inline PackedMesh pack(const geo::MeshBuilder& m, bool withColor) {
  PackedMesh d;
  const int64_t n = (int64_t)m.vertexCount();
  d.P.resize(n); d.N.resize(n); d.U.resize(n); d.C.resize(n * 4); d.I.resize((int64_t)m.indices.size());
  d.hasU2 = m.uvs2.size() == (size_t)n * 2; d.hasCol = withColor;
  if (d.hasU2) d.U2.resize(n);
  if (withColor) d.Col.resize(n);
  Vector3* p = d.P.ptrw(); Vector3* nn = d.N.ptrw(); Vector2* u = d.U.ptrw(); float* c = d.C.ptrw();
  for (int64_t i = 0; i < n; i++) {
    p[i] = Vector3((float)m.positions[i * 3], (float)m.positions[i * 3 + 1], (float)m.positions[i * 3 + 2]);
    // (a mesh without normals, the lamp glow, gets zeros)
    nn[i] = m.normals.size() == m.positions.size() ? Vector3((float)m.normals[i * 3], (float)m.normals[i * 3 + 1], (float)m.normals[i * 3 + 2]) : Vector3();
    u[i] = Vector2((float)m.uvs[i * 2], (float)m.uvs[i * 2 + 1]);
    for (int k = 0; k < 4; k++) c[i * 4 + k] = (float)m.colors[i * 4 + k];
  }
  if (withColor) { Color* col = d.Col.ptrw(); for (int64_t i = 0; i < n; i++) col[i] = Color(c[i * 4], c[i * 4 + 1], c[i * 4 + 2], c[i * 4 + 3]); }
  if (d.hasU2) { Vector2* u2 = d.U2.ptrw(); for (int64_t i = 0; i < n; i++) u2[i] = Vector2((float)m.uvs2[i * 2], (float)m.uvs2[i * 2 + 1]); }
  int32_t* ix = d.I.ptrw();
  for (size_t i = 0; i < m.indices.size(); i++) ix[i] = (int32_t)m.indices[i];
  return d;
}
// Mesh LODs (task: mobile ground cost). Godot picks a surface LOD from the on-screen size of the mesh AABB against Viewport.mesh_lod_threshold; the LOD
// index buffers share LOD0's vertices, so the cost is index memory only. generate_lods() is meshoptimizer's simplifier (normal-aware), run on the worker.
struct LodCfg {
  bool on = false;
  int64_t minTris = 4000;            // meshes smaller than this keep one LOD
  float mergeAngle = 60, splitAngle = 25;  // degrees, ImporterMesh::generate_lods
  std::atomic<int64_t> meshes{0}, tris0{0}, trisLast{0}, ms{0};  // stats: LOD0 and coarsest-LOD triangles of the meshes that got LODs; wall ms spent
};
inline LodCfg lodCfg;
inline Ref<ArrayMesh> toMesh(const PackedMesh& d, bool lod = false, bool careful = false) {   // careful: a landmark, seen from afar against the sky (scene.cpp strays)
  Array arr; arr.resize(Mesh::ARRAY_MAX);
  arr[Mesh::ARRAY_VERTEX] = d.P; arr[Mesh::ARRAY_NORMAL] = d.N; arr[Mesh::ARRAY_TEX_UV] = d.U;
  if (d.hasU2) arr[Mesh::ARRAY_TEX_UV2] = d.U2;
  if (d.hasCol) arr[Mesh::ARRAY_COLOR] = d.Col;
  arr[Mesh::ARRAY_CUSTOM0] = d.C; arr[Mesh::ARRAY_INDEX] = d.I;
  const uint64_t flags = (uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT;
  if (lod && lodCfg.on && d.I.size() / 3 >= lodCfg.minTris) {
    const auto t0 = std::chrono::steady_clock::now();
    Ref<ImporterMesh> im; im.instantiate();
    im->add_surface(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), Ref<Material>(), "", flags);
    im->generate_lods(careful ? -1.f : lodCfg.mergeAngle, lodCfg.splitAngle, Array());
    Ref<ArrayMesh> lm = im->get_mesh();
    const int nl = im->get_surface_lod_count(0);
    lodCfg.meshes++; lodCfg.tris0 += d.I.size() / 3;
    lodCfg.trisLast += nl > 0 ? im->get_surface_lod_indices(0, nl - 1).size() / 3 : d.I.size() / 3;
    lodCfg.ms += (int64_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    if (lm.is_valid()) return lm;
  }
  Ref<ArrayMesh> am; am.instantiate();
  am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), flags);
  return am;
}

inline String bbox(const geo::MeshBuilder& b) {
  double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9, z0 = 1e9, z1 = -1e9;
  for (size_t i = 0; i + 2 < b.positions.size(); i += 3) { x0 = std::min(x0, b.positions[i]); x1 = std::max(x1, b.positions[i]); y0 = std::min(y0, b.positions[i + 1]); y1 = std::max(y1, b.positions[i + 1]); z0 = std::min(z0, b.positions[i + 2]); z1 = std::max(z1, b.positions[i + 2]); }
  return String::num(x0, 0) + " " + String::num(x1, 0) + " y " + String::num(y0, 1) + " " + String::num(y1, 1) + " z " + String::num(z0, 0) + " " + String::num(z1, 0);
}
// `tag` separates the materials one TS material name stands for here (the same cartoonStatic is a painted layer for markings, opaque for furniture).
// `mm` set: `mesh` is one shared model drawn `ninst` times (MultiMeshInstance3D); `nt` is then the model's triangles, nt * ninst the drawn ones.
struct Part { std::string name, mat, tag; int pri = 0; int special = 0; std::string key; std::shared_ptr<LayersShared> sh; PackedMesh d; Ref<ArrayMesh> mesh; Ref<MultiMesh> mm; int64_t nv = 0, nt = 0, ninst = 0;
  float r0 = 0, r1 = 0; AABB box;   // drawn while the eye is this far from the middle of its box (0: no bound): a landmark's levels, geo/lm_level.hpp
  std::vector<double> rotor;  // a landmark's turning part (rotors_port.h RotorSpin::setup): pivot xyz, turn, scale, axis xyz, rate, phase; empty for everything else
};
TUNE(float, LM_NEAR_M, 150.f); TUNE(float, LM_MID_M, 450.f);   // metres from a landmark's outline where its middle and its far model take over (geo/lm_level.hpp)
struct TileGround {
  std::vector<Part> parts;
  std::vector<std::pair<std::string, Ref<Image>>> images;  // textures the parts need that no earlier tile brought: "roads/<s>.png", "walls/<p>.png", "rocks"
  long ms = 0, landmarks = 0, nParts = 0, clockHands = 0;  // clockHands: the tile's street clocks
  std::shared_ptr<PeopleTile> people;  // beach-crowd.ts, buskers.ts, sports courts: who stands in the tile (people_port.cpp)
  std::vector<EntSpot> entSpots;  // street-entertainers.ts: the tile's acts (entertainers_port.cpp); the ride hands them to the entertainers while the tile stands
  std::vector<geo::BenchAt> benches;  // people: the tile's benches (cast_sitting.hpp puts people on some)
  std::vector<std::array<float, 3>> posts;  // people: what they walk round: x, z, radius
  std::vector<std::array<double, 9>> terraceFronts;  // night_lights_port.h: garlands
  std::vector<DinerSeat> seats;  // terraces.ts / cafe-diners.ts: the tile's taken chairs; the ride hands them to the CrowdFleet's diners while the tile stands
  std::vector<lmk::Output::Plant> lmPlants;  // landmarks.ts:1820 the library plants the landmarks this tile owns place themselves (plants.ts addPlants), planted by the same veg job
  std::vector<double> quayTrees;  // quays.ts:307 plantWith: the lower quays' trees (x, z, height, spin, park) x n, planted by the same veg job as `quays:<key>`
  std::vector<lmk::Output::Deck> decks;  // landmarks.ts:1813 the raised decks of the landmarks this tile owns (city frame): the same job plants them (veg_port.h VegShared::tile)
  std::vector<std::vector<double>> groundRings;  // landmarks.ts:1828 paving first handed over by this build: vegetation.ts / plants.ts clear() them
  std::vector<geo::SignalHeadOut> heads;  // city.heads: the tile's signal heads, for the live lamps (lamps_port.h)
  std::vector<std::pair<std::string, geo::boulders::Placed>> boulders;  // boulders.ts: planted by the veg job
  std::vector<double> lit;  // the tile's lit junctions (city.lit / litDecided): the sims' signals read them on the main thread
  std::string error;
};


/** the street and park furniture noted by the builders (furniture_port.h): a part for each kind */
inline void addFurniture(TileGround& out, const std::string& name, std::vector<geo::fine::Mark> marks, geo::City* city = nullptr) {
  geo::cafeGuests(marks, [&](double x, double y, double z, double yaw, double tx, double ty, double tz) { out.seats.push_back({x, y, z, yaw, tx, ty, tz}); });
  for (auto& q : marks) if (q.kind == geo::fine::DOWNTOWN_BIN) { const double h = q.x * 3.1 + q.z * 7.7; if (geo::fine::pick(h, 100) < 45) { q.kind = geo::fine::BIG_BELLY; static const geo::fine::Tint T[4] = {{.07, .17, .11}, {.055, .06, .065}, {.06, .15, .30}, {.19, .20, .20}}; q.a = T[geo::fine::pick(h + 5.3, 4)]; } }   // two sorts of bin on San Francisco's kerbs
  geo::walkPosts(marks, [&](double x, double z, double r) { out.posts.push_back({(float)x, (float)z, (float)r}); });   // people walk round them (walk_posts.hpp)
  static const bool log = std::getenv("GP_FURNLOG") != nullptr; if (log) for (const auto& q : marks) std::fprintf(stderr, "FURN %d %.2f %.2f %.2f %.3f %s\n", q.kind, q.x, q.y, q.z, q.yaw, name.c_str());
  const auto make = [&](int kind, Ref<ArrayMesh> mesh, Ref<MultiMesh> mm, int64_t nv, int64_t nt) { Part p; p.name = "furniture:" + name + ":" + std::to_string(kind) + (kind == furn::PLAN ? "-" + std::to_string(out.parts.size()) : std::string()); p.mat = "furniture"; p.tag = "solid"; p.pri = kind; p.mesh = mesh; p.mm = mm; p.nv = nv; p.nt = nt; p.ninst = mm->get_instance_count(); out.parts.push_back(std::move(p)); };
  { using namespace geo::fine; for (auto& q : marks) if (q.kind == DOWNTOWN_BIN || q.kind == USPS_BOX || q.kind == POSTE_BOX) { const double h = q.x * 5.3 + q.z * 2.9; const double t = .92 + .04 * pick(h + 2.1, 5); static const Tint G[3] = {{.085, .235, .145}, {.07, .20, .13}, {.055, .06, .062}}; const Tint c = q.kind == DOWNTOWN_BIN ? G[pick(h, 3)] : q.kind == USPS_BOX ? Tint{.055, .135, .36} : Tint{.94, .73, .05}; q.a = {c[0] * t, c[1] * t, c[2] * t}; } }   // (their paint takes stickers: STUCK)
  furn::parts(marks, make);
  if (city) for (const auto& q : marks) if (!geo::map_board::panesOf(q.kind).empty()) furn::plan(geo::map_board::build({q}, *city), q.x, q.z, make);   // the plan of the quarter on it
}

TUNE(double, STAIR_HX, 1.10); TUNE(double, STAIR_BACK, 2.25); TUNE(double, STAIR_FRONT, 3.0);   // m: a metro stairwell from its middle, sideways, behind and ahead (where one walks in)
/** geo/furniture_clear.hpp: none of it in a metro stairwell or a clipped yew */
inline void clearFurniture(geo::City& c, std::vector<geo::fine::Mark>& marks, const std::string& name, const geo::Carriageways* road) {
  if (marks.empty()) return;
  double floor; marks.erase(std::remove_if(marks.begin(), marks.end(), [&](const geo::fine::Mark& q) { return c.rules.holes.at(q.x, q.z, floor) != nullptr; }), marks.end()); if (marks.empty()) return;   // (nothing hangs over a hole)
  double x0 = 1e18, x1 = -1e18, z0 = 1e18, z1 = -1e18; for (const auto& m : marks) { x0 = std::min(x0, m.x); x1 = std::max(x1, m.x); z0 = std::min(z0, m.z); z1 = std::max(z1, m.z); }
  std::vector<geo::fine::Block> solid; const auto a = geo::City::tileOf(x0 - 6, z0 - 6), b = geo::City::tileOf(x1 + 6, z1 + 6); auto& S = geo::j6(c); geo::gd::GardenPlant* g = geo::gardenPlantOf(c);
  for (double tx = a.first; tx <= b.first; tx++) for (double tz = a.second; tz <= b.second; tz++) { const std::string k = geo::City::key(tx, tz);
    if (const auto* l = c.pointsIn.find(k)) for (const auto& f : *l) if (f.kind == "metro") { const auto it = S.metroSpot.find(geo::jsNumberToString(f.x) + "," + geo::jsNumberToString(f.z)); std::array<double, 3> p{f.x, f.z, 0}; if (it != S.metroSpot.end()) p = it->second; else if (const auto s = geo::metroStair(c, f.x, f.z)) p = {s->x, s->z, s->heading}; else continue; const double m = (STAIR_FRONT - STAIR_BACK) / 2; solid.push_back({p[0] + std::sin(p[2]) * m, p[1] + std::cos(p[2]) * m, p[2], STAIR_HX, (STAIR_FRONT + STAIR_BACK) / 2}); }
    if (g) { const auto it = g->yews.find(k); if (it != g->yews.end()) for (size_t i : it->second) { const double h = g->topiaryData[i + 2], r = g->topiaryData[i + 3] == 0 ? h * .24 : h * .45; solid.push_back({g->topiaryData[i], g->topiaryData[i + 1], 0, r, r}); } } }
  const auto n = geo::fine::clear(marks, solid, road ? std::function<bool(double, double)>([road](double x, double z) { return road->inside(x, z, 0.3); }) : nullptr); static const bool log = std::getenv("GP_FURNLOG") != nullptr; if (log && n.first + n.second) std::fprintf(stderr, "FURNCLEAR %s: %d stepped aside, %d left out\n", name.c_str(), n.first, n.second);
}

// ---- instancing of repeated named models (BUILDSTEPS-MAP.md section 8) -----------------------------------------------------------------
// placeModel pushes every placement into geo::INSTANCES[&furniture] as {Model*, x, y, z, heading, first vertex, vertex count, has affiches} (native-only
// side table, next to RIGID). A model placed >= minInst times in a tile becomes one MultiMesh: the template is the model's own memoised mesh
// (geo::MODEL_MEMO), each instance is Basis(Y, heading) at (x, lift, z); the lift is the terrain drape (drapeRigid) read off the placement's first vertex.
// Every placement is still checked against the merged mesh (positions within INST_TOL, colours equal): a mismatch leaves it in the merged mesh.
// Models carrying affiches, and per-call closures (placeClosure erases their memo entry), are never instanced.
struct InstCfg { bool on = true; int minInst = 6; double tol = 1e-3; };
inline InstCfg instCfg;
struct InstGroup { geo::MeshBuilder tpl; std::vector<Transform3D> xf; };
/** takes the tile's furniture builder (mutated: the instanced placements are removed, vertices compacted) and its instance table */
inline std::vector<InstGroup> splitInstances(geo::MeshBuilder& m, const std::vector<geo::InstRec>& table) {
  std::vector<InstGroup> out;
  const size_t nvTot = m.positions.size() / 3, nTri = m.indices.size() / 3;
  struct Ent { size_t base, nv; int32_t tris = 0; bool ok = true, taken = false; };
  std::vector<Ent> E; E.reserve(table.size());
  std::vector<std::pair<const geo::Model*, std::vector<size_t>>> groups; std::unordered_map<const geo::Model*, size_t> groupOf;   // in the order they were placed: an order by address differs from run to run
  for (size_t i = 0; i < table.size(); i++) {
    const geo::InstRec& r = table[i];
    Ent e; e.base = r.base; e.nv = r.nv;
    if (e.base + e.nv > nvTot || r.affiches || !geo::MODEL_MEMO.count(r.model)) e.ok = false;
    E.push_back(e);
    if (e.ok) { const auto g = groupOf.emplace(r.model, groups.size()); if (g.second) groups.push_back({r.model, {}}); groups[g.first->second].second.push_back(i); }
  }
  std::vector<int32_t> ent(nvTot, -1);  // vertex -> entry
  for (size_t i = 0; i < E.size(); i++) if (E[i].ok) for (size_t v = E[i].base; v < E[i].base + E[i].nv; v++) ent[v] = (int32_t)i;
  // triangles of each entry: a placement's indices are one run, written in order; a triangle that straddles two entries disqualifies both
  std::vector<int32_t> triEnt(nTri, -1);
  for (size_t t = 0; t < nTri; t++) {
    const int32_t a = ent[m.indices[t * 3]];
    if (a < 0 || a != ent[m.indices[t * 3 + 1]] || a != ent[m.indices[t * 3 + 2]]) { for (int q = 0; q < 3; q++) { const int32_t b = ent[m.indices[t * 3 + q]]; if (b >= 0) E[(size_t)b].ok = false; } continue; }
    triEnt[t] = a; E[(size_t)a].tris++;
  }
  for (auto& kv : groups) {
    const geo::MeshBuilder& tmp = geo::MODEL_MEMO.at(kv.first);
    InstGroup g; g.tpl = tmp;
    const size_t nv = tmp.positions.size() / 3, ntri = tmp.indices.size() / 3;
    std::vector<size_t> mine;
    for (size_t ei : kv.second) {
      Ent& e = E[ei]; const geo::InstRec& r = table[ei];
      if (!e.ok || e.nv != nv || (size_t)e.tris != ntri) continue;
      const double c = std::cos(r.heading), sn = std::sin(r.heading), dy = m.positions[e.base * 3 + 1] - tmp.positions[1];
      bool good = true;
      for (size_t v = 0; v < nv && good; v++) {  // p' = (x, dy, z) + R(heading) * tpl
        const double tx = tmp.positions[v * 3], ty = tmp.positions[v * 3 + 1], tz = tmp.positions[v * 3 + 2];
        const size_t w = e.base + v;
        if (std::fabs(r.x + tx * c + tz * sn - m.positions[w * 3]) > instCfg.tol || std::fabs(ty + dy - m.positions[w * 3 + 1]) > instCfg.tol || std::fabs(r.z - tx * sn + tz * c - m.positions[w * 3 + 2]) > instCfg.tol) good = false;
        for (int q = 0; q < 4 && good; q++) if (m.colors[w * 4 + (size_t)q] != tmp.colors[v * 4 + (size_t)q]) good = false;
      }
      if (!good) continue;
      e.taken = true; mine.push_back(ei);
      g.xf.push_back(Transform3D(Basis(Vector3(0, 1, 0), (float)r.heading), Vector3((float)r.x, (float)dy, (float)r.z)));
    }
    if ((int)g.xf.size() >= instCfg.minInst) out.push_back(std::move(g));
    else for (size_t ei : mine) E[ei].taken = false;
  }
  if (out.empty()) return out;
  // the rest: every triangle not in a taken placement, vertices compacted
  std::vector<int64_t> remap(nvTot, -1);
  geo::MeshBuilder rest;
  for (size_t t = 0; t < nTri; t++) {
    const int32_t a = triEnt[t];
    if (a >= 0 && E[(size_t)a].taken) continue;
    for (int q = 0; q < 3; q++) {
      const uint32_t v = m.indices[t * 3 + q];
      if (remap[v] < 0) {
        remap[v] = (int64_t)(rest.positions.size() / 3);
        rest.positions.insert(rest.positions.end(), {m.positions[v * 3], m.positions[v * 3 + 1], m.positions[v * 3 + 2]});
        rest.normals.insert(rest.normals.end(), {m.normals[v * 3], m.normals[v * 3 + 1], m.normals[v * 3 + 2]});
        rest.uvs.insert(rest.uvs.end(), {m.uvs[v * 2], m.uvs[v * 2 + 1]});
        rest.colors.insert(rest.colors.end(), {m.colors[v * 4], m.colors[v * 4 + 1], m.colors[v * 4 + 2], m.colors[v * 4 + 3]});
        if (m.uvs2.size() == nvTot * 2) rest.uvs2.insert(rest.uvs2.end(), {m.uvs2[v * 2], m.uvs2[v * 2 + 1]});
      }
      rest.indices.push_back((uint32_t)remap[v]);
    }
  }
  m = std::move(rest);
  return out;
}

// ---- classification of a buildTile mesh (the TS material name) ------------------------------------------------------------------
struct Kind { bool skip = false, layer = false; double lift = 0; int pri = 0; std::string tag; };
inline bool startsWith(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
inline bool endsWith(const std::string& s, const std::string& e) { return s.size() >= e.size() && s.compare(s.size() - e.size(), e.size(), e) == 0; }
// tunables: the flat carriageways (city.ts walk group, drawn over everything) sit a little above the draped roads
TUNE(double, LIFT_FLATROAD, 0.07); TUNE(double, LIFT_COURTS, 0.05);
/** the bridges that are landmarks: painted steel and cast concrete, not a house's stone (under.gdshaderinc) */
inline bool steelBridge(const std::string& name) {
  static const char* B[] = {"goldenGateBridge", "bayBridge", "canalPasserelle", "beaugrenellePont"}; if (!startsWith(name, "landmark_")) return false; for (const char* b : B) if (name.compare(9, std::strlen(b), b) == 0) return true; return false;
}
inline Kind classify(const std::string& name, const std::string& mat) {
  Kind k;
  if (mat == "occluder") { k.skip = true; return k; }
  if (mat == "water") { k.layer = true; k.pri = PRI_WATER; return k; }
  if (startsWith(mat, "affiche:") || startsWith(mat, "mural:")) return k;  // affiches.ts, posters.ts: the street ads (affiches_port.h)
  if (mat == "mosaics") return k;  // street-mosaics.ts: the pavement tiles (mosaics_port.cpp)
  if (mat == "flags") return k;  // flags.ts: the cloth (flags_port.cpp)
  if (startsWith(mat, "roadSign:")) return k;  // road-signs.ts: opaque plates and posts (alpha-tested atlas)
  if (startsWith(mat, "shopSign:") || startsWith(mat, "shopLm:") || startsWith(mat, "lmSign:")) return k;  // signs.ts: boards, blades, plaques and plates, lettered (signs_port.cpp)
  if (mat == "wires") return k;  // geo/wires.hpp
  if (mat == "lampGlow") { k.tag = "glow"; return k; }  // lamp-glow.ts: additive pools + halos after dark (lamp_port.h)
  if (mat == "cartoonStatic") {
    if (startsWith(name, "markings:")) { k.layer = true; k.lift = LIFT_MARKINGS; k.pri = PRI_MARK; k.tag = "paint"; return k; }
    if (startsWith(name, "courts:")) { k.layer = true; k.lift = LIFT_COURTS; k.pri = PRI_ROAD; k.tag = "court"; return k; }  // the flat sports surface: paint
    k.tag = "solid"; return k;  // street:k furniture, courtsUp: ordinary opaque geometry
  }
  if (mat == "cartoonBoat" || mat == "cartoonInst") { k.tag = "solid"; return k; }  // cartoonInst: cemeteries.ts thin-instanced stones (INSTANCE_CUSTOM = colour)  // boats.ts / river-traffic.ts: cartoonMaterial('cartoonBoat'), the marine look
  if (mat == "cartoonDeck" || mat == "cartoonLandmark" || mat == "courtGlass" || mat == "cartoonQuay" || mat == "cartoonBridge" || mat == "cartoonTunnelFace" || mat == "tunnelUnlit") return k;
  if (mat == "facade:brutalist:ground") { k.layer = true; k.lift = LIFT_AREAS; k.pri = PRI_AREAS; return k; }
  if (mat == "facade:brutalist:pavement") { k.pri = PRI_WALK; return k; }
  if (startsWith(mat, "road:")) {
    if (startsWith(name, "flatroad:")) { k.lift = LIFT_FLATROAD; k.pri = PRI_ROAD; k.tag = "flat"; return k; }  // writes depth: may stand proud of the ground
    if (startsWith(name, "lidroad:")) { k.pri = PRI_ROAD; k.tag = "lid"; return k; }                          // a road on a lid / deck: at its own height
    if (mat.find(":layer:carriage") != std::string::npos) { k.layer = true; k.lift = LIFT_ROAD; k.pri = PRI_ROAD; return k; }
    if (mat.find(":layer:") != std::string::npos) { k.layer = true; k.lift = mat.find(":layer:beach") != std::string::npos ? LIFT_BEACH : LIFT_AREAS; k.pri = areaLayerPri(mat); return k; }  // corridor, trail, beach, square-*
    k.pri = PRI_BASE; return k;  // the base ground (and lid tops)
  }
  k.skip = true;
  return k;
}
// the surface page a road material names: "road:<surface>[:variant]"
inline std::string roadSurface(const std::string& mat) {
  const size_t a = 5, b = mat.find(':', a);
  return mat.substr(a, b == std::string::npos ? std::string::npos : b - a);
}

inline void append(geo::MeshBuilder& d, const geo::MeshBuilder& s, double dy) {
  const uint32_t base = (uint32_t)d.vertexCount();
  const size_t nv = s.vertexCount();
  const bool u2 = !s.uvs2.empty() || !d.uvs2.empty();
  if (u2) { d.uvs2.resize(base * 2, 0.0); }
  d.positions.insert(d.positions.end(), s.positions.begin(), s.positions.end());
  if (dy != 0) for (size_t i = 0; i < nv; i++) d.positions[(base + i) * 3 + 1] += dy;
  d.normals.insert(d.normals.end(), s.normals.begin(), s.normals.end());
  d.uvs.insert(d.uvs.end(), s.uvs.begin(), s.uvs.end());
  d.colors.insert(d.colors.end(), s.colors.begin(), s.colors.end());
  if (u2) { if (s.uvs2.size() == nv * 2) d.uvs2.insert(d.uvs2.end(), s.uvs2.begin(), s.uvs2.end()); else d.uvs2.resize((base + nv) * 2, 0.0); }
  for (uint32_t i : s.indices) d.indices.push_back(i + base);
}

// ---- landmarks --------------------------------------------------------------------------------------------------------------------
struct LM {
  std::string name; bool stone = true; lmk::Input in; bool resolved = false; bool coversRaised = false;
  int tx = 0, tz = 0;  // owning tile
  bool placed = false;
  bool grounded = false;  // its MeshBuilder.grounds were handed to the city (landmarks.ts:1828 fires once, on the first build)
  // game.ts:838 the mid ring: an entry at its own point is drawn by its own job (GroundBuilder::lmJob), out to MID + 1 and dropped past MID + 2
  // (landmarks.ts:1442 dropTile), never by its owning tile's build; that tile still plants its decks and plants (stashed here by the job)
  bool ring = false, built = false;
  std::set<std::pair<int, int>> waits;  // the tiles whose ground its job read while they were not in yet (the coarse grid answered): it is built again, once, when those that are being loaded are in (lmDue)
  bool due = false;                     // one of them has come since the last build
  std::vector<lmk::Output::Deck> decks; std::vector<lmk::Output::Plant> plants;
};

/** a landmark by name and where, for the card about it (landmark-card.ts) */
struct LmPlace { std::string name; double x = 0, z = 0; };
inline bool isPortedLandmark(const std::string& p) { return lmk::isPorted(p); }  // landmarks_port.cpp dispatch table

struct GroundBuilder {
  std::unique_ptr<geo::City> city;
  geo::beachsurf::IndexShore seaShore;  // SEA_PORT_SINK: the sea rings + level (city.ts:1583 wetAt drops the occluder inside them)
  std::string root;
  bool haussmann = false;
  double TILE = 200;
  std::set<std::string> sent;
  std::vector<LM> lms;
  std::unique_ptr<geo::covers::Covers> covers;  // city.ts coverRaised & co (covers.hpp): the footprints the ported landmarks draw their own raised structure over
  bool landmarksOn = true;
  /** BuildingsEnv::coversBuilding (city.ts:3161): a building:part stack / tall building inside a landmark's cover; null-safe before init */
  std::function<bool(const geo::PackedBuilding&)> coversBuildingFn() { return [this](const geo::PackedBuilding& b) { return covers && covers->coversBuilding(b); }; }
  LayerBuilder layers;  // J10 layers (quays, bridge structures, stairs), tunnels, the grass mask: layers_port.cpp
  ExtrasBuilder extras;  // cliffs.ts rock, fountains.ts, water.ts: extras_port.cpp
  BoatsBuilder boats;      // boats.ts: the moored boats of each water tile: boats_port.cpp
  GoodsBuilder shopGoods;  // fruit stands, flower pails, book boxes before the shops: goods_port.cpp
  LettersBuilder lettering;  // the famous large name signs with depth: letters_port.cpp
  ArcadesBuilder arcades;  // arcades.ts: the Rue de Rivoli galleries: arcades_port.cpp
  HousesBuilder houses;  // paris-houses.ts: the suburban `parishouse` houses (BuildingsEnv::housesLayer = houses.on() leaves them out of the building loop): houses_port.cpp
  StatuesBuilder statues;  // statues.ts pedestals + roundabout-monuments.ts per tile (the GLB figures and the vases are the StatuePool's): statues_port.cpp
  RoadSignsBuilder roadSigns;  // road-signs.ts: stop / one-way / hill / dead-end / midblock plates on posts: road_signs_port.cpp
  CemeteriesBuilder cemeteries;  // cemeteries.ts: gravestone fields and tombs inside the cemetery outlines, thin-instanced per tile: cemeteries_port.cpp
  OverheadBuilder overhead;      // overhead.ts: contact wire and poles over electric tram track: cemeteries_port.cpp
  PeopleBuilder people;
  EntertainersBuilder entertainers;  // street-entertainers.ts: the layer's build (hotspots, big squares): entertainers_port.cpp
  TerracesBuilder terraces;  // terraces.ts: café tables and chairs (+ the diners' seats): terraces_port.cpp
  SignsBuilder signs;  // signs.ts: shop fascias, hanging blades, corner plaques / street blades, landmark plates: signs_port.cpp
  std::atomic<long> ivyTris{0}, ivyTiles{0};  // the ivy parts built so far (the smoke line)
  std::mutex placesMu; std::vector<LmPlace> lmPlaces;
  geo::murals::Out pendingMurals;   // murals.hpp, handed over as the ivy is
  geo::MeshBuilder pendingIvy;  // building-ivy.ts: the tile's ivy, built by the buildings loop (city_buildings.hpp env.ivyOut) just before tile() on the same worker; tile() turns it into the part "ivy:<key>"
  std::string magazines, magazinesRound;   // the pages in the kiosks' racks (pictures.json)
  affiches::Page affichePage; const geo::CityData* afficheCd = nullptr; std::string afficheSet; std::atomic<long> afficheFaces{0};  // the region's page of street ads; empty: none
  MosaicsBuilder mosaicsB;  // street-mosaics.ts: the tiled tricolore / cocarde inlays in the Paris pavement: mosaics_port.cpp
  FlagsBuilder flagsB;  // flags.ts: the poles' flags (the city's flagpoles JSON): flags_port.cpp
  QuickMarksBuilder quick;  // quickmarks.ts flags and bell towers, metrosigns.ts panels: quickmarks_port.cpp

  void init(const geo::CityData& cd, const std::string& root_) {
    root = root_; TILE = cd.TILE;
    geo::BASE_SUB_ERR_ON = true;  // port-only: the base plane cut finer under a shallow dip (city_ground.hpp BASE_SUB_ERR; the TS clears depth instead)
    if (std::getenv("GP_NOINST")) instCfg.on = false;
    if (const char* mi = std::getenv("GP_MININST")) instCfg.minInst = std::max(2, std::atoi(mi));
    geo::loadSquareBenches(cd.profile->places<geo::places::SquareBenches>().lists);
    const std::string dir = root + "/public/cities/" + cd.city + "/v3/";
    city.reset(new geo::City(cd.index, cd.profile, dir)); geo::loadDryGround(*city, cd.index);
    seaShore = geo::beachsurf::indexShore(cd.index);
    haussmann = city->profile->traits.haussmann;   // only for landmarks: a builder's name that two cities use
    // the City starts empty: the tiles stream in through addTile (game.ts:864 city.ingest as each full tile arrives)
    covers.reset(new geo::covers::Covers(city.get()));  // game.ts:1227 landmarks.onCover = city.coverRaised; the City's hooks read it (empty = no landmark covers)
    { geo::covers::Covers* cv = covers.get();
      city->inCover = [cv](double x, double z) { return cv->inCover(x, z); };
      city->outsideCovers = [cv](const geo::PackedEdge& e) { return cv->outsideCovers(e); };
      city->coverEdges = [cv](const std::string& k) { cv->coverEdges(k); };
      city->coversOutline = [cv](double id) { return cv->coversOutline(id); }; }
    { geo::ProfTimer pl("layers.init"); try { layers.init(cd, *city, root_); } catch (const std::exception& e) { UtilityFunctions::printerr(String("layers: ") + e.what()); } }
    try { extras.init(cd, *city, root_); } catch (const std::exception& e) { UtilityFunctions::printerr(String("extras: ") + e.what()); }
    try { boats.init(cd, *city); } catch (const std::exception& e) { UtilityFunctions::printerr(String("boats: ") + e.what()); }
    lettering.init(cd, *city, root_);
    try { arcades.init(cd, *city); } catch (const std::exception& e) { UtilityFunctions::printerr(String("arcades: ") + e.what()); }
    try { houses.init(cd, *city); } catch (const std::exception& e) { UtilityFunctions::printerr(String("houses: ") + e.what()); }
    try { statues.init(cd, *city, root_); } catch (const std::exception& e) { UtilityFunctions::printerr(String("statues: ") + e.what()); }
    try { roadSigns.init(cd, *city); } catch (const std::exception& e) { UtilityFunctions::printerr(String("roadsigns: ") + e.what()); }
    try { cemeteries.init(cd, *city, root_); } catch (const std::exception& e) { UtilityFunctions::printerr(String("cemeteries: ") + e.what()); }
    try { overhead.init(cd, *city); } catch (const std::exception& e) { UtilityFunctions::printerr(String("overhead: ") + e.what()); }
    try { terraces.init(cd, *city); } catch (const std::exception& e) { UtilityFunctions::printerr(String("terraces: ") + e.what()); }
    try { people.init(cd, *city); } catch (const std::exception& e) { UtilityFunctions::printerr(String("people: ") + e.what()); }
    try { entertainers.init(cd, *city); } catch (const std::exception& e) { UtilityFunctions::printerr(String("entertainers: ") + e.what()); }
    try { signs.init(cd, *city, root_); } catch (const std::exception& e) { UtilityFunctions::printerr(String("signs: ") + e.what()); }
    try { quick.init(cd, *city); } catch (const std::exception& e) { UtilityFunctions::printerr(String("quickmarks: ") + e.what()); }
    magazines = cd.profile->words->pictures.magazines; magazinesRound = cd.profile->words->pictures.magazinesRound;
    afficheCd = &cd; if (gq::cfg().affiches) try { if (afficheSet = cd.profile->words->pictures.posters; afficheSet.empty()) throw std::runtime_error("the language names no posters");
      affichePage.load(cd.root, afficheSet);
      affichePage.plan.of(*cd.profile);
      const double la = city->index["origin"]["lat"].n, lo = city->index["origin"]["lon"].n; std::string b;   // the whole city's plan (tools/ad-plan.sh); a city without one plans from the tiles it has
      if (!geo::datafs::read(cd.root + "/runtime/assets/ad-plan-" + cd.city + ".bin", b) || !affichePage.plan.read(b, affichePage.ads, afficheSet, la, lo)) { std::fprintf(stderr, "[affiches] no plan of the whole city %s: ads may repeat\n", cd.city.c_str()); affichePage.plan.build(affichePage.ads, afficheSet, la, lo, cd.tiles); } } catch (const std::exception& e) { afficheSet.clear(); UtilityFunctions::printerr(String("affiches: ") + e.what()); }
    try { mosaicsB.init(cd, *city); } catch (const std::exception& e) { UtilityFunctions::printerr(String("mosaics: ") + e.what()); }
    try { flagsB.init(cd, *city); } catch (const std::exception& e) { UtilityFunctions::printerr(String("flags: ") + e.what()); }
    if (landmarksOn) { try { loadLandmarks(cd); } catch (const std::exception& e) { UtilityFunctions::printerr(String("landmarks: ") + e.what()); } }
  }

  /** a tile's data arrived (worker; game.ts:837 anyTile -> landmarks.addTile(raw), then :864 city.ingest, :1765 tunnels.add): the landmarks waiting for it are placed,
   *  the City takes it in. Returns the keys of tiles whose drawing changed (a landmark that now stands there, a cover over it, new tunnel pieces): the caller rebuilds
   *  any of them already built. `exists`: the tile is in the city at all. */
  std::vector<std::string> addTile(const geo::TileData& t, const std::function<bool(int, int)>& exists) {
    std::vector<std::string> re;
    if (landmarksOn) { try { lmAddTile(t, exists, re); } catch (const std::exception& e) { UtilityFunctions::printerr(String("landmarks: ") + e.what()); } }
    geo::TileData td = t;  // City.ingest mutates its tile (retypes, rail decks)
    city->ingest(td);
    auto ch = layers.addTile(t);
    re.insert(re.end(), ch.begin(), ch.end());
    return re;
  }
  /** every tile of `cd` at once, in index order (CityPort: a fixed block of the city, as the goldens ingest it) */
  void ingestAll(const geo::CityData& cd) {
    geo::ProfTimer pIng("ground City ingest");
    const auto exists = [&cd](int x, int z) { return cd.has(geo::tileKeyStr(x, z)); };
    for (const geo::Json& t : cd.index["tiles"].a) if (const geo::TileData* td = cd.tileAt(geo::tileKeyStr(t["tx"].n, t["ty"].n))) addTile(*td, exists);
    settle();
  }
  /** game.ts:943 city.forget(k) + :945 city.terrain.dropTile: its buildings, areas and grade claims go; its streets stay unless city->streetsForget (forgetDeep) */
  void forget(const std::string& k) {
    if (city->streetsForget) city->forgetDeep(k); else city->forget(k);
    const auto [tx, tz] = geo::keyTile(k);
    city->terrain->dropTile(tx, tz);
  }
  /** after a batch of tiles: the street grade's cell lists compact again (a later ingest thaws them) */
  void settle() { city->grade.freeze(); }

  // ---- manifest: public/landmarks/<region>.json (+ includes), the entries of the ported builders; each resolved to a footprint as its tiles arrive
  // (landmarks.ts:1333 addTile: `wanted` ids, `byId`, `pending`). An entry fitted to buildings waits until the tiles round the first tile that brought one of its
  // buildings are all in (so a building spread over tiles is whole), then takes the biggest footprint that has arrived; one with a point and no building that came
  // takes its point once the tiles round the point are in.
  struct Pending { geo::Json e; std::vector<double> ids; int ord = 0; bool cand = false; int cx = 0, cz = 0; bool hasPoint = false; int px = 0, pz = 0; };
  std::vector<Pending> pendingLm;
  std::unordered_set<double> wantedIds;
  std::unordered_map<double, std::vector<geo::PackedBuilding>> byIdIndex;  // copies: a tile's data may be forgotten before its landmark builds
  std::unordered_map<double, std::map<double, geo::PackedBuilding>> partsOf;  // landmarks.ts:1343 the parts of a wanted outline the bake dropped (they ARE the building, BUGS.md #100), by outline id then part id
  /** landmarks.ts:1322 readyIds: the buildings an entry waits for, its own or the one it stands `on` (which stays) */
  static std::vector<double> standIds(const geo::Json& e) {
    if (!e.has("on")) return geo::lm::packedIds(e);
    geo::Json host; host.type = geo::Json::Obj; host.o.push_back({"osm", e["on"]});
    return geo::lm::packedIds(host);
  }
  /** landmarks.ts:1583 the largest courtyard of a building, turned back to anticlockwise like an outline; empty: it has none */
  static std::vector<double> courtOf(const geo::PackedBuilding& b) {
    const geo::Flat* big = nullptr;
    for (const geo::Flat& h : b.holes) if (!big || ringArea(xzOf(h)) > ringArea(xzOf(*big))) big = &h;
    std::vector<double> r;
    if (big) for (size_t i = big->size() / 2; i-- > 0;) r.push_back((*big)[i * 2]), r.push_back((*big)[i * 2 + 1]);
    return r;
  }
  std::unordered_map<double, int> ownedBy;  // landmarks.ts:1224 the first manifest entry (file order, ported or not) naming each id: a part another entry names is that entry's
  std::unordered_map<double, double> streetSide;  // the bearing (degrees) a building's front faces, for the entries that say `front: "street"` (index.json's 256 named buildings)
  std::set<std::pair<int, int>> seenTiles;
  long lmResolved = 0, lmCivic = 0;
  int midRing = 0;  // quality.h midRing (tier.ts mid + 1): point entries place and draw out to this many tiles (0: the port's old way, with their tile)
  long lmJobs = 0, lmJobDrops = 0;
  void loadLandmarks(const geo::CityData& cd) {
    std::vector<std::pair<geo::Json, int>> wantedEntries;
    int ord = 0;
    std::function<void(const std::string&, int)> rd = [&](const std::string& rel, int depth) {
      if (depth > 3) return;
      geo::Json a;
      try { a = geo::Json::parse(geo::cityReadFile(root + "/public/landmarks/" + rel)); } catch (...) { return; }
      if (a.type != geo::Json::Arr) return;
      for (const geo::Json& e : a.a) {
        if (e.has("include")) { rd(e["include"].s, depth + 1); continue; }
        ++ord;
        if (e.has("osm")) for (double v : geo::lm::packedIds(e)) ownedBy.emplace(v, ord);
        if (!e.has("procedural") || !isPortedLandmark(e["procedural"].s)) continue;
        wantedEntries.push_back({e, ord});
      }
    };
    rd(cd.profile->id + ".json", 0);
    if (cd.proj) proj = *cd.proj;
    streetSide.clear();
    for (const geo::Json& l : cd.index["legacy"]["landmarks"].a) if (l.has("frontage")) streetSide.emplace(l["id"].n, std::atan2(l["frontage"]["nx"].n, l["frontage"]["nz"].n) * 180 / M_PI);
    for (auto& [e, o] : wantedEntries) {
      Pending q; q.ord = o; q.ids = standIds(e);
      for (double v : q.ids) wantedIds.insert(v);
      if (e.has("lat") && e.has("lon") && proj) {
        const geo::Point p = proj->toLocal({e["lat"].n, e["lon"].n});
        q.hasPoint = true; q.px = (int)std::floor(p.x / TILE); q.pz = (int)std::floor(p.z / TILE);
      }
      q.e = std::move(e);
      pendingLm.push_back(std::move(q));
    }
    std::fprintf(stderr, "[landmarks] %zu entries wait for their tiles\n", pendingLm.size());
  }
  std::optional<geo::Projection> proj;
  std::vector<std::string> coverTiles;  // set by resolve(): the tiles a new landmark cover lies over
  std::vector<std::string> groundRe;  // set by tile(): the tiles a landmark's new paving reaches (built again; the caller drains it)
  bool roundIn(int x, int z, const std::function<bool(int, int)>& exists) const {
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (!seenTiles.count({x + dx, z + dz}) && exists(x + dx, z + dz)) return false;
    return true;
  }
  void lmAddTile(const geo::TileData& t, const std::function<bool(int, int)>& exists, std::vector<std::string>& re) {
    const auto [txd, tzd] = geo::keyTile(t.key);
    const int tx = (int)txd, tz = (int)tzd;
    const bool fresh = seenTiles.insert({tx, tz}).second;
    if (fresh) for (LM& m : lms) if (m.ring && m.built && m.waits.erase({tx, tz})) m.due = true;  // fine terrain under it is in: drawn again on it (lmDue says when)
    std::vector<double> arrived;
    // only the buildings some landmark is fitted to (landmarks.ts:1339); the tiles are prepared, which moves the landmarks' own buildings to claimedBuildings
    // (prepare.ts:219), so both lists are read (the TS reads the raw tile: game.ts:1234 landmarks.addTile(raw))
    if (fresh) for (const auto* list : {&t.buildings, &t.claimedBuildings}) for (const geo::PackedBuilding& b : *list) {
      if (wantedIds.count(b.id)) { byIdIndex[b.id].push_back(b); arrived.push_back(b.id); }
      // landmarks.ts:1343 …and the parts of a wanted outline the bake dropped: they ARE the building (BUGS.md #100); the outline's entry waits for them
      if (b.partOf && wantedIds.count(*b.partOf)) { partsOf[*b.partOf][b.id] = b; arrived.push_back(*b.partOf); }
    }
    if (pendingLm.empty()) return;
    std::unordered_set<double> got(arrived.begin(), arrived.end());
    std::vector<Pending> keep;
    for (Pending& q : pendingLm) {
      if (!q.cand) for (double id : q.ids) if (got.count(id)) { q.cand = true; q.cx = tx; q.cz = tz; break; }
      // landmarks.ts:1358 an entry at its own point waits for the tile the point is in, that one tile (the TS places the Golden Gate's NEAR level
      // from whichever ring brings that tile; its build here still waits for the owner tile's own build, which reads the 3x3 round it)
      const bool ready = (q.cand && roundIn(q.cx, q.cz, exists)) || (q.hasPoint && seenTiles.count({q.px, q.pz}) > 0);
      if (!ready) { keep.push_back(std::move(q)); continue; }
      lmPlace(q, re);
    }
    lmKeep(keep, re);
  }
  /** the pending list after a pass: the buildings only placed entries wanted are let go (byId stays the size of what is still waited for) */
  void lmKeep(std::vector<Pending>& keep, std::vector<std::string>& re) {
    const bool placedSome = keep.size() != pendingLm.size();
    pendingLm = std::move(keep);
    if (placedSome) {
      wantedIds.clear();
      for (const Pending& q : pendingLm) for (double v : q.ids) wantedIds.insert(v);
      for (auto it = byIdIndex.begin(); it != byIdIndex.end();) { if (wantedIds.count(it->first)) ++it; else it = byIdIndex.erase(it); }
      for (auto it = partsOf.begin(); it != partsOf.end();) { if (wantedIds.count(it->first)) ++it; else it = partsOf.erase(it); }
    }
    re.insert(re.end(), coverTiles.begin(), coverTiles.end()); coverTiles.clear();
  }
  /** a ready entry resolved and placed (its owning tile in `re`: built again if it was built before this landmark came) */
  void lmPlace(Pending& q, std::vector<std::string>& re) {
    const size_t n0 = lms.size();
    resolve(q.e, q.ord);
    if (lms.size() > n0) {
      LM& m = lms.back();
      lmResolved++; lmCivic += m.in.proc == "parisCivic";
      try {  // the owning tile: where the placement puts the model (rebuilt if it was built before this landmark came)
        const auto hAt = [this](double x, double z) { return city->terrain->heightAt(x, z); };
        double ocx = 0, ocz = 0; lmk::owner(m.in, hAt, ocx, ocz);
        m.tx = (int)std::floor(ocx / TILE); m.tz = (int)std::floor(ocz / TILE); m.placed = true;
        { double hx, hy, hz, hr; if (lmk::host(m.in, hAt, hx, hy, hz, hr)) statues.host(m.name, hx, hy, hz, hr); }  // landmarks.ts:1858 the placed list: statues attached to it find it
        re.push_back(geo::tileKeyStr(m.tx, m.tz));
        if (std::getenv("GP_LMLOG") && m.ring) std::fprintf(stderr, "[lmlog] ring placed %s tile %d,%d\n", m.name.c_str(), m.tx, m.tz);
      } catch (...) {}
    }
  }
  static int cheb(int ax, int az, int bx, int bz) { return std::max(std::abs(ax - bx), std::abs(az - bz)); }
  /** game.ts:838 the mid ring (worker, as the focus moves): every tile within midRing goes to landmarks.addTile, so an entry at its own point is placed once its
   *  point's tile is in it (landmarks.ts:1358). Only those that need no tile data: a point with a `size`, or with no buildings named (one fitted to a building
   *  that came waits for its tile, as before). The port marks no tile seen here (seenTiles is also "its buildings were indexed": lmAddTile's `fresh`). */
  void lmRing(int fx, int fz, std::vector<std::string>& re) {
    if (midRing <= 0 || pendingLm.empty()) return;
    std::vector<Pending> keep;
    for (Pending& q : pendingLm) {
      const bool ready = q.hasPoint && (q.ids.empty() || q.e.has("size")) && cheb(q.px, q.pz, fx, fz) <= midRing;
      if (!ready) { keep.push_back(std::move(q)); continue; }
      lmPlace(q, re);
    }
    if (std::getenv("GP_LMLOG")) std::fprintf(stderr, "[lmlog] ring at %d,%d: %zu placed, %zu wait\n", fx, fz, pendingLm.size() - keep.size(), keep.size());
    lmKeep(keep, re);
  }
  /** the ring landmarks to build again: something they waited for has come, and nothing they wait for is still coming. A tile that does not
   *  exist, or lies outside the ring `loading` round the focus, holds nothing back: should it come later, the landmark is built again then. */
  void lmDue(int fx, int fz, int loading, const std::function<bool(int, int)>& exists) {
    for (LM& m : lms) {
      if (!m.due || !m.built) continue;
      bool coming = false; for (const auto& [x, z] : m.waits) coming = coming || (cheb(x, z, fx, fz) <= loading && exists(x, z));
      if (!coming) m.due = m.built = false;
    }
  }
  /** the nearest ring landmark within midRing of the focus not drawn yet (or built before its tile's fine terrain came), -1 if none */
  int lmNext(int fx, int fz) const {
    int best = -1, bd = 1 << 30;
    for (size_t i = 0; i < lms.size(); i++) {
      const LM& m = lms[i];
      if (!m.ring || !m.resolved || !m.placed || m.built) continue;
      const int d = cheb(m.tx, m.tz, fx, fz);
      if (d <= midRing && d < bd) { bd = d; best = (int)i; }
    }
    return best;
  }
  /** landmarks.ts:1442 dropTile (game.ts:936 keep = MID + 2): the ring landmarks past midRing + 1 go; they sleep (stay resolved) and are drawn again when they come back */
  std::vector<int> lmFar(int fx, int fz) {
    std::vector<int> o;
    for (size_t i = 0; i < lms.size(); i++) { LM& m = lms[i]; if (m.ring && m.built && cheb(m.tx, m.tz, fx, fz) > midRing + 1) { m.built = false; o.push_back((int)i); lmJobDrops++; } }
    return o;
  }
  static double ringArea(const std::vector<geo::XZ>& r) { double a = 0; for (size_t i = 0; i < r.size(); i++) { const auto& p = r[i]; const auto& q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; } return std::fabs(a) / 2; }
  static std::vector<geo::XZ> xzOf(const geo::Flat& f) { std::vector<geo::XZ> o; for (size_t i = 0; i + 1 < f.size(); i += 2) o.push_back({f[i], f[i + 1]}); return o; }
  void resolve(const geo::Json& j, int ord = 0) {
    LM m; m.name = j["name"].s; lmk::Input& I = m.in; I.proc = j["procedural"].s; I.haussmann = haussmann;
    if (j.has("stone") && j["stone"].type == geo::Json::Bool) m.stone = j["stone"].b;
    if (j.has("front") && j["front"].type == geo::Json::Num) { I.hasFront = true; I.front = j["front"].n; }  // ("street": below, once its building is known)
    if (j.has("exactFront") && j["exactFront"].b) I.exactFront = true;
    if (j.has("rotateDeg")) { I.hasRotate = true; I.rotateDeg = j["rotateDeg"].n; }
    if (j.has("size")) { I.hasSize = true; I.sx = j["size"][0].n; I.sz = j["size"][1].n; }
    if (j.has("height")) { I.hasHeight = true; I.height = j["height"].n; }
    if (j.has("offset")) for (int q = 0; q < 3; q++) I.offset[q] = j["offset"][q].n;
    if (j.has("scale")) I.scale = j["scale"].n;
    if (j.has("inset")) { I.hasInset = true; I.inset = j["inset"].n; }
    if (j.has("baseY")) { I.hasBaseY = true; I.baseY = j["baseY"].n; }
    if (j.has("shadow") && j["shadow"].type == geo::Json::Bool && !j["shadow"].b) I.noShadow = true;  // landmarks.ts:1879 e.shadow !== false
    if (j.has("deckAbove")) {
      I.hasDeckAbove = true;
      // landmarks.ts:1636 a structure on piles stands on its own deck datum off the sea (BUGS.md #181/#258): seaLevel + deckAbove (+ offset y,
      // added by placeLandmark as for baseY); an explicit baseY wins, and with no sea in the index it falls through to the drape
      if (!I.hasBaseY && seaShore.has) { I.hasBaseY = true; I.baseY = seaShore.sea + j["deckAbove"].n; }
    }
    if (j.has("bare")) for (const geo::Json& b : j["bare"].a) I.bare.push_back(b.n);
    if (j.has("kit") && j["kit"].type == geo::Json::Obj) I.kitJson = j["kit"].dump();  // parisCivic's kind/p/seed/spec
    if (j.has("drape") && j["drape"].type == geo::Json::Bool && j["drape"].b) I.drape = true;  // landmarks.ts:1768 lifted vertex by vertex onto the ground under it
    if (j.has("drapeRaw") && j["drapeRaw"].type == geo::Json::Bool && j["drapeRaw"].b) { I.drapeRaw = true; I.rawHeight = [this](double x, double z) { return city->terrain->rawHeightAt(x, z); }; }
    const bool atPoint = j.has("lat") && j.has("lon") && j.has("size");
    // a building of the entry's ways: the biggest footprint that arrived (landmarks.ts:1541 packedIds / byId)
    const geo::PackedBuilding* best = nullptr; double bestA = -1;
    if (j.has("osm") || j.has("on")) {
      // landmarks.ts:501 packedIds (relation/N -> N*2+1). The TS fits to the RAW tile (game.ts:1234 landmarks.addTile(raw)); here
      // the tiles are prepared, which moves the landmarks' own buildings to claimedBuildings (prepare.ts:219), so search both
      std::set<double> ids;
      for (double v : standIds(j)) ids.insert(v);
      for (double id : ids) {
        const auto it = byIdIndex.find(id);
        if (it == byIdIndex.end()) continue;
        for (const geo::PackedBuilding& b : it->second) { const double a = ringArea(xzOf(b.ring)); if (a > bestA) { bestA = a; best = &b; } }
      }
    }
    // landmarks.ts:1561 unless one of its ids is an outline the bake replaced with its own building:parts: fitted to the convex hull of them and of any
    // building it names outright (landmarks.ts:1404 claims; a part another entry names for itself is that entry's). Not for an entry at its own point.
    std::vector<double> hull; double hullH = 0; bool uni = false;
    if (j.has("osm") && !j.has("on") && !(j.has("lat") && j.has("lon"))) {
      const std::vector<double> ids = geo::lm::packedIds(j);
      bool any = false; for (double id : ids) any = any || partsOf.count(id);
      if (any) {
        std::map<double, const geo::PackedBuilding*> got;
        for (double id : ids) {
          if (const auto it = partsOf.find(id); it != partsOf.end()) for (const auto& [pid, b] : it->second) {
            const auto ow = ownedBy.find(pid);
            if (ow != ownedBy.end() && ow->second != ord && std::find(ids.begin(), ids.end(), pid) == ids.end()) continue;
            got[pid] = &b;
          }
          if (const auto it = byIdIndex.find(id); it != byIdIndex.end() && !it->second.empty()) got[id] = &it->second.front();
        }
        std::vector<lmk::Part> parts;
        for (const auto& [pid, b] : got) parts.push_back({b->ring, b->height ? *b->height : NAN, b->minHeight ? *b->minHeight : NAN});
        uni = lmk::partsUnion(parts, hull, hullH);
        if (uni && j.has("plan") && j["plan"].s == "union") lmk::partsOutline(parts, hull);  // landmarks.ts:1581 their true outline, not the hull (kept when there is none)
      }
    }
    if (uni && !atPoint) {
      I.hasRing = true; I.isUnion = true; I.ring = std::move(hull); I.buildingHeight = hullH;
    } else if (best && !atPoint) {
      I.hasRing = true; I.ring = best->ring; I.buildingHeight = best->height ? *best->height : 30;
      if (I.proc == "parisCivic" && gq::cfg().arcades && gq::cfg().galleryRange > 0) {   // (a theatre in the row of the Palais-Royal: it stands back behind the walk)
        geo::Ring r; for (size_t i = 0; i + 1 < I.ring.size(); i += 2) r.push_back({I.ring[i], I.ring[i + 1]});
        if (const auto c = geo::walks::cutOf(r, 0, [this](double x, double z) { return city->terrain->heightAt(x, z); })) { I.ring.clear(); for (const auto& p : c->inner) { I.ring.push_back(p.x); I.ring.push_back(p.z); } }
      }
      if (j.has("court") && j["court"].b) {
        I.ring = courtOf(*best);
        if (I.ring.empty()) { std::fprintf(stderr, "[landmarks] %s: no courtyard\n", m.name.c_str()); return; }
      } else for (const geo::Flat& h : best->holes) I.holes.push_back(h);
    } else if (j.has("lat") && j.has("lon") && proj) {
      const geo::Point p = proj->toLocal({j["lat"].n, j["lon"].n});
      I.pointX = p.x; I.pointZ = p.z; I.atPoint = atPoint;
      m.ring = midRing > 0 && !std::getenv("GP_NOLMRING");  // drawn by its own job out to the mid ring (LM::ring)
    } else return;  // nothing to stand on
    // landmarks.ts:1596 "street": the side the map gives that building's front, by the outline's id where only its parts were kept; none given: fitted to the footprint
    if (I.hasRing && j.has("front") && j["front"].type == geo::Json::Str && j["front"].s == "street") {
      double id = best ? best->id : 0;
      if (I.isUnion) for (double v : geo::lm::packedIds(j)) if (partsOf.count(v)) { id = v; break; }
      if (const auto it = streetSide.find(id); it != streetSide.end()) { I.hasFront = true; I.front = it->second; }
    }
    m.resolved = true;
    // landmarks.ts:1666 publishCover: an entry that draws its own raised structure claims the ways / outlines / building:part stacks under it BEFORE any tile is handed over
    if (j.has("coversRaised") && j["coversRaised"].b && covers) {
      m.coversRaised = true;
      lmk::Output o;
      ownRoads(); if (lmk::build(m.in, [this](double x, double z) { return city->terrain->heightAt(x, z); }, o) && o.hasCover) {
        std::vector<geo::XZ> ring; for (int k = 0; k < 4; k++) ring.push_back({o.cover[k * 2], o.cover[k * 2 + 1]});
        covers->coverRaised(ring, o.coverY0, o.coverY1);
        double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
        for (const geo::XZ& q : ring) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z); }
        for (int x = (int)std::floor(x0 / TILE); x <= (int)std::floor(x1 / TILE); x++) for (int z = (int)std::floor(z0 / TILE); z <= (int)std::floor(z1 / TILE); z++) coverTiles.push_back(geo::tileKeyStr(x, z));  // drawn differently now
      }
    }
    { LmPlace q{m.name, I.pointX, I.pointZ}; if (I.ring.size() > 5) { q.x = q.z = 0; for (size_t i = 0; i + 1 < I.ring.size(); i += 2) { q.x += I.ring[i] * 2 / I.ring.size(); q.z += I.ring[i + 1] * 2 / I.ring.size(); } } std::lock_guard<std::mutex> lk(placesMu); lmPlaces.push_back(std::move(q)); }
    lms.push_back(std::move(m));
  }

  /** no paving is laid over a carriageway. Before EVERY lmk::build: the worker thread outlives a world, and what the last one left here reads its freed streets (crash after a second change of city) */
  void ownRoads() { geo::apart::ROAD = [this](double x, double z) { lmRead(x, z); return city->grade.deckAt(x, z).has_value(); }; }
  bool lmReading = false; std::set<std::pair<int, int>> lmReads;   // the tiles a landmark's job asks for their ground or streets
  void lmRead(double x, double z) { if (lmReading) lmReads.insert({(int)std::floor(x / TILE), (int)std::floor(z / TILE)}); }
  double lmGround(double x, double z) { lmRead(x, z); return city->terrain->heightAt(x, z); }
  bool buildLandmark(LM& m, geo::MeshBuilder& out, geo::MeshBuilder* shHard = nullptr, geo::MeshBuilder* shSoft = nullptr, std::vector<double>* clocks = nullptr, std::vector<lmk::Output::Rotor>* rotors = nullptr, lmk::Output* side = nullptr) {
    const auto hAt = [this](double x, double z) { return lmGround(x, z); };
    if (statues.replaces(m.name)) return false;   // a model stands there
    lmk::Output o;
    m.in.keepLocal = shHard && shSoft;
    ownRoads();
    if (!lmk::build(m.in, hAt, o)) return false;
    { gp::Placed q; q.name = m.name; q.x = o.cx; q.z = o.cz; q.y = o.y; q.height = o.modelH; gp::placedModels().add(q); }
    // landmarks.ts:1879 its baked shadow: from the footprint it STANDS ON and the height it reaches, so a model with its own datum (baseY), on piles over the water
    // (deckAbove), under 6 m, or that says `shadow: false`, gets none
    if (shHard && shSoft && gq::cfg().lmShadow && !std::getenv("GP_NOLMSHADOW") && !m.in.hasBaseY && !m.in.hasDeckAbove && !m.in.noShadow && o.modelH >= 6) {
      const auto& sun = lk::state().d.sun;
      const geo::shadows::XZv off = geo::shadows::shadowOffset(sun.x, sun.y, sun.z);  // landmarks.ts:1887 shadowOffset(DAYLIGHT.sun)
      std::vector<geo::shadows::XZv> under;
      for (size_t i = 0; i + 1 < o.under.size(); i += 2) under.push_back({o.under[i], o.under[i + 1]});
      geo::lmshadow::Info inf;
      geo::lmshadow::landmarkShadow(*shHard, *shSoft, under, o.modelH, o.positions, o.indices, off, hAt, gq::cfg().lmShadowMaxParts, &inf, &o.local);
      if (std::getenv("GP_DEBUG")) UtilityFunctions::print(String("LMSHADOWINFO ") + String(m.name.c_str()) + " hulls=" + String::num_int64((int64_t)inf.hulls) + " whole=" + String::num_int64(inf.whole) + " model=" + String::num_int64(inf.usedModel) + " off=" + String::num(off.x) + "," + String::num(off.z) + " sun.y=" + String::num(sun.y) + " at=" + String::num(o.cx) + "," + String::num(o.cz) + " h=" + String::num(o.modelH));
      for (geo::MeshBuilder* b : {shHard, shSoft}) {
        if (b->indices.empty()) continue;
        geo::lmshadow::bisectLong(*b, geo::lmshadow::LM_SHADOW_EDGE);  // landmarks.ts:1904, 1906: split to 3 m, then draped
        auto d = city->terrain->drapeSteps(b->positions); while (d.step()) {}
      }
    }
    out.positions = std::move(o.positions); out.normals = std::move(o.normals); out.uvs = std::move(o.uvs); out.colors = std::move(o.colors); out.indices = std::move(o.indices);
    if (clocks) *clocks = std::move(o.clocks);
    if (rotors) *rotors = std::move(o.rotors);
    if (side) { side->close = o.close; side->fine = std::move(o.fine); side->grounds = std::move(o.grounds); side->decks = std::move(o.decks); side->water = std::move(o.water); side->signs = std::move(o.signs); side->shopPanes = std::move(o.shopPanes); std::memcpy(side->waterAt, o.waterAt, sizeof(o.waterAt)); side->plants = std::move(o.plants); }
    return true;
  }

  Ref<Image> loadImage(const std::string& rel, bool flipY) {
    return tc::load(root + rel, flipY);
  }
  void need(TileGround& out, const std::string& key, const std::string& rel, bool flipY = false) {
    if (sent.count(key)) return;
    sent.insert(key);
    Ref<Image> im = loadImage(rel, flipY);
    if (im.is_valid()) out.images.push_back({key, im});
  }

  /** one landmark's parts (landmarks.ts:1760 place): the model, its shadows, water, signs, rotors, clock hands, and its paving handed to the city once.
   *  job: drawn by its own job (LM::ring): its decks and plants are stashed for its owning tile's build */
  /** a landmark's mesh cut where its builder called lmPiece (geo/lm_level.hpp); no cuts: one piece */
  std::vector<Part> lmPieces(const geo::MeshBuilder& b, const std::vector<std::array<size_t, 2>>& cuts, const std::string& name, const std::string& mat) {
    std::vector<Part> r; const size_t n = std::max<size_t>(1, cuts.size()), nv = b.positions.size() / 3;
    for (size_t i = 0; i < n; i++) {
      const size_t v0 = i ? cuts[i][0] : 0, v1 = i + 1 < n ? cuts[i + 1][0] : nv, i0 = i ? cuts[i][1] : 0, i1 = i + 1 < n ? cuts[i + 1][1] : b.indices.size(); geo::MeshBuilder q; auto cut = [&](const auto& from, auto& to, size_t k) { if (from.size() == nv * k) to.assign(from.begin() + (long)(v0 * k), from.begin() + (long)(v1 * k)); };
      cut(b.positions, q.positions, 3); cut(b.normals, q.normals, 3); cut(b.uvs, q.uvs, 2); cut(b.colors, q.colors, 4); q.indices.reserve(i1 - i0); for (size_t j = i0; j < i1; j++) q.indices.push_back(b.indices[j] - (uint32_t)v0);
      geo::borecut::model(q, city->boresSeen, *city->profile);   // (a painted mouth, a wall: nothing of a model stands in a tube one rides through)
      Part p; p.name = name + (n > 1 && i ? "#" + std::to_string(i) : ""); p.mat = mat; p.pri = 0; p.d = pack(q, true); if (p.d.P.size()) { Vector3 lo = p.d.P[0], hi = lo; for (int64_t j = 1; j < p.d.P.size(); j++) { lo = lo.min(p.d.P[j]); hi = hi.max(p.d.P[j]); } p.box = AABB(lo, hi - lo); } r.push_back(std::move(p));
    }
    return r;
  }
  void lmParts(LM& m, int tx, int tz, TileGround& out, bool job) {
    try {
      geo::MeshBuilder mb, lmHard, lmSoft;
      std::vector<double> lmClocks;
      std::vector<lmk::Output::Rotor> lmRotors;
      lmk::Output lmSide;
      geo::fine::Collect fineOn(furn::on());   // furniture_port.h
      geo::LM_LEVEL = 0; geo::LM_LEVELS = 1; geo::LM_CUTS.clear();
      if (!buildLandmark(m, mb, &lmHard, &lmSoft, &lmClocks, &lmRotors, &lmSide) || mb.indices.empty()) return;
      const int levels = geo::LM_LEVELS; const std::vector<std::array<size_t, 2>> cuts = std::move(geo::LM_CUTS); geo::LM_CUTS.clear();
      // landmarks.ts:1813 its raised decks, planted by this job's vegetation pass (game.ts:4183 trees/plants.addDeck)
      const size_t nDeck0 = lmSide.decks.size();
      if (lmSide.close) arcades.nearParts(*lmSide.close, m.name, out);   // what is drawn near by only
      if (job) {  // (a ring landmark: its owning tile's build plants them, built again if it is already in)
        const bool had = !m.decks.empty() || !m.plants.empty();
        m.decks.clear(); m.plants.clear();
        if (!std::getenv("GP_NODECKS")) m.decks = std::move(lmSide.decks);
        if (!std::getenv("GP_NOLMPLANTS")) m.plants = std::move(lmSide.plants);
        if (!had && (!m.decks.empty() || !m.plants.empty())) groundRe.push_back(geo::tileKeyStr(m.tx, m.tz));
      } else if (!std::getenv("GP_NODECKS")) for (lmk::Output::Deck& d : lmSide.decks) out.decks.push_back(std::move(d));
      // landmarks.ts:1856 its moving water (water.ts Water.raise parented to the placed model): the three water parts, with the tile it is owned by
      extras.appendLandmarkWater(out, lmSide, m.name);
      if (!lmSide.shopPanes.empty()) {  // its shop windows: the glass of our own shops (geo/shopfront.hpp), each with a photographed room
        geo::MeshBuilder b; const geo::shop_interiors::Region R = geo::shop_interiors::setNamed(city->profile->shops.rooms);
        for (lmk::Output::Pane q : lmSide.shopPanes) {
          { double g = -1e9; for (double f : {0.0, .5, 1.0}) g = std::max(g, lmGround(q.a[0] + (q.b[0] - q.a[0]) * f + q.n[0] * geo::BURY_OUT, q.a[2] + (q.b[2] - q.a[2]) * f + q.n[1] * geo::BURY_OUT)); if (!geo::shop_steps::seat(q.a[1], q.h, q.foot, g, *city->profile, q.top)) continue; q.b[1] = q.a[1]; }   // no window under the pavement (shop_steps.hpp)
          const uint32_t h = geo::shop_interiors::mix32((uint32_t)(int64_t)std::lround(q.seed * 100)); const int room = geo::shop_interiors::roomOfKind(R, geo::shop_interiors::kindSaid(R, q.name, q.kind), h); if (room < 0) continue;
          const double w = std::hypot(q.b[0] - q.a[0], q.b[2] - q.a[2]), wide = geo::shop_interiors::themedWide(w, {}), rid = (h % 997) / 997.0; const size_t v = b.vertexCount(); const geo::V2 uv{wide, rid};
          b.quad({geo::V3{q.a[0], q.a[1], q.a[2]}, geo::V3{q.b[0], q.b[1], q.b[2]}, geo::V3{q.b[0], q.b[1] + q.h, q.b[2]}, geo::V3{q.a[0], q.a[1] + q.h, q.a[2]}}, {q.n[0], 0, q.n[1]}, {uv, uv, uv, uv}, geo::V3{0, 0, 0}, 1);
          for (size_t k = 0; k < 4; k++) { b.colors[(v + k) * 4] = geo::shopfront::PANE_CODE + room; b.colors[(v + k) * 4 + 1] = k == 0 || k == 3 ? -w / 2 : w / 2; b.colors[(v + k) * 4 + 2] = q.a[1] - q.foot + (k < 2 ? 0 : q.h); }
        }
        if (!b.indices.empty()) { Part g; g.name = "lmshops:" + m.name; g.mat = "facade:rooms"; g.pri = 0; g.d = pack(b, false); out.parts.push_back(std::move(g)); need(out, "walls/" + geo::wallPageOf("brutalist"), "/public/facades/walls/" + geo::wallPageOf("brutalist") + ".png"); }
      }
      // landmarks.ts:1852 its signs (signage.ts sign() -> render/sign-plates.ts): panel and lettering quads through the signs material (signs_port.cpp landmarkSigns)
      if (!lmSide.signs.empty()) { const size_t n0 = out.parts.size(); signs.landmarkSigns(m.name, tx, tz, lmSide, out); if (out.parts.size() > n0) need(out, SignsBuilder::atlasKeyLm(), SignsBuilder::atlasPathLm()); }
      if (!job && !std::getenv("GP_NOLMPLANTS")) for (lmk::Output::Plant& q : lmSide.plants) out.lmPlants.push_back(std::move(q));
      // landmarks.ts:1828 onGround -> game.ts:1230 city.paveGround (city_ground.hpp drapes City::pavedGrounds) + trees/plants clear; every tile it reaches,
      // this one included (its areas were built above), is built again (city.ts:3058 rebuild)
      if (!m.grounded && !std::getenv("GP_NOGROUNDS")) {
        m.grounded = true;
        for (std::vector<double>& g : lmSide.grounds) {
          geo::City::PavedGround pg; pg.x0 = INFINITY; pg.x1 = -INFINITY; pg.z0 = INFINITY; pg.z1 = -INFINITY;
          for (size_t i = 0; i + 1 < g.size(); i += 2) { pg.ring.push_back({g[i], g[i + 1]}); pg.x0 = std::min(pg.x0, g[i]); pg.x1 = std::max(pg.x1, g[i]); pg.z0 = std::min(pg.z0, g[i + 1]); pg.z1 = std::max(pg.z1, g[i + 1]); }
          for (int z = (int)std::floor(pg.z0 / TILE); z <= (int)std::floor(pg.z1 / TILE); z++) for (int x = (int)std::floor(pg.x0 / TILE); x <= (int)std::floor(pg.x1 / TILE); x++) groundRe.push_back(geo::tileKeyStr(x, z));
          if (std::getenv("GP_GROUNDLOG")) std::fprintf(stderr, "[grounds] %s: %zu-point ring %.1f..%.1f x %.1f..%.1f\n", m.name.c_str(), pg.ring.size(), pg.x0, pg.x1, pg.z0, pg.z1);
          city->pavedGrounds.push_back(std::move(pg));
          out.groundRings.push_back(std::move(g));
        }
        if (statues.hosts(m.name)) {   // port-only: no tree grows through a pedestal that carries a statue (El Cid and Joan of Arc in Lincoln Park had trunks in their steps)
          const auto hAt = [this](double x, double z) { return lmGround(x, z); }; double hx, hy, hz, hr; constexpr double CLEAR_R = 5.0;
          if (lmk::host(m.in, hAt, hx, hy, hz, hr)) { std::vector<double> g; for (int i = 0; i < 8; i++) { g.push_back(hx + CLEAR_R * std::cos(i * 0.785398)); g.push_back(hz + CLEAR_R * std::sin(i * 0.785398)); } out.groundRings.push_back(std::move(g)); groundRe.push_back(geo::tileKeyStr((int)std::floor(hx / TILE), (int)std::floor(hz / TILE))); }
        }
      }
      if (std::getenv("GP_GROUNDLOG")) for (size_t di = out.decks.size() - std::min(out.decks.size(), nDeck0); di < out.decks.size(); di++) for (const lmk::Output::Deck& d : {out.decks[di]}) std::fprintf(stderr, "[decks] %s: %zu-point ring at y %.1f first %.1f,%.1f trees %d shrubs %d spacing %.1f\n", m.name.c_str(), d.ring.size() / 2, d.y, d.ring[0], d.ring[1], (int)d.trees, (int)d.shrubs, d.spacing);
      // landmarks.ts:1903 a tile's landmarks' shadows are one hard and one soft mesh per home tile (here: the owning tile's parts)
      if (!sp_lm_enabled()) { lmHard = geo::MeshBuilder(); lmSoft = geo::MeshBuilder(); }
      for (int s2 = 0; s2 < 2; s2++) {
        geo::MeshBuilder& sb = s2 ? lmSoft : lmHard;
        if (sb.indices.empty()) continue;
        Part sp; sp.name = std::string(s2 ? "landmark:shadow:soft:" : "landmark:shadow:") + m.name; sp.mat = s2 ? "shadowSoft" : "shadow"; sp.pri = s2 ? PRI_SHADOW_SOFT_LM : PRI_SHADOW_LM;
        sp.d = pack(sb, true); sp.nv = sp.d.P.size(); sp.nt = sp.d.I.size() / 3; sp.mesh = toMesh(sp.d, false); sp.d = PackedMesh();
        if (std::getenv("GP_DEBUG")) UtilityFunctions::print(String("LMSHADOW ") + String(m.name.c_str()) + " " + String(sp.mat.c_str()) + " tris=" + String::num_int64(sp.nt));
        out.parts.push_back(std::move(sp));
      }
      Part p; p.name = "landmark_" + m.name; p.mat = m.stone ? "cartoonLandmark" : "cartoonLandmarkPlain"; p.pri = 0;
      const std::string lmMat = p.mat; const bool pieces = levels > 1 && LM_NEAR_M > 0 && !std::getenv("GP_LMFULL");
      if (!pieces) { geo::borecut::model(mb, city->boresSeen, *city->profile); p.d = pack(mb, true); }
      if (pieces) {   // its coarser models: the same builder told to leave out what is too small to see from there; a long one in pieces (lmPiece), each with its own levels
        std::vector<Part> near = lmPieces(mb, cuts, "landmark_" + m.name, lmMat); const size_t n = near.size(); std::vector<Part> more; std::vector<int> last(n, -1); const bool keep = m.in.keepLocal; m.in.keepLocal = false; size_t tri[3] = {mb.indices.size() / 3, 0, 0};
        for (int l = 1; l < std::min(levels, 3); l++) {
          geo::LM_LEVEL = l; geo::LM_CUTS.clear(); lmk::Output o; ownRoads(); const bool ok = lmk::build(m.in, [this](double x, double z) { return lmGround(x, z); }, o) && !o.indices.empty(); geo::LM_LEVEL = 0; const auto cl = std::move(geo::LM_CUTS); geo::LM_CUTS.clear(); if (!ok || cl.size() != cuts.size()) break;
          geo::MeshBuilder b; b.positions = std::move(o.positions); b.normals = std::move(o.normals); b.uvs = std::move(o.uvs); b.colors = std::move(o.colors); b.indices = std::move(o.indices); tri[l] = b.indices.size() / 3;
          std::vector<Part> q = lmPieces(b, cl, "landmark_" + m.name, lmMat); for (size_t i = 0; i < n; i++) { if (q[i].d.I.size() == 0 || near[i].d.I.size() == 0) continue; const float at = near[i].box.size.length() * 0.5f + (l == 1 ? LM_NEAR_M : LM_MID_M); (last[i] < 0 ? near[i] : more[(size_t)last[i]]).r1 = at; q[i].r0 = at; q[i].box = near[i].box; q[i].name += "~" + std::to_string(l); last[i] = (int)more.size(); more.push_back(std::move(q[i])); }
        }
        static const bool lg = std::getenv("GP_LMLEVELS") != nullptr; if (lg) std::fprintf(stderr, "[levels] %s: %zu pieces, %zu / %zu / %zu triangles\n", m.name.c_str(), n, tri[0], tri[1], tri[2]);
        m.in.keepLocal = keep; for (Part& q : more) out.parts.push_back(std::move(q)); for (size_t i = 1; i < n; i++) if (near[i].d.I.size()) out.parts.push_back(std::move(near[i])); p = std::move(near[0]);
      }
      out.parts.push_back(std::move(p)); out.landmarks++;
      try { lettering.host(m.name, out); } catch (const std::exception& e) { out.error += std::string(" letters ") + m.name + ": " + e.what(); }
      { std::vector<geo::fine::Mark> q; const std::vector<double>& f = lmSide.fine; for (size_t i = 0; i + 12 < f.size(); i += 13) q.push_back({(int)f[i], f[i + 1], f[i + 2], f[i + 3], f[i + 4], {f[i + 5], f[i + 6], f[i + 7]}, {f[i + 8], f[i + 9], f[i + 10]}, f[i + 11], f[i + 12]}); clearFurniture(*city, q, m.name, nullptr);
        for (auto& k : q) if (k.kind == geo::fine::BISTRO_TABLE || k.kind == geo::fine::METAL_CHAIR || k.kind == geo::fine::PARASOL) { const double walk = lmGround(k.x, k.z) + .15; if (k.y < walk && k.y > walk - .8) k.y = walk; }   // people: a house whose floor lies a little below its pavement would sink the tables outside
        addFurniture(out, m.name, q); }
      // landmarks.ts:1855 rotors.ts Rotors.raise: each turning part its own node in the model's material, spun about its hub (RotorSpin)
      if (gq::cfg().rotors != 0 && !std::getenv("GP_NOROTORS")) for (const lmk::Output::Rotor& r : lmRotors) {
        geo::MeshBuilder rb; rb.positions = r.positions; rb.normals = r.normals; rb.uvs = r.uvs; rb.colors = r.colors; rb.indices = r.indices;
        Part rp; rp.name = "rotor:" + m.name + ":" + std::to_string(r.k); rp.mat = lmMat; rp.pri = 0; rp.d = pack(rb, true);
        const double TAU = 2 * 3.141592653589793;
        rp.rotor = {r.pivot[0], r.pivot[1], r.pivot[2], r.rotation, r.scale, r.axis[0], r.axis[1], r.axis[2], (r.rpm / 60) * 3.141592653589793 * 2, std::fmod(r.k * 1.3 + (double)m.name.size(), TAU)};
        out.parts.push_back(std::move(rp));
        if (std::getenv("GP_ROTORLOG")) std::fprintf(stderr, "[rotors] %s:%d at %.1f,%.1f,%.1f rpm %.2f\n", m.name.c_str(), r.k, r.pivot[0], r.pivot[1], r.pivot[2], r.rpm);
      }
      need(out, "rock", "/public/rocks/textures/rock_grey_diff.jpg", true);
      // landmarks.ts:1854 clocks.ts Clocks.raise: the hands of the model's clock dials (clockFace), the same part and material as a street clock's (clock-hands-port turns them with the time)
      if (!lmClocks.empty() && gq::cfg().clockHands != 0 && !std::getenv("GP_NOCLOCKS")) {
        std::vector<geo::ClockReq> reqs;
        for (size_t i = 0; i + 9 < lmClocks.size(); i += 10) { geo::ClockReq k; k.x = lmClocks[i]; k.y = lmClocks[i + 1]; k.z = lmClocks[i + 2]; k.nx = lmClocks[i + 3]; k.nz = lmClocks[i + 4]; k.r = lmClocks[i + 5]; k.hasHands = lmClocks[i + 6] != 0; k.hands = {lmClocks[i + 7], lmClocks[i + 8], lmClocks[i + 9]}; reqs.push_back(k); }
        geo::MeshBuilder hb; geo::clocks::raise(reqs, hb, [](double, double) { return 0.0; });  // (placed in world coordinates already: no ground to add)
        if (!hb.indices.empty()) {
          Part cp; cp.name = "clockhands:lm:" + m.name; cp.mat = "clockHands"; cp.tag = city->profile->locale.timeZone; cp.d = pack(hb, false); out.parts.push_back(std::move(cp)); out.clockHands += (long)reqs.size();
          std::fprintf(stderr, "[clocks] landmark %s: %d dial(s), hands baked\n", m.name.c_str(), (int)reqs.size());
        }
      }
    } catch (const std::exception& e) { out.error += std::string(" landmark ") + m.name + ": " + e.what(); }
  }
  bool meshesLater = false;
  static void meshParts(TileGround& out) {   // (biggest first: the helpers end together)
    std::vector<Part*> ps; for (Part& p : out.parts) if (p.special != 2 && !p.mesh.is_valid()) ps.push_back(&p); std::stable_sort(ps.begin(), ps.end(), [](const Part* a, const Part* b) { return a->d.I.size() > b->d.I.size(); });
    par::each((int)ps.size(), [&](int i) { Part& p = *ps[(size_t)i]; p.nv = p.d.P.size(); p.nt = p.d.I.size() / 3; const auto t0 = std::chrono::steady_clock::now(); p.mesh = toMesh(p.d, p.name.rfind("landmark_Tour Eiffel", 0) != 0, p.name.rfind("landmark_", 0) == 0); p.d = PackedMesh();   // (a lattice: its own levels, paris_eiffel_tower_full.hpp)
     
      static const bool lg = std::getenv("GP_MESHLOG") != nullptr; if (lg) std::fprintf(stderr, "MESH %s tris=%lld ms=%.0f\n", p.name.c_str(), (long long)p.nt, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count()); });
  }
  std::function<void(int, TileGround&)> beforeMesh;  // trace grid (trace_grid_port.h): a ring landmark's meshes before they are packed
  /** game.ts:838 a ring landmark's own build (worker): the parts of lms[i] alone, keyed by its index; its owning tile need not be built or even read */
  void lmJob(int i, TileGround& out) {
    LM& m = lms[(size_t)i];
    lmReads.clear(); lmReading = true;
    lmParts(m, m.tx, m.tz, out, true);
    lmReading = false; m.waits.clear(); m.due = false;
    static const bool log = std::getenv("GP_LMLOG") != nullptr; if (log) std::fprintf(stderr, "[lmlog] build %s\n", m.name.c_str());
    for (const auto& k : lmReads) if (!seenTiles.count(k)) m.waits.insert(k);
    if (beforeMesh) beforeMesh(i, out);  // (trace grid: the last look at the CPU meshes)
    meshParts(out);  // (as tile() ends)
    m.built = true; lmJobs++;
  }

  /** tileKey "tx,tz" must be an ingested tile with its 3x3 neighbours (the caller ingests everything) */
  void tile(const std::string& key, int tx, int tz, TileGround& out) {
    const auto t0 = std::chrono::steady_clock::now();
    try {
      // buildSteps in order, furniture (S10-S17, one merged `street:k` mesh) included: geo::buildTileFull
      std::vector<InstGroup> insts;
      geo::FurnitureOut F;
      geo::INSTANCES.erase(&F.furniture);  // a stale table from an earlier tile that had this builder's address
      std::string furnErr;
      geo::LAMP_NIGHT = lamps::wanted(); geo::LAMP_PLACES = true; geo::wires::WIRES_ON = true; geo::sports::SEE_NETS = true;  // facade-material.ts NIGHT as lamp-glow.ts reads it (0: day, or GP_NOLAMPS=1)
      geo::GRASS_DETAIL = gq::cfg().grass;  // grass-glsl.ts getGrassDetail: 0 lays no grass codes in the areas' colour alpha (city.ts:381 grassKind)
      std::vector<geo::fine::Mark> fineOnes; geo::fine::Collect fineOn(furn::on());   // furniture_port.h
      geo::TileBuild T = geo::buildTileFull(*city, key, F, &furnErr);
      if (furnErr.empty()) { fineOnes = geo::fine::take(F.furniture); fineOnes.insert(fineOnes.end(), geo::fine::COURTS.begin(), geo::fine::COURTS.end()); geo::fine::COURTS.clear(); geo::feet::settle(T, *city, fineOnes); geo::fence::beds(city->profile->surface.fences == "iron", fineOnes); clearFurniture(*city, fineOnes, key, F.signalKerb.get()); geo::land::marks(key, fineOnes); std::vector<geo::fine::Mark> kerbOnes; if (furn::on()) { static const std::vector<double> none; const auto* tl = city->plantingsIn.find(key); kerbOnes = geo::kerb_life::lay(key, fineOnes, tl ? *tl : none); } for (auto* l : {&fineOnes, &kerbOnes}) for (auto& q : *l) q.y += city->terrain->heightAt(q.x, q.z); addFurniture(out, key, fineOnes, &*city); if (!kerbOnes.empty()) addFurniture(out, key + ":kerb", std::move(kerbOnes)); }
      for (double id : city->lightsIn(key)) out.lit.push_back(id);
      out.heads = std::move(F.heads); out.benches = std::move(F.benches);   // people
      // clocks.ts Clocks.raise (city.ts:6806): each street clock's two hands, baked at their dial on the same ground; clock-hands-port.gdshaderinc turns them with the time
      if (!F.furniture.clocks.empty() && gq::cfg().clockHands != 0 && !std::getenv("GP_NOCLOCKS")) {
        if (std::getenv("GP_CLOCKLOG")) std::fprintf(stderr, "GP_CLOCK %s n=%zu first=%.1f,%.1f,%.1f n=%.2f,%.2f\n", key.c_str(), F.furniture.clocks.size(), F.furniture.clocks[0].x, F.furniture.clocks[0].y, F.furniture.clocks[0].z, F.furniture.clocks[0].nx, F.furniture.clocks[0].nz);  // (test aid: where to aim a shot)
        geo::MeshBuilder hb;
        geo::Terrain& tr = *city->terrain;
        geo::clocks::raise(F.furniture.clocks, hb, [&tr](double x, double z) { return tr.heightAt(x, z); });
        if (!hb.indices.empty()) { Part cp; cp.name = "clockhands:" + key; cp.mat = "clockHands"; cp.tag = city->profile->locale.timeZone; cp.d = pack(hb, false); out.parts.push_back(std::move(cp)); out.clockHands += (long)F.furniture.clocks.size(); std::fprintf(stderr, "[clocks] %s: %d street clock dial(s), hands baked\n", key.c_str(), (int)F.furniture.clocks.size()); }
      }
      if (!afficheSet.empty()) {   // city.ts:6805, posters.ts postersLayer
        geo::Terrain& tr = *city->terrain; auto ground = [&tr](double x, double z) { return tr.heightAt(x, z); }; affiches::Meshes am; if (std::getenv("GP_AFFICHELOG")) for (const geo::AfficheFace& f : geo::affichesOf(F.furniture)) std::fprintf(stderr, "AFFICHE %s %s %.2f,%.2f,%.2f n=%.2f,%.2f\n", key.c_str(), f.family.c_str(), f.x, ground(f.ax.value_or(f.x), f.az.value_or(f.z)) + f.y, f.z, f.nx, f.nz);
        affiches::furniture(affichePage, geo::affichesOf(F.furniture), ground, am); geo::AFFICHES.erase(&F.furniture);
        if (const geo::TileData* td = afficheCd->tileAt(key)) for (const geo::PackedFurniture& f : td->furniture) if (f.kind == "column") affiches::column(affichePage, f.x, f.z, ground, am);
        for (const bool lit : {true, false}) if (const geo::MeshBuilder& mb = lit ? am.lit : am.paper; !mb.indices.empty()) { Part ap; ap.name = std::string("affiches:") + key; ap.mat = lit ? "affiche:lit" : "affiche:paper"; ap.d = pack(mb, false); out.parts.push_back(std::move(ap)); }
        if (!am.kiosk.indices.empty()) { Part kp; kp.name = "kiosk:" + key; kp.mat = "affiche:kiosk"; kp.d = pack(am.kiosk, false); out.parts.push_back(std::move(kp)); need(out, "kiosk", "/public/affiches/" + (am.round ? magazinesRound : magazines) + (gq::cfg().mobile || !gq::cfg().litter ? "-lo.webp" : ".webp"), true); }   // (LOW, phones, the web: the small page)
        if (am.faces) { need(out, "affiches", "/public/affiches/" + afficheSet + ".webp", true); afficheFaces += am.faces; }
      }
      if (!furnErr.empty()) out.error += " furniture " + key + ": " + furnErr;
      else if (instCfg.on) for (geo::TileMesh& m : T.meshes) if (m.name == "street:" + key) {
        auto r = geo::INSTANCES.find(&F.furniture);
        if (r != geo::INSTANCES.end() && !r->second.empty()) insts = splitInstances(m.b, r->second);
      }
      geo::RIGID.erase(&F.furniture); geo::INSTANCES.erase(&F.furniture);
      // Port-only SEA_PORT_SINK: Babylon clears depth before the areas group (city.ts:1206 setupGroundLayers), so the TS water (the tile's water mesh,
      // GROUP.areas) covers the base ground (group 0) wherever it is drawn, even where the elevation data stands the bed over the water (Ocean Beach:
      // bars up to 2 m over the sea 100-200 m out, which drew here as a wide green field beyond the surf). Here the water is depth-tested against the
      // base ground, so every base-ground vertex under a drawn water triangle is held SEA_PORT_SINK m under that water (the draw only: heightAt is
      // untouched; where dropDryWater left no water the ground shows, as in the TS). GP_SEASINK=0 turns it off. Since 2026-12-18 the Ocean Beach bars
      // are held under the sea in both games (beach-surf.ts seaClamp); this stays for the ground a hand under the water elsewhere (beach face, bay).
      if (seaSinkWanted()) {
        const std::string base = "road:" + (city->index["ground"].type == geo::Json::Str ? city->index["ground"].s : std::string("grass"));
        const geo::TileMesh* wm = nullptr;
        for (const geo::TileMesh& m : T.meshes) if (m.mat == "water" && !m.b.indices.empty()) { wm = &m; break; }
        if (wm) {
          struct Tri { double ax, az, bx, bz, cx, cz, y, x0, x1, z0, z1; };
          std::vector<Tri> tris;
          const auto& WP = wm->b.positions; const auto& WI = wm->b.indices;
          for (size_t t = 0; t + 2 < WI.size(); t += 3) {
            const size_t i = WI[t] * 3, j = WI[t + 1] * 3, k = WI[t + 2] * 3;
            Tri r{WP[i], WP[i + 2], WP[j], WP[j + 2], WP[k], WP[k + 2], std::min({WP[i + 1], WP[j + 1], WP[k + 1]}), 0, 0, 0, 0};
            r.x0 = std::min({r.ax, r.bx, r.cx}); r.x1 = std::max({r.ax, r.bx, r.cx}); r.z0 = std::min({r.az, r.bz, r.cz}); r.z1 = std::max({r.az, r.bz, r.cz});
            tris.push_back(r);
          }
          auto under = [&](double x, double z, double& y) {
            for (const Tri& r : tris) {
              if (x < r.x0 || x > r.x1 || z < r.z0 || z > r.z1) continue;
              const double d1 = (x - r.bx) * (r.az - r.bz) - (r.ax - r.bx) * (z - r.bz), d2 = (x - r.cx) * (r.bz - r.cz) - (r.bx - r.cx) * (z - r.cz), d3 = (x - r.ax) * (r.cz - r.az) - (r.cx - r.ax) * (z - r.az);
              if (!(((d1 < 0) || (d2 < 0) || (d3 < 0)) && ((d1 > 0) || (d2 > 0) || (d3 > 0)))) { y = r.y; return true; }
            }
            return false;
          };
          for (geo::TileMesh& m : T.meshes) {
            if (m.mat != base) continue;
            auto& P = m.b.positions;
            for (size_t i = 0; i + 2 < P.size(); i += 3) { double y = 0; if (under(P[i], P[i + 2], y) && P[i + 1] > y - SEA_PORT_SINK) P[i + 1] = y - SEA_PORT_SINK; }
          }
        }
        // ... and inside every sea ring, drawn water or not: the TS surf (GROUP.areas) is depth-tested only against the ground occluder, which
        // drops to the water level inside every water polygon (city.ts:1583 wetAt) even where dropDryWater left no water drawn. At Lands End
        // the raw ground stands ~1 m over the sea up to 8 m out and buried the surf rows (sea + 0.07) here. Each row of base-ground vertices
        // shares a z, so the ring crossings are found once per z (insideRing's even-odd rule, beach_surf.hpp:170).
        if (seaShore.has && SEA_RING_SINK_ON) {
          const double cap = seaShore.sea - SEA_PORT_SINK;
          const double top = seaShore.sea + SEA_RING_SINK_MAX;  // rocks/cliffs standing higher inside the ring (Seal Rocks, Lands End: up to 14 m) stay drawn, as the TS draws them
          auto cross = [](const std::vector<geo::beachsurf::P>& r, double z, std::vector<double>& xs) {
            for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
              if ((r[i].z > z) != (r[j].z > z)) xs.push_back((r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x);
          };
          std::unordered_map<double, std::vector<std::vector<double>>> rows;  // z -> per sea ring, the sorted crossings of the ring and its holes
          auto wet = [&](double x, double z) {
            auto it = rows.find(z);
            if (it == rows.end()) {
              std::vector<std::vector<double>> per;
              for (const auto& sr : seaShore.seaRings) {
                std::vector<double> xs; cross(sr.ring, z, xs); for (const auto& h : sr.holes) cross(h, z, xs);
                std::sort(xs.begin(), xs.end()); per.push_back(std::move(xs));
              }
              it = rows.emplace(z, std::move(per)).first;
            }
            for (const auto& xs : it->second) if (((xs.end() - std::upper_bound(xs.begin(), xs.end(), x)) & 1) != 0) return true;
            return false;
          };
          long nCap = 0; double hiMax = 0;
          for (geo::TileMesh& m : T.meshes) {
            if (m.mat != base) continue;
            auto& P = m.b.positions;
            for (size_t i = 0; i + 2 < P.size(); i += 3) if (P[i + 1] > cap && P[i + 1] <= top && wet(P[i], P[i + 2])) { hiMax = std::max(hiMax, P[i + 1] - cap); nCap++; P[i + 1] = cap; }
          }
          if (SEA_RING_SINK_LOG && nCap) std::fprintf(stderr, "[searing] %s: %ld vertices capped, highest %.2f m over the cap, %zu rows\n", key.c_str(), nCap, hiMax, rows.size());
        }
      }
      geo::lowwalls::lay(T.k, std::move(geo::bankedge::PIECES)); geo::bankedge::PIECES.clear();   // the bike slides along them (free_world.hpp)
      geo::conform::tile(T, *city);   // every layer cut finer where it leaves the ground the wheels and feet stand on (ground_conform.hpp)
      // merge per material, in the order the TS pushed them (the painted layers rely on draw order)
      struct Acc { std::string name; Kind kind; geo::MeshBuilder b; };
      std::map<std::string, Acc> acc; std::vector<std::string> order;
      for (const geo::TileMesh& m : T.meshes) {
        const Kind k = classify(m.name, m.mat);
        if (k.skip || m.b.indices.empty()) continue;
        const std::string akey = m.mat + "|" + k.tag;
        auto it = acc.find(akey);
        if (it == acc.end()) { it = acc.emplace(akey, Acc{m.name, k, {}}).first; order.push_back(akey); }
        append(it->second.b, m.b, k.lift);
      }
      for (const std::string& akey : order) {
        Acc& a = acc[akey];
        const std::string mat = akey.substr(0, akey.find('|'));
        Part p; p.name = a.name; p.mat = mat; p.tag = a.kind.tag; p.pri = a.kind.pri;
        p.d = pack(a.b, startsWith(mat, "cartoon") || mat == "courtGlass" || mat == "wires");
        if (std::getenv("GP_DEBUG")) UtilityFunctions::print(String("GP ") + String(key.c_str()) + " " + String(mat.c_str()) + " tris=" + String::num_int64((int64_t)a.b.indices.size() / 3) + (mat == "cartoonDeck" ? String(" box ") + bbox(a.b) : String()));
        out.parts.push_back(std::move(p));
        if (startsWith(mat, "road:")) need(out, "roads/" + roadSurface(mat), "/public/roads/" + roadSurface(mat) + ".png");
        else if (startsWith(mat, "facade:")) need(out, "walls/" + geo::wallPageOf("brutalist"), "/public/facades/walls/" + geo::wallPageOf("brutalist") + ".png");
        if (startsWith(mat, "cartoon")) need(out, "rock", "/public/rocks/textures/rock_grey_diff.jpg", true);
        a.b = geo::MeshBuilder();   // (packed: its doubles are four times the size)
      }
      if (geo::MeshBuilder ub = geo::underpass::lamps(*city, tx, tz, key); !ub.indices.empty()) { Part p; p.name = "underlamps:" + key; p.mat = "underLamp"; p.pri = 0; p.d = pack(ub, true); out.parts.push_back(std::move(p)); }   // the lamps of the underpasses, lit by day as well
      const auto holeCuts = geo::holecut::cutsIn(city->rules.holes, tx * TILE, tz * TILE, (tx + 1) * TILE, (tz + 1) * TILE);
      for (const auto& cut : holeCuts) { std::vector<double> ring; for (const auto& p : cut.ring) ring.insert(ring.end(), {p[0], p[1]}); out.groundRings.push_back(std::move(ring)); }   // (no tree or plant over a hole)
      // city.ts:2596 distantGround: the coarse ground under the tile's own (fills the holes the wall-face hiding leaves; ground_distant.h)
      if (distantWanted()) {
        std::vector<const geo::MeshBuilder*> drawn;  // (the ground the tile draws: the backing goes under all of it)
        for (const geo::TileMesh& gm : T.meshes) if (!gm.b.indices.empty() && (startsWith(gm.mat, "road:") || startsWith(gm.mat, "facade:brutalist:")) && !classify(gm.name, gm.mat).skip) drawn.push_back(&gm.b);
        geo::MeshBuilder db = distantTile(*city, tx, tz, TILE, &drawn);
        if (const auto bores = geo::borecut::around(city->boresSeen, tx * TILE, tz * TILE, TILE, *city->profile); !bores.empty()) geo::borecut::mesh(db, bores, -1e9);   // (it hung in the tubes)
        geo::holecut::mesh(db, holeCuts, nullptr);
        if (!db.indices.empty()) { Part p; p.name = "ground:distant:" + key; p.mat = "road:grass"; p.pri = PRI_DISTANT; p.d = pack(db, false); out.parts.push_back(std::move(p)); need(out, "roads/grass", "/public/roads/grass.png"); }
      }
      int gi = 0;
      for (InstGroup& g : insts) {
        Part p; p.name = "street_inst:" + key + ":" + std::to_string(gi++); p.mat = "cartoonStatic"; p.tag = "solid"; p.pri = 0;
        p.nv = (int64_t)g.tpl.vertexCount(); p.nt = (int64_t)g.tpl.indices.size() / 3; p.ninst = (int64_t)g.xf.size();
        if (std::getenv("GP_DEBUG")) UtilityFunctions::print(String("GPI ") + String(key.c_str()) + " nv=" + String::num_int64(p.nv) + " tris=" + String::num_int64(p.nt) + " n=" + String::num_int64(p.ninst));
        p.mesh = toMesh(pack(g.tpl, true), false);
        p.mm.instantiate(); p.mm->set_transform_format(MultiMesh::TRANSFORM_3D); p.mm->set_mesh(p.mesh); p.mm->set_instance_count((int32_t)g.xf.size());
        for (size_t i = 0; i < g.xf.size(); i++) p.mm->set_instance_transform((int32_t)i, g.xf[i]);
        out.parts.push_back(std::move(p));
        need(out, "rock", "/public/rocks/textures/rock_grey_diff.jpg", true);
      }
    } catch (const std::exception& e) { out.error = std::string("tile ") + key + ": " + e.what(); }
    // the landmarks that stand in this tile
    for (LM& m : lms) {
      if (!m.resolved) continue;
      try {
        if (!m.placed) {  // the owning tile: where the placement puts the model
          const auto hAt = [this](double x, double z) { return city->terrain->heightAt(x, z); };
          double ocx = 0, ocz = 0; lmk::owner(m.in, hAt, ocx, ocz);
          m.tx = (int)std::floor(ocx / TILE); m.tz = (int)std::floor(ocz / TILE); m.placed = true;
          { double hx, hy, hz, hr; if (lmk::host(m.in, hAt, hx, hy, hz, hr)) statues.host(m.name, hx, hy, hz, hr); }
        }
      } catch (const std::exception& e) { out.error += std::string(" landmark ") + m.name + ": " + e.what(); m.resolved = false; continue; }
      if (m.tx != tx || m.tz != tz) continue;
      if (m.ring) {  // drawn by its own job (lmJob): the tile plants its decks and plants
        out.decks.insert(out.decks.end(), m.decks.begin(), m.decks.end()); out.lmPlants.insert(out.lmPlants.end(), m.plants.begin(), m.plants.end());
        continue;
      }
      lmParts(m, tx, tz, out, false);
    }
    // GP_LAYERMS=1: one LAYERMS line per tile with each layer's share of the build (ms), for profiling the worker
    static const bool lmsOn = std::getenv("GP_LAYERMS") != nullptr;
    std::string lms; auto lt = t0;
    auto LMS = [&](const char* n) { if (!lmsOn) return; auto t = std::chrono::steady_clock::now(); char b[48]; std::snprintf(b, sizeof b, " %s=%.1f", n, std::chrono::duration<double, std::milli>(t - lt).count()); lms += b; lt = t; };
    LMS("base");
    try { layers.tile(key, tx, tz, out); } catch (const std::exception& e) { out.error += std::string(" layers ") + key + ": " + e.what(); }
    LMS("layers");
    try { extras.tile(key, tx, tz, out); } catch (const std::exception& e) { out.error += std::string(" extras ") + key + ": " + e.what(); }
    LMS("extras");
    try { boats.tile(key, tx, tz, out); } catch (const std::exception& e) { out.error += std::string(" boats ") + key + ": " + e.what(); }
    LMS("boats");
    try { arcades.tile(key, tx, tz, out); } catch (const std::exception& e) { out.error += std::string(" arcades ") + key + ": " + e.what(); }
    LMS("arcades");
    try { houses.tile(key, tx, tz, out); } catch (const std::exception& e) { out.error += std::string(" houses ") + key + ": " + e.what(); }
    LMS("houses");
    try { statues.tile(key, tx, tz, out); } catch (const std::exception& e) { out.error += std::string(" statues ") + key + ": " + e.what(); }
    LMS("statues");
    try { const size_t n0 = out.parts.size(); roadSigns.tile(key, tx, tz, out); if (out.parts.size() > n0) need(out, roadSigns.atlasKey(), roadSigns.atlasPath()); } catch (const std::exception& e) { out.error += std::string(" roadsigns ") + key + ": " + e.what(); }
    LMS("roadsigns");
    try { cemeteries.tile(key, tx, tz, out); } catch (const std::exception& e) { out.error += std::string(" cemeteries ") + key + ": " + e.what(); }
    LMS("cemeteries");
    try { overhead.tile(key, tx, tz, out); } catch (const std::exception& e) { out.error += std::string(" overhead ") + key + ": " + e.what(); }
    LMS("overhead");
    try { terraces.tile(key, tx, tz, out); } catch (const std::exception& e) { out.error += std::string(" terraces ") + key + ": " + e.what(); }
    LMS("terraces");
    try { people.tile(key, tx, tz, out); } catch (const std::exception& e) { out.error += std::string(" people ") + key + ": " + e.what(); }
    try { entertainers.tile(key, tx, tz, out); } catch (const std::exception& e) { out.error += std::string(" entertainers ") + key + ": " + e.what(); }
    LMS("entertainers");
    try { const size_t n0 = out.parts.size(); signs.tile(key, tx, tz, out); if (out.parts.size() > n0) need(out, SignsBuilder::atlasKey(), SignsBuilder::atlasPath()); for (size_t i = n0; i < out.parts.size(); i++) if (startsWith(out.parts[i].mat, "shopLm:")) { need(out, SignsBuilder::atlasKeyShop(), SignsBuilder::atlasPathShop()); need(out, SignsBuilder::atlasKeyNear(), SignsBuilder::atlasPathNear()); break; } } catch (const std::exception& e) { out.error += std::string(" signs ") + key + ": " + e.what(); }
    LMS("signs");
    try { const size_t n0 = out.parts.size(); quick.tile(key, out); for (size_t i = n0; i < out.parts.size(); i++) if (out.parts[i].mat == "metroSign") { need(out, "metrosign", "/runtime/assets/metrosign.png", true); break; } } catch (const std::exception& e) { out.error += std::string(" quickmarks ") + key + ": " + e.what(); }
    LMS("quickmarks");
    try { const size_t n0 = out.parts.size(); flagsB.tile(key, tx, tz, out); if (out.parts.size() > n0) need(out, FlagsBuilder::atlasKey(), FlagsBuilder::atlasPath(), true); } catch (const std::exception& e) { out.error += std::string(" flags ") + key + ": " + e.what(); }
    LMS("flags");
    for (auto& [n, mb] : pendingMurals) if (!mb.indices.empty()) {
      char id[24]; std::snprintf(id, sizeof id, "mural:%02d", n); Part p; p.name = std::string(id) + ":" + key; p.mat = id; p.tag = "solid"; p.pri = 0; p.d = pack(mb, true); out.parts.push_back(std::move(p));
      need(out, id, std::string("/public/murals/") + (id + 6) + ".webp");
    }
    pendingMurals.clear();
    if (!pendingIvy.indices.empty()) {  // city.ts:7043 `ivy:${k}`: cartoonMaterial('cartoonStatic', false), group building (the foliage surface in the vertex alpha)
      Part p; p.name = "ivy:" + key; p.mat = "cartoonStatic"; p.tag = "solid"; p.pri = 0; p.d = pack(pendingIvy, true);
      out.parts.push_back(std::move(p)); ivyTris += (long)pendingIvy.indices.size() / 3; ivyTiles++;
      pendingIvy = geo::MeshBuilder();
    }
    try { const size_t n0 = out.parts.size(); mosaicsB.tile(key, tx, tz, out);  /* (the atlas is loaded as painted: the TS uvs measure v from the canvas top, tested by pixel counts) */ if (out.parts.size() > n0) need(out, MosaicsBuilder::atlasKey(), MosaicsBuilder::atlasPath(), false); } catch (const std::exception& e) { out.error += std::string(" mosaics ") + key + ": " + e.what(); }
    LMS("mosaics");
    for (const Part& p : out.parts) if (startsWith(p.mat, "cartoon")) { need(out, "rock", "/public/rocks/textures/rock_grey_diff.jpg", true); break; }
    // the ArrayMesh is made here on the worker (the packed arrays are converted to the GPU vertex format at this call: ~100 ms for a dense tile)
    if (!meshesLater) meshParts(out);   // (else the caller does, on another thread)
    LMS("toMesh");
    if (lmsOn) std::fprintf(stderr, "LAYERMS %s%s\n", key.c_str(), lms.c_str());
    out.nParts = (long)out.parts.size();
    out.ms = (long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
  }
};

// ---- main thread: materials -----------------------------------------------------------------------------------------------------------
struct GroundMats {
  const Litter* litter = nullptr;
  geo::profile::Surface stones;   // the place's stones and lawns
  int64_t clockLast = -1000000;
  std::map<std::string, Ref<ShaderMaterial>> mats;
  std::map<std::string, Ref<Shader>> shaders;
  std::map<std::string, Ref<ImageTexture>> tex;
  Ref<ImageTexture> atlas;
  std::shared_ptr<LayersShared> L;  // set by the first layers part seen (get): frame() then runs the tunnels and the near grass

  void addImages(const std::vector<std::pair<std::string, Ref<Image>>>& v) {
    for (const auto& kv : v) if (kv.second.is_valid()) tex[kv.first] = ImageTexture::create_from_image(kv.second);
  }
  Ref<Shader> shaderFor(const std::string& inc, const std::string& defs, bool layer, bool blend, bool cullBack) {
    const std::string key = inc + "|" + defs + (layer ? "L" : "O") + (blend ? "B" : "") + (cullBack ? "C" : "");
    auto it = shaders.find(key);
    if (it != shaders.end()) return it->second;
    Ref<Shader> s; s.instantiate();
    // a painted road/areas layer is drawn nearer along its eye ray (config.mjs vertexPost LAYER_PULL; layerPullDefs): the TS's group depth clear (city.ts:1206)
    const std::string pull = layer && (inc == "road-material" || inc == "facade-material") ? layerPullDefs() : std::string();
    const std::string code = std::string("shader_type spatial;\nrender_mode unshaded, ") + (blend ? "blend_mix, " : "") + (cullBack ? "cull_back" : "cull_disabled") +
      ", depth_draw_" + (layer ? "never" : "opaque") + ", fog_disabled;\n" + pull + defs + "#include \"res://shaders/port/" + inc + ".gdshaderinc\"\n";
    s->set_code(String(code.c_str()));
    shaders[key] = s;
    return s;
  }
  /** a shader whose render_mode is given whole (the generated wrappers' lines, runtime/shaders/*.gdshader) */
  Ref<Shader> shaderRaw(const std::string& inc, const std::string& mode) {
    const std::string key = "raw:" + inc + "|" + mode;
    auto it = shaders.find(key);
    if (it != shaders.end()) return it->second;
    Ref<Shader> s; s.instantiate();
    s->set_code(String(("shader_type spatial;\nrender_mode " + mode + ";\n#include \"res://shaders/port/" + inc + ".gdshaderinc\"\n").c_str()));
    shaders[key] = s;
    return s;
  }
  static void look(const Ref<ShaderMaterial>& m) {  // DAYLIGHT (the TS frame), as city_port.cpp applyLook
    lk::apply(m);
    m->set_shader_parameter("eye", Vector3(0, 1e5f, 0));
    m->set_shader_parameter("camPos", Vector3(0, 1e5f, 0));
  }
  Ref<Texture2D> texOf(const std::string& k) { auto it = tex.find(k); return it == tex.end() ? Ref<Texture2D>() : Ref<Texture2D>(it->second); }

  // road-material.ts:944 roadMaterial(surface, variant) defines + uniforms (Mobile tier: ROAD_DETAIL 1)
  static std::string trailDefs(const std::string& s) {
    if (s == "asphalt") return "#define TRAIL 1\n#define TR_RAG 0.07\n#define TR_WORN 1.0\n#define TR_SMOOTH 0.0\n#define TR_PEBBLES 0.0\n#define TR_PEBBLE 0.05\n#define TR_LEAVES 0.05\n#define TR_RILLS 0.0\n#define TR_SHEEN 0.6\n";
    if (s == "dirt") return "#define TRAIL 2\n#define TR_RAG 0.36\n#define TR_WORN 0.86\n#define TR_SMOOTH 0.55\n#define TR_PEBBLES 0.12\n#define TR_PEBBLE 0.06\n#define TR_LEAVES 0.16\n#define TR_RILLS 0.35\n#define TR_SHEEN 0.06\n";
    if (s == "gravel") return "#define TRAIL 3\n#define TR_RAG 0.26\n#define TR_WORN 1.08\n#define TR_SMOOTH 0.45\n#define TR_PEBBLES 0.5\n#define TR_PEBBLE 0.045\n#define TR_LEAVES 0.08\n#define TR_RILLS 0.15\n#define TR_SHEEN 0.05\n";
    if (s == "sand") return "#define TRAIL 4\n#define TR_RAG 0.1\n#define TR_WORN 0.93\n#define TR_SMOOTH 0.5\n#define TR_PEBBLES 0.28\n#define TR_PEBBLE 0.035\n#define TR_LEAVES 0.06\n#define TR_RILLS 0.4\n#define TR_SHEEN 0.1\n";
    return "";
  }

  static std::string settsDef() { return "#define SETTS " + std::to_string(gq::cfg().setts) + "\n"; }
  std::function<Ref<ShaderMaterial>(const std::string&)> houses;   // the buildings' own material (ride_port.cpp facadeMat): the only one that has the shops' rooms
  Ref<ShaderMaterial> get(const Part& p) {
    if (p.mat == "facade:rooms" && houses) return houses("brutalist");
    if (p.mat == "goods") return Ref<ShaderMaterial>();   // (its own: goods_port.cpp)
    if (p.mat == "furniture") return Ref<ShaderMaterial>();   // (its own: furniture_port.cpp)
    if (p.special) { if (p.sh && !L) L = p.sh; if (p.special == 2) return Ref<ShaderMaterial>(); }
    const std::string ckey = p.mat + "|" + p.tag + (steelBridge(p.name) ? "|steel" : p.name == "landmark_monceauBridge" ? "|deck" : "");
    auto it = mats.find(ckey);
    if (it != mats.end()) return it->second;
    const Kind k = classify(p.name, p.mat);
    Ref<ShaderMaterial> m; m.instantiate();
    if (startsWith(p.mat, "road:")) {
      const std::string surface = roadSurface(p.mat);
      const size_t c = p.mat.find(':', 5);
      const std::string variant = c == std::string::npos ? "" : p.mat.substr(c + 1);
      std::string defs;
      const bool carriage = variant == "layer:carriage", trail = variant == "layer:trail";
      const bool look_ = trail && !trailDefs(surface).empty();
      if (trail) defs += trailDefs(surface);
      if (variant == "layer:corridor") defs += stones.pavement == "granite" ? "#define PAVE 2\n" : "#define PAVE 1\n";
      if (carriage) defs += stones.kerb == "granite" ? "#define KERB 2\n" : "#define KERB 1\n";
      if (surface == "asphalt" && carriage) defs += gq::cfg().mobile ? "#define ASPHALT 1\n" : "#define ASPHALT 1\n#define ROAD_DETAIL 2\n";
      if (variant == "layer:corridor") defs += settsDef() + (gq::cfg().mobile ? "" : "#define ROAD_DETAIL 2\n");
      const bool square_ = variant.rfind("layer:square-", 0) == 0;
      if (surface == "cobblestone" && variant != "layer:corridor") defs += "#define COBBLE 1\n" + settsDef();
      if (surface == "brick" && (variant.empty() || carriage || square_ || trail)) defs += "#define COBBLE 1\n#define ST_KIND 6\n" + settsDef();
      // road-material.ts:939 GRASS_DETAIL / GRASS_GROUND: the base ground (surface grass, no variant; the distant ground's too) is grass-glsl.ts unkempt grass
      const int gd = gq::cfg().grass;
      const bool grassGround = surface == "grass" && variant.empty() && gd > 0;
      defs += "#define GRASS_DETAIL " + std::to_string(gd) + "\n";
      if (grassGround) defs += stones.grass == "lush" ? "#define GRASS_GROUND 1\n#define COURTS 1\n" : "#define GRASS_GROUND 1\n#define COURTS 2\n";
      const int ltSite = Litter::roadSite(surface, variant); if (litter) { defs += litter->defines(ltSite, false); litter->bind(m, ltSite, false); }
      m->set_shader(shaderFor("road-material", defs, k.layer, false, false));
      m->set_shader_parameter("surfaceTex", texOf("roads/" + surface));
      m->set_shader_parameter("pageMetres", 6.0f);
      const bool marked = (surface == "asphalt" || surface == "concrete") && !look_;
      m->set_shader_parameter("marked", marked ? 1.0f : 0.0f);
      m->set_shader_parameter("lanes", (carriage || (variant.empty() && marked)) ? 1.0f : 0.0f);
      m->set_shader_parameter("cliff", ((surface == "grass" || surface == "dirt" || surface == "sand") && variant.empty()) ? (stones.grass == "lush" ? 1.0f : 2.0f) : 0.0f);
      m->set_shader_parameter("wetness", (float)lk::state().WETNESS);   // facade-material.ts:1002
      look(m);
    } else if (startsWith(p.mat, "facade:")) {
      const bool ground = p.mat == "facade:brutalist:ground";
      // facade-material.ts:1100 GRASS_DETAIL, GRASS_AREAS (the "ground" variant: the areas' lawns by the type in the colour alpha's fraction)
      const int gd = gq::cfg().grass;
      const std::string gdef = "#define GRASS_DETAIL " + std::to_string(gd) + "\n";
      const int ltSite = ground ? -1 : 2; const std::string lt = litter ? litter->defines(ltSite, false) : "#define LITTER_SITE " + std::to_string(ltSite) + "\n"; if (litter) litter->bind(m, ltSite, false);
      m->set_shader(shaderFor("facade-material", ground ? gdef + (gd > 0 ? "#define GRASS_AREAS 1\n" : "") + "#define PLAZA_AREAS 1\n" + settsDef() + lt : gdef + lt, k.layer, false, false));
      m->set_shader_parameter("wallTex", texOf("walls/" + geo::wallPageOf("brutalist")));
      if (atlas.is_valid()) m->set_shader_parameter("atlasTex", atlas);
      m->set_shader_parameter("stoneKind", 0.0f); m->set_shader_parameter("pageCourses", 0.0f);
      m->set_shader_parameter("glassMix", Vector4(0.1f, 0.05f, 0.35f, 0.1f)); m->set_shader_parameter("glassCoat", 0.3f);  // GLASS_LOOKS.brutalist
      m->set_shader_parameter("flatGround", ground ? 1.0f : 0.0f);
      m->set_shader_parameter("weathering", 1.0f);
      look(m);
    } else if (p.mat == "water") {
      // (tag "sea": city.ts:1276 distantSea's plane, the same material but writing depth, so the sky dome does not paint over it past the tiles)
      m->set_shader(p.tag == "sea" ? shaderRaw("water-material", "unshaded, blend_mix, cull_disabled, depth_draw_always, fog_disabled") : shaderFor("water-material", "", true, true, false));
      m->set_shader_parameter("time", 0.0f);
      look(m);
    } else if (p.mat == "rockFace") {  // cliffs.ts: rock-material.ts (triplanar photographed rock; plain COLOR = the builder's tint)
      m->set_shader(shaderFor("rock-material", "", false, false, true));
      m->set_shader_parameter("greyTex", texOf("rockGrey")); m->set_shader_parameter("crackedTex", texOf("rockCracked")); m->set_shader_parameter("darkTex", texOf("rockDark"));
      look(m);
    } else if (p.mat == "beachSurf" || p.mat == "rockSpray") {  // beach-surf.ts:338 shaded(): alpha, no depth writes, both faces; time + light per frame
      m->set_shader(shaderRaw(p.mat == "beachSurf" ? "beach-surf" : "rock-spray", "unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled"));
      look(m);  // (fogColour / fogDensity: DAYLIGHT)
      m->set_shader_parameter("light", (float)(1 - 0.72 * lk::state().NIGHT)); m->set_shader_parameter("time", 0.0f);
    } else if (p.mat == "fountain") {  // fountains.ts: kind / shimmer in CUSTOM0; the TS hard-codes its fog (fountains.ts:75)
      m->set_shader(shaderRaw("fountains", "unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled"));
      m->set_shader_parameter("fogColour", Vector3(0.78f, 0.83f, 0.88f)); m->set_shader_parameter("fogDensity", 0.0009f); m->set_shader_parameter("time", 0.0f);
    } else if (p.mat == "waterFlow" || p.mat == "waterPool" || p.mat == "waterSplash") {  // water.ts: the pool writes depth (things stand in it), the moving water does not
      const bool pool = p.mat == "waterPool";
      m->set_shader(shaderRaw(p.mat == "waterFlow" ? "water-flow" : pool ? "water-pool" : "water-splash", std::string("unshaded, blend_mix, cull_disabled, depth_draw_") + (pool ? "always" : "never") + ", fog_disabled"));
      look(m);
      m->set_shader_parameter("skyTop", lk::v3(lk::state().d.zenith)); m->set_shader_parameter("skyLow", lk::v3(lk::state().d.horizon));
      m->set_shader_parameter("light", 1.0f); m->set_shader_parameter("time", 0.0f); m->set_shader_parameter("cameraPosition", Vector3(0, 1e5f, 0));
    } else if (startsWith(p.mat, "affiche:")) {
      const double N = lk::state().NIGHT; const bool lit = p.mat == "affiche:lit"; m->set_shader(shaderRaw("affiches-port", "unshaded, cull_disabled, depth_draw_opaque, fog_disabled")); m->set_shader_parameter("page", texOf(p.mat == "affiche:kiosk" ? "kiosk" : "affiches")); m->set_shader_parameter("litBox", lit ? 1.0f : p.mat == "affiche:kiosk" ? (float)affiches::KIOSK_LIT : 0.0f);
      m->set_shader_parameter("glow", (float)(lit ? affiches::LIT_DAY + (affiches::LIT_NIGHT - affiches::LIT_DAY) * N : affiches::PAPER_DAY + (affiches::PAPER_NIGHT - affiches::PAPER_DAY) * N)); look(m);
    } else if (startsWith(p.mat, "mural:")) {
      m->set_shader(shaderRaw("mural", "unshaded, cull_back, depth_draw_opaque, fog_disabled")); m->set_shader_parameter("page", texOf(p.mat)); look(m);
    } else if (p.mat == "mosaics") {  // street-mosaics.ts mosaicTile: the atlas, unlit, alpha-cut, both faces, nudged toward the eye (shaders/street-mosaics.gdshaderinc BJS_ZBIAS)
      m->set_shader(shaderRaw("street-mosaics", "unshaded, cull_disabled, depth_draw_opaque, fog_disabled"));
      m->set_shader_parameter("tiles", texOf(MosaicsBuilder::atlasKey()));
      look(m);
    } else if (p.mat == "flags") {  // flags.ts flagMaterial: the atlas, unlit, both faces; a gust sway in the vertex shader (shaders/flags-port.gdshaderinc, flags_port.cpp)
      m->set_shader(shaderRaw("flags-port", "unshaded, cull_disabled, depth_draw_opaque, fog_disabled"));
      m->set_shader_parameter("atlas", texOf(FlagsBuilder::atlasKey()));
      look(m);
    } else if (p.mat == "letters3d") {  // the large name signs: letters_port.cpp, geo/letter_signs.hpp
      m->set_shader(shaderRaw("letters-port", "unshaded, cull_disabled, depth_draw_opaque, fog_disabled")); m->set_shader_parameter("time", 0.0f); look(m);
    } else if (p.mat == "clockHands") {  // clocks.ts Clocks.update: the hands turn about their dial's axis (shaders/clock-hands-port.gdshaderinc); frame() sets the angles
      m->set_shader(shaderRaw("clock-hands-port", "unshaded, cull_disabled, depth_draw_opaque, fog_disabled"));
      look(m);
    } else if (p.mat == "metroSign") {  // metrosigns.ts signMaterial: the lettered pill (runtime/tools/metrosign-atlas.mjs), unlit, both faces (shaders/metrosign-port.gdshaderinc)
      m->set_shader(shaderRaw("metrosign-port", "unshaded, cull_disabled, depth_draw_opaque, fog_disabled"));
      m->set_shader_parameter("sign", texOf("metrosign"));
      look(m);
    } else if (startsWith(p.mat, "roadSign:")) {  // road-signs.ts: the catalogue's face atlas, alpha-tested, shaded by facing (shaders/road-signs.gdshader)
      m->set_shader(shaderRaw("road-signs", "unshaded, cull_back, depth_draw_opaque, fog_disabled"));
      m->set_shader_parameter("faces", texOf(p.mat));
      look(m);
    } else if (startsWith(p.mat, "lmSign:")) {  // a landmark's signs (landmarks.ts raiseSigns): the signs material on the landmark glyph page, panels and cut-out lettering (geo/landmark_signs.hpp)
      const bool cull = p.mat.back() == 'c';
      m->set_shader(shaderRaw("signs-port", std::string("unshaded, ") + (cull ? "cull_back" : "cull_disabled") + ", depth_draw_opaque, fog_disabled"));
      m->set_shader_parameter("glyphs", texOf(SignsBuilder::atlasKeyLm()));
      m->set_shader_parameter("ink", Vector3(1, 1, 1));
      m->set_shader_parameter("range", (float)gq::cfg().signRange);
      { const size_t c = p.mat.find(':', 7); if (c != std::string::npos) m->set_shader_parameter("cut", (float)std::atof(p.mat.c_str() + c + 1)); }  // "lmSign:<c|n>:<cut m>" landmarks.ts signCut
      look(m);
    } else if (startsWith(p.mat, "shopLm:")) {  // the drawn shopfronts' signs (geo/shop_signs.hpp): the same shader on the landmarks' glyph page, which has more letterings
      m->set_shader(shaderRaw("signs-port", "unshaded, cull_back, depth_draw_opaque, fog_disabled"));
      m->set_shader_parameter("glyphs", texOf(SignsBuilder::atlasKeyShop())); m->set_shader_parameter("near", texOf(SignsBuilder::atlasKeyNear())); m->set_shader_parameter("sdf", 10.0f); m->set_shader_parameter("ink", Vector3(1, 1, 1)); m->set_shader_parameter("range", (float)gq::cfg().signRange);
      look(m);
    } else if (startsWith(p.mat, "shopSign:")) {  // signs.ts: the board's tint and the lettering's ink (shaders/port/signs-port.gdshaderinc; signs_port.cpp)
      const bool cull = p.mat.back() == 'c';
      m->set_shader(shaderRaw("signs-port", std::string("unshaded, ") + (cull ? "cull_back" : "cull_disabled") + ", depth_draw_opaque, fog_disabled"));
      m->set_shader_parameter("glyphs", texOf(SignsBuilder::atlasKey()));
      float ir = 1, ig = 1, ib = 1; std::sscanf(p.mat.c_str() + 9, "%f,%f,%f", &ir, &ig, &ib);
      m->set_shader_parameter("ink", Vector3(ir, ig, ib));
      m->set_shader_parameter("range", (float)gq::cfg().signRange);
      look(m);
    } else if (p.mat == "courtGlass") {  // city.ts:172 courtGlassMaterial: white vertex colours at alpha 0.32, double sided (daytime: unshaded)
      Ref<Shader> sh; sh.instantiate();
      sh->set_code("shader_type spatial;\nrender_mode unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled;\n#define TRACED_DONE 1\nvarying vec3 tW; void vertex() { tW = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz * vec3(1.0, 1.0, -1.0); }\nvoid fragment() { vec3 fn = normalize(cross(dFdy(tW), dFdx(tW))), v = normalize(tr_eye - tW); if (dot(fn, v) < 0.0) fn = -fn; float F = 0.05 + 0.95 * pow(1.0 - max(dot(fn, v), 0.0), 5.0); ALBEDO = tr_air(mix(tr_ambient(tW, fn) * 0.6, tr_mirror(tW + fn * 0.1, reflect(-v, fn)), F / max(F, 0.14)), tW); ALPHA = max(F, 0.14); }\n");
      m->set_shader(sh);
    } else if (p.mat == "underLamp") {
      m->set_shader(shaderRaw("under-lamp-port", "unshaded, cull_back, fog_disabled"));
    } else if (p.mat == "tunnelUnlit") {  // the inside of a tunnel's tube lights itself (shaders/tunnel-port.gdshaderinc); the tag: where its lamps hang
      m->set_shader(shaderRaw("tunnel-port", "unshaded, cull_back, fog_disabled"));
      float a = 4, b = 4, h = 1.3f, w = 0, half = 0; std::sscanf(p.tag.c_str(), "%f,%f,%f,%f,%f", &a, &b, &h, &w, &half); m->set_shader_parameter("tunHalf", geo::tunnels::SEEP > 0.5 ? half : 0.0f); m->set_shader_parameter("tunLamps", Vector4(a, b, h, w));
    } else if (p.mat == "wires") {  // geo/wires.hpp
      m->set_shader(shaderRaw("wires", "unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled")); look(m);
    } else if (p.mat == "nightBulb") {  // geo/night_lights.hpp: additive at night, pale glass by day
      m->set_shader(p.tag == "day" ? shaderRaw("night-bulb-day", "unshaded, blend_mix, cull_disabled, depth_draw_never, fog_disabled") : shaderRaw("night-bulb", "unshaded, blend_add, cull_disabled, depth_draw_never, fog_disabled")); look(m); m->set_shader_parameter("night", (float)lk::state().NIGHT); m->set_shader_parameter("fogDensity", (float)lk::state().d.fogDensity);
    } else if (p.mat == "pathMoon") {
      m->set_shader(shaderRaw("path-moon", "unshaded, blend_mul, cull_disabled, depth_draw_never, fog_disabled")); look(m); m->set_shader_parameter("night", (float)lk::state().NIGHT);
    } else if (p.mat == "lampGlow") {  // render/lamp-glow.ts material(): additive, no depth write
      lamps::material(m);
    } else if (p.mat == "cartoonInst") {  // cemeteries.ts: cartoonMaterial (instanced): INSTANCE_CUSTOM is instColor (recolour where the vertex alpha is 1)
      m->set_shader(shaderFor("cartoon-material", "", false, false, true)); m->set_shader_parameter("tomb", 1.0f);
      m->set_shader_parameter("stone", 0.0f); m->set_shader_parameter("flood", 0.0f); m->set_shader_parameter("marine", 0.0f);
      m->set_shader_parameter("rockTex", texOf("rock"));
      look(m);
    } else if (p.tag == "paint") {  // the marks on the street: they wear off, and lie on the setts (shaders/road-paint.gdshaderinc)
      m->set_shader(shaderFor("road-paint", layerPullDefs() + settsDef(), true, true, false)); m->set_shader_parameter("wetness", (float)lk::state().WETNESS); look(m);
    } else {  // cartoonStatic / cartoonDeck / cartoonLandmark / cartoonLandmarkPlain / cartoonBridge / cartoonQuay / cartoonTunnelFace
      const bool lm = p.mat == "cartoonLandmark" || p.mat == "cartoonLandmarkPlain" || p.mat == "cartoonBridge";
      m->set_shader(shaderFor("cartoon-material-static", "", k.layer, false, p.mat != "cartoonDeck"));  // the decks are double sided (city.ts:6396)
      m->set_shader_parameter("deckLook", steelBridge(p.name) ? 2.0f : p.mat == "cartoonDeck" || p.mat == "cartoonBridge" || p.name == "landmark_monceauBridge" ? 1.0f : 0.0f);
      m->set_shader_parameter("stone", (p.mat == "cartoonLandmark" || p.mat == "cartoonBridge" || p.mat == "cartoonQuay") ? 1.0f : 0.0f);
      m->set_shader_parameter("flood", lm ? 1.0f : 0.0f);
      m->set_shader_parameter("marine", p.mat == "cartoonBoat" ? 1.0f : 0.0f);
      m->set_shader_parameter("rockTex", texOf("rock"));
      look(m);
    }
    m->set_render_priority(p.pri);
    mats[ckey] = m;
    return m;
  }
  /** per frame: the camera in the TS frame (z negated) and the clock */
  void frame(const Vector3& ts, double seconds) {
    const auto pf0 = std::chrono::steady_clock::now();
    if (L) layersFrame(*L, ts, seconds);
    const auto pf1 = std::chrono::steady_clock::now();
    struct PfEnd { std::chrono::steady_clock::time_point a, b; size_t n; ~PfEnd() { if (!geo::profOn()) return; const auto c = std::chrono::steady_clock::now(); const double t = std::chrono::duration<double, std::milli>(c - a).count(); if (t > 5) std::fprintf(stderr, "GP_PROFILE gmats layersFrame=%.1f mats=%.1f (%zu)\n", std::chrono::duration<double, std::milli>(b - a).count(), std::chrono::duration<double, std::milli>(c - b).count(), n); } } pfEnd{pf0, pf1, mats.size()};
    for (auto& kv : mats) {
      kv.second->set_shader_parameter("camPos", ts); kv.second->set_shader_parameter("eye", ts);
      if (startsWith(kv.first, "clockHands|")) {  // clocks.ts update(): once a second, in the region's own time zone (the part's tag)
        using namespace std::chrono;
        const int64_t ms = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
        if (ms - clockLast >= 1000) { clockLast = ms; const geo::clocks::Angles a = geo::clocks::handAngles(geo::clocks::clockTime(ms, kv.first.substr(11))); kv.second->set_shader_parameter("angles", Vector2((float)a.hour, (float)a.minute)); }
      } else if (kv.first == "water|" || kv.first == "water|sea") { kv.second->set_shader_parameter("time", (float)seconds); kv.second->set_shader_parameter("waterKind", Vector2(cityport::WATER_BAY.load(), cityport::WATER_TOP.load())); }
      else if (startsWith(kv.first, "beachSurf|") || startsWith(kv.first, "rockSpray|")) {  // beach-surf.ts:349 (the TS clock is performance.now() / 1000; GP_SURF_TIME = window.__surfTime)
        static const char* fixed = std::getenv("GP_SURF_TIME");
        kv.second->set_shader_parameter("time", fixed && *fixed ? (float)std::atof(fixed) : (float)std::fmod(seconds, 3600.0));
        kv.second->set_shader_parameter("light", (float)(1 - 0.72 * lk::state().NIGHT));
      }
      else if (startsWith(kv.first, "road:grass|") || startsWith(kv.first, "facade:brutalist:ground|")) kv.second->set_shader_parameter("grassTime", (float)std::fmod(seconds, 3600.0));  // grass-glsl.ts:110 bindGrass (wrapped hourly)
      else if (startsWith(kv.first, "letters3d|")) kv.second->set_shader_parameter("time", (float)std::fmod(seconds, 3600.0));
      else if (startsWith(kv.first, "fountain|")) kv.second->set_shader_parameter("time", (float)std::fmod(seconds, 3600.0));  // (the TS clock is performance.now() / 1000)
      else if (startsWith(kv.first, "water") ) {  // water.ts material(): time and light per frame; the pool's Fresnel needs the camera
        kv.second->set_shader_parameter("time", (float)std::fmod(seconds, 3600.0));
        kv.second->set_shader_parameter("light", (float)(1 - 0.7 * lk::state().NIGHT));
        kv.second->set_shader_parameter("cameraPosition", ts);
      }
    }
  }
};

/** the node that draws a part: a MeshInstance3D, or a MultiMeshInstance3D for an instanced model */
inline Node3D* makeNode(const Part& pt, const Ref<ShaderMaterial>& mat, const String& name) {
  if (pt.special == 2) return layersNode(pt, name);  // the grass mask's holder: no mesh, ties the tile's raster to the tile's lifetime
  if (pt.mat == "furniture") return furn::node(pt.mm, pt.pri, name);
  if (pt.mat == "goods") return goods::node(pt.mm, pt.pri, name);
  if (pt.mm.is_valid()) {
    MultiMeshInstance3D* mi = memnew(MultiMeshInstance3D);
    mi->set_name(name); mi->set_multimesh(pt.mm); mi->set_material_override(mat);
    if (pt.mat == "cartoonInst" && gq::cfg().cemeteryRange > 0) mi->set_visibility_range_end((float)gq::cfg().cemeteryRange);  // cemeteries.ts: NEAR/FAR streaming, here a range
    return mi;
  }
  pt.mesh->surface_set_material(0, mat);
  if (!pt.rotor.empty()) { RotorSpin* rs = memnew(RotorSpin); rs->set_name(name); rs->set_mesh(pt.mesh); rs->setup(pt.rotor); return rs; }  // rotors.ts: a landmark's turning part
  MeshInstance3D* mi = memnew(MeshInstance3D);
  mi->set_name(name); mi->set_mesh(pt.mesh); if (pt.box.has_surface()) mi->set_custom_aabb(pt.box); if (pt.r0 > 0) mi->set_visibility_range_begin(pt.r0); if (pt.r1 > 0) mi->set_visibility_range_end(pt.r1);
  if (startsWith(pt.name, "arcades:fine:")) mi->set_visibility_range_end((float)gq::cfg().galleryRange);
  if (startsWith(pt.name, "nl:")) { mi->add_to_group("night_lights"); mi->set_visible(gq::cfg().nightLights); }
  if (startsWith(pt.name, "ivy:") && gq::cfg().ivyRange > 0) mi->set_visibility_range_end((float)gq::cfg().ivyRange);  // building-ivy.ts: mobile draws the ivy of the walls near only
  if (pt.mat == "shadow" || pt.mat == "shadowSoft" || pt.mat == "shadowLeaf") { mi->add_to_group("gp_tun_hide"); mi->set_visible(false)  /* traced: the sun casts real shadows */; }  // tunnels.ts:265: no ground shadow decals while inside a bore
  if (pt.special == 1) layersRegister(pt, mi);  // a tunnel mesh: the visibility state machine toggles it
  return mi;
}

// city.ts:2597 distantSea (:1276): one flat plane at the sea's level less 0.3 m in the water material, under the tiles' own water, owned by the city
// (not a tile): the land hides it by depth, and wherever the ground is under the sea (the bed the bake flattened, the coarse backing offshore) the sea
// shows. Main thread; nullptr with no sea (the index's sea, CityData derives it from datumMsl) or no coarse grid. GP_HIDE=ground:sea / GP_NOSEA=1 hide it.
inline std::optional<Part> distantSeaPart(const geo::CityData& cd) {
  if (const char* e = std::getenv("GP_NOSEA"); e && *e && std::string(e) != "0") return std::nullopt;
  if (cd.index["sea"].type != geo::Json::Num || !cd.terrain || !cd.terrain->coarse()) return std::nullopt;
  const auto sp = geo::distantSea(std::optional<geo::PackedTerrain>(*cd.terrain->coarse()), cd.index["sea"].n);
  if (!sp) return std::nullopt;
  geo::MeshBuilder sm; sm.positions = sp->pos; sm.normals = sp->nrm; sm.indices.assign(sp->idx.begin(), sp->idx.end());
  sm.uvs.assign(sm.vertexCount() * 2, 0.0); sm.colors.assign(sm.vertexCount() * 4, 1.0);
  // (the TS: the water material, GROUP.base, drawn with the distant ground.) Port: its own material, tag "sea" (GroundMats::get), which WRITES depth:
  // the sky dome draws over whatever has not, and past the tiles nothing else has; drawn just before the tiles' own water (PRI_WATER - 1)
  Part p; p.name = "ground:sea"; p.mat = "water"; p.tag = "sea"; p.pri = PRI_WATER - 1;
  p.d = pack(sm, false); p.nv = p.d.P.size(); p.nt = p.d.I.size() / 3; p.mesh = toMesh(p.d, false); p.d = PackedMesh();
  if (std::getenv("GP_DEBUG")) UtilityFunctions::print(String("GP sea plane y=") + String::num(sp->pos[1]) + " quads=" + String::num_int64(p.nt / 2) + " x0=" + String::num(sp->pos[0]) + " z0=" + String::num(sp->pos[2]));
  return p;
}
inline Node3D* distantSeaNode(const geo::CityData& cd, GroundMats& gm) {
  auto p = distantSeaPart(cd);
  if (!p) return nullptr;
  Node3D* n = makeNode(*p, gm.get(*p), "ground_sea");
  if (const char* h = std::getenv("GP_HIDE"); h && std::string(h).find("ground:sea") != std::string::npos) n->hide();
  return n;
}

}  // namespace gp
