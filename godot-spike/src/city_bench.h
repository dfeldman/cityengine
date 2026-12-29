#pragma once
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/geometry_instance3d.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/input_event.hpp>
#include <godot_cpp/classes/label.hpp>
#include <vector>
#include <string>
#include <memory>
#include <unordered_map>
#include <mutex>
#include <set>
#include <deque>
#include <unordered_set>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <mutex>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include "traffic.h"
#include "crowd.h"
#include "rider.h"

namespace godot {
class Traffic;

// Loads a scene dump (godot-spike/tools/dump-scene.mjs), replays the recorded camera path and reports frame stats.
// Command line (after `--`): --dump=<path without extension> --secs=30 --warm=5 --shadows=0|1 --traffic=0|N
//   --skip=<substring,substring> (mesh names to leave out) --orbit (spin in place instead of replaying)
class CityBench : public Node3D {
  GDCLASS(CityBench, Node3D)
 protected:
  static void _bind_methods();
 public:
  void _ready() override;
  void _process(double dt) override;
  void _unhandled_input(const Ref<InputEvent> &e) override;
  void _exit_tree() override;
  void tile_job(int64_t key);  // worker thread: read + parse + build the vertex arrays of one tile file

  // ---- one dump file, split in a thread-safe prepare (file read, JSON, vertex arrays) and a main-thread build (Godot resources, nodes)
  struct PreSurf { Array arr; uint64_t flags = 0; int mat = -1; std::string bjs; };
  struct PreMesh {
    std::string name; bool isGround = false, isTree = false, isCrowd = false, realCrowd = false; int group = 3, thin = 0;
    Transform3D world; double tris = 0;
    std::vector<PreSurf> surfs;
    std::vector<Transform3D> thinX, inst; std::vector<Color> tinst;
    Ref<ArrayMesh> built;  // --workermesh: surfaces already packed on the worker
    std::vector<float> gpts;  // ground points x, z, height (Babylon frame)
    PackedByteArray anim, hair; int aw = 0, ah = 0, hw = 0, hh = 0; float hz = 0.9f; int frames = 32; bool hasHz = false;
    std::vector<float> looks;
    int64_t uid = -1;  // Babylon uniqueId (the tree kit's meshes are found by it)
  };
  struct PreFile { std::string path; Dictionary d; std::vector<PreMesh> meshes; bool ok = false; double threadMs = 0; };
  struct MatSet { std::vector<Ref<Material>> mats; std::vector<String> shader; };
  struct Counts { int meshes = 0, instances = 0; double tris = 0; };
  struct Tile {
    int tx = 0, tz = 0; std::string file; int state = 0;  // 0 idle, 1 loading on a worker, 2 parsed, 3 building on the main thread, 4 loaded
    bool cancel = false; int64_t task = -1; int matCursor = 0; bool far = false; Tile *twin = nullptr;
    std::unique_ptr<PreFile> pre; MatSet ms; size_t cursor = 0; Node3D *root = nullptr;
    double threadMs = 0, mainMs = 0, maxStep = 0; Counts c; double bytes = 0;
    std::vector<float> trees;  // plantings: model index + Babylon matrix (17 floats each), from the tile's `trees`
  };
 private:
  std::unique_ptr<PreFile> prepare_file(const std::string &path);
  int resolve_materials_step(const Array &ms, const Dictionary &texIx, const std::string &texDir, MatSet &out, int from, double budgetMs);
  MatSet resolve_materials(const Array &ms, const Dictionary &texIx, const std::string &texDir);
  void instantiate_mesh(PreMesh &pm, const MatSet &ms, Node3D *parent, bool late, Counts &c);
  void load_dump(const std::string &path);
  void load_tiles(const std::string &dir);
  void setup_ground_textures(const std::string &grassJson, const std::string &grassPng);
  void apply_ground_uniforms(const MatSet &ms);
  bool merge_ground(const std::vector<float> &pts);
  void update_height_tex(float fx, float fz);
  void stream_update(double dt);
  bool finalize_step(Tile &t);
  void sync_tile(Tile &t);
  void start_unload(Tile &t);
  void route_pose(double s, float &x, float &z, float &fx, float &fz) const;
  Ref<Material> material_for(const MatSet &ms, int id);
  void set_layer(GeometryInstance3D *gi, int group);
  Ref<Material> material_for(const MatSet &ms, int id, const std::string &mesh);
  std::unordered_map<std::string, Ref<Material>> variantCache_, matCache_;
  // --bjs=<fx dir>: the game's own shaders translated by tools/bjs2godot.mjs (godot.json), bound by material name
  Dictionary bjsMats_, bjsShaders_, bjsTex_; std::string bjsDir_;
  std::unordered_map<std::string, std::string> bjsByName_[2];   // [instanced] material name -> binding key
  // decoded images (mipmapped PNGs), filled by the tile workers ahead of the main thread; textures made from them, main thread only
  std::set<std::string> dedupe_ = {"pathsoft", "pathsoft:live"}; std::mutex dedupMu_; std::unordered_set<uint64_t> dedupTris_;
  bool workerMesh_ = false;
  Ref<MultiMesh> blobMM_; MultiMeshInstance3D *blobMI_ = nullptr; void setup_blobs(); void update_blobs(float ex, float ez);
  // trees replanted as src/render/vegetation.ts does (dump-tiles: kit in global, plantings per tile): each tree's tier by its distance
  struct TreeModel { float top = 1, farTop = 1; bool palm = false; std::vector<int64_t> tier[3]; };
  std::vector<TreeModel> treeModels_; std::set<int64_t> treeUids_; int64_t crownUid_ = -1; bool farCrowns_ = false;
  struct TreeKit { Ref<ArrayMesh> mesh; Transform3D world; MultiMeshInstance3D *mi = nullptr; Ref<MultiMesh> mm; std::vector<float> last; };
  std::unordered_map<int64_t, TreeKit> treeKit_; bool treesDirty_ = false; Vector2 treesAt_ = Vector2(1e9, 1e9); double treesMs_ = 0, treesUpMs_ = 0; int treesShown_ = 0, treesUps_ = 0;
  int treeStride_ = 17; std::unordered_map<int, std::pair<float, float>> treeForms_;  // form code: crown share of height, leaf fall
  static const std::unordered_map<std::string, float> LEAF_FALL; Ref<Image> leafImg_; Ref<ImageTexture> leafTex_; Vector2 leafAt_ = Vector2(1e9, 1e9); bool leafDirty_ = false; void build_leaf_map(float ex, float ez);
  std::deque<int64_t> treeQueue_; void upload_trees(); void load_tree_meta(const Dictionary &ix); void finish_tree_kit(); void plant_trees(float x, float z);
  std::string viewArg_; bool viewPending_ = false; void apply_view();
  std::mutex imgMu_; std::unordered_map<std::string, Ref<Image>> imgCache_; std::unordered_map<std::string, Ref<Texture2D>> texCache_;
  Ref<Image> cached_image(const String &path);      // any thread
  Ref<Texture2D> cached_texture(const String &path); // main thread
  std::unordered_map<std::string, Ref<Material>> bjsMatCache_; std::unordered_map<std::string, Ref<Texture>> bjsTexCache_;
  int bjsUsed_ = 0; std::vector<std::string> nobjs_;   // --nobjs=a,b: materials whose name contains one keep the hand-made path
  // meshes the game keeps round the camera (the sky dome, the skyline stand-ins): placed at their dumped offset from the sky dome
  struct Follower { Node3D *n; Vector3 at; };
  std::vector<Follower> followers_; Vector3 skyRef_; bool haveSkyRef_ = false;
  void load_bjs(const std::string &dir);
  Ref<Material> bjs_ground_material(const std::string &key, int group);
  std::unordered_map<std::string, Ref<Shader>> bjsGroundShaders_; bool groundPass_ = true; int splitTris_ = 30000; std::vector<Ref<Resource>> prewarmed_; std::vector<std::pair<std::string, float>> visRange_; std::set<std::string> bjsLossy_, skipExact_;
  Ref<Material> bjs_material(const std::string &key);
  Ref<Texture> bjs_texture(const String &id, bool nearest);
  Ref<Material> groundMat_, treeMat_, fallbackMat_;
  // tile streaming (--tiles=<dir>)
  bool tilesMode_ = false; std::string tileDir_; Dictionary tileTexIx_; std::string tileTexDir_;
  double tileSize_ = 200; int viewTiles_ = 3, unloadExtra_ = 1, workers_ = 2, preloadR_ = 1; int farFrom_ = 3; double budgetMs_ = 4, heightIntervalS_ = 1.0; int heightWindow_ = 1024, winOx_ = 0, winOz_ = 0;
  std::unordered_map<int64_t, std::unique_ptr<Tile>> tiles_; std::vector<Tile *> tileList_;
  std::mutex mu_; std::vector<std::pair<int64_t, std::unique_ptr<PreFile>>> done_; int inflight_ = 0;
  std::vector<Node3D *> dying_; Node3D *globalRoot_ = nullptr;
  Ref<ImageTexture> htex_, mtex_; Vector4 ho_, mo_; std::vector<Ref<ShaderMaterial>> gnearMats_; bool gridDirty_ = false; double lastHeightUpd_ = 0;
  std::vector<std::pair<double, double>> tileMs_;  // streamed tiles: thread ms, main ms
  double tileMainMax_ = 0, worstFrame_ = 0, streamMax_ = 0, heightUpdMax_ = 0, stepMax_ = 0; int hitch33_ = 0, hitch50_ = 0, tilesFreed_ = 0, lateSkipped_ = 0, discarded_ = 0, streamFrames_ = 0;
  double streamFrom_ = 1.0, lastStreamMs_ = 0;
  std::vector<Vector2> route_; double routeLen_ = 0, routeS_ = 0, routeSpeed_ = 8, routeEye_ = 2.5; bool routePing_ = true; Vector3 routeFwd_ = Vector3(0, 0, -1); float routeY_ = 0; bool routeYInit_ = false;

