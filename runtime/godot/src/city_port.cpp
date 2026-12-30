#include "look_port.h"
#include "city_port.h"
#include "shadows_port.h"
#include "viewport_aa.h"
#include <godot_cpp/classes/time.hpp>

#include <algorithm>
#include <chrono>
#include <map>
#include <set>

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/image.hpp>
#include "tex_compress.h"
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

// geo: header-only, Godot-free (runtime/geo). city_buildings.hpp is the building call site of render/city.ts (buildSteps' 'buildings' loop).
#include "city_buildings.hpp"
#include "city_data.hpp"
#include "tile_full.hpp"
#include "veg_port.h"

using namespace godot;
using namespace geo;

// TODO(city.ts): the real city adds, around those buildings: street furniture, awnings from the street index, the level plans' surfaces,
//   bridges, trees. city_buildings.hpp lists what its own call site leaves out (ivy, label signs, coverEdges/decksNear, landmark claims,
//   render/prepare.ts tilePreparer's restyles).
// TODO(city.ts): the ground here is a plain 4 m grid of Terrain.heightAt per tile; the real ground pass (road/grass/area shaders,
//   cuts for streets, water) is city.ts and is not ported.
// TODO(mobile): the atlas and wall pages are loaded as plain PNGs with mipmaps; ship them as ETC2/ASTC (public/facades/*.ktx2 exist) for size and bandwidth.

namespace godot {

struct CityPort::Result {
  struct TileOut { int tx = 0, tz = 0; Ref<ArrayMesh> ground; std::vector<std::pair<std::string, Ref<ArrayMesh>>> styles; gp::TileGround extra; vp::VegTile veg; };
  std::vector<TileOut> tiles;
  long nInst = 0, nTiles = 0, nBuildings = 0, nFailed = 0, verts = 0, tris = 0, ms = 0;
  double minX = 1e30, maxX = -1e30, minZ = 1e30, maxZ = -1e30, sumY = 0; long nY = 0;
  std::string error;
  Ref<Image> atlasImage;
  std::map<std::string, Ref<Image>> pageImages;  // wall pages (walls/<page>.png) by page name
  std::set<std::string> styleIds;
  long groundMs = 0, nParts = 0, nLandmarks = 0, vegTrees = 0, vegPalms = 0, vegPlants = 0, vegInst = 0, vegGroups = 0, vegGlbBytes = 0, vegTexBytes = 0, vegGlbs = 0;
  geo::profile::Surface stones;
};

// The root flip F = diag(1,1,-1) of runtime/shaders/README.md: the facade shader reads TS-frame positions and normals (world = F * MODEL_MATRIX),
// so the meshes keep the TS frame and the CityPort node carries the flip. Godot reverses its culling for a mirrored instance, so the builder's
// winding (front = clockwise by the numbers, which is Godot's front face too) stays as it is.
// With `flipData` (the simple fallback shader, which knows nothing of the TS frame) the flip is baked into the data instead: z is negated and
// each triangle's last two indices swapped.
static Ref<ArrayMesh> toArrayMesh(const MeshBuilder& m, bool flipData) {
  const int64_t n = (int64_t)m.vertexCount();
  PackedVector3Array P, N; PackedVector2Array U, U2; PackedFloat32Array C; PackedInt32Array I;
  P.resize(n); N.resize(n); U.resize(n); C.resize(n * 4); I.resize((int64_t)m.indices.size());
  const bool hasU2 = m.uvs2.size() == (size_t)n * 2;
  if (hasU2) U2.resize(n);
  const float zs = flipData ? -1.f : 1.f;
  Vector3* p = P.ptrw(); Vector3* nn = N.ptrw(); Vector2* u = U.ptrw(); float* c = C.ptrw();
  for (int64_t i = 0; i < n; i++) {
    p[i] = Vector3((float)m.positions[i * 3], (float)m.positions[i * 3 + 1], zs * (float)m.positions[i * 3 + 2]);
    nn[i] = Vector3((float)m.normals[i * 3], (float)m.normals[i * 3 + 1], zs * (float)m.normals[i * 3 + 2]);
    u[i] = Vector2((float)m.uvs[i * 2], (float)m.uvs[i * 2 + 1]);
    for (int k = 0; k < 4; k++) c[i * 4 + k] = (float)m.colors[i * 4 + k];
  }
  if (hasU2) { Vector2* u2 = U2.ptrw(); for (int64_t i = 0; i < n; i++) u2[i] = Vector2((float)m.uvs2[i * 2], (float)m.uvs2[i * 2 + 1]); }
  int32_t* ix = I.ptrw();
  for (size_t i = 0; i + 2 < m.indices.size(); i += 3) {
    ix[i] = (int32_t)m.indices[i];
    ix[i + 1] = (int32_t)m.indices[flipData ? i + 2 : i + 1];
    ix[i + 2] = (int32_t)m.indices[flipData ? i + 1 : i + 2];
  }
  Array arr; arr.resize(Mesh::ARRAY_MAX);
  arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_TEX_UV] = U;
  if (hasU2) arr[Mesh::ARRAY_TEX_UV2] = U2;
  arr[Mesh::ARRAY_CUSTOM0] = C; arr[Mesh::ARRAY_INDEX] = I;
  // the vertex alpha carries the surface kind (up to ~24) and glass/grass codes: COLOR would clamp it to 8 bits, so it rides in CUSTOM0 as float4
  const uint64_t flags = (uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT;
  Ref<ArrayMesh> am; am.instantiate();
  am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr, Array(), Dictionary(), flags);
  return am;
}

CityPort::CityPort() {}
CityPort::~CityPort() {
  if (task >= 0) WorkerThreadPool::get_singleton()->wait_for_task_completion(task);
}

void CityPort::_bind_methods() {
  ClassDB::bind_method(D_METHOD("set_repo_root", "v"), &CityPort::set_repo_root);
  ClassDB::bind_method(D_METHOD("get_repo_root"), &CityPort::get_repo_root);
  ClassDB::bind_method(D_METHOD("set_city", "v"), &CityPort::set_city);
  ClassDB::bind_method(D_METHOD("get_city"), &CityPort::get_city);
  ClassDB::bind_method(D_METHOD("set_tx", "v"), &CityPort::set_tx);
  ClassDB::bind_method(D_METHOD("get_tx"), &CityPort::get_tx);
  ClassDB::bind_method(D_METHOD("set_tz", "v"), &CityPort::set_tz);
  ClassDB::bind_method(D_METHOD("get_tz"), &CityPort::get_tz);
  ClassDB::bind_method(D_METHOD("set_radius", "v"), &CityPort::set_radius);
  ClassDB::bind_method(D_METHOD("get_radius"), &CityPort::get_radius);
  ClassDB::bind_method(D_METHOD("set_simple_shader", "v"), &CityPort::set_simple_shader);
  ClassDB::bind_method(D_METHOD("get_simple_shader"), &CityPort::get_simple_shader);
  ClassDB::bind_method(D_METHOD("set_debug_mode", "v"), &CityPort::set_debug_mode);
  ClassDB::bind_method(D_METHOD("get_debug_mode"), &CityPort::get_debug_mode);
  ClassDB::bind_method(D_METHOD("set_landmarks", "v"), &CityPort::set_landmarks);
  ClassDB::bind_method(D_METHOD("get_landmarks"), &CityPort::get_landmarks);
  ClassDB::bind_method(D_METHOD("build"), &CityPort::build);
  ClassDB::bind_method(D_METHOD("get_stats"), &CityPort::get_stats);
  ClassDB::bind_method(D_METHOD("get_centre"), &CityPort::get_centre);
  ClassDB::bind_method(D_METHOD("_job"), &CityPort::_job);
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "repo_root", PROPERTY_HINT_GLOBAL_DIR), "set_repo_root", "get_repo_root");
  ADD_PROPERTY(PropertyInfo(Variant::STRING, "city"), "set_city", "get_city");
  ADD_PROPERTY(PropertyInfo(Variant::INT, "tx"), "set_tx", "get_tx");
  ADD_PROPERTY(PropertyInfo(Variant::INT, "tz"), "set_tz", "get_tz");
  ADD_PROPERTY(PropertyInfo(Variant::INT, "radius"), "set_radius", "get_radius");
  ADD_PROPERTY(PropertyInfo(Variant::BOOL, "simple_shader"), "set_simple_shader", "get_simple_shader");
  ADD_PROPERTY(PropertyInfo(Variant::INT, "debug_mode"), "set_debug_mode", "get_debug_mode");
  ADD_PROPERTY(PropertyInfo(Variant::BOOL, "landmarks"), "set_landmarks", "get_landmarks");
  ADD_SIGNAL(MethodInfo("built"));
}