  bool real_ = false; int realCount_ = 0, texCount_ = 0;
  Dictionary lastD_;
  std::vector<std::vector<float>> cam_;  // t, px,py,pz, fx,fy,fz, ux,uy,uz, fov  (Babylon frame)
  Camera3D *camera_ = nullptr;
  std::unique_ptr<Traffic> traffic_;
  std::unique_ptr<Crowd> crowd_;
  std::unique_ptr<RiderView> rider_;
  std::vector<double> crowd_ms_;
  double last_proc_ = 0, last_cpu_ = 0, t_ = 0, warm_ = 5, secs_ = 30;
  bool orbit_ = false;
  std::vector<std::string> skip_;
  std::vector<double> frame_ms_, cpu_ms_, gpu_ms_, draws_, prims_, objs_, sim_ms_, proc_ms_, all_ms_;
  int meshes_ = 0, instances_ = 0; double tris_ = 0, load_s_ = 0;
  std::string label_;
  bool demo_ = false, shotDone_ = false; int camMode_ = 0, chase_ = 0; float yaw_ = 0, pitch_ = 0; double hudT_ = 0; Label *hud_ = nullptr;
  struct KeyPlan { int code; double at, until; bool down; };
  std::vector<KeyPlan> keys_;
  std::vector<double> win_cpu_, win_gpu_, win_dt_;
  HeightGrid ground_;
  std::vector<float> gpts_;
};
}  // namespace godot