void CityPort::build() {
  if (task >= 0) return;
  result.reset(new Result());
  done = false; finished = false;
  // the facade shader reads TS-frame positions (see toArrayMesh): the node is the one root flip F
  set_scale(simple_shader ? Vector3(1, 1, 1) : Vector3(1, 1, -1));
  applyViewportAA(get_viewport());  // same AA as the ride, so --shot images show the game's edges
  set_process(true);
  task = WorkerThreadPool::get_singleton()->add_task(Callable(this, "_job"), false, "cityport");
}

// ---- worker ------------------------------------------------------------------------------------------------------------------
void CityPort::_job() {
  Result& R = *result;
  const auto t0 = std::chrono::steady_clock::now();
  try {
    const std::string root = repo_root.utf8().get_data();
    CityData city;
    TilePrep tilePrep; tilePrep.install(city, root, city_id());  // render/prepare.ts tilePreparer (game.ts:465): the restyled tiles the TS draws
    city.load(root, city_id(), tx, tz, radius);  // region, atlas, terrain + street grade, tiles, buildingsIn, edgesIn
    const double TILE = city.TILE;
    loadStyles(root + "/runtime/data/buildings/styles.json");
    loadHandLooks(*city.profile);
    loadSpecials(cityReadFile(root + "/data/appearance/specials.json"));
    if (city.index["origin"].type == Json::Obj) setHandOrigin({city.index["origin"]["lat"].n, city.index["origin"]["lon"].n});
    BuildingsEnv env; env.city = &city;
    gp::GroundBuilder ground; ground.landmarksOn = ground_landmarks;
    if (!simple_shader) { ground.init(city, root); ground.ingestAll(city); R.stones = city.profile->surface; env.coversBuilding = ground.coversBuildingFn(); env.housesLayer = ground.houses.on(); env.galleries = gq::cfg().arcades && gq::cfg().galleryRange > 0; env.poi = ground.signs.decider(); }
    vp::VegShared veg;
    if (!simple_shader) { veg.init(city, root); if (!veg.error.empty()) UtilityFunctions::printerr(String("CityPort veg: ") + veg.error.c_str()); }
    R.nTiles = (long)city.tiles.size();

    for (size_t ti = 0; ti < city.tiles.size(); ti++) {
      Result::TileOut out; out.tx = city.keys[ti].first; out.tz = city.keys[ti].second;
      std::map<std::string, MeshBuilder> byStyle;  // one MeshBuilder per style per tile (city.ts byStyle)
      ground.pendingIvy = MeshBuilder(); env.ivyOut = !simple_shader && gq::cfg().ivy && !std::getenv("GP_NOIVY") ? &ground.pendingIvy : nullptr;  // building-ivy.ts (ground.tile turns it into the part "ivy:<key>")
      buildingsStep(env, city.tiles[ti].key, byStyle,
        [&](const BuildingCall& c) {
          R.nBuildings++; R.sumY += c.baseY; R.nY++;
          for (const P2& p : c.ring) { R.minX = std::min(R.minX, p.x); R.maxX = std::max(R.maxX, p.x); R.minZ = std::min(R.minZ, p.z); R.maxZ = std::max(R.maxZ, p.z); }
        },
        [&](const BuildingCall&, const std::exception&) { R.nFailed++; });
      env.ivyOut = nullptr;
      for (auto& kv : byStyle) {
        if (kv.second.indices.empty()) continue;
        R.verts += (long)kv.second.vertexCount(); R.tris += (long)kv.second.indices.size() / 3;
        R.styleIds.insert(kv.first);
        out.styles.push_back({kv.first, toArrayMesh(kv.second, simple_shader)});
      }
      if (!simple_shader) {  // the ported ground sections (city_roads.hpp buildTile) + the ported landmarks
        ground.tile(city.tiles[ti].key, out.tx, out.tz, out.extra);
        if (!out.extra.error.empty()) UtilityFunctions::printerr(String("CityPort ground: ") + out.extra.error.c_str());
        R.groundMs += out.extra.ms; R.nParts += out.extra.nParts; R.nLandmarks += out.extra.landmarks;
        for (auto& pt : out.extra.parts) { R.verts += pt.nv * std::max<int64_t>(1, pt.ninst); R.tris += pt.nt * std::max<int64_t>(1, pt.ninst); if (pt.mm.is_valid()) R.nInst += pt.ninst; }
        if (veg.ready) {
          CityData* cp = &city;
          for (const std::vector<double>& r : out.extra.groundRings) veg.clear(r);  // game.ts:1230 (no rebuild here: tiles built before keep their plants)
          ground.groundRe.clear();
          veg.courts.clear(); for (const auto& t : city.tiles) for (const auto& q : t.courts) if (q.sport != "playground" && std::fabs(q.x - (out.tx + .5) * TILE) < TILE / 2 + 90 && std::fabs(q.z - (out.tz + .5) * TILE) < TILE / 2 + 90) veg.courts.push_back(q);      // (a pitch reaches over its tile's edge)
          veg.open = [cp](double x, double z, double y) { return cp->rules.holes.open(x, z, y); };
          out.veg = veg.tile(city.tiles[ti], out.tx, out.tz, TILE, [cp](double x, double z) { return cp->heightAt(x, z); }, &out.extra.decks, &out.extra.lmPlants, &out.extra.quayTrees);
          ::sp::addLeafPart(out.extra, out.veg.leaf, city.tiles[ti].key);  // vegetation.ts:180 the tile's tree shade
          R.vegTrees += out.veg.trees; R.vegPalms += out.veg.palms; R.vegPlants += out.veg.plants; R.vegInst += out.veg.inst; R.vegGroups += (long)out.veg.groups.size();
        }
        R.tiles.push_back(std::move(out));
        continue;
      }
      // ground: one grid per tile, Terrain.heightAt every GROUND_STEP metres (the --simple fallback)
      const double GROUND_STEP = 4;
      const int nq = (int)(TILE / GROUND_STEP), nv = nq + 1;
      const double x0 = out.tx * TILE, z0 = out.tz * TILE;
      MeshBuilder g;
      std::vector<double> H((size_t)nv * nv);
      for (int j = 0; j < nv; j++) for (int i = 0; i < nv; i++) H[(size_t)j * nv + i] = city.heightAt(x0 + i * GROUND_STEP, z0 + j * GROUND_STEP);
      auto h = [&](int i, int j) { return H[(size_t)std::min(std::max(j, 0), nq) * nv + (size_t)std::min(std::max(i, 0), nq)]; };
      for (int j = 0; j < nv; j++) for (int i = 0; i < nv; i++) {
        g.positions.insert(g.positions.end(), {x0 + i * GROUND_STEP, h(i, j), z0 + j * GROUND_STEP});
        const double dx = (h(i + 1, j) - h(i - 1, j)) / (2 * GROUND_STEP), dz = (h(i, j + 1) - h(i, j - 1)) / (2 * GROUND_STEP);
        const double l = std::sqrt(dx * dx + 1 + dz * dz);
        g.normals.insert(g.normals.end(), {-dx / l, 1 / l, -dz / l});
        g.uvs.insert(g.uvs.end(), {(double)i, (double)j});
        g.colors.insert(g.colors.end(), {0.3, 0.34, 0.27, 7});
      }
      for (int j = 0; j < nq; j++) for (int i = 0; i < nq; i++) {
        const uint32_t a = (uint32_t)(j * nv + i);
        g.indices.insert(g.indices.end(), {a, a + 1, a + (uint32_t)nv, a + 1, a + (uint32_t)nv + 1, a + (uint32_t)nv});  // (numerically clockwise seen from above: Godot's front face)
      }
      R.verts += (long)g.vertexCount(); R.tris += (long)g.indices.size() / 3;
      out.ground = toArrayMesh(g, simple_shader);
      R.tiles.push_back(std::move(out));
    }
    // city.ts:2597 distantSea: the open sea past the tiles (ground_port.h distantSeaPart; here carried by the first tile, which the viewer never drops)
    if (!simple_shader && !R.tiles.empty()) if (auto sp = gp::distantSeaPart(city)) R.tiles.front().extra.parts.push_back(std::move(*sp));
    R.vegGlbBytes = veg.stats.glbBytes; R.vegTexBytes = veg.stats.texBytes; R.vegGlbs = veg.stats.glbs;
    // the facade atlas and the wall pages the styles bind, decoded off the main thread
    auto load = [&](const std::string& rel) { return tc::load(root + rel); };
    R.atlasImage = load("/public/facades/atlas.png");
    for (const std::string& sid : R.styleIds) {
      const std::string page = wallPageOf(sid);  // facade-material.ts:1127 `walls/${wallPageOf(styleId)}`
      if (!R.pageImages.count(page)) R.pageImages[page] = load("/public/facades/walls/" + page + ".png");
    }
  } catch (const std::exception& e) { R.error = e.what(); }
  R.ms = (long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
  done = true;
}

// ---- facade-material.ts uniforms -------------------------------------------------------------------------------------------------
// facade-material.ts:1047 STONE_PAGES: [1 dressed stone | 2 render, stone courses in one wall page]
static Vector2 stonePage(const std::string& page) {
  if (page == "haussmann") return Vector2(1, 512.f / 56);
  if (page == "classical" || page == "brownstone") return Vector2(1, 512.f / 73);
  if (page == "opera") return Vector2(1, 4);
  if (page == "marais" || page == "stucco" || page == "presidioStucco") return Vector2(2, 0);
  return Vector2(0, 0);
}
// facade-material.ts:1058 GLASS_DEFAULT / :1059 GLASS_LOOKS: [sheer, drapes, blind, room, coat]
static std::array<float, 5> glassLook(const std::string& page) {
  static const std::map<std::string, std::array<float, 5>> m = {
    {"haussmann", {0.55f, 0.15f, 0.04f, 0, 0}}, {"classical", {0.5f, 0.15f, 0.06f, 0, 0}}, {"marais", {0.45f, 0.18f, 0.04f, 0, 0}}, {"vosges", {0.45f, 0.18f, 0.04f, 0, 0}},
    {"parismodern", {0.35f, 0.08f, 0.3f, 0, 0.1f}}, {"opera", {0, 0, 0, 0.2f, 0}}, {"operaGlass", {0, 0, 0, 0.2f, 0}},
    {"victorian", {0.35f, 0.12f, 0.3f, 0, 0}}, {"edwardian", {0.35f, 0.12f, 0.3f, 0, 0}}, {"brownstone", {0.35f, 0.12f, 0.3f, 0, 0}},
    {"bauhaus", {0.15f, 0.08f, 0.35f, 0.1f, 0.35f}}, {"brutalist", {0.1f, 0.05f, 0.35f, 0.1f, 0.3f}}, {"towerblock", {0.25f, 0.1f, 0.35f, 0, 0.05f}},
    {"chicago", {0.05f, 0.05f, 0.35f, 0.25f, 0.2f}}, {"skyscraper", {0, 0, 0.35f, 0.35f, 0.8f}}};
  auto it = m.find(page);
  return it != m.end() ? it->second : std::array<float, 5>{0.25f, 0.1f, 0.35f, 0, 0};
}

// facade-material.ts:1297 applyLook(mat, DAYLIGHT) (facade-material.ts:1016 DAYLIGHT; NIGHT 0, WEATHERING 1), all in the TS frame
static void applyLook(const Ref<ShaderMaterial>& m) {
  m->set_shader_parameter("weathering", 1.0f);
  lk::apply(m);
}

// ---- main thread ---------------------------------------------------------------------------------------------------------------
void CityPort::_process(double dt) {
  clockS += dt;
  if (finished) {
    // per frame, as the TS's camera-relative.ts / updateEye: camPos and eye are the camera's position in the TS frame (z negated)
    Camera3D* cam = get_viewport() ? get_viewport()->get_camera_3d() : nullptr;
    if (cam && !simple_shader) {
      const Vector3 p = cam->get_global_position();
      const Vector3 ts(p.x, p.y, -p.z);
      for (auto& kv : facadeMats) { kv.second->set_shader_parameter("camPos", ts); kv.second->set_shader_parameter("eye", ts); }
      gmats.frame(ts, clockS);
      if (!skylineTried) { skylineTried = true; skyline.reset(new cityport::SkylinePort(this, &gmats, std::string(repo_root.utf8().get_data()), city_id(), nullptr)); if (!skyline->count()) skyline.reset(); }
      if (skyline) skyline->update(cam, ts.x, ts.y, ts.z);
      ::sp::tick((double)Time::get_singleton()->get_ticks_msec() / 1000.0);
    }
    return;
  }
  if (!done) return;
  finished = true;
  WorkerThreadPool::get_singleton()->wait_for_task_completion(task);
  task = -1;
  Result& R = *result;
  if (!R.error.empty()) UtilityFunctions::printerr(String("CityPort: ") + R.error.c_str());
  groundMat.instantiate();
  groundMat->set_shader(ResourceLoader::get_singleton()->load("res://shaders/ground_simple.gdshader"));
  Ref<Shader> shader = ResourceLoader::get_singleton()->load(simple_shader ? "res://shaders/facade_simple.gdshader" : "res://shaders/port/facade-material.gdshader");
  Ref<ImageTexture> atlasTex;
  if (R.atlasImage.is_valid()) atlasTex = ImageTexture::create_from_image(R.atlasImage);
  std::map<std::string, Ref<ImageTexture>> pageTex;
  for (auto& kv : R.pageImages) if (kv.second.is_valid()) pageTex[kv.first] = ImageTexture::create_from_image(kv.second);
  // one material per style, because each style has its own wall page (facade-material.ts:1076 facadeMaterial)
  auto matFor = [&](const std::string& styleId) -> Ref<ShaderMaterial> {
    auto it = facadeMats.find(styleId);
    if (it != facadeMats.end()) return it->second;
    Ref<ShaderMaterial> m; m.instantiate(); m->set_shader(shader);
    if (simple_shader) {
      if (atlasTex.is_valid()) m->set_shader_parameter("atlas", atlasTex);
    } else {
      const std::string page = wallPageOf(styleId);
      std::string stone = page; if (stone.size() > 4 && stone.compare(stone.size() - 4, 4, "-far") == 0) stone.resize(stone.size() - 4);
      const Vector2 sp = stonePage(stone);
      const auto gl = glassLook(stone);
      m->set_shader_parameter("stoneKind", sp.x); m->set_shader_parameter("pageCourses", sp.y); m->set_shader_parameter("wallStuff", geo::wallStuffOf(stone));
      m->set_shader_parameter("glassMix", Vector4(gl[0], gl[1], gl[2], gl[3])); m->set_shader_parameter("glassCoat", gl[4]);
      auto pt = pageTex.find(page);
      if (pt != pageTex.end()) m->set_shader_parameter("wallTex", pt->second);
      if (atlasTex.is_valid()) m->set_shader_parameter("atlasTex", atlasTex);
      m->set_shader_parameter("flatGround", 0.0f);
      m->set_shader_parameter("eye", Vector3(0, 1e5f, 0));  // far overhead until the first frame supplies the real eye
      m->set_shader_parameter("camPos", Vector3(0, 1e5f, 0));
      applyLook(m);
    }
    facadeMats[styleId] = m;
    return m;
  };
  if (atlasTex.is_valid()) gmats.atlas = atlasTex;
  gmats.stones = R.stones;
  long meshes = 0;
  for (auto& t : R.tiles) {
    auto add = [&](const Ref<ArrayMesh>& m, const Ref<ShaderMaterial>& mat, const String& name) {
      m->surface_set_material(0, mat);
      MeshInstance3D* mi = memnew(MeshInstance3D);
      mi->set_name(name); mi->set_mesh(m); add_child(mi); meshes++;
    };
    const String key = String::num_int64(t.tx) + "_" + String::num_int64(t.tz);
    if (t.ground.is_valid()) add(t.ground, groundMat, "ground_" + key);
    gmats.addImages(t.extra.images);
    for (auto& pt : t.extra.parts) {
      Node* nd = gp::makeNode(pt, ::sp::isShadowPart(pt) ? ::sp::material(pt.mat) : gmats.get(pt), String(pt.name.c_str())); add_child(nd); meshes++;
      // debug: GP_HIDE=a,b hides every ground part whose name or material contains one of them (which part draws what; look-at --hide in the TS)
      if (const char* h = std::getenv("GP_HIDE")) { const std::string key2 = pt.name + "|" + pt.mat; std::string tok; for (const char* c = h;; c++) { if (*c == ',' || !*c) { if (!tok.empty() && key2.find(tok) != std::string::npos) { if (Node3D* n3 = Object::cast_to<Node3D>(nd)) n3->hide(); } tok.clear(); if (!*c) break; } else tok += *c; } }
    }
    for (auto& g : t.veg.groups) { vp::adoptGroup(this, g); meshes++; }
    for (auto& s : t.styles) add(s.second, matFor(s.first), String(("b_" + s.first + "_").c_str()) + key);
  }
  // the mesh data is in the TS frame (node flipped) unless the simple shader baked the flip: the centre is in Godot's world either way
  centre = R.nBuildings ? Vector3((float)((R.minX + R.maxX) / 2), (float)(R.sumY / (double)R.nY), -(float)((R.minZ + R.maxZ) / 2)) : Vector3();
  stats["tiles"] = (int64_t)R.nTiles; stats["buildings"] = (int64_t)R.nBuildings; stats["failed"] = (int64_t)R.nFailed;
  stats["vertices"] = (int64_t)R.verts; stats["triangles"] = (int64_t)R.tris; stats["meshes"] = (int64_t)meshes; stats["ground_ms"] = (int64_t)R.groundMs; stats["ground_parts"] = (int64_t)R.nParts; stats["landmarks"] = (int64_t)R.nLandmarks; stats["instances"] = (int64_t)R.nInst; stats["build_ms"] = (int64_t)R.ms;
  stats["veg_trees"] = (int64_t)R.vegTrees; stats["veg_palms"] = (int64_t)R.vegPalms; stats["veg_plants"] = (int64_t)R.vegPlants; stats["veg_inst"] = (int64_t)R.vegInst; stats["veg_groups"] = (int64_t)R.vegGroups;
  stats["veg_glbs"] = (int64_t)R.vegGlbs; stats["veg_glb_bytes"] = (int64_t)R.vegGlbBytes; stats["veg_tex_bytes"] = (int64_t)R.vegTexBytes;
  result.reset();
  emit_signal("built");
}

}  // namespace godot
